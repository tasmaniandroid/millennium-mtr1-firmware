/* SVCMODE.C -- MTR1 (PBAXS05) window 8, 6A40h-72CCh: service / limited-service / out-of-service mode
 * handling: terminal status commit (task 15h), service message selection and display, language cycle,
 * enter/leave helpers for the limited-service, out-of-service and degraded modes, operating-mode recalculation.
 * 15 C functions.  2.11 counterpart: SVCMODE.C (functions in the same order).
 *
 * MTR1 differences from 2.11:
 *  terminal_status_commit: no modreg_init_all / lrec_noop_stub calls; install-mode copy reads install_mode_cur
 *    (2.11 config_image.install_mode); the terminal-status cell 8C7Eh is named svc_terminal_status here because the
 *    name svc_terminal_status is already booked for the validator-status cell 8008h by other MTR1 modules.
 *  service_limited_enter: ui_mode_phase_request = 3 is set last (2.11 first).
 *  service_msg_by_mode: language reload from the config byte DF22h bit 0 (ui_language) in place of
 *    config_sel_init_b; message codes 1Ch / 0FEh (2.11 46h / 1Ch); no call_state test after code 6.
 *  service_msg_display: message 1Ch takes the 2.11 46h branch; the 0FEh date line starts at column 6 and prints
 *    day-month-year (2.11: 19/20 century prefix, year-month-day at column 5).
 *  service_msg_language_cycle: ui_language toggled inline (2.11 config_sel_cycle_next_b), compared with DF22h bit 0.
 *  service_mem_bad_enter: clears rec_b2d8_hdr, call_stats_record_ptr, index_image_hdr, rec_b2d2_hdr (2.11 also
 *    rec_b2d6_hdr).
 *  service_oos_enter: no cmd_cursor_rescan_hdlr_0e call.
 *  service_ui_enable_apply: no term_all_clear_pending_set (2.11 helper is not present); the clear-due latch
 *    posts event 63h directly.
 *  service_degrade_leave: no argument and no all_clear_event_post (inline event 63h post).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes (SC180 emits externs in
   reverse order of first declaration -- do not reorder) */

/* the MTR1 terminal-status cell 8C7Eh (2.11 terminal_status): the plain name is booked for the validator
   status cell 8008h elsewhere in the tree */

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "NCCRECS.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "HW.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALENDCK.H"
#include "CALEVDSP.H"
#include "DTMEVT.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "LRCSTATE.H"
#include "RATMSG.H"
#include "SVCMODE.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "VFDDRV.H"
#include "UIDISP.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
union index_image_hdr_u_v { uint16_t w; uint8_t *p; };
#define index_image_hdr (*(union index_image_hdr_u_v *)&index_image_hdr)   /* index_image_hdr: this module's view of the cell */

/* ---- functions this module calls ---- */

extern void context_push(uint16_t a, uint16_t b, uint16_t c);
extern void task_clear_flags(uint16_t task, uint16_t flags);
extern void task_or_byte6(uint16_t a, uint16_t b);
extern void task_set_flags(uint16_t task, uint16_t grp, uint16_t delay);
extern void task_signal(uint16_t task, uint16_t ev);
extern void task_signal_grp(uint16_t a, uint16_t b);

/* ---- RAM cells this module uses that the shared headers do not name (MTR1 addresses) ---- */
   /* e96a  sealed index image checksum pointer; 0 = invalid */

/* ---- functions defined in this module ---- */
int terminal_status_commit(void);
void service_limited_enter(void);
void service_limited_ui_suspend(void);
void service_limited_ui_resume(void);
void service_msg_by_mode(uint8_t m);
void service_mem_bad_enter(void);
void service_noop_stub(void);
void service_oos_enter(void);
void service_oos_leave(void);
void service_ui_enable_apply(void);
void service_degrade_enter(void);
void service_degrade_leave(void);
void service_op_mode_recalc(void);

