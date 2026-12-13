#include "hal_data.h"
#include <string.h>

#include "app_config.h"
#include "board.h"
#include "hw.h"
#include "comm.h"
#include "protocol.h"
#include "control.h"
#include "ui.h"
#include "app.h"
#include "aht20.h"
#include "analog.h"
#include "selftest.h"
#include "node_ui.h"
#include "rtc.h"

/*====================================================================
 *  入口
 *  ------------------------------------------------------------------
 *  三块板共用这一份工程，靠 app_config.h 里的 BOARD_ROLE 分角色：
 *
 *    板1 HOST : 收环境节点的数据 → 算场景/风扇/灯 → 显示 + 下发命令
 *    板2 ENV  : AHT20 + NTC + 光敏 + 门磁 → 每 250ms 上报
 *    板3 ACT  : 收主机的命令 → 风扇 PWM + 灯光；3 秒收不到命令自动关闭
 *==================================================================*/

#if (BOARD_ROLE == ROLE_HOST)
static void host_run(void);
#elif (BOARD_ROLE == ROLE_ENV)
static void env_run(void);
#else
static void act_run(void);
#endif

void hal_entry(void)
{
    board_init();

    board_printf("\r\n================================\r\n");
    board_printf("  SMART ROOM  (RA4M2 x3)\r\n");
    board_printf("  ROLE=%d  0=HOST 1=ENV 2=ACT\r\n", (int)BOARD_ROLE);
    board_printf("  FW v%u.%02u  built %s %s\r\n",
                 (unsigned)(FW_VERSION >> 8), (unsigned)(FW_VERSION & 0xFFu),
                 __DATE__, __TIME__);
    board_printf("================================\r\n");

    hw_init();

    /* 上电自检：协议 + 控制逻辑。串口会打印 PASS/FAIL，
     * 这一条能在 1 秒内证明"算法本身是对的"，不用等接完线。 */
    selftest_run();

#if (BOARD_ROLE == ROLE_HOST)
    host_run();
#elif (BOARD_ROLE == ROLE_ENV)
    env_run();
#else
    act_run();
#endif
}

/*====================================================================
 *  板 1：主机
 *==================================================================*/
#if (BOARD_ROLE == ROLE_HOST)

static host_state_t s_hs;

static void host_send_cmd(bool force)
{
    static uint8_t last_fan = 0xFFu;
    static bool    last_light = false;
    static uint32_t t_cmd = 0u;

    uint32_t now = board_millis();
    uint8_t  fan = s_hs.ctrl.fan_applied;
    bool     light = s_hs.ctrl.light;

    bool changed = (fan != last_fan) || (light != last_light);

    if (!force && !changed && ((uint32_t)(now - t_cmd) < HOST_CMD_MS))
    {
        return;
    }

    uint8_t p[2];
    p[0] = fan;
    p[1] = light ? 1u : 0u;

    if (comm_send(&g_link_b, ADDR_ACT, MSG_ACT_CMD, p, 2u))
    {
        last_fan   = fan;
        last_light = light;
        t_cmd      = now;
    }
}

