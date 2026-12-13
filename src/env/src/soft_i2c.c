#include "soft_i2c.h"
#include "app_config.h"

/*====================================================================
 *  基本电平操作
 *  SDA 需要双向：发数据时是输出，读 ACK/数据时切成输入（内部上拉）。
 *==================================================================*/
static inline void sda_hi(const soft_i2c_t *b)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, b->sda,
                          (uint32_t)(IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_HIGH));
}

static inline void sda_lo(const soft_i2c_t *b)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, b->sda,
                          (uint32_t)(IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_LOW));
}

static inline void sda_release(const soft_i2c_t *b)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, b->sda,
                          (uint32_t)(IOPORT_CFG_PORT_DIRECTION_INPUT | IOPORT_CFG_PULLUP_ENABLE));
}

static inline void scl_hi(const soft_i2c_t *b)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, b->scl,
                          (uint32_t)(IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_HIGH));
}

static inline void scl_lo(const soft_i2c_t *b)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, b->scl,
                          (uint32_t)(IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_LOW));
}

static inline void tw(void)
{
    R_BSP_SoftwareDelay(SOFT_I2C_DELAY_US, BSP_DELAY_UNITS_MICROSECONDS);
}

static inline bool sda_read(const soft_i2c_t *b)
{
    bsp_io_level_t lv = BSP_IO_LEVEL_HIGH;
    (void)R_IOPORT_PinRead(&g_ioport_ctrl, b->sda, &lv);
    return (lv == BSP_IO_LEVEL_HIGH);
}

/*====================================================================
 *  总线恢复：如果从机把 SDA 拉死（上电时序不对时会发生），
 *  补 9 个 SCL 时钟把它"顶"出来。这段是很多教程漏掉的。
 *==================================================================*/
static void bus_recover(const soft_i2c_t *b)
{
    sda_release(b);
    for (uint8_t i = 0u; i < 9u; i++)
    {
        scl_lo(b);
        tw();
        scl_hi(b);
        tw();
    }
    /* 补一个 STOP */
    scl_lo(b);
    sda_lo(b);
    tw();
    scl_hi(b);
    tw();
    sda_release(b);
    tw();
}

void si2c_init(const soft_i2c_t *bus)
{
    if (bus == NULL)
    {
        return;
    }

    sda_release(bus);
    scl_hi(bus);
    tw();

    if (!sda_read(bus))
    {
        bus_recover(bus);
    }
}

/*====================================================================
 *  起始 / 停止
 *==================================================================*/
static void i2c_start(const soft_i2c_t *b)
{
    sda_hi(b);
    scl_hi(b);
    tw();
    sda_lo(b);
    tw();
    scl_lo(b);
    tw();
}

static void i2c_stop(const soft_i2c_t *b)
{
    scl_lo(b);
    sda_lo(b);
    tw();
    scl_hi(b);
    tw();
    sda_release(b);
    tw();
}

/*====================================================================
 *  发一个字节，返回 true = 从机 ACK
 *==================================================================*/
static bool i2c_send_byte(const soft_i2c_t *b, uint8_t v)
{
    for (uint8_t i = 0u; i < 8u; i++)
    {
        if ((v & 0x80u) != 0u)
        {
            sda_hi(b);
        }
        else
        {
            sda_lo(b);
        }
        v = (uint8_t)(v << 1);
        tw();
        scl_hi(b);
        tw();
        scl_lo(b);
        tw();
    }

    sda_release(b);                 /* 放开 SDA 读 ACK */
    tw();
    scl_hi(b);
    tw();

    bool ack = !sda_read(b);        /* 低电平 = ACK */

    scl_lo(b);
    tw();
    return ack;
}

/*====================================================================
 *  读一个字节；ack=true 时给从机回 ACK，false 时回 NACK
 *==================================================================*/
static uint8_t i2c_read_byte(const soft_i2c_t *b, bool ack)
{
    uint8_t v = 0u;

    sda_release(b);
    for (uint8_t i = 0u; i < 8u; i++)
    {
        tw();
        scl_hi(b);
        tw();
        v = (uint8_t)((v << 1) | (sda_read(b) ? 1u : 0u));
        scl_lo(b);
        tw();
    }

    if (ack)
    {
        sda_lo(b);
    }
    else
    {
        sda_hi(b);
    }
    tw();
    scl_hi(b);
    tw();
    scl_lo(b);
    tw();
    sda_release(b);
    tw();

    return v;
}

/*====================================================================
 *  对外接口
 *==================================================================*/
bool si2c_write(const soft_i2c_t *bus, uint8_t addr7,
                const uint8_t *data, uint16_t len, bool with_stop)
{
    if ((bus == NULL) || ((len > 0u) && (data == NULL)))
    {
        return false;
    }

    i2c_start(bus);
    if (!i2c_send_byte(bus, (uint8_t)(addr7 << 1)))
    {
        i2c_stop(bus);
        return false;
    }

    for (uint16_t i = 0u; i < len; i++)
    {
        if (!i2c_send_byte(bus, data[i]))
        {
            i2c_stop(bus);
            return false;
        }
    }

    if (with_stop)
    {
        i2c_stop(bus);
    }
    else
    {
        scl_lo(bus);
        tw();
    }
    return true;
}

bool si2c_read(const soft_i2c_t *bus, uint8_t addr7, uint8_t *data, uint16_t len)
{
    if ((bus == NULL) || (data == NULL) || (len == 0u))
    {
        return false;
    }

    i2c_start(bus);
    if (!i2c_send_byte(bus, (uint8_t)((addr7 << 1) | 1u)))
    {
        i2c_stop(bus);
        return false;
    }

    for (uint16_t i = 0u; i < len; i++)
    {
        data[i] = i2c_read_byte(bus, (i + 1u) < len);
    }

    i2c_stop(bus);
    return true;
}

bool si2c_probe(const soft_i2c_t *bus, uint8_t addr7)
{
    if (bus == NULL)
    {
        return false;
    }
    i2c_start(bus);
    bool ack = i2c_send_byte(bus, (uint8_t)(addr7 << 1));
    i2c_stop(bus);
    return ack;
}
