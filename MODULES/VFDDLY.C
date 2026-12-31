/* VFDDLY.C -- MTR1 (PBAXS05) window 11, 7DBBh-7DC5h: delay_loop_alt, the VFD delay loop (hand assembly).
 * 2.11 counterpart: delay_loop_hl (UTLFMT32.ASI) with one nop instead of three. */
/* delay_loop_alt (w11:7dbb) -- hand assembly, ASM\VFDDLY.ASI */
#asm
	.cseg
	.include	"ASM\VFDDLY.ASI"
#endasm
