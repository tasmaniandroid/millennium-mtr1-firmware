/* CALSTATE.C (MTR1 PBAXS05) -- Call state step, state/session resets, idle reset, event dispatch and call event entry
 * (window 10, 6585h-7115h).  9 C function(s), ROM order.  2.11 counterpart: CALSTATE.C (and call_event_entry /
 * call_event_entry_not_st12 from CALEVENT.C, which MTR1 keeps in this object).
 *
 * MTR1 is the older form: no call_state_dispatch_sub / call_state_adjust_* / call_status_query (the dial-string
 * adjustment helpers are not here), call_state_step has one argument, call_event_secondary is written inline at the end
 * of call_event_entry, and the session reset has a separate wait-state helper (6818h).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void aux_dev_state_init(void);
extern uint8_t call_aux_rdy_far_b24_codes(void);
extern void call_aux_display_update(void);
extern uint8_t call_task26_byte6_cleanup(void);

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
/* MTR1: the call-state event task is 23h (2.11 TASK_CALL_STATE_EVENT = 26h); the card-slot task is 1Dh (2.11 TASK_CARDSLOT = 30h) */
#include "CARD.H"
#include "GLOBALS.H"
#include "HW.H"
#include "CALACCT.H"
#include "CALDIGCP.H"
#include "CALEVDSP.H"
#include "CALPHVAL.H"
#include "CALPOST.H"
#include "CALROUTE.H"
#include "CALWTMR.H"
#include "CDRREC.H"
#include "CDRRESET.H"
#include "DIANUM.H"
#include "DLAHAND.H"
#include "FARWRB24.H"
#include "HWPORTC3.H"
#include "LINEND.H"
#include "LRCSTATE.H"
#include "CARDSESS.H"
#include "PERLINK.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "TMRSLOT.H"
#include "UIMODE.H"
#include "UISTATE.H"
#include "UTLCONV.H"
#include "DIAVALID.H"
#include "DTMEVT.H"
#include "PERTXQ.H"
#include "CALEVENT.H"
#include "CALEV44.H"
#include "UISLOT.H"
#include "CALCLTBL.H"
#include "CRDBCD.H"
/* prototypes from AUXDEV.H, DTMEVT.H, KIPC.H, PERTXQ.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_flags4_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4_all(uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void aux_dev_shutdown_clear_bufs(void);
extern uint8_t ui_dial_flag0_test(void);
extern uint8_t ui_dial_flag1_test(void);

#include <STRING.H>   /* memcpy, memset: library calls */

/* ---- RAM this module uses that GLOBALS.H (2.11 layout) does not carry (MTR1 cells) ---- */

/* ---- functions this module calls ---- */

extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_evt_clear_locked(uint16_t t);
extern void task_flags_reset_clr_slots(uint16_t t);
extern void task_or_byte6(uint16_t t, uint16_t b);

/* ---- functions defined in this module ---- */
void call_state_step(uint8_t mode);
void call_state_vars_reset(void);
void call_session_buffers_clear(void);
void call_wait_state_enter(void);
void call_reset_to_idle(void);
void call_enter_idle_reset(void);
void call_event_dispatch_switch(uint8_t a);
void call_event_entry(void);
void call_event_entry_not_st12(void);

