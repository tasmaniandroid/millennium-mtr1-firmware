/* UISTATE.C -- MTR1 (PBAXS05) window 11, 5000h-7002h: the UI state module.
 * One module by the ROM's own evidence: card_sess_cmd_enable_take (6FD6h) has no far-call veneer slot and is
 * near-called from ui_mode_start_dispatch (527Ah) and ui_mode_phase_apply (534Bh), so everything from 5000h to 7002h
 * is one object.  2.11 keeps these as separate modules; their sources follow here in ROM order, each with its own
 * header comment: UISTATE (5000h), UITASK (565Ah), UIEVT (587Fh), UICLINPT (5DE7h), then card_sess_cmd_enable_take.
 */

/* ======================================================================================================
   UISTATE 5000h-5659h
   ====================================================================================================== */
/* UISTATE.C -- UI screen reset/enter-idle, card-phase mode start and call-fail event handler.
 * Window 11 5000h-5659h, 5 C functions (ROM order): ui_screen_reset_to_1 5000h (slot 3F72), ui_screen_enter_idle_by_sel
 * 501Dh (3F78), ui_mode_start_dispatch 5194h (3FC0), ui_mode_phase_apply 5330h (slotless), ui_event_handler 54B9h (445E).
 * 2.11 counterpart: UISTATE.C (same module identity; the one-function object W11_5000 is its first function).
 * MTR1 differences: ui_screen_reset_to_1 is a plain store sequence (language from ui_screen_cfg_flags bit0); idle by sel has
 * no task_block/or_byte6 calls; ui_mode_start_dispatch/ui_mode_phase_apply are a card-phase rework of the 2.11 swipe
 * screen-select code (ui_mode_phase_apply returns "handled" and replaces ui_swipe_stat_screen_sel); the event handler has no
 * vfd_clear_screen and no cause==0xa2 split.
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void rate_msg_start(uint8_t);

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "UI.H"
#include "CARD.H"
/* the shared header types the credit cell as 32 bit (2.11 layout); in MTR1 it is the 16-bit cell at 85D5h, declared below */
#include "GLOBALS.H"
#include "HW.H"
#include "AUXDEV.H"
#include "CALCLTBL.H"
#include "CALSHOW.H"
#include "CFGSEL.H"
#include "HWPORTC3.H"
#include "LRCSTATE.H"
#include "UIDISP.H"
#include "UIEVT.H"
#include "UISLOT.H"
#include "UISTATE.H"
#include "UITASK.H"
#include "VFDDRV.H"
#include "TMRSLOT.H"
#include "RAMVIEWS.H"
#include "CALLBUFS.H"
#include "SWPSTATE.H"
#include "SWPCTL.H"
#include "TIMERREQ.H"
#include "RATMSG.H"
#include "CARDSESS.H"
#include "CALCLTBB.H"
#include "PERTXQ.H"
#include "RATLKUP.H"
#include "CALDMA0.H"
#include "CRDBCD.H"
#include "CALACCT.H"
/* prototypes from HWBOOT.H, KIPC.H, PERTXQ.H, RATMSG.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void rate_msg_stop(void);
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */

extern uint8_t get_install_mode(void);
extern void task_block();
extern void task_or_byte6();
extern void task_set_flags();
extern void task_signal();
uint8_t card_sess_cmd_enable_take(void);      /* 6fd6 (slotless, same bank) */

/* ---- RAM cells ---- */

/* ---- functions defined in this module ---- */
void ui_screen_reset_to_1(void);
void ui_screen_enter_idle_by_sel(uint8_t sel);
void ui_mode_start_dispatch(uint8_t flags);
uint8_t ui_mode_phase_apply(uint8_t flags);
void ui_event_handler(uint8_t flags, uint8_t cause);

void ui_screen_reset_to_1(void)
{
    ui_screen_id = 1;
    ui_input_mode = 0;
    cardslot_waitcard_timer = 0;
    ui_language = ui_screen_cfg_flags & 1;
    ui_msg_state = 0;
    ui_slots_reset_task13();
}

void ui_screen_enter_idle_by_sel(uint8_t sel)
{
    speech_prompt_state_reset();
    switch (sel) {
    case 0:
    case 3:
        ui_screen_id = 9;
        break;
    case 1:
        ui_input_tasks_block();
        ui_task_1e_block_clear_byte6();
        task_signal(TASK_UI_CALL_EVENT, 0x2000);
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 4:
        ui_input_tasks_block();
        ui_screen_id = 9;
        break;
    case 2:
        ui_call_event_task_block();
        ui_task_1e_block_clear_byte6();
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 6:
        ui_task_19_block_clear_byte6();
        ui_call_event_task_block();
        task_signal(TASK_UI_CALL_INPUT, 0x2000);
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 7:
        ui_task_19_block_clear_byte6();
        ui_call_event_task_block();
        if (ui_screen_id != 9) {
            error_report(0x50);
            error_report(0x2030);
            ui_screen_id = 9;
        }
        break;
    case 5:
        ui_screen_id = 0x0c;
        ui_event_handler(0x40, 0);
        break;
    }
    if (ui_screen_id == 9) {
        if (rate_msg_option_flags & 4) {
            if (!(call_flags_a & 0x40) || ((call_flags_a & 0x40) && ui_prompt_elapsed.l >= (int32_t)cfg_elapsed_limit_c724)) {
                if (call_phase != 0x10 || (call_phase == 0x10 && card_sess_flag1_test())) {
                    rate_msg_start(0);
                    if (!(call_flags_a & 0x40))
                        ui_state_set(0x16);
                }
            }
        }
        ui_idle_status_refresh(0);
    }
}

void ui_mode_start_dispatch(uint8_t flags)
{
    int16_t amt;

    if (ui_mode_phase_request == 0)
        return;
    if ((call_mode_flags_8c83 & 1) && call_input_mode == 0) {
        ui_state_set_clear_aux(0x1c);
        rate_msg_stop();
        return;
    }
    if (get_install_mode() == 2) {
        if (ui_mode_phase_apply(flags)) {
            call_credit_amount = 0;
            return;
        }
    }
    task_clear_flags(TASK_UI, 4);
    if (flags & 1) {
        ui_state_set(0x17);
        task_set_flags(TASK_UI_CALL_SCREEN, 1, ui_menu_timeout_ticks);
    }
    if (flags & 0x40) {
        switch (swipe_rx_status_code) {
        case 0:
            if (call_input_mode == 0)
                ui_state_set(0x64);
            else {
                task_clear_flags(TASK_UI, 4);
                ui_state_set(0x45);
            }
            if (ui_screen_id == 1)
                portc3_release_seq();
            card_sess_flags &= 0xe7;
            if (rate_msg_option_flags & 1) {
                if (ui_language == (ui_screen_cfg_flags & 1))
                    rate_msg_start(1);
            }
            break;
        default:
            rate_msg_stop();
            if ((card_sess_flag1_test() || card_sess_cmd_enable_take()) && call_phase == 0x10) {
                if (tariff_rate_lookup((uint16_t *)&amt))
                    call_credit_amount = amt;
                else
                    call_credit_amount = call_credit_remaining;
                if (call_credit_amount >= 0) {
                    ui_state_set_ex(0x42, 0x11);
                    call_phase = ui_mode_phase_request;
                    if (card_async_timeout_c > 0 && (((cfg_cdr_full_no_error & 8) && call_credit_amount == 0) || call_credit_amount > 0)) {
                        if (cfg_cdr_full_no_error & 4)
                            task_block(TASK_DTMF_EVENT);
                        task_set_flags(TASK_CARD_ASYNC_SESS, 1, cfg_card_timer_df44);
                    }
                    card_sess_flags |= 8;
                }
            } else
                ui_state_set(3);
            break;
        }
    }
}

