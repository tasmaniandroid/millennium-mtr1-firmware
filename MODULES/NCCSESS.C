/* NCCSESS.C -- NCC session task (MTR1 PBAXS05, window 3 5000h-69B7h): tx record build, record append, provisioning
 * table write, link events, the NCC slot queues (alloc/ack/find/finalize/crc/reset/rebuild/pending) and the
 * index-image record append.  Built from the 2.11 NCCSESS module; MTR1 differences are noted per function.
 * 23 C function(s).
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct ncc_rec_hdr;

extern uint8_t ncc_tx_select();
extern void line_call_state_update();

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "NCCQUEUE.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCQDESC.H"
#include "NCCPROV.H"
#include "NCCFRAME.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "HW.H"
#include "CALWINDW.H"
#include "CDRSUM.H"
#include "CFGSEL.H"
#include "CMDTAB.H"
#include "CRDTYPE.H"
#include "DIASTR.H"
#include "DLAHAND.H"
#include "FARFETCH.H"
#include "NCCL2.H"
#include "NCCSESS.H"
#include "PERLINK.H"
#include "PERTXQ.H"
#include "RNGREC.H"
#include "STACLOSE.H"
#include "TMRSLOT.H"
#include "UTLCONV.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
union index_image_hdr_u_v { uint16_t w; uint8_t *p; };
#define index_image_hdr (*(union index_image_hdr_u_v *)&index_image_hdr)   /* index_image_hdr: this module's view of the cell */
/* prototypes from CFGEEP.H, ERRCTR.H, EVTFLAG.H, HWBOOT.H, KIPC.H, KUTIL.H, OPCBUF.H, RTCCAL.H, SIONCC1.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void event_flag_clear(uint16_t code, uint8_t flag);
extern void inc_u16_at(uint16_t *counter, uint16_t sum);   /* hand asm, RESIDENT/KUTIL.ASM */
extern void nvram_time_window_adjust(uint8_t mode);
extern void rtc_time_sync_apply(uint8_t *key, uint32_t *base);
extern void sched_locked_snapshot2(uint16_t *src, uint16_t arg);   /* hand asm, RESIDENT/KUTIL.ASM */
extern void sched_locked_store8_clear_u16(uint8_t *dst, uint8_t val, uint16_t *clr);   /* hand asm, RESIDENT/KUTIL.ASM */
extern void startup_alarm_tmr_rearm(void);
extern void task_clear_flags_lo4_all(uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */

#include <STRING.H>   /* memcpy, memset: library calls */

/* ---- functions this module calls ---- */

extern uint8_t crc16_table_calc(uint16_t len, const uint8_t *data, uint8_t *out2);
extern void error_counters_clear(uint16_t a);
extern uint8_t get_install_mode(void);
extern void ncc_status_flags_merge(uint8_t *p);
extern uint8_t rtc_datetime_to_epoch_alt2(uint8_t *a, uint32_t *b);
extern void rtc_field_to_epoch_0(uint8_t *a, uint32_t *b);
extern uint8_t sum8_buf(uint16_t buf, uint16_t n);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_evt_clear_locked(uint16_t a);
extern void task_set_flags(uint16_t a, uint16_t b, uint16_t c);
extern uint8_t *tbl_entry_find_by_key(uint8_t id);

/* ---- functions defined in this module ---- */
uint8_t ncc_queue_slot_flag80_test(uint8_t id);
void msg_record_append(uint8_t *desc, uint8_t *dst);
uint16_t ncc_session_task(void);
uint8_t ncc_tx_record_build(void);
void provision_table_write(struct ncc_rec_hdr *rec, uint16_t a, uint16_t b, uint16_t c, uint32_t d);
void ncc_tx_next_type_select(void);
uint8_t ncc_link_event(uint16_t ev, uint8_t code, uint8_t sub);
void ncc_session_reset(void);
uint8_t ncc_queue_slot_alloc(struct ncc_queue_desc *q);
void ncc_queue_slot_ack_pop(struct ncc_queue_desc *q);
uint8_t ncc_queue_slot_matches(struct ncc_qslot *s, uint8_t mode);
uint8_t *ncc_queue_find_free_slot(struct ncc_queue_desc *q);
void ncc_queue_slot_finalize(struct ncc_queue_desc *q, struct ncc_qslot *s, uint16_t *clr);
uint8_t ncc_queue_slot_crc(struct ncc_queue_desc *q, uint8_t *slot);
void ncc_queue_reset(struct NccQueue *q);
void ncc_queue_rebuild_pointers(struct ncc_queue_desc *q);
uint8_t ncc_queue_pending(struct ncc_queue_desc *q, uint8_t flags);
uint16_t seq_counter_next_nonzero(void);
void read_b2a3_b2a4_pair_delay(uint8_t *p);
void ncc_diag_inc(uint16_t *counter);
void sched_timer_snapshot_setup(uint16_t *p, uint16_t delta);
void index_timer_snapshot_setup(uint16_t *p, uint16_t delta);
struct index_image;
void ncc_index_records_append(struct index_image *img);

uint8_t ncc_queue_slot_flag80_test(uint8_t id)
{
    struct rec_desc_5000 *d;
    uint8_t f;

    d = (struct rec_desc_5000 *)tbl_entry_find_by_key(id);
    if (d) {
        f = *(d->p - 3);
        if (f & 0x80)
            return 1;
        else
            return 0;
    }
    return 0;
}

/* msg_record_append: a msg routine between ncc routines -- the ROM places it here (link order kept) */

void msg_record_append(uint8_t *desc, uint8_t *dst)
{
    uint8_t n;

    n = *(uint16_t *)(desc + 2);
    if (desc[0] != 0x35)
        *dst = desc[0];
    memcpy(msg_record_buf_ptr.p, dst, n);
    if (*dst == 0x0a) {
        memcpy(msg_record_buf_ptr.p + (&ncc_input_status_rec.f.ncc_record_field_1[0] - (ncc_input_status_rec.raw + 0)), &msg_record_bytes_a6a5[0], 5);
        memcpy(&ncc_msg_record_flag_buf[0], msg_record_buf_ptr.p, n);
    }
    if (*dst == 0x3c)
        *(msg_record_buf_ptr.p + (&ncc_record_b40a_base.f.ncc_record_end_marker[0] - (ncc_record_b40a_base.raw + 0))) = get_install_mode();
    if (*dst == 0x33)
        ncc_dla_state_flags.b.lo &= 0xfb;
    msg_record_buf_ptr.p += n;
    ncc_data_frame_buf.ncc_tx_len += n;
}

uint16_t ncc_session_task(void)
{
    uint16_t t;

    if (event_grp0.b.ctl_events & 1) {
        ncc_link_event(0x40, 0, 0);
        return 0;
    }
    if (event_grp0.b.ctl_events & 8) {
        ncc_tx_next_type_select();
        return 0;
    }
    if ((uint8_t)event_grp23.w & 4) {
        t = (uint16_t)cdr_list_ring.raw;
        while (t < (uint16_t)table_ack_ring.raw) {
            ncc_queue_rebuild_pointers((struct ncc_queue_desc *)t);
            t += 0x18;
        }
        if (ncc_speed_flag)
            ncc_session_timeout_ticks = 0x1770;
        else
            ncc_session_timeout_ticks = 0x5dc0;
        ncc_msg_record_flag_buf[0] = 0;
        ncc_session_flag_ee2e = 0;
        ncc_session_flag_ee27 = 0;
        ncc_session_tx_flag = 0;
        ncc_link_event_flags = 0;
        ncc_link_event_code = 0;
        ncc_provision_rec_len = 0;
        ncc_next_tx_type = 0;
        ncc_tx_build_flags = 0;
        ui_cardslot_flags.b.lo &= 0xef;
        ncc_queue_reset(&table_ack_ring.q);
    }
    dla_handoff_pending_a = ncc_tx_select();
    task_signal(TASK_NCC_L2, event_grp23.w);
    return 0;
}

uint8_t ncc_tx_record_build(void)
{
    uint8_t more;
    uint8_t scratch;
    struct ncc_rec_dsc *d;
    uint16_t sig;

    more = 1;
    scratch = 0;
    if (ncc_msg_record_flag_buf[0]) {
        ncc_status_flags_merge(&ncc_msg_record_flag_buf[0]);
        ncc_msg_record_flag_buf[0] = 0;
    }
    if (ncc_session_tx_flag) {
        error_counters_clear(1);
        ncc_session_tx_flag = 0;
    }
    if (dla_handoff_pending_a != 0 && dla_handoff_pending_a <= 0x73) {
        d = (struct rec_desc_5000 *)tbl_entry_find_by_key(dla_handoff_pending_a);
        if (d->src != 0 && (d->cls & 0x7f) == 2) {
            msg_record_append((uint8_t *)d, d->src);
            if (d->cls & 0x80) {
                more |= 2;
                if (!ncc_queue_slot_alloc((struct ncc_queue_desc *)&cdr_list_ring.f))
                    ncc_queue_slot_alloc((struct ncc_queue_desc *)&cdr_list_ring.f);
                if (dla_handoff_pending_a == 0x3f)
                    ncc_tx_build_flags |= 2;
                else
                    ncc_tx_build_flags |= 1;
            }
            dla_handoff_pending_a = 0xfc;
            return more;
        }
    }
    switch (dla_handoff_pending_a) {
    case 0xfc:
        if (ncc_next_tx_type) {
            dla_handoff_pending_a = ncc_next_tx_type;
            ncc_next_tx_type = 0;
            if (dla_handoff_pending_a == 0xfd) {
                dla_handoff_pending_a = 0xfe;
                sig = 0x400;
            } else {
                sig = 0x1000;
            }
            task_signal(TASK_NCC_L2, sig);
        }
        more = 0;
        break;
    case 0x2a:
    case 0x2c:
        if (ncc_provision_flags & 1)
            ncc_tx_slot_sel |= 0x80;
        msg_record_append((uint8_t *)d, &ncc_call_reason_code_copy);
        ncc_tx_slot_sel &= 0x7f;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0a), (ncc_input_status_rec.raw + 0));
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x3c), (ncc_record_b40a_base.raw + 0));
        dla_handoff_pending_a = 0xfc;
        break;
    case 0x0e:
        while (!ncc_queue_slot_alloc((struct ncc_queue_desc *)table_ack_ring.raw)) {
            ncc_queue_slot_ack_pop((struct ncc_queue_desc *)table_ack_ring.raw);
            scratch = 1;
        }
        if (scratch == 0)
            more = 0;
        dla_handoff_pending_a = 0xfc;
        break;
    case 7:
        while (!ncc_queue_slot_alloc((struct ncc_queue_desc *)ncc_alarm_queue.raw))
            ;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0a), (ncc_input_status_rec.raw + 0));
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x3c), (ncc_record_b40a_base.raw + 0));
        if (!(ncc_provision_flags & 1))
            msg_record_append((uint8_t *)tbl_entry_find_by_key(0x26), &provision_table_checksum.provision_table_data);
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0d), &ncc_record_b9c8_base);
        dla_handoff_pending_a = 0xfc;
        break;
    case 6:
        while (!ncc_queue_slot_alloc((struct ncc_queue_desc *)&ncc_maint_queue.f))
            ;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0a), (ncc_input_status_rec.raw + 0));
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x3c), (ncc_record_b40a_base.raw + 0));
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0d), &ncc_record_b9c8_base);
        dla_handoff_pending_a = 0xfc;
        break;
    case 0x35:
        while ((scratch = ncc_queue_slot_alloc((struct ncc_queue_desc *)&cdr_list_ring.f)) == 0)
            ;
        if (scratch == 1)
            break;
        dla_handoff_pending_a = 0x0a;
    case 0x0a:
        if ((uint16_t)ncc_data_frame_buf.ncc_tx_len > 0xf4)
            break;
        if (!(ncc_cdr_pending_bits & 1) && !(ncc_cdr_pending_bits & 2))
            msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0a), (ncc_input_status_rec.raw + 0));
        dla_handoff_pending_a = 0x3c;
    case 0x3c:
        if ((uint16_t)ncc_data_frame_buf.ncc_tx_len > 0xe3)
            break;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x3c), (ncc_record_b40a_base.raw + 0));
        dla_handoff_pending_a = 0x26;
    case 0x26:
        if ((uint16_t)ncc_data_frame_buf.ncc_tx_len > 0xc6)
            break;
        if ((ncc_cdr_pending_bits & 1) || (ncc_cdr_pending_bits & 2)) {
            ncc_cdr_pending_bits &= 0xfc;
        } else if (!(ncc_provision_flags & 1)) {
            msg_record_append((uint8_t *)tbl_entry_find_by_key(0x26), &provision_table_checksum.provision_table_data);
            prov_checksum_shadow.l = provision_table_checksum.ram_86b2.l;
        }
        dla_handoff_pending_a = 0x38;
        ncc_tx_record_loop_counter = 0;
    case 0x38:
        while (ncc_tx_record_loop_counter--)
            ncc_queue_slot_ack_pop((struct ncc_queue_desc *)ring_rec_pending_class38);
        ncc_tx_record_loop_counter = 0;
        while ((scratch = ncc_queue_slot_alloc((struct ncc_queue_desc *)ring_rec_pending_class38)) == 0)
            ncc_tx_record_loop_counter++;
        if (scratch == 1)
            break;
        if (ncc_data_frame_buf.ncc_tx_len > 0xfe)
            break;
        if (ncc_tx_record_loop_counter != 0)
            break;
        dla_handoff_pending_a = 0x39;
    case 0x39:
        while (ncc_tx_record_loop_counter != 0) {
            ncc_queue_slot_ack_pop((struct ncc_queue_desc *)ring_rec_index_image);
            ncc_tx_record_loop_counter--;
        }
        if ((scratch = ncc_queue_slot_alloc((struct ncc_queue_desc *)ring_rec_index_image)) == 1 && ncc_ring_record_index == 0)
            ncc_tx_record_loop_counter++;
        if (scratch == 1)
            break;
        if (ncc_data_frame_buf.ncc_tx_len > 0xfe)
            break;
        if (ncc_tx_record_loop_counter != 0)
            break;
        dla_handoff_pending_a = 0x25;
    case 0x25:
        while (ncc_tx_record_loop_counter--)
            ncc_queue_slot_ack_pop((struct ncc_queue_desc *)ring_rec_pending_class25);
        ncc_tx_record_loop_counter = 0;
        while ((scratch = ncc_queue_slot_alloc((struct ncc_queue_desc *)ring_rec_pending_class25)) == 0)
            ncc_tx_record_loop_counter++;
        if (scratch == 1)
            break;
        if (ncc_data_frame_buf.ncc_tx_len > 0xfe)
            break;
        msg_record_append((uint8_t *)tbl_entry_find_by_key(0x0d), &ncc_record_b9c8_base);
        dla_handoff_pending_a = 0xfb;
        break;
    case 0xfb:
        while (ncc_tx_record_loop_counter--)
            ncc_queue_slot_ack_pop((struct ncc_queue_desc *)ring_rec_pending_class25);
        dla_handoff_pending_a = 0xfc;
        more = 0;
        break;
    case 0xfe:
    case 0xff:
        more = 0;
        break;
    default:
        dla_handoff_pending_a = 0xff;
        task_signal_grp(TASK_NCC_L2, 0x20);
        more = 0;
        break;
    }
    if (more == 0)
        task_set_flags(TASK_NCC_SESSION, 1, ncc_session_timeout_ticks);
    else
        task_clear_flags(TASK_NCC_SESSION, 1);
    return more;
}

