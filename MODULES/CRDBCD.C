/* CRDBCD.C (MTR1 PBAXS05) -- window 14 5061h-6D23h (7363 B): the card-session block/clear pair and the card bus stop
 * condition, the card record read/verify layer, the BCD record
 * builders, the security-bitmap build/verify and bit scan, the card-session poll task body, the charge-cell
 * bookkeeping, the DES key cache and the serial-range match.  42 C functions in ROM order.  Slotted entries:
 * card_value_decode_4b_table 54E2h (3B22), lrec_rec_time_get 56F7h (3F6C), lrec_rec_matches_prev 571Ah (3BE8),
 * lrec_rec_equals_prev 575Eh (3BE2), lrec_retry_below_limit 57C5h (3F54), lrec_rec_differs_8161 57D8h (3B94),
 * cardslot_tstamp_validate 645Ch (3BDC), call_mode_chg_by_new_mode 6502h (3E1C), card_sess_poll 65A0h (44A0),
 * scard_des_key_cache_clear 67C4h (3DCE), scard_des_key_setup 680Dh (3B28), scard_des_key_is_ready 68ABh (3B2E),
 * line_rec_flag3_find 68C7h (3F2A), charge_flag0_set_notify 6946h (3F24), call_charge_card_check 695Ch (3C06),
 * cfg_charge_cells_clear 6AE2h (3CDE).  Everything else is module-local.
 *
 * Against 2.11 CRDBCD / CRDTYPE (scard_des_key_* half) / CALMODCH (call_mode_chg_by_new_mode):
 *  - the records are the 13-byte lrec_cur / lrec_prev / lrec_ref (8154h / 817Bh / 8161h) pairs; the card is read
 *    back over the bit-banged card bus (window 9) by card_rec_read_bytes into lrec_prev, and the 2.11 card_rec_*
 *    context pointer is gone -- the build/bitmap functions work on lrec_prev directly;
 *  - the two BCD record builders (5801h, 5A06h) differ in which record bytes feed the 9x form (5A06h starts one
 *    byte later); card_rec_classify tries the 5A06h form (serial range lookup), then the 5801h form with
 *    card_sess_flags bit 5 (DES record format) set;
 *  - card_value_decode_4b_table keeps the 2.11 4-cell sum only for the DES record format (flags bit 5); the other
 *    format goes through card_value_decode_by_hit_flags, which picks a weight table by card_type_hit_flags;
 *  - the 2.11 long-unit verify becomes two 16-bit-unit verifies (card_sec_verify_cmp_large for the DES format,
 *    _small for the other, with the weight table chosen by the hit flags); the 2.11 even/odd-inverse bitmap
 *    outputs and card_security_next_set_idx are replaced by the bit scan (card_sec_bit_scan / _step / _start)
 *    that clocks the card bus;
 *  - card_sess_poll is the task body of the card-session state machine (card_sess_state 0 idle, 1 record read,
 *    2 bit scan); call_mode_chg_by_new_mode drops the 2.11 craft-session / call-class tests;
 *  - charge_commit_apply / call_charge_card_check keep the 16-bit charge cells 8113h (flags word), 8115h
 *    (card charge cell) and 8117h (bias).
 * One object: card_rec_read_bytes 5098h calls card_bus_stop_cond 5083h, which has no veneer slot, so the three
 * functions 5061h-5097h (card_sess_block_init 5061h slot 3D44, card_sess_block_clear 5072h slot 3EEE,
 * card_bus_stop_cond 5083h; no 2.11 module) belong to this module.  card_sess_flag1_test 500Eh (CARDSESS.C) is
 * called directly (same bank; it has a slot, so that proves nothing).
 */
#include "TYPES.H"
#include "TASK_IDS.H"
#include "RAMBLKS.H"
#include "RAMVIEWS.H"
#include "KIPC.H"
#include "CARDSEC.H"
#include "CARDSESS.H"
#include "RAMTYPES.H"
#include "GLOBALS.H"
#include "DESSPTBL.H"
#include "NCCSESS.H"
#include "CALREC.H"
#include "CALMODCH.H"
#include "CALGATE.H"
#include "DLAHAND.H"
#include "CALPHNRM.H"
#include "SWPSTATE.H"
#include "SWPCTL.H"
#include "PERTXQ.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
#define call_charge_total (*(int32_t *)&call_charge_total)   /* this module's view of the cell */
#define call_charge_accum_a (*(int32_t *)&call_charge_accum_a)   /* this module's view of the cell */
#define ncc_call_req_cur (*(uint16_t *)&ncc_call_req_cur)   /* this module's view of the cell */

