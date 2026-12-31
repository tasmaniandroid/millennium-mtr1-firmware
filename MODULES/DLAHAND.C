/* DLAHAND.C -- DLA hand-off: try complete/idle check/finish call, call result dispatch.
 * 14 C function(s).  MTR1 PBAXS05 form, adapted from the 2.11 module (window 7, 5000h-5CBEh).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct ring;
extern uint8_t cdr_pending_bank_busy();
extern void cdr_summary_by_req();

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCQDESC.H"
#include "NCCPROV.H"
#include "CFGTYPE.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "HW.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CDRSUM.H"
#include "DIASTR.H"
#include "DLAHAND.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "KUTIL.H"
#include "LINEND.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "RTCCAL.H"
#include "RTCDATE.H"
#include "STABLOCK.H"
#include "TMRSLOT.H"
#include "RNGREC.H"
/* prototypes from CFGEEP.H, DIGPACK.H, KIPC.H, RNGREC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags_cur(uint8_t timer, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */

#include <STRING.H>   /* memcpy: library calls */

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

#define ROM_0014 (*(uint32_t *)0x14)


/* ---- functions this module calls ---- */

extern uint8_t config_save(void *src, uint8_t off, uint16_t len);
extern void nibble_unpack(uint16_t dst, uint16_t src, uint8_t n);
extern void task_clear_flags4_locked(uint8_t task, uint16_t flags);
extern void task_signal_alt(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint16_t dla_handoff_try_complete(uint8_t code);
uint16_t dla_handoff_try_idle_check(uint8_t mode);
uint8_t ncc_pending_mask(uint8_t mask);
uint8_t dla_handoff_clear_state(uint8_t flag);
void dla_handoff_finish_call(void);
void line_call_state_update(uint16_t arg, uint8_t arg2);
void line_call_result_disp_fin();
uint8_t dla_request_by_mode(uint8_t mode);
uint16_t ncc_call_req_finish(void);
void ncc_tx_cancel(void);
void ncc_call_req_cancel_forced(void);
void dla_timer_request(uint8_t flag);
uint8_t ncc_tx_select(void);
int dla_handoff_check(uint16_t unused);

uint16_t dla_handoff_try_complete(uint8_t code)
{
    if (stream_guard == 0)
        return 1;
    if ((ui_cardslot_flags.b.lo & 0x10) != 0) {
        if (code != 8)
            return 0;
    }
    craft_op_msg_index = code;
    dla_handoff_finish_call();
    return 1;
}

uint16_t dla_handoff_try_idle_check(uint8_t mode)
{
    dla_handoff_idle_flag = 1;
    task_clear_flags4_locked(TASK_CALL_STATE, 0x30);
    task_clear_flags4_locked(TASK_CALL_UI_EVENTS, 3);
    if (mode != 2) {
        if ((ncc_call_req_cur.w & 0x18fe) != 0)
            return 0;
        if (stream_guard != 0 && (ui_cardslot_flags.b.ncc_call_req_flags & 3) != 0)
            return 0;
        if (mode == 0 && (dla_handoff_pending_a != 0 || dla_handoff_pending_b.b.lo != 0))
            return 0;
    }
    return dla_handoff_try_complete(7);
}

/* ncc_pending_mask: a ncc routine between dla routines -- the ROM places it here (link order kept) */

uint8_t ncc_pending_mask(uint8_t mask)
{
    if (dla_handoff_pending_a == 0 && dla_handoff_pending_b.b.lo == 0)
        return 0;
    return ncc_tx_build_flags & mask;
}

uint8_t dla_handoff_clear_state(uint8_t flag)
{
    stream_guard = 0;
    dla_handoff_flags &= 0xfd;
    if ((ui_cardslot_flags.b.lo & 0x10) != 0) {
        term_fault_word_b.b.lo |= 2;
        ui_cardslot_flags.b.lo &= 0xef;
        ncc_dla_state_flags.b.craft_call_mode_flags = (uint16_t)ncc_dla_state_flags.b.craft_call_mode_flags | 0x80;
    }
    if (((uint16_t)ncc_dla_state_flags.b.craft_call_mode_flags & 0x80) != 0)
        provision_flags_sync(1);
    if (flag == 0)
        stat_flags_update_by_op(0, 0);
}

void dla_handoff_finish_call(void)
{
    if (craft_op_msg_index != 0x0c)
        line_tdown_tone_stop_slots();
    if (dla_handoff_pending_a != 0 || dla_handoff_pending_b.b.lo != 0)
        ncc_session_reset();
    line_call_result_disp_fin(craft_op_msg_index, 0, 0);
}

void line_call_state_update(uint16_t arg, uint8_t arg2)
{
    line_tdown_tone_stop_slots();
    if (arg & 0xfff0) {
        line_call_result_disp_fin(4, arg, arg2);
        return;
    }
    line_retry_count = 0;
    craft_op_msg_index = 0;
    dla_handoff_clear_state(0);
    if (ui_cardslot_flags.b.lo & 8) {
        if (!ncc_session_flag_ee27)
            task_signal_alt(TASK_MENU, 0x2000);
        else
            task_signal_alt(TASK_MENU, 0x8000);
    }
    if (ncc_call_req_cur.w)
        ncc_call_req_finish();
}

void line_call_result_disp_fin(code)   /* K&R: ROM callers push (code, x, y) */
    uint8_t code;
{
    uint8_t mode;            /* ix-1 */
    uint8_t retry = 1;       /* ix-2 */

    dla_handoff_clear_state(1);
    craft_op_msg_index = code;
    if ((ui_cardslot_flags.b.lo & 8) != 0)
        task_signal(TASK_MENU, 0x4000);

    mode = 2;
    switch (code) {
    case 0xc:
        retry = 0;
    case 1:
    case 2:
    case 5:
    case 6:
        break;
    default:
    case 9:
    case 10:
        error_report(0x2030);
        /* fall through */
    case 3:
    case 4:
    case 0xb:
        if (line_retry_count++ < 2)
            mode = 1;
        break;
    case 7:
    case 8:
        retry = 0;
        mode = 2;
        break;
    }

    if (dla_handoff_retry_limit != 0) {
        if (retry != 0 && ncc_retry_index == dla_handoff_retry_limit) {
            stat_flags_update_by_op(3, 4);
            ncc_retry_index++;
            diag_inc_thunk(0xec9c);
        } else {
            stat_flags_update_by_op(0, 0);
            if (retry != 0 && ncc_retry_index < dla_handoff_retry_limit)
                ncc_retry_index++;
        }
    }

    if (retry != 0) {
        diag_inc_thunk(0xec94);
        if (ncc_call_event_counter != 0xff)
            ncc_call_event_counter++;
        if (ncc_tx_gate_enable_cfg != 0 && ncc_call_event_counter >= ncc_tx_gate_enable_cfg && ncc_tx_suppress_flag == 0)
            ncc_tx_suppress_flag = 1;
        if (ncc_call_event_limit_b != 0 && ncc_call_event_counter >= ncc_call_event_limit_b)
            event_flag_update(0x23, 1, 0);          /* a listing also shows (b9df - aade) as a leading value: arg path unclear */
        if (dial_flag_interval_cfg != 0 && ncc_call_event_counter >= dial_flag_interval_cfg)
            ncc_busy_flag_8bf7 = 1;
        if (ncc_call_event_limit_a != 0 && ncc_call_event_counter >= ncc_call_event_limit_a) {
            ncc_busy_flag_8bf7 = 0;
            stat_flags_update_by_op(3, 4);
            diag_inc_thunk(0xec9c);
            ncc_call_event_counter = 0;
            ncc_tx_suppress_flag = 0;
            ncc_call_req_active_flag = 1;
            boot_state_tab_master.ev_latched.ncc_call_status_flags_b4db &= 0xf7;
            ncc_call_status_flags_b4c5 &= 0xf7;
            boot_state_tab_copy_b.ev_pend_c.ncc_call_status_flags_b4ba |= 0x08;
        }
    }

    ncc_call_req_pend = (uint16_t)((ncc_call_req_pend & 0xfffe) | ncc_call_req_cur.w);

    if ((ncc_call_req_pend & 0x700) != 0) {
        if (dla_handoff_idle_flag == 0 && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) != 0) {
            if ((ncc_call_req_pend & 0x400) != 0) {
                task_signal(TASK_CALL_STATE, 0x20);
                if ((dial_pack_flags_8a9c & 4) != 0)
                    task_signal_grp(TASK_UI_CALL_SCREEN, 0x8000);
            }
            if ((ncc_call_req_pend & 0x200) != 0) {
                task_signal(TASK_CALL_UI_EVENTS, 2);
                task_signal_grp(TASK_UI_CALL_SCREEN, 0x1000);
            }
        }
        ncc_call_req_pend &= 0xf8ff;
        mode = 2;
    }

    ncc_call_req_cur.w = 0;
    if (ncc_call_req_pend == 0) {
        if ((term_fault_word_b.b.lo & 4) == 0)
            return;
        ncc_call_req_pend |= 0x10;
    }
    dla_request_by_mode(mode);
}