uint8_t ui_mode_phase_apply(uint8_t flags)
{
    uint8_t r;
    int16_t amt;

    r = 0;
    if (ui_mode_phase_request == 1) {
        rate_msg_stop();
        if ((card_sess_flag1_test() || card_sess_cmd_enable_take()) && call_phase == 0x10) {
            if (tariff_rate_lookup((uint16_t *)&amt))
                call_credit_amount = amt;
            else
                call_credit_amount = call_credit_remaining;
            ui_state_set_ex(0x42, 0x11);
            card_sess_flags |= 8;
            if (card_async_timeout_c > 0 && (((cfg_cdr_full_no_error & 8) && call_credit_amount == 0) || call_credit_amount > 0)) {
                if (cfg_cdr_full_no_error & 4)
                    task_block(TASK_DTMF_EVENT);
                task_set_flags(TASK_CARD_ASYNC_SESS, 1, cfg_card_timer_df44);
            }
        } else {
            if (ui_screen_id == 1 && (flags & 0x40))
                portc3_release_seq();
            card_sess_flags &= 0xe7;
            if (flags & 0x40) {
                task_clear_flags(TASK_UI, 4);
                if (call_input_mode && swipe_rx_status_code == 0) {
                    ui_state_set(0x45);
                    if (rate_msg_option_flags & 1) {
                        if (ui_language == (ui_screen_cfg_flags & 1))
                            rate_msg_start(1);
                    }
                } else if (swipe_rx_status_code != 0)
                    ui_state_set(3);
                else {
                    rate_msg_stop();
                    ui_state_set_clear_aux(0x1d);
                }
            }
        }
        r = 1;
    } else if (ui_mode_phase_request == 3) {
        if (call_input_mode) {
            task_clear_flags(TASK_UI, 4);
            ui_state_set(0x45);
            if (rate_msg_option_flags & 1) {
                if (ui_language == (ui_screen_cfg_flags & 1))
                    rate_msg_start(1);
            }
        } else {
            rate_msg_stop();
            ui_state_set_clear_aux(0x1e);
        }
        r = 1;
    }
    return r;
}

void ui_event_handler(uint8_t flags, uint8_t cause)
{
    if (call_phase == 0x10 && ui_screen_id == 9) {
        if (call_flags_a & 0x40)
            rate_msg_stop();
    } else
        rate_msg_stop();

    if (flags & CF_EV_ANY)
        ui_call_fail_state = CF_ST_PEND;

    if (flags & CF_EV_ABORT) {
        ui_call_fail_state = CF_ST_IDLE;
        task_clear_flags(TASK_UI_CALL_SCREEN, 4);
        return;
    }
    if (flags & CF_EV_TMO_A)
        task_set_flags(TASK_UI_CALL_SCREEN, 4, 200);
    if ((flags & CF_EV_TMO_B) && ui_call_fail_state == CF_ST_PEND)
        task_set_flags(TASK_UI_CALL_SCREEN, 4, ui_menu_timeout_b_ticks);

    switch (ui_call_fail_state) {
    case 0:
        break;
    case 1:
    case 3:
        if (flags & CF_EV_SHOW) {
            aux_dev_shutdown_clear_bufs();
            ui_state_set(0x18);
            speech_prompt_state_reset();
            ui_input_tasks_block();
            ui_call_event_task_block();
            ui_msg_request(0x11, 6);
            ui_state2_step_counter = 0;
            call_state_enter_11_b();
            ui_call_fail_state = CF_ST_SHOWN;
            ui_screen_id = 0x0c;
        }
        if (flags & CF_EV_CODE) {
            if (cause == 0xff) {
                ui_msg_request(2, 0xa2);
                ui_call_fail_state = CF_ST_WAITCODE;
                task_set_flags(TASK_UI_CALL_SCREEN, 4, ui_menu_timeout_ticks);
            } else {
                ui_msg_request(9, cause);
                ui_call_fail_state = CF_ST_CODEBUSY;
            }
            ui_screen_id = 0x0c;
        }
        break;
    case 4:
        if (event_grp0.b.line_call_status_flags & 0x08) {
            ui_call_fail_state = CF_ST_WAITCODE;
            task_set_flags(TASK_UI_CALL_SCREEN, 4, ui_menu_timeout_ticks);
        }
        break;
    case 2:
        if (event_grp0.b.line_call_status_flags & 0x08) {
            if (++ui_state2_step_counter >= ui_tick_step_limit) {
                speech_prompt_state_reset();
                ui_state_set(0x19);
            }
        }
        break;
    default:
        error_report(0x50);
        error_report(0x2030);
        ui_screen_id = 0x0c;
        speech_prompt_state_reset();
        ui_state_set(0x19);
        break;
    }
}

/* ======================================================================================================
   UITASK 565Ah-587Eh
   ====================================================================================================== */
/* UITASK.C -- MTR1 PBAXS05, window 11, 565Ah-587Eh: UI task 19/1a/1e one-line task-control wrappers
 * (cancel timers, start/block/reset the input and call-event tasks, set/clear byte6 flags).
 * 2.11 counterpart: UITASK.C (same functions, same order).
 * MTR1 differences: no ret_stub_b12_6a09 and no ui_task_1a_start_or_b6_20 /
 *  ui_tasks_19_1e_start_blkd; ui_cancel_timer_1a does not clear cardslot_waitcard_timer
 *  (its caller ui_mode_select_and_enter does); the public table has no far-call order.
 */

