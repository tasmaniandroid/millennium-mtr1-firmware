/* CALPHNRM.C (MTR1 PBAXS05) -- call phase handlers of the rated call: the card-phase sub-state handler, the
 * call-UI event dispatcher (timing begin + tariff prime folded in), the CDR snapshot save/restore pair, the
 * slot-busy check, the call-state event dispatch and the coin-phase timing handler.
 * 9 C function(s), ROM order (window 1, 6F6Fh-7F9Eh).
 *
 * MTR1 is the older, smaller form of the 2.11 call modules: the sub-states of a call are 0/1/0x0a/0x0b (card,
 * 2.11 0x20..0x23) and 0/1/2 (coin, 2.11 0x10..0x12) in call_kind, the charge cells are 16 bit, the 2.11 helper
 * functions (call_timing_begin, call_tariff_prime_remaining, call_card_period_debit, call_card_state23_enter, ...)
 * are written inline in their callers, and the card record is the 13-byte lrec_cur/lrec_prev pair passed by
 * pointer to the card-record functions of window 14.
 */
#include "TYPES.H"
#include "RAMBLKS.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "CDRRECT.H"
#include "KERNEL.H"
#include "KIPC.H"
#include "KTIME.H"
#include "LINEND.H"
#include "PERTXQ.H"
#include "TMRSLOT.H"
#include "TIMERREQ.H"
#include "RAMTYPES.H"
#include "GLOBALS.H"
#include "RATSTART.H"
#include "CALCLTBL.H"
#include "TARIFOVR.H"
#include "CALACCT.H"
#include "CALWTMR.H"
#include "CALGATE.H"
#include "CALVEND.H"
#include "SWPSTATE.H"
#include "SWPCTL.H"
#include "CALSTATE.H"
#include "RATLKUP.H"
#include "VFDDRV.H"
#include "UISTATE.H"
#include "PERLINK.H"
#include "AUXDEV.H"
#include "CARDSESS.H"
#include "LRCSTATB.H"
#include "CRDBCD.H"
#include "CDRRESET.H"
#include "CALPHVAL.H"
#include "CALPOST.H"
#include "CALCDRPF.H"
#include "CALDMA0.H"
#include "CALDIGCP.H"
#include "CALEVDSP.H"
#include "UITASK.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
union ncc_dla_state_flags_u_v_v { uint16_t w; struct { uint8_t lo, craft_call_mode_flags; } b; };
#define ncc_dla_state_flags (*(union ncc_dla_state_flags_u_v_v *)&ncc_dla_state_flags)   /* ncc_dla_state_flags: this module's view of the cell */
#define call_tariff_rate_amount (*(int16_t *)&call_tariff_rate_amount)   /* this module's view of the cell */
#define call_rec_ptr_e970 (*(struct call_rec_e970 * *)&call_rec_ptr_e970)   /* this module's view of the cell */

#include <STRING.H>   /* memcpy, memset: library calls */

/* ---- RAM this module uses (MTR1 layout; 2.11 names where the role matches) ---- */
extern uint8_t call_timing_block[1];             /* 8c2f */

struct call_rec_e970 { uint8_t b[0x37]; uint32_t t37; };

#define cdr_open_record_buf (*(struct call_rec_e970 *)&cdr_open_record_buf)   /* this module's view of the cell */

/* ---- functions this module calls ---- */
extern uint8_t tariff_load_by_mode();            /* far w07:5cbf  K&R: the callers pass (mode, 0) */
extern void tariff_amount_to_time_accum(void);   /* far w07:617f */
extern void dtmf_event_flags_update(uint16_t a); /* far w09:7c50 */
extern void lrec_clear(void);                    /* far w14:5072 */
extern uint8_t cardslot_tstamp_validate(uint8_t *rec, uint16_t t, uint8_t f);   /* far w14:645c */
extern void cdr_call_record_build(void);             /* w01:53f7 */
extern void cdr_close_record_commit(uint8_t arg);    /* w01:5522 */
extern uint8_t sum8_buf(uint8_t *p, uint16_t n);

