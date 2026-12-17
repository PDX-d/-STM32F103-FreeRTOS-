#include "waveform_generator.h"
#include "tim.h"
#include "dac.h"
#include <math.h>
#include <stdbool.h>

#define MAX_SAMPLES 1000U
#define MIN_SAMPLES 16U
#define MAX_RATE_HZ 500000U
#define TIMER_HZ 72000000U
#define DAC_VREF 3.3f
#define DAC_FULL_SCALE 4095.0f
#define TWO_PI 6.28318530718f
#define BIAS_V 1.0f
#define AMPLITUDE_V 0.9f
#define PEAK_V 2.0f
#define DUTY_CYCLE 0.5f

static _Alignas(uint32_t) uint16_t waveform[MAX_SAMPLES];
static bool initialized;

static float Generator_Voltage(WaveShapeT shape, float phase)
{
    switch (shape)
    {
        case WAVE_SIN:
            return BIAS_V + sinf(TWO_PI * phase) * AMPLITUDE_V;
        case WAVE_TRIANGLE:
            return PEAK_V * phase;
        case WAVE_SQUARE:
            return phase < DUTY_CYCLE ? PEAK_V : 0.0f;
        default:
            return BIAS_V;
    }
}

static ResultT Generator_Load(WaveShapeT shape, uint32_t hz)
{
    if (htim5.Instance != TIM5 || hdac.Instance != DAC ||
        hdac.DMA_Handle1 == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    uint32_t rate = hz * MAX_SAMPLES;
    uint32_t count = MAX_SAMPLES;
    if (rate > MAX_RATE_HZ)
    {
        rate = MAX_RATE_HZ;
        count = (rate + hz / 2U) / hz;
    }
    uint32_t ticks = TIMER_HZ / rate;
    if (ticks == 0U || ticks - 1U > UINT16_MAX)
    {
        return RESULT_RANGE;
    }
    if (HAL_TIM_Base_Stop(&htim5) != HAL_OK ||
        HAL_DAC_Stop_DMA(&hdac, DAC_CHANNEL_1) != HAL_OK)
    {
        return RESULT_IO;
    }
    __HAL_TIM_SET_PRESCALER(&htim5, 0U);
    __HAL_TIM_SET_AUTORELOAD(&htim5, ticks - 1U);
    __HAL_TIM_SET_COUNTER(&htim5, 0U);
    if (HAL_TIM_GenerateEvent(&htim5, TIM_EVENTSOURCE_UPDATE) != HAL_OK)
    {
        return RESULT_IO;
    }
    __HAL_TIM_CLEAR_FLAG(&htim5, TIM_FLAG_UPDATE);
    for (uint32_t i = 0; i < count; ++i)
    {
        float volts = Generator_Voltage(shape, (float)i / count);
        waveform[i] = (uint16_t)(volts / DAC_VREF * DAC_FULL_SCALE);
    }
    if (HAL_DAC_Start_DMA(&hdac, DAC_CHANNEL_1, (const uint32_t *)waveform,
                          count, DAC_ALIGN_12B_R) != HAL_OK)
    {
        return RESULT_IO;
    }
    if (HAL_TIM_Base_Start(&htim5) != HAL_OK)
    {
        HAL_DAC_Stop_DMA(&hdac, DAC_CHANNEL_1);
        return RESULT_IO;
    }
    return RESULT_OK;
}

ResultT Generator_Init(void)
{
    if (initialized)
    {
        return RESULT_STATE;
    }
    ResultT result = Generator_Load(WAVE_OFF, GENERATOR_DEFAULT_HZ);
    initialized = result == RESULT_OK;
    return result;
}

ResultT Generator_Configure(WaveShapeT shape, uint32_t frequency_hz)
{
    if ((unsigned)shape >= WAVE_COUNT || frequency_hz == 0U ||
        frequency_hz > MAX_RATE_HZ / MIN_SAMPLES)
    {
        return RESULT_RANGE;
    }
    if (!initialized)
    {
        return RESULT_STATE;
    }
    return Generator_Load(shape, frequency_hz);
}
