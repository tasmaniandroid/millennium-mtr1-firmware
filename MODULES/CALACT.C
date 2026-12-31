/* CALACT.C (MTR1 PBAXS05) -- window 5 5F7Ch-6E38h, 22 C functions in ROM order: call release (carrier-code
 * resolve, enter-active, state 3/11 entry, route select / dispatch / rate-mode routing, setup-commit-and-route),
 * dial start dispatch, dialled-number setup and commit, dial-buffer save, dial complete route, the small route /
 * config gates, the alloc wrapper and the class-prefix redecode.
 *
 * Grouped as one object (the 2.11 CALACT, CALDIAL and CALALLOC).  Four routines have no veneer slot:
 * call_setup_commit_and_route (64A3h), call_dial_start_dispatch (6521h), call_dial_compare_step2 (66F4h) and
 * call_class_prefix_redecode (6D25h).  The code before 64A3h calls the first three (6414h, 641Eh, 646Bh, 649Fh) and
 * call_release calls the last (606Eh); call_dial_complete_route (69C2h) calls 64A3h and 66F4h as well.  A slotless
 * routine can only be referenced from its own module, so 5F7Ch-6E38h is one module.
 *
 * Against 2.11: call_release has no hold-pending / pin-digit head and no cdr_rec_valid tail (it starts with a test of
 * dial_pack_flags_9586 bit6 and call_hook_return_flag_86ca), the enter-active choice is the helper at 60D2h, enter-active
 * reads dial_entries in place (no entry_fetch), call_route_dispatch tests rate_type_is_0d and loads tariff mode 4,
 * call_setup_commit_and_route is the short form (no phase update, no CDR-list signal tail), class records are 20h
 * bytes (call_class_rows, flag at +1Ah), match records are 6 bytes, call_dial_start_dispatch has no ui_state_set
 * branch, call_commit_dialed_number sets type 63h in phase 10h, call_dial_complete_route starts with a held-call
 * block, and the alloc gate / wrapper have no mode-bit1 gate (call_gate_by_cls_rate_mode is absent).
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
#include "CARD.H"
#include "GLOBALS.H"
#include "AUXDEV.H"
#include "CALEVENT.H"
#include "CALGATE.H"
#include "CALCLTBL.H"
#include "DLAHAND.H"
#include "LINEND.H"
#include "KSCHED.H"
#include "CALREC.H"
#include "CALTYPE.H"
#include "LRCSTATE.H"
#include "CARDSESS.H"
#include "UIMODE.H"
#include "CALMODCH.H"
#include "CALTONE.H"
#include "DIGPACK.H"
#include "LINFLAGS.H"
#include "CALROUTE.H"
#include "CALDIGCP.H"
#include "RATSTART.H"
#include "CALDMA0.H"
#include "DIAVALID.H"
#include "PERTXQ.H"

#include <STRING.H>   /* memcpy, memset: library calls */

/* ---- RAM this module uses that the 2.11 headers do not carry (MTR1 layout) ---- */
extern uint8_t dial_entries[][17];      /* e195  dial-entry records */

/* ---- functions this module calls ---- */

extern void call_state_step(uint8_t mode);
extern uint8_t tariff_load_by_mode();      /* K&R: this module passes (mode, 0) */
extern void call_phase_update_by_event(uint8_t *p, uint8_t fl);   /* MTR1 two-argument shape */
extern void task_signal_alt(uint16_t a, uint16_t b);
extern void task_signal_grp(uint16_t a, uint16_t b);
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions defined in this module ---- */
void call_release(void);
uint8_t call_release_enter_active_test(void);
void call_carrier_code_resolve(void);
void call_enter_active(void);
void call_27_release_route_select(void);
void call_27_release_pre_route(void);
void call_enter_state_3_or_11(void);
void call_route_dispatch(void);
void call_27_route_by_rate_mode(void);
void call_setup_commit_and_route(void);
void call_dial_start_dispatch(void);
uint8_t call_setup_dialed_number(void);
void call_commit_dialed_number(void);
void call_dial_sel_rate_mode_start(void);
void call_dial_compare_step2(void);
void call_dial_set_nibble8_step0(void);
void call_save_dial_buf_by_type(uint8_t kind);
void call_dial_complete_route(void);
uint8_t call_cond_line_flg_bit3_set(void);
uint8_t call_cond_line_flg_bit3_clr(void);
uint8_t call_rate_not2_or_flag_chk(void);
uint8_t call_cfg_flag_by_coinbox(void);
uint8_t call_alloc_route_code_gate(void);
uint8_t call_alloc_wrapper(void);
void call_class_prefix_redecode(void);