/* ---- functions defined in this module ---- */
void call_card_substate_20_hdlr(void);
uint16_t call_ui_events_disp_substate(void);
void snapshot_save_or_restore(void);
void call_record_snapshot_save(void);
void call_slot_busy_check(void);
void call_state_event_dispatch(void);
void call_substate_timing_begin(void);
void call_credit_period_rearm(void);
void call_charge_cells_reset(void);

/* ---- for call_end_disp_by_flag_arg (6EC2h) and call_end_periph_ph_teardown (6F0Eh) ---- */
   /* 8c7f */
extern uint8_t get_install_mode();               /* far w10:53ef; K&R: the ROM code passes default-promoted arguments */
void call_end_disp_by_flag_arg(uint8_t arg);
void call_end_periph_ph_teardown(uint8_t unused);
void call_state_event_dispatch(void);

void call_end_disp_by_flag_arg(uint8_t arg)
{
    if (ui_cardslot_flags.b.ncc_call_req_flags & 0x40) {
        call_phase_epilogue();
        call_teardown_idle_state();
    } else if (arg) {
        if (call_state == 0x0d) {
            if ((startup_state_flags & 6) == 6)
                ncc_dla_state_flags.b.lo |= 8;
            else
                call_charge_commit_seq();
        } else
            call_charge_commit_state = 0;
        call_state_event_dispatch();
    } else
        call_teardown_idle_state();
}

void call_end_periph_ph_teardown(uint8_t unused)
{
    if (ui_cardslot_flags.b.ncc_call_req_flags & 0x40) {
        call_phase_epilogue();
        if (get_install_mode() == 2 || get_install_mode() == 3) {
            periph_phase_request_push(3);
            periph_cmd_arg_dispatch(0x7a);
        }
    } else {
        call_phase_epilogue();
        if (get_install_mode() == 2 || get_install_mode() == 3) {
            periph_phase_request_push(3);
            periph_phase_request_push(2);
        }
    }
    call_teardown_clr_tsk_slots();
    ui_cancel_timer_1a();
    cardslot_waitcard_timer = 0;
}

