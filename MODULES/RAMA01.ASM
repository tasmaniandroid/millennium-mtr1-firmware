; RAMA01.ASM -- RAM 812Eh-813Ch: card_val_tmp (struct card_val_cell[5], 15 B) and the 1 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct card_val_tmp_layout {   /* struct card_val_cell[5] */
;       uint8_t pad_0[12];            /* +000  (not addressed by name) */
;       uint16_t card_val_x;          /* +00C  813Ah, 2 B */
;       uint8_t pad_e[1];             /* +00E  (not addressed by name) */
;   };   /* 15 bytes */
	.z180
	.bseg
	.public	_card_val_tmp
	.public	_card_val_x
_card_val_tmp::			; 812E  struct card_val_cell[5], 15 B
	.ds	12
_card_val_x::			; 813A  uint16_t (+Ch)
	.ds	3
	.end
