/*====================================================================
 *  hal_data.c —— 外设实例（与 FSP 生成格式一致，已手工固定）
 *  ------------------------------------------------------------------
 *  · UART9  ：调试口 115200（与 CH340E 并联）
 *  · SCI4   ：链路 A 115200（P207 TX / P206 RX）
 *  · SCI0   ：链路 B 115200（P101 TX / P100 RX）
 *  · ADC0   ：连续扫描 AN012(P014) + AN013(P015)
 *  · GPT3   ：风扇 PWM，P111 GTIOCA，500Hz
 *
 *  三个串口共用同一个波特率参数：PCLKB = 45MHz，
 *  BRR=32 / MDDR=173 / BGDM=1 / BRME=1，误差 0.009%，与 DEMO 工程完全一致。
 *==================================================================*/
#include "hal_data.h"

/*====================================================================
 *  ADC0：环境节点
 *==================================================================*/
adc_instance_ctrl_t g_adc0_ctrl;

const adc_extended_cfg_t g_adc0_cfg_extend =
{
    .add_average_count   = ADC_ADD_OFF,
    /* 连续转换时读后清零会把尚未更新的寄存器读成 0。 */
    .clearing            = ADC_CLEAR_AFTER_READ_OFF,
    .trigger             = ADC_START_SOURCE_DISABLED,   /* 软件启动 */
    .trigger_group_b     = ADC_START_SOURCE_DISABLED,
    .double_trigger_mode = ADC_DOUBLE_TRIGGER_DISABLED,
    .adc_vref_control    = ADC_VREF_CONTROL_VREFH,
    .enable_adbuf        = 0,
#if defined(VECTOR_NUMBER_ADC0_WINDOW_A)
    .window_a_irq        = VECTOR_NUMBER_ADC0_WINDOW_A,
#else
    .window_a_irq        = FSP_INVALID_VECTOR,
#endif
    .window_a_ipl        = (BSP_IRQ_DISABLED),
#if defined(VECTOR_NUMBER_ADC0_WINDOW_B)
    .window_b_irq        = VECTOR_NUMBER_ADC0_WINDOW_B,
#else
    .window_b_irq        = FSP_INVALID_VECTOR,
#endif
    .window_b_ipl        = (BSP_IRQ_DISABLED),
};

const adc_cfg_t g_adc0_cfg =
{
    .unit        = 0,
    .mode        = ADC_MODE_CONTINUOUS_SCAN,            /* 开一次就连续转换 */
    .resolution  = ADC_RESOLUTION_12_BIT,
    .alignment   = (adc_alignment_t) ADC_ALIGNMENT_RIGHT,
    .trigger     = (adc_trigger_t) 0xF,                 /* 不用 */
    .p_callback  = NULL,
    .p_context   = NULL,
    .p_extend    = &g_adc0_cfg_extend,
#if defined(VECTOR_NUMBER_ADC0_SCAN_END)
    .scan_end_irq     = VECTOR_NUMBER_ADC0_SCAN_END,
#else
    .scan_end_irq     = FSP_INVALID_VECTOR,
#endif
    .scan_end_ipl     = (BSP_IRQ_DISABLED),
#if defined(VECTOR_NUMBER_ADC0_SCAN_END_B)
    .scan_end_b_irq   = VECTOR_NUMBER_ADC0_SCAN_END_B,
#else
    .scan_end_b_irq   = FSP_INVALID_VECTOR,
#endif
    .scan_end_b_ipl   = (BSP_IRQ_DISABLED),
};

const adc_channel_cfg_t g_adc0_channel_cfg =
{
    .scan_mask           = ADC_MASK_CHANNEL_12 | ADC_MASK_CHANNEL_13 | 0,
    .scan_mask_group_b   = 0,
    .priority_group_a    = ADC_GROUP_A_PRIORITY_OFF,
    .add_mask            = 0,
    .sample_hold_mask    = 0,
    .sample_hold_states  = 24,
    .p_window_cfg        = NULL,
};

