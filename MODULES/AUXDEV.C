/* AUXDEV.C -- MTR1 (PBAXS05) window 3, 69B8h-7C1Ch (module runs on to 7CA6h, see below): auxiliary device
 * state/option flags, ready/bit tests, number capture buffers and the call-state event task (23h).
 * 2.11 counterpart: AUXDEV.C (same function order).  MTR1 differences: the aux-device control lines are port 0x40
 * bit7 / port 0x42 bit5 (2.11: latch 0x43 bits 6/7) and the "bit4" line is port 0x42 bit4, all written through
 * io_port_store_byte; the input sample reads port 0x42 bit1 via port_in; three capture buffers (2.11 four);
 * message ids 66h/67h/69h/6Ah (2.11 48h/49h/4Ah/4Bh); call-class rows are 20h bytes (call_class_rows).
 * NB: the module does not end at 7C1Ch -- 6F77h calls the slotless card_num_post_dial_digits (7C7Fh) near, so
 * aux_dev_ctrl_lines_clear (7C1Dh), aux_dev_ctrl_lines_set (7C4Eh) and card_num_post_dial_digits (7C7Fh) belong
 * here too (appended at tree assembly; declared below).
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "AUXDEV.H"
#include "BUFRING.H"
#include "CALCLTBL.H"
#include "CALPOST.H"
#include "CALRTINI.H"
#include "CALSTATE.H"
#include "CALTYPE.H"
#include "FARWRB24.H"
#include "KSCHED.H"
#include "KTIME.H"
#include "LRCSTATE.H"
#include "CARDSESS.H"
#include "PERLINK.H"
#include "SWPTRK2.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "UISTATE.H"
#include "VFDDRV.H"
/* prototypes from DIAVALID.H, DIGBUF.H, HEAPTONE.H, KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_byte6(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */

#include "DIANUM.H"
#include "CALREC.H"
#include "DIAVALID.H"
#include "PERTXQ.H"
#include <STRING.H>   /* memcpy, memset, strlen, strncat: library calls */

/* MTR1: the call-state event task is 23h (2.11 TASK_CALL_STATE_EVENT = 26h) */

/* ---- RAM this module uses that GLOBALS.H (2.11 layout) does not carry (MTR1 cells) ---- */
/* the 17-byte dial entries (as PERTXQ.C) */

extern struct dial_entry dial_entries[10];        /* e195 */

/* ---- functions this module calls ---- */

extern void call_tone_state_b_set_flag(uint8_t *p);
extern void cur_tcb_clear_all_flags6(uint16_t task);
extern void task_clear_byte6(uint16_t a, uint16_t b);
extern void task_clear_flags4_locked(uint16_t task, uint16_t bits);
extern void task_clear_flags_lo4(uint16_t task, uint16_t bits);
extern void task_flags_mask_sig_wrap(uint8_t a);
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);
extern void task_set_flags_cur(uint16_t a, uint16_t b);
extern void __ei_keep(void);

/* ---- functions defined in this module ---- */
void aux_dev_state_init(void);
uint8_t ui_dial_flag0_test(void);
uint8_t ui_dial_flag1_test(void);
uint8_t ui_dial_flag2_test(void);
uint8_t ui_dial_flag012_test(void);
uint8_t aux_dev_gate_not_mode1_sub9(void);
void aux_dev_sample_input_bit2(void);
uint8_t aux_dev_port40_bit7_test(void);
void aux_dev_latch43_reset(void);
void aux_dev_reset_list(void);
uint8_t aux_dev_mode_not3_test(void);
void aux_dev_ctrl_enable_signal(void);
void call_timer_start_task_26(void);
void aux_dev_shutdown_clear_bufs(void);
void call_aux_rdy_far_b24_codes(void);
void call_aux_display_update(void);
void call_display_msg_48(void);
void call_display_msg_4b_dcond(void);
void call_display_msg_4b_variant(void);
void opt0_latched_set_if_on(void);
void opt_flag_set_bit7_cond(void);
void call_task26_tmr_or_cleanup(void);
uint8_t call_task26_byte6_cleanup(void);
uint8_t call_enter_state3_943f_bit1(void);
void aux_dev_buffers_reinit(void);
void aux_dev_capture_rearm(void);
void aux_dev_nums_to_dial_buf(void);
void aux_dev_number_to_card_buf(void);
void aux_dev_num_card_bufs_cls(void);
void aux_dev_num_append_dial_rec(void);
void dial_buf_format_and_stage_rec(void);
void cdr_num_done_enter_state_b(void);
void hw_port42_set_bit4(void);
void hw_port42_clear_bit4(void);
void call_star_a_key_message(uint8_t key);
void aux_dev_number_snapshot(void);
uint8_t call_aux_count(void);
uint16_t call_state_event_handler_large(void);
uint8_t aux_dev_hw_status_pack(void);
void aux_dev_ctrl_lines_enable(void);
void aux_dev_ctrl_lines_clear(void);
void aux_dev_ctrl_lines_set(void);
void card_num_post_dial_digits(void);

