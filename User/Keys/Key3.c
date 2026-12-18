#include "Key3.h"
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

static void Key3_Click(void)
{
    (void)Buzzer_Send(BUZZER_CLICK);
    (void)RunModePanel_Deselect();
    (void)ScalePanel_Deselect();
    (void)CursorPanel_Select();
    (void)GeneratorPanel_Deselect();
}

ResultT Key3_Init(void)
{
    if (button.GPIO_Prot != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    button.GPIO_Prot = KEY3_GPIO_Port;
    button.GPIO_Pin = KEY3_Pin;
    button.ClickedCallback = Key3_Click;
    Key_Init(&button);
    return RESULT_OK;
}

ResultT Key3_Scan(void)
{
    if (button.GPIO_Prot == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    Key_Scan(&button);
    return RESULT_OK;
}
