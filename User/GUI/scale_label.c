#include "scale_label.h"
#include "display.h"
#include "scale_panel.h"

/* LCD 布局，单位为像素。 */
static const DisplayPointT background = {187, 6};
static const DisplayPointT time_text = {195, 18};
static const DisplayPointT volt_text = {195, 29};
static const DisplaySizeT label_size = {60, 25};

ResultT ScaleLabel_Draw(void)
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
    Display_Move(background);
    lcd_set_brush(COLOR_SCALE);
    Display_Fill(label_size);
    Display_Move(time_text);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_float_si(scale.seconds, DISPLAY_DIGITS, "S");
    Display_Move(volt_text);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_float_si(scale.volts, DISPLAY_DIGITS, "V");
    return Lcd_CheckReady();
}