#include <STRING.H>   /* memcpy, memset, memcmp: library calls */

/* ---- RAM and tables this module uses (MTR1 layout) ---- */


/* ---- functions this module calls ---- */
struct des_ks;
extern uint8_t card_bus_shift_in_byte(void);                    /* window 9 */
extern void card_bus_reset(void);
extern void card_bus_idle(void);
extern void card_bus_clk_pulse(void);
extern void card_bus_data_pulse_clk_low(void);
extern void card_bus_clk_low(void);
extern void card_bus_clk_high(void);
extern void card_bus_data_low(void);
extern void card_bus_data_high(void);
extern void delay_loop_alt();                                   /* hand asm, ASM/VFDDLY.ASI (K&R: the ROM passes a default-promoted word) */
extern uint8_t byte_bit_count(uint8_t x);
extern uint8_t bit_prefix_mask(uint8_t count, uint8_t pattern);
extern uint8_t card_type_match_lookup(void);                    /* far w8:52be */

/* MTR1: the card-slot task is 1Dh (2.11 TASK_CARDSLOT = 30h) */

/* ---- functions defined in this module ---- */
void card_sess_block_init(void);
void card_sess_block_clear(void);
void card_bus_stop_cond(void);
void card_rec_read_bytes(uint8_t n);
uint8_t card_rec_classify(void);
uint8_t card_rec_read_verify(uint8_t n);
void bcd_u32_to_packed(uint32_t v, uint8_t *out);
uint8_t digit_value_to_code(uint8_t v);
void bcd_bin_to_packed_3digit(uint8_t v, uint8_t *out);
uint32_t card_bcd_u32_pack_accum(uint32_t v);
int16_t card_value_decode_4b_table(uint8_t *cells);
int16_t card_value_decode_by_hit_flags(uint8_t *cells);
int16_t lrec_rec_time_get(uint8_t *rec);
uint8_t lrec_rec_matches_prev(uint8_t *rec);
uint8_t lrec_rec_equals_prev(uint8_t *rec);
uint8_t lrec_rec_read_match(uint8_t *rec);
uint8_t lrec_retry_below_limit(void);
uint8_t lrec_rec_differs_ref(uint8_t *rec);
void card_record_build_bcd_9x(uint8_t *ctx, uint8_t *out);
void card_record_build_bcd_9x_b(uint8_t *ctx, uint8_t *out);
void card_record_copy_pair_0_7(uint8_t *src, uint8_t *dst);
uint8_t card_sec_bitmap_build(void);
uint8_t card_sec_bit_scan(void);
uint8_t card_sec_bit_step(void);
uint8_t card_sec_bit_scan_start(void);
void card_sec_verify_cmp_large(int units);
void card_sec_verify_cmp_small(int units);
uint8_t card_sec_bitmap_apply_cmp(void);
uint8_t cardslot_tstamp_validate(uint8_t *rec, uint16_t t, uint8_t f);
void call_mode_chg_by_new_mode(uint8_t x);
uint16_t card_sess_poll(uint16_t unused);
void scard_des_key_cache_clear(void);
uint8_t *scard_key_table_addr(uint8_t i);
void scard_des_key_setup(uint8_t slot);
uint8_t scard_des_key_is_ready(uint8_t i);
uint8_t line_rec_flag3_find(void);
void charge_flag0_set_notify(void);
void call_charge_card_check(void);
void charge_commit_apply(uint8_t a);
void cfg_charge_cells_clear(void);
uint8_t card_rec_serial_match(void);
uint8_t card_serial_range_match(const uint8_t *p, uint8_t n, uint8_t key, uint32_t *s);

/* 5061h: open the card-slot session: reset the card-slot task's flags and slots, set card_sess_flags bit 0 */
void card_sess_block_init(void)
{
    task_flags_reset_clr_slots(TASK_CARDSLOT);
    card_sess_flags |= 1;
}