/* provision_table_write: a provision routine between ncc routines -- the ROM places it here (link order kept) */

void provision_table_write(struct ncc_rec_hdr *rec, uint16_t a, uint16_t b, uint16_t c, uint32_t d)
{
    struct flagbyte *q;
    struct ncc_qslot *slot;
    uint16_t m;
    uint8_t n;

    if (dla_handoff_pending_a == 0xff)
        return;
    /* MTR1: rec->len is the destination address of the record body, rec->pad its byte count */
    if (ncc_provision_rec_len == 0)
        ncc_provision_rec_len = rec->len;
    if (ncc_provision_rec_len != 0) {
        memcpy((void *)ncc_provision_rec_len, (void *)a, b);
        if (c != 0)
            ncc_provision_rec_len = b + ncc_provision_rec_len;
        else
            ncc_provision_rec_len = 0;
    }
    switch (rec->type) {
    case 0x47:
    case 0x48:
    case 0x49:
    case 0x4a:
        if (ncc_provision_rec_len != 0)
            break;
        if (crc16_table_calc(rec->pad, (uint8_t *)rec->len, (uint8_t *)rec->len - 2))
            error_report(0xd97);
        if ((slot = (struct ncc_qslot *)ncc_queue_find_free_slot((struct ncc_queue_desc *)table_ack_ring.raw))) {
            slot->d[1] = rec->id;
            ncc_queue_slot_finalize((struct ncc_queue_desc *)table_ack_ring.raw, slot, 0);
            if (dla_handoff_pending_a != 0xff && dla_handoff_pending_a != 0xfe) {
                task_signal(TASK_NCC_L2, 0x1000);
                dla_handoff_pending_a = 0x0e;
            }
        }
        switch (rec->id) {
        case 0x15:
            task_signal(TASK_CFG_WRITE, 0xe0);
            break;
        case 0x1a:
            task_signal(TASK_CFG_WRITE, 0x18);
            provision_param_f92f = ledger_df24.b.lo;
            tone_param_f92e = ledger_df24.v1.ledger_aacb.b.lo;
        case 0x37:
        case 0x3b:
            periph_rx_frame_handle(1);
            break;
        case 0x1f:
            task_signal(TASK_CFG_WRITE, 6);
            break;
        case 0x21:
            task_signal(TASK_CFG_WRITE, 0x200);
            break;
        case 0x17:
            index_image_rebuild_seal();
            break;
        case 0x22:
            route_entry_pool.f.provision_cleared_a82f = 0;
            call_stats_sched_refresh();
            break;
        case 0x20:
            route_entry_pool.f.provision_cleared_a857 = 0;
            config_blk_flush_if_stale();
            break;
        case 0x23:
            route_entry_pool.f.nvram_time_window_a815 = 0;
            startup_alarm_tmr_rearm();
            nvram_time_window_adjust(1);
            break;
        case 0x32:
            coin_enable_table_send_next(1);
            if (ncc_provision_flags & 2) {
                provision_table_checksum.provision_rate_scaled_pct = (uint16_t)((int32_t)provision_table_checksum.provision_rate_base * provision_percent_c021 / 100);
                provision_table_checksum.sum8 = sum8_buf((uint16_t)&provision_table_checksum.provision_table_data, 0x3b);
                ncc_provision_flags &= 0xfd;
            }
            break;
        case 0x3a:
            timer20_window_arm_wrapper();
            break;
        case 0x5d:
            scard_des_key_cache_clear();
            break;
        }
        q = (struct flagbyte *)(rec->len - 3);   /* the opcode_flag_byte_set body, inline */
        q->b |= 0x80;
        break;
    case 0x10:
        rtc_datetime_to_epoch_alt2(ncc_req10_timestamp, (uint32_t *)&timer_now);
        timer_slot_start(TASK_DLA, 0x10, 0x10, (uint16_t)&timer_now, 0, 0);
        ncc_dla_state_flags.b.lo |= 0x80;
        break;
    case 0x11:
        if (ui_cardslot_flags.b.lo & 8)
            break;
        m = 0x100;
        if ((n = ncc_call_reason_code_copy - 0x28) != 0)
            m <<= n;
        craft_status_bytes.raw[n] &= 0xfe;
        ncc_dla_state_flags.b.lo |= 0x10;
        craft_status_bytes.raw[n] |= 0x80;
        rtc_field_to_epoch_0(ncc_req11_timestamp, (uint32_t *)&timer_now);
        timer_slot_start(TASK_UPTIME, m, 8, (uint16_t)&timer_now, 0, 0);
        break;
    case 0x0c:
        provision_table_value_eec8 = d;
        rtc_time_sync_apply(ncc_req0c_timestamp, &provision_table_value_eec8);
        cdr_summary_tmr_select();
        break;
    case 6:
        ui_cardslot_flags.b.lo |= 0x10;
        break;
    case 5:
        ncc_tx_next_type_select();
        break;
    case 0x0b:
        task_signal(TASK_NCC_L2, 0x1000);
        dla_handoff_pending_a = 0x35;
        break;
    case 0x12:
        task_signal(TASK_NCC_L2, 0x1000);
        dla_handoff_pending_a = 0x53;
        break;
    case 0x0d:
        ncc_queue_slot_ack_pop((struct ncc_queue_desc *)&cdr_list_ring.f);
        if (ncc_status_flags_b4d9 & 0x10)
            event_flag_clear(0x94, 0);
        break;
    case 0x0e:
        ncc_queue_slot_ack_pop((struct ncc_queue_desc *)ncc_alarm_queue.raw);
        break;
    case 0x0f:
        ncc_queue_slot_ack_pop((struct ncc_queue_desc *)&ncc_maint_queue.f);
        break;
    case 0x14:
        if (ncc_provision_rec_len != 0)
            break;
        prov_checksum_shadow.l = provision_table_checksum.ram_86b2.l;
        ncc_provision_flags &= 0xfe;
        if (ncc_queue_slot_flag80_test(0x32)) {
            provision_table_checksum.provision_rate_scaled_pct = (uint16_t)((int32_t)provision_table_checksum.provision_rate_base * provision_percent_c021 / 100);
            ncc_provision_flags &= 0xfd;
        } else {
            ncc_provision_flags |= 2;
        }
        provision_table_checksum.sum8 = sum8_buf((uint16_t)&provision_table_checksum.provision_table_data, 0x3b);
        break;
    case 1:
        break;
    }
    task_set_flags(TASK_NCC_SESSION, 1, ncc_session_timeout_ticks);
}

