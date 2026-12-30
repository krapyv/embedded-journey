#include "core_cm4.h"
#include "stm32f411.h"
#include "FreeRTOS.h"
#include "app_config.h"
#include "uart.h"
#include "mcp2515.h"
#include "i2c.h"
#include "log.h"
#include "bmp280.h"
#include "iwdg.h"
#include "led.h"
#include "parse.h"
#include "cmd_tokenizer.h"
#include "queue.h"
#include "task.h"
#include "semphr.h"
#include "event_groups.h"
#include "timers.h"
#include <stdio.h>
#include <string.h>
#include <limits.h>

static LED_HandleTypeDef ledHandlePC13 = {
    .pin = 13,
    .rcc_bit = 2,
    .moder_reg = &(GPIOC->MODER),
    .bsrr_reg = &(GPIOC->BSRR),
    .rcc_clk_reg = &(RCC->AHB1ENR)};

I2C_HandleTypeDef hi2c;
static BMP280_HandleTypeDef hbmp;

volatile uint8_t can_bus_off = 0;
volatile uint8_t can_intf_stuck = 0;

static QueueHandle_t sensorQueue;

// overflow hook
volatile TaskHandle_t vAppSOH_TaskHandle;
volatile char vAppSOH_TaskName[configMAX_TASK_NAME_LEN];

/* static sensor queue */
static StaticQueue_t xSensorStaticQueue;

// the array to use as the queue's storage area: queue_length * item_size -> 1 * 16 = 16
static uint8_t ucSensorQueueStorageArea[SENSOR_QUEUE_LENGTH * SENSOR_QUEUE_ITEM_SIZE];

/* command task */
// structure that will hold the TCB of the task
static StaticTask_t xCommandTaskBuffer;

// buffer that the task will use as its stack
static StackType_t xCommandStack[COMMAND_TASK_STACK_DEPTH];

/* sensor task */
// structure that will hold the TCB of the task
static StaticTask_t xSensorTaskBuffer;

// buffer that the task will use as its stack
static StackType_t xSensorStack[SENSOR_TASK_STACK_DEPTH];

/* can tx task */
static StaticTask_t xCanTxTaskBuffer;
static StackType_t xCanTxStack[CAN_TX_TASK_STACK_DEPTH];

/* fast task */
static StaticTask_t xFastTaskBuffer;
static StackType_t xFastStack[FAST_TASK_STACK_DEPTH];

/* supervisor task */
static StaticTask_t xSupervisorTaskBuffer;
static StackType_t xSupervisorStack[SUPERVISOR_TASK_STACK_DEPTH];

/* monitor task */
static StaticTask_t xMonitorTaskBuffer;
static StackType_t xMonitorStack[MONITOR_TASK_STACK_DEPTH];
static TaskStatus_t xMonitorTaskStatusArr[MONITOR_MAX_TASKS];

#if PROJECT_EXECUTION_MODE == PROJECT_EXECUTION_FAULT
static StaticTask_t xTestFaultTaskBuffer;
static TaskHandle_t xTestFaultHandle;

static FAULT_INJECTION_Struct_t fault_injection_struct;
#endif

// SPI mutex
static SemaphoreHandle_t xSPISemaphoreHandle;
static StaticSemaphore_t xSPISemaphoreBuffer;

// task handle
static TaskHandle_t xCommandHandle;
static TaskHandle_t xFastHandle;
static TaskHandle_t xSensorHandle;
static TaskHandle_t xCanTxHandle;
static TaskHandle_t xSupervisorHandle;
static TaskHandle_t xMonitorHandle;

static uint32_t bad_cmd_lines = 0;
static uint32_t lines_handled = 0;
static volatile uint32_t rx_bytes = 0;
static volatile uint32_t ring_buffer_full = 0;

/* check-in event group */
// variable to hold the handle of the created event group
static EventGroupHandle_t xCheckInEventGroupHandle;
// variable to hold the data associated with the created event group
static StaticEventGroup_t xCreatedCheckInEventGroup;

// DWT variables and overrun counters
static uint32_t fast_period_max = 0;
static uint32_t fast_period_min = UINT32_MAX;
static uint32_t fast_overrun_counter = 0;

static uint32_t can_tx_period_max = 0;
static uint32_t can_tx_period_min = UINT32_MAX;
static uint32_t can_tx_overrun_counter = 0;

static uint32_t sensor_period_max = 0;
static uint32_t sensor_period_min = UINT32_MAX;
static uint32_t sensor_overrun_counter = 0;

static uint32_t spi_timeout_counter = 0;

// IWDG variables
static uint32_t reset_snapshot = 0;

// software heartbeat timer
static TimerHandle_t xHeartbeatTimerHandle;
static StaticTimer_t xHeartbeatBuffer;
static const TickType_t xHeartbeatTimerPeriod = pdMS_TO_TICKS(HEARTBEAT_PERIOD_MS);

// forward declaration
static CMD_Status_t help_handler(uint8_t argc, char *argv[]);
static CMD_Status_t rate_handler(uint8_t argc, char *argv[]);
static CMD_Status_t stats_handler(uint8_t argc, char *argv[]);

// lookup table
static const CMD_Entry_t cmd_table[] = {
    {"help", help_handler, 0U, 0U, "lists all available commands"},
    {"rate", rate_handler, 1U, 1U, "<period_ms> - changes the sensor's period"},
    {"stats", stats_handler, 0U, 0U, "- prints min/max CYCCNT, RX/line/error counters"}};

