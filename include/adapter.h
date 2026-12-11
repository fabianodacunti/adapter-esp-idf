/*******************************************************************************
 * @file   adapter.h
 * @brief  ESP-IDF adapter for the portable sensor libraries: I2C and SPI transfer, delay and clock.
 *
 * The sensor libraries (C99, no platform headers) ask the platform for a bus transfer function and a delay. This
 * component is the ESP-IDF side of that contract: it implements the functions with the ESP-IDF drivers and gives
 * names and macros that fill the interfaces of any library in one line.
 *
 * @note   Only ESP-IDF v6.1 was used. SPI is not validated on hardware.
 * @note   No dynamic memory in this component. Transfer functions are for tasks, never for interrupts.
 *
 * @author Fabiano Bozzi D'Acunti
 * @copyright SPDX-License-Identifier: MIT
 ******************************************************************************/

/**
 * @defgroup adapter_contract Contract of the ESP-IDF adapter
 *
 * - Bus: the application creates the bus (i2c_new_master_bus(), spi_bus_initialize()) and the adapter creates one
 *   device on it (adapter_i2c_init(), adapter_spi_init()). The pins, the pull-up resistors and the power belong to
 *   the application.
 * - Transfer functions: adapter_i2c_transfer() and adapter_spi_transfer() have the signature that every library
 *   asks for. They block until the transaction ends, never keep the tx and rx pointers after returning, and
 *   transfer every byte or report an error.
 * - Error codes: ADAPTER_BUS_OK (0), ADAPTER_BUS_ERR_ARG (1), ADAPTER_BUS_ERR_NACK (2), ADAPTER_BUS_ERR_TIMEOUT (3)
 *   and ADAPTER_BUS_ERR_OTHER (4), the same numbers as the BUS codes of the libraries. Only I2C reports a NACK.
 * - Timeout: each I2C transaction has the timeout of its adapter_i2c_t. The ESP-IDF SPI driver has no timeout for a
 *   blocking transaction, so SPI has none.
 * - Tasks: different devices on the same I2C bus may be used from different tasks, because the ESP-IDF driver
 *   serializes the transactions of a bus. One device is used by one task at a time.
 * - Life cycle: the device is created before the init function of a library and removed with adapter_i2c_deinit() or
 *   adapter_spi_deinit() after the library instance is no longer used. The bus is never deleted by the adapter.
 * - Delay and clock: adapter_delay_ms() waits at least the time asked and yields the CPU; adapter_now_us() is
 *   monotonic, in microseconds since the start, 64 bits.
 * - Largest SPI transaction: ADAPTER_SPI_MAX_BYTES bytes (tx plus rx), a compile time constant.
 *
 * @par Example
 * @code
 * adapter_i2c_t bus = {0};
 *
 * if (adapter_i2c_init(&bus, i2c_bus, 0x76U, 400000U, ADAPTER_I2C_TIMEOUT_DEFAULT_MS) == ESP_OK) {
 *     bmp390_interfaces_t interfaces = {ADAPTER_I2C_INTERFACES(&bus), .delay_ms = adapter_delay_ms};
 * }
 * @endcode
 */

#ifndef ADAPTER_H
#define ADAPTER_H