/* 5072h: close it: block the card-slot task, drop bits 0 and 2 */
void card_sess_block_clear(void)
{
    task_block(TASK_CARDSLOT);
    card_sess_flags &= 0xfa;
}

/* 5083h: card bus stop condition (data low, clock low, delay, clock high, data high); no slot */
void card_bus_stop_cond(void)
{
    card_bus_data_low();
    card_bus_clk_low();
    delay_loop_alt(2);
    card_bus_clk_high();
    card_bus_data_high();
}

/* 5098h: read n bytes from the card bus into lrec_prev (after a bus stop condition) */
void card_rec_read_bytes(uint8_t n)
{
    uint8_t *p;

    card_bus_stop_cond();
    p = lrec_prev;
    while (n > 0) {
        *p++ = card_bus_shift_in_byte();
        n--;
    }
}

/* 50d3h: classify the record just read: try the 9x form, then the BCD form; on a type match publish the digits */
uint8_t card_rec_classify(void)
{
    uint8_t i;
    uint8_t buf[10];

    memcpy(buf, card_digits, 10);
    card_sess_flags &= 0xdf;
    card_record_build_bcd_9x_b(lrec_prev, card_type_probe);
    if (card_type_match_lookup()) {
        if (card_rec_serial_match()) {
            card_sess_flags |= 6;
            for (i = 0; i < 10; i++)
                card_digits[i] = card_type_probe[i];
            if (call_kind == 0x0b) {
                if (lrec_rec_time_get(lrec_prev) > 0)
                    memcpy(call_card_digits_snapshot, buf, 10);
            }
            return 1;
        }
    }
    card_sess_flags |= 0x20;
    card_record_build_bcd_9x(lrec_prev, card_type_probe);
    if (card_type_match_lookup()) {
        card_sess_flags |= 6;
        for (i = 0; i < 10; i++)
            card_digits[i] = card_type_probe[i];
        if (call_kind == 0x0b) {
            if (lrec_rec_time_get(lrec_prev) > 0)
                memcpy(call_card_digits_snapshot, buf, 10);
        }
        return 1;
    }
    return 0;
}

/* 51f7h: read the record twice and classify it when both reads agree (up to 4 attempts) */
uint8_t card_rec_read_verify(uint8_t n)
{
    card_rec_read_bytes(n);
    memcpy(lrec_read_buf, lrec_prev, 13);
    do {
        card_rec_read_bytes(n);
        if (memcmp(lrec_read_buf, lrec_prev, 13) == 0)
            return card_rec_classify();
        memcpy(lrec_read_buf, lrec_prev, 13);
    } while (++card_read_retry <= 3);
    return 0;
}

void bcd_u32_to_packed(uint32_t v, uint8_t *out)
{
    uint32_t div = 1000000000UL;
    while (div > 0) {
        uint32_t d = v / div;
        *out = (uint8_t)d << 4;
        v -= d * div;
        div /= 10;
        d = v / div;
        *out |= (uint8_t)d;
        v -= d * div;
        div /= 10;
        out++;
    }
}

uint8_t digit_value_to_code(uint8_t v)
{
    if (v > 9)
        return ((uint8_t)(v + 0xf6)) | 0x10;
    return v;
}

void bcd_bin_to_packed_3digit(uint8_t v, uint8_t *out)
{
    *out = v / 100;
    v -= *out * 100;
    out++;
    *out = v / 10;
    v -= *out * 10;
    *out = (*out << 4) | v;
}

uint32_t card_bcd_u32_pack_accum(uint32_t v)
{
    uint8_t b[5];

    bcd_u32_to_packed(v, b);
    return ((uint32_t)b[1] << 24) + ((uint32_t)b[2] << 16) + ((uint32_t)b[3] << 8) + b[4];
}

int16_t card_value_decode_4b_table(uint8_t *cells)
{
    int i;
    int sum;

    sum = 0;
    if (!(card_sess_flags & 0x20))
        return card_value_decode_by_hit_flags(cells);
    i = 0;
    for (; i < 4; i++) {
        card_val_tmp[i].b = byte_bit_count(cells[i]) >> 1;
        card_val_tmp[i].w = card_unit_weight[i] * card_val_tmp[i].b;
        sum += card_val_tmp[i].w;
    }
    card_val_x = byte_bit_count(cells[4]) * card_unit_weight[4];
    return sum + card_val_x;
}