void call_card_substate_20_hdlr(void)
{
    uint16_t t;
    uint16_t n;

    if (event_grp23.w & 1)
        task_signal(TASK_UI_CALL_INPUT, 0x400);
    if (ui_prompt_mode_flags & 0x800) {
        if ((event_grp0.b.line_call_status_flags & 0x40) || (event_grp23.w & 0x200)) {
            ui_prompt_mode_flags &= ~0x800;
            if (call_kind == 0xb) {
                if (!(ui_prompt_mode_flags & 0x10)) {
                    if (!card_sess_flag1_test() || !lrec_rec_matches_prev(lrec_cur) || !(ui_prompt_mode_flags & 0x400)) {
                        ui_prompt_mode_flags &= ~0x400;
                        ui_prompt_elapsed.sl = call_msg_remaining_i16;
                        ui_prompt_mode_flags &= ~0x20;
                        call_credit_remaining = call_tariff_rate_amount;
                    }
                }
                task_signal(TASK_UI_CALL_INPUT, 0x80);
            } else
                call_phase_epilogue();
        }
    }
    if ((event_grp0.b.line_call_status_flags & 0x40) && !card_sess_flag1_test() && call_kind != 0xb) {
        call_gate_tail();
        ui_prompt_mode_flags &= ~0x2000;
        call_charge_update_pending_flag = 0;
    }
    switch (call_kind) {
    case 0:
        if (event_grp0.b.line_call_status_flags & 0x40) {
            if (card_sess_flag1_test()) {
                lrec_nvram_restore_block();
                call_credit_remaining = lrec_rec_time_get(lrec_cur);
            } else
                call_credit_remaining = 0;
        }
        break;
    case 1:
        if (call_charge_update_pending_flag == 0) {
            if (card_sess_flag1_test()) {
                if (!(ui_prompt_mode_flags & 0x2000))
                    call_gate_dispatch_check(2);
            }
        }
        if (card_sess_flag1_test()) {
            lrec_nvram_restore_block();
            call_charge_work = call_credit_remaining = lrec_rec_time_get(lrec_cur);
        }
        if ((call_mode_8986 & 0xf) == 0xb)
            break;
        if (call_charge_update_pending_flag == 1) {
            if (!call_event_flag_gate())
                goto L70e2;
            if (!coin_vend_threshold_check())
                goto L70e2;
        }
        if (!call_event_flag_gate())
            break;
        if (!(event_grp23.w & 0x400))
            break;
L70e2:
        if (!card_sess_flag1_test())
            break;
        rate_adj_card_or_cls_apply();
        if (tariff_rate_lookup(&n)) {
            if (call_class_a.type != 0x63 && dial_class_variant != 0) {
                task_signal(TASK_UI_CALL_INPUT, 4);
                break;
            }
            if (call_charge_accum_b == n) {
                task_signal(TASK_CALL_STATE, 8);
                task_signal(TASK_UI_CALL_INPUT, 8);
                call_kind = 0xa;
                break;
            }
            if (call_charge_accum_b > n)
                task_signal(TASK_UI_CALL_INPUT, 4);
            else
                task_signal(TASK_UI_CALL_INPUT, 0x8000);
            call_charge_update_pending_flag = 0;
            ui_prompt_mode_flags |= 0x2000;
        } else {
            if (call_charge_accum_b <= call_charge_work) {
                task_signal(TASK_CALL_STATE, 8);
                task_signal(TASK_UI_CALL_INPUT, 8);
                call_kind = 0xa;
            } else {
                task_signal(TASK_UI_CALL_INPUT, 4);
                call_charge_update_pending_flag = 0;
                ui_prompt_mode_flags |= 0x2000;
            }
        }
        break;
    case 0xa:
        cdr_flags_8cd0 = 0;
        if (event_grp23.w & 4) {
            if (tariff_rate_lookup(&n)) {
                t = lrec_rec_time_get(lrec_cur);
                call_last_rate_amount = t;
                call_charge_work = n;
            } else
                t = call_charge_accum_b;
            if (cardslot_tstamp_validate(lrec_cur, t, 1) != 1)
                call_phase_epilogue();
            else
                task_set_flags(TASK_CALL_UI_EVENTS, 2, 0x15e);
            call_charge_total = (uint16_t)tariff_ctx.b;
            tariff_ctx_start();
            tariff_amount_to_time_accum();
        }
        if (event_grp23.w & 0x10) {
            lrec_count_8126 = 1;
            lrec_count_8127 = 1;
            ui_prompt_mode_flags |= 0x400;
            task_clear_flags(TASK_CALL_UI_EVENTS, 2);
            call_kind = 0xb;
            while (call_msg_remaining_i16 <= 0 && !(ui_prompt_mode_flags & 0x10))
                tariff_load_by_mode(0x83, 0);
            call_charge_pending_commit();
            task10_clear_evt_and_flags();
            task_signal(TASK_UI_CALL_INPUT, 0x80);
        }
        if ((event_grp0.b.ctl_events & 2) || (event_grp23.w & 0x100))
            call_phase_epilogue();
        if (event_grp0.b.line_call_status_flags & 0x40) {
            if (!card_sess_flag1_test())
                call_phase_epilogue();
        }
        break;
    case 0xb:
        if (event_grp23.w & 0x10) {
            task_clear_flags(TASK_CALL_UI_EVENTS, 2);
            call_charge_pending_commit();
            task10_clear_evt_and_flags();
        }
        if (event_grp0.b.ctl_events & 2)
            call_phase_epilogue();
        if ((event_grp0.b.line_call_status_flags & 0x40) || (event_grp23.w & 0x100)) {
            if (!card_sess_flag1_test()) {
                call_credit_period_rearm();
                cfg_charge_flags_8113 &= ~7;
                ui_prompt_mode_flags &= ~0x400;
                task_signal(TASK_UI_CALL_INPUT, 0x80);
                if (lrec_count_8127 >= cfg_lrec_retry_limit_df3e) {
                    lrec_clear();
                    cur_tcb_clear_flags6(0x40);
                    lrec_flag_8125 = 1;
                }
            }
        }
        if ((event_grp0.b.line_call_status_flags & 0x40) && !(ui_prompt_mode_flags & 0x400) && card_sess_flag1_test()) {
            if (!lrec_rec_equals_prev(lrec_cur) && lrec_rec_matches_prev(lrec_cur) && lrec_rec_time_get(lrec_prev) > lrec_rec_time_get(lrec_cur))
                call_phase_epilogue();
            else if (lrec_rec_equals_prev(lrec_cur) || lrec_retry_below_limit()) {
                if ((int16_t)(cdr_list_ring.f.stored.u + 2) <= (int16_t)cdr_list_ring.f.capacity.u) {
                    if (!lrec_rec_equals_prev(lrec_cur)) {
                        sched_lock();
                        lrec_nvram_restore_block();
                        lrec_count_8126++;
                        sched_unlock();
                    }
                    if (!(ui_prompt_mode_flags & 0x4010)) {
                        call_charge_pending_commit();
                        call_charge_work = lrec_rec_time_get(lrec_cur);
                        call_credit_remaining = call_charge_work + call_tariff_rate_amount;
                        memcpy(&tariff_ctx, call_timing_block, 14);
                        tariff_amount_to_time_accum();
                        if (ui_prompt_elapsed.l <= cfg_elapsed_limit_c724) {
                            if (line_rec_flag3_find() && lrec_rec_time_get(lrec_cur) > 0 && !ui_dial_flag0_test())
                                charge_flag0_set_notify();
                        }
                        ui_prompt_mode_flags |= 0x400;
                        task_signal(TASK_UI_CALL_INPUT, 0x80);
                    } else
                        call_credit_remaining = lrec_rec_time_get(lrec_cur) + call_tariff_rate_amount;
                } else {
                    timer_cancel(TASK_UI_CALL_INPUT, 0x10, 0xc000);
                    timer_cancel(TASK_UI_CALL_INPUT, 0x20, 0xc000);
                    lrec_clear();
                    cur_tcb_clear_flags6(0x40);
                    vfd_clear_line(1);
                }
            }
        }
        if (event_grp23.w & 0x40)
            task_signal(TASK_CALL_UI_EVENTS, 0x80);
        break;
    }
}