/* #include "TYPES.H"  -- included above */
/* #include "BUFPOOL.H"  -- included above */
/* #include "CARDSLOT.H"  -- included above */
/* #include "APDUFN.H"  -- included above */
/* #include "KERNEL.H"  -- included above */
/* #include "CARD.H"  -- included above */
/* #include "GLOBALS.H"  -- included above */
/* #include "UITASK.H"  -- included above */
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4_all(uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_or_flags4_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void tcb_or_flags4_by_id_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */
extern void task_clear_byte6(uint16_t a, uint16_t b);
extern void task_evt_clear_locked(uint16_t a);
extern void task_flags_reset_clr_slots(uint16_t a);
extern void task_or_byte6(uint16_t a, uint16_t b);
/* extern void task_signal(uint16_t a, uint16_t b);  -- declared above (merged module) */

/* ---- functions defined in this module ---- */
void ui_cancel_timer_1a(void);
void ui_input_tasks_start_blocked(void);
void ui_input_tasks_block(void);
void ui_task_19_block_clear_byte6(void);
void ui_call_input_task_signal(void);
void ui_task_1e_block_clear_byte6(void);
void ui_tasks_19_1e_or_byte6_40(void);
void ui_input_tasks_reset(void);
void ui_call_event_task_start(void);
void ui_call_event_task_block(void);
void ui_task_1a_or_byte6_20(void);
void ui_call_event_task_reset(void);

void ui_cancel_timer_1a(void)
{
    timer_cancel(TASK_UI_CALL_EVENT, 0x10, 0xc000);
    timer_cancel(TASK_UI_CALL_EVENT, 0x20, 0xc000);
    timer_cancel(TASK_UI_CALL_INPUT, 0x10, 0xc000);
    timer_cancel(TASK_UI_CALL_INPUT, 0x20, 0xc000);
    task_clear_flags_lo4_all(TASK_UI_CALL_SCREEN);
    task_evt_clear_locked(TASK_UI_CALL_SCREEN);
    task_clear_flags_lo4_all(TASK_UI_CALL_EVENT);
    task_evt_clear_locked(TASK_UI_CALL_EVENT);
    task_clear_flags_lo4_all(TASK_UI_INPUT);
    task_evt_clear_locked(TASK_UI_INPUT);
    task_clear_flags_lo4_all(TASK_UI_CALL_INPUT);
    task_evt_clear_locked(TASK_UI_CALL_INPUT);
}

void ui_input_tasks_start_blocked(void)
{
    task_flags_reset_clr_slots(TASK_UI_INPUT);
    task_flags_reset_clr_slots(TASK_UI_CALL_INPUT);
    task_signal(TASK_UI_INPUT, 1);
    task_or_byte6(TASK_UI_CALL_SCREEN, 0x40);
    tcb_or_flags4_by_id_locked(TASK_UI_CALL_SCREEN, 0x4000);
    tcb_or_flags4_by_id_locked(TASK_UI_INPUT, 0x4000);
    task_block(TASK_UI_CALL_INPUT);
    task_or_flags4_locked(TASK_UI_CALL_INPUT, 0x0e08);
}

void ui_input_tasks_block(void) { task_block(TASK_UI_INPUT); task_block(TASK_UI_CALL_INPUT); task_clear_byte6(TASK_UI_CALL_SCREEN, 0x40); }

void ui_task_19_block_clear_byte6(void) { task_block(TASK_UI_INPUT); task_clear_byte6(TASK_UI_CALL_SCREEN, 0x40); }

void ui_call_input_task_signal(void) { task_flags_mask_sig_wrap(TASK_UI_CALL_INPUT); task_or_byte6(TASK_UI_CALL_INPUT, 0x40); task_signal(TASK_UI_CALL_INPUT, 1); }

void ui_task_1e_block_clear_byte6(void) { task_block(TASK_UI_CALL_INPUT); task_clear_byte6(TASK_UI_CALL_SCREEN, 0x40); }

void ui_tasks_19_1e_or_byte6_40(void) { task_or_byte6(TASK_UI_INPUT, 0x40); task_or_byte6(TASK_UI_CALL_INPUT, 0x40); }

void ui_input_tasks_reset(void)
{
    task_clear_byte6(TASK_UI_INPUT, 0x40);
    task_clear_byte6(TASK_UI_CALL_INPUT, 0x40);
    task_clear_flags_lo4_all(TASK_UI_INPUT);
    task_clear_flags_lo4_all(TASK_UI_CALL_INPUT);
    task_evt_clear_locked(TASK_UI_INPUT);
    task_evt_clear_locked(TASK_UI_CALL_INPUT);
    task_or_flags4_locked(TASK_UI_CALL_INPUT, 1);
}

void ui_call_event_task_start(void)
{
    task_flags_reset_clr_slots(TASK_UI_CALL_EVENT);
    task_signal(TASK_UI_CALL_EVENT, 1);
    task_or_byte6(TASK_UI_CALL_SCREEN, 0x20);
    task_or_flags4_locked(TASK_UI_CALL_EVENT, 0x0e00);
}

void ui_call_event_task_block(void) { task_block(TASK_UI_CALL_EVENT); task_clear_byte6(TASK_UI_CALL_SCREEN, 0x20); }

void ui_task_1a_or_byte6_20(void) { task_or_byte6(TASK_UI_CALL_EVENT, 0x20); }

void ui_call_event_task_reset(void) { task_clear_byte6(TASK_UI_CALL_EVENT, 0x20); task_clear_flags_lo4_all(TASK_UI_CALL_EVENT); task_evt_clear_locked(TASK_UI_CALL_EVENT); }

/* ======================================================================================================
   UIEVT 587Fh-5DE6h
   ====================================================================================================== */
/* UIEVT.C -- MTR1 (PBAXS05) window 11, 587Fh-5DE6h (far slot 44FAh): ui_input_event_handler_large, the task-19h
 * (TASK_UI_INPUT) card-swipe / input-mode event handler: clears the swipe sample buffer on a swipe-start event,
 * runs the swipe status code through its handling table (jump table 5D65h) and the input-mode follow-up.
 * 2.11 counterpart: UIEVT.C ui_input_event_handler_large.
 * MTR1 differences: the object is this one function (the 2.11 module's idle-refresh / charge-display / show-msg
 * helpers are separate objects here); the swipe-start branch clears swipe_sample_buf (255 bytes through
 * swipe_sample_rd_ptr) and has no lrec / swipe_active_flag tests; the second event block tests
 * call_no_tariff_zero_rate_end() where 2.11 tests swipe_active_flag; status code 2 and 9 use ui_task_start_reset
 * directly (no swipe_buffer_empty_check); status 3 needs three hits (< 3); status 7 gates on dial_pack_flags & 0x20
 * only; the status switch has cases 0..10.
 * 1 C function.
 */
/* #include "TYPES.H"  -- included above */

/* #include "BUFPOOL.H"  -- included above */
/* #include "RAMBLKS.H"  -- included above */
/* #include "CARDSLOT.H"  -- included above */
/* #include "APDUFN.H"  -- included above */
/* #include "KERNEL.H"  -- included above */
/* #include "CARD.H"  -- included above */
/* #include "GLOBALS.H"  -- included above */
/* #include "LRCSTATE.H"  -- included above */
/* #include "CALSHOW.H"  -- included above */
/* #include "AUXDEV.H"  -- included above */
/* #include "UIDISP.H"  -- included above */
/* #include "UIEVT.H"  -- included above */
/* #include "UISLOT.H"  -- included above */
/* #include "UISTATE.H"  -- included above */
/* #include "UITASK.H"  -- included above */
/* #include "VFDDRV.H"  -- included above */
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */

/* extern void error_report(uint16_t err);  -- declared above (merged module) */
extern void task_or_byte6();
extern void task_set_flags();

/* ---- functions defined in this module ---- */
int ui_input_event_handler_large(int unused);

int ui_input_event_handler_large(int unused)
{
    int i = 0;

    if ((event_grp23.w & 1) || (event_grp23.w & 2)) {
        task_or_byte6(TASK_UI_INPUT, 0x40);
        ui_input_sub_a = 0;
        ui_input_count = 0;
        ui_input_mode = 0;
        if (event_grp23.w & 2)
            task_set_flags(TASK_UI_INPUT, 3, ui_task_flag_arg);
    }

    if (event_grp23.w & 1) {
        swipe_sample_rd_ptr = swipe_sample_buf;
        for (i = 0; i < 0xff; i++)
            *swipe_sample_rd_ptr++ = 0;
        if (swipe_rx_status_code != 0 && swipe_rx_status_code != 1) {
            ui_input_mode = 2;
            task_set_flags(TASK_UI_INPUT, 2, 10);
        } else if (call_input_mode == 1) {
            ui_state_set(0x0e);
            ui_slot_ctl_post_0x11(2);
        } else {
            ui_state_set(0x39);
            ui_slot_ctl_post_0x11(0x66);
            ui_secondary_slot_set(0x3a, 4, 0);
        }
    }

    if ((event_grp0.b.ctl_events & 4) && !(event_grp0.b.line_call_status_flags & 0x40) && call_phase == 1) {
        if (swipe_rx_status_code != 0 && swipe_rx_status_code != 1) {
            ui_input_mode = 2;
            event_grp0.b.ctl_events |= 2;
        } else if (call_no_tariff_zero_rate_end() == 0) {
            ui_state_set(0x3c);
            ui_slot_ctl_post_0x11(5);
            ui_secondary_slot_set(0x3a, 4, 0);
        }
    }

    if (event_grp0.b.line_call_status_flags & 0x40) {
        if (ui_screen_id == 9) {
            switch (swipe_rx_status_code) {
            case 0:
                ui_idle_status_refresh(0);
                break;
            case 1:
            case 2:
                ui_idle_status_refresh(0);
                if (rate_msg_active_flag == 0)
                    ui_secondary_slot_set(3, 4, 0);
                break;
            case 3: case 4: case 5: case 6: case 7: case 8:
                break;
            default:
                error_report(0x50);
                error_report(0x2030);
                swipe_disable();
                ui_idle_status_refresh(0);
                break;
            }
            return 0;
        } else {
            task_clear_flags(TASK_UI_INPUT, 3);
            ui_event_handler(0x10, 0);
            switch (swipe_rx_status_code) {
            case 0:
                break;
            case 1:
                periph_task14_clear_notify();
                task_set_flags(TASK_UI_INPUT, 2, ui_input_timeout_ticks);
                ui_input_mode = 1;
                break;
            case 2:
                periph_task14_clear_notify();
                ui_task_start_reset();
                task_set_flags(TASK_UI_INPUT, 2, ui_task_flags_arg);
                ui_input_mode = 2;
                break;
            case 3:
                periph_task14_clear_notify();
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                task_clear_flags(TASK_UI_INPUT, 2);
                if (++ui_input_count < 3) {
                    ui_state_set(0x3b);
                    ui_slot_ctl_post_0x11(0x68);
                    ui_input_mode = 3;
                    break;
                }
                ui_input_count = 0;
                ui_state_set(9);
                ui_slot_ctl_post_0x11(0x19);
                ui_input_mode = 6;
                break;
            case 9:
                periph_task14_clear_notify();
                ui_task_start_reset();
                task_set_flags(TASK_UI_INPUT, 2, ui_task_flags_arg);
                ui_input_mode = 2;
                break;
            case 4:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                ui_state_set(7);
                ui_slot_ctl_post_0x11(0x14);
                ui_input_mode = 4;
                ui_input_sub_a = 0;
                ui_input_count = 0;
                break;
            case 5:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                ui_state_set(8);
                ui_slot_ctl_post_0x11(0x14);
                ui_input_mode = 5;
                ui_input_sub_a = 0;
                ui_input_count = 0;
                break;
            case 6:
                periph_task14_clear_notify();
                if (++ui_input_sub_a >= 3) {
                    ui_input_sub_a = 0;
                    task_clear_flags(TASK_UI_INPUT, 2);
                    if (!ui_dial_flag0_test())
                        ui_msg_request(2, 0xa2);
                    ui_state_set(9);
                    ui_slot_ctl_post_0x11(0x19);
                    ui_input_mode = 6;
                } else if (ui_input_mode != 1) {
                    task_clear_flags(TASK_UI_INPUT, 2);
                    if (!ui_dial_flag0_test())
                        ui_msg_request(2, 0xa2);
                    ui_state_set(5);
                    ui_slot_ctl_post_0x11(0x12);
                    ui_input_mode = 1;
                }
                ui_input_count = 0;
                break;
            case 8:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                ui_state_set(0x2f);
                ui_input_mode = 5;
                ui_input_sub_a = 0;
                ui_input_count = 0;
                break;
            case 7:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                if (call_flags_a & 0x10)
                    ui_task_start_reset();
                else {
                    if (!(dial_pack_flags_8a9c & 0x20)) {
                        if (dial_class_enable_flag && (dial_class_flags_8952 & 2)) {
                            ui_state_set_ex(0x2e, 0x12);
                            display_class_text_line20();
                            ui_msg_request(1, 0x0b);
                            ui_state_post_notify(0x0d, 0, ui_menu_timeout_ticks);
                            ui_slot_ctl_post_0x11(2);
                        } else {
                            ui_state_set(0x0d);
                            ui_slot_ctl_post_0x11(2);
                        }
                    }
                }
                ui_input_mode = 7;
                ui_input_tasks_reset();
                break;
            case 10:
                periph_task14_clear_notify();
                task_clear_flags(TASK_UI_INPUT, 2);
                event_grp0.b.ctl_events &= 0xfd;
                ui_input_mode = 2;
                break;
            default:
                error_report(0x50);
                error_report(0x2030);
                break;
            }
        }
    }

    switch (ui_input_mode) {
    case 1:
        if (event_grp0.b.ctl_events & 2) {
            if (!ui_dial_flag0_test())
                ui_msg_request(2, 0xa2);
            ui_state_set(0x3c);
            ui_slot_ctl_post_0x11(0x12);
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 2) {
            ui_state_set_ex(3, 0x0d);
            if (!ui_dial_flag0_test())
                ui_msg_request(0x19, 1);
        }
        break;
    }
    return 0;
}

/* ======================================================================================================
   UICLINPT 5DE7h-6FD5h
   ====================================================================================================== */
/* UICLINPT.C -- MTR1 (PBAXS05) window 11, 5DE7h-6FD5h: the call-screen input task handler (task 1Eh), the
 * call-screen event task handler (task 1Ah), the idle status refresh, the call charge display update, the two
 * prompt-timeout stages and the show-message helpers they use.
 * 8 C function(s), ROM order.
 * 2.11 counterparts: UICLINPT.C (ui_call_screen_input_hdlr, ui_call_screen_event_hdlr, ui_prompt_timeout_stage_a/b)
 * and UIEVT.C (ui_show_msg_0f_2, ui_idle_status_refresh, ui_call_charge_disp_update, ui_show_msg_1b_or_32_by_thr).
 *
 * MTR1 differences from 2.11:
 *  ui_call_screen_input_hdlr: the credit cell is the 16-bit call_credit_amount (2.11 32-bit call_credit_snapshot);
 *    event 0001h computes it and enters the card-wait state inline (2.11 branches on swipe_rx_status_code with
 *    call_status_show_*); event 0004h has no call_card_charge_substate switch; event 0008h calls call_timing_fetch;
 *    the status-code switch of timer state 0Ah has status 3 with no dial-flag test, status 9 starting task 19h;
 *    timer state 0Bh tests the screen id and the status code in one condition; timer state 0Ch calls
 *    lrec_retry_below_limit / line_rec_flag3_find / charge_flag0_set_notify around the charge display update.
 *  ui_call_screen_event_hdlr: the over-threshold test of ui_timer_expire_show_msg_26 is inline in timer state 1;
 *    the 16-bit charge cells call_charge_accum_b / call_credit_remaining; timer state 0 handles the screen events
 *    0200h / 0400h itself.
 *  ui_idle_status_refresh: the non-notify branch is ui_state_set(15h) (2.11 call_stat_via_tariff_lkup).
 *  ui_call_charge_disp_update: a lrec_flag_8125 / cfg_charge_flags_8113 switch for key 2Ah.
 *  ui_prompt_timeout_stage_a/b: 16-bit limits cfg_elapsed_limit_c724/c726, a 4000h mode-flag branch that restarts the
 *    input tasks instead of arming the limit timers.
 */
/* #include "TYPES.H"  -- included above */

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
/* one UI screen slot: header + two field entries (as UIDISP.C) */
struct tpl_ent { uint8_t a; uint8_t b; uint8_t *p; };


/* #include "BUFPOOL.H"  -- included above */
/* #include "RAMBLKS.H"  -- included above */
/* #include "CARDSLOT.H"  -- included above */
/* #include "RAMVIEWS.H"  -- included above */
/* #include "APDUFN.H"  -- included above */
/* #include "KERNEL.H"  -- included above */
/* #include "CARD.H"  -- included above */
/* the shared header types the charge cells as 32 bit (2.11 layout); in MTR1 they are 16 bit, declared below */
/* #include "GLOBALS.H"  -- included above */
/* #include "LRCSTATE.H"  -- included above */
/* #include "SWPSTATE.H"  -- included above */
/* #include "TMRSLOT.H"  -- included above */
/* #include "AUXDEV.H"  -- included above */
/* #include "UIDISP.H"  -- included above */
/* #include "UISLOT.H"  -- included above */
/* #include "UISTATE.H"  -- included above */
/* #include "UITASK.H"  -- included above */
/* #include "UIEVT.H"  -- included above */
/* #include "VFDDRV.H"  -- included above */
/* prototypes from KIPC.H, which this module does not include (it declares their functions
   with the shapes its ROM code was compiled against) */
/* extern void task_signal(uint8_t task, uint16_t mask);  -- declared above (merged module) */
/* extern void task_clear_flags(uint16_t a, uint16_t b);  -- declared above (merged module) */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);
extern void task_or_byte6(uint16_t a, uint16_t b);
extern void cur_tcb_clear_flags6(uint16_t a);
extern void task_clear_evt_bits();
/* extern void error_report(uint16_t err);  -- declared above (merged module) */
extern uint8_t  get_install_mode();   /* K&R: this module's ROM code passes default-promoted arguments */
/* void ui_call_event_task_reset(void);  -- defined above (merged module) */

