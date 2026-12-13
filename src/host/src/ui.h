#ifndef UI_H
#define UI_H

/*====================================================================
 *  主机显示层
 *  ------------------------------------------------------------------
 *  4 个页面：
 *    P0 概览：场景 / 温湿度 / 门 / 灯 / 风扇 / 转速条
 *    P1 环境：AHT20 温湿度、光照、NTC 电压、传感器健康
 *    P2 执行：场景、门开了多久、下发值 vs 回报值、失效安全
 *    P3 系统：链路帧数/CRC/溢出、运行时间、版本
 *
 *  按键：短按翻页；长按切换场景（AUTO → HOME → NIGHT → AWAY）
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

#include "app.h"

void ui_init(host_state_t *hs);
void ui_splash(void);
void ui_tick(host_state_t *hs, uint32_t now);
void ui_page_next(host_state_t *hs);
void ui_toast(host_state_t *hs, const char *text, uint32_t now, uint32_t ms);
void ui_voice_listening(host_state_t *hs, uint32_t now);
void ui_voice_action(host_state_t *hs, const char *text, uint32_t now, uint32_t ms);
void ui_flush_step(void);

#endif /* UI_H */