void ncc_tx_next_type_select(void)
{
    if (ui_cardslot_flags.b.lo & 0x10) {
        term_fault_word_b.b.lo &= 0xfd;
        ui_cardslot_flags.b.lo &= 0xef;
        ncc_dla_state_flags.b.craft_call_mode_flags |= (uint16_t)0x80;
    }
    ncc_next_tx_type = ncc_tx_select();
    if (dla_handoff_pending_a == 0x0e) {
        if (ncc_next_tx_type == 0)
            ncc_next_tx_type = 0xfd;
    } else {
        if (ncc_next_tx_type) {
            dla_handoff_pending_a = ncc_next_tx_type;
            ncc_next_tx_type = 0;
        } else {
            ncc_next_tx_type = 0xfd;
            dla_handoff_pending_a = 0xfc;
        }
        task_signal(TASK_NCC_L2, 0x1000);
    }
}

uint8_t ncc_link_event(uint16_t ev, uint8_t code, uint8_t sub)
{
    uint8_t r;

    r = 0;
    ncc_link_event_flags |= ev;
    switch (ev) {
    case 0x40:
        ncc_diag_inc((uint16_t *)&startup_rec_b2db_buf[84]);
        task_signal(TASK_NCC_L2, 0x400);
        break;
    case 0x20:
    case 0x200:
        r = 4;
        break;
    case 2:
        ncc_link_event_code = code;
        ncc_diag_inc((uint16_t *)&startup_rec_b2db_buf[82]);
        r = 4;
        switch (code) {
        case 5:
            ncc_link_event_flags |= 0x800;
            dla_handoff_pending_a = 0xfe;
            break;
        case 8:
            ncc_link_event_flags |= 0x1000;
            dla_handoff_pending_a = 0xfe;
            break;
        case 9:
            ncc_link_event_flags |= 0x2000;
            dla_handoff_pending_a = 0xfe;
            break;
        case 0x0a:
            ncc_link_event_flags |= 0x4000;
            dla_handoff_pending_a = 0xfe;
            break;
        default:
            if (sub != 3)
                r = 0;
            else
                ncc_link_event_flags |= 0x400;
            break;
        }
        if (dla_handoff_pending_a != 0xff)
            break;
    case 1:
    case 0x10:
    case 0x80:
    case 0x100:
    case 0x8000:
        ncc_session_reset();
        line_call_state_update(ncc_link_event_flags, ncc_link_event_code);
        break;
    }
    return r;
}