/* ---- RAM cells this module uses that the shared headers do not name (MTR1 addresses) ---- */

/* ---- functions defined in this module ---- */
int ui_call_screen_input_hdlr(int unused);
int ui_call_screen_event_hdlr(int unused);
void ui_prompt_timeout_stage_a(void);
void ui_prompt_timeout_stage_b(void);

int ui_call_screen_input_hdlr(int unused)
{
    uint16_t v;

    if (event_grp23.w & 0x0001) {
        if (tariff_rate_lookup(&v))
            call_credit_amount = v;
        else
            call_credit_amount = lrec_rec_time_get(lrec_prev);
        if (call_credit_amount >= 0) {
            cardslot_waitcard_timer = 0x0b;
            ui_state_set_ex(0x40, 7);
            ui_slot_ctl_post_0x11(2);
        } else {
            ui_state_set_ex(0x42, 0x11);
            ui_secondary_slot_set(0x3f, 4, 0);
            if (!ui_dial_flag0_test())
                ui_msg_request(2, 0xa2);
            ui_slot_ctl_post_0x11(0x14);
            cardslot_waitcard_timer = 0x0a;
        }
    }
    if (event_grp23.w & 0x2000) {
        if (cardslot_waitcard_timer != 0x0c) {
            error_report(0x850);
            task_signal(TASK_CALL_STATE, 0x800);
        }
    }
    if (event_grp23.w & 0x0002) {
        task_set_flags(TASK_UI_CALL_INPUT, 3, ui_task_flag_arg);
        ui_tasks_19_1e_or_byte6_40();
        cardslot_waitcard_timer = 0x0a;
        if (card_sess_flag1_test())
            cardslot_waitcard_timer = 0x0b;
    }
    if (event_grp0.b.line_call_status_flags & 0x40)
        ui_event_handler(0x10, 0);
    if (event_grp0.b.ctl_events & 4)
        task_clear_evt_bits(TASK_UI_CALL_INPUT, 0x0e08);
    if (event_grp23.w & 0x1000) {
        if ((cfg_charge_flags_8113 & 7) == 0)
            task_clear_evt_bits(TASK_UI_CALL_INPUT, 8);
    }
    if (event_grp23.w & 0x0008) {
        if (call_timing_fetch()) {
            ui_state_post_notify(0x43, 0x13, 0);
            ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 0x14);
        }
        cardslot_waitcard_timer = 0x0c;
    }
    if (event_grp23.w & 0x8000) {
        rate_msg_stop();
        ui_event_handler(4, 0);
        return 0;
    }
    if (event_grp23.w & 0x0004) {
        if (tariff_rate_lookup(&v))
            call_credit_amount = v;
        else
            call_credit_amount = lrec_rec_time_get(lrec_prev);
        ui_state_set(0x3f);
        ui_secondary_slot_set(0x42, 4, 0x11);
        ui_msg_request(2, 0xa2);
        ui_slot_ctl_post_0x11(0x14);
        cardslot_waitcard_timer = 0x0a;
        ui_event_handler(0x11, 0);
    } else {
        switch (cardslot_waitcard_timer) {
        case 0:
            break;
        case 0x0a:
            if ((event_grp0.b.line_call_status_flags & 0x40) && ui_screen_id != 9) {
                switch (swipe_rx_status_code) {
                case 0:
                    break;
                case 1:
                    periph_task14_clear_notify();
                    task_set_flags(TASK_UI_CALL_INPUT, 2, ui_input_timeout_ticks);
                    ui_input_mode = 1;
                    break;
                case 2:
                    periph_task14_clear_notify();
                    ui_task_start_reset();
                    task_set_flags(TASK_UI_CALL_INPUT, 2, ui_task_flags_arg);
                    ui_input_mode = 2;
                    break;
                case 3:
                    periph_task14_clear_notify();
                    ui_msg_request(2, 0xa2);
                    task_clear_flags(TASK_UI_CALL_INPUT, 2);
                    if (++ui_input_count < 3) {
                        ui_state_set(0x3b);
                        ui_slot_ctl_post_0x11(0x68);
                        ui_input_mode = 3;
                    } else {
                        ui_input_count = 0;
                        ui_state_set(9);
                        ui_slot_ctl_post_0x11(0x19);
                        ui_input_mode = 6;
                    }
                    break;
                case 9:
                    periph_task14_clear_notify();
                    ui_task_start_reset();
                    task_set_flags(TASK_UI_INPUT, 2, ui_task_flags_arg);
                    ui_input_mode = 2;
                    break;
                case 4:
                    periph_task14_clear_notify();
                    task_clear_flags(TASK_UI_CALL_INPUT, 2);
                    if (!ui_dial_flag0_test())
                        ui_msg_request(2, 0xa2);
                    ui_state_set(7);
                    ui_slot_ctl_post_0x11(0x14);
                    ui_input_mode = 4;
                    ui_input_sub_a = 0;
                    ui_input_count = 0;
                    break;
                case 5:
                case 6:
                case 7:
                case 8:
                    break;
                case 10:
                    cardslot_waitcard_timer = 0x0b;
                    task_clear_flags(TASK_UI_CALL_INPUT, 2);
                    event_grp0.b.ctl_events &= 0xfd;
                    if (!(call_flags_a & 0x10)) {
                        if (tariff_rate_lookup(&v))
                            call_credit_amount = v;
                        else
                            call_credit_amount = lrec_rec_time_get(lrec_prev);
                        if (call_credit_amount >= 0) {
                            ui_state_set_ex(0x40, 7);
                            ui_slot_ctl_post_0x11(2);
                        } else {
                            ui_state_set(0x3f);
                            ui_secondary_slot_set(0x42, 4, 0x11);
                            if (!ui_dial_flag0_test())
                                ui_msg_request(2, 0xa2);
                            ui_slot_ctl_post_0x11(0x14);
                            cardslot_waitcard_timer = 0x0a;
                        }
                    } else {
                        if (!(ui_prompt_mode_flags & 0x1000) && (ui_prompt_mode_flags & 4) && (ui_prompt_mode_flags & 2)) {
                            ui_state_set(0x0b);
                            ui_secondary_slot_set(0x0b, 4, 0);
                            ui_slot_ctl(0x0c, 1, 0x0a);
                        }
                    }
                    ui_input_mode = 2;
                    break;
                default:
                    error_report(0x50);
                    error_report(0x2030);
                    break;
                }
            } else {
                if (event_grp23.w & 0x0400) {
                    if (swipe_rx_status_code != 0 && swipe_rx_status_code != 1) {
                        ui_input_mode = 2;
                        if (!card_sess_flag1_test())
                            event_grp0.b.ctl_events |= 2;
                    } else {
                        task_clear_flags(TASK_UI_CALL_INPUT, 2);
                        ui_state_set(0x3c);
                        ui_slot_ctl_post_0x11(5);
                        ui_secondary_slot_set(0x3a, 4, 0);
                    }
                    ui_event_handler(0x11, 0);
                } else if (event_grp23.w & 0x0200) {
                    ui_event_handler(2, 0);
                    task_clear_flags(TASK_UI_CALL_INPUT, 2);
                    ui_state_set(0x3e);
                    ui_secondary_slot_set(0x3e, 4, 0);
                    ui_slot_ctl(0x0c, 1, 0x0a);
                }
            }
            if (event_grp23.w & 0x0800) {
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                ui_state_set(0x1b);
                ui_input_tasks_reset();
                ui_event_handler(0x11, 0);
                ui_screen_id = 2;
            }
            if (ui_screen_id != 9) {
                switch (ui_input_mode) {
                case 1:
                    if (event_grp0.b.ctl_events & 2) {
                        if (!ui_dial_flag0_test())
                            ui_msg_request(2, 0xa2);
                        ui_state_set(0x3c);
                        ui_slot_ctl_post_0x11(0x12);
                    }
                    break;
                case 2:
                    if (event_grp0.b.ctl_events & 2) {
                        ui_state_set_ex(3, 0x0d);
                        ui_msg_request(0x19, 1);
                    }
                    break;
                }
            }
            break;
        case 0x0b:
            if ((call_mode_8986 & 0x0f) == 0x0b)
                break;
            if ((event_grp0.b.line_call_status_flags & 0x40) && ui_screen_id != 9) {
                switch (swipe_rx_status_code) {
                case 0:
                case 1:
                    periph_task14_clear_notify();
                    cardslot_waitcard_timer = 0x0a;
                    task_set_flags(TASK_UI_CALL_INPUT, 2, ui_input_timeout_ticks);
                    ui_input_mode = 1;
                    break;
                }
            } else {
                if (event_grp23.w & 0x0200) {
                    if (ui_call_screen_state != 1) {
                        ui_event_handler(2, 0);
                        ui_state_set(0x0b);
                        ui_secondary_slot_set(0x0b, 4, 0);
                        ui_slot_ctl(0x0c, 1, 0x0a);
                    }
                }
            }
            if (event_grp23.w & 0x0800) {
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                ui_state_set(0x1b);
                ui_input_tasks_reset();
                ui_event_handler(0x11, 0);
                ui_screen_id = 2;
            }
            break;
        case 0x0c:
            if (event_grp23.w & 0x1000)
                ui_call_charge_disp_update(0x2a);
            if (event_grp23.w & 0x0080)
                ui_prompt_timeout_stage_a();
            if (event_grp23.w & 0x0010) {
                ui_dial_flags |= 0x20;
                rate_msg_stop();
                if (lrec_retry_below_limit()) {
                    if (line_rec_flag3_find() && card_sess_flag1_test() && lrec_rec_time_get(lrec_cur) > 0 && !ui_dial_flag0_test())
                        charge_flag0_set_notify();
                    else
                        ui_call_charge_disp_update(0x41);
                } else
                    ui_call_charge_disp_update(0x2a);
                if ((prompt_option_flags_df27 & 2) && !ui_dial_flag012_test() && !ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                task_or_byte6(TASK_UI, 1);
            }
            if (event_grp23.w & 0x0020) {
                ui_dial_flags |= 0x20;
                if (lrec_retry_below_limit()) {
                    if (!(cfg_charge_flags_8113 & 1))
                        ui_call_charge_disp_update(0x41);
                } else
                    ui_call_charge_disp_update(0x2a);
                if (!ui_dial_flag0_test())
                    ui_msg_request(2, 0xa2);
                task_or_byte6(TASK_UI, 1);
            }
            break;
        }
    }
    return 0;
}

