/* UISLOT.C -- MTR1 (PBAXS05) window 9, 6E2Dh-70B1h: speech prompt state reset, UI slot control, message
 * request, peripheral task-14 clear/notify.
 * 2.11 counterpart: UISLOT.C (same functions; periph_ui_event_handler_task14 and ui_slot_ctl_post_0x11 are
 * separate objects here, UISLOTB / UIDISPB).
 *
 * MTR1 differences from 2.11:
 *  The message state cells are bytes: the slot message word (86EAh), the pending word (86ECh) and the table
 *    select (86EBh) are 8-bit cells, so ui_slot_ctl / ui_msg_request take their word argument as a byte.
 *  speech_prompt_state_reset clears 4 bytes (86EDh) after the state/flags bytes (2.11 clears 7).
 *  ui_slot_ctl: slots are the globals ui_slot_a 868Eh / ui_slot_b 869Ah, status flags 868Dh.
 *  ui_msg_request: the call-evcodes request is skipped in call state 0Dh with call_flags_a bit 0 set, and
 *    on UI screen 0Bh (no 2.11 counterpart for these tests).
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

#include <STRING.H>   /* memcpy: library calls */

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

/* ---- functions this module calls ---- */

/* ---- RAM cells this module uses (MTR1) ---- */

/* ---- functions defined in this module ---- */
void speech_prompt_state_reset(void);
void ui_slot_ctl(uint8_t flags, uint8_t id, uint8_t word);
void ui_msg_request(uint8_t m, uint8_t word);
void periph_task14_clear_notify(void);

void speech_prompt_state_reset(void)
{
    ui_msg_state = 0;
    ui_msg_flags = 0;
    memset(&ui_msg_id, 0, 4);
    p40_clear_bit3();
    task_flags_reset_clr_slots(TASK_PERIPH_UI);
    timer_cancel(TASK_PERIPH_UI, 0x1000, 0xc000);
}

void ui_slot_ctl(uint8_t flags, uint8_t id, uint8_t word)
{
    struct p24_b *p;

    if (ui_dial_flag0_test() == 0) {
        if (flags & 1) {
            ui_slot_ctl_state_a.f.b &= 0xe7;
            slot_b_p24_b.f.b &= 0xe7;
            task_clear_flags(TASK_PERIPH_UI, 4);
        } else {
            if (flags & 2)
                p = &slot_b_p24_b.f;
            else
                p = &ui_slot_ctl_state_a.f;
            p->b |= flags & 0x18;
            ui_msg_id = id;
            ui_slot_word_cur = word;
            if (flags & 0x10) {
                if (((flags & 2) && (ui_slot_status_flags & 2)) || ((flags & 4) && (ui_slot_status_flags & 1)))
                    task_set_flags(TASK_PERIPH_UI, 4, ui_slot_task_arg_c6ff);
            }
            if (flags & 8)
                ui_msg_request(id, word);
        }
    }
}

void ui_msg_request(uint8_t m, uint8_t word)
{
    if ((m & 0x0f) != 0) {
        task_flags_reset_clr_slots(TASK_PERIPH_UI);
        p40_clear_bit3();
        if ((m & 0x20) == 0) {
            ui_slot_word_cur = ui_slot_word_pend = word;
        }
        msg_table_select_and_expand(word);
        if (m & 4)
            ui_msg_state = 1;
        else if (m & 8)
            ui_msg_state = 2;
        else
            ui_msg_state = 3;
        if (m & 0x10)
            ui_slot_ctl(1, 0, 0);
        ui_msg_flags = ui_msg_flags & 4;
        ui_msg_id = (ui_msg_flags |= (m & 0x7f));
        if (!(call_state == 0x0d && (call_flags_a & 1)) && ui_screen_id != 0x0b)
            call_evcodes_29_2a_28_arg(1);
        if (m & 0x80) {
            sys_event_word_or_hl(1);
            context_push(TASK_PERIPH_UI, 0, 0);
        } else {
            task_set_flags(TASK_PERIPH_UI, 1, 10);
            ui_slot_table_sel = word;
        }
    }
}

/* periph_task14_clear_notify: a periph routine after the ui routines -- the ROM places it here (link order kept) */

void periph_task14_clear_notify(void)
{
    task_clear_flags_lo4(TASK_PERIPH_UI, 0x0a);
    timer_cancel(TASK_PERIPH_UI, 0x1000, 0xc000);
    ui_slot_ctl(1, 0, 0);
    if (ui_msg_state == 2) {
        ui_msg_state = 4;
    } else if ((ui_msg_flags & 1) && ui_msg_state != 1) {
        p40_clear_bit3();
        if (ui_msg_flags & 4) {
            msg_table_select_and_expand(0xa0);
            task_set_flags(TASK_PERIPH_UI, 1, 10);
            ui_msg_state = 1;
        } else {
            call_evcodes_29_2a_28_arg(0);
            ui_msg_state = 0;
            task_clear_flags(TASK_PERIPH_UI, 1);
        }
    }
    ui_msg_flags &= 0xee;
}