static CMD_Status_t help_handler(uint8_t argc, char *argv[])
{
    // help does not have any arguments
    configASSERT(argc == 0);
    (void)argv;

    // lock timeout already counted in drop[] by log_lock
    if (log_lock(LOG_COMMAND_ID) == pdTRUE)
    {
        uint8_t table_size = sizeof(cmd_table) / sizeof(cmd_table[0]);

        for (uint8_t i = 0; i < table_size; i++)
        {
            const CMD_Entry_t *entry = &cmd_table[i];
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "%s  %s\n", entry->name, entry->help);
        }
        log_unlock();
    }

    return CMD_OK;
}

static CMD_Status_t rate_handler(uint8_t argc, char *argv[])
{
    configASSERT(argc == 1);

    uint32_t new_rate_val = 0;

    bool parse_result = parse_u32(argv[0], (uint32_t)SENSOR_MS_MIN, (uint32_t)SENSOR_MS_MAX, &new_rate_val);

    if (!parse_result)
    {
        return CMD_BAD_ARGS;
    }

    (void)xTaskNotifyIndexed(xSensorHandle, SENSOR_NOTIFY_INDEX, new_rate_val, eSetValueWithOverwrite);

    return CMD_OK;
}

static CMD_Status_t stats_handler(uint8_t argc, char *argv[])
{
    configASSERT(argc == 0);
    (void)argv;

    if (log_lock((uint8_t)LOG_COMMAND_ID) == pdTRUE)
    {
        log_printf_locked((uint8_t)LOG_COMMAND_ID, "RX bytes: %lu\n", rx_bytes);
        log_printf_locked((uint8_t)LOG_COMMAND_ID, "Lines handled: %lu\n", lines_handled);
        log_printf_locked((uint8_t)LOG_COMMAND_ID, "Overrun count: %lu\n", usart2_get_ore_count());
        log_printf_locked((uint8_t)LOG_COMMAND_ID, "Frame-error count: %lu\n", usart2_get_fe_count());
        log_printf_locked((uint8_t)LOG_COMMAND_ID, "Ring-buffer-full count: %lu\n", ring_buffer_full);
        log_printf_locked((uint8_t)LOG_COMMAND_ID, "Bad-line count: %lu\n", bad_cmd_lines);
        if ((fast_period_max == 0) || (fast_period_min == UINT32_MAX))
        {
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "No fast samples yet\n");
        }
        else
        {
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "Fast period min: %lu\n", fast_period_min);
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "Fast period max: %lu\n", fast_period_max);
        }
        log_printf_locked((uint8_t)LOG_COMMAND_ID, "Fast overrun: %lu\n", fast_overrun_counter);

        if ((can_tx_period_max == 0) || (can_tx_period_min == UINT32_MAX))
        {
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "No CAN TX samples yet\n");
        }
        else
        {
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "CAN TX period min: %lu\n", can_tx_period_min);
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "CAN TX period max: %lu\n", can_tx_period_max);
        }
        log_printf_locked((uint8_t)LOG_COMMAND_ID, "CAN TX overrun: %lu\n", can_tx_overrun_counter);

        if ((sensor_period_max == 0) || (sensor_period_min == UINT32_MAX))
        {
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "No sensor samples yet\n");
        }
        else
        {
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "Sensor period min: %lu\n", sensor_period_min);
            log_printf_locked((uint8_t)LOG_COMMAND_ID, "Sensor period max: %lu\n", sensor_period_max);
        }
        log_printf_locked((uint8_t)LOG_COMMAND_ID, "Sensor overrun: %lu\n", sensor_overrun_counter);

        log_unlock();

        xTaskNotifyIndexed(xFastHandle, FAST_RESET_NOTIFY_INDEX, 0, eNoAction);
        xTaskNotifyIndexed(xCanTxHandle, CAN_TX_RESET_NOTIFY_INDEX, 0, eNoAction);
        xTaskNotifyIndexed(xSensorHandle, SENSOR_RESET_NOTIFY_INDEX, 0, eNoAction);
    }

    return CMD_OK;
}

void custom_usart2_isr_hook(bool stored, uint8_t byte)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED)
    {
        return;
    }

    BaseType_t woken = pdFALSE;
    static bool current_discarded = false;

    rx_bytes++;
    if (!stored)
    {
        // overflow
        ring_buffer_full++;

        if (!current_discarded)
        {
            current_discarded = true;
        }

        // xTaskNotifyIndexedFromISR(xCommandHandle, CMD_NOTIFY_INDEX, CMD_NOTIFY_OVERFLOW, eSetBits, &woken);
    }

    if ((byte == '\n') || (byte == '\r'))
    {
        if (current_discarded)
        {
            xTaskNotifyIndexedFromISR(xCommandHandle, CMD_NOTIFY_INDEX, CMD_NOTIFY_OVERFLOW, eSetBits, &woken);
            current_discarded = false;
        }
        else
        {
            xTaskNotifyIndexedFromISR(xCommandHandle, CMD_NOTIFY_INDEX, CMD_NOTIFY_LINE, eSetBits, &woken);
        }
    }

    portYIELD_FROM_ISR(woken);
}

static void cmd_err_output(const char *output)
{
    log_printf((uint8_t)LOG_COMMAND_ID, "%s\n", output);
}

