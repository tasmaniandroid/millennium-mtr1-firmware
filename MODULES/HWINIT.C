/* HWINIT.C -- Hardware init: clears RAM at startup (hw_init_clear_ram).
 * 0 C function(s), 1 assembly routine(s).
 */
/* hw_init_clear_ram (w11:7c05) -- hand assembly, ASM\HWINIT.ASI */
#asm
	.cseg
	.include	"ASM\HWINIT.ASI"
#endasm
