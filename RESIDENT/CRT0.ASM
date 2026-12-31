; CRT0.ASM -- MTR1 PBAXS05 V1.0 resident kernel, 0000h-0218h (537 B), hand assembly
;   counterpart of the 2.11 CRT0.ASM (freeze tree-L16-211r2): names, symbolic operands and header comments
;   flow forward from it where the code aligns; every byte is the PBAXS05 one.  Placement: CODE, logical == physical,
;   linked in this order after RESIDENT\VORDER (no bytes); the resident objects end at 0C33h, SC180.LIB starts at 0C34h.
	.z180
	.extern	__bank_init
	.extern	_crit_nest
	.extern	_csio_transfer_isr
	.extern	_int_int2_isr
	.extern	_port40_out_shadow
	.extern	_prt0_tick_isr
	.extern	_ring_flags
	.extern	_scheduler_loop
	.extern	_sram_integrity_magic
	.extern	_sram_integrity_magic_810a
	.extern	_sram_magic_8040
	.extern	_sram_magic_marker_a
	.extern	_sram_magic_marker_b
	.extern	_sram_magic_marker_c
	.extern	_sram_magic_marker_d
	.extern	_rst08_far_call
	.extern	_hw_init_clear_ram
	.extern	_coin_uart_isr
	.extern	_dma0_stop_post
	.extern	_asci1_isr
	.extern	_speech_queue_drain_step
	.cseg

;----------------------------------------------------------------------------------------------
; RST0  (0000h, 8 B)  reset vector: DI, C=1, JP _start
;----------------------------------------------------------------------------------------------
_RST0::
	di
	ld	c,1h
	jp	_start
	nop
	nop

;----------------------------------------------------------------------------------------------
; RST1  (0008h, 3 B)  RST 08h: JP to the banked routine 10:7F98h (jump-only: __bank_jump veneer 4638h)
;----------------------------------------------------------------------------------------------
_RST1::
	jp	_rst08_far_call

;----------------------------------------------------------------------------------------------
; int_unused_trap  (000bh, 5 B)  target of the unused INT1/PRT1 vectors: JR _RST2
;----------------------------------------------------------------------------------------------
_int_unused_trap::
	jr	_RST2
	nop
	nop
	nop

;----------------------------------------------------------------------------------------------
; RST2  (0010h, 8 B)  RST 10h: L=8, JR _rst_trap_common (trap code 8)
;----------------------------------------------------------------------------------------------
_RST2::
	ld	l,8h
	jr	_rst_trap_common
	dec	b
	nop
	nop
	nop

;----------------------------------------------------------------------------------------------
; RST3  (0018h, 8 B)  RST 18h: JR _RST5 (then an unreferenced L=0Bh trap stub)
;----------------------------------------------------------------------------------------------
_RST3::
	jr	_RST5
	ld	l,0bh
	jr	_rst_trap_common
	nop
	nop

;----------------------------------------------------------------------------------------------
; RST4  (0020h, 8 B)  RST 20h: JR _RST5
;----------------------------------------------------------------------------------------------
_RST4::
	jr	_RST5
	ld	bc,0h
	nop
	nop
	nop

;----------------------------------------------------------------------------------------------
; RST5  (0028h, 8 B)  RST 28h: L=7, JR _rst_trap_common (trap code 7)
;----------------------------------------------------------------------------------------------
_RST5::
	ld	l,7h
	jr	_rst_trap_common
	ld	c,b
	nop
	nop
	nop

;----------------------------------------------------------------------------------------------
; RST6  (0030h, 8 B)  RST 30h: JR _RST5
;----------------------------------------------------------------------------------------------
_RST6::
	jr	_RST5
	.db	0,0,0,0,0,0		; zero pad (unreferenced)

;----------------------------------------------------------------------------------------------
; RST7  (0038h, 3 B)  RST 38h (INT0 in IM 1): JP _int0_isr
;----------------------------------------------------------------------------------------------
_RST7::
	jp	_int0_isr

;----------------------------------------------------------------------------------------------
; boot_ireg_check  (003bh, 8 B)  called by _start_run: I register non-zero (warm entry) -> the RST 28h trap path, zero -> _panic_fatal
;----------------------------------------------------------------------------------------------
_boot_ireg_check::
	ex	af,af'
	ld	a,i
	and	a,a
	jr	nz,_RST5
	jr	_panic_fatal

;----------------------------------------------------------------------------------------------
; rst_trap_common  (0043h, 35 B)  common trap entry: DI, ITC(0x34) &=0x7f (clear TRAP), latch trap code in L (+port-0x40 shadow 8002) -> panic path
;   MTR1 35 B, 2.11 13 B, not every instruction aligns: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_rst_trap_common::
	di
	push	hl
	ld	a,(_port40_out_shadow)
	and	a,0dfh
	out0	(60h),a
	call	_sram_magic_init_c033_bit1
	pop	hl
	xor	a,a
	ld	i,a
L0054:
	ld	c,l
	ld	hl,0b00h
L0058:
	mlt	de
	ld	de,1h
	xor	a,a
	sbc	hl,de
	jr	nz,L0058
	jr	_panic_fatal
	nop
	nop

;----------------------------------------------------------------------------------------------
; NMI_ISR  (0066h, 27 B)  NMI handler: latch (c046/crit_nest), return
;----------------------------------------------------------------------------------------------
_NMI_ISR::
	di
	push	hl
	ld	l,2h
	push	af
	ld	a,i
	and	a,a
	jr	z,L0054
	ld	a,(_ring_flags)
	tst	1h
	jr	z,_rst_trap_common
	ld	(0f955h),a
	ld	(_crit_nest),a
	pop	af
	pop	hl
	ret

