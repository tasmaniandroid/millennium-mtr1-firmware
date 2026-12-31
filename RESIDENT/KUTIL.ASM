; KUTIL.ASM -- MTR1 PBAXS05 V1.0 resident kernel, 0A37h-0B8Ch (342 B), hand assembly
;   counterpart of the 2.11 KUTIL.ASM (freeze tree-L16-211r2): names, symbolic operands and header comments
;   flow forward from it where the code aligns; every byte is the PBAXS05 one.  Placement: CODE, logical == physical,
;   linked in this order after RESIDENT\VORDER (no bytes); the resident objects end at 0C33h, SC180.LIB starts at 0C34h.
	.z180
	.extern	_sched_lock
	.extern	_sched_unlock
	.extern	_timer_now
	.cseg

;----------------------------------------------------------------------------------------------
; sched_locked_copy4_inc_u32  (0a37h, 78 B)  4-byte counter +1 snapshot into c005, copied back under sched_lock
;   MTR1 78 B, 2.11 20 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_sched_locked_copy4_inc_u32::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	a,4h
	jr	L0a5d
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	a,3h
L0a5d:
	push	ix
	push	hl
	pop	ix
	ld	l,(ix+0h)
	ld	h,(ix+1h)
	ld	bc,1h
	add	hl,bc
	ld	(_timer_now),hl
	ld	l,(ix+2h)
	ld	h,(ix+3h)
	ld	bc,0h
	adc	hl,bc
	ld	(_timer_now+2),hl
	push	ix
	pop	hl
	pop	ix
	ld	b,a
	jr	L0abf

;----------------------------------------------------------------------------------------------
; sched_locked_snapshot4  (0a85h, 40 B)  delay loops then copy 4 bytes from c005 under sched_lock (timer helper)
;   MTR1 40 B, 2.11 20 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_sched_locked_snapshot4::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	b,4h
	jr	L0abf
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	b,3h
	jr	L0abf

;----------------------------------------------------------------------------------------------
; sched_locked_snapshot2  (0aadh, 67 B)  2-byte variant of 0a85
;----------------------------------------------------------------------------------------------
_sched_locked_snapshot2::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	b,2h
L0abf:
	ld	a,(de)
	push	de
	ld	d,h
	ld	e,l
	ld	c,b
	ld	b,0h
	push	bc
	call	_busy_delay_loop_a
	pop	bc
	ld	hl,_timer_now
	push	bc
	call	_busy_delay_loop_b
	pop	bc
	ex	de,hl
	ld	e,c
	pop	bc
	call	_sched_lock
	ld	(bc),a
	jr	L0adf
	call	_sched_lock
L0adf:
	ld	c,e
	ld	b,0h
	ld	de,_timer_now
	ex	de,hl
	ld	a,c
	and	a,a
	jr	nz,L0aeb
	nop
L0aeb:
	ldir
	jp	_sched_unlock

;----------------------------------------------------------------------------------------------
; sched_locked_store8_clear_u16  (0af0h, 37 B)  store byte, clear u16 at p4 under sched_lock
;----------------------------------------------------------------------------------------------
_sched_locked_store8_clear_u16::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	call	_sched_lock
	ld	(hl),e
	ld	a,c
	or	a,b
	jr	z,L0b12
	xor	a,a
	ld	(bc),a
	inc	bc
	ld	(bc),a
L0b12:
	jp	_sched_unlock

;----------------------------------------------------------------------------------------------
; inc_u16_at  (0b15h, 36 B)  16-bit increment of word at ptr, under sched_lock (stat counters) (~87) [tentative]
;----------------------------------------------------------------------------------------------
_inc_u16_at::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	a,(de)
	ld	c,(hl)
	inc	hl
	ld	b,(hl)
	dec	hl
	sub	a,c
	sub	a,b
	inc	bc
	add	a,c
	add	a,b
	call	_sched_lock
	ld	(de),a
	ld	(hl),c
	inc	hl
	ld	(hl),b
	jp	_sched_unlock

;----------------------------------------------------------------------------------------------
; sched_locked_delta_update  (0b39h, 34 B)  sched_lock; *p3 = (*p3-*HL)+p4; *HL=p4
;----------------------------------------------------------------------------------------------
_sched_locked_delta_update::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	ld	a,(de)
	ld	b,(hl)
	sub	a,b
	add	a,c
	call	_sched_lock
	ld	(de),a
	ld	(hl),c
	jp	_sched_unlock

;----------------------------------------------------------------------------------------------
; sum8_buf  (0b5bh, 26 B)  8-bit additive checksum over a buffer (~20) [tentative]
;----------------------------------------------------------------------------------------------
_sum8_buf::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	xor	a,a
	ld	c,e
	ld	b,d
	call	_busy_delay_loop_b
	ld	l,a
	ld	h,0h
	ret

;----------------------------------------------------------------------------------------------
; busy_delay_loop_a  (0b75h, 12 B)  decrement-to-zero spin loop
;----------------------------------------------------------------------------------------------
_busy_delay_loop_a::
	push	de
L0b76:
	sub	a,(hl)
	inc	hl
	dec	bc
	ld	e,a
	ld	a,b
	or	a,c
	ld	a,e
	jr	nz,L0b76
	pop	de
	ret

;----------------------------------------------------------------------------------------------
; busy_delay_loop_b  (0b81h, 12 B)  decrement-to-zero spin loop
;----------------------------------------------------------------------------------------------
_busy_delay_loop_b::
	push	de
L0b82:
	add	a,(hl)
	inc	hl
	dec	bc
	ld	e,a
	ld	a,b
	or	a,c
	ld	a,e
	jr	nz,L0b82
	pop	de
	ret
	.end