int ui_call_screen_event_hdlr(int unused)
{
    if (event_grp23.w & 0x0001) {
        if (ui_mode_phase_request == 3 && (call_credit_amount <= 0 || get_install_mode() == 1)) {
            ui_state_set(0x0e);
            ui_slot_ctl_post_0x11(2);
        }
        ui_task_1a_or_byte6_20();
        cardslot_waitcard_timer = 0;
    }
    if (event_grp23.w & 0x2000) {
        if (cardslot_waitcard_timer == 2) {
            event_grp23.w |= 0x80;
        } else {
            error_report(0x850);
            task_signal(TASK_CALL_STATE, 0x800);
        }
    }
    if (event_grp23.w & 0x4000) {
        if (cardslot_waitcard_timer != 2)
            ui_msg_request(0xa2, 0xa3);
    }
    if (event_grp23.w & 0x0002)
        task_set_flags(TASK_UI_CALL_EVENT, 2, ui_task_flag_arg);
    if (event_grp0.b.ctl_events & 2)
        task_clear_evt_bits(TASK_UI_CALL_EVENT, 0x0e00);
    if (event_grp23.w & 0x8000) {
        if (provision_table_checksum.periph_validator_status_flags & 4) {
            ui_state_set(0x2d);
            ui_event_handler(8, 0xff);
        } else if (cardslot_waitcard_timer == 3 || (event_grp23.w & 0x0100)) {
            ui_state_set(0x2c);
            ui_event_handler(8, 0xff);
        } else {
            task_signal(TASK_UI_CALL_SCREEN, 0x8000);
        }
        return 0;
    }
    switch (cardslot_waitcard_timer) {
    case 0:
        if (event_grp0.b.line_call_status_flags & 0x20) {
            ui_event_handler(0x10, 0);
            if (!(call_flags_a & 0x10))
                ui_state_set(0x0d);
        }
        if (event_grp23.w & 0x0200) {
            ui_event_handler(2, 0);
            if (call_phase == 2) {
                ui_state_set(0x3e);
                ui_secondary_slot_set(0x3e, 4, 0);
            } else {
                ui_state_set(0x0b);
                ui_secondary_slot_set(0x0b, 4, 0);
            }
            ui_slot_ctl(0x0c, 1, 0x0a);
        }
        if (event_grp23.w & 0x0400) {
            if (call_phase == 2) {
                if (call_input_mode == 2) {
                    ui_state_set(0x3c);
                    ui_slot_ctl_post_0x11(5);
                } else {
                    if (ui_dial_flag0_test())
                        ui_state_set_ex(1, 8);
                    else
                        ui_state_set_ex(0x3d, 8);
                    if (!ui_dial_flag0_test())
                        ui_slot_ctl_post_0x11(0x6a);
                }
                ui_event_handler(0x11, 0);
                ui_task_1a_or_byte6_20();
                cardslot_waitcard_timer = 1;
            } else {
                if (call_charge_accum_b > 0) {
                    if (call_credit_amount > 0) {
                        ui_state_post_notify(0x27, 8, 0);
                        ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 0x11);
                        ui_slot_ctl_post_0x11(0x28);
                    } else {
                        ui_state_set_ex(0x26, 8);
                        ui_slot_ctl_post_0x11(0x1f);
                    }
                    ui_event_handler(0x11, 0);
                    ui_task_1a_or_byte6_20();
                    cardslot_waitcard_timer = 1;
                } else {
                    ui_task_start_reset();
                    cardslot_waitcard_timer = 2;
                }
            }
        }
        if (event_grp23.w & 0x0800)
            ui_show_msg_1b_or_32_by_thr();
        break;
    case 1:
        if (event_grp0.b.line_call_status_flags & 0x20) {
            if (call_tariff_rate_amount > call_rate_threshold) {
                task_signal(TASK_UI_CALL_EVENT, 0x800);
                call_state = 0x11;
                ui_prompt_mode_flags &= 0xfffd;
                break;
            }
            if (call_charge_accum_b > 0) {
                ui_event_handler(0x10, 0);
                ui_state_set_ex(0x26, 8);
                ui_slot_ctl_post_0x11(0x1f);
            } else {
                cur_tcb_clear_flags6(0x20);
                ui_task_start_reset();
                cardslot_waitcard_timer = 2;
            }
        }
        if (event_grp23.w & 0x0800)
            ui_show_msg_1b_or_32_by_thr();
        break;
    case 2:
        if (event_grp23.w & 0x0080) {
            ui_prompt_timeout_stage_b();
        } else if (!(provision_table_checksum.periph_validator_status_flags & 4)) {
            if (event_grp23.w & 0x0010) {
                call_charge_accum_b = call_charge_limit_8c32 - call_credit_remaining;
                rate_msg_stop();
                ui_state_post_notify(0x29, 0x0f, 0);
                ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 8);
                if (prompt_option_flags_df27 & 2) {
                    ui_msg_request(2, 0xa2);
                    ui_slot_ctl(0x14, 1, 0x22);
                }
                ui_task_1a_or_byte6_20();
                task_or_byte6(TASK_UI, 0x20);
                task_or_byte6(TASK_UI, 1);
                ui_prompt_mode_flags &= 0xfffe;
            }
            if (event_grp23.w & 0x0020) {
                call_charge_accum_b = call_charge_limit_8c32 - call_credit_remaining;
                ui_state_post_notify(0x29, 0x0f, 0);
                ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 8);
                ui_msg_request(2, 0xa2);
                task_or_byte6(TASK_UI, 0x20);
                task_or_byte6(TASK_UI, 1);
                ui_prompt_mode_flags &= 0xfffe;
            }
        }
        if (event_grp0.b.line_call_status_flags & 0x20) {
            periph_task14_clear_notify();
            cur_tcb_clear_flags6(0x20);
        }
        if (event_grp23.w & 0x0040) {
            ui_prompt_elapsed_snapshot.l = call_prompt_timer_value;
            ui_state_post_notify(0x29, 0x0f, 0);
            ui_slot_fill_template((struct tpl *)ui_slot_ctl_state_a.raw, 8);
            task_or_byte6(TASK_UI, 0x20);
            task_or_byte6(TASK_UI, 1);
        }
        if (event_grp23.w & 0x0100)
            cardslot_waitcard_timer = 3;
        break;
    case 3:
        break;
    default:
        error_report(0x50);
        error_report(0x1c28);
        break;
    }
    return 0;
}

