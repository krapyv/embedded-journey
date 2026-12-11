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

char *volatile vAppSOH_TaskName;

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
}