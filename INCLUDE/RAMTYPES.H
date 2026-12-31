/* RAMTYPES.H -- the record types of the RAM cells (the bodies GLOBALS.H once defined inside its declarations, and the
   record types of cells only a module declared), one definition each, so the RAM map units can name them too.  Written
   with the RAM map (see MODULES\RAM8000.C, RAMCnn.C, RAMAnn.ASM). */
#ifndef RAMTYPES_H
#define RAMTYPES_H
#include "TYPES.H"

union asci1_b03_tx_len_u { uint16_t w; struct { uint8_t lo, hi; } b; };   /* asci1_b03_tx_len */
union msg_record_buf_ptr_u { uint16_t w; uint8_t *p; };   /* msg_record_buf_ptr */
union asci1_b03_tx_count_u { uint16_t w; int16_t sw; struct { uint8_t lo, hi; } b; };   /* asci1_b03_tx_count */
union ncc_l2_flags_u { uint16_t w; struct { uint8_t lo, ncc_l2_status; } b; };   /* ncc_l2_flags */
union card_op_word_u { uint16_t w; uint8_t *card_op_data_8965; };   /* card_write_bit_index */
union ui_prompt_elapsed_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; };   /* ui_prompt_elapsed */
union call_charge_step_acc_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; };   /* call_charge_step_acc */
union l_902b_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; };   /* timer_now_adjust */
union pm_902f_u { uint16_t w; struct { uint8_t lo, hi; } b; };   /* pm_864a */
union craft_op_answer_flags_u { uint16_t w; struct { uint8_t lo, craft_op_status_flags; } b; };   /* craft_op_answer_flags */
union craft_install_param_u { uint16_t w; struct { uint8_t lo, hi; } b; };   /* craft_install_param */
union call_credit_snapshot_u { uint32_t l; struct { uint8_t b0, b1, b2, b3; } b; };   /* call_credit_snapshot */
union ui_prompt_elapsed_snapshot_u { uint32_t l; int32_t sl; struct { uint8_t b0, b1, b2, b3; } b; };   /* ui_prompt_elapsed_snapshot */
union msg_table_out_ptr_u { uint16_t w; uint8_t *p; };   /* msg_table_out_ptr */
union aux_dev_91a0_u { uint16_t w; uint8_t *p; };   /* aux_dev_8743 */
union ncc_call_req_cur_u { uint16_t w; struct { uint8_t lo, hi; } b; };   /* ncc_call_req_cur */
union pm_9297_u { uint16_t w; struct { uint8_t lo, hi; } b; };   /* pm_87e4 */
union carrier_code_nibbles_u { uint16_t w; struct { uint8_t lo, call_dial_marker_byte; } b; };   /* carrier_code_nibbles */
union route_list_u { uint8_t raw[0x10]; uint8_t a0[8][2]; };   /* route_list */
union swipe_dma_phys_addr_acc_u { uint32_t v; struct { uint8_t raw_0[1]; uint8_t swipe_dma_cbr_lo_shifted; uint8_t swipe_dma_cbr_hi_shifted; uint8_t raw_3[1]; } m; };   /* swipe_dma_phys_addr_acc */
union swipe_expiry_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_a; } b; };   /* swipe_expiry_word */
union card_bin_9590_u { uint16_t w; struct { uint8_t lo, swipe_session_rec_byte_b; } b; uint8_t raw[2]; };   /* card_bin_8a4f */
union rx_9597_state_u { uint16_t w; struct { uint8_t lo, hi; } b; };   /* rx_9597_state */
union line_current_loss_cnt_u { uint16_t w; struct { uint8_t lo, hi; } b; };   /* line_current_loss_cnt */
union b_97e2_u { uint16_t w; struct { uint8_t lo, tariff_cmd_flags_byte; } b; };   /* tariff_cmd_code_cur */
union term_fault_word_a_u { uint16_t w; struct { uint8_t lo, craft_oos_flags; } b; };   /* term_fault_word_a */
union term_fault_word_b_u { uint16_t w; struct { uint8_t lo, craft_change_flags; } b; };   /* term_fault_word_b */
union ui_cardslot_flags_u { uint16_t w; struct { uint8_t lo, ncc_call_req_flags; } b; };   /* ui_cardslot_flags */
union ncc_dla_state_flags_u { uint16_t w; struct { uint8_t lo, craft_call_mode_flags; } b; uint8_t term_aux_a; };   /* ncc_dla_state_flags */
union ram_9872_u { uint32_t l; struct { uint16_t lo, hi; } w; };   /* prov_checksum_shadow */
union ledger_aaca_u { uint16_t w; struct { uint8_t lo, hi; } b; struct { uint8_t raw_0; union ledger_aacb_u { uint16_t w; struct { uint8_t lo, hi; } b; } ledger_aacb; } v1; };   /* ledger_df24 */
union rec_b2d2_hdr_u { uint16_t w; uint8_t *p; };   /* rec_b2d2_hdr */
union call_stats_record_ptr_u { uint16_t w; uint8_t *p; };   /* call_stats_record_ptr */
union rec_b2d6_hdr_u { uint16_t w; uint8_t *p; };   /* call_rec_ptr_e970 */
union rec_b2d8_hdr_u { uint16_t w; uint8_t *p; };   /* call_rec_ptr_e972 */
union dla_handoff_pending_b_u { uint16_t w; struct { uint8_t lo, modem_variant_flags; } b; };   /* dla_handoff_pending_b */
union dl_schedule_timer_arg_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; };   /* dl_schedule_timer_arg */
union timer_now_u { uint32_t l; int32_t sl; struct { uint16_t lo, hi; } w; struct { uint8_t b0, b1, b2, b3; } b; uint8_t raw[4]; };   /* timer_now */
union ring_flags_u { uint16_t w; struct { uint8_t lo, craft_error_flags; } b; };   /* ring_flags */
union nvram_time_window_ref_u { uint32_t l; struct { uint16_t lo, hi; } w; };   /* nvram_time_window_ref */
union rx_wr_u { uint16_t w; uint8_t *p; };   /* rx_wr */
union rx_rd_u { uint16_t w; uint8_t *p; };   /* rx_rd */
union apdu_u32_lo_u { uint32_t l; struct { uint16_t lo, hi; } w; };   /* apdu_u32_lo */
struct rent { uint8_t idx; uint16_t crc; uint8_t data[1]; };   /* moved from the module that defined it */

struct amount_fmt { char sym[5]; uint8_t width; uint8_t decimals; uint8_t flags; };   /* moved from the module that defined it */
struct card_val_cell { uint16_t w; uint8_t b; };   /* moved from the module that defined it */
struct dial_entry { uint8_t flags; uint8_t b1; uint8_t mode_sel; uint8_t len; uint8_t digits[13]; };   /* moved from the module that defined it */
struct index_image_s { uint8_t cksum; uint8_t tag; uint8_t stamp[6]; uint8_t rsv_8[6]; struct { uint8_t cls; uint8_t body[0x3a]; } rec[12]; };   /* moved from the module that defined it */
struct rat_ent { int16_t a; int16_t b; int16_t c; };   /* moved from the module that defined it */
struct tpl { uint8_t flags; uint16_t state; uint8_t cmd; struct tpl_ent s[2]; };   /* moved from the module that defined it */

#endif
