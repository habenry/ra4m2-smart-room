#ifndef SOFT_I2C_H
#define SOFT_I2C_H

/*====================================================================
 *  软件 I2C（GPIO 位翻转）
 *  ------------------------------------------------------------------
 *  为什么不用 FSP 的 I2C 栈：
 *   1) 板载 OLED 和 AHT20 分别在两组完全不同的引脚上，用硬件 I2C 要开
 *      两个 Stack，配置点错就全黑，排错成本高；
 *   2) 项目 1 已经实测：这套软件时序可以稳定点亮这块"不吃标准 SSD1306
 *      参数"的屏；
 *   3) 只有 100kHz 左右，刷一屏 ~120ms、读一次 AHT20 ~1ms，完全够用。
 *
 *  代价：占用 CPU。但我们没有 RTOS，主循环本来就在等，无所谓。
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

#include "hal_data.h"

typedef struct
{
    bsp_io_port_pin_t sda;
    bsp_io_port_pin_t scl;
} soft_i2c_t;

void si2c_init(const soft_i2c_t *bus);

/* 写：addr7 是 7 位地址（AHT20 是 0x38，OLED 是 0x3C） */
bool si2c_write(const soft_i2c_t *bus, uint8_t addr7,
                const uint8_t *data, uint16_t len, bool with_stop);

bool si2c_read(const soft_i2c_t *bus, uint8_t addr7,
               uint8_t *data, uint16_t len);

bool si2c_probe(const soft_i2c_t *bus, uint8_t addr7);

#endif /* SOFT_I2C_H */