uint16_t call_ui_events_disp_substate(void)
{
    uint8_t old;
    uint8_t r;

    if (event_grp0.b.line_call_status_flags & 0x20) {
        call_phase = 3;
        ui_prompt_mode_flags |= 1;
        cur_tcb_clear_flags6(0x40);
    }
    if (event_grp23.w & 1) {
        ui_prompt_mode_flags |= 0x1000;
        task_clear_flags(TASK_CALL_UI_EVENTS, 1);
        line_event_notify(9);
        if (ui_prompt_mode_flags & 2) {
            switch (tariff_load_by_mode(2, 0)) {
            case 0:
                old = dial_class_variant;
                switch (tariff_mode) {
                case 1:
                case 2:
                    dial_class_variant = 0;
                    break;
                case 5:
                    dial_class_variant = 1;
                    break;
                case 6:
                    dial_class_variant = 2;
                    break;
                }
                if (call_phase == 0x10 && old != dial_class_variant)
                    call_charge_update_pending_flag = 0;
                break;
            case 1:
                call_state_enter_11();
                return 0;
            default:
                task_signal(TASK_UI_CALL_EVENT, 0x800);
                task_signal(TASK_UI_CALL_INPUT, 0x800);
                call_state = 3;
                ui_prompt_mode_flags &= ~2;
                return 0;
            }
            if (call_class_a.type == 0x2f)
                call_class_a.type = call_mode_value_tbl[tariff_call_mode_idx[tariff_mode & 0xf]];
            if (call_route_hdr.call_state_9445 == 0x2f)
                call_route_hdr.call_state_9445 = call_mode_value_tbl[tariff_call_mode_idx[tariff_mode & 0xf]];
        }
        if (tariff_mode == 5) {
            dial_class_variant = 1;
            call_flags_a |= 2;
        }
        if (tariff_mode == 6) {
            dial_class_variant = 2;
            call_flags_a |= 2;
        }
        r = tariff_load_by_mode(4, 0);
        r &= tariff_load_by_mode(3, 0);
        if (r == 1) {
            call_state_enter_11();
            return 0;
        }
        if (tariff_time_override_check(dl_schedule_timer_arg.l, 0)) {
            tariff_override_ctx_load(1, &tariff_ctx);
            tariff_override_ctx_load(1, (struct tar_ctx *)&tariff_mode);
            tariff_ctx.c = tariff_ctx.a;
        }
        call_kind = 1;
        if (call_phase == 3 && call_tariff_rate_amount > call_rate_threshold) {
            task_signal(TASK_UI_CALL_EVENT, 0x800);
            call_state = 0x11;
            ui_prompt_mode_flags &= ~2;
            return 0;
        }
        call_charge_accum_b = call_tariff_rate_amount - call_charge_work;
        if ((ui_prompt_mode_flags & 1) && call_charge_accum_b > 0)
            periph_phase_request_push(6);
        if (call_tariff_prime_flag == 0xff)
            ui_prompt_mode_flags |= 0x30;
        else
            call_msg_remaining_i16 = call_msg_offset_unaligned;
        while (tariff_ctx.e == 0 && !(ui_prompt_mode_flags & 0x30)) {
            tariff_load_by_mode(0x84, 0);
            tariff_load_by_mode(0x83, 0);
        }
    }
    if (event_grp23.w & 2) {
        ui_event_handler(4, 0);
        task_block(TASK_CALL_UI_EVENTS);
    }
    if (event_grp0.b.ctl_events & 1) {
        line_event_notify(0xb);
        ui_event_handler(4, 0);
        task_block(TASK_CALL_UI_EVENTS);
    }
    if (event_grp23.w & 0x80)
        call_phase_epilogue();
    if (call_phase != 0x10 || call_no_tariff_zero_rate_end())
        call_substate_timing_begin();
    else
        call_card_substate_20_hdlr();
    return 0;
}

