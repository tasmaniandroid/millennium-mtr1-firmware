/* CALPHVAL.C (MTR1 PBAXS05) -- window 1 60C3h-6EC1h, 6 C functions in ROM order:
 * call phase set from slot, call phase validate + per-class index-image counters, call class index,
 * call state post dispatch, call charge commit sequence, call phase epilogue.
 *
 * Grouped as one object (a proposal: same-bank calls between modules link as direct calls, so the bytes do not
 * fix the boundaries inside this range).  In 2.11 these six live in CALPHVAL, CALCLIDX, CALPOST, CALEVDSP and
 * CALCDRPF. The module does not include GLOBALS.H: several MTR1 cells have other widths
 * than their 2.11 namesakes (16-bit credit, 16-bit rate amount), so it declares the RAM it uses itself (MTR1
 * addresses in the comments, names as the other MTR1 modules book them).
 */
#include "TYPES.H"
#include "KERNEL.H"
#include "KUTIL.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "KTIME.H"
#include "PERTXQ.H"
#include "AUXDEV.H"
#include "DTMSESS.H"
#include "SIOCSIO.H"
#include "CALREC.H"
#include "CDRREC.H"
#include "DIALTYPE.H"
#include "RAMBLKS.H"
#include "RAMVIEWS.H"
#include "CALLBUFS.H"

#include "CALPHVAL.H"
#include "CALCLIDX.H"
#include "CALPOST.H"
#include "CALEVDSP.H"
#include "CALCDRPF.H"
#include "RAMTYPES.H"
#include "GLOBALS.H"
#include "CARDSESS.H"
#include "CRDBCD.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
union index_image_hdr_u_v { uint16_t w; uint8_t *p; };
#define index_image_hdr (*(union index_image_hdr_u_v *)&index_image_hdr)   /* index_image_hdr: this module's view of the cell */

/* ---- RAM this module uses (MTR1 layout; 2.11 names where the role matches) ---- */
   /* e96a  sealed index image checksum byte; 0 = invalid */

/* one 0x3b-byte per-call-class record of the index image (image +0e, behind the 0e-byte header) */
struct index_class_rec {
    uint8_t cls;
    uint16_t a[5], b[5], c[5], d[5];             /* +01 +0b +15 +1f  per payment kind (call_mode_8986 high nibble) */
    uint16_t ph8;                                /* +29  phase 8 */
    uint16_t e2b;                                /* +2b */
    uint16_t ph16_other;                         /* +2d  phase 16, other call type */
    uint16_t ph9;                                /* +2f  phase 9 */
    uint16_t e31, e33;                           /* +31 +33 */
    uint16_t pack2_plain;                        /* +35  dial_pack_state 2 without call_flags_8aa3 bit1 */
    uint16_t pack_other;                         /* +37 */
    uint16_t e39;                                /* +39 */
};
#define ICR(i)  (((struct index_class_rec *)((uint8_t *)index_image_hdr.w + 1 + (0x0d)))[i])
#define ICINC(fld)  inc_u16_at(&ICR(x).fld, index_image_hdr.w)
#define STINC(off)  inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + (off)), call_stats_record_ptr.w)

/* ---- functions this module calls ---- */
extern void call_phase_update_by_event(uint8_t *p, uint8_t fl);   /* w10:7d6c via 3ca8; MTR1 two-argument shape */
extern uint8_t tariff_load_by_mode();            /* K&R: this module's ROM code passes (mode, 0) */

/* ---- functions defined in this module ---- */
void call_phase_set_from_slot(void);
uint8_t call_phase_nibble_validate(uint8_t a, uint8_t b2);
void call_class_idx_get(uint8_t *out);
void call_state_post_disp(void);
void call_charge_commit_seq(void);
void call_phase_epilogue(void);

void call_phase_set_from_slot(void)
{
    uint8_t ph;

    if ((call_flags_8987 & 4) && (call_flags_a & 1)) {
        call_route_hdr.call_state_9445 = (call_mode_8986 & 0xf0) | line_records.aafd[ui_call_screen_tab_index].phase;
    }
    call_phase_update_by_event(&call_route_hdr.call_state_9445, 3);
    if (!(dial_pack_state_8aa1 == 2 && !(dial_pack_flags_8a9c & 8) && (call_class_rows[coin_class_idx][0x1a] & 1)
          && call_coin_route_pending && !(call_flags_a & 1)))
        call_mode_8986 = call_route_hdr.call_state_9445;
    ph = 0;
    switch (call_mode_8986 & 0x0f) {
    case 3: ph = 0x0a; break;
    case 4: ph = 0x0b; break;
    case 5: ph = 0x0c; break;
    case 6: ph = 0x0d; break;
    case 7: ph = 8; break;
    case 8: ph = 0x0e; break;
    case 9: ph = 0x0f; break;
    case 10: ph = 9; break;
    }
    if (ph)
        call_phase_nibble_validate(4, ph);
}

