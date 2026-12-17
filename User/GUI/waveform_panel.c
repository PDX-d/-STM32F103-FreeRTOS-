#include "waveform_panel.h"
#include "display.h"
#include "scale_panel.h"
#include "cursor_panel.h"
#include "ADCWaveform.h"
#include "dmm.h"

ResultT WaveformPanel_Draw(void)
{
    ResultT result = Lcd_CheckReady();
    if (result != RESULT_OK)
    {
        return result;
    }
    static WaveFrameT frame;
    result = Waveform_Read(&frame);
    if (result != RESULT_OK)
    {
        return result;
    }
    ScaleT scale;
    result = ScalePanel_Read(&scale);
    if (result != RESULT_OK)
    {
        return result;
    }
    CursorT cursor;
    result = CursorPanel_Read(&cursor);
    if (result != RESULT_OK)
    {
        return result;
    }
    DmmDataT data;
    result = Dmm_GetData(&data);
    if (result != RESULT_OK)
    {
        return result;
    }
    WaveformParamTypeDef params = {.Waveform = frame.samples,
                                   .WaveLength = WAVE_SAMPLES,
                                   .SampleRate = frame.rate_hz,
                                   .XScale = scale.seconds,
                                   .YScale = scale.volts,
                                   .CursorX1Pct = cursor.x1,
                                   .CursorX2Pct = cursor.x2,
                                   .CursorY1Pct = cursor.y1,
                                   .CursorY2Pct = cursor.y2,
                                   .Trigger = data.trigger};
    lcd_draw_waveform(&params);
    return Lcd_CheckReady();
}