void aux_dev_state_init(void)
{
    call_event_hold_flag = 0;
    call_dial_stage_flags = 0;
    ui_dial_flags = 0;
    call_aux_stage = 0;
    aux_dev_capture_active_flag = 0;
    dtmf_poll_a_pending = 0;
    aux_dev_latch43_reset();
    task_evt_clear_locked(TASK_CALL_STATE_EVENT);
    cur_tcb_clear_all_flags6(TASK_CALL_STATE_EVENT);
    task_clear_flags_lo4(TASK_CALL_STATE_EVENT, 0x0f);
    task_block(TASK_CALL_STATE_EVENT);
    hw_port42_clear_bit4();
}

uint8_t ui_dial_flag0_test(void)
{
    return (ui_dial_flags & 0x0001) ? 1 : 0;
}

uint8_t ui_dial_flag1_test(void) { if (ui_dial_flags & 2) return 1; return 0; }

uint8_t ui_dial_flag2_test(void) { if (ui_dial_flags & 4) return 1; return 0; }

uint8_t ui_dial_flag012_test(void) { if (ui_dial_flag0_test() && ui_dial_flag1_test() && ui_dial_flag2_test()) return 1; return 0; }

uint8_t aux_dev_gate_not_mode1_sub9(void)
{
    uint8_t r = 1;
    if (call_phase == 1 && line_sub == 9 && (call_flags_8aa3 & 4))
        r = 0;
    return r;
}

/* MTR1: flag bit2 follows input port 0x42 bit1 (active low); 2.11 sampled port 0x40 bit7 */
void aux_dev_sample_input_bit2(void)
{
    uint8_t v;
    if (call_event_hold_flag == 0) {
        ui_dial_flags &= 0xfffb;
        v = port_in(0x42);
        if (!(v & 2))
            ui_dial_flags |= 4;
    }
}

/* MTR1: no caller in the ROM; the 2.11 input sample (port 0x40 bit7) kept as its own test */
uint8_t aux_dev_port40_bit7_test(void)
{
    return (port_in(0x40) & 0x80) ? 1 : 0;
}

void aux_dev_latch43_reset(void)
{
    aux_dev_ctrl_lines_set();
    aux_dev_capture_active_flag = 0;
    dtmf_poll_a_pending = 0;
    ui_dial_flags &= 0xfffd;
}

void aux_dev_reset_list(void)
{
    periph_phase_request_push(7);
    if (aux_dev_mode_not3_test() == 0) {
        periph_phase_request_push(4);
        ui_event_handler(4, 0);
    } else {
        call_aux_stage = 1;
        aux_dev_ctrl_enable_signal();
        if (periph_txq_option_flags & 2)
            periph_txq_put_char(0x27);
        task_or_byte6(TASK_CALL_STATE_EVENT, 1);
        call_display_toggle_flag = 0;
    }
    memset(call_key_buf, 0, 0x1f);
    call_key_buf_wr_ptr = call_key_buf;
    call_event_phase = 0;
    call_event_hold_flag = 0;
}

uint8_t aux_dev_mode_not3_test(void)
{
    uint8_t r = 1;
    if (call_phase == 3)
        r = 0;
    return r;
}

/* 2.11 hw_latch43_set_bit6_w39b */
void aux_dev_ctrl_enable_signal(void)
{
    irq_disable();
    aux_dev_ctrl_lines_enable();
    __ei_keep();
    ui_dial_flags |= 2;
    task_flags_mask_sig_wrap(TASK_CALL_STATE_EVENT);
}

