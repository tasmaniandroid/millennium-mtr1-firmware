/* HWBOOT.C -- MTR1 (PBAXS05) window 10, 5000h-59B4h: terminal status flag word update, hardware input sense, nibble
 * array store, record table lookup, install-mode read, SRAM integrity check/repair, warm-boot state reset, 8-bit
 * record checksum test, I/O shadow table update, NVRAM time-window adjust and NVRAM restore queue init.
 * 12 C functions.  2.11 counterpart: HWBOOT.C; the 2.11 names term_state_check_flags = sram_integrity_check_flags,
 * term_state_reset_all = boot_warm_init and io_shadow_update = event_flag_tables_update are kept under the names the
 * calling module (HKSTATE) already uses.
 */
#include "TYPES.H"

/* the MTR1 terminal-status cell 8C7Eh (2.11 terminal_status): the plain name is booked for the validator
   status cell 8008h elsewhere in the tree */

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
struct ncc_queue_desc;

#include "BUFPOOL.H"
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
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "BUFRING.H"
#include "CALCLTBL.H"
#include "CALDIGCP.H"
#include "KUTIL.H"
#include "PERTXQ.H"
#include "STACLOSE.H"
#include "TMRSLOT.H"
#include "UTLCONV.H"
#include "VFDDRV.H"
#include "NCCSESS.H"
#include "ERRCTR.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
union index_image_hdr_u_v { uint16_t w; uint8_t *p; };
#define index_image_hdr (*(union index_image_hdr_u_v *)&index_image_hdr)   /* index_image_hdr: this module's view of the cell */

#include <STRING.H>

/* prototypes from CRT0.H, ERRCTR.H, KSCHED.H, RTCCAL.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void rtc_round_down_to_unit_u32(uint32_t *out, uint32_t *in);

/* ---- RAM cells this module reads ---- */

   /* E96A  sealed index image */

/* ---- functions this module calls ---- */

extern void context_push(uint8_t task, char events, uint8_t arg);
extern void duration3_to_seconds(uint8_t *id, uint32_t *out);
extern void rtc_field_to_epoch_1(uint8_t *id, uint32_t *out);
extern void sram_magic_init_c033_bit1(void);

/* ---- functions defined in this module ---- */
void stat_flags_update_by_op(uint8_t op, uint16_t val);
uint8_t hw_input_sense(uint8_t sel);
void nibble_array_put_next(uint8_t *buf, uint8_t *idx, uint8_t nib);
uint8_t *tbl_entry_find_by_key(uint8_t k);
unsigned char get_install_mode(void);
uint8_t term_state_check_flags(void);
uint16_t sram_integrity_chk_repair(uint8_t quiet);
void term_state_reset_all(void);
uint8_t record_sum8_mismatch(const uint8_t *rec, uint16_t len);
void io_shadow_update(uint8_t idx, uint8_t mask, uint8_t set);
void nvram_time_window_adjust(uint8_t mode);
void boot_nvram_restore_q_init(uint8_t warm);

void stat_flags_update_by_op(uint8_t op, uint16_t val)
{
    uint8_t inmask;
    uint8_t tbl;

    if (op == 3)       term_fault_word_b.w |=  val;
    else if (op == 4)  term_fault_word_b.w &= ~val;
    else if (op == 5)  term_fault_word_a.w |=  val;
    else if (op == 6)  term_fault_word_a.w &= ~val;

    terminal_status_shadow = 0;
    if (input_status_b4c3 & 0x80)
        terminal_status_shadow |= 0x80;

    if (input_status_b4c3 & 0x20)  term_fault_word_b.b.craft_change_flags |= 0x08;
    else                            term_fault_word_b.b.craft_change_flags &= 0xf7;

    if (ncc_dla_state_flags.b.craft_call_mode_flags & 1)
        inmask = 0x36;
    else
        inmask = 0x37;
    tbl    = install_mode_phase_map[install_mode_cur];

    if ((input_status_b4c4 & 0xc0) || (ncc_call_status_flags_b4c5 & 3) || (term_fault_word_a.b.craft_oos_flags & 3)) {
        terminal_status_shadow |= 2;
        tbl &= 0xfd;
    }
    if ((input_status_b4c2 & 0x10) || (term_fault_word_a.b.lo & 3)) {
        terminal_status_shadow |= 1;
        tbl &= 0xfe;
    }

    if ((term_fault_word_b.b.craft_change_flags & 0x4f) || (ncc_input_status_rec.raw[6] & 3) || (input_status_b4c3 & 0xa0) ||
        (input_status_b4c4 & inmask) || (ncc_call_status_flags_b4c5 & 4)) {
        if (config_image.sig2 == 0x1f2e && (terminal_status_shadow & 2) &&
            (terminal_status_shadow & 1))
            terminal_status_shadow |= 4;
        else
            terminal_status_shadow |= 0x40;
    }

    if ((term_fault_word_b.b.lo & 7) || (input_status_b4c2 & 6) ||
        ((input_status_b4c3 & 0x10) && !(cfg_cdr_full_no_error & 1)))
        terminal_status_shadow |= 0x20;
    if (terminal_status_shadow & 0x20)
        terminal_status_shadow |= 0x40;

    if (!(terminal_status_shadow & 0xc0) && craft_session_active == 1 && (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 8) && !(svc_terminal_status & 1) &&
            (terminal_status_shadow & 1) && term_check_a())
            ncc_dla_state_flags.b.craft_call_mode_flags |= 8;
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x10) && !(svc_terminal_status & 2) &&
            (terminal_status_shadow & 2) && term_check_b())
            ncc_dla_state_flags.b.craft_call_mode_flags |= 0x10;
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x18) {
            ui_mode_phase_request = install_mode_phase_map[tbl];
            return;
        }
    }

    if (tbl == 0) {
        if (config_image.sig2 == 0x1f2e && (terminal_status_shadow & 2) &&
            !(terminal_status_shadow & 0x20) && (terminal_status_shadow & 1)) {
            terminal_status_shadow |= 4;
            term_fault_word_b.b.craft_change_flags = (uint8_t)((unsigned)term_fault_word_b.b.craft_change_flags & 0xff7f);
        } else {
            term_fault_word_b.b.craft_change_flags = (uint8_t)((unsigned)term_fault_word_b.b.craft_change_flags | 0x80);
            terminal_status_shadow |= 0x40;
        }
    } else {
        term_fault_word_b.b.craft_change_flags = (uint8_t)((unsigned)term_fault_word_b.b.craft_change_flags & 0xff7f);
    }

    context_push(TASK_TERMINAL_STATUS, (op != 0x3f) ? 8 : 0x10, 0);
}

