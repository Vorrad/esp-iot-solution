/*
 * SPDX-FileCopyrightText: 2022-2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdlib.h>
#include "as5600.h"
#include "driver/i2c_master.h"

/* AS5600 register addresses*/
#define AS5600_REG_RAW_ANGLE_H    0x0C
#define AS5600_REG_RAW_ANGLE_L    0x0D
#define AS5600_REG_ANGLE_H        0x0E
#define AS5600_REG_ANGLE_L        0x0F
#define AS5600_REG_STATUS         0x0B

/* STATUS register bits */
#define AS5600_STATUS_MD          0x20    /* Magnet detected */
#define AS5600_STATUS_ML          0x10    /* Magnet too weak */
#define AS5600_STATUS_MH          0x08    /* Magnet too strong */

/** AS5600 12-bit resolution, 0-4095 corresponds to 0-360 degrees / 0-2π radians */
#define AS5600_RESOLUTION         4096
#define AS5600_DEGREES_PER_LSB    (360.0f / AS5600_RESOLUTION)
#define AS5600_RADIANS_PER_LSB    (6.28318530717958647692f / AS5600_RESOLUTION)

#define AS5600_ANGLE_MASK         0x0FFF  /* 12-bit mask */

typedef struct {
    i2c_master_dev_handle_t dev_handle;
    uint32_t timeout_ms;
} as5600_dev_t;

esp_err_t as5600_new_sensor(const as5600_i2c_config_t *i2c_conf, as5600_handle_t *handle_out)
{
    if (i2c_conf == NULL || handle_out == NULL || i2c_conf->bus == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    as5600_dev_t *dev = (as5600_dev_t *) calloc(1, sizeof(as5600_dev_t));
    if (dev == NULL) {
        return ESP_ERR_NO_MEM;
    }

    uint32_t scl_speed_hz = i2c_conf->scl_speed_hz ? i2c_conf->scl_speed_hz : AS5600_I2C_SPEED_DEFAULT_HZ;
    uint32_t timeout_ms = i2c_conf->timeout_ms ? i2c_conf->timeout_ms : AS5600_I2C_TIMEOUT_DEFAULT_MS;

    i2c_device_config_t dev_config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = i2c_conf->dev_addr,
        .scl_speed_hz = scl_speed_hz,
    };
    esp_err_t ret = i2c_master_bus_add_device(i2c_conf->bus, &dev_config, &dev->dev_handle);
    if (ret != ESP_OK) {
        free(dev);
        return ret;
    }

    dev->timeout_ms = timeout_ms;
    *handle_out = (as5600_handle_t) dev;
    return ESP_OK;
}

esp_err_t as5600_del_sensor(as5600_handle_t sensor)
{
    if (sensor == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    as5600_dev_t *dev = (as5600_dev_t *) sensor;
    esp_err_t ret = i2c_master_bus_rm_device(dev->dev_handle);
    if (ret != ESP_OK) {
        return ret;
    }

    free(dev);
    return ESP_OK;
}

static esp_err_t as5600_read_reg(as5600_handle_t sensor, uint8_t reg, uint8_t *data, size_t len)
{
    as5600_dev_t *dev = (as5600_dev_t *) sensor;
    return i2c_master_transmit_receive(dev->dev_handle, &reg, 1, data, len, dev->timeout_ms);
}

static esp_err_t as5600_read_angle_regs(as5600_handle_t sensor, uint8_t reg_h, uint16_t *angle)
{
    uint8_t buf[2];
    esp_err_t ret = as5600_read_reg(sensor, reg_h, buf, 2);
    if (ret != ESP_OK) {
        return ret;
    }
    *angle = ((uint16_t)(buf[0] & 0x0F) << 8) | buf[1];
    *angle &= AS5600_ANGLE_MASK;
    return ESP_OK;
}

esp_err_t as5600_get_raw_angle(as5600_handle_t sensor, uint16_t *raw_angle)
{
    if (sensor == NULL || raw_angle == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    return as5600_read_angle_regs(sensor, AS5600_REG_RAW_ANGLE_H, raw_angle);
}

esp_err_t as5600_get_angle_degrees(as5600_handle_t sensor, float *degrees)
{
    if (sensor == NULL || degrees == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    uint16_t raw;
    esp_err_t ret = as5600_read_angle_regs(sensor, AS5600_REG_ANGLE_H, &raw);
    if (ret != ESP_OK) {
        return ret;
    }
    *degrees = (float) raw * AS5600_DEGREES_PER_LSB;
    return ESP_OK;
}

esp_err_t as5600_get_angle_radians(as5600_handle_t sensor, float *radians)
{
    if (sensor == NULL || radians == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    uint16_t raw;
    esp_err_t ret = as5600_read_angle_regs(sensor, AS5600_REG_ANGLE_H, &raw);
    if (ret != ESP_OK) {
        return ret;
    }
    *radians = (float) raw * AS5600_RADIANS_PER_LSB;
    return ESP_OK;
}

esp_err_t as5600_get_magnet_status(as5600_handle_t sensor, as5600_magnet_status_t *status)
{
    if (sensor == NULL || status == NULL) {
        return ESP_ERR_INVALID_ARG;
    }
    uint8_t reg;
    esp_err_t ret = as5600_read_reg(sensor, AS5600_REG_STATUS, &reg, 1);
    if (ret != ESP_OK) {
        return ret;
    }
    if (!(reg & AS5600_STATUS_MD)) {
        *status = AS5600_MAGNET_NOT_DETECTED;
    } else if (reg & AS5600_STATUS_MH) {
        *status = AS5600_MAGNET_TOO_STRONG;
    } else if (reg & AS5600_STATUS_ML) {
        *status = AS5600_MAGNET_TOO_WEAK;
    } else {
        *status = AS5600_MAGNET_OK;
    }
    return ESP_OK;
}

bool as5600_is_magnet_ok(as5600_handle_t sensor)
{
    as5600_magnet_status_t status;
    if (as5600_get_magnet_status(sensor, &status) != ESP_OK) {
        return false;
    }
    return (status == AS5600_MAGNET_OK);
}