static void cmd_process_line(char *line)
{
    char *tokens[CMD_MAX_TOKENS];
    uint8_t found_tokens = 0;

    CMD_Tokenizer_Status tokenizer_res = cmd_tokenizer(line, tokens, CMD_MAX_TOKENS, &found_tokens);

    if (found_tokens == 0)
    {
        return;
    }

    lines_handled++;

    if (tokenizer_res == CMD_TOKENIZER_TOKEN_OVERFLOW)
    {
        cmd_err_output("ERR args");
        return;
    }

    uint8_t table_size = sizeof(cmd_table) / sizeof(cmd_table[0]);

    const CMD_Entry_t *entry = NULL;
    for (uint8_t i = 0; i < table_size; i++)
    {
        int cmp_res = strcmp(tokens[0], cmd_table[i].name);

        if (cmp_res == 0)
        {
            entry = &cmd_table[i];
            break;
        }
    }

    if (entry == NULL)
    {
        cmd_err_output("ERR unknown");
        return;
    }

    uint8_t legit_args = found_tokens - 1;
    if ((legit_args < entry->min_args) || (legit_args > entry->max_args))
    {
        cmd_err_output("ERR args");
        return;
    }

    if (entry->handler(legit_args, &tokens[1]) != CMD_OK)
    {
        cmd_err_output("ERR args");
    }

    return;
}

void vCommandTask(void *pvParameters)
{
    (void)pvParameters;

    uint32_t notification_val;

    // command buffer
    static char command_buffer[CMD_LINE_BUFFER];

    uint8_t buffer_idx = 0;

    bool line_too_long = false;

    for (;;)
    {
        xTaskNotifyWaitIndexed(CMD_NOTIFY_INDEX, 0, CMD_NOTIFY_LINE | CMD_NOTIFY_OVERFLOW, &notification_val, portMAX_DELAY);

        // process events
        if ((notification_val & CMD_NOTIFY_OVERFLOW) != 0)
        {
            uint32_t n = usart2_rx_used_space();

            for (uint32_t i = 0; i < n; i++)
            {
                uint8_t byte;
                (void)usart2_rx_pop(&byte);
                (void)byte;
            }
            log_printf((uint8_t)LOG_COMMAND_ID, "%s\n", "ERR too long");
            bad_cmd_lines++;

            buffer_idx = 0;
            line_too_long = false;
        }
        if ((notification_val & CMD_NOTIFY_LINE) != 0)
        {
            uint8_t cmd_byte;

            for (;;)
            {
                bool pop_result = usart2_rx_pop(&cmd_byte);

                if (!pop_result)
                {
                    break;
                }

                if ((cmd_byte == '\n') || (cmd_byte == '\r'))
                {
                    if (line_too_long)
                    {
                        log_printf((uint8_t)LOG_COMMAND_ID, "ERR too long\n");
                    }
                    else
                    {
                        if (buffer_idx != 0)
                        {
                            command_buffer[buffer_idx] = '\0';
                            cmd_process_line(command_buffer);
                        }
                    }
                    buffer_idx = 0;
                    line_too_long = false;
                    continue;
                }

                if (line_too_long)
                {
                    continue;
                }

                if (buffer_idx == (CMD_LINE_BUFFER - 1))
                {
                    line_too_long = true;
                    bad_cmd_lines++;
                    continue;
                }

                command_buffer[buffer_idx++] = (char)cmd_byte;
            }
        }
    }
}