uint8_t dla_request_by_mode(uint8_t mode)
{
    if (mode != 0) {
        if ((ui_cardslot_flags.b.lo & 8) == 0) {
            if ((term_fault_word_b.b.lo & 4) != 0 && mode == 1)
                mode = 2;
            if (mode == 1)
                task_set_flags(TASK_DLA, 1, 0xc8);
            else
                dla_timer_request(0);
        }
    }
}

uint16_t ncc_call_req_finish(void)
{
    uint8_t i, sum;

    if (ncc_retry_index != 0) {
        ncc_retry_index = 0;
        stat_flags_update_by_op(4, 4);
    }
    if (ncc_call_req_active_flag == 1) {
        ncc_busy_flag_8bf7 = 0;
        ncc_call_event_counter = 0;
        ncc_tx_suppress_flag = 0;
        ncc_call_req_active_flag = 0;
        stat_flags_update_by_op(4, 4);
        boot_state_tab_master.ev_latched.ncc_call_status_flags_b4db &= 0xf7;
        ncc_call_status_flags_b4c5 &= 0xf7;
        boot_state_tab_copy_b.ev_pend_c.ncc_call_status_flags_b4ba |= 8;
    }
    switch (ncc_call_req_cur.w) {
    case 0x200:
        if (dla_handoff_idle_flag == 0 && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) != 0) {
            if (ncc_tx_pending_flag == 0)
                task_signal(TASK_CALL_UI_EVENTS, 2);
            else
                task_signal(TASK_CALL_UI_EVENTS, 1);
        }
        dla_timer_request(1);
        break;
    case 0x400:
        if (dla_handoff_idle_flag == 0 && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) != 0) {
            if (ncc_call_req_pending_flag == 0)
                task_signal(TASK_CALL_STATE, 0x20);
            else
                task_signal(TASK_CALL_STATE, 0x10);
        }
        dla_timer_request(1);
        break;
    case 0x1000:
        if (ncc_session_flag_ee27 == 0)
            craft_status_bytes.raw[(uint8_t)(ncc_call_reason_code - 0x28)] = 0;
        sum = 0;
        for (i = 0; i < 8; i++) {
            if (craft_status_bytes.raw[i] != 0) {
                if (tbl_entry_find_by_key(i + 0x28) == 0) {
                    error_report(0x2035);
                    craft_status_bytes.raw[i] = 0;
                }
            }
            if ((craft_status_bytes.raw[i] & 0x80) == 0)
                sum |= craft_status_bytes.raw[i] & 0x7f;
        }
        if (sum == 0)
            ui_cardslot_flags.b.ncc_call_req_flags &= 0xfb;
        else if ((ui_cardslot_flags.b.lo & 8) == 0)
            ncc_call_req_pend |= 0x1000;
        break;
    case 0x800:
        ui_cardslot_flags.b.ncc_call_req_flags &= 0xfc;
        if (ncc_queue_pending(&ncc_alarm_queue.d, 1) == 0) {
            ncc_dla_state_flags.b.lo &= 0xdf;
            ncc_call_req_pend &= 0xf7ff;
        } else {
            ncc_call_req_pend |= 0x800;
        }
        break;
    case 0x2000:
        ncc_call_req_cancel_forced();
        break;
    case 0x20:
        nvram_time_window_adjust(0);
        ncc_call_event_counter = 0;
        ncc_tx_suppress_flag = 0;
        boot_state_tab_master.ev_latched.ncc_call_status_flags_b4db &= 0xf7;
        ncc_call_status_flags_b4c5 &= 0xf7;
        boot_state_tab_copy_b.ev_pend_c.ncc_call_status_flags_b4ba |= 8;
    case 0x10:
        ncc_tx_cancel();
        break;
    case 0x40:
        if (ncc_queue_pending(&ncc_maint_queue.d, 1) == 0)
            ncc_dla_state_flags.b.lo &= 0xbf;
        else
            ncc_call_req_pend |= 0x40;
        break;
    case 0x80:
        if ((ncc_dla_state_flags.b.lo & 4) == 0)
            stats_record_clear_and_seal();
        break;
    case 0x100:
        break;
    }
    return ncc_call_req_cur.w = 0;
}

