; KIPC.ASM -- MTR1 PBAXS05 V1.0 resident kernel, 0652h-09D4h (899 B), hand assembly
;   counterpart of the 2.11 KIPC.ASM (freeze tree-L16-211r2): names, symbolic operands and header comments
;   flow forward from it where the code aligns; every byte is the PBAXS05 one.  Placement: CODE, logical == physical,
;   linked in this order after RESIDENT\VORDER (no bytes); the resident objects end at 0C33h, SC180.LIB starts at 0C34h.
	.z180
	.extern	_crit_exit
	.extern	_crit_exit_keep_ix
	.extern	_cur_tcb
	.extern	_os_tick
	.extern	_task_check_id
	.extern	_task_table
	.extern	_wdog_kick_flag
	.cseg

;----------------------------------------------------------------------------------------------
; task_set_flags  (0652h, 32 B)  set event bits on task + arm deadline = os_tick+delay+1
;----------------------------------------------------------------------------------------------
_task_set_flags::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	push	ix
	call	_task_check_id
	ld	l,e
	ld	d,b
	ld	e,c
	jr	L0688

;----------------------------------------------------------------------------------------------
; task_set_flags_cur  (0672h, 63 B)  same as task_set_flags for cur_tcb
;----------------------------------------------------------------------------------------------
_task_set_flags_cur::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	ix
	ld	ix,(_cur_tcb)
L0688:
	ld	a,l
	ld	h,0h
	call	_crit_enter
	jr	nz,L06ad
	ld	a,(ix+0h)
	and	a,b
	ld	c,a
	ld	a,(ix+0h)
	or	a,b
	ld	(ix+0h),a
	dec	hl
	add	hl,hl
	ex	de,hl
	add	ix,de
	ld	de,(_os_tick)
	add	hl,de
	inc	hl
	ld	(ix+0fh),l
	ld	(ix+10h),h
L06ad:
	ld	a,c
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; task_clear_flags_lo4_all  (06b1h, 4 B)  entry E=0x0f into task_clear_flags_lo4
;----------------------------------------------------------------------------------------------
_task_clear_flags_lo4_all::
	ld	e,0fh
	jr	L06c5

;----------------------------------------------------------------------------------------------
; task_clear_flags_lo4  (06b5h, 28 B)  clear low-nibble bits of TCB flags(+0)/pending(+4)
;----------------------------------------------------------------------------------------------
_task_clear_flags_lo4::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
L06c5:
	push	ix
	call	_task_check_id
	ld	a,0fh
	and	a,e
	ld	b,a
	di
	jr	L06ec

;----------------------------------------------------------------------------------------------
; task_clear_flags  (06d1h, 51 B)  clear event bits (pending+enabled) for a task
;----------------------------------------------------------------------------------------------
_task_clear_flags::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	ix
	call	_task_check_id
	ld	a,e
	call	_crit_enter
	jr	nz,L06ad
L06ec:
	ld	a,(ix+0h)
	and	a,b
	ld	c,a
	ld	a,b
	cpl
	ld	b,a
	ld	a,(ix+0h)
	and	a,b
	ld	(ix+0h),a
	ld	a,(ix+4h)
	and	a,b
	ld	(ix+4h),a
	jr	L06ad

;----------------------------------------------------------------------------------------------
; crit_enter  (0704h, 21 B)  DI (nest entry; arg variants fall in)
;----------------------------------------------------------------------------------------------
_crit_enter::
	di
	ld	b,1h
	cp	b
	ret	z
	ld	b,2h
	cp	b
	ret	z
	ld	b,4h
	cp	3h
	ret	z
	ld	b,8h
	ld	c,0ffh
	cp	4h
	ret

;----------------------------------------------------------------------------------------------
; task_flags_set40_notify  (0719h, 8 B)  flags|=0x40; if !(flags&0x20) c044=flags
;----------------------------------------------------------------------------------------------
_task_flags_set40_notify::
	ld	a,(ix+0h)
	or	a,40h
	ld	(ix+0h),a

;----------------------------------------------------------------------------------------------
; task_flags_notify_c044  (0721h, 3 B)  if !(flags&0x20) c044=flags
;----------------------------------------------------------------------------------------------
_task_flags_notify_c044::
	ld	a,(ix+0h)