uint8_t call_phase_nibble_validate(uint8_t a, uint8_t b2)
{
    uint8_t b, x;

    b = b2;
    if (a & 8)
        call_phase_valid_flags &= 0xbf;
    if (a & 0x10)
        call_phase_valid_flags |= 0x40;
    if (a & 4) {
        if (b2 == 7)
            call_phase_valid_flags |= 0x80;
        else {
            if (call_phase_valid_flags & 0x3f) {
                error_report(0x53);
                error_report(0x2030);
                call_phase_valid_flags &= 0xc0;
            }
            call_phase_valid_flags |= b2;
        }
    }
    if (a & 1)
        b = call_phase_valid_flags;
    if (call_stats_record_ptr.w && (a & 3) && ((a & 0x20) | !(call_phase_valid_flags & 0x40))) {
        switch (b & 0x3f) {
        case 10: STINC(0x0d); break;
        case 11: STINC(0x0f); break;
        case 12: STINC(0x11); break;
        case 13: STINC(0x13); break;
        case 1: STINC(0x15); break;
        case 2: STINC(0x17); break;
        case 3: STINC(0x19); break;
        case 8: STINC(0x1b); break;
        case 14: STINC(0x1d); break;
        case 15:
            if (call_class_a.flags & 1)
                STINC(0x1f);
            else
                STINC(0x4d);
            break;
        case 6: STINC(0x21); break;
        case 5: STINC(0x25); break;
        case 9: STINC(0x23); break;
        case 4: STINC(0x27); break;
        case 7: STINC(0x2b); inc_u16_at((uint16_t *)((uint8_t *)call_stats_record_ptr.w + 1 + 0x2d + ui_call_screen_tab_index * 2), call_stats_record_ptr.w); break;
        case 16:
            STINC(0x49);
            switch (call_mode_8986 & 0x0f) {
            case 3: STINC(0x0d); break;
            case 4: STINC(0x0f); break;
            case 5: STINC(0x11); break;
            case 6: STINC(0x13); break;
            case 1: STINC(0x17); break;
            case 2: STINC(0x19); break;
            case 7: STINC(0x1b); break;
            case 11: STINC(0x21); break;
            case 10: STINC(0x23); break;
            }
            break;
        case 17:
            break;
        default:
            error_report(0x53);
            error_report(0x2030);
            break;
        }
        if (ui_dial_flag0_test() && !(ui_dial_flags & 0x8000)) {
            STINC(0x4b);
            if (call_aux_stage == 5)
                STINC(0x4f);
            ui_dial_flags |= 0x8000;
        }
        if (index_image_hdr.w) {
            call_class_idx_get(&x);
#define SUB(arr) \
            switch (call_mode_8986 & 0xf0) { \
            case 0x30: ICINC(arr[0]); break; \
            case 0x40: ICINC(arr[1]); break; \
            case 0x60: ICINC(arr[2]); break; \
            case 0x50: ICINC(arr[3]); break; \
            }
            switch (b & 0x3f) {
            case 10: SUB(a) break;
            case 11: SUB(b) break;
            case 12: SUB(c) break;
            case 13: SUB(d) break;
            case 8: ICINC(ph8); break;
            case 14:
                if (call_mode_flags_8985 & 2)
                    ICINC(d[4]);
                else switch (dial_class_variant) {
                case 0: ICINC(a[4]); break;
                case 1: ICINC(b[4]); break;
                case 2: ICINC(c[4]); break;
                }
                break;
            case 16:
                switch (call_mode_8986 & 0x0f) {
                case 3: ICINC(a[4]); break;
                case 4: ICINC(b[4]); break;
                case 5: ICINC(c[4]); break;
                case 6: ICINC(d[4]); break;
                default: ICINC(ph16_other); break;
                }
                break;
            case 9: ICINC(ph9); break;
            }
            switch (b & 0x3f) {
            case 14: case 16:
                if (dial_pack_state_8aa1 == 2 && !(call_flags_8aa3 & 2)) ICINC(pack2_plain);
                else ICINC(pack_other);
                break;
            case 8: case 9: case 10: case 11: case 12: case 13:
                if (dial_pack_state_8aa1 == 2) {
                    if (call_flags_8aa3 & 2) ICINC(pack_other);
                    else ICINC(pack2_plain);
                }
                break;
            }
        }
    }
}

