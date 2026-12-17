#include "ADCWaveform.h"
#include "adc.h"
#include "tim.h"
#include "dmm.h"
#include "scale_panel.h"
#include "Lcd_task.h"
#include "semphr.h"
#include "timers.h"
#include <math.h>
#include <stdbool.h>

#define WAVE_STACK_WORDS 512U
#define WAVE_PRIORITY 4U
#define FORCE_MS 100U
#define HOLD_MS 10U
#define CAPTURE_SPANS 2U
#define MAX_RATE_HZ 500000U

typedef enum
{
    BUFFER_FIRST,
    BUFFER_SECOND,
    BUFFER_COUNT
} BufferIndexT;

typedef enum
{
    BUFFER_EMPTY,
    BUFFER_DMA,
    BUFFER_READY,
    BUFFER_PROCESSING
} BufferStateT;

typedef struct
{
    _Alignas(uint32_t) uint16_t samples[WAVE_SAMPLES];
    volatile BufferStateT state;
    uint32_t rate_hz;
} CaptureT;

static CaptureT buffers[BUFFER_COUNT];
static volatile BufferIndexT active = BUFFER_COUNT;
static volatile WaveModeT mode = WAVE_AUTO;
static volatile uint32_t rate_hz;
static volatile bool armed;
static TaskHandle_t worker;
static TimerHandle_t force_timer;
static TimerHandle_t hold_timer;
static SemaphoreHandle_t frame_lock;
static WaveFrameT latest;

static void Waveform_Arm(void)
{
    __HAL_GPIO_EXTI_CLEAR_FLAG(OSC_EXTI_Pin);
    HAL_NVIC_ClearPendingIRQ(OSC_EXTI_EXTI_IRQn);
    armed = true;
    HAL_NVIC_EnableIRQ(OSC_EXTI_EXTI_IRQn);
}

static void Waveform_Force(TimerHandle_t timer)
{
    if (timer == force_timer && mode == WAVE_AUTO && armed)
    {
        __HAL_GPIO_EXTI_GENERATE_SWIT(OSC_EXTI_Pin);
    }
}

static void Waveform_Rearm(TimerHandle_t timer)
{
    if (timer == hold_timer && mode == WAVE_AUTO && active == BUFFER_COUNT)
    {
        Waveform_Arm();
    }
}