void call_timer_start_task_26(void)
{
    if (call_phase == 0x10 && !(ui_prompt_mode_flags & 0x30)) {
        task_set_flags(TASK_CALL_STATE_EVENT, 1, 0x32);
    } else if (call_task26_timer_units != 0) {
        task_set_flags(TASK_CALL_STATE_EVENT, 1, (int)call_task26_timer_units * 0x64);
    } else {
        task_set_flags(TASK_CALL_STATE_EVENT, 1, 0x5dc);
    }
}

void aux_dev_shutdown_clear_bufs(void)
{
    if (ui_dial_flag0_test() == 0)
        return;
    hw_port42_clear_bit4();
    task_clear_flags4_locked(TASK_UI_CALL_INPUT, 8);
    task_evt_clear_locked(TASK_CALL_STATE_EVENT);
    task_clear_flags_lo4(TASK_CALL_STATE_EVENT, 0x0f);
    aux_dev_latch43_reset();
    if (call_state < 0x0d)
        call_mode_8986 = (uint8_t)((call_mode_8986 & 0xf0) | 0x02);
}

void call_aux_rdy_far_b24_codes(void)
{
    if (ui_dial_flag012_test()) {
        switch (craft_session_active) {
        case 0:
            periph_txq_put_char(0x2a); periph_txq_put_char(0x29); periph_txq_put_char(0x27);
            break;
        case 1:
            periph_txq_put_char(0x2b); periph_txq_put_char(0x28); periph_txq_put_char(0x27);
            break;
        }
    }
    ui_dial_flag012_test();
}

void call_aux_display_update(void)
{
    if (((int16_t)call_aux_stage) == 1) {
        call_display_msg_48();
        return;
    }
    if (((int16_t)call_aux_stage) != 5)
        return;
    if (ui_dial_flag1_test() == 0)
        return;
    switch (call_phase) {
    case 1:
    case 2:
    case 3:
        call_display_msg_4b_dcond();
        break;
    case 0x10:
        if ((ui_prompt_mode_flags & 0x30) || ui_prompt_mode_flags == 0) {
            call_display_msg_4b_dcond();
        } else {
            if ((ui_dial_flags & 0x20) && lrec_flag_8125 == 0)
                return;
            call_display_msg_4b_variant();
        }
        break;
    }
}

void call_display_msg_48(void) { ui_state_set_ex(0x66, 0); }

void call_display_msg_4b_dcond(void)
{
    switch (craft_session_active) {
    case 0:
        ui_state_set_ex(0x6a, 0);
        break;
    case 1:
        if (!ui_dial_flag2_test())
            ui_state_set_ex(0x67, 0);
        else
            ui_state_set_ex(0x69, 0);
        break;
    }
}

void call_display_msg_4b_variant(void)
{
    switch (craft_session_active) {
    case 0:
        display_text_line_from_tbl(1, 0x6a);
        break;
    case 1:
        if (!ui_dial_flag2_test())
            display_text_line_from_tbl(1, 0x67);
        else
            display_text_line_from_tbl(1, 0x69);
        break;
    }
}

void opt0_latched_set_if_on(void)
{
    if (ui_dial_flag0_test())
        opt0_latched_flag = 1;
}

void opt_flag_set_bit7_cond(void)
{
    if (ui_dial_flag0_test())
        cdr_accum_state_flags |= 0x80;
}

void call_task26_tmr_or_cleanup(void)
{
    if (ui_dial_flag0_test() && aux_dev_gate_not_mode1_sub9() && ui_dial_flag2_test())
        call_timer_start_task_26();
    else
        call_task26_byte6_cleanup();
}

uint8_t call_task26_byte6_cleanup(void)
{
    uint8_t r = 0;
    if (ui_dial_flag0_test() && (!aux_dev_gate_not_mode1_sub9() || !ui_dial_flag2_test())) {
        call_route_hdr.call_state_9445 = 0x0b;
        call_mode_8986 = 0x0b;
        ui_event_handler(4, 0);
        r = 1;
    } else {
        task_or_byte6(TASK_CALL_STATE_EVENT, 4);
    }
    return r;
}

uint8_t call_enter_state3_943f_bit1(void)
{
    uint8_t r = 1;
    if (call_class_a.w4 & 2) {
        call_route_hdr.call_state_9445 = 0x0b;
        call_mode_8986 = 0x0b;
        task_signal(TASK_UI_CALL_SCREEN, 0x10);
        ui_event_handler(0x11, 0);
        call_state = 3;
        r = 0;
    }
    return r;
}

