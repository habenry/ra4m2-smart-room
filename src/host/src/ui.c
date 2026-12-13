#include "ui.h"
#include "oled.h"
#include "board.h"
#include "analog.h"

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

/*====================================================================
 *  小工具
 *==================================================================*/
static void fmt_signed100(char *out, size_t n, int16_t v)
{
    bool neg = (v < 0);
    int32_t a = neg ? -(int32_t)v : (int32_t)v;
    (void)snprintf(out, n, "%s%ld.%02ld", neg ? "-" : "",
                   (long)(a / 100), (long)(a % 100));
}

static void line6(uint8_t x, uint8_t y, const char *fmt, ...)
{
    char    buf[24];
    va_list ap;

    va_start(ap, fmt);
    (void)vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    oled_text6(x, y, buf);
}

static uint8_t text6_w(const char *s)
{
    return (uint8_t)(strlen(s) * 6u);
}

/* 反白标题栏：左边标题，右边场景，最右页码 */
static void page_title(const char *title, const char *right, uint8_t page)
{
    char pg[8];

    oled_rect(0u, 0u, OLED_W, 12u, true);
    if (title != NULL) { oled_text6_inv(2u, 0u, title); }

    (void)snprintf(pg, sizeof(pg), "%u/4", (unsigned)page);
    oled_text6_inv((uint8_t)(OLED_W - text6_w(pg) - 2u), 0u, pg);

    if ((right != NULL) && (right[0] != '\0'))
    {
        uint8_t rx = (uint8_t)(OLED_W - text6_w(pg) - 8u - text6_w(right));
        if (rx > (uint8_t)(text6_w(title) + 8u)) { oled_text6_inv(rx, 0u, right); }
    }
}

/*--------------------------------------------------------------------
 *  动画状态：风扇条缓动 + 峰值保持
 *------------------------------------------------------------------*/
static int32_t  s_fan_vis;
static int32_t  s_fan_peak;
static uint32_t s_peak_hold_ms;
static uint32_t s_anim_last_ms;

static void anim_tick(host_state_t *hs, uint32_t now)
{
    int32_t target = (int32_t)hs->ctrl.fan_applied;

    if (s_anim_last_ms == 0u)
    {
        s_fan_vis = target;
    }
    s_anim_last_ms = now;

    /* 每 100ms 走剩余差的 1/3，约 0.3s 到位，比直接跳自然；
     * 差值为 1~2 时 C 的整数除法会得到 0，必须至少走 1，否则会永远多 2%。 */
    int32_t diff = target - s_fan_vis;
    if (diff > 0)
    {
        int32_t step = diff / 3;
        if (step < 1) { step = 1; }
        s_fan_vis += step;
        if (s_fan_vis > target) { s_fan_vis = target; }
    }
    else if (diff < 0)
    {
        int32_t step = (-diff) / 3;
        if (step < 1) { step = 1; }
        s_fan_vis -= step;
        if (s_fan_vis < target) { s_fan_vis = target; }
    }

    if (target > s_fan_peak)
    {
        s_fan_peak    = target;
        s_peak_hold_ms = now;
    }
    else if ((uint32_t)(now - s_peak_hold_ms) > 2000u)
    {
        if (s_fan_peak > 0)
        {
            s_fan_peak--;
        }
    }
}

static void fmt_uptime(char *out, size_t n, uint32_t ms)
{
    uint32_t s = ms / 1000u;
    (void)snprintf(out, n, "%02lu:%02lu:%02lu",
                   (unsigned long)(s / 3600u),
                   (unsigned long)((s / 60u) % 60u),
                   (unsigned long)(s % 60u));
}

/*====================================================================
 *  初始化 + 开机画面
 *==================================================================*/
void ui_init(host_state_t *hs)
{
    bool ok = oled_init();

    oled_clear();
    oled_text8(0u, 0u, "SMART ROOM");
    oled_text6(0u, 20u, "RA4M2 x3  FSP6");
    oled_text6(0u, 34u, ok ? "OLED OK" : "OLED NO ACK");
    oled_text6(0u, 46u, "v1.00  booting");

    /* 开机进度条：0→100%，约 0.6s，不再是一屏静态字 */
    for (uint8_t p = 0u; p <= 100u; p = (uint8_t)(p + 20u))
    {
        oled_bar(0u, 56u, OLED_W, 7u, p);
        oled_flush_all();
        R_BSP_SoftwareDelay(60u, BSP_DELAY_UNITS_MILLISECONDS);
    }
    oled_text6(0u, 46u, "v1.00  READY ");
    oled_flush_all();
    R_BSP_SoftwareDelay(180u, BSP_DELAY_UNITS_MILLISECONDS);

    s_fan_vis       = 0;
    s_fan_peak      = 0;
    s_peak_hold_ms  = 0u;
    s_anim_last_ms  = 1u;   /* 非 0：首帧从 0 缓动到目标，而不是直接跳 */

    if (!ok)
    {
        board_printf("[UI] OLED no ACK -> check the 4-pin socket\r\n");
    }

    hs->page        = 0u;
    hs->toast       = NULL;
    hs->toast_until = 0u;
    hs->voice_ui_mode  = 0u;
    hs->voice_ui_until = 0u;
    hs->voice_ui_text  = NULL;
}

