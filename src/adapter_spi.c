/*******************************************************************************
 * @file   adapter_spi.c
 * @brief  SPI transfer of the ESP-IDF adapter.
 *
 * Implementation notes: written for the spi_master driver of ESP-IDF v6.1, not validated on hardware. One transaction
 * is full duplex: the tx bytes go first and are followed by zeros while the rx bytes are read, all with the chip
 * select active, and the first tx_length received bytes are dropped. The device must not be configured as half duplex.
 * The buffers are on the stack, with a fixed size, so the adapter never allocates memory.
 *
 * @author Fabiano Bozzi D'Acunti
 * @copyright SPDX-License-Identifier: MIT
 ******************************************************************************/

/* *****************************************************************************
 * Includes
 ******************************************************************************/
#include "adapter.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

/* *****************************************************************************
 * Private Macros
 ******************************************************************************/

/** @brief Largest SPI mode. */
#define ADAPTER_SPI_MODE_MAX (3U)

/** @brief Bits in one byte, for the length of a transaction. */
#define ADAPTER_BITS_PER_BYTE (8U)

/* *****************************************************************************
 * Private Functions
 ******************************************************************************/

/**
 * @brief Converts an ESP-IDF error of an SPI transaction to an ADAPTER_BUS_* code.
 * @param[in] error Result of the ESP-IDF driver.
 * @return ADAPTER_BUS_OK, ADAPTER_BUS_ERR_ARG, ADAPTER_BUS_ERR_TIMEOUT or ADAPTER_BUS_ERR_OTHER; SPI has no NACK.
 */
static int bus_status(esp_err_t error)
{
    switch (error) {
    case ESP_OK:
        return ADAPTER_BUS_OK;
    case ESP_ERR_INVALID_ARG:
        return ADAPTER_BUS_ERR_ARG;
    case ESP_ERR_TIMEOUT:
        return ADAPTER_BUS_ERR_TIMEOUT;
    default:
        return ADAPTER_BUS_ERR_OTHER;
    }
}

/* *****************************************************************************
 * Public Functions
 ******************************************************************************/

esp_err_t adapter_spi_init(adapter_spi_t *dev, spi_host_device_t host, gpio_num_t cs_pin, uint8_t mode,
                           uint32_t clock_hz)
{
    if (dev == NULL || mode > ADAPTER_SPI_MODE_MAX || clock_hz == 0U) {
        return ESP_ERR_INVALID_ARG;
    }

    spi_device_interface_config_t config = {
        .mode = mode,
        .clock_speed_hz = (int)clock_hz,
        .spics_io_num = cs_pin,
        .queue_size = 1,
    };
    spi_device_handle_t device = NULL;
    esp_err_t error = spi_bus_add_device(host, &config, &device);

    if (error != ESP_OK) {
        return error;
    }

    dev->device = device;
    return ESP_OK;
}

esp_err_t adapter_spi_deinit(adapter_spi_t *dev)
{
    if (dev == NULL || dev->device == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    esp_err_t error = spi_bus_remove_device(dev->device);

    if (error == ESP_OK) {
        memset(dev, 0, sizeof(*dev));
    }
    return error;
}

int adapter_spi_transfer(void *context, const uint8_t *tx, size_t tx_length, uint8_t *rx, size_t rx_length)
{
    const adapter_spi_t *dev = (const adapter_spi_t *)context;
    size_t total = tx_length + rx_length;

    if (dev == NULL || dev->device == NULL || total == 0U || total > ADAPTER_SPI_MAX_BYTES ||
        (tx_length > 0U && tx == NULL) || (rx_length > 0U && rx == NULL)) {
        return ADAPTER_BUS_ERR_ARG;
    }

    uint8_t out[ADAPTER_SPI_MAX_BYTES] = {0};
    uint8_t in[ADAPTER_SPI_MAX_BYTES] = {0};

    if (tx_length > 0U) {
        memcpy(out, tx, tx_length);
    }

    spi_transaction_t transaction = {
        .length = total * ADAPTER_BITS_PER_BYTE,
        .tx_buffer = out,
        .rx_buffer = in,
    };
    int status = bus_status(spi_device_transmit(dev->device, &transaction));

    if (status != ADAPTER_BUS_OK) {
        return status;
    }

    if (rx_length > 0U) {
        /* The bytes clocked in while the tx bytes were going out carry no information. */
        memcpy(rx, &in[tx_length], rx_length);
    }
    return ADAPTER_BUS_OK;
}
