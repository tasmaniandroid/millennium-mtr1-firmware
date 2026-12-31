/* GLOBALS.H -- the RAM cells of PBAXS05 shared between modules.
   One declaration per cell, at the type of its definition (MODULES\RAM8000.C, RAMCnn.C; a cell inside a container is a label
   of MODULES\RAMAnn.ASM), with the MTR1 address as the comment; the record types live in RAMTYPES.H and the subsystem type
   headers included below.  A module that reads a cell at another type carries a private view next to its own code.  The cell
   section is generated from the RAM map table of the project record (kept outside this tree); the lines outside
   the markers are kept by hand. */
#ifndef GLOBALS_H
#define GLOBALS_H

#include "TYPES.H"
#include "RAMTYPES.H"

struct rent;         /* line record (LINCTL.C), referenced through pointers only */
struct stats_blk;    /* statistics block (STABLOCK.C), referenced through pointers only */

/* timer table (same values as kernel/timers.c) */
#ifndef TIMER_TABLE_BASE
#define TIMER_TABLE_BASE   0xba09        /* first of 15 timer entries (15 bytes each) */
#define TIMER_TABLE_END    0xbaea        /* one past the last entry (== task_table)   */
#define TF_ENABLED         0x20          /* ring_flags.b.lo: timer table live         */
#define TE_IN_USE          0x80          /* timer entry state byte: slot in use       */
#define TE_CLASS_MASK      0x07          /* timer entry state byte: class selector    */
#endif

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* resident ROM constants the modules address by name (RESIDENT\CRT0.ASM / the library block; RESIDENT\ABSSYMS.ASM) */
extern const int32_t k_long60_001b;    /* 0146h */
extern const uint32_t ram_0023;        /* 0022h */
extern const int32_t ram_0024_s;       /* 0023h */
extern const uint8_t tone_seq_table[];  /* 0B8Dh, RESIDENT\TONESEQ.ASM */

/* ---- RAM cells: generated from the RAM map table of the project record (every cell of the RAM map, address order,
   the MTR1 address, the description); regenerate, do not edit.  A cell indented under
   another lies inside it (the container is laid down in MODULES\RAMAnn.ASM with its cells as labels).  The type is the
   definition's; a module that reads a cell at another type carries a private view (see NOTES.TXT, RAM). ---- */
#include "CALL.H"
#include "CALLBUFS.H"
#include "CARDSEC.H"
#include "CDRRECT.H"
#include "CFGTYPE.H"
#include "COINUART.H"
#include "CRAFT.H"
#include "DIALTYPE.H"
#include "NCCFRAME.H"
#include "NCCPROV.H"
#include "NCCRECS.H"
#include "RAMBLKS.H"
#include "RAMVIEWS.H"
#include "SLOTTAB.H"
#include "TCB.H"

/* ===== 8000h-8FFFh ===== */
extern struct provision_table provision_table_checksum;         /* 8000: 0x3c block (b0 = sum8) */
    extern uint8_t sys_status_flags_8008;                       /* 8008  in provision_table_checksum +8h: status flags: bit 1 / bit 2 / bit 4 tested by CALPHNRM and PERLINK (carried the 2.11 name terminal_status) */
    extern uint32_t call_amount_long;                           /* 800E  in provision_table_checksum +Eh */
extern uint8_t hw_init_flag_803d;                               /* 803D */
extern uint16_t sram_magic_marker_a;                            /* 803E */
extern uint16_t sram_magic_8040;                                /* 8040 */
extern uint16_t sram_magic_marker_c;                            /* 80BE */
extern uint16_t rst_frame_ptr;                                  /* 80C0 */
extern uint16_t rst_save_bc;                                    /* 80C2 */
extern uint16_t rst_save_de;                                    /* 80C4 */
extern uint16_t rst_save_hl;                                    /* 80C6 */
extern uint16_t sram_magic_marker_d;                            /* 80C8 */
extern uint16_t sram_integrity_magic_810a;                      /* 810A */
extern uint8_t call_acct_poll_count;                            /* 810C:  */
extern uint16_t call_aux_stage;                                 /* 810D: set to 3 on coin path */
extern uint16_t ui_dial_flags;                                  /* 810F */
extern uint8_t call_dial_stage_flags;                           /* 8111: bit0/bit1 = "stage done" bookkeeping | bit2 set when a key was pending */
extern uint8_t card_type_hit_flags;                             /* 8112 */
extern uint16_t cfg_charge_flags_8113;                          /* 8113 */
extern int16_t cfg_charge_cell_8115;                            /* 8115 */
extern int16_t cfg_charge_bias_8117;                            /* 8117 */
extern uint8_t call_last_key_8119;                              /* 8119 */
extern uint8_t card_mult;                                       /* 8120: unit multiplier {1,5,10,25} (mult_lut[(v&3)]) */
extern uint8_t lrec_flag_8125;                                  /* 8125 */
extern uint8_t lrec_count_8126;                                 /* 8126 */
extern uint8_t lrec_count_8127;                                 /* 8127 */
extern uint8_t card_scan_state;                                 /* 8128 */
extern uint8_t card_read_retry;                                 /* 8129 */
extern uint8_t card_scan_bit;                                   /* 812A */
extern uint8_t card_scan_byte;                                  /* 812B */
extern uint8_t card_sess_flags;                                 /* 812C */
extern uint8_t card_sess_state;                                 /* 812D */
extern struct card_val_cell card_val_tmp[5];                    /* 812E */
    extern uint16_t card_val_x;                                 /* 813A  in card_val_tmp +Ch */
extern union card_sec_bm_u card_sec_bm;                         /* 813D */
extern uint8_t lrec_stage[13];                                  /* 8147 */
extern uint8_t lrec_cur[13];                                    /* 8154 */
extern uint8_t lrec_ref[13];                                    /* 8161 */
extern uint8_t lrec_read_buf[13];                               /* 816E */
extern uint8_t lrec_prev[13];                                   /* 817B */
extern uint8_t des_key_cache[8][0x81];                          /* 8188: 0x81-byte DES key cache records, byte0 = ready */
extern uint16_t call_period_charge;                             /* 8594 */
extern int16_t call_credit_amount;                              /* 8596 */
extern union ui_prompt_elapsed_snapshot_u ui_prompt_elapsed_snapshot; /* 8598 */
extern uint8_t periph_escrow_retry_count;                       /* 859D */
extern uint8_t stats_blk_scratch[1];                            /* 859E */
extern uint16_t stats_counter_tab[0x10];                        /* 859F */
extern int16_t charge_delta;                                    /* 85BF:  */
extern uint16_t stats_counter_total;                            /* 85C1 */
extern uint16_t ui_prompt_mode_flags;                           /* 85C3 */
extern union ui_prompt_elapsed_u ui_prompt_elapsed;             /* 85C5:  */
extern uint16_t call_acct_countdown_secs;                       /* 85C9:  */
extern int16_t call_msg_remaining_i16;                          /* 85CB */
extern uint16_t call_msg_pending_w;                             /* 85CD */
extern uint16_t call_last_rate_amount;                          /* 85CF */
extern int16_t call_charge_accum_b;                             /* 85D1 */
extern int16_t call_charge_work;                                /* 85D3:  */
extern int16_t call_credit_remaining;                           /* 85D5:  */
extern uint32_t call_charge_accum_a;                            /* 85D7 */
extern uint32_t call_charge_total;                              /* 85DB */
extern uint8_t periph_mode_flag;                                /* 85DF: 0 = 'z' last sent, 1 = 'a' last sent */
extern uint8_t periph_status_bits;                              /* 85E0: |=0x02 'D', |=0x40 'I', |=0x80 'J' (validator fault latches) | |=0x02 on 'D', |=0x40 on 'I', |=0x80 on 'J' */
extern uint8_t periph_fault_debounced_bits;                     /* 85E1: debounced fault bits (see coin_fault_debounce) */
extern uint8_t periph_fault_changed_bits;                       /* 85E2: bits that just changed state in the last status build */
extern uint8_t periph_fault_debounce_cnt[8];                    /* 85E3: per-bit debounce counters */
extern struct coin_uart_soft_state_s coin_uart_soft_state;      /* 85EB */
extern uint8_t periph_escrow_step_count;                        /* 8642 */
extern uint8_t periph_link_phase;                               /* 8643: link phase (3 / 5 / 10 meaningful) */
extern uint8_t periph_cmd_substep;                              /* 8644 */
extern uint8_t startup_state_flags;                             /* 8645 */
extern union l_902b_u timer_now_adjust;                         /* 8646 */
extern union pm_902f_u pm_864a;                                 /* 864A */
extern menu_ent * menu_cur_prev;                                /* 864C: item shown before the last list-only item */
extern menu_ent * menu_cur;                                     /* 864E: current list item */
extern menu_node_ent * menu_node_p;                             /* 8650: current maintenance state entry */
extern uint8_t craft_cardreader_check_flag;                     /* 8652 */
extern uint8_t craft_test_phase;                                /* 8653 */
extern uint8_t craft_test_mode;                                 /* 8654 */
extern uint8_t call_dial_number_buf[0xa];                       /* 8655 */
extern uint8_t (*menu_node_fn)(int, int);                       /* 865F */
extern uint16_t menu_timeout_save;                              /* 8661 */
extern uint16_t craft_task11_flag_arg;                          /* 8663 */
extern uint16_t craft_op_out_of_service_msg;                    /* 8665 */
extern uint8_t access_digit_buf[4];                             /* 8667: digits typed so far (packed BCD) */
extern uint8_t menu_pin_nibbles[3];                             /* 866B */
extern uint8_t craft_display_index;                             /* 866E: digits typed so far */
extern uint16_t menu_list_key_entry;                            /* 866F */
extern uint8_t menu_prev_state;                                 /* 8671 */
extern uint16_t craft_display_copy;                             /* 8672: last message id shown with timeout */
extern uint16_t craft_display_src;                              /* 8674: current display state / message id */
extern uint8_t craft_install_done_flag;                         /* 8676 */
extern union craft_op_answer_flags_u craft_op_answer_flags;     /* 8677: bit3 = hook state, bit0, bit6, bit7 used by nodes | 16-bit; bit0/3/6/9 used here */
extern uint16_t term_aux_word_8679;                             /* 8679 */
extern uint8_t craft_vfd_brightness_level;                      /* 867B */
extern uint8_t craft_op_step;                                   /* 867C: per-handler sub-state | craft state */
extern uint8_t craft_menu_state;                                /* 867D */
extern uint8_t config_sel_tbl_index;                            /* 867E */
extern uint8_t ui_task_phase_counter;                           /* 867F */
extern uint8_t vfd_last_cmd;                                    /* 8680: last char/ctrl sent to the VFD (0xff = none) | last control code sent (de-dup) */
extern uint8_t msgq_cursor_col;                                 /* 8681: display cursor column saved at init */
extern uint8_t vfd_col_saved;                                   /* 8682 */
extern uint8_t vfd_column;                                      /* 8683: current cursor column */
extern uint8_t rate_msg_cur_char;                               /* 8684 */
extern uint8_t * rate_msg_line_start_ptr;                       /* 8685 */
extern uint8_t * rate_msg_read_ptr;                             /* 8687 */
extern uint8_t rate_msg_display_state;                          /* 8689 */
extern uint8_t rate_msg_active_flag;                            /* 868A */
extern uint8_t rate_msg_char_count;                             /* 868B */
extern uint8_t rate_msg_entry_index;                            /* 868C */
extern uint8_t ui_slot_status_flags;                            /* 868D: bit0: slot A live, bit1: slot B live */
extern struct tpl ui_slot_a;                                    /* 868E */
    extern union ui_slot_ctl_state_a_view ui_slot_ctl_state_a;  /* 868E  in ui_slot_a +0h: slot control state A (first byte of a 0x14-byte slot record; the rest are separate cells) */
