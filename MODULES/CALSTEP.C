/* CALSTEP.C (MTR1 PBAXS05) -- the call state machine (window 5, 5000h-5E17h) and the coin-hook return (5E18h-5F7Bh).
 * 2 C function(s), ROM order.  2.11 counterparts: CALSTEP.C call_state_machine and CNHOOK.C coin_hook_return.
 *
 * MTR1 is the older form: the 2.11 call_step_advance_save / call_step_table_run_P2a / call_type_gate and the step
 * table are not here (the step-table runner is far, w15:6179); the state machine has states 0-14h (2.11 also 15h/16h);
 * the entry-check and special-type tests are written inline; the PIN-entry hand-back flag is the cell 86ca.
 */
#include "TYPES.H"
extern void coin_accept();   /* K&R: this module's ROM code calls it without an argument (CALTYPE.C defines coin_accept(uint8_t)) */

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
/* MTR1: the call-state event task is 23h (2.11 TASK_CALL_STATE_EVENT = 26h) */
#include "CARD.H"
#include "GLOBALS.H"
#include "AUXDEV.H"
#include "CALACT.H"
#include "CALCDRPF.H"
#include "CALCLTBL.H"
#include "CALDIAL.H"
#include "CALDIGCP.H"
#include "CALEVENT.H"
#include "CALMODCH.H"
#include "CALMSG.H"
#include "CALPHSET.H"
#include "CALPOST.H"
#include "CALREC.H"
#include "CALRTINI.H"
#include "CALSTEP.H"
#include "CALTONE.H"
#include "CALWTMR.H"
#include "CDRREC.H"
#include "CNHOOK.H"
#include "DIANUM.H"
#include "DIAVALID.H"
#include "DLAHAND.H"
#include "FARFETCH.H"
#include "HWPORTC3.H"
#include "KSCHED.H"
#include "LINEND.H"
#include "LRCSTATE.H"
#include "CARDSESS.H"
#include "MSGQ.H"
#include "UISLOT.H"
#include "UISTATE.H"
#include "CRDBCD.H"
#include "CALGATE.H"
#include "DIGPACK.H"
#include "CALEV44.H"
#include <STRING.H>   /* memset_alt: library call */

/* ---- RAM this module uses that GLOBALS.H (2.11 layout) does not carry (MTR1 cells) ---- */

extern struct dial_entry dial_entries[10];        /* e195 */

/* ---- functions this module calls ---- */
extern uint8_t call_alt_dial(uint8_t key);
extern uint8_t call_dial_driver(uint8_t arg);
extern uint8_t call_dial_digit_append(uint16_t flags, uint8_t *s);
extern void call_state_step(uint8_t step);
extern void error_report();
extern void *memset_alt(void *d, uint8_t v, uint16_t n);
extern void task_clear_flags();
extern void task_set_flags();
extern void task_set_flags_cur();
extern void task_signal();
extern void task_signal_grp();
extern void task_or_byte6(uint8_t task, uint8_t bits);
extern void task_flags_mask_sig_wrap();
extern uint8_t periph_txq_put_char(uint8_t ch);
extern uint8_t periph_txq_put_byte_flag10(uint8_t ch);
extern void call_event_dispatch_switch(uint8_t a);
/* ---- functions defined in this module ---- */
uint16_t call_state_machine(uint16_t key);
void coin_hook_return(void);

