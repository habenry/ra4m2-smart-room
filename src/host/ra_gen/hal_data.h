/*====================================================================
 *  hal_data.h —— 外设实例声明
 *  ------------------------------------------------------------------
 *  这个文件平时由 FSP 的 "Generate Project Content" 生成。
 *  本项目把它固定下来（内容与 FSP 生成风格完全一致），原因是：
 *    · 工程要能在"新建的空工程 + 拷源码"下直接编译，不依赖谁去点配置；
 *    · 三块板共用同一套外设实例（用不到的不 Open 就行），
 *      这样一份工程能编出三个角色的固件。
 *
 *  如果你在 FSP 里点 Generate 覆盖了它，请从 源码\ra_gen\ 拷回来。
 *==================================================================*/
#ifndef HAL_DATA_H_
#define HAL_DATA_H_

#include <stdint.h>
#include "bsp_api.h"
#include "common_data.h"
#include "r_adc.h"
#include "r_adc_api.h"
#include "r_sci_uart.h"
#include "r_uart_api.h"
#include "r_gpt.h"
#include "r_timer_api.h"

FSP_HEADER

/*---------------- ADC（环境节点：AN012 / AN013）----------------*/
extern const adc_instance_t       g_adc0;
extern adc_instance_ctrl_t        g_adc0_ctrl;
extern const adc_cfg_t            g_adc0_cfg;
extern const adc_channel_cfg_t    g_adc0_channel_cfg;

/*---------------- UART9（调试口，与 CH340E 并联）----------------*/
extern const uart_instance_t      g_uart9;
extern sci_uart_instance_ctrl_t   g_uart9_ctrl;
extern const uart_cfg_t           g_uart9_cfg;
extern const sci_uart_extended_cfg_t g_uart9_cfg_extend;

/*---------------- SCI4（链路 A：主机 ↔ 环境节点）----------------*/
/*---------------- SCI2（语音模块）----------------*/
extern const uart_instance_t      g_uart2;
extern sci_uart_instance_ctrl_t   g_uart2_ctrl;
extern const uart_cfg_t           g_uart2_cfg;
extern const sci_uart_extended_cfg_t g_uart2_cfg_extend;

extern const uart_instance_t      g_uart4;
extern sci_uart_instance_ctrl_t   g_uart4_ctrl;
extern const uart_cfg_t           g_uart4_cfg;
extern const sci_uart_extended_cfg_t g_uart4_cfg_extend;

/*---------------- SCI0（链路 B：主机 ↔ 执行节点）----------------*/
extern const uart_instance_t      g_uart0;
extern sci_uart_instance_ctrl_t   g_uart0_ctrl;
extern const uart_cfg_t           g_uart0_cfg;
extern const sci_uart_extended_cfg_t g_uart0_cfg_extend;

/*---------------- GPT3（执行节点：风扇 PWM）----------------*/
extern const timer_instance_t     g_timer3;
extern gpt_instance_ctrl_t        g_timer3_ctrl;
extern const timer_cfg_t          g_timer3_cfg;
extern const gpt_extended_cfg_t   g_timer3_extend;

void hal_entry(void);
void g_hal_init(void);

/* 串口回调（名字必须与 board.c / comm.c 里的函数一致） */
void uart_dbg_callback(uart_callback_args_t *p_args);
void uart_a_callback(uart_callback_args_t *p_args);
void uart_b_callback(uart_callback_args_t *p_args);
void uart_voice_callback(uart_callback_args_t *p_args);

FSP_FOOTER
#endif /* HAL_DATA_H_ */
