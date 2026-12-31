/* UIMODE.C -- MTR1 (PBAXS05) window 4, 611Bh-70D4h: UI call-screen mode select/enter, language poll,
 * key-event handlers and the call-screen task handler (task 10h).
 * 2.11 counterparts: UIMODE.C (functions in the same order) and, for ui_call_screen_main_handler, UICLMAIN.C
 * (a separate module in 2.11; here it sits between ui_key_event_2_handler and ui_post_result_to_task10,
 * because 6668h calls the slotless ui_key_event_2_handler 6571h and ui_key_event_c00d_18_hdlr 7040h near).
 *
 * MTR1 differences from 2.11:
 *  ui_screen_state_init: no vfd_clear_screen in the handoff branch; ui_call_event_task_start is unconditional;
 *    the screen-0Ah branch ends with the new ui_idle_prompt_start (W04_70D5 object, near call).
 *  ui_mode_select_and_enter: clears cardslot_waitcard_timer itself (2.11 ui_cancel_timer_1a does); the language
 *    test is ui_language against bit 0 of the config byte DF22h (2.11 config_sel_pick_first_b).
 *  ui_call_screen_enter_mode: 16-bit credit cell call_credit_amount (2.11 32-bit call_credit_snapshot, no
 *    charge_delta add-on, no phase-10h time reference); ui_tasks_19_1e_or_byte6_40 where 2.11 resets the input
 *    tasks; call_status_display_select is written inline (ui_primary_slot_set / ui_state_set_ex).
 *  ui_screen_poll_dispatch: toggles ui_language itself (2.11 config_sel_cycle_next_b), no early return and no
 *    rate_msg_mode_state adjustment.
 *  ui_key_event_2_handler: flag 1 always posts state 0Ch (2.11 chooses by call_setup_sel_index).
 *  ui_call_screen_main_handler: screen ids 0..0Eh only (0Fh is the default case); the helper functions of the
 *    2.11 UICLMAIN module (allow check, slot show, timeout checks) are not present, their tests are inline;
 *    new idle-prompt retry counter ui_idle_prompt_tries; language reload from DF22h in screen 1.
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void ui_secondary_slot_set(uint16_t st, uint8_t bits, uint8_t b);
extern void ui_state_post_notify(uint16_t st, uint8_t b, uint16_t ticks);
void ui_task_1a_or_byte6_20(void);
void ui_input_tasks_reset(void);
extern void ui_secondary_state_set(uint16_t st, uint8_t bits, uint8_t b);
extern void ui_primary_slot_set(uint16_t st, uint8_t b);
extern void ui_mode_start_dispatch(uint8_t);
extern void display_class_text_line20(void);
extern void ui_state_set_ex(uint16_t st, uint8_t b);
extern void ui_task_start_reset(void);

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
/* the shared header types the credit cell as 32 bit (2.11 layout); in MTR1 it is 16 bit, declared below */
#include "GLOBALS.H"
#include "HW.H"
#include "HWBOOT.H"
#include "LRCSTATE.H"
#include "RATMSG.H"
#include "UIDISP.H"
#include "UIMODE.H"
#include "UISLOT.H"
#include "UITASK.H"
#include "VFDDRV.H"
#include "SWPCTL.H"
#include "UIEVT.H"
#include "UISTATE.H"
#include "UIIDLE.H"
#include "CALCDRPF.H"
#include "RATLKUP.H"
#include "CARDSESS.H"
#include "RATSTART.H"
#include "MSGQ.H"
#include "CALTONE.H"
/* prototypes from KIPC.H, which this module does not include (it declares their functions
   with the shapes its ROM code was compiled against) */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */
extern void tcb_or_flags4_by_id_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void ui_event_handler(uint8_t flags, uint8_t cause);

/* ---- functions this module calls ---- */

extern void context_push(uint16_t a, uint16_t b, uint16_t c);
extern void cur_tcb_clear_flags6(uint16_t a);
extern void  error_report();   /* K&R: this module's ROM code passes default-promoted arguments */
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_flags_reset_clr_slots(uint16_t a);
extern void task_or_byte6(uint16_t a, uint16_t b);
extern void task_signal_alt(uint16_t a, uint16_t b);
extern void display_text_line_ab08_tbl(uint8_t half);
extern void evt_bcast_pending_set(uint8_t bits);
extern void task_clear_flags_lo4_all(uint16_t mask);
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);
extern void task_signal(uint8_t task, uint16_t mask);

