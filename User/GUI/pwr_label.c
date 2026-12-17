#include "pwr_label.h"
#include "display.h"
#include "dmm.h"

#define POWER_ON_V 1.0f

/* LCD 布局，单位为像素。 */
static const DisplayPointT background = {6, 215};
static const DisplayPointT reading = {15, 227};
static const DisplaySizeT label_size = {90, 15};

ResultT PowerLabel_Draw(void)
{
    ResultT result = Lcd_CheckReady();
    if (result != RESULT_OK)
    {
        return result;
    }
    DmmDataT data;
    result = Dmm_GetData(&data);
    if (result != RESULT_OK)
    {
        return result;
    }
    Display_Move(background);
    lcd_set_brush(COLOR_BACKGROUND);
    Display_Fill(label_size);
    Display_Move(reading);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_string("Pwr:");
    if (data.vpwr < POWER_ON_V)
    {
        lcd_print_string("OFF");
    }
    else
    {
        lcd_print_float_si(data.vpwr, DISPLAY_DIGITS, "V");
    }
    return Lcd_CheckReady();
}