;----------------------------------------------------------------------------------------------
; task_val_notify_c044  (0724h, 8 B)  if !(v&0x20) c044=v
;----------------------------------------------------------------------------------------------
_task_val_notify_c044::
	tst	20h
	ret	nz
	ld	(_wdog_kick_flag),a
	ret

;----------------------------------------------------------------------------------------------
; task_flags_mask_sig_wrap  (072ch, 4 B)  thin wrapper over task_flags_and_mask_signal40 (many bank callers)
;----------------------------------------------------------------------------------------------
_task_flags_mask_sig_wrap::
	ld	b,7fh
	jr	_task_flags_and_mask_signal40

;----------------------------------------------------------------------------------------------
; task_block  (0730h, 6 B)  set a task's BLOCKED bit (state 0x80) under a critical section
;   MTR1 6 B, 2.11 4 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_task_block::
	ld	c,80h
	jr	L073c
	ld	b,0bfh

;----------------------------------------------------------------------------------------------
; task_flags_and_mask_signal40  (0736h, 4 B)  task_check_id; flags&=mask; if 0x40 set -> notify; crit_exit
;----------------------------------------------------------------------------------------------
_task_flags_and_mask_signal40::
	ld	c,0h
	jr	L073e

;----------------------------------------------------------------------------------------------
; task_set_flag40  (073ah, 27 B)  flags |= 0x40 on task (id via task_check_id); wakes via 0724 if changed
;----------------------------------------------------------------------------------------------
_task_set_flag40::
	ld	c,40h
L073c:
	ld	b,0ffh
L073e:
	push	ix
	call	_task_check_id
	di
	ld	a,(ix+0h)
	and	a,b
	or	a,c
	ld	(ix+0h),a
	tst	40h
	call	nz,_task_val_notify_c044
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; task_signal_grp  (0755h, 16 B)  atomically OR a 4-byte event-flag group into a task (variant)
;----------------------------------------------------------------------------------------------
_task_signal_grp::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; task_post_data_noevt  (0765h, 7 B)  BC=DE, DE=0 variant of task_post_evt entry
;----------------------------------------------------------------------------------------------
_task_post_data_noevt::
	push	de
	pop	bc
	ld	de,0h
	jr	L077f

;----------------------------------------------------------------------------------------------
; task_signal  (076ch, 16 B)  atomically OR a 4-byte event-flag group into a task
;----------------------------------------------------------------------------------------------
_task_signal::
_task_signal_alt::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; task_post_evt_nodata  (077ch, 22 B)  L=task id, DE=event bits, BC=0 (H=2) -> signal path; used by ISRs/drivers
;   MTR1 22 B, 2.11 8 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_task_post_evt_nodata::
	ld	bc,0h
L077f:
	ld	h,2h
	jp	L08f6
	ld	hl,0ffffh
	ld	de,0ffffh
	jr	L0795
	ex	de,hl
	ld	hl,0h
	jr	L0795

;----------------------------------------------------------------------------------------------
; cur_task_clr_ev_bits_exit  (0792h, 14 B)  clear bits in cur_tcb via 07dd, crit_exit
;----------------------------------------------------------------------------------------------
_cur_task_clr_ev_bits_exit::
	ld	de,0h
L0795:
	push	de
	pop	bc
	ex	de,hl
	push	ix
	ld	ix,(_cur_tcb)
	jr	L07d7

;----------------------------------------------------------------------------------------------
; task_evt_clear_locked  (07a0h, 31 B)  task event-word op (via 07dd) inside a critical section [tentative]
;   MTR1 31 B, 2.11 8 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_task_evt_clear_locked::
	ld	de,0ffffh
	ld	bc,0ffffh
	jr	L07d2
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	de
	pop	bc
	ld	de,0h
	jr	L07d2

;----------------------------------------------------------------------------------------------
; task_clear_flags4_locked  (07bfh, 30 B)  task_check_id + clear TCB flags in a critical section (twin of task_or_flags4_locked) [tentative]
;----------------------------------------------------------------------------------------------
_task_clear_flags4_locked::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	bc,0h
L07d2:
	push	ix
	call	_task_check_id
L07d7:
	call	_tcb_clear_bits_w2_then_w4
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; tcb_clear_bits_w2_then_w4  (07ddh, 9 B)  calls 07e6 then clears bits in tcb+4/+5
;----------------------------------------------------------------------------------------------
_tcb_clear_bits_w2_then_w4::
	call	_tcb_clear_bits_w2
	inc	ix
	inc	ix
	push	bc
	pop	de