void ncc_session_reset(void)
{
    dla_handoff_pending_a = 0;
    task_clear_flags_lo4_all(TASK_NCC_SESSION);
    task_evt_clear_locked(TASK_NCC_SESSION);
    ncc_l2_reset();
}

uint8_t ncc_queue_slot_alloc(struct ncc_queue_desc *q)
{
    uint8_t found = 0;
    uint8_t *slot;
    uint16_t need;

    if (q->occupied_cpy == 0 || q->err != 0)
        return 2;
    if (q->id == 5)
        need = 0xbe;
    else
        need = q->stride - 3;
    if ((uint16_t)ncc_data_frame_buf.ncc_tx_len + need > 0xff)
        return 1;
    slot = q->wr;
    if (*slot != 0x80) {
        slot = q->base;
        while (slot < q->end) {
            if (*slot == 0x80) {
                found = 1;
                break;
            }
            slot += q->stride;
        }
        if (!found) {
            q->err = 1;
            return 2;
        }
    }
    if (q == (struct ncc_queue_desc *)table_ack_ring.raw)
        q->rd = slot;
    if (q->id != 5) {
        ((struct ncc_qslot *)slot)->state = 0x81;
        q->occupied_cpy--;
    }
    if (!(ncc_tx_gate_enable_cfg != 0 && ncc_tx_suppress_flag == 0 && (dla_handoff_pending_a == 0x25 || dla_handoff_pending_a == 0xfb))) {
        if (q->id == 5) {
            ncc_index_records_append((struct index_image *)(slot + 3));
            if (ncc_ring_record_index == 0) {
                ((struct ncc_qslot *)slot)->state = 0x81;
                q->occupied_cpy--;
                q->inflight++;
            }
        } else {
            q->inflight++;
            msg_record_append(q->rec_desc, slot + 3);
        }
    }
    if (*slot == 0x81) {
        slot += q->stride;
        if (slot == q->end)
            slot = q->base;
        q->wr = slot;
    }
    if (q->id == 5)
        return 1;
    else
        return 0;
}

