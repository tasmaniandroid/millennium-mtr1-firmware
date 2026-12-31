/* CALEVENT.C (MTR1 PBAXS05) -- Call setup compare, call-state tail check, dial reset/decode, hold toggle check
 * (window 10, 7116h-7789h).  4 C function(s), ROM order.  2.11 counterpart: CALEVENT.C (call_setup_compare,
 * call_dial_reset_decode, call_hold_toggle_check).
 *
 * MTR1 is the older form: call_event_entry / call_event_entry_not_st12 live in CALSTATE.C (window 10, before this
 * object); call_state_tail_check (7374h) is new here -- the PIN-entry / hold divert that 2.11 writes inline at the end
 * of call_state_machine; call_setup_compare has the PIN-hand-back test (cell 86ca) and no hold-pending test.
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
/* MTR1: the call-state event task is 23h (2.11 TASK_CALL_STATE_EVENT = 26h) */
#include "CARD.H"
#include "GLOBALS.H"
#include "CALPHVAL.H"
#include "CALTONE.H"
#include "CALREC.H"
#include "CALDIAL.H"
#include "CALPHNRM.H"
#include "AUXDEV.H"
#include "CALCLTBL.H"
#include "CALEVDSP.H"
#include "CALPOST.H"
#include "CDRREC.H"
#include "CDRRESET.H"
#include "DIAVALID.H"
#include "DLAHAND.H"
#include "KSCHED.H"
#include "LINEND.H"
#include "LRCSTATE.H"
#include "CARDSESS.H"
#include "UIMODE.H"
#include "UISLOT.H"
#include "PERTXQ.H"
#include "DTMSESS.H"
/* prototypes from DTMSESS.H, KIPC.H, PERTXQ.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */

#include <STRING.H>   /* memcpy, memset: library calls */

/* ---- RAM this module uses that GLOBALS.H (2.11 layout) does not carry (MTR1 cells) ---- */

/* ---- functions this module calls ---- */

extern void call_state_step(uint8_t mode);
extern void task_clear_evt_bits(uint16_t a, uint16_t b);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);
extern void task_signal_alt(uint16_t a, uint16_t b);
extern void task_signal_grp(uint16_t a, uint16_t b);

/* ---- functions defined in this module ---- */
uint8_t call_setup_compare(uint8_t kind);
void call_state_tail_check(void);
void call_dial_reset_decode(void);
uint8_t call_hold_toggle_check(uint8_t kind);

uint8_t call_setup_compare(uint8_t kind)
{
    if (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s) {
        if (kind == 0x40) {
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x8000);
            call_state = 0x11;
        }
        return 0;
    }
    if (call_hold_toggle_check(kind)) {
        task_signal_alt(TASK_UI_CALL_SCREEN, 0x10);
        dla_handoff_try_idle_check(1);
        call_state = 3;
        return 0;
    }
    if ((dial_pack_flags_8a9c & 0x40) && (call_mode_flags_8985 & 2) && call_hook_return_flag_86ca == 0)
        return 0;
    if (kind & 0x08) {
        if (!(dial_pack_flags_df0f & 2) && !(dial_pack_flags_8a9c & 0x10)) {
            task_signal_alt(TASK_DLA, 0x400);
            ui_call_screen_state = 1;
            return 1;
        }
        return 0;
    }
    if (kind & 0x10) {
        if (ui_call_screen_state == 1) {
            if (!ncc_pending_mask(1)) {
                dla_handoff_try_idle_check(1);
                ui_call_screen_state = 0;
                return 1;
            }
        } else
            return 1;
        return 0;
    }
    if (kind & 0x20) {
        if (ui_call_screen_state == 1) {
            dla_handoff_try_idle_check(1);
            ui_call_screen_state = 0;
            return 1;
        }
        if (ui_call_screen_state == 2)
            ui_call_screen_state = 0;
        return 0;
    }
    if (kind & 0x40) {
        switch (ui_call_screen_state) {
        default:
            error_report(0x53);
            error_report(0x2030);
        case 0:
        case 2:
            call_record_setup();
            task_signal_alt(TASK_DLA, 0x400);
            if (dial_pack_flags_8a9c & 4)
                task_set_flags(TASK_CALL_STATE, 1, call_setup_task9_timeout_c71c);
            else
                task_set_flags(TASK_CALL_STATE, 1, call_setup_timeout_c705);
            context_push(TASK_UI_CALL_SCREEN, 0x1000, 0);
            line_event_notify(1);
            call_state = 6;
            task_clear_evt_bits(TASK_CALL_STATE, 0x30);
            ui_call_screen_state = 1;
            break;
        case 1:
            if (dial_pack_flags_8a9c & 4)
                task_set_flags(TASK_CALL_STATE, 1, call_setup_task9_timeout_c71c);
            else
                task_set_flags(TASK_CALL_STATE, 1, call_setup_timeout_c705);
            task_signal_alt(TASK_CALL_STATE, 0x400);
            call_state = 6;
            task_clear_evt_bits(TASK_CALL_STATE, 0x30);
            break;
        case 3:
            if (call_setup_sel_index == 0) {
                if (call_phase == 0x10)
                    task_signal_alt(TASK_CALL_UI_EVENTS, 0x400);
                else
                    call_state_step(1);
            } else {
                task_signal_alt(TASK_UI_CALL_SCREEN, 0x800);
                call_state = 0x11;
                break;
            }
            if (cnt_8990 > call_event_seq_limit_df0e)
                cnt_8990 = 0;
            line_event_notify(9);
            break;
        }
    }
    return 1;
}

/* 7374h: end-of-state-machine check: PIN-entry / hold divert (state 13h with the old state saved in call_state_next_code),
   hold-pending latch and the held-call data restore; called from call_state_machine (CALSTEP) */
