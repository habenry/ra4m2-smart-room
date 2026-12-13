#include "hw.h"
#include "app_config.h"
#include "board.h"

#include <stddef.h>

/*====================================================================
 *  风扇 PWM：GPT3 / GTIOCA / P111
 *  PCLKD = 90MHz（12MHz 晶振 ×30 ÷2 = 180MHz，PCLKD 再 ÷2）
 *  500Hz：周期 = 90MHz / 500 = 180000 个计数
 *  为什么是 500Hz：5V 两线小风扇内部有驱动板，太高的频率会被它的
 *  输入电容滤掉、转速变化不明显；500Hz 又能听到一点点嗡嗡声但不刺耳。
 *  如果你们的风扇在低频下抖，把 FAN_PWM_HZ 改成 20000（见 07 手册）。
 *==================================================================*/
#define PCLKD_HZ            90000000u
#define FAN_PWM_HZ          500u
#define FAN_PWM_PERIOD      (PCLKD_HZ / FAN_PWM_HZ)

static uint32_t s_fan_period = FAN_PWM_PERIOD;
static bool     s_adc_ready;

/*====================================================================
 *  引脚配置小工具
 *==================================================================*/
static inline void pin_out_low(bsp_io_port_pin_t pin)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, pin,
                          (uint32_t)(IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_LOW));
}

static inline void pin_out_high(bsp_io_port_pin_t pin)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, pin,
                          (uint32_t)(IOPORT_CFG_PORT_DIRECTION_OUTPUT | IOPORT_CFG_PORT_OUTPUT_HIGH));
}

static inline void pin_in_pullup(bsp_io_port_pin_t pin)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, pin,
                          (uint32_t)(IOPORT_CFG_PORT_DIRECTION_INPUT | IOPORT_CFG_PULLUP_ENABLE));
}

static inline void pin_uart(bsp_io_port_pin_t pin, uint32_t group)
{
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, pin,
                          (uint32_t)(IOPORT_CFG_PERIPHERAL_PIN | group));
}

void hw_init(void)
{
    /* 所有角色都有板载 OLED：先把两个脚配成普通输出高 */
    pin_out_high(PIN_OLED_SDA);
    pin_out_high(PIN_OLED_SCL);

    /*----------------------------------------------------------------
     * 所有角色都要配的：链路串口引脚
     * （调试串口的两个脚已经在 board_init 里配过）
     *----------------------------------------------------------------*/
#if (BOARD_ROLE == ROLE_HOST) || (BOARD_ROLE == ROLE_ENV)
    pin_uart(PIN_LINK_A_TX, IOPORT_PERIPHERAL_SCI0_2_4_6_8);
    pin_uart(PIN_LINK_A_RX, IOPORT_PERIPHERAL_SCI0_2_4_6_8);
#endif
#if (BOARD_ROLE == ROLE_HOST) || (BOARD_ROLE == ROLE_ACT)
    pin_uart(PIN_LINK_B_TX, IOPORT_PERIPHERAL_SCI0_2_4_6_8);
    pin_uart(PIN_LINK_B_RX, IOPORT_PERIPHERAL_SCI0_2_4_6_8);
#endif

    /*----------------------------------------------------------------
     * 主机
     *----------------------------------------------------------------*/
#if (BOARD_ROLE == ROLE_HOST)
    pin_in_pullup(PIN_KEY);
    pin_out_low(PIN_LED);

    board_printf("[HW] host pins ready\r\n");
#endif

    /*----------------------------------------------------------------
     * 环境节点
     *----------------------------------------------------------------*/
#if (BOARD_ROLE == ROLE_ENV)
    /* AHT20 也走软件 I2C（模块自带 4.7k 上拉） */
    pin_out_high(PIN_AHT_SDA);
    pin_out_high(PIN_AHT_SCL);

    /* 两路模拟输入：一定要设成 ANALOG，否则 ADC 读到的是数字口电平 */
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, PIN_NTC, (uint32_t)IOPORT_CFG_ANALOG_ENABLE);
    (void)R_IOPORT_PinCfg(&g_ioport_ctrl, PIN_LDR, (uint32_t)IOPORT_CFG_ANALOG_ENABLE);

    pin_in_pullup(PIN_DOOR);
    pin_out_low(PIN_LED);

    /* FSP 要求 Open -> ScanCfg -> ScanStart；只 Open 不会应用通道掩码。 */
    s_adc_ready = false;
    fsp_err_t adc_err = R_ADC_Open(&g_adc0_ctrl, &g_adc0_cfg);
    if (FSP_SUCCESS == adc_err)
    {
        adc_err = R_ADC_ScanCfg(&g_adc0_ctrl, &g_adc0_channel_cfg);
    }
    if (FSP_SUCCESS == adc_err)
    {
        adc_err = R_ADC_ScanStart(&g_adc0_ctrl);
    }
    s_adc_ready = (FSP_SUCCESS == adc_err);
    board_printf("[ADC] init %s err=%d AN013=P015\r\n",
                 s_adc_ready ? "OK" : "FAIL", (int)adc_err);
    board_printf("[HW] env node: AHT20(soft I2C) + ADC12/13 + DOOR\r\n");
