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

// holds the holder from the most recent timeout of any caller
static const char *log_printf_holder; // only valid while that task exists

static char buffer[128];

static void log_format_and_send(uint8_t id, const char *fmt, va_list args)
{

    int len = vsnprintf(buffer, sizeof(buffer), fmt, args);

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
}

void log_init(void)
{
    xLogPrintfSemaphoreHandle = xSemaphoreCreateMutexStatic(&xLogPrintfSemaphoreBuffer);
    configASSERT(xLogPrintfSemaphoreHandle);
}

void log_printf(uint8_t id, const char *fmt, ...)
{
    configASSERT(id < LOG_ID_COUNT);
    configASSERT(xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED);
    configASSERT(xPortIsInsideInterrupt() == pdFALSE);

    BaseType_t take_result = xSemaphoreTake(xLogPrintfSemaphoreHandle, pdMS_TO_TICKS(LOG_PRINTF_TAKE_TIMEOUT_MS));
    if (take_result == pdTRUE)
    {
        va_list args; // declare the list

        va_start(args, fmt);
        log_format_and_send(id, fmt, args);
        va_end(args);

        BaseType_t give_res = xSemaphoreGive(xLogPrintfSemaphoreHandle);
        configASSERT(give_res);
    }
    else
    {
        TaskHandle_t log_taskHandle = xSemaphoreGetMutexHolder(xLogPrintfSemaphoreHandle);
        if (log_taskHandle != NULL)
        {
            log_printf_holder = pcTaskGetName(log_taskHandle);
        }
        else
        {
            log_printf_holder = "none";
        }
        drop[id]++;
    }
}

uint32_t log_drop_getter(uint8_t id)
{
    configASSERT(id < LOG_ID_COUNT);
    return drop[id];
}

BaseType_t log_lock(uint8_t id)
{
    configASSERT(id < LOG_ID_COUNT);
    configASSERT(xTaskGetSchedulerState() != taskSCHEDULER_NOT_STARTED);
    configASSERT(xPortIsInsideInterrupt() == pdFALSE);

    BaseType_t take_result = xSemaphoreTake(xLogPrintfSemaphoreHandle, pdMS_TO_TICKS(LOG_PRINTF_TAKE_TIMEOUT_MS));

    if (take_result == pdFALSE)
    {
        drop[id]++;
    }

    return take_result;
}

void log_unlock(void)
{
    configASSERT(xPortIsInsideInterrupt() == pdFALSE);

    BaseType_t give_result = xSemaphoreGive(xLogPrintfSemaphoreHandle);
    configASSERT(give_result);
}

void log_printf_locked(uint8_t id, const char *fmt, ...)
{
    configASSERT(xPortIsInsideInterrupt() == pdFALSE);

    configASSERT(id < LOG_ID_COUNT);

    configASSERT(xSemaphoreGetMutexHolder(xLogPrintfSemaphoreHandle) == xTaskGetCurrentTaskHandle());

    va_list args; // declare the list

    va_start(args, fmt);
    log_format_and_send(id, fmt, args);
    va_end(args);
}