/* PRVTAB.C -- Provisioning table load/audit/verify and VFD bring-up step.
 * Same functions as FW 2.11 PRVTAB.C; the audit step has 23 states (2.11: 28, no ring flushes, no cmd-table scan),
 * the table load has the opcode buffer helpers inlined (2.11 calls opcode_*) and walks table A only.
 * 7 C function(s).
 */

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct NccQueue;
struct ncc_queue_desc;
struct ring;
extern uint8_t coin_enable_table_send_next();
extern void periph_rx_frame_handle();
extern void stats_alarm_leds_update(void);
extern void stats_record_clear_and_seal(void);
extern void  stats_report_block_rebuild();   /* K&R: this module's ROM code passes default-promoted arguments */

#include "TCB.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCQDESC.H"
#include "NCCPROV.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "BUFRING.H"
#include "CMDTAB.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "KIPC.H"
#include "KSCHED.H"
#include "KTIME.H"
#include "KUTIL.H"
#include "PERLINK.H"
#include "PERTXQ.H"
#include "PRVTAB.H"
#include "RNGREC.H"
#include "SIONCC1.H"
#include "UITASK.H"
#include "VFDDRV.H"
#include "NCCSESS.H"
#include "CDRSUM.H"

#include <STRING.H>

/* the software timer table of this firmware (2.11: ba09h-baeah) */
#undef TIMER_TABLE_BASE
#undef TIMER_TABLE_END
#define TIMER_TABLE_BASE   0xf464
#define TIMER_TABLE_END    0xf545



/* provisioning table record (10 B, resident CONST 3341h-3585h): class, size of the RAM image, RAM image address,
   length of the default data (0 = fill by class), address of the default data */
struct prov_rec { uint8_t op; uint8_t pad; uint16_t size; uint16_t dst; uint16_t len; uint16_t src; };

/* ---- cells ---- */


/* ---- functions defined in this module ---- */
int16_t ram_table_audit_step(void);
void ncc_slot_table_reinit_mismatch(uint8_t mode);
uint8_t verify_sum8_record(struct sum8_rec *rec, uint16_t len);
uint8_t provision_table_load(struct prov_rec *rec, uint8_t mode);
void provision_tables_load_all(void);
void error_report_gated(uint16_t code);
void vfd_bringup_step(uint8_t arg);

