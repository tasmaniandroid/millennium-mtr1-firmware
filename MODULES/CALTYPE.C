/* CALTYPE.C (MTR1 PBAXS05) -- window 6 5000h-5D73h: call setup type/class resolve, call-type code from the dial
 * class, coin accept, type-code resolve, dial restart, dial driver (busy-flag state machine), dial-finish prepare,
 * dial digit append and the dial-buffer repack.  9 C functions in ROM order.
 *
 * Against 2.11: the class records are 20h bytes (call_class_rows, flags at +1Ah/+1Bh, entry number at +1Fh), the
 * 17-byte dial entries are read in place (no entry_fetch), call_dial_driver has no alternate-digit state (busy
 * states 0-4; 2.11 5 became 4), call_dial_finish and call_enter_state9_set_substate are written inline, and
 * call_enter_state9_prepare has no alternate-digit branch.  call_dial_restart (523Ah) and
 * call_enter_state9_prepare (58ACh) have no veneer slot; both are called only from call_dial_driver.
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CDRRECT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "AUXDEV.H"
#include "CALEVENT.H"
#include "CALREC.H"
#include "CALROUTE.H"
#include "CALRTINI.H"
#include "CALTONE.H"
#include "CALTYPE.H"
#include "DIAALT.H"
#include "DLAHAND.H"
#include "LINCTL.H"
#include "LINFLAGS.H"
#include "DIAPARSE.H"
#include "DIAVALID.H"
#include "DIGPACK.H"
#include "CALEV44.H"
#include <STRING.H>   /* memcpy, memset, strlen: library calls */

/* ---- RAM this module uses that the 2.11 headers do not carry (MTR1 layout) ---- */
extern uint8_t dial_entries[][17];      /* e195  dial-entry records */

/* MTR1 task id (KERNEL.H carries the 2.11 value 26h) */

/* timer word of a class record (+1Ch) */
#define CLS_TICKS(i) (*(uint16_t *)&call_class_rows[i][0x1c])

/* ---- functions this module calls ---- */

extern void call_state_step(uint16_t a);
extern void context_push();
extern void error_report();
extern uint8_t periph_txq_put_char(uint8_t code);
extern uint8_t periph_txq_put_char(uint8_t ch);
extern void sys_event_word_or_hl();
extern void task_clear_flags_alt();
extern void task_set_flags_alt();
extern void task_signal();
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern uint16_t _strlen();

/* ---- functions defined in this module ---- */
void call_setup_type_cls_resolve(void);
void call_type_code_from_class(void);
void coin_accept(uint8_t arg);
void call_type_code_resolve_pub(void);
void call_dial_restart(void);
uint8_t call_dial_driver(uint8_t arg);
void call_enter_state9_prepare(void);
uint8_t call_dial_digit_append(uint16_t flags, uint8_t *s);
void dial_buf_repack_rec_to_work(void);

void call_setup_type_cls_resolve(void)
{
    uint8_t ent;

    ent = call_class_rows[coin_class_idx][0x1f];
    if (call_class_a.status != 1)
        call_type_code_from_class();
    if (call_mode_flags_8985 & 2)
        call_class_a.type = 0x26;
    call_mode_8986 = call_class_a.type;
    if (call_class_rows[coin_class_idx][0x1a] & 1) {
        if ((dial_pack_flags_8a9c & 0x20) && call_hook_return_flag_86ca == 0)
            memcpy(dial_digit_save_buf, dial_digit_buf, 0x34);
        else
            dial_buf_repack_rec_to_work();
    }
    memset(dial_digit_buf, 0, 0x34);
    dial_digit_cursor = dial_digit_buf;
    nibble_unpack(dial_entries[(uint8_t)(ent - 1)] + 4, dial_digit_cursor, 16);
    call_flags_8987 |= 0x40;
    call_setup_compare(0x20);
    periph_txq_put_char(0x2d);
    call_mode_busy_flag = 1;
    call_state_step(0);
    call_state = 7;
}

void call_type_code_from_class(void)
{
    switch (dial_class_variant) {
    case 0:  call_class_a.type = 0x23; break;
    case 1:  call_class_a.type = 0x24; break;
    case 2:  call_class_a.type = 0x25; break;
    default: call_class_a.type = 0x2f; break;
    }
}

