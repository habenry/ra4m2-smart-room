#include "oled.h"
#include "oledfont.h"
#include "soft_i2c.h"
#include "hw.h"
#include "app_config.h"

#include <string.h>

#define OLED_ADDR7  0x3Cu

static const soft_i2c_t s_bus =
{
    .sda = PIN_OLED_SDA,
    .scl = PIN_OLED_SCL,
};

static uint8_t s_fb[OLED_PAGES][OLED_W];
static uint8_t s_sent[OLED_PAGES][OLED_W];
static bool    s_ready;
static bool    s_dirty;
static uint8_t s_flush_page;

/*====================================================================
 *  底层：命令 / 数据
 *==================================================================*/
static void oled_cmd(const uint8_t *cmds, uint16_t n)
{
    uint8_t buf[32];
    if (n > (uint16_t)(sizeof(buf) - 1u))
    {
        n = (uint16_t)(sizeof(buf) - 1u);
    }
    buf[0] = 0x00u;                     /* 后面全是命令 */
    memcpy(&buf[1], cmds, n);
    (void)si2c_write(&s_bus, OLED_ADDR7, buf, (uint16_t)(n + 1u), true);
}

static void oled_data(const uint8_t *data, uint16_t n)
{
    uint8_t buf[OLED_W + 1u];
    if (n > OLED_W)
    {
        n = OLED_W;
    }
    buf[0] = 0x40u;                     /* 后面全是显存数据 */
    memcpy(&buf[1], data, n);
    (void)si2c_write(&s_bus, OLED_ADDR7, buf, (uint16_t)(n + 1u), true);
}

/*====================================================================
 *  初始化
 *==================================================================*/
bool oled_init(void)
{
    si2c_init(&s_bus);

    s_ready = si2c_probe(&s_bus, OLED_ADDR7);
    if (!s_ready)
    {
        return false;
    }

    static const uint8_t seq[] =
    {
        0xAEu,                          /* 关显示               */
        0x00u, 0x10u, 0xB0u,            /* 列 0 / 页 0          */
        0x81u, 0x5Fu,                   /* 对比度               */
        0x20u, 0x02u,                   /* 页寻址模式           */
        0xA1u, 0xC0u,                   /* 左右/上下方向        */
        0xA4u, 0xA6u,                   /* 正常显示（非反白）   */
        0xA8u, 0x3Fu,                   /* 1/64 占空            */
        0xD3u, 0x00u,                   /* 显示偏移             */
        0xD5u, 0x80u,                   /* 时钟分频             */
        0xD9u, 0x22u,                   /* 预充电               */
        0xDAu, 0x10u,                   /* COM 引脚             */
        0xDBu, 0x30u,                   /* VCOMH                */
        0x8Du, 0x72u,                   /* 电荷泵 9V（关键）    */
        0xAFu                           /* 开显示               */
    };
    oled_cmd(seq, (uint16_t)sizeof(seq));

    memset(s_fb, 0, sizeof(s_fb));
    memset(s_sent, 0xFF, sizeof(s_sent));   /* 强制第一次全刷 */
    s_dirty = true;
    s_flush_page = 0u;
    return true;
}

/*====================================================================
 *  画图
 *==================================================================*/
void oled_clear(void)
{
    memset(s_fb, 0, sizeof(s_fb));
    s_dirty = true;
    s_flush_page = 0u;
}

/* 溶解淡出的一步：按 (x+y)&3 的棋盘格清掉 1/4 像素。
 * 连续调用 q=0..3，四步后整屏变黑，用于翻页过渡。 */
void oled_clear_quarter(uint8_t q)
{
    q &= 3u;
    for (uint8_t page = 0u; page < OLED_PAGES; page++)
    {
        for (uint8_t x = 0u; x < OLED_W; x++)
        {
            uint8_t mask = 0u;
            for (uint8_t bit = 0u; bit < 8u; bit++)
            {
                uint8_t y = (uint8_t)(page * 8u + bit);
                if (((x + y) & 3u) == q)
                {
                    mask |= (uint8_t)(1u << bit);
                }
            }
            s_fb[page][x] &= (uint8_t)~mask;
        }
    }
    s_dirty = true;
}

void oled_pixel(uint8_t x, uint8_t y)
{
    if ((x < OLED_W) && (y < OLED_H))
    {
        s_fb[y >> 3u][x] |= (uint8_t)(1u << (y & 7u));
        s_dirty = true;
    }
}

void oled_pixel_clear(uint8_t x, uint8_t y)
{
    if ((x < OLED_W) && (y < OLED_H))
    {
        s_fb[y >> 3u][x] &= (uint8_t)~(1u << (y & 7u));
        s_dirty = true;
    }
}

void oled_hline(uint8_t x, uint8_t y, uint8_t w)
{
    for (uint8_t i = 0u; i < w; i++)
    {
        oled_pixel((uint8_t)(x + i), y);
    }
}

void oled_rect(uint8_t x, uint8_t y, uint8_t w, uint8_t h, bool fill)
{
    if ((w == 0u) || (h == 0u))
    {
        return;
    }

    if (fill)
    {
        for (uint8_t yy = 0u; yy < h; yy++)
        {
            oled_hline(x, (uint8_t)(y + yy), w);
        }
    }
    else
    {
        oled_hline(x, y, w);
        oled_hline(x, (uint8_t)(y + h - 1u), w);
        for (uint8_t yy = 0u; yy < h; yy++)
        {
            oled_pixel(x, (uint8_t)(y + yy));
            oled_pixel((uint8_t)(x + w - 1u), (uint8_t)(y + yy));
        }
    }
}

