; RAMA13.ASM -- RAM EE35h-EE60h: io_shadow_tab (uint8_t[4][11], 44 B) and the 9 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct io_shadow_tab_layout {   /* uint8_t[4][11] */
;       struct boot_state_tab_copy_b_s boot_state_tab_copy_b; /* +000  EE35h, 11 B */
;       union ncc_input_status_rec_u ncc_input_status_rec; /* +00B  EE40h, 11 B */
;       uint8_t ev_bits_a[2];         /* +011  EE46h, 2 B  overlaps */
;       uint8_t input_status_ee48;    /* +013  EE48h, 1 B  overlaps */
;       struct boot_state_tab_copy_c_s boot_state_tab_copy_c; /* +016  EE4Bh, 11 B */
;       uint8_t boot_ev_reported_flags_ee54; /* +01F  EE54h, 1 B  overlaps */
;       struct boot_state_tab_master_s boot_state_tab_master; /* +021  EE56h, 11 B */
;       uint8_t ev_bits_b[3];         /* +027  EE5Ch, 3 B  overlaps */
;       uint8_t boot_ev_latched_flags_ee5f; /* +02A  EE5Fh, 1 B  overlaps */
;   };   /* 44 bytes */
	.z180
	.bseg
	.public	_io_shadow_tab
	.public	_boot_state_tab_copy_b
	.public	_ncc_input_status_rec
	.public	_ev_bits_a
	.public	_input_status_ee48
	.public	_boot_state_tab_copy_c
	.public	_boot_ev_reported_flags_ee54
	.public	_boot_state_tab_master
	.public	_ev_bits_b
	.public	_boot_ev_latched_flags_ee5f
_io_shadow_tab::			; EE35  uint8_t[4][11], 44 B
_boot_state_tab_copy_b::			; EE35  struct boot_state_tab_copy_b_s (+0h)
	.ds	11
_ncc_input_status_rec::			; EE40  union ncc_input_status_rec_u (+Bh)
	.ds	6
_ev_bits_a::			; EE46  uint8_t[2] (+11h)
	.ds	2
_input_status_ee48::			; EE48  uint8_t (+13h)
	.ds	3
_boot_state_tab_copy_c::			; EE4B  struct boot_state_tab_copy_c_s (+16h)
	.ds	9
_boot_ev_reported_flags_ee54::			; EE54  uint8_t (+1Fh)
	.ds	2
_boot_state_tab_master::			; EE56  struct boot_state_tab_master_s (+21h)
	.ds	6
_ev_bits_b::			; EE5C  uint8_t[3] (+27h)
	.ds	3
_boot_ev_latched_flags_ee5f::			; EE5F  uint8_t (+2Ah)
	.ds	2
	.end
