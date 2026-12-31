; KTIME.ASM -- MTR1 PBAXS05 V1.0 resident kernel, 09D5h-0A36h (98 B), hand assembly
;   counterpart of the 2.11 KTIME.ASM (freeze tree-L16-211r2): names, symbolic operands and header comments
;   flow forward from it where the code aligns; every byte is the PBAXS05 one.  Placement: CODE, logical == physical,
;   linked in this order after RESIDENT\VORDER (no bytes); the resident objects end at 0C33h, SC180.LIB starts at 0C34h.
	.z180
	.extern	_crit_nest
	.extern	_os_tick
	.extern	_os_tick32
	.extern	_ring_flags
	.extern	_rst_trap_common
	.cseg

;----------------------------------------------------------------------------------------------
; tick_get  (09d5h, 4 B)  return the 16-bit tick/time word at os_tick (c03d) (~13)
;----------------------------------------------------------------------------------------------
_tick_get::
	ld	hl,(_os_tick)
	ret

;----------------------------------------------------------------------------------------------
; tick_elapsed  (09d9h, 8 B)  HL = os_tick - DE: elapsed ticks since DE (~10)
;----------------------------------------------------------------------------------------------
_tick_elapsed::
	ex	de,hl
	ld	hl,(_os_tick)
	xor	a,a
	sbc	hl,de
	ret

;----------------------------------------------------------------------------------------------
; desc_stamp_now  (09e1h, 23 B)  copy 4 bytes of the 32-bit tick (c03f..c042) into *out under DI (memcpy 1219)
;   MTR1 23 B, 2.11 20 B: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_desc_stamp_now::
	di
	ex	de,hl
	ld	hl,4h
	push	hl
	ld	hl,_os_tick32
	push	hl
	ex	de,hl
	push	hl
	call	0f5ah
	pop	de
	pop	de
	pop	de
	jr	_crit_exit_keep_ix
	ld	hl,0h

;----------------------------------------------------------------------------------------------
; wdog_strobe  (09f8h, 18 B)  watchdog strobe: pulse port63 bit7 under DI (~12)
;   MTR1 18 B, 2.11 18 B, not every instruction aligns: the line above is the 2.11 description
;----------------------------------------------------------------------------------------------
_wdog_strobe::
	di
	in0	a,(41h)
	or	a,80h
	out0	(41h),a
	nop
	nop
	and	a,7fh
	out0	(41h),a
	jr	_crit_exit_keep_ix

;----------------------------------------------------------------------------------------------
; irq_disable  (0a0ah, 2 B)  disable maskable interrupts (DI; ret) (~21)
;----------------------------------------------------------------------------------------------
_irq_disable::
__di::
	di
	ret

;----------------------------------------------------------------------------------------------
; crit_exit  (0a0ch, 2 B)  re-enable interrupts if crit_nest==0 (leave critical section)
;----------------------------------------------------------------------------------------------
_crit_exit::
	pop	ix

;----------------------------------------------------------------------------------------------
; crit_exit_keep_ix  (0a0eh, 10 B)  crit_exit entry past the pop-ix (EI if crit_nest==0) (~25)
;----------------------------------------------------------------------------------------------
_crit_exit_keep_ix::
___ei_keep::
	push	af
	ld	a,(_crit_nest)
	and	a,a
	jr	nz,L0a16
	ei
L0a16:
	pop	af
	ret

;----------------------------------------------------------------------------------------------
; sched_lock  (0a18h, 12 B)  DI + set scheduler-lock bit (c033 bit0) (~29)
;----------------------------------------------------------------------------------------------
_sched_lock::
	di
	push	af
	ld	a,(_ring_flags)
	or	a,1h
	ld	(_ring_flags),a
	pop	af
	ret

;----------------------------------------------------------------------------------------------
; sched_unlock  (0a24h, 19 B)  clear scheduler-lock; reschedule if pending (~28)
;----------------------------------------------------------------------------------------------
_sched_unlock::
	ld	a,(_ring_flags)
	and	a,0feh
	ld	(_ring_flags),a
	ld	a,(0f955h)
	and	a,a
	jr	z,_crit_exit_keep_ix
	ld	l,2h
	jp	_rst_trap_common
	.end
