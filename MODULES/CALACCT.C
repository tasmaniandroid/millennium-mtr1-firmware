/* CALACCT.C (MTR1 PBAXS05) -- call accounting: the 1-second call tick countdown, the partial and full accounting
 * resets, the charge-timer poll / pending-charge commit, the call-mode select and mode-bit-2 dispatch, the timing
 * fetch, the two terminal-check returns, and the two timing-block helpers used by the tick.
 * 12 C function(s), ROM order (window 4, 576Eh-611Ah).
 *
 * MTR1 is the older, smaller form of the 2.11 call modules (see CALPHNRM): the call sub-state is call_kind
 * (card 0/1/2/0x0b), the charge cells are 16 bit, the 2.11 helper functions are written inline.
 */
#include "TYPES.H"
#include "RAMBLKS.H"
#include "DIALTYPE.H"
#include "KERNEL.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "KTIME.H"
#include "KUTIL.H"
#include "CDRRECT.H"
#include "RAMTYPES.H"
#include "GLOBALS.H"
#include "TARIFOVR.H"
#include "RATSTART.H"
#include "LINEND.H"
#include "PERLINK.H"
#include "SWPCTL.H"
#include "UIDISP.H"
#include "UISLOT.H"
#include "CALROUTE.H"
#include "CALREC.H"
#include "CALCDRPF.H"
#include "CALDMA0.H"
#include "CALPHNRM.H"
#include "CRDBCD.H"
#include "LRCSTATB.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
#define call_charge_accum_a (*(int32_t *)&call_charge_accum_a)   /* this module's view of the cell */
#define call_charge_total (*(int32_t *)&call_charge_total)   /* this module's view of the cell */
union ncc_dla_state_flags_u_v_v { uint16_t w; struct { uint8_t lo, craft_call_mode_flags; } b; };
#define ncc_dla_state_flags (*(union ncc_dla_state_flags_u_v_v *)&ncc_dla_state_flags)   /* ncc_dla_state_flags: this module's view of the cell */
#define call_rec_ptr_e970 (*(struct call_rec_e970 * *)&call_rec_ptr_e970)   /* this module's view of the cell */
#define call_rec_ptr_e972 (*(struct call_rec_e970 * *)&call_rec_ptr_e972)   /* this module's view of the cell */

#include <STRING.H>   /* memcpy: library call */

/* ---- RAM this module uses (MTR1 layout; 2.11 names where the role matches) ---- */
   /* 8c7f */
extern struct call_timing_s { uint8_t k; int16_t a; int16_t b; int16_t c; } call_timing_block;   /* 8c2f */
struct call_rec_e970 { uint8_t b[0x37]; uint32_t t37; };


#define cdr_open_record_buf (*(struct call_rec_e970 *)&cdr_open_record_buf)   /* this module's view of the cell */

/* ---- functions this module calls ---- */
extern uint8_t tariff_load_by_mode();            /* far w07:5cbf  K&R: the callers pass (mode, 0) */
extern void tariff_table_normalize(struct tar_ctx *p);   /* far w07:5fd2 */
extern uint8_t cardslot_tstamp_validate(uint8_t *rec, uint16_t t, uint8_t f);   /* far w14:645c */

/* ---- functions defined in this module ---- */
void call_tick_1s_countdown(void);
void call_acct_reset_partial(void);
void call_accounting_reset_full(void);
void call_wait_tmr_poll_tariff(void);
void call_charge_pending_commit(void);
uint8_t call_mode_9465_select(void);
void call_mode_set_bit2_dispatch(void);
uint8_t call_timing_fetch(void);
uint8_t term_check_b(void);
uint8_t term_check_a(void);
void tariff_time_override_apply(void);
void call_tmr_expire_restart(void);

