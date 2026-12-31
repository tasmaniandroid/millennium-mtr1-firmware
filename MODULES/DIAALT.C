/* DIAALT.C (MTR1 PBAXS05) -- alternate dial state machine, digit display start/loop, dial finish.
 * 7 C function(s), ROM order 7816h-7BF7h (last function ends 7C4Fh).  2.11 counterpart: DIAALT.C.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
/* MTR1: the call-state event task is 23h (2.11 TASK_CALL_STATE_EVENT = 26h) */
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "AUXDEV.H"
#include "CALCDRPF.H"
#include "CALDIAL.H"
#include "CDRSUM.H"
#include "DIGBPACK.H"
#include "DIGBUF.H"
#include "KIPC.H"
#include "LINCTL.H"
#include "PERTXQ.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "UISLOT.H"

#include <STRING.H>

/* ---- functions this module calls ---- */

/* ---- data this module uses that the shared headers do not name (MTR1) ---- */

/* ---- functions defined in this module ---- */
uint8_t call_alt_dial(uint8_t key);
void call_dial_restart_reset(void);
void alt_dial_end_clr_task_flags(void);
uint8_t call_digits_display_start(void);
uint8_t call_digits_display_loop(uint8_t *digits);
void alt_dial_begin_arm_timer(void);
void alt_dial_finish_to_state_0d(void);

uint8_t call_alt_dial(uint8_t key)
{
    if (call_state == 7 && (dial_valid_flag_8993 == 0 || dial_valid_flag_8993 == 1))
        return 0;

    switch (dial_valid_flag_8993) {
    case 0:
        return 0;

    case 1:                                             /* start: announce, then arm the wait timer */
        periph_txq_put_char(0x2d);
        call_dial_restart_reset();
        if (call_flags_a & 4)
            task_set_flags(TASK_CALL_STATE, 1, call_task9_timeout_d);
        else if (dial_class_flags_8952 & 8)
            task_set_flags(TASK_CALL_STATE, 1, call_alt_dial_ticks_b);
        else
            task_set_flags(TASK_CALL_STATE, 1, call_alt_dial_ticks_a);
        dial_valid_flag_8993 = 3;
        break;

    case 2:
        break;

    case 3:                                             /* waiting for digits (c00b bit1) */
        if ((event_grp23.w & 0x8080) != 0 || (event_grp0.b.ctl_events & 1) != 0) {
            alt_dial_end_clr_task_flags();
            if (dial_pack_state_8aa1 == 2 && (dial_class_flags_8952 & 0x10))
                task_set_flags(TASK_CALL_STATE, 2, call_task9_timeout_c);
            else
                task_set_flags(TASK_CALL_STATE, 2, call_task9_timeout_b);
        }
        if (!(event_grp0.b.ctl_events & 2))
            break;
        cdr_num_done_enter_state_b();
        /* dead test kept by the ROM: dial_valid_flag_8993 is 3 here */
        if (dial_valid_flag_8993 == 8 && (ui_dial_flags & 0x2000) && dial_pack_state_8aa1 == 0)
            break;

        if (call_flags_a & 4) {
            if (ui_dial_flag0_test())
                call_dial_stage_flags |= 4;
            call_digits_display_loop(dial_class_entry_copy);
            dial_valid_flag_8993 = 5;
            call_state = 0x0b;
        } else if (call_digits_display_start() != 0) {
            dial_valid_flag_8993 = 8;
            call_state = 0x0b;
        } else {
            alt_dial_begin_arm_timer();
            dial_valid_flag_8993 = 6;
        }
        break;

    case 5:                                             /* digit collect (call_flags_a bit2 mode) */
        if (call_flags_a & 4) {
            if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 2)) {
                alt_dial_end_clr_task_flags();
                if (call_digits_display_start() != 0) {
                    dial_valid_flag_8993 = 8;
                    call_state = 0x0b;
                } else {
                    alt_dial_begin_arm_timer();
                    dial_valid_flag_8993 = 6;
                }
            }
            if (event_grp0.b.ctl_events & 4) {
                call_dial_restart_reset();
                task_set_flags(TASK_CALL_STATE, 2, call_task9_default_timeout);
            }
        }
        break;

    case 4:
        break;

    case 6:                                             /* outpulse wait */
        if (event_grp23.w & 1) {
            task_signal(TASK_UI_CALL_SCREEN, 1);
            alt_dial_finish_to_state_0d();
        } else {
            if (event_grp23.w & 0x4000) {
                if (call_digits_display_start() != 0) {
                    dial_valid_flag_8993 = 8;
                    call_state = 0x0b;
                } else {
                    swipe_rx_set_enable();
                    swipe_reset_restart_dma();
                }
            }
            if (event_grp0.b.ctl_events & 1)
                alt_dial_finish_to_state_0d();
        }
        break;

    case 7:                                             /* hang-up: c00c bit2 */
        if (event_grp0.b.line_call_status_flags & 4) {
            task_clear_byte6(TASK_CALL_STATE, 4);
            speech_prompt_state_reset();
            task_signal(TASK_RELAY_SEQ_A, 1);
            task_signal(TASK_UI_CALL_SCREEN, 0x400);
            dial_valid_flag_8993 = 0;
            call_tone(3);
        }
        break;

    case 8:                                             /* digits shown: finish on the timer */
        if (event_grp0.b.ctl_events & 4)
            alt_dial_finish_to_state_0d();
        break;

    default:
        error_report(0x853);
        task_signal(TASK_CALL_STATE, 0x800);
        break;
    }
    return 1;
}

