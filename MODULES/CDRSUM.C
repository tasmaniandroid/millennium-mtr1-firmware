/* CDRSUM.C -- CDR summary event handler/build/CRC and pending-bank checks.
 * 16 C function(s).  MTR1 PBAXS05 form (window 6, 6AE0h-77D6h).  Against 2.11: the summary table is 24 slots of
 * 0Fh bytes at 8CD2h (crc16, cost32, count16, duration32, 3-byte key; no mode byte, 2.11 uses 10h-byte slots);
 * the task id is 22h; cdr_summary_accumulate_slot (2.11 cdr_summary_accumulate_b) takes the ring slot of the
 * closing record and has no payment-mode/flag logic; the record built from a summary slot is stored straight into
 * the CDR ring slot (ncc_queue_find_free_slot / ncc_queue_slot_finalize, no ring_rec_commit_and_notify, no card
 * type test: the key always goes to the card field with type 63h).  cdr_slot_post_rec is a second, void copy of
 * the build used by cdr_slots_post_all.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "NCCQDESC.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DT6.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CDR.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"

/* summary slot table: 24 slots x 0Fh bytes (crc16 + cost32 + count16 + duration32 + 3-byte key) */
/* the summary slot table is ncc_slot_table (GLOBALS.H), 8CD2h..8E39h in MTR1: 24 slots of 0Fh bytes */
#define SLOT_AT(i)  (ncc_slot_table + (uint16_t)(i) * 0x0f)

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "CDRRESET.H"
#include "KIPC.H"
#include "KTIME.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "TMRSLOT.H"
#include "SIONCC1.H"
#include "RTCCAL.H"

#include <STRING.H>

/* ---- functions this module calls ---- */
extern void duration3_to_seconds(uint8_t *src, uint32_t *dst);
extern void rtc_epoch_to_field_4(uint32_t *secs, uint8_t *dur3);
extern void rtc_round_down_to_unit_u32(uint32_t *dst, const uint32_t *src);

/* ---- functions defined in this module ---- */
uint16_t cdr_summary_event_handler(uint16_t unused);
void cdr_summary_accumulate_slot(uint8_t *p);
uint8_t cdr_slot_find_by_key(uint8_t *key);
uint8_t cdr_slots_shift_and_clear(void);
void cdr_summary_by_req(uint8_t req);
uint8_t call_idle_state_check(void);
void cdr_summary_build_active(void);
uint8_t cdr_slot_build_rec(uint8_t idx);
uint8_t cdr_room_for(uint8_t bank);
uint8_t cdr_pending_bank_busy(uint8_t bank);
uint16_t cdr_summary_slot_crc(uint8_t idx);
void cdr_summary_timer_rearm(uint8_t flag, uint8_t delay);
void cdr_slots_post_all(void);
void cdr_slot_post_rec(uint8_t idx);
void cdr_summary_tmr_select(void);
void cdr_post_commit(void);

/* the 0x36-byte TCDR body sits after the ring slot's 3-byte header */
#define CDR_SLOT_REC(s) ((struct tcdr_rec_65c6 *)((uint8_t *)(s) + 1 + 1 + 1))

void cdr_summary_accumulate_slot(uint8_t *p)
{
    uint32_t acc = 0;
    uint8_t  i;
    uint8_t  key[3];

    if ((long)CDR_SLOT_REC(p)->call_count > 0) {
        key[0] = CDR_SLOT_REC(p)->card.b[0];
        key[1] = CDR_SLOT_REC(p)->card.b[1];
        key[2] = CDR_SLOT_REC(p)->card.b[2];
        i = cdr_slot_find_by_key(key);
        if (i != 0x63) {
            sched_lock();
            duration3_to_seconds(CDR_SLOT_REC(p)->dur, &acc);
            *(uint32_t *)(SLOT_AT(i) + 2 + 6) += acc;
            *(uint16_t *)(SLOT_AT(i) + 2 + 4) += 1;
            *(uint32_t *)(SLOT_AT(i) + 2) += CDR_SLOT_REC(p)->call_count;
            memcpy(SLOT_AT(i) + 2 + 0x0a, key, 3);
            *(uint16_t *)SLOT_AT(i) = cdr_summary_slot_crc(i);
            sched_unlock();
        }
    }
}

