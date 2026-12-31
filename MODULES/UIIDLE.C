/* UIIDLE.C -- MTR1 (PBAXS05) window 4, 70D5h-7145h: two small far routines of the UI/craft side.
 * 2 C function(s): ui_idle_prompt_start (no 2.11 counterpart) and craft_op_cleanup_task_11 (2.11 CRFCMD.C,
 * same body, called from the craft-check module as a cleanup step).
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "UISLOT.H"

/* ---- functions this module calls ---- */
extern void cur_tcb_clear_all_flags6(uint16_t a);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_clear_flags4_locked(uint16_t a, uint16_t b);
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);

/* ---- RAM cells this module uses (MTR1) ---- */

/* ---- functions defined in this module ---- */
void ui_idle_prompt_start(void);
void craft_op_cleanup_task_11(void);

/* Arm the idle prompt: post slot control 0Ch (text 74h) and start the call-screen task timer with the
   prompt count at 1.  Only when the call state is 0Dh with a call flag set, or the screen is 0Bh. */
void ui_idle_prompt_start(void)
{
    if ((call_state == 0x0d && (call_flags_a & 1)) || ui_screen_id == 0x0b) {
        ui_slot_ctl(0x0c, 1, 0x74);
        ui_idle_prompt_tries = 1;
        task_set_flags(TASK_UI_CALL_SCREEN, 2, 0xdc);
    }
}

void craft_op_cleanup_task_11(void)
{
    swipe_disable();
    swipe_state_clear();
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfb;
    task_clear_flags(TASK_MENU, 4);
    task_clear_flags4_locked(TASK_MENU, 0xff00);
    cur_tcb_clear_all_flags6(TASK_MENU);
}
