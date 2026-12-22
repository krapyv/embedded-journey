#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include <stdint.h>
#include <stdbool.h>
#include "sensor_reading.h"
/* UART2 CONFIGURATION */

// select active mode for the project
#define TARGET_UART_MODE UART_MODE_TX_POLL_RX_IRQ

// ring buffer size
#define UART_RX_RING_BUFFER_SIZE 1024U

// sensor queue
#define SENSOR_QUEUE_LENGTH 1U
#define SENSOR_QUEUE_ITEM_SIZE sizeof(SensorReading_t)

#define SENSOR_TASK_PERIOD_MS 500U

#define UART_TX_BUFFER_SIZE 512U

#define CMD_LINE_BUFFER 64U

#define PRIORITY_LOW_PRIORITY_TASK 1U

#define SPI_TAKE_TIMEOUT_MS 200U

#define FAST_TASK_DELAY_MS 10U

// priorities
#define PRIORITY_FAST_TASK 4U
#define PRIORITY_SENSOR_TASK 3U
#define PRIORITY_CAN_TX_TASK 2U
#define PRIORITY_COMMAND_TASK 1U
// must be >= configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY
#define USART_IRQ_PRIORITY 5U

#define STACK_TASK_DEPTH 256U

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

/* LED task limits */
#define LED_HALF_MS_MIN 50U

// portMAX_DELAY causes the danger that a blink task never wakes up by itself
// 60 000 ms rules that out completely: it becomes 60 000 ticks, far from 0xFFFFFFFF
#define LED_HALF_MS_MAX 60000U

/*Sensor task limits*/
#define SENSOR_MS_MIN 60U

// 10 000 ms is a bench limit
// a real network would fix this value by agreement with the receivers
#define SENSOR_MS_MAX 10000U

typedef enum
{
    CAN_TX_FRESH = 0x00,
    CAN_TX_STALE,
    CAN_TX_NO_DATA_YET,
} CAN_TX_Status_t;

#endif // APP_CONFIG_H