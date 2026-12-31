/* RATTARIF.C (MTR1 PBAXS05) -- tariff load/normalise, rated-call time accounting and the rate-element table scan.
 * 6 C function(s), ROM order (window 7, 5CBFh-6682h).
 *
 * MTR1 is the older, smaller form of the 2.11 module: the rate elements are read in place from the 9-byte
 * table at c064h through a pointer (2.11 copies them in with far_rate_elt_fetch), the load-by-mode dispatch, the
 * table FSM step, the mode apply and the locked commit are one function, and the time accounting works on
 * 16-bit charge cells.
 */
#include "TYPES.H"
#include "RAMBLKS.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "KTIME.H"
#include "PERTXQ.H"
#include "RAMTYPES.H"
#include "GLOBALS.H"
#include "TARIFOVR.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
#define call_charge_accum_b (*(uint16_t *)&call_charge_accum_b)   /* this module's view of the cell */
#define line_records (*(line_records_lv *)&line_records)   /* this module's view of the cell */

#include <STRING.H>   /* memcpy, memset: library calls */

/* ---- RAM this module uses (MTR1 layout; 2.11 names where the role matches) ---- */
typedef struct aafd_ent line_records_lv[7];

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t tariff_load_by_mode(uint8_t mode);
void tariff_table_normalize(struct tar_ctx *p);
void tariff_amount_to_time_accum(void);
uint16_t tariff_rate_table_scan(void);
uint8_t tariff_nibble_extract_by_index(int idx, uint8_t *buf);
void tariff_table_init(void);

uint8_t tariff_load_by_mode(uint8_t mode)
{
    uint8_t r, idx;
    struct tar_ctx *p;

    r = 0;
    p = 0;
    if (mode == 6) {
        tariff_load_state = 0;
        tariff_mode = 0xff;
        if (call_flags_8987 & 4)
            idx = *((uint8_t *)&line_records[ui_call_screen_tab_index] + 1 + 1);
        else
            idx = call_class_a.b3;
        if (call_class_a.status == 1 && !(call_class_a.flags & 1) || (call_flags_8987 & 4))
            rate_elt_index_last = idx;
        if (idx < 0x80) {
            rate_elt_cur_ptr = &rate_elt_table[idx];
            tariff_mode = rate_elt_cur_ptr->rsv_0;
        } else {
            error_report(0x3032);
            return 5;
        }
        switch (tariff_mode) {
        case 4:
            return 2;
        case 0:
        case 7:
        case 8:
            return 6;
        case 1:
        case 2:
        case 5:
        case 6:
        case 13:
            tariff_load_state = 1;
            return 0;
        case 3:
        default:
            return 1;
        }
    } else if (mode == 1) {
        if (tariff_cmd_index >= 0)
            return tariff_load_table_from_cmd();
        tariff_load_state = 0;
        return 2;
    } else {
        tariff_table_init();
        switch (tariff_load_state) {
        case 1:
            memset(tariff_blk1.tar6.tbl, 0, 0x13);
            memcpy(tariff_blk1.tar6.tbl, &rate_elt_cur_ptr->rate_init_period, 4);
            if (tariff_blk1.f.tariff_entry0_c != 0xffff)
                tariff_blk1.tar6.tbl[0].c = rate_elt_cur_ptr->rate_init_period;
            memcpy(&tariff_blk1.tar6.tbl[2], &rate_elt_cur_ptr->rate_addl_period, 4);
            tariff_blk1.f.tariff_sentinel_word = 0xffff;
        case 2:
            memset(&rate_midcall_word_8c4c, 0, 0x0d);
            msg_w_8c55 = (uint16_t)((uint16_t)tariff_blk1.tar6.tbl + 0xfffau);
            memcpy(&tariff_ctx, &tariff_mode, 14);
            tariff_load_state = 3;
        case 3:
            if (mode == 5) {
                tariff_load_state = 2;
                return 0;
            }
            break;
        default:
            tariff_load_state = 0;
            return 1;
        }
    }
    if ((mode & 0x7f) == 3) {
        p = (struct tar_ctx *)&tariff_mode;
        if (rate_midcall_word_8c50 != 0xffff)
            rate_midcall_word_8c50 -= rate_midcall_word_8c4c;
    } else if ((mode & 0x7f) == 4) {
        p = &tariff_ctx;
        if ((int16_t)rate_midcall_word_8c49 < (int16_t)rate_midcall_word_8c57)
            memcpy(&tariff_ctx, &tariff_mode, 14);
    }
    if (p)
        tariff_table_normalize(p);
    sched_lock();
    if ((mode & 0x80) && (mode & 0x7f) == 3) {
        r = tariff_time_override_check(dl_schedule_timer_arg.l, 0);
        tariff_override_ctx_load(r, p);
        call_credit_remaining -= p->b;
        call_charge_accum_b += p->b;
        call_charge_total += (uint16_t)p->b;
        call_last_rate_amount = p->b;
        if (p->d != 0xff)
            call_msg_remaining_i16 += p->e;
        else
            ui_prompt_mode_flags |= 0x10;
    }
    sched_unlock();
    if (tariff_load_state == 0)
        return 1;
    return 0;
}

