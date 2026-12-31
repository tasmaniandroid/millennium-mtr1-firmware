/* CALCLTBB.C (MTR1 PBAXS05) -- window 4, 56FEh-576Dh: call state 11 entry and the 29h/2Ah/28h event-code sender.
 * 2 C functions in ROM order: call_state_enter_11_b (enters call state 11h, clears the call-state task flags,
 * sends the peripheral character 2Dh, clears the handoff flag bit 0), call_evcodes_29_2a_28_arg (when the
 * handoff status is 4, sends the peripheral codes 29h,2Ah,28h for a == 1, else 29h,2Bh,28h).
 *
 * 2.11 counterpart: CALCLTBL (call_state_enter_11, call_evcodes_29_2a_28_arg).  The first function is named with a
 * _b suffix because the tree already has a different call_state_enter_11 (RATSTART, window 7).  MTR1 difference:
 * both peripheral-queue calls go to the one function periph_txq_put_char (2.11 has the two copies
 * periph_txq_put_char_alt and periph_txq_put_char_alt2).  There is no data after the code: the object ends with
 * the final ret of call_evcodes_29_2a_28_arg at 576Dh.
 */
#include "TYPES.H"
#include "KERNEL.H"
#include "KIPC.H"
#include "GLOBALS.H"
#include "PERTXQ.H"

/* ---- RAM this module uses ---- */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void call_state_enter_11_b(void);
void call_evcodes_29_2a_28_arg(uint8_t a);

void call_state_enter_11_b(void)
{
    call_state = 0x11;
    task_clear_flags_lo4_all(TASK_CALL_STATE);
    periph_txq_put_char(0x2d);
    dla_handoff_flags &= 0xfe;
}

void call_evcodes_29_2a_28_arg(uint8_t a)
{
    if (a == 1) {
        if (dla_handoff_status == 4) {
            periph_txq_put_char(0x29);
            periph_txq_put_char(0x2a);
            periph_txq_put_char(0x28);
        }
    } else {
        if (dla_handoff_status == 4) {
            periph_txq_put_char(0x29);
            periph_txq_put_char(0x2b);
            periph_txq_put_char(0x28);
        }
    }
}
