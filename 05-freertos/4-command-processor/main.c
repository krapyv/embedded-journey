#include "core_cm4.h"
#include "FreeRTOS.h"
#include "app_config.h"
#include "uart.h"
#include "mcp2515.h"
#include "i2c.h"
#include "bmp280.h"
#include "queue.h"
#include "task.h"
#include "semphr.h"
#include <stdio.h>

I2C_HandleTypeDef hi2c;
static BMP280_HandleTypeDef hbmp;

volatile uint8_t can_bus_off = 0;
volatile uint8_t can_intf_stuck = 0;

static bool isConfigurationFailed = false;

char *volatile vAppSOH_TaskName;

void custom_usart2_isr_hook(bool stored, uint8_t byte) {}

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

    // vTaskStartScheduler();

    for (;;)
    {
    }
}