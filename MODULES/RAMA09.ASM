; RAMA09.ASM -- RAM C3FEh-C6D0h: route_entry_pool (union route_entry_pool_u, 723 B) and the 24 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct route_entry_pool_layout {   /* union route_entry_pool_u */
;       uint8_t pad_0[234];           /* +000  (not addressed by name) */
;       uint8_t call_dial_match_flags; /* +0EA  C4E8h, 1 B */
;       uint8_t dial_send_key_code;   /* +0EB  C4E9h, 1 B */
;       uint8_t call_state_fill_byte; /* +0EC  C4EAh, 1 B */
;       uint16_t dialstr_task_timeout; /* +0ED  C4EBh, 2 B */
;       uint16_t dial_length_limit_c4ed; /* +0EF  C4EDh, 2 B */
;       uint8_t call_mode_value_tbl[6]; /* +0F1  C4EFh, 6 B */
;       uint8_t call_commit_flag;     /* +0F7  C4F5h, 1 B */
;       uint8_t call_cfg_flag_c4f6;   /* +0F8  C4F6h, 1 B */
;       uint8_t call_mode_flag_c4f7;  /* +0F9  C4F7h, 1 B */
;       uint8_t pad_fa[13];           /* +0FA  (not addressed by name) */
;       uint16_t cfg_dial_wait_ticks; /* +107  C505h, 2 B */
;       uint8_t pad_109[1];           /* +109  (not addressed by name) */
;       uint8_t route_entry_area[312]; /* +10A  C508h, 312 B */
;       struct amount_fmt amount_fmt_cfg; /* +242  C640h, 8 B */
;       uint8_t pad_24a[44];          /* +24A  (not addressed by name) */
;       uint8_t ring_flags_c674;      /* +276  C674h, 1 B */
;       uint8_t pad_277[13];          /* +277  (not addressed by name) */
;       uint8_t ncc_speed_flag;       /* +284  C682h, 1 B */
;       uint16_t cfg_task_evt_flags_1; /* +285  C683h, 2 B */
;       uint16_t cfg_task_evt_flags_2; /* +287  C685h, 2 B */
;       uint16_t cfg_line_dial_evt_flags_a; /* +289  C687h, 2 B */
;       uint16_t cfg_line_dial_evt_flags_b; /* +28B  C689h, 2 B */
;       uint16_t cfg_dtmf_evt_flags;  /* +28D  C68Bh, 2 B */
;       uint8_t pad_28f[2];           /* +28F  (not addressed by name) */
;       uint16_t cfg_line_dial_evt_flags_c; /* +291  C68Fh, 2 B */
;       uint8_t pad_293[2];           /* +293  (not addressed by name) */
;       uint8_t slot_cfg_c693[5][3];  /* +295  C693h, 15 B */
;       uint8_t line_call_status_flags_c6a2; /* +2A4  C6A2h, 1 B */
;       uint8_t line_call_status_flags_2; /* +2A5  C6A3h, 1 B */
;       uint8_t cfg_call_retry_limit; /* +2A6  C6A4h, 1 B */
;       uint8_t pad_2a7[44];          /* +2A7  (not addressed by name) */
;   };   /* 723 bytes */
	.z180
	.bseg
	.public	_route_entry_pool
	.public	_call_dial_match_flags
	.public	_dial_send_key_code
	.public	_call_state_fill_byte
	.public	_dialstr_task_timeout
	.public	_dial_length_limit_c4ed
	.public	_call_mode_value_tbl
	.public	_call_commit_flag
	.public	_call_cfg_flag_c4f6
	.public	_call_mode_flag_c4f7
	.public	_cfg_dial_wait_ticks
	.public	_route_entry_area
	.public	_amount_fmt_cfg
	.public	_ring_flags_c674
	.public	_ncc_speed_flag
	.public	_cfg_task_evt_flags_1
	.public	_cfg_task_evt_flags_2
	.public	_cfg_line_dial_evt_flags_a
	.public	_cfg_line_dial_evt_flags_b
	.public	_cfg_dtmf_evt_flags
	.public	_cfg_line_dial_evt_flags_c
	.public	_slot_cfg_c693
	.public	_line_call_status_flags_c6a2
	.public	_line_call_status_flags_2
	.public	_cfg_call_retry_limit
_route_entry_pool::			; C3FE  union route_entry_pool_u, 723 B
	.ds	234
_call_dial_match_flags::			; C4E8  uint8_t (+EAh)
	.ds	1
_dial_send_key_code::			; C4E9  uint8_t (+EBh)
	.ds	1
_call_state_fill_byte::			; C4EA  uint8_t (+ECh)
	.ds	1
_dialstr_task_timeout::			; C4EB  uint16_t (+EDh)
	.ds	2
_dial_length_limit_c4ed::			; C4ED  uint16_t (+EFh)
	.ds	2
_call_mode_value_tbl::			; C4EF  uint8_t[6] (+F1h)
	.ds	6
_call_commit_flag::			; C4F5  uint8_t (+F7h)
	.ds	1
_call_cfg_flag_c4f6::			; C4F6  uint8_t (+F8h)
	.ds	1
_call_mode_flag_c4f7::			; C4F7  uint8_t (+F9h)
	.ds	14
_cfg_dial_wait_ticks::			; C505  uint16_t (+107h)
	.ds	3
_route_entry_area::			; C508  uint8_t[312] (+10Ah)
	.ds	312
_amount_fmt_cfg::			; C640  struct amount_fmt (+242h)
	.ds	52
_ring_flags_c674::			; C674  uint8_t (+276h)
	.ds	14
_ncc_speed_flag::			; C682  uint8_t (+284h)
	.ds	1
_cfg_task_evt_flags_1::			; C683  uint16_t (+285h)
	.ds	2
_cfg_task_evt_flags_2::			; C685  uint16_t (+287h)
	.ds	2
_cfg_line_dial_evt_flags_a::			; C687  uint16_t (+289h)
	.ds	2
_cfg_line_dial_evt_flags_b::			; C689  uint16_t (+28Bh)
	.ds	2
_cfg_dtmf_evt_flags::			; C68B  uint16_t (+28Dh)
	.ds	4
_cfg_line_dial_evt_flags_c::			; C68F  uint16_t (+291h)
	.ds	4
_slot_cfg_c693::			; C693  uint8_t[5][3] (+295h)
	.ds	15
_line_call_status_flags_c6a2::			; C6A2  uint8_t (+2A4h)
	.ds	1
_line_call_status_flags_2::			; C6A3  uint8_t (+2A5h)
	.ds	1
_cfg_call_retry_limit::			; C6A4  uint8_t (+2A6h)
	.ds	45
	.end
