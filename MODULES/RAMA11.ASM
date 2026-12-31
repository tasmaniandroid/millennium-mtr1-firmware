; RAMA11.ASM -- RAM E679h-EC45h: card_type_tbl (union card_type_tbl_view, 1152 B) and the 10 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct card_type_tbl_layout {   /* union card_type_tbl_view */
;       uint8_t pad_0[664];           /* +000  (not addressed by name) */
;       union craft_tel_number_rec_u craft_tel_number_rec; /* +298  E911h, 5 B */
;       uint8_t craft_ncc_num1_head[6]; /* +29D  E916h, 6 B */
;       uint8_t craft_ncc_num2_head[6]; /* +2A3  E91Ch, 6 B */
;       union stats_record_block_u stats_record_block; /* +2A9  E922h, 72 B */
;       union rec_b2d2_hdr_u index_image_hdr; /* +2F1  E96Ah, 2 B */
;       union rec_b2d2_hdr_u rec_b2d2_hdr; /* +2F3  E96Ch, 2 B */
;       union call_stats_record_ptr_u call_stats_record_ptr; /* +2F5  E96Eh, 2 B */
;       union rec_b2d6_hdr_u call_rec_ptr_e970; /* +2F7  E970h, 2 B */
;       union rec_b2d8_hdr_u call_rec_ptr_e972; /* +2F9  E972h, 2 B */
;       struct index_image_s index_image; /* +2FB  E974h, 722 B */
;   };   /* 1485 bytes; card_type_tbl itself is 1152 B, the cells inside it reach EC46h */
	.z180
	.bseg
	.public	_card_type_tbl
	.public	_craft_tel_number_rec
	.public	_craft_ncc_num1_head
	.public	_craft_ncc_num2_head
	.public	_stats_record_block
	.public	_index_image_hdr
	.public	_rec_b2d2_hdr
	.public	_call_stats_record_ptr
	.public	_call_rec_ptr_e970
	.public	_call_rec_ptr_e972
	.public	_index_image
_card_type_tbl::			; E679  union card_type_tbl_view, 1152 B
	.ds	664
_craft_tel_number_rec::			; E911  union craft_tel_number_rec_u (+298h)
	.ds	5
_craft_ncc_num1_head::			; E916  uint8_t[6] (+29Dh)
	.ds	6
_craft_ncc_num2_head::			; E91C  uint8_t[6] (+2A3h)
	.ds	6
_stats_record_block::			; E922  union stats_record_block_u (+2A9h)
	.ds	72
_index_image_hdr::			; E96A  union rec_b2d2_hdr_u (+2F1h)
	.ds	2
_rec_b2d2_hdr::			; E96C  union rec_b2d2_hdr_u (+2F3h)
	.ds	2
_call_stats_record_ptr::			; E96E  union call_stats_record_ptr_u (+2F5h)
	.ds	2
_call_rec_ptr_e970::			; E970  union rec_b2d6_hdr_u (+2F7h)
	.ds	2
_call_rec_ptr_e972::			; E972  union rec_b2d8_hdr_u (+2F9h)
	.ds	2
_index_image::			; E974  struct index_image_s (+2FBh)
	.ds	722
	.end