void ncc_queue_slot_ack_pop(struct ncc_queue_desc *q)
{
    uint8_t found = 0;
    uint8_t *slot;

    if (q->occupied == 0 || q->err != 0)
        return;
    slot = q->rd;
    if (!ncc_queue_slot_matches((struct ncc_qslot *)slot, q->id)) {
        slot = q->base;
        while (slot < q->end) {
            if (ncc_queue_slot_matches((struct ncc_qslot *)slot, q->id)) {
                found = 1;
                break;
            }
            slot += q->stride;
        }
        if (!found) {
            q->err = 1;
            return;
        }
    }
    ((struct ncc_qslot *)slot)->state = 0;
    q->occupied--;
    q->inflight--;
    slot += q->stride;
    if (slot == q->end)
        slot = q->base;
    q->rd = slot;
}

uint8_t ncc_queue_slot_matches(struct ncc_qslot *s, uint8_t mode)
{
    struct ncc_qslot *slot;
    uint8_t r;

    slot = s;
    if (slot->state != 0x81)
        return 0;
    if (mode == 0)
        r = (*(uint16_t *)&slot->d[0x1f] == ncc_queue_slot_match_word2);
    else if (mode == 3)
        r = (slot->d[7] == ncc_queue_slot_match_byte);
    else if (mode == 4)
        r = (*(uint16_t *)&slot->d[1] == ncc_queue_slot_match_word);
    else
        r = 1;
    return r;
}

