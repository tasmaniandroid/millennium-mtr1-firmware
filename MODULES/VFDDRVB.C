/* VFDDRVB.C -- MTR1 (PBAXS05) window 11, 7D9Eh-7DBAh: VFD status read, and the 9-byte unreferenced fill routine that follows it (hand assembly).
 * 2.11 counterpart: VFDDRV (bank 03, 6A5Ah / 6A6Eh; same fragments).  Data port A0h (2.11 60h). */
/* vfd_status_read (w11:7d9e) -- hand assembly, ASM\VFDDRV_3.ASI */
#asm
	.cseg
	.include	"ASM\VFDDRV_3.ASI"
#endasm

/* mem_fill_20_from_first (w11:7db2) -- hand assembly, ASM\VFDDRV_4.ASI */
#asm
	.cseg
	.include	"ASM\VFDDRV_4.ASI"
#endasm