void vCanTxTask(void *pvParameters)
{
    (void)pvParameters;

    const TickType_t xAbortPeriod = pdMS_TO_TICKS(2);
    const TickType_t xDelayPeriod = pdMS_TO_TICKS(500);

    TickType_t pxPreviousDelayWakeTime;

    SensorReading_t current_reading;
    SensorReading_t prev_reading = {.seq = 0, .temp = 0, .press = 0, .tick = 0};
    bool is_prev_reading = false;
    bool frame_is_pending = false;
    uint8_t read_status = 0;

    CAN_TX_Status_t frame_status;

    bool isConfigurationFailed = false;
    bool isLinkDead = false;
    bool abort_requested = false;

    MCP_Configure_t configure_res = mcp2515_configure(CAN_CNF1, CAN_CNF2, CAN_CNF3);

    BaseType_t spi_give_result;

    uint8_t alive_counter = 0;

    bool was_first_sample = false;
    uint32_t period_current = 0;
    uint32_t period_previous = 0;
    uint32_t period = 0;

    if (configure_res == MCP_CONFIGURE_ERROR)
    {
        // log it and keep logging each period, without touching the MCP2515
        isConfigurationFailed = true;
    }
    else
    {
        // pack a new frame
        uint8_t boot_DLC = 0x01;
        MCP_RTS_locations_t boot_location = MCP_RTS_TXB1;

        uint16_t boot_id = 0x101; // 11 bits; 11-0, 15-12 are unused
        uint8_t boot_id_sidh = boot_id >> 3;
        uint8_t boot_id_sidl = (boot_id & 0x7) << 5;

        // the CAN boot frame
        uint8_t boot_payload[6] = {boot_id_sidh, boot_id_sidl, 0x00, 0x00, boot_DLC, (uint8_t)(reset_snapshot >> 24U)};
        mcp2515_load_tx_buffer(MCP_Load_TXB1SIDH, boot_payload, 6U);
        mcp2515_rts(&boot_location, 1U);
    }

    pxPreviousDelayWakeTime = xTaskGetTickCount();
    for (;;)
    {
        BaseType_t delay_res = xTaskDelayUntil(&pxPreviousDelayWakeTime, xDelayPeriod);

        if (delay_res == pdFALSE)
        {
            can_tx_overrun_counter++;
        }

        if (was_first_sample)
        {
            period_previous = period_current;
        }
        period_current = DWT->CYCCNT;

        BaseType_t reset_notify_res = xTaskNotifyWaitIndexed(CAN_TX_RESET_NOTIFY_INDEX, 0U, 0U, NULL, 0U);

        if (reset_notify_res == pdTRUE)
        {
            can_tx_period_min = UINT32_MAX;
            can_tx_period_max = 0;
        }

        if (was_first_sample)
        {
            period = period_current - period_previous;

            if (period < can_tx_period_min)
            {
                can_tx_period_min = period;
            }

            if (period > can_tx_period_max)
            {
                can_tx_period_max = period;
            }
        }

        if (!was_first_sample)
        {
            was_first_sample = true;
        }

        BaseType_t queue_receive_value = xQueueReceive(sensorQueue, &current_reading, 0U);

        if (isConfigurationFailed)
        {
            log_printf((uint8_t)LOG_CAN_ID, "CAN TX config fail\n");
        }
        else
        {

            if (frame_is_pending)
            {
                uint8_t read_status_counter = 0;
                for (;;)
                {
                    if (xSemaphoreTake(xSPISemaphoreHandle, pdMS_TO_TICKS(SPI_TAKE_TIMEOUT_MS)) == pdTRUE)
                    {

                        // read status: bit 0 - RX0IF, 1 - RX1IF, 2 - TXREQ TXB0, 3 - TX0IF, 4 - TXREQ TXB1, 5 - TX1IF, 6 - TXREQ TXB2, 7 - TX2IF
                        mcp2515_read_status(&read_status, 1U);
                        read_status_counter++;

                        // try max 4 times
                        // if no, the SPI link died and something else has happened
                        if (read_status_counter < 5)
                        {

                            // isolate the TXREQ TXB0
                            // if TXREQ TXB0 is set - abort, wait <= 2ms (blocking), log TX_ERROR with EFLG and the previous seq
                            if (read_status & (1U << 2U))
                            {
                                bool first_abort = !abort_requested;

                                // abort the frame means clear TXREQ
                                // TXBnCTRL: TXREQ bit 3
                                // mask: 0000 1000 = 2^3 = 0x8 - only the bit 3 changes
                                // data byte: 0000 0000 = 0x0 - the bit 3 changes to 0
                                mcp2515_bit_modify(TXB0CTRL, 0x8, 0x0);
                                abort_requested = true;

                                spi_give_result = xSemaphoreGive(xSPISemaphoreHandle);
                                configASSERT(spi_give_result);

                                // blocking
                                vTaskDelay(xAbortPeriod);

                                if (xSemaphoreTake(xSPISemaphoreHandle, pdMS_TO_TICKS(SPI_TAKE_TIMEOUT_MS)) == pdTRUE)
                                {
                                    uint8_t eflg_val = 0;

                                    mcp2515_read(EFLG, &eflg_val, 1U);

                                    spi_give_result = xSemaphoreGive(xSPISemaphoreHandle);
                                    configASSERT(spi_give_result);

                                    if (first_abort)
                                    {
                                        log_printf((uint8_t)LOG_CAN_ID, "CAN TX error, EFLG = 0x%02X, seq = %lu\n", (unsigned int)eflg_val, prev_reading.seq);
                                    }

                                    // if the TXREQ is still set, then block for another 2 ms and read the status again
                                }
                                else
                                {
                                    spi_timeout_counter++;
                                }
                                vTaskDelay(xAbortPeriod);
                            }
                            else
                            {
                                spi_give_result = xSemaphoreGive(xSPISemaphoreHandle);
                                configASSERT(spi_give_result);

                                // the abort_requested != 1 - no abort was needed, so the previous frame was sent
                                if (!abort_requested)
                                {
                                    log_printf((uint8_t)LOG_CAN_ID, "CAN TX ok, seq = %lu, temp = %ld, press = %lu, counter = %u, status = 0x%02X\n", prev_reading.seq, (int32_t)prev_reading.temp, prev_reading.press, (uint8_t)(alive_counter - 1), frame_status);
                                }
                                abort_requested = false;

                                // if TXREQ of TXB0 is not set, break the loop
                                break;
                            }
                        }
                        else
                        {
                            isLinkDead = true;
                            abort_requested = false;

                            spi_give_result = xSemaphoreGive(xSPISemaphoreHandle);
                            configASSERT(spi_give_result);

                            break;
                        }
                    }
                    else
                    {
                        abort_requested = false;
                        spi_timeout_counter++;
                        break;
                    }
                }

                frame_is_pending = false;
            }

            if (!isLinkDead)
            {

                // pack a new frame
                uint8_t DLC = 0x8;
                MCP_RTS_locations_t location = MCP_RTS_TXB0;

                uint16_t id = 0x100; // 11 bits; 11-0, 15-12 are unused
                uint8_t id_sidh = id >> 3;
                uint8_t id_sidl = (id & 0x7) << 5;

                int16_t narrowed_temp;

                uint8_t temp_part_15_8; // 15 14 13 12 11 10 9 8 - 8 bits
                uint8_t temp_part_7_0;  // 7 6 5 4 3 2 1 - 8 bits

                // since the pressure is uint32_t => it consists of 4 uint8_t bytes

                uint8_t press_part_31_24;
                uint8_t press_part_23_16;
                uint8_t press_part_15_8;
                uint8_t press_part_7_0;

                SensorReading_t used_reading;

                if (queue_receive_value == pdTRUE)
                {
                    frame_status = CAN_TX_FRESH;

                    used_reading = current_reading;
                }
                else
                {
                    // the mailbox is empty
                    if (is_prev_reading)
                    {
                        frame_status = CAN_TX_STALE;

                        used_reading = prev_reading;
                    }
                    else
                    {
                        // no previous reading

                        frame_status = CAN_TX_NO_DATA_YET;

                        used_reading.seq = 0;
                        used_reading.temp = 0;
                        used_reading.press = 0;
                        used_reading.tick = 0;
                    }
                }

                narrowed_temp = (int16_t)used_reading.temp;

                temp_part_15_8 = (uint8_t)(narrowed_temp >> 8);
                temp_part_7_0 = (uint8_t)(narrowed_temp >> 0);

                press_part_31_24 = (uint8_t)(used_reading.press >> 24);
                press_part_23_16 = (uint8_t)(used_reading.press >> 16);
                press_part_15_8 = (uint8_t)(used_reading.press >> 8);
                press_part_7_0 = (uint8_t)(used_reading.press >> 0);

                /* settings for both press and temp */

                // SIDH, SIDL, EID8 (zeroed out, don't care), EID0 (zeroed out, don't care), DLC, 8 data bytes

                uint8_t can_tx_payload[13] = {id_sidh, id_sidl, 0x00, 0x00, DLC, temp_part_15_8, temp_part_7_0, press_part_31_24, press_part_23_16, press_part_15_8, press_part_7_0, alive_counter, (uint8_t)frame_status};

                if (xSemaphoreTake(xSPISemaphoreHandle, pdMS_TO_TICKS(SPI_TAKE_TIMEOUT_MS)) == pdTRUE)
                {
                    alive_counter++;
                    mcp2515_load_tx_buffer(MCP_Load_TXB0SIDH, can_tx_payload, 13U);
                    mcp2515_rts(&location, 1U);

                    spi_give_result = xSemaphoreGive(xSPISemaphoreHandle);
                    configASSERT(spi_give_result);

                    // remember the reading as previous and set pending
                    if (queue_receive_value == pdTRUE)
                    {
                        prev_reading = current_reading;
                    }
                    if (!is_prev_reading && (queue_receive_value == pdTRUE))
                    {
                        is_prev_reading = true;
                    }
                    frame_is_pending = true;
                }
                else
                {
                    spi_timeout_counter++;
                }
            }
            else
            {
                log_printf((uint8_t)LOG_CAN_ID, "CAN TX dead\n");
            }
        }

        // set the check-in bit
        xEventGroupSetBits(xCheckInEventGroupHandle, (EventBits_t)CHECK_IN_CAN);
    }
}

void vSensorTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t xLastMainWakeTime, xLastSubWakeTime;
    TickType_t xMainPeriod = pdMS_TO_TICKS(SENSOR_TASK_PERIOD_MS);
    const TickType_t xSubPeriod = pdMS_TO_TICKS(2);

    BMP280_ProcessState_t process_res;

    uint32_t previous, current, period;

    bool is_first_sample = true;

    uint8_t isInitFailed = 0;

    // init loop
    xLastSubWakeTime = xTaskGetTickCount();

    for (;;)
    {
        I2C_Process();
        process_res = BMP280_Process(&hbmp);

        if ((process_res == BMP280_PROCESS_IDLE) || (process_res == BMP280_PROCESS_FAILED))
        {
            break;
        }
        xTaskDelayUntil(&xLastSubWakeTime, xSubPeriod);
    }

    if (process_res == BMP280_PROCESS_FAILED)
    {
        isInitFailed = 1;
    }

    xLastMainWakeTime = xTaskGetTickCount();

    uint32_t counter = 0;
    uint32_t sensor_notification_value = 0;

    // the loop that defines the task behavior
    for (;;)
    {
        process_res = BMP280_PROCESS_FAILED;

        BaseType_t wait_res = xTaskNotifyWaitIndexed(SENSOR_NOTIFY_INDEX, 0x00, ULONG_MAX, &sensor_notification_value, 0U);

        if (wait_res == pdTRUE)
        {
            xMainPeriod = pdMS_TO_TICKS(sensor_notification_value);
        }
        if (!isInitFailed)
        {

            BMP280_Status_t startMeasurement_res = BMP280_StartMeasurement(&hbmp);

            if (startMeasurement_res == BMP280_OK)

            {
                xLastSubWakeTime = xTaskGetTickCount();
                for (;;)
                {
                    I2C_Process();
                    process_res = BMP280_Process(&hbmp);

                    if ((process_res == BMP280_PROCESS_READY) || (process_res == BMP280_PROCESS_FAILED))
                    {
                        break;
                    }

                    xTaskDelayUntil(&xLastSubWakeTime, xSubPeriod);
                }
            }
        }

        if (process_res == BMP280_PROCESS_FAILED)
        {
            log_printf((uint8_t)LOG_SENSOR_ID, "BMP280 read failed, err = %lu\n", (uint32_t)hbmp.last_error_code);
        }
        else
        {
            SensorReading_t item = {
                .temp = hbmp.temp_value,
                .press = hbmp.press_value,
                .seq = counter,
                .tick = xTaskGetTickCount()};

            xQueueOverwrite(sensorQueue, &item);
            counter++;
        }

        // set the check-in bit
        xEventGroupSetBits(xCheckInEventGroupHandle, (EventBits_t)CHECK_IN_SENSOR);

        if (xTaskDelayUntil(&xLastMainWakeTime, xMainPeriod) == pdFALSE)
        {
            // resynchronization
            // xLastMainWakeTime set to the current tick count
            // the missed periods are then skipped instead of replayed, and the schedule continues from now
            xLastMainWakeTime = xTaskGetTickCount();
            sensor_overrun_counter++;
        }

        current = DWT->CYCCNT;

        BaseType_t reset_notify_res = xTaskNotifyWaitIndexed(SENSOR_RESET_NOTIFY_INDEX, 0U, 0U, NULL, 0U);

        if (reset_notify_res == pdTRUE)
        {
            sensor_period_min = UINT32_MAX;
            sensor_period_max = 0;
        }

        if (is_first_sample)
        {
            previous = current;
            is_first_sample = false;
            continue;
        }

        period = current - previous;
        previous = current;

        if (period < sensor_period_min)
        {
            sensor_period_min = period;
        }

        if (period > sensor_period_max)
        {
            sensor_period_max = period;
        }
    }
}

