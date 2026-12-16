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
static volatile uint32_t result_idx = 0;

// DWT variables
volatile uint32_t t0;
uint32_t cost_of_measurement = 0;

static uint32_t findMin(uint32_t arr[], uint32_t n)
{
    uint32_t min_val = arr[0];

    for (uint32_t i = 1; i < n; i++)
    {
        if (arr[i] < min_val)
        {
            min_val = arr[i];
        }
    }

    return min_val;
}

static uint32_t findMax(uint32_t arr[], uint32_t n)
{
    uint32_t max_val = arr[0];

    for (uint32_t i = 1; i < n; i++)
    {
        if (arr[i] > max_val)
        {
            max_val = arr[i];
        }
    }

    return max_val;
}

static uint32_t findAverage(uint32_t arr[], uint32_t n)
{
    uint32_t sum_val = 0;

    for (uint32_t i = 0; i < n; i++)
    {
        sum_val += arr[i];
    }

    return sum_val / n;
}

void EXTI4_IRQHandler(void)
{
    t0 = DWT->CYCCNT;

    BaseType_t xHigherPriorityTaskWoken = pdFALSE;
#if BENCH_CASE == ISR_TASK_SEMAPHORE
    xSemaphoreGiveFromISR(xBinarySemaphoreHandle, &xHigherPriorityTaskWoken);
#endif
#if BENCH_CASE == ISR_TASK_NOTIFICATION
    vTaskNotifyGiveIndexedFromISR(xReceiverHandle, INDEX_TO_WAIT_ON, &xHigherPriorityTaskWoken);
#endif

    portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
}

void vReceiverTask(void *pxParameters)
{
    (void)pxParameters;

    for (;;)
    {
#if (BENCH_CASE == TASK_TASK_SEMAPHORE) || (BENCH_CASE == ISR_TASK_SEMAPHORE)
        xSemaphoreTake(xBinarySemaphoreHandle, portMAX_DELAY);
#endif

#if (BENCH_CASE == TASK_TASK_NOTIFICATION) || (BENCH_CASE == ISR_TASK_NOTIFICATION)
        ulTaskNotifyTakeIndexed(INDEX_TO_WAIT_ON, pdTRUE, portMAX_DELAY);
#endif

        uint32_t t1 = DWT->CYCCNT;
        result_array[result_idx++] = t1 - t0 - cost_of_measurement;

        if (result_idx >= RESULTS_ARRAY_LENGTH)
        {
            vTaskSuspend(NULL); // this task is finished, stop it
        }
    }
}

void vSenderTask(void *pxParameters)
{
    (void)pxParameters;

#if (BENCH_CASE == ISR_TASK_SEMAPHORE) || (BENCH_CASE == ISR_TASK_NOTIFICATION)
    NVIC->IPR[10] = (SOFTWARE_IRQ_PRIORITY << 4U);

    // 10 / 32 = 0
    // 10 % 32 = 10
    NVIC->ISER[0] = (1UL << 10U);
#endif

    for (;;)
    {
#if (BENCH_CASE == TASK_TASK_SEMAPHORE) || (BENCH_CASE == TASK_TASK_NOTIFICATION)
        t0 = DWT->CYCCNT;
#endif

#if BENCH_CASE == TASK_TASK_SEMAPHORE

        xSemaphoreGive(xBinarySemaphoreHandle);
#endif
#if BENCH_CASE == TASK_TASK_NOTIFICATION
        xTaskNotifyGiveIndexed(xReceiverHandle, INDEX_TO_WAIT_ON);
#endif

// EXTI4, position 10
#if (BENCH_CASE == ISR_TASK_SEMAPHORE) || (BENCH_CASE == ISR_TASK_NOTIFICATION)

        NVIC->ISPR[0] = (1UL << 10U);
#endif

        vTaskDelay(1);

        if (result_idx >= 1000)
        {
            uint32_t min = findMin(result_array, RESULTS_ARRAY_LENGTH);
            uint32_t max = findMax(result_array, RESULTS_ARRAY_LENGTH);
            uint32_t average = findAverage(result_array, RESULTS_ARRAY_LENGTH);

            if (log_lock((uint8_t)LOG_SENDER_ID) == pdTRUE)
            {
                log_printf_locked((uint8_t)LOG_SENDER_ID, "MIN: %lu\n", min);
                log_printf_locked((uint8_t)LOG_SENDER_ID, "MAX: %lu\n", max);
                log_printf_locked((uint8_t)LOG_SENDER_ID, "AVERAGE: %lu\n", average);

                log_unlock();
            }

            vTaskSuspend(NULL); // this task is finished, stop it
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
    SCB->CPACR = (0xFU << 20U);

    __DSB();
    __ISB();

    // globally enable the DWT features
    DCB->DEMCR |= (1UL << 24U);
    // enable CYCNT
    DWT->CTRL |= (1UL << 0U);

    usart2_init();

    log_init();

    uint32_t minimal_cost_of_measurement = UINT32_MAX;
    for (uint32_t i = 0; i < 1000; i++)
    {
        uint32_t cost_start = DWT->CYCCNT;
        uint32_t cost_end = DWT->CYCCNT;

        if (minimal_cost_of_measurement > (cost_end - cost_start))
            minimal_cost_of_measurement = cost_end - cost_start;
    }

    cost_of_measurement = minimal_cost_of_measurement;

    xReceiverHandle = xTaskCreateStatic(vReceiverTask, "RECEIVER_TASK", STACK_TASK_DEPTH, NULL, PRIORITY_RECEIVER_TASK, xReceiverStack, &xReceiverTaskBuffer);
    configASSERT(xReceiverHandle);

    xSenderHandle = xTaskCreateStatic(vSenderTask, "SENDER_TASK", STACK_TASK_DEPTH, NULL, PRIORITY_SENDER_TASK, xSenderStack, &xSenderTaskBuffer);
    configASSERT(xSenderHandle);

#if (BENCH_CASE == TASK_TASK_SEMAPHORE) || (BENCH_CASE == ISR_TASK_SEMAPHORE)
    xBinarySemaphoreHandle = xSemaphoreCreateBinaryStatic(&xBinarySemaphoreBuffer);
    configASSERT(xBinarySemaphoreHandle);
#endif

    vTaskStartScheduler();

    for (;;)
    {
    }
}