void tariff_table_normalize(struct tar_ctx *p)
{
    while (p->c == 0 && p->c != -1 && p->a != -1) {
        if (p->ptr != tariff_blk1.f.tariff_table_entry_end)
            p->ptr += 6;
        memcpy(&p->a, p->ptr, 6);
        if (p->a <= 0) {
            if (p->ptr == tariff_blk1.f.tariff_table_entry_end) break;
            if (p->ptr == tariff_blk1.f.tariff_table_entry_head && p->a == 0 && p->b == 0 && p->c == 0)
                continue;
        } else
            break;
    }
    if (p->c < 0 && p->c != -1) {
        error_report(0x3033);
        tariff_load_state = 0;
    }
    if (p->a == -1) {
        p->d = 0xff;
        p->e = -1;
    } else {
        p->d = (uint8_t)(p->a / 60);
        p->e = p->a;
    }
}

void tariff_amount_to_time_accum(void)
{
    int q;
    int r;
    int32_t work;
    uint32_t n;
    uint32_t now;
    uint32_t next;
    int32_t left;
    uint8_t rem;
    uint8_t ov;

    q = 0;
    r = 0;
    now = dl_schedule_timer_arg.l;
    ov = 0;
    if (ui_prompt_mode_flags & 0x4000) {
        ui_prompt_elapsed.l = tariff_ctx.a;
        return;
    }
    if (tariff_ctx.d == 0xff) {
        if (tariff_ctx.b - call_credit_remaining <= 0)
            ui_prompt_mode_flags |= 0x20;
        return;
    }
    if (call_kind == 2 || call_kind == 0x0b)
        now += call_msg_remaining_i16;
    tariff_time_override_check(now, &next);
    do {
        if (tariff_ctx.b != 0) {
            work = call_charge_work;
            if (cfg_charge_flags_8113 & 0x80)
                work += cfg_charge_bias_8117;
            q = (int)(work / (uint16_t)tariff_ctx.b);
            if (tariff_ctx.a != 0) {
                r = tariff_ctx.c / tariff_ctx.a;
                if (tariff_ctx.c != -1 && q >= r) {
                    tariff_ctx.c = 0;
                    q = r;
                } else {
                    left = next - now;
                    if (left < 60)
                        n = 1;
                    else {
                        n = left / tariff_ctx.a;
                        rem = left % tariff_ctx.a;
                        if (rem)
                            n++;
                    }
                    if (n <= q && n != 0)
                        q = (int)n;
                    if (q != 0 && tariff_ctx.c != -1)
                        tariff_ctx.c -= tariff_ctx.a;
                }
            } else {
                call_charge_work -= tariff_ctx.b;
                if (tariff_ctx.c != -1)
                    tariff_ctx.c = 0;
            }
        } else {
            ui_prompt_mode_flags |= 0x20;
            break;
        }
        now += q * tariff_ctx.e;
        call_charge_work -= q * (uint16_t)tariff_ctx.b;
        ui_prompt_elapsed.l += (int32_t)tariff_ctx.e * (int32_t)q;
        tariff_table_normalize(&tariff_ctx);
        ov = tariff_time_override_check(now, &next);
        tariff_override_ctx_load(ov, &tariff_ctx);
        if (tariff_ctx.d == 0xff && (uint16_t)call_charge_work >= (uint16_t)tariff_ctx.b)
            ui_prompt_mode_flags |= 0x20;
    } while (call_charge_work >= tariff_ctx.b && !(ui_prompt_mode_flags & 0x20));
    call_charge_work = 0;
}

uint16_t tariff_rate_table_scan(void)
{
    int i;
    rate_elt_t *p;

    p = rate_elt_table;
    if (p == 0)
        return 0;
    for (i = 0; i < 0x80; i++) {
        if (p->rsv_0 == 0x0a)
            return p->rate_init_charge;
        p++;
    }
    return 0;
}

uint8_t tariff_nibble_extract_by_index(int idx, uint8_t *buf)
{
    uint8_t r;
    if (buf == 0) {
        error_report(0x3032);
        return 0x81;
    }
    if (idx % 2 == 0)
        r = (*((idx >> 1) + (buf + 1 + 1 + 1 + 0x13)) & 0xf0) >> 4;
    else
        r = *((idx >> 1) + (buf + 1 + 1 + 1 + 0x13)) & 0x0f;
    return r;
}

void tariff_table_init(void)
{
    memset(tariff_blk1.tar6.tbl, 0, 0x13);
    tariff_blk1.tar6.tbl[0].a = rate_elt_cur_ptr->rate_init_period;
    tariff_blk1.f.rate_adjust_word_a = rate_elt_cur_ptr->rate_init_charge;
    if (tariff_blk1.f.tariff_entry0_c != 0xffff)
        tariff_blk1.tar6.tbl[0].c = rate_elt_cur_ptr->rate_init_period;
    tariff_blk1.tar6.tbl[2].a = rate_elt_cur_ptr->rate_addl_period;
    tariff_blk1.f.rate_adjust_word_c = rate_elt_cur_ptr->rate_addl_charge;
    tariff_blk1.f.tariff_sentinel_word = 0xffff;
}
