/* CALWINDW.C -- MTR1 (PBAXS05) window 9, 68F2h-6E2Ch: call state input-flag dispatch, task-20 signal window,
 * time-window clipping, line seize / keypad tone event handler.
 * 2.11 counterpart: CALWINDW.C.
 *
 * MTR1 differences from 2.11:
 *  call_state_input_flags_dispatch (68F2h): no ctl-event / ui_swipe_stat_screen_sel test at the top, no 'mode > 4'
 *    clamp, no call_state != 12h tests before ui_mode_start_dispatch; the tail calls line_seize_event_handler.
 *  line_seize_event_handler (6D0Ah, no 2.11 counterpart for the body; 2.11 clear_90f5_if_c00b_bit2 is its first
 *    statement): line seize state machine on line_seize_flags (8780h) driven by event group 23 bits 4/5 and event
 *    group 0 bits 0/1 (hold flag clear, key event 68h, task 2 flag 50h, hook release, tone task event), then the keypad
 *    tone sequence check (keypad_tone_* cells 8716h-8723h, event group 23 bit 6).
 *  timer20_window_arm_wrapper (69A6h) and time_window_clip_u32_pairs (6A9Ah) are as 2.11 (tariff buffer A4F0h).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "HW.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CALWINDW.H"
#include "HWBOOT.H"
#include "RTCCAL.H"
#include "TMRSLOT.H"
#include "UISTATE.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "CRFMENU.H"
#include "HWP40B3.H"
#include "HWPORTCC.H"

struct stats_blk { uint8_t sum; struct stats_sub sub; uint16_t cnt; };

/* ---- RAM cells not in the headers ---- */

/* ---- functions this module calls ---- */
extern uint16_t ui_dial_flag0_test(void);   /* the ROM tests the full HL return here */

/* ---- functions defined in this module ---- */
int call_state_input_flags_dispatch(int unused);
void timer20_window_arm_wrapper(void);
void task20_signal_window_ok(void);
void task20_signal_window_fail(void);
uint8_t time_window_clip_u32_pairs(uint8_t *p1, uint8_t *p2, uint32_t *out1, uint32_t *out2);
void line_seize_event_handler(void);

int call_state_input_flags_dispatch(int unused)
{
    if ((event_grp23.w & 1) && (event_grp23.w & 2)) {
        timer20_window_arm_wrapper();
    } else if ((event_grp23.w & 1) && !hw_input_sense(0)) {
        if (craft_session_active) {
            call_input_flag_8c89 = 1;
        } else {
            call_input_mode = call_input_mode_src;
            call_input_flag_8c89 = 0;
            ui_mode_start_dispatch(0x40);
        }
    } else if (event_grp23.w & 2) {
        call_input_mode = 0;
        call_input_flag_8c89 = 0;
        if (!craft_session_active) {
            ui_mode_start_dispatch(0x40);
        }
    } else if (event_grp23.w & 4) {
        if (!hw_input_sense(0)) timer20_window_arm_wrapper();
        else { call_input_mode = 0; call_input_flag_8c89 = 0; }
    }
    line_seize_event_handler();
    return 0;
}

void timer20_window_arm_wrapper(void)
{
    uint8_t r;
    uint32_t b;
    uint32_t a;
    uint32_t day;
    struct wrap20_rec *p;
    p = (struct wrap20_rec *)&tariff_cmd_table_buf[407];
    timer_cancel(TASK_CALL_INPUT_FLAGS, 1, 0xc000);
    timer_cancel(TASK_CALL_INPUT_FLAGS, 2, 0xc000);
    if (p->b1 == 0) {
        task20_signal_window_fail();
    } else {
        r = time_window_clip_u32_pairs(p->x2, p->x4, &a, &b);
        day = secs_per_day;
        timer_slot_start(TASK_CALL_INPUT_FLAGS, 1, TREQ_COPY_AUX, (uint16_t)&a, 0, &day);
        timer_slot_start(TASK_CALL_INPUT_FLAGS, 2, TREQ_COPY_AUX, (uint16_t)&b, 0, &day);
        if (r == 1)
            task20_signal_window_ok();
        else
            task20_signal_window_fail();
    }
}

void task20_signal_window_ok(void)
{
    task_signal(TASK_CALL_INPUT_FLAGS, 1);
}

void task20_signal_window_fail(void)
{
    task_signal(TASK_CALL_INPUT_FLAGS, 2);
}

uint8_t time_window_clip_u32_pairs(uint8_t *p1, uint8_t *p2, uint32_t *out1, uint32_t *out2)
{
    int32_t L3;
    int32_t L2;
    int32_t L1;
    int32_t L0;
    uint8_t i;
    uint8_t r;
    rtc_field_to_epoch_3(p1, (uint32_t *)&L3);
    rtc_field_to_epoch_3(p2, (uint32_t *)&L2);
    if (L2 >= secs_per_day)
        L2 = secs_per_day - 1;
    rtc_round_down_to_unit_u32((uint32_t *)&L0, 0);
    L3 += L0;
    L2 += L3;
    L1 = dl_schedule_timer_arg.sl;
    *out1 = L3;
    if (L1 > L3)
        *out1 += secs_per_day;
    *out2 = L2;
    if (L1 > L2)
        *out2 += secs_per_day;
    else {
        if (L1 <= L2 - secs_per_day)
            *out2 = L2 - secs_per_day;
    }
    r = 0;
    for (i = 0; i < 2; i++) {
        if (L1 >= L3 && L1 < L2) {
            r = 1;
            break;
        }
        L1 += secs_per_day;
    }
    return r;
}

void line_seize_event_handler(void)
{
    if (event_grp0.b.ctl_events & 1)
        call_event_hold_flag = 0;
    if (line_seize_flags & 4) {
        if (event_grp23.w & 0x10)
            line_seize_flags |= 1;
        if ((event_grp23.w & 0x20) && (line_seize_flags & 1))
            key_event_disp_by_code(0x68);
    } else {
        if (event_grp23.w & 0x10) {
            if (line_seize_flags & 2) {
                line_seize_flags = 0;
            } else {
                line_seize_flags |= 1;
                task_set_flags_cur(2, 0x50);
            }
        }
        if (event_grp23.w & 0x20) {
            if (!(line_seize_flags & 1)) {
                line_seize_flags = 0;
            } else {
                task_clear_flags(TASK_CALL_INPUT_FLAGS, 2);
                line_seize_flags = 0;
                if (ui_dial_flag0_test() || (dla_handoff_flags & 2))
                    line_hook_release();
                context_push(TASK_CALL_TONE, 8, 2);
            }
        }
        if (event_grp0.b.ctl_events & 2)
            line_seize_flags = 0;
    }
    if (keypad_tone_active) {
        if (event_grp23.w & 0x40) {
            if (*keypad_tone_ptr == keypad_tone_key) {
                keypad_tone_ptr++;
                if (*keypad_tone_ptr == 0) {
                    keypad_tone_stop();
                    context_push(TASK_CALL_TONE, 8, 2);
                }
            } else {
                keypad_tone_ptr = keypad_tone_buf;
            }
        }
    }
}
