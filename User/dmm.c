#include "dmm.h"
#include "adc.h"
#include "tim.h"
#include "Lcd_task.h"
#include "queue.h"
#include <math.h>

#define MAILBOX_LENGTH 1U
#define VREF_V 1.20f
#define SUPPLY_DIVIDER 13.0f
#define METER_OFFSET_V 2.0f
#define BRIDGE_V 4.5f
#define INPUT_RESISTANCE_OHM 1.0e6f

static QueueHandle_t mailbox;

ResultT Dmm_Init(void)
{
    if (mailbox != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    mailbox = xQueueCreate(MAILBOX_LENGTH, sizeof(DmmDataT));
    if (mailbox == NULL)
    {
        return RESULT_NO_MEMORY;
    }
    ResultT result = Adc_StartInjected();
    if (result == RESULT_OK)
    {
        result = Timer_StartMeter();
    }
    if (result != RESULT_OK)
    {
        vQueueDelete(mailbox);
        mailbox = NULL;
    }
    return result;
}

ResultT Dmm_GetData(DmmDataT *data)
{
    if (data == NULL)
    {
        return RESULT_NULL;
    }
    if (mailbox == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    return xQueuePeek(mailbox, data, 0U) == pdPASS ? RESULT_OK : RESULT_NO_DATA;
}

ResultT Dmm_GetDataFromIsr(DmmDataT *data)
{
    if (data == NULL)
    {
        return RESULT_NULL;
    }
    if (mailbox == NULL || __get_IPSR() == 0U)
    {
        return RESULT_STATE;
    }
    return xQueuePeekFromISR(mailbox, data) == pdPASS ? RESULT_OK
                                                      : RESULT_NO_DATA;
}

static DmmRangeT Dmm_ReadRange(void)
{
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_12))
    {
        return DMM_50_V;
    }
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_13))
    {
        return DMM_10_V;
    }
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_14))
    {
        return DMM_2_V;
    }
    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_7))
    {
        return DMM_1_MOHM;
    }
    if (HAL_GPIO_ReadPin(GPIOC, GPIO_PIN_6))
    {
        return DMM_100_KOHM;
    }
    if (HAL_GPIO_ReadPin(GPIOB, GPIO_PIN_15))
    {
        return DMM_10_KOHM;
    }
    return DMM_1_KOHM;
}

static ResultT Dmm_Convert(DmmRangeT range, float volts, float *value)
{
    static const float divider_gain[] = {25.0f, 5.0f, 1.0f};
    static const float bridge_ohm[] = {200.0f, 2.0e3f, 20.0e3f, 200.0e3f};
    if (value == NULL)
    {
        return RESULT_NULL;
    }
    if ((unsigned)range >= DMM_RANGE_COUNT || !isfinite(volts))
    {
        return RESULT_RANGE;
    }
    float input = INPUT_GAIN * volts;
    float delta = input - METER_OFFSET_V;
    if (range < DMM_1_KOHM)
    {
        *value = delta * divider_gain[range];
        return RESULT_OK;
    }
    if (input == BRIDGE_V)
    {
        return RESULT_RANGE;
    }
    float r = delta / (BRIDGE_V - input) * bridge_ohm[range - DMM_1_KOHM];
    if (r == INPUT_RESISTANCE_OHM)
    {
        return RESULT_RANGE;
    }
    *value = r * INPUT_RESISTANCE_OHM / (INPUT_RESISTANCE_OHM - r);
    return isfinite(*value) ? RESULT_OK : RESULT_RANGE;
}

void HAL_ADCEx_InjectedConvCpltCallback(ADC_HandleTypeDef *adc)
{
    if (adc == NULL || adc->Instance != ADC1 || mailbox == NULL)
    {
        return;
    }
    uint32_t ref = HAL_ADCEx_InjectedGetValue(adc, ADC_INJECTED_RANK_2);
    if (ref == 0U || ref > ADC_FULL_SCALE)
    {
        return;
    }
    float step = VREF_V / ref;
    float volts = HAL_ADCEx_InjectedGetValue(adc, ADC_INJECTED_RANK_1) * step;
    DmmDataT data = {.range = Dmm_ReadRange()};
    if (Dmm_Convert(data.range, volts, &data.value) != RESULT_OK)
    {
        return;
    }
    data.vdda = ADC_FULL_SCALE * step;
    data.vpwr = HAL_ADCEx_InjectedGetValue(adc, ADC_INJECTED_RANK_3) * step *
                SUPPLY_DIVIDER;
    data.trigger = HAL_ADCEx_InjectedGetValue(adc, ADC_INJECTED_RANK_4) * step *
                       INPUT_GAIN -
                   INPUT_OFFSET_V;

    BaseType_t woken = pdFALSE;
    if (xQueueOverwriteFromISR(mailbox, &data, &woken) == pdPASS)
    {
        (void)Lcd_RequestFromIsr(LCD_DMM | LCD_POWER, &woken);
    }
    portYIELD_FROM_ISR(woken);
}
