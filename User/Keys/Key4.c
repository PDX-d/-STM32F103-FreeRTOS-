#include "Key4.h"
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

static void Key4_Click(void)
{
    (void)Buzzer_Send(BUZZER_CLICK);
    (void)RunModePanel_Deselect();
    (void)ScalePanel_Deselect();
    (void)CursorPanel_Deselect();
    (void)GeneratorPanel_Select();
}

ResultT Key4_Init(void)
{
    if (button.GPIO_Prot != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    button.GPIO_Prot = KEY4_GPIO_Port;
    button.GPIO_Pin = KEY4_Pin;
    button.ClickedCallback = Key4_Click;
    Key_Init(&button);
    return RESULT_OK;
}

ResultT Key4_Scan(void)
{
    if (button.GPIO_Prot == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    Key_Scan(&button);
    return RESULT_OK;
}