int16_t ram_table_audit_step(void)
{
    int16_t X;
    uint8_t *q;
    uint8_t *r;
    uint8_t *s;
    struct trec *t;
    uint16_t v;
    uint8_t b1;
    uint8_t b2;
    uint16_t w;
    if ((ring_flags.b.lo & 0x20) && !(ring_flags.b.craft_error_flags & 0x10))
        X = 0;
    else
        X = 0x40;
    if (event_grp0.b.ctl_events)
        vfd_bringup_step(event_grp0.b.ctl_events);
    if (vfd_bringup_stage == 0 && X != 0) {
        vfd_bringup_step(0);
        ncc_slot_table_reinit_mismatch(0);
        memset(cdr_list_ring.raw, 0, 0xa8);
        b1 = 0;
        q = cdr_list_ring.raw;
        r = ncc_audit_default_rows;
        while (b1 < 7) {
            memcpy(q, r, 9);
            ((struct rent *)q)->idx = b1;
            *(uint16_t *)(q + 0x16) = tbl_entry_find_by_key(*r);
            b1++;
            q += 0x18;
            r += 9;
        }
        if (ui_cardslot_flags.b.ncc_call_req_flags & 0x40)
            ncc_queue_reset(&ncc_alarm_queue.f);
    }
    if (svc_terminal_status & 0x80)
        return 0;
    if (X == 0) {
        if (ui_cardslot_flags.b.lo & 8)
            return X;
        sram_integrity_chk_repair(0);
    } else if (ring_flags.b.craft_error_flags & 0x10) {
        if ((v = sram_integrity_chk_repair(1))) {
            error_report_gated(v);
            return 0;
        }
    }
    switch (craft_error_count_clear) {
    case 0:
        ncc_rec_tab_a_cursor = 0;
        if (X)
            craft_error_count_clear = 5;
    case 1: case 2: case 3: case 4: case 5:
        if (X)
            break;
        q = (uint8_t *)(cdr_list_ring.raw + (uint16_t)craft_error_count_clear * 0x18);
        ncc_queue_rebuild_pointers((struct ncc_queue_desc *)q);
        w = 0;
        switch (craft_error_count_clear) {
        case 0:
            if (ui_cardslot_flags.b.lo & 0x20)
                w = route_entry_pool.raw[631];
            else
                w = route_entry_pool.raw[601];
            break;
        case 1:
            w = route_entry_pool.raw[621];
            break;
        case 2:
            w = route_entry_pool.raw[703];
            break;
        }
        if (w) {
            if (!(*(int16_t *)(q + 0x0a) < (int16_t)w)) {
                if (!(ncc_dla_state_flags.b.lo & 0x80))
                    task_signal(TASK_DLA, 0x10);
            }
        }
        break;
    case 6: case 7: case 8: case 9: case 10: case 11: case 12:
        b1 = 0;
        b2 = 0;
        q = (uint8_t *)(cdr_list_ring.raw + (uint16_t)(uint8_t)(craft_error_count_clear - 6) * 0x18);
        if (!(ncc_rec_tab_a_cursor++))
            audit_rec_cursor = *(struct rent **)(q + 5);
        if (audit_rec_cursor->idx & 0x80) {
            if (crc16_table_calc(*(uint16_t *)(q + 3) - 3, audit_rec_cursor->data, &v)) {
                error_report_gated(0x0d97);
                return 0;
            }
            if (v != audit_rec_cursor->crc || !tbl_entry_find_by_key(**(uint8_t **)(q + 0x16))) {
                b2 = 1;
                if (ring_flags.b.lo & 0x20) {
                    b1 = 1;
                    error_report_gated(((uint16_t *)0x1249)[(uint8_t)(craft_error_count_clear - 6)]);
                }
            } else {
                if (!(ring_flags.b.lo & 0x20))
                    audit_rec_cursor->idx = 0x80;
            }
        } else
            b2 = 1;
        if (b2) {
            audit_rec_cursor->idx = 0;
            audit_rec_cursor->crc = 0;
            if (audit_rec_cursor->crc != 0 || audit_rec_cursor->idx != 0) {
                error_report_gated(0x0d97);
                return 0;
            }
        }
        audit_rec_cursor = (struct rent *)((uint8_t *)audit_rec_cursor + *(uint16_t *)(q + 3));
        if (*(uint16_t *)(q + 7) == (uint16_t)audit_rec_cursor)
            ncc_rec_tab_a_cursor = 0;
        if (b1 || !ncc_rec_tab_a_cursor) {
            q[9] = 2 - b1;
            ncc_queue_rebuild_pointers((struct ncc_queue_desc *)q);
        }
        if (!ncc_rec_tab_a_cursor)
            break;
        return X;
    case 13:
        for (t = (struct trec *)TIMER_TABLE_BASE; t < (struct trec *)TIMER_TABLE_END; t++) {
            b2 = 0;
            if (t->flags & TE_IN_USE) {
                b1 = sum8_buf(t->d, 0x0d);
                if (b1 != t->sum || !task_id_valid(t->d[0]) || t->l7 < 0x259e9d80L) {
                    b2 = 1;
                    if (ring_flags.b.lo & 0x20)
                        error_report_gated(0x8213);
                } else {
                    if (!(ring_flags.b.lo & 0x20)) {
                        if (t->flags & 8)
                            b2 = 1;
                        else
                            t->flags &= 0xbf;
                    }
                }
            } else
                b2 = 1;
            if (b2) {
                t->flags = 0;
                t->sum = 0;
                if (t->sum != 0 || t->flags != 0) {
                    error_report_gated(0x0d97);
                    return 0;
                }
            }
        }
        break;
    case 14:
        if (!(ring_flags.b.lo & 0x20) && !(ui_cardslot_flags.b.ncc_call_req_flags & 0x10))
            break;
        s = (uint8_t *)((uint16_t)(ncc_rec_tab_a_cursor++) * 10 + NCC_REC_TAB_A_BYTES);
        if (s == (const uint8_t *)ncc_rec_tab_a_end_w) {
            if (provision_flags_sync(1)) {
                if (!X)
                    stat_flags_update_by_op(0, 0);
            }
            ncc_rec_tab_a_cursor = 0;
            break;
        } else {
            if (provision_table_load((struct prov_rec *)s, 1))
                X = 0;
            return X;
        }
    case 15:
        if (ncc_status_flags_b4d9 & 0x10) {
            if (cdr_list_ring.f.stored.s < cdr_list_ring.f.capacity.s) {   /* keep-cast: signed int16 compare */
                event_flag_clear(0x94, 0);
                break;
            }
        }
        if (ncc_status_flags_b4d9 & 0x10)
            break;
        if (cdr_list_ring.f.stored.u != cdr_list_ring.f.capacity.u)
            break;
        error_report(0x94);
        break;
    case 16:
        if (!verify_sum8_record((struct sum8_rec *)(uint8_t *)&provision_table_checksum, 0x3b))
            break;
        stats_report_block_rebuild((stats_block_dirty_flags & 2) ? (void *)&stats_block_tail_7b[3] : (void *)0);
        break;
    case 17:
        if (verify_sum8_record((struct sum8_rec *)stats_record_block.raw, 0x47))
            stats_record_clear_and_seal();
        if (X == 0)
            break;
        craft_error_count_clear = 0;
        if (!(ring_flags.b.lo & 0x20)) {
            ui_cardslot_flags.b.ncc_call_req_flags &= 0xef;
            task_signal(TASK_STARTUP, 8);
            task_swap_byte1(TASK_CFG_WRITE, 0x0f);
        } else {
            task_signal(TASK_MENU, 0x1000);
            ring_flags.b.craft_error_flags &= 0xef;
        }
        return 0;
    case 18:
        if (verify_sum8_record((struct sum8_rec *)call_rec_ptr_e972.p, 0x3a))
            error_report(0x1c3e);
        break;
    case 19:
        if (verify_sum8_record((struct sum8_rec *)call_stats_record_ptr.p, 0x51))
            call_stats_record_ptr.w = 0;
        if (verify_sum8_record((struct sum8_rec *)index_image_hdr.p, 0x2d1))
            index_image_hdr.w = 0;
        break;
    case 20:
        if (verify_sum8_record((struct sum8_rec *)rec_b2d2_hdr.p, 0x63))
            rec_b2d2_hdr.w = 0;
        break;
    case 21:
        if (ui_cardslot_flags.b.lo & 1)
            boot_nvram_restore_q_init(0);
        if ((term_fault_word_b.b.lo & 3) || (ncc_status_flags_b4d9 & 4)) {
            if (!(ncc_call_req_pend & 0x1000) && !(ncc_dla_state_flags.b.lo & 0x10)) {
                task_signal(TASK_DLA, 0x1000);
                craft_status_flags_9845 |= 4;
            }
        }
        stats_alarm_leds_update();
        break;
    case 22:
        ncc_slot_table_reinit_mismatch(1);
        break;
    default:
        craft_error_count_clear = 0;
        return X;
    }
    craft_error_count_clear++;
    return X;
}