int16_t card_value_decode_by_hit_flags(uint8_t *cells)
{
    int i;
    int sum;
    const uint16_t *tab;

    i = 0;
    sum = 0;
    memset(card_val_tmp, 0, 15);
    if (card_type_hit_flags & 2) {
        if (card_type_hit_flags & 1) {
            i = 2;
            tab = card_unit_weight_b;
        } else {
            tab = card_unit_weight_a;
        }
    } else {
        tab = card_unit_weight_a;
        if (card_type_hit_flags & 1)
            i = 1;
    }
    for (; i < 5; i++) {
        card_val_tmp[i].w = tab[i] * byte_bit_count(cells[i]);
        sum += card_val_tmp[i].w;
    }
    return sum;
}

int16_t lrec_rec_time_get(uint8_t *rec)
{
    return card_value_decode_4b_table(rec + 8) * card_mult;
}

uint8_t lrec_rec_matches_prev(uint8_t *rec)
{
    if (memcmp(rec, lrec_prev, 8) == 0) {
        if (lrec_rec_time_get(rec) >= lrec_rec_time_get(lrec_prev))
            return 1;
    }
    return 0;
}

uint8_t lrec_rec_equals_prev(uint8_t *rec)
{
    if (memcmp(rec, lrec_prev, 13) == 0)
        return 1;
    return 0;
}

/* 5787h: read the record again and compare it with rec (up to 4 attempts) */
uint8_t lrec_rec_read_match(uint8_t *rec)
{
    do {
        card_rec_read_bytes(13);
        if (memcmp(rec, lrec_prev, 13) == 0)
            return 1;
    } while (++card_read_retry <= 3);
    return 0;
}

uint8_t lrec_retry_below_limit(void)
{
    if (lrec_count_8126 < lrec_count_limit)
        return 1;
    return 0;
}

uint8_t lrec_rec_differs_ref(uint8_t *rec)
{
    if (memcmp(lrec_ref, rec, 8) != 0)
        return 1;
    return 0;
}

void card_record_build_bcd_9x(uint8_t *ctx, uint8_t *out)
{
    uint8_t d;
    uint8_t b[4];
    uint8_t *q;
    uint8_t *c;

    q = ctx + 3;
    c = ctx;
    out[0] = 0x90;
    bcd_bin_to_packed_3digit(c[2], b);
    out[0] |= b[0];
    out[1] = b[1];
    d = digit_value_to_code(q[0] >> 4);
    out[2] = d;
    d = digit_value_to_code((uint8_t)(q[0] & 0x0f));
    out[3] = d;
    bcd_bin_to_packed_3digit(c[1], b);
    out[4] = (b[0] << 4) | (b[1] >> 4);
    out[5] = b[1] << 4;
    bcd_u32_to_packed(((uint32_t)q[1] << 16) + ((uint32_t)q[2] << 8) + q[3], b);
    out[5] |= b[1] >> 4;
    out[6] = (b[1] << 4) | (b[2] >> 4);
    out[7] = (b[2] << 4) | (b[3] >> 4);
    out[8] = (b[3] << 4) | (b[4] >> 4);
    out[9] = (b[4] << 4) | 0x0e;
}

void card_record_build_bcd_9x_b(uint8_t *ctx, uint8_t *out)
{
    uint8_t d;
    uint8_t b[4];
    uint8_t *q;
    uint8_t *c;

    q = ctx + 3;
    c = ctx;
    out[0] = 0x90;
    bcd_bin_to_packed_3digit(q[0], b);
    out[0] |= b[0];
    out[1] = b[1];
    d = digit_value_to_code(q[1] >> 4);
    out[2] = d;
    d = digit_value_to_code((uint8_t)(q[1] & 0x0f));
    out[3] = d;
    bcd_bin_to_packed_3digit(c[1], b);
    out[4] = (b[0] << 4) | (b[1] >> 4);
    out[5] = b[1] << 4;
    bcd_u32_to_packed(((uint32_t)q[2] << 16) + ((uint32_t)q[3] << 8) + *(q + 1 + 1 + 1 + 1), b);
    out[5] |= b[1] >> 4;
    out[6] = (b[1] << 4) | (b[2] >> 4);
    out[7] = (b[2] << 4) | (b[3] >> 4);
    out[8] = (b[3] << 4) | (b[4] >> 4);
    out[9] = (b[4] << 4) | 0x0e;
}

