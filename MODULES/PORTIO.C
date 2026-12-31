/* PORTIO.C -- I/O port byte store and read helpers (window 0 tail).
 * 1 C function(s), 2 assembly routine(s).  MTR1 PBAXS05: the two port helpers the 2.11 BUFRING module carries
 * after its ring routines; in MTR1 the ring routines are a separate object in window 10 (BUFRINGB).
 */
#include "TYPES.H"

/* ---- functions defined in this module ---- */
void port_io_end(void);

/* io_port_store_byte (w00:7fe4) -- hand assembly, ASM\PORTIO.ASI */
#asm
	.cseg
	.include	"ASM\PORTIO.ASI"
#endasm

/* port_in (w00:7ff9) -- hand assembly, ASM\PORTIO_2.ASI */
#asm
	.cseg
	.include	"ASM\PORTIO_2.ASI"
#endasm

/* port_io_end (w00:7fff): an empty routine, the window's last byte */
void port_io_end(void)
{
}