void call_class_idx_get(uint8_t *out)
{
    if (call_mode_sel_code != 0xff && call_mode_arg_8951 < 0x0c)
        *out = call_mode_arg_8951;
    else
        *out = 0x0b;
}

void call_state_post_disp(void)
{
    aux_dev_shutdown_clear_bufs();
    task_flags_reset_clr_slots(TASK_CALL_TONE);
    call_tone_step = 0;
    switch (dla_handoff_status) {
    case 0:
        dtmf_sess_teardown_if_st3();
        sig929d_clear_bits(TASK_RELAY_SEQ_C, 0x20);
        task_flags_reset_clr_slots(TASK_RELAY_SEQ_C);
        task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
        break;
    case 1:
    case 2:
        break;
    case 3:
        dtmf_sess_teardown_if_st3();
        sig929d_clear_bits(TASK_RELAY_SEQ_A, 0x20);
        task_flags_reset_clr_slots(TASK_RELAY_SEQ_A);
        task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
        break;
    case 4:
        context_push(TASK_RELAY_SEQ_B, 1, 0);
        break;
    }
}

void call_charge_commit_seq(void)
{
    aux_dev_shutdown_clear_bufs();
    if (call_charge_commit_state == 0) {
        call_charge_commit_state = 1;
        if (card_sess_state == 2 && call_kind == 0x0b) {
            while (call_msg_remaining_i16 <= 0 && !(ui_prompt_mode_flags & 0x10))
                tariff_load_by_mode(0x83, 0);
            call_charge_accum_a += (int16_t)call_last_rate_amount;
        }
    }
    if (call_charge_commit_state == 1) {
        sched_lock();
        if ((call_kind == 2 || call_kind == 0x0b)
            && (!(ui_prompt_mode_flags & 8) || (call_msg_remaining_i16 <= 0 && !(ui_prompt_mode_flags & 0x10)))) {
            if (card_sess_flag1_test()) {
                call_credit_remaining = lrec_rec_time_get(lrec_prev);
                cardslot_waitcard_timer = 0x0b;
            }
            if (call_phase == 0x10) {
                if (cfg_charge_flags_8113 & 0x80) {
                    if ((int32_t)call_charge_total > 0)
                        call_charge_accum_a += call_charge_total + cfg_charge_bias_8117;
                } else
                    call_charge_accum_a += call_charge_total;
            }
        }
        call_charge_commit_state = 2;
        sched_unlock();
        if (call_flags_8987 & 0x40) {
            call_phase_nibble_validate(2, 0x10);
            call_slot_busy_check();
        } else {
            if (call_flags_a & 1)
                call_phase_nibble_validate(2, 5);
            call_phase_nibble_validate(1, 0);
            call_slot_busy_check();
        }
    }
    if (call_charge_commit_state == 2) {
        cdr_close_record_commit(0);
        ui_prompt_mode_flags &= 1;
        call_kind = 0;
        call_state = (craft_session_active == 0) ? 0 : 0x0e;
        call_charge_commit_state = 0;
    }
}

void call_phase_epilogue(void)
{
    call_state_post_disp();
    if (call_state == 0x0d) {
        call_charge_commit_seq();
        if (call_state == 0x0e)
            call_phase_nibble_validate(0x10, 0);
    } else {
        call_mode_8986 = (call_mode_8986 & 0xf0) | 2;
    }
    cdr_close_record_commit(0);
    periph_txq_put_char(0x40);
    periph_txq_put_char(0x2d);
    periph_txq_put_char(0x27);
    periph_txq_put_char(0x2a);
    switch (call_phase) {
    case 0x10:
        if (call_state == 0x0e || call_state == 0x10) {
            if (card_sess_flags & 2)
                card_sess_flags |= 0x10;
        }
        card_sess_block_clear();
        task_signal(TASK_UI_CALL_INPUT, 0x8000);
        break;
    case 3:
        task_signal(TASK_UI_CALL_EVENT, 0x8000);
        break;
    default:
        task_signal(TASK_UI_CALL_SCREEN, 0x8000);
        break;
    }
}