void ui_show_msg_0f_2(void) { ui_state_set_ex(0x0f, 2); }

void ui_idle_status_refresh(a)
uint8_t a;
{
    if (rate_msg_active_flag == 0) {
        if (a)
            ui_state_post_notify(0x15, 0, ui_msg_0f_timeout);
        else
            ui_state_set(0x15);
    }
    if ((call_route_hdr.call_state_9445 & 0x0f) == 8
        || ((call_route_hdr.call_state_9445 & 0x0f) == 9 && !(call_flags_8987 & 0x40))) {
        if (ui_dial_flag0_test())
            call_timer_start_task_26();
    }
}

void ui_call_charge_disp_update(uint8_t key)
{
    if (ui_dial_flag0_test()) {
        call_star_a_key_message(key);
    } else switch (key) {
    case 0x2a:
        if (lrec_flag_8125 == 0) {
            switch (cfg_charge_flags_8113 & 7) {
            case 1:
                ui_state_set_ex(0x6b, 5);
                break;
            case 2:
                ui_state_set_ex(0x6d, 5);
                break;
            case 4:
                ui_state_set_ex(0x6c, 5);
                break;
            default:
                if (card_sess_flag1_test())
                    ui_state_set_ex(0x2a, 5);
                else {
                    if (ui_prompt_elapsed.l < 100) {
                        if (call_display_toggle_flag == 0) {
                            ui_state_set_ex(0x41, 0x0f);
                            call_display_toggle_flag = 1;
                            break;
                        }
                    }
                    ui_state_set_ex(0x2a, 5);
                    call_display_toggle_flag = 0;
                }
            }
            call_display_toggle_flag = 0;
        } else {
            if (ui_prompt_elapsed.l < 100) {
                if (call_display_toggle_flag == 0) {
                    ui_state_set_ex(0x41, 0x0f);
                    call_display_toggle_flag = 1;
                    break;
                }
            }
            ui_state_set_ex(0x2a, 5);
            call_display_toggle_flag = 0;
        }
        break;
    case 0x41:
        if (call_display_toggle_flag == 0) {
            ui_state_set_ex(0x41, 0x0f);
            call_display_toggle_flag = 1;
        }
        break;
    }
    if (lrec_flag_8125 && !ui_dial_flag0_test())
        vfd_clear_line(1);
    task_or_byte6(TASK_UI, 1);
}

