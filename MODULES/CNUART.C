/* CNUART.C -- MTR1 coin UART (ASCI0) rx event post, tx irq enable, tx next/disable, interrupt service.
 * 0 C function(s), 4 assembly routine(s).
 */
/* coin_uart_rx_event_post (w11:7ca3) -- hand assembly, ASM\CNUARTB.ASI */
#asm
	.cseg
	.include	"ASM\CNUARTB.ASI"
#endasm

/* coin_uart_tx_irq_enable (w11:7cd8) -- hand assembly, ASM\CNUARB_2.ASI */
#asm
	.cseg
	.include	"ASM\CNUARB_2.ASI"
#endasm

/* coin_uart_tx_next_or_dis (w11:7ce5) -- hand assembly, ASM\CNUARB_3.ASI */
#asm
	.cseg
	.include	"ASM\CNUARB_3.ASI"
#endasm

/* coin_uart_isr (w11:7cfc) -- hand assembly, ASM\CNUARB_4.ASI */
#asm
	.cseg
	.include	"ASM\CNUARB_4.ASI"
#endasm
