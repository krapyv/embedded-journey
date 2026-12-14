#include "core_cm4.h"
#include "FreeRTOS.h"
#include "app_config.h"
#include "uart.h"
#include "mcp2515.h"
#include "i2c.h"
#include "log.h"
#include "bmp280.h"
#include "cmd_tokenizer.h"
#include "queue.h"
#include "task.h"
#include "semphr.h"
#include <stdio.h>
#include <string.h>

I2C_HandleTypeDef hi2c;
static BMP280_HandleTypeDef hbmp;

volatile uint8_t can_bus_off = 0;
volatile uint8_t can_intf_stuck = 0;

static bool isConfigurationFailed = false;

char *volatile vAppSOH_TaskName;

/* command task */
// structure that will hold the TCB of the task
static StaticTask_t xCommandTaskBuffer;

// buffer that the task will use as its stack
static StackType_t xCommandStack[STACK_TASK_DEPTH];

// task handle
static TaskHandle_t xCommandHandle;

static uint32_t bad_cmd_lines = 0;
static uint32_t lines_handled = 0;

// forward declaration
static CMD_Status_t help_handler(uint8_t argc, char *argv[]);

// lookup table
static const CMD_Entry_t cmd_table[] = {
    {"help", help_handler, 0U, 0U, "lists all available commands"}};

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

void custom_usart2_isr_hook(bool stored, uint8_t byte)
{
    if (xTaskGetSchedulerState() == taskSCHEDULER_NOT_STARTED)
    {
        return;
    }

    BaseType_t woken = pdFALSE;

    if (!stored)
    {
        // overflow
        xTaskNotifyIndexedFromISR(xCommandHandle, CMD_NOTIFY_INDEX, CMD_NOTIFY_OVERFLOW, eSetBits, &woken);
    }

    if ((byte == '\n') || (byte == '\r'))
    {
        xTaskNotifyIndexedFromISR(xCommandHandle, CMD_NOTIFY_INDEX, CMD_NOTIFY_LINE, eSetBits, &woken);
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
        if ((notification_val & CMD_NOTIFY_OVERFLOW) != 0)
        {
        }
    }
}

void vApplicationStackOverflowHook(TaskHandle_t xTask,
                                   char *pcTaskName)
{
    (void)xTask;

    taskDISABLE_INTERRUPTS();

    vAppSOH_TaskName = pcTaskName;

    for (;;)
    {
    }
}

int main(void)
{
    // register the hook
    USART2_Register_Callback(custom_usart2_isr_hook);

    // set the NVIC priority for USART
    // >= configMAX_SYSCALL_INTERRUPT_PRIORITY
    NVIC->IPR[38] = (USART_IRQ_PRIORITY << 4U);
    usart2_init();

    // disabe EXTI15_10
    // 40 / 32 = 1, 40 % 32 = 8
    NVIC->ICER[1] = (1UL << 8U);

    I2C_Init();
    spi_init(SPI_BR_8);

    log_init();

    // tasks creation
    xCommandHandle = xTaskCreateStatic(vCommandTask, "COMMAND_TASK", STACK_TASK_DEPTH, NULL, PRIORITY_COMMAND_TASK, xCommandStack, &xCommandTaskBuffer);
    configASSERT(xCommandHandle);

    vTaskStartScheduler();

    // MCP_Configure_t config_res = mcp2515_configure(CAN_CNF1, CAN_CNF2, CAN_CNF3);

    // if (config_res == MCP_CONFIGURE_ERROR)
    // {
    //     isConfigurationFailed = true;
    // }
    // else
    // {
    //     // set CANINTE to 0 (disable every interrupt bit)
    //     uint8_t caninte_val = 0x0;
    //     mcp2515_write(CANINTE, &caninte_val, 1U);
    // }

    for (;;)
    {
    }
}