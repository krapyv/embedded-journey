#ifndef LOG_H
#define LOG_H

#include <stdint.h>

typedef enum
{
    LOG_SENSOR_ID = 0,
    LOG_CAN_TX_ID,
    LOG_STATUS_ID,
    LOG_LOW_ID,
    LOG_ID_COUNT
} Log_ID;

#define LOG_PRINTF_TAKE_TIMEOUT_MS 55U

void log_init(void);
__attribute__((format(printf, 2, 3))) void log_printf(uint8_t id, const char *fmt, ...);
uint32_t log_drop_getter(uint8_t id);
__attribute__((format(printf, 2, 3))) void log_printf_locked(uint8_t id, const char *fmt, ...);
BaseType_t log_lock(uint8_t id);
void log_unlock(void);

#endif // LOG_H