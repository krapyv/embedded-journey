#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>
#include <stdbool.h>
/* UART2 CONFIGURATION */

// select active mode for the project
#define TARGET_UART_MODE UART_MODE_TX_ONLY

// ring buffer size
#define UART_TX_BUFFER_SIZE 512U

// priorities
#define PRIORITY_RECEIVER_TASK 3U
#define PRIORITY_SENDER_TASK 2U
// must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
#define SOFTWARE_IRQ_PRIORITY 6U

#define STACK_TASK_DEPTH 256U

typedef enum
{
    LOG_SENDER_ID = 0,
    LOG_RECEIVER_ID,
    LOG_ID_COUNT
} Log_ID;

#define LOG_APP_IDS_DEFINED 1U

#define RESULTS_ARRAY_LENGTH 1000U

#define TASK_TASK_SEMAPHORE 1U
#define TASK_TASK_NOTIFICATION 2U
#define ISR_TASK_SEMAPHORE 3U
#define ISR_TASK_NOTIFICATION 4U

#define BENCH_CASE ISR_TASK_NOTIFICATION

#define INDEX_TO_WAIT_ON 1U

#endif // APP_CONFIG_H