const adc_instance_t g_adc0 =
{
    .p_ctrl        = &g_adc0_ctrl,
    .p_cfg         = &g_adc0_cfg,
    .p_channel_cfg = &g_adc0_channel_cfg,
    .p_api         = &g_adc_on_adc,
};

/*====================================================================
 *  串口公共部分：SCI UART 扩展配置（三路一样，只有波特率结构体不同）
 *==================================================================*/
#define SCI_UART_COMMON_EXTEND(p_baud)                                        \
    {                                                                         \
        .clock            = SCI_UART_CLOCK_INT,                               \
        .rx_edge_start    = SCI_UART_START_BIT_FALLING_EDGE,                  \
        .noise_cancel     = SCI_UART_NOISE_CANCELLATION_DISABLE,              \
        .rx_fifo_trigger  = SCI_UART_RX_FIFO_TRIGGER_MAX,                     \
        .p_baud_setting   = (p_baud),                                         \
        .flow_control     = SCI_UART_FLOW_CONTROL_RTS,                        \
        .flow_control_pin = (bsp_io_port_pin_t) UINT16_MAX,                   \
        .rs485_setting    = { .enable   = SCI_UART_RS485_DISABLE,             \
                              .polarity = SCI_UART_RS485_DE_POLARITY_HIGH,    \
                              .de_control_pin = (bsp_io_port_pin_t) UINT16_MAX }, \
        .irda_setting     = { .ircr_bits_b.ire = 0,                           \
                              .ircr_bits_b.irrxinv = 0,                       \
                              .ircr_bits_b.irtxinv = 0 },                     \
    }

#define SCI_BAUD_115200                                                       \
    {                                                                         \
        .semr_baudrate_bits_b.abcse = 0,                                      \
        .semr_baudrate_bits_b.abcs = 0,                                       \
        .semr_baudrate_bits_b.bgdm = 1,                                       \
        .cks  = 0,                                                            \
        .brr  = 32,                                                           \
        .mddr = (uint8_t) 173,                                                \
        .semr_baudrate_bits_b.brme = true,                                    \
    }

/*====================================================================
 *  UART9：调试口
 *==================================================================*/
sci_uart_instance_ctrl_t g_uart9_ctrl;
baud_setting_t           g_uart9_baud_setting = SCI_BAUD_115200;
const sci_uart_extended_cfg_t g_uart9_cfg_extend = SCI_UART_COMMON_EXTEND(&g_uart9_baud_setting);

const uart_cfg_t g_uart9_cfg =
{
    .channel    = 9,
    .data_bits  = UART_DATA_BITS_8,
    .parity     = UART_PARITY_OFF,
    .stop_bits  = UART_STOP_BITS_1,
    .p_callback = uart_dbg_callback,
    .p_context  = NULL,
    .p_extend   = &g_uart9_cfg_extend,
    .p_transfer_tx = NULL,
    .p_transfer_rx = NULL,
    .rxi_ipl    = (12),
    .txi_ipl    = (12),
    .tei_ipl    = (12),
    .eri_ipl    = (12),
#if defined(VECTOR_NUMBER_SCI9_RXI)
    .rxi_irq    = VECTOR_NUMBER_SCI9_RXI,
#else
    .rxi_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI9_TXI)
    .txi_irq    = VECTOR_NUMBER_SCI9_TXI,
#else
    .txi_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI9_TEI)
    .tei_irq    = VECTOR_NUMBER_SCI9_TEI,
#else
    .tei_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI9_ERI)
    .eri_irq    = VECTOR_NUMBER_SCI9_ERI,
#else
    .eri_irq    = FSP_INVALID_VECTOR,
#endif
};

const uart_instance_t g_uart9 =
{
    .p_ctrl = &g_uart9_ctrl,
    .p_cfg  = &g_uart9_cfg,
    .p_api  = &g_uart_on_sci,
};

/*====================================================================
 *  SCI4：链路 A
 *==================================================================*/
