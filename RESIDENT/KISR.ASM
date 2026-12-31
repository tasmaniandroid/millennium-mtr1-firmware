; KISR.ASM -- MTR1 PBAXS05 V1.0 resident kernel, 0515h-0651h (317 B), hand assembly
;   counterpart of the 2.11 KISR.ASM (freeze tree-L16-211r2): names, symbolic operands and header comments
;   flow forward from it where the code aligns; every byte is the PBAXS05 one.  Placement: CODE, logical == physical,
;   linked in this order after RESIDENT\VORDER (no bytes); the resident objects end at 0C33h, SC180.LIB starts at 0C34h.
	.z180
	.include	"ASM\TASKIDSA.INC"
; TASK_<role> kernel task ids
	.extern	_asci1_b03_tx_cur
	.extern	_crit_nest
	.extern	_csio_peer_link_fsm
	.extern	_isr_flag_f94b
	.extern	_ncc_conn_cfg_copy
	.extern	_ncc_rx_state
	.extern	_os_tick
	.extern	_os_tick32
	.extern	_ram_ef0e
	.extern	_ram_8998
	.extern	_ram_8be9
	.extern	_ring_flags
	.extern	_task_post_evt_nodata
	.extern	_task_table
	.extern	_tone_seq_tick
	.extern	_modem_signal_debounce_tick
	.extern	_ncc_rx_timeout_reset_state
	.extern	_swipe_state_machine
	.extern	_line_signal_poll_p41_bit7
	.extern	_line_signal_poll_p41_2c
	.extern	_dtmf_code_poll
	.extern	_dtmf_timeout_poll_a
	.extern	_line_hook_dtmf_poll
	.extern	_keypad_tone_key_poll
	.cseg

;----------------------------------------------------------------------------------------------
; prt0_tick_isr  (0515h, 80 B)  PRT0 vector: system tick (2.11 _prt0_tick_isr counterpart, MTR1 shape)
;----------------------------------------------------------------------------------------------
_prt0_tick_isr::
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
	in0	a,(10h)
	in0	a,(0ch)
	in0	a,(0dh)
	call	_csio_peer_link_fsm
	ld	a,(0f949h)
	inc	a
	cp	8h
	jp	c,L0550
	in0	a,(34h)
	or	a,4h
	ld	(0f95bh),a
	ld	b,a
	ld	a,(0f948h)
	and	a,a
	jp	nz,L054f
	out0	(34h),b
L054f:
	xor	a,a
L0550:
	ld	(0f949h),a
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
; int_int2_isr  (0565h, 86 B)  INT2 ISR (vector 0x0102): 100-count sub-tick (c03b/c03c) setting TCB flag 0x40 on tasks bb02/baea, per-N-tick service fan-outs 49a2..49f6, tone_seq_tick, task_post_evt_
;   MTR1 86 B, 2.11 251 B, not every instruction aligns: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_int_int2_isr::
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
	ld	a,(_ring_flags)
	or	a,4h
	ld	(_ring_flags),a
	ld	(0f948h),a
	in0	a,(34h)
	and	a,0fbh
	out0	(34h),a
	ld	(0f95bh),a
	ld	hl,(_os_tick32)
	ld	de,1h
	add	hl,de
	ld	(_os_tick32),hl
	ld	(_os_tick),hl
	jr	nc,L059e
	ld	hl,(0f950h)
	inc	hl
	ld	(0f950h),hl
L059e:
	ld	a,(0f94ah)
	inc	a
	cp	64h
	jp	c,_prt0_tick_body
	ld	a,(_isr_flag_f94b)
	inc	a
	ld	(_isr_flag_f94b),a
	ld	ix,_task_table+24
	ld	a,(ix+0h)
	or	a,40h
	ld	(ix+0h),a
	xor	a,a

;----------------------------------------------------------------------------------------------
; prt0_tick_body  (05bbh, 151 B)  tick body reached from _prt0_tick_isr (jp c)
;----------------------------------------------------------------------------------------------
_prt0_tick_body::
	ld	(0f94ah),a
	cp	19h
	jp	z,L05c7
	cp	4bh
	jr	nz,L05d3
L05c7:
	ld	ix,_task_table
	ld	a,(ix+0h)
	or	a,40h
	ld	(ix+0h),a
L05d3:
	ei
	ld	a,(_ncc_rx_state)
	and	a,a
	jr	z,L05ec
	ld	hl,_ncc_conn_cfg_copy
	ld	a,(_ram_ef0e)
	inc	a
	cp	(hl)
	jp	c,L05e9
	call	_ncc_rx_timeout_reset_state
	xor	a,a
L05e9:
	ld	(_ram_ef0e),a
L05ec:
	ld	a,(_asci1_b03_tx_cur)
	and	a,a
	jr	z,L0601
	dec	a
	ld	(_asci1_b03_tx_cur),a
	and	a,a
	jr	nz,L0601
	ld	l,TASK_NCC_L2
	ld	de,20h
	call	_task_post_evt_nodata
L0601:
	ld	a,(_ram_8998)
	xor	a,1h
	ld	(_ram_8998),a
	jr	nz,L061d
	call	_line_signal_poll_p41_bit7
	call	_line_signal_poll_p41_2c
	call	_dtmf_code_poll
	call	_dtmf_timeout_poll_a
	call	_line_hook_dtmf_poll
	call	_keypad_tone_key_poll
L061d:
	ld	a,(_ram_8be9)
	inc	a
	cp	5h
	jp	c,L062a
	call	_swipe_state_machine
	xor	a,a
L062a:
	ld	(_ram_8be9),a
	call	_tone_seq_tick
	call	_modem_signal_debounce_tick
	di
	xor	a,a
	ld	(0f948h),a
	ld	a,(0f95bh)
	and	a,4h
	in0	b,(34h)
	or	a,b
	out0	(34h),a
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
	.end
