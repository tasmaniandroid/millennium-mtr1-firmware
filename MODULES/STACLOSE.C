/* STACLOSE.C -- ring record posting, stats close-time calc, config-block write flags and refresh scheduling.
 * 10 C function(s).  MTR1 PBAXS05 form (window 1, 58F3h-60C2h).  One MTR1 object covers what 2.11 spreads over
 * RNGREC (ring_append_record, ring_post_pend_c38_idx_img, ring_post_pending_class25), STACLOSE, CFGW2DC and
 * UTLCONV (config_blk_flush_if_stale); ROM order kept.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "EEPROM.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

#include "CFGPOLL.H"
#include "CFGW2DC.H"
#include "KIPC.H"
#include "PERLINK.H"
#include "PERTXQ.H"
#include "RNGREC.H"
#include "STACLOSE.H"
#include "TMRSLOT.H"
#include "UTLCONV.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
union index_image_hdr_u_v { uint16_t w; uint8_t *p; };
#define index_image_hdr (*(union index_image_hdr_u_v *)&index_image_hdr)   /* index_image_hdr: this module's view of the cell */

#include <STRING.H>   /* memcpy: library call */

/* prototypes from RTCCAL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void rtc_field_to_epoch_2(const uint8_t *f, uint32_t *out);
extern void rtc_field_to_epoch_3(const uint8_t *f, uint32_t *out);

/* ---- functions this module calls ---- */
extern void rtc_round_down_to_unit_u32(uint32_t *dst, const uint32_t *src);
extern uint8_t *ncc_queue_find_free_slot(void *q);
extern void ncc_queue_slot_finalize(void *q, uint8_t *s, uint16_t *clr);

/* MTR1: the 0x2d1-byte index-image record's header pointer (0 = none pending); 2.11 had a flag byte instead */


/* ---- functions defined in this module ---- */
void ring_append_record(uint8_t x, void *ring, uint16_t *src, uint16_t len);
void stats_close_time_calc(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint16_t f);

/* MTR1: the record pointer is passed by address and cleared here on a failed post (2.11 returned a flag) */
void ring_append_record(uint8_t x, void *ring, uint16_t *src, uint16_t len)
{
    uint16_t slot;
    uint16_t p;
    if ((p = *src) != 0) {
        slot = (uint16_t)ncc_queue_find_free_slot(ring);
        if (slot == 0) {
            if (x)
                *src = 0;
            else
                task_signal(TASK_DLA, 0x10);
            error_report((uint16_t)ring_rec_pending_class38 == (uint16_t)ring ? 0x3038 : 0x3039);
        } else {
            memcpy((void *)(slot + 1 + 1 + 1), (void *)(p + 1), len);
            memcpy((void *)(slot + 1 + 1 + 1 + 7), rtc_date_time_bytes.raw, 6);
            ncc_queue_slot_finalize(ring, (uint8_t *)slot, src);
        }
    }
}

void ring_post_pend_c38_idx_img(uint8_t x)
{
    ring_append_record(x, ring_rec_pending_class38, &call_stats_record_ptr.w, 0x51);
    ring_append_record(x, ring_rec_index_image, &index_image_hdr.w, 0x2d1);
    if (!craft_session_active)
        periph_cmd_arg_dispatch(0x67);
}

void ring_post_pending_class25(uint8_t x)
{
    ring_append_record(x, ring_rec_pending_class25, &rec_b2d2_hdr.w, 0x63);
}

void stats_close_time_calc(uint16_t a, uint16_t b, uint16_t c, uint16_t d, uint16_t e, uint16_t f)
{
    int32_t cur;
    int32_t cand;
    uint32_t best;
    int32_t arr[5];
    uint8_t i;

    if (*(uint32_t *)e == 0)
        rtc_round_down_to_unit_u32((uint32_t *)e, 0);
    if ((uint8_t)a) {
        rtc_field_to_epoch_3((uint8_t *)b, (uint32_t *)&arr[0]);
        for (i = 0; i < 4; i++)
            rtc_field_to_epoch_3((uint8_t *)((uint16_t *)c + i), (uint32_t *)&arr[i + 1]);
        timer_now.sl = dl_schedule_timer_arg.l;
        if (!(uint8_t)f)
            timer_now.sl++;
        if (arr[0] < arr[1])
            best = secs_per_day;
        else
            best = (uint32_t)((int32_t)(uint8_t)a * (int32_t)secs_per_day);
        if (best != secs_per_day)
            cur = *(int32_t *)e;
        else
            rtc_round_down_to_unit_u32((uint32_t *)&cur, 0);
        for (;;) {
            for (i = 0; i < 5; i++) {
                if (!((cand = arr[i] + cur) < timer_now.sl)) {
                    *(int32_t *)d = cand;
                    return;
                }
            }
            cur = cur + best;
        }
    }
}

/* call-stats close-time set: route_entry_pool +26ah..+27fh */
void call_stats_close_time_calc(uint16_t x, uint8_t y)
{
    stats_close_time_calc((uint16_t)route_entry_pool.f.call_stats_refresh_state, (uint16_t)(route_entry_pool.raw + 0x26a),
                          (uint16_t)(route_entry_pool.raw + 0x26e), x,
                          (uint16_t)&route_entry_pool.f.provision_cleared_a82f, (uint16_t)y);
}