void coin_accept(uint8_t arg)
{
    uint8_t ent;
    (void)arg;

    dla_handoff_try_idle_check(1);
    if (dla_handoff_status == 0) {
        call_route_buffers_init();
        if (dial_pack_state_8aa1 == 2 && line_sub == 9) {
            dial_class_variant = 0;
            memcpy(dial_digit_buf, card_digit_field_11, 11);
        } else {
            ent = call_class_rows[call_mode_arg_8951][0x1f];
            dial_digit_cursor = dial_digit_buf;
            nibble_unpack(dial_entries[(uint8_t)(ent - 1)] + 4, dial_digit_cursor, 0x10);
        }
        speech_prompt_reset_wrapper();
        call_class_a.type = 8;
        sys_event_word_or_hl(0x0400);
        context_push(TASK_UI_CALL_SCREEN, 0, 0);
        periph_txq_put_char(0x41);
        if (dial_pack_state_8aa1 == 2 && line_sub == 9)
            dialstr_stack_top_check(0x0040, card_digit_field_11);
        else
            dialstr_stack_top_check(0x0040, dial_digit_buf);
    } else {
        task_set_flags_alt(TASK_CALL_STATE, 4, 100);
    }
}

void call_type_code_resolve_pub(void)
{
    call_dial_rec_flags_build();
    call_record_build();
    if (call_digit_appended_flag == 1) {
        dial_class_variant = 0;
        if (call_mode_9465_select() != 0)
            call_type_code_from_class();
        else
            call_class_a.type = 0x2f;
    } else {
        call_class_a.type = 0x2f;
    }
    if (call_mode_flags_8985 & 2)
        call_class_a.type = 0x26;
    call_mode_8986 = call_class_a.type;
}

void call_dial_restart(void)
{
    p40_set_bit0_clear_bit2();
    line_poll_p41_2c_latch = 0;
    call_dial_restart_flag = 1;
    periph_txq_put_char(0x2b);
    periph_txq_put_char(0x28);
}