void call_release(void)
{
    if ((dial_pack_flags_8a9c & 0x40) && (call_mode_flags_8985 & 2) && call_hook_return_flag_86ca == 0)
        return;
    periph_txq_put_char(0x2d);
    call_dial_rec_flags_build();

    if (ui_dial_flag0_test() && !(ui_dial_flags & 0x0400)) {
        if (((call_class_a.type & 0x0f) == 9 || (call_class_a.type & 0x0f) == 8 ||
             (call_class_a.flags & 0x80)) && aux_dev_capture_threshold_a != 0) {
            ui_dial_flags |= 0x0200;
            if ((call_class_a.type & 0x0f) == 8)
                ui_dial_flags |= 0x0010;
            ui_dial_flags &= (uint16_t)~0x1000;
            call_aux_stage = 3;
            return;
        }
        ui_dial_flags |= 0x0400;
        ui_dial_flags &= (uint16_t)~0x1000;
    }

    if (ui_dial_flag0_test() && !call_enter_state3_943f_bit1())
        return;
    call_record_build();
    line_event_notify(1);

    if (call_flags_a & 8) {
        if (call_mode_sel_code == 0xff ||
            (call_mode_sel_code != 0xff && call_coin_route_pending == 0 && dial_class_enable_flag == 0 &&
             !(dial_pack_flags_8a9c & 8)))
            call_carrier_code_resolve();
    }

    if ((call_flags_a & 8) && call_class_a.status != 1 && !(call_flags_8987 & 4) &&
        call_line_rec_in_use == 0)
        call_class_prefix_redecode();

    if (call_class_a.status == 1 && (call_class_a.flags & 1))
        call_mode_flags_8985 &= 0xef;
    dial_valid_flag_8993 = 0;
    call_mode_busy_flag = 0;

    if (dial_pack_state_8aa1 == 2 && !(dial_pack_flags_8a9c & 8) &&
        !(call_class_rows[coin_class_idx][0x1a] & 1) && call_coin_route_pending != 0) {
        call_dial_set_nibble8_step0();
    } else {
        if (call_release_enter_active_test())
            call_enter_active();
        else
            call_27_release_route_select();
    }
}

uint8_t call_release_enter_active_test(void)
{
    uint8_t r = 0;
    if (call_class_a.status == 1 && (call_class_a.type & 0x0f) != 0x0b && (call_class_a.flags & 1) &&
        call_class_a.b3 == 0xff)
        r = 1;
    if ((call_flags_8987 & 4) && (line_records.rows[ui_call_screen_tab_index][0] & 1))
        r = 1;
    return r;
}

void call_carrier_code_resolve(void)
{
    memset(&carrier_code_nibbles, 0xee, 2);
    if (call_dial_record_type_flag == 1)
        packed_digits_append_bcd((uint8_t *)&carrier_code_nibbles, dial_digit_buf + 3, 4);
    else
        packed_digits_append_bcd((uint8_t *)&carrier_code_nibbles, dial_digit_buf + 1, 4);
    call_mode_sel_code = call_class_table_scan(carrier_code_nibbles.w);
    call_route_index_sel = call_mode_sel_code;
    if ((call_class_a.type & 0x0f) != 8 && (call_class_a.type & 0x0f) != 7) {
        if (call_mode_sel_code == 0xff) {
            call_class_a.type = (call_class_a.type & 0xf0) | 0x0b;
        } else {
            call_mode_sel_code = 0xff;
            dial_class_flags_8952 = 0;
        }
    } else {
        if ((dial_pack_flags_8a9c & 8) || ui_mode_phase_request == 3) {
            if ((call_class_a.type & 0x0f) == 8) {
                if (call_mode_sel_code == 0xff) {
                    call_class_a.type = (call_class_a.type & 0xf0) | 0x0b;
                    call_class_a.flags = 0;
                    call_class_a.status = 0;
                } else {
                    call_mode_sel_code = 0xff;
                    dial_class_flags_8952 = 0;
                }
            }
        }
    }
    if (dial_pack_state_8aa1 == 2)
        call_record_setup();
}

