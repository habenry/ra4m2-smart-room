#ifndef BOARD_H
#define BOARD_H

/*====================================================================
 *  板级基础：SysTick 节拍、LED、按键、蜂鸣器、调试串口
 *  ------------------------------------------------------------------
 *  这些函数不关心"业务"，只提供最底层的能力。
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

#include "hal_data.h"

typedef enum
{
    KEY_NONE = 0,
    KEY_SHORT,          /* 短按：松手时报告一次        */
    KEY_LONG            /* 长按：按住超过 1.2 秒报告一次 */
} key_event_t;

void     board_init(void);                  /* 必须最先调用 */
uint32_t board_millis(void);
void     board_delay_ms(uint32_t ms);

/* CMSIS 的 SysTick 中断入口（1ms 节拍），在 board.c 里实现 */
void     SysTick_Handler(void);

/* 板载 LED：P111，高电平亮。
 * 注意：执行节点（ROLE_ACT）的 P111 是风扇 PWM，不能当 LED 用！ */
void     board_led(bool on);
void     board_led_tick(uint32_t now);      /* 500ms 闪一次的心跳 */

/* 蜂鸣器：P402，模块低电平触发（函数内部已反相） */
void     board_buzzer(bool on);
void     board_buzzer_tick(uint32_t now);
void     board_buzzer_chirp(void);          /* 开门"叮咚"两声 */
void     board_buzzer_alarm(bool on);       /* 超温报警：1Hz 连响 */

/* 按键：P000，按下为低。带 20ms 消抖 + 短按/长按识别 */
key_event_t board_key_tick(uint32_t now);

/* 调试串口 UART9（USB 那个口） */
int      board_printf(const char *fmt, ...);
void     uart_dbg_callback(uart_callback_args_t *p_args);
int      board_getc(void);

#endif /* BOARD_H */
