; RAMA07.ASM -- RAM A6AEh-A6B0h: rate_triple_0 (union rate_triple_0_u, 3 B) and the 1 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct rate_triple_0_layout {   /* union rate_triple_0_u */
;       uint8_t pad_0[2];             /* +000  (not addressed by name) */
;       uint8_t rate_triple_0_cfg_a6b0; /* +002  A6B0h, 1 B */
;   };   /* 3 bytes */
	.z180
	.bseg
	.public	_rate_triple_0
	.public	_rate_triple_0_cfg_a6b0
_rate_triple_0::			; A6AE  union rate_triple_0_u, 3 B
	.ds	2
_rate_triple_0_cfg_a6b0::			; A6B0  uint8_t (+2h)
	.ds	1
	.end
