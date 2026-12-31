; TONESEQ.ASM -- MTR1 PBAXS05 V1.0 resident kernel, 0B8Dh-0C33h (167 B), hand assembly
;   counterpart of the 2.11 HEAPTONE.ASM (freeze tree-L16-211r2): names, symbolic operands and header comments
;   flow forward from it where the code aligns; every byte is the PBAXS05 one.  Placement: CODE, logical == physical,
;   linked in this order after RESIDENT\VORDER (no bytes); the resident objects end at 0C33h, SC180.LIB starts at 0C34h.
	.z180
	.extern	_call_tone_state_b
	.extern	_evt_bcast_pending_set
	.extern	_provision_param_f92f
	.extern	_tone_param_f92e
	.extern	_error_report
	.extern	_modem_write_cr3_or_90_cr0_1b
	.extern	_modem_set_receive_cr3_80
	.cseg

;----------------------------------------------------------------------------------------------
; tone_seq_table  (0b8dh, 16 B)  16-byte table read by the tone sequencer (index -> step value)
;----------------------------------------------------------------------------------------------
_tone_seq_table::
	.db	0dh,1h,2h,3h,4h,5h,6h,7h,8h,9h,0ah,0bh,0ch,0eh,0fh,0h

;----------------------------------------------------------------------------------------------
; call_tone_state_b_set_flag  (0b9dh, 9 B)  store HL at 9124, flag 9123=1 (tone sequence start)
;----------------------------------------------------------------------------------------------
_call_tone_state_b_set_flag::
	ld	(86dch),hl
	ld	a,1h
	ld	(_call_tone_state_b),a
	ret

;----------------------------------------------------------------------------------------------
; tone_seq_stop  (0ba6h, 9 B)  modem_cr3_keep_hi_cr0_clear (stop), 9123=0
;----------------------------------------------------------------------------------------------
_tone_seq_stop::
	call	_modem_set_receive_cr3_80
	ld	a,0h
	ld	(_call_tone_state_b),a
	ret

;----------------------------------------------------------------------------------------------
; tone_seq_tick  (0bafh, 133 B)  9123 state machine stepping a 0-terminated tone string via far calls (0xC6D tail)
;   MTR1 133 B, 2.11 0 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_tone_seq_tick::
	ld	a,(_call_tone_state_b)
	cp	0h
	jr	z,L0c33
	cp	1h
	jr	z,L0bd4
	cp	2h
	jr	z,L0c00
	cp	3h
	jr	z,L0c15
	cp	4h
	jr	z,L0c15
	ld	a,0h
	ld	(_call_tone_state_b),a
	ld	hl,2030h
	push	hl
	call	_error_report
	pop	hl
	ret
L0bd4:
	ld	hl,(86dch)
	ld	a,(hl)
L0bd8:
	cp	0dh
	jr	z,L0bf4
	ld	e,a
	ld	d,0h
	ld	hl,_tone_seq_table
	add	hl,de
	ld	l,(hl)
	call	_modem_write_cr3_or_90_cr0_1b
	ld	a,2h
	ld	(_call_tone_state_b),a
	ld	a,(_provision_param_f92f)
	ld	(86dah),a
	jr	L0c33
L0bf4:
	ld	a,0c8h
	ld	(86dah),a
	ld	a,4h
	ld	(_call_tone_state_b),a
	jr	L0c33
L0c00:
	ld	hl,86dah
	dec	(hl)
	jr	nz,L0c33
	ld	a,3h
	ld	(_call_tone_state_b),a
	ld	a,(_tone_param_f92e)
	ld	(86dah),a
	call	_modem_set_receive_cr3_80
	ret
L0c15:
	ld	hl,86dah
	dec	(hl)
	jr	nz,L0c33
	ld	hl,(86dch)
	inc	hl
	ld	(86dch),hl
	ld	hl,(86dch)
	ld	a,(hl)
	and	a,a
	jr	nz,L0bd8
	ld	a,0h
	ld	(_call_tone_state_b),a
	ld	l,4h
	call	_evt_bcast_pending_set
L0c33:
	ret
	.end