void card_record_copy_pair_0_7(uint8_t *src, uint8_t *dst)
{
    uint8_t *q = src + 3;
    uint8_t *p = src;
    *dst = *p;
    *(dst + 1) = (uint8_t)(q + 0x14);
}

uint8_t card_sec_bitmap_build(void)
{
    int i;
    uint8_t d;
    uint8_t *q;
    uint8_t ok;

    ok = 1;
    if (!(card_sess_flags & 0x20))
        return 1;
    q = lrec_prev + 8;
    memset(card_sec_bm.raw, 0, 10);
    if ((d = (q[0] >> 2 ^ q[0]) & 0x18) != 0) {
        card_sec_bm.raw[0] = d | d << 2;
        card_sec_bm.raw[1] = card_sec_bm.raw[0] & q[0];
        ok = 0;
    }
    for (i = 1; i < 4; i++) {
        if ((d = (*++q >> 4 ^ *q) & 0x0f) != 0) {
            card_sec_bm.raw[2 * i] = d | d << 4;
            ((card_sec_bm.raw + 2 * i))[1] = card_sec_bm.raw[2 * i] & q[0];
            ok = 0;
        }
    }
    return ok;
}

uint8_t card_sec_bit_scan(void)
{
    while (card_scan_byte < 5) {
        do {
            if (card_scan_state == 0 && (card_sec_bm.raw[card_scan_byte * 2] & card_bit_mask_tbl[card_scan_bit])) {
                card_scan_state = 1;
                return 1;
            }
            card_bus_clk_pulse();
            card_scan_state = 0;
        } while (card_scan_bit-- > 0);
        card_scan_bit = 7;
        card_scan_byte++;
    }
    return 0;
}

uint8_t card_sec_bit_step(void)
{
    switch (card_scan_state) {
    case 1:
        if (((card_sec_bm.raw + card_scan_byte * 2))[1] & card_bit_mask_tbl[card_scan_bit])
            card_scan_state = 2;
        break;
    case 2:
        card_scan_state = 1;
        break;
    }
    if (card_scan_state == 2 || card_sec_bit_scan()) {
        card_bus_data_pulse_clk_low();
        task_set_flags(TASK_CARDSLOT, 1, 1);
        return 1;
    }
    return 0;
}

uint8_t card_sec_bit_scan_start(void)
{
    card_rec_read_bytes(8);
    card_scan_byte = 0;
    card_scan_bit = 7;
    card_scan_state = 0;
    return card_sec_bit_step();
}

void card_sec_verify_cmp_large(int units)
{
    int i;
    int t;
    uint8_t avail;
    uint8_t k;
    uint8_t b[5];

    i = 0;
    memset(card_sec_bm.raw, 0, 10);
    memcpy(b, lrec_prev + 8, 5);
    if (!(card_sess_flags & 0x20)) {
        card_sec_verify_cmp_small(units);
        return;
    }
    while (units > 0) {
        if (i < 4) {
            t = byte_bit_count(b[i + 1]) * card_unit_weight[i + 1];
            if (i < 3)
                t >>= 1;
            if (b[i] != 0) {
                if (t <= units) {
                    k = (card_unit_weight[i] - t + units) / card_unit_weight[i];
                    avail = byte_bit_count(b[i]) >> 1;
                    if (k > avail)
                        k = avail;
                    card_sec_bm.raw[2 * i] = b[i] & bit_prefix_mask(k, b[i]) & 0xf0;
                    if (!i)
                        card_sec_bm.raw[2 * i] |= card_sec_bm.raw[2 * i] >> 2;
                    else
                        card_sec_bm.raw[2 * i] |= card_sec_bm.raw[2 * i] >> 4;
                    units -= card_unit_weight[i] * k;
                    if (units < 0) {
                        ((card_sec_bm.raw + 2 * i))[1] = card_sec_bm.raw[2 * i];
                        units += card_unit_weight[i] - t;
                        b[i + 1] = 0xff;
                    }
                }
            }
            i++;
        } else {
            card_sec_bm.f.card_sec_last_cell_bits = bit_prefix_mask(units / card_unit_weight[4], b[4]) & b[4];
            units = 0;
        }
    }
}