uint8_t call_dial_driver(uint8_t arg)
{
    uint8_t aux;
    uint8_t n;

    aux = 0;
    if (call_line_rec_in_use != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 1))
        aux = 1;
    if (call_state == 7 && (call_mode_busy_flag == 0 || call_mode_busy_flag == 1))
        return 0;
    switch (call_mode_busy_flag) {
    case 0:
        return 0;
    case 1:
        task_clear_flags_alt(TASK_CALL_STATE, 2);
        task_clear_flags_alt(TASK_CALL_STATE, 1);
        call_flags_8aa3 &= 0xbf;
        if (ui_dial_flag0_test())
            call_dial_stage_flags &= 0xfb;
        if ((((aux == 0 && call_class_a.status == 1 && (call_class_a.flags & 1) && (dial_entries[dial_entry_sel_idx][0] & 0x80)) ||
              (aux != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 0x80)))) && !(ui_dial_flags & 0x2000)) {
            call_mode_8986 = (call_mode_8986 & 0xf0) | 2;
            if ((dial_pack_state_8aa1 == 2 && call_coin_route_pending != 0 && !(call_class_rows[coin_class_idx][0x1a] & 1)) ||
                (aux == 0 && !(dial_entries[dial_entry_sel_idx][0] & 4)) ||
                (aux != 0 && !(line_records.rows[ui_call_screen_tab_index][0] & 0x20))) {
                call_dial_restart();
                if (call_coin_route_pending != 0 && !(call_class_rows[coin_class_idx][0x1a] & 1)) {
                    task_set_flags_alt(TASK_CALL_STATE, 2, call_task9_default_timeout);
                    call_mode_busy_flag = 3;
                } else {
                    task_set_flags_alt(TASK_CALL_STATE, 1, CLS_TICKS(call_mode_arg_8951));
                    call_mode_busy_flag = 2;
                }
                break;
            } else {
                task_set_flags_alt(TASK_CALL_STATE, 3, 0x0e);
                call_mode_busy_flag = 4;
                call_state = 9;
                break;
            }
        } else {
            call_dial_restart();
            if (call_class_rows[call_mode_arg_8951][0x1b] & 0x40) {
                task_set_flags_alt(TASK_CALL_STATE, 2, CLS_TICKS(call_mode_arg_8951));
                call_mode_busy_flag = 3;
            } else {
                task_set_flags_alt(TASK_CALL_STATE, 1, CLS_TICKS(call_mode_arg_8951));
                call_mode_busy_flag = 2;
            }
            break;
        }
    case 2:
        if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 1)) {
            task_clear_flags_alt(TASK_CALL_STATE, 1);
            call_dial_restart_flag = 0;
            p40_clear_bit0_clear_bit2();
            if ((((aux == 0 && call_class_a.status == 1 && (call_class_a.flags & 1) && (dial_entries[dial_entry_sel_idx][0] & 0x80)) ||
                  (aux != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 0x80)))) && !(ui_dial_flags & 0x2000)) {
                task_set_flags_alt(TASK_CALL_STATE, 3, 0x0e);
                periph_txq_put_char(0x2e);
                call_mode_busy_flag = 4;
                call_state = 9;
                break;
            }
            aux_dev_num_append_dial_rec();
            if (call_mode_flags_8985 & 2) {
                n = (uint8_t)_strlen(dial_digit_save_buf);
                dial_digit_save_buf[n] = 0x0c;
                dial_digit_save_buf[(uint8_t)(n + 1)] = 0;
                call_mode_flags_8985 |= 1;
            }
            if (ui_dial_flag0_test())
                call_dial_stage_flags |= 4;
            call_digits_display_loop(dial_digit_save_buf);
            call_flags_8aa3 |= 0x40;
            if (ui_dial_flag0_test() && dial_pack_state_8aa1 == 0 && _strlen(aux_dev_dtmf_buf_b) == 0 && (ui_dial_flags & 0x2000)) {
                call_mode_busy_flag = 4;
                call_state = 9;
                break;
            }
            if (call_class_rows[call_mode_arg_8951][0x1b] & 0x40) {
                call_mode_busy_flag = 4;
                call_state = 9;
                break;
            } else {
                call_mode_busy_flag = 3;
                call_state = 9;
                break;
            }
        } else {
            if (!(event_grp0.b.ctl_events & 4)) break;
            if (!(call_flags_8aa3 & 0x40)) break;
            if (ui_dial_flag0_test())
                call_dial_stage_flags &= 0xfb;
            call_flags_8aa3 &= 0xbf;
            task_set_flags_alt(TASK_CALL_STATE, 1, call_task9_default_timeout);
            call_dial_restart();
            break;
        }
    case 3:
        if ((event_grp23.w & 0x80) || (event_grp0.b.ctl_events & 2)) {
            if ((event_grp23.w & 0x80) && ui_dial_flag0_test() && dial_pack_state_8aa1 == 0 && _strlen(aux_dev_dtmf_buf_b) &&
                (ui_dial_flags & 0x2000)) {
                if ((call_mode_flags_8985 & 1) && (call_mode_flags_8985 & 2)) {
                    call_dial_restart_flag = 1;
                    call_mode_flags_8985 &= 0xfe;
                } else {
                    call_enter_state9_prepare();
                    break;
                }
            } else if ((event_grp23.w & 0x80) && (call_class_rows[coin_class_idx][0x1a] & 1)) {
                if ((call_mode_flags_8985 & 1) && (call_mode_flags_8985 & 2)) {
                    call_dial_restart_flag = 1;
                    call_mode_flags_8985 &= 0xfe;
                } else {
                    call_enter_state9_prepare();
                    break;
                }
            } else {
                call_enter_state9_prepare();
                break;
            }
        }
        if ((event_grp0.b.ctl_events & 4) && (call_flags_8aa3 & 0x40)) {
            if (ui_dial_flag0_test())
                call_dial_stage_flags &= 0xfb;
            call_flags_8aa3 &= 0xbf;
            task_set_flags_alt(TASK_CALL_STATE, 2, call_task9_default_timeout);
            call_dial_restart();
        }
        break;
    case 4:
        if (!(event_grp0.b.ctl_events & 4))
            break;
        periph_txq_put_char(0x2b);
        periph_txq_put_char(0x26);
        periph_txq_put_char(0x2e);
        task_signal(TASK_UI_CALL_SCREEN, 0x400);
        periph_txq_put_char(0x44);
        call_mode_busy_flag = 0;
        if ((((aux == 0 && call_class_a.status == 1 && (call_class_a.flags & 1) && (dial_entries[dial_entry_sel_idx][0] & 0x80)) ||
              (aux != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 0x80))))) {
            if ((call_flags_8987 & 0x10) || (aux == 0 && dial_entries[dial_entry_sel_idx][1] != 0x0f) ||
                (aux != 0 && (line_records.rows[ui_call_screen_tab_index][0] & 0x80) && line_records.rows[ui_call_screen_tab_index][1] != 0x0f)) {
                task_set_flags_alt(TASK_CALL_STATE_EVENT, 3, 0x1e);
                call_dial_rec_pre_byte = 0;
                call_route_buffers_init();
                call_state = 10;
            } else {
                task_clear_flags_alt(TASK_CALL_STATE, 1);
                call_class_a.type = 0x2f;
                call_mode_8986 = call_class_a.type;
                task_set_flags_alt(TASK_CALL_STATE, 3, 500);
                call_state = 0x0d;
            }
        } else {
            task_set_flags_alt(TASK_CALL_STATE, 3, 500);
            call_state = 0x0d;
        }
        break;
    default:
        error_report(0x853);
        task_signal(TASK_CALL_STATE, 0x800);
        break;
    }
    return 1;
}

