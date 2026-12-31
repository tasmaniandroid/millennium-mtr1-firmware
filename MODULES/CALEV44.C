/* CALEV44.C -- MTR1 (PBAXS05) window 4, 509Fh-512Fh: call event codes 44/46 by argument, plus two far wrappers.
 * 2.11 counterpart: CALEV44.C (call_evcode_44_46_by_arg) and FARWRB24.C (ui_msg_request_4_a0_wrapper).
 * MTR1 differences: the route-state test excludes 9 as well as 8 and 0Fh (5107h-510Fh); the module also holds
 * speech_prompt_reset_wrapper (512Ch), a far wrapper with no 2.11 counterpart.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXDEV.H"
#include "PERTXQ.H"
#include "FARWRB24.H"
#include "HWP40B3.H"
#include "UISLOT.H"

/* ---- functions defined in this module ---- */
void call_evcode_44_46_by_arg(uint8_t x);
void ui_msg_request_4_a0_wrapper(void);
void speech_prompt_reset_wrapper(void);

void call_evcode_44_46_by_arg(uint8_t x)
{
    if ((call_phase == 3 || call_phase == 0x10) && !(call_flags_a & 1) && !(ui_prompt_mode_flags & 0x10)) {
        if (x == 2) periph_txq_put_char(0x46); else periph_txq_put_char(0x45);
    } else {
        if (x == 2) periph_txq_put_char(0x44); else periph_txq_put_char(0x42);
    }
    if ((call_route_hdr.call_state_9445 & 0x0f) != 8 && (call_route_hdr.call_state_9445 & 0x0f) != 9
        && (call_route_hdr.call_state_9445 & 0x0f) != 0x0f && (call_route_hdr.dial_byte_9444 & 0x80) != 0x80)
        call_task26_tmr_or_cleanup();
}

void ui_msg_request_4_a0_wrapper(void) { ui_msg_request_4_a0(); }

void speech_prompt_reset_wrapper(void) { speech_prompt_state_reset(); }