extern struct tpl ui_slot_b;                                    /* 869A */
    extern union slot_b_p24_b_view slot_b_p24_b;                /* 869A  in ui_slot_b +0h: slot control state B (first byte of a 0x14-byte slot record) */
extern uint8_t msgq_buf[0x1e];                                  /* 86A6 */
extern uint8_t * dial_digits_merge_out_ptr;                     /* 86C4: current write pointer into the buffer */
extern uint8_t dial_digits_merge_flags;                         /* 86C6: state bits (bit7 = reset pending) */
extern uint8_t dial_digits_merge_tab_index;                     /* 86C7: cleared at init; role unknown */
extern struct mnode * ram_86c8;                                 /* 86C8 */
extern uint8_t call_hook_return_flag_86ca;                      /* 86CA */
extern uint8_t ui_cursor_offset;                                /* 86CB: DAT_ram_9438 / DAT_ram_90ea */
extern uint8_t ui_screen_prev;                                  /* 86CC */
extern uint16_t ui_task_flag_arg;                               /* 86CD */
extern uint8_t ui_call_fail_state;                              /* 86CF: call-fail UI sub-state 0..4 */
extern uint8_t cardslot_waitcard_timer;                         /* 86D0 */
extern uint8_t ui_input_mode;                                   /* 86D1 */
extern uint8_t ui_screen_id;                                    /* 86D2: bit3 gates the clear+short timer path | current UI screen id (9, 0xc seen) */
extern uint8_t ui_key_result_code;                              /* 86D3 */
extern uint8_t ui_idle_prompt_tries;                            /* 86D4 */
extern uint8_t ui_input_sub_a;                                  /* 86D5 */
extern uint8_t ui_input_count;                                  /* 86D6 */
extern uint8_t call_tone_pending_flag;                          /* 86D7: cleared at the end */
extern uint8_t call_tone_step;                                  /* 86D8: progress marker 2..6 */
extern uint8_t call_tone_state;                                 /* 86D9: 1 or 2 selects the event-handler branch */
extern uint8_t call_tone_state_b;                               /* 86DB */
extern uint16_t line_timeout_tick_ref;                          /* 86DE: tick reference for the 200-tick check */
extern uint8_t line_relay_seq_state_86e0;                       /* 86E0 */
extern uint8_t line_relay_seq_state_86e1;                       /* 86E1 */
extern uint8_t line_relay_seq_state_86e2;                       /* 86E2 */
extern uint8_t sess_reply_task;                                 /* 86E3: task id that receives the done/abort group-signal */
extern uint8_t line_slot_arm_tick;                              /* 86E4 */
extern uint16_t msg_table_base_ptr;                             /* 86E5 */
extern int16_t msg_table_default_entry;                         /* 86E7 */
extern uint8_t ui_state2_step_counter;                          /* 86E9: step counter in state 2 */
extern uint8_t ui_slot_word_cur;                                /* 86EA */
extern uint8_t ui_slot_table_sel;                               /* 86EB */
extern uint8_t ui_slot_word_pend;                               /* 86EC */
extern uint8_t ui_msg_id;                                       /* 86ED */
extern uint8_t periph_ui_task14_busy;                           /* 86EE */
extern uint8_t ui_msg_flags;                                    /* 86EF */
extern uint8_t ui_msg_state;                                    /* 86F0 */
extern int32_t * msg_table_expand_ptr;                          /* 86F1 */
extern union msg_table_out_ptr_u msg_table_out_ptr;             /* 86F3:  */
extern uint8_t speech_port40_latch_lo;                          /* 86F5:  */
extern uint8_t speech_port40_latch_b;                           /* 86F6:  */
extern uint8_t keypad_tone_ticks;                               /* 8715 */
extern uint8_t keypad_tone_key;                                 /* 8716 */
extern uint8_t * keypad_tone_ptr;                               /* 8717 */
extern uint8_t keypad_tone_buf[9];                              /* 8719 */
extern uint8_t keypad_tone_started;                             /* 8722 */
extern uint8_t keypad_tone_active;                              /* 8723 */
extern uint16_t aux_dev_capture_threshold_b;                    /* 8724 */
extern uint16_t aux_dev_number_len_b;                           /* 8726:  */
extern uint16_t aux_dev_number_len_c;                           /* 8728 */
extern uint8_t aux_dev_capture_phase;                           /* 872A:  */
extern uint8_t * aux_dev_dtmf_wr_ptr_b;                         /* 872B */
extern uint8_t aux_dev_dtmf_buf_b[0x16];                        /* 872D */
extern union aux_dev_91a0_u aux_dev_8743;                       /* 8743:  */
extern uint8_t aux_dev_dtmf_buf_c[0x16];                        /* 8745 */
extern uint8_t * aux_dev_dtmf_wr_ptr_c;                         /* 875B */
extern uint8_t aux_dev_dtmf_buf_d[1];                           /* 875D */
extern uint8_t aux_dev_digit_count;                             /* 877B:  */
extern uint16_t aux_dev_capture_tick_count;                     /* 877C:  */
extern uint8_t aux_dev_capture_armed_flag;                      /* 877E:  */
extern uint8_t aux_dev_capture_active_flag;                     /* 877F:  */
extern uint8_t line_seize_flags;                                /* 8780 */
extern uint8_t line_hook_flag_b;                                /* 8781 */
extern uint8_t line_hook_flag_a;                                /* 8782 */
extern uint8_t line_poll_p41_2c_latch;                          /* 8783 */
extern uint8_t call_dial_restart_flag;                          /* 8784 */
extern uint8_t line_poll_bit7_tick_cnt;                         /* 8785 */
extern uint8_t dtmf_event_line_poll_cnt;                        /* 8786 */
extern uint8_t dtmf_event_flags;                                /* 8787 */
extern uint8_t dtmf_event_code;                                 /* 8788 */
extern uint8_t dtmf_event_line_state;                           /* 8789 */
extern uint8_t dtmf_sess_active_flag;                           /* 878A */
extern uint8_t sess_result;                                     /* 878B: 1 = completed, 2 = aborted/error */
extern uint8_t sess_state;                                      /* 878C: poll state 0..5 (see dtmf_sess_poll) */
extern uint8_t line_event_flag;                                 /* 878D */
extern uint8_t line_event_suppress_flag;                        /* 878E */
extern uint16_t line_event_tick_a;                              /* 878F */
extern uint16_t line_event_tick_b;                              /* 8791 */
extern uint16_t line_call_step_tick;                            /* 8793: tick stamp of last tone activity */
extern uint8_t line_call_retry_count;                           /* 8795: retry counter */
extern uint8_t dial_session_string_buf[0x15];                   /* 8796: 21-byte working string for a session */
extern uint8_t line_call_state;                                 /* 87AB: nonzero while a call/hook cycle is active (RE) */
extern uint8_t modem_signal_sample;                             /* 87AC: modem_signal_debounce_tick: result of the signal read X645b(2), ANDed with each slot entry mask byte */
extern uint8_t slot_armed_mask;                                 /* 87AD: bit i = slot i armed */
extern uint8_t slot_any_armed_flag;                             /* 87AE: 1 while any slot armed */
extern struct slot_ent slot_tab[4];                             /* 87AF: 6 x 8-byte timer/tone slot entries (struct slot_ent, call/slottab.h); entries 4/5 cfg6/cfg7 = the dial-string state-machine tx/seq bytes */
extern uint8_t line_retry_count;                                /* 87CF: retry counter for refused/hung-up results (0..2) [inferred] */
extern uint8_t craft_op_msg_index;                              /* 87D0: call outcome 1..6 (dialplan_env.h) | call outcome 1..6 */
extern union ncc_call_req_cur_u ncc_call_req_cur;               /* 87D1: call-reason bit currently being served (0 = none) */
extern uint16_t ncc_call_req_pend;                              /* 87D3 */
extern uint8_t dla_handoff_retry_limit;                         /* 87D5 */
extern uint8_t dla_handoff_idle_flag;                           /* 87D6 */
extern uint8_t dla_handoff_pending_flag;                        /* 87D7 */
extern uint8_t stream_guard;                                    /* 87D8 */
extern uint8_t ncc_call_reason_code;                            /* 87D9 */
extern uint8_t periph_rx_frame_cnt;                             /* 87DA */
extern uint8_t periph_cmd_read_byte;                            /* 87DB */
extern uint8_t periph_cmd_type;                                 /* 87DC */
extern uint8_t periph_cmd_retry_count;                          /* 87DD */
extern uint8_t periph_cmd_timeout_count;                        /* 87DE */
extern uint8_t periph_cmd_flag_87df;                            /* 87DF */
extern uint8_t periph_main_event_flags;                         /* 87E0 */
extern uint8_t periph_sm_retry_cnt;                             /* 87E1 */
extern uint8_t periph_sm_state;                                 /* 87E2 */
extern uint8_t periph_main_phase;                               /* 87E3 */
extern union pm_9297_u pm_87e4;                                 /* 87E4 */
extern uint16_t periph_main_value_u16;                          /* 87E6 */
extern uint8_t call_state_mode_flags;                           /* 87E8 */
extern uint8_t periph_main_cmd_flags;                           /* 87EA */
extern uint8_t call_input_ringbuf[3];                           /* 87EB */
extern uint8_t periph_txq_count;                                /* 87EE */
extern uint8_t ram_u8_880f;                                     /* 880F */
extern uint8_t ram_u8_8810;                                     /* 8810 */
extern uint8_t periph_txq_used_count;                           /* 8811 */
extern uint8_t periph_txq_capacity;                             /* 8812 */
extern uint8_t ram_u8_88b3;                                     /* 88B3 */
extern uint8_t periph_txq_empty_flag;                           /* 88B5 */
extern uint8_t call_input_pending_cnt;                          /* 88B6 */
extern uint8_t ram_u8_88b9;                                     /* 88B9 */
extern uint8_t ram_u8_88ba;                                     /* 88BA */
extern uint8_t ram_u8_88bc;                                     /* 88BC */
extern uint8_t ram_u8_88bd;                                     /* 88BD */
extern uint8_t dial_class_entry_buf[0x34];                      /* 88BE: the dial string, NUL-terminated key codes (1..9,10=0) | outpulse dial string (call/routing.c) */
extern uint8_t line_flags_88f3;                                 /* 88F3 */
extern uint8_t aux_dev_number_copy[0x17];                       /* 88F4 */
extern uint8_t dial_class_entry_copy[0x34];                     /* 8914 */
extern uint8_t call_dial_record_type_flag;                      /* 8948 */
extern uint8_t call_dial_rec_pre_byte;                          /* 8949 */
extern uint8_t call_dial_rec_byte;                              /* 894A */
extern uint8_t dial_class_enable_flag;                          /* 894B */
extern uint8_t call_route_index_sel;                            /* 894C */
extern union carrier_code_nibbles_u carrier_code_nibbles;       /* 894D */
extern uint8_t dial_class_variant;                              /* 894F: rate-mode override (0 = by call type) */
extern uint8_t card_type_idx;                                   /* 8950: card-type / issuer table index */
extern uint8_t call_mode_arg_8951;                              /* 8951: index of the matched class record */
extern uint8_t dial_class_flags_8952;                           /* 8952: class flags (class record +0x1c) */
extern uint8_t call_mode_sel_src;                               /* 8953 */
extern uint8_t call_mode_sel_code;                              /* 8954: route code (0xff = none yet) */
extern uint16_t ram_u16_8955;                                   /* 8955 */
extern uint8_t call_state_m_9431_clear;                         /* 8957 */
extern uint8_t call_state_wake_req;                             /* 8958 */
extern uint8_t pin_buf[4];                                      /* 8959: collected PIN keys */
extern uint8_t call_hold_pending_flag;                          /* 895D: nonzero = hold/transfer pending [inferred] */
extern uint8_t call_pin_digits_remaining;                       /* 895E: DAT_ram_9438 / DAT_ram_90ea */
extern uint8_t call_state_next_code;                            /* 895F */
extern uint8_t call_digits_fed_count;                           /* 8960: number of digits fed so far */
extern struct match_result call_class_a;                        /* 8961: dial-plan match record: .status 0 none / 1 full / 2 partial, .flags, .type, .b3, .w4, .mode, .idx (call/dialtype.h) */
    extern uint8_t call_class_a_type;                           /* 8963  in call_class_a +2h */
    extern struct call_route_hdr_s call_route_hdr;              /* 8967  in call_class_a +6h */
    extern uint8_t dial_match_flags;                            /* 896D  in call_class_a +Ch: bit0 skip-optional, bit1 accept, bit2 pending-op, bit3 alt-accept, bit4 conflict */
    extern uint8_t dial_match_pos;                              /* 896E  in call_class_a +Dh: position inside the current entry's class bytes */
