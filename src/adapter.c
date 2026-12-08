/*******************************************************************************
 * @file   adapter.c
 * @brief  Delay and clock of the ESP-IDF adapter.
 *
 * Implementation notes: vTaskDelay() returns after at least n-1 ticks, because the call happens somewhere inside a
 * tick, so the delay adds one tick to the rounded-up count to wait at least the time asked.
 *
 * @author Fabiano Bozzi D'Acunti
 * @copyright SPDX-License-Identifier: MIT
 ******************************************************************************/

/* *****************************************************************************
 * Includes
 ******************************************************************************/
#include "adapter.h"

#include <stdint.h>

#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

/* *****************************************************************************
 * Private Macros
 ******************************************************************************/

/** @brief Milliseconds in one second, for the conversion to ticks. */
#define ADAPTER_MS_PER_SECOND (1000U)

/* *****************************************************************************
 * Public Functions
 ******************************************************************************/

void adapter_delay_ms(uint32_t ms)
{
    if (ms == 0U) {
        taskYIELD();
        return;
    }

    /* Round the count of ticks up, then add the tick that vTaskDelay() may spend before the first tick boundary. */
    uint64_t ticks = (((uint64_t)ms * configTICK_RATE_HZ) + (ADAPTER_MS_PER_SECOND - 1U)) / ADAPTER_MS_PER_SECOND;

    ticks += 1U;
    if (ticks >= (uint64_t)portMAX_DELAY) {
        ticks = (uint64_t)portMAX_DELAY - 1U;
    }
    vTaskDelay((TickType_t)ticks);
}

uint64_t adapter_now_us(void)
{
    /* esp_timer_get_time() counts from the start, never goes back and is never negative. */
    return (uint64_t)esp_timer_get_time();
}