void ncc_slot_table_reinit_mismatch(uint8_t mode)
{
    uint8_t i;
    for (i = 0; i < 0x18; i++) {
        if (cdr_summary_slot_crc(i) != *(uint16_t *)(ncc_slot_table + 15 * (uint16_t)i)) {
            memset((void *)(ncc_slot_table + 15 * (uint16_t)i), 0, 15);
            if (mode == 1)
                error_report(0x8213);
        }
    }
}

uint8_t verify_sum8_record(struct sum8_rec *rec, uint16_t len)
{
    uint8_t s;
    struct sum8_rec *q = rec;
    if (q) {
        s = sum8_buf(&q->flag, len);
        if (s != q->sum || q->flag == 0) {
            if (ring_flags.b.lo & 0x20) {
                q->sum = 0;
                if (q->sum)
                    error_report_gated(0x0d97);
                else
                    error_report_gated(0x8213);
            }
            return 1;
        }
    }
    return 0;
}

uint8_t provision_table_load(struct prov_rec *rec, uint8_t mode)
{
    uint8_t *x;
    uint8_t *y;
    uint16_t z;
    uint16_t len;
    uint16_t v;
    uint16_t src;
    uint8_t op;
    if (rec->src == 0)
        return 0;
    x = (uint8_t *)(rec->dst - 3);
    y = (uint8_t *)rec->dst;
    z = rec->size;
    op = rec->op;
    if (mode && *y) {
        if (crc16_table_calc(z, y, &v)) {
            error_report_gated(0x0d97);
            return 1;
        }
        if (v == *(uint16_t *)(x + 1))
            return 0;
    }
    src = rec->src;
    len = rec->len;
    if (len != 0) {
        memcpy(y, (void *)src, len);
        if (len != z)
            memset(len + y, 0, z - len);
    } else {
        if (op == 0x1b || op == 0x1c) {
            op = 0x20;
            len = prov_default_len_1b;
        } else if (op == 0x1d) {
            op = 0;
            len = prov_default_len_1d;
        } else if (op == 0x16) {
            op = 0;
            len = prov_default_len_16;
        }
        memset(y, op, z);
        *y = rec->op;
        memcpy(y + 1, (void *)src, len);
    }
    ((struct rent *)x)->idx = 0;
    switch (*y) {
    case 0x15:
        if (mode)
            memcpy(craft_tel_number_rec.raw, &cfg_tel_block, 0x11);
        break;
    case 0x1a:
        if (mode) {
            menu_gate_cfg_block_cmd = install_mode_cur;
            ui_screen_cfg_flags = install_flags_cur & 1;
        }
        provision_param_f92f = ledger_df24.b.lo;
        tone_param_f92e = ledger_df24.b.hi;
    case 0x37:
    case 0x3b:
        periph_rx_frame_handle(1);
        break;
    case 0x1f:
        if (mode) {
            memcpy(dial_prefix_block, cfg_dial_prefix, 8);
            call_dial_flags_c6da = cfg_dial_flags;
        }
        break;
    case 0x21:
        if (mode)
            ncc_speed_flag = cfg_ncc_speed;
        break;
    case 0x54:
        if (mode)
            memcpy(msg_record_bytes_a6a5, cfg_msg_record, 5);
        break;
    case 0x22:
        route_entry_pool.f.provision_cleared_a82f = 0;
        break;
    case 0x20:
        route_entry_pool.f.provision_cleared_a857 = 0;
        break;
    case 0x23:
        route_entry_pool.f.nvram_time_window_a815 = 0;
        break;
    case 0x32:
        coin_enable_table_send_next(1);
        break;
    }
    if (crc16_table_calc(z, y, (uint16_t *)(x + 1))) {
        error_report_gated(0x0d97);
        return 1;
    }
    if (mode) {
        if (ring_flags.b.lo & 0x20)
            error_report_gated(0x8212);
    }
    return 0;
}

