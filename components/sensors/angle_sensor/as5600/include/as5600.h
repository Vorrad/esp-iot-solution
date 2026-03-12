/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef _AS5600_H_
#define _AS5600_H_

#include <stdbool.h>
#include <stdint.h>
#include "esp_err.h"
#include "driver/i2c_master.h"

#ifdef __cplusplus
extern "C" {
#endif

/** Default I2C address (7-bit), ADDR pin low */
#define AS5600_I2C_ADDRESS_DEFAULT    (0x36)
#define AS5600_I2C_SPEED_DEFAULT_HZ   (100000)
#define AS5600_I2C_TIMEOUT_DEFAULT_MS (100)

typedef void *as5600_handle_t;

/**
 * @brief AS5600 I2C configuration
 *
 */
typedef struct {
    i2c_master_bus_handle_t bus;    /*!< I2C master bus handle */
    uint8_t dev_addr;               /*!< I2C device address */
    uint32_t scl_speed_hz;          /*!< I2C clock speed, use default if set to 0 */
    uint32_t timeout_ms;            /*!< I2C transaction timeout, use default if set to 0 */
} as5600_i2c_config_t;

/** Magnet status from STATUS register */
typedef enum {
    AS5600_MAGNET_OK = 0,         /**< Magnet detected and in range */
    AS5600_MAGNET_TOO_WEAK = 1,   /**< Magnet too far or too weak */
    AS5600_MAGNET_TOO_STRONG = 2, /**< Magnet too close or too strong */
    AS5600_MAGNET_NOT_DETECTED = 3,
} as5600_magnet_status_t;

/**
 * @brief Create a new AS5600 sensor handle
 *
 * @param[in]  i2c_conf I2C configuration used by the AS5600
 * @param[out] handle_out New AS5600 device handle
 * @return
 *          - ESP_OK                  Device handle creation success
 *          - ESP_ERR_INVALID_ARG     Invalid argument
 *          - ESP_ERR_NO_MEM          Memory allocation failed
 *          - Other                   I2C device creation failed
 */
esp_err_t as5600_new_sensor(const as5600_i2c_config_t *i2c_conf, as5600_handle_t *handle_out);

/**
 * @brief Delete an AS5600 sensor handle
 *
 * @param[in] sensor AS5600 sensor handle
 * @return
 *          - ESP_OK                  Device handle deletion success
 *          - ESP_ERR_INVALID_ARG     Invalid argument
 *          - Other                   I2C device deletion failed
 */
esp_err_t as5600_del_sensor(as5600_handle_t sensor);

/**
 * @brief Get raw angle (0-4095, 12-bit)
 *
 * @param sensor Sensor handle
 * @param raw_angle Output: raw angle 0-4095
 * @return esp_err_t ESP_OK on success
 */
esp_err_t as5600_get_raw_angle(as5600_handle_t sensor, uint16_t *raw_angle);

/**
 * @brief Get angle in degrees (0.0 - 360.0)
 *
 * @param sensor Sensor handle
 * @param degrees Output: angle in degrees
 * @return esp_err_t ESP_OK on success
 */
esp_err_t as5600_get_angle_degrees(as5600_handle_t sensor, float *degrees);

/**
 * @brief Get angle in radians (0.0 - 2π)
 *
 * @param sensor Sensor handle
 * @param radians Output: angle in radians
 * @return esp_err_t ESP_OK on success
 */
esp_err_t as5600_get_angle_radians(as5600_handle_t sensor, float *radians);

/**
 * @brief Get magnet status (detection / too weak / too strong)
 *
 * @param sensor Sensor handle
 * @param status Output: magnet status
 * @return esp_err_t ESP_OK on success
 */
esp_err_t as5600_get_magnet_status(as5600_handle_t sensor, as5600_magnet_status_t *status);

/**
 * @brief Check if magnet is detected and in valid range
 *
 * @param sensor Sensor handle
 * @return true if magnet OK, false otherwise
 */
bool as5600_is_magnet_ok(as5600_handle_t sensor);

#ifdef __cplusplus
}
#endif

#endif /* _AS5600_H_ */
