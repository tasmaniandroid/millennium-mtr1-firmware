/* EVTFLAG.C -- MTR1 (PBAXS05) window 10, 59B5h-6435h: RTC time-sync apply, startup alarm timer re-arm, startup
 * event counters / hardware-input sampling, event-flag update / counted set / clear, NCC status-flag merge.
 * 7 C functions.  2.11 counterpart: EVTFLAG.C (same order); provision_flags_sync is the separate object PROVFLAG.
 *
 * MTR1 differences from 2.11:
 *  startup_alarm_tmr_rearm: calls rtc_datetime_to_epoch (veneer 4554h, same slot as the _alt2 alias).
 *  startup_event_cnt_update: no rec_b2d8 / rec_b2d6 counter increments, no ring-entry tail/guard writes (the
 *    index-image counter e31 of the class record is incremented instead); the hardware-input block samples
 *    input 2 (timer 108h, task 1) and input 3 (changes of level 1 / 0 post event 1Dh and show / stop the rate
 *    message and the idle prompts) in place of the 2.11 event 19Ah/1Ch/1Dh chain; posts the stats block
 *    through stats_block_commit_to_backup without the call-request flag test.
 *  event_flag_update: set == 1 selects the set path (2.11 set != 0); the 198h clear path is unchanged.
 *  event_flag_set_counted: the in-service ignore list holds only 16h and 94h (2.11 82h-86h, 8bh, a5h, 16h, 94h);
 *    the event slot array is at ring_big_buf + 98h, 8 entries of 0Bh bytes.
 *  event_flag_clear, ncc_status_flags_merge, rtc_time_sync_apply: 2.11 source, operands only.
 */
#include "TYPES.H"
#include "TMRSLOT.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct ncc_qslot;
struct ncc_queue_desc;

#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCQDESC.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXDEV.H"
#include "CALACCT.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "KUTIL.H"
#include "OPCBUF.H"
#include "PERTXQ.H"
#include "RNGREC.H"
#include "STABLOCK.H"
#include "CRFMENU.H"
#include "NCCSESS.H"
#include "CALCLIDX.H"
#include "KIPC.H"
#include "UIDISP.H"
#include "RATMSG.H"
#include "RTCCAL.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
union index_image_hdr_u_v { uint16_t w; uint8_t *p; };
#define index_image_hdr (*(union index_image_hdr_u_v *)&index_image_hdr)   /* index_image_hdr: this module's view of the cell */
/* prototypes from CALCLIDX.H, CRFMENU.H, KIPC.H, RTCCAL.H, TMRSLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */

#include <STRING.H>

struct ptab;

struct index_class_rec {   /* 0x3b-byte per-call-class record of the index image (image +0e); only e31 is used here */
    uint8_t pad[0x31];
    uint16_t e31, e33;
    uint8_t pad2[0x3b - 0x35];
};
   /* e96a  sealed index image */



/* ---- functions this module calls ---- */

extern uint8_t rtc_datetime_to_epoch_alt2(uint8_t *key, uint32_t *out);

/* ---- functions defined in this module ---- */
void rtc_time_sync_apply(uint8_t *key, uint32_t *base);
void startup_alarm_tmr_rearm(void);
void startup_event_cnt_update(void);
void event_flag_update(uint16_t code, uint8_t set, uint8_t extra);
uint8_t event_flag_set_counted(uint16_t code, uint8_t flag);
void event_flag_clear(uint16_t code, uint8_t flag);
void ncc_status_flags_merge(const uint8_t *rec);

void rtc_time_sync_apply(uint8_t *key, uint32_t *base)
{
    uint32_t t;
    uint16_t f;

    rtc_datetime_to_epoch_alt2(key, &t);
    if ((int32_t)t >= 0x259e9d80L) {
        t -= *base;
        f = ui_cardslot_flags.w;
        clock_adjust_and_reschedule(&t, 0);
        if (!((uint8_t)f & 1))
            task_signal(TASK_STARTUP, 0x10);
        else
            startup_alarm_tmr_rearm();
    }
}

void startup_alarm_tmr_rearm(void)
{
    uint32_t deadline;
    ring_flags.b.lo |= 0x80;
    if (route_entry_pool.f.a80d_deadline[0] != 0 && (timer_event_flags & 0x80) == 0) {
        rtc_datetime_to_epoch(route_entry_pool.f.a80d_deadline, &deadline);
        if ((int32_t)dl_schedule_timer_arg.l <= (int32_t)deadline) {
            timer_slot_start(TASK_UPTIME, 8, 0, (uint16_t)&deadline, 0, 0);
            return;
        }
    }
    timer_cancel(TASK_UPTIME, 8, 0xc000);
}

