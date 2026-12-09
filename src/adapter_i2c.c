/*******************************************************************************
 * @file   adapter_i2c.c
 * @brief  I2C transfer of the ESP-IDF adapter.
 *
 * Implementation notes: written for the i2c_master driver of ESP-IDF v6.1. The driver returns ESP_ERR_INVALID_RESPONSE
 * for a NACK and ESP_ERR_TIMEOUT for a busy bus or a transaction that did not end in time.
 *
 * @author Fabiano Bozzi D'Acunti
 * @copyright SPDX-License-Identifier: MIT
 ******************************************************************************/

/* *****************************************************************************
 * Includes
 ******************************************************************************/
#include "adapter.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* *****************************************************************************
 * Private Macros
 ******************************************************************************/

/** @brief Largest 7-bit I2C address. */
#define ADAPTER_I2C_ADDRESS_MAX (0x7FU)

/* *****************************************************************************
 * Private Functions
 ******************************************************************************/

/**
 * @brief Converts an ESP-IDF error of an I2C transaction to an ADAPTER_BUS_* code.
 * @param[in] error Result of the ESP-IDF driver.
 * @return ADAPTER_BUS_OK, ADAPTER_BUS_ERR_ARG, ADAPTER_BUS_ERR_NACK, ADAPTER_BUS_ERR_TIMEOUT or ADAPTER_BUS_ERR_OTHER.
 */
static int bus_status(esp_err_t error)
{
    switch (error) {
    case ESP_OK:
        return ADAPTER_BUS_OK;
    case ESP_ERR_INVALID_ARG:
        return ADAPTER_BUS_ERR_ARG;
    case ESP_ERR_INVALID_RESPONSE:
        return ADAPTER_BUS_ERR_NACK;
    case ESP_ERR_TIMEOUT:
        return ADAPTER_BUS_ERR_TIMEOUT;
    default:
        return ADAPTER_BUS_ERR_OTHER;
    }
}

/* *****************************************************************************
 * Public Functions
 ******************************************************************************/

esp_err_t adapter_i2c_init(adapter_i2c_t *dev, i2c_master_bus_handle_t bus, uint16_t address, uint32_t speed_hz,
                           int timeout_ms)
{
    if (dev == NULL || bus == NULL || address > ADAPTER_I2C_ADDRESS_MAX || speed_hz == 0U) {
        return ESP_ERR_INVALID_ARG;
    }

    i2c_device_config_t config = {
        .dev_addr_length = I2C_ADDR_BIT_LEN_7,
        .device_address = address,
        .scl_speed_hz = speed_hz,
    };
    i2c_master_dev_handle_t device = NULL;
    esp_err_t error = i2c_master_bus_add_device(bus, &config, &device);

    if (error != ESP_OK) {
        return error;
    }

    dev->device = device;
    dev->timeout_ms = (timeout_ms > 0) ? timeout_ms : ADAPTER_I2C_TIMEOUT_DEFAULT_MS;
    return ESP_OK;
}

esp_err_t adapter_i2c_deinit(adapter_i2c_t *dev)
{
    if (dev == NULL || dev->device == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t error = i2c_master_bus_rm_device(dev->device);

    if (error == ESP_OK) {
        memset(dev, 0, sizeof(*dev));
    }
    return error;
}

int adapter_i2c_transfer(void *context, const uint8_t *tx, size_t tx_length, uint8_t *rx, size_t rx_length)
{
    const adapter_i2c_t *dev = (const adapter_i2c_t *)context;
    bool has_tx = (tx_length > 0U);
    bool has_rx = (rx_length > 0U);

    if (dev == NULL || dev->device == NULL || (!has_tx && !has_rx) || (has_tx && tx == NULL) ||
        (has_rx && rx == NULL)) {
        return ADAPTER_BUS_ERR_ARG;
    }

    esp_err_t error = ESP_OK;

    if (has_tx && has_rx) {
        /* One call, so the driver keeps the bus between the write and the read (repeated start). */
        error = i2c_master_transmit_receive(dev->device, tx, tx_length, rx, rx_length, dev->timeout_ms);
    } else if (has_tx) {
        error = i2c_master_transmit(dev->device, tx, tx_length, dev->timeout_ms);
    } else {
        error = i2c_master_receive(dev->device, rx, rx_length, dev->timeout_ms);
    }
    return bus_status(error);
}