void card_sec_verify_cmp_small(int units)
{
    int i;
    int n;
    int t;
    uint8_t avail;
    uint8_t k;
    uint8_t b[5];
    const uint16_t *tab;

    i = 0;
    n = 2;
    memset(card_sec_bm.raw, 0, 10);
    memcpy(b, lrec_prev + 8, 5);
    if (card_type_hit_flags & 2) {
        if (card_type_hit_flags & 1) {
            i = 2;
            n = 1;
            tab = card_unit_weight_b;
        } else {
            tab = card_unit_weight_a;
        }
    } else {
        tab = card_unit_weight_a;
        if (card_type_hit_flags & 1)
            i = 1;
    }
    while (units > 0) {
        if (i < 5 - n) {
            t = byte_bit_count(b[i + 1]) * tab[i + 1];
            if (b[i] != 0) {
                if (t <= units) {
                    k = (tab[i] - t + units) / tab[i];
                    avail = byte_bit_count(b[i]);
                    if (k > avail)
                        k = avail;
                    card_sec_bm.raw[2 * i] = b[i] & bit_prefix_mask(k, b[i]);
                    units -= tab[i] * k;
                    if (units < 0) {
                        ((card_sec_bm.raw + 2 * i))[1] = card_sec_bm.raw[2 * i];
                        units += tab[i] - t;
                        b[i + 1] = 0xff;
                    }
                }
            }
            i++;
        } else {
            card_sec_bm.raw[2 * (5 - n)] = b[5 - n] & bit_prefix_mask(units / tab[5 - n], b[5 - n]);
            units = 0;
        }
    }
}

uint8_t card_sec_bitmap_apply_cmp(void)
{
    int i;

    for (i = 0; i < 5; i++) {
        (lrec_ref + 8)[i] &= ~card_sec_bm.raw[2 * i];
        if (((card_sec_bm.raw + 2 * i))[1] != 0)
            (lrec_ref + 8)[i + 1] |= 0xff;
    }
    return lrec_rec_read_match(lrec_ref);
}

uint8_t cardslot_tstamp_validate(uint8_t *rec, uint16_t t, uint8_t f)
{
    if (card_sess_state == 0 || (card_sess_state == 2 && f)) {
        if (lrec_rec_time_get(rec) >= (int16_t)t) {
            memcpy(lrec_ref, rec, 13);
            card_sec_verify_cmp_large((int16_t)t / card_mult);
            card_read_retry = 0;
            if (lrec_rec_read_match(lrec_ref)) {
                if ((int16_t)t > 0)
                    card_sec_bit_scan_start();
                else
                    task_signal(TASK_CALL_UI_EVENTS, 0x10);
                card_sess_state = 2;
                periph_task_a_start_tmr_4b();
                return 1;
            } else
                return 2;
        } else
            return 2;
    }
    return 0;
}

void call_mode_chg_by_new_mode(uint8_t x)
{
    if (call_flags_a & 0x10) {
        x &= 0xf0;
        if (ui_prompt_mode_flags & 2) {
            if ((call_mode_param_ee22[0] & 0xf0) != x) {
                if (x == 0x60)
                    call_phase = 0x10;
                else if (x == 0x30)
                    call_phase = 3;
                call_record_publish();
                if (ncc_call_req_cur == 0x0200 && (ncc_tx_build_flags & 2))
                    dla_handoff_try_idle_check(1);
                call_kind = 0;
                cardslot_waitcard_timer = 0;
                ui_prompt_mode_flags &= (uint16_t)~4;
                call_last_rate_amount = 0;
                call_mode_set_bit2_dispatch();
                if (call_phase == 0x10) {
                    ui_prompt_mode_flags &= 0xcfff;
                    call_gate_dispatch_check(1);
                }
            }
        }
    }
}

