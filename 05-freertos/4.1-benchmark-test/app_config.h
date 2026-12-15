#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>
#include <stdbool.h>
/* UART2 CONFIGURATION */

// select active mode for the project
#define TARGET_UART_MODE UART_MODE_TX_ONLY

// ring buffer size
#define UART_RX_RING_BUFFER_SIZE 1024U

#define UART_TX_BUFFER_SIZE 512U

// priorities
#define PRIORITY_RECEIVER_TASK 3U
#define PRIORITY_SENDER_TASK 2U
// must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
#define SOFTWARE_IRQ_PRIORITY 5U

#define STACK_TASK_DEPTH 256U

// notify indices
#define CMD_NOTIFY_INDEX 1U
#define BLINK_NOTIFY_INDEX 1U
#define SENSOR_NOTIFY_INDEX 1U

// task notification bits
#define CMD_NOTIFY_LINE 0x01U
#define CMD_NOTIFY_OVERFLOW 0x02U

#define CMD_MAX_TOKENS 4U

typedef enum
{
    LOG_COMMAND_ID = 0,
    LOG_BLINK_ID,
    LOG_SENSOR_ID,
    LOG_CAN_ID,
    LOG_ID_COUNT
} Log_ID;

#define LOG_APP_IDS_DEFINED 1U

#define RESULTS_ARRAY_LENGTH 1000U

#endif // APP_CONFIG_H