void call_state_step(uint8_t mode)
{
    uint8_t *p;
    uint8_t r;

    p = 0;
    if (call_task26_byte6_cleanup())
        return;
    dla_handoff_try_idle_check(2);
    switch (mode) {
    case 0:
    default:
        call_mode_flags_8985 &= 0xef;
        break;
    case 2:
        if (call_mode_flags_8985 & 0x20)
            call_mode_flags_8985 &= 0xef;
        if (line_sub == 9)
            call_mode_flags_8985 &= 0xef;
        if (dial_pack_state_8aa1 == 2 && !(dial_pack_flags_8a9c & 8) && call_coin_route_pending != 0)
            call_mode_flags_8985 &= 0xef;
        break;
    case 1:
        if (!(call_mode_flags_8985 & 0x20))
            call_mode_flags_8985 &= 0xef;
        if ((dial_pack_flags_8a9c & 8) && call_class_a.type == 0x43 && dial_class_variant == 0 && (dial_option_flags_df10 & 0x20))
            call_mode_flags_8985 &= 0xef;
        break;
    case 3:
        call_mode_flags_8985 |= 0x10;
        break;
    }
    if (!(call_mode_flags_8985 & 0x10)) {
        memcpy((uint8_t *)&call_route_hdr, (uint8_t *)&call_class_a, 6);
        memcpy(dial_class_entry_buf, dial_digit_buf, 0x34);
    }
    if (call_mode_flags_8985 & 1) {
        p = dial_class_entry_buf;
        while (*p)
            p++;
        if ((uint16_t)0x88f1 != (uint16_t)p) {
            *p++ = call_state_fill_byte;
            *p = 0;
        }
    }
    call_route_translate();
    dial_class_match_route(dial_class_entry_buf, (uint8_t *)&call_route_hdr);
    if ((call_route_hdr.call_state_9445 & 0x0f) != 0x0b || ((call_route_hdr.dial_byte_9444 & 0x40) && call_phase == 3)) {
        if (call_pending_check_mode8())
            call_pending_post();
        else {
            r = dial_class_select();
            if (r)
                dial_class_resolve_flags(r);
            else
                call_dial_reset_decode();
        }
    } else {
        call_route_hdr.call_state_9445 = (call_route_hdr.call_state_9445 & 0xf0) | 0x0b;
        call_mode_8986 = (call_mode_8986 & 0xf0) | 0x0b;
        ui_post_result_to_task10(0);
        call_state = 3;
    }
}

void call_state_vars_reset(void)
{
    call_dial_buf_saved_flag = 0;
    aux_dev_state_init();
    call_flags_a = 0;
    call_mode_flags_8985 = 0;
    call_mode_8986 = 0x2f;
    call_flags_8987 &= 0x80;
    call_msg_flags = 0x20;
    call_line_rec_in_use = 0;
    call_tone_step = 0;
    call_tone_state = 0;
    ui_msg_request_4_a0_wrapper();
    call_acct_reset_partial();
    call_line_rec_flag_8a49 = 0;
    ui_prompt_mode_flags &= 1;
    call_dial_rec_pre_byte = 0;
    call_state = 1;
}

void call_session_buffers_clear(void)
{
    call_charge_update_pending_flag = 0;
    lrec_flag_8125 = 0;
    call_coin_route_pending = 0;
    call_mode_sel_src = 0xff;
    memset(call_card_digits_out, 0, 0x18);
    ui_dial_flags = 0;
    call_acct_poll_count = 0;
    call_state_m_9431_clear = 0;
    call_hook_return_flag_86ca = 0;
    call_hold_pending_flag = 0;
    portc3_release_seq();
    card_sess_flags &= 0xe7;
    dla_handoff_try_idle_check(1);
    call_mode_sel_code = 0xff;
    dial_class_flags_8952 = 0;
    dial_class_enable_flag = 0;
    call_route_index_sel = 0xff;
    dial_pack_flags_8a9c = 0;
    dial_class_variant = 0;
    card_slot_aux_byte = 0;
    task_clear_flags(TASK_CALL_STATE, 2);
    call_flags_8aa3 = 0;
    line_sub = 0;
    if (!(ui_cardslot_flags.b.lo & 8))
        swipe_rx_enable_alt = 0;
    cfg_charge_cells_clear();
}

/* 6818h: enter the wait state 12h (500-tick timer on the call-state task) unless already in it; called only from call_reset_to_idle */
void call_wait_state_enter(void)
{
    if (call_state != 0x12) {
        task_set_flags(TASK_CALL_STATE, 1, 0x1f4);
        call_state = 0x12;
        ui_screen_state_init();
    }
}

