/* RAMC01.C -- the RAM map 813Dh-868Dh (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t ui_slot_status_flags;
extern uint8_t rate_msg_entry_index;
extern uint8_t rate_msg_char_count;
extern uint8_t rate_msg_active_flag;
extern uint8_t rate_msg_display_state;
extern uint8_t * rate_msg_read_ptr;
extern uint8_t * rate_msg_line_start_ptr;
extern uint8_t rate_msg_cur_char;
extern uint8_t vfd_column;
extern uint8_t vfd_col_saved;
extern uint8_t msgq_cursor_col;
extern uint8_t vfd_last_cmd;
extern uint8_t ui_task_phase_counter;
extern uint8_t config_sel_tbl_index;
extern uint8_t craft_menu_state;
extern uint8_t craft_op_step;
extern uint8_t craft_vfd_brightness_level;
extern uint16_t term_aux_word_8679;
extern union craft_op_answer_flags_u craft_op_answer_flags;
extern uint8_t craft_install_done_flag;
extern uint16_t craft_display_src;
extern uint16_t craft_display_copy;
extern uint8_t menu_prev_state;
extern uint16_t menu_list_key_entry;
extern uint8_t craft_display_index;
extern uint8_t menu_pin_nibbles[3];
extern uint8_t access_digit_buf[4];
extern uint16_t craft_op_out_of_service_msg;
extern uint16_t craft_task11_flag_arg;
extern uint16_t menu_timeout_save;
extern uint8_t (*menu_node_fn)(int, int);
extern uint8_t call_dial_number_buf[0xa];
extern uint8_t craft_test_mode;
extern uint8_t craft_test_phase;
extern uint8_t craft_cardreader_check_flag;
extern struct menu_node_ent * menu_node_p;
extern struct menu_ent * menu_cur;
extern struct menu_ent * menu_cur_prev;
extern union pm_902f_u pm_864a;
extern union l_902b_u timer_now_adjust;
extern uint8_t startup_state_flags;
extern uint8_t periph_cmd_substep;
extern uint8_t periph_link_phase;
extern uint8_t periph_escrow_step_count;
extern uint8_t pad_861b[39];
extern struct coin_uart_soft_state_s coin_uart_soft_state;
extern uint8_t periph_fault_debounce_cnt[8];
extern uint8_t periph_fault_changed_bits;
extern uint8_t periph_fault_debounced_bits;
extern uint8_t periph_status_bits;
extern uint8_t periph_mode_flag;
extern uint32_t call_charge_total;
extern uint32_t call_charge_accum_a;
extern int16_t call_credit_remaining;
extern int16_t call_charge_work;
extern int16_t call_charge_accum_b;
extern uint16_t call_last_rate_amount;
extern uint16_t call_msg_pending_w;
extern int16_t call_msg_remaining_i16;
extern uint16_t call_acct_countdown_secs;
extern union ui_prompt_elapsed_u ui_prompt_elapsed;
extern uint16_t ui_prompt_mode_flags;
extern uint16_t stats_counter_total;
extern int16_t charge_delta;
extern uint16_t stats_counter_tab[0x10];
extern uint8_t stats_blk_scratch[1];
extern uint8_t periph_escrow_retry_count;
extern uint8_t pad_859c[1];
extern union ui_prompt_elapsed_snapshot_u ui_prompt_elapsed_snapshot;
extern int16_t call_credit_amount;
extern uint16_t call_period_charge;
extern uint8_t pad_8590[4];
extern uint8_t des_key_cache[8][0x81];
extern uint8_t lrec_prev[13];
extern uint8_t lrec_read_buf[13];
extern uint8_t lrec_ref[13];
extern uint8_t lrec_cur[13];
extern uint8_t lrec_stage[13];
extern union card_sec_bm_u card_sec_bm;

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "CARDSEC.H"
#include "COINUART.H"
#include "CRAFT.H"
#include "RAMTYPES.H"

/* the map, in address order */
union card_sec_bm_u card_sec_bm;                     /* 813D */
uint8_t lrec_stage[13];                              /* 8147 */
uint8_t lrec_cur[13];                                /* 8154 */
uint8_t lrec_ref[13];                                /* 8161 */
uint8_t lrec_read_buf[13];                           /* 816E */
uint8_t lrec_prev[13];                               /* 817B */
uint8_t des_key_cache[8][0x81];                      /* 8188 */
uint8_t pad_8590[4];                                 /* 8590: unused RAM 8590-8593 */
uint16_t call_period_charge;                         /* 8594 */
int16_t call_credit_amount;                          /* 8596 */
union ui_prompt_elapsed_snapshot_u ui_prompt_elapsed_snapshot; /* 8598 */
uint8_t pad_859c[1];                                 /* 859C: unused RAM 859C-859C */
uint8_t periph_escrow_retry_count;                   /* 859D */
uint8_t stats_blk_scratch[1];                        /* 859E */
uint16_t stats_counter_tab[0x10];                    /* 859F */
int16_t charge_delta;                                /* 85BF */
uint16_t stats_counter_total;                        /* 85C1 */
uint16_t ui_prompt_mode_flags;                       /* 85C3 */
union ui_prompt_elapsed_u ui_prompt_elapsed;         /* 85C5 */
uint16_t call_acct_countdown_secs;                   /* 85C9 */
int16_t call_msg_remaining_i16;                      /* 85CB */
uint16_t call_msg_pending_w;                         /* 85CD */
uint16_t call_last_rate_amount;                      /* 85CF */
int16_t call_charge_accum_b;                         /* 85D1  (MTR1 extent) */
int16_t call_charge_work;                            /* 85D3  (MTR1 extent) */
int16_t call_credit_remaining;                       /* 85D5  (MTR1 extent) */
uint32_t call_charge_accum_a;                        /* 85D7 */
uint32_t call_charge_total;                          /* 85DB */
uint8_t periph_mode_flag;                            /* 85DF */
uint8_t periph_status_bits;                          /* 85E0 */
uint8_t periph_fault_debounced_bits;                 /* 85E1 */
uint8_t periph_fault_changed_bits;                   /* 85E2 */
uint8_t periph_fault_debounce_cnt[8];                /* 85E3 */
struct coin_uart_soft_state_s coin_uart_soft_state;  /* 85EB */
uint8_t pad_861b[39];                                /* 861B: unused RAM 861B-8641 */
uint8_t periph_escrow_step_count;                    /* 8642 */
uint8_t periph_link_phase;                           /* 8643 */
uint8_t periph_cmd_substep;                          /* 8644 */
uint8_t startup_state_flags;                         /* 8645 */
union l_902b_u timer_now_adjust;                     /* 8646 */
union pm_902f_u pm_864a;                             /* 864A */
menu_ent * menu_cur_prev;                            /* 864C */
menu_ent * menu_cur;                                 /* 864E */
menu_node_ent * menu_node_p;                         /* 8650 */
uint8_t craft_cardreader_check_flag;                 /* 8652 */
uint8_t craft_test_phase;                            /* 8653 */
uint8_t craft_test_mode;                             /* 8654 */
uint8_t call_dial_number_buf[0xa];                   /* 8655 */
uint8_t (*menu_node_fn)(int, int);                   /* 865F  (function pointer) */
uint16_t menu_timeout_save;                          /* 8661 */
uint16_t craft_task11_flag_arg;                      /* 8663 */
uint16_t craft_op_out_of_service_msg;                /* 8665 */
uint8_t access_digit_buf[4];                         /* 8667 */
uint8_t menu_pin_nibbles[3];                         /* 866B */
uint8_t craft_display_index;                         /* 866E */
uint16_t menu_list_key_entry;                        /* 866F */
uint8_t menu_prev_state;                             /* 8671 */
uint16_t craft_display_copy;                         /* 8672 */
uint16_t craft_display_src;                          /* 8674 */
uint8_t craft_install_done_flag;                     /* 8676 */
union craft_op_answer_flags_u craft_op_answer_flags; /* 8677 */
uint16_t term_aux_word_8679;                         /* 8679 */
uint8_t craft_vfd_brightness_level;                  /* 867B */
uint8_t craft_op_step;                               /* 867C */
uint8_t craft_menu_state;                            /* 867D */
uint8_t config_sel_tbl_index;                        /* 867E */
uint8_t ui_task_phase_counter;                       /* 867F */
uint8_t vfd_last_cmd;                                /* 8680 */
uint8_t msgq_cursor_col;                             /* 8681 */
uint8_t vfd_col_saved;                               /* 8682 */
uint8_t vfd_column;                                  /* 8683 */
uint8_t rate_msg_cur_char;                           /* 8684 */
uint8_t * rate_msg_line_start_ptr;                   /* 8685 */
uint8_t * rate_msg_read_ptr;                         /* 8687 */
uint8_t rate_msg_display_state;                      /* 8689 */
uint8_t rate_msg_active_flag;                        /* 868A */
uint8_t rate_msg_char_count;                         /* 868B */
uint8_t rate_msg_entry_index;                        /* 868C */
uint8_t ui_slot_status_flags;                        /* 868D */