int terminal_status_commit(void)
{
    uint8_t prev;

    if (event_grp23.b.queue_events & 0x10) {
        terminal_status_phase = 2;
        service_limited_flag = 1;
        task_signal(TASK_PERIPH_MAIN, 0x400);
        svc_terminal_status = 0;
        service_msg_prev_code = 0;
    } else
        service_limited_flag = 0;
    if (terminal_status_phase == 0)
        return 0;
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xe7;
    terminal_status_shadow &= 0xef;
    if (ui_cardslot_flags.b.lo & 8) {
        if (!(event_grp23.b.queue_events & 0xf7))
            return 0;
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 1))
            terminal_status_shadow |= 0x10;
    }
    prev = svc_terminal_status;
    svc_terminal_status = terminal_status_shadow;
    if (service_limited_flag) {
        if (svc_terminal_status & 0x80) {   /* fault event 23 (RAM defective; public alarm-table label) */
            service_mem_bad_enter();
            service_oos_enter();
            call_mode_flags_8c83 &= 0xfe;
        } else if (svc_terminal_status & 0x50) {
            service_oos_enter();
            call_mode_flags_8c83 &= 0xfe;
        } else
            service_oos_leave();
        terminal_status_phase = 3;
        service_msg_by_mode(8);
        return 0;
    }
    if (svc_terminal_status == 0)
        ui_mode_phase_request = install_mode_cur;
    if (svc_terminal_status & 0x80) {
        if ((event_grp23.b.queue_events & 0x40) || !(prev & 0x80)) {
            service_mem_bad_enter();
            service_oos_enter();
            call_mode_flags_8c83 &= 0xfe;
            service_msg_by_mode(8);
            return 0;
        }
    }
    if (!(svc_terminal_status & 0x80) && ((event_grp23.b.queue_events & 0x20) || (prev & 0x80)))
        service_noop_stub();
    if (!(svc_terminal_status & 0x50) && !(prev & 4)) {
        if (svc_terminal_status & 4) {
            if (!(input_status_b4c4 & 1) && (svc_terminal_status & 3) == 3 && !(svc_terminal_status & 0x10)) {
                call_mode_flags_8c83 |= 1;
                service_limited_enter();
                service_msg_by_mode(8);
                return 0;
            }
            if (call_mode_flags_8c83 & 1) {
                service_limited_ui_suspend();
                service_msg_by_mode(0x80);
            }
        } else
            call_mode_flags_8c83 &= 0xfe;
    }
    if ((svc_terminal_status & 0x50) && ((event_grp23.b.queue_events & 0x40) || !(prev & 0x40))) {
        call_mode_flags_8c83 &= 0xfe;
        service_oos_enter();
        service_msg_by_mode(8);
        return 0;
    }
    if (!(svc_terminal_status & 4) && ((event_grp23.b.queue_events & 0x20) || (prev & 4))) {
        call_mode_flags_8c83 &= 0xfe;
        service_limited_ui_resume();
    } else if (!(svc_terminal_status & 0x50) && ((event_grp23.b.queue_events & 0x20) || (prev & 0x50))) {
        if (svc_terminal_status & 4) {
            call_mode_flags_8c83 |= 1;
            service_limited_enter();
            service_msg_by_mode(8);
            return 0;
        } else
            service_oos_leave();
    } else if (!(svc_terminal_status & 0xf0)) {
        if ((svc_terminal_status & 3) && ((event_grp23.b.queue_events & 0x40) || !(prev & 3)))
            service_degrade_enter();
        else if (!(svc_terminal_status & 3) && ((event_grp23.b.queue_events & 0x20) || (prev & 3)))
            service_degrade_leave();
        if (ui_mode_phase_request == 3) {
            if (ncc_dla_state_flags.b.craft_call_mode_flags & 4) {
                ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfb;
                if (craft_session_active == 0)
                    swipe_state_clear();
            }
        } else if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
            if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 4)) {
                ncc_dla_state_flags.b.craft_call_mode_flags |= 4;
                context_push(TASK_SWIPE, 0x80, 0);
                swipe_disable();
            }
        }
    }
    event_grp23.b.queue_events |= event_grp0.b.ctl_events & 3;
    if (event_grp23.b.queue_events & 7)
        service_msg_by_mode(event_grp23.b.queue_events);
    else if (svc_terminal_status & 0xf0)
        service_msg_by_mode(0x80);
    return 0;
}

