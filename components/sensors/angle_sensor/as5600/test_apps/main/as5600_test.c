/*
 * SPDX-FileCopyrightText: 2026 Espressif Systems (Shanghai) CO LTD
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#include <stdio.h>
#include "unity.h"
#include "as5600.h"
#include "driver/i2c_master.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define I2C_MASTER_SCL_IO    32
#define I2C_MASTER_SDA_IO    33
#define I2C_MASTER_NUM       I2C_NUM_0
#define I2C_MASTER_FREQ_HZ   100000

static as5600_handle_t as5600 = NULL;
static i2c_master_bus_handle_t bus_handle = NULL;

static void as5600_test_init(void)
{
    esp_err_t ret;
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_MASTER_NUM,
        .sda_io_num = I2C_MASTER_SDA_IO,
        .scl_io_num = I2C_MASTER_SCL_IO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    ret = i2c_new_master_bus(&bus_config, &bus_handle);
    TEST_ASSERT_EQUAL(ESP_OK, ret);

    as5600_i2c_config_t i2c_conf = {
        .bus = bus_handle,
        .dev_addr = AS5600_I2C_ADDRESS_DEFAULT,
        .scl_speed_hz = I2C_MASTER_FREQ_HZ,
        .timeout_ms = AS5600_I2C_TIMEOUT_DEFAULT_MS,
    };
    ret = as5600_new_sensor(&i2c_conf, &as5600);
    TEST_ASSERT_EQUAL(ESP_OK, ret);
    TEST_ASSERT_NOT_NULL(as5600);
}

static void as5600_test_deinit(void)
{
    if (as5600 != NULL) {
        TEST_ASSERT_EQUAL(ESP_OK, as5600_del_sensor(as5600));
        as5600 = NULL;
    }
    if (bus_handle != NULL) {
        i2c_del_master_bus(bus_handle);
        bus_handle = NULL;
    }
}

static void as5600_test_get_angle(void)
{
    uint16_t raw;
    float degrees;
    as5600_magnet_status_t status;
    esp_err_t ret;

    ret = as5600_get_raw_angle(as5600, &raw);
    if (ret != ESP_OK) {
        printf("AS5600 not connected or no ack\n");
        return;
    }

    ret = as5600_get_angle_degrees(as5600, &degrees);
    TEST_ASSERT_EQUAL(ESP_OK, ret);
    ret = as5600_get_magnet_status(as5600, &status);
    TEST_ASSERT_EQUAL(ESP_OK, ret);

    printf("AS5600 raw: %u, degrees: %.2f, magnet: %d\n", (unsigned)raw, (double)degrees, (int)status);
}

TEST_CASE("AS5600 angle sensor test", "[as5600][iot][sensor]")
{
    as5600_test_init();
    as5600_test_get_angle();
    as5600_test_deinit();
}

void app_main(void)
{
    printf("  ___   ____ _____ ___  ___ \n");
    printf(" / _ \\ / ___|_   _/ _ \\| __|\n");
    printf("| (_) |\\___ \\ | || | | | _| \n");
    printf(" \\___/ |___/ |_||_| |_|___|\n");
    printf(" Angle Sensor Test\n\n");

    unity_run_menu();
}
