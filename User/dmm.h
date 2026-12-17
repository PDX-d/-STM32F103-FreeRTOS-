#ifndef DMM_H
#define DMM_H

#include "result.h"

#define ADC_FULL_SCALE 4095.0f
#define INPUT_GAIN 2.0f
#define INPUT_OFFSET_V 2.5f

typedef enum
{
    DMM_50_V,
    DMM_10_V,
    DMM_2_V,
    DMM_1_KOHM,
    DMM_10_KOHM,
    DMM_100_KOHM,
    DMM_1_MOHM,
    DMM_RANGE_COUNT
} DmmRangeT;

typedef struct
{
    DmmRangeT range;
    float value;
    float vdda;
    float vpwr;
    float trigger;
} DmmDataT;

ResultT Dmm_Init(void);
ResultT Dmm_GetData(DmmDataT *data);
ResultT Dmm_GetDataFromIsr(DmmDataT *data);

#endif