extern union line_rec_cur_ptr_view line_rec_cur_ptr;            /* 896F */
extern uint8_t route_list_count;                                /* 8971: number of route-list items | match-stack depth, max 8 */
extern union route_list_u route_list;                           /* 8972: 8 frames of [entry_index, flags] | [entry_index, list_flags] pairs */
extern uint8_t dial_match_entry_idx;                            /* 8982: current entry index */
extern uint8_t call_kind;                                       /* 8983: (asm alias) | (alias) */
extern uint8_t call_flags_a;                                    /* 8984: bit2 = [inferred] message display enabled | multi-alias canonical ( */
extern uint8_t call_mode_flags_8985;                            /* 8985: bit0 stage dial buf, bit4/bit5 call-mode bits */
extern uint8_t call_mode_8986;                                  /* 8986: payment/call-type byte of the call being closed */
extern uint8_t call_flags_8987;                                 /* 8987: bit2 = alt line table, bit6 = alt route/progress */
extern uint8_t call_msg_flags;                                  /* 8988: bit6 = supervision seen */
extern int16_t tariff_cmd_index;                                /* 8989 */
extern int16_t tariff_cmd_npa;                                  /* 898B */
extern uint8_t ui_call_screen_state;                            /* 898D: supervision sub-state 0..3 */
extern uint8_t ui_call_screen_tab_index;                        /* 898E */
extern uint8_t call_phase_valid_flags;                          /* 898F */
extern uint8_t cnt_8990;                                        /* 8990: per-call counter incremented at call open */
extern uint8_t call_open_count_a;                               /* 8991: per-call counter incremented at call open */
extern uint8_t call_mode_busy_flag;                             /* 8992: sub-state of the call-progress driver (0..5) | 1 = alt route committed */
extern uint8_t dial_valid_flag_8993;                            /* 8993: alt-dial sub-state 0..9 */
extern uint8_t * pin_copy_src;                                  /* 8994 */
extern uint8_t * pin_copy_dst;                                  /* 8996 */
extern uint8_t ram_8998;                                        /* 8998 */
extern uint8_t dial_entry_sel_idx;                              /* 8999 */
extern uint8_t call_dial_buf_saved_flag;                        /* 899A */
extern uint8_t route_triple_a[3];                               /* 899B: 3-byte copy target for sub-type 1 */
extern union route_scratch_a_u route_scratch_a;                 /* 89A3: second output buffer (memset by _parse) */
extern uint8_t dial_digit_buf[0x34];                            /* 89D7: typed digits (key codes), NUL terminated */
extern uint8_t * dial_digit_cursor;                             /* 8A0B */
extern uint8_t coin_class_idx;                                  /* 8A0D */
extern uint8_t call_dial_digit_flag;                            /* 8A0E */
extern uint8_t call_coin_route_pending;                         /* 8A0F: nonzero = a coin-class route is waiting to be dialed */
extern uint8_t call_digit_appended_flag;                        /* 8A10 */
extern uint16_t dial_digit_save_head_ptr;                       /* 8A11 */
extern uint8_t dial_digit_save_buf[0x34];                       /* 8A13: saved copy of the digit buffer | dialed-number string */
extern uint8_t call_state;                                      /* 8A47: call-state byte; 0x0D compared in service_display_select | call-processing state (0 = idle) */
extern uint8_t call_line_rec_in_use;                            /* 8A48: line-record table is in use */
extern uint8_t call_line_rec_flag_8a49;                         /* 8A49 */
extern uint8_t call_flags_8a4a;                                 /* 8A4A:  */
extern union swipe_dma_phys_addr_acc_u swipe_dma_phys_addr_acc; /* 8A4B: physical-address accumulator for the DMA setup */
extern union card_bin_9590_u card_bin_8a4f;                     /* 8A4F */
extern union swipe_expiry_u swipe_expiry_word;                  /* 8A51 */
extern uint8_t card_trailing_digits_4[4];                       /* 8A53: 4 trailing digits (e.g. last-4 / PIN offset) */
extern uint8_t ram_u8_8a57;                                     /* 8A57 */
extern uint8_t card_slot_aux_byte;                              /* 8A58 */
extern uint8_t call_card_digits_out[0x18];                      /* 8A59: unpacked digits for the call layer */
extern uint8_t card_swipe_field_buf[0x14];                      /* 8A71 */
extern uint8_t card_type_probe[10];                             /* 8A85 */
extern uint8_t card_digits[0xa];                                /* 8A8F: card number (RE) */
extern uint8_t line_sub;                                        /* 8A99: 9 = special line sub-type (coin refused path) | issuer/type class of the swiped card */
extern uint16_t swipe_track2_pack_word;                         /* 8A9A */
extern uint8_t dial_pack_flags_8a9c;                            /* 8A9C: per-type flag byte (copied from table +7) | bit2/bit3 gate rating & route paths */
extern union rx_9597_state_u rx_9597_state;                     /* 8A9D: 0 / 0x11 / 0x19 capture-profile selector */
extern uint8_t swipe_rx_enable;                                 /* 8AA0: 1 = receiver armed */
extern uint8_t dial_pack_state_8aa1;                            /* 8AA1: 1 = bad swipe, 2 = good swipe (mode2 flag) | 2 = coin/line "type 2" condition */
extern uint8_t swipe_rx_status_code;                            /* 8AA2 */
extern uint8_t call_flags_8aa3;                                 /* 8AA3: bit6 = pending supervision [inferred] | bit0 = coin-box flag */
extern uint8_t card_digit_field_11[11];                         /* 8AA4: 11-digit field (type 9) */
extern uint8_t swipe_char_buf[0x28];                            /* 8AAF: decoded 5-bit chars (4 data + parity) */
extern uint8_t swipe_sample_buf[0xff];                          /* 8AD7: DMA destination: 1 sample per byte (bit0) */
extern uint8_t * swipe_char_wr_ptr;                             /* 8BD6: cursor into swipe_char_buf */
extern uint8_t * swipe_sample_rd_ptr;                           /* 8BD8: cursor into swipe_sample_buf */
extern uint8_t swipe_same_count_agree;                          /* 8BDA: consecutive "same count" counter (max 4) */
extern uint8_t swipe_char_buf_fresh_flag;                       /* 8BDB: 1 = char buffer was cleared (nothing decoded yet) */
extern uint8_t swipe_rx_event_class;                            /* 8BDC: last classified event code (1,2,3,4,5,6,0x10) */
extern uint8_t swipe_dma_prev_count;                            /* 8BDD: previous DMA remaining-count reading */
extern uint8_t swipe_rx_dir_mode;                               /* 8BDE: 1 = forward capture, 3 = reverse/read-out mode */
extern uint8_t swipe_validate_flag_a;                           /* 8BDF */
extern uint8_t swipe_es_retry_count;                            /* 8BE0 */
extern uint8_t swipe_rx_es_idx;                                 /* 8BE1: 1-based index of end sentinel (0x1F) */
extern uint8_t swipe_rx_fs_idx;                                 /* 8BE2: 1-based index of field separator (0x0D) / end */
extern uint8_t swipe_rx_validate_flags;                         /* 8BE3 */
extern uint8_t swipe_event_count;                               /* 8BE4: event counter */
extern uint8_t swipe_rx_err_bits;                               /* 8BE5: decode error bits: 1 parity,2 LRC,4 bad SS/char,8 length,0x10 latched,0x20 field */
extern uint8_t card_cmd_enable_flag;                            /* 8BE6: decoded port-0x40 status bits (see swipe_sensors_read) | periph status bit2 (decoded by far_b30_60ea) */
extern uint8_t swipe_sensor_p40b1;                              /* 8BE7: decoded port-0x40 status bits (see swipe_sensors_read) */
extern uint8_t swipe_sensor_any;                                /* 8BE8: decoded port-0x40 status bits (see swipe_sensors_read) */
extern uint8_t ram_8be9;                                        /* 8BE9 */
extern uint8_t swipe_rx_enable_alt;                             /* 8BEA */
extern union line_current_loss_cnt_u line_current_loss_cnt;     /* 8BEC */
extern uint8_t line_current_loss_tick_count;                    /* 8BEE */
extern uint16_t sram_magic_marker_b;                            /* 8BEF */
extern uint8_t svc_fault_clear_due;                             /* 8BF1: zeroed when event 0x198 clears (meaning unknown) */
extern uint8_t service_msg_code;                                /* 8BF2 */
extern uint8_t service_msg_prev_code;                           /* 8BF3 */
extern uint8_t service_limited_flag;                            /* 8BF4 */
extern uint8_t terminal_status_phase;                           /* 8BF5 */
extern uint8_t boot_stage_flags;                                /* 8BF6 */
extern uint8_t ncc_busy_flag_8bf7;                              /* 8BF7 */
extern uint16_t cfg_wb_off;                                     /* 8BF8 */
extern uint8_t cfg_wb_count;                                    /* 8BFA */
    extern uint8_t install_mode_cur;                            /* 8BFD  in cfg_ee_base +2h */
    extern uint8_t install_flags_cur;                           /* 8BFE  in cfg_ee_base +3h */
    extern uint8_t cfg_tel_block;                               /* 8C00  in cfg_ee_base +5h */