void call_reset_to_idle(void)
{
    if (call_aux_rdy_far_b24_codes()) {
        call_aux_display_update();
        return;
    }
    task_clear_flags(TASK_UI, 4);
    call_session_buffers_clear();
    if (dla_handoff_flags & 2)
        goto L5c64;
    if (call_state == 0x12) {
        call_teardown_clr_tsk_slots();
        ui_screen_reset_to_1();
        call_state = 0;
    }
    call_phase_valid_flags = 0;
    call_phase_nibble_validate(8, 0);
    if (call_state != 0)
        goto L5bf0;
    dla_handoff_flags |= 1;
    ui_call_screen_state = 0;
    dtmf_event_flags_update(1);
    periph_txq_put_char(0x3d);
    cdr_accum_fields_reset(7);
    call_phase = ui_mode_phase_request;
    call_accounting_reset_full();
    swipe_reset_restart_dma();
    if (call_phase == 2 || call_phase == 1) {
        task_or_byte6(TASK_CALL_STATE, 0x40);
        task_or_byte6(TASK_CALL_UI_EVENTS, 0x40);
        card_sess_block_init();
        swipe_state_run_if_active();
        swipe_rx_set_enable();
    }
    call_open_count_a = 0;
    cnt_8990 = 0;
    ui_screen_state_init();
    call_state_vars_reset();
    call_flags_8987 = 0;
    task_or_flags4_locked(TASK_CALL_STATE, 0x30);
    task_evt_clear_locked(TASK_CALL_STATE);
    cdr_open_record_stage();
    return;
L5bf0:
    if (call_state == 0x0f) {
        dla_handoff_flags |= 1;
        cdr_accum_fields_reset(7);
        call_tone_state = 1;
        task_signal(TASK_RELAY_SEQ_C, 1);
        task_or_byte6(TASK_CALL_STATE, 2);
        dtmf_event_flags_update(1);
        ui_screen_state_init();
        call_state = 0x10;
        card_sess_block_init();
        if (card_cmd_enable_flag)
            task_signal(TASK_CARDSLOT, 8);
        call_phase_nibble_validate(2, 1);
        call_mode_8986 = 0x20;
        cdr_open_record_stage();
    } else {
        error_report(0x53);
        error_report(0x2030);
        call_state = 0x11;
    }
    return;
L5c64:
    call_wait_state_enter();
}

void call_enter_idle_reset(void)
{
    dla_handoff_flags &= 0xfe;
    if (call_phase == 2 || call_phase == 3 || (call_phase == 1 && (call_flags_8aa3 & 2))) {
        periph_phase_request_push(4);
        periph_phase_request_push(2);
    }
    call_state = 0;
    ui_mode_select_and_enter();
    dtmf_sess_event_flags_hdlr(9);
    swipe_disable();
    card_sess_block_clear();
    task_flags_reset_clr_slots(TASK_CALL_STATE);
    task_flags_reset_clr_slots(TASK_CALL_UI_EVENTS);
    task_block(TASK_CALL_UI_EVENTS);
    task_block(TASK_CALL_STATE_EVENT);
    line_event_notify(2);
    if (call_state_m_9431_clear == 1)
        task_flags_mask_sig_wrap(7);
}

