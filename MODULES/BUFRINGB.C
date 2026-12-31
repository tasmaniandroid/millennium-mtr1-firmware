/* BUFRINGB.C (MTR1 PBAXS05) -- ring buffer routines (window 10, 7EF8h-7F97h).
 * 0 C function(s), 4 assembly routine(s).  2.11 counterpart: the ring half of BUFRING.C (ring_has_room_u8,
 * ringbuf_pop_byte, ringbuf_push_byte_stkarg, ringbuf_push_byte; same code as 2.11).  MTR1 differences: no
 * CRC gap routine (2.11 b03_gap_6258) in front -- the object starts with ring_has_room_u8 -- and the two port
 * helpers of the 2.11 tail are the separate object PORTIO (window 0).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_RING_HAS_ROOM_U8
	.public	_RINGBUF_POP_BYTE
	.public	_RINGBUF_PUSH_BYTE_STKARG
	.public	_RINGBUF_PUSH_BYTE
#endasm

/* ring_has_room_u8 (w10:7ef8) -- hand assembly, ASM\BUFRINGB.ASI */
#asm
	.cseg
	.include	"ASM\BUFRINGB.ASI"
#endasm

/* ringbuf_pop_byte (w10:7f1e) -- hand assembly, ASM\BUFRIN_2.ASI */
#asm
	.cseg
	.include	"ASM\BUFRIN_2.ASI"
#endasm

/* ringbuf_push_byte_stkarg (w10:7f51) -- hand assembly, ASM\BUFRIN_3.ASI */
#asm
	.cseg
	.include	"ASM\BUFRIN_3.ASI"
#endasm

/* ringbuf_push_byte (w10:7f61) -- hand assembly, ASM\BUFRIN_4.ASI */
#asm
	.cseg
	.include	"ASM\BUFRIN_4.ASI"
#endasm