extern struct config_rec config_image;                          /* 8C01: the 156-byte provisioning image (include/config_type.h) */
    extern uint8_t cfg_ncc_speed;                               /* 8C11  in config_image +10h */
    extern uint8_t cfg_msg_record[5];                           /* 8C12  in config_image +11h */
    extern uint16_t call_mode_word_8c19;                        /* 8C19  in config_image +18h */
    extern uint8_t cfg_dial_prefix[8];                          /* 8C1B  in config_image +1Ah */
    extern uint8_t cfg_dial_flags;                              /* 8C23  in config_image +22h */
    extern uint16_t cfg_wb_pending;                             /* 8C27  in config_image +26h */
    extern uint8_t rate_elt_index_ovr;                          /* 8C29  in config_image +28h */
    extern uint8_t rate_elt_index_last;                         /* 8C2A  in config_image +29h */
    extern uint32_t cdr_close_epoch_ref;                        /* 8C2B  in config_image +2Ah */
    extern uint16_t call_charge_limit_8c32;                     /* 8C32  in config_image +31h */
    extern struct tar_ctx tariff_ctx;                           /* 8C3D  in config_image +3Ch: tariff context (12 B) */
    extern uint16_t call_tariff_unit_rate;                      /* 8C40  in config_image +3Fh */
    extern uint16_t rate_midcall_word_8c49;                     /* 8C49  in config_image +48h */
    extern uint8_t tariff_mode;                                 /* 8C4B  in config_image +4Ah */
    extern uint16_t rate_midcall_word_8c4c;                     /* 8C4C  in config_image +4Bh */
    extern uint16_t call_tariff_rate_amount;                    /* 8C4E  in config_image +4Dh */
    extern uint16_t rate_midcall_word_8c50;                     /* 8C50  in config_image +4Fh */
    extern uint8_t call_tariff_prime_flag;                      /* 8C52  in config_image +51h */
    extern uint16_t call_msg_offset_unaligned;                  /* 8C53  in config_image +52h: (unaligned word) */
    extern uint16_t msg_w_8c55;                                 /* 8C55  in config_image +54h */
    extern uint16_t rate_midcall_word_8c57;                     /* 8C57  in config_image +56h */
    extern uint8_t tariff_load_state;                           /* 8C59  in config_image +58h */
    extern rate_elt_t * rate_elt_cur_ptr;                       /* 8C5A  in config_image +59h */
    extern uint8_t stats_block_tail_7b[7];                      /* 8C5C  in config_image +5Bh */
    extern union stats_blk_ptr_view stats_blk_ptr;              /* 8C63  in config_image +62h */
    extern uint16_t stats_backup_commit_seq;                    /* 8C65  in config_image +64h */
    extern uint8_t stats_block_dirty_flags;                     /* 8C67  in config_image +66h */
    extern union craft_status_bytes_u craft_status_bytes;       /* 8C68  in config_image +67h: per-priority pending request bytes (bit7 = in progress, low 7 = id) */
    extern uint8_t craft_status_flags_8c6c;                     /* 8C6C  in config_image +6Bh */
    extern uint8_t timer_hw_input_sense_level;                  /* 8C70  in config_image +6Fh */
    extern uint8_t hw_input3_sense_level;                       /* 8C71  in config_image +70h */
    extern uint8_t call_charge_commit_state;                    /* 8C72  in config_image +71h */
    extern uint8_t stats_commit_state;                          /* 8C73  in config_image +72h: cleared when > 4 */
    extern uint8_t ncc_retry_index;                             /* 8C74  in config_image +73h */
    extern uint16_t cdr_seq_counter;                            /* 8C75  in config_image +74h: last TCDR sequence number */
    extern union term_fault_word_a_u term_fault_word_a;         /* 8C77  in config_image +76h */
    extern union term_fault_word_b_u term_fault_word_b;         /* 8C79  in config_image +78h: maintenance/status latches | low byte */
    extern union ui_cardslot_flags_u ui_cardslot_flags;         /* 8C7B  in config_image +7Ah */
    extern uint8_t terminal_status_shadow;                      /* 8C7D  in config_image +7Ch */
    extern uint8_t svc_terminal_status;                         /* 8C7E  in config_image +7Dh: bit7: fault event 23 (RAM defective) sticky latch; guards the non-config branches | 0x80 = fault event 23 (RAM defective, public Nortel alarm table) */
    extern union ncc_dla_state_flags_u ncc_dla_state_flags;     /* 8C7F  in config_image +7Eh: status bits: 1 = reset-cause seen, 2 = record fault noted | bit2 cleared by type 0x33; bits5/6 = alarm/maint hold */
    extern uint8_t call_flags_8c80;                             /* 8C80  in config_image +7Fh */
    extern uint8_t call_phase;                                  /* 8C81  in config_image +80h: 1/3/0x10 line/link kind (0x10 = coin-seen marker) | 2 or 3 = a mode in which keys go to task 0x1a */
    extern uint8_t ui_mode_phase_request;                       /* 8C82  in config_image +81h */
    extern uint8_t call_mode_flags_8c83;                        /* 8C83  in config_image +82h */
    extern uint8_t ncc_provision_flags;                         /* 8C84  in config_image +83h */
    extern union ram_9872_u prov_checksum_shadow;               /* 8C85  in config_image +84h */
    extern uint8_t call_input_flag_8c89;                        /* 8C89  in config_image +88h */
    extern uint8_t call_input_mode;                             /* 8C8A  in config_image +89h: 1 or 2 suppresses a leading 'a' */
    extern uint8_t call_card_digits_snapshot[0xb];              /* 8C8B  in config_image +8Ah */
    extern uint8_t cdr_record_snapshot[2];                      /* 8C96  in config_image +95h */
    extern uint8_t call_dial_digits_snapshot[0xb];              /* 8C98  in config_image +97h */
