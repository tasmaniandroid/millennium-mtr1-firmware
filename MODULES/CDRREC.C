/* CDRREC.C -- CDR open/close record commit and call record build; cDR open-record stage.
 * 4 C function(s).  MTR1 PBAXS05 form (window 1, 5124h-5795h).  Against 2.11: the record is copied straight
 * into the CDR ring slot (ncc_queue_find_free_slot / ncc_queue_slot_finalize, the 2.11 ring_rec_commit_and_notify
 * body inlined at each commit), no route-code / nibble-insert step, no stats_flags_active_test, and
 * cdr_call_record_build takes no timestamp argument.
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

#include "AUXDEV.H"
#include "CDRSUM.H"
#include "KUTIL.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "RTCCAL.H"

#include <STRING.H>   /* memcpy, memset: library calls */

/* ---- functions this module calls ---- */
extern void call_phase_update_by_event(uint8_t *p, uint8_t fl);
/* MTR1: the summary update takes the ring slot (2.11 cdr_summary_accumulate_b took the record + flag) */

/* ---- cells this module uses that the 2.11 headers do not carry (MTR1 role names) ---- */

/* the 0x36-byte TCDR body sits after the ring slot's 3-byte header */
#define CDR_SLOT_REC(s) ((struct tcdr_rec_65c6 *)((uint8_t *)(s) + 1 + 1 + 1))

/* ---- functions defined in this module ---- */
void cdr_open_record_stage(void);
void cdr_open_record_commit(uint8_t arg);
void cdr_call_record_build(void);
void cdr_close_record_commit(uint8_t arg);

void cdr_open_record_stage(void)
{
    call_rec_ptr_e970.w = 0;
    cdr_flags_8cd0 = 0;
    if (ui_cardslot_flags.b.lo & 0x20) {
        if (ncc_queue_find_free_slot(&cdr_list_ring.d) == 0) {
            if (cfg_cdr_full_no_error & 1)
                return;
            error_report(0x1c28);
        }
        memset((uint8_t *)&cdr_open_record_buf, 0, 0x3b);
        memcpy(cdr_open_record_buf.cdr_open_date_time, rtc_date_time_bytes.raw, 6);
        cdr_open_record_buf.cdr_open_charge_seq = call_charge_seq_counter;
        call_rec_ptr_e970.p = (uint8_t *)&cdr_open_record_buf;
    }
}

