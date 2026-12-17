#ifndef CURSOR_PANEL_H
#define CURSOR_PANEL_H

#include "result.h"

typedef struct
{
    int8_t x1, y1, x2, y2;
} CursorT;

ResultT CursorPanel_Select(void);
ResultT CursorPanel_Deselect(void);
ResultT CursorPanel_Adjust(int direction);
ResultT CursorPanel_Read(CursorT *cursor);
ResultT CursorPanel_Draw(void);

#endif