void ncc_tx_cancel(void)
{
    ncc_call_req_cancel_forced();
    if (ncc_session_flag_ee2e == 0) {
        ncc_call_req_pend &= 0xffef;
        ncc_dla_state_flags.b.lo &= 0x7f;
        timer_cancel(TASK_DLA, 0x10, 0xc000);
        task_clear_flags4_locked(TASK_DLA, 0x10);
    }
}

void ncc_call_req_cancel_forced(void)
{
    ncc_call_req_pend &= 0xdfff;
    timer_cancel(TASK_DLA, 0x2000, 0xc000);
    task_clear_flags4_locked(TASK_DLA, 0x2000);
}

/* dla_timer_request: a dla routine between ncc routines -- the ROM places it here (link order kept) */

void dla_timer_request(uint8_t flag)
{
    if (ncc_call_req_pend != 0) {
        if (flag == 0 || (ncc_call_req_pend & 0xf8ff) != 0) {
            rtc_field_to_epoch_5((route_entry_pool.raw + 599), &timer_now.l);
            if (timer_now.l == 0)
                timer_now.l = ROM_0014;
            timer_slot_start(TASK_DLA, 0x8000, TREQ_RTC_RELATIVE, (uint16_t)&timer_now.l, 0, 0);
        }
    }
}

