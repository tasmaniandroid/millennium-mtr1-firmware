/* UIDISPB.C -- MTR1 (PBAXS05) window 9, 70B2h-70D1h: ui_slot_ctl_post_0x11.
 * 2.11 counterpart: UISLOT.C ui_slot_ctl_post_0x11 (same body; a separate object here between UISLOT and UISLOTB).
 * Posts a slot-control request with flags 14h (slot A: set the text/notify bits, request the message) and id 11h
 * for the message word given (a byte in MTR1).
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

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void ui_slot_ctl_post_0x11(uint8_t word);

void ui_slot_ctl_post_0x11(uint8_t word)
{
    ui_slot_ctl(0x14, 0x11, word);
}