void snapshot_save_or_restore(void)
{
    if (cdr_flags_8cd0 == 0) {
        cdr_flags_8cd0 |= 2;
        memcpy(cdr_record_snapshot, cdr_call_record_buf.f.cdr_record_header_byte, 0x36);
        memcpy(call_dial_digits_snapshot, dial_digits.raw, 0xa);
    } else {
        memcpy(dial_digits.raw, call_dial_digits_snapshot, 0xa);
        memcpy(cdr_call_record_buf.f.cdr_call_date_time6, call_snapshot_aux_buf, 6);
    }
}

void call_record_snapshot_save(void)
{
    memcpy(call_card_digits_backup, card_digits, 10);
    if ((cdr_flags_8cd0 == 0) & 4) {
        memcpy(card_digits, call_card_digits_snapshot, 10);
    }
    memcpy(call_record_snapshot_buf, call_card_digits_snapshot, 10);
    cdr_close_record_commit(0);
    cdr_flags_8cd0 |= 4;
    cdr_accum_fields_reset(1);
    cdr_call_record_build();
    cdr_accum_fields_reset(4);
    memcpy(dial_digits.raw, call_dial_digits_snapshot, 10);
    memcpy(call_record_snapshot_buf, call_card_digits_backup, 10);
    memcpy(cdr_call_record_buf.f.cdr_call_date_time6, call_snapshot_aux_buf, 6);
    memset(cdr_call_record_buf.f.cdr_call_auth_stage, 0, 8);
    cdr_call_record_buf.raw[0] = sum8_buf(cdr_call_record_buf.f.cdr_record_header_byte, 0x3a);
}

void call_slot_busy_check(void)
{
    uint8_t busy;

    if (call_flags_8987 & 4) {
        if (line_records.raw[(uint16_t)ui_call_screen_tab_index * (uint16_t)0x39] & 0x40) {
            busy = 1;
        } else {
            switch (call_mode_8986 & 0xf) {
            case 1:
            case 2:
            case 0xb:
            case 0xf:
                busy = 0;
                break;
            default:
                busy = 1;
                break;
            }
        }
        if (busy)
            call_phase_nibble_validate(2, 7);
    }
}

