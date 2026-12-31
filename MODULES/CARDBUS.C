/* CARDBUS.C (MTR1 PBAXS05) -- serial card bus helpers (window 9, 7F2Dh-7FCEh).  10 assembly routines, no C
 * functions; no 2.11 counterpart.  The routines bit-bang a two-wire bus on port 42h (clock bit 6, data bit 7,
 * data input bit 2) with a reset line on port 40h bit 6; the callers are the card-session code of window 14
 * (read the record bytes, start/stop sequences) plus two bit utilities (set-bit count, leading-bit mask).
 */
#include "TYPES.H"

/* card_bus_clk_low .. bit_prefix_mask (09:7f2d-7fce) -- hand assembly, ASM\CARDBUS.ASI */
#asm
	.cseg
	.include	"ASM\CARDBUS.ASI"
#endasm
