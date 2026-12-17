#ifndef SCALE_PANEL_H
#define SCALE_PANEL_H

#include "result.h"

#define SCALE_MIN_S 10.0e-6f
#define SCALE_MAX_S 0.5f

typedef struct
{
    float seconds;
    float volts;
} ScaleT;

ResultT ScalePanel_Select(void);
ResultT ScalePanel_Deselect(void);
ResultT ScalePanel_Adjust(int direction);
ResultT ScalePanel_Read(ScaleT *scale);
ResultT ScalePanel_Draw(void);

#endif
