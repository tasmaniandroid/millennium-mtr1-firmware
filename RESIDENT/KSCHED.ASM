; KSCHED.ASM -- MTR1 PBAXS05 V1.0 resident kernel, 0219h-0514h (764 B), hand assembly
;   counterpart of the 2.11 KSCHED.ASM (freeze tree-L16-211r2): names, symbolic operands and header comments
;   flow forward from it where the code aligns; every byte is the PBAXS05 one.  Placement: CODE, logical == physical,
;   linked in this order after RESIDENT\VORDER (no bytes); the resident objects end at 0C33h, SC180.LIB starts at 0C34h.
	.z180
	.extern	_crit_exit
	.extern	_ctx_nest_level
	.extern	_ctx_stack_ptr
	.extern	_cur_task_id
	.extern	_cur_tcb
	.extern	_event_grp0
	.extern	_event_grp23
	.extern	_os_tick
	.extern	_ring_flags
	.extern	_rst_trap_common
	.extern	_sched_flags_f952
	.extern	_sram_magic_8040
	.extern	_sram_magic_marker_d
	.extern	_sysflag_c035_fanout_to_tasks
	.extern	_task_flags_notify_c044
	.extern	_task_flags_set40_notify
	.extern	_task_table
	.extern	_task_val_notify_c044
	.extern	_terminal_cond_msg_id
	.extern	_wdog_strobe
	.cseg

;----------------------------------------------------------------------------------------------
; scheduler_loop  (0219h, 252 B)  non-preemptive scheduler: scan 38 TCBs (ids 0-25h), compute ready bits, dispatch first ready task (state bit 0x40); fragments continue at 0315/03f4
;   MTR1 252 B, 2.11 246 B, not every instruction aligns: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_scheduler_loop::
	di
	ld	sp,0fdb8h
	ld	hl,80cah
	ld	(80c0h),hl
	ld	hl,0f45ch
	ld	(_ctx_stack_ptr),hl
	ei
	ld	a,(_sched_flags_f952)
	and	a,a
	call	nz,_sched_rebuild_task_order
L0231:
	ld	a,(0f944h)
	and	a,a
	call	nz,_sysflag_c035_fanout_to_tasks
	ld	hl,_task_table+23
	ld	bc,18h
	xor	a,a
	sbc	hl,bc
L0241:
	ld	a,b
	cp	26h
	jr	nc,L0231
	inc	b
	ld	de,18h
	add	hl,de
	ld	a,(hl)
	call	_tcb_addr_from_id
	ld	a,(ix+0h)
	tst	0fh
	jr	z,L0260
	tst	80h
	call	z,_task_val_notify_c044
	call	_task_deadline_check_all
L0260:
	ld	a,(ix+0h)
	tst	80h
	jr	nz,L0241
	push	hl
	ld	a,(ix+0bh)
	cpl
	and	a,(ix+2h)
	ld	l,a
	ld	a,(ix+0ch)
	cpl
	and	a,(ix+3h)
	ld	h,a
	ld	a,(ix+0dh)
	cpl
	and	a,(ix+4h)
	ld	e,a
	ld	a,(ix+0eh)
	cpl
	and	a,(ix+5h)
	ld	d,a
	ld	a,(ix+0h)
	tst	10h
	jr	z,L02b9
	ld	a,(ix+2h)
	ld	c,(ix+7h)
	and	a,c
	cp	c
	jr	nz,L02c0
	ld	a,(ix+3h)
	ld	c,(ix+8h)
	and	a,c
	cp	c
	jr	nz,L02c0
	ld	a,(ix+4h)
	ld	c,(ix+9h)
	and	a,c
	cp	c
	jr	nz,L02c0
	ld	a,(ix+5h)
	ld	c,(ix+0ah)
	and	a,c
	cp	c
	jr	nz,L02c0
L02b9:
	ld	a,h
	or	a,l
	or	a,d
	or	a,e
	call	nz,_task_flags_set40_notify
L02c0:
	ld	a,(ix+0h)
	tst	40h
	jr	nz,L02cc
	pop	hl
	jp	L0241
L02cc:
	ex	(sp),hl
	ld	a,(hl)
	pop	hl
	ld	(_cur_task_id),a
	ld	(_cur_tcb),ix
	di
	ld	(_event_grp23),hl
	ld	(_event_grp0),de
	ld	a,l
	cpl
	and	a,(ix+2h)
	ld	(ix+2h),a
	ld	a,h
	cpl
	and	a,(ix+3h)
	ld	(ix+3h),a
	ld	a,e
	cpl
	and	a,(ix+4h)
	ld	(ix+4h),a
	ld	a,d
	cpl
	and	a,(ix+5h)
	ld	(ix+5h),a
	call	_task_flags_notify_c044
	and	a,0bfh
	and	a,0efh
	ld	(ix+0h),a
	xor	a,a
	ld	(ix+7h),a
	ld	(ix+8h),a
	ld	(ix+9h),a
	ld	(ix+0ah),a