/* config-block close-time set: route_entry_pool +2c0h..+2ceh */
void stats_close_time_fixed_args(uint16_t x, uint8_t y)
{
    stats_close_time_calc((uint16_t)route_entry_pool.f.config_blk_stale_flag, (uint16_t)(route_entry_pool.raw + 0x2c0),
                          (uint16_t)(route_entry_pool.raw + 0x2c3), x,
                          (uint16_t)&route_entry_pool.f.provision_cleared_a857, (uint16_t)y);
}

void config_blk_b340_wr_flagged(uint8_t x)
{
    ui_cardslot_flags.b.lo |= 2;
    ring_post_pend_c38_idx_img(x);
    if (!call_stats_record_ptr.w)
        config_blk_b340_init_cksum();
    call_stats_close_time_calc((uint16_t)timer_now.raw, x);
    timer_slot_start(TASK_UPTIME, 0x10, 0x10, (uint16_t)timer_now.raw, 0, 0);
}

void config_blk_b2dc_wr_flagged(uint8_t x)
{
    ui_cardslot_flags.b.lo |= 4;
    ring_post_pending_class25(x);
    if (!rec_b2d2_hdr.w)
        config_blk_b2dc_init_cksum();
    stats_close_time_fixed_args((uint16_t)timer_now.raw, x);
    timer_slot_start(TASK_UPTIME, 0x20, 0x10, (uint16_t)timer_now.raw, 0, 0);
}

void call_stats_sched_refresh(void)
{
    int32_t A;
    int32_t B;
    struct tent_t *p;

    call_stats_close_time_calc((uint16_t)&A, 1);
    if (call_stats_record_ptr.w == 0) {
        timer_cancel(TASK_UPTIME, 0x10, 0xc000);
        if (route_entry_pool.f.call_stats_refresh_state == 0)
            return;
        index_image_hdr.w = 0;
        config_blk_b340_init_cksum();
        timer_slot_start(TASK_UPTIME, 0x10, 0x10, (uint16_t)&A, 0, 0);
    } else if (route_entry_pool.f.call_stats_refresh_state == 0) {
        ring_post_pend_c38_idx_img(1);
        timer_cancel(TASK_UPTIME, 0x10, 0xc000);
    } else {
        p = (struct tent_t *)timer_cancel_by_key(TASK_UPTIME, 0x10, 0xc000);
        if (p) {
            if (p->dl != A) {
                if (p == 0 || p->dl > (int32_t)dl_schedule_timer_arg.l)
                    timer_slot_start(TASK_UPTIME, 0x10, 0x10, (uint16_t)&A, 0, 0);
                else
                    config_blk_b340_wr_flagged(1);
            }
        }
    }
    if (!(ring_flags_a829 & 0x1d)) {
        ui_cardslot_flags.b.lo &= 0xdf;
        timer_cancel(TASK_UPTIME, 0x40, 0xc000);
        timer_cancel(TASK_UPTIME, 0x80, 0xc000);
    } else {
        rtc_field_to_epoch_3(route_entry_pool.f.call_stats_sched_time_a, (uint32_t *)&A);
        A = A + ((int32_t)route_entry_pool.f.provision_cleared_a82f);
        rtc_field_to_epoch_2(route_entry_pool.f.call_stats_sched_time_b, (uint32_t *)&B);
        if (B == 0)
            B = secs_per_day;
        B = B + A;
        if ((int32_t)dl_schedule_timer_arg.l < B) {
            timer_slot_start(TASK_UPTIME, 0x80, 0, (uint16_t)&B, 0, 0);
            if ((int32_t)dl_schedule_timer_arg.l < A)
                timer_slot_start(TASK_UPTIME, 0x40, 0, (uint16_t)&A, 0, 0);
            else {
                ui_cardslot_flags.b.lo |= 0x20;
                return;
            }
        }
        ui_cardslot_flags.b.lo &= 0xdf;
    }
}

void config_blk_flush_if_stale(void)
{
    uint32_t t;
    struct r57_rec *p;
    stats_close_time_fixed_args((uint16_t)&t, 1);
    if (!rec_b2d2_hdr.w) {
        timer_cancel(TASK_UPTIME, 0x20, 0xc000);
        if (route_entry_pool.f.config_blk_stale_flag) {
            config_blk_b2dc_init_cksum();
            timer_slot_start(TASK_UPTIME, 0x20, 0x10, (uint16_t)&t, 0, 0);
        }
    } else if (!route_entry_pool.f.config_blk_stale_flag) {
        ring_post_pending_class25(1);
        timer_cancel(TASK_UPTIME, 0x20, 0xc000);
    } else {
        p = (struct r57_rec *)timer_cancel_by_key(TASK_UPTIME, 0x20, 0xc000);
        if (!(p && p->x == t)) {
            if (!p || p->x > dl_schedule_timer_arg.sl)
                timer_slot_start(TASK_UPTIME, 0x20, 0x10, (uint16_t)&t, 0, 0);
            else
                config_blk_b2dc_wr_flagged(1);
        }
    }
}
