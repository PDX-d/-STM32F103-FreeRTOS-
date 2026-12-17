#ifndef BUZZER_H
#define BUZZER_H

#include "result.h"

typedef enum
{
    BUZZER_DISABLED = -1,
    BUZZER_ENABLED = 1
} BuzzerModeT;

ResultT Buzzer_Init(void);
ResultT Buzzer_Send(void);
ResultT Buzzer_SetEnabled(BuzzerModeT mode);

#endif
