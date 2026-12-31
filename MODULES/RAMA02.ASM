; RAMA02.ASM -- RAM 868Eh-8691h: ui_slot_a (struct tpl, 4 B) and the 1 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct ui_slot_a_layout {   /* struct tpl */
;       union ui_slot_ctl_state_a_view ui_slot_ctl_state_a; /* +000  868Eh, 1 B */
;       uint8_t pad_1[3];             /* +001  (not addressed by name) */
;   };   /* 4 bytes */
	.z180
	.bseg
	.public	_ui_slot_a
	.public	_ui_slot_ctl_state_a
_ui_slot_a::			; 868E  struct tpl, 4 B
_ui_slot_ctl_state_a::			; 868E  union ui_slot_ctl_state_a_view (+0h)
	.ds	4
	.end
