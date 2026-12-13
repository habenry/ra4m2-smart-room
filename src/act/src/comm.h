#ifndef COMM_H
#define COMM_H

/*====================================================================
 *  串口链路层
 *  ------------------------------------------------------------------
 *  两条点对点链路：
 *      LINK A = SCI4 (P207 TX / P206 RX)  主机 ↔ 环境节点
 *      LINK B = SCI0 (P101 TX / P100 RX)  主机 ↔ 执行节点
 *
 *  为什么不用一条总线挂三个设备：
 *    三块板并在一对 TX/RX 上时，一个节点说话，另一个节点的 TX 还在
 *    拉高电平，两边"顶牛"，主机会收到乱码。点对点永远不会撞车。
 *
 *  中断里只做一件事：把字节塞进环形缓冲。解析全部在主循环做。
 *  这样即使正在刷 OLED（一页约 12ms），也不会丢字节。
 *==================================================================*/

#include <stdint.h>
#include <stdbool.h>

#include "hal_data.h"
#include "protocol.h"
#include "app_config.h"

typedef struct
{
    uint8_t            id;              /* 本机地址 */
    uart_ctrl_t       *ctrl;
    const uart_cfg_t  *cfg;

    volatile uint16_t  head;
    volatile uint16_t  tail;
    uint8_t            buf[LINK_RING_SIZE];

    proto_parser_t     parser;
    volatile bool      tx_busy;

    volatile uint32_t  rx_frames;
    volatile uint32_t  tx_frames;
    volatile uint32_t  rx_overflow;
    volatile uint32_t  last_rx_ms;
} link_t;

extern link_t g_link_a;                 /* SCI4 */
extern link_t g_link_b;                 /* SCI0 */

void comm_open(link_t *lk, uart_ctrl_t *ctrl, const uart_cfg_t *cfg, uint8_t self_id);

bool comm_send(link_t *lk, uint8_t dst, uint8_t type,
               const uint8_t *payload, uint8_t len);

bool comm_poll(link_t *lk, proto_msg_t *msg, uint32_t now);

/* FSP 里给两个 UART 填的回调名 */
void uart_a_callback(uart_callback_args_t *p_args);
void uart_b_callback(uart_callback_args_t *p_args);

#endif /* COMM_H */
