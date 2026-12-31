/* CALGATE.C (MTR1 PBAXS05) -- window 8 5173h-52BDh: call event-flag gate, forced-idle state and gate dispatch.
 * 4 C functions.
 *
 * Against 2.11 CALGATE: coin_vend_threshold_check is not in this object (it sits at 5000h in CALVEND.C, which also
 * holds call_charge_step_amount and the empty rate_adj_card_or_cls_apply); the 2.11 source of the four functions
 * here is unchanged.  call_force_idle_state (51F4h) has no veneer slot, called only from call_gate_dispatch_check.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALCDRPF.H"
#include "CALEVENT.H"
#include "CALGATE.H"
#include "CALREC.H"
#include "DLAHAND.H"
#include "KIPC.H"
#include "LRCSTATE.H"
#include "RATTARIF.H"
#include "UISTATE.H"

struct stats_blk { uint8_t sum; struct stats_sub sub; uint16_t cnt; };

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t call_event_flag_gate(void);
void call_force_idle_state(void);
void call_gate_dispatch_check(uint8_t mode);
void call_gate_tail(void);

uint8_t call_event_flag_gate(void)
{
    uint8_t f;
    uint8_t r = 0;
    if (!(cdr_list_ring.f.stored.s < cdr_list_ring.f.capacity.s))
        return 0;
    f = call_event_flags;
    switch (dial_class_variant) {
    case 0:
        if (f & 0x10) r = 1;
        break;
    case 1:
        if (f & 0x08) r = 1;
        break;
    case 2:
        if (f & 0x04) {
            if (!(call_mode_flags_8985 & 2)) r = 1;
        }
        break;
    }
    if (call_mode_flags_8985 & 2) {
        if (f & 2) r = 1;
    }
    return r;
}

void call_force_idle_state(void)
{
    if (ui_screen_id != 0x0c && call_state != 0x11) {
        call_record_setup();
        ui_screen_id = 3;
        ui_call_screen_state = 0;
        call_setup_compare(0x40);
    }
}

void call_gate_dispatch_check(uint8_t mode)
{
    call_charge_update_pending_flag = 0;
    if (mode == 1) {
        if (ui_prompt_mode_flags & 2) {
            call_charge_update_pending_flag = 1;
            if (call_event_flag_gate())
                if (coin_vend_threshold_check())
                    call_force_idle_state();
        }
    }
    if (mode == 2) {
        if ((!(ui_prompt_mode_flags & 2) && (ui_prompt_mode_flags & 0x1000)) || (ui_prompt_mode_flags & 0x1000)) {
            call_charge_update_pending_flag = 1;
            if (call_event_flag_gate())
                if (coin_vend_threshold_check())
                    call_force_idle_state();
        }
    }
}

void call_gate_tail(void)
{
    if (call_event_flag_gate()) {
        if (ui_call_screen_state == 1) {
            dla_handoff_try_idle_check(1);
            ui_event_handler(4, 0);
            cur_tcb_clear_flags6(0x40);
            call_phase_epilogue();
        }
    }
}