void aux_dev_buffers_reinit(void)
{
    aux_dev_capture_threshold_b = aux_dev_threshold_b_cfg;
    aux_dev_capture_threshold_a = aux_dev_threshold_a_cfg;
    aux_dev_capture_armed_flag = 1;
    aux_dev_capture_phase = 0;
    aux_dev_capture_tick_count = 0;
    memset(aux_dev_dtmf_buf_d, 0, 1);
    memset(aux_dev_dtmf_buf_c, 0, 1);
    memset(aux_dev_dtmf_buf_b, 0, 1);
    ui_dial_flags |= 0x1000;
    aux_dev_dtmf_wr_ptr_c = aux_dev_dtmf_buf_d;
    aux_dev_8743.p = aux_dev_dtmf_buf_c;
    aux_dev_dtmf_wr_ptr_b = aux_dev_dtmf_buf_b;
    aux_dev_digit_count = 0;
    /* chain-assign shares one ld hl,64; stores right-to-left (len_b first) == ROM */
    aux_dev_number_len_c = aux_dev_number_len_b = 0x64;
    aux_dev_capture_active_flag = 1;
}

void aux_dev_capture_rearm(void)
{
    if (ui_dial_flag1_test() == 0)
        return;
    if (ui_dial_flags & 0x2000) {
        if (strlen(aux_dev_dtmf_buf_b) != 0)
            return;
        if (aux_dev_capture_threshold_a == 0)
            return;
    }
    ui_dial_flags &= (uint16_t)~0x0040;
    aux_dev_capture_armed_flag = 1;
    aux_dev_capture_phase = 0;
    aux_dev_capture_tick_count = 0;
    memset(dial_digit_save_buf, 0, 1);
    aux_dev_8743.p = dial_digit_save_buf;
    aux_dev_digit_count = 0;
    dtmf_poll_a_pending = 1;
}

void aux_dev_nums_to_dial_buf(void)
{
    int16_t n = 0;
    uint16_t len = 0;
    uint8_t i;

    if (ui_dial_flag1_test() && !(ui_dial_flags & 0x0800) && !call_coin_route_pending) {
        ui_dial_flags |= 0x0800;
        if (dial_pack_state_8aa1 == 0) {
            if (!card_sess_flag1_test())
                swipe_bufs_init();
        }
        aux_dev_number_to_card_buf();
        aux_dev_num_card_bufs_cls();
        if (dial_pack_state_8aa1 == 0) {
            if (!card_sess_flag1_test())
                card_num_post_dial_digits();
        }
        if (!(ui_dial_flags & 0x2000) && (ui_dial_flags & 0x0200) && dial_pack_state_8aa1 == 0 && !card_sess_flag1_test()) {
            if (strlen(aux_dev_dtmf_buf_c)) {
                n = aux_dev_number_len_c * 20 / 2000;
                len = strlen(dial_class_entry_buf);
                for (i = 0; i <= n; i++)
                    dial_class_entry_buf[i + len] = 0x0d;
                strncat(dial_class_entry_buf, aux_dev_dtmf_buf_c, 0x16);
            }
            if (strlen(aux_dev_dtmf_buf_b)) {
                n = aux_dev_number_len_b * 20 / 2000;
                len = strlen(dial_class_entry_buf);
                for (i = 0; i <= n; i++)
                    dial_class_entry_buf[i + len] = 0x0d;
                strncat(dial_class_entry_buf, aux_dev_dtmf_buf_b, 0x16);
            }
        }
    }
}

void aux_dev_number_to_card_buf(void)
{
    if (ui_dial_flag1_test() == 0)
        return;
    if ((call_class_a.type & 0x0f) != 8)
        return;
    if (dial_pack_state_8aa1 != 0)
        return;
    if (card_sess_flag1_test() != 0)
        return;
    if (strlen(aux_dev_dtmf_buf_c) != 0) {
        memset(call_card_digits_out, 0, 1);
        strncat(call_card_digits_out, aux_dev_dtmf_buf_c, 0x16);
        ui_dial_flags |= 0x2000;
    }
}