static void host_on_env_msg(const proto_msg_t *m, uint32_t now)
{
    if (m->type == MSG_ENV_DATA)
    {
        if (m->len < 9u)
        {
            return;
        }

        int16_t  t_ctrl = proto_get_i16(&m->payload[0]);
        int16_t  rh     = proto_get_i16(&m->payload[2]);
        uint16_t lux    = proto_get_u16(&m->payload[4]);
        int16_t  t_aht  = proto_get_i16(&m->payload[6]);
        uint8_t  flags  = m->payload[8];

        bool ntc_ok = (flags & ENV_F_NTC_OK) != 0u;
        bool aht_ok = (flags & ENV_F_AHT_OK) != 0u;
        bool ldr_ok = (flags & ENV_F_LDR_OK) != 0u;
        bool door   = (flags & ENV_F_DOOR) != 0u;

        if (door != s_hs.ctrl.door_open)
        {
            control_on_door(&s_hs.ctrl, door, now);
            if (door)
            {
                board_buzzer_chirp();
                ui_toast(&s_hs, "DOOR OPEN -> WELCOME", now, 1500u);
            }
            else
            {
                ui_toast(&s_hs, "DOOR CLOSED", now, 1200u);
            }
        }

        s_hs.aht_ok = aht_ok;
        s_hs.ldr_ok = ldr_ok;
        s_hs.ntc_ok = ntc_ok;
        s_hs.lux    = lux;
        s_hs.aht_t_x100  = t_aht;
        s_hs.ntc_t_x100  = t_ctrl;
        s_hs.aht_rh_x100 = rh;

        control_apply_env(&s_hs.ctrl,
                          t_ctrl, ntc_ok,
                          t_aht, aht_ok,
                          rh, aht_ok,
                          lux, ldr_ok,
                          now);
    }
    else if (m->type == MSG_DOOR_EVT)
    {
        if (m->len >= 1u)
        {
            bool door = (m->payload[0] != 0u);
            if (door != s_hs.ctrl.door_open)
            {
                control_on_door(&s_hs.ctrl, door, now);
                if (door)
                {
                    board_buzzer_chirp();
                    ui_toast(&s_hs, "DOOR OPEN -> WELCOME", now, 1500u);
                }
                else
                {
                    ui_toast(&s_hs, "DOOR CLOSED", now, 1200u);
                }
            }
        }
    }
    else if (m->type == MSG_BOOT)
    {
        board_printf("[HOST] ENV node boot role=%u\r\n",
                     (unsigned)((m->len >= 1u) ? m->payload[0] : 0xFFu));
    }
    else
    {
        /* 其它类型忽略 */
    }
}

static void host_on_act_msg(const proto_msg_t *m, uint32_t now)
{
    if ((m->type == MSG_ACT_STATE) && (m->len >= 3u))
    {
        s_hs.act_ok       = true;
        s_hs.act_fan      = m->payload[0];
        s_hs.act_light    = (m->payload[1] != 0u);
        s_hs.act_failsafe = (m->payload[2] & ACT_F_FAILSAFE) != 0u;
        s_hs.act_last_ms  = now;
    }
    else if (m->type == MSG_BOOT)
    {
        board_printf("[HOST] ACT node boot role=%u\r\n",
                     (unsigned)((m->len >= 1u) ? m->payload[0] : 0xFFu));
    }
    else
    {
        /* 忽略 */
    }
}

static void host_refresh_stats(uint32_t now)
{
    s_hs.a_frames = g_link_a.rx_frames;
    s_hs.b_frames = g_link_b.rx_frames;
    s_hs.a_crc    = g_link_a.parser.crc_errors;
    s_hs.b_crc    = g_link_b.parser.crc_errors;
    s_hs.a_ovf    = g_link_a.rx_overflow;
    s_hs.b_ovf    = g_link_b.rx_overflow;

    s_hs.link_a_alive = (g_link_a.last_rx_ms != 0u) &&
                        ((uint32_t)(now - g_link_a.last_rx_ms) < LINK_TIMEOUT_MS);
    s_hs.link_b_alive = (g_link_b.last_rx_ms != 0u) &&
                        ((uint32_t)(now - g_link_b.last_rx_ms) < LINK_TIMEOUT_MS);

    if (s_hs.act_ok && ((uint32_t)(now - s_hs.act_last_ms) > LINK_TIMEOUT_MS))
    {
        s_hs.act_ok = false;
    }
}

