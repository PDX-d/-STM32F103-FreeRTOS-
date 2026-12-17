#include "Key_Task.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "Keys/Key1.h"
#include "Keys/Key2.h"
#include "Keys/Key3.h"
#include "Keys/Key4.h"
#include "Keys/KeyDown.h"
#include "Keys/KeyUp.h"

#define PERIOD_MS 10U
#define TASK_PRIORITY 3U

static TaskHandle_t worker;

static void Keys_Run(void *arg)
{
    (void)arg;
    TickType_t last = xTaskGetTickCount();
    for (;;)
    {
        (void)Key1_Scan();
        (void)Key2_Scan();
        (void)Key3_Scan();
        (void)Key4_Scan();
        (void)KeyDown_Scan();
        (void)KeyUp_Scan();
        vTaskDelayUntil(&last, pdMS_TO_TICKS(PERIOD_MS));
    }
}

ResultT Keys_Init(void)
{
    if (worker != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    if (Key1_Init() != RESULT_OK)
    {
        return RESULT_STATE;
    }
    if (Key2_Init() != RESULT_OK)
    {
        return RESULT_STATE;
    }
    if (Key3_Init() != RESULT_OK)
    {
        return RESULT_STATE;
    }
    if (Key4_Init() != RESULT_OK)
    {
        return RESULT_STATE;
    }
    if (KeyDown_Init() != RESULT_OK)
    {
        return RESULT_STATE;
    }
    if (KeyUp_Init() != RESULT_OK)
    {
        return RESULT_STATE;
    }
    return xTaskCreate(Keys_Run, "Keys", configMINIMAL_STACK_SIZE, NULL,
                       TASK_PRIORITY, &worker) == pdPASS
               ? RESULT_OK
               : RESULT_NO_MEMORY;
}