void call_tick_1s_countdown(void)
{
    uint16_t amt;
    uint8_t res;

    if (call_kind == 2 || call_kind == 0x0b) {
        if ((ncc_dla_state_flags.b.lo & 8) != 0 && call_rec_ptr_e972 != 0)
            sched_locked_copy4_inc_u32((uint8_t *)call_rec_ptr_e972 + 0x37, (uint8_t *)call_rec_ptr_e972);
        if (call_rec_ptr_e970 == &cdr_open_record_buf)
            sched_locked_copy4_inc_u32((uint8_t *)call_rec_ptr_e970 + 0x37, (uint8_t *)call_rec_ptr_e970);
        if ((ui_prompt_mode_flags & 0x10) == 0) {
            sched_lock();
            ui_prompt_elapsed.sl--;
            call_acct_countdown_secs--;
            call_msg_remaining_i16--;
            ui_prompt_elapsed_snapshot.sl--;
            sched_unlock();
            if (call_phase == 3 || (ui_prompt_mode_flags & 0x4000) != 0) {
                if (((int16_t)call_acct_countdown_secs) <= 0 && stats_commit_state == 0 && (ui_prompt_mode_flags & 8) == 0) {
                    if (ui_prompt_elapsed.sl > 0 || ((ui_prompt_mode_flags & 0x20) != 0 && charge_delta > 0)) {
                        periph_cmd_start_by_bits(1);
                    } else if ((ui_prompt_mode_flags & 0x20) == 0) {
                        context_push(TASK_CALL_UI_EVENTS, 0x40, 0);
                    }
                }
                if ((ui_prompt_mode_flags & 8) == 0) {
                    while (call_msg_remaining_i16 <= 0 && (ui_prompt_mode_flags & 0x10) == 0 && ui_prompt_elapsed.sl > 0) {
                        tariff_time_override_apply();
                        tariff_load_by_mode(0x83, 0);
                    }
                }
            }
            if (call_phase == 0x10) {
                if (call_msg_remaining_i16 <= 0) {
                    if (ui_prompt_elapsed.sl > 0 || (ui_prompt_mode_flags & 0x20) != 0) {
                        if (lrec_rec_differs_ref(lrec_cur) != 0) {
                            if ((cfg_charge_flags_8113 & 0x80) != 0) {
                                if (call_charge_total > 0)
                                    call_charge_accum_a = (int32_t)cfg_charge_bias_8117 + call_charge_total + call_charge_accum_a;
                            } else {
                                call_charge_accum_a = call_charge_accum_a + call_charge_total;
                            }
                            snapshot_save_or_restore();
                            cdr_flags_8cd0 |= 8;
                        }
                        if ((cdr_flags_8cd0 & 2) != 0) {
                            if ((cdr_flags_8cd0 & 8) != 0) {
                                call_record_snapshot_save();
                                call_flags_8a4a |= 1;
                                cdr_flags_8cd0 &= 0xf7;
                            }
                        }
                        while (call_msg_remaining_i16 <= 0 && (ui_prompt_mode_flags & 0x10) == 0) {
                            tariff_time_override_apply();
                            tariff_load_by_mode(0x83, 0);
                        }
                        amt = call_last_rate_amount;
                        if ((cfg_charge_flags_8113 & 0x80) != 0) {
                            amt = amt - cfg_charge_bias_8117;
                            call_last_rate_amount = call_last_rate_amount - cfg_charge_bias_8117;
                            call_charge_accum_a = (int32_t)(-cfg_charge_bias_8117);
                            cfg_charge_cells_clear();
                            task_signal(TASK_UI_CALL_INPUT, 0x1000);
                        }
                        res = cardslot_tstamp_validate(lrec_prev, amt, 0);
                        if (res == 2) {
                            call_phase_epilogue();
                            return;
                        }
                        if (res == 1)
                            task_set_flags(TASK_CALL_UI_EVENTS, 2, 0x15e);
                    } else {
                        task_signal(TASK_CALL_UI_EVENTS, 0x40);
                        cfg_charge_cells_clear();
                    }
                }
            }
        } else {
            if ((ui_prompt_mode_flags & 8) != 0)
                ui_prompt_elapsed_snapshot.sl--;
        }
    } else {
        if (call_kind == 1) {
            if ((ncc_dla_state_flags.b.lo & 8) != 0 && call_rec_ptr_e972 != 0)
                sched_locked_copy4_inc_u32((uint8_t *)call_rec_ptr_e972 + 0x37, (uint8_t *)call_rec_ptr_e972);
        } else if (call_state == 0x0d && call_phase == 1 && dial_pack_state_8aa1 == 2) {
            if ((ncc_dla_state_flags.b.lo & 8) != 0 && call_rec_ptr_e972 != 0)
                sched_locked_copy4_inc_u32((uint8_t *)call_rec_ptr_e972 + 0x37, (uint8_t *)call_rec_ptr_e972);
        }
        if (call_rec_ptr_e970 != 0 && call_rec_ptr_e970 == &cdr_open_record_buf)
            sched_locked_copy4_inc_u32((uint8_t *)call_rec_ptr_e970 + 0x37, (uint8_t *)call_rec_ptr_e970);
    }
}

