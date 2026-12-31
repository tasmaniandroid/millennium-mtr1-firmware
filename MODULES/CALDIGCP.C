/* CALDIGCP.C -- MTR1 (PBAXS05) window 4, 5000h-509Eh: call teardown (task-slot clear, then idle state).
 * 2.11 counterpart: CALDIGCP.C.  MTR1 differences: the module holds only the two teardown functions
 * (call_route_copy_digits is in window 15, object CALDIGCB); the task ids and the clear sequence are the same.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALDIGCP.H"
#include "CALSTATE.H"
#include "KIPC.H"
#include "UISLOT.H"
#include "UISTATE.H"

/* ---- functions defined in this module ---- */
void call_teardown_clr_tsk_slots(void);
void call_teardown_idle_state(void);

void call_teardown_clr_tsk_slots(void)
{
    task_flags_reset_clr_slots(TASK_DTMF_SESS);
    task_flags_reset_clr_slots(TASK_UI_CALL_SCREEN);
    task_flags_reset_clr_slots(TASK_UI_CALL_EVENT);
    task_flags_reset_clr_slots(TASK_UI_INPUT);
    task_flags_reset_clr_slots(TASK_UI_CALL_INPUT);
    task_flags_reset_clr_slots(TASK_CALL_STATE);
    task_flags_reset_clr_slots(TASK_CALL_UI_EVENTS);
    task_flags_reset_clr_slots(TASK_CALL_TONE);
    task_flags_reset_clr_slots(TASK_UI);
    task_evt_clear_locked(TASK_DTMF_EVENT);
    task_flags_reset_clr_slots(TASK_RATE_MSG);
    speech_prompt_state_reset();
    dtmf_event_code = 0;
    dtmf_event_flags = 0;
    call_charge_commit_state = 0;
    dla_handoff_flags &= 0xfe;
    ui_screen_id = 0;
    sess_state = 0;
    call_kind = 0;
}

void call_teardown_idle_state(void)
{
    call_teardown_clr_tsk_slots();
    ui_screen_reset_to_1();
    if (craft_session_active == 0) {
        call_state = 1;
        call_event_dispatch_switch(1);
    } else {
        call_state = 0;
        call_reset_to_idle();
    }
}
