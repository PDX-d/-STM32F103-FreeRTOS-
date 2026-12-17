#ifndef ADC_WAVEFORM_H
#define ADC_WAVEFORM_H

#include "result.h"

#define WAVE_SAMPLES 1024U
#define WAVE_DIVISIONS 8U

typedef enum
{
    WAVE_AUTO,
    WAVE_SINGLE
} WaveModeT;

typedef struct
{
    float samples[WAVE_SAMPLES];
    uint32_t rate_hz;
} WaveFrameT;

ResultT Waveform_Init(void);
ResultT Waveform_SetMode(WaveModeT mode);
ResultT Waveform_SetTimeScale(float seconds);
ResultT Waveform_Read(WaveFrameT *frame);

#endif
