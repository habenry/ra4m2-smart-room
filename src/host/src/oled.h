#ifndef OLED_DRV_H
#define OLED_DRV_H

/*====================================================================
 *  0.96" OLED（SSD1306，128x64，I2C 0x3C）
 *  ------------------------------------------------------------------
 *  显存 1KB，画完再"分页刷新"到屏上。
 *  初始化参数来自仓库 DEMO 实测能亮的那一套（这块屏不吃标准参数，
 *  0x8D 0x72 / 0xDA 0x10 / 0xD9 0x22 / 0xDB 0x30 一个都不能改）。
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

#define OLED_W      128u
#define OLED_H      64u
#define OLED_PAGES  (OLED_H / 8u)

bool oled_init(void);               /* 返回 false = 屏没有应答 */
void oled_clear(void);
void oled_clear_quarter(uint8_t q);

void oled_pixel(uint8_t x, uint8_t y);
void oled_pixel_clear(uint8_t x, uint8_t y);
void oled_hline(uint8_t x, uint8_t y, uint8_t w);
void oled_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool fill);
void oled_bar(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t percent);

/* 6x12 小字：每行 21 个字符 */
void oled_text6(uint8_t x, uint8_t y, const char *s);
void oled_text6_inv(uint8_t x, uint8_t y, const char *s);
/* 8x16 大字：每行 16 个字符 */
void oled_text8(uint8_t x, uint8_t y, const char *s);

/* 每调用一次最多发一页（约 12ms），不阻塞主循环；返回 true 表示还没发完 */
bool oled_flush_step(void);
void oled_flush_all(void);

#endif /* OLED_DRV_H */
