#include "board.h"
#include "hw.h"

#include <stdio.h>
#include <stdarg.h>
#include <stddef.h>

/*====================================================================
 *  1ms 系统节拍
 *  用 SysTick 而不是 FSP 的 AGT/GPT，是为了少开一个外设、少一个出错点。
 *  180MHz PLL → ICLK 90MHz → SysTick 每 90000 个周期进一次中断。
 *==================================================================*/
static volatile uint32_t s_ms;

void SysTick_Handler(void)
{
    s_ms++;
}

uint32_t board_millis(void)
{
    return s_ms;
}

void board_delay_ms(uint32_t ms)
{
    R_BSP_SoftwareDelay(ms, BSP_DELAY_UNITS_MILLISECONDS);
}

/*====================================================================
 *  调试串口
 *==================================================================*/
static volatile bool s_dbg_tx_done = true;

/* 调试串口接收环形缓冲：用于 ACT 的 T123456 设置时间命令 */
static volatile uint8_t s_rx_buf[64];
static volatile uint8_t s_rx_head;
static volatile uint8_t s_rx_tail;

void uart_dbg_callback(uart_callback_args_t *p_args)
{
    if (p_args == NULL)
    {
        return;
    }

    if (p_args->event == UART_EVENT_TX_COMPLETE)
    {
        s_dbg_tx_done = true;
    }
    else if (p_args->event == UART_EVENT_RX_CHAR)
    {
        uint8_t next = (uint8_t)((s_rx_head + 1u) & 63u);
        if (next != s_rx_tail)
        {
            s_rx_buf[s_rx_head] = (uint8_t)p_args->data;
            s_rx_head = next;
        }
    }
}

int board_getc(void)
{
    if (s_rx_tail == s_rx_head)
    {
        return -1;
    }
    uint8_t c = s_rx_buf[s_rx_tail];
    s_rx_tail = (uint8_t)((s_rx_tail + 1u) & 63u);
    return (int)c;
}

int board_printf(const char *fmt, ...)
{
    char    buf[160];
    va_list ap;

    va_start(ap, fmt);
    int n = vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    if (n <= 0)
    {
        return n;
    }
    if (n > (int)sizeof(buf) - 1)
    {
        n = (int)sizeof(buf) - 1;
    }

    s_dbg_tx_done = false;
    if (FSP_SUCCESS != R_SCI_UART_Write(DBG_CTRL, (uint8_t const *)buf, (uint32_t)n))
    {
        return -1;
    }

    /* 等发完，带超时：万一串口异常，也不能把整个系统卡死在这里 */
    uint32_t guard = 0u;
    while (!s_dbg_tx_done && (guard < 100000u))
    {
        guard++;
        R_BSP_SoftwareDelay(10u, BSP_DELAY_UNITS_MICROSECONDS);
    }
    return n;
}

/*====================================================================
 *  初始化
 *==================================================================*/
void board_init(void)
{
    /* 先把工程里生成的引脚配置应用一遍（只有 SWD 两个脚），
     * 随后各模块再按角色改自己用到的脚 —— 这样即使 FSP 里点错了，
     * 代码里的配置也会把它覆盖回来。 */
    (void)R_IOPORT_Open(&g_ioport_ctrl, &g_bsp_pin_cfg);

    SysTick_Config(SystemCoreClock / 1000u);

    /* 调试串口：UART9，P109/P110，与板载 CH340E 并联 */
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, PIN_DBG_TX,
                          (uint32_t)(IOPORT_CFG_PERIPHERAL_PIN | IOPORT_PERIPHERAL_SCI1_3_5_7_9));
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, PIN_DBG_RX,
                          (uint32_t)(IOPORT_CFG_PERIPHERAL_PIN | IOPORT_PERIPHERAL_SCI1_3_5_7_9));
    (void)R_SCI_UART_Open(DBG_CTRL, DBG_CFG);

    /* 蜂鸣器：先拉高 = 不响（模块低电平触发） */
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, PIN_BUZZER,
                          (uint32_t)(IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_HIGH));

    R_BSP_SoftwareDelay(50u, BSP_DELAY_UNITS_MILLISECONDS);   /* 等电源稳定 */
}

/*====================================================================
 *  板载 LED（P111）
 *==================================================================*/
void board_led(bool on)
{
    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, PIN_LED,
                            on ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);
}

void board_led_tick(uint32_t now)
{
    board_led(((now / 500u) & 1u) != 0u);
}