uint8_t cdr_slot_find_by_key(uint8_t *key)
{
    uint8_t i;
    uint8_t a;
    uint8_t res;
    uint8_t b;

    a = 0x63;
    res = 0x63;
    b = 0x63;
    for (i = 0; i < 0x18; i += 2) {
        if (!memcmp(SLOT_AT(i) + 2 + 0x0a, key, 3)) {
            a = i;
            break;
        }
    }
    if (a != 0x63) {
        res = a;
    } else {
        for (i = 0; i < 0x18; i += 2) {
            if (*(uint16_t *)(SLOT_AT(i) + 2 + 4) == 0) {
                b = i;
                break;
            }
        }
        if (b != 0x63) {
            res = b;
        } else {
            timer_cancel(TASK_CDR_SUMMARY, 1, 0xc000);
            timer_cancel(TASK_CDR_SUMMARY, 2, 0xc000);
            if (!cdr_slots_shift_and_clear()) {
                error_report(0x2030);
                res = 0x63;
            } else {
                res = 0;
            }
            cdr_summary_timer_rearm(1, 1);
        }
    }
    return res;
}

uint8_t cdr_slots_shift_and_clear(void)
{
    uint8_t i;

    if (cdr_pending_bank_busy(1) == 0) {
        for (i = 0; i < 0x18; i += 2) {
            if (*(uint16_t *)(SLOT_AT(i) + 2 + 4) > 0) {
                sched_lock();
                memcpy(SLOT_AT(i + 1), SLOT_AT(i), 0x0f);
                memset(SLOT_AT(i), 0, 0x0f);
                sched_unlock();
            }
        }
        return 1;
    } else {
        return 0;
    }
}

void cdr_summary_by_req(uint8_t req)
{
    if (req == 1) {
        cdr_slots_post_all();
        cdr_summary_timer_rearm(0, 0);
    } else if (req == 0) {
        timer_cancel(TASK_CDR_SUMMARY, 1, 0xc000);
        timer_cancel(TASK_CDR_SUMMARY, 2, 0xc000);
        if (!cdr_slots_shift_and_clear())
            error_report(0x2030);
        cdr_summary_timer_rearm(1, 1);
    } else {
        if (call_idle_state_check()) {
            cdr_summary_build_active();
            if (!cdr_pending_bank_busy(1))
                task_signal(TASK_CDR_SUMMARY, 4);
            else
                cdr_summary_timer_rearm(1, 1);
        } else {
            cdr_summary_timer_rearm(1, 1);
        }
    }
}

/* call_idle_state_check: a call routine between cdr routines -- the ROM places it here (link order kept) */

uint8_t call_idle_state_check(void)
{
    if (call_state == 0 && line_call_state == 0) return 1;
    return 0;
}

void cdr_summary_build_active(void)
{
    uint8_t i;

    for (i = 1; i < CDR_SLOT_COUNT; i += 2) {
        uint8_t r = cdr_slot_build_rec(i);

        if (r == 3 && cdr_list_ring.f.stored.u == cdr_list_ring.f.capacity.u) {
            error_report(0x94);
            return;
        }
        if (r == 1)
            return;
    }
}