void call_dial_restart_reset(void)
{
    p40_set_bit0_clear_bit2();
    line_poll_p41_2c_latch = 0;
    call_dial_restart_flag = 1;
    periph_txq_put_char(0x2b);
    periph_txq_put_char(0x28);
}

void alt_dial_end_clr_task_flags(void)
{
    call_dial_restart_flag = 0;
    p40_clear_bit0_clear_bit2();
    task_clear_flags(TASK_CALL_STATE, 1);
    task_clear_flags(TASK_CALL_STATE, 2);
}

uint8_t call_digits_display_start(void)
{
    uint8_t r = 0;

    if (call_cond_line_flg_bit3_clr()) {
        if (!(call_flags_a & 8) || call_mode_sel_code != 0xff || call_cfg_flag_c4f6 != 0 ||
            (call_class_a_type & 0x0f) != 8) {
            r = call_digits_display_loop(call_card_digits_out);
            call_flags_8987 |= 0x10;
        }
    }
    return r;
}

uint8_t call_digits_display_loop(uint8_t *digits)
{
    uint8_t n = 0;

    if (ui_dial_flag0_test()) {
        task_signal(TASK_CALL_STATE_EVENT, 0x10);
        n = 1;
    } else {
        periph_txq_put_char(0x2d);
        periph_txq_put_char(0x2a);
        periph_txq_put_char(0x27);
        periph_txq_put_char(0x3e);
        while (*digits) {
            periph_txq_put_byte_flag10(*digits++);
            n++;
        }
        task_set_flags(TASK_CALL_STATE, 3, (uint8_t)(n * 7) * 2);
    }
    return n;
}

void alt_dial_begin_arm_timer(void)
{
    swipe_rx_set_enable();
    swipe_reset_restart_dma();
    periph_txq_put_char(0x2e);
    periph_txq_put_char(0x2b);
    periph_txq_put_char(0x26);
    task_signal(TASK_UI_CALL_SCREEN, 0x5000);
    task_set_flags(TASK_CALL_STATE, 1, ui_call_screen_task_flags_c);
}

void alt_dial_finish_to_state_0d(void)
{
    periph_txq_put_char(0x2e);
    periph_txq_put_char(0x2b);
    periph_txq_put_char(0x26);
    periph_txq_put_char(0x44);
    call_flags_a &= 0xfb;
    dial_valid_flag_8993 = 0;
    call_state = 0x0d;
    task_clear_flags(TASK_CALL_STATE, 1);
    task_signal(TASK_UI_CALL_SCREEN, 0x400);
    task_signal(TASK_RATE_MSG, 0x10);
}