extern uint8_t call_card_digits_backup[0x14];                   /* 8CA3 */
extern uint8_t call_snapshot_aux_buf[0x19];                     /* 8CB7 */
extern uint8_t cdr_flags_8cd0;                                  /* 8CD0 */
extern uint8_t cdr_pending_flag_8cd1;                           /* 8CD1 */
extern uint8_t ncc_slot_table[360];                             /* 8CD2 */
extern union cdr_list_ring_view cdr_list_ring;                  /* 8E3A: CDR list ring (id 0x35) */
extern uint8_t ring_rec_pending_class38[0x18];                  /* 8E52 */
extern uint8_t ring_rec_pending_class25[0x18];                  /* 8E6A */
extern union ncc_alarm_queue_view ncc_alarm_queue;              /* 8E82 */
extern union ncc_maint_queue_view ncc_maint_queue;              /* 8E9A */
extern uint8_t ring_rec_index_image[0x18];                      /* 8EB2 */
extern union table_ack_ring_view table_ack_ring;                /* 8ECA: table-update-ack ring */
extern uint8_t ring_big_buf[0x3c9];                             /* 8EE2 */
/* ===== A000h-AFFFh ===== */
extern uint8_t tariff_cmd_table_buf[0x198];                     /* A4F0 */
extern uint8_t call_input_mode_src;                             /* A688 */
extern uint8_t msg_record_bytes_a6a5[1];                        /* A6A5 */
extern union rate_triple_0_u rate_triple_0;                     /* A6AE */
    extern uint8_t rate_triple_0_cfg_a6b0;                      /* A6B0  in rate_triple_0 +2h */
extern uint8_t call_class_rows[21][0x20];                       /* A6B1: call-class records of 20h bytes (2.11 rec33_table: 33 x 21h) */
extern uint8_t tariff_cmd_tbl[1][0x336];                        /* A953 */
    extern uint8_t tariff_day_tbl[198];                         /* A969  in tariff_cmd_tbl +16h */
    extern uint8_t tariff_cfg_flags;                            /* AA2F  in tariff_cmd_tbl +DCh */
    extern uint8_t tariff_cfg_stride;                           /* AA30  in tariff_cmd_tbl +DDh */
    extern uint8_t tariff_holiday_tbl[100][2];                  /* AA31  in tariff_cmd_tbl +DEh */
/* ===== B000h-BFFFh ===== */
extern int16_t charge_increment_table[0x10];                    /* BFD1 */
extern uint16_t stats_count_increment_table[0x10];              /* BFF1 */
/* ===== C000h-CFFFh ===== */
extern uint8_t coin_unit_flags_tab[0x10];                       /* C011 */
extern uint16_t provision_percent_c021;                         /* C021 */
extern uint16_t stats_counter_limit;                            /* C023 */
extern uint16_t stats_blk_count_limit;                          /* C025 */
extern int32_t stats_blk_total_limit;                           /* C027 */
extern uint16_t call_rate_threshold;                            /* C02D */
extern uint8_t call_rec_nv_byte_c043;                           /* C043 */
extern rate_elt_t rate_elt_table[47];                           /* C064 */
extern uint16_t cfg_charge_allowance;                           /* C20E */
extern union route_entry_pool_u route_entry_pool;               /* C3FE: entry = pool + index (index is a BYTE OFFSET) | route-entry pool (see layout above) */
    extern uint8_t call_dial_match_flags;                       /* C4E8  in route_entry_pool +EAh */
    extern uint8_t dial_send_key_code;                          /* C4E9  in route_entry_pool +EBh */
    extern uint8_t call_state_fill_byte;                        /* C4EA  in route_entry_pool +ECh */
    extern uint16_t dialstr_task_timeout;                       /* C4EB  in route_entry_pool +EDh */
    extern uint16_t dial_length_limit_c4ed;                     /* C4ED  in route_entry_pool +EFh */
    extern uint8_t call_mode_value_tbl[6];                      /* C4EF  in route_entry_pool +F1h */
    extern uint8_t call_commit_flag;                            /* C4F5  in route_entry_pool +F7h */
    extern uint8_t call_cfg_flag_c4f6;                          /* C4F6  in route_entry_pool +F8h */
    extern uint8_t call_mode_flag_c4f7;                         /* C4F7  in route_entry_pool +F9h: distinguishes call type 6 variants */
    extern uint16_t cfg_dial_wait_ticks;                        /* C505  in route_entry_pool +107h */
    extern uint8_t route_entry_area[312];                       /* C508  in route_entry_pool +10Ah */
    extern struct amount_fmt amount_fmt_cfg;                    /* C640  in route_entry_pool +242h */
    extern uint8_t ring_flags_c674;                             /* C674  in route_entry_pool +276h */
    extern uint8_t ncc_speed_flag;                              /* C682  in route_entry_pool +284h: selects the timing set */
    extern uint16_t cfg_task_evt_flags_1;                       /* C683  in route_entry_pool +285h */
    extern uint16_t cfg_task_evt_flags_2;                       /* C685  in route_entry_pool +287h */
    extern uint16_t cfg_line_dial_evt_flags_a;                  /* C687  in route_entry_pool +289h */
    extern uint16_t cfg_line_dial_evt_flags_b;                  /* C689  in route_entry_pool +28Bh */
    extern uint16_t cfg_dtmf_evt_flags;                         /* C68B  in route_entry_pool +28Dh: config word, non-zero enables the 2-stage send */
    extern uint16_t cfg_line_dial_evt_flags_c;                  /* C68F  in route_entry_pool +291h */
    extern uint8_t slot_cfg_c693[5][3];                         /* C693  in route_entry_pool +295h: 3-byte config records indexed by c */
    extern uint8_t line_call_status_flags_c6a2;                 /* C6A2  in route_entry_pool +2A4h */
    extern uint8_t line_call_status_flags_2;                    /* C6A3  in route_entry_pool +2A5h */
    extern uint8_t cfg_call_retry_limit;                        /* C6A4  in route_entry_pool +2A6h: max retries */