uint8_t cdr_slot_build_rec(uint8_t idx)
{
    uint8_t *entry;
    uint8_t  ret;

    ret = 0;
    if (*(uint16_t *)(SLOT_AT(idx) + 2 + 4) > 0) {
        if ((entry = ncc_queue_find_free_slot(&cdr_list_ring.d)) == 0) {
            entry = 0;
            error_report(0x2030);
            ret = 1;
        } else {
            memset(CDR_SLOT_REC(entry), 0, 0x36);
            memset(CDR_SLOT_REC(entry)->called, 0xee, 10);
            memset(CDR_SLOT_REC(entry)->card.b, 0xee, 10);
            CDR_SLOT_REC(entry)->card.b[0] = *(SLOT_AT(idx) + 2 + 0x0a);
            CDR_SLOT_REC(entry)->card.b[1] = *(SLOT_AT(idx) + 2 + 0x0a + 1);
            CDR_SLOT_REC(entry)->card.b[2] = *(SLOT_AT(idx) + 2 + 0x0a + 1 + 1);
            CDR_SLOT_REC(entry)->id = 0x35;
            CDR_SLOT_REC(entry)->flags |= 8;
            CDR_SLOT_REC(entry)->call_count = (uint32_t)*(uint16_t *)(SLOT_AT(idx) + 2 + 4);
            CDR_SLOT_REC(entry)->cost1 = *(uint32_t *)(SLOT_AT(idx) + 2);
            rtc_epoch_to_field_4((uint32_t *)(SLOT_AT(idx) + 2 + 6), CDR_SLOT_REC(entry)->dur);
            rtc_epoch_to_datetime(&dl_schedule_timer_arg.l, (struct dt6 *)CDR_SLOT_REC(entry)->ts);
            CDR_SLOT_REC(entry)->ctype = 0x63;
            CDR_SLOT_REC(entry)->flags2 |= 2;
            CDR_SLOT_REC(entry)->flags2 |= 0x20;
            CDR_SLOT_REC(entry)->seq = seq_counter_next_nonzero();
            ncc_queue_slot_finalize(&cdr_list_ring.d, (struct ncc_qslot *)entry, &call_rec_ptr_e972.w);
            sched_lock();
            memset(SLOT_AT(idx), 0, 0x0f);
            sched_unlock();
            ret = 3;
        }
    } else {
        ret = 4;
    }
    return ret;
}

uint8_t cdr_room_for(uint8_t bank)
{
    int room = 0;
    uint8_t  used = 0;
    uint8_t  ok = 1;

    room = (uint16_t)(cdr_list_ring.f.capacity.u - cdr_list_ring.f.stored.u);
    if (!bank) {
        used = cdr_pending_bank_busy(0);
        if (used > room)
            ok = 0;
        else
            ok = 1;
    } else {
        used = cdr_pending_bank_busy(1);
        if (used > room)
            ok = 0;
        else
            ok = 1;
    }
    return ok;
}

uint8_t cdr_pending_bank_busy(uint8_t bank)
{
    uint8_t i;
    uint8_t n = 0;

    if (!bank) {
        for (i = 0; i < CDR_SLOT_COUNT; i += 2) {
            if (*(uint16_t *)(SLOT_AT(i) + 2 + 4) > 0)
                n++;
        }
    } else {
        for (i = 1; i < CDR_SLOT_COUNT; i += 2) {
            if (*(uint16_t *)(SLOT_AT(i) + 2 + 4) > 0)
                n++;
        }
    }
    return n;
}

uint16_t cdr_summary_slot_crc(uint8_t idx)
{
    uint16_t crc = 0;
    crc16_table_calc(0x0d, SLOT_AT(idx) + 2, &crc);
    return crc;
}

void cdr_summary_timer_rearm(uint8_t flag, uint8_t delay)
{
    uint32_t a = 0;
    uint32_t u = 0;
    uint32_t t = 0;

    if (delay == 0) {
        if (flag == 0) {
            u = dl_schedule_timer_arg.l + 0x15180UL;
            rtc_round_down_to_unit_u32(&a, &u);
            timer_slot_start(TASK_CDR_SUMMARY, 1, 0x10, (uint16_t)&a, 0, 0);
        }
        timer_cancel(TASK_CDR_SUMMARY, 2, 0xc000);
    } else {
        t = dl_schedule_timer_arg.l + 0x0fUL;
        timer_slot_start(TASK_CDR_SUMMARY, 2, 0x10, (uint16_t)&t, 0, 0);
        timer_cancel(TASK_CDR_SUMMARY, 1, 0xc000);
    }
}

