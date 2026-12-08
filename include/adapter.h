/*******************************************************************************
 * @file   adapter.h
 * @brief  ESP-IDF adapter for the portable sensor libraries: I2C and SPI transfer, delay and clock.
 *
 * The sensor libraries (C99, no platform headers) ask the platform for a bus transfer function and a delay. This
 * component is the ESP-IDF side of that contract: it implements the functions with the ESP-IDF drivers and gives
 * names and macros that fill the interfaces of any library in one line.
 *
 * @note   Only ESP-IDF v6.1 was used.
 * @note   No dynamic memory in this component. Transfer functions are for tasks, never for interrupts.
 *
 * @author Fabiano Bozzi D'Acunti
 * @copyright SPDX-License-Identifier: MIT
 ******************************************************************************/

#ifndef ADAPTER_H
#define ADAPTER_H

#ifdef __cplusplus
extern "C" {
#endif

/* *****************************************************************************
 * Includes
 ******************************************************************************/
#include <stdint.h>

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

#ifdef __cplusplus
}
#endif

#endif /* ADAPTER_H */
