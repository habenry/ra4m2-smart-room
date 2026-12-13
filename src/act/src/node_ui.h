#ifndef NODE_UI_H
#define NODE_UI_H

/*====================================================================
 *  从节点 OLED 状态页（板 2 ENV / 板 3 ACT）
 *  ------------------------------------------------------------------
 *  三块板都带 0.96" OLED，主机用 ui.c 的四页界面；
 *  两个从节点用这个精简状态页，显示：
 *    - 与主机的链路是否还活着（主机心跳/命令的最后时间）
 *    - 传感器数据是否在更新（ENV）
 *    - 命令是否收到、输出多少（ACT）
 *    - 串口收发帧计数，方便判断"数据有没有传回"
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

void node_ui_init(uint8_t role);

void node_ui_env(bool aht_ready, bool aht_ok,
                 int16_t t_aht, int16_t rh,
                 bool ldr_ok, uint16_t lux, uint16_t ldr_raw,
                 bool door,
                 uint32_t tx_frames, uint32_t rx_frames,
                 uint32_t last_rx_ms, uint32_t now);

void node_ui_act(bool have_cmd, uint8_t cmd_fan, bool cmd_light,
                 uint8_t fan, bool light, bool failsafe,
                 uint32_t rx_frames, uint32_t last_rx_ms,
                 uint32_t last_cmd_ms, uint32_t now,
                 uint8_t hh, uint8_t mm, uint8_t ss,
                 uint8_t yy, uint8_t mo, uint8_t dd);

void node_ui_flush_step(void);

#endif /* NODE_UI_H */
