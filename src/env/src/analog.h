#ifndef ANALOG_H
#define ANALOG_H

/*====================================================================
 *  模拟量：NTC 热敏电阻 + 光敏电阻
 *  ------------------------------------------------------------------
 *  两路都是"上拉电阻 + 传感器对地"的分压，接法由我们自己在面包板上搭，
 *  极性是确定的，不需要"猜模块是哪种接法"：
 *
 *    NTC ：3V3 ── 10k ──┬── P014(AN012)     温度↑ → R_ntc↓ → 电压↓
 *                        └── NTC ── GND
 *
 *    光敏：3V3 ── GL5528 ─┬── P015(AN013)    光↑ → R_ldr↓ → 电压↑
 *                         └── 10k ── GND
 *
 *  注意两路极性相反：NTC 越热电压越低；光敏越亮电压越高。
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

/* 读一次（内部做 8 次平均）；返回 false 表示 ADC 打不开 */
bool analog_read(int16_t *ntc_x100, bool *ntc_ok,
                 uint16_t *lux_pct, bool *lux_ok,
                 uint16_t *ntc_raw_out, uint16_t *ldr_raw_out);

/* 给 UI 显示用：把原始值换算成电压 */
float analog_raw_to_volt(uint16_t raw);

#endif /* ANALOG_H */