/* ---- RAM cells this module uses that the shared headers do not name (MTR1 addresses) ---- */

/* ---- functions defined in this module ---- */
void ui_screen_state_init(void);
void ui_mode_select_and_enter(void);
void ui_call_screen_enter_mode(uint8_t mode);
void ui_screen_poll_dispatch(void);
void ui_key_event_2_handler(uint8_t flags);
uint16_t ui_call_screen_main_handler(uint16_t p);
void ui_post_result_to_task10(uint8_t r);
void ui_key_event_c00d_18_hdlr(void);

void ui_screen_state_init(void)
{
    task_flags_reset_clr_slots(TASK_UI_CALL_SCREEN);
    rate_msg_stop();
    if (ui_screen_id == 0x0a) {
        ui_task_start_reset();
        call_mode_arg_8951 = 0;
        ui_state_set(0);
        ui_state_set_ex(0x2e, 0x12);
        display_class_text_line20();
        ui_screen_id = 0x0b;
        ui_idle_prompt_start();
    } else if (dla_handoff_flags & 2) {
        ui_msg_request(0x02, 0xa2);
        ui_state_set(0x20);
        ui_screen_id = 0x0d;
    } else {
        if (call_phase == 2 || call_phase == 1)
            ui_input_tasks_start_blocked();
        ui_call_event_task_start();
        if (call_phase == 2 || call_phase == 3) {
            tcb_or_flags4_by_id_locked(TASK_UI_CALL_SCREEN, 0x2000);
            tcb_or_flags4_by_id_locked(TASK_UI_CALL_EVENT, 0x2000);
        }
        task_or_byte6(TASK_UI_CALL_SCREEN, 8);
        task_signal_alt(TASK_UI, 1);
        ui_screen_id = 2;
        ui_event_handler(0x11, 0);
    }
}

void ui_mode_select_and_enter(void)
{
    ui_cancel_timer_1a();
    cardslot_waitcard_timer = 0;
    task_flags_reset_clr_slots(TASK_UI_CALL_SCREEN);
    ui_event_handler(0x02, 0);
    speech_prompt_state_reset();
    if (ui_language != (ui_screen_cfg_flags & 1))
        task_set_flags(TASK_UI_CALL_SCREEN, 3, service_msg_language_timeout);
    if (ui_screen_id == 9 && (call_flags_a & 1)
        && dial_pack_state_8aa1 != 0 && line_sub != 9) {
        if (call_flags_8987 & 0x40)
            ui_mode_start_dispatch(0x40);
        else
            ui_mode_start_dispatch(1);
    } else {
        ui_mode_start_dispatch(0x40);
    }
    ui_input_tasks_block();
    ui_call_event_task_block();
    if (ui_mode_phase_request == 2 || ui_mode_phase_request == 1)
        task_or_byte6(TASK_UI_CALL_SCREEN, 0x40);
    if (call_input_flag_8c89 == 1) {
        if (hw_input_sense(0) == 0)
            context_push(TASK_CALL_INPUT_FLAGS, 1, 0);
    }
    ui_screen_id = 1;
}

