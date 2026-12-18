#include "Key1.h"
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

static void Key1_Click(void)
{
    (void)Buzzer_Send(BUZZER_CLICK);
    (void)RunModePanel_Select();
    (void)ScalePanel_Deselect();
    (void)CursorPanel_Deselect();
    (void)GeneratorPanel_Deselect();
}

ResultT Key1_Init(void)
{
    if (button.GPIO_Prot != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    button.GPIO_Prot = KEY1_GPIO_Port;
    button.GPIO_Pin = KEY1_Pin;
    button.ClickedCallback = Key1_Click;
    Key_Init(&button);
    return RESULT_OK;
}

ResultT Key1_Scan(void)
{
    if (button.GPIO_Prot == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    Key_Scan(&button);
    return RESULT_OK;
}
