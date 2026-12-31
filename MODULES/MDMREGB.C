/* MDMREGB.C -- MTR1 (PBAXS05) window 11, 71CFh-7349h: modem chip register helpers, second group.
 * 0 C functions, 12 assembly routines (7263h, the stack-argument entry of the register write, is the 16-byte
 * routine the table calls C).  2.11 counterpart: MDMREG.C (the same chip helpers): the eight setters, the
 * register read/write pair and the debounce tick are one module here because the setters call modem_reg_write
 * (7273h) and the debounce tick calls modem_reg_read (7225h), neither of which has a veneer slot.
 * MTR1 differences: chip accessed with `out (40h),a` through ctrl40_out_shadow F453h (2.11 `out0 (41h),a` and
 * port41_out_shadow, stored back after each write), data input in0 l,(0E0h) bit 4 (2.11 in0 l,(41h)), no
 * dla_handoff_pending_b variant test in the read, no 0BFh mask; the debounce loop covers 4 slots (2.11 8) and
 * the signal sample cell is 87ACh.
 */
#include "TYPES.H"

/* modem_write_cr0_1b .. modem_signal_debounce_tick (11:71cf-7348) -- hand assembly, ASM\MDMREGB.ASI */
#asm
	.cseg
	.include	"ASM\MDMREGB.ASI"
#endasm
