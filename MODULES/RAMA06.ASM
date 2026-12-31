; RAMA06.ASM -- RAM 8C01h-8CA2h: config_image (struct config_rec, 156 B) and the 53 cells inside it, as labels at their offsets.
;   The modules address these cells as globals of their own (and the whole as one record), so the container cannot be a
;   C definition: C has no symbol for a member of a definition, and SASM has no public equate relative to an external.
;   It is laid down here with every cell inside it; the cells keep their typed extern declarations in the headers.
;   Generated from the RAM map table of the project record (kept outside this tree).
;
;   layout (the container as a record; a member marked "overlaps" begins inside the one before it):
;   struct config_image_layout {   /* struct config_rec */
;       uint8_t pad_0[16];            /* +000  (not addressed by name) */
;       uint8_t cfg_ncc_speed;        /* +010  8C11h, 1 B */
;       uint8_t cfg_msg_record[5];    /* +011  8C12h, 5 B */
;       uint8_t pad_16[2];            /* +016  (not addressed by name) */
;       uint16_t call_mode_word_8c19; /* +018  8C19h, 2 B */
;       uint8_t cfg_dial_prefix[8];   /* +01A  8C1Bh, 8 B */
;       uint8_t cfg_dial_flags;       /* +022  8C23h, 1 B */
;       uint8_t pad_23[3];            /* +023  (not addressed by name) */
;       uint16_t cfg_wb_pending;      /* +026  8C27h, 2 B */
;       uint8_t rate_elt_index_ovr;   /* +028  8C29h, 1 B */
;       uint8_t rate_elt_index_last;  /* +029  8C2Ah, 1 B */
;       uint32_t cdr_close_epoch_ref; /* +02A  8C2Bh, 4 B */
;       uint8_t call_timing_block[1]; /* +02E  8C2Fh, 1 B */
;       uint8_t pad_2f[2];            /* +02F  (not addressed by name) */
;       uint16_t call_charge_limit_8c32; /* +031  8C32h, 2 B */
;       uint8_t pad_33[9];            /* +033  (not addressed by name) */
;       struct tar_ctx tariff_ctx;    /* +03C  8C3Dh, 12 B */
;       uint16_t call_tariff_unit_rate; /* +03F  8C40h, 2 B  overlaps */
;       uint16_t rate_midcall_word_8c49; /* +048  8C49h, 2 B */
;       uint8_t tariff_mode;          /* +04A  8C4Bh, 1 B */
;       uint16_t rate_midcall_word_8c4c; /* +04B  8C4Ch, 2 B */
;       uint16_t call_tariff_rate_amount; /* +04D  8C4Eh, 2 B */
;       uint16_t rate_midcall_word_8c50; /* +04F  8C50h, 2 B */
;       uint8_t call_tariff_prime_flag; /* +051  8C52h, 1 B */
;       uint16_t call_msg_offset_unaligned; /* +052  8C53h, 2 B */
;       uint16_t msg_w_8c55;          /* +054  8C55h, 2 B */
;       uint16_t rate_midcall_word_8c57; /* +056  8C57h, 2 B */
;       uint8_t tariff_load_state;    /* +058  8C59h, 1 B */
;       rate_elt_t * rate_elt_cur_ptr; /* +059  8C5Ah, 2 B */
;       uint8_t stats_block_tail_7b[7]; /* +05B  8C5Ch, 7 B */
;       union stats_blk_ptr_view stats_blk_ptr; /* +062  8C63h, 2 B */
;       uint16_t stats_backup_commit_seq; /* +064  8C65h, 2 B */
;       uint8_t stats_block_dirty_flags; /* +066  8C67h, 1 B */
;       union craft_status_bytes_u craft_status_bytes; /* +067  8C68h, 8 B */
;       uint8_t craft_status_flags_8c6c; /* +06B  8C6Ch, 1 B  overlaps */
;       uint8_t timer_hw_input_sense_level; /* +06F  8C70h, 1 B */
;       uint8_t hw_input3_sense_level; /* +070  8C71h, 1 B */
;       uint8_t call_charge_commit_state; /* +071  8C72h, 1 B */
;       uint8_t stats_commit_state;   /* +072  8C73h, 1 B */
;       uint8_t ncc_retry_index;      /* +073  8C74h, 1 B */
;       uint16_t cdr_seq_counter;     /* +074  8C75h, 2 B */
;       union term_fault_word_a_u term_fault_word_a; /* +076  8C77h, 2 B */
;       union term_fault_word_b_u term_fault_word_b; /* +078  8C79h, 2 B */
;       union ui_cardslot_flags_u ui_cardslot_flags; /* +07A  8C7Bh, 2 B */
;       uint8_t terminal_status_shadow; /* +07C  8C7Dh, 1 B */
;       uint8_t svc_terminal_status;  /* +07D  8C7Eh, 1 B */
;       union ncc_dla_state_flags_u ncc_dla_state_flags; /* +07E  8C7Fh, 2 B */
;       uint8_t call_flags_8c80;      /* +07F  8C80h, 1 B  overlaps */
;       uint8_t call_phase;           /* +080  8C81h, 1 B */
;       uint8_t ui_mode_phase_request; /* +081  8C82h, 1 B */
;       uint8_t call_mode_flags_8c83; /* +082  8C83h, 1 B */
;       uint8_t ncc_provision_flags;  /* +083  8C84h, 1 B */
;       union ram_9872_u prov_checksum_shadow; /* +084  8C85h, 4 B */
;       uint8_t call_input_flag_8c89; /* +088  8C89h, 1 B */
;       uint8_t call_input_mode;      /* +089  8C8Ah, 1 B */
;       uint8_t call_card_digits_snapshot[0xb]; /* +08A  8C8Bh, 11 B */
;       uint8_t cdr_record_snapshot[2]; /* +095  8C96h, 2 B */
;       uint8_t call_dial_digits_snapshot[0xb]; /* +097  8C98h, 11 B */
;   };   /* 162 bytes; config_image itself is 156 B, the cells inside it reach 8CA3h */
	.z180
	.bseg
	.public	_config_image
	.public	_cfg_ncc_speed
	.public	_cfg_msg_record
	.public	_call_mode_word_8c19
	.public	_cfg_dial_prefix
	.public	_cfg_dial_flags
	.public	_cfg_wb_pending
	.public	_rate_elt_index_ovr
	.public	_rate_elt_index_last
	.public	_cdr_close_epoch_ref
	.public	_call_timing_block
	.public	_call_charge_limit_8c32
	.public	_tariff_ctx
	.public	_call_tariff_unit_rate
	.public	_rate_midcall_word_8c49
	.public	_tariff_mode
	.public	_rate_midcall_word_8c4c
	.public	_call_tariff_rate_amount
	.public	_rate_midcall_word_8c50
	.public	_call_tariff_prime_flag
	.public	_call_msg_offset_unaligned
	.public	_msg_w_8c55
	.public	_rate_midcall_word_8c57
	.public	_tariff_load_state
	.public	_rate_elt_cur_ptr
	.public	_stats_block_tail_7b
	.public	_stats_blk_ptr
	.public	_stats_backup_commit_seq
	.public	_stats_block_dirty_flags
	.public	_craft_status_bytes
	.public	_craft_status_flags_8c6c
	.public	_timer_hw_input_sense_level
	.public	_hw_input3_sense_level
	.public	_call_charge_commit_state
	.public	_stats_commit_state
	.public	_ncc_retry_index
	.public	_cdr_seq_counter
	.public	_term_fault_word_a
	.public	_term_fault_word_b
	.public	_ui_cardslot_flags
	.public	_terminal_status_shadow
	.public	_svc_terminal_status
	.public	_ncc_dla_state_flags
	.public	_call_flags_8c80
	.public	_call_phase
	.public	_ui_mode_phase_request
	.public	_call_mode_flags_8c83
	.public	_ncc_provision_flags
	.public	_prov_checksum_shadow
	.public	_call_input_flag_8c89
	.public	_call_input_mode
	.public	_call_card_digits_snapshot
	.public	_cdr_record_snapshot
	.public	_call_dial_digits_snapshot