uint8_t *ncc_queue_find_free_slot(struct ncc_queue_desc *q)
{
    uint8_t *found = 0;
    uint8_t *p;

    if (q->occupied != q->capacity) {
        p = q->cur10;
        if (*p == 0) {
            found = p;
        } else {
            p = q->base;
            while (p < q->end) {
                if (*p == 0) {
                    found = q->cur10 = p;
                    break;
                }
                p += q->stride;
            }
            if (found == 0)
                q->err = 1;
        }
    }
    return found;
}

void ncc_queue_slot_finalize(struct ncc_queue_desc *q, struct ncc_qslot *s, uint16_t *clr)
{
    struct ncc_qslot *slot;

    if ((slot = s) == 0)
        error_report(0x1c28);

    if (q != (struct ncc_queue_desc *)cdr_list_ring.raw)
        slot->d[0] = ((struct ncc_rd *)q->rec_desc)->b;

    if (q != (struct ncc_queue_desc *)table_ack_ring.raw) {
        if (ncc_queue_slot_crc(q, (uint8_t *)slot) != 0)
            error_report(0x0d97);
    }

    q->occupied++;
    q->occupied_cpy++;
    sched_locked_store8_clear_u16((uint8_t *)slot, 0x80, clr);

    q->cur10 += q->stride;
    if (q->cur10 == q->end)
        q->cur10 = q->base;
}