extern uint8_t access_code_stored[4];                           /* C6D1: 4-byte packed-BCD craft access code (default "2727378" = official INSTSV default, used when no assigned code in memory / */
extern uint8_t call_dial_flags_c6da;                            /* C6DA: bit6 selects the UI-vs-rating end action | (bit0 gates one hard-fault input) */
extern uint8_t ncc_cfg_asci1_tx_param;                          /* C6DB */
extern uint8_t ncc_cfg_param;                                   /* C6DC */
extern uint8_t dla_handoff_limit_c6dd;                          /* C6DD */
extern uint8_t hw_input_cfg_c6de;                               /* C6DE */
extern uint16_t hw_input2_timer_ticks;                          /* C6DF */
extern uint8_t dial_prefix_block[4];                            /* C6E1 */
extern uint8_t dial_prefix_a_packed[4];                         /* C6E5: ram tables of packed prefix digits */
extern uint16_t ui_msg_0f_timeout;                              /* C6F9 */
extern uint16_t ui_secondary_slot_timeout;                      /* C6FB */
extern uint16_t ui_menu_timeout_ticks;                          /* C6FD: configured menu timeout (ticks), floor 200 | timeout (ticks) used in states 3/4 */
extern uint16_t ui_slot_task_arg_c6ff;                          /* C6FF */
extern uint16_t ui_task14_arg_c701;                             /* C701 */
extern uint16_t ui_menu_timeout_b_ticks;                        /* C703: timeout (ticks) for the CF_EV_TMO_B timer */
extern uint16_t call_setup_timeout_c705;                        /* C705 */
extern uint16_t aux_dev_threshold_a_cfg;                        /* C707 */
extern uint16_t ui_input_timeout_ticks;                         /* C70B */
extern uint16_t service_msg_language_timeout;                   /* C70D */
extern uint16_t ui_task_flags_arg;                              /* C70F */
extern uint16_t ui_call_screen_task_flags_a;                    /* C711 */
extern uint8_t ui_tick_step_limit;                              /* C713: step limit */
extern uint16_t ui_call_screen_task_flags_b;                    /* C714 */
extern uint16_t call_alt_dial_ticks_a;                          /* C718 */
extern uint16_t ui_call_screen_task_flags_c;                    /* C71A */
extern uint16_t call_setup_task9_timeout_c71c;                  /* C71C */
extern uint16_t task1c_flags_arg;                               /* C71E */
extern uint16_t ui_call_screen_word_src_a;                      /* C720 */
extern uint16_t ui_call_screen_word_src_b;                      /* C722 */
extern int16_t cfg_elapsed_limit_c724;                          /* C724 */
extern int16_t cfg_elapsed_limit_c726;                          /* C726 */
extern uint16_t call_alt_dial_ticks_b;                          /* C728 */
extern uint16_t call_task9_timeout_b;                           /* C72A */
extern uint16_t call_task9_timeout_c;                           /* C72C */
extern uint16_t rate_msg_task_arg_c72e;                         /* C72E */
extern uint16_t call_task9_timeout_d;                           /* C732 */
extern uint16_t call_task9_default_timeout;                     /* C734: default timer value */
extern uint16_t call_aux_task10_arg;                            /* C736 */
extern uint16_t aux_dev_threshold_b_cfg;                        /* C738 */
extern uint16_t call_tone_step_delay_c8;                        /* C73A */
extern uint8_t rate_msg_entries[4];                             /* C740 */
extern uint8_t rate_msg_start_cond_c744;                        /* C744 */
extern uint8_t rate_msg_start_cond_c834;                        /* C834 */
/* ===== D000h-DFFFh ===== */
extern uint8_t menu_gate_crc_in_b;                              /* DF09 */
extern uint8_t menu_gate_crc_in_a;                              /* DF0B */
extern uint8_t menu_gate_cfg_block_cmd;                         /* DF0C */
extern uint8_t call_event_seq_limit_df0e;                       /* DF0E */
extern uint8_t dial_pack_flags_df0f;                            /* DF0F */
extern uint8_t dial_option_flags_df10;                          /* DF10: bit5 = free/special-rate override */
extern uint8_t aab7_mode;                                       /* DF11: 0..3 selector read by dtmf_sess_reset_state */
extern uint8_t call_cfg_flag_df12;                              /* DF12 */
extern uint8_t cfg_cdr_full_no_error;                           /* DF13 */
extern uint8_t call_task26_timer_units;                         /* DF14 */
extern uint8_t rate_msg_option_flags;                           /* DF21 */
extern uint8_t ui_screen_cfg_flags;                             /* DF22 */
extern uint8_t ui_call_screen_flags;                            /* DF23 */
extern union ledger_aaca_u ledger_df24;                         /* DF24 */
extern uint8_t prompt_option_flags_df27;                        /* DF27 */
extern uint16_t call_prompt_timer_value;                        /* DF28 */
extern uint16_t periph_txq_frame_checksum_word;                 /* DF2A */
extern uint8_t call_phase_flags_df2d;                           /* DF2D */
extern uint8_t call_event_cnt_limit_df2e;                       /* DF2E */
extern uint8_t call_tone_step_arg_df2f;                         /* DF2F */
extern uint16_t call_dispatch_timer_ticks_df30;                 /* DF30 */
extern uint16_t call_dispatch_timer_ticks_df32;                 /* DF32 */
extern uint8_t ncc_tx_gate_enable_cfg;                          /* DF34: flags gating the append (meaning unknown) */
extern uint8_t line_call_step_retry_limit;                      /* DF35: configured failure limit (0 = off) */
extern uint8_t dial_flag_interval_cfg;                          /* DF36 */
extern uint8_t ncc_call_event_limit_a;                          /* DF37 */
extern uint8_t ncc_call_event_limit_b;                          /* DF38 */
extern uint8_t call_event_flags;                                /* DF39 */
extern uint8_t dial_number_len_param_b;                         /* DF3A */
extern uint8_t dial_class_entry_type2;                          /* DF3B */
extern uint8_t call_alloc_suppress_flags;                       /* DF3C */
extern uint8_t dial_number_len_param_a;                         /* DF3D */
extern uint8_t cfg_lrec_retry_limit_df3e;                       /* DF3E */
extern uint8_t lrec_count_limit;                                /* DF3F */
extern uint8_t dial_class_entry_default;                        /* DF40 */
extern uint8_t periph_txq_option_flags;                         /* DF41 */
extern uint16_t cfg_card_timer_df44;                            /* DF44 */
extern uint16_t card_async_timeout_c;                           /* DF46 */
extern uint16_t card_async_timeout_d;                           /* DF48 */
extern uint16_t card_async_timeout_e;                           /* DF4A */
extern uint16_t line_current_loss_limit;                        /* DF4C */
extern uint8_t call_tone_step_hold_a;                           /* DF4E */
extern uint8_t call_tone_step_delay_f5;                         /* DF4F */
extern uint8_t call_tone_step_offset_f6;                        /* DF50 */
extern uint8_t call_tone_step_delay_f7;                         /* DF51 */
extern uint8_t call_tone_step_hold_b;                           /* DF52 */
extern union line_records_view line_records;                    /* DF57 */
/* ===== E000h-EFFFh ===== */
extern uint8_t scard_key_tab[20][8];                            /* E595 */
extern uint16_t card_type_nibble_tbl[15];                       /* E635: 2-byte entries */
extern uint16_t call_rate_limit_e653;                           /* E653 */
extern uint16_t call_rate_limit_e655;                           /* E655 */
extern union card_type_tbl_view card_type_tbl;                  /* E679: RAM issuer table (NCC-provisioned), 0x24-byte entries */
    extern union craft_tel_number_rec_u craft_tel_number_rec;   /* E911  in card_type_tbl +298h */
    extern uint8_t craft_ncc_num1_head[6];                      /* E916  in card_type_tbl +29Dh */
    extern uint8_t craft_ncc_num2_head[6];                      /* E91C  in card_type_tbl +2A3h */
    extern union stats_record_block_u stats_record_block;       /* E922  in card_type_tbl +2A9h */
    extern union rec_b2d2_hdr_u index_image_hdr;                /* E96A  in card_type_tbl +2F1h */
    extern union rec_b2d2_hdr_u rec_b2d2_hdr;                   /* E96C  in card_type_tbl +2F3h: diag-counter checksum byte pointer; 0 = diagnostics off [inferred] */
    extern union call_stats_record_ptr_u call_stats_record_ptr; /* E96E  in card_type_tbl +2F5h: scheduler-snapshot enable/arg; 0 = off */
    extern union rec_b2d6_hdr_u call_rec_ptr_e970;              /* E970  in card_type_tbl +2F7h */
    extern union rec_b2d8_hdr_u call_rec_ptr_e972;              /* E972  in card_type_tbl +2F9h */
    extern struct index_image_s index_image;                    /* E974  in card_type_tbl +2FBh */
