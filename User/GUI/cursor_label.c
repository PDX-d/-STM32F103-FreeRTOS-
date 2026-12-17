#include "cursor_label.h"
#include "display.h"
#include "scale_panel.h"
#include "cursor_panel.h"
#include "ADCWaveform.h"

#define Y_DIVISIONS 3.0f
#define PERCENT_BASE 100.0f

/* LCD 布局，单位为像素。 */
static const DisplayPointT first = {8, 6};
static const DisplayPointT second = {8, 21};
static const DisplayPointT delta = {8, 32};
static const DisplayPointT x1_text = {13, 15};
static const DisplayPointT y1_text = {99, 15};
static const DisplayPointT x2_text = {13, 30};
static const DisplayPointT y2_text = {99, 30};
static const DisplayPointT dx = {34, 42};
static const DisplayPointT dy = {120, 42};
static const DisplaySizeT row_size = {174, 10};

ResultT CursorLabel_Draw(void)
{
    ResultT result = Lcd_CheckReady();
    if (result != RESULT_OK)
    {
        return result;
    }
    ScaleT scale;
    result = ScalePanel_Read(&scale);
    if (result != RESULT_OK)
    {
        return result;
    }
    CursorT cursor;
    result = CursorPanel_Read(&cursor);
    if (result != RESULT_OK)
    {
        return result;
    }
    Display_Move(first);
    lcd_set_brush(COLOR_FIRST);
    Display_Fill(row_size);
    Display_Move(second);
    lcd_set_brush(COLOR_SECOND);
    Display_Fill(row_size);
    Display_Move(delta);
    lcd_set_brush(COLOR_WHITE);
    Display_Fill(row_size);
    float x1 = scale.seconds * WAVE_DIVISIONS * cursor.x1 / PERCENT_BASE;
    float x2 = scale.seconds * WAVE_DIVISIONS * cursor.x2 / PERCENT_BASE;
    float y1 = scale.volts * Y_DIVISIONS * cursor.y1 / PERCENT_BASE;
    float y2 = scale.volts * Y_DIVISIONS * cursor.y2 / PERCENT_BASE;
    Display_Move(x1_text);
    lcd_set_brush(COLOR_FIRST);
    lcd_print_string("X1:");
    lcd_print_float_si(x1, DISPLAY_DIGITS, "S");
    Display_Move(y1_text);
    lcd_set_brush(COLOR_FIRST);
    lcd_print_string("Y1:");
    lcd_print_float_si(y1, DISPLAY_DIGITS, "V");
    Display_Move(x2_text);
    lcd_set_brush(COLOR_SECOND);
    lcd_print_string("X2:");
    lcd_print_float_si(x2, DISPLAY_DIGITS, "S");
    Display_Move(y2_text);
    lcd_set_brush(COLOR_SECOND);
    lcd_print_string("Y2:");
    lcd_print_float_si(y2, DISPLAY_DIGITS, "V");
    Display_Move(dx);
    lcd_set_brush(COLOR_WHITE);
    lcd_print_float_si(x2 - x1, DISPLAY_DIGITS, "S");
    Display_Move(dy);
    lcd_set_brush(COLOR_WHITE);
    lcd_print_float_si(y2 - y1, DISPLAY_DIGITS, "V");
    return Lcd_CheckReady();
}