static void host_run(void)
{
    uint32_t now = board_millis();

    memset(&s_hs, 0, sizeof(s_hs));
    s_hs.boot_ms = now;

    control_init(&s_hs.ctrl, now);

    comm_open(&g_link_a, LINK_A_CTRL, LINK_A_CFG, ADDR_HOST);
    comm_open(&g_link_b, LINK_B_CTRL, LINK_B_CFG, ADDR_HOST);

    ui_init(&s_hs);

    uint32_t t_ctrl = 0u;
    uint32_t t_boot = 0u;

    for (;;)
    {
        now = board_millis();

        proto_msg_t m;
        while (comm_poll(&g_link_a, &m, now))
        {
            host_on_env_msg(&m, now);
        }
        while (comm_poll(&g_link_b, &m, now))
        {
            host_on_act_msg(&m, now);
        }

        if ((uint32_t)(now - t_ctrl) >= HOST_CTRL_MS)
        {
            t_ctrl = now;
            control_update(&s_hs.ctrl, now);
        }

        host_send_cmd(false);

        /* 按键：短按翻页，长按换场景 */
        key_event_t k = board_key_tick(now);
        if (k == KEY_SHORT)
        {
            ui_page_next(&s_hs);
        }
        else if (k == KEY_LONG)
        {
            uint8_t sc = control_next_scene(s_hs.ctrl.scene);
            control_set_scene(&s_hs.ctrl, sc);
            ui_toast(&s_hs, control_scene_name(sc), now, 1500u);
            board_printf("[HOST] scene -> %s\r\n", control_scene_name(sc));
        }
        else
        {
            /* 无按键事件 */
        }

        /* 报警：超温 / 高湿 */
        board_buzzer_alarm(s_hs.ctrl.alarm_temp || s_hs.ctrl.alarm_humi);
        board_buzzer_tick(now);

        /* 每 3 秒广播一次自己的身份，方便串口看日志 */
        if ((uint32_t)(now - t_boot) >= 3000u)
        {
            t_boot = now;
            uint8_t p[3] = { (uint8_t)BOARD_ROLE,
                             (uint8_t)(FW_VERSION >> 8),
                             (uint8_t)(FW_VERSION & 0xFFu) };
            (void)comm_send(&g_link_a, ADDR_ENV, MSG_BOOT, p, 3u);
        }

        host_refresh_stats(now);
        ui_tick(&s_hs, now);
        ui_flush_step();
        board_led_tick(now);
    }
}

#endif /* ROLE_HOST */

/*====================================================================
 *  板 2：环境节点
 *==================================================================*/
#if (BOARD_ROLE == ROLE_ENV)

static void env_run(void)
{
    comm_open(&g_link_a, LINK_A_CTRL, LINK_A_CFG, ADDR_ENV);

    node_ui_init(ROLE_ENV);
    bool aht_ready = aht20_init();

    int16_t  ntc_t   = 0;
    int16_t  aht_t   = 0;
    int16_t  aht_rh  = 0;
    uint16_t lux     = 0u;
    uint16_t ntc_raw = 0u;
    uint16_t ldr_raw = UINT16_MAX;
    bool     ntc_ok  = false;
    bool     ldr_ok  = false;
    bool     aht_ok  = false;

    /* 门磁：上电先读一次，作为初始状态 */
    bool     door_raw    = hw_door_is_open();
    bool     door_stable = door_raw;
    uint32_t t_door_chg  = board_millis();

    uint32_t t_scan = 0u;
    uint32_t t_fast = 0u;
    uint32_t t_aht  = 0u;
    uint32_t t_boot = 0u;
    uint32_t t_ui   = 0u;
    bool     aht_first = true;

    for (;;)
    {
        uint32_t now = board_millis();

        /*---------------- 门磁：10ms 采样 + 30ms 消抖 ----------------*/
        if ((uint32_t)(now - t_scan) >= DOOR_SCAN_MS)
        {
            t_scan = now;

            bool r = hw_door_is_open();
            if (r != door_raw)
            {
                door_raw   = r;
                t_door_chg = now;
            }

            if (((uint32_t)(now - t_door_chg) >= DOOR_DEBOUNCE_MS) &&
                (door_stable != door_raw))
            {
                door_stable = door_raw;

                uint8_t p = door_stable ? 1u : 0u;
                (void)comm_send(&g_link_a, ADDR_HOST, MSG_DOOR_EVT, &p, 1u);
                board_printf("[ENV] door %s\r\n", door_stable ? "OPEN" : "CLOSED");
            }
        }

        /*---------------- 慢变量：AHT20（第一次立刻读，之后每 2 秒）----------------*/
        if (aht_ready &&
            (aht_first || ((uint32_t)(now - t_aht) >= ENV_AHT_MS)))
        {
            aht_first = false;
            t_aht = now;
            aht_ok = aht20_read(&aht_t, &aht_rh);
        }

        /*---------------- 快变量：250ms ----------------*/
        if ((uint32_t)(now - t_fast) >= ENV_FAST_MS)
        {
            t_fast = now;

            (void)analog_read(&ntc_t, &ntc_ok, &lux, &ldr_ok, &ntc_raw, &ldr_raw);

            /* 本项目已去掉 NTC：温度/湿度统一用 AHT20；LDR 仍保留。
             * 强制 ntc_ok=false，避免 P014 悬空时被误判成有效温度。 */
            ntc_ok = false;
            ntc_t  = 0;

            uint8_t p[9];
            proto_put_i16(&p[0], aht_t);
            proto_put_i16(&p[2], aht_rh);
            proto_put_u16(&p[4], lux);
            proto_put_i16(&p[6], aht_t);

            p[8] = 0u;
            if (door_stable)     { p[8] |= ENV_F_DOOR; }
            if (aht_ok)          { p[8] |= ENV_F_AHT_OK; }
            if (ldr_ok)          { p[8] |= ENV_F_LDR_OK; }

            (void)comm_send(&g_link_a, ADDR_HOST, MSG_ENV_DATA, p, 9u);
        }

        /*---------------- 上电头 3 秒广播身份 ----------------*/
        if ((uint32_t)(now - t_boot) >= 3000u)
        {
            t_boot = now;
            uint8_t p[3] = { (uint8_t)BOARD_ROLE,
                             (uint8_t)(FW_VERSION >> 8),
                             (uint8_t)(FW_VERSION & 0xFFu) };
            (void)comm_send(&g_link_a, ADDR_HOST, MSG_BOOT, p, 3u);
        }

        /*---------------- 收主机的心跳并丢弃 ----------------*/
        proto_msg_t m;
        while (comm_poll(&g_link_a, &m, now))
        {
            /* 目前主机不发命令给环境节点，收到什么都不动作 */
            if ((m.dst != ADDR_ENV) && (m.dst != 0xFFu))
            {
                continue;
            }
        }

        if ((uint32_t)(now - t_ui) >= UI_PERIOD_MS)
        {
            t_ui = now;
            node_ui_env(aht_ready, aht_ok,
                        aht_t, aht_rh,
                        ldr_ok, lux, ldr_raw,
                        door_stable,
                        g_link_a.tx_frames, g_link_a.rx_frames,
                        g_link_a.last_rx_ms, now);
        }
        node_ui_flush_step();

        board_led_tick(now);
    }
}