;----------------------------------------------------------------------------------------------
; scheduler_loop_dispatch_return  (0315h, 85 B)  scheduler tail: return-into-task path, context-depth dec, SRAM sentinel check (continuation of scheduler_loop; mis-split as a separate fn)
;----------------------------------------------------------------------------------------------
_scheduler_loop_dispatch_return::
	inc	a
	ld	(_ctx_nest_level),a
	ld	a,(_cur_task_id)
	call	_task_check_ctx
	ld	l,(ix+6h)
	ld	h,(ix+7h)
	ei
	push	de
	ld	bc,32eh
	push	bc
	push	hl
	ex	de,hl
	ret
	pop	de
	ld	ix,(_cur_tcb)
	di
	xor	a,a
	or	a,l
	call	nz,_task_flags_set40_notify
	ld	a,(_ctx_nest_level)
	dec	a
	ld	(_ctx_nest_level),a
	jp	nz,_ctx_restore_pop
	ei
	ld	a,(_ring_flags)
	and	a,20h
	jp	z,_scheduler_loop
	ld	hl,(_sram_magic_8040)
	ld	bc,0a55ah
	xor	a,a
	sbc	hl,bc
	ld	hl,0c2eh
	jp	nz,_panic_dispatch
	ld	hl,(_sram_magic_marker_d)
	ld	bc,0a55ah
	xor	a,a
	sbc	hl,bc
	ld	hl,0c2fh
	jp	z,_scheduler_loop

;----------------------------------------------------------------------------------------------
; panic_dispatch  (036ah, 8 B)  fatal-panic entry: latch panic_code (b9f9), stop PRT, spin ~0xB00, then panic_fatal(10)
;----------------------------------------------------------------------------------------------
_panic_dispatch::
	ld	(_terminal_cond_msg_id),hl
	ld	l,0ah
	jp	_rst_trap_common

;----------------------------------------------------------------------------------------------
; sys_event_word_or_hl  (0372h, 14 B)  sys_event_word (c036/c037) |= HL (system event-flag word; context_push also borrows it as SP scratch)
;----------------------------------------------------------------------------------------------
; c036/c037 = system event-flag word: this ORs HL in; the scheduler moves it to the event bytes c00b/c00c; context_push borrows the cell as SP scratch and zeroes it after
_sys_event_word_or_hl::
	ld	a,(0f945h)
	or	a,l
	ld	l,a
	ld	a,(0f946h)
	or	a,h
	ld	h,a
	ld	(0f945h),hl
	ret

;----------------------------------------------------------------------------------------------
; context_push  (0380h, 116 B)  save cur ctx (c00b/c00d/b9fd/c00f) on ctx stack (b9ff), switch task id, nesting limit 4 else panic 0x182c
;----------------------------------------------------------------------------------------------
_context_push::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	ld	c,(ix+8h)
	ld	b,(ix+9h)
	pop	ix
	call	_wdog_strobe
	push	ix
	ld	a,(_cur_task_id)
	push	af
	ld	ix,(_cur_tcb)
	push	ix
	ld	ix,(_event_grp23)
	push	ix
	ld	ix,(_event_grp0)
	push	ix
	call	_task_check_id
	ld	(_cur_task_id),a
	ld	(_cur_tcb),ix
	ld	(_event_grp23),de
	ld	de,(0f945h)
	ld	(_event_grp0),de
	ld	a,(_ctx_nest_level)
	sub	a,4h
	ld	hl,0c2ch
	jp	nc,_panic_dispatch
	di
	ld	hl,(_ctx_stack_ptr)
	ld	(0f945h),sp
	ld	de,(0f945h)
	ld	(hl),e
	inc	hl
	ld	(hl),d
	inc	hl
	ld	(_ctx_stack_ptr),hl
	ld	de,0h
	ld	(0f945h),de
	push	bc
	pop	de
	ld	a,(_ctx_nest_level)
	jp	_scheduler_loop_dispatch_return

;----------------------------------------------------------------------------------------------
; ctx_restore_pop  (03f4h, 36 B)  context pop: unwind ctx stack (b9ff) restoring c00b/c00d/b9fd/c00f (scheduler nested-return path)
;----------------------------------------------------------------------------------------------
_ctx_restore_pop::
	ld	hl,(_ctx_stack_ptr)
	dec	hl
	ld	d,(hl)
	dec	hl
	ld	e,(hl)
	ld	(_ctx_stack_ptr),hl
	ex	de,hl
	ld	sp,hl
	pop	hl
	ld	(_event_grp0),hl
	pop	hl
	ld	(_event_grp23),hl
	pop	hl
	ld	(_cur_tcb),hl
	pop	af
	ld	(_cur_task_id),a
	ld	a,(ix+0h)
	and	a,40h
	jp	_crit_exit