void call_acct_reset_partial(void)
{
    ui_dial_flags = 0;
    call_acct_poll_count = 0;
    ui_prompt_mode_flags &= 0x0001;
    call_flags_8a4a &= 0xfe;
    ui_prompt_elapsed.l = 0;
    call_acct_countdown_secs = 0;
    call_last_rate_amount = 0;
    call_kind = 0;
    if (call_phase == 3) {
        call_charge_work = call_credit_remaining;
        if (periph_link_phase == 3) {
            call_charge_work = call_charge_work - charge_delta;
            call_credit_remaining = call_credit_remaining - charge_delta;
        }
        periph_phase_request_push(6);
    }
    if (call_phase == 0x10 || call_phase == 1)
        call_charge_work = 0;
}

void call_accounting_reset_full(void)
{
    ui_prompt_mode_flags = 0;
    ui_prompt_elapsed.l = 0;
    call_acct_countdown_secs = 0;
    call_last_rate_amount = 0;
    call_credit_remaining = 0;
    call_charge_accum_b = 0;
    call_msg_remaining_i16 = 0;
    call_kind = 0;
    call_flags_8a4a = 0;
    task_flags_reset_clr_slots(TASK_CALL_UI_EVENTS);
    task_or_byte6(TASK_CALL_UI_EVENTS, 0x20);
    task_or_byte6(TASK_CALL_STATE, 0x20);
    tcb_or_flags4_by_id_locked(TASK_CALL_UI_EVENTS, 0x2000);
    periph_state_clear3();
    if (call_phase == 2 || call_phase == 3)
        periph_phase_request_push(1);
}

void call_wait_tmr_poll_tariff(void)
{
    if (call_kind == 2) {
        memcpy(&tariff_ctx, &call_timing_block, 14);
        call_charge_work = call_credit_remaining;
        if ((ui_prompt_mode_flags & 8) != 0) {
            call_tmr_expire_restart();
        } else {
            ui_prompt_elapsed.sl = (int32_t)call_msg_remaining_i16;
            call_rate_start_or_free();
            if (call_charge_accum_b <= 0) {
                ui_prompt_mode_flags |= 0x80;
                task_signal(TASK_UI_CALL_EVENT, 0x80);
            }
        }
    }
}

void call_charge_pending_commit(void)
{
    if (card_sess_state == 2) {
        sched_lock();
        call_msg_pending_w = 0;
        lrec_nvram_restore_block();
        ui_prompt_mode_flags &= (uint16_t)~8;
        card_sess_state = 3;
        sched_unlock();
    }
    if (card_sess_state == 3) {
        sched_lock();
        card_sess_state = 0;
        ui_prompt_mode_flags &= (uint16_t)~0x200;
        sched_unlock();
    }
}

