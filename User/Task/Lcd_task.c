#include "Lcd_task.h"
#include "semphr.h"
#include "spi.h"
#include "lcd.h"
#include "pwr_label.h"
#include "generator_panel.h"
#include "run_mode_panel.h"
#include "scale_panel.h"
#include "scale_label.h"
#include "cursor_panel.h"
#include "cursor_label.h"
#include "waveform_panel.h"
#include "dmm_label.h"

#define LCD_STACK_WORDS 256U
#define LCD_PRIORITY 1U
#define LCD_RESET_MS 1U
#define LCD_STARTUP_MS 5U
#define LCD_COMMAND_BYTES 1U
#define LCD_WIDTH 320U
#define LCD_HEIGHT 280U
#define LCD_WHITE 0xFFFFFFU

static SemaphoreHandle_t dma_done;
static EventGroupHandle_t lcd_events;
static TaskHandle_t display_task;
static ResultT transfer_status = RESULT_STATE;

static ResultT Lcd_Validate(EventBits_t bits)
{
    if (bits == 0U || (bits & ~(EventBits_t)LCD_ALL) != 0U)
    {
        return RESULT_RANGE;
    }
    return lcd_events != NULL ? RESULT_OK : RESULT_STATE;
}

ResultT Lcd_Request(EventBits_t bits)
{
    ResultT result = Lcd_Validate(bits);
    if (result != RESULT_OK)
    {
        return result;
    }
    if (__get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    xEventGroupSetBits(lcd_events, bits);
    return RESULT_OK;
}

ResultT Lcd_RequestFromIsr(EventBits_t bits, BaseType_t *woken)
{
    if (woken == NULL)
    {
        return RESULT_NULL;
    }
    ResultT result = Lcd_Validate(bits);
    if (result != RESULT_OK)
    {
        return result;
    }
    if (__get_IPSR() == 0U)
    {
        return RESULT_STATE;
    }
    return xEventGroupSetBitsFromISR(lcd_events, bits, woken) == pdPASS
               ? RESULT_OK
               : RESULT_BUSY;
}

ResultT Lcd_CheckReady(void)
{
    if (__get_IPSR() != 0U || display_task == NULL ||
        xTaskGetCurrentTaskHandle() != display_task)
    {
        return RESULT_STATE;
    }
    return transfer_status;
}

static void Lcd_Backlight(uint8_t on)
{
    HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin,
                      on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

static void Lcd_Reset(void)
{
    HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET);
    HAL_Delay(LCD_RESET_MS);
    HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET);
    HAL_Delay(LCD_STARTUP_MS);
}

static void Lcd_Command(uint8_t command)
{
    HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LCD_NSS_GPIO_Port, LCD_NSS_Pin, GPIO_PIN_RESET);
    if (HAL_SPI_Transmit(&hspi1, &command, LCD_COMMAND_BYTES, HAL_MAX_DELAY) !=
        HAL_OK)
    {
        transfer_status = RESULT_IO;
    }
    HAL_GPIO_WritePin(LCD_NSS_GPIO_Port, LCD_NSS_Pin, GPIO_PIN_SET);
}

static void Lcd_Data(uint8_t *data, uint16_t size)
{
    if (data == NULL || size == 0U || dma_done == NULL)
    {
        transfer_status = RESULT_STATE;
        return;
    }
    HAL_GPIO_WritePin(LCD_RS_GPIO_Port, LCD_RS_Pin, GPIO_PIN_SET);
    HAL_GPIO_WritePin(LCD_NSS_GPIO_Port, LCD_NSS_Pin, GPIO_PIN_RESET);
    if (HAL_SPI_Transmit_DMA(&hspi1, data, size) != HAL_OK ||
        xSemaphoreTake(dma_done, portMAX_DELAY) != pdTRUE)
    {
        transfer_status = RESULT_IO;
    }
    HAL_GPIO_WritePin(LCD_NSS_GPIO_Port, LCD_NSS_Pin, GPIO_PIN_SET);
}

void HAL_SPI_TxCpltCallback(SPI_HandleTypeDef *spi)
{
    if (spi == NULL || spi->Instance != SPI1 || dma_done == NULL)
    {
        return;
    }
    BaseType_t woken = pdFALSE;
    xSemaphoreGiveFromISR(dma_done, &woken);
    portYIELD_FROM_ISR(woken);
}

static void Lcd_Run(void *arg)
{
    (void)arg;
    static LCD_InitTypeDef config = {.back_light_control_callback =
                                         Lcd_Backlight,
                                     .reset_callback = Lcd_Reset,
                                     .send_command_callback = Lcd_Command,
                                     .send_data_callback = Lcd_Data};
    transfer_status = RESULT_OK;
    lcd_init(&config);
    lcd_clear();
    lcd_set_cursor(0, 0);
    lcd_set_brush(LCD_WHITE);
    lcd_fill_rect(LCD_WIDTH, LCD_HEIGHT);
    if (transfer_status != RESULT_OK)
    {
        Error_Handler();
    }

    for (;;)
    {
        EventBits_t bits = xEventGroupWaitBits(lcd_events, LCD_ALL, pdTRUE,
                                               pdFALSE, portMAX_DELAY);
        transfer_status = RESULT_OK;
        if (bits & LCD_DMM)
        {
            (void)DmmLabel_Draw();
        }
        if (bits & LCD_POWER)
        {
            (void)PowerLabel_Draw();
        }
        if (bits & LCD_GENERATOR)
        {
            (void)GeneratorPanel_Draw();
        }
        if (bits & LCD_MODE)
        {
            (void)RunModePanel_Draw();
        }
        if (bits & LCD_SCALE)
        {
            (void)ScalePanel_Draw();
        }
        if (bits & LCD_SCALE_LABEL)
        {
            (void)ScaleLabel_Draw();
        }
        if (bits & LCD_CURSOR)
        {
            (void)CursorPanel_Draw();
        }
        if (bits & LCD_WAVE)
        {
            (void)WaveformPanel_Draw();
        }
        if (bits & LCD_CURSOR_LABEL)
        {
            (void)CursorLabel_Draw();
        }
    }
}

ResultT Lcd_Init(void)
{
    if (lcd_events != NULL || hspi1.State != HAL_SPI_STATE_READY ||
        __get_IPSR() != 0U)
    {
        return RESULT_STATE;
    }
    dma_done = xSemaphoreCreateBinary();
    if (dma_done == NULL)
    {
        return RESULT_NO_MEMORY;
    }
    lcd_events = xEventGroupCreate();
    if (lcd_events != NULL)
    {
        if (xTaskCreate(Lcd_Run, "ShowLCD", LCD_STACK_WORDS, NULL, LCD_PRIORITY,
                        &display_task) == pdPASS)
        {
            return Lcd_Request(LCD_ALL);
        }
        vEventGroupDelete(lcd_events);
        lcd_events = NULL;
    }
    vSemaphoreDelete(dma_done);
    dma_done = NULL;
    return RESULT_NO_MEMORY;
}