void ui_call_screen_enter_mode(uint8_t mode)
{
    uint16_t v;

    rate_msg_stop();
    if (tariff_rate_lookup(&v))
        call_credit_amount = v;
    else
        call_credit_amount = call_credit_remaining;
    ui_tasks_19_1e_or_byte6_40();
    ui_cancel_timer_1a();
    switch (mode) {
    case 2:
        ui_state_set(0x0f);
        msgq_init_buf_set_cursor(0);
        ui_event_handler(0x11, 0);
        ui_screen_id = 2;
        break;
    case 3:
        if (dial_pack_state_8aa1 && (call_flags_a & 1) && line_sub != 9) {
            ui_secondary_state_set(0x17, 0, 0);
            if (call_phase == 3 && call_credit_amount > 0) {
                ui_primary_slot_set(0x28, 7);
                ui_slot_ctl_post_0x11(0x25);
            } else {
                ui_primary_slot_set(0x12, 0);
                ui_slot_ctl_post_0x11(2);
            }
            ui_event_handler(0x11, 0);
            ui_task_1a_or_byte6_20();
            ui_screen_id = 2;
            break;
        }
        if (call_phase != 1 && call_phase != 0x10)
            ui_call_event_task_start();
        /* fall through */
    case 1:
        if (cardslot_waitcard_timer == 1 || cardslot_waitcard_timer == 2)
            cardslot_waitcard_timer = 0;
        if ((call_phase == 3 || call_phase == 0x10) && call_credit_amount > 0) {
            if (card_sess_flag1_test() || call_phase == 3)
                ui_state_set_ex(0x28, 7);
            else
                ui_state_set(0x12);
            if (call_phase == 0x10)
                ui_slot_ctl_post_0x11(2);
            else
                ui_slot_ctl_post_0x11(0x25);
        } else {
            ui_state_set(0x12);
            ui_slot_ctl_post_0x11(2);
        }
        ui_event_handler(0x11, 0);
        ui_task_1a_or_byte6_20();
        ui_screen_id = 2;
        break;
    case 4:
        if (call_phase != 0x10) {
            ui_state_set_ex(0x1a, 6);
            ui_event_handler(8, 0xff);
        } else
            ui_event_handler(4, 0);
        break;
    case 5:
        ui_event_handler(4, 0);
        break;
    case 6:
        ui_state_set_ex(0x11, 4);
        ui_cursor_offset = 4;
        break;
    default:
        error_report(0x850);
        task_signal(TASK_CALL_STATE, 0x800);
        break;
    }
}

void ui_screen_poll_dispatch(void)
{
    if (ui_language == 0)
        ui_language = 1;
    else
        ui_language = 0;
    if (ui_screen_id == 1) {
        task_clear_flags(TASK_UI_CALL_SCREEN, 3);
        if (ui_language != (ui_screen_cfg_flags & 1)) {
            rate_msg_stop();
            task_set_flags(TASK_UI_CALL_SCREEN, 3, service_msg_language_timeout);
            task_signal_grp(TASK_UI, 0x80);
        } else {
            ui_mode_start_dispatch(0x40);
        }
    } else {
        if (rate_msg_active_flag != 0) {
            rate_msg_stop();
            task_signal(TASK_RATE_MSG, 0x10);
        }
        if (call_phase == 0x10 && ui_screen_id == 9
            && (call_flags_a & 0x40)) {
            call_display_toggle_flag = 0;
            ui_call_charge_disp_update(0x2a);
        } else {
            task_signal_grp(TASK_UI, 0x80);
        }
    }
    if (ui_screen_id == 9)
        return;
    task_signal_grp(TASK_PERIPH_UI, 0x80);
}

void ui_key_event_2_handler(uint8_t flags)
{
    if (flags & 2) {
        periph_task14_clear_notify();
        ui_state_post_notify(0x0a, 0, ui_task_flag_arg);
        ui_secondary_slot_set(0x0b, 4, 0);
        ui_slot_ctl(0x0c, 1, 0x0a);
        ui_event_handler(2, 0);
    }
    if (flags & 1) {
        ui_state_set(0x0c);
        ui_event_handler(8, 0x16);
        if (call_phase == 0x10) {
            ui_input_tasks_block();
            cur_tcb_clear_flags6(0x40);
            call_phase_epilogue();
        }
    }
    if (flags & 8) {
        switch (ui_key_result_code) {
        case 0:
            ui_state_set(0x2f);
            ui_event_handler(8, 0xff);
            break;
        case 1:
            ui_state_set(0x44);
            ui_event_handler(8, 0xff);
            break;
        }
    }
    if (flags & 4) {
        ui_slot_ctl(1, 0, 0);
        speech_prompt_state_reset();
        task_signal(TASK_UI_CALL_INPUT, 0x1000);
    }
}