sci_uart_instance_ctrl_t g_uart4_ctrl;
baud_setting_t           g_uart4_baud_setting = SCI_BAUD_115200;
const sci_uart_extended_cfg_t g_uart4_cfg_extend = SCI_UART_COMMON_EXTEND(&g_uart4_baud_setting);

const uart_cfg_t g_uart4_cfg =
{
    .channel    = 4,
    .data_bits  = UART_DATA_BITS_8,
    .parity     = UART_PARITY_OFF,
    .stop_bits  = UART_STOP_BITS_1,
    .p_callback = uart_a_callback,
    .p_context  = NULL,
    .p_extend   = &g_uart4_cfg_extend,
    .p_transfer_tx = NULL,
    .p_transfer_rx = NULL,
    .rxi_ipl    = (12),
    .txi_ipl    = (12),
    .tei_ipl    = (12),
    .eri_ipl    = (12),
#if defined(VECTOR_NUMBER_SCI4_RXI)
    .rxi_irq    = VECTOR_NUMBER_SCI4_RXI,
#else
    .rxi_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI4_TXI)
    .txi_irq    = VECTOR_NUMBER_SCI4_TXI,
#else
    .txi_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI4_TEI)
    .tei_irq    = VECTOR_NUMBER_SCI4_TEI,
#else
    .tei_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI4_ERI)
    .eri_irq    = VECTOR_NUMBER_SCI4_ERI,
#else
    .eri_irq    = FSP_INVALID_VECTOR,
#endif
};

/*====================================================================
 *  SCI2：语音模块（HOST U1-18 RXD2 / U1-19 TXD2）
 *==================================================================*/
sci_uart_instance_ctrl_t g_uart2_ctrl;
baud_setting_t           g_uart2_baud_setting = SCI_BAUD_115200;
const sci_uart_extended_cfg_t g_uart2_cfg_extend = SCI_UART_COMMON_EXTEND(&g_uart2_baud_setting);

const uart_cfg_t g_uart2_cfg =
{
    .channel    = 2,
    .data_bits  = UART_DATA_BITS_8,
    .parity     = UART_PARITY_OFF,
    .stop_bits  = UART_STOP_BITS_1,
    .p_callback = uart_voice_callback,
    .p_context  = NULL,
    .p_extend   = &g_uart2_cfg_extend,
    .p_transfer_tx = NULL,
    .p_transfer_rx = NULL,
    .rxi_ipl    = (12),
    .txi_ipl    = (12),
    .tei_ipl    = (12),
    .eri_ipl    = (12),
#if defined(VECTOR_NUMBER_SCI2_RXI)
    .rxi_irq    = VECTOR_NUMBER_SCI2_RXI,
#else
    .rxi_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI2_TXI)
    .txi_irq    = VECTOR_NUMBER_SCI2_TXI,
#else
    .txi_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI2_TEI)
    .tei_irq    = VECTOR_NUMBER_SCI2_TEI,
#else
    .tei_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI2_ERI)
    .eri_irq    = VECTOR_NUMBER_SCI2_ERI,
#else
    .eri_irq    = FSP_INVALID_VECTOR,
#endif
};

const uart_instance_t g_uart2 =
{
    .p_ctrl = &g_uart2_ctrl,
    .p_cfg  = &g_uart2_cfg,
    .p_api  = &g_uart_on_sci,
};

const uart_instance_t g_uart4 =
{
    .p_ctrl = &g_uart4_ctrl,
    .p_cfg  = &g_uart4_cfg,
    .p_api  = &g_uart_on_sci,
};

/*====================================================================
 *  SCI0：链路 B
 *==================================================================*/
sci_uart_instance_ctrl_t g_uart0_ctrl;
baud_setting_t           g_uart0_baud_setting = SCI_BAUD_115200;
const sci_uart_extended_cfg_t g_uart0_cfg_extend = SCI_UART_COMMON_EXTEND(&g_uart0_baud_setting);

