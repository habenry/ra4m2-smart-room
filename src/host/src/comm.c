#include "comm.h"
#include "board.h"

#include <stddef.h>
#include <string.h>

/*====================================================================
 *  两条链路（初始化时只打开当前角色用到的那条/两条）
 *==================================================================*/
link_t g_link_a;
link_t g_link_b;

/*--------------------------------------------------------------------
 *  环形缓冲：只用 head/tail，天然是一生产者（中断）一消费者（主循环），
 *  不需要关中断。
 *------------------------------------------------------------------*/
static void link_push(link_t *lk, uint8_t b)
{
    uint16_t next = (uint16_t)((lk->head + 1u) & (LINK_RING_SIZE - 1u));
    if (next != lk->tail)
    {
        lk->buf[lk->head] = b;
        lk->head = next;
    }
    else
    {
        lk->rx_overflow++;                  /* 满了就丢，绝不覆盖旧数据 */
    }
}

static void link_on_event(link_t *lk, uart_callback_args_t *p_args)
{
    switch (p_args->event)
    {
        case UART_EVENT_RX_CHAR:
            link_push(lk, (uint8_t)p_args->data);
            break;

        case UART_EVENT_TX_COMPLETE:
            lk->tx_busy = false;
            break;

        default:
            break;
    }
}

void uart_a_callback(uart_callback_args_t *p_args)
{
    link_on_event(&g_link_a, p_args);
}

void uart_b_callback(uart_callback_args_t *p_args)
{
    link_on_event(&g_link_b, p_args);
}

/*====================================================================
 *  打开链路
 *==================================================================*/
void comm_open(link_t *lk, uart_ctrl_t *ctrl, const uart_cfg_t *cfg, uint8_t self_id)
{
    memset(lk, 0, sizeof(*lk));
    lk->id    = self_id;
    lk->ctrl  = ctrl;
    lk->cfg   = cfg;
    lk->head  = 0u;
    lk->tail  = 0u;
    lk->tx_busy = false;

    proto_parser_init(&lk->parser);

    fsp_err_t err = R_SCI_UART_Open(lk->ctrl, lk->cfg);
    if (FSP_SUCCESS != err)
    {
        /* 打开失败就在这里报出来：后面通信不通时，一眼能看出不是协议问题 */
        board_printf("[COMM] open link(id=%u) failed err=%d\r\n",
                     (unsigned)self_id, (int)err);
    }
}

/*====================================================================
 *  发送一帧（阻塞到发完，最长等 200ms）
 *  帧很小（≤23 字节，115200 下约 2ms），不会影响 50ms 的控制周期。
 *==================================================================*/
bool comm_send(link_t *lk, uint8_t dst, uint8_t type,
               const uint8_t *payload, uint8_t len)
{
    uint8_t  frame[PROTO_MAX_FRAME];
    uint16_t n;

    if (lk == NULL)
    {
        return false;
    }

    n = proto_encode(frame, lk->id, dst, type, payload, len);
    if (n == 0u)
    {
        return false;
    }

    uint32_t guard = 0u;
    while (lk->tx_busy && (guard < 20000u))
    {
        guard++;
        R_BSP_SoftwareDelay(10u, BSP_DELAY_UNITS_MICROSECONDS);
    }
    if (lk->tx_busy)
    {
        return false;                       /* 上一帧一直没发完，放弃本次 */
    }

    lk->tx_busy = true;
    if (FSP_SUCCESS != R_SCI_UART_Write(lk->ctrl, frame, (uint32_t)n))
    {
        lk->tx_busy = false;
        return false;
    }

    guard = 0u;
    while (lk->tx_busy && (guard < 20000u))
    {
        guard++;
        R_BSP_SoftwareDelay(10u, BSP_DELAY_UNITS_MICROSECONDS);
    }

    if (lk->tx_busy)
    {
        return false;                       /* 发送没完成，不能算成功 */
    }

    lk->tx_frames++;
    return true;
}

/*====================================================================
 *  从环形缓冲里取帧
 *==================================================================*/
bool comm_poll(link_t *lk, proto_msg_t *msg, uint32_t now)
{
    while (lk->tail != lk->head)
    {
        uint8_t b = lk->buf[lk->tail];
        lk->tail = (uint16_t)((lk->tail + 1u) & (LINK_RING_SIZE - 1u));

        if (proto_parser_feed(&lk->parser, b, msg))
        {
            lk->rx_frames++;
            lk->last_rx_ms = now;
            return true;
        }
    }
    return false;
}
