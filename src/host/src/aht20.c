#include "aht20.h"
#include "soft_i2c.h"
#include "hw.h"
#include "board.h"
#include "app_config.h"

#include <stddef.h>

static const soft_i2c_t s_bus =
{
    .sda = PIN_AHT_SDA,
    .scl = PIN_AHT_SCL,
};

static bool    s_present;
static int32_t s_t_filt;
static int32_t s_rh_filt;
static bool    s_filt_init;

/*====================================================================
 *  初始化
 *==================================================================*/
bool aht20_init(void)
{
    si2c_init(&s_bus);

    board_delay_ms(50);                 /* 手册要求上电 ≥40ms 再发命令 */

    s_present = si2c_probe(&s_bus, AHT20_ADDR7);
    if (!s_present)
    {
        board_printf("[AHT20] no ACK at 0x38 (check VCC/GND/SDA/SCL)\r\n");
        return false;
    }

    /* 软复位：0xBA，然后等 20ms */
    uint8_t rst = 0xBAu;
    (void)si2c_write(&s_bus, AHT20_ADDR7, &rst, 1u, true);
    board_delay_ms(20);

    /* 校准 + 初始化：0xBE 0x08 0x00，然后等 10ms */
    uint8_t init_cmd[3] = { 0xBEu, 0x08u, 0x00u };
    (void)si2c_write(&s_bus, AHT20_ADDR7, init_cmd, 3u, true);
    board_delay_ms(10);

    /* 读状态，看 bit3（已校准）*/
    uint8_t st = 0u;
    for (uint8_t retry = 0u; retry < 3u; retry++)
    {
        if (!si2c_read(&s_bus, AHT20_ADDR7, &st, 1u))
        {
            board_delay_ms(5);
            continue;
        }
        if ((st & 0x08u) != 0u)
        {
            break;
        }
        (void)si2c_write(&s_bus, AHT20_ADDR7, init_cmd, 3u, true);
        board_delay_ms(10);
    }

    s_filt_init = false;

    board_printf("[AHT20] init ok, status=0x%02X\r\n", (unsigned)st);
    return ((st & 0x08u) != 0u);
}

/*====================================================================
 *  读一次
 *==================================================================*/
bool aht20_read(int16_t *temp_x100, int16_t *humi_x100)
{
    if (!s_present || (temp_x100 == NULL) || (humi_x100 == NULL))
    {
        return false;
    }

    uint8_t trig[3] = { 0xACu, 0x33u, 0x00u };
    if (!si2c_write(&s_bus, AHT20_ADDR7, trig, 3u, true))
    {
        return false;
    }

    board_delay_ms(80);                 /* 手册：≥75ms */

    uint8_t raw[6] = { 0u };
    if (!si2c_read(&s_bus, AHT20_ADDR7, raw, 6u))
    {
        return false;
    }

    if ((raw[0] & 0x80u) != 0u)
    {
        return false;                   /* 还在忙，这一帧不要 */
    }

    uint32_t h_raw = ((uint32_t)raw[1] << 12) |
                     ((uint32_t)raw[2] << 4) |
                     ((uint32_t)raw[3] >> 4);

    uint32_t t_raw = (((uint32_t)raw[3] & 0x0Fu) << 16) |
                     ((uint32_t)raw[4] << 8) |
                     (uint32_t)raw[5];

    /* 2^20 = 1048576 */
    int32_t t_x100  = (int32_t)(((float)t_raw * 20000.0f) / 1048576.0f) - 5000;
    int32_t rh_x100 = (int32_t)(((float)h_raw * 10000.0f) / 1048576.0f);

    if (!s_filt_init)
    {
        s_t_filt   = t_x100;
        s_rh_filt  = rh_x100;
        s_filt_init = true;
    }
    else
    {
        /* 一阶低通：新值占 1/4，抖动小但也不至于跟不上 */
        s_t_filt  = ((s_t_filt * 3) + t_x100) / 4;
        s_rh_filt = ((s_rh_filt * 3) + rh_x100) / 4;
    }

    *temp_x100 = (int16_t)s_t_filt;
    *humi_x100 = (int16_t)s_rh_filt;
    return true;
}
