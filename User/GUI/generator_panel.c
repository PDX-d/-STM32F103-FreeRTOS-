#include "generator_panel.h"
#include "display.h"
#include "waveform_generator.h"

typedef enum
{
    GENERATOR_NONE = -1,
    GENERATOR_SHAPE,
    GENERATOR_FREQUENCY,
    GENERATOR_COUNT
} GeneratorFieldT;

#define FREQUENCY_DIGITS 6U
#define DEFAULT_FREQUENCY_INDEX 4
static const uint32_t frequencies[] = {
    50U, 100U, 200U, 500U, GENERATOR_DEFAULT_HZ, 2000U, 5000U};
static GeneratorFieldT selection = GENERATOR_NONE;
static WaveShapeT shape = WAVE_OFF;
static int frequency_index = DEFAULT_FREQUENCY_INDEX;

/* LCD 布局，单位为像素。 */
static const DisplayPointT title = {260, 184};
static const DisplayPointT caption = {262, 197};
static const DisplayPointT body = {260, 199};
static const DisplayPointT shape_box = {260, 202};
static const DisplayPointT shape_text = {262, 212};
static const DisplayPointT freq_box = {260, 212};
static const DisplayPointT freq_text = {262, 222};
static const DisplaySizeT title_size = {60, 15};
static const DisplaySizeT body_size = {60, 35};
static const DisplaySizeT field_size = {58, 10};

ResultT GeneratorPanel_Draw(void)
{
    ResultT result = Lcd_CheckReady();
    if (result != RESULT_OK)
    {
        return result;
    }

    Display_Move(title);
    lcd_set_brush(COLOR_GENERATOR);
    Display_Fill(title_size);
    Display_Move(caption);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_string("Generato");
    Display_Move(body);
    lcd_set_brush(COLOR_BACKGROUND);
    Display_Fill(body_size);
    if (selection == GENERATOR_SHAPE)
    {
        lcd_set_brush(COLOR_SELECTED);
        Display_Move(shape_box);
        Display_Fill(field_size);
    }
    else
    {
        lcd_set_brush(COLOR_BACKGROUND);
    }
    Display_Move(shape_text);
    lcd_set_pen(COLOR_BLACK);
    if (shape == WAVE_OFF)
    {
        lcd_print_string("OFF");
    }
    else if (shape == WAVE_SIN)
    {
        lcd_print_string("SIN");
    }
    else if (shape == WAVE_TRIANGLE)
    {
        lcd_print_string("Triangle");
    }
    else if (shape == WAVE_SQUARE)
    {
        lcd_print_string("Square");
    }
    if (selection == GENERATOR_FREQUENCY)
    {
        lcd_set_brush(COLOR_SELECTED);
        Display_Move(freq_box);
        Display_Fill(field_size);
    }
    else
    {
        lcd_set_brush(COLOR_BACKGROUND);
    }
    Display_Move(freq_text);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_float_si(frequencies[frequency_index], FREQUENCY_DIGITS, "HZ");
    return Lcd_CheckReady();
}

ResultT GeneratorPanel_Select(void)
{
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    selection = (selection + 1) % GENERATOR_COUNT;
    return Lcd_Request(LCD_GENERATOR);
}

ResultT GeneratorPanel_Deselect(void)
{
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    selection = GENERATOR_NONE;
    return Lcd_Request(LCD_GENERATOR);
}

ResultT GeneratorPanel_Adjust(int direction)
{
    if (direction != -1 && direction != 1)
    {
        return RESULT_RANGE;
    }
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    int index = frequency_index;
    WaveShapeT next = shape;
    if (selection == GENERATOR_SHAPE)
    {
        next = ((int)shape - direction + WAVE_COUNT) % WAVE_COUNT;
    }
    else if (selection == GENERATOR_FREQUENCY)
    {
        int count = sizeof(frequencies) / sizeof(frequencies[0]);
        index = (index - direction + count) % count;
    }
    else
    {
        return RESULT_STATE;
    }
    ResultT result = Generator_Configure(next, frequencies[index]);
    if (result != RESULT_OK)
    {
        return result;
    }
    shape = next;
    frequency_index = index;
    return Lcd_Request(LCD_GENERATOR);
}