void cdr_open_record_commit(uint8_t arg)
{
    uint8_t *p;

    if (!(ring_flags.b.lo & 0x20) || arg || !call_rec_ptr_e970.w || (uint16_t)&cdr_open_record_buf != call_rec_ptr_e970.w) {
        call_rec_ptr_e970.w = 0;
    } else if ((ring_flags_a829 & 0x1c) && ((call_mode_8986 & 0x0f) < 3 || (call_mode_8986 & 0x0f) == 0x0b || (call_mode_8986 & 0x0f) == 0x0f)) {
        call_rec_ptr_e970.w = 0;
    } else if ((ring_flags_a829 & 0x18) && call_mode_8986 == 0x33) {
        call_rec_ptr_e970.w = 0;
    } else {
        if (!(p = ncc_queue_find_free_slot(&cdr_list_ring.d))) {
            call_rec_ptr_e970.w = 0;
            error_report(0x2030);
        } else {
            cdr_open_record_buf.cdr_open_call_type = call_mode_8986;
            call_phase_update_by_event(&cdr_open_record_buf.cdr_open_call_type, 1);
            switch (call_phase) {
            case 3:
                call_flags_8987 |= 1;
                break;
            case 1:
                call_flags_8987 = call_flags_8987;
                break;
            case 0x10:
                call_flags_8987 |= 8;
                break;
            }
            if (call_flags_8aa3 & 2)
                call_flags_8987 |= 0x20;
            cdr_open_record_buf.cdr_open_rec_flags |= call_flags_8987;
            cdr_open_record_buf.cdr_open_msg_flags |= call_msg_flags;
            if (dial_pack_flag_f930 == 0)
                memcpy(cdr_open_record_buf.cdr_open_card_digits, card_digits, 10);
            else
                memcpy(cdr_open_record_buf.cdr_open_card_digits, card_digits, 10);
            if (call_mode_flags_8985 & 2)
                cdr_open_record_buf.cdr_open_rec_flags |= 2;
            memcpy(cdr_open_record_buf.cdr_open_dial_digits, dial_digits.raw, 10);
            cdr_open_record_buf.cdr_open_v_copy = call_setup_sel_index;
            cdr_open_record_buf.cdr_open_status_flags = card_slot_aux_byte;
            memcpy(cdr_open_record_buf.cdr_open_auth_stage, auth_stage, 8);
            if (ui_dial_flag0_test())
                cdr_open_record_buf.cdr_open_status_flags |= 0x80;
            cdr_open_record_buf.cdr_open_rec_type_byte = 0x35;
            if (call_mode_sel_code == 0xff && !(call_flags_a & 8))
                cdr_open_record_buf.cdr_open_mode_sel = 0;
            else
                cdr_open_record_buf.cdr_open_mode_sel = call_mode_sel_code;
            cdr_open_record_buf.cdr_open_charge_acc_b = call_charge_total;
            cdr_open_record_buf.cdr_open_charge_acc_a = call_charge_accum_a;
            memcpy(CDR_SLOT_REC(p), &cdr_open_record_buf.cdr_open_rec_type_byte, 0x36);
            timer_now.l = *(uint32_t *)((uint8_t *)call_rec_ptr_e970.w + 0x37);
            timer_now.b.b3 = 0;
            seconds_to_duration3(&timer_now.l, CDR_SLOT_REC(p)->dur);
            if (call_mode_8986 == 0x63 && CDR_SLOT_REC(p)->carrier == 0)
                cdr_summary_accumulate_slot(p);
            if ((ring_flags_a829 & 0x10) && call_mode_8986 == 0x63) {
                call_rec_ptr_e970.w = 0;
                p = 0;
            } else {
                ncc_queue_slot_finalize(&cdr_list_ring.d, (struct ncc_qslot *)p, &call_rec_ptr_e970.w);
                if (cdr_list_ring.f.stored.u == cdr_list_ring.f.capacity.u)
                    error_report(0x94);
            }
            cdr_post_commit();
        }
    }
}

void cdr_call_record_build(void)
{
    call_rec_ptr_e972.p = 0;
    call_rec_ptr_e970.w = 0;
    if (!ncc_queue_find_free_slot(&cdr_list_ring.d)) {
        if (cfg_cdr_full_no_error & 1)
            return;
        error_report(0x1c28);
    }
    memset(cdr_call_record_buf.raw, 0, 0x3b);
    memcpy(cdr_call_record_buf.f.cdr_call_date_time6, rtc_date_time_bytes.raw, 6);
    cdr_call_record_buf.f.cdr_call_type = call_mode_8986;
    if (call_phase != 3) {
        call_flags_8987 = call_flags_8987;
        if (call_phase == 0x10)
            call_flags_8987 |= 8;
    } else
        call_flags_8987 |= 1;
    cdr_call_record_buf.f.cdr_record_flags_b3ce |= call_flags_8987;
    cdr_call_record_buf.f.cdr_flags_b400 |= call_msg_flags;
    cdr_call_record_buf.f.cdr_record_header_byte[0] = 0x35;
    cdr_call_record_buf.f.cdr_record_byte_b3d9 = call_mode_sel_code;
    if (dial_pack_flag_f930 == 0)
        memcpy(cdr_call_record_buf.f.cdr_call_card_digits, card_digits, 10);
    else
        memcpy(cdr_call_record_buf.f.cdr_call_card_digits, card_digits, 10);
    cdr_call_record_buf.f.cdr_call_charge_word = call_charge_seq_counter;
    if (call_mode_flags_8985 & 2)
        cdr_call_record_buf.f.cdr_record_flags_b3ce |= 2;
    memcpy(cdr_call_record_buf.f.cdr_record_type_nibble_field, dial_digits.raw, 10);
    cdr_call_record_buf.f.cdr_call_v_copy = call_setup_sel_index;
    cdr_call_record_buf.f.cdr_flags_b401 = card_slot_aux_byte;
    memcpy(cdr_call_record_buf.f.cdr_call_auth_stage, auth_stage, 8);
    cdr_call_record_buf.raw[0] = sum8_buf(&cdr_call_record_buf.f.cdr_record_header_byte[0], 0x3a);
    call_rec_ptr_e972.p = cdr_call_record_buf.raw;
    ncc_dla_state_flags.b.lo |= 8;
}

