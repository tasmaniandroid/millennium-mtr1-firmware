; RAMA12.ASM -- RAM EDF5h-EE0Dh: tariff_blk1 (union tariff_blk1_view, 19 B) and the 1 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct tariff_blk1_layout {   /* union tariff_blk1_view */
;       uint8_t pad_0[1];             /* +000  (not addressed by name) */
;       struct rat_ent tariff_period_tbl[24]; /* +001  EDF6h, 24 B */
;   };   /* 25 bytes; tariff_blk1 itself is 19 B, the cells inside it reach EE0Eh */
	.z180
	.bseg
	.public	_tariff_blk1
	.public	_tariff_period_tbl
_tariff_blk1::			; EDF5  union tariff_blk1_view, 19 B
	.ds	1
_tariff_period_tbl::			; EDF6  struct rat_ent[24] (+1h)
	.ds	24
	.end