uint16_t call_state_machine(uint16_t key)
{
    uint8_t  lb;
    uint8_t  la;
    uint8_t *bp;
    uint8_t  buf[0x34];

    memset_alt(buf, 0, 0x34);
    if ((event_grp23.w & 1) && ui_dial_flag012_test() &&
        (call_state == 0xd || dial_valid_flag_8993 == 8 || dial_valid_flag_8993 == 6) &&
        craft_session_active == 1 &&
        !(periph_txq_option_flags & 0x10) && call_key_buf_wr_ptr < &call_key_buf[29]) {
        *call_key_buf_wr_ptr++ = key;
        task_signal(TASK_CALL_STATE_EVENT, 0x10);
    }
    if ((event_grp0.b.line_call_status_flags & 0x40) && swipe_rx_status_code)
        call_phase_set1_clear_tasks();
    if (event_grp0.b.line_call_status_flags & 0x20)
        call_state_enter_3_sig_task();
    if ((event_grp23.w & 0x2000) && (call_flags_8aa3 & 1))
        call_phase = 0x10;
    if (event_grp23.w & 0x4000) {
        call_record_setup();
        if (call_state == 1 || call_state == 2 || call_state == 3)
            call_setup_compare(8);
    }
    if (event_grp23.w & 0x800) {
        if (call_state == 0xd)
            call_phase_epilogue();
        else if (craft_session_active == 1) {
            call_state_post_disp();
            ui_event_handler(4, 0);
        } else
            call_event_dispatch_switch(1);
    }
    if ((dial_pack_state_8aa1 == 2 && line_sub == 9) ||
        (dial_pack_state_8aa1 == 2 && !(dial_pack_flags_8a9c & 8) && !(call_class_rows[coin_class_idx][0x1a] & 1) &&
         call_coin_route_pending != 0)) {
        if (event_grp23.w & 0x2000)
            call_state = 4;
        if (event_grp0.b.ctl_events & 8)
            task_signal(TASK_CALL_STATE, 0x2000);
    }
    if (dial_valid_flag_8993 != 8 && ((dial_class_flags_8952 & 2) || (call_mode_sel_code == 0xff && !(call_flags_a & 8))) &&
        (event_grp0.b.ctl_events & 4) && call_state != 5 &&
        (!(call_flags_8987 & 0x40) || call_state != 0xa) && call_state != 0xd)
        task_signal_grp(TASK_UI_CALL_SCREEN, 0x100);
    switch (call_state) {
    case 0:
        if (event_grp23.w & 0x100) {
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x20);
            call_state = 0xf;
            if (!(cfg_cdr_full_no_error & 4))
                portc3_release_seq();
        }
        break;
    case 1:
        if (event_grp23.w & 1) {
            call_state_m_9431_clear = 0;
            speech_prompt_reset_wrapper();
            call_route_buffers_init();
            call_mode_8986 = (call_mode_8986 & 0xf0) | 2;
            call_route_hdr.call_state_9445 = 0x2f;
            context_push(TASK_UI_CALL_SCREEN, 1, 0);
            call_state = 2;
            periph_txq_put_char(0x41);
            call_step_table_run_P2a(0x120, (uint8_t *)&key);
        }
        if (event_grp23.w & 2) {
            call_route_buffers_init();
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x10);
            bp = buf;
            nibble_unpack(line_records.rows[key] + 3, bp, 0x10);
            if (buf[0] == 0xc && buf[1] == 0xc && (periph_txq_option_flags & 1)) {
                call_mode_8986 = (call_mode_8986 & 0xf0) | 2;
                call_route_hdr.call_state_9445 = 0x2f;
                call_state = 2;
                periph_txq_put_char(0x41);
                ui_dial_flags |= 1;
                aux_dev_reset_list();
                speech_prompt_reset_wrapper();
                context_push(TASK_UI_CALL_SCREEN, 1, 0);
                break;
            }
            if (call_line_rec_plain_test(key) == 0) {
                speech_prompt_reset_wrapper();
                call_mode_8986 = (call_mode_8986 & 0xf0) | 2;
                call_state = 2;
                periph_txq_put_char(0x41);
                call_line_slot_select_start(2, key);
            } else {
                context_push(TASK_UI_CALL_SCREEN, 6, 0);
            }
        }
        break;
    case 2:
        if ((event_grp23.w & 1) && !(call_flags_8987 & 4)) {
            if (ui_dial_flag0_test() == 0) {
                context_push(TASK_UI_CALL_SCREEN, 1, 0);
                call_step_table_run_P2a(0x120, (uint8_t *)&key);
            }
        } else {
            if (event_grp23.w & 2) {
                if (call_line_rec_plain_test(key) == 0) {
                    task_signal_grp(TASK_UI_CALL_SCREEN, 0x10);
                    break;
                }
                context_push(TASK_UI_CALL_SCREEN, 6, 0);
            }
            if (event_grp0.b.ctl_events & 1)
                call_step_table_run_P2a(1, 0);
        }
        break;
    case 3:
        break;
    case 4:
        if ((event_grp23.w & 0x2000) && dial_pack_state_8aa1 == 2 && line_sub == 9)
            coin_accept();
        if ((event_grp23.w & 0x2000) && dial_pack_state_8aa1 == 2 && !(dial_pack_flags_8a9c & 8) &&
            !(call_class_rows[coin_class_idx][0x1a] & 1) && call_coin_route_pending != 0)
            coin_accept();
        if (event_grp0.b.line_call_status_flags & 0x60)
            task_clear_flags(TASK_CALL_STATE, 1);
        if ((event_grp0.b.line_call_status_flags & 0x20) && call_setup_dialed_number())
            call_mode_set_bit2_dispatch();
        if ((event_grp23.w & 0x2000) && (call_flags_8aa3 & 1) && call_setup_dialed_number()) {
        }
        if ((event_grp23.w & 0x4000) && line_sub != 9)
            coin_hook_return();
        if (event_grp23.w & 0x1000) {
            call_state = 0x11;
            break;
        }
        if (event_grp23.w & 8) {
            if (card_sess_flag1_test() && call_class_a.type == 0x63 && (call_class_a.type & 0xf) != 7 &&
                dial_class_variant == 0 && (dial_option_flags_df10 & 0x20))
                call_state_step(0);
            else
                call_state_step(1);
        }
        if (event_grp0.b.ctl_events & 1)
            call_state_step(0);
        break;
    case 5:
        if ((event_grp23.w & 1) || (event_grp0.b.ctl_events & 4))
            dial_number_validate((uint8_t *)&key);
        if ((event_grp23.w & 0x4000) || ((event_grp23.w & 0x2000) && (call_flags_8aa3 & 1))) {
            call_flags_a &= 0x7f;
            task_clear_flags(TASK_CALL_STATE, 3);
            ui_prompt_mode_flags &= 0xfffe;
            if (call_mode_sel_code == 0)
                call_mode_sel_code = 0xff;
            call_release();
        }
        break;
    case 6:
        if (event_grp23.w & 0x10) {
            task_clear_flags(TASK_CALL_STATE, 1);
            ui_call_screen_state = 3;
            call_setup_compare(0x40);
        } else if ((event_grp0.b.ctl_events & 1) || (event_grp23.w & 0x20)) {
            ui_call_screen_state = 2;
            if (event_grp0.b.ctl_events & 1) {
                dla_handoff_try_complete(0xb);
                line_event_notify(0xa);
            } else {
                task_clear_flags(TASK_CALL_STATE, 1);
                line_event_notify(9);
            }
            call_msg_flags |= 0x40;
            if (!(ui_cardslot_flags.b.lo & 1) || (dial_pack_flags_8a9c & 4))
                ui_event_handler(4, 0);
            else if (call_phase == 0x10)
                task_signal(TASK_CALL_UI_EVENTS, 0x400);
            else
                call_state_step(1);
        } else {
            if (event_grp23.w & 0x400)
                context_push(TASK_UI_CALL_SCREEN, 0x1000, 0);
            if (call_hold_pending_flag == 1) {
                call_state_next_code = call_state;
                call_state = 0x13;
                call_pin_digits_remaining = 4;
                context_push(TASK_UI_CALL_SCREEN, 0x20, 0);
                call_hold_pending_flag = 0;
            }
            if ((event_grp23.w & 0x2000) && (call_flags_8aa3 & 1))
                call_gate_dispatch_check(1);
            if (event_grp23.w & 8) {
                if (call_phase == 0x10) {
                    if (call_class_a.type == 0x63 && (dial_option_flags_df10 & 0x20))
                        call_state_step(0);
                    else
                        call_state_step(1);
                    cfg_charge_cells_clear();
                }
            }
        }
        break;
    case 7:
        if (event_grp0.w & 0x10) {
            context_push(TASK_UI_CALL_SCREEN, 0x200, 0);
            if ((dial_class_flags_8952 & 2) || (call_mode_sel_code == 0xff && !(call_flags_a & 8)))
                task_set_flags(TASK_CALL_STATE, 3, 0xc8);
        }
        if (event_grp0.w & 0x40) {
            if ((call_class_a.status == 1 && (call_class_a.flags & 0x80) && (call_class_a.flags & 1))
             || (!(dial_pack_flags_8a9c & 8) && dial_pack_state_8aa1 == 2 && call_coin_route_pending)
             || (call_line_rec_in_use && (line_records.rows[ui_call_screen_tab_index][0] & 1)
                 && (line_records.rows[ui_call_screen_tab_index][0] & 0x80))) {
                if (dial_pack_state_8aa1 != 2 || call_class_a.status != 1 || !(call_flags_a & 1) || (call_class_a.flags & 0x80))
                    call_flags_8987 |= 0x40;
                if (call_class_a.status == 1 && (call_class_a.flags & 0x80))
                    goto L5b11;
                if (call_line_rec_in_use != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 1) &&
                    (line_records.rows[ui_call_screen_tab_index][0] & 0x80)) {
L5b11:
                    if (call_coin_route_pending == 0 || (call_class_rows[coin_class_idx][0x1a] & 1)) {
                        if (call_flags_8987 & 4)
                            call_mode_sel_code = line_records.rows[ui_call_screen_tab_index][2];
                        else
                            call_mode_sel_code = dial_entries[dial_entry_sel_idx].mode_sel;
                        call_class_table_lookup(call_mode_sel_code);
                    }
                    call_mode_busy_flag = 1;
                }
                if (call_dial_driver(key) == 0) {
                    speech_prompt_state_reset();
                    task_signal(TASK_RELAY_SEQ_A, 1);
                    task_or_byte6(TASK_CALL_STATE, 2);
                    call_state = 8;
                } else
                    call_state = 9;
            } else {
                if (call_alt_dial(key) == 0) {
                    speech_prompt_state_reset();
                    task_signal(TASK_RELAY_SEQ_A, 1);
                    task_or_byte6(TASK_CALL_STATE, 2);
                    call_state = 8;
                } else
                    call_state = 0xb;
            }
        }
        if (event_grp0.w & 0x20)
            ui_event_handler(4, 0);
        break;
    case 8:
        if (!(event_grp0.b.line_call_status_flags & 2))
            break;
        periph_txq_put_char(0x2b);
        if ((call_class_a.status == 1 && (call_class_a.flags & 0x80) && (call_class_a.flags & 1)) ||
            (!(dial_pack_flags_8a9c & 8) && dial_pack_state_8aa1 == 2 && call_coin_route_pending != 0) ||
            (call_line_rec_in_use != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 1) &&
             (line_records.rows[ui_call_screen_tab_index][0] & 0x80))) {
            if (call_dial_driver(key) == 0) {
                call_tone(1);
                if (call_class_a.status == 1 && (call_class_a.flags & 0x80)) {
                    call_state = 9;
                    call_tone(4);
                } else {
                    if ((call_route_hdr.dial_byte_9444 & 4) || ((call_flags_8987 & 4) && (line_records.rows[ui_call_screen_tab_index][0] & 0x20)))
                        periph_txq_put_char(0x2e);
                }
                context_push(TASK_UI_CALL_SCREEN, 0x400, 0);
            } else {
                call_state = 9;
                call_tone(4);
            }
        } else {
            if (call_alt_dial(key) == 0) {
                call_tone(1);
                if ((call_route_hdr.dial_byte_9444 & 4) || ((call_flags_8987 & 4) && (line_records.rows[ui_call_screen_tab_index][0] & 0x20)))
                    periph_txq_put_char(0x2e);
                context_push(TASK_UI_CALL_SCREEN, 0x400, 0);
            } else {
                call_state = 0xb;
                call_tone(4);
            }
        }
        break;
    case 9:
        call_dial_driver(key);
        break;
    case 10:
        if (event_grp23.w & 1) {
            dtmf_poll_a_pending = 0;
            if (call_dial_digit_append(0x100, (uint8_t *)&key)) {
                task_clear_flags(TASK_CALL_STATE, 1);
                call_dial_digit_flag = 0;
                call_type_code_resolve_pub();
                task_set_flags(TASK_CALL_STATE, 3, 0x1f4);
                call_state = 0xd;
            }
        }
        if (event_grp0.b.ctl_events & 1) {
            if (call_dial_digit_flag != 0) {
                call_dial_digit_flag = 0;
                call_dial_digit_append(1, 0);
                call_type_code_resolve_pub();
                task_set_flags(TASK_CALL_STATE, 3, 0x1f4);
                call_state = 0xd;
            }
        }
        break;
    case 11:
        call_alt_dial(key);
        break;
    case 12:
        break;
    case 13:
        if (event_grp23.w & 2) {
            if (call_last_key_8119 == key && call_phase == 0x10 && card_sess_flag1_test() &&
                (cfg_charge_flags_8113 & 1))
                call_charge_card_check();
        }
        if ((call_flags_8987 & 0x40) && (ui_prompt_mode_flags & 0x4000))
            task_signal(TASK_CALL_UI_EVENTS, 4);
        b2a_gap_6d23(key);
        if ((call_flags_8987 & 0x40) && (event_grp0.b.ctl_events & 4)) {
            task_signal(TASK_RATE_MSG, 0x10);
            if (ui_dial_flag0_test())
                call_timer_start_task_26();
        }
        break;
    case 14:
        break;
    case 15:
        if (event_grp23.w & 0x200) {
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x40);
            call_state = 0;
        }
        break;
    case 16:
        if (event_grp0.b.line_call_status_flags & 2) {
            if (call_cfg_flag_df12 != 0)
                task_set_flags_cur(4, 0x19);
            else {
                call_tone(1);
                context_push(TASK_UI_CALL_SCREEN, 0x400, 0);
            }
        }
        if (event_grp0.b.ctl_events & 8) {
            periph_txq_put_char(0x27);
            la = 0x1c;
            periph_txq_put_byte_flag10(la);
            periph_txq_put_char(0x26);
            call_tone(1);
            context_push(TASK_UI_CALL_SCREEN, 0x400, 0);
        }
        if (card_sess_flag1_test())
            call_credit_amount = lrec_rec_time_get(lrec_prev);
        break;
    case 17:
        break;
    case 18:
        if (event_grp0.b.ctl_events & 1) {
            if (dla_handoff_flags & 2)
                task_set_flags(TASK_CALL_STATE, 1, 0x1f4);
            else
                call_teardown_idle_state();
        }
        break;
    case 19:
        call_hook_return_flag_86ca = 0;
        if (event_grp23.w & 0x10)
            call_state_wake_req = 1;
        if (key == 0xb)
            break;
        if (key == 0xc)
            break;
        pin_buf[4 - call_pin_digits_remaining] = key;
        if (call_pin_digits_remaining != 0) {
            if (event_grp23.w & 1) {
                context_push(TASK_UI_CALL_SCREEN, 1, 0);
                call_pin_digits_remaining--;
            }
        }
        if (call_pin_digits_remaining == 0) {
            task_set_flags(TASK_CALL_STATE, 2, 0x32);
            call_pin_digits_remaining = 4;
            call_state = 0x14;
        }
        break;
    case 20:
        if (event_grp0.b.ctl_events & 2) {
            call_hook_return_flag_86ca = 1;
            call_state = call_state_next_code;
            call_state_next_code = 0x13;
            task_signal_grp(TASK_UI_CALL_SCREEN, 0x80);
            if ((call_flags_a & 0x10) || call_state_m_9431_clear == 1) {
                periph_txq_put_char(0x2d);
                if (!(dial_pack_flags_8a9c & 0x40) || !(call_mode_flags_8985 & 2)) {
                    task_flags_mask_sig_wrap(7);
                    call_state_m_9431_clear = 0;
                    call_release();
                }
            }
            pin_copy_src = pin_buf;
            for (pin_copy_dst = call_card_digits_out; *pin_copy_dst != 0; pin_copy_dst++)
                ;
            for (lb = 0; lb < 4; lb++) {
                *pin_copy_dst = *pin_copy_src & 0xf;
                pin_copy_dst++;
                pin_copy_src++;
            }
            *pin_copy_dst = 0;
            cdr_pin_digits_rec.raw[0] = 0xee;
            cdr_pin_digits_rec.raw[1] = 0xee;
            packed_digits_append_bcd(cdr_pin_digits_rec.raw, pin_buf, 4);
        }
        break;
    default:
        error_report(0x53);
        error_report(0x1c28);
        break;
    }
    call_state_tail_check();
    return 0;
}

