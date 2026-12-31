; RAMA00.ASM -- RAM 8000h-803Bh: provision_table_checksum (struct provision_table, 60 B) and the 2 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct provision_table_checksum_layout {   /* struct provision_table */
;       uint8_t pad_0[8];             /* +000  (not addressed by name) */
;       uint8_t sys_status_flags_8008; /* +008  8008h, 1 B */
;       uint8_t pad_9[5];             /* +009  (not addressed by name) */
;       uint32_t call_amount_long;    /* +00E  800Eh, 4 B */
;       uint8_t pad_12[42];           /* +012  (not addressed by name) */
;   };   /* 60 bytes */
	.z180
	.defseg	RAM8
	.seg	RAM8
	.public	_provision_table_checksum
	.public	_sys_status_flags_8008
	.public	_call_amount_long
_provision_table_checksum::			; 8000  struct provision_table, 60 B
	.ds	8
_sys_status_flags_8008::			; 8008  uint8_t (+8h)
	.ds	6
_call_amount_long::			; 800E  uint32_t (+Eh)
	.ds	46
	.end