void call_state_event_dispatch(void)
{
    aux_dev_latch43_reset();
    switch (call_state_mode_flags & 3) {
    case 0:
    case 1:
        periph_cmd_start_by_bits(1);
        call_state_post_disp();
        ui_call_screen_state = 0;
        if (craft_session_active == 0) {
            call_state = 1;
            call_event_dispatch_switch(1);
        } else {
            periph_txq_put_char(0x32);
            call_state = 0x11;
            ui_screen_enter_idle_by_sel(5);
        }
        periph_txq_put_char(0x2d);
        break;
    case 2:
        call_state = 0x0d;
        dtmf_event_flags_update(1);
        if ((call_state_mode_flags & 0x0c) == 8) {
            call_tone_state = 2;
            call_tone_step = 8;
        } else {
            call_tone_state = 1;
            call_tone_step = 9;
        }
        if (call_state_mode_flags & 0x20) {
            call_flags_a = 0x20;
            call_kind = 0;
            task_block(TASK_CALL_UI_EVENTS);
            if (call_phase == 2 || call_phase == 3) {
                periph_cmd_start_by_bits(1);
                periph_phase_request_push(2);
            }
            call_phase = ui_mode_phase_request;
            ui_screen_enter_idle_by_sel(0);
            ui_call_screen_state = 0;
            swipe_reset_restart_dma();
        } else {
            switch (call_phase) {
            case 2:
                ui_screen_enter_idle_by_sel(3);
                break;
            case 1:
                task_block(TASK_CALL_UI_EVENTS);
                ui_screen_enter_idle_by_sel(2);
                break;
            case 3:
                if (call_flags_a & 1) {
                    ui_screen_enter_idle_by_sel(4);
                } else if (ui_prompt_mode_flags & 8) {
                    periph_phase_request_push(3);
                    call_phase_epilogue();
                } else {
                    ui_screen_enter_idle_by_sel(1);
                    call_wait_tmr_poll_tariff();
                    if (!(sys_status_flags_8008 & 4) && !(ui_prompt_mode_flags & 0x30))
                        periph_phase_request_push(6);
                }
                break;
            case 0x10:
                if (call_flags_a & 1) {
                    ui_screen_enter_idle_by_sel(7);
                } else {
                    task_or_byte6(TASK_CALL_UI_EVENTS, 0x40);
                    task_signal(TASK_CALL_UI_EVENTS, 0x200);
                    ui_prompt_mode_flags |= 0x0800;
                    ui_screen_enter_idle_by_sel(6);
                }
                break;
            }
        }
        if (call_phase != 2 && call_phase != 0x10)
            lrec_clear();
        if (call_phase == 1) {
            task_block(TASK_CALL_UI_EVENTS);
            task_clear_byte6(TASK_CALL_STATE, 0x20);
        }
        if (call_phase == 2 || call_phase == 1) {
            if (dial_pack_state_8aa1 == 0)
                task_or_byte6(TASK_CALL_STATE, 0x40);
            if (dial_pack_state_8aa1 != 2)
                swipe_rx_set_enable();
        }
        dla_handoff_flags |= 1;
        break;
    case 3:
        dtmf_event_flags_update(1);
        call_kind = 0;
        task_block(TASK_CALL_UI_EVENTS);
        if (call_phase == 2 || call_phase == 3) {
            periph_cmd_start_by_bits(1);
            periph_phase_request_push(2);
        }
        ui_call_screen_state = 0;
        call_state = 0x10;
        ui_screen_id = 0x0b;
        call_tone_state = 1;
        call_tone_step = 9;
        dla_handoff_flags |= 1;
        break;
    }
}

