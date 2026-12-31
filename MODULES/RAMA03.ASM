; RAMA03.ASM -- RAM 869Ah-869Dh: ui_slot_b (struct tpl, 4 B) and the 1 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct ui_slot_b_layout {   /* struct tpl */
;       union slot_b_p24_b_view slot_b_p24_b; /* +000  869Ah, 1 B */
;       uint8_t pad_1[3];             /* +001  (not addressed by name) */
;   };   /* 4 bytes */
	.z180
	.bseg
	.public	_ui_slot_b
	.public	_slot_b_p24_b
_ui_slot_b::			; 869A  struct tpl, 4 B
_slot_b_p24_b::			; 869A  union slot_b_p24_b_view (+0h)
	.ds	4
	.end