;----------------------------------------------------------------------------------------------
; tcb_clear_bits_w2  (07e6h, 137 B)  clears mask bits in tcb+2/+3
;   MTR1 137 B, 2.11 18 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_tcb_clear_bits_w2::
	di
	ld	a,e
	cpl
	and	a,(ix+2h)
	ld	(ix+2h),a
	ld	a,d
	cpl
	and	a,(ix+3h)
	ld	(ix+3h),a
	ret
	push	de
	pop	bc
	ld	de,0h
	jr	L0802
	ld	bc,0h
L0802:
	ld	h,7h
	push	ix
	call	_task_check_id
	di
	push	ix
	call	_tcb_or_flags4
L080f:
	pop	ix
	ld	a,(ix+0h)
	and	a,0efh
	ld	b,a
	ld	a,(ix+7h)
	or	a,(ix+8h)
	or	a,(ix+9h)
	or	a,(ix+0ah)
	ld	a,b
	jr	z,L0828
	or	a,10h
L0828:
	ld	(ix+0h),a
	jp	_crit_exit
	ld	hl,0ffffh
	ld	de,0ffffh
	jr	L083f
	ex	de,hl
	ld	hl,0h
	jr	L083f
	ld	de,0h
L083f:
	push	de
	pop	bc
	ex	de,hl
	push	ix
	ld	ix,(_cur_tcb)
	jr	L0861
	ld	de,0ffffh
	ld	bc,0ffffh
	jr	L085c
	push	de
	pop	bc
	ld	de,0h
	jr	L085c
	ld	bc,0h
L085c:
	push	ix
	call	_task_check_id
L0861:
	push	ix
	push	bc
	ld	bc,5h
	add	ix,bc
	pop	bc
	call	_tcb_clear_bits_w2_then_w4
	jr	L080f

;----------------------------------------------------------------------------------------------
; task_or_byte6  (086fh, 16 B)  atomically OR bits into TCB field +6
;----------------------------------------------------------------------------------------------
_task_or_byte6::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; tcb_or_flags6_by_id  (087fh, 18 B)  task_check_id; tcb+6|=mask; crit_exit
;----------------------------------------------------------------------------------------------
_tcb_or_flags6_by_id::
	push	ix
	call	_task_check_id
	di
	ld	a,(ix+6h)
	or	a,e
	ld	(ix+6h),a
	jp	_crit_exit
	ld	l,0ffh

;----------------------------------------------------------------------------------------------
; cur_tcb_clear_flags6  (0891h, 9 B)  cur_tcb+6 &= ~mask
;----------------------------------------------------------------------------------------------
_cur_tcb_clear_flags6::
	push	ix
	ld	ix,(_cur_tcb)
	ex	de,hl
	jr	L08b3

;----------------------------------------------------------------------------------------------
; cur_tcb_clear_all_flags6  (089ah, 4 B)  08ae(0xff)
;----------------------------------------------------------------------------------------------
_cur_tcb_clear_all_flags6::
	ld	e,0ffh
	jr	_tcb_clear_flags6_by_id

;----------------------------------------------------------------------------------------------
; task_clear_byte6  (089eh, 16 B)  clear bits in TCB field +6 (counterpart of task_or_byte6)
;----------------------------------------------------------------------------------------------
_task_clear_byte6::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix

;----------------------------------------------------------------------------------------------
; tcb_clear_flags6_by_id  (08aeh, 17 B)  task_check_id; tcb+6 &= ~mask
;----------------------------------------------------------------------------------------------
_tcb_clear_flags6_by_id::
	push	ix
	call	_task_check_id
L08b3:
	di
	ld	a,e
	cpl
	and	a,(ix+6h)
	ld	(ix+6h),a
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; evt_bcast_pending_set  (08bfh, 11 B)  atomically OR a mask into evt_bcast_pending (c035: pending broadcast-event mask, fanned out to every TCB by sysflag_c035_fanout_to_tasks) [tentative]
;----------------------------------------------------------------------------------------------
; c035 = pending broadcast-event mask: this ORs bits in; the fan-out (09a7) ORs each bit into TCB+5 of every task whose TCB+6 subscribes to it, then clears the delivered bits
_evt_bcast_pending_set::
	di
	ld	a,(0f944h)
	or	a,l
	ld	(0f944h),a
	jp	_crit_exit_keep_ix