;----------------------------------------------------------------------------------------------
; task_deadline_check_all  (0418h, 24 B)  call task_deadline_check for each of the 4 deadline groups of a TCB
;----------------------------------------------------------------------------------------------
_task_deadline_check_all::
	push	hl
	push	ix
	pop	hl
	ld	de,0fh
	add	hl,de
	ld	c,1h
	call	_task_deadline_check
	call	_task_deadline_check
	call	_task_deadline_check
	call	_task_deadline_check
	pop	hl
	ret

;----------------------------------------------------------------------------------------------
; task_deadline_check  (0430h, 47 B)  deadline expiry: if os_tick >= TCB deadline, clear pending bit and set fired bit (TCB+4)
;   MTR1 47 B, 2.11 36 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_task_deadline_check::
	push	hl
	di
	ld	a,(ix+0h)
	tst	c
	jr	z,L0458
	ld	a,(hl)
	inc	hl
	ld	h,(hl)
	ld	l,a
	ld	de,(_os_tick)
	xor	a,a
	sbc	hl,de
	jr	z,L0449
	jp	p,L0458
L0449:
	ld	a,c
	cpl
	and	a,(ix+0h)
	ld	(ix+0h),a
	ld	a,(ix+4h)
	or	a,c
	ld	(ix+4h),a
L0458:
	ei
	pop	hl
	inc	hl
	inc	hl
	sla	c
	ret

;----------------------------------------------------------------------------------------------
; sched_rebuild_task_order  (045fh, 92 B)  init 0x36-entry order table @bb01, then sort
;   MTR1 92 B, 2.11 55 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_sched_rebuild_task_order::
	push	ix
	push	iy
	xor	a,a
	ld	(_sched_flags_f952),a
	ld	hl,_task_table+23
	ld	de,18h
L046d:
	ld	(hl),a
	add	hl,de
	inc	a
	cp	26h
	jr	c,L046d
	ld	b,0h
	ld	de,_task_table+23
L0479:
	ld	c,b
	inc	c
	ld	hl,18h
	add	hl,de
L047f:
	ld	a,(hl)
	call	_tcb_addr_from_id
	push	ix
	pop	iy
	ld	a,(de)
	call	_tcb_addr_from_id
	push	bc
	ld	a,(ix+1h)
	cp	(iy+1h)
	jr	nc,L0499
	ld	c,(hl)
	ld	a,(de)
	ld	(hl),a
	ld	a,c
	ld	(de),a
L0499:
	ld	bc,18h
	add	hl,bc
	pop	bc
	inc	c
	ld	a,c
	cp	26h
	jr	c,L047f
	inc	b
	ld	hl,18h
	add	hl,de
	ex	de,hl
	ld	a,b
	inc	a
	cp	26h
	jr	c,L0479
	pop	iy
	pop	ix
	ld	a,(_sched_flags_f952)
	and	a,a
	jr	nz,_sched_rebuild_task_order
	ret

;----------------------------------------------------------------------------------------------
; task_swap_byte1  (04bbh, 36 B)  validate id, swap TCB byte+1 with arg, return old; sets c043
;----------------------------------------------------------------------------------------------
_task_swap_byte1::
	push	ix
	ld	ix,0h
	add	ix,sp
	ld	e,(ix+6h)
	ld	d,(ix+7h)
	pop	ix
	push	ix
	call	_task_check_id
	ld	c,(ix+1h)
	ld	(ix+1h),e
	ld	a,1h
	ld	(_sched_flags_f952),a
	ld	a,c
	pop	ix
	ret

;----------------------------------------------------------------------------------------------
; task_id_valid  (04dfh, 19 B)  A = (id < 0x36) predicate (L=id): LD A,L; CP 0x36; LD A,1; RET C ...
;   MTR1 19 B, 2.11 8 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_task_id_valid::
	ld	a,l
	cp	26h
	ld	a,1h
	ret	c
	xor	a,a
	ret
	push	ix
	call	_task_check_id
	push	ix
	pop	hl
	pop	ix
	ret

;----------------------------------------------------------------------------------------------
; task_check_id  (04f2h, 1 B)  validate id <54 (else panic 0x182d); falls into tcb_addr_from_id
;----------------------------------------------------------------------------------------------
_task_check_id::
	ld	a,l

;----------------------------------------------------------------------------------------------
; tcb_addr_from_id  (04f3h, 25 B)  IX = 0xBAEA + id*0x18 (MLT); panic 0x182d if id >= 0x36
;----------------------------------------------------------------------------------------------
_tcb_addr_from_id::
	ld	ix,_task_table
	push	hl
	ld	h,18h
L04fa:
	ld	l,a
	mlt	hl
	ex	de,hl
	add	ix,de
	ex	de,hl
	pop	hl
	cp	26h
	ret	c
	nop
	ld	hl,0c2dh
	jp	_panic_dispatch

;----------------------------------------------------------------------------------------------
; task_check_ctx  (050ch, 9 B)  validate id vs 8-byte ROM descriptor table @29ac (IX=29ac+id*8); panic if bad
;----------------------------------------------------------------------------------------------
_task_check_ctx::
	ld	ix,35bah
	push	hl
	ld	h,8h
	jr	L04fa
	.end
