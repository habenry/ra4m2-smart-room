#include "analog.h"
#include "hw.h"
#include "app_config.h"

#include <math.h>
#include <stddef.h>

/*====================================================================
 *  滑动平均：4 点，两路独立
 *==================================================================*/
static uint16_t s_ntc_win[4];
static uint16_t s_ldr_win[4];
static uint8_t  s_idx;
static uint8_t  s_fill;

static uint16_t avg4(const uint16_t *w)
{
    uint32_t sum = 0u;
    uint8_t  n   = (s_fill < 4u) ? ((s_fill == 0u) ? 1u : s_fill) : 4u;

    for (uint8_t i = 0u; i < n; i++)
    {
        sum += w[i];
    }
    return (uint16_t)(sum / n);
}

/*====================================================================
 *  NTC：B 值公式
 *      R = R_pull * V / (Vref - V)
 *      T = 1 / (1/T0 + ln(R/R0)/B) - 273.15
 *==================================================================*/
static int16_t ntc_to_celsius_x100(uint16_t raw, bool *ok)
{
    float v = ((float)raw * ADC_VREF) / ADC_FULL_SCALE;

    if ((v <= 0.05f) || (v >= (ADC_VREF - 0.05f)))
    {
        *ok = false;
        return 0;
    }

    float r = NTC_R_FIXED * v / (ADC_VREF - v);

    if (r <= 1.0f)
    {
        *ok = false;
        return 0;
    }

    float inv_t = (1.0f / NTC_T0_K) + (logf(r / NTC_R0) / NTC_B);
    float c     = (1.0f / inv_t) - 273.15f;

    int16_t t_x100 = (int16_t)(c * 100.0f);

    if ((t_x100 < NTC_TEMP_MIN_X100) || (t_x100 > NTC_TEMP_MAX_X100))
    {
        *ok = false;
        return 0;
    }

    *ok = true;
    return t_x100;
}

/*====================================================================
 *  读一次
 *==================================================================*/
bool analog_read(int16_t *ntc_x100, bool *ntc_ok,
                 uint16_t *lux_pct, bool *lux_ok,
                 uint16_t *ntc_raw_out, uint16_t *ldr_raw_out)
{
    uint32_t sum_n = 0u;
    uint32_t sum_l = 0u;

    for (uint8_t i = 0u; i < 8u; i++)
    {
        uint16_t a = 0u;
        uint16_t b = 0u;
        if (!hw_adc_read(&a, &b))
        {
            /* 读失败不能留下上一帧的有效标志/旧读数。 */
            *ntc_x100 = 0;
            *ntc_ok   = false;
            *lux_pct  = 0u;
            *lux_ok   = false;
            if (ntc_raw_out != NULL) { *ntc_raw_out = UINT16_MAX; }
            if (ldr_raw_out != NULL) { *ldr_raw_out = UINT16_MAX; }
            s_idx  = 0u;
            s_fill = 0u;
            return false;
        }
        sum_n += a;
        sum_l += b;
    }

    uint16_t rn = (uint16_t)(sum_n / 8u);
    uint16_t rl = (uint16_t)(sum_l / 8u);

    /* 4 点滑动平均 */
    s_ntc_win[s_idx] = rn;
    s_ldr_win[s_idx] = rl;
    s_idx = (uint8_t)((s_idx + 1u) & 3u);
    if (s_fill < 4u)
    {
        s_fill++;
    }

    uint16_t fn = avg4(s_ntc_win);
    uint16_t fl = avg4(s_ldr_win);

    if (ntc_raw_out != NULL)
    {
        *ntc_raw_out = fn;
    }
    if (ldr_raw_out != NULL)
    {
        *ldr_raw_out = fl;
    }

    *ntc_x100 = ntc_to_celsius_x100(fn, ntc_ok);

    /* 光敏在上、10k 在下：越亮电压越高，直接按比例给 0~100% */
    if ((fl >= 5u) && (fl <= 4090u))
    {
        *lux_pct = (uint16_t)(((uint32_t)fl * 100u) / 4095u);
        *lux_ok  = true;
    }
    else
    {
        *lux_pct = 0u;
        *lux_ok  = false;
    }

    return true;
}

float analog_raw_to_volt(uint16_t raw)
{
    return ((float)raw * ADC_VREF) / ADC_FULL_SCALE;
}