uint8_t hw_input_sense(uint8_t sel)
{
    uint8_t r;
    uint8_t v;
    v = port_in(0x80);
    r = 1;
    switch (sel) {
    case 0:
        if (v & 0x20) r = 0;
        break;
    case 1:
        if (v & 0x10) r = 0;
        break;
    case 2:
        if (v & 0x40) r = 0;
        break;
    case 3:
        if (v & 0x80) r = 0;
        break;
    }
    return r;
}

void nibble_array_put_next(uint8_t *buf, uint8_t *idx, uint8_t nib)
{
    uint8_t i = *idx;
    uint8_t *p = buf + (i >> 1);
    if (i & 1)
        *p = (*p & 0xf0) | (nib & 0x0f);
    else
        *p = (uint8_t)(nib << 4);
    (*idx)++;
}

uint8_t *tbl_entry_find_by_key(uint8_t k)
{
    uint8_t *p;
    if (k != 0 && k <= 0x74) {
        p = (k >> 1) * 10 + NCC_REC_TAB_A_BYTES;
        while (p < (const uint8_t *)ncc_rec_tab_a_end_w) {
            if (*p == k)
                return p;
            p += 10;
        }
    }
    return 0;
}

unsigned char get_install_mode(void) { return install_mode_cur; }

uint8_t term_state_check_flags(void)
{
    uint8_t f = 0;
    if (sram_magic_8040 != 0xa55a || sram_magic_marker_d != 0xa55a || sram_magic_marker_c != 0xa5c4 ||
        sram_magic_marker_a != 0xa5c4 || sram_integrity_magic != 0xe1f0 || sram_magic_marker_b != 0xe1f0 ||
        sram_integrity_magic_810a != 0xe1f0)
        f |= 1;
    if ((int32_t)dl_schedule_timer_arg.l < 0x259e9d80L || ((uint8_t *)&boot_state_tab_master)[0] != 0x0a || ncc_input_status_rec.raw[0] != 0x0a ||
        (term_fault_word_b.w & 0x30f8) || (term_fault_word_a.w & 0xfcfc))
        f |= 2;
    return f;
}

uint16_t sram_integrity_chk_repair(uint8_t quiet)
{
    uint16_t code;
    uint8_t  f;
    if (term_state_check_flags() == 0)
        return 0;
    sram_magic_init_c033_bit1();
    if ((f = term_state_check_flags()) == 0)
        f = 2;
    code = (f & 1) ? 0x0d97 : 0x1c3f;
    if (quiet == 0)
        error_report(code);
    return code;
}