/* ncc_tx_select: a ncc routine between dla routines -- the ROM places it here (link order kept) */

uint8_t ncc_tx_select(void)
{
    uint8_t i;

    if (ncc_call_req_cur.w != 0)
        ncc_call_req_finish();

    if ((ncc_call_req_pend & 0x2000) != 0) {
        ncc_call_req_cur.w = 0x2000;
        ncc_call_reason_code = 0x24;
    } else if ((ncc_call_req_pend & 0x800) != 0 && (ui_cardslot_flags.b.ncc_call_req_flags & 1) != 0) {
        ncc_call_req_cur.w = 0x800;
        ncc_call_reason_code = 7;
    } else if ((ncc_call_req_pend & 0x700) != 0) {
        if ((ncc_call_req_pend & 0x200) != 0) {
            ncc_tx_pending_flag = 0;
            ncc_tx_build_flags &= 0xfd;
            ncc_call_req_cur.w = 0x200;
            ncc_call_reason_code = 0x3f;
        } else if ((ncc_call_req_pend & 0x400) != 0) {
            ncc_tx_build_flags &= 0xfe;
            ncc_call_req_cur.w = 0x400;
            ncc_call_reason_code = 2;
            ncc_call_req_pending_flag = 0;
        } else {
            error_report(0x1c28);            /* returns; falls on with the stale selection (asm) */
        }
        if ((ui_cardslot_flags.b.lo & 1) == 0) {
            ncc_call_req_pend &= (uint16_t)~ncc_call_req_cur.w;
            ncc_call_req_finish();
            return 0;
        }
    }

    if (ncc_call_req_cur.w == 0 && (ncc_call_req_pend & 0x1000) != 0) {
        for (i = 0; i < 8; i++) {
            if ((craft_status_bytes.raw[(uint8_t)(7 - i)] & 0x7f) != 0 && (craft_status_bytes.raw[(uint8_t)(7 - i)] & 0x80) == 0) {
                ncc_call_reason_code = (uint8_t)(7 - i) + 0x28;
                if (tbl_entry_find_by_key(ncc_call_reason_code) != 0) {
                    ncc_call_req_cur.w = 0x1000;
                    ncc_call_reason_code_copy = ncc_call_reason_code;
                    ncc_tx_slot_sel = craft_status_bytes.raw[(uint8_t)(7 - i)];
                    break;
                }
                error_report(0x2035);
                craft_status_bytes.raw[(uint8_t)(7 - i)] = 0;
            }
        }
        if (ncc_call_req_cur.w == 0)
            ncc_call_req_pend &= 0xefff;
    }

    if (ncc_call_req_cur.w == 0) {
        if ((ncc_call_req_pend & 0x800) != 0)      { ncc_call_req_cur.w = 0x800; ncc_call_reason_code = 7; }
        else if ((ncc_call_req_pend & 0x80) != 0)  { ncc_call_req_cur.w = 0x80;  ncc_call_reason_code = 0x33; }
        else if ((ncc_call_req_pend & 0x20) != 0)  { ncc_call_req_cur.w = 0x20;  ncc_call_reason_code = 8; ncc_dla_state_flags.b.lo |= 0x80; }
        else if ((ncc_call_req_pend & 0x10) != 0)  { ncc_call_req_cur.w = 0x10;  ncc_call_reason_code = 9; ncc_dla_state_flags.b.lo |= 0x80; }
        else if ((ncc_call_req_pend & 0x40) != 0)  { ncc_call_req_cur.w = 0x40;  ncc_call_reason_code = 6; }
        else                                       { ncc_call_reason_code = 0; }
    }

    ncc_call_req_pend &= (uint16_t)~ncc_call_req_cur.w;
    return ncc_call_reason_code;
}