_config_image::			; 8C01  struct config_rec, 156 B
	.ds	16
_cfg_ncc_speed::			; 8C11  uint8_t (+10h)
	.ds	1
_cfg_msg_record::			; 8C12  uint8_t[5] (+11h)
	.ds	7
_call_mode_word_8c19::			; 8C19  uint16_t (+18h)
	.ds	2
_cfg_dial_prefix::			; 8C1B  uint8_t[8] (+1Ah)
	.ds	8
_cfg_dial_flags::			; 8C23  uint8_t (+22h)
	.ds	4
_cfg_wb_pending::			; 8C27  uint16_t (+26h)
	.ds	2
_rate_elt_index_ovr::			; 8C29  uint8_t (+28h)
	.ds	1
_rate_elt_index_last::			; 8C2A  uint8_t (+29h)
	.ds	1
_cdr_close_epoch_ref::			; 8C2B  uint32_t (+2Ah)
	.ds	4
_call_timing_block::			; 8C2F  uint8_t[1] (+2Eh)
	.ds	3
_call_charge_limit_8c32::			; 8C32  uint16_t (+31h)
	.ds	11
_tariff_ctx::			; 8C3D  struct tar_ctx (+3Ch)
	.ds	3
_call_tariff_unit_rate::			; 8C40  uint16_t (+3Fh)
	.ds	9
