#ifndef HW_H
#define HW_H

/*====================================================================
 *  硬件抽象层：引脚分配 + 外设开关
 *  ------------------------------------------------------------------
 *  所有引脚都在这里用代码显式配置（R_IOPORT_PinCfg），不依赖 FSP 里
 *  点出来的 pin 配置。好处是：换电脑、换 FSP 版本、点了 Generate，
 *  引脚都不会变。
 *
 *  引脚依据：RA4M2_MINI 手册第 4 页 IO 预定义表 + 原理图 + 芯片 PFS 表
 *  （已用 FSP 的 PinCfgR7FA4M2AxxxFL.xml 逐个核对过功能）。
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

#include "hal_data.h"

/*---------------- 板载固定资源 ----------------*/
#define PIN_LED         BSP_IO_PORT_01_PIN_11   /* U2-2  用户 LED，高亮      */
#define PIN_KEY         BSP_IO_PORT_00_PIN_00   /* U1-14 用户按键，按下为低   */
#define PIN_BUZZER      BSP_IO_PORT_04_PIN_02   /* U1-2  蜂鸣器，低电平响     */

#define PIN_DBG_TX      BSP_IO_PORT_01_PIN_09   /* U2-12 UART9 TXD → CH340E  */
#define PIN_DBG_RX      BSP_IO_PORT_01_PIN_10   /* U2-13 UART9 RXD ← CH340E  */

/*---------------- 串口链路 ----------------*/
#define PIN_LINK_A_TX   BSP_IO_PORT_02_PIN_07   /* U2-17 SCI4 TXD            */
#define PIN_LINK_A_RX   BSP_IO_PORT_02_PIN_06   /* U2-16 SCI4 RXD            */
#define PIN_LINK_B_TX   BSP_IO_PORT_01_PIN_01   /* U1-11 SCI0 TXD            */
#define PIN_LINK_B_RX   BSP_IO_PORT_01_PIN_00   /* U1-10 SCI0 RXD            */

/*---------------- 主机 ----------------*/
#define PIN_OLED_SDA    BSP_IO_PORT_04_PIN_07   /* U1-7  板载 OLED 座 SDA    */
#define PIN_OLED_SCL    BSP_IO_PORT_04_PIN_08   /* U2-7  板载 OLED 座 SCL    */

/*---------------- 环境节点 ----------------*/
#define PIN_AHT_SDA     BSP_IO_PORT_03_PIN_02   /* U1-19 AHT20 SDA           */
#define PIN_AHT_SCL     BSP_IO_PORT_03_PIN_01   /* U1-18 AHT20 SCL           */
#define PIN_NTC         BSP_IO_PORT_00_PIN_14   /* U1-6  AN012 NTC 分压中点  */
#define PIN_LDR         BSP_IO_PORT_00_PIN_15   /* U1-13 AN013 光敏分压中点  */
#define PIN_DOOR        BSP_IO_PORT_00_PIN_02   /* U1-4  门磁（内部上拉）     */

/*---------------- 执行节点 ----------------*/
#define PIN_FAN         BSP_IO_PORT_01_PIN_11   /* U2-2  GPT3 GTIOCA → MOS   */
#define PIN_LIGHT       BSP_IO_PORT_04_PIN_09   /* U2-3  灯光 MOS            */

/*---------------- 外设实例（名字与 FSP 生成的一致）----------------*/
#define DBG_CTRL        (&g_uart9_ctrl)
#define DBG_CFG         (&g_uart9_cfg)
#define LINK_A_CTRL     (&g_uart4_ctrl)
#define LINK_A_CFG      (&g_uart4_cfg)
#define LINK_B_CTRL     (&g_uart0_ctrl)
#define LINK_B_CFG      (&g_uart0_cfg)

/*====================================================================
 *  接口
 *==================================================================*/
void hw_init(void);                 /* 按角色配引脚 + 打开需要的外设 */

void hw_light_set(bool on);
void hw_fan_set(uint8_t percent);   /* 0~100 */
void hw_fan_stop(void);

bool hw_adc_read(uint16_t *ntc_raw, uint16_t *ldr_raw);
bool hw_door_is_open(void);         /* true = 门开（磁铁离开） */

#endif /* HW_H */