#endif /* ROLE_ENV */

/*====================================================================
 *  板 3：执行节点
 *==================================================================*/
#if (BOARD_ROLE == ROLE_ACT)

static void act_rtc_cli(void)
{
    static uint8_t n = 0u;
    static char    d[14];
    int c;

    while ((c = board_getc()) >= 0)
    {
        if ((c == 'T') || (c == 't'))
        {
            n = 0u;
            continue;
        }
        if ((c == '\r') || (c == '\n'))
        {
            /* 6 位 = 只设时间；14 位在下面立即处理 */
            if (n == 6u)
            {
                uint8_t hh = (uint8_t)(((d[0] - '0') * 10) + (d[1] - '0'));
                uint8_t mm = (uint8_t)(((d[2] - '0') * 10) + (d[3] - '0'));
                uint8_t ss = (uint8_t)(((d[4] - '0') * 10) + (d[5] - '0'));
                if (rtc_set_hms(hh, mm, ss))
                {
                    board_printf("[RTC] set %02u:%02u:%02u\r\n",
                                 (unsigned)hh, (unsigned)mm, (unsigned)ss);
                }
            }
            n = 0u;
            continue;
        }
        if ((c >= '0') && (c <= '9') && (n < 14u))
        {
            d[n++] = (char)c;
            if (n == 14u)
            {
                uint8_t yy = (uint8_t)(((d[2]-'0')*10) + (d[3]-'0'));
                uint8_t mo = (uint8_t)(((d[4]-'0')*10) + (d[5]-'0'));
                uint8_t dd = (uint8_t)(((d[6]-'0')*10) + (d[7]-'0'));
                uint8_t hh = (uint8_t)(((d[8]-'0')*10) + (d[9]-'0'));
                uint8_t mm = (uint8_t)(((d[10]-'0')*10) + (d[11]-'0'));
                uint8_t ss = (uint8_t)(((d[12]-'0')*10) + (d[13]-'0'));
                if (rtc_set_datetime(yy, mo, dd, hh, mm, ss))
                {
                    board_printf("[RTC] set 20%02u-%02u-%02u %02u:%02u:%02u\r\n",
                                 (unsigned)yy, (unsigned)mo, (unsigned)dd,
                                 (unsigned)hh, (unsigned)mm, (unsigned)ss);
                }
                n = 0u;
            }
        }
        else
        {
            n = 0u;
        }
    }
}