void service_limited_enter(void)
{
    ncc_dla_state_flags.b.craft_call_mode_flags |= 0x20;
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfb;
    swipe_state_clear();
    ui_cardslot_flags.b.ncc_call_req_flags &= 0xbf;
    if (craft_session_active == 0) {
        if (!(ui_cardslot_flags.b.lo & 8))
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x4000);
        if (!(svc_terminal_status & 0x10))
            svc_fault_clear_due = 1;
    }
    call_end_disp_by_flag_arg(service_limited_flag);
    dtmf_sess_event_flags_hdlr(9);
    ui_mode_phase_request = 3;
}

void service_limited_ui_suspend(void)
{
    if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || service_limited_flag) {
        call_end_periph_ph_teardown(service_limited_flag);
        dtmf_event_flags_update(4);
    }
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xdf;
    ui_cardslot_flags.b.ncc_call_req_flags &= 0xbf;
    if (!(svc_terminal_status & 0x10))
        svc_fault_clear_due = 1;
}

void service_limited_ui_resume(void)
{
    if (!(ui_cardslot_flags.b.lo & 8) || (ncc_dla_state_flags.b.craft_call_mode_flags & 1)) {
        service_op_mode_recalc();
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
            ncc_dla_state_flags.b.craft_call_mode_flags |= 0x20;
        service_ui_enable_apply();
    }
}

void service_msg_by_mode(uint8_t m)
{
    uint8_t  code;
    uint16_t val;

    if (ui_cardslot_flags.b.lo & 8) {
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 1))
            goto L2;
    }
    if ((svc_terminal_status & 0xf0) == 0)
        goto L2;
    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
        goto L3;
L2:
    if (call_mode_flags_8c83 & 1)
        service_msg_prev_code = 6;
    else {
        service_msg_prev_code = 0;
        return;
    }
L3:
    if (m & 1)
        ui_language = ui_screen_cfg_flags & 1;
    if (m & 0x88) {
        if (!(input_status_b4c4 & 1) || (ui_cardslot_flags.b.lo & 8)) {
            if (call_mode_flags_8c83 & 1) {
                code = 6;
                val = 0x1c;
            } else {
                code = 1;
                val = 0xfe;
            }
        } else if (ncc_dla_state_flags.b.lo & 1) {
            if (config_image.sig2 == 0x1f2e) {
                code = 2;
                val = 0x23;
            } else {
                code = 5;
                val = 0xff;
            }
        } else if (config_image.sig2 == 0x1f2e) {
            code = 3;
            val = 0x23;
        } else {
            code = 4;
            val = 0x22;
        }
        if (m == 8 || code != service_msg_prev_code) {
            service_msg_display(val);
            service_msg_prev_code = code;
            if (service_msg_prev_code == 3)
                task_set_flags(TASK_TERMINAL_STATUS, 2, ui_menu_timeout_ticks);
            return;
        }
    }
    if ((m & 2) && service_msg_prev_code == 3) {
        if (service_msg_code == 0x23)
            service_msg_display(0x22);
        else
            service_msg_display(0x23);
        task_set_flags(TASK_TERMINAL_STATUS, 2, ui_menu_timeout_ticks);
    } else if ((m & 1) || ((m & 4) && service_msg_prev_code == 1))
        service_msg_display(service_msg_code);
}

void service_msg_display(uint16_t a)
{
    service_msg_code = a;
    if (service_msg_code != 0xff) {
        if (a == 0x1c) {
            if (call_input_mode == 0) {
                ui_state_set_clear_aux(0x1c);
                rate_msg_stop();
            } else {
                task_clear_flags(TASK_UI, 4);
                ui_state_set(0x45);
            }
        } else
            ui_state_set(a);
    } else
        vfd_clear_screen();
    switch (service_msg_code) {
    case 0xfe:
        if (ui_cardslot_flags.b.lo & 1) {
            vfd_set_cursor(6);
            vfd_put_int_base(rtc_date_time_bytes.f.rtc_day, 10, 2);
            vfd_put_char(0x2d);
            vfd_put_int_base(rtc_date_time_bytes.f.rtc_month, 10, 2);
            vfd_put_char(0x2d);
            vfd_put_int_base(rtc_date_time_bytes.raw[0] % 100, 10, 2);
        }
        break;
    case 0x23:
        vfd_ctrl_cmd(0x16, 0);
        vfd_ctrl_cmd(0x16, 0x13);
        vfd_ctrl_cmd(0x16, 0x14);
        vfd_ctrl_cmd(0x16, 0x27);
        break;
    }
}

