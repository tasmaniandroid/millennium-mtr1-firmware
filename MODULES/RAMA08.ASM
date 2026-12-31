; RAMA08.ASM -- RAM A953h-AC88h: tariff_cmd_tbl (uint8_t[1][0x336], 822 B) and the 4 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct tariff_cmd_tbl_layout {   /* uint8_t[1][0x336] */
;       uint8_t pad_0[22];            /* +000  (not addressed by name) */
;       uint8_t tariff_day_tbl[198];  /* +016  A969h, 198 B */
;       uint8_t tariff_cfg_flags;     /* +0DC  AA2Fh, 1 B */
;       uint8_t tariff_cfg_stride;    /* +0DD  AA30h, 1 B */
;       uint8_t tariff_holiday_tbl[100][2]; /* +0DE  AA31h, 200 B */
;       uint8_t pad_1a6[400];         /* +1A6  (not addressed by name) */
;   };   /* 822 bytes */
	.z180
	.bseg
	.public	_tariff_cmd_tbl
	.public	_tariff_day_tbl
	.public	_tariff_cfg_flags
	.public	_tariff_cfg_stride
	.public	_tariff_holiday_tbl
_tariff_cmd_tbl::			; A953  uint8_t[1][0x336], 822 B
	.ds	22
_tariff_day_tbl::			; A969  uint8_t[198] (+16h)
	.ds	198
_tariff_cfg_flags::			; AA2F  uint8_t (+DCh)
	.ds	1
_tariff_cfg_stride::			; AA30  uint8_t (+DDh)
	.ds	1
_tariff_holiday_tbl::			; AA31  uint8_t[100][2] (+DEh)
	.ds	600
	.end