;----------------------------------------------------------------------------------------------
; panic_fatal  (0081h, 32 B)  terminal reset: DI, CR=0, BBR=0, RCR=0, poke ports 0x41/0xC0, -> 0200 warm reboot (classification calls it InitZ180SystemRegisters)
;   MTR1 32 B, 2.11 29 B, not every instruction aligns: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_panic_fatal::
	di
	xor	a,a
	ld	i,a
	ld	b,0h
	out0	(3fh),b
	out0	(39h),a
	ld	a,1h
	ld	(_crit_nest),a
	ld	sp,0fdb8h
	ld	hl,80cah
	ld	(80c0h),hl
	call	_hw_init_clear_ram
	jp	_scheduler_loop

;----------------------------------------------------------------------------------------------
; int0_isr  (00a1h, 39 B)  INT0 service: saves both register sets, crit_nest=1 around the banked 7:7F81h, EI, RET
;----------------------------------------------------------------------------------------------
_int0_isr::
	di
	push	af
	push	bc
	push	de
	push	hl
	ex	af,af'
	exx
	push	af
	push	bc
	push	de
	push	hl
	push	ix
	ld	a,1h
	ld	(_crit_nest),a
	call	_speech_queue_drain_step
	xor	a,a
	ld	(_crit_nest),a
	pop	ix
	pop	hl
	pop	de
	pop	bc
	pop	af
	exx
	ex	af,af'
	pop	hl
	pop	de
	pop	bc
	pop	af
	ei
	ret

;----------------------------------------------------------------------------------------------
; int_asci0_isr  (00c8h, 56 B)  ASCI0 vector: the same register frame around the banked 11:7CFCh
;----------------------------------------------------------------------------------------------
_int_asci0_isr::
	di
	push	af
	push	bc
	push	de
	push	hl
	ex	af,af'
	exx
	push	af
	push	bc
	push	de
	push	hl
	push	ix
	ld	a,1h
	ld	(_crit_nest),a
	call	_coin_uart_isr
	xor	a,a
	ld	(_crit_nest),a
	pop	ix
	pop	hl
	pop	de
	pop	bc
	pop	af
	exx
	ex	af,af'
	pop	hl
	pop	de
	pop	bc
	pop	af
	ei
	ret
	.db	0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0		; zero pad (unreferenced)

;----------------------------------------------------------------------------------------------
; vector_table  (0100h, 32 B)  Z180 interrupt vector table (I=01h): INT1, INT2, PRT0, PRT1, DMA0, DMA1, CSIO, ASCI0, ASCI1 (+ unused)
;----------------------------------------------------------------------------------------------
_vector_table::
	.dw	_int_unused_trap		; 0100
	.dw	_int_int2_isr		; 0102
	.dw	_prt0_tick_isr		; 0104
	.dw	_int_unused_trap		; 0106
	.dw	_dma0_stop_post		; 0108
	.dw	_RST2		; 010a
	.dw	_csio_transfer_isr		; 010c
	.dw	_int_asci0_isr		; 010e
	.dw	_asci1_isr		; 0110
	.dw	0h		; 0112
	.dw	0h		; 0114
	.dw	0h		; 0116
	.dw	0h		; 0118
	.dw	0h		; 011a
	.dw	0h		; 011c
	.dw	0h		; 011e

;----------------------------------------------------------------------------------------------
; sram_magic_init_c033_bit1  (0120h, 42 B)  if c033&2: write SRAM sentinel words 0xA55A/0xA5C4/0xE1F0 to cc86/86e4/86e2/80fe/c02f/8766/9282
;   MTR1 42 B, 2.11 38 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_sram_magic_init_c033_bit1::
	ld	a,(_ring_flags)
	tst	2h
	ret	z
	ld	hl,0a55ah
	ld	(_sram_magic_8040),hl
	ld	(_sram_magic_marker_d),hl
	ld	hl,0a5c4h
	ld	(_sram_magic_marker_c),hl
	ld	(_sram_magic_marker_a),hl
	ld	hl,0e1f0h
	ld	(_sram_integrity_magic),hl
	ld	(_sram_magic_marker_b),hl
	ld	(_sram_integrity_magic_810a),hl
	ret
D0146:
	.db	3ch,0h,0h,0h

;----------------------------------------------------------------------------------------------
; hex_digits  (014ah, 182 B)  ASCII hex digit table "0123456789ABCDEF" (+ zero pad to 0200h)
;----------------------------------------------------------------------------------------------
hex_digits::
	.db	30h,31h,32h,33h,34h,35h,36h,37h,38h,39h,41h,42h,43h,44h,45h,46h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h,0h
	.db	0h,0h,0h,0h,0h,0h

;----------------------------------------------------------------------------------------------
; start  (0200h, 9 B)  startup: SP=FDB8h; __bank_init returns to _start_bank_init2, which runs it again and returns to _start_run
;----------------------------------------------------------------------------------------------
_start::
	ld	sp,0fdb8h
	ld	hl,_start_bank_init2
	jp	__bank_init

;----------------------------------------------------------------------------------------------
; start_bank_init2  (0209h, 6 B)  second __bank_init pass
;----------------------------------------------------------------------------------------------
_start_bank_init2::
	ld	hl,_start_run
	jp	__bank_init

;----------------------------------------------------------------------------------------------
; start_run  (020fh, 3 B)  calls _boot_ireg_check, then halts
;----------------------------------------------------------------------------------------------
_start_run::
	call	_boot_ireg_check

;----------------------------------------------------------------------------------------------
; abort  (0212h, 7 B)  MTR1-specific (no 2.11 counterpart)
;----------------------------------------------------------------------------------------------
_abort::
	halt
	jr	_abort
D0215:
	.db	0b8h,0fdh,0ffh,0ffh
	.end
