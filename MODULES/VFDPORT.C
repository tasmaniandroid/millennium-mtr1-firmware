/* VFDPORT.C -- MTR1 (PBAXS05) window 11, 7D78h-7D9Dh: VFD low-level byte/cursor writes (hand assembly).
 * 2.11 counterpart: VFDDRV (bank 03, 6A34h/6A47h; same fragments).  Ports: control 41h (2.11 42h), data A0h (2.11 60h). */
/* vfd_write_byte (w11:7d78) -- hand assembly, ASM\VFDDRV.ASI */
#asm
	.cseg
	.include	"ASM\VFDDRV.ASI"
#endasm

/* vfd_write_cursor (w11:7d8b) -- hand assembly, ASM\VFDDRV_2.ASI */
#asm
	.cseg
	.include	"ASM\VFDDRV_2.ASI"
#endasm
