#ifndef DISPLAY_H
#define DISPLAY_H

#include "main.h"
#include "Lcd_task.h"
#include "lcd.h"

#define DISPLAY_DIGITS 5U
#define COLOR_FIRST 0x7bffffU
#define COLOR_SECOND 0xff7bffU
#define COLOR_WHITE 0xffffffU
#define COLOR_BLACK 0x000000U
#define COLOR_SELECTED 0x00ffffU
#define COLOR_BACKGROUND 0xccccccU
#define COLOR_GENERATOR 0xff2bffU
#define COLOR_SCALE 0xddaa400U

typedef struct
{
    int16_t x, y;
} DisplayPointT;

typedef struct
{
    uint16_t width, height;
} DisplaySizeT;

static inline void Display_Move(DisplayPointT point)
{
    lcd_set_cursor(point.x, point.y);
}

static inline void Display_Fill(DisplaySizeT size)
{
    lcd_fill_rect(size.width, size.height);
}

#endif