void vFastTask(void *pvParameters)
{
    (void)pvParameters;
    TickType_t xDelay = pdMS_TO_TICKS(FAST_TASK_DELAY_MS);
    TickType_t xLastWakeTime;
    BaseType_t xWasDelayed;
    uint32_t previous, current, period;

    bool is_first_sample = true;

    xLastWakeTime = xTaskGetTickCount();
    for (;;)
    {
        xWasDelayed = xTaskDelayUntil(&xLastWakeTime, xDelay);
        current = DWT->CYCCNT;
        if (xWasDelayed == pdFALSE)
        {
            fast_overrun_counter++;
        }

        BaseType_t reset_notify_res = xTaskNotifyWaitIndexed(FAST_RESET_NOTIFY_INDEX, 0U, 0U, NULL, 0U);

        if (reset_notify_res == pdTRUE)
        {
            fast_period_min = UINT32_MAX;
            fast_period_max = 0;
        }

        if (is_first_sample)
        {
            previous = current;
            is_first_sample = false;
            continue;
        }

        period = current - previous;
        previous = current;

        if (period < fast_period_min)
        {
            fast_period_min = period;
        }

        if (period > fast_period_max)
        {
            fast_period_max = period;
        }

        // set the check-in bit
        xEventGroupSetBits(xCheckInEventGroupHandle, (EventBits_t)CHECK_IN_FAST);
    }
}

void vSupervisorTask(void *pvParameters)
{
    (void)pvParameters;

    EventBits_t set_check_ins;
    bool is_allowed_to_feed = true;

    TickType_t xLastWakeTime;
    const TickType_t xDelay = pdMS_TO_TICKS(SUPERVISOR_DELAY_MS);

    xLastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        xTaskDelayUntil(&xLastWakeTime, xDelay);

        set_check_ins = xEventGroupClearBits(xCheckInEventGroupHandle, CHECK_IN_ORed); // 0xF to clear all 4 bits

        if (is_allowed_to_feed)
        {

            // all 4 bits were set before xEventGroupClearBits()
            if ((set_check_ins & CHECK_IN_ORed) == CHECK_IN_ORed)
            {
                // feed the IWDG
                IWDG_kick();
            }
            else
            {
                // at least one bit is missing

                is_allowed_to_feed = false;

                // the fast task check-in is missing
                if ((set_check_ins & CHECK_IN_FAST) == 0)
                {
                    log_printf((uint8_t)LOG_IWDG_ID, "%s\n", "Fast task CHECK-IN missing");
                }
                // the sensor task check-in is missing
                if ((set_check_ins & CHECK_IN_SENSOR) == 0)
                {
                    log_printf((uint8_t)LOG_IWDG_ID, "%s\n", "Sensor task CHECK-IN missing");
                }
                // the CAN TX check-in is missing
                if ((set_check_ins & CHECK_IN_CAN) == 0)
                {
                    log_printf((uint8_t)LOG_IWDG_ID, "%s\n", "CAN TX task CHECK-IN missing");
                }
                // the heartbeat check-in is missing
                if ((set_check_ins & CHECK_IN_HEARTBEAT) == 0)
                {
                    log_printf((uint8_t)LOG_IWDG_ID, "%s\n", "Heartbeat task CHECK-IN missing");
                }
            }
        }
    }
}