int dla_handoff_check(uint16_t unused)
{
    if (ncc_queue_pending(&ncc_alarm_queue.d, 0) != 0)
        event_grp23.b.menu_event_flags |= 8;
    if (ncc_queue_pending(&ncc_maint_queue.d, 0) != 0)
        event_grp23.b.queue_events |= 0x40;
    if ((event_grp23.w & 0x7fff) != 0) {
        ncc_call_req_pend |= event_grp23.w & 0x7fff;
        if (event_grp23.b.menu_event_flags & 0x10)
            ncc_call_req_pend |= 0x2000;
        if (event_grp23.b.menu_event_flags & 0x40) {
            if (cdr_list_ring.f.stored.u != 0 && (ui_cardslot_flags.b.lo & 8) == 0)
                ncc_call_req_pend |= 0x1000;
            ncc_call_req_pend &= 0xbfff;
        }
        if (event_grp23.b.menu_event_flags & 7) {
            if ((ui_cardslot_flags.b.lo & 1) == 0)
                ncc_call_req_pend |= 0x2000;
            dla_handoff_idle_flag = 0;
        }
        if (ncc_call_req_pend & 0x10)
            ncc_dla_state_flags.b.lo |= 0x80;
        if (ncc_call_req_pend & 0x800)
            ncc_dla_state_flags.b.lo |= 0x20;
        if (ncc_call_req_pend & 0x40)
            ncc_dla_state_flags.b.lo |= 0x40;
    }
    if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x40) == 0 && event_grp0.w == 0)
        return 0;
    if (event_grp0.b.ctl_events & 0x10) {
        dla_handoff_finish_call();
        return 0;
    }
    if ((ncc_call_req_pend == 0 && ncc_call_req_cur.w == 0) || (config_image.sig2 != 0x1f2e && (ui_cardslot_flags.b.lo & 8) == 0)) {
        if (stream_guard != 0)
            dla_handoff_try_complete(8);
        return 0;
    }
    switch (stream_guard) {
    case 0:
        if ((dla_handoff_retry_limit = dla_handoff_limit_c6dd) == 0)
            dla_handoff_retry_limit = 0;
        if (((dla_handoff_flags & 1) == 0 || (ncc_call_req_pend & 0x700) != 0) && call_state != 0xf) {
            stream_guard = 1;
            dla_handoff_flags |= 2;
            if (call_end_cleanup_signal() == 0)
                dla_handoff_finish_call();
        } else {
            craft_op_msg_index = 0xc;
            dla_handoff_finish_call();
        }
        break;
    case 1:
        if ((event_grp0.b.ctl_events & 0x40) == 0)
            break;
        modem_write_cr0_1b_cr3_00();
        if (dla_handoff_pending_flag != 0) {
            stream_guard = 2;
            task_signal_grp(TASK_DLA, 0x20);
            return 0;
        }
        event_grp0.b.ctl_events |= 0x20;
    case 2:
        if (event_grp0.b.ctl_events & 0x20) {
            dla_handoff_status = 2;
            if (ui_cardslot_flags.b.lo & 8)
                task_signal(TASK_MENU, 0x1000);
            if ((ncc_call_req_pend & 0xfffe) != 0) {
                ncc_call_req_pend &= 0xfffe;
                stream_guard = 4;
                task_signal(TASK_NCC_SESSION, 0x1004);
            } else {
                stream_guard = 3;
                task_set_flags_cur(2, 0xbb8);
            }
        }
        break;
    case 3:
        if ((ncc_call_req_pend & 0xfffe) != 0) {
            ncc_call_req_pend &= 0xfffe;
            stream_guard = 4;
            task_signal(TASK_NCC_SESSION, 0x1004);
        } else if (event_grp0.b.ctl_events & 2) {
            ncc_call_req_pend &= 0xfffe;
            dla_handoff_clear_state(0);
            line_tdown_tone_stop_slots();
        }
        break;
    case 4:
        if (ncc_call_req_cur.w == 0)
            dla_request_by_mode(1);
        break;
    }
    return 0;
}