void call_enter_active(void)
{
    if (call_class_a.status == 1 && (dial_entries[dial_entry_sel_idx][0] & 0x80))
        call_flags_8987 |= 0x40;
    call_flags_a |= 0x11;
    call_mode_flags_8985 &= 0xef;
    call_setup_compare(0x20);
    if (dial_pack_state_8aa1 == 2 && line_sub == 9) {
        dial_valid_flag_8993 = 1;
        call_class_a.type = (call_class_a.type & 0xf0) | 8;
    }
    if (call_hold_pending_flag)
        call_state = 0x13;
    else
        call_state_step(0);
}

void call_27_release_route_select(void)
{
    if (!((call_class_a.type & 0x0f) == 0x0b || (dial_pack_state_8aa1 == 2 && line_sub == 9 && (call_flags_8aa3 & 4))) ||
        ((call_class_a.flags & 0x40) != 0 && (dial_pack_state_8aa1 != 2 || call_phase == 3)))
        call_27_release_pre_route();
    else
        call_enter_state_3_or_11();
}

void call_27_release_pre_route(void)
{
    call_dial_buffer_assemble();
    if (call_mode_flags_8985 & 0x10) {
        dial_class_match_route(dial_class_entry_buf, (uint8_t *)&call_route_hdr);
        if (((uint8_t *)&call_route_hdr)[0] == 1 && (call_route_hdr.call_state_9445 & 0x0f) == 0x0b)
            call_mode_flags_8985 &= 0xef;
    }
    call_flags_a |= 0x10;
    if (!(call_mode_flags_8985 & 0x10) && (call_mode_flags_8985 & 0x20)) {
        if ((call_class_a.type & 0x0f) == 8)
            dial_valid_flag_8993 = 1;
        call_setup_compare(0x20);
        call_state_step(0);
    } else {
        call_route_dispatch();
    }
}

void call_enter_state_3_or_11(void)
{
    call_mode_8986 = (call_mode_8986 & 0xf0) | 0x0b;
    if (call_class_a.flags & 0x40) {
        ui_post_result_to_task10(0);
        dla_handoff_try_idle_check(1);
        call_state = 0x11;
    } else {
        task_signal_alt(TASK_UI_CALL_SCREEN, 0x10);
        call_state = 3;
    }
}

void call_route_dispatch(void)
{
    if ((call_mode_flags_8985 & 0x10) && ((uint8_t *)&call_route_hdr)[0] == 1) {
        if (((ui_prompt_mode_flags & 1) || card_sess_flag1_test()) && !(call_route_hdr.dial_byte_9444 & 1) && call_commit_flag)
            memcpy((uint8_t *)&call_class_a, (uint8_t *)&call_route_hdr, 6);
        if (call_route_hdr.dial_byte_9444 & 1) {
            memcpy((uint8_t *)&call_class_a, (uint8_t *)&call_route_hdr, 6);
            call_flags_a |= 1;
            call_setup_compare(0x20);
            call_state_step(3);
            return;
        }
    }
    if (call_mode_9465_select() == 0) {
        task_signal(TASK_UI_CALL_SCREEN, 0x18);
        call_state = 3;
    } else if (call_phase == 1 && dial_pack_state_8aa1 == 2) {
        if ((call_flags_a & 8) && call_alloc_wrapper())
            return;
        if (rate_type_is_0d()) {
            tariff_load_by_mode(4, 0);
            call_kind = 1;
        }
        if (dial_pack_flags_8a9c & 8)
            call_setup_commit_and_route();
        else
            call_27_route_by_rate_mode();
    } else {
        call_dial_start_dispatch();
    }
}

void call_27_route_by_rate_mode(void)
{
    call_record_setup();
    if (call_coin_route_pending) {
        if (call_class_rows[coin_class_idx][0x1a] & 1)
            call_setup_type_cls_resolve();
    } else if ((dial_option_flags_df10 & 1) && (call_class_a.type & 0x0f) == 8 && dial_class_variant == 2) {
        call_class_a.type = (call_class_a.type & 0xf0) | 8;
        call_dial_compare_step2();
    } else if (call_rate_not2_or_flag_chk()) {
        call_dial_complete_route();
    } else if ((dial_option_flags_df10 & 1) && dial_class_variant == 2) {
        if (!(call_mode_flags_8985 & 2))
            call_save_dial_buf_by_type(1);
        call_dial_compare_step2();
    } else {
        call_setup_commit_and_route();
    }
}

