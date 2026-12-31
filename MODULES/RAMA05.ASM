; RAMA05.ASM -- RAM 8BFBh-8C00h: cfg_ee_base (uint8_t[6], 6 B) and the 3 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct cfg_ee_base_layout {   /* uint8_t[6] */
;       uint8_t pad_0[2];             /* +000  (not addressed by name) */
;       uint8_t install_mode_cur;     /* +002  8BFDh, 1 B */
;       uint8_t install_flags_cur;    /* +003  8BFEh, 1 B */
;       uint8_t pad_4[1];             /* +004  (not addressed by name) */
;       uint8_t cfg_tel_block;        /* +005  8C00h, 1 B */
;   };   /* 6 bytes */
	.z180
	.bseg
	.public	_cfg_ee_base
	.public	_install_mode_cur
	.public	_install_flags_cur
	.public	_cfg_tel_block
_cfg_ee_base::			; 8BFB  uint8_t[6], 6 B
	.ds	2
_install_mode_cur::			; 8BFD  uint8_t (+2h)
	.ds	1
_install_flags_cur::			; 8BFE  uint8_t (+3h)
	.ds	2
_cfg_tel_block::			; 8C00  uint8_t (+5h)
	.ds	1
	.end
