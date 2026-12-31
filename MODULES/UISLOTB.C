/* UISLOTB.C -- MTR1 (PBAXS05) window 9, 70D2h-7323h: periph_ui_event_handler_task14, the task-14h (peripheral UI)
 * event handler.
 * 2.11 counterpart: UISLOT.C periph_ui_event_handler_task14 (a separate object here, after UIDISPB).
 *
 * MTR1 differences from 2.11: the message word cells (86EAh current, 86ECh pending, 86EBh table select) are bytes;
 * the dispatch is on ui_msg_state as in 2.11 (cases 0-4, default error 52h/2030h + speech_prompt_state_reset).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
void speech_phrase_strobe(void);
void msg_table_select_and_expand(uint16_t idx);
void p40_clear_bit3(void);

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXDEV.H"
#include "CALCLTBL.H"
#include "EVTFLAG.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "TMRSLOT.H"
#include "UISLOT.H"

#include <STRING.H>   /* memcpy: library calls */

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* ---- functions this module calls ---- */

/* ---- RAM cells this module uses (MTR1) ---- */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
int periph_ui_event_handler_task14(uint16_t unused);

int periph_ui_event_handler_task14(uint16_t unused)
{
    if ((event_grp0.b.ctl_events & 8) || (event_grp23.b.queue_events & 1))
        ui_msg_request(ui_msg_id, ui_slot_word_cur);
    if (event_grp0.b.ctl_events & 2) {
        msg_table_select_and_expand(ui_slot_table_sel = ui_slot_word_pend);
        task_set_flags(TASK_PERIPH_UI, 1, 10);
        ui_msg_state = 3;
    }
    if (event_grp23.w & 0x800) {
        timer_cancel(TASK_PERIPH_UI, 0x1000, 0xc000);
        if (periph_ui_task14_busy != 0) {
            periph_ui_task14_busy = 0;
            event_flag_update(10, 0, 0);
        }
    }
    if (event_grp23.w & 0x1000) {
        event_flag_update(10, 1, 0);
        periph_ui_task14_busy = 1;
    }
    switch (ui_msg_state) {
    case 0:
        break;
    case 1:
        if (event_grp0.b.ctl_events & 1)
            speech_phrase_strobe();
        if (event_grp23.w & 0x800) {
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            msg_table_select_and_expand(0xa2);
            speech_phrase_strobe();
        }
        if (event_grp23.w & 0x800) {
            msg_table_select_and_expand(ui_slot_table_sel);
            task_set_flags(TASK_PERIPH_UI, 1, 10);
            ui_msg_state = 3;
        }
        break;
    case 3:
        if ((event_grp0.w & 0x80) && (ui_msg_flags & 1))
            msg_table_select_and_expand(ui_slot_table_sel);
        if (event_grp0.b.ctl_events & 1) {
            speech_phrase_strobe();
            timer_slot_start(TASK_PERIPH_UI, 0x1000, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 0x3c, 0, 0);
            ui_msg_state = 4;
        }
        break;
    case 4:
        if ((event_grp0.w & 0x80) && (ui_msg_flags & 1)) {
            msg_table_select_and_expand(ui_slot_table_sel);
            task_set_flags(TASK_PERIPH_UI, 1, 10);
            ui_msg_state = 3;
            break;
        }
        if (event_grp23.w & 0x800) {
            evt_bcast_pending_set(8);
            if (ui_msg_flags & 4) {
                msg_table_select_and_expand(0xa0);
                task_set_flags(TASK_PERIPH_UI, 1, 10);
                ui_msg_state = 1;
            } else {
                call_evcodes_29_2a_28_arg(0);
                ui_msg_state = 0;
            }
            if (ui_msg_flags & 0x10)
                task_set_flags(TASK_PERIPH_UI, 2, ui_task14_arg_c701);
            else
                ui_msg_flags &= 0xfe;
        }
        break;
    default:
        error_report(0x52);
        error_report(0x2030);
        speech_prompt_state_reset();
        break;
    }
    return 0;
}