void call_substate_timing_begin(void)
{
    uint8_t t;

    if (event_grp23.w & 1) {
        if (tariff_ctx.b != 0)
            task_signal(TASK_UI_CALL_EVENT, 0x400);
        task_or_byte6(TASK_CALL_UI_EVENTS, 0x20);
        event_grp0.b.line_call_status_flags |= 0x20;
    }
    if (event_grp23.w & 8) {
        if (call_kind != 2) {
            call_credit_remaining -= charge_delta;
            call_phase_epilogue();
            periph_phase_request_push(3);
            task_signal(TASK_UI_CALL_EVENT, 0x100);
            task_signal(TASK_CALL_STATE, 0x1000);
        } else {
            if (!(ui_prompt_mode_flags & 0x80)) {
                task_signal(TASK_UI_CALL_EVENT, 0x100);
                periph_phase_request_push(3);
            } else {
                periph_phase_request_push(7);
            }
        }
        cur_tcb_clear_flags6(0x20);
        ui_prompt_mode_flags |= 0x40;
    }
    switch (call_kind) {
    case 0:
        if (event_grp0.b.line_call_status_flags & 0x20)
            cur_tcb_clear_flags6(0x20);
        break;
    case 1:
        if (event_grp0.b.line_call_status_flags & 0x20) {
            if (call_charge_accum_b <= 0) {
                task_signal(TASK_CALL_STATE, 8);
                cur_tcb_clear_flags6(0x20);
                if (ui_prompt_mode_flags & 0x10)
                    periph_phase_request_push(7);
            }
        }
        if (event_grp23.w & 4) {
            tariff_ctx_start();
            if (ui_prompt_mode_flags & 0x20)
                periph_phase_request_push(7);
            if (call_credit_remaining - charge_delta >= call_tariff_rate_amount) {
                call_charge_work = call_credit_remaining - charge_delta;
                call_rate_start_or_free();
                call_acct_countdown_secs = ui_prompt_elapsed.w.lo;
                call_credit_remaining -= call_tariff_rate_amount;
                call_kind = 2;
                if (!rate_type_is_0d())
                    call_wait_tmr_poll_tariff();
                if (!call_no_tariff_zero_rate_end())
                    task_signal(TASK_CALL_UI_EVENTS, 0x10);
                call_charge_total = (uint16_t)call_tariff_rate_amount;
            } else if (call_phase != 1) {
                periph_cmd_start_by_bits(5);
                call_rate_start_or_free();
                call_credit_remaining -= call_tariff_rate_amount;
                call_charge_total = (uint16_t)call_tariff_rate_amount;
            }
            call_kind = 2;
            if (call_rec_ptr_e970 == &cdr_open_record_buf)
                call_rec_ptr_e970->t37 = 0;
            t = TASK_UI_CALL_EVENT;
            if (rate_type_is_0d()) {
                if (call_phase == 0x10) {
                    t = TASK_UI_CALL_INPUT;
                    cardslot_waitcard_timer = 0x0c;
                } else
                    cardslot_waitcard_timer = 2;
            }
            task_signal(t, 0x80);
        }
        break;
    case 2:
        if (event_grp23.w & 0x10) {
            ui_prompt_mode_flags &= ~0xc0;
            if (!(ui_prompt_mode_flags & 0x20) && !(sys_status_flags_8008 & 4))
                periph_phase_request_push(6);
            task_or_byte6(TASK_CALL_UI_EVENTS, 0x20);
        }
        if (event_grp0.b.line_call_status_flags & 0x20) {
            if (ui_prompt_mode_flags & 8) {
                if (ui_prompt_elapsed.sl > 0 || ((ui_prompt_mode_flags & 0x20) && charge_delta > 0)) {
                    timer_cancel(TASK_CALL_UI_EVENTS, 0x80, 0xc000);
                    periph_cmd_start_by_bits(1);
                    cur_tcb_clear_flags6(0x20);
                }
            }
        }
        if (event_grp23.w & 0x40) {
            if ((prompt_option_flags_df27 & 1) && !(sys_status_flags_8008 & 4) && !(ui_prompt_mode_flags & 0x40) && (ui_prompt_mode_flags & 1)) {
                ui_prompt_mode_flags |= 8;
                timer_slot_start(TASK_CALL_UI_EVENTS, 0x80, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, call_prompt_timer_value, 0, 0);
                task_signal(TASK_UI_CALL_EVENT, 0x40);
            } else {
                task_signal(TASK_CALL_UI_EVENTS, 0x80);
            }
        }
        break;
    default:
        error_report(0x853);
        task_signal(TASK_CALL_STATE, 0x800);
        break;
    }
}

void call_credit_period_rearm(void)
{
    ui_prompt_elapsed.sl = call_msg_remaining_i16;
    ui_prompt_mode_flags &= ~0x20;
    call_credit_remaining = call_tariff_rate_amount;
}

/* not referenced in the ROM (no call, veneer or pointer reaches 7f87h) */
void call_charge_cells_reset(void)
{
    call_msg_pending_w = 0;
    call_last_rate_amount = 0;
    call_charge_work = lrec_rec_time_get(lrec_cur);
}