ResultT Waveform_SetMode(WaveModeT next)
{
    if (next != WAVE_AUTO && next != WAVE_SINGLE)
    {
        return RESULT_RANGE;
    }
    if (worker == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    taskENTER_CRITICAL();
    mode = next;
    if (active == BUFFER_COUNT)
    {
        Waveform_Arm();
    }
    taskEXIT_CRITICAL();
    return RESULT_OK;
}

ResultT Waveform_SetTimeScale(float seconds)
{
    if (!isfinite(seconds) || seconds < SCALE_MIN_S || seconds > SCALE_MAX_S)
    {
        return RESULT_RANGE;
    }
    if (frame_lock == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    float rate = WAVE_SAMPLES / (seconds * WAVE_DIVISIONS * CAPTURE_SPANS);
    rate_hz = rate > MAX_RATE_HZ ? MAX_RATE_HZ : (uint32_t)roundf(rate);
    return RESULT_OK;
}

ResultT Waveform_Read(WaveFrameT *frame)
{
    if (frame == NULL)
    {
        return RESULT_NULL;
    }
    if (worker == NULL || frame_lock == NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    if (xSemaphoreTake(frame_lock, portMAX_DELAY) != pdTRUE)
    {
        return RESULT_BUSY;
    }
    ResultT result = RESULT_NO_DATA;
    if (latest.rate_hz != 0U)
    {
        *frame = latest;
        result = RESULT_OK;
    }
    xSemaphoreGive(frame_lock);
    return result;
}

static void Waveform_Publish(const CaptureT *capture)
{
    DmmDataT data;
    if (Dmm_GetData(&data) != RESULT_OK ||
        xSemaphoreTake(frame_lock, portMAX_DELAY) != pdTRUE)
    {
        return;
    }
    float gain = data.vdda * INPUT_GAIN / ADC_FULL_SCALE;
    for (size_t i = 0; i < WAVE_SAMPLES; ++i)
    {
        latest.samples[i] = capture->samples[i] * gain - INPUT_OFFSET_V;
    }
    latest.rate_hz = capture->rate_hz;
    xSemaphoreGive(frame_lock);
    (void)Lcd_Request(LCD_WAVE);
}

static void Waveform_Process(void *arg)
{
    (void)arg;
    if (Dmm_Init() != RESULT_OK || xTimerStart(force_timer, 0U) != pdPASS)
    {
        Error_Handler();
    }
    Waveform_Arm();
    for (;;)
    {
        ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
        for (size_t i = 0; i < BUFFER_COUNT; ++i)
        {
            if (buffers[i].state == BUFFER_READY)
            {
                buffers[i].state = BUFFER_PROCESSING;
                Waveform_Publish(&buffers[i]);
                buffers[i].state = BUFFER_EMPTY;
            }
        }
    }
}

ResultT Waveform_Init(void)
{
    if (worker != NULL || frame_lock != NULL || __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    HAL_NVIC_DisableIRQ(OSC_EXTI_EXTI_IRQn);
    ScaleT scale;
    ResultT result = ScalePanel_Read(&scale);
    if (result != RESULT_OK)
    {
        return result;
    }
    frame_lock = xSemaphoreCreateMutex();
    if (frame_lock == NULL)
    {
        return RESULT_NO_MEMORY;
    }
    result = Waveform_SetTimeScale(scale.seconds);
    if (result == RESULT_OK)
    {
        force_timer = xTimerCreate("Force", pdMS_TO_TICKS(FORCE_MS), pdTRUE,
                                   NULL, Waveform_Force);
        hold_timer = xTimerCreate("Hold", pdMS_TO_TICKS(HOLD_MS), pdFALSE, NULL,
                                  Waveform_Rearm);
        if (force_timer != NULL && hold_timer != NULL &&
            xTaskCreate(Waveform_Process, "WaveProcess", WAVE_STACK_WORDS, NULL,
                        WAVE_PRIORITY, &worker) == pdPASS)
        {
            return RESULT_OK;
        }
        result = RESULT_NO_MEMORY;
    }
    if (force_timer != NULL)
    {
        xTimerDelete(force_timer, 0U);
    }
    if (hold_timer != NULL)
    {
        xTimerDelete(hold_timer, 0U);
    }
    vSemaphoreDelete(frame_lock);
    frame_lock = NULL;
    return result;
}

static void Waveform_Hold(BaseType_t *woken)
{
    if (mode == WAVE_AUTO && xTimerResetFromISR(hold_timer, woken) != pdPASS)
    {
        Waveform_Arm();
    }
}

static ResultT Waveform_Begin(CaptureT *capture)
{
    capture->rate_hz = rate_hz;
    ResultT result = Timer_ConfigureCapture(capture->rate_hz);
    if (result != RESULT_OK)
    {
        return result;
    }
    result = Adc_StartCapture(capture->samples, WAVE_SAMPLES);
    if (result == RESULT_OK)
    {
        result = Timer_StartCapture();
        if (result != RESULT_OK)
        {
            (void)Adc_EndCapture();
        }
    }
    return result;
}

void HAL_GPIO_EXTI_Callback(uint16_t pin)
{
    if (pin != OSC_EXTI_Pin || !armed || active != BUFFER_COUNT)
    {
        return;
    }
    HAL_NVIC_DisableIRQ(OSC_EXTI_EXTI_IRQn);
    armed = false;
    BaseType_t woken = pdFALSE;
    for (size_t i = 0; i < BUFFER_COUNT; ++i)
    {
        if (buffers[i].state != BUFFER_EMPTY)
        {
            continue;
        }
        active = (BufferIndexT)i;
        buffers[i].state = BUFFER_DMA;
        if (Waveform_Begin(&buffers[i]) == RESULT_OK)
        {
            (void)xTimerResetFromISR(force_timer, &woken);
            portYIELD_FROM_ISR(woken);
            return;
        }
        buffers[i].state = BUFFER_EMPTY;
        active = BUFFER_COUNT;
        break;
    }
    Waveform_Hold(&woken);
    portYIELD_FROM_ISR(woken);
}

static void Waveform_Complete(ADC_HandleTypeDef *adc, bool valid)
{
    if (adc == NULL || adc->Instance != ADC1 || active >= BUFFER_COUNT)
    {
        return;
    }
    BaseType_t woken = pdFALSE;
    ResultT stopped = Timer_StopCapture();
    ResultT released = Adc_EndCapture();
    CaptureT *capture = &buffers[active];
    active = BUFFER_COUNT;
    if (valid && stopped == RESULT_OK && released == RESULT_OK)
    {
        capture->state = BUFFER_READY;
        vTaskNotifyGiveFromISR(worker, &woken);
    }
    else
    {
        capture->state = BUFFER_EMPTY;
    }
    Waveform_Hold(&woken);
    portYIELD_FROM_ISR(woken);
}

void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *adc)
{
    Waveform_Complete(adc, true);
}

void HAL_ADC_ErrorCallback(ADC_HandleTypeDef *adc)
{
    Waveform_Complete(adc, false);
}
