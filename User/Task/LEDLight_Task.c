#include "LEDLight_Task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"

#define PERIOD_MS 100U
#define TASK_PRIORITY 3U

static TaskHandle_t worker;

static void Led_Run(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;)
    {
        vTaskDelayUntil(&last, pdMS_TO_TICKS(PERIOD_MS));
    }
}

ResultT Led_Init(void)
{
    if (worker != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    return xTaskCreate(Led_Run, "Led", configMINIMAL_STACK_SIZE, NULL,
                       TASK_PRIORITY, &worker) == pdPASS
               ? RESULT_OK
               : RESULT_NO_MEMORY;
}
