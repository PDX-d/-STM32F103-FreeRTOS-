#ifndef WAVEFORM_GENERATOR_H
#define WAVEFORM_GENERATOR_H

#include "result.h"

#define GENERATOR_DEFAULT_HZ 1000U

typedef enum
{
    WAVE_OFF,
    WAVE_SIN,
    WAVE_TRIANGLE,
    WAVE_SQUARE,
    WAVE_COUNT
} WaveShapeT;

ResultT Generator_Init(void);
ResultT Generator_Configure(WaveShapeT shape, uint32_t frequency_hz);

#endif