void call_event_dispatch_switch(uint8_t a)
{
    uint8_t *p;
    if (call_aux_rdy_far_b24_codes()) {
        call_aux_display_update();
        return;
    }
    aux_dev_capture_active_flag = 0;
    call_tone_step = 0;
    if (ui_call_screen_state == 1)
        dla_handoff_try_idle_check(0);
    if (call_state == 0x12)
        return;
    call_state_post_disp();
    switch (call_state) {
    case 0:
        error_report(0x53);
        error_report(0x2030);
        break;
    case 1:
        speech_prompt_reset_wrapper();
        if ((call_mode_8986 & 0x0f) == 0x0f) {
            cdr_close_record_commit(1);
        } else if (a == 0) {
            call_mode_8986 = (call_mode_8986 & 0xf0) | 2;
            call_phase_nibble_validate(2, 3);
        }
        break;
    case 3:
    case 0x0a:
    case 0x11:
        periph_txq_put_char(0x40);
        if ((call_mode_8986 & 0x0f) == 0x0b)
            call_phase_nibble_validate(2, 6);
        else
            call_phase_nibble_validate(2, 3);
        break;
    case 8:
    case 0x0c:
        periph_txq_put_char(0x40);
        call_phase_nibble_validate(2, 2);
        call_mode_8986 = (call_mode_8986 & 0xf0) | 1;
        break;
    case 0x0d:
        if (card_sess_flag1_test())
            call_credit_amount = lrec_rec_time_get(lrec_cur);
        periph_txq_put_char(0x40);
        call_charge_commit_seq();
        break;
    case 0x0e:
        break;
    case 0x10:
        periph_txq_put_char(0x40);
        break;
    default:
        periph_txq_put_char(0x40);
        call_mode_8986 = (call_mode_8986 & 0xf0) | 2;
        call_phase_nibble_validate(2, 3);
        break;
    }
    if (cdr_list_ring.f.stored.u != 0) {
        if (call_dispatch_timer_ticks_df30 != 0 && (call_mode_flags_8985 & 2) && (call_mode_8986 & 0x0f) > 2 &&
            call_mode_8986 != 0x2f && (call_mode_8986 & 0x0f) != 0x0b) {
            p = (uint8_t *)timer_cancel_by_key(TASK_DLA, 0x4000, 0xc000);
            if (p == 0 || *(int32_t *)(p + 7) > dl_schedule_timer_arg.sl + call_dispatch_timer_ticks_df30) {
                timer_slot_start(TASK_DLA, 0x4000, 0x108, call_dispatch_timer_ticks_df30, 0, 0);
                craft_status_bytes.f.craft_status_flags_9843 |= 8;
                ncc_cdr_pending_bits |= 1;
            }
        } else if (call_dispatch_timer_ticks_df32 != 0 && (call_mode_8986 & 0x0f) > 2 && call_mode_8986 != 0x2f &&
                   (call_mode_8986 & 0x0f) != 0x0b) {
            p = (uint8_t *)timer_cancel_by_key(TASK_DLA, 0x4000, 0xc000);
            if (p == 0 || *(int32_t *)(p + 7) > dl_schedule_timer_arg.sl + call_dispatch_timer_ticks_df32) {
                timer_slot_start(TASK_DLA, 0x4000, 0x108, call_dispatch_timer_ticks_df32, 0, 0);
                craft_status_bytes.f.craft_status_flags_9843 |= 8;
                ncc_cdr_pending_bits |= 2;
            }
        }
    } else {
        timer_cancel(TASK_DLA, 0x10, 0xc000);
    }
    cdr_close_record_commit(0);
    call_enter_idle_reset();
}