void ui_splash(void)
{
    /* 预留：以后想加开机动画写这里 */
}

void ui_page_next(host_state_t *hs)
{
    hs->page = (uint8_t)((hs->page + 1u) % 4u);
}

void ui_toast(host_state_t *hs, const char *text, uint32_t now, uint32_t ms)
{
    hs->toast       = text;
    hs->toast_until = now + ms;
}

void ui_voice_listening(host_state_t *hs, uint32_t now)
{
    hs->voice_ui_mode  = 1u;
    hs->voice_ui_until = now + 8000u;
    hs->voice_ui_text  = NULL;
}

void ui_voice_action(host_state_t *hs, const char *text, uint32_t now, uint32_t ms)
{
    hs->voice_ui_mode  = 2u;
    hs->voice_ui_until = now + ms;
    hs->voice_ui_text  = text;
}

static void draw_voice(host_state_t *hs, uint32_t now)
{
    char dot[5] = ".  ";
    uint8_t n = (uint8_t)(((now / 250u) % 4u) + 1u);
    for (uint8_t i = 0u; i < 3u; i++)
    {
        dot[i] = (i < n) ? '.' : ' ';
    }
    dot[3] = '\0';

    oled_clear();
    oled_text6(2u, 0u, "VOICE");
    oled_hline(0u, 12u, OLED_W);

    const char *txt = (hs->voice_ui_mode == 1u) ? "LISTENING" : hs->voice_ui_text;
    if (txt == NULL) { txt = "VOICE"; }

    uint8_t w = (uint8_t)(strlen(txt) * 8u);
    uint8_t x = (w < OLED_W) ? (uint8_t)((OLED_W - w) / 2u) : 0u;
    oled_text8(x, 26u, txt);
    oled_text6(52u, 52u, dot);
}

/*====================================================================
 *  四个页面
 *==================================================================*/
static void draw_main(host_state_t *hs, uint32_t now)
{
    char buf[16];
    const control_t *c = &hs->ctrl;

    /* 标题栏 */
    if ((hs->toast != NULL) && ((int32_t)(now - hs->toast_until) < 0))
    {
        page_title(hs->toast, "", 1u);
    }
    else
    {
        page_title("SMART ROOM", control_scene_name(c->scene), 1u);
    }

    /* 大号温湿度 */
    fmt_signed100(buf, sizeof(buf), c->t_valid ? c->t_x100 : 0);
    oled_text8(0u, 14u, "T");
    oled_text8(8u, 14u, buf);
    oled_text8((uint8_t)(8u + 8u * strlen(buf)), 14u, "C");

    fmt_signed100(buf, sizeof(buf), c->rh_valid ? c->rh_x100 : 0);
    oled_text8(68u, 14u, "H");
    oled_text8(76u, 14u, buf);
    oled_text8((uint8_t)(76u + 8u * strlen(buf)), 14u, "%");

    /* 门 / 灯 */
    line6(0u, 32u, "DOOR %-4s LIGHT %s",
          c->door_open ? "OPEN" : "SHUT",
          c->light ? "ON" : "OFF");

    /* 风扇：数字和条都走缓动，另画一个峰值刻度 */
    line6(0u, 44u, "FAN %3u%% %-4s A%c B%c",
          (unsigned)s_fan_vis,
          c->fan_reason,
          hs->link_a_alive ? '+' : '-',
          hs->link_b_alive ? '+' : '-');

    oled_bar(0u, 56u, OLED_W, 7u, (uint8_t)((s_fan_vis < 0) ? 0 : ((s_fan_vis > 100) ? 100 : s_fan_vis)));

    if (s_fan_peak > 0)
    {
        uint8_t px = (uint8_t)(((uint32_t)s_fan_peak * (OLED_W - 1u)) / 100u);
        oled_hline(px, 55u, 2u);
    }
}