void vMonitorTask(void *pvParameters)
{
    (void)pvParameters;

    TickType_t xLastWakeTime;
    const TickType_t xDelay = pdMS_TO_TICKS(MONITOR_DELAY_MS); // 5 s
    static volatile UBaseType_t uxReturnSize = 0;

    volatile uint32_t systemState_start = 0;
    volatile uint32_t systemState_end = 0;
    volatile uint32_t systemState_dif = 0;

    xLastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        xTaskDelayUntil(&xLastWakeTime, xDelay);

        systemState_start = DWT->CYCCNT;
        uxReturnSize = uxTaskGetSystemState(xMonitorTaskStatusArr, MONITOR_MAX_TASKS, NULL);
        systemState_end = DWT->CYCCNT;

        systemState_dif = systemState_end - systemState_start;
        if (uxReturnSize == 0)
        {
            // error, uxReturnSize equals to 0 if the value passed in the uxArraySize parameter was too small
            log_printf((uint8_t)LOG_MONITOR_ID, "%s\n", "MONITOR: Error! Return size <= 0");
        }
        else
        {
            for (UBaseType_t i = 0; i < uxReturnSize; i++)
            {
                uint32_t stack_size = (xMonitorTaskStatusArr[i].pxEndOfStack - xMonitorTaskStatusArr[i].pxStackBase) + 1; // + 1 in words, the pointer subtraction already gives words
                uint32_t peak_used = stack_size - (uint32_t)(xMonitorTaskStatusArr[i].usStackHighWaterMark);
                uint32_t percentage = (peak_used * 100) / stack_size;

                if (percentage >= MONITOR_WARN_PERCENTAGE)
                {

                    log_printf((uint8_t)LOG_MONITOR_ID, "WARN | %s | allocated: %lu, min free: %lu, peak used: %lu (%lu%%)\n", xMonitorTaskStatusArr[i].pcTaskName, stack_size, xMonitorTaskStatusArr[i].usStackHighWaterMark, peak_used, percentage);
                }
                else
                {
                    log_printf((uint8_t)LOG_MONITOR_ID, "%s | allocated: %lu, min free: %lu, peak used: %lu (%lu%%)\n", xMonitorTaskStatusArr[i].pcTaskName, stack_size, xMonitorTaskStatusArr[i].usStackHighWaterMark, peak_used, percentage);
                }
            }
        }
    }
}

#if PROJECT_EXECUTION_MODE == PROJECT_EXECUTION_FAULT

__attribute__((noinline)) void test_fault_func(void)
{
    volatile uint8_t buf[FAULT_TASK_BUF_DEPTH];

#if PROJECT_EXECUTION_FAULT_MODE == PROJECT_EXECUTION_FAULT_1
    for (uint32_t i = 0; i < FAULT_TASK_BUF_DEPTH; i++)
    {
        buf[i] = FAULT_TASK_BUF_ELEMENT_FILL;
    }
#elif PROJECT_EXECUTION_FAULT_MODE == PROJECT_EXECUTION_FAULT_2
    for (uint32_t i = 0; i < FAULT_TASK_BUF_FILL_TEST_2; i++)
    {
        buf[i] = FAULT_TASK_BUF_ELEMENT_FILL;
    }
#endif
}

void vTestFaultTask(void *pvParameters)
{
    (void)pvParameters;

    TickType_t xLastWakeTime;
    const TickType_t xDelay = pdMS_TO_TICKS(FAULT_TASK_DELAY_MS); // 10 s

    xLastWakeTime = xTaskGetTickCount();

    for (;;)
    {
        xTaskDelayUntil(&xLastWakeTime, xDelay);

        test_fault_func();
    }
}
#endif

void vApplicationStackOverflowHook(TaskHandle_t xTask,
                                   char *pcTaskName)
{

    taskDISABLE_INTERRUPTS();

    vAppSOH_TaskHandle = xTask;

    uint8_t task_loop_i = 0;
    for (; task_loop_i < (configMAX_TASK_NAME_LEN - 1); task_loop_i++)
    {
        if (pcTaskName[task_loop_i] != '\0')
        {
            vAppSOH_TaskName[task_loop_i] = pcTaskName[task_loop_i];
        }
        else
        {
            break;
        }
    }
    // if the break executed - the task_loop_i element is null terminator
    // if the loop fully executed - there was no null terminator in the pcTaskName or the healthy name has a length of configMAX_TASK_NAME_LEN
    // in either way, task_loop_i element of the array should be a null terminator
    vAppSOH_TaskName[task_loop_i] = '\0';

    for (;;)
    {
    }
}

void vHeartbeatTimerCallback(TimerHandle_t xHeartbeatTimer)
{
    (void)xHeartbeatTimer;

    led_toggle_bsrr(&ledHandlePC13);

    // set the check-in bit
    xEventGroupSetBits(xCheckInEventGroupHandle, (EventBits_t)CHECK_IN_HEARTBEAT);
}

