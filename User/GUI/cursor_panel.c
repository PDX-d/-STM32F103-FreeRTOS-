#include "cursor_panel.h"
#include "display.h"
typedef enum
{
    CURSOR_NONE = -1,
    CURSOR_X1,
    CURSOR_Y1,
    CURSOR_X2,
    CURSOR_Y2,
    CURSOR_COUNT
} CursorFieldT;

#define PERCENT_MAX 100
static CursorFieldT selection = CURSOR_NONE;
static CursorT position = {.x1 = 25, .y1 = 50, .x2 = 75, .y2 = -50};

/* LCD 布局，单位为像素。 */
static const DisplayPointT title = {260, 127};
static const DisplayPointT caption = {272, 140};
static const DisplayPointT body = {260, 142};
static const DisplayPointT x1_box = {271, 148};
static const DisplayPointT x1_text = {272, 158};
static const DisplayPointT y1_box = {271, 161};
static const DisplayPointT y1_text = {272, 171};
static const DisplayPointT x2_box = {292, 148};
static const DisplayPointT x2_text = {293, 158};
static const DisplayPointT y2_box = {292, 161};
static const DisplayPointT y2_text = {293, 171};
static const DisplaySizeT title_size = {60, 15};
static const DisplaySizeT body_size = {60, 35};
static const DisplaySizeT field_size = {16, 10};

ResultT CursorPanel_Draw(void)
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
    lcd_print_string("Cursor");
    Display_Move(body);
    lcd_set_brush(COLOR_BACKGROUND);
    Display_Fill(body_size);
    if (selection == CURSOR_X1)
    {
        Display_Move(x1_box);
        lcd_set_brush(COLOR_SELECTED);
        Display_Fill(field_size);
    }
    else
    {
        lcd_set_brush(COLOR_BACKGROUND);
    }
    Display_Move(x1_text);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_string("X1");
    if (selection == CURSOR_Y1)
    {
        Display_Move(y1_box);
        lcd_set_brush(COLOR_SELECTED);
        Display_Fill(field_size);
    }
    else
    {
        lcd_set_brush(COLOR_BACKGROUND);
    }
    Display_Move(y1_text);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_string("Y1");
    if (selection == CURSOR_X2)
    {
        Display_Move(x2_box);
        lcd_set_brush(COLOR_SELECTED);
        Display_Fill(field_size);
    }
    else
    {
        lcd_set_brush(COLOR_BACKGROUND);
    }
    Display_Move(x2_text);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_string("X2");
    if (selection == CURSOR_Y2)
    {
        Display_Move(y2_box);
        lcd_set_brush(COLOR_SELECTED);
        Display_Fill(field_size);
    }
    else
    {
        lcd_set_brush(COLOR_BACKGROUND);
    }
    Display_Move(y2_text);
    lcd_set_pen(COLOR_BLACK);
    lcd_print_string("Y2");
    return Lcd_CheckReady();
}

ResultT CursorPanel_Select(void)
{
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    selection = (selection + 1) % CURSOR_COUNT;
    return Lcd_Request(LCD_CURSOR);
}

ResultT CursorPanel_Deselect(void)
{
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    selection = CURSOR_NONE;
    return Lcd_Request(LCD_CURSOR);
}

ResultT CursorPanel_Read(CursorT *cursor)
{
    if (cursor == NULL)
    {
        return RESULT_NULL;
    }
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    taskENTER_CRITICAL();
    *cursor = position;
    taskEXIT_CRITICAL();
    return RESULT_OK;
}

ResultT CursorPanel_Adjust(int direction)
{
    if (direction != -1 && direction != 1)
    {
        return RESULT_RANGE;
    }
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    int8_t *field;
    switch (selection)
    {
        case CURSOR_X1:
            field = &position.x1;
            break;
        case CURSOR_X2:
            field = &position.x2;
            break;
        case CURSOR_Y1:
            field = &position.y1;
            break;
        case CURSOR_Y2:
            field = &position.y2;
            break;
        default:
            return RESULT_STATE;
    }
    int horizontal = selection == CURSOR_X1 || selection == CURSOR_X2;
    int next = *field + (horizontal ? -direction : direction);
    if (next < (horizontal ? 0 : -PERCENT_MAX) || next > PERCENT_MAX)
    {
        return RESULT_RANGE;
    }
    *field = (int8_t)next;
    return Lcd_Request(LCD_WAVE | LCD_CURSOR_LABEL);
}