#ifdef __cplusplus
extern "C" {
#endif

/* *****************************************************************************
 * Includes
 ******************************************************************************/
#include <stddef.h>
#include <stdint.h>

#include "driver/i2c_master.h"
#include "driver/spi_master.h"
#include "esp_err.h"
#include "hal/gpio_types.h"

/* *****************************************************************************
 * Public Macros
 ******************************************************************************/

/** @brief Major version of the adapter; the version macros are equal to the repository tag. */
#define ADAPTER_VERSION_MAJOR (0U)
/** @brief Minor version of the adapter. */
#define ADAPTER_VERSION_MINOR (1U)
/** @brief Patch version of the adapter. */
#define ADAPTER_VERSION_PATCH (0U)
/** @brief Version of the adapter as text; no parentheses, so it can be joined to other strings. */
#define ADAPTER_VERSION_STRING "0.1.0"

/** @brief Bus transaction finished and every byte was transferred. */
#define ADAPTER_BUS_OK (0)
/** @brief Invalid argument: null pointer, empty transaction or a transaction that is too large. */
#define ADAPTER_BUS_ERR_ARG (1)
/** @brief The device did not acknowledge (I2C only). */
#define ADAPTER_BUS_ERR_NACK (2)
/** @brief Timeout, or the bus is busy. */
#define ADAPTER_BUS_ERR_TIMEOUT (3)
/** @brief Any other bus failure. */
#define ADAPTER_BUS_ERR_OTHER (4)

/** @brief Timeout of one I2C transaction, in ms, when the caller has no better value. */
#define ADAPTER_I2C_TIMEOUT_DEFAULT_MS (50)

#ifndef ADAPTER_SPI_MAX_BYTES
/** @brief Largest SPI transaction, tx plus rx bytes; a larger one is refused with ADAPTER_BUS_ERR_ARG. */
#define ADAPTER_SPI_MAX_BYTES (32U)
#endif

/**
 * @brief Fills the I2C members of the interfaces of a library: the transfer function and the context.
 * @param handle Pointer to an initialized adapter_i2c_t; it must live as long as the library instance uses it.
 * @note Use inside an initializer, together with the delay: {ADAPTER_I2C_INTERFACES(&bus), .delay_ms =
 *       adapter_delay_ms}.
 */
#define ADAPTER_I2C_INTERFACES(handle) .i2c_transfer = adapter_i2c_transfer, .context = (handle)

/**
 * @brief Fills the SPI members of the interfaces of a library: the transfer function and the context.
 * @param handle Pointer to an initialized adapter_spi_t; it must live as long as the library instance uses it.
 * @note Use inside an initializer, together with the delay: {ADAPTER_SPI_INTERFACES(&bus), .delay_ms =
 *       adapter_delay_ms}.
 */
#define ADAPTER_SPI_INTERFACES(handle) .spi_transfer = adapter_spi_transfer, .context = (handle)

/* *****************************************************************************
 * Public Types
 ******************************************************************************/

/** @brief One I2C device: the context that adapter_i2c_transfer() receives. */
typedef struct {
    i2c_master_dev_handle_t device; /**< Device created on the bus by adapter_i2c_init(); holds the address. */
    int timeout_ms;                 /**< Timeout of one transaction, in ms. */
} adapter_i2c_t;

/** @brief One SPI device: the context that adapter_spi_transfer() receives. */
typedef struct {
    spi_device_handle_t device; /**< Device created on the bus by adapter_spi_init(); holds the chip select. */
} adapter_spi_t;

/* *****************************************************************************
 * Public Functions
 ******************************************************************************/

/**
 * @brief Waits for the given time.
 * @param[in] ms Time to wait, in ms; the function waits at least this long and yields the CPU to other tasks.
 */
void adapter_delay_ms(uint32_t ms);

/**
 * @brief Time since the start, in microseconds.
 * @return Monotonic time, in microseconds; never goes back.
 */
uint64_t adapter_now_us(void);

/**
 * @brief Creates one I2C device on a bus that the application created.
 * @param[out] dev        Device to initialize; written only on success.
 * @param[in]  bus        Handle of the I2C master bus.
 * @param[in]  address    7-bit address of the chip.
 * @param[in]  speed_hz   Clock of the device, in Hz; use the fastest the chip and the bus accept.
 * @param[in]  timeout_ms Timeout of one transaction, in ms; zero or negative is ADAPTER_I2C_TIMEOUT_DEFAULT_MS.
 * @return ESP_OK, ESP_ERR_INVALID_ARG for a null pointer, a null bus, an address above 0x7F or a zero clock, or the
 *         error of the ESP-IDF driver.
 */
esp_err_t adapter_i2c_init(adapter_i2c_t *dev, i2c_master_bus_handle_t bus, uint16_t address, uint32_t speed_hz,
                           int timeout_ms);

/**
 * @brief Removes the I2C device from the bus and clears dev. The bus stays.
 * @param[in,out] dev Device created by adapter_i2c_init().
 * @return ESP_OK, ESP_ERR_INVALID_ARG for a null pointer or a device that was not initialized, or the error of the
 *         ESP-IDF driver.
 */
esp_err_t adapter_i2c_deinit(adapter_i2c_t *dev);

/**
 * @brief One I2C transaction: write, read, or write then read with a repeated start.
 * @param[in]  context   Pointer to an initialized adapter_i2c_t.
 * @param[in]  tx        Bytes to send (may be NULL when tx_length is 0).
 * @param[in]  tx_length Number of bytes to send.
 * @param[out] rx        Buffer for the bytes to read (may be NULL when rx_length is 0).
 * @param[in]  rx_length Number of bytes to read.
 * @return ADAPTER_BUS_OK only if every byte was transferred; otherwise an ADAPTER_BUS_ERR_* value.
 */
int adapter_i2c_transfer(void *context, const uint8_t *tx, size_t tx_length, uint8_t *rx, size_t rx_length);

/**
 * @brief Creates one SPI device on a bus that the application initialized.
 * @param[out] dev      Device to initialize; written only on success.
 * @param[in]  host     SPI host of the bus.
 * @param[in]  cs_pin   GPIO of the chip select, driven by the SPI driver.
 * @param[in]  mode     SPI mode, from 0 to 3.
 * @param[in]  clock_hz Clock of the device, in Hz; use the fastest the chip and the bus accept.
 * @return ESP_OK, ESP_ERR_INVALID_ARG for a null pointer, a mode above 3 or a zero clock, or the error of the
 *         ESP-IDF driver.
 */
esp_err_t adapter_spi_init(adapter_spi_t *dev, spi_host_device_t host, gpio_num_t cs_pin, uint8_t mode,
                           uint32_t clock_hz);

/**
 * @brief Removes the SPI device from the bus and clears dev. The bus stays.
 * @param[in,out] dev Device created by adapter_spi_init().
 * @return ESP_OK, ESP_ERR_INVALID_ARG for a null pointer or a device that was not initialized, or the error of the
 *         ESP-IDF driver.
 */
esp_err_t adapter_spi_deinit(adapter_spi_t *dev);

/**
 * @brief One SPI transaction: sends the tx bytes, then reads rx_length bytes, with the chip select active in the
 *        whole call.
 * @param[in]  context   Pointer to an initialized adapter_spi_t.
 * @param[in]  tx        Bytes to send (may be NULL when tx_length is 0).
 * @param[in]  tx_length Number of bytes to send.
 * @param[out] rx        Buffer for the bytes to read (may be NULL when rx_length is 0).
 * @param[in]  rx_length Number of bytes to read.
 * @return ADAPTER_BUS_OK only if every byte was transferred; otherwise an ADAPTER_BUS_ERR_* value.
 */
int adapter_spi_transfer(void *context, const uint8_t *tx, size_t tx_length, uint8_t *rx, size_t rx_length);

#ifdef __cplusplus
}
#endif

#endif /* ADAPTER_H */