uint8_t ncc_queue_slot_crc(struct ncc_queue_desc *q, uint8_t *slot)
{
    uint8_t *p = slot;
    return crc16_table_calc(q->stride - 3, p + 3, p + 1);
}

void ncc_queue_reset(struct NccQueue *q)
{
    uint8_t *s;
    q->unacked = 0;                              /* The ROM zeroes +0xa..+0xd bytewise */
    q->free_slots = 0;                           /* NB: free count left 0 -- refilled by init */
    q->wr = q->base;
    q->cur10 = q->base;
    q->rd = q->base;
    q->err = 0;
    for (s = q->base; s < q->end; s += q->stride)
        *s = 0;
}

void ncc_queue_rebuild_pointers(struct ncc_queue_desc *q)
{
    uint8_t *p;

    if (q->err != 0 || q->inflight != 0) {
        q->occupied = 0;
        q->wr = 0;
        q->cur10 = 0;
        for (p = q->base; p < q->end; p += q->stride) {
            if (*p & 0x80) {
                q->occupied++;
                *p = 0x80;
                if (q->wr == 0)
                    q->wr = p;
            } else {
                if (q->cur10 == 0 && q->wr != 0)
                    q->cur10 = p;
            }
        }
        if (q->wr == 0)
            q->wr = q->base;
        if (q->cur10 == 0)
            q->cur10 = q->base;
        q->occupied_cpy = q->occupied;
        q->rd = q->wr;
        q->err = 0;
        q->inflight = 0;
    }
}