void startup_event_cnt_update(void)
{
    uint8_t b;
    uint8_t s;
    if ((craft_session_active == 1 && (ring_flags.b.lo & 0x10)) || ui_dial_flag012_test()) {
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
            call_tick_1s_countdown();
            if (call_stats_record_ptr.p) {
                sched_locked_copy4_inc_u32(call_stats_record_ptr.p + 1 + 0x45, call_stats_record_ptr.p);
                if (call_state == 0x0d)
                    sched_locked_copy4_inc_u32(call_stats_record_ptr.p + 1 + 0x41, call_stats_record_ptr.p);
            }
            if (index_image_hdr.p && call_state == 0x0d) {
                call_class_idx_get(&b);
                sched_locked_copy4_inc_u32((uint8_t *)&((struct index_class_rec *)(index_image_hdr.p + 1 + 0x0d))[b].e31,
                                           index_image_hdr.p);
            }
        }
    }
    if (ring_flags.b.craft_error_flags & 1) {
        event_flag_update(0x198, hw_input_sense(0), 0);
        event_flag_update(0x19a, hw_input_sense(1), 0);
        s = hw_input_sense(2);
        if (timer_hw_input_sense_level != s) {
            timer_hw_input_sense_level = s;
            if (timer_hw_input_sense_level == 1) {
                timer_slot_start(TASK_UPTIME, 2, 0x108, hw_input2_timer_ticks, 0, 0);
            } else {
                timer_cancel(TASK_UPTIME, 2, 0xc000);
                event_flag_update(0x1c, 0, 0);
                if (hw_input_sense(3) == 1)
                    event_flag_update(0x1d, 1, 0);
            }
        }
        s = hw_input_sense(3);
        if (hw_input3_sense_level != s) {
            hw_input3_sense_level = s;
            if (hw_input3_sense_level == 1) {
                if (timer_hw_input_sense_level == 0)
                    event_flag_update(0x1d, 1, 0);
                if (hw_input_cfg_c6de & 1 && call_state == 0 && !(ui_cardslot_flags.b.lo & 8) && !ui_dial_flag012_test()) {
                    rate_msg_stop();
                    ui_secondary_slot_show(0x71, 0, 0x17);
                }
                stats_block_commit_to_backup();
            } else {
                event_flag_update(0x1d, 0, 0);
                if (hw_input_cfg_c6de & 1 && call_state == 0 && !(ui_cardslot_flags.b.lo & 8) && !ui_dial_flag012_test()) {
                    ui_primary_slot_show();
                    if (rate_msg_option_flags & 1 && ui_language == (ui_screen_cfg_flags & 1) && !(svc_terminal_status & 0x40))
                        rate_msg_start(1);
                }
            }
        }
    }
}

void event_flag_update(uint16_t code, uint8_t set, uint8_t extra)
{
    uint8_t idx;
    uint8_t mask;
    uint8_t bi;
    uint8_t *p;

    if (code == 99) {
        event_flag_set_counted(code, 0);
        return;
    }
    idx = (uint8_t)(code & 0x7f);
    if (idx > 0x27) {
        error_report(0x2030);                     /* error_report, returns */
        return;
    }
    bi   = (uint8_t)((idx & 0x7f) >> 3);
    mask = (uint8_t)(1u << (idx & 7));
    p    = ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base + bi);

    if (set != 1) {
        if (code == 0x198) {
            if (extra == 0) {
                if ((*p & mask) == 0) return;
                *p &= (uint8_t)~mask;
                if ((unsigned)ring_flags.b.craft_error_flags & 0x80)
                    return;
                ring_flags.b.craft_error_flags = (uint8_t)((unsigned)ring_flags.b.craft_error_flags | 0x80);
                timer_slot_start(TASK_UPTIME, 4, 0x0108, 0x0258, 0, 0);
                line_event_menu_notify(0);
                event_flag_clear(code, 0);
                return;
            }
            /* extra != 0: fall to the common clear below */
        } else if ((*p & mask) == 0) {
            return;
        }
        event_flag_clear(code, 1);
    } else {
        if (*p & mask) return;
        if (code == 0x198) {
            timer_cancel(TASK_UPTIME, 4, 0xc000);
            ring_flags.b.craft_error_flags = (uint8_t)((unsigned)ring_flags.b.craft_error_flags & 0xff7f);
            line_event_menu_notify(1);
        }
        event_flag_set_counted(code, 0);
    }
}