void coin_hook_return(void)
{
    if ((call_class_a.type & 0x0f) == 0x0b) {
        call_enter_state_3_or_11();
        return;
    }
    if ((call_flags_a & 8) && call_alloc_wrapper())
        return;

    if (dial_pack_state_8aa1 == 2 && !(dial_pack_flags_8a9c & 8) && call_coin_route_pending != 0) {
        if (!(call_class_rows[coin_class_idx][0x1a] & 1))
            return;
        call_setup_type_cls_resolve();
        return;
    }
    if (!(dial_pack_flags_8a9c & 8) && call_coin_route_pending == 0 &&
        (call_class_a.type & 0x0f) != 8 && dial_class_variant != 2) {
        call_dial_complete_route();
        return;
    }
    if (!(dial_pack_flags_8a9c & 8) && call_coin_route_pending == 0 &&
        ((call_mode_flags_8985 & 2) || dial_class_variant == 2) && (dial_option_flags_df10 & 1)) {
        call_setup_compare(0x20);
        periph_txq_put_char(0x2d);
        if (!(call_mode_flags_8985 & 0x10))
            call_save_dial_buf_by_type(1);
        if (!(dial_pack_flags_8a9c & 0x20))
            call_state_step(2);
        dial_valid_flag_8993 = 1;
        return;
    }
    call_flags_a |= 2;
    if (!(call_flags_a & 8) && dial_class_variant == 0 && (dial_option_flags_df10 & 0x20) &&
        (call_class_a.type & 0x0f) != 7 &&
        (!(dial_pack_flags_8a9c & 0x20) || call_hook_return_flag_86ca != 0)) {
        call_save_dial_buf_by_type(0);
        if (call_cond_line_flg_bit3_set()) call_class_a.type = 0x43;
        else call_class_a.type = 0x53;
    }
    if (!call_cfg_flag_by_coinbox() && !(call_flags_a & 8) && dial_class_variant == 0 &&
        (int16_t)cdr_list_ring.f.stored.u < (int16_t)cdr_list_ring.f.capacity.u) {
        if (!(dial_pack_flags_8a9c & 0x20) || call_hook_return_flag_86ca != 0)
            call_state_step(1);
        return;
    }
    call_setup_compare(0x40);
}