extern uint8_t startup_rec_b2db_buf[0x64];                      /* EC46 */
extern union call_stats_record_buf_u call_stats_record_buf;     /* ECAA */
extern struct cdr_open_record_buf_s cdr_open_record_buf;        /* ECFC */
extern union cdr_call_record_buf_u cdr_call_record_buf;         /* ED37: checksum + 0x36 TCDR + 4 spare bytes */
extern uint8_t periph_crc16_result[2];                          /* ED73 */
extern union ncc_record_b40a_base_u ncc_record_b40a_base;       /* ED75: data CRC'd by the init handshake */
extern uint16_t cfg_ram_init_magic;                             /* ED91 */
extern uint8_t ncc_session_tx_flag;                             /* ED93 */
extern uint8_t cfg_ram_block[0x60];                             /* ED94 */
extern uint8_t ncc_tx_pending_flag;                             /* EDF4 */
extern union tariff_blk1_view tariff_blk1;                      /* EDF5 */
    extern struct rat_ent tariff_period_tbl[24];                /* EDF6  in tariff_blk1 +1h */
extern uint8_t call_rec_pub_const_3f;                           /* EE0E */
extern uint8_t call_rec_pub_tmp_byte;                           /* EE0F */
extern uint8_t call_rec_pub_flag_bit1;                          /* EE10 */
extern union call_rec_dial_digits_u call_rec_dial_digits;       /* EE11 */
extern uint8_t call_rec_pub_date6[6];                           /* EE1B */
extern uint8_t call_rec_pub_route_index;                        /* EE21 */
extern uint8_t call_mode_param_ee22[1];                         /* EE22: current mode/phase high-nibble image */
extern uint8_t opt0_latched_flag;                               /* EE23: latched when the provisioning option flag0 test passes (set by opt0_latched_set_if_on) */
extern uint8_t call_rec_pub_flags;                              /* EE24 */
extern uint8_t ncc_session_flag_ee27;                           /* EE27 */
extern uint8_t ncc_req11_timestamp[4];                          /* EE28 */
extern uint8_t ncc_call_reason_code_copy;                       /* EE2C */
extern uint8_t ncc_tx_slot_sel;                                 /* EE2D */
extern uint8_t ncc_session_flag_ee2e;                           /* EE2E */
extern uint8_t ncc_req10_timestamp[6];                          /* EE2F */
extern uint8_t io_shadow_tab[4][11];                            /* EE35 */
    extern struct boot_state_tab_copy_b_s boot_state_tab_copy_b; /* EE35  in io_shadow_tab +0h */
    extern union ncc_input_status_rec_u ncc_input_status_rec;   /* EE40  in io_shadow_tab +Bh */
    extern uint8_t ev_bits_a[2];                                /* EE46  in io_shadow_tab +11h */
    extern uint8_t input_status_ee48;                           /* EE48  in io_shadow_tab +13h */
    extern struct boot_state_tab_copy_c_s boot_state_tab_copy_c; /* EE4B  in io_shadow_tab +16h */
    extern uint8_t boot_ev_reported_flags_ee54;                 /* EE54  in io_shadow_tab +1Fh */
    extern struct boot_state_tab_master_s boot_state_tab_master; /* EE56  in io_shadow_tab +21h */
    extern uint8_t ev_bits_b[3];                                /* EE5C  in io_shadow_tab +27h */
    extern uint8_t boot_ev_latched_flags_ee5f;                  /* EE5F  in io_shadow_tab +2Ah */
