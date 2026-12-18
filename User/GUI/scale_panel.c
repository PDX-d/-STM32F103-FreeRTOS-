#include "scale_panel.h"
#include "display.h"
#include "ADCWaveform.h"
#include "Buzzer.h"

typedef enum
{
    SCALE_NONE = -1,
    SCALE_TIME,
    SCALE_VOLTAGE,
    SCALE_BUZZER,
    SCALE_COUNT
} ScaleFieldT;

#define DEFAULT_TIME_INDEX 5
#define DEFAULT_VOLTAGE_INDEX 9
#define ARRAY_LENGTH(a) ((int)(sizeof(a) / sizeof((a)[0])))

static const float times[] = {
    SCALE_MIN_S, 20e-6f, 50e-6f, 100e-6f, 200e-6f, 500e-6f, 1e-3f,      2e-3f,
    5e-3f,       10e-3f, 20e-3f, 50e-3f,  0.1f,    0.2f,    SCALE_MAX_S};
static const float voltages[] = {1e-3f,  2e-3f, 5e-3f, 10e-3f, 20e-3f,
                                 50e-3f, 0.1f,  0.2f,  0.5f,   1.0f};
static int time_index = DEFAULT_TIME_INDEX;
static int voltage_index = DEFAULT_VOLTAGE_INDEX;
static ScaleFieldT selection = SCALE_NONE;

/* LCD 布局，单位为像素。 */
static const DisplayPointT title = {260, 67};
static const DisplayPointT caption = {275, 80};
static const DisplayPointT body = {260, 82};
static const DisplayPointT time_box = {273, 89};
static const DisplayPointT time_text = {274, 98};
static const DisplayPointT volt_box = {294, 89};
static const DisplayPointT volt_text = {295, 98};
static const DisplayPointT set_box = {276, 100};
static const DisplayPointT set_text = {278, 110};
static const DisplaySizeT title_size = {60, 15};
static const DisplaySizeT body_size = {60, 35};
static const DisplaySizeT axis_size = {9, 11};
static const DisplaySizeT set_size = {24, 11};

ResultT ScalePanel_Draw(void)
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
    lcd_print_string("Scale");
    Display_Move(body);
    lcd_set_brush(COLOR_BACKGROUND);
    Display_Fill(body_size);
    if (selection == SCALE_TIME)
    {
        Display_Move(time_box);
        lcd_set_brush(COLOR_SELECTED);
        Display_Fill(axis_size);
    }
    lcd_set_pen(COLOR_BLACK);
    Display_Move(time_text);
    lcd_print_string("X");
    if (selection == SCALE_VOLTAGE)
    {
        Display_Move(volt_box);
        lcd_set_brush(COLOR_SELECTED);
        Display_Fill(axis_size);
    }
    else
    {
        lcd_set_brush(COLOR_BACKGROUND);
    }
    lcd_set_pen(COLOR_BLACK);
    Display_Move(volt_text);
    lcd_print_string("Y");
    if (selection == SCALE_BUZZER)
    {
        Display_Move(set_box);
        lcd_set_brush(COLOR_SELECTED);
        Display_Fill(set_size);
    }
    else
    {
        lcd_set_brush(COLOR_BACKGROUND);
    }
    lcd_set_pen(COLOR_BLACK);
    Display_Move(set_text);
    lcd_print_string("Set");
    return Lcd_CheckReady();
}

ResultT ScalePanel_Select(void)
{
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    selection = (selection + 1) % SCALE_COUNT;
    return Lcd_Request(LCD_SCALE);
}

ResultT ScalePanel_Deselect(void)
{
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    selection = SCALE_NONE;
    return Lcd_Request(LCD_SCALE);
}

ResultT ScalePanel_Read(ScaleT *scale)
{
    if (scale == NULL)
    {
        return RESULT_NULL;
    }
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    taskENTER_CRITICAL();
    scale->seconds = times[time_index];
    scale->volts = voltages[voltage_index];
    taskEXIT_CRITICAL();
    return RESULT_OK;
}

ResultT ScalePanel_Adjust(int direction)
{
    if (direction != -1 && direction != 1)
    {
        return RESULT_RANGE;
    }
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    if (selection == SCALE_TIME)
    {
        int count = ARRAY_LENGTH(times);
        int next = (time_index + direction + count) % count;
        ResultT result = Waveform_SetTimeScale(times[next]);
        if (result != RESULT_OK)
        {
            return result;
        }
        time_index = next;
    }
    else if (selection == SCALE_VOLTAGE)
    {
        int count = ARRAY_LENGTH(voltages);
        voltage_index = (voltage_index + direction + count) % count;
    }
    else if (selection == SCALE_BUZZER)
    {
        //上键开启，下键静音
        return Buzzer_SetEnabled(direction > 0);
    }
    else
    {
        return RESULT_STATE;
    }
    return Lcd_Request(LCD_SCALE_LABEL | LCD_CURSOR_LABEL);
}