void cdr_slots_post_all(void)
{
    uint8_t i;
    if (cdr_room_for(1)) {
        for (i = 1; i < 0x18; i += 2)
            cdr_slot_post_rec(i);
    }
    if (cdr_room_for(0)) {
        for (i = 0; i < 0x18; i += 2)
            cdr_slot_post_rec(i);
    }
}

void cdr_slot_post_rec(uint8_t idx)
{
    uint8_t *entry;

    if (*(uint16_t *)(SLOT_AT(idx) + 2 + 4) > 0) {
        if ((entry = ncc_queue_find_free_slot(&cdr_list_ring.d)) == 0) {
            entry = 0;
            error_report(0x2030);
            return;
        }
        memset(CDR_SLOT_REC(entry), 0, 0x36);
        memset(CDR_SLOT_REC(entry)->called, 0xee, 10);
        memset(CDR_SLOT_REC(entry)->card.b, 0xee, 10);
        CDR_SLOT_REC(entry)->card.b[0] = *(SLOT_AT(idx) + 2 + 0x0a);
        CDR_SLOT_REC(entry)->card.b[1] = *(SLOT_AT(idx) + 2 + 0x0a + 1);
        CDR_SLOT_REC(entry)->card.b[2] = *(SLOT_AT(idx) + 2 + 0x0a + 1 + 1);
        CDR_SLOT_REC(entry)->id = 0x35;
        CDR_SLOT_REC(entry)->flags |= 8;
        CDR_SLOT_REC(entry)->call_count = (uint32_t)*(uint16_t *)(SLOT_AT(idx) + 2 + 4);
        CDR_SLOT_REC(entry)->cost1 = *(uint32_t *)(SLOT_AT(idx) + 2);
        rtc_epoch_to_field_4((uint32_t *)(SLOT_AT(idx) + 2 + 6), CDR_SLOT_REC(entry)->dur);
        rtc_epoch_to_datetime(&dl_schedule_timer_arg.l, (struct dt6 *)CDR_SLOT_REC(entry)->ts);
        CDR_SLOT_REC(entry)->ctype = 0x63;
        CDR_SLOT_REC(entry)->flags2 |= 2;
        CDR_SLOT_REC(entry)->flags2 |= 0x20;
        CDR_SLOT_REC(entry)->seq = seq_counter_next_nonzero();
        ncc_queue_slot_finalize(&cdr_list_ring.d, (struct ncc_qslot *)entry, &call_rec_ptr_e972.w);
        sched_lock();
        memset(SLOT_AT(idx), 0, 0x0f);
        sched_unlock();
    }
}

void cdr_summary_tmr_select(void)
{
    if (cdr_pending_bank_busy(1) > 0)
        cdr_summary_timer_rearm(1, 1);
    else
        cdr_summary_timer_rearm(0, 0);
}

void cdr_post_commit(void)
{
    if (cdr_pending_bank_busy(1) == 0)
        return;
    if (cdr_pending_bank_busy(0) < 0x0b)
        return;

    timer_cancel(TASK_CDR_SUMMARY, 2, 0xc000);
    timer_cancel(TASK_CDR_SUMMARY, 1, 0xc000);
    cdr_summary_build_active();
    if (cdr_pending_bank_busy(1) == 0)
        task_signal(TASK_CDR_SUMMARY, 4);
    else
        cdr_summary_timer_rearm(1, 1);
}

uint16_t cdr_summary_event_handler(uint16_t unused)
{
    if (event_grp23.w & 1)
        cdr_summary_by_req(0);
    if (event_grp23.w & 2) {
        timer_cancel(TASK_CDR_SUMMARY, 1, 0xc000);
        cdr_summary_by_req(2);
    }
    if (event_grp23.w & 4) {
        timer_cancel(TASK_CDR_SUMMARY, 2, 0xc000);
        cdr_summary_timer_rearm(0, 0);
    }
    return 0;
}