extern uint8_t ncc_call_req_pending_flag;                       /* EE64 */
extern uint8_t call_setup_sel_index;                            /* EE65 */
extern uint8_t auth_stage[8];                                   /* EE66: auth code staging (RE) */
extern uint8_t ram_u8_ee7c;                                     /* EE7C */
extern uint8_t cdr_accum_state_flags;                           /* EE7D */
extern union dial_digits_u dial_digits;                         /* EE7E: dialed number, packed BCD, 0xEE-filled when unused */
extern uint8_t cdr_call_record_byte;                            /* EE88 */
extern uint8_t cdr_card_digits_rec[0xa];                        /* EE89 */
extern uint8_t cdr_card_const_rec[2];                           /* EE93 */
extern union cdr_card_bin_rec_u cdr_card_bin_rec;               /* EE95 */
extern union cdr_card_digits2_rec_u cdr_card_digits2_rec;       /* EE99 */
extern union cdr_pin_digits_rec_u cdr_pin_digits_rec;           /* EE9D */
extern uint8_t cdr_call_mode_code;                              /* EE9F */
extern uint8_t cdr_card_slot_aux_byte;                          /* EEA0 */
extern uint16_t call_charge_seq_counter;                        /* EEA1 */
extern uint8_t call_record_snapshot_buf[0x11];                  /* EEB0 */
extern uint8_t ncc_req0c_timestamp[6];                          /* EEC1 */
extern uint8_t timer_event_flags;                               /* EEC7: bit7 = suppress deadline timer */
extern uint32_t provision_table_value_eec8;                     /* EEC8 */
extern struct rent * audit_rec_cursor;                          /* EECC */
extern uint8_t ncc_record_b9c8_base;                            /* EECE */
extern uint16_t ncc_queue_slot_match_word;                      /* EED0 */
extern uint8_t ncc_queue_slot_match_byte;                       /* EED3: match key for mode 3 */
extern uint16_t ncc_queue_slot_match_word2;                     /* EED5 */
extern uint8_t ncc_msg_record_flag_buf[5];                      /* EED7: 5-byte field copied in for type 0x0a (RE) */
extern uint8_t ncc_cdr_pending_bits;                            /* EEE2 */
extern uint8_t ncc_ring_record_index;                           /* EEE3: round-robin index into the 12-entry index table (0..11) */
extern uint8_t ncc_call_event_counter;                          /* EEE4 */
extern uint8_t ncc_call_req_active_flag;                        /* EEE5:  */
extern uint8_t ncc_tx_suppress_flag;                            /* EEE6: flags gating the append (meaning unknown) | */
extern uint16_t ncc_session_timeout_ticks;                      /* EEE7 */
extern uint16_t ncc_provision_rec_len;                          /* EEE9: running write cursor for the opcode-class record copy (0 = idle) */
extern uint8_t ncc_tx_build_flags;                              /* EEEB: (session.c: ncc_ack_flags) */
extern uint8_t ncc_next_tx_type;                                /* EEEC */
extern uint8_t dla_handoff_pending_a;                           /* EEED: b? current tx record type (session.c) | see session.c */
extern uint8_t ncc_tx_record_loop_counter;                      /* EEEE */
extern uint8_t ncc_link_event_code;                             /* EEEF */
extern uint16_t ncc_link_event_flags;                           /* EEF0 */
extern uint8_t line_call_step_counter;                          /* EEF2 */
extern uint16_t ncc_l2_timeouts;                                /* EEF3: three timeouts (ticks) */
extern uint16_t ncc_connect_tmo;                                /* EEF5: three timeouts (ticks) */
extern uint16_t ncc_tx_kick_arg;                                /* EEF7: three timeouts (ticks) */
extern uint8_t ncc_conn_cfg_copy;                               /* EEF9 */
extern uint8_t ncc_conn_seen;                                   /* EEFA */
extern uint8_t * ncc_rx_record_desc_ptr;                        /* EEFB: current record descriptor */
extern uint8_t * ncc_rx_frame_accepted_ptr;                     /* EEFD: frame accepted for dispatch */
extern uint8_t * ncc_rx_frame_ptr;                              /* EEFF: frame just received (asm _ncc_rx_frame_ptr) */
extern int16_t ncc_rx_record_len;                               /* EF01 */
extern int16_t ncc_rx_bytes_left;                               /* EF03 */
extern uint8_t ncc_rx_seq_cur;                                  /* EF05 */
extern uint8_t ncc_rx_next_seq;                                 /* EF06 */
extern uint8_t ncc_rx_error_code;                               /* EF07 */
extern uint16_t ncc_rx_remaining;                               /* EF08 */
extern uint8_t * ncc_rx_data_ptr;                               /* EF0A */
extern uint8_t * ncc_slot_ptr;                                  /* EF0C */
extern uint8_t ram_ef0e;                                        /* EF0E */
extern uint8_t ram_ef0f;                                        /* EF0F */
extern uint8_t rx_ctrl_class;                                   /* EF10 */
extern uint8_t ncc_slot_index;                                  /* EF11: loop counter */
extern uint8_t ncc_rx_ack_flags;                                /* EF12: (written by the parser, read by the L2 task) */
extern uint8_t ncc_rx_state;                                    /* EF13 */
extern uint8_t ncc_rx_retry_count;                              /* EF14 */
extern uint8_t ncc_nack_count;                                  /* EF15 */
extern uint8_t ncc_slots_ef16[3][0x107];                        /* EF16: , byte +6 = slot index */
/* ===== F000h-FFFFh ===== */
extern union asci1_b03_tx_len_u asci1_b03_tx_len;               /* F22B */
extern uint8_t asci1_b03_tx_param;                              /* F22D */
extern uint8_t asci1_b03_tx_cur;                                /* F22E */
extern uint8_t asci1_b03_tx_abort;                              /* F22F: ram:???? [low inferred] - ADDRESS UNRESOLVED (set in ncc_l2_reset); place via linker/unknown */
extern uint8_t * ncc_tx_frame;                                  /* F230: the frame currently being built */
extern struct ncc_ctl_frame ncc_ctl_frame_buf;                  /* F232 */
extern struct ncc_data_frame ncc_data_frame_buf;                /* F339 */
extern union msg_record_buf_ptr_u msg_record_buf_ptr;           /* F440: NCC tx frame write cursor (near address) | tx buffer write cursor (RE: msg_out_ptr) */
extern union asci1_b03_tx_count_u asci1_b03_tx_count;           /* F442: (signed: ROM uses __icmp) */
extern uint8_t line_event_notify_enable;                        /* F444 */
extern uint8_t ncc_tx_seq;                                      /* F445 */
extern uint8_t ncc_l2_ctrl;                                     /* F446 */
extern union ncc_l2_flags_u ncc_l2_flags;                       /* F447 */
extern union ncc_terminal_id_u ncc_terminal_id;                 /* F449 */
extern union dla_handoff_pending_b_u dla_handoff_pending_b;     /* F44E: (byte store here) */
extern uint8_t port40_out_shadow;                               /* F450: shadow of output port 0x40 | output latches for 0x40 / 0x41 */
extern uint8_t ctrl42_out_shadow;                               /* F451: port 0x43 output shadow */
extern uint8_t eeprom_ctrl_shadow;                              /* F452: port 0x42 control latch shadow | the 0x42 control-latch shadow */
extern uint8_t ctrl40_out_shadow;                               /* F453 */
extern uint16_t terminal_cond_msg_id;                           /* F454 */
extern uint8_t craft_install_check_code;                        /* F456 */
extern uint8_t event_error_count;                               /* F457: (event.c: error_count) */
extern Tcb * cur_tcb;                                           /* F458 */
extern uint16_t ctx_stack_ptr;                                  /* F45A */
extern Tcb task_table[38];                                      /* F545 */
extern uint8_t rtc_epoch_convert_status;                        /* F8D5 */
extern union rtc_date_time_bytes_u rtc_date_time_bytes;         /* F8D6 */
extern union dl_schedule_timer_arg_u dl_schedule_timer_arg;     /* F8DC: n0_c001: running wall-clock epoch (RTC seconds) | live RTC words snapshotted into the frame */
extern uint16_t sram_integrity_magic;                           /* F8E0 */
extern uint8_t ui_task_aux_state;                               /* F8E2 */
extern uint8_t rate_msg_busy_flag;                              /* F8E3 */
extern uint8_t aux_dev_vote_bit2_clear;                         /* F8E4 */
extern uint8_t aux_dev_vote_samples;                            /* F8E5 */
extern uint8_t dtmf_poll_a_pending;                             /* F8E6 */
extern uint16_t aux_dev_capture_threshold_a;                    /* F8E7 */
extern uint16_t call_event_hold_flag;                           /* F8E9 */
extern int16_t call_event_phase;                                /* F8EB */
extern uint8_t * call_key_buf_wr_ptr;                           /* F8ED */
extern uint8_t call_key_buf[0x1f];                              /* F8EF */
extern uint16_t call_tone_gap_tick;                             /* F90E */
extern uint8_t call_tone_gap_count_c;                           /* F910 */
extern uint8_t call_tone_gap_count_b;                           /* F911 */
extern uint8_t call_tone_gap_count_a;                           /* F912 */
extern uint8_t tone_pulse_seen_flag;                            /* F913 */
extern uint8_t tone_gap_ok_flag;                                /* F914 */
extern uint8_t tone_gap_active_flag;                            /* F915 */
extern uint8_t tone_step_reserved_flag_f916;                    /* F916 */
extern uint8_t tone_prev_count_f917;                            /* F917 */
extern uint8_t tone_gap_count_small;                            /* F918 */
extern uint32_t tone_gap_count_a_u32;                           /* F919 */
extern uint32_t tone_gap_count_b_u32;                           /* F91D */
extern uint16_t tone_start_tick_f921;                           /* F921 */
extern uint16_t tone_gap_start_tick_f923;                       /* F923 */
extern uint16_t tone_pulse_elapsed_ticks;                       /* F925 */
extern uint16_t tone_gap_elapsed_ticks;                         /* F927 */
extern uint8_t periph_sub_state;                                /* F929: sub-handshake result (0 = idle, 1 = started) | sub-handshake result */
extern uint8_t periph_handshake_retry_count;                    /* F92A: sub-handshake attempt counter ('D' does not count) */
extern uint8_t periph_link_mode;                                /* F92B: link mode 0..3 (3 = failed/recovering) [inferred] */
extern uint8_t periph_hw_busy_flag;                             /* F92C */
extern uint8_t periph_xfer_outbound_flag;                       /* F92D: 1 = outbound transfer direction [inferred] */
extern uint8_t tone_param_f92e;                                 /* F92E */
extern uint8_t provision_param_f92f;                            /* F92F */
extern uint8_t dial_pack_flag_f930;                             /* F930 */
extern uint8_t dla_handoff_flags;                               /* F931: bit1 = dial session active */
extern uint8_t dla_handoff_status;                              /* F932: 3 = line seized by this session */
extern uint8_t craft_session_active;                            /* F933: call/mode selector (1 = card?) [unresolved] | =1 enables the "latch" block in update */
extern uint8_t ui_language;                                     /* F934 */
extern union timer_now_u timer_now;                             /* F935 */
extern evgrp0_t event_grp0;                                     /* F93B: task event group of the current task: b.ctl_events = control events (bits 0..3), b.line_call_status_flags */
extern evgrp23_t event_grp23;                                   /* F93D: queue/aux event bits: b.queue_events, b.menu_event_flags */
extern uint8_t cur_task_id;                                     /* F93F */
extern uint8_t terminal_cond;                                   /* F940: terminal condition / boot phase */
extern uint8_t crit_nest;                                       /* F941 */
extern union ring_flags_u ring_flags;                           /* F942: control flags (bit 0x20 of hi byte = error latched) | -- scheduler/system flag word (OR'd with progress) */
extern uint8_t ctx_nest_level;                                  /* F947 */
extern uint8_t isr_flag_f94b;                                   /* F94B */
extern uint16_t os_tick;                                        /* F94C */
extern uint32_t os_tick32;                                      /* F94E */
extern uint8_t sched_flags_f952;                                /* F952 */
extern uint8_t wdog_kick_flag;                                  /* F953:  */
extern uint8_t wdog_miss_count;                                 /* F954:  */
extern union nvram_time_window_ref_u nvram_time_window_ref;     /* F956 */
extern uint8_t craft_error_count_clear;                         /* F95C */
extern uint8_t ncc_rec_tab_a_cursor;                            /* F95E */
extern uint8_t vfd_bringup_stage;                               /* F960 */
extern uint8_t call_charge_update_pending_flag;                 /* F961 */
extern uint8_t call_display_toggle_flag;                        /* F962 */
extern uint8_t periph_retry_loop_count;                         /* F965: retry-loop counter, saturates at 100 */
extern uint8_t track2_pack_hi_nibble[1];                        /* F966 */
extern uint8_t track2_pack_lo_nibble;                           /* F967 */
/* ---- end of the RAM cell declarations ---- */

#endif