int main(void)
{
    SCB->CPACR = (0xFU << 20U);

    __DSB();
    __ISB();

    // globally enable the DWT features
    DCB->DEMCR |= (1UL << 24U);
    // enable CYCNT
    DWT->CTRL |= (1UL << 0U);

    // register the hook
    USART2_Register_Callback(custom_usart2_isr_hook);

    reset_snapshot = IWDG_reset_cause();

    const char *reset_most_specific_flag;

    // IWDGRSTF - Watchdog reset
    if (reset_snapshot & (1UL << 29U))
    {
        reset_most_specific_flag = "Watchdog reset\n";
    }
    // SFTRSTF - Software reset
    else if (reset_snapshot & (1UL << 28U))
    {
        reset_most_specific_flag = "Software reset\n";
    }
    // PORRSTF - Power-on
    else if (reset_snapshot & (1UL << 27U))
    {
        reset_most_specific_flag = "Power-on\n";
    }
    // PINRSTF - Reset button
    else if (reset_snapshot & (1UL << 26U))
    {
        reset_most_specific_flag = "Reset button\n";
    }
    else
    {
        reset_most_specific_flag = "Unknown reset\n";
    }

    // set the NVIC priority for USART
    // >= configMAX_SYSCALL_INTERRUPT_PRIORITY
    NVIC->IPR[38] = (USART_IRQ_PRIORITY << 4U);
    usart2_init();

    // disabe EXTI15_10
    // 40 / 32 = 1, 40 % 32 = 8
    NVIC->ICER[1] = (1UL << 8U);

    // BMP280
    // define and initialize structs
    hi2c.channel = I2C_CHANNEL_1;
    hi2c.scl_port = GPIOB;
    hi2c.scl_pin = 6;
    hi2c.sda_port = GPIOB;
    hi2c.sda_pin = 7;
    hi2c.state = I2C_STATE_IDLE;
    hi2c.sb_hits = 0;
    hi2c.stop_hits = 0;
    hi2c.start_pending_hits = 0;

    I2C_Init();
    spi_init(SPI_BR_8);

    BMP280_Ctrl_Meas_t meas = {
        .osrs_p = BMP280_OSRS_P_OVRSMP_1,
        .osrs_t = BMP280_OSRS_T_OVRSMP_1,
        .mode = BMP280_FORCED_MODE};

    log_init();

    led_init(&ledHandlePC13);

    // log_init();
    usart2_write_string(reset_most_specific_flag, -1);

    IWDG_Status_t iwdg_init_res = IWDG_init(IWDG_PRESCALER_64, 512U);
    configASSERT(iwdg_init_res == IWDG_OK);

    BMP280_Status_t configure_res = BMP280_Configure(&hbmp, &hi2c, BMP280_I2C_ADDR, meas);

    configASSERT(configure_res == BMP280_OK);

    sensorQueue = xQueueCreateStatic(SENSOR_QUEUE_LENGTH, SENSOR_QUEUE_ITEM_SIZE, ucSensorQueueStorageArea, &xSensorStaticQueue);
    configASSERT(sensorQueue);

    // SPI semaphore creation
    xSPISemaphoreHandle = xSemaphoreCreateMutexStatic(&xSPISemaphoreBuffer);
    configASSERT(xSPISemaphoreHandle);

    // create the event group
    xCheckInEventGroupHandle = xEventGroupCreateStatic(&xCreatedCheckInEventGroup);
    configASSERT(xCheckInEventGroupHandle);

    // tasks creation
    xSupervisorHandle = xTaskCreateStatic(vSupervisorTask, "SUPERVISOR_TASK", SUPERVISOR_TASK_STACK_DEPTH, NULL, PRIORITY_SUPERVISOR_TASK, xSupervisorStack, &xSupervisorTaskBuffer);
    configASSERT(xSupervisorHandle);

    xSensorHandle = xTaskCreateStatic(vSensorTask, "SENSOR_TASK", SENSOR_TASK_STACK_DEPTH, NULL, PRIORITY_SENSOR_TASK, xSensorStack, &xSensorTaskBuffer);
    configASSERT(xSensorHandle);

    xCanTxHandle = xTaskCreateStatic(vCanTxTask, "CAN_TX_TASK", CAN_TX_TASK_STACK_DEPTH, NULL, PRIORITY_CAN_TX_TASK, xCanTxStack, &xCanTxTaskBuffer);
    configASSERT(xCanTxHandle);

    xFastHandle = xTaskCreateStatic(vFastTask, "FAST_TASK", FAST_TASK_STACK_DEPTH, NULL, PRIORITY_FAST_TASK, xFastStack, &xFastTaskBuffer);
    configASSERT(xFastHandle);

    xCommandHandle = xTaskCreateStatic(vCommandTask, "COMMAND_TASK", COMMAND_TASK_STACK_DEPTH, NULL, PRIORITY_COMMAND_TASK, xCommandStack, &xCommandTaskBuffer);
    configASSERT(xCommandHandle);

    xMonitorHandle = xTaskCreateStatic(vMonitorTask, "MONITOR_TASK", MONITOR_TASK_STACK_DEPTH, NULL, PRIORITY_MONITOR_TASK, xMonitorStack, &xMonitorTaskBuffer);
    configASSERT(xMonitorHandle);

#if PROJECT_EXECUTION_MODE == PROJECT_EXECUTION_FAULT
    // fill the guard with 0x5A
    for (uint32_t i = 0; i < FAULT_TASK_GUARD_DEPTH; i++)
    {
        fault_injection_struct.guard[i] = FAULT_TASK_GUARD_ELEMENT_FILL;
    }

    xTestFaultHandle = xTaskCreateStatic(vTestFaultTask, "FAULT_TASK", STACK_FAULT_TASK_DEPTH, NULL, PRIORITY_FAULT_TASK, fault_injection_struct.victimStack, &xTestFaultTaskBuffer);
    configASSERT(xTestFaultHandle);
#endif

    xHeartbeatTimerHandle = xTimerCreateStatic("HEARTBEAT_TIMER", xHeartbeatTimerPeriod, pdTRUE, (void *)0, vHeartbeatTimerCallback, &xHeartbeatBuffer);
    configASSERT(xHeartbeatTimerHandle);

    // start the timer
    // the scheduler is not running yet, so the start command waits in the timer queue until the daemon runs for the first time
    BaseType_t heartbeat_start_result = xTimerStart(xHeartbeatTimerHandle, 0U);
    configASSERT(heartbeat_start_result);

    vTaskStartScheduler();

    for (;;)
    {
    }
}