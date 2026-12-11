/*******************************************************************************
 * @file   main.c
 * @brief  Example: reads one register of an I2C chip through the adapter, and prints the time of the read.
 *
 * Adjust the pins, the address and the register to the chip that is connected.
 *
 * @author Fabiano Bozzi D'Acunti
 * @copyright SPDX-License-Identifier: MIT
 ******************************************************************************/

/* *****************************************************************************
 * Includes
 ******************************************************************************/
#include <inttypes.h>
#include <stdio.h>

#include "adapter.h"

/* *****************************************************************************
 * Private Macros
 ******************************************************************************/

/** @brief GPIO of the I2C data line. */
#define EXAMPLE_I2C_SDA_GPIO (GPIO_NUM_8)

/** @brief GPIO of the I2C clock line. */
#define EXAMPLE_I2C_SCL_GPIO (GPIO_NUM_9)

/** @brief 7-bit address of the chip. */
#define EXAMPLE_CHIP_ADDRESS (0x76U)

/** @brief Register that is read; the identification of the chip, in many chips. */
#define EXAMPLE_CHIP_REGISTER (0x00U)

/** @brief Clock of the device, in Hz. */
#define EXAMPLE_I2C_SPEED_HZ (400000U)

/* *****************************************************************************
 * Public Functions
 ******************************************************************************/

void app_main(void)
{
    i2c_master_bus_config_t bus_config = {
        .i2c_port = I2C_NUM_0,
        .sda_io_num = EXAMPLE_I2C_SDA_GPIO,
        .scl_io_num = EXAMPLE_I2C_SCL_GPIO,
        .clk_source = I2C_CLK_SRC_DEFAULT,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true,
    };
    i2c_master_bus_handle_t bus = NULL;
    adapter_i2c_t dev = {0};
    uint8_t reg = EXAMPLE_CHIP_REGISTER;
    uint8_t value = 0U;

    if (i2c_new_master_bus(&bus_config, &bus) != ESP_OK) {
        printf("bus not created\n");
        return;
    }
    if (adapter_i2c_init(&dev, bus, EXAMPLE_CHIP_ADDRESS, EXAMPLE_I2C_SPEED_HZ, ADAPTER_I2C_TIMEOUT_DEFAULT_MS) !=
        ESP_OK) {
        printf("device not created\n");
        return;
    }

    /* The same call that a library makes: send the register, then read it, with a repeated start. */
    uint64_t start_us = adapter_now_us();
    int status = adapter_i2c_transfer(&dev, &reg, 1U, &value, 1U);

    adapter_delay_ms(10U);
    printf("status %d, register 0x%02X = 0x%02X, at %" PRIu64 " us\n", status, (unsigned)reg, (unsigned)value,
           start_us);
}