uint8_t ncc_queue_pending(struct ncc_queue_desc *q, uint8_t flags)
{
    uint8_t r = 0;
    uint16_t mask = 0;

    if (q->err == 0 && q->occupied != 0) {
        if (flags & 1) {
            r = (q->occupied_cpy != 0);
        } else {
            if (q == (struct ncc_queue_desc *)ncc_alarm_queue.raw) {
                if (!(ncc_dla_state_flags.b.lo & 0x20))
                    mask = 0x800;
            } else if (q == (struct ncc_queue_desc *)ncc_maint_queue.raw) {
                if (!(ncc_dla_state_flags.b.lo & 0x40))
                    mask = 0x40;
            } else {
                r = 1;
            }
            if (mask != 0) {
                if (flags & 2)
                    task_signal(TASK_DLA, mask);
                r = 1;
            }
        }
    }
    return r;
}

uint16_t seq_counter_next_nonzero(void)
{
    if (++cdr_seq_counter == 0) cdr_seq_counter = 1;
    return cdr_seq_counter;
}

void read_b2a3_b2a4_pair_delay(uint8_t *p)
{
    p[0] = craft_tel_number_rec.raw[0] >> 4;
    p[1] = craft_tel_number_rec.raw[0] & 0x0f;
    p[2] = craft_tel_number_rec.f.dl_settings_byte_b2a4 >> 4;
}

void ncc_diag_inc(uint16_t *counter)
{
    if (rec_b2d2_hdr.w != 0) { inc_u16_at(counter, rec_b2d2_hdr.w); }
}

void sched_timer_snapshot_setup(uint16_t *p, uint16_t delta)
{
    if (call_stats_record_ptr.w != 0) {
        timer_now.l = 0;
        timer_now.w.lo = (uint16_t)(*p + delta);
        sched_locked_snapshot2(p, call_stats_record_ptr.w);
    }
}

void index_timer_snapshot_setup(uint16_t *p, uint16_t delta)
{
    if (index_image_hdr.w != 0) {
        timer_now.l = 0;
        timer_now.w.lo = (uint16_t)(*p + delta);
        sched_locked_snapshot2(p, index_image_hdr.w);
    }
}

/* ncc_index_records_append: copy the 13-byte index-image header plus up to three non-empty 59-byte
   entries (round-robin from ncc_ring_record_index over the 12-entry table) into the tx frame; pad the
   remaining entries with 0xfe markers */
struct index_image_ent { uint8_t tag; uint8_t data[0x3a]; };            /* 0x3b bytes; tag 0xfe = empty */
struct index_image { uint8_t hdr[0x0d]; struct index_image_ent ent[12]; };   /* 0x2d1 bytes */

void ncc_index_records_append(struct index_image *img)
{
    uint8_t n;
    uint8_t cnt;
    uint8_t idx;
    uint8_t *dst;
    struct index_image_ent *q;

    cnt = 0;
    dst = msg_record_buf_ptr.p;
    n = 0x0d;
    memcpy(dst, img, n);
    ncc_data_frame_buf.ncc_tx_len += n;
    dst += n;
    n = 0x3b;
    q = &img->ent[ncc_ring_record_index];
    for (idx = ncc_ring_record_index; idx < 12; idx++, q++) {
        if (q->tag != 0xfe) {
            memcpy(dst, q, n);
            ncc_data_frame_buf.ncc_tx_len += n;
            dst += n;
            ncc_ring_record_index = idx;
            if (++cnt >= 3)
                break;
        }
    }
    if (++ncc_ring_record_index >= 12)
        ncc_ring_record_index = 0;
    q = (struct index_image_ent *)dst;
    while (cnt < 3) {
        ncc_data_frame_buf.ncc_tx_len += n;
        q->tag = 0xfe;
        cnt++;
        q++;
    }
    msg_record_buf_ptr.p = (uint8_t *)q;
}
