/* RAMC04.C -- the RAM map 896Fh-8BFAh (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t cfg_wb_count;
extern uint16_t cfg_wb_off;
extern uint8_t ncc_busy_flag_8bf7;
extern uint8_t boot_stage_flags;
extern uint8_t terminal_status_phase;
extern uint8_t service_limited_flag;
extern uint8_t service_msg_prev_code;
extern uint8_t service_msg_code;
extern uint8_t svc_fault_clear_due;
extern uint16_t sram_magic_marker_b;
extern uint8_t line_current_loss_tick_count;
extern union line_current_loss_cnt_u line_current_loss_cnt;
extern uint8_t pad_8beb[1];
extern uint8_t swipe_rx_enable_alt;
extern uint8_t ram_8be9;
extern uint8_t swipe_sensor_any;
extern uint8_t swipe_sensor_p40b1;
extern uint8_t card_cmd_enable_flag;
extern uint8_t swipe_rx_err_bits;
extern uint8_t swipe_event_count;
extern uint8_t swipe_rx_validate_flags;
extern uint8_t swipe_rx_fs_idx;
extern uint8_t swipe_rx_es_idx;
extern uint8_t swipe_es_retry_count;
extern uint8_t swipe_validate_flag_a;
extern uint8_t swipe_rx_dir_mode;
extern uint8_t swipe_dma_prev_count;
extern uint8_t swipe_rx_event_class;
extern uint8_t swipe_char_buf_fresh_flag;
extern uint8_t swipe_same_count_agree;
extern uint8_t * swipe_sample_rd_ptr;
extern uint8_t * swipe_char_wr_ptr;
extern uint8_t swipe_sample_buf[0xff];
extern uint8_t swipe_char_buf[0x28];
extern uint8_t card_digit_field_11[11];
extern uint8_t call_flags_8aa3;
extern uint8_t swipe_rx_status_code;
extern uint8_t dial_pack_state_8aa1;
extern uint8_t swipe_rx_enable;
extern uint8_t pad_8a9f[1];
extern union rx_9597_state_u rx_9597_state;
extern uint8_t dial_pack_flags_8a9c;
extern uint16_t swipe_track2_pack_word;
extern uint8_t line_sub;
extern uint8_t card_digits[0xa];
extern uint8_t card_type_probe[10];
extern uint8_t card_swipe_field_buf[0x14];
extern uint8_t call_card_digits_out[0x18];
extern uint8_t card_slot_aux_byte;
extern uint8_t ram_u8_8a57;
extern uint8_t card_trailing_digits_4[4];
extern union swipe_expiry_u swipe_expiry_word;
extern union card_bin_9590_u card_bin_8a4f;
extern union swipe_dma_phys_addr_acc_u swipe_dma_phys_addr_acc;
extern uint8_t call_flags_8a4a;
extern uint8_t call_line_rec_flag_8a49;
extern uint8_t call_line_rec_in_use;
extern uint8_t call_state;
extern uint8_t dial_digit_save_buf[0x34];
extern uint16_t dial_digit_save_head_ptr;
extern uint8_t call_digit_appended_flag;
extern uint8_t call_coin_route_pending;
extern uint8_t call_dial_digit_flag;
extern uint8_t coin_class_idx;
extern uint8_t * dial_digit_cursor;
extern uint8_t dial_digit_buf[0x34];
extern union route_scratch_a_u route_scratch_a;
extern uint8_t pad_899e[5];
extern uint8_t route_triple_a[3];
extern uint8_t call_dial_buf_saved_flag;
extern uint8_t dial_entry_sel_idx;
extern uint8_t ram_8998;
extern uint8_t * pin_copy_dst;
extern uint8_t * pin_copy_src;
extern uint8_t dial_valid_flag_8993;
extern uint8_t call_mode_busy_flag;
extern uint8_t call_open_count_a;
extern uint8_t cnt_8990;
extern uint8_t call_phase_valid_flags;
extern uint8_t ui_call_screen_tab_index;
extern uint8_t ui_call_screen_state;
extern int16_t tariff_cmd_npa;
extern int16_t tariff_cmd_index;
extern uint8_t call_msg_flags;
extern uint8_t call_flags_8987;
extern uint8_t call_mode_8986;
extern uint8_t call_mode_flags_8985;
extern uint8_t call_flags_a;
extern uint8_t call_kind;
extern uint8_t dial_match_entry_idx;
extern union route_list_u route_list;
extern uint8_t route_list_count;
extern union line_rec_cur_ptr_view line_rec_cur_ptr;

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "CALLBUFS.H"
#include "RAMTYPES.H"
#include "RAMVIEWS.H"

/* the map, in address order */
union line_rec_cur_ptr_view line_rec_cur_ptr;        /* 896F */
uint8_t route_list_count;                            /* 8971 */
union route_list_u route_list;                       /* 8972 */
uint8_t dial_match_entry_idx;                        /* 8982 */
uint8_t call_kind;                                   /* 8983 */
uint8_t call_flags_a;                                /* 8984 */
uint8_t call_mode_flags_8985;                        /* 8985 */
uint8_t call_mode_8986;                              /* 8986 */
uint8_t call_flags_8987;                             /* 8987 */
uint8_t call_msg_flags;                              /* 8988 */
int16_t tariff_cmd_index;                            /* 8989 */
int16_t tariff_cmd_npa;                              /* 898B */
uint8_t ui_call_screen_state;                        /* 898D */
uint8_t ui_call_screen_tab_index;                    /* 898E */
uint8_t call_phase_valid_flags;                      /* 898F */
uint8_t cnt_8990;                                    /* 8990 */
uint8_t call_open_count_a;                           /* 8991 */
uint8_t call_mode_busy_flag;                         /* 8992 */
uint8_t dial_valid_flag_8993;                        /* 8993 */
uint8_t * pin_copy_src;                              /* 8994 */
uint8_t * pin_copy_dst;                              /* 8996 */
uint8_t ram_8998;                                    /* 8998 */
uint8_t dial_entry_sel_idx;                          /* 8999 */
uint8_t call_dial_buf_saved_flag;                    /* 899A */
uint8_t route_triple_a[3];                           /* 899B */
uint8_t pad_899e[5];                                 /* 899E: unused RAM 899E-89A2 */
union route_scratch_a_u route_scratch_a;             /* 89A3 */
uint8_t dial_digit_buf[0x34];                        /* 89D7 */
uint8_t * dial_digit_cursor;                         /* 8A0B */
uint8_t coin_class_idx;                              /* 8A0D */
uint8_t call_dial_digit_flag;                        /* 8A0E */
uint8_t call_coin_route_pending;                     /* 8A0F */
uint8_t call_digit_appended_flag;                    /* 8A10 */
uint16_t dial_digit_save_head_ptr;                   /* 8A11 */
uint8_t dial_digit_save_buf[0x34];                   /* 8A13 */
uint8_t call_state;                                  /* 8A47 */
uint8_t call_line_rec_in_use;                        /* 8A48 */
uint8_t call_line_rec_flag_8a49;                     /* 8A49 */
uint8_t call_flags_8a4a;                             /* 8A4A */
union swipe_dma_phys_addr_acc_u swipe_dma_phys_addr_acc; /* 8A4B */
union card_bin_9590_u card_bin_8a4f;                 /* 8A4F */
union swipe_expiry_u swipe_expiry_word;              /* 8A51 */
uint8_t card_trailing_digits_4[4];                   /* 8A53 */
uint8_t ram_u8_8a57;                                 /* 8A57 */
uint8_t card_slot_aux_byte;                          /* 8A58 */
uint8_t call_card_digits_out[0x18];                  /* 8A59 */
uint8_t card_swipe_field_buf[0x14];                  /* 8A71 */
uint8_t card_type_probe[10];                         /* 8A85 */
uint8_t card_digits[0xa];                            /* 8A8F */
uint8_t line_sub;                                    /* 8A99 */
uint16_t swipe_track2_pack_word;                     /* 8A9A */
uint8_t dial_pack_flags_8a9c;                        /* 8A9C */
union rx_9597_state_u rx_9597_state;                 /* 8A9D */
uint8_t pad_8a9f[1];                                 /* 8A9F: unused RAM 8A9F-8A9F */
uint8_t swipe_rx_enable;                             /* 8AA0 */
uint8_t dial_pack_state_8aa1;                        /* 8AA1 */
uint8_t swipe_rx_status_code;                        /* 8AA2 */
uint8_t call_flags_8aa3;                             /* 8AA3 */
uint8_t card_digit_field_11[11];                     /* 8AA4  (MTR1 extent) */
uint8_t swipe_char_buf[0x28];                        /* 8AAF */
uint8_t swipe_sample_buf[0xff];                      /* 8AD7 */
uint8_t * swipe_char_wr_ptr;                         /* 8BD6 */
uint8_t * swipe_sample_rd_ptr;                       /* 8BD8 */
uint8_t swipe_same_count_agree;                      /* 8BDA */
uint8_t swipe_char_buf_fresh_flag;                   /* 8BDB */
uint8_t swipe_rx_event_class;                        /* 8BDC */
uint8_t swipe_dma_prev_count;                        /* 8BDD */
uint8_t swipe_rx_dir_mode;                           /* 8BDE */
uint8_t swipe_validate_flag_a;                       /* 8BDF */
uint8_t swipe_es_retry_count;                        /* 8BE0 */
uint8_t swipe_rx_es_idx;                             /* 8BE1 */
uint8_t swipe_rx_fs_idx;                             /* 8BE2 */
uint8_t swipe_rx_validate_flags;                     /* 8BE3 */
uint8_t swipe_event_count;                           /* 8BE4 */
uint8_t swipe_rx_err_bits;                           /* 8BE5 */
uint8_t card_cmd_enable_flag;                        /* 8BE6 */
uint8_t swipe_sensor_p40b1;                          /* 8BE7 */
uint8_t swipe_sensor_any;                            /* 8BE8 */
uint8_t ram_8be9;                                    /* 8BE9 */
uint8_t swipe_rx_enable_alt;                         /* 8BEA */
uint8_t pad_8beb[1];                                 /* 8BEB: unused RAM 8BEB-8BEB */
union line_current_loss_cnt_u line_current_loss_cnt; /* 8BEC */
uint8_t line_current_loss_tick_count;                /* 8BEE */
uint16_t sram_magic_marker_b;                        /* 8BEF */
uint8_t svc_fault_clear_due;                         /* 8BF1 */
uint8_t service_msg_code;                            /* 8BF2 */
uint8_t service_msg_prev_code;                       /* 8BF3 */
uint8_t service_limited_flag;                        /* 8BF4 */
uint8_t terminal_status_phase;                       /* 8BF5 */
uint8_t boot_stage_flags;                            /* 8BF6 */
uint8_t ncc_busy_flag_8bf7;                          /* 8BF7 */
uint16_t cfg_wb_off;                                 /* 8BF8 */
uint8_t cfg_wb_count;                                /* 8BFA */
