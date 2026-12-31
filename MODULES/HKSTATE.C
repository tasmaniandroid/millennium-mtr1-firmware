/* HKSTATE.C -- MTR1 (PBAXS05) window 9, 5000h-57C4h: startup / boot state handler (task 3): reset-cause folding,
 * power-on restart path (event 80h), restart/commit path, saved-record validation (cdr call record, call statistics,
 * index image, startup record), boot-stage gates and the go-live sequence.
 * 1 C function.  2.11 counterpart: HKSTATE.C startup_state_handler; the hook-count helpers of the 2.11 module
 * (hook_boot_stage_dispatch, hook_boot_stage_clr_check, hook_count_match_event_flag, hook_count_compare,
 * hook_count_done_reset_cfg) are not in this module.
 */
#include "TYPES.H"
#include "DT6.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void io_shadow_update(uint8_t idx, uint8_t mask, uint8_t set);
extern void eeprom_read_words(uint8_t *dst, uint8_t nbytes);

/* the MTR1 terminal-status cell 8C7Eh (2.11 terminal_status): the plain name is booked for the validator
   status cell 8008h elsewhere in the tree */

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "CFGTYPE.H"
#include "CDRRECT.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CDRSUM.H"
#include "CFGDEF.H"
#include "CFGPOLL.H"
#include "CFGSEL.H"
#include "DIASTR.H"
#include "EVTFLAG.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "KUTIL.H"
#include "PERLINK.H"
#include "PERTXQ.H"
#include "RNGREC.H"
#include "STABLOCK.H"
#include "TMRSLOT.H"
#include "VFDDRV.H"
#include "NCCQDESC.H"
#include "NCCSESS.H"
#include "HWBOOT.H"
#include "RTCCAL.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
struct index_image_s_v {                /* E974  0x2d2 bytes */
    uint8_t cksum;                           /* +0  sum8 of the 0x2d1 bytes that follow */
    uint8_t tag;                             /* +1  '9' */
    uint8_t rest[0x2d0];
};
#define index_image (*(struct index_image_s_v *)&index_image)   /* index_image: this module's view of the cell */
union index_image_hdr_u_v { uint16_t w; uint8_t *p; };
#define index_image_hdr (*(union index_image_hdr_u_v *)&index_image_hdr)   /* index_image_hdr: this module's view of the cell */
/* prototypes from HWBOOT.H, which this module does not include (it declares some of their functions with the
   shape its ROM code was compiled against) */
extern void boot_nvram_restore_q_init(uint8_t warm);
extern void stat_flags_update_by_op(uint8_t op, uint16_t val);
extern uint8_t hw_input_sense(uint8_t sel);

#include <STRING.H>   /* memcpy: library call */

/* ---- RAM this module uses (MTR1 layout) ---- */
extern struct cfg_ee_blk_s {                 /* 8BFB  EEPROM-backed provisioning block (0x2C bytes) */
    uint16_t magic;                          /* +00  A5C4h */
    uint8_t body[0x28];
    uint16_t sig1;                           /* +2A  5A3Bh */
} cfg_ee_base;
   /* E96A  sealed index image */


/* ---- functions this module calls (same bank, direct calls) ---- */
extern uint8_t get_install_mode(void);

/* ---- functions defined in this module ---- */
uint16_t startup_state_handler(void);

