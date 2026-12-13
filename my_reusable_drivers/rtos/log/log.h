#ifndef LOG_H
#define LOG_H

#include <stdint.h>
#include "FreeRTOS.h"

#ifdef USE_APP_CONFIG
#include "app_config.h"
#endif

#ifndef LOG_APP_IDS_DEFINED
#error "Define the Log_ID enum (ending in LOG_ID_COUNT) and LOG_APP_IDS_DEFINED in app_config.h"
#endif

#ifndef LOG_PRINTF_TAKE_TIMEOUT_MS
// derivation: longest block = stats
// 140 characters * 86.8 µs = 12.2 ms; x3 margin plus preemption, bounded by inheritance = 40 ms
// 55 ms covers it
#define LOG_PRINTF_TAKE_TIMEOUT_MS 55U
#endif

void log_init(void);
__attribute__((format(printf, 2, 3))) void log_printf(uint8_t id, const char *fmt, ...);
uint32_t log_drop_getter(uint8_t id);
__attribute__((format(printf, 2, 3))) void log_printf_locked(uint8_t id, const char *fmt, ...);
BaseType_t log_lock(uint8_t id);
void log_unlock(void);

#endif // LOG_H