void aux_dev_num_card_bufs_cls(void)
{
    if (ui_dial_flag1_test() == 0)
        return;
    if (!(call_class_a.flags & 0x80))
        return;
    if (dial_pack_state_8aa1 != 0)
        return;
    if (card_sess_flag1_test() != 0)
        return;
    if (strlen(aux_dev_dtmf_buf_c) != 0) {
        call_mode_sel_code = dial_entries[dial_entry_sel_idx].mode_sel;
        call_class_table_lookup(call_mode_sel_code);
        ui_dial_flags |= 0x2000;
        if (call_class_rows[call_mode_arg_8951][0x1b] & 0x40) {
            memset(call_card_digits_out, 0, 1);
            strncat(call_card_digits_out, aux_dev_dtmf_buf_c, 0x16);
        } else {
            memset(dial_digit_save_buf, 0, 0x34);
            strncat(dial_digit_save_buf, aux_dev_dtmf_buf_c, 0x16);
        }
    }
    if (strlen(aux_dev_dtmf_buf_b) != 0) {
        if (call_class_rows[call_mode_arg_8951][0x1b] & 0x40) {
            memset(dial_digit_save_buf, 0, 0x34);
            strncat(dial_digit_save_buf, aux_dev_dtmf_buf_b, 0x16);
        } else {
            memset(call_card_digits_out, 0, 1);
            strncat(call_card_digits_out, aux_dev_dtmf_buf_b, 0x16);
        }
    }
}

void aux_dev_num_append_dial_rec(void)
{
    if (!ui_dial_flag1_test())
        return;
    if (!(ui_dial_flags & 0x2000))
        return;
    if ((call_class_rows[call_mode_arg_8951][0x1b] & 0x40) && strlen(aux_dev_dtmf_buf_b)) {
        call_route_buffers_init();
        strncat(dial_digit_buf, aux_dev_dtmf_buf_b, 0x16);
        dial_buf_format_and_stage_rec();
    } else if (!(call_class_rows[call_mode_arg_8951][0x1b] & 0x40) && strlen(aux_dev_dtmf_buf_c)) {
        call_route_buffers_init();
        strncat(dial_digit_buf, aux_dev_dtmf_buf_c, 0x16);
        dial_buf_format_and_stage_rec();
    }
}

void dial_buf_format_and_stage_rec(void)
{
    call_dial_buf_saved_flag = 0;
    call_dial_digit_append(0x10, dial_digit_buf);
    call_dial_digit_flag = 0;
    call_type_code_resolve_pub();
    memcpy(dial_digit_save_buf, dial_digit_buf, 0x34);
}

/* MTR1: no call_flags_a check, no alt-dial entry and no result (2.11 returns 1/0) */
void cdr_num_done_enter_state_b(void)
{
    aux_dev_number_to_card_buf();
    if (ui_dial_flag1_test() && (ui_dial_flags & 0x2000) && dial_pack_state_8aa1 == 0) {
        task_signal(TASK_CALL_STATE_EVENT, 0x10);
        call_flags_8987 |= 0x10;
        dial_valid_flag_8993 = 8;
        call_state = 0x0b;
    }
}

/* 2.11 hw_latch43_set_bit4 / hw_latch43_clear_bit4 (latch 0x43 bit4 under di/ei) */
void hw_port42_set_bit4(void)
{
    ctrl42_out_shadow |= 0x10;
    io_port_store_byte(0x42, ctrl42_out_shadow);
}

void hw_port42_clear_bit4(void)
{
    ctrl42_out_shadow &= (uint8_t)~0x10;
    io_port_store_byte(0x42, ctrl42_out_shadow);
}

void call_star_a_key_message(uint8_t key)
{
    switch (key) {
    case 0x2a:
        if (call_display_toggle_flag == 0) {
            ui_state_set_ex(0x2a, 5);
            call_display_toggle_flag = 1;
        }
        break;
    case 0x41:
        if (call_display_toggle_flag != 0) {
            ui_state_set_ex(0x41, 0x0f);
            call_display_toggle_flag = 0;
        }
        break;
    }
    call_aux_display_update();
}

void aux_dev_number_snapshot(void)
{
    uint8_t n = 0;
    aux_dev_number_to_card_buf();
    if (ui_dial_flags & 0x2000) {
        memcpy(aux_dev_number_copy, aux_dev_dtmf_buf_c, 0x16);
        n = (uint8_t)strlen(aux_dev_number_copy);
        aux_dev_number_copy[n] = 0;
    }
}

