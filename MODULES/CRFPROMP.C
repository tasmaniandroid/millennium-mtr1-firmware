/* CRFPROMP.C -- Craft make-answer-call operation (MTR1 PBAXS05, window 4 7EEAh-7FEEh).
 * 1 C function(s).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "HW.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CRFMENU.H"
#include "DTMEVT.H"
#include "HWBOOT.H"
#include "TMRSLOT.H"

/* ---- functions this module calls ---- */
extern void context_push();

/* ---- functions defined in this module ---- */
uint8_t craft_op_make_answer_call(uint8_t op, uint8_t key);

uint8_t craft_op_make_answer_call(uint8_t op, uint8_t key)
{
    if (op == 3) {
        if (key == 1)
            task11_reinit_status(0);
        return 0;
    }
    switch (craft_op_step) {
    case 1:
        maint_state_regs_setup(1);
        ncc_dla_state_flags.b.craft_call_mode_flags |= 0x41;
        ui_language = ui_screen_cfg_flags & 1;
        stat_flags_update_by_op(0, 0);
        context_push(TASK_TERMINAL_STATUS, 0x20, 0);
        if (craft_op_answer_flags.b.lo & 0x80)
            dtmf_sess_event_flags_hdlr(4);
        if (!craft_session_active)
            timer_slot_start(TASK_MENU, 0x100, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_session_tmo, 0, 0);
        break;
    case 2:
        if (key == 0x62) {
            timer_cancel(TASK_MENU, TREQ_ABSOLUTE, TREQ_ANY_CLASS);
            break;
        }
        if (key == 0x60) {
            ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbe;
            context_push(TASK_TERMINAL_STATUS, 0x40, 0);
            if (craft_op_answer_flags.b.lo & 0x80)
                dtmf_sess_event_flags_hdlr(4);
            task11_status_timer_arm();
            return 1;
        }
        break;
    }
    craft_op_step = 2;
    task11_clear_lo4_flags(0x0f);
    return 0;
}