void provision_tables_load_all(void)
{
    uint8_t *p;
    for (p = NCC_REC_TAB_A_BYTES; p < (const uint8_t *)ncc_rec_tab_a_end_w; p += 10) {
        if (provision_table_load((struct prov_rec *)p, 0))
            return;
        wdog_strobe();
    }
    provision_flags_sync(1);
}

void error_report_gated(uint16_t code)
{
    if ((ring_flags.b.craft_error_flags & 0x10) == 0) {
        error_report(code);
        return;
    }
    if (code == 0x0d97) {
        task_signal(TASK_MENU, 0x2000);
        ring_flags.b.craft_error_flags &= 0xef;
        craft_error_count_clear = 0;
    } else {
        (craft_op_answer_flags.b.craft_op_status_flags) |= 4;
    }
}

void vfd_bringup_step(uint8_t arg)
{
    uint8_t *p;
    if (arg == 0)
        arg = 1;
    if (arg & 1) {
        switch (vfd_bringup_stage) {
        case 1:
            irq_disable();
            eeprom_ctrl_shadow |= 0x10;
            io_port_store_byte(0x41, eeprom_ctrl_shadow);
            crit_exit_keep_ix();
        case 0:
            task_set_flags_cur(1, 5);
            break;
        case 2:
            irq_disable();
            eeprom_ctrl_shadow &= 0xef;
            io_port_store_byte(0x41, eeprom_ctrl_shadow);
            crit_exit_keep_ix();
            task_set_flags_cur(1, 0x0c);
            break;
        case 3:
            vfd_ctrl_cmd(0x14, 0);
            for (p = vfd_bringup_msg_a; p < vfd_bringup_msg_b; p++)
                vfd_put_char(*p);
            vfd_ctrl_cmd(0x14, 0);
            for (p = vfd_bringup_msg_b; p < vfd_bringup_msg_b + 7; p++)
                vfd_put_char(*p);
            irq_disable();
            ctrl42_out_shadow |= 0x20;
            io_port_store_byte(0x42, ctrl42_out_shadow);
            crit_exit_keep_ix();
            task_set_flags_cur(1, 5);
            break;
        case 4:
            task_signal(TASK_STARTUP, 4);
            vfd_ctrl_cmd(0x14, 0);
            break;
        }
        vfd_bringup_stage++;
    }
}