uint16_t card_sess_poll(uint16_t unused)
{
    if (event_grp23.b.queue_events & 8) {
        if (call_input_mode == 2 || call_input_mode == 1)
            return 0;
    }
    if (event_grp23.w & 4) {
        if (card_sess_flag1_test()) {
            switch (card_sess_state) {
            case 0:
                if (!lrec_rec_read_match(lrec_cur)) {
                    if (!card_rec_read_verify(13) || !card_sec_bitmap_build())
                        card_sess_flags &= 0xfd;
                }
                break;
            case 1:
                card_sess_flags &= 0xfd;
                card_sess_state = 0;
                break;
            case 2:
                card_rec_read_bytes(8);
                if (call_kind == 0x0b && memcmp(lrec_ref, lrec_prev, 8) == 0)
                    card_sec_bit_scan_start();
                else {
                    card_sess_flags &= 0xfd;
                    card_sess_state = 0;
                }
                break;
            }
        }
    }
    if (event_grp23.b.queue_events & 8) {
        swipe_sensors_read();
        if (card_cmd_enable_flag) {
            card_sess_state = 0;
            card_read_retry = 0;
            card_bus_reset();
            if (card_rec_read_verify(13)) {
                if (!card_sec_bitmap_build()) {
                    card_sec_bit_scan_start();
                    card_sess_state = 1;
                } else {
                    if (call_flags_8c80 & 0x20) {
                        if (call_event_flags & 0x20)
                            call_mode_chg_by_new_mode(0x60);
                        task_signal(TASK_CALL_STATE, 0x2000);
                        swipe_disable();
                    }
                }
            }
            lrec_count_8127++;
        } else {
            card_sess_flags &= 0xfd;
            card_sess_state = 0;
            task_clear_flags(TASK_CARDSLOT, 1);
            card_bus_idle();
            cfg_charge_flags_8113 &= 0xfff8;
        }
    }
    if (event_grp23.w & 2) {
        card_sess_flags &= 0xfd;
        task_signal(TASK_CALL_UI_EVENTS, 0x100);
    }
    if (event_grp0.b.ctl_events & 1) {
        card_bus_idle();
        if (!card_sec_bit_step()) {
            switch (card_sess_state) {
            case 1:
                task_signal(TASK_CARDSLOT, 8);
                break;
            case 2:
                if (card_sec_bitmap_apply_cmp()) {
                    if (lrec_rec_time_get(lrec_prev) == lrec_rec_time_get(lrec_ref)) {
                        card_read_retry = 0;
                        if (cfg_charge_flags_8113 & 2)
                            charge_commit_apply(1);
                        else
                            task_signal(TASK_CALL_UI_EVENTS, 0x10);
                        break;
                    }
                }
                if (++card_read_retry <= 3) {
                    card_sec_bit_scan_start();
                } else if (cfg_charge_flags_8113 & 2) {
                    charge_commit_apply(0);
                    card_read_retry = 0;
                } else
                    task_signal(TASK_CALL_UI_EVENTS, 0x100);
                break;
            }
        }
    }
    return 0;
}

void scard_des_key_cache_clear(void)
{
    uint8_t i;
    for (i = 0; i < 8; i++)
        des_key_cache[i][0] = 0;
}

uint8_t *scard_key_table_addr(uint8_t i)
{
    return scard_key_tab[i];
}

void scard_des_key_setup(uint8_t slot)
{
    uint8_t buf[8];
    uint8_t i;
    if (slot < 8) {
        memcpy(buf, scard_key_table_addr(slot), 8);
        for (i = 0; i < 8; i++)
            buf[i] ^= des_key_xor_tbl[i];
        des_key_schedule(buf, (struct des_ks *)&des_key_cache[slot][1]);
        des_key_cache[slot][0] = 1;
    }
}

uint8_t scard_des_key_is_ready(uint8_t i)
{
    return des_key_cache[i][0];
}

uint8_t line_rec_flag3_find(void)
{
    uint8_t r = 0;
    int j;

    call_last_key_8119 = 0xff;
    if (ncc_queue_slot_flag80_test(0x37)) {
        for (j = 0; j < 10; j++) {
            if (*((uint16_t)j * 0x39 + line_records.raw + 0x33 + 4) & 8)
                break;
        }
        if (j != 10) {
            r = 1;
            call_last_key_8119 = j;
        }
    }
    return r;
}