#endif

    /*----------------------------------------------------------------
     * 执行节点
     *----------------------------------------------------------------*/
#if (BOARD_ROLE == ROLE_ACT)
    pin_out_low(PIN_LIGHT);

    /* P111 交给 GPT3，注意不能用 board_led_* 再动它 */
    pin_uart(PIN_FAN, IOPORT_PERIPHERAL_GPT1);

    s_fan_period = FAN_PWM_PERIOD;

    (void)R_GPT_Open(&g_timer3_ctrl, &g_timer3_cfg);
    /* 让定时器周期和 FAN_PWM_HZ 保持一致：
     * 改了 FAN_PWM_HZ 只需要重编，不用再去 FSP 里改 period_counts */
    (void)R_GPT_PeriodSet(&g_timer3_ctrl, s_fan_period);
    (void)R_GPT_Start(&g_timer3_ctrl);
    hw_fan_set(0u);
    board_printf("[HW] act node: FAN(GPT3/P111) %luHz + LIGHT(P409)\r\n",
                 (unsigned long)FAN_PWM_HZ);
#endif
}

/*====================================================================
 *  执行器
 *==================================================================*/
void hw_light_set(bool on)
{
    /* 实测灯这一块 D4184 是高电平触发：高=开，低=关。
     * 风扇那块是低电平触发，所以风扇反相、灯不反相。 */
    (void)R_IOPORT_PinWrite(&g_ioport_ctrl, PIN_LIGHT,
                            on ? BSP_IO_LEVEL_HIGH : BSP_IO_LEVEL_LOW);
}

void hw_fan_set(uint8_t percent)
{
    if (percent > 100u)
    {
        percent = 100u;
    }

    /* 实测这批 D4184 是低电平触发：PWM 低=开，高=关。
     * 所以占空比要反过来：
     *   0%   -> 输出高（关）
     *   100% -> 输出低（全开）
     *   35%  -> 高 65% / 低 35%（风扇约 35%）
     * 如果以后换回高电平模块，把这里改回 duty = percent。 */
    uint32_t duty = (s_fan_period / 100u) * (uint32_t)(100u - percent);

    /* 0% 时留 1 个计数，避免高电平不是满周期 */
    if (duty >= s_fan_period)
    {
        duty = s_fan_period - 1u;
    }

    (void)R_GPT_DutyCycleSet(&g_timer3_ctrl, duty, GPT_IO_PIN_GTIOCA);
}

void hw_fan_stop(void)
{
    hw_fan_set(0u);
}

/*====================================================================
 *  传感器
 *==================================================================*/
bool hw_adc_read(uint16_t *ntc_raw, uint16_t *ldr_raw)
{
    if (!s_adc_ready)
    {
        return false;
    }

    uint16_t a = 0u;
    uint16_t b = 0u;

    if ((FSP_SUCCESS != R_ADC_Read(&g_adc0_ctrl, ADC_CHANNEL_12, &a)) ||
        (FSP_SUCCESS != R_ADC_Read(&g_adc0_ctrl, ADC_CHANNEL_13, &b)))
    {
        return false;
    }

    if (ntc_raw != NULL)
    {
        *ntc_raw = a;
    }
    if (ldr_raw != NULL)
    {
        *ldr_raw = b;
    }
    return true;
}

/* 门磁：磁铁靠近（门关）→ 簧片闭合 → 引脚被拉到 GND → 读到低电平 */
bool hw_door_is_open(void)
{
    bsp_io_level_t lv = BSP_IO_LEVEL_HIGH;
    (void)R_IOPORT_PinRead(&g_ioport_ctrl, PIN_DOOR, &lv);
    return (lv == BSP_IO_LEVEL_HIGH);
}