void call_setup_commit_and_route(void)
{
    if (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s) {
        task_signal_grp(TASK_UI_CALL_SCREEN, 0x8000);
        call_state = 0x11;
        return;
    }
    if (call_no_tariff_zero_rate_end() == 0)
        call_flags_a |= 2;
    call_commit_dialed_number();
    if ((ui_cardslot_flags.b.lo & 1) && dial_class_variant == 0
        && call_cfg_flag_by_coinbox() == 0 && !(call_flags_a & 8) && call_setup_compare(0x10) != 0) {
        if ((call_class_a.type & 0x0f) == 8)
            call_state_step(3);
        else
            call_state_step(0);
    } else {
        call_setup_compare(0x40);
    }
}

void call_dial_start_dispatch(void)
{
    if ((call_phase == 2 || call_phase == 1) && (dial_option_flags_df10 & 1)
        && (call_class_a.type & 0x0f) == 8) {
        call_dial_sel_rate_mode_start();
        return;
    }
    if ((ui_prompt_mode_flags & 1) && ((call_class_a.type & 0x0f) != 8 || call_commit_flag)) {
        if (call_setup_dialed_number() == 0)
            return;
        context_push(TASK_UI_CALL_SCREEN, 0x80, 0);
        call_state = 4;
        call_mode_set_bit2_dispatch();
        return;
    }
    if (card_sess_flag1_test()) {
        if (call_setup_dialed_number() == 0)
            return;
        context_push(TASK_UI_CALL_SCREEN, 0x80, 0);
        if (call_event_flag_gate() && coin_vend_threshold_check())
            return;
        call_state = 4;
        return;
    }
    if ((call_class_a.type & 0x0f) == 8) {
        if (call_mode_flags_8985 & 2) {
            if (call_mode_flag_c4f7)
                dial_class_variant = 2;
            else
                dial_class_variant = 1;
        }
        call_state_step(0);
        dial_valid_flag_8993 = 1;
        return;
    }
    context_push(TASK_UI_CALL_SCREEN, 0x80, 0);
    call_mode_set_bit2_dispatch();
    call_state = 4;
}

uint8_t call_setup_dialed_number(void)
{
    uint8_t ok = 0;
    if (call_alloc_wrapper() == 0) {
        call_commit_dialed_number();
        call_phase_update_by_event(&call_class_a.type, 3);
        if (card_sess_flag1_test()) {
            call_flags_a |= 2;
            call_mode_set_bit2_dispatch();
            call_gate_dispatch_check(1);
        }
        ok = 1;
    }
    return ok;
}

void call_commit_dialed_number(void)
{
    if (!(call_flags_a & 8) && dial_class_variant == 0 && (dial_option_flags_df10 & 0x20) && (call_class_a.type & 0x0f) != 7) {
        call_save_dial_buf_by_type(0);
        switch (call_phase) {
        case 3:
            if (call_commit_flag)
                memcpy(dial_class_entry_buf, dial_digit_buf, 0x34);
            call_class_a.type = 0x33;
            break;
        case 0x10:
            call_class_a.type = 0x63;
            break;
        case 1:
            if ((call_class_a.type & 0x0f) == 8)
                memcpy(dial_class_entry_buf, dial_digit_buf, 0x34);
            call_class_a.type = 0x43;
            break;
        }
    }
}

void call_dial_sel_rate_mode_start(void)
{
    if (call_mode_flags_8985 & 2) {
        if (call_mode_flag_c4f7 != 0)
            dial_class_variant = 2;
        else
            dial_class_variant = 1;
    }
    call_state_step(0);
    dial_valid_flag_8993 = 1;
}

void call_dial_compare_step2(void)
{
    call_setup_compare(0x20);
    call_state_step(2);
    dial_valid_flag_8993 = 1;
}

void call_dial_set_nibble8_step0(void)
{
    call_mode_8986 = (call_mode_8986 & 0xf0) | 2;
    call_flags_8987 |= 0x40;
    call_setup_compare(0x20);
    call_class_a.type = (call_class_a.type & 0x0f) | 8;
    call_mode_busy_flag = 1;
    call_state_step(0);
}