void oled_bar(uint8_t x, uint8_t y, uint8_t w, uint8_t h, uint8_t percent)
{
    if (percent > 100u)
    {
        percent = 100u;
    }

    oled_rect(x, y, w, h, false);

    uint8_t inner = (w > 2u) ? (uint8_t)(w - 2u) : 0u;
    uint8_t fill  = (uint8_t)(((uint16_t)inner * percent) / 100u);

    if (fill > 0u)
    {
        oled_rect((uint8_t)(x + 1u), (uint8_t)(y + 1u), fill,
                  (uint8_t)((h > 2u) ? (h - 2u) : 1u), true);
    }
}

/*====================================================================
 *  文字
 *==================================================================*/
void oled_text6(uint8_t x, uint8_t y, const char *s)
{
    if (s == NULL)
    {
        return;
    }

    while ((*s != '\0') && (x < OLED_W))
    {
        uint8_t ch = (uint8_t)(*s);
        if ((ch < 32u) || (ch > 126u))
        {
            ch = (uint8_t)'?';
        }
        const unsigned char *g = font6x12[ch - 32u];

        for (uint8_t col = 0u; col < 6u; col++)
        {
            uint8_t upper = g[col];
            uint8_t lower = g[col + 6u];

            for (uint8_t bit = 0u; bit < 8u; bit++)
            {
                if (((upper >> bit) & 1u) != 0u)
                {
                    oled_pixel((uint8_t)(x + col), (uint8_t)(y + bit));
                }
            }
            for (uint8_t bit = 0u; bit < 4u; bit++)
            {
                if (((lower >> bit) & 1u) != 0u)
                {
                    oled_pixel((uint8_t)(x + col), (uint8_t)(y + 8u + bit));
                }
            }
        }

        x = (uint8_t)(x + 6u);
        s++;
    }
    s_dirty = true;
}

void oled_text6_inv(uint8_t x, uint8_t y, const char *s)
{
    if (s == NULL)
    {
        return;
    }

    while ((*s != '\0') && (x < OLED_W))
    {
        uint8_t ch = (uint8_t)(*s);
        if ((ch < 32u) || (ch > 126u))
        {
            ch = (uint8_t)'?';
        }
        const unsigned char *g = font6x12[ch - 32u];

        for (uint8_t col = 0u; col < 6u; col++)
        {
            uint8_t upper = g[col];
            uint8_t lower = g[col + 6u];

            for (uint8_t bit = 0u; bit < 8u; bit++)
            {
                if (((upper >> bit) & 1u) != 0u)
                {
                    oled_pixel_clear((uint8_t)(x + col), (uint8_t)(y + bit));
                }
            }
            for (uint8_t bit = 0u; bit < 4u; bit++)
            {
                if (((lower >> bit) & 1u) != 0u)
                {
                    oled_pixel_clear((uint8_t)(x + col), (uint8_t)(y + 8u + bit));
                }
            }
        }

        x = (uint8_t)(x + 6u);
        s++;
    }
    s_dirty = true;
}

void oled_text8(uint8_t x, uint8_t y, const char *s)
{
    if (s == NULL)
    {
        return;
    }

    while ((*s != '\0') && (x < OLED_W))
    {
        uint8_t ch = (uint8_t)(*s);
        if ((ch < 32u) || (ch > 126u))
        {
            ch = (uint8_t)'?';
        }
        const unsigned char *g = font8x16[ch - 32u];

        for (uint8_t col = 0u; col < 8u; col++)
        {
            uint8_t upper = g[col];
            uint8_t lower = g[col + 8u];

            for (uint8_t bit = 0u; bit < 8u; bit++)
            {
                if (((upper >> bit) & 1u) != 0u)
                {
                    oled_pixel((uint8_t)(x + col), (uint8_t)(y + bit));
                }
                if (((lower >> bit) & 1u) != 0u)
                {
                    oled_pixel((uint8_t)(x + col), (uint8_t)(y + 8u + bit));
                }
            }
        }

        x = (uint8_t)(x + 8u);
        s++;
    }
    s_dirty = true;
}

/*====================================================================
 *  刷新
 *==================================================================*/
static bool flush_one_page(uint8_t page)
{
    if (memcmp(s_fb[page], s_sent[page], OLED_W) == 0)
    {
        return false;
    }

    uint8_t pos[3];
    pos[0] = (uint8_t)(0xB0u + page);
    pos[1] = 0x00u;
    pos[2] = 0x10u;
    oled_cmd(pos, 3u);
    oled_data(&s_fb[page][0], OLED_W);
    memcpy(s_sent[page], s_fb[page], OLED_W);

    return true;
}

bool oled_flush_step(void)
{
    if (!s_ready || !s_dirty)
    {
        return false;
    }

    while (s_flush_page < OLED_PAGES)
    {
        uint8_t page = s_flush_page;
        s_flush_page++;

        if (flush_one_page(page))
        {
            return true;                /* 发一页就回去跑控制，别让屏拖慢系统 */
        }
    }

    s_dirty = false;
    return false;
}

void oled_flush_all(void)
{
    if (!s_ready)
    {
        return;
    }
    for (uint8_t p = 0u; p < OLED_PAGES; p++)
    {
        (void)flush_one_page(p);
    }
    s_dirty = false;
    s_flush_page = OLED_PAGES;
}
