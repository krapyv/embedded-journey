#include "core_cm4.h"
#include "FreeRTOS.h"
#include "app_config.h"
#include "uart.h"
#include "log.h"
#include "queue.h"
#include "task.h"
#include "semphr.h"
#include <stdio.h>

char *volatile vAppSOH_TaskName;

/* tasks */
static StaticTask_t xReceiverTaskBuffer;
static StackType_t xReceiverStack[STACK_TASK_DEPTH];

static StaticTask_t xSenderTaskBuffer;
static StackType_t xSenderStack[STACK_TASK_DEPTH];

/* task handles */
static TaskHandle_t xReceiverHandle;
static TaskHandle_t xSenderHandle;

// semaphore
static SemaphoreHandle_t xBinarySemaphoreHandle;
static StaticSemaphore_t xBinarySemaphoreBuffer;

static uint32_t result_array[RESULTS_ARRAY_LENGTH];

// DWT variables
volatile uint32_t t0;

void vReceiverTask(void *pxParameters)
{
    (void)pxParameters;

    for (;;)
    {
    }
}

void vSenderTask(void *pxParameters)
{
    (void)pxParameters;

    for (;;)
    {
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
    SCB->CPACR = (0xFU << 20U);

    __DSB();
    __ISB();

    // globally enable the DWT features
    DCB->DEMCR |= (1UL << 24U);
    // enable CYCNT
    DWT->CTRL |= (1UL << 0U);

    usart2_init();

    log_init();

    xReceiverHandle = xTaskCreateStatic(vReceiverTask, "RECEIVER_TASK", STACK_TASK_DEPTH, NULL, PRIORITY_RECEIVER_TASK, xReceiverStack, &xReceiverTaskBuffer);
    configASSERT(xReceiverHandle);

    xSenderHandle = xTaskCreateStatic(vSenderTask, "SENDER_TASK", STACK_TASK_DEPTH, NULL, PRIORITY_SENDER_TASK, xSenderStack, &xSenderTaskBuffer);
    configASSERT(xSenderHandle);

    xBinarySemaphoreHandle = xSemaphoreCreateBinaryStatic(&xBinarySemaphoreBuffer);
    configASSERT(xBinarySemaphoreHandle);

    vTaskStartScheduler();

    for (;;)
    {
    }
}