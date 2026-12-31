/* SWPCTL.C -- MTR1 (PBAXS05) window 8, 72CDh-72FAh: swipe-reader control helpers.
 * 5 C functions.  2.11 counterpart: SWPCTL.C (same functions, same order, except that 2.11 swipe_is_active
 * sits first and here is a separate far function at 5000h in window 0: this object starts with
 * dial_pack_state_is_2, the same test under the name UIMODE uses for slot 3FCCh).
 *
 * MTR1 differences from 2.11: cell addresses only (swipe_rx_enable 8AA0h, swipe_rx_err_bits 8BE5h).
 * task16_flags_reset (72E9h) and task16_block (72F2h) have no caller and no veneer slot in this ROM.
 * swipe_disable (72E0h) is near-called from SVCMODE and SWPSTATE (slotted, so no merge is forced).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "SWPCTL.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */
extern void task_flags_reset_clr_slots(uint16_t a);

/* ---- RAM cells this module uses that the shared headers do not name (MTR1 addresses) ---- */

/* ---- functions defined in this module ---- */
uint8_t dial_pack_state_is_2(void);
void swipe_disable(void);
void task16_flags_reset(void);
void task16_block(void);

uint8_t dial_pack_state_is_2(void) { if (dial_pack_state_8aa1 == 2) return 1; return 0; }

void swipe_rx_set_enable(void) { swipe_rx_enable = 1; }

void swipe_disable(void) { swipe_rx_enable = 0; swipe_rx_err_bits = 0; }

void task16_flags_reset(void) { task_flags_reset_clr_slots(TASK_SWIPE); }

void task16_block(void) { task_block(TASK_SWIPE); }