void call_event_entry(void)
{
    uint8_t r;
    call_charge_update_pending_flag = 0;
    if ((cfg_charge_flags_8113 & 6) != 0 && craft_session_active == 1)
        return;
    if (craft_session_active == 0 && ui_dial_flag0_test() && ui_dial_flag1_test()) {
        aux_dev_shutdown_clear_bufs();
        call_event_dispatch_switch(0);
        return;
    }
    if (craft_session_active != 1)
        return;
    if (call_state == 0x10)
        return;
    if (call_state == 0x11)
        return;
    if (call_phase != 1 && call_setup_compare(0x20) == 0)
        dla_handoff_try_idle_check(1);
    task_clear_flags_lo4_all(TASK_CALL_STATE);
    r = 1;
    switch (call_state) {
    case 1:
        call_state_vars_reset();
        break;
    case 2:
        r = 2;
        call_state = 1;
        call_state_vars_reset();
        break;
    case 3:
        r = 2;
        periph_txq_put_char(0x2e);
        call_state_vars_reset();
        break;
    case 5:
        call_state_vars_reset();
        break;
    case 4:
        call_state_post_disp();
        dla_handoff_try_idle_check(1);
        periph_txq_put_char(0x32);
        ui_call_screen_state = 0;
        call_state_vars_reset();
        break;
    case 6:
        dla_handoff_try_idle_check(1);
        periph_txq_put_char(0x32);
        speech_prompt_state_reset();
        ui_call_screen_state = 0;
        call_state_vars_reset();
        break;
    case 7:
        call_state_post_disp();
        periph_txq_put_char(0x36);
        periph_txq_put_char(0x32);
        if (dial_pack_flags_8a9c & 0x10)
            ui_call_screen_state = 0;
        call_state_vars_reset();
        break;
    case 8: case 9: case 10: case 11: case 12:
        speech_prompt_state_reset();
        call_state_post_disp();
        periph_txq_put_char(0x32);
        if (dial_pack_flags_8a9c & 0x10)
            ui_call_screen_state = 0;
        call_state_vars_reset();
        call_mode_8986 = (call_mode_8986 & 0xf0) | 1;
        break;
    case 13:
        periph_txq_put_char(0x32);
        call_state_post_disp();
        call_charge_commit_seq();
        speech_prompt_state_reset();
        if ((call_phase != 1 || call_open_count_a <= call_event_seq_limit_df0e) && lrec_flag_8125 == 0) {
            if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (cfg_cdr_full_no_error & 1)) {
                r = 3;
                cdr_accum_fields_reset(1);
                cdr_open_record_stage();
                call_state_vars_reset();
                call_flags_8987 |= 0x80;
            }
            if (dial_pack_flags_8a9c & 0x10)
                ui_call_screen_state = 0;
            if (ui_call_screen_state != 0 && cnt_8990 > call_event_cnt_limit_df2e && call_phase != 0x10) {
                cnt_8990 = 0;
                task_or_flags4_locked(TASK_CALL_STATE, 0x30);
                ui_call_screen_state = 0;
                call_setup_compare(8);
            }
        } else {
            if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (cfg_cdr_full_no_error & 1)) {
                r = 4;
                call_state = 0x11;
            }
        }
        call_phase_nibble_validate(2, 4);
        break;
    case 14:
        speech_prompt_state_reset();
        periph_txq_put_char(0x32);
        if (call_phase != 1 || call_open_count_a <= call_event_seq_limit_df0e) {
            if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (cfg_cdr_full_no_error & 1)) {
                call_state_vars_reset();
                cdr_accum_fields_reset(1);
                cdr_open_record_stage();
                call_flags_8987 |= 0x80;
            }
            call_phase_nibble_validate(8, 0);
            if (dial_pack_flags_8a9c & 0x10)
                ui_call_screen_state = 0;
            if (ui_call_screen_state != 0 && cnt_8990 > call_event_cnt_limit_df2e && call_phase != 0x10) {
                cnt_8990 = 0;
                task_or_flags4_locked(TASK_CALL_STATE, 0x30);
                ui_call_screen_state = 0;
                call_setup_compare(8);
            }
        } else {
            if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (cfg_cdr_full_no_error & 1)) {
                r = 4;
                call_state = 0x11;
            }
        }
        call_phase_nibble_validate(0x22, 4);
        break;
    case 19:
        r = 6;
        call_pin_digits_remaining = 4;
        break;
    case 20:
        r = 6;
        call_pin_digits_remaining = 4;
        call_state = 0x13;
        break;
    case 0x12:
        call_teardown_idle_state();
        break;
    }
    call_route_index_sel = 0xff;
    if (dial_class_enable_flag != 0) {
        if (call_coin_route_pending != 0)
            call_mode_sel_code = call_class_rows[coin_class_idx][0];
        else
            call_mode_sel_code = call_mode_sel_src;
        carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
    } else {
        call_mode_sel_code = 0xff;
        dial_class_flags_8952 = 0;
    }
    dial_class_variant = 0;
    if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u || (cfg_cdr_full_no_error & 1))
        ui_call_screen_enter_mode(r);
    call_flags_a = 0;
    call_phase_valid_flags = 0;
    line_event_notify(2);
    cdr_accum_fields_reset(4);
    if ((dial_pack_state_8aa1 == 2 && line_sub == 9 && (call_flags_8aa3 & 4)) ||
        (dial_pack_state_8aa1 == 2 && !(dial_pack_flags_8a9c & 8) && !(call_class_rows[coin_class_idx][0x1a] & 1) &&
         call_coin_route_pending != 0))
        task_signal(TASK_CALL_STATE, 0x2000);
}

void call_event_entry_not_st12(void) { if (call_state != 0x12) call_event_entry(); }
