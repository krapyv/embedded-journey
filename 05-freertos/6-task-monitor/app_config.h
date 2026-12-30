#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>
#include <stdbool.h>
#include <FreeRTOS.h>
#include "sensor_reading.h"
/* UART2 CONFIGURATION */

// select active mode for the project
#define TARGET_UART_MODE UART_MODE_TX_POLL_RX_IRQ

// ring buffer size
#define UART_RX_RING_BUFFER_SIZE 1024U

#define PROJECT_EXECUTION_NORMAL 0U
#define PROJECT_EXECUTION_FAULT 1U

#define PROJECT_EXECUTION_MODE PROJECT_EXECUTION_NORMAL

#ifndef PROJECT_EXECUTION_MODE
#define PROJECT_EXECUTION_MODE PROJECT_EXECUTION_NORMAL
#endif

// fault-injection, Stack Management
#if PROJECT_EXECUTION_MODE == PROJECT_EXECUTION_FAULT
#define PRIORITY_FAULT_TASK 6U

#define PROJECT_EXECUTION_FAULT_1 1U
#define PROJECT_EXECUTION_FAULT_2 2U

#define PROJECT_EXECUTION_FAULT_MODE PROJECT_EXECUTION_FAULT_2

#ifndef PROJECT_EXECUTION_FAULT_MODE
#define PROJECT_EXECUTION_FAULT_MODE PROJECT_EXECUTION_FAULT_1
#endif

#define STACK_FAULT_TASK_DEPTH 128U
#define FAULT_TASK_GUARD_DEPTH 400U
#define FAULT_TASK_BUF_DEPTH 600U
#define FAULT_TASK_BUF_FILL_TEST_2 10U

#define FAULT_TASK_BUF_ELEMENT_FILL (uint8_t)0x11U
#define FAULT_TASK_GUARD_ELEMENT_FILL (uint8_t)0x5AU

#define FAULT_TASK_DELAY_MS 10000U

typedef struct
{
    volatile uint8_t guard[FAULT_TASK_GUARD_DEPTH];
    StackType_t victimStack[STACK_FAULT_TASK_DEPTH];
} FAULT_INJECTION_Struct_t;
#endif

// sensor queue
#define SENSOR_QUEUE_LENGTH 1U
#define SENSOR_QUEUE_ITEM_SIZE sizeof(SensorReading_t)

#define SENSOR_TASK_PERIOD_MS 100U

#define UART_TX_BUFFER_SIZE 512U

#define CMD_LINE_BUFFER 64U

#define PRIORITY_LOW_PRIORITY_TASK 1U

#define SPI_TAKE_TIMEOUT_MS 200U
#define FAST_TASK_DELAY_MS 10U
#define SUPERVISOR_DELAY_MS 570U
#define HEARTBEAT_PERIOD_MS 100U
#define MONITOR_DELAY_MS 5000U

#define MONITOR_WARN_PERCENTAGE 80U

// priorities
#define PRIORITY_SUPERVISOR_TASK 6U
#define PRIORITY_FAST_TASK 5U
#define PRIORITY_SENSOR_TASK 4U
#define PRIORITY_CAN_TX_TASK 3U
#define PRIORITY_COMMAND_TASK 2U
#define PRIORITY_MONITOR_TASK 1U
// must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
#define USART_IRQ_PRIORITY 6U

// stack sizes
#define MONITOR_TASK_STACK_DEPTH 192U
#define CAN_TX_TASK_STACK_DEPTH 192U
#define SENSOR_TASK_STACK_DEPTH 176U
#define COMMAND_TASK_STACK_DEPTH 176U
#define SUPERVISOR_TASK_STACK_DEPTH 160U
#define FAST_TASK_STACK_DEPTH 64U
#define STACK_TASK_DEPTH 256U

#if PROJECT_EXECUTION_MODE == PROJECT_EXECUTION_NORMAL
#define MONITOR_MAX_TASKS 8U
#elif PROJECT_EXECUTION_MODE == PROJECT_EXECUTION_FAULT
#define MONITOR_MAX_TASKS 9U
#endif

// notify indices
#define CMD_NOTIFY_INDEX 1U
#define FAST_RESET_NOTIFY_INDEX 1U
#define CAN_TX_RESET_NOTIFY_INDEX 1U
#define SENSOR_NOTIFY_INDEX 1U
#define SENSOR_RESET_NOTIFY_INDEX 2U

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
    LOG_IWDG_ID,
    LOG_MONITOR_ID,
    LOG_ID_COUNT
} Log_ID;

#define LOG_APP_IDS_DEFINED 1U

// event group
#define EVENT_GROUP_MCP_READY (1U << 1U)
#define EVENT_GROUP_MCP_FAILED (1U << 0U)
#define EVENT_GROUP_MCP_WAIT_MS 300

/* MCP2515 CONFIGURATION */
#define MCP_INTERRUPT_MODE MCP_INTERRUPTS_DISABLED

/* CNF values (CAN bit-timing layer) derived for 500 kbit/s */

// BRP[5:0] = 000000, SJW[1:0] = 00 = 1 Tq
// 0x00
#define CAN_CNF1 0x00
// BTLMODE = 1 (PS2 length set by PHSEG2 (CNF3), not auto-derived)
// SAM = 0 - single sample at sample point
// PHSEG1[2:0] = 010 = PS1 = 3 Tq
// PRSEG[2:0] = 001 = PropSeg = 2 Tq
// CNF2 = BITMODE | SAM | PHSEG1[2:0] | PRSEG[2:0]
// 0x91
#define CAN_CNF2 0x91
// PHSEG2[2:0] = 001 = 2 Tq
// 0x01
#define CAN_CNF3 0x01

// Put together, that's SyncSeg(1) + PropSeg(2) + PS1(3) + PS2(2) = 8 Tq per bit,
// with BRP=0 giving Tq = 2×Tosc= 250ns (at Fosc=8MHz)
// — so 8 Tq × 250ns = 2µs per bit = 500 kbit/s, and the sample point lands after
// SyncSeg+PropSeg+PS1 = 6 of the 8 Tq, i.e. 75% into the bit.

/* handler */
typedef enum
{
    CMD_OK = 0,
    CMD_BAD_ARGS
} CMD_Status_t;

// handler signature
typedef CMD_Status_t (*cmd_handler_t)(uint8_t argc, char *argv[]);

// entry struct
typedef struct
{
    const char *name;
    cmd_handler_t handler;
    uint8_t min_args;
    uint8_t max_args;
    const char *help;
} CMD_Entry_t;

/*Sensor task limits*/
#define SENSOR_MS_MIN 60U

// changed from 10000 to 500 in order to have the sensor period in the 570 ms window
#define SENSOR_MS_MAX 500U

/* fault handler limits */
#define FAULT_HANDLER_MIN 1U
#define FAULT_HANDLER_MAX 5U

typedef enum
{
    CAN_TX_FRESH = 0x00,
    CAN_TX_STALE,
    CAN_TX_NO_DATA_YET,
} CAN_TX_Status_t;

typedef enum
{
    CHECK_IN_FAST = (1U << 0U),
    CHECK_IN_SENSOR = (1U << 1U),
    CHECK_IN_CAN = (1U << 2U),
    CHECK_IN_HEARTBEAT = (1U << 3U),
} CHECK_IN_Bits_t;

#define CHECK_IN_ORed (CHECK_IN_FAST | CHECK_IN_SENSOR | CHECK_IN_CAN | CHECK_IN_HEARTBEAT)
#endif // APP_CONFIG_H