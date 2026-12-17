#include "run_mode_panel.h"
#include "display.h"
#include "ADCWaveform.h"
#include <stdbool.h>

static bool selection;
static WaveModeT run_mode = WAVE_AUTO;

/* LCD 布局，单位为像素。 */
static const DisplayPointT title = {260, 8};
static const DisplayPointT caption = {262, 21};
static const DisplayPointT body = {260, 23};
static const DisplayPointT mode_box = {260, 34};
static const DisplayPointT mode_text = {263, 43};
static const DisplaySizeT title_size = {60, 15};
static const DisplaySizeT body_size = {60, 35};
static const DisplaySizeT mode_size = {60, 15};

ResultT RunModePanel_Draw(void)
{
    ResultT result = Lcd_CheckReady();
    if (result != RESULT_OK)
    {
        return result;
    }

    Display_Move(title);
    lcd_set_brush(COLOR_SECOND);
    Display_Fill(title_size);
    Display_Move(caption);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_string("Run Mode");
    lcd_set_brush(COLOR_BACKGROUND);
    Display_Move(body);
    Display_Fill(body_size);
    if (selection)
    {
        lcd_set_brush(COLOR_SELECTED);
        Display_Move(mode_box);
        Display_Fill(mode_size);
    }
    else
    {
        lcd_set_brush(COLOR_BACKGROUND);
    }
    Display_Move(mode_text);
    lcd_set_pen(COLOR_BLACK);
    if (run_mode == WAVE_AUTO)
    {
        lcd_print_string("Auto-Run");
    }
    else if (run_mode == WAVE_SINGLE)
    {
        lcd_print_string("One-Shot");
    }
    return Lcd_CheckReady();
}

ResultT RunModePanel_Deselect(void)
{
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    selection = false;
    return Lcd_Request(LCD_MODE);
}

ResultT RunModePanel_Select(void)
{
    WaveModeT next = run_mode == WAVE_AUTO ? WAVE_SINGLE : WAVE_AUTO;
    ResultT result = Waveform_SetMode(next);
    if (result != RESULT_OK)
    {
        return result;
    }
    run_mode = next;
    selection = true;
    return Lcd_Request(LCD_MODE);
}
