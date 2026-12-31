; RAMA04.ASM -- RAM 8961h-896Eh: call_class_a (struct match_result, 8 B) and the 4 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct call_class_a_layout {   /* struct match_result */
;       uint8_t pad_0[2];             /* +000  (not addressed by name) */
;       uint8_t call_class_a_type;    /* +002  8963h, 1 B */
;       uint8_t pad_3[3];             /* +003  (not addressed by name) */
;       struct call_route_hdr_s call_route_hdr; /* +006  8967h, 8 B */
;       uint8_t dial_match_flags;     /* +00C  896Dh, 1 B  overlaps */
;       uint8_t dial_match_pos;       /* +00D  896Eh, 1 B  overlaps */
;   };   /* 14 bytes; call_class_a itself is 8 B, the cells inside it reach 896Fh */
	.z180
	.bseg
	.public	_call_class_a
	.public	_call_class_a_type
	.public	_call_route_hdr
	.public	_dial_match_flags
	.public	_dial_match_pos
_call_class_a::			; 8961  struct match_result, 8 B
	.ds	2
_call_class_a_type::			; 8963  uint8_t (+2h)
	.ds	4
_call_route_hdr::			; 8967  struct call_route_hdr_s (+6h)
	.ds	6
_dial_match_flags::			; 896D  uint8_t (+Ch)
	.ds	1
_dial_match_pos::			; 896E  uint8_t (+Dh)
	.ds	1
	.end