const uart_cfg_t g_uart0_cfg =
{
    .channel    = 0,
    .data_bits  = UART_DATA_BITS_8,
    .parity     = UART_PARITY_OFF,
    .stop_bits  = UART_STOP_BITS_1,
    .p_callback = uart_b_callback,
    .p_context  = NULL,
    .p_extend   = &g_uart0_cfg_extend,
    .p_transfer_tx = NULL,
    .p_transfer_rx = NULL,
    .rxi_ipl    = (12),
    .txi_ipl    = (12),
    .tei_ipl    = (12),
    .eri_ipl    = (12),
#if defined(VECTOR_NUMBER_SCI0_RXI)
    .rxi_irq    = VECTOR_NUMBER_SCI0_RXI,
#else
    .rxi_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI0_TXI)
    .txi_irq    = VECTOR_NUMBER_SCI0_TXI,
#else
    .txi_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI0_TEI)
    .tei_irq    = VECTOR_NUMBER_SCI0_TEI,
#else
    .tei_irq    = FSP_INVALID_VECTOR,
#endif
#if defined(VECTOR_NUMBER_SCI0_ERI)
    .eri_irq    = VECTOR_NUMBER_SCI0_ERI,
#else
    .eri_irq    = FSP_INVALID_VECTOR,
#endif
};

const uart_instance_t g_uart0 =
{
    .p_ctrl = &g_uart0_ctrl,
    .p_cfg  = &g_uart0_cfg,
    .p_api  = &g_uart_on_sci,
};

/*====================================================================
 *  GPT3：风扇 PWM，500Hz
 *  PCLKD = 90MHz → 周期计数 = 180000
 *==================================================================*/
gpt_instance_ctrl_t g_timer3_ctrl;

const gpt_extended_cfg_t g_timer3_extend =
{
    .gtioca = { .output_enabled = true,  .stop_level = GPT_PIN_LEVEL_LOW },
    .gtiocb = { .output_enabled = false, .stop_level = GPT_PIN_LEVEL_LOW },
    .start_source        = (gpt_source_t) (GPT_SOURCE_NONE),
    .stop_source         = (gpt_source_t) (GPT_SOURCE_NONE),
    .clear_source        = (gpt_source_t) (GPT_SOURCE_NONE),
    .count_up_source     = (gpt_source_t) (GPT_SOURCE_NONE),
    .count_down_source   = (gpt_source_t) (GPT_SOURCE_NONE),
    .capture_a_source    = (gpt_source_t) (GPT_SOURCE_NONE),
    .capture_b_source    = (gpt_source_t) (GPT_SOURCE_NONE),
    .capture_a_ipl       = (BSP_IRQ_DISABLED),
    .capture_b_ipl       = (BSP_IRQ_DISABLED),
    .capture_a_irq       = FSP_INVALID_VECTOR,
    .capture_b_irq       = FSP_INVALID_VECTOR,
    .compare_match_value = { 0u, 0u },
    .compare_match_status = (0U << 1U) | 0U,
    .capture_filter_gtioca = GPT_CAPTURE_FILTER_NONE,
    .capture_filter_gtiocb = GPT_CAPTURE_FILTER_NONE,
    .p_pwm_cfg           = NULL,
    .gtior_setting.gtior = 0U,
};

const timer_cfg_t g_timer3_cfg =
{
    .mode              = TIMER_MODE_PERIODIC,
    .period_counts     = (uint32_t) 180000,     /* 90MHz / 500Hz */
    .duty_cycle_counts = 0,
    .source_div        = (timer_source_div_t) 0,
    .channel           = 3,
    .p_callback        = NULL,
    .p_context         = NULL,
    .p_extend          = &g_timer3_extend,
    .cycle_end_ipl     = (BSP_IRQ_DISABLED),
    .cycle_end_irq     = FSP_INVALID_VECTOR,
};

const timer_instance_t g_timer3 =
{
    .p_ctrl = &g_timer3_ctrl,
    .p_cfg  = &g_timer3_cfg,
    .p_api  = &g_timer_on_gpt,
};

/*====================================================================
 *  FSP 初始化钩子（保持空实现，与生成代码一致）
 *==================================================================*/
void g_hal_init(void)
{
    g_common_init();
}
