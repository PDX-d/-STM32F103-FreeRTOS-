#include "KeyDown.h"
#include "main.h"
#include "key.h"
#include "FreeRTOS.h"
#include "task.h"
#include "Buzzer.h"
#include "run_mode_panel.h"
#include "scale_panel.h"
#include "cursor_panel.h"
#include "generator_panel.h"

static KeyHandle_TypeDef button;

#define REPEAT_MS 35U
#define STEP_DIRECTION (-1)

static void KeyDown_Adjust(void)
{
    (void)GeneratorPanel_Adjust(STEP_DIRECTION);
    (void)ScalePanel_Adjust(STEP_DIRECTION);
    (void)CursorPanel_Adjust(STEP_DIRECTION);
}

static void KeyDown_Repeat(uint32_t first)
{
    if (first)
    {
        (void)Buzzer_Send(BUZZER_CLICK);
    }
    KeyDown_Adjust();
    vTaskDelay(pdMS_TO_TICKS(REPEAT_MS));
}

static void KeyDown_Click(void)
{
    (void)Buzzer_Send(BUZZER_CLICK);
    KeyDown_Adjust();
}

ResultT KeyDown_Init(void)
{
    if (button.GPIO_Prot != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    button.GPIO_Prot = KEYDOWN_GPIO_Port;
    button.GPIO_Pin = KEYDOWN_Pin;
    button.ClickedCallback = KeyDown_Click;
    button.LongPressCallback = KeyDown_Repeat;
    Key_Init(&button);
    return RESULT_OK;
}

ResultT KeyDown_Scan(void)
{
    if (button.GPIO_Prot == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    Key_Scan(&button);
    return RESULT_OK;
}