uint8_t call_aux_count(void)
{
    uint8_t r = 0;
    aux_dev_vote_samples++;
    if (!ui_dial_flag2_test())
        aux_dev_vote_bit2_clear++;
    if (aux_dev_vote_samples == 1 && aux_dev_vote_bit2_clear == 0)
        r = 1;
    if (aux_dev_vote_samples > 1) {
        if (aux_dev_vote_samples == 2) {
            if (aux_dev_vote_bit2_clear != 2)
                r = 1;
        } else if (aux_dev_vote_samples == 3)
            r = 1;
    }
    if (r) {
        aux_dev_vote_samples = 0;
        aux_dev_vote_bit2_clear = 0;
    }
    return r;
}

uint16_t call_state_event_handler_large(void)
{
    aux_dev_sample_input_bit2();
    if (event_grp23.w & 0x02) {
        context_push(TASK_UI_CALL_SCREEN, 1, 0);
        dialstr_stack_top_check(0x30, aux_dev_dtmf_wr_ptr_c);
    }
    if (event_grp23.w & 0x04) {
        aux_dev_capture_armed_flag = 0;
        hw_port42_clear_bit4();
        if (!(ui_dial_flags & 0x0400)) {
            ui_dial_flags |= 0x0400;
            call_route_buffers_init();
            dialstr_stack_top_check(0x10, aux_dev_dtmf_wr_ptr_c);
        }
    }
    if (event_grp0.b.ctl_events & 1) {
        call_aux_stage = 5;
        call_aux_display_update();
        task_clear_flags(TASK_CALL_STATE_EVENT, 1);
        task_clear_flags(TASK_CALL_STATE_EVENT, 2);
        call_acct_poll_count = 0;
    }
    if (event_grp0.b.ctl_events & 2) {
        if (call_aux_count() && !ui_dial_flag2_test() && ui_dial_flag1_test() && ((int16_t)call_aux_stage) > 3 && ((int16_t)call_aux_stage) < 5 && craft_session_active == 1) {
            aux_dev_shutdown_clear_bufs();
            ui_event_handler(4, 0);
            call_state_post_disp();
            task_evt_clear_locked(TASK_CALL_TONE);
            task_clear_flags(TASK_CALL_TONE, 1);
            task_clear_flags(TASK_CALL_TONE, 3);
            task_clear_flags(TASK_CALL_TONE, 4);
            timer_cancel(TASK_CALL_TONE, 0x20, 0xc000);
        } else
            task_set_flags_cur(2, 0x0a);
    }
    if (event_grp23.w & 0x10) {
        if (call_event_phase == 0) {
            uint8_t st;
            st = aux_dev_hw_status_pack();
            if ((st & 1) && (st & 4) && call_state == 0x0d) {
                memset(dial_digit_buf, 0, 0x1e);
                memcpy(dial_digit_buf, call_key_buf, 0x1e);
                memset(call_key_buf, 0, 0x1f);
                call_key_buf_wr_ptr = call_key_buf;
                call_tone_state_b_set_flag(dial_digit_buf);
                task_or_byte6(TASK_CALL_STATE_EVENT, 4);
                call_event_phase = 2;
            } else {
                call_event_hold_flag = 1;
                task_signal(TASK_RELAY_SEQ_B, 1);
                task_or_byte6(TASK_CALL_STATE_EVENT, 2);
                call_event_phase = 1;
            }
        }
        if (call_state == 0x0d)
            task_set_flags_cur(4, 0x96);
    }
    if (event_grp0.b.ctl_events & 8) {
        if (call_event_phase == 0) {
            if (call_key_buf_wr_ptr != call_key_buf) {
                memset(dial_digit_buf, 0, 0x1e);
                memcpy(dial_digit_buf, call_key_buf, 0x1e);
                memset(call_key_buf, 0, 0x1f);
                call_key_buf_wr_ptr = call_key_buf;
                call_tone_state_b_set_flag(dial_digit_buf);
                task_or_byte6(TASK_CALL_STATE_EVENT, 4);
                call_event_phase = 2;
            } else {
                call_event_hold_flag = 1;
                task_signal(TASK_RELAY_SEQ_C, 1);
                task_or_byte6(TASK_CALL_STATE_EVENT, 2);
                call_event_phase = 3;
            }
        } else {
            task_set_flags_cur(4, 0x0a);
            return 0;
        }
    }
    switch (call_event_phase) {
    case 0:
        break;
    case 1:
        if (event_grp0.b.line_call_status_flags & 2) {
            task_clear_byte6(TASK_CALL_STATE_EVENT, 2);
            if (call_state != 0x0d) {
                provision_param_f92f = ledger_df24.b.lo;
                tone_param_f92e = ledger_df24.v1.ledger_aacb.b.lo;
                if (call_dial_stage_flags & 4) {
                    if (call_flags_a & 4)
                        call_tone_state_b_set_flag(dial_class_entry_copy);
                    else
                        call_tone_state_b_set_flag(dial_digit_save_buf);
                } else
                    call_tone_state_b_set_flag(call_card_digits_out);
            } else {
                task_set_flags(TASK_CALL_INPUT_FLAGS, 1, 0x1e);
                memset(dial_digit_buf, 0, 0x1e);
                memcpy(dial_digit_buf, call_key_buf, 0x1e);
                memset(call_key_buf, 0, 0x1f);
                call_key_buf_wr_ptr = call_key_buf;
                call_tone_state_b_set_flag(dial_digit_buf);
            }
            task_or_byte6(TASK_CALL_STATE_EVENT, 4);
            call_event_phase = 2;
        }
        break;
    case 2:
        if (event_grp0.b.line_call_status_flags & 4) {
            task_clear_byte6(TASK_CALL_STATE_EVENT, 4);
            if (call_key_buf_wr_ptr != call_key_buf && call_state == 0x0d) {
                memset(dial_digit_buf, 0, 0x1e);
                memcpy(dial_digit_buf, call_key_buf, 0x1e);
                memset(call_key_buf, 0, 0x1f);
                call_key_buf_wr_ptr = call_key_buf;
                call_tone_state_b_set_flag(dial_digit_buf);
                task_or_byte6(TASK_CALL_STATE_EVENT, 4);
                call_event_phase = 2;
            } else if (call_state != 0x0d) {
                call_event_hold_flag = 1;
                task_signal(TASK_RELAY_SEQ_C, 1);
                task_or_byte6(TASK_CALL_STATE_EVENT, 2);
                call_event_phase = 3;
            } else
                call_event_phase = 0;
        }
        break;
    case 3:
        if (event_grp0.b.line_call_status_flags & 2) {
            if (call_state == 0x0d)
                task_set_flags(TASK_CALL_INPUT_FLAGS, 1, 0x1e);
            task_clear_byte6(TASK_CALL_STATE_EVENT, 2);
            call_event_phase = 0;
            if (call_state != 0x0d) {
                task_set_flags(TASK_CALL_STATE, 3, 0x0e);
                task_set_flags(TASK_CALL_INPUT_FLAGS, 1, 0x1e);
            }
        }
        break;
    }
    if (event_grp0.b.line_call_status_flags & 1) {
        switch (((int16_t)call_aux_stage)) {
        case 1:
            if (!ui_dial_flag2_test())
                call_aux_display_update();
            task_set_flags(TASK_UI_CALL_SCREEN, 4, call_aux_task10_arg);
            call_aux_stage = 2;
            hw_port42_set_bit4();
            periph_txq_put_char(0x2d);
            task_set_flags_cur(3, 0x0a);
            if (!aux_dev_mode_not3_test()) {
                periph_phase_request_push(4);
                ui_event_handler(4, 0);
            }
            break;
        case 2:
            if (ui_dial_flag2_test()) {
                if (!aux_dev_capture_active_flag) {
                    vfd_clear_screen();
                    call_aux_stage = 4;
                    aux_dev_buffers_reinit();
                    ui_msg_request_4_a0_wrapper();
                }
            }
            if (!aux_dev_gate_not_mode1_sub9()) {
                call_aux_stage = 0;
                call_route_hdr.call_state_9445 = 0x0b;
                call_mode_8986 = 0x0b;
                ui_event_handler(4, 0);
            }
            break;
        case 3:
            ui_state_post_notify(0x0b, 0, 0x1f4);
            call_aux_stage = 4;
            break;
        case 4:
            if (call_state == 3)
                aux_dev_shutdown_clear_bufs();
            break;
        case 5:
            if (!ui_dial_flag2_test())
                call_aux_display_update();
            if (call_phase == 0x10) {
                if (ui_dial_flag1_test())
                    call_aux_display_update();
            }
            break;
        }
        if ((!ui_dial_flag2_test() || !ui_dial_flag1_test() || ((int16_t)call_aux_stage) < 5) && craft_session_active == 0) {
            aux_dev_shutdown_clear_bufs();
            call_event_dispatch_switch(0);
        }
    }
    if (event_grp0.b.line_call_status_flags & 4) {
        task_set_flags_cur(2, 0x0a);
        aux_dev_vote_samples = 0;
        aux_dev_vote_bit2_clear = 0;
    }
    if (event_grp23.w & 1) {
        if (!(ui_prompt_mode_flags & 0x30)) {
            if (ui_dial_flag012_test())
                call_aux_display_update();
        }
    }
    if (event_grp23.w & 8) {
        call_dial_buf_saved_flag = 0;
        call_dial_digit_append(0x10, dial_digit_save_buf);
        task_clear_flags(TASK_CALL_STATE, 1);
        call_dial_digit_flag = 0;
        call_type_code_resolve_pub();
        task_set_flags(TASK_CALL_STATE, 3, 0x1f4);
        call_state = 0x0d;
    }
    if (event_grp0.b.ctl_events & 4) {
        if (((int16_t)call_aux_stage) == 2) {
            if (ui_dial_flag2_test()) {
                if (!aux_dev_capture_active_flag) {
                    vfd_clear_screen();
                    call_aux_stage = 4;
                    aux_dev_buffers_reinit();
                    ui_msg_request_4_a0_wrapper();
                }
            } else
                task_set_flags_cur(3, 0x0a);
        } else
            aux_dev_capture_rearm();
    }
    return 0;
}