static void act_run(void)
{
    uint8_t  fan      = 0u;
    bool     light    = false;
    uint8_t  cmd_fan  = 0u;
    bool     cmd_light = false;
    bool     have_cmd = false;
    bool     failsafe = false;
    uint32_t t_cmd    = 0u;
    uint32_t t_state  = 0u;
    uint32_t t_boot   = 0u;
    uint32_t t_ui     = 0u;

    hw_fan_set(0u);
    hw_light_set(false);

    comm_open(&g_link_b, LINK_B_CTRL, LINK_B_CFG, ADDR_ACT);

    rtc_init();
    node_ui_init(ROLE_ACT);

    for (;;)
    {
        uint32_t now = board_millis();

        act_rtc_cli();

        proto_msg_t m;
        while (comm_poll(&g_link_b, &m, now))
        {
            if ((m.dst != ADDR_ACT) && (m.dst != 0xFFu))
            {
                continue;                   /* 不是发给我的，丢掉 */
            }

            if ((m.type == MSG_ACT_CMD) && (m.len >= 2u))
            {
                fan   = (m.payload[0] > 100u) ? 100u : m.payload[0];
                light = (m.payload[1] != 0u);
                cmd_fan   = fan;
                cmd_light = light;

                hw_fan_set(fan);
                hw_light_set(light);

                t_cmd    = now;
                have_cmd = true;

                if (failsafe)
                {
                    failsafe = false;
                    board_printf("[ACT] link back, failsafe cleared\r\n");
                }
            }
        }

        /*---------------- 失效安全：3 秒没有命令就全关 ----------------*/
        if (have_cmd && !failsafe &&
            ((uint32_t)(now - t_cmd) > ACT_FAILSAFE_MS))
        {
            failsafe = true;
            fan      = 0u;
            light    = false;
            hw_fan_set(0u);
            hw_light_set(false);
            board_printf("[ACT] !!! FAILSAFE: no command for 3s, outputs off\r\n");
        }

        /*---------------- 回报实际状态（主机用它确认闭环）----------------*/
        if ((uint32_t)(now - t_state) >= ACT_STATE_MS)
        {
            t_state = now;

            uint8_t p[3];
            p[0] = fan;
            p[1] = light ? 1u : 0u;
            p[2] = failsafe ? ACT_F_FAILSAFE : 0u;

            (void)comm_send(&g_link_b, ADDR_HOST, MSG_ACT_STATE, p, 3u);
        }

        if ((uint32_t)(now - t_boot) >= 3000u)
        {
            t_boot = now;
            uint8_t p[3] = { (uint8_t)BOARD_ROLE,
                             (uint8_t)(FW_VERSION >> 8),
                             (uint8_t)(FW_VERSION & 0xFFu) };
            (void)comm_send(&g_link_b, ADDR_HOST, MSG_BOOT, p, 3u);
        }

        if ((uint32_t)(now - t_ui) >= UI_PERIOD_MS)
        {
            t_ui = now;
            uint8_t hh, mm, ss, yy, mo, dd;
            rtc_get_hms(&hh, &mm, &ss);
            rtc_get_date(&yy, &mo, &dd);
            node_ui_act(have_cmd, cmd_fan, cmd_light,
                        fan, light, failsafe,
                        g_link_b.rx_frames, g_link_b.last_rx_ms,
                        t_cmd, now, hh, mm, ss, yy, mo, dd);
        }
        node_ui_flush_step();

        /* 执行节点没有空闲的 LED（P111 被 PWM 占了），不做心跳灯 */
    }
}

#endif /* ROLE_ACT */
