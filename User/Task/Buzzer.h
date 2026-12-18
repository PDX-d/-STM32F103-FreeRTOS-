#ifndef BUZZER_H
#define BUZZER_H

#include <stdbool.h>
#include "result.h"

typedef enum
{
    BUZZER_CLICK = 0,  //按键响一声
    BUZZER_START = 1   //开机响两声
} BuzzerModeT;

ResultT Buzzer_Init(void);
ResultT Buzzer_Send(BuzzerModeT mode);
ResultT Buzzer_SetEnabled(bool enabled);

#endif