/*====================================================================
 *  蜂鸣器：一个极简的"节奏播放器"
 *    chirp  —— 开门提示音：80ms 响 / 70ms 停，两声
 *    alarm  —— 报警：150ms 响 / 850ms 停，一直重复
 *==================================================================*/
typedef struct
{
    uint8_t  phase;         /* 0=停 1=响 */
    uint8_t  left;          /* 还剩几次（0 且 repeat=0 表示播完） */
    bool     repeat;
    bool     alarm_mode;
    uint16_t on_ms;
    uint16_t off_ms;
    uint32_t next_ms;
} buzzer_t;

static buzzer_t s_buz;

static void buzzer_hw(bool on)
{
    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, PIN_BUZZER,
                            on ? BSP_IO_LEVEL_LOW : BSP_IO_LEVEL_HIGH);
}

void board_buzzer(bool on)
{
    buzzer_hw(on);
}

static void buzzer_start(uint16_t on_ms, uint16_t off_ms, uint8_t times, bool repeat)
{
    s_buz.phase   = 0u;
    s_buz.left    = times;
    s_buz.repeat  = repeat;
    s_buz.on_ms   = on_ms;
    s_buz.off_ms  = off_ms;
    s_buz.next_ms = board_millis();
}

void board_buzzer_chirp(void)
{
    if (s_buz.alarm_mode)
    {
        return;                             /* 报警优先，不打断 */
    }
    buzzer_start(80u, 70u, 2u, false);
}

void board_buzzer_alarm(bool on)
{
    if (on)
    {
        if (!s_buz.alarm_mode)
        {
            s_buz.alarm_mode = true;
            buzzer_start(150u, 850u, 0u, true);
        }
    }
    else if (s_buz.alarm_mode)
    {
        s_buz.alarm_mode = false;
        s_buz.left       = 0u;
        s_buz.repeat     = false;
        s_buz.phase      = 0u;
        buzzer_hw(false);
    }
    else
    {
        /* 没在报警，什么也不做 */
    }
}

void board_buzzer_tick(uint32_t now)
{
    if ((s_buz.phase == 0u) && (s_buz.left == 0u) && (!s_buz.repeat))
    {
        buzzer_hw(false);
        return;
    }
    if ((int32_t)(now - s_buz.next_ms) < 0)
    {
        return;                             /* 还没到下一个边沿 */
    }

    if (s_buz.phase == 0u)
    {
        s_buz.phase   = 1u;
        s_buz.next_ms = now + s_buz.on_ms;
        buzzer_hw(true);
    }
    else
    {
        s_buz.phase   = 0u;
        s_buz.next_ms = now + s_buz.off_ms;
        buzzer_hw(false);

        if (s_buz.left > 0u)
        {
            s_buz.left--;
        }
        if ((s_buz.left == 0u) && (!s_buz.repeat))
        {
            s_buz.phase = 0u;
        }
    }
}

/*====================================================================
 *  按键：P000
 *  ------------------------------------------------------------------
 *  20ms 消抖；按下超过 1.2 秒算长按（只报一次），松手不再报短按。
 *  这样"短按翻页 / 长按换场景"不会互相打架。
 *==================================================================*/
#define KEY_LONG_MS 1200u

key_event_t board_key_tick(uint32_t now)
{
    static bool     raw_last   = false;
    static bool     stable     = false;
    static uint32_t t_change   = 0u;
    static uint32_t t_press    = 0u;
    static bool     long_fired = false;

    bsp_io_level_t lv = BSP_IO_LEVEL_HIGH;
    (void)R_IOPORT_PinRead(&g_ioport_ctrl, PIN_KEY, &lv);
    bool raw = (lv == BSP_IO_LEVEL_LOW);    /* 板上已上拉，按下为低 */

    if (raw != raw_last)
    {
        raw_last = raw;
        t_change = now;
    }

    key_event_t ev = KEY_NONE;

    if (((uint32_t)(now - t_change) >= 20u) && (stable != raw))
    {
        stable = raw;
        if (stable)
        {
            t_press    = now;
            long_fired = false;
        }
        else if (!long_fired)
        {
            ev = KEY_SHORT;                 /* 松手时才算短按 */
        }
        else
        {
            /* 长按已报过，松手不再报 */
        }
    }

    if (stable && !long_fired && ((uint32_t)(now - t_press) >= KEY_LONG_MS))
    {
        long_fired = true;
        ev = KEY_LONG;
    }

    return ev;
}