uint8_t event_flag_set_counted(uint16_t code, uint8_t flag)
{
    uint8_t bi;
    uint8_t mask;
    struct evrec *q;
    uint8_t idx;
    uint8_t *p;
    uint8_t old;
    uint16_t w;
    idx = (uint8_t)(code & 0x7f);
    if (code != 0x63) {
        p = cfg_ram_block + idx;
        if (*p != 0xff)
            *p = *p + 1;
        bi = (code & 0x7f) >> 3;
        mask = 1 << (code & 7);
        p = (uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base + bi;
        old = *p;
        *p = *p | mask;
        if (code == 0x101)
            ncc_dla_state_flags.b.lo &= 0xfe;
        if (ui_cardslot_flags.b.lo & 8) {
            if (code == 0x16 || code == 0x94) {
                ;
            } else {
                if (code == 0x101) {
                    if (!(old & mask))
                        task_signal(TASK_MENU, 0x10);
                }
                return 3;
            }
        } else if (!flag)
            stat_flags_update_by_op(1, code);
        p = (uint8_t *)&boot_state_tab_master.ev_latched + bi;
        if (*p & mask) {
            if (code != 8) {
                p = (uint8_t *)&boot_state_tab_copy_b.ev_pend_c + bi;
                if (*p & mask) {
                    *p &= (uint8_t)~mask;
                    p = (uint8_t *)&boot_state_tab_master.ev_latched + bi;
                } else
                    return 2;
            }
        }
        *p = *p | mask;
    }
    for (q = (struct evrec *)&ring_big_buf[0x98]; q < (struct evrec *)&ring_big_buf[0x98] + 8; q = q + 1) {
        if (q->f & 0x80) {
            if (q->b[7] == idx)
                return 1;
        }
    }
    if (code & 0x80)
        ui_cardslot_flags.b.ncc_call_req_flags |= 1;
    if (code & 0x100)
        ui_cardslot_flags.b.ncc_call_req_flags |= 2;
    if (!(code & 0x200) && !(ncc_dla_state_flags.b.lo & 0x20) && code != 0x16 && !(ui_cardslot_flags.b.lo & 8)) {
        w = 0x800;
        if (code == 0x94) {
            w |= 0x1000;
            craft_status_bytes.f.craft_status_flags_9843 |= 4;
        }
        task_signal(TASK_DLA, w);
    }
    if (!(q = (struct evrec *)ncc_queue_find_free_slot(&ncc_alarm_queue.d))) {
        if (!(ring_flags.b.craft_error_flags & 0x20))
            error_report(0x303a);
        return 4;
    }
    q->b[7] = idx;
    memcpy(q->b + 1, rtc_date_time_bytes.raw, 6);
    ncc_queue_slot_finalize(&ncc_alarm_queue.d, (struct ncc_qslot *)q, 0);
    return 0;
}

void event_flag_clear(uint16_t code, uint8_t flag)
{
    uint8_t bi;
    uint8_t mask;
    uint8_t *p;
    uint8_t old;
    mask = (uint8_t)(1u << (code & 7));
    bi   = (uint8_t)((code & 0x7f) >> 3);
    p    = ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base + bi);
    old = *p;
    *p &= (uint8_t)~mask;

    if (code == 0x101)
        ncc_dla_state_flags.b.lo |= 1;

    if (code == 0x198) {
        if (flag == 0) {
            if (((uint8_t)ui_cardslot_flags.w & 8) == 0) {
                stat_flags_update_by_op(2, code);
                svc_fault_clear_due = 0;
            }
            return;
        }
        /* flag != 0: fall through to the report-array update */
    } else if (((uint8_t)ui_cardslot_flags.w & 8) == 0) {
        stat_flags_update_by_op(2, code);
    } else if (code == 0x101 && (old & mask)) {
        task_signal(TASK_MENU, 0x20);
    }

    p = ((uint8_t *)&boot_state_tab_copy_c.ev_reported + bi);
    if ((*p & mask) == 0) {
        p = ((uint8_t *)&boot_state_tab_copy_b.ev_pend_c + bi);
        *p |= mask;
    } else {
        *p &= (uint8_t)~mask;
        p = ((uint8_t *)&boot_state_tab_master.ev_latched + bi);
        *p &= (uint8_t)~mask;
    }
}

void ncc_status_flags_merge(const uint8_t *rec)
{
    uint8_t *pr;
    const uint8_t *rp;
    uint8_t *pe;
    uint8_t *la;

    ((uint8_t *)&boot_state_tab_master.ev_latched)[1] &= 0xfe;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[1] &= 0xfe;      /* b4d8 / b4c2 bit0 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xbf;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xbf;      /* b4d9 / b4c3 bit6 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xfe;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xfe;      /*             bit0 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xfd;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xfd;      /*             bit1 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xfb;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xfb;      /*             bit2 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[2] &= 0xf7;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2] &= 0xf7;      /*             bit3 */
    ((uint8_t *)&boot_state_tab_master.ev_latched)[4] &= 0xfb;  ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[4] &= 0xfb;      /* b4db / b4c5 bit2 */

    la = ((uint8_t *)&boot_state_tab_master.ev_latched + 0);
    pr = ((uint8_t *)&boot_state_tab_copy_c.ev_reported + 0);
    pe = ((uint8_t *)&boot_state_tab_copy_b.ev_pend_c + 0);
    rp = rec + 6;
    for (; pr < ((uint8_t *)&boot_state_tab_copy_c.ev_reported + 5); la++, pr++, pe++, rp++) {
        *pr |= *rp;
        if (*pe) {
            uint8_t t = *pr & *pe;
            *pe &= (uint8_t)~t;
            *pr &= (uint8_t)~t;
            *la &= (uint8_t)~t;
        }
    }
    ((uint8_t *)&boot_state_tab_copy_c.ev_reported)[1] &= 0xfe;   /* b4cd */
    ((uint8_t *)&boot_state_tab_copy_c.ev_reported)[2] &= 0xbf;   /* b4ce */
    ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base)[2]   &= 0xbf;   /* b4c3 */
}
