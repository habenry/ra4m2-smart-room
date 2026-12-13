/*====================================================================
 *  vector_data.h —— 中断向量分配（手工固定）
 *  ------------------------------------------------------------------
 *  三块板共用这一张表（多出来的向量没打开对应外设，不会触发）：
 *
 *    0..3   SCI9  RXI/TXI/TEI/ERI   调试串口
 *    4..7   SCI4  RXI/TXI/TEI/ERI   链路 A
 *    8..11  SCI0  RXI/TXI/TEI/ERI   链路 B
 *
 *  注意：数字必须和 g_vector_table / g_interrupt_event_link_select
 *  里的下标一一对应，改一个就要改三个地方。
 *==================================================================*/
#ifndef VECTOR_DATA_H
#define VECTOR_DATA_H
#ifdef __cplusplus
extern "C" {
#endif

#ifndef VECTOR_DATA_IRQ_COUNT
#define VECTOR_DATA_IRQ_COUNT    (16)
#endif

/* ISR 原型（由 FSP 的 r_sci_uart 提供） */
void sci_uart_rxi_isr(void);
void sci_uart_txi_isr(void);
void sci_uart_tei_isr(void);
void sci_uart_eri_isr(void);

/* 向量号 = ICU 的 IELSR 下标 */
#define VECTOR_NUMBER_SCI9_RXI  ((IRQn_Type) 0)
#define VECTOR_NUMBER_SCI9_TXI  ((IRQn_Type) 1)
#define VECTOR_NUMBER_SCI9_TEI  ((IRQn_Type) 2)
#define VECTOR_NUMBER_SCI9_ERI  ((IRQn_Type) 3)

#define VECTOR_NUMBER_SCI4_RXI  ((IRQn_Type) 4)
#define VECTOR_NUMBER_SCI4_TXI  ((IRQn_Type) 5)
#define VECTOR_NUMBER_SCI4_TEI  ((IRQn_Type) 6)
#define VECTOR_NUMBER_SCI4_ERI  ((IRQn_Type) 7)

#define VECTOR_NUMBER_SCI0_RXI  ((IRQn_Type) 8)
#define VECTOR_NUMBER_SCI0_TXI  ((IRQn_Type) 9)
#define VECTOR_NUMBER_SCI0_TEI  ((IRQn_Type) 10)
#define VECTOR_NUMBER_SCI0_ERI  ((IRQn_Type) 11)

/* SCI2 语音模块 */
#define VECTOR_NUMBER_SCI2_RXI  ((IRQn_Type) 12)
#define VECTOR_NUMBER_SCI2_TXI  ((IRQn_Type) 13)
#define VECTOR_NUMBER_SCI2_TEI  ((IRQn_Type) 14)
#define VECTOR_NUMBER_SCI2_ERI  ((IRQn_Type) 15)

#define BSP_ICU_VECTOR_NUM_ENTRIES (16)

#ifdef __cplusplus
}
#endif
#endif /* VECTOR_DATA_H */