uint16_t ui_call_screen_main_handler(uint16_t p)
{
    if (ui_screen_id != 1) {
        if (event_grp0.b.line_call_status_flags & 0x20)
            ui_input_tasks_block();
        if ((event_grp0.b.line_call_status_flags & 0x40) && swipe_rx_status_code != 0) {
            if (dial_pack_state_is_2())
                ui_task_1e_block_clear_byte6();
            if (swipe_is_active()) {
                ui_call_event_task_block();
                ui_task_19_block_clear_byte6();
                ui_call_input_task_signal();
            }
        }
        if (event_grp0.b.ctl_events & 8)
            ui_event_handler(0x20, 0);
        if (event_grp0.w & 0x10)
            ui_msg_request(0x82, 0xa4);
        if (event_grp23.w & 0x20) {
            ui_state_set_ex(0x11, 4);
            ui_slot_ctl_post_0x11(100);
            ui_screen_prev = ui_screen_id;
            ui_screen_id = 0x0e;
            ui_cursor_offset = 4;
            ui_event_handler(0x11, 0);
        }
        if ((event_grp0.w & 0x100) && call_mode_sel_code != 0xff) {
            ui_state_set_ex(0x2e, 0x12);
            display_class_text_line20();
        }
        if (event_grp0.w & 0x200)
            ui_key_event_2_handler(8);
        if (event_grp0.w & 0x8000) {
            ui_state_set(0x31);
            event_grp0.w &= 0x7fff;
        }
        if (event_grp0.w & 0x1000) {
            ui_state_set(0x30);
            event_grp0.w &= 0xefff;
        }
    }
    switch (ui_screen_id) {
    case 0:
        break;
    case 1:
        if (event_grp0.w & 0x20) {
            ui_language = ui_screen_cfg_flags & 1;
            rate_msg_stop();
            ui_state_set(0x1f);
            task_clear_flags_lo4_all(TASK_UI_CALL_SCREEN);
            ui_screen_id = 10;
        } else {
            if (event_grp0.b.ctl_events & 4) {
                ui_language = ui_screen_cfg_flags & 1;
                ui_mode_start_dispatch(0x40);
            }
            if (event_grp0.b.ctl_events & 1)
                ui_mode_start_dispatch(0x40);
            ui_mode_start_dispatch(event_grp0.b.line_call_status_flags);
        }
        break;
    case 2:
        if ((event_grp23.w & 3) || (event_grp0.w & 0x400)) {
            msgq_init_buf_set_cursor(0);
            ui_event_handler(0x10, 0);
            if (event_grp23.w & 1) {
                ui_show_msg_0f_2();
                ui_task_flag_arg = ui_call_screen_word_src_a;
            } else if (event_grp23.w & 2) {
                if (event_grp23.w & 4) {
                    periph_task14_clear_notify();
                    ui_msg_request(2, 0xa2);
                    ui_state_set(0x14);
                    break;
                }
                ui_task_start_reset();
                display_text_line_ab08_tbl(0);
                display_text_line_ab08_tbl(1);
                if (line_records.line_rec[ui_call_screen_tab_index].flags & 0x40) {
                    if (line_records.line_rec[ui_call_screen_tab_index].unk_38 & 1)
                        task_signal(TASK_RATE_MSG, 0x20);
                } else {
                    display_text_line_ab08_tbl(0);
                    display_text_line_ab08_tbl(1);
                    msgq_reset_put_dial_digits(dial_digit_buf);
                    ui_task_flag_arg = ui_call_screen_word_src_b;
                    task_set_flags(TASK_UI_CALL_SCREEN, 2, ui_task_flag_arg);
                    ui_task_flag_arg = 0;
                }
            }
            ui_input_tasks_reset();
            ui_call_event_task_reset();
            if (!(event_grp23.w & 2))
                ui_screen_id = 3;
        }
        if (event_grp23.w & 8)
            ui_state_set_ex(0x21, 2);
        if (event_grp0.b.ctl_events & 2) {
            ui_screen_id = 3;
            call_line_slot_select_start(4, p);
        }
        break;
    case 3:
        if (event_grp23.w & 0x80) {
            task_signal(TASK_UI_INPUT, 2);
            task_signal(TASK_UI_CALL_INPUT, 2);
            task_signal(TASK_UI_CALL_EVENT, 2);
            ui_screen_id = 4;
        } else if (event_grp23.w & 0x100) {
            ui_input_tasks_reset();
            ui_event_handler(2, 0);
            ui_screen_id = 6;
        } else {
            if (event_grp23.w & 0x1000) {
                if (call_flags_8987 & 4)
                    ui_show_msg_0f_2();
                ui_key_event_2_handler(2);
                ui_screen_id = 5;
            }
            if (event_grp23.w & 0x40) {
                ui_state_post_notify(0x0b, 0, ui_task_flag_arg);
                ui_screen_id = 4;
            }
            ui_key_event_c00d_18_hdlr();
            if (event_grp0.w & 0x200)
                ui_key_event_2_handler(8);
            if (event_grp23.w & 0x800)
                ui_key_event_2_handler(1);
            else {
                if (event_grp23.w & 3)
                    ui_event_handler(0x10, 0);
                if ((call_flags_a & 1) && ui_screen_id == ui_screen_prev)
                    ui_screen_id = 9;
            }
        }
        break;
    case 4:
        if (event_grp23.w & 0x1000) {
            ui_task_flag_arg = 0;
            ui_key_event_2_handler(2);
            ui_screen_id = 5;
        }
        if (event_grp23.w & 0x100) {
            ui_event_handler(2, 0);
            ui_screen_id = 6;
        }
        ui_key_event_c00d_18_hdlr();
        break;
    case 5:
        if (event_grp23.w & 0x2100) {
            ui_key_event_2_handler(4);
            ui_event_handler(2, 0);
            ui_screen_id = 6;
        } else if (event_grp23.w & 0x800) {
            ui_key_event_2_handler(1);
        } else {
            if (event_grp23.w & 0x80)
                task_signal(TASK_UI_CALL_INPUT, 2);
            ui_key_event_c00d_18_hdlr();
        }
        break;
    case 6:
        if (event_grp23.w & 0x200) {
            if (call_phase == 0x10 && !(call_flags_a & 1)
                && ((ui_prompt_mode_flags & 2) || !(call_event_flags & 0x80))) {
                if (!(ui_call_screen_flags & 0x80))
                    ui_state_set_ex(0x10, 3);
            } else
                ui_state_set_ex(0x10, 3);
        }
        if (event_grp23.w & 0x1000) {
            if (event_grp23.w & 0x4000) {
                if (dial_pack_state_8aa1 == 2 && !(dial_pack_flags_8a9c & 8)) {
                    ui_state_set(0x0b);
                    task_set_flags(TASK_UI_CALL_SCREEN, 1, ui_call_screen_task_flags_b);
                } else {
                    ui_state_set(0x13);
                    task_set_flags(TASK_UI_CALL_SCREEN, 1, ui_call_screen_task_flags_c);
                }
                ui_screen_id = 8;
            } else {
                ui_key_event_2_handler(2);
                ui_screen_id = 7;
            }
        }
        if (event_grp23.w & 0x400) {
            speech_prompt_state_reset();
            ui_idle_status_refresh(1);
            ui_tasks_19_1e_or_byte6_40();
            ui_screen_id = 9;
            if (call_tone_state == 1 && call_state == 0x0d && (call_flags_a & 1)) {
                ui_idle_prompt_tries = 0;
                task_set_flags(TASK_UI_CALL_SCREEN, 2, 0x12c);
            }
        }
        break;
    case 7:
        if (event_grp23.w & 0x400) {
            speech_prompt_state_reset();
            task_clear_flags(TASK_UI_CALL_SCREEN, 1);
        }
        if ((event_grp0.b.ctl_events & 1) || (event_grp23.w & 0x400)) {
            ui_idle_status_refresh(0);
            ui_tasks_19_1e_or_byte6_40();
            evt_bcast_pending_set(0x40);
            ui_screen_id = 9;
        }
        break;
    case 8:
        if ((event_grp23.w & 1) && rate_msg_active_flag == 0) {
            ui_task_start_reset();
            ui_state_set_ex(0x2e, 0x12);
            display_class_text_line20();
        }
        if (event_grp23.w & 0x1000) {
            ui_state_set(0x0b);
            task_set_flags(TASK_UI_CALL_SCREEN, 1, ui_call_screen_task_flags_b);
        } else if (event_grp0.b.ctl_events & 1) {
            ui_idle_status_refresh(0);
            ui_tasks_19_1e_or_byte6_40();
            evt_bcast_pending_set(0x40);
            ui_screen_id = 9;
        } else
            ui_key_event_c00d_18_hdlr();
        break;
    case 9:
        if (event_grp0.w & 0x100)
            ui_idle_status_refresh(1);
        if (event_grp23.w & 0x8000) {
            rate_msg_stop();
            if (rate_type_is_0d()) {
                ui_event_handler(4, 0);
            } else {
                ui_event_handler(1, 0);
                task_set_flags(TASK_UI_CALL_SCREEN, 4, ui_call_screen_task_flags_a);
                ui_idle_status_refresh(0);
            }
        }
        if (event_grp0.b.ctl_events & 2) {
            if (ui_idle_prompt_tries++ < 5 && (call_flags_a & 1)) {
                ui_slot_ctl(0x0a, 1, 0x74);
                task_set_flags(TASK_UI_CALL_SCREEN, 2, 0xdc);
            }
        }
        break;
    case 10:
        if (event_grp0.w & 0x40) {
            ui_mode_start_dispatch(0x40);
            ui_screen_id = 1;
        }
        break;
    case 11:
        if (event_grp0.b.ctl_events & 2) {
            if (ui_idle_prompt_tries++ < 5) {
                ui_slot_ctl(0x0a, 1, 0x74);
                task_set_flags(TASK_UI_CALL_SCREEN, 2, 0xdc);
            }
        }
        break;
    case 12:
        ui_event_handler(0, 0);
        break;
    case 13:
        break;
    case 14:
        if (ui_cursor_offset != 0 && (event_grp23.w & 1)) {
            vfd_set_cursor(0x20 - ui_cursor_offset);
            vfd_put_char(0x58);
            ui_cursor_offset--;
        }
        if (ui_cursor_offset != 0)
            break;
        if (!(event_grp0.w & 0x80))
            break;
        ui_screen_id = ui_screen_prev;
        periph_task14_clear_notify();
        ui_event_handler(2, 0);
        if (ui_screen_id == 2) {
            ui_event_handler(0x11, 0);
            if (dial_class_enable_flag && (dial_class_flags_8952 & 2)) {
                ui_state_set_ex(0x2e, 0x12);
                display_class_text_line20();
                ui_msg_request(1, 0x0b);
                ui_state_post_notify(0x0d, 0, ui_menu_timeout_ticks);
                ui_slot_ctl_post_0x11(2);
            } else if (call_flags_8987 & 4) {
                if (call_flags_a & 1)
                    ui_state_set_ex(0x10, 3);
                if (!(call_flags_a & 1)) {
                    if (call_state == 6)
                        ui_screen_id = 5;
                }
            } else {
                ui_state_set(0x0d);
                ui_slot_ctl_post_0x11(2);
            }
        }
        if (ui_screen_id == 4 || ui_screen_id == 3) {
            if (call_state == 7) {
                ui_state_set_ex(0x10, 3);
            } else {
                ui_state_set(0x0a);
                ui_slot_ctl(0x0c, 1, 0x0a);
            }
        }
        if (ui_screen_id == 5) {
            ui_state_set(0x0a);
            ui_slot_ctl(0x0c, 1, 0x0a);
            if (event_grp23.w & 0x2100) {
                ui_key_event_2_handler(4);
                ui_event_handler(2, 0);
                ui_screen_id = 6;
            }
        }
        if (ui_screen_id == 6 || ui_screen_id == 7 || ui_screen_id == 8 || ui_screen_id == 9) {
            ui_state_set(0x0b);
            ui_slot_ctl(0x0c, 1, 0x0a);
        }
        if (call_state_wake_req == 1) {
            call_state_wake_req = 0;
            task_signal(TASK_CALL_STATE, 0x10);
        }
        break;
    default:
        error_report(0x850);
        task_signal(TASK_CALL_STATE, 0x800);
        break;
    }
    return 0;
}

void ui_post_result_to_task10(uint8_t r)
{
    ui_key_result_code = r;
    task_signal_grp(TASK_UI_CALL_SCREEN, 0x200);
}

void ui_key_event_c00d_18_hdlr(void)
{
    if (!(event_grp23.w & 0x18))
        return;
    if ((event_grp23.w & 8) && (event_grp23.w & 0x10)) {
        ui_msg_request(0x02, 0xa2);
        ui_state_set(0x38);
    } else if (event_grp23.w & 8) {
        ui_state_set_ex(0x21, 2);
    } else {
        ui_msg_request(0x02, 0xa2);
        if (call_class_a.flags & 0x40)
            ui_state_set(0x2f);
        else
            ui_state_set(0x1b);
    }
    ui_screen_id = 2;
    ui_event_handler(0x11, 0);
}