void charge_flag0_set_notify(void)
{
    cfg_charge_flags_8113 |= 1;
    task_signal(TASK_UI_CALL_INPUT, 0x1000);
}

void call_charge_card_check(void)
{
    int16_t t;

    t = lrec_rec_time_get(lrec_cur);
    if (t > 0) {
        if (lrec_rec_differs_ref(lrec_cur))
            cfg_charge_flags_8113 |= 8;
        if (cardslot_tstamp_validate(lrec_cur, t, 1) == 1) {
            cfg_charge_flags_8113 &= 0xfffe;
            cfg_charge_flags_8113 |= 2;
            task_signal(TASK_UI_CALL_INPUT, 0x1000);
            cfg_charge_cell_8115 = t;
        } else
            cfg_charge_flags_8113 &= 0xfff7;
    }
}

void charge_commit_apply(uint8_t a)
{
    if (a) {
        if (cfg_charge_flags_8113 & 8) {
            cfg_charge_flags_8113 &= 0xfff7;
            if (call_charge_total > 0) {
                call_charge_accum_a += call_charge_total;
                if (cfg_charge_flags_8113 & 0x80)
                    call_charge_accum_a += (int32_t)cfg_charge_bias_8117;
            }
            snapshot_save_or_restore();
            call_record_snapshot_save();
            call_flags_8a4a |= 1;
            call_charge_accum_a = (int32_t)cfg_charge_cell_8115;
        }
        cfg_charge_flags_8113 &= 0xfffd;
        cfg_charge_flags_8113 |= 0x84;
        cfg_charge_bias_8117 += cfg_charge_cell_8115;
        call_last_rate_amount -= cfg_charge_cell_8115;
        task_signal(TASK_UI_CALL_INPUT, 0x1000);
    } else {
        cfg_charge_flags_8113 &= 0xfffd;
        cfg_charge_flags_8113 |= 1;
        cfg_charge_cell_8115 = 0;
        task_signal(TASK_UI_CALL_INPUT, 0x1000);
    }
}

void cfg_charge_cells_clear(void)
{
    cfg_charge_flags_8113 = 0;
    cfg_charge_bias_8117 = 0;
    cfg_charge_cell_8115 = 0;
}

uint8_t card_rec_serial_match(void)
{
    uint8_t x;
    uint8_t r;
    uint8_t b[5];
    uint8_t *p;
    uint8_t s[4];

    x = lrec_prev[1] & 0x1f;
    p = lrec_prev + 3;
    memset(b, 0x20, 5);
    bcd_u32_to_packed(((uint32_t)p[2] << 16) + ((uint32_t)p[3] << 8) + *(p + 1 + 1 + 1 + 1), b);
    s[0] = b[4];
    s[1] = b[3];
    s[2] = b[2];
    s[3] = b[1];
    s[3] += 0x30;
    s[2] += 0x30;
    s[1] += 0x30;
    s[0] += 0x30;
    r = card_serial_range_match((const uint8_t *)0xaaf9, 0x2c, x, (uint32_t *)s);
    if (r == 0) {
        if (ncc_queue_slot_flag80_test(0x50))
            r = card_serial_range_match((const uint8_t *)0xbcad, 0x58, x, (uint32_t *)s);
    }
    return r;
}

uint8_t card_serial_range_match(const uint8_t *p, uint8_t n, uint8_t key, uint32_t *s)
{
    uint8_t i;
    uint8_t k;
    uint32_t lo;
    uint32_t hi;

    for (i = 0; i < n; i++) {
        k = (*p++ + 0xd0) & 0x1f;
        if (k == key) {
            ((uint8_t *)&lo)[3] = *p++;
            ((uint8_t *)&lo)[2] = *p++;
            ((uint8_t *)&lo)[1] = *p++;
            ((uint8_t *)&lo)[0] = *p++;
            ((uint8_t *)&hi)[3] = *p++;
            ((uint8_t *)&hi)[2] = *p++;
            ((uint8_t *)&hi)[1] = *p++;
            ((uint8_t *)&hi)[0] = *p++;
            if (*s >= lo && *s <= hi)
                return 1;
        } else
            p += 8;
    }
    return 0;
}