void ui_prompt_timeout_stage_a(void)
{
    uint32_t delta;
    periph_task14_clear_notify();
    if (ui_prompt_mode_flags & 0x30) {
        if (card_sess_flag1_test())
            ui_idle_status_refresh(0);
        timer_cancel(TASK_UI_CALL_INPUT, 0x10, 0xc000);
        timer_cancel(TASK_UI_CALL_INPUT, 0x20, 0xc000);
        return;
    }
    call_flags_a |= 0x40;
    ui_prompt_elapsed_snapshot.l = ui_prompt_elapsed.l;
    if (!(ui_prompt_mode_flags & 0x4000)) {
        if (ui_prompt_elapsed_snapshot.l >= cfg_elapsed_limit_c724) {
            delta = ui_prompt_elapsed.l - cfg_elapsed_limit_c724;
            timer_slot_start(TASK_UI_CALL_INPUT, 0x10, TREQ_RTC_RELATIVE, (uint16_t)&delta, 0, 0);
            ui_dial_flags &= ~0x20;
        }
        if (ui_prompt_elapsed_snapshot.l >= cfg_elapsed_limit_c726) {
            delta = ui_prompt_elapsed.l - cfg_elapsed_limit_c726;
            timer_slot_start(TASK_UI_CALL_INPUT, 0x20, TREQ_RTC_RELATIVE, (uint16_t)&delta, 0, 0);
            ui_dial_flags &= ~0x20;
        }
    } else {
        ui_input_tasks_reset();
        if (call_tariff_unit_rate == 0)
            cardslot_waitcard_timer = 0;
    }
    ui_call_charge_disp_update(0x2a);
    if (card_sess_flag1_test())
        task_signal(TASK_RATE_MSG, 0x10);
}