void service_msg_language_cycle(void)
{
    ui_language = (1 - ui_language) & 1;
    if (ui_language != (ui_screen_cfg_flags & 1))
        task_set_flags(TASK_TERMINAL_STATUS, 1, service_msg_language_timeout);
    service_msg_display(service_msg_code);
}

void service_mem_bad_enter(void)
{
    call_rec_ptr_e972.w = 0;
    call_stats_record_ptr.w = 0;
    index_image_hdr.w = 0;
    rec_b2d2_hdr.w = 0;
    ui_mode_phase_request = 0;
}

void service_noop_stub(void) { }

void service_oos_enter(void)
{
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfb;
    swipe_state_clear();
    if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || service_limited_flag) {
        call_end_periph_ph_teardown(service_limited_flag);
        dtmf_event_flags_update(4);
    }
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xdf;
    ui_mode_phase_request = 0;
    ui_cardslot_flags.b.ncc_call_req_flags &= 0xbf;
    if (!(svc_terminal_status & 0x10))
        svc_fault_clear_due = 1;
}

void service_oos_leave(void)
{
    if (!(ui_cardslot_flags.b.lo & 8) || (ncc_dla_state_flags.b.craft_call_mode_flags & 1)) {
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
            ncc_dla_state_flags.b.craft_call_mode_flags |= 0x20;
            service_op_mode_recalc();
            if ((call_mode_flags_8c83 & 1) && (svc_terminal_status & 3) == 3 && svc_fault_clear_due == 1)
                ui_mode_phase_request = 3;
            service_ui_enable_apply();
        }
    }
}

void service_ui_enable_apply(void)
{
    if (ui_mode_phase_request != 3) {
        ncc_dla_state_flags.b.craft_call_mode_flags |= 4;
        context_push(TASK_SWIPE, 0x80, 0);
    }
    if (service_limited_flag == 0 || (ui_cardslot_flags.b.ncc_call_req_flags & 0x40))
        swipe_state_clear();
    if (service_limited_flag == 0 && svc_fault_clear_due == 1) {
        if ((svc_terminal_status & 3) == 0 && !(boot_state_tab_master.ev_latched.svc_ui_status_flags & 1)) {
            event_flag_update(0x63, 1, 0);
            svc_fault_clear_due = 0;
        }
        if (line_call_step_counter >= line_call_step_retry_limit) {
            line_call_step_counter = 0;
            event_flag_update(0x22, 0, 0);
        }
    }
    call_end_disp_by_flag_arg(service_limited_flag);
    dtmf_sess_event_flags_hdlr(9);
    ui_cardslot_flags.b.ncc_call_req_flags &= 0xbf;
}

void service_degrade_enter(void)
{
    service_op_mode_recalc();
    if (craft_session_active == 0) {
        task_signal_grp(TASK_UI_CALL_SCREEN, 0x4000);
        if (!(svc_terminal_status & 0x10))
            svc_fault_clear_due = 1;
    }
}

void service_degrade_leave(void)
{
    service_op_mode_recalc();
    if (craft_session_active == 0) {
        if (ui_mode_phase_request != 3 && !(ncc_dla_state_flags.b.craft_call_mode_flags & 4)) {
            ncc_dla_state_flags.b.craft_call_mode_flags |= 4;
            context_push(TASK_SWIPE, 0x80, 0);
            task_or_byte6(TASK_UI_CALL_SCREEN, 0x40);
        }
        task_signal_grp(TASK_UI_CALL_SCREEN, 0x4000);
        if (svc_fault_clear_due == 1) {
            event_flag_update(0x63, 1, 0);
            svc_fault_clear_due = 0;
        }
    }
}

void service_op_mode_recalc(void)
{
    uint8_t t;
    t = install_mode_phase_map[install_mode_cur] & ~(svc_terminal_status & 3);
    ui_mode_phase_request = install_mode_phase_map[t];
}
