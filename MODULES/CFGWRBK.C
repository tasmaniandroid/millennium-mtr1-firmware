/* CFGWRBK.C -- configuration write-back task: copies changed run-time variables into the configuration image and
 * writes the covering EEPROM words one at a time, verifying each by read-back.  No FW 2.11 counterpart (2.11 saves
 * the whole image in one go from config_save); the first block of the pending-event handling is the one of 2.11
 * ncc_call_req_finish.
 * 1 C function.
 */
#include "TYPES.H"
#include "CONST_TA.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "CFGTYPE.H"
#include "KERNEL.H"
#include "GLOBALS.H"

#include "CFGEEP.H"
#include "HWBOOT.H"
#include "KIPC.H"
#include "PERTXQ.H"
#include <STRING.H>   /* memcmp, memcpy: library calls */

/* ---- functions this module calls ---- */
extern void eeprom_read_words_rel_far(void *base, uint8_t off);   /* w11:74b9 */

/* write-back table entry (10 B, resident CONST 307Fh-30F6h, 12 entries): the event bits that select it, the byte
   count to copy, the count of EEPROM bytes to write, the image address of the field, the image copy and its
   run-time source */
/* struct cfg_wb_ent: CONST_TA.H (the table itself is in the resident CONST pool) */

/* ---- cells ---- */
extern uint8_t cfg_ee_base[];      /* 8BFB  base the table addresses are measured from (6 bytes below config_image) */

/* ---- functions defined in this module ---- */
uint16_t config_writeback_task(void);

uint16_t config_writeback_task(void)
{
    uint16_t ev;
    uint8_t buf[44];
    const struct cfg_wb_ent *p;

    ev = event_grp23.w;
    if (term_fault_word_b.b.craft_change_flags & 8)
        return 0;
    if (ev & 0xe0) {
        ncc_busy_flag_8bf7 = 0;
        ncc_call_event_counter = 0;
        ncc_tx_suppress_flag = 0;
        boot_state_tab_master.ev_latched.ncc_call_status_flags_b4db &= 0xf7;
        ncc_call_status_flags_b4c5 &= 0xf7;
        boot_state_tab_copy_b.ev_pend_c.ncc_call_status_flags_b4ba |= 8;
    }
    ui_cardslot_flags.b.lo |= 0x40;
    while (ev & 0x7fff) {
        p = cfg_wb_tab;
        while (p < cfg_wb_tab_end) {
            if ((ev & p->mask) == p->mask) {
                if (memcmp(p->img, p->src, p->len) != 0)
                    cfg_wb_pending |= p->mask;
                ev &= ~p->mask;
            }
            p++;
        }
    }
    if (event_grp0.b.ctl_events & 1) {
        eeprom_write_word(1, 0, 0);
        eeprom_read_words_rel_far(buf, cfg_wb_off);
        if (memcmp(cfg_ee_base + cfg_wb_off, buf + cfg_wb_off, 2) != 0) {
            error_report(0x15);
            ui_cardslot_flags.b.lo &= 0xbf;
            return 0;
        }
        cfg_wb_count -= 2;
        cfg_wb_off += 2;
    }
    if (event_grp0.b.ctl_events & 0x11) {
        if (cfg_wb_count) {
            eeprom_write_word(0, cfg_ee_base, cfg_wb_off);
            task_set_flags_cur(1, 2);
            return 0;
        }
    }
    if ((uint16_t)event_grp23.b.menu_event_flags & 0x80) {
        cfg_wb_off = 0;
        cfg_wb_count = 0x2c;
        task_signal_grp(TASK_CFG_WRITE, 0x10);   /* task 4: this task (id not in KERNEL.H) */
        return 0x40;
    }
    if (cfg_wb_pending) {
        p = cfg_wb_tab;
        while (p < cfg_wb_tab_end) {
            if ((cfg_wb_pending & p->mask) == p->mask) {
                cfg_wb_pending &= ~p->mask;
                cfg_wb_off = p->addr - cfg_ee_base;
                cfg_wb_count = p->count;
                memcpy(p->img, p->src, p->len);
                task_signal_grp(TASK_CFG_WRITE, 0x10);
                return 0x40;
            }
            p++;
        }
    }
    if (cfg_wb_pending == 0) {
        ui_cardslot_flags.b.lo &= 0xbf;
        if (config_image.sig2 == 0x1f2e)
            term_fault_word_b.b.craft_change_flags &= 0xfb;
        else
            term_fault_word_b.b.craft_change_flags |= 4;
        stat_flags_update_by_op(0, 0);
        return 0;
    }
    return 0x40;
}
