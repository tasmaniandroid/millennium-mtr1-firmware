/* RAMC03.C -- the RAM map 869Eh-8960h (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t call_digits_fed_count;
extern uint8_t call_state_next_code;
extern uint8_t call_pin_digits_remaining;
extern uint8_t call_hold_pending_flag;
extern uint8_t pin_buf[4];
extern uint8_t call_state_wake_req;
extern uint8_t call_state_m_9431_clear;
extern uint16_t ram_u16_8955;
extern uint8_t call_mode_sel_code;
extern uint8_t call_mode_sel_src;
extern uint8_t dial_class_flags_8952;
extern uint8_t call_mode_arg_8951;
extern uint8_t card_type_idx;
extern uint8_t dial_class_variant;
extern union carrier_code_nibbles_u carrier_code_nibbles;
extern uint8_t call_route_index_sel;
extern uint8_t dial_class_enable_flag;
extern uint8_t call_dial_rec_byte;
extern uint8_t call_dial_rec_pre_byte;
extern uint8_t call_dial_record_type_flag;
extern uint8_t dial_class_entry_copy[0x34];
extern uint8_t pad_890b[9];
extern uint8_t aux_dev_number_copy[0x17];
extern uint8_t line_flags_88f3;
extern uint8_t pad_88f2[1];
extern uint8_t dial_class_entry_buf[0x34];
extern uint8_t ram_u8_88bd;
extern uint8_t ram_u8_88bc;
extern uint8_t pad_88bb[1];
extern uint8_t ram_u8_88ba;
extern uint8_t ram_u8_88b9;
extern uint8_t pad_88b7[2];
extern uint8_t call_input_pending_cnt;
extern uint8_t periph_txq_empty_flag;
extern uint8_t pad_88b4[1];
extern uint8_t ram_u8_88b3;
extern uint8_t pad_8813[160];
extern uint8_t periph_txq_capacity;
extern uint8_t periph_txq_used_count;
extern uint8_t ram_u8_8810;
extern uint8_t ram_u8_880f;
extern uint8_t pad_87ef[32];
extern uint8_t periph_txq_count;
extern uint8_t call_input_ringbuf[3];
extern uint8_t periph_main_cmd_flags;
extern uint8_t pad_87e9[1];
extern uint8_t call_state_mode_flags;
extern uint16_t periph_main_value_u16;
extern union pm_9297_u pm_87e4;
extern uint8_t periph_main_phase;
extern uint8_t periph_sm_state;
extern uint8_t periph_sm_retry_cnt;
extern uint8_t periph_main_event_flags;
extern uint8_t periph_cmd_flag_87df;
extern uint8_t periph_cmd_timeout_count;
extern uint8_t periph_cmd_retry_count;
extern uint8_t periph_cmd_type;
extern uint8_t periph_cmd_read_byte;
extern uint8_t periph_rx_frame_cnt;
extern uint8_t ncc_call_reason_code;
extern uint8_t stream_guard;
extern uint8_t dla_handoff_pending_flag;
extern uint8_t dla_handoff_idle_flag;
extern uint8_t dla_handoff_retry_limit;
extern uint16_t ncc_call_req_pend;
extern union ncc_call_req_cur_u ncc_call_req_cur;
extern uint8_t craft_op_msg_index;
extern uint8_t line_retry_count;
extern struct slot_ent slot_tab[4];
extern uint8_t slot_any_armed_flag;
extern uint8_t slot_armed_mask;
extern uint8_t modem_signal_sample;
extern uint8_t line_call_state;
extern uint8_t dial_session_string_buf[0x15];
extern uint8_t line_call_retry_count;
extern uint16_t line_call_step_tick;
extern uint16_t line_event_tick_b;
extern uint16_t line_event_tick_a;
extern uint8_t line_event_suppress_flag;
extern uint8_t line_event_flag;
extern uint8_t sess_state;
extern uint8_t sess_result;
extern uint8_t dtmf_sess_active_flag;
extern uint8_t dtmf_event_line_state;
extern uint8_t dtmf_event_code;
extern uint8_t dtmf_event_flags;
extern uint8_t dtmf_event_line_poll_cnt;
extern uint8_t line_poll_bit7_tick_cnt;
extern uint8_t call_dial_restart_flag;
extern uint8_t line_poll_p41_2c_latch;
extern uint8_t line_hook_flag_a;
extern uint8_t line_hook_flag_b;
extern uint8_t line_seize_flags;
extern uint8_t aux_dev_capture_active_flag;
extern uint8_t aux_dev_capture_armed_flag;
extern uint16_t aux_dev_capture_tick_count;
extern uint8_t aux_dev_digit_count;
extern uint8_t pad_875e[29];
extern uint8_t aux_dev_dtmf_buf_d[1];
extern uint8_t * aux_dev_dtmf_wr_ptr_c;
extern uint8_t aux_dev_dtmf_buf_c[0x16];
extern union aux_dev_91a0_u aux_dev_8743;
extern uint8_t aux_dev_dtmf_buf_b[0x16];
extern uint8_t * aux_dev_dtmf_wr_ptr_b;
extern uint8_t aux_dev_capture_phase;
extern uint16_t aux_dev_number_len_c;
extern uint16_t aux_dev_number_len_b;
extern uint16_t aux_dev_capture_threshold_b;
extern uint8_t keypad_tone_active;
extern uint8_t keypad_tone_started;
extern uint8_t keypad_tone_buf[9];
extern uint8_t * keypad_tone_ptr;
extern uint8_t keypad_tone_key;
extern uint8_t keypad_tone_ticks;
extern uint8_t pad_86f7[30];
extern uint8_t speech_port40_latch_b;
extern uint8_t speech_port40_latch_lo;
extern union msg_table_out_ptr_u msg_table_out_ptr;
extern int32_t * msg_table_expand_ptr;
extern uint8_t ui_msg_state;
extern uint8_t ui_msg_flags;
extern uint8_t periph_ui_task14_busy;
extern uint8_t ui_msg_id;
extern uint8_t ui_slot_word_pend;
extern uint8_t ui_slot_table_sel;
extern uint8_t ui_slot_word_cur;
extern uint8_t ui_state2_step_counter;
extern int16_t msg_table_default_entry;
extern uint16_t msg_table_base_ptr;
extern uint8_t line_slot_arm_tick;
extern uint8_t sess_reply_task;
extern uint8_t line_relay_seq_state_86e2;
extern uint8_t line_relay_seq_state_86e1;
extern uint8_t line_relay_seq_state_86e0;
extern uint16_t line_timeout_tick_ref;
extern uint8_t pad_86dc[2];
extern uint8_t call_tone_state_b;
extern uint8_t pad_86da[1];
extern uint8_t call_tone_state;
extern uint8_t call_tone_step;
extern uint8_t call_tone_pending_flag;
extern uint8_t ui_input_count;
extern uint8_t ui_input_sub_a;
extern uint8_t ui_idle_prompt_tries;
extern uint8_t ui_key_result_code;
extern uint8_t ui_screen_id;
extern uint8_t ui_input_mode;
extern uint8_t cardslot_waitcard_timer;
extern uint8_t ui_call_fail_state;
extern uint16_t ui_task_flag_arg;
extern uint8_t ui_screen_prev;
extern uint8_t ui_cursor_offset;
extern uint8_t call_hook_return_flag_86ca;
extern struct mnode * ram_86c8;
extern uint8_t dial_digits_merge_tab_index;
extern uint8_t dial_digits_merge_flags;
extern uint8_t * dial_digits_merge_out_ptr;
extern uint8_t msgq_buf[0x1e];
extern uint8_t pad_869e[8];

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "CALL.H"
#include "RAMTYPES.H"
#include "SLOTTAB.H"

/* the map, in address order */
uint8_t pad_869e[8];                                 /* 869E: unused RAM 869E-86A5 */
uint8_t msgq_buf[0x1e];                              /* 86A6 */
uint8_t * dial_digits_merge_out_ptr;                 /* 86C4 */
uint8_t dial_digits_merge_flags;                     /* 86C6 */
uint8_t dial_digits_merge_tab_index;                 /* 86C7 */
struct mnode * ram_86c8;                             /* 86C8 */
uint8_t call_hook_return_flag_86ca;                  /* 86CA */
uint8_t ui_cursor_offset;                            /* 86CB */
uint8_t ui_screen_prev;                              /* 86CC */
uint16_t ui_task_flag_arg;                           /* 86CD */
uint8_t ui_call_fail_state;                          /* 86CF */
uint8_t cardslot_waitcard_timer;                     /* 86D0 */
uint8_t ui_input_mode;                               /* 86D1 */
uint8_t ui_screen_id;                                /* 86D2 */
uint8_t ui_key_result_code;                          /* 86D3 */
uint8_t ui_idle_prompt_tries;                        /* 86D4 */
uint8_t ui_input_sub_a;                              /* 86D5 */
uint8_t ui_input_count;                              /* 86D6 */
uint8_t call_tone_pending_flag;                      /* 86D7 */
uint8_t call_tone_step;                              /* 86D8 */
uint8_t call_tone_state;                             /* 86D9 */
uint8_t pad_86da[1];                                 /* 86DA: unused RAM 86DA-86DA */
uint8_t call_tone_state_b;                           /* 86DB */
uint8_t pad_86dc[2];                                 /* 86DC: unused RAM 86DC-86DD */
uint16_t line_timeout_tick_ref;                      /* 86DE */
uint8_t line_relay_seq_state_86e0;                   /* 86E0 */
uint8_t line_relay_seq_state_86e1;                   /* 86E1 */
uint8_t line_relay_seq_state_86e2;                   /* 86E2 */
uint8_t sess_reply_task;                             /* 86E3 */
uint8_t line_slot_arm_tick;                          /* 86E4 */
uint16_t msg_table_base_ptr;                         /* 86E5 */
int16_t msg_table_default_entry;                     /* 86E7  (MTR1 extent) */
uint8_t ui_state2_step_counter;                      /* 86E9 */
uint8_t ui_slot_word_cur;                            /* 86EA */
uint8_t ui_slot_table_sel;                           /* 86EB */
uint8_t ui_slot_word_pend;                           /* 86EC */
uint8_t ui_msg_id;                                   /* 86ED */
uint8_t periph_ui_task14_busy;                       /* 86EE */
uint8_t ui_msg_flags;                                /* 86EF */
uint8_t ui_msg_state;                                /* 86F0 */
int32_t * msg_table_expand_ptr;                      /* 86F1 */
union msg_table_out_ptr_u msg_table_out_ptr;         /* 86F3 */
uint8_t speech_port40_latch_lo;                      /* 86F5 */
uint8_t speech_port40_latch_b;                       /* 86F6 */
uint8_t pad_86f7[30];                                /* 86F7: unused RAM 86F7-8714 */
uint8_t keypad_tone_ticks;                           /* 8715 */
uint8_t keypad_tone_key;                             /* 8716 */
uint8_t * keypad_tone_ptr;                           /* 8717 */
uint8_t keypad_tone_buf[9];                          /* 8719 */
uint8_t keypad_tone_started;                         /* 8722 */
uint8_t keypad_tone_active;                          /* 8723 */
uint16_t aux_dev_capture_threshold_b;                /* 8724 */
uint16_t aux_dev_number_len_b;                       /* 8726 */
uint16_t aux_dev_number_len_c;                       /* 8728 */
uint8_t aux_dev_capture_phase;                       /* 872A */
uint8_t * aux_dev_dtmf_wr_ptr_b;                     /* 872B */
uint8_t aux_dev_dtmf_buf_b[0x16];                    /* 872D */
union aux_dev_91a0_u aux_dev_8743;                   /* 8743 */
uint8_t aux_dev_dtmf_buf_c[0x16];                    /* 8745 */
uint8_t * aux_dev_dtmf_wr_ptr_c;                     /* 875B */
uint8_t aux_dev_dtmf_buf_d[1];                       /* 875D */
uint8_t pad_875e[29];                                /* 875E: unused RAM 875E-877A */
uint8_t aux_dev_digit_count;                         /* 877B */
uint16_t aux_dev_capture_tick_count;                 /* 877C */
uint8_t aux_dev_capture_armed_flag;                  /* 877E */
uint8_t aux_dev_capture_active_flag;                 /* 877F */
uint8_t line_seize_flags;                            /* 8780 */
uint8_t line_hook_flag_b;                            /* 8781 */
uint8_t line_hook_flag_a;                            /* 8782 */
uint8_t line_poll_p41_2c_latch;                      /* 8783 */
uint8_t call_dial_restart_flag;                      /* 8784 */
uint8_t line_poll_bit7_tick_cnt;                     /* 8785 */
uint8_t dtmf_event_line_poll_cnt;                    /* 8786 */
uint8_t dtmf_event_flags;                            /* 8787 */
uint8_t dtmf_event_code;                             /* 8788 */
uint8_t dtmf_event_line_state;                       /* 8789 */
uint8_t dtmf_sess_active_flag;                       /* 878A */
uint8_t sess_result;                                 /* 878B */
uint8_t sess_state;                                  /* 878C */
uint8_t line_event_flag;                             /* 878D */
uint8_t line_event_suppress_flag;                    /* 878E */
uint16_t line_event_tick_a;                          /* 878F */
uint16_t line_event_tick_b;                          /* 8791 */
uint16_t line_call_step_tick;                        /* 8793 */
uint8_t line_call_retry_count;                       /* 8795 */
uint8_t dial_session_string_buf[0x15];               /* 8796 */
uint8_t line_call_state;                             /* 87AB */
uint8_t modem_signal_sample;                         /* 87AC */
uint8_t slot_armed_mask;                             /* 87AD */
uint8_t slot_any_armed_flag;                         /* 87AE */
struct slot_ent slot_tab[4];                         /* 87AF  (MTR1 extent) */
uint8_t line_retry_count;                            /* 87CF */
uint8_t craft_op_msg_index;                          /* 87D0 */
union ncc_call_req_cur_u ncc_call_req_cur;           /* 87D1 */
uint16_t ncc_call_req_pend;                          /* 87D3 */
uint8_t dla_handoff_retry_limit;                     /* 87D5 */
uint8_t dla_handoff_idle_flag;                       /* 87D6 */
uint8_t dla_handoff_pending_flag;                    /* 87D7 */
uint8_t stream_guard;                                /* 87D8 */
uint8_t ncc_call_reason_code;                        /* 87D9 */
uint8_t periph_rx_frame_cnt;                         /* 87DA */
uint8_t periph_cmd_read_byte;                        /* 87DB */
uint8_t periph_cmd_type;                             /* 87DC */
uint8_t periph_cmd_retry_count;                      /* 87DD */
uint8_t periph_cmd_timeout_count;                    /* 87DE */
uint8_t periph_cmd_flag_87df;                        /* 87DF */
uint8_t periph_main_event_flags;                     /* 87E0 */
uint8_t periph_sm_retry_cnt;                         /* 87E1 */
uint8_t periph_sm_state;                             /* 87E2 */
uint8_t periph_main_phase;                           /* 87E3 */
union pm_9297_u pm_87e4;                             /* 87E4 */
uint16_t periph_main_value_u16;                      /* 87E6 */
uint8_t call_state_mode_flags;                       /* 87E8 */
uint8_t pad_87e9[1];                                 /* 87E9: unused RAM 87E9-87E9 */
uint8_t periph_main_cmd_flags;                       /* 87EA */
uint8_t call_input_ringbuf[3];                       /* 87EB */
uint8_t periph_txq_count;                            /* 87EE */
uint8_t pad_87ef[32];                                /* 87EF: unused RAM 87EF-880E */
uint8_t ram_u8_880f;                                 /* 880F */
uint8_t ram_u8_8810;                                 /* 8810 */
uint8_t periph_txq_used_count;                       /* 8811 */
uint8_t periph_txq_capacity;                         /* 8812 */
uint8_t pad_8813[160];                               /* 8813: unused RAM 8813-88B2 */
uint8_t ram_u8_88b3;                                 /* 88B3 */
uint8_t pad_88b4[1];                                 /* 88B4: unused RAM 88B4-88B4 */
uint8_t periph_txq_empty_flag;                       /* 88B5 */
uint8_t call_input_pending_cnt;                      /* 88B6 */
uint8_t pad_88b7[2];                                 /* 88B7: unused RAM 88B7-88B8 */
uint8_t ram_u8_88b9;                                 /* 88B9 */
uint8_t ram_u8_88ba;                                 /* 88BA */
uint8_t pad_88bb[1];                                 /* 88BB: unused RAM 88BB-88BB */
uint8_t ram_u8_88bc;                                 /* 88BC */
uint8_t ram_u8_88bd;                                 /* 88BD */
uint8_t dial_class_entry_buf[0x34];                  /* 88BE */
uint8_t pad_88f2[1];                                 /* 88F2: unused RAM 88F2-88F2 */
uint8_t line_flags_88f3;                             /* 88F3 */
uint8_t aux_dev_number_copy[0x17];                   /* 88F4 */
uint8_t pad_890b[9];                                 /* 890B: unused RAM 890B-8913 */
uint8_t dial_class_entry_copy[0x34];                 /* 8914 */
uint8_t call_dial_record_type_flag;                  /* 8948 */
uint8_t call_dial_rec_pre_byte;                      /* 8949 */
uint8_t call_dial_rec_byte;                          /* 894A */
uint8_t dial_class_enable_flag;                      /* 894B */
uint8_t call_route_index_sel;                        /* 894C */
union carrier_code_nibbles_u carrier_code_nibbles;   /* 894D */
uint8_t dial_class_variant;                          /* 894F */
uint8_t card_type_idx;                               /* 8950 */
uint8_t call_mode_arg_8951;                          /* 8951 */
uint8_t dial_class_flags_8952;                       /* 8952 */
uint8_t call_mode_sel_src;                           /* 8953 */
uint8_t call_mode_sel_code;                          /* 8954 */
uint16_t ram_u16_8955;                               /* 8955 */
uint8_t call_state_m_9431_clear;                     /* 8957 */
uint8_t call_state_wake_req;                         /* 8958 */
uint8_t pin_buf[4];                                  /* 8959 */
uint8_t call_hold_pending_flag;                      /* 895D */
uint8_t call_pin_digits_remaining;                   /* 895E */
uint8_t call_state_next_code;                        /* 895F */
uint8_t call_digits_fed_count;                       /* 8960 */