void ui_prompt_timeout_stage_b(void)
{
    uint32_t delta;
    periph_task14_clear_notify();
    if (ui_prompt_mode_flags & 0x20) {
        ui_idle_status_refresh(0);
        timer_cancel(TASK_UI_CALL_EVENT, 0x10, 0xc000);
        timer_cancel(TASK_UI_CALL_EVENT, 0x20, 0xc000);
        return;
    }
    call_flags_a |= 0x40;
    ui_prompt_elapsed_snapshot.l = (uint16_t)ui_prompt_elapsed.l;
    if (!(ui_prompt_mode_flags & 0x4000)) {
        if (ui_prompt_elapsed_snapshot.l < (uint16_t)cfg_elapsed_limit_c724) {
            error_report(0x50);
            error_report(0x2030);
        } else {
            delta = ui_prompt_elapsed.l - cfg_elapsed_limit_c724;
            timer_slot_start(TASK_UI_CALL_EVENT, 0x10, TREQ_RTC_RELATIVE, (uint16_t)&delta, 0, 0);
        }
        if (prompt_option_flags_df27 & 4) {
            if ((int32_t)ui_prompt_elapsed.l < cfg_elapsed_limit_c726 || !(cfg_elapsed_limit_c726 < cfg_elapsed_limit_c724)) {
                error_report(0x50);
                error_report(0x2030);
            } else {
                delta = ui_prompt_elapsed.l - cfg_elapsed_limit_c726;
                timer_slot_start(TASK_UI_CALL_EVENT, 0x20, TREQ_RTC_RELATIVE, (uint16_t)&delta, 0, 0);
            }
        }
    } else {
        ui_input_tasks_reset();
        ui_call_event_task_reset();
        if (call_tariff_unit_rate == 0)
            cardslot_waitcard_timer = 0;
    }
    rate_msg_stop();
    ui_state_set_ex(0x2a, 5);
    task_signal(TASK_RATE_MSG, 0x10);
    task_or_byte6(TASK_UI, 1);
}

void ui_show_msg_1b_or_32_by_thr(void)
{
    ui_msg_request(0x02, 0xa2);
    if (call_tariff_rate_amount > call_rate_threshold)
        ui_state_set(0x32);
    else
        ui_state_set(0x1b);
    if (call_phase == 2)
        ui_input_tasks_reset();
    ui_event_handler(0x11, 0);
    ui_screen_id = 2;
}

/* ======================================================================================================
   UICMDTAK 6FD6h-7002h
   ====================================================================================================== */
/* UICMDTAK.C -- MTR1 (PBAXS05) window 11, 6FD6h-7002h: card_sess_cmd_enable_take, test-and-clear of the card
 * session "command pending" bit (card_sess_flags bit 4): returns card_cmd_enable_flag != 0 as 0/1 when the bit
 * was set, and clears it.  Called near from the two UISTATE functions at 5194h and 5330h (527Ah, 534Bh).
 * 2.11 counterpart: none found (no 2.11 function tests card_sess_flags bit 4).
 */
/* #include "TYPES.H"  -- included above */
/* #include "GLOBALS.H"  -- included above */


uint8_t card_sess_cmd_enable_take(void);

uint8_t card_sess_cmd_enable_take(void)
{
    uint8_t r = 0;

    if (card_sess_flags & 0x10) {
        if (card_cmd_enable_flag)
            r = 1;
        card_sess_flags &= 0xef;
    }
    return r;
}
