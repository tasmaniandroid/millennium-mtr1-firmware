/* RAMC12.C -- the RAM map EE61h-F9FFh (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t pad_f968[152];
extern uint8_t track2_pack_lo_nibble;
extern uint8_t track2_pack_hi_nibble[1];
extern uint8_t periph_retry_loop_count;
extern uint8_t pad_f963[2];
extern uint8_t call_display_toggle_flag;
extern uint8_t call_charge_update_pending_flag;
extern uint8_t vfd_bringup_stage;
extern uint8_t pad_f95f[1];
extern uint8_t ncc_rec_tab_a_cursor;
extern uint8_t pad_f95d[1];
extern uint8_t craft_error_count_clear;
extern uint8_t pad_f95a[2];
extern union nvram_time_window_ref_u nvram_time_window_ref;
extern uint8_t pad_f955[1];
extern uint8_t wdog_miss_count;
extern uint8_t wdog_kick_flag;
extern uint8_t sched_flags_f952;
extern uint32_t os_tick32;
extern uint16_t os_tick;
extern uint8_t isr_flag_f94b;
extern uint8_t pad_f948[3];
extern uint8_t ctx_nest_level;
extern uint8_t pad_f944[3];
extern union ring_flags_u ring_flags;
extern uint8_t crit_nest;
extern uint8_t terminal_cond;
extern uint8_t cur_task_id;
extern union evgrp23_u event_grp23;
extern union evgrp0_u event_grp0;
extern uint8_t pad_f939[2];
extern union timer_now_u timer_now;
extern uint8_t ui_language;
extern uint8_t craft_session_active;
extern uint8_t dla_handoff_status;
extern uint8_t dla_handoff_flags;
extern uint8_t dial_pack_flag_f930;
extern uint8_t provision_param_f92f;
extern uint8_t tone_param_f92e;
extern uint8_t periph_xfer_outbound_flag;
extern uint8_t periph_hw_busy_flag;
extern uint8_t periph_link_mode;
extern uint8_t periph_handshake_retry_count;
extern uint8_t periph_sub_state;
extern uint16_t tone_gap_elapsed_ticks;
extern uint16_t tone_pulse_elapsed_ticks;
extern uint16_t tone_gap_start_tick_f923;
extern uint16_t tone_start_tick_f921;
extern uint32_t tone_gap_count_b_u32;
extern uint32_t tone_gap_count_a_u32;
extern uint8_t tone_gap_count_small;
extern uint8_t tone_prev_count_f917;
extern uint8_t tone_step_reserved_flag_f916;
extern uint8_t tone_gap_active_flag;
extern uint8_t tone_gap_ok_flag;
extern uint8_t tone_pulse_seen_flag;
extern uint8_t call_tone_gap_count_a;
extern uint8_t call_tone_gap_count_b;
extern uint8_t call_tone_gap_count_c;
extern uint16_t call_tone_gap_tick;
extern uint8_t call_key_buf[0x1f];
extern uint8_t * call_key_buf_wr_ptr;
extern int16_t call_event_phase;
extern uint16_t call_event_hold_flag;
extern uint16_t aux_dev_capture_threshold_a;
extern uint8_t dtmf_poll_a_pending;
extern uint8_t aux_dev_vote_samples;
extern uint8_t aux_dev_vote_bit2_clear;
extern uint8_t rate_msg_busy_flag;
extern uint8_t ui_task_aux_state;
extern uint16_t sram_integrity_magic;
extern union dl_schedule_timer_arg_u dl_schedule_timer_arg;
extern union rtc_date_time_bytes_u rtc_date_time_bytes;
extern uint8_t rtc_epoch_convert_status;
extern struct tcb task_table[38];
extern uint8_t pad_f45c[233];
extern uint16_t ctx_stack_ptr;
extern struct tcb * cur_tcb;
extern uint8_t event_error_count;
extern uint8_t craft_install_check_code;
extern uint16_t terminal_cond_msg_id;
extern uint8_t ctrl40_out_shadow;
extern uint8_t eeprom_ctrl_shadow;
extern uint8_t ctrl42_out_shadow;
extern uint8_t port40_out_shadow;
extern union dla_handoff_pending_b_u dla_handoff_pending_b;
extern union ncc_terminal_id_u ncc_terminal_id;
extern union ncc_l2_flags_u ncc_l2_flags;
extern uint8_t ncc_l2_ctrl;
extern uint8_t ncc_tx_seq;
extern uint8_t line_event_notify_enable;
extern union asci1_b03_tx_count_u asci1_b03_tx_count;
extern union msg_record_buf_ptr_u msg_record_buf_ptr;
extern struct ncc_data_frame ncc_data_frame_buf;
extern struct ncc_ctl_frame ncc_ctl_frame_buf;
extern uint8_t * ncc_tx_frame;
extern uint8_t asci1_b03_tx_abort;
extern uint8_t asci1_b03_tx_cur;
extern uint8_t asci1_b03_tx_param;
extern union asci1_b03_tx_len_u asci1_b03_tx_len;
extern uint8_t ncc_slots_ef16[3][0x107];
extern uint8_t ncc_nack_count;
extern uint8_t ncc_rx_retry_count;
extern uint8_t ncc_rx_state;
extern uint8_t ncc_rx_ack_flags;
extern uint8_t ncc_slot_index;
extern uint8_t rx_ctrl_class;
extern uint8_t ram_ef0f;
extern uint8_t ram_ef0e;
extern uint8_t * ncc_slot_ptr;
extern uint8_t * ncc_rx_data_ptr;
extern uint16_t ncc_rx_remaining;
extern uint8_t ncc_rx_error_code;
extern uint8_t ncc_rx_next_seq;
extern uint8_t ncc_rx_seq_cur;
extern int16_t ncc_rx_bytes_left;
extern int16_t ncc_rx_record_len;
extern uint8_t * ncc_rx_frame_ptr;
extern uint8_t * ncc_rx_frame_accepted_ptr;
extern uint8_t * ncc_rx_record_desc_ptr;
extern uint8_t ncc_conn_seen;
extern uint8_t ncc_conn_cfg_copy;
extern uint16_t ncc_tx_kick_arg;
extern uint16_t ncc_connect_tmo;
extern uint16_t ncc_l2_timeouts;
extern uint8_t line_call_step_counter;
extern uint16_t ncc_link_event_flags;
extern uint8_t ncc_link_event_code;
extern uint8_t ncc_tx_record_loop_counter;
extern uint8_t dla_handoff_pending_a;
extern uint8_t ncc_next_tx_type;
extern uint8_t ncc_tx_build_flags;
extern uint16_t ncc_provision_rec_len;
extern uint16_t ncc_session_timeout_ticks;
extern uint8_t ncc_tx_suppress_flag;
extern uint8_t ncc_call_req_active_flag;
extern uint8_t ncc_call_event_counter;
extern uint8_t ncc_ring_record_index;
extern uint8_t ncc_cdr_pending_bits;
extern uint8_t pad_eedc[6];
extern uint8_t ncc_msg_record_flag_buf[5];
extern uint16_t ncc_queue_slot_match_word2;
extern uint8_t pad_eed4[1];
extern uint8_t ncc_queue_slot_match_byte;
extern uint8_t pad_eed2[1];
extern uint16_t ncc_queue_slot_match_word;
extern uint8_t pad_eecf[1];
extern uint8_t ncc_record_b9c8_base;
extern struct rent * audit_rec_cursor;
extern uint32_t provision_table_value_eec8;
extern uint8_t timer_event_flags;
extern uint8_t ncc_req0c_timestamp[6];
extern uint8_t call_record_snapshot_buf[0x11];
extern uint8_t pad_eea3[13];
extern uint16_t call_charge_seq_counter;
extern uint8_t cdr_card_slot_aux_byte;
extern uint8_t cdr_call_mode_code;
extern union cdr_pin_digits_rec_u cdr_pin_digits_rec;
extern uint8_t pad_ee9b[2];
extern union cdr_card_digits2_rec_u cdr_card_digits2_rec;
extern union cdr_card_bin_rec_u cdr_card_bin_rec;
extern uint8_t cdr_card_const_rec[2];
extern uint8_t cdr_card_digits_rec[0xa];
extern uint8_t cdr_call_record_byte;
extern union dial_digits_u dial_digits;
extern uint8_t cdr_accum_state_flags;
extern uint8_t ram_u8_ee7c;
extern uint8_t pad_ee6e[14];
extern uint8_t auth_stage[8];
extern uint8_t call_setup_sel_index;
extern uint8_t ncc_call_req_pending_flag;
extern uint8_t pad_ee61[3];

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "CALLBUFS.H"
#include "CDRRECT.H"
#include "NCCFRAME.H"
#include "RAMBLKS.H"
#include "RAMTYPES.H"
#include "TCB.H"

/* the map, in address order */
uint8_t pad_ee61[3];                                 /* EE61: unused RAM EE61-EE63 */
uint8_t ncc_call_req_pending_flag;                   /* EE64 */
uint8_t call_setup_sel_index;                        /* EE65 */
uint8_t auth_stage[8];                               /* EE66 */
uint8_t pad_ee6e[14];                                /* EE6E: unused RAM EE6E-EE7B */
uint8_t ram_u8_ee7c;                                 /* EE7C */
uint8_t cdr_accum_state_flags;                       /* EE7D */
union dial_digits_u dial_digits;                     /* EE7E */
uint8_t cdr_call_record_byte;                        /* EE88 */
uint8_t cdr_card_digits_rec[0xa];                    /* EE89 */
uint8_t cdr_card_const_rec[2];                       /* EE93 */
union cdr_card_bin_rec_u cdr_card_bin_rec;           /* EE95 */
union cdr_card_digits2_rec_u cdr_card_digits2_rec;   /* EE99 */
uint8_t pad_ee9b[2];                                 /* EE9B: unused RAM EE9B-EE9C */
union cdr_pin_digits_rec_u cdr_pin_digits_rec;       /* EE9D */
uint8_t cdr_call_mode_code;                          /* EE9F */
uint8_t cdr_card_slot_aux_byte;                      /* EEA0 */
uint16_t call_charge_seq_counter;                    /* EEA1 */
uint8_t pad_eea3[13];                                /* EEA3: unused RAM EEA3-EEAF */
uint8_t call_record_snapshot_buf[0x11];              /* EEB0  (MTR1 extent) */
uint8_t ncc_req0c_timestamp[6];                      /* EEC1 */
uint8_t timer_event_flags;                           /* EEC7 */
uint32_t provision_table_value_eec8;                 /* EEC8 */
struct rent * audit_rec_cursor;                      /* EECC */
uint8_t ncc_record_b9c8_base;                        /* EECE */
uint8_t pad_eecf[1];                                 /* EECF: unused RAM EECF-EECF */
uint16_t ncc_queue_slot_match_word;                  /* EED0 */
uint8_t pad_eed2[1];                                 /* EED2: unused RAM EED2-EED2 */
uint8_t ncc_queue_slot_match_byte;                   /* EED3 */
uint8_t pad_eed4[1];                                 /* EED4: unused RAM EED4-EED4 */
uint16_t ncc_queue_slot_match_word2;                 /* EED5 */
uint8_t ncc_msg_record_flag_buf[5];                  /* EED7 */
uint8_t pad_eedc[6];                                 /* EEDC: unused RAM EEDC-EEE1 */
uint8_t ncc_cdr_pending_bits;                        /* EEE2 */
uint8_t ncc_ring_record_index;                       /* EEE3 */
uint8_t ncc_call_event_counter;                      /* EEE4 */
uint8_t ncc_call_req_active_flag;                    /* EEE5 */
uint8_t ncc_tx_suppress_flag;                        /* EEE6 */
uint16_t ncc_session_timeout_ticks;                  /* EEE7 */
uint16_t ncc_provision_rec_len;                      /* EEE9 */
uint8_t ncc_tx_build_flags;                          /* EEEB */
uint8_t ncc_next_tx_type;                            /* EEEC */
uint8_t dla_handoff_pending_a;                       /* EEED */
uint8_t ncc_tx_record_loop_counter;                  /* EEEE */
uint8_t ncc_link_event_code;                         /* EEEF */
uint16_t ncc_link_event_flags;                       /* EEF0 */
uint8_t line_call_step_counter;                      /* EEF2 */
uint16_t ncc_l2_timeouts;                            /* EEF3 */
uint16_t ncc_connect_tmo;                            /* EEF5 */
uint16_t ncc_tx_kick_arg;                            /* EEF7 */
uint8_t ncc_conn_cfg_copy;                           /* EEF9 */
uint8_t ncc_conn_seen;                               /* EEFA */
uint8_t * ncc_rx_record_desc_ptr;                    /* EEFB */
uint8_t * ncc_rx_frame_accepted_ptr;                 /* EEFD */
uint8_t * ncc_rx_frame_ptr;                          /* EEFF */
int16_t ncc_rx_record_len;                           /* EF01 */
int16_t ncc_rx_bytes_left;                           /* EF03 */
uint8_t ncc_rx_seq_cur;                              /* EF05 */
uint8_t ncc_rx_next_seq;                             /* EF06 */
uint8_t ncc_rx_error_code;                           /* EF07 */
uint16_t ncc_rx_remaining;                           /* EF08 */
uint8_t * ncc_rx_data_ptr;                           /* EF0A */
uint8_t * ncc_slot_ptr;                              /* EF0C */
uint8_t ram_ef0e;                                    /* EF0E */
uint8_t ram_ef0f;                                    /* EF0F */
uint8_t rx_ctrl_class;                               /* EF10 */
uint8_t ncc_slot_index;                              /* EF11 */
uint8_t ncc_rx_ack_flags;                            /* EF12 */
uint8_t ncc_rx_state;                                /* EF13 */
uint8_t ncc_rx_retry_count;                          /* EF14 */
uint8_t ncc_nack_count;                              /* EF15 */
uint8_t ncc_slots_ef16[3][0x107];                    /* EF16 */
union asci1_b03_tx_len_u asci1_b03_tx_len;           /* F22B */
uint8_t asci1_b03_tx_param;                          /* F22D */
uint8_t asci1_b03_tx_cur;                            /* F22E */
uint8_t asci1_b03_tx_abort;                          /* F22F */
uint8_t * ncc_tx_frame;                              /* F230 */
struct ncc_ctl_frame ncc_ctl_frame_buf;              /* F232 */
struct ncc_data_frame ncc_data_frame_buf;            /* F339 */
union msg_record_buf_ptr_u msg_record_buf_ptr;       /* F440 */
union asci1_b03_tx_count_u asci1_b03_tx_count;       /* F442 */
uint8_t line_event_notify_enable;                    /* F444 */
uint8_t ncc_tx_seq;                                  /* F445 */
uint8_t ncc_l2_ctrl;                                 /* F446 */
union ncc_l2_flags_u ncc_l2_flags;                   /* F447 */
union ncc_terminal_id_u ncc_terminal_id;             /* F449 */
union dla_handoff_pending_b_u dla_handoff_pending_b; /* F44E */
uint8_t port40_out_shadow;                           /* F450 */
uint8_t ctrl42_out_shadow;                           /* F451 */
uint8_t eeprom_ctrl_shadow;                          /* F452 */
uint8_t ctrl40_out_shadow;                           /* F453 */
uint16_t terminal_cond_msg_id;                       /* F454 */
uint8_t craft_install_check_code;                    /* F456 */
uint8_t event_error_count;                           /* F457 */
Tcb * cur_tcb;                                       /* F458 */
uint16_t ctx_stack_ptr;                              /* F45A */
uint8_t pad_f45c[233];                               /* F45C: unused RAM F45C-F544 */
Tcb task_table[38];                                  /* F545  (MTR1 extent) */
uint8_t rtc_epoch_convert_status;                    /* F8D5 */
union rtc_date_time_bytes_u rtc_date_time_bytes;     /* F8D6 */
union dl_schedule_timer_arg_u dl_schedule_timer_arg; /* F8DC */
uint16_t sram_integrity_magic;                       /* F8E0 */
uint8_t ui_task_aux_state;                           /* F8E2 */
uint8_t rate_msg_busy_flag;                          /* F8E3 */
uint8_t aux_dev_vote_bit2_clear;                     /* F8E4 */
uint8_t aux_dev_vote_samples;                        /* F8E5 */
uint8_t dtmf_poll_a_pending;                         /* F8E6 */
uint16_t aux_dev_capture_threshold_a;                /* F8E7 */
uint16_t call_event_hold_flag;                       /* F8E9 */
int16_t call_event_phase;                            /* F8EB */
uint8_t * call_key_buf_wr_ptr;                       /* F8ED */
uint8_t call_key_buf[0x1f];                          /* F8EF */
uint16_t call_tone_gap_tick;                         /* F90E */
uint8_t call_tone_gap_count_c;                       /* F910 */
uint8_t call_tone_gap_count_b;                       /* F911 */
uint8_t call_tone_gap_count_a;                       /* F912 */
uint8_t tone_pulse_seen_flag;                        /* F913 */
uint8_t tone_gap_ok_flag;                            /* F914 */
uint8_t tone_gap_active_flag;                        /* F915 */
uint8_t tone_step_reserved_flag_f916;                /* F916 */
uint8_t tone_prev_count_f917;                        /* F917 */
uint8_t tone_gap_count_small;                        /* F918 */
uint32_t tone_gap_count_a_u32;                       /* F919 */
uint32_t tone_gap_count_b_u32;                       /* F91D */
uint16_t tone_start_tick_f921;                       /* F921 */
uint16_t tone_gap_start_tick_f923;                   /* F923 */
uint16_t tone_pulse_elapsed_ticks;                   /* F925 */
uint16_t tone_gap_elapsed_ticks;                     /* F927 */
uint8_t periph_sub_state;                            /* F929 */
uint8_t periph_handshake_retry_count;                /* F92A */
uint8_t periph_link_mode;                            /* F92B */
uint8_t periph_hw_busy_flag;                         /* F92C */
uint8_t periph_xfer_outbound_flag;                   /* F92D */
uint8_t tone_param_f92e;                             /* F92E */
uint8_t provision_param_f92f;                        /* F92F */
uint8_t dial_pack_flag_f930;                         /* F930 */
uint8_t dla_handoff_flags;                           /* F931 */
uint8_t dla_handoff_status;                          /* F932 */
uint8_t craft_session_active;                        /* F933 */
uint8_t ui_language;                                 /* F934 */
union timer_now_u timer_now;                         /* F935 */
uint8_t pad_f939[2];                                 /* F939: unused RAM F939-F93A */
evgrp0_t event_grp0;                                 /* F93B */
evgrp23_t event_grp23;                               /* F93D */
uint8_t cur_task_id;                                 /* F93F */
uint8_t terminal_cond;                               /* F940 */
uint8_t crit_nest;                                   /* F941 */
union ring_flags_u ring_flags;                       /* F942 */
uint8_t pad_f944[3];                                 /* F944: unused RAM F944-F946 */
uint8_t ctx_nest_level;                              /* F947 */
uint8_t pad_f948[3];                                 /* F948: unused RAM F948-F94A */
uint8_t isr_flag_f94b;                               /* F94B */
uint16_t os_tick;                                    /* F94C */
uint32_t os_tick32;                                  /* F94E */
uint8_t sched_flags_f952;                            /* F952 */
uint8_t wdog_kick_flag;                              /* F953 */
uint8_t wdog_miss_count;                             /* F954 */
uint8_t pad_f955[1];                                 /* F955: unused RAM F955-F955 */
union nvram_time_window_ref_u nvram_time_window_ref; /* F956 */
uint8_t pad_f95a[2];                                 /* F95A: unused RAM F95A-F95B */
uint8_t craft_error_count_clear;                     /* F95C */
uint8_t pad_f95d[1];                                 /* F95D: unused RAM F95D-F95D */
uint8_t ncc_rec_tab_a_cursor;                        /* F95E */
uint8_t pad_f95f[1];                                 /* F95F: unused RAM F95F-F95F */
uint8_t vfd_bringup_stage;                           /* F960 */
uint8_t call_charge_update_pending_flag;             /* F961 */
uint8_t call_display_toggle_flag;                    /* F962 */
uint8_t pad_f963[2];                                 /* F963: unused RAM F963-F964 */
uint8_t periph_retry_loop_count;                     /* F965 */
uint8_t track2_pack_hi_nibble[1];                    /* F966 */
uint8_t track2_pack_lo_nibble;                       /* F967 */
uint8_t pad_f968[152];                               /* F968: unused RAM F968-F9FF */
