/* RAMC08.C -- the RAM map C6D1h-E194h (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t pad_e11c[121];
extern union line_records_view line_records;
extern uint8_t pad_df53[4];
extern uint8_t call_tone_step_hold_b;
extern uint8_t call_tone_step_delay_f7;
extern uint8_t call_tone_step_offset_f6;
extern uint8_t call_tone_step_delay_f5;
extern uint8_t call_tone_step_hold_a;
extern uint16_t line_current_loss_limit;
extern uint16_t card_async_timeout_e;
extern uint16_t card_async_timeout_d;
extern uint16_t card_async_timeout_c;
extern uint16_t cfg_card_timer_df44;
extern uint8_t pad_df42[2];
extern uint8_t periph_txq_option_flags;
extern uint8_t dial_class_entry_default;
extern uint8_t lrec_count_limit;
extern uint8_t cfg_lrec_retry_limit_df3e;
extern uint8_t dial_number_len_param_a;
extern uint8_t call_alloc_suppress_flags;
extern uint8_t dial_class_entry_type2;
extern uint8_t dial_number_len_param_b;
extern uint8_t call_event_flags;
extern uint8_t ncc_call_event_limit_b;
extern uint8_t ncc_call_event_limit_a;
extern uint8_t dial_flag_interval_cfg;
extern uint8_t line_call_step_retry_limit;
extern uint8_t ncc_tx_gate_enable_cfg;
extern uint16_t call_dispatch_timer_ticks_df32;
extern uint16_t call_dispatch_timer_ticks_df30;
extern uint8_t call_tone_step_arg_df2f;
extern uint8_t call_event_cnt_limit_df2e;
extern uint8_t call_phase_flags_df2d;
extern uint8_t pad_df2c[1];
extern uint16_t periph_txq_frame_checksum_word;
extern uint16_t call_prompt_timer_value;
extern uint8_t prompt_option_flags_df27;
extern union ledger_aaca_u ledger_df24;
extern uint8_t ui_call_screen_flags;
extern uint8_t ui_screen_cfg_flags;
extern uint8_t rate_msg_option_flags;
extern uint8_t pad_df15[12];
extern uint8_t call_task26_timer_units;
extern uint8_t cfg_cdr_full_no_error;
extern uint8_t call_cfg_flag_df12;
extern uint8_t aab7_mode;
extern uint8_t dial_option_flags_df10;
extern uint8_t dial_pack_flags_df0f;
extern uint8_t call_event_seq_limit_df0e;
extern uint8_t pad_df0d[1];
extern uint8_t menu_gate_cfg_block_cmd;
extern uint8_t menu_gate_crc_in_a;
extern uint8_t pad_df0a[1];
extern uint8_t menu_gate_crc_in_b;
extern uint8_t pad_c835[5844];
extern uint8_t rate_msg_start_cond_c834;
extern uint8_t pad_c745[239];
extern uint8_t rate_msg_start_cond_c744;
extern uint8_t rate_msg_entries[4];
extern uint8_t pad_c73c[4];
extern uint16_t call_tone_step_delay_c8;
extern uint16_t aux_dev_threshold_b_cfg;
extern uint16_t call_aux_task10_arg;
extern uint16_t call_task9_default_timeout;
extern uint16_t call_task9_timeout_d;
extern uint8_t pad_c730[2];
extern uint16_t rate_msg_task_arg_c72e;
extern uint16_t call_task9_timeout_c;
extern uint16_t call_task9_timeout_b;
extern uint16_t call_alt_dial_ticks_b;
extern int16_t cfg_elapsed_limit_c726;
extern int16_t cfg_elapsed_limit_c724;
extern uint16_t ui_call_screen_word_src_b;
extern uint16_t ui_call_screen_word_src_a;
extern uint16_t task1c_flags_arg;
extern uint16_t call_setup_task9_timeout_c71c;
extern uint16_t ui_call_screen_task_flags_c;
extern uint16_t call_alt_dial_ticks_a;
extern uint8_t pad_c716[2];
extern uint16_t ui_call_screen_task_flags_b;
extern uint8_t ui_tick_step_limit;
extern uint16_t ui_call_screen_task_flags_a;
extern uint16_t ui_task_flags_arg;
extern uint16_t service_msg_language_timeout;
extern uint16_t ui_input_timeout_ticks;
extern uint8_t pad_c709[2];
extern uint16_t aux_dev_threshold_a_cfg;
extern uint16_t call_setup_timeout_c705;
extern uint16_t ui_menu_timeout_b_ticks;
extern uint16_t ui_task14_arg_c701;
extern uint16_t ui_slot_task_arg_c6ff;
extern uint16_t ui_menu_timeout_ticks;
extern uint16_t ui_secondary_slot_timeout;
extern uint16_t ui_msg_0f_timeout;
extern uint8_t pad_c6e9[16];
extern uint8_t dial_prefix_a_packed[4];
extern uint8_t dial_prefix_block[4];
extern uint16_t hw_input2_timer_ticks;
extern uint8_t hw_input_cfg_c6de;
extern uint8_t dla_handoff_limit_c6dd;
extern uint8_t ncc_cfg_param;
extern uint8_t ncc_cfg_asci1_tx_param;
extern uint8_t call_dial_flags_c6da;
extern uint8_t pad_c6d5[5];
extern uint8_t access_code_stored[4];

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "RAMTYPES.H"
#include "RAMVIEWS.H"

/* the map, in address order */
uint8_t access_code_stored[4];                       /* C6D1 */
uint8_t pad_c6d5[5];                                 /* C6D5: unused RAM C6D5-C6D9 */
uint8_t call_dial_flags_c6da;                        /* C6DA */
uint8_t ncc_cfg_asci1_tx_param;                      /* C6DB */
uint8_t ncc_cfg_param;                               /* C6DC */
uint8_t dla_handoff_limit_c6dd;                      /* C6DD */
uint8_t hw_input_cfg_c6de;                           /* C6DE */
uint16_t hw_input2_timer_ticks;                      /* C6DF */
uint8_t dial_prefix_block[4];                        /* C6E1  (MTR1 extent) */
uint8_t dial_prefix_a_packed[4];                     /* C6E5 */
uint8_t pad_c6e9[16];                                /* C6E9: unused RAM C6E9-C6F8 */
uint16_t ui_msg_0f_timeout;                          /* C6F9 */
uint16_t ui_secondary_slot_timeout;                  /* C6FB */
uint16_t ui_menu_timeout_ticks;                      /* C6FD */
uint16_t ui_slot_task_arg_c6ff;                      /* C6FF */
uint16_t ui_task14_arg_c701;                         /* C701 */
uint16_t ui_menu_timeout_b_ticks;                    /* C703 */
uint16_t call_setup_timeout_c705;                    /* C705 */
uint16_t aux_dev_threshold_a_cfg;                    /* C707 */
uint8_t pad_c709[2];                                 /* C709: unused RAM C709-C70A */
uint16_t ui_input_timeout_ticks;                     /* C70B */
uint16_t service_msg_language_timeout;               /* C70D */
uint16_t ui_task_flags_arg;                          /* C70F */
uint16_t ui_call_screen_task_flags_a;                /* C711 */
uint8_t ui_tick_step_limit;                          /* C713 */
uint16_t ui_call_screen_task_flags_b;                /* C714 */
uint8_t pad_c716[2];                                 /* C716: unused RAM C716-C717 */
uint16_t call_alt_dial_ticks_a;                      /* C718 */
uint16_t ui_call_screen_task_flags_c;                /* C71A */
uint16_t call_setup_task9_timeout_c71c;              /* C71C */
uint16_t task1c_flags_arg;                           /* C71E */
uint16_t ui_call_screen_word_src_a;                  /* C720 */
uint16_t ui_call_screen_word_src_b;                  /* C722 */
int16_t cfg_elapsed_limit_c724;                      /* C724 */
int16_t cfg_elapsed_limit_c726;                      /* C726 */
uint16_t call_alt_dial_ticks_b;                      /* C728 */
uint16_t call_task9_timeout_b;                       /* C72A */
uint16_t call_task9_timeout_c;                       /* C72C */
uint16_t rate_msg_task_arg_c72e;                     /* C72E */
uint8_t pad_c730[2];                                 /* C730: unused RAM C730-C731 */
uint16_t call_task9_timeout_d;                       /* C732 */
uint16_t call_task9_default_timeout;                 /* C734 */
uint16_t call_aux_task10_arg;                        /* C736 */
uint16_t aux_dev_threshold_b_cfg;                    /* C738 */
uint16_t call_tone_step_delay_c8;                    /* C73A */
uint8_t pad_c73c[4];                                 /* C73C: unused RAM C73C-C73F */
uint8_t rate_msg_entries[4];                         /* C740 */
uint8_t rate_msg_start_cond_c744;                    /* C744 */
uint8_t pad_c745[239];                               /* C745: unused RAM C745-C833 */
uint8_t rate_msg_start_cond_c834;                    /* C834 */
uint8_t pad_c835[5844];                              /* C835: unused RAM C835-DF08 */
uint8_t menu_gate_crc_in_b;                          /* DF09 */
uint8_t pad_df0a[1];                                 /* DF0A: unused RAM DF0A-DF0A */
uint8_t menu_gate_crc_in_a;                          /* DF0B */
uint8_t menu_gate_cfg_block_cmd;                     /* DF0C */
uint8_t pad_df0d[1];                                 /* DF0D: unused RAM DF0D-DF0D */
uint8_t call_event_seq_limit_df0e;                   /* DF0E */
uint8_t dial_pack_flags_df0f;                        /* DF0F */
uint8_t dial_option_flags_df10;                      /* DF10 */
uint8_t aab7_mode;                                   /* DF11 */
uint8_t call_cfg_flag_df12;                          /* DF12 */
uint8_t cfg_cdr_full_no_error;                       /* DF13 */
uint8_t call_task26_timer_units;                     /* DF14 */
uint8_t pad_df15[12];                                /* DF15: unused RAM DF15-DF20 */
uint8_t rate_msg_option_flags;                       /* DF21 */
uint8_t ui_screen_cfg_flags;                         /* DF22 */
uint8_t ui_call_screen_flags;                        /* DF23 */
union ledger_aaca_u ledger_df24;                     /* DF24 */
uint8_t prompt_option_flags_df27;                    /* DF27 */
uint16_t call_prompt_timer_value;                    /* DF28 */
uint16_t periph_txq_frame_checksum_word;             /* DF2A */
uint8_t pad_df2c[1];                                 /* DF2C: unused RAM DF2C-DF2C */
uint8_t call_phase_flags_df2d;                       /* DF2D */
uint8_t call_event_cnt_limit_df2e;                   /* DF2E */
uint8_t call_tone_step_arg_df2f;                     /* DF2F */
uint16_t call_dispatch_timer_ticks_df30;             /* DF30 */
uint16_t call_dispatch_timer_ticks_df32;             /* DF32 */
uint8_t ncc_tx_gate_enable_cfg;                      /* DF34 */
uint8_t line_call_step_retry_limit;                  /* DF35 */
uint8_t dial_flag_interval_cfg;                      /* DF36 */
uint8_t ncc_call_event_limit_a;                      /* DF37 */
uint8_t ncc_call_event_limit_b;                      /* DF38 */
uint8_t call_event_flags;                            /* DF39 */
uint8_t dial_number_len_param_b;                     /* DF3A */
uint8_t dial_class_entry_type2;                      /* DF3B */
uint8_t call_alloc_suppress_flags;                   /* DF3C */
uint8_t dial_number_len_param_a;                     /* DF3D */
uint8_t cfg_lrec_retry_limit_df3e;                   /* DF3E */
uint8_t lrec_count_limit;                            /* DF3F */
uint8_t dial_class_entry_default;                    /* DF40 */
uint8_t periph_txq_option_flags;                     /* DF41 */
uint8_t pad_df42[2];                                 /* DF42: unused RAM DF42-DF43 */
uint16_t cfg_card_timer_df44;                        /* DF44 */
uint16_t card_async_timeout_c;                       /* DF46 */
uint16_t card_async_timeout_d;                       /* DF48 */
uint16_t card_async_timeout_e;                       /* DF4A */
uint16_t line_current_loss_limit;                    /* DF4C */
uint8_t call_tone_step_hold_a;                       /* DF4E */
uint8_t call_tone_step_delay_f5;                     /* DF4F */
uint8_t call_tone_step_offset_f6;                    /* DF50 */
uint8_t call_tone_step_delay_f7;                     /* DF51 */
uint8_t call_tone_step_hold_b;                       /* DF52 */
uint8_t pad_df53[4];                                 /* DF53: unused RAM DF53-DF56 */
union line_records_view line_records;                /* DF57 */
uint8_t pad_e11c[121];                               /* E11C: unused RAM E11C-E194 */
