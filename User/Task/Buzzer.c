#include "Buzzer.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "semphr.h"

#define BEEP_MS 100U
#define BUZZER_PORT GPIOC
#define BUZZER_PIN GPIO_PIN_8
#define BUZZER_PRIORITY 1U

static SemaphoreHandle_t signal;
static volatile BuzzerModeT current_mode = BUZZER_ENABLED;

static void Buzzer_Run(void *arg)
{
    (void)arg;
    for (;;)
    {
        if (xSemaphoreTake(signal, portMAX_DELAY) != pdTRUE)
        {
            continue;
        }
        taskENTER_CRITICAL();
        if (current_mode == BUZZER_ENABLED)
        {
            HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
        }
        taskEXIT_CRITICAL();
        vTaskDelay(pdMS_TO_TICKS(BEEP_MS));
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
    }
}

ResultT Buzzer_Init(void)
{
    if (signal != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    signal = xSemaphoreCreateBinary();
    if (signal == NULL)
    {
        return RESULT_NO_MEMORY;
    }
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
    if (xTaskCreate(Buzzer_Run, "BuzzerTask", configMINIMAL_STACK_SIZE, NULL,
                    BUZZER_PRIORITY, NULL) != pdPASS)
    {
        vSemaphoreDelete(signal);
        signal = NULL;
        return RESULT_NO_MEMORY;
    }
    return RESULT_OK;
}

ResultT Buzzer_Send(void)
{
    if (signal == NULL || current_mode != BUZZER_ENABLED || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    return xSemaphoreGive(signal) == pdPASS ? RESULT_OK : RESULT_BUSY;
}

ResultT Buzzer_SetEnabled(BuzzerModeT mode)
{
    if (mode != BUZZER_ENABLED && mode != BUZZER_DISABLED)
    {
        return RESULT_RANGE;
    }
    if (signal == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    current_mode = mode;
    if (mode == BUZZER_DISABLED)
    {
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
    }
    return RESULT_OK;
}