void term_state_reset_all(void)
{
    svc_fault_clear_due = 0;
    dl_schedule_timer_arg.l = 0x259e9d80UL;
    svc_terminal_status = 0;
    ui_cardslot_flags.w = 0x5c00;
    term_fault_word_b.w = 0;
    term_fault_word_a.w = 0;
    memset(craft_status_bytes.raw, 0, 8);
    craft_status_flags_9845 = 4;
    craft_menu_state = 0;
    craft_op_answer_flags.w = 0;
    cdr_seq_counter = 0;
    ncc_retry_index = 0;
    stats_commit_state = 0;
    periph_rx_frame_cnt = 0;
    swipe_rx_enable = 0;
    vfd_last_char_reset();
    call_rec_ptr_e972.w = 0; call_stats_record_ptr.w = 0;
    index_image_hdr.w = 0; rec_b2d2_hdr.w = 0;
    error_counters_clear(0);
    tariff_load_state = 0;
    if (record_sum8_mismatch((uint8_t *)&provision_table_checksum, 0x3b)) {
        stats_block_dirty_flags = 0;
        stats_backup_commit_seq = 0;
        memset(stats_block_tail_7b, 0, 7);
        prov_checksum_shadow.l = 0;
        ncc_provision_flags |= 1;
    }
    memset((uint8_t *)&boot_state_tab_master, 0, 11);                     /* unconditional */
    ((uint8_t *)&boot_state_tab_master)[0] = 0x0a;
    memcpy(ncc_input_status_rec.raw, (uint8_t *)&boot_state_tab_master, 11);
    memcpy((uint8_t *)&boot_state_tab_copy_c, (uint8_t *)&boot_state_tab_master, 11);
    memcpy((uint8_t *)&boot_state_tab_copy_b, (uint8_t *)&boot_state_tab_master, 11);
    call_teardown_clr_tsk_slots();
    ring_flags.b.lo |= 2;
    sram_magic_init_c033_bit1();
}

uint8_t record_sum8_mismatch(const uint8_t *rec, uint16_t len)
{
    struct sum_rec { uint8_t sum; } *r = (struct sum_rec *)rec;
    uint8_t s;
    s = sum8_buf((void *)(r + 1), len);
    if (s != r->sum || *(uint8_t *)(r + 1) == 0)
        return 1;
    else
        return 0;
}

void io_shadow_update(uint8_t idx, uint8_t mask, uint8_t set)
{
    uint8_t t;
    uint8_t *p1 = ((uint8_t *)&boot_state_tab_master.ev_latched + idx);
    uint8_t *p2 = ((uint8_t *)&ncc_input_status_rec.f.bitmap_b4c1_base + idx);
    uint8_t *p3 = ((uint8_t *)&boot_state_tab_copy_c.ev_reported + idx);
    uint8_t *p4 = ((uint8_t *)&boot_state_tab_copy_b.ev_pend_c + idx);
    if (set == 0) {
        *p1 &= ~mask;
        *p2 &= ~mask;
        *p3 &= ~mask;
        *p4 &= ~mask;
    } else {
        *p4 |= (*p2 & mask) & ~*p3;
        *p2 &= ~mask;
        t = *p3 & mask;
        *p1 &= ~t;
        *p3 &= ~t;
    }
}

void nvram_time_window_adjust(uint8_t mode)
{
    long b;
    long a;
    if (route_entry_pool.f.nvram_time_window_a815 == 0)
        rtc_round_down_to_unit_u32(&route_entry_pool.f.nvram_time_window_a815, 0);
    rtc_field_to_epoch_1((route_entry_pool.raw + 596), (uint32_t *)&a);
    if (a == 0)
        a = secs_per_day;
    if (a > secs_per_day)
        b = route_entry_pool.f.nvram_time_window_a815;
    else
        rtc_round_down_to_unit_u32((uint32_t *)&b, 0);
    duration3_to_seconds((route_entry_pool.raw + 593), &timer_now.l);
    b = b + timer_now.l;
    if (mode == 0) {
        if ((long)nvram_time_window_ref.l > (long)dl_schedule_timer_arg.l)
            timer_now.l = (a >> 1) + dl_schedule_timer_arg.l;
        else
            timer_now.l = dl_schedule_timer_arg.l + ram_0023;
    } else
        timer_now.l = dl_schedule_timer_arg.l;
    while (b < (long)timer_now.l)
        b = b + a;
    timer_slot_start(TASK_DLA, 0x20, 0x10, (uint16_t)&b, 0, 0);
}

void boot_nvram_restore_q_init(uint8_t warm)
{
    if (warm) {
        if (timer_cancel_by_key(TASK_DLA, 0x20, 0xc000) == 0)
            nvram_time_window_adjust(1);
    } else {
        if (timer_cancel_by_key(TASK_DLA, 0x8000, 0xc000) == 0 || (ncc_call_req_pend & 0x20) == 0)
            nvram_time_window_adjust(1);
    }
    call_stats_sched_refresh();
    config_blk_flush_if_stale();
    ncc_queue_pending(&ncc_alarm_queue.d, 2);
    ncc_queue_pending(&ncc_maint_queue.d, 2);
    if (timer_cancel_by_key(TASK_DLA, 0x10, 0xc000))
        ncc_dla_state_flags.b.lo |= 0x80;
}
