#include "Buzzer.h"
#include "main.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#define BUZZER_PORT GPIOC
#define BUZZER_PIN GPIO_PIN_8
#define BUZZER_PRIORITY 1U
#define BUZZER_QUEUE_LEN 4U
#define BEEP_MS 100U

static QueueHandle_t buzzer_queue;
static volatile bool buzzer_enabled = true;

//蜂鸣器响一次
static void Buzzer_Beep(uint32_t duration_ms)
{
    //防止静音后又打开蜂鸣器
    taskENTER_CRITICAL();
    bool enabled = buzzer_enabled;
    if (enabled)
    {
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_SET);
    }
    taskEXIT_CRITICAL();

    if (enabled)
    {
        vTaskDelay(pdMS_TO_TICKS(duration_ms));
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
    }
}

//蜂鸣器任务
static void Buzzer_Run(void *arg)
{
    (void)arg;
    BuzzerModeT mode;

    while (1)
    {
        //等待鸣叫请求
        if (xQueueReceive(buzzer_queue, &mode, portMAX_DELAY) != pdPASS)
        {
            continue;
        }
        //开机时先短响一声
        if (mode == BUZZER_START)
        {
            Buzzer_Beep(50U);
            vTaskDelay(pdMS_TO_TICKS(100U));
        }

        //开机和按键都响一声
        Buzzer_Beep(BEEP_MS);
        //连续按键时留出间隔
        vTaskDelay(pdMS_TO_TICKS(30U));
    }
}

//蜂鸣器初始化
ResultT Buzzer_Init(void)
{
    if (buzzer_queue != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }

    //创建鸣叫队列
    buzzer_queue = xQueueCreate(BUZZER_QUEUE_LEN, sizeof(BuzzerModeT));
    if (buzzer_queue == NULL)
    {
        return RESULT_NO_MEMORY;
    }

    //初始化关闭蜂鸣器
    HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);

    //创建蜂鸣器任务
    if (xTaskCreate(Buzzer_Run, "BuzzerTask", configMINIMAL_STACK_SIZE, NULL,
                    BUZZER_PRIORITY, NULL) != pdPASS)
    {
        vQueueDelete(buzzer_queue);
        buzzer_queue = NULL;
        return RESULT_NO_MEMORY;
    }
    return RESULT_OK;
}

//发送鸣叫请求
ResultT Buzzer_Send(BuzzerModeT mode)
{
    if (mode != BUZZER_CLICK && mode != BUZZER_START)
    {
        return RESULT_RANGE;
    }
    if (buzzer_queue == NULL || __get_IPSR() != 0U || !buzzer_enabled)
    {
        return RESULT_STATE;
    }
    return xQueueSend(buzzer_queue, &mode, 0U) == pdPASS ? RESULT_OK : RESULT_BUSY;
}

//设置蜂鸣器开关
ResultT Buzzer_SetEnabled(bool enabled)
{
    if (buzzer_queue == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }

    buzzer_enabled = enabled;
    if (!enabled)
    {
        //静音时立即关闭并清空队列
        HAL_GPIO_WritePin(BUZZER_PORT, BUZZER_PIN, GPIO_PIN_RESET);
        xQueueReset(buzzer_queue);
    }
    return RESULT_OK;
}
