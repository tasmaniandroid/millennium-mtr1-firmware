; RESIDENT\ABSSYMS.ASM -- interim equates: addresses the objects use that no object of the tree defines yet
	.z180
; Generated with the tree.  An entry goes when the object that defines it lands (a duplicate public
; then fails the link).  RAM cells: common area 1 (logical 8000h = physical 40000h).
	.public	_ram_0023
_ram_0023	.equ	00022h	; resident code
	.public	_ram_0024_s
_ram_0024_s	.equ	00023h	; resident code
	.public	_k_long60_001b
_k_long60_001b	.equ	00146h	; resident code
	.end