void call_state_tail_check(void)
{
    if ((dial_pack_flags_8a9c & 0x40) && (call_mode_flags_8985 & 2) && call_state != 0x13 && call_state != 0x14 &&
        call_hook_return_flag_86ca == 0)
        call_state = 6;
    if (((dial_pack_flags_8a9c & 0x20) && (event_grp23.w & 0x4000)) ||
        ((dial_pack_flags_8a9c & 0x40) && (call_mode_flags_8985 & 2) && call_hook_return_flag_86ca == 0)) {
        if (call_state_m_9431_clear == 0) {
            if (((call_state == 7 || call_state == 8 || call_state == 0x0b || call_state == 9 || call_state == 0x0a ||
                  call_state == 0x0d) && (dial_valid_flag_8993 != 0 || call_mode_busy_flag != 0)) ||
                (call_flags_a & 1) || (call_flags_8987 & 4)) {
                call_state_m_9431_clear = 1;
                task_clear_flags(TASK_CALL_STATE, 3);
                call_state_post_disp();
                if (call_coin_route_pending != 0 && !(call_flags_a & 1)) {
                    if (call_state != 5 && (call_class_rows[coin_class_idx][0x1a] & 1) &&
                        (call_class_a.type & 0x0f) != 7 && (call_class_a.type & 0x0f) != 8) {
                        memset(dial_digit_buf, 0, 0x34);
                        memcpy(dial_digit_buf, dial_digit_save_buf, 0x34);
                    }
                } else {
                    call_state_next_code = call_state;
                    call_state = 0x13;
                    call_pin_digits_remaining = 4;
                    context_push(TASK_UI_CALL_SCREEN, 0x20, 0);
                    call_hold_pending_flag = 0;
                }
            }
        }
        if (ui_prompt_mode_flags & 4) {
            dla_handoff_try_idle_check(2);
            task_block(TASK_LINE_CALL);
            call_state_m_9431_clear = 1;
        }
    }
    if (call_hold_pending_flag == 1 && call_state_m_9431_clear == 0) {
        if ((call_state == 7 || call_state == 8 || call_state == 0x0b || call_state == 9 || call_state == 0x0a ||
             call_state == 0x0d) && (dial_valid_flag_8993 != 0 || call_mode_busy_flag != 0)) {
            call_state_m_9431_clear = 1;
            task_clear_flags(TASK_CALL_STATE, 3);
            call_state_post_disp();
            if (call_coin_route_pending != 0 && call_state != 5 && (call_class_rows[coin_class_idx][0x1a] & 1)) {
                memset(dial_digit_buf, 0, 0x34);
                memcpy(dial_digit_buf, dial_digit_save_buf, 0x34);
            }
        }
    }
    if (call_hold_pending_flag == 1) {
        if (call_state != 1 && call_state != 2 && call_state != 3) {
            call_state_next_code = call_state;
            call_state = 0x13;
            call_pin_digits_remaining = 4;
            context_push(TASK_UI_CALL_SCREEN, 0x20, 0);
            call_state_m_9431_clear = 1;
            call_hold_pending_flag = 0;
        }
    }
    if (((dial_pack_flags_8a9c & 0x20) && (event_grp23.w & 0x4000)) ||
        ((dial_pack_flags_8a9c & 0x40) && (call_mode_flags_8985 & 2) && call_hook_return_flag_86ca == 0)) {
        if (call_state == 1 || call_state == 2 || call_state == 3 || call_state == 4 || call_state == 6 || call_state == 7 ||
            call_state == 8 || call_state == 0x0b || call_state == 5 || call_state == 9 || call_state == 0x0a ||
            call_state == 0x0e) {
            if (call_state != 0x13) {
                if (call_state == 2 || call_state == 3) {
                    call_hold_pending_flag = 1;
                } else {
                    call_state_next_code = call_state;
                    call_state = 0x13;
                    call_pin_digits_remaining = 4;
                    periph_txq_put_char(0x2e);
                    context_push(TASK_UI_CALL_SCREEN, 0x20, 0);
                    call_hold_pending_flag = 0;
                }
            }
        }
    }
}

void call_dial_reset_decode(void)
{
    dial_class_match_route(dial_class_entry_buf, (uint8_t *)&call_route_hdr);
    if ((call_phase == 1 && card_sess_flag1_test() == 0 && (call_route_hdr.dial_byte_9444 & 0x40)) || (call_route_hdr.call_state_9445 & 0x0f) == 0x0b) {
        task_signal(TASK_UI_CALL_SCREEN, 0x10);
        call_state = 3;
        dla_handoff_try_idle_check(1);
    } else {
        call_tone_state_select();
        if ((call_route_hdr.call_state_9445 & 0x0f) == 0x0b)
            call_route_hdr.call_state_9445 = call_dial_rec_byte;
        call_phase_set_from_slot();
        dtmf_sess_entry_init(TASK_CALL_STATE);
        context_push(TASK_UI_CALL_SCREEN, 0x100, 0);
        call_state = 7;
    }
}

uint8_t call_hold_toggle_check(uint8_t kind)
{
    uint8_t r = 0;
    if (dial_pack_state_8aa1 == 2 && (call_flags_a & 0x10) && (kind & 0x40)) {
        if ((call_class_a.flags & 0x40) && !(call_mode_flags_8985 & 0x20) &&
            (call_cond_line_flg_bit3_set() || !(dial_pack_flags_8a9c & 0x80)))
            r = 1;
        else if ((call_class_a.type & 0x0f) == 8 && (call_route_hdr.dial_byte_9444 & 0x40) && (call_mode_flags_8985 & 0x20) &&
                 (call_cond_line_flg_bit3_set() || !(dial_pack_flags_8a9c & 0x80)))
            r = 1;
    }
    return r;
}