;----------------------------------------------------------------------------------------------
; tcb_or_flags4_by_id_locked  (08cah, 23 B)  task_check_id; di; tcb_or_flags4
;----------------------------------------------------------------------------------------------
_tcb_or_flags4_by_id_locked::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	de
	pop	bc
	ld	de,0h
	jr	L08f4

;----------------------------------------------------------------------------------------------
; task_or_flags4_locked  (08e1h, 33 B)  task_check_id + tcb_or_flags4 inside a critical section (~8) [tentative]
;----------------------------------------------------------------------------------------------
_task_or_flags4_locked::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	bc,0h
L08f4:
	ld	h,0bh
L08f6:
	push	ix
	call	_task_check_id
	di
	call	_tcb_or_flags4
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; tcb_or_flags4  (0902h, 72 B)  OR 4 flag bytes into a TCB (inner helper of task_signal)
;   MTR1 72 B, 2.11 36 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_tcb_or_flags4::
	ex	de,hl
	ld	e,d
	ld	d,0h
	add	ix,de
	ex	de,hl
	ld	a,(ix+0h)
	or	a,e
	ld	(ix+0h),a
	ld	a,(ix+1h)
	or	a,d
	ld	(ix+1h),a
	ld	a,(ix+2h)
	or	a,c
	ld	(ix+2h),a
	ld	a,(ix+3h)
	or	a,b
	ld	(ix+3h),a
	ret
	ld	hl,0ffffh
	ld	de,0ffffh
	jr	L0937
	ex	de,hl
	ld	hl,0h
	jr	L0937
	ld	de,0h
L0937:
	push	de
	pop	bc
	ex	de,hl
	push	ix
	ld	ix,(_cur_tcb)
	jr	L0979
	ld	de,0ffffh
	ld	bc,0ffffh
	jr	L0974

;----------------------------------------------------------------------------------------------
; tcb_clear_bits_ix9_by_id  (094ah, 23 B)  task_check_id; 07dd(mask, ix+9)
;----------------------------------------------------------------------------------------------
_tcb_clear_bits_ix9_by_id::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	de
	pop	bc
	ld	de,0h
	jr	L0974

;----------------------------------------------------------------------------------------------
; task_clear_evt_bits  (0961h, 34 B)  clear a 16-bit mask in a task's TCB event word (~17) [tentative]
;----------------------------------------------------------------------------------------------
_task_clear_evt_bits::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	ld	bc,0h
L0974:
	push	ix
	call	_task_check_id
L0979:
	push	bc
	ld	bc,9h
	add	ix,bc
	pop	bc
	jp	L07d7

;----------------------------------------------------------------------------------------------
; task_flags_reset_clr_slots  (0983h, 36 B)  keeps flag hi bits, clears flags low bits and 13 slot bytes of the TCB
;----------------------------------------------------------------------------------------------
_task_flags_reset_clr_slots::
	push	ix
	call	_task_check_id
	di
	ld	a,(ix+0h)
	and	a,0f0h
	and	a,0bfh
	and	a,7fh
	and	a,0efh
	ld	(ix+0h),a
	ld	b,0h
	xor	a,a
L099a:
	ld	(ix+2h),b
	inc	ix
	inc	a
	cp	0dh
	jr	c,L099a
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; sysflag_c035_fanout_to_tasks  (09a7h, 46 B)  for each of 0x36 TCBs, ORs mask into byte5 if byte6 matches; clears bit in c035
;----------------------------------------------------------------------------------------------
_sysflag_c035_fanout_to_tasks::
	ld	l,a
	cpl
	ld	h,a
	ld	b,0h
	ld	ix,_task_table
	ld	de,18h
L09b3:
	ld	a,l
	and	a,(ix+6h)
	jr	z,L09c1
	di
	or	a,(ix+5h)
	ld	(ix+5h),a
	ei
L09c1:
	add	ix,de
	inc	b
	ld	a,b
	cp	26h
	jr	c,L09b3
	di
	ld	a,(0f944h)
	and	a,h
	ld	(0f944h),a
	ei
	jr	nz,_sysflag_c035_fanout_to_tasks
	ret
	.end
