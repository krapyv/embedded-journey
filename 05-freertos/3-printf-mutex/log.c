#include "core_cm4.h"
#include "FreeRTOS.h"
#include "FreeRTOSConfig.h"
#include "semphr.h"
#include "log.h"
#include "uart.h"
#include <stdint.h>
#include <stdarg.h>
#include <stdio.h>

static uint32_t drop[LOG_ID_COUNT];

static SemaphoreHandle_t xLogPrintfSemaphoreHandle;
static StaticSemaphore_t xLogPrintfSemaphoreBuffer;

static char buffer[128];

static uint32_t measured_mutex_wait_max = 0;
static uint32_t measured_mutex_wait_min = UINT32_MAX;

void log_init(void)
{
    xLogPrintfSemaphoreHandle = xSemaphoreCreateMutexStatic(&xLogPrintfSemaphoreBuffer);
    configASSERT(xLogPrintfSemaphoreHandle);
}

void log_printf(uint8_t id, const char *fmt, ...)
{
    configASSERT(id < LOG_ID_COUNT);

    uint32_t start = DWT->CYCCNT;
    BaseType_t take_result = xSemaphoreTake(xLogPrintfSemaphoreHandle, pdMS_TO_TICKS(LOG_PRINTF_TAKE_TIMEOUT_MS));
    uint32_t end = DWT->CYCCNT;
    if (take_result == pdTRUE)
    {
        va_list args; // declare the list

        va_start(args, fmt);
        int len = vsnprintf(buffer, sizeof(buffer), fmt, args);
        va_end(args);

        if (id == LOG_CAN_TX_ID)
        {
            uint32_t result = end - start;

            if (measured_mutex_wait_max < result)
            {
                measured_mutex_wait_max = result;
            }
            if (result < measured_mutex_wait_min)
            {
                measured_mutex_wait_min = result;
            }
        }

        if (len >= (int)sizeof(buffer))
        {
            len = sizeof(buffer) - 1;
        }

        if (len >= 0)
        {
            usart2_write_string(buffer, len);
        }
        else
        {
            drop[id]++;
        }

        BaseType_t give_res = xSemaphoreGive(xLogPrintfSemaphoreHandle);
        configASSERT(give_res);
    }
    else
    {
        drop[id]++;
    }
}

uint32_t log_drop_getter(uint8_t id)
{
    configASSERT(id < LOG_ID_COUNT);
    return drop[id];
}