#include "node_ui.h"
#include "oled.h"
#include "board.h"
#include "app_config.h"

#include <stdio.h>
#include <string.h>

/*====================================================================
 *  小工具
 *==================================================================*/
static void fmt_temp(char *out, size_t n, int16_t v)
{
    bool neg = (v < 0);
    int32_t a = neg ? -(int32_t)v : (int32_t)v;

    (void)snprintf(out, n, "%s%ld.%02ld",
                   neg ? "-" : "",
                   (long)(a / 100),
                   (long)(a % 100));
}

static uint32_t age_s(uint32_t now, uint32_t t)
{
    if (t == 0u)
    {
        return 0xFFFFFFFFu;
    }
    return (uint32_t)(now - t) / 1000u;
}

/*====================================================================
 *  开机画面
 *==================================================================*/
void node_ui_init(uint8_t role)
{
    bool ok = oled_init();

    oled_clear();

    if (role == ROLE_ENV)
    {
        oled_text8(0u, 0u, "ENV NODE");
        oled_text6(0u, 20u, "RA4M2 EN v1.00");
        oled_text6(0u, 34u, ok ? "OLED OK" : "OLED NO ACK");
        oled_text6(0u, 48u, "waiting host...");
    }
    else
    {
        oled_text8(0u, 0u, "ACT NODE");
        oled_text6(0u, 20u, "RA4M2 EN v1.00");
        oled_text6(0u, 34u, ok ? "OLED OK" : "OLED NO ACK");
        oled_text6(0u, 48u, "waiting cmd...");
    }

    oled_flush_all();

    board_printf("[UI] node OLED %s\r\n", ok ? "OK" : "NO ACK");
}

/*====================================================================
 *  板 2 ENV
 *==================================================================*/
void node_ui_env(bool aht_ready, bool aht_ok,
                 int16_t t_aht, int16_t rh,
                 bool ldr_ok, uint16_t lux, uint16_t ldr_raw,
                 bool door,
                 uint32_t tx_frames, uint32_t rx_frames,
                 uint32_t last_rx_ms, uint32_t now)
{
    char buf[24];
    char t[12];
    char h[12];

    /* 关键：每次重画先清显存并复位 s_flush_page，
     * 否则 oled_flush_all() 之后 s_flush_page 停在 8，状态页永远刷不上去。 */
    oled_clear();

    uint32_t hb = age_s(now, last_rx_ms);
    bool     link = (last_rx_ms != 0u) && (hb != 0xFFFFFFFFu) && (hb < 5u);

    if (last_rx_ms == 0u)
    {
        oled_text6(0u, 0u, "LINK A --  HB--");
    }
    else
    {
        (void)snprintf(buf, sizeof(buf), "LINK A %s  HB%lus",
                       link ? "OK" : "--",
                       (unsigned long)hb);
        oled_text6(0u, 0u, buf);
    }

    if (aht_ready && aht_ok)
    {
        fmt_temp(t, sizeof(t), t_aht);
        fmt_temp(h, sizeof(h), rh);
    }
    else
    {
        (void)snprintf(t, sizeof(t), "--.-");
        (void)snprintf(h, sizeof(h), "--.-");
    }

    (void)snprintf(buf, sizeof(buf), "T%sC", t);
    oled_text8(0u, 12u, buf);
    (void)snprintf(buf, sizeof(buf), "H%s%%", h);
    oled_text8(64u, 12u, buf);

    if (ldr_ok)
    {
        (void)snprintf(buf, sizeof(buf), "LUX%3u  DOOR %s",
                       (unsigned)lux, door ? "OPEN" : "SHUT");
    }
    else
    {
        (void)snprintf(buf, sizeof(buf), "LUX---  DOOR %s",
                       door ? "OPEN" : "SHUT");
    }
    oled_text6(0u, 28u, buf);

    (void)snprintf(buf, sizeof(buf), "AHT %s  TX%lu",
                   (aht_ready && aht_ok) ? "OK" : "--",
                   (unsigned long)tx_frames);
    oled_text6(0u, 40u, buf);

    if (ldr_raw <= 4095u)
    {
        (void)snprintf(buf, sizeof(buf), "RAW%4u RX%lu",
                       (unsigned)ldr_raw, (unsigned long)rx_frames);
    }
    else
    {
        (void)snprintf(buf, sizeof(buf), "RAW---- RX%lu",
                       (unsigned long)rx_frames);
    }
    oled_text6(0u, 52u, buf);
}

/*====================================================================
 *  板 3 ACT
 *==================================================================*/
void node_ui_act(bool have_cmd, uint8_t cmd_fan, bool cmd_light,
                 uint8_t fan, bool light, bool failsafe,
                 uint32_t rx_frames, uint32_t last_rx_ms,
                 uint32_t last_cmd_ms, uint32_t now)
{
    char buf[24];
    uint32_t link_age = age_s(now, last_rx_ms);
    uint32_t cmd_age  = age_s(now, last_cmd_ms);
    bool     link = (last_rx_ms != 0u) && (link_age != 0xFFFFFFFFu) && (link_age < 2u);

    oled_clear();

    if (last_rx_ms == 0u)
    {
        oled_text6(0u, 0u, "LINK B --");
    }
    else
    {
        (void)snprintf(buf, sizeof(buf), "LINK B %s", link ? "OK" : "--");
        oled_text6(0u, 0u, buf);
    }

    (void)snprintf(buf, sizeof(buf), "FAN%3u%%  LIGHT %s",
                   (unsigned)fan,
                   light ? "ON" : "OFF");
    oled_text6(0u, 12u, buf);

    if (have_cmd)
    {
        (void)snprintf(buf, sizeof(buf), "CMD F%u L%u",
                       (unsigned)cmd_fan,
                       cmd_light ? 1u : 0u);
    }
    else
    {
        (void)snprintf(buf, sizeof(buf), "CMD --");
    }
    oled_text6(0u, 26u, buf);

    if (have_cmd)
    {
        (void)snprintf(buf, sizeof(buf), "RX%lu AGE%lus",
                       (unsigned long)rx_frames,
                       (unsigned long)cmd_age);
    }
    else
    {
        (void)snprintf(buf, sizeof(buf), "RX%lu AGE--",
                       (unsigned long)rx_frames);
    }
    oled_text6(0u, 38u, buf);

    oled_text6(0u, 50u, failsafe ? "!FAILSAFE" : "FS --");
}

/*====================================================================
 *  分页刷新
 *==================================================================*/
void node_ui_flush_step(void)
{
    (void)oled_flush_step();
}
