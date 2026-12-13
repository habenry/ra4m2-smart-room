/*====================================================================
 *  vector_data.c —— 中断向量表（手工固定，对应 vector_data.h）
 *==================================================================*/
#include "bsp_api.h"

#if VECTOR_DATA_IRQ_COUNT > 0

BSP_DONT_REMOVE const fsp_vector_t g_vector_table[BSP_ICU_VECTOR_NUM_ENTRIES]
    BSP_PLACE_IN_SECTION(BSP_SECTION_APPLICATION_VECTORS) =
{
    [0]  = sci_uart_rxi_isr,    /* SCI9 RXI */
    [1]  = sci_uart_txi_isr,    /* SCI9 TXI */
    [2]  = sci_uart_tei_isr,    /* SCI9 TEI */
    [3]  = sci_uart_eri_isr,    /* SCI9 ERI */

    [4]  = sci_uart_rxi_isr,    /* SCI4 RXI */
    [5]  = sci_uart_txi_isr,    /* SCI4 TXI */
    [6]  = sci_uart_tei_isr,    /* SCI4 TEI */
    [7]  = sci_uart_eri_isr,    /* SCI4 ERI */

    [8]  = sci_uart_rxi_isr,    /* SCI0 RXI */
    [9]  = sci_uart_txi_isr,    /* SCI0 TXI */
    [10] = sci_uart_tei_isr,    /* SCI0 TEI */
    [11] = sci_uart_eri_isr,    /* SCI0 ERI */

    [12] = sci_uart_rxi_isr,    /* SCI2 RXI */
    [13] = sci_uart_txi_isr,    /* SCI2 TXI */
    [14] = sci_uart_tei_isr,    /* SCI2 TEI */
    [15] = sci_uart_eri_isr,    /* SCI2 ERI */
};

#if BSP_FEATURE_ICU_HAS_IELSR
const bsp_interrupt_event_t g_interrupt_event_link_select[BSP_ICU_VECTOR_NUM_ENTRIES] =
{
    [0]  = BSP_PRV_VECT_ENUM(EVENT_SCI9_RXI, GROUP0),
    [1]  = BSP_PRV_VECT_ENUM(EVENT_SCI9_TXI, GROUP1),
    [2]  = BSP_PRV_VECT_ENUM(EVENT_SCI9_TEI, GROUP2),
    [3]  = BSP_PRV_VECT_ENUM(EVENT_SCI9_ERI, GROUP3),

    [4]  = BSP_PRV_VECT_ENUM(EVENT_SCI4_RXI, GROUP4),
    [5]  = BSP_PRV_VECT_ENUM(EVENT_SCI4_TXI, GROUP5),
    [6]  = BSP_PRV_VECT_ENUM(EVENT_SCI4_TEI, GROUP6),
    [7]  = BSP_PRV_VECT_ENUM(EVENT_SCI4_ERI, GROUP7),

    [8]  = BSP_PRV_VECT_ENUM(EVENT_SCI0_RXI, GROUP8),
    [9]  = BSP_PRV_VECT_ENUM(EVENT_SCI0_TXI, GROUP9),
    [10] = BSP_PRV_VECT_ENUM(EVENT_SCI0_TEI, GROUP10),
    [11] = BSP_PRV_VECT_ENUM(EVENT_SCI0_ERI, GROUP11),

    [12] = BSP_PRV_VECT_ENUM(EVENT_SCI2_RXI, GROUP12),
    [13] = BSP_PRV_VECT_ENUM(EVENT_SCI2_TXI, GROUP13),
    [14] = BSP_PRV_VECT_ENUM(EVENT_SCI2_TEI, GROUP14),
    [15] = BSP_PRV_VECT_ENUM(EVENT_SCI2_ERI, GROUP15),
};
#endif

#endif
