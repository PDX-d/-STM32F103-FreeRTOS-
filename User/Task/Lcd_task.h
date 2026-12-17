#ifndef LCD_TASK_H
#define LCD_TASK_H

#include "result.h"
#include "FreeRTOS.h"
#include "task.h"
#include "event_groups.h"

typedef enum
{
    LCD_DMM = 1U << 0,
    LCD_POWER = 1U << 1,
    LCD_GENERATOR = 1U << 2,
    LCD_MODE = 1U << 3,
    LCD_SCALE = 1U << 4,
    LCD_SCALE_LABEL = 1U << 5,
    LCD_CURSOR = 1U << 6,
    LCD_WAVE = 1U << 7,
    LCD_CURSOR_LABEL = 1U << 8,
    LCD_ALL = (LCD_CURSOR_LABEL << 1) - 1U
} LcdEventT;

ResultT Lcd_Init(void);
ResultT Lcd_Request(EventBits_t bits);
ResultT Lcd_RequestFromIsr(EventBits_t bits, BaseType_t *woken);
ResultT Lcd_CheckReady(void);

#endif