void call_save_dial_buf_by_type(uint8_t kind)
{
    uint8_t *w;
    uint8_t buf[52];
    uint8_t i;
    uint8_t n;
    memset(buf, 0, 0x34);
    dial_digit_cursor = dial_digit_buf;
    w = buf;
    if (call_flags_a & 8) {
        if (call_dial_record_type_flag == 1) n = 7; else n = 5;
        for (i = 0; i < n; i++)
            *w++ = *dial_digit_cursor++;
    }
    switch (kind) {
    case 0:
        if (call_class_a.status == 1 || (call_class_a.type & 0x0f) == 0x0b)
            break;
        if (*dial_digit_cursor == 1 || *dial_digit_cursor == 0x0a)
            *dial_digit_cursor++;
        if (call_dial_buf_saved_flag == 0 && (dial_option_flags_df10 & 0x80)) {
            for (i = 0; i < 3; i++)
                *dial_digit_cursor++;
        }
        while (*dial_digit_cursor)
            *w++ = *dial_digit_cursor++;
        *w++ = 0;
        memcpy(dial_digit_buf, buf, 0x34);
        break;
    case 1:
        if (*dial_digit_cursor != 1 && *dial_digit_cursor != 0x0a)
            *w++ = 0x0a;
        if (*dial_digit_cursor == 0x0a)
            *w++ = *dial_digit_cursor++;
        if (*dial_digit_cursor == 1) {
            *dial_digit_cursor++;
            *w++ = 0x0a;
        }
        if (call_dial_buf_saved_flag != 0 && !(dial_pack_flags_df0f & 8)) {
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
        while (*dial_digit_cursor)
            *w++ = *dial_digit_cursor++;
        *w++ = 0;
        memcpy(dial_digit_buf, buf, 0x34);
        memcpy(dial_class_entry_buf, dial_digit_buf, 0x34);
        call_class_a.type = (call_class_a.type & 0xf0) | 8;
        break;
    }
}

void call_dial_complete_route(void)
{
    if ((dial_pack_flags_8a9c & 0x20) && call_hook_return_flag_86ca == 0) {
        if (ui_prompt_mode_flags & 4)
            return;
        if (call_state == 5)
            return;
        if ((cfg_cdr_full_no_error & 2) || call_hold_pending_flag)
            call_state = 0x13;
        return;
    }
    if ((call_flags_a & 8) && dial_class_enable_flag == 0) {
        if (dial_option_flags_df10 & 1) {
            if (!(call_mode_flags_8985 & 2))
                call_save_dial_buf_by_type(1);
            call_dial_compare_step2();
        } else {
            call_setup_commit_and_route();
        }
        return;
    }
    if (dial_class_enable_flag != 0) {
        call_class_table_lookup(call_mode_sel_code);
        if (dial_class_flags_8952 & 0x20) {
            if (call_flags_a & 8)
                call_route_rebuild_string(call_mode_sel_code);
            call_mode_sel_code = 0xff;
            if ((dial_option_flags_df10 & 1)
                && ((dial_pack_flags_8a9c & 0x80) || (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s))) {
                if (!(call_mode_flags_8985 & 2))
                    call_save_dial_buf_by_type(1);
                call_dial_compare_step2();
            } else {
                call_setup_commit_and_route();
            }
        } else {
            if (!(dial_class_flags_8952 & 0x20) && (dial_option_flags_df10 & 1)) {
                if (!(call_mode_flags_8985 & 2))
                    call_save_dial_buf_by_type(1);
                call_dial_compare_step2();
            } else {
                call_setup_commit_and_route();
            }
        }
    } else {
        call_mode_sel_code = 0xff;
        if ((dial_option_flags_df10 & 1)
            && ((dial_pack_flags_8a9c & 0x80) || (cdr_list_ring.f.stored.s >= cdr_list_ring.f.capacity.s))) {
            if (!(call_mode_flags_8985 & 2))
                call_save_dial_buf_by_type(1);
            call_dial_compare_step2();
        } else {
            call_setup_commit_and_route();
        }
    }
}

uint8_t call_cond_line_flg_bit3_set(void)
{
    uint8_t r = 0;
    if (call_phase == 1 && dial_pack_state_8aa1 == 2 && (dial_pack_flags_8a9c & 8) && card_sess_flag1_test() == 0)
        r = 1;
    return r;
}

uint8_t call_cond_line_flg_bit3_clr(void)
{
    uint8_t r = 0;
    if (call_phase == 1 && dial_pack_state_8aa1 == 2 && !(dial_pack_flags_8a9c & 8) && card_sess_flag1_test() == 0)
        r = 1;
    return r;
}

uint8_t call_rate_not2_or_flag_chk(void)
{
    uint8_t r = 0;
    if (dial_class_variant != 2 || ((call_mode_flags_8985 & 2) && call_mode_flag_c4f7 == 0))
        r = 1;
    return r;
}

uint8_t call_cfg_flag_by_coinbox(void)
{
    uint8_t r = 0;
    uint8_t f = dial_pack_flags_df0f;
    if (call_flags_8aa3 & 2) {
        if (f & 4)
            r = 1;
    } else if (f & 1)
        r = 1;
    return r;
}

uint8_t call_alloc_route_code_gate(void)
{
    uint8_t r = 1;
    if ((call_flags_a & 8) && dial_class_enable_flag == 0)
        call_mode_sel_code = call_route_copy_digits();
    if (call_mode_sel_code != 0xff) {
        if (dial_pack_state_8aa1 == 2 && card_sess_flag1_test() == 0) {
            if (!(call_flags_8aa3 & 2) && call_flag_bit_test() == 0)
                r = 0;
        } else {
            if ((ui_prompt_mode_flags & 1) || (event_grp0.b.line_call_status_flags & 0x20) || call_phase == 2 || call_phase == 0x10 ||
                card_sess_flag1_test()) {
                if (!(dial_class_flags_8952 & 4))
                    r = 0;
            }
        }
    }
    return r;
}

uint8_t call_alloc_wrapper(void)
{
    uint8_t r = 0;
    if (call_alloc_route_code_gate() == 0) {
        if (dial_pack_state_8aa1 == 2 && card_sess_flag1_test() == 0) {
            if (!(call_flags_8aa3 & 2)) {
                if (call_cond_line_flg_bit3_set() && !(call_alloc_suppress_flags & 2))
                    r = 1;
                else if (call_cond_line_flg_bit3_clr() && !(call_alloc_suppress_flags & 8))
                    r = 1;
            }
        } else {
            if (!(call_alloc_suppress_flags & 1) && ((ui_prompt_mode_flags & 1) || (event_grp0.b.line_call_status_flags & 0x20)))
                r = 1;
            else if (card_sess_flag1_test() && !(call_alloc_suppress_flags & 4))
                r = 1;
        }
        if (r) {
            dla_handoff_try_idle_check(1);
            call_mode_8986 = (call_mode_8986 & 0xf0) | 0x0b;
            if (dial_pack_state_8aa1 == 2)
                ui_post_result_to_task10(0);
            else
                ui_post_result_to_task10(1);
            call_state = 0x11;
        } else if (call_rate_not2_or_flag_chk()) {
            call_route_rebuild_string(call_route_index_sel);
        }
    }
    return r;
}

void call_class_prefix_redecode(void)
{
    uint8_t B[6];
    uint8_t *q;
    uint8_t v;
    uint8_t A[0x34];
    uint8_t saved;

    call_route_copy_digits();
    if ((call_class_rows[call_mode_arg_8951][0x1a] & 2) || (call_class_rows[call_mode_arg_8951][0x1a] & 4)) {
        memset(A, 0, 0x34);
        memset(B, 0, 6);
        if (call_dial_record_type_flag == 1)
            v = 7;
        else
            v = 5;
        q = A;
        dial_digit_cursor = dial_digit_buf + v;
        saved = call_digits_fed_count;
        call_digits_fed_count = 0;
        while (*dial_digit_cursor != 0) {
            *q++ = *dial_digit_cursor++;
            call_digits_fed_count++;
        }
        dial_class_match_route(A, B);
        if (B[0] == 1) {
            memcpy(&call_class_a.status, B, 6);
            memcpy(dial_digit_buf, A, 0x34);
            call_flags_a &= 0xf7;
            call_route_index_sel = 0xff;
        } else
            call_digits_fed_count = saved;
    }
}
