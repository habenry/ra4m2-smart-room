#include "voice.h"
#include "hal_data.h"
#include "board.h"

#include <string.h>

/* P302 = SCI2 TXD2, P301 = SCI2 RXD2（HOST U1-19 / U1-18） */
#define PIN_VOICE_TX    BSP_IO_PORT_03_PIN_02
#define PIN_VOICE_RX    BSP_IO_PORT_03_PIN_01

static volatile uint8_t s_rx[64];
static volatile uint8_t s_head;
static volatile uint8_t s_tail;

void uart_voice_callback(uart_callback_args_t *p_args)
{
    if ((p_args != NULL) && (p_args->event == UART_EVENT_RX_CHAR))
    {
        uint8_t next = (uint8_t)((s_head + 1u) & 63u);
        if (next != s_tail)
        {
            s_rx[s_head] = (uint8_t)p_args->data;
            s_head = next;
        }
    }
}

void voice_init(void)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, PIN_VOICE_TX,
                          (uint32_t)(IOPORT_CFG_PERIPHERAL_PIN | IOPORT_PERIPHERAL_SCI0_2_4_6_8));
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, PIN_VOICE_RX,
                          (uint32_t)(IOPORT_CFG_PERIPHERAL_PIN | IOPORT_PERIPHERAL_SCI0_2_4_6_8));

    fsp_err_t err = R_SCI_UART_Open(&g_uart2_ctrl, &g_uart2_cfg);
    board_printf("[VOICE] UART2 %s (P301 RX / P302 TX)\r\n",
                 (FSP_SUCCESS == err) ? "OK" : "FAIL");
}

static uint8_t ascii_to_cmd(const char *s)
{
    if (strcmp(s, "LIGHT_ON") == 0)  { return VOICE_CMD_LIGHT_ON; }
    if (strcmp(s, "LIGHT_OFF") == 0) { return VOICE_CMD_LIGHT_OFF; }
    if (strcmp(s, "FAN_UP") == 0)    { return VOICE_CMD_FAN_UP; }
    if (strcmp(s, "FAN_DOWN") == 0)  { return VOICE_CMD_FAN_DOWN; }
    if (strcmp(s, "FAN_ON") == 0)    { return VOICE_CMD_FAN_ON; }
    if (strcmp(s, "FAN_OFF") == 0)   { return VOICE_CMD_FAN_OFF; }
    if (strcmp(s, "REST") == 0)      { return VOICE_CMD_REST; }
    if (strcmp(s, "WAKE") == 0)      { return VOICE_CMD_WAKE; }
    
    
    return 0u;
}

bool voice_poll(uint8_t *cmd, uint32_t now)
{
    static char line[20];
    static uint8_t n;
    static uint8_t last_cmd;
    static uint32_t last_ms;

    while (s_tail != s_head)
    {
        uint8_t b = s_rx[s_tail];
        s_tail = (uint8_t)((s_tail + 1u) & 63u);

        uint8_t c = 0u;

        /* 单字节命令 */
        if ((b >= VOICE_CMD_LIGHT_ON) && (b <= VOICE_CMD_WAKE))
        {
            c = b;
        }
        /* ASCII 行命令：LIGHT_ON\n 等 */
        else if ((b == '\r') || (b == '\n'))
        {
            line[n] = '\0';
            c = ascii_to_cmd(line);
            n = 0u;
        }
        else if ((b >= 32u) && (b < 127u) && (n < (sizeof(line) - 1u)))
        {
            line[n++] = (char)b;
        }

        if (c != 0u)
        {
            /* 同一个命令 400ms 内只认一次，防止模块重复发 */
            if ((c != last_cmd) || ((uint32_t)(now - last_ms) >= 400u))
            {
                last_cmd = c;
                last_ms  = now;
                if (cmd != NULL) { *cmd = c; }
                return true;
            }
        }
    }
    return false;
}