/* MTR1: the two control lines are port 0x40 bit7 and port 0x42 bit5 (2.11 latch 0x43 bits 6/7); the line tests
   are written as masks with the complement (x & ~bit), as the ROM tests them */
uint8_t aux_dev_hw_status_pack(void)
{
    uint8_t r = 0;
    if (port40_out_shadow & 1) r |= 1; else r &= 0xfe;
    if (port40_out_shadow & 2) r |= 2; else r &= 0xfd;
    if (port40_out_shadow & 4) r |= 4; else r &= 0xfb;
    if ((ctrl40_out_shadow & ~0x80) && (ctrl42_out_shadow & ~0x20)) {
        r |= 8; r &= 0xef;
    } else if ((ctrl40_out_shadow & ~0x80) && (ctrl42_out_shadow & 0x20)) {
        r |= 8; r |= 0x10;
    } else if ((ctrl40_out_shadow & 0x80) && (ctrl42_out_shadow & ~0x20)) {
        r &= 0xf7; r |= 0x10;
    } else if ((ctrl40_out_shadow & 0x80) && (ctrl42_out_shadow & 0x20)) {
        r &= 0xf7; r |= 0x10;
    }
    return r;
}

/* 2.11 hw_latch43_set_bits_6_7 position: port 0x40 bit7 low, port 0x42 bit5 high */
void aux_dev_ctrl_lines_enable(void)
{
    ctrl40_out_shadow &= (uint8_t)~0x80;
    io_port_store_byte(0x40, ctrl40_out_shadow);
    ctrl42_out_shadow |= 0x20;
    io_port_store_byte(0x42, ctrl42_out_shadow);
}

void aux_dev_ctrl_lines_clear(void)
{
    ctrl42_out_shadow &= (uint8_t)~0x20;
    io_port_store_byte(0x42, ctrl42_out_shadow);
    ctrl40_out_shadow &= (uint8_t)~0x80;
    io_port_store_byte(0x40, ctrl40_out_shadow);
}

void aux_dev_ctrl_lines_set(void)
{
    ctrl40_out_shadow |= 0x80;
    io_port_store_byte(0x40, ctrl40_out_shadow);
    ctrl42_out_shadow |= 0x20;
    io_port_store_byte(0x42, ctrl42_out_shadow);
}

void card_num_post_dial_digits(void)
{
    digit_pairs_pack_nibbles(strlen(call_card_digits_out), call_card_digits_out, card_digits);
    dial_pack_flag_f930 = 0;
    ui_call_screen_state = 0;
    dial_pack_flags_8a9c = 1;
    call_record_setup();
}