_rate_midcall_word_8c49::			; 8C49  uint16_t (+48h)
	.ds	2
_tariff_mode::			; 8C4B  uint8_t (+4Ah)
	.ds	1
_rate_midcall_word_8c4c::			; 8C4C  uint16_t (+4Bh)
	.ds	2
_call_tariff_rate_amount::			; 8C4E  uint16_t (+4Dh)
	.ds	2
_rate_midcall_word_8c50::			; 8C50  uint16_t (+4Fh)
	.ds	2
_call_tariff_prime_flag::			; 8C52  uint8_t (+51h)
	.ds	1
_call_msg_offset_unaligned::			; 8C53  uint16_t (+52h)
	.ds	2
_msg_w_8c55::			; 8C55  uint16_t (+54h)
	.ds	2
_rate_midcall_word_8c57::			; 8C57  uint16_t (+56h)
	.ds	2
_tariff_load_state::			; 8C59  uint8_t (+58h)
	.ds	1
_rate_elt_cur_ptr::			; 8C5A  rate_elt_t * (+59h)
	.ds	2
_stats_block_tail_7b::			; 8C5C  uint8_t[7] (+5Bh)
	.ds	7
_stats_blk_ptr::			; 8C63  union stats_blk_ptr_view (+62h)
	.ds	2
_stats_backup_commit_seq::			; 8C65  uint16_t (+64h)
	.ds	2
_stats_block_dirty_flags::			; 8C67  uint8_t (+66h)
	.ds	1
_craft_status_bytes::			; 8C68  union craft_status_bytes_u (+67h)
	.ds	4
_craft_status_flags_8c6c::			; 8C6C  uint8_t (+6Bh)
	.ds	4
_timer_hw_input_sense_level::			; 8C70  uint8_t (+6Fh)
	.ds	1
_hw_input3_sense_level::			; 8C71  uint8_t (+70h)
	.ds	1
_call_charge_commit_state::			; 8C72  uint8_t (+71h)
	.ds	1
_stats_commit_state::			; 8C73  uint8_t (+72h)
	.ds	1
_ncc_retry_index::			; 8C74  uint8_t (+73h)
	.ds	1
_cdr_seq_counter::			; 8C75  uint16_t (+74h)
	.ds	2
_term_fault_word_a::			; 8C77  union term_fault_word_a_u (+76h)
	.ds	2
_term_fault_word_b::			; 8C79  union term_fault_word_b_u (+78h)
	.ds	2
_ui_cardslot_flags::			; 8C7B  union ui_cardslot_flags_u (+7Ah)
	.ds	2
_terminal_status_shadow::			; 8C7D  uint8_t (+7Ch)
	.ds	1
_svc_terminal_status::			; 8C7E  uint8_t (+7Dh)
	.ds	1
_ncc_dla_state_flags::			; 8C7F  union ncc_dla_state_flags_u (+7Eh)
	.ds	1
_call_flags_8c80::			; 8C80  uint8_t (+7Fh)
	.ds	1
_call_phase::			; 8C81  uint8_t (+80h)
	.ds	1
_ui_mode_phase_request::			; 8C82  uint8_t (+81h)
	.ds	1
_call_mode_flags_8c83::			; 8C83  uint8_t (+82h)
	.ds	1
_ncc_provision_flags::			; 8C84  uint8_t (+83h)
	.ds	1
_prov_checksum_shadow::			; 8C85  union ram_9872_u (+84h)
	.ds	4
_call_input_flag_8c89::			; 8C89  uint8_t (+88h)
	.ds	1
_call_input_mode::			; 8C8A  uint8_t (+89h)
	.ds	1
_call_card_digits_snapshot::			; 8C8B  uint8_t[0xb] (+8Ah)
	.ds	11
_cdr_record_snapshot::			; 8C96  uint8_t[2] (+95h)
	.ds	2
_call_dial_digits_snapshot::			; 8C98  uint8_t[0xb] (+97h)
	.ds	11
	.end