static void draw_env(host_state_t *hs)
{
    char t[12];
    char h[12];

    page_title("ENVIRONMENT", "", 2u);

    fmt_signed100(t, sizeof(t), hs->ctrl.t_x100);
    fmt_signed100(h, sizeof(h), hs->ctrl.rh_x100);

    oled_text8(0u, 14u, "T");
    oled_text8(8u, 14u, t);
    oled_text8((uint8_t)(8u + 8u * strlen(t)), 14u, "C");

    oled_text8(68u, 14u, "H");
    oled_text8(76u, 14u, h);
    oled_text8((uint8_t)(76u + 8u * strlen(h)), 14u, "%");

    line6(0u, 30u, "LIGHT %3u%% DOOR %s",
          (unsigned)hs->lux, hs->ctrl.door_open ? "OPEN" : "SHUT");
    line6(0u, 42u, "AHT %s LDR %s",
          hs->aht_ok ? "OK" : "--",
          hs->ldr_ok ? "OK" : "--");
    line6(0u, 52u, "RAW%4u RX%lu",
          (unsigned)hs->ldr_raw, (unsigned long)hs->a_frames);
}

static void draw_act(host_state_t *hs, uint32_t now)
{
    const control_t *c = &hs->ctrl;

    page_title("ACTUATOR", control_scene_name(c->scene), 3u);

    if (c->door_open)
    {
        uint32_t s = (uint32_t)(now - c->door_change_ms) / 1000u;
        line6(0u, 14u, "DOOR    OPEN %lus", (unsigned long)s);
    }
    else
    {
        line6(0u, 14u, "DOOR    SHUT");
    }

    line6(0u, 26u, "FAN CMD %3u%% ACT %3u%%",
          (unsigned)c->fan_applied, (unsigned)hs->act_fan);
    line6(0u, 38u, "LIGHT %-3s %s",
          c->light ? "ON" : "OFF",
          hs->act_failsafe ? "!FAILSAFE" : (hs->act_ok ? "NODE OK" : "NO REPLY"));
    line6(0u, 50u, "B F=%lu", (unsigned long)hs->b_frames);
}

static void draw_sys(host_state_t *hs, uint32_t now)
{
    char up[16];
    fmt_uptime(up, sizeof(up), now - hs->boot_ms);

    page_title("SYSTEM", "v1.00", 4u);
    line6(0u, 14u, "LINK A %s F=%lu", hs->link_a_alive ? "OK" : "--",
          (unsigned long)hs->a_frames);
    line6(0u, 26u, "LINK B %s F=%lu", hs->link_b_alive ? "OK" : "--",
          (unsigned long)hs->b_frames);
    line6(0u, 38u, "CRC %u/%u OVF %lu/%lu",
          (unsigned)hs->a_crc, (unsigned)hs->b_crc,
          (unsigned long)hs->a_ovf, (unsigned long)hs->b_ovf);
    line6(0u, 50u, "UP %s %s", up, control_scene_name(hs->ctrl.scene));
}

/*====================================================================
 *  周期任务：刷屏 + CSV
 *==================================================================*/
static void print_csv(host_state_t *hs, uint32_t now)
{
    char t[12];
    char h[12];
    fmt_signed100(t, sizeof(t), hs->ctrl.t_x100);
    fmt_signed100(h, sizeof(h), hs->ctrl.rh_x100);

    board_printf("%lu,%s,%d,%s,%s,%u,%s,%u,%s,%u,%s,%lu,%lu,%u\r\n",
                 (unsigned long)((now - hs->boot_ms) / 1000u),
                 control_scene_name(hs->ctrl.scene),
                 hs->ctrl.door_open ? 1 : 0,
                 t, h,
                 (unsigned)hs->lux,
                 hs->ctrl.alarm_temp ? "TEMP" : "",
                 (unsigned)hs->ctrl.fan_applied,
                 hs->ctrl.light ? "ON" : "OFF",
                 (unsigned)hs->act_fan,
                 hs->act_light ? "ON" : "OFF",
                 (unsigned long)hs->a_frames,
                 (unsigned long)hs->b_frames,
                 (unsigned)hs->ctrl.alarm_door ? 1u : 0u);
}

void ui_tick(host_state_t *hs, uint32_t now)
{
    static uint32_t t_draw = 0u;
    static uint32_t t_csv  = 0u;

    if ((uint32_t)(now - t_draw) >= UI_PERIOD_MS)
    {
        t_draw = now;

        anim_tick(hs, now);

        if ((hs->voice_ui_mode != 0u) &&
            ((int32_t)(now - hs->voice_ui_until) >= 0))
        {
            hs->voice_ui_mode = 0u;
            hs->voice_ui_text = NULL;
        }

        if (hs->voice_ui_mode != 0u)
        {
            draw_voice(hs, now);
        }
        else
        {
            oled_clear();
            switch (hs->page)
            {
                case 1u:  draw_env(hs);          break;
                case 2u:  draw_act(hs, now);     break;
                case 3u:  draw_sys(hs, now);     break;
                default:  draw_main(hs, now);    break;
            }
        }
    }

    if ((uint32_t)(now - t_csv) >= CSV_PERIOD_MS)
    {
        t_csv = now;
        print_csv(hs, now);
    }
}

void ui_flush_step(void)
{
    (void)oled_flush_step();
}