void cdr_close_record_commit(uint8_t arg)
{
    uint8_t *entry;
    uint8_t post = 0;

    if (call_rec_ptr_e972.p == 0 || (uint16_t)cdr_call_record_buf.raw != call_rec_ptr_e972.w) {
        call_rec_ptr_e972.p = 0;
        cdr_open_record_commit(arg);
        return;
    }
    call_rec_ptr_e970.p = 0;
    if ((entry = ncc_queue_find_free_slot(&cdr_list_ring.d)) == 0) {
        call_rec_ptr_e972.p = 0;
        error_report(0x2030);
    } else {
        memcpy(CDR_SLOT_REC(entry), &cdr_call_record_buf.f.cdr_record_header_byte[0], 0x36);
        if (CDR_SLOT_REC(entry)->id == 0x35) {
            CDR_SLOT_REC(entry)->cost1 = call_charge_total;
            CDR_SLOT_REC(entry)->call_count = call_charge_accum_a;
        }
        if (cdr_close_epoch_ref == dl_schedule_timer_arg.l)
            ++*(uint32_t *)(call_rec_ptr_e972.p + 0x37);
        if (ui_dial_flag0_test())
            CDR_SLOT_REC(entry)->tail[0] |= 0x80;
        timer_now.l = *(uint32_t *)(call_rec_ptr_e972.p + 0x37);
        timer_now.b.b3 = 0;
        if (ncc_dla_state_flags.b.lo & 2)
            timer_now.sl = timer_now_adjust.sl * 0x174c / 0x1770 + timer_now.sl;
        seconds_to_duration3(&timer_now.l, CDR_SLOT_REC(entry)->dur);
        if (call_flags_8aa3 & 2)
            CDR_SLOT_REC(entry)->flags |= 0x20;
        if (call_phase == 0x10 && (call_flags_8a4a & 1))
            CDR_SLOT_REC(entry)->flags2 |= 4;
        if (call_mode_8986 == 0x63 && CDR_SLOT_REC(entry)->carrier == 0)
            cdr_summary_accumulate_slot(entry);
        if (call_mode_8986 == 0x63 && CDR_SLOT_REC(entry)->carrier == 0) {
            if (cdr_pending_flag_8cd1 || cdr_flags_8cd0)
                post = 1;
        } else
            post = 1;
        if (post) {
            ncc_queue_slot_finalize(&cdr_list_ring.d, (struct ncc_qslot *)entry, &call_rec_ptr_e972.w);
            if (ncc_dla_state_flags.b.lo & 2) {
                ncc_dla_state_flags.b.lo &= 0xfd;
                sched_timer_snapshot_setup(call_stats_record_buf.f.sched_snapshot_record_buf, pm_864a.w);
                periph_txq_put_char(0x35);
            }
            if (cdr_list_ring.f.stored.u == cdr_list_ring.f.capacity.u)
                error_report(0x94);
        } else {
            call_rec_ptr_e972.p = 0;
            entry = 0;
        }
        cdr_post_commit();
    }
    cdr_pending_flag_8cd1 = 0;
    ncc_dla_state_flags.b.lo &= 0xf7;
}
