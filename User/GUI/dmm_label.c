#include "dmm_label.h"
#include "display.h"
#include "dmm.h"

static const char *const range_names[DMM_RANGE_COUNT] = {
    "DMM-50V:", "DMM-10V:",  "DMM-2V:", "DMM-1K:",
    "DMM-10K:", "DMM-100K:", "DMM-1M:"};

/* LCD 布局，单位为像素。 */
static const DisplayPointT background = {110, 215};
static const DisplayPointT reading = {116, 226};
static const DisplaySizeT label_size = {120, 15};

ResultT DmmLabel_Draw(void)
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
    if ((unsigned)data.range >= DMM_RANGE_COUNT)
    {
        return RESULT_RANGE;
    }
    const char *unit = data.range < DMM_1_KOHM ? "V" : "R";
    Display_Move(background);
    lcd_set_brush(COLOR_BACKGROUND);
    Display_Fill(label_size);
    Display_Move(reading);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_string(range_names[data.range]);
    lcd_print_float_si(data.value, DISPLAY_DIGITS, unit);
    return Lcd_CheckReady();
}