uint16_t startup_state_handler(void)
{
    uint16_t nibval;            /* ix-2:ix-1 (startup delay in timer ticks) */
    uint8_t i;                  /* ix-3 */
    uint8_t chk;                /* ix-4 (check verdict / record checksum) */
    uint8_t isum;               /* ix-5 (index image checksum) */
    uint16_t status;            /* ix-7:ix-6 (task 8 signal word) */

    event_grp23.b.queue_events |= (event_grp0.b.ctl_events & 1);   /* fold "pending bit0" into cause bits */
    boot_stage_flags |= event_grp23.b.queue_events;

    /* -- A) power-on restart request (event 80h) -- */
    if (event_grp0.b.ctl_events == 0x80) {
        ring_flags.b.lo |= 8;
        if ((chk = term_state_check_flags()) != 0)
            term_state_reset_all();
        else {
            for (i = 0; i < 8; i++) {
                if ((craft_status_bytes.raw[i] &= 0x7f) != 0)
                    ui_cardslot_flags.b.ncc_call_req_flags |= 4;
            }
        }
        if (terminal_cond == 5 || (svc_terminal_status & 0x80)) {
            svc_terminal_status |= 0x80;
            if ((ui_cardslot_flags.b.lo & 0x40) && !(term_fault_word_b.b.craft_change_flags & 8)) {
                term_aux_word_8679 = 0;
                task_signal(TASK_CFG_WRITE, 0x800);              /* raw task 4 */
            }
            return 0;
        }
        if (ui_cardslot_flags.b.lo & 0x10) {
            term_fault_word_b.b.lo |= 2;
            ui_cardslot_flags.b.ncc_call_req_flags |= 0x14;
            craft_status_bytes.raw[4] |= 8;
        }
        if (terminal_cond >= 6)
            ui_cardslot_flags.b.ncc_call_req_flags |= 0x10;
        ui_cardslot_flags.w &= 0xff6f;
        if (!(term_fault_word_b.b.craft_change_flags & 8)) {
            if (ui_cardslot_flags.b.lo & 0x40)
                task_signal(TASK_CFG_WRITE, 0x8000);
            else
                eeprom_read_words((uint8_t *)&cfg_ee_base, 0x2c);
            if (cfg_ee_base.magic != 0xa5c4 || cfg_ee_base.sig1 != 0x5a3b
                || (config_image.sig2 != 0x1f2e && config_image.sig2 != 0)) {
                memcpy(&cfg_ee_base, cfg_ee_default, 0x2c);
                task_signal(TASK_CFG_WRITE, 0x8000);
            }
        } else {
            if (install_flags_cur > 2)
                install_flags_cur = 0;
        }
        if (ui_language > 2)
            ui_language = install_flags_cur & 1;
        if (chk)
            ui_screen_cfg_flags = install_flags_cur & 1;
        ring_flags.b.lo |= 2;
        if (config_image.sig2 != 0x1f2e) {
            term_fault_word_b.b.craft_change_flags |= 4;
            ui_cardslot_flags.b.ncc_call_req_flags |= 0x10;
        } else
            term_fault_word_b.b.craft_change_flags &= 0xfb;
        io_shadow_update(0, 0x7f, 1);
        io_shadow_update(1, 0xef, 1);
        io_shadow_update(2, 0x00, 1);
        io_shadow_update(3, 0x37, 1);
        io_shadow_update(4, 0xf8, 1);
        io_shadow_tab[3][7] |= 1;
        io_shadow_tab[1][7] |= 1;
        rtc_epoch_convert_status = rtc_epoch_to_datetime(&dl_schedule_timer_arg.l, &rtc_date_time_bytes.dt);
        if (ui_cardslot_flags.b.lo & 8) {
            craft_op_answer_flags.b.lo |= 0x20;
            ui_cardslot_flags.b.ncc_call_req_flags |= 0x10;
        }
        if (hw_input_sense(0))
            ui_cardslot_flags.b.lo |= 8;
        if (!(ui_cardslot_flags.b.lo & 8))
            ncc_dla_state_flags.b.craft_call_mode_flags |= 0x40;
        task_set_flags_cur(1, 0x320);
        return 0;
    }
    /* -- B) restart/commit branch -- */
    else if ((event_grp23.b.queue_events & 4) && (svc_terminal_status & 0x80)) {
        ui_language = 0;
        ui_screen_cfg_flags = 0;
        task_swap_byte1(TASK_STARTUP, 0);
        ring_flags.b.craft_error_flags |= 1;
        stat_flags_update_by_op(0x3f, 0);
        if (ui_cardslot_flags.b.lo & 0x80) {
            ncc_dla_state_flags.b.craft_call_mode_flags |= 0x40;
            task_signal(TASK_DLA, 0x800);
        }
        ui_cardslot_flags.w &= 0xf728;
        return 0;
    }
    /* -- C) boot sequence -- */
    else {
        if (svc_terminal_status & 0x80)           /* fault 23 (RAM defective) latched -> return 0 */
            return 0;
        {
            /* C1: cause classification (hard-restart emitted before warm) */
            if (event_grp23.b.queue_events & 2) {
                task_clear_flags(TASK_STARTUP, 1);
                periph_txq_put_char(0x3d);
                ring_flags.b.craft_error_flags |= 8;
                ncc_dla_state_flags.b.lo |= 1;
                boot_stage_flags |= BSF_RESET_HANDLED;
            } else if (event_grp23.b.queue_events & 1) {
                ui_cardslot_flags.b.lo &= 0xfe;
                startup_state_flags = 1;
                timer_now_adjust.l = 0;
                pm_864a.w = 0;
                boot_stage_flags |= BSF_RESET_HANDLED;
            }

            /* C2: events&3 -> validate saved RAM records, then derive status */
            if ((event_grp23.b.queue_events & 3) != 0) {
                /* record @b2d8: payload b3cd len 0x3a, tag '5' */
                chk = sum8_buf((cdr_call_record_buf.raw + 1), 0x3a);
                if (call_rec_ptr_e972.p != cdr_call_record_buf.raw || call_rec_ptr_e972.p[0] != chk || cdr_call_record_buf.raw[1] != '5')
                    call_rec_ptr_e972.p = 0;
                /* record @b2d4: payload b340 len 0x51, tag '8' */
                chk = sum8_buf((call_stats_record_buf.raw + 1), 0x51);
                if (call_stats_record_ptr.p != call_stats_record_buf.raw || call_stats_record_buf.raw[1] != '8' || call_stats_record_buf.raw[0] != chk)
                    call_stats_record_ptr.p = 0;
                /* index image @e96a: payload e975 len 0x2d1, tag '9' */
                isum = sum8_buf(&index_image.tag, 0x2d1);
                if (index_image_hdr.p != &index_image.cksum || index_image.tag != '9' || index_image.cksum != isum)
                    index_image_hdr.p = 0;

                if (call_stats_record_ptr.p == 0 && (ui_cardslot_flags.b.lo & 2))
                    config_blk_b340_init_cksum();
                ui_cardslot_flags.b.lo &= 0xfd;

                /* record @b2d2: payload b2dc len 0x63, tag '%' */
                chk = sum8_buf(&startup_rec_b2db_buf[1], 0x63);
                if (rec_b2d2_hdr.p != startup_rec_b2db_buf || startup_rec_b2db_buf[1] != '%' || startup_rec_b2db_buf[0] != chk)
                    rec_b2d2_hdr.p = 0;
                else if (rec_b2d2_hdr.p == 0 && (ui_cardslot_flags.b.lo & 4))
                    config_blk_b2dc_init_cksum();
                ui_cardslot_flags.b.lo &= 0xfb;

                if (craft_session_active == 0)
                    ui_language = install_flags_cur & 1;

                if (startup_state_flags & 1)
                    ui_cardslot_flags.b.lo &= 0xfe;

                if (ui_cardslot_flags.b.lo & 1) {
                    boot_stage_flags |= 0x10;
                    ring_flags.b.craft_error_flags |= 0x40;
                } else {
                    nvram_time_window_ref.l = *(unsigned long *)0x0023;   /* 4-byte copy from the ROM long at 0023 */
                }

                /* report the stored record */
                if (call_rec_ptr_e972.p != 0) {
                    sched_locked_delta_update((call_rec_ptr_e972.p + 1) + 0x33, call_rec_ptr_e972.p, (call_rec_ptr_e972.p + 1)[0x33] | 0x80);
                    ncc_dla_state_flags.b.lo |= 2;
                } else {
                    if ((event_grp23.b.queue_events & 1) == 0) {
                        sched_timer_snapshot_setup(call_stats_record_buf.f.sched_snapshot_record_buf, pm_864a.w);
                        periph_txq_put_char(0x35);
                    }
                }
            }

            /* C3: event_grp23 bit2 -> craft_error_flags bit2 */
            if (event_grp23.b.queue_events & 4)
                ring_flags.b.craft_error_flags |= 4;

            /* C4 gate 1 */
            if ((boot_stage_flags & 0x4a) == 0x0a) {
                boot_stage_flags |= 0x40;
                periph_txq_put_char(0x34);
            }
            /* C4 gate 2: go-live -> derive a status word, then service it */
            if ((boot_stage_flags & 0xac) == 0x8c) {
                boot_stage_flags |= 0x20;
                ring_flags.w |= 0x0130;
                cdr_summary_tmr_select();
                call_event_hold_flag = 0;
                status = 0;
                if (stats_block_dirty_flags & 1)
                    stats_block_commit_to_backup();
                if (stats_block_dirty_flags & 4)
                    status |= 0x80;
                stats_alarm_leds_update();
                if (get_install_mode() == 2 || get_install_mode() == 3) {
                    task_flags_mask_sig_wrap(TASK_PERIPH_POLL);
                    if (ui_cardslot_flags.b.ncc_call_req_flags & 0x40) {
                        periph_phase_request_push(0x0b);
                        ncc_busy_flag_8bf7 = 0;
                        ncc_call_event_counter = 0;
                        ncc_tx_suppress_flag = 0;
                        ncc_call_req_active_flag = 0;
                    }
                    periph_cmd_start_by_bits(2);
                }
                if (config_image.startup_select_char) {
                    vfd_put_char(0x1a);
                    vfd_put_char(config_image.startup_select_char);
                }
                vfd_ctrl_cmd(0x14, 0);
                if (boot_stage_flags & 1)
                    event_flag_set_counted(0x101, 0);
                else if (!(ui_cardslot_flags.b.lo & 8))
                    periph_rx_frame_handle(2);
                if      (terminal_cond == 8)   terminal_cond_msg_id = 0x182b;
                else if (terminal_cond == 7)   terminal_cond_msg_id = 0x182a;
                else if (terminal_cond == 0xb) terminal_cond_msg_id = 0x1829;
                else if (terminal_cond != 0xa) terminal_cond_msg_id = 0;
                if (terminal_cond_msg_id)
                    error_report(terminal_cond_msg_id);
                if (ui_cardslot_flags.b.ncc_call_req_flags & 8) {
                    event_flag_set_counted(0x16, 0);
                    ui_cardslot_flags.b.ncc_call_req_flags &= 0xf7;
                }
                if (ui_cardslot_flags.b.ncc_call_req_flags & 4)
                    status = 0x1000;
                if (ncc_queue_pending(&ncc_alarm_queue.d, 0))
                    status |= 0x2800;
                if (ncc_queue_pending(&ncc_maint_queue.d, 0))
                    status |= 0x40;
                stat_flags_update_by_op(0x3f, 0);
                if (status) goto L5752;
                if ((svc_terminal_status & 0xe0) && !(ui_cardslot_flags.b.lo & 8)) {
                    event_flag_set_counted(8, 0);
                    status = 0x2800;
                    goto L5752;
                }
                if (ui_cardslot_flags.b.lo & 1)
                    goto L5752;
                if (!(boot_stage_flags & 1)) {
                    nibval = (uint16_t)((((config_image.startup_delay_bcd & 0xf0) >> 4) * 10
                             + (config_image.startup_delay_bcd & 0x0f)) * 0x24);
                    timer_slot_start(TASK_DLA, 0x2000, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, nibval, 0, 0);
                }
              L5752:
                if (status) task_signal(TASK_DLA, status);
                if (ui_cardslot_flags.b.lo & 8)
                    task_signal(TASK_MENU, 0x80);
                else
                    craft_menu_state = 0;
            }
            /* C5 service gate: not-ready -> return 0, else service */
            if ((boot_stage_flags & 0x3c) != 0x3c)
                return 0;
            periph_phase_request_push(0x0a);
            startup_alarm_tmr_rearm();
            boot_nvram_restore_q_init(1);
            ring_flags.b.lo |= 0x40;
            task_swap_byte1(TASK_STARTUP, 0);
        }
    }
    return 0;
}