uint8_t call_mode_9465_select(void)
{
    uint8_t mode;
    uint8_t rv;
    uint8_t r3;

    rv = 0;
    if ((call_input_mode == 1 || (call_mode_flags_8c83 & 1) || (call_input_mode == 2 && !(ncc_dla_state_flags.b.craft_call_mode_flags & 4)))
        && !(((call_mode_flags_8c83 & 1) || (call_input_mode == 2 && !(ncc_dla_state_flags.b.craft_call_mode_flags & 4))) && (call_class_a.type & 0x0f) == 8)) {
        call_mode_8986 = (call_mode_8986 & 0xf0) | 0x0b;
        return 0;
    }
    call_record_publish();
    if ((call_class_a.status == 1 && !(call_class_a.flags & 1)) || (call_flags_8987 & 4))
        mode = 6;
    else
        mode = 1;
    call_mode_flags_8985 |= 4;
    if ((call_mode_flags_8985 & 4) || mode == 6) {
        r3 = tariff_load_by_mode(mode, route_triple_a);
        switch (r3) {
        case 0:
            if (call_class_a.type == 0x2f)
                call_class_a.type = call_mode_value_tbl[tariff_call_mode_idx[tariff_mode & 0x0f]];
            if (rate_type_is_0d())
                ui_prompt_mode_flags |= 0x4000;
            if (tariff_mode == 5)
                dial_class_variant = 1;
            if (tariff_mode == 6)
                dial_class_variant = 2;
            if ((call_class_a.type & 0xf0) == 0x40) {
                switch (tariff_mode) {
                case 5:
                    call_class_a.type = 0x44;
                    break;
                case 6:
                    call_class_a.type = 0x45;
                    break;
                }
            }
            call_route_finalize();
            if (call_mode_sel_code != 0xff || (call_flags_a & 8)) {
                if (call_route_select_index(call_mode_param_ee22[0]) != 0) {
                    ui_prompt_mode_flags |= 2;
                    call_flags_a |= 2;
                }
            }
            rv = 1;
            break;
        case 1:
        case 3:
        case 6:
            if (r3 != 6 && (line_flags_88f3 & 1) && (line_flags_88f3 & 2) && (call_msg_flags & 0x10) && !(call_msg_flags & 8)) {
                rv = 0;
                break;
            }
            ui_prompt_mode_flags |= 2;
            if (tariff_mode == 0)
                dial_class_variant = 1;
            else if (tariff_mode == 7)
                dial_class_variant = 2;
            else if (tariff_mode == 8)
                dial_class_variant = 0;
            else if (call_mode_flag_c4f7)
                dial_class_variant = 2;
            else
                dial_class_variant = 1;
            if ((call_class_a.type & 0xf0) == 0x40) {
                switch (tariff_mode) {
                case 5:
                    call_class_a.type = 0x44;
                    break;
                case 6:
                    call_class_a.type = 0x45;
                    break;
                }
            }
            if (tariff_mode == 8 || tariff_mode == 0)
                call_route_finalize();
            rv = 1;
            break;
        case 2:
        case 5:
            rv = 0;
            break;
        case 4:
            ui_prompt_mode_flags |= 2;
            if (call_mode_flag_c4f7)
                dial_class_variant = 2;
            else
                dial_class_variant = 1;
            rv = 1;
            break;
        }
    } else {
        ui_prompt_mode_flags |= 2;
        rv = 1;
    }
    return rv;
}

void call_mode_set_bit2_dispatch(void)
{
    if (call_phase != 2 && call_phase != 3 && call_phase != 0x10)
        return;
    if (ui_prompt_mode_flags & 4)
        return;
    ui_prompt_mode_flags |= 4;
    if (call_input_mode == 2) {
        ui_state_set(0x3c);
        ui_slot_ctl_post_0x11(5);
        return;
    }
    if (ui_prompt_mode_flags & 2) {
        call_record_publish();
        task_signal(TASK_DLA, 0x200);
        task_set_flags(TASK_CALL_UI_EVENTS, 1, task1c_flags_arg);
        task_signal(TASK_UI_CALL_EVENT, 0x200);
        task_signal(TASK_UI_CALL_INPUT, 0x200);
        line_event_notify(1);
    } else {
        task_signal(TASK_CALL_UI_EVENTS, 1);
    }
}

uint8_t call_timing_fetch(void)
{
    uint8_t ok;

    ok = 0;
    if ((ui_prompt_mode_flags & 2) != 0 || (call_event_flags & 0x80) == 0) {
        call_period_charge = 0;
        if ((ui_prompt_mode_flags & 0x4010) == 0) {
            tariff_ctx_start();
            call_period_charge = call_timing_block.b;
        }
        if (call_no_tariff_zero_rate_end() != 0)
            ok = 0;
        else
            ok = 1;
    }
    return ok;
}

uint8_t term_check_b(void)
{
    periph_phase_request_push(7);
    return 1;
}

uint8_t term_check_a(void)
{
    swipe_disable();
    return 1;
}

void tariff_time_override_apply(void)
{
    uint8_t res;

    res = 0;
    if (call_timing_block.c >= call_timing_block.a)
        call_timing_block.c = call_timing_block.c - call_timing_block.a;
    tariff_table_normalize((struct tar_ctx *)&call_timing_block);
    res = tariff_time_override_check((int32_t)call_timing_block.a + dl_schedule_timer_arg.sl, 0);
    tariff_override_ctx_load(res, (struct tar_ctx *)&call_timing_block);
}

void call_tmr_expire_restart(void)
{
    ui_prompt_elapsed.l = 0;
    call_msg_remaining_i16 = 0;
    call_acct_countdown_secs = 0;
    if (call_charge_accum_b <= 0) {
        call_rate_start_or_free();
        ui_prompt_mode_flags |= 0x80;
        task_signal(TASK_UI_CALL_EVENT, 0x80);
        tariff_load_by_mode(0x83, 0);
        tariff_time_override_apply();
        call_acct_countdown_secs = ui_prompt_elapsed.w.lo;
    }
}