void call_enter_state9_prepare(void)
{
    task_clear_flags(TASK_CALL_STATE, 2);
    task_clear_flags(TASK_CALL_STATE, 3);
    call_dial_restart_flag = 0;
    p40_clear_bit0_clear_bit2();
    call_digits_display_loop(call_card_digits_out);
    call_flags_8aa3 |= 0x40;
    call_flags_8987 |= 0x10;
    if (ui_dial_flag0_test() && dial_pack_state_8aa1 == 0 && _strlen(aux_dev_dtmf_buf_b) && (ui_dial_flags & 0x2000)
        && (call_class_rows[call_mode_arg_8951][0x1b] & 0x40)) {
        call_mode_busy_flag = 2;
        call_state = 9;
    } else if (call_coin_route_pending && (call_class_rows[call_mode_arg_8951][0x1b] & 0x40) && (call_class_rows[call_mode_arg_8951][0x1a] & 1)) {
        call_mode_busy_flag = 2;
        call_state = 9;
    } else {
        call_mode_busy_flag = 4;
        call_state = 9;
    }
}

uint8_t call_dial_digit_append(uint16_t flags, uint8_t *s)
{
    uint8_t i;
    uint8_t lim = 0x14;
    uint8_t r = 0;

    call_dial_digit_flag = 0;
    if ((flags & 0x0100) || (flags & 0x10)) {
        task_clear_flags(TASK_CALL_STATE, 1);
        flags &= 0xfffe;
        call_digit_appended_flag = 0;
        if ((((dial_match_flags & 2) && (call_dial_match_flags & 1)) || ((dial_match_flags & 4) && (call_dial_match_flags & 2))) && *s == 0x0c) {
            call_mode_flags_8985 |= 1;
            r = 1;
        } else if (*s == 0x0c) {
            call_mode_flags_8985 |= 1;
            r = 1;
        } else {
            if (flags & 0x50) {
                i = 0;
                while (*s) {
                    *dial_digit_cursor++ = *s++;
                    i++;
                }
                dial_digit_cursor -= i;
                call_digits_fed_count += i;
            } else {
                *dial_digit_cursor = *s;
                call_digits_fed_count++;
            }
            if ((dial_match_flags & 4) && (flags & 0x0100)) {
                call_class_a.status = 0;
                call_class_a.flags = 0;
                call_class_a.type = 0x2f;
                call_class_a.b3 = 0;
            }
            dial_match_flags &= 0xfb;
            switch (dialstr_parse_prefix(dial_digit_cursor)) {
            case 1:
                if (call_class_a.status == 0)
                    r = 1;
                else if (call_class_a.status == 1)
                    r = 1;
                break;
            case 2:
                for (i = 0; *dial_digit_cursor; i++) {
                    (void)dial_digit_cursor++;
                    if (i == lim)
                        r = 1;
                }
                break;
            case 3:
                r = 1;
                call_digit_appended_flag = 1;
                break;
            case 4:
                task_set_flags(TASK_CALL_STATE, 1, dial_length_limit_c4ed);
                call_dial_digit_flag = 1;
                call_digit_appended_flag = 1;
                dial_match_flags |= 4;
                break;
            default:
                r = 1;
                break;
            }
            dial_digit_cursor = dial_digit_buf + call_digits_fed_count;
        }
    }
    if (flags & 1)
        r = 1;
    return r;
}

void dial_buf_repack_rec_to_work(void)
{
    uint8_t *w;
    uint8_t buf[0x34];

    memset(buf, 0, 0x34);
    if (call_flags_a & 8)
        call_route_rebuild_string(call_mode_sel_code);
    dial_digit_cursor = dial_digit_buf;
    w = buf;
    if (!(call_mode_flags_8985 & 2)) {
        if (*dial_digit_cursor != 1 && *dial_digit_cursor != 0x0a)
            *w++ = 0x0a;
        if (*dial_digit_cursor == 0x0a)
            *w++ = *dial_digit_cursor++;
        if (*dial_digit_cursor == 1) {
            (void)dial_digit_cursor++;
            *w++ = 0x0a;
        }
        if (call_dial_buf_saved_flag && !(dial_pack_flags_df0f & 8)) {
            call_dial_buf_saved_flag = 0;
            *w++ = (dial_digits.raw[0] & 0xf0) >> 4;
            if ((dial_digits.raw[0] & 0x0f) == 0)
                *w++ = 0x0a;
            else
                *w++ = dial_digits.raw[0] & 0x0f;
            if (((dial_digits.f.dial_buf_digit_nibbles & 0xf0) >> 4) == 0)
                *w++ = 0x0a;
            else
                *w++ = (dial_digits.f.dial_buf_digit_nibbles & 0xf0) >> 4;
        }
    } else {
        if (*dial_digit_cursor == 0x0a)
            *w++ = *dial_digit_cursor++;
        if (*dial_digit_cursor == 1) {
            *w++ = *dial_digit_cursor++;
            if (*dial_digit_cursor == 1)
                (void)dial_digit_cursor++;
        }
    }
    while (*dial_digit_cursor)
        *w++ = *dial_digit_cursor++;
    *w++ = 0;
    memcpy(dial_digit_save_buf, buf, 0x34);
}
