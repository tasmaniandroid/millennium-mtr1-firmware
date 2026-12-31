/* SWPTRK2.C -- Swipe card session: Luhn check, nibble pack, track-2 expiry YYMM parse and digit pack,
 * swipe session run (pack the CDR/call digit buffers) and swipe session begin (window 12, 62D2h-70A8h).
 * 7 C functions.
 * 2.11 counterpart: SWPTRK2.C.  MTR1 differences: the card-type table rows are 33 bytes with ten 2-byte prefix
 * entries (RAMBLKS.H card36); the call-class record flags are read from call_class_rows (20h-byte rows);
 * the CDR card-bin record takes the expiry word before the BIN word; swipe_session_run appends the four
 * trailing digits to the call-card digit buffer; swipe_begin is 1532 bytes (2.11: 1664, kept there as assembly) and the swipe session
 * state-reset / hold-request / dial-follow-up functions of the 2.11 module are not in this module.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDTYPE.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "KIPC.H"
#include "LRCSTATE.H"
#include "CARDSESS.H"
#include "CALCLTBL.H"
#include "CALTONE.H"
#include "SWPTRK2.H"

#include <STRING.H>


/* ---- functions this module calls ---- */

/* a6b1: call-class records of 0x20 bytes (flags at +1Ah) */

/* ---- functions defined in this module ---- */
uint16_t luhn_check(uint8_t mode);
void pack_nibbles_to_bytes(uint8_t n, uint8_t *src, uint8_t *dst);
uint16_t track2_parse_expiry_yymm(uint8_t *p);
void track2_pack_digits(uint8_t *p, uint8_t idx, uint8_t mode);
void swipe_session_run(void);
void swipe_bufs_init(void);
uint8_t swipe_begin(void);

uint16_t luhn_check(uint8_t mode)
{
    uint8_t par;
    uint8_t chk;
    uint8_t sum;
    uint8_t dbl;
    uint8_t i;
    uint8_t *p;
    uint16_t ret;
    ret = 0;
    sum = 0;
    if (mode == 1 || mode == 8)
        par = 1;
    else
        par = 0;
    p = swipe_char_buf + swipe_rx_fs_idx - 1 - 1;
    chk = *p--;
    chk &= 0x0f;
    for (i = 1; i <= (uint8_t)(swipe_rx_fs_idx - 3); i++) {
        if (((i & 1) ^ par) == 1) {
            dbl = (*p-- & 0x0f) * 2;
            if (dbl >= 10)
                sum += dbl % 10 + 1;
            else
                sum += dbl;
        } else
            sum += *p-- & 0x0f;
    }
    sum = 10 - sum % 10;
    if (sum == 10)
        sum = 0;
    if (sum != chk)
        ret = 1;
    else
        ret = 0;
    return ret;
}

void pack_nibbles_to_bytes(uint8_t n, uint8_t *src, uint8_t *dst)
{
    uint8_t half;
    uint8_t t;
    uint8_t i;
    half = n >> 1;
    for (i = 1; i <= half; i++) {
        t = *src++ & 0x0f;
        t <<= 4;
        t |= *src++ & 0x0f;
        *dst++ = t;
    }
    if (n & 1) {
        t = *src++ & 0x0f;
        t <<= 4;
        *dst &= 0x0f;
        *dst |= t;
    }
}

uint16_t track2_parse_expiry_yymm(uint8_t *p)
{
    uint8_t d;
    uint8_t t;
    uint16_t ym;
#define Y (((uint8_t *)&ym)[1])
#define M (((uint8_t *)&ym)[0])
    d = *p++ & 0x0f;
    if (d > 9)
        swipe_rx_err_bits |= 0x20;
    t = d * 10;
    d = *p++ & 0x0f;
    if (d > 9)
        swipe_rx_err_bits |= 0x20;
    t += d;
    Y = t;
    d = *p++ & 0x0f;
    if (d > 1)
        swipe_rx_err_bits |= 0x20;
    t = d * 10;
    d = *p++ & 0x0f;
    if (d > 9)
        swipe_rx_err_bits |= 0x20;
    t += d;
    M = t;
    if (Y <= 50)
        Y += 100;
    if (Y > 150)
        swipe_rx_err_bits |= 0x20;
    if (M > 12)
        swipe_rx_err_bits |= 0x20;
    return ym;
}

void track2_pack_digits(uint8_t *p, uint8_t idx, uint8_t mode)
{
    uint16_t T;
    uint16_t W;
    uint8_t found;
    uint8_t j;
#define TH (((uint8_t *)&T)[1])
#define TL (((uint8_t *)&T)[0])
#define WH (((uint8_t *)&W)[1])
#define WL (((uint8_t *)&W)[0])
    WH = card_type_tbl.card36[idx].ent[0].a;
    WL = card_type_tbl.card36[idx].ent[0].b;
    if (W) {
        if ((*p & 0x0f) != 0x0d) {
            if (*p) {
                TH = *p++ & 0x0f;
                TH = TH << 4;
                TH = *p++ & 0x0f | TH;
                TL = *p++ & 0x0f;
                TL = TL << 4;
                TL = TL | 0x0e;
                track2_pack_lo_nibble = TL;
                track2_pack_hi_nibble[0] = TH;
                swipe_track2_pack_word = T;
                found = 0;
                j = 0;
                while (found != 1) {
                    WH = card_type_tbl.card36[idx].ent[j].a;
                    WL = card_type_tbl.card36[idx].ent[j].b;
                    if (mode) {
                        if (W == T)
                            found = 1;
                        else if (!W || j >= 10) {
                            found = 1;
                            swipe_rx_validate_flags |= 0x10;
                            swipe_rx_err_bits = 0;
                        }
                    } else {
                        if (W == T) {
                            found = 1;
                            swipe_rx_validate_flags |= 0x10;
                            swipe_rx_err_bits = 0;
                        } else if (!W || j >= 10)
                            found = 1;
                    }
                    j++;
                }
            } else
                swipe_rx_err_bits |= 0x20;
        }
    } else {
        track2_pack_hi_nibble[0] = 0xee;
        track2_pack_lo_nibble = 0xee;
    }
#undef TH
#undef TL
#undef WH
#undef WL
}

void swipe_session_run(void)
{
    uint8_t *src;
    uint8_t *dst;
    uint8_t n;
    uint8_t i;
    dial_pack_flag_f930 = 0;
    swipe_bufs_init();
    if (dial_pack_flags_8a9c & 0x01) {
        dial_pack_flag_f930 = 1;
        src = swipe_char_buf;
        dst = card_swipe_field_buf;
        n = swipe_rx_es_idx + 1;
        pack_nibbles_to_bytes(n, src, dst);
    }
    if (line_sub == 9) {
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) {
            call_flags_8aa3 |= 0x04;
            task_signal(TASK_CALL_STATE, 0x2000);
        }
    }
    if (!(dial_pack_flags_8a9c & 0x08)) {
        if (!(call_class_rows[coin_class_idx][0x1a] & 1)) {
            if (call_coin_route_pending)
                task_signal(TASK_CALL_STATE, 0x2000);
        }
    }
    src = swipe_char_buf;
    src++;
    dst = card_digits;
    n = swipe_rx_fs_idx - 2;
    pack_nibbles_to_bytes(n, src, dst);
    if (dial_pack_flag_f930 == 0) {
        memcpy(cdr_card_const_rec, track2_pack_hi_nibble, 2);
        cdr_card_bin_rec.raw[0] = swipe_expiry_word.b.swipe_session_rec_byte_a;
        cdr_card_bin_rec.f.cdr_card_bin_lo = swipe_expiry_word.b.lo;
        cdr_card_bin_rec.f.cdr_swipe_byte_rec[0] = card_bin_8a4f.b.swipe_session_rec_byte_b;
        cdr_card_bin_rec.f.cdr_swipe_x958e_lo = card_bin_8a4f.b.lo;
        cdr_accum_state_flags = 0;
        if (card_trailing_digits_4[0])
            pack_nibbles_to_bytes(4, &card_trailing_digits_4[0], (cdr_card_digits2_rec.raw + 0));
        else {
            cdr_card_digits2_rec.raw[0] = 0xee;
            cdr_card_digits2_rec.f.cdr_swipe_flag_empty = 0xee;
        }
    } else {
        cdr_accum_state_flags = 1;
        pack_nibbles_to_bytes(2, swipe_char_buf, cdr_card_digits_rec);
    }
    if (card_trailing_digits_4[0])
        pack_nibbles_to_bytes(4, &card_trailing_digits_4[0], (cdr_pin_digits_rec.raw + 0));
    else {
        cdr_pin_digits_rec.raw[0] = 0xee;
        cdr_pin_digits_rec.f.cdr_swipe_flag2_empty = 0xee;
    }
    if (!(dial_pack_flags_8a9c & 0x08)) {
        src = swipe_char_buf;
        src++;
        dst = call_card_digits_out;
        n = swipe_rx_fs_idx - 2;
        if (line_sub == 1 || line_sub == 8) {
            n -= 5;
            src += 4;
        }
        if (line_sub == 5 || line_sub == 9) {
            n -= 7;
            src += 6;
        }
        for (i = 0; i < n; i++) {
            call_card_digits_out[i] = *src++ & 0x0f;
            if (call_card_digits_out[i] == 0)
                call_card_digits_out[i] = 10;
        }
        /* MTR1: the four trailing digits follow the card number */
        src = card_trailing_digits_4;
        if (*src) {
            for (i = 0; i < 4; i++) {
                call_card_digits_out[n] = *src++ & 0x0f;
                if (call_card_digits_out[n] == 0)
                    call_card_digits_out[n] = 10;
                n++;
            }
        }
    }
}

uint8_t swipe_begin(void)
{
    uint8_t *p;
    uint8_t *q;
    uint8_t *p2;
    uint8_t exp3[3];   /* unpacked track-2 prefix digits, filled through q */
    uint8_t n;
    uint8_t k;
    uint8_t i;
    uint8_t found;
    uint8_t r;
    uint8_t m;
    uint16_t t;
    uint32_t A;
    uint32_t B;
    uint32_t C;
    int16_t D;
    uint16_t ym;
    uint16_t now;
    swipe_rx_validate_flags = 0;
    ram_u8_8a57 = 0;
    dial_pack_flags_8a9c = 0;
    ram_u16_8955 = 0;
    call_mode_sel_code = 0xff;
    dial_class_flags_8952 = 0;
    p = swipe_char_buf;
    p++;
    q = exp3;
    n = 6;
    A = 0;
    B = 0;
    C = 0;
    pack_nibbles_to_bytes(n, p, q);
    ((uint8_t *)&A)[2] = exp3[0];
    ((uint8_t *)&A)[1] = exp3[1];
    ((uint8_t *)&A)[0] = exp3[2];
    i = 0;
    n = 0x13;
    found = 0;
    while (found != 1) {
        for (k = 0; k < 3; k++) {
            ((uint8_t *)&B)[2 - k] = card_type_tbl.card36[i].r0[k];
            ((uint8_t *)&C)[2 - k] = card_type_tbl.card36[i].r1[k];
        }
        if (A <= C) {
            if (A >= B) {
                swipe_rx_validate_flags = 0;
                swipe_rx_err_bits = 0;
                line_sub = card_type_tbl.card36[i].t6;
                dial_pack_flags_8a9c = card_type_tbl.card36[i].f;
                if (line_sub != 1) {
                    if (swipe_rx_fs_idx >= swipe_rx_es_idx)
                        swipe_rx_err_bits |= 0x20;
                }
                if (line_sub == 1) {
                    if (swipe_rx_fs_idx < swipe_rx_es_idx)
                        swipe_rx_err_bits |= 0x20;
                }
                r = luhn_check(line_sub);
                if (r)
                    swipe_rx_validate_flags |= 2;
                if (line_sub == 10) {
                    if (!card_sess_flag1_test()) {
                        swipe_rx_validate_flags |= 1;
                        found = 1;
                    }
                }
                now = 0;
                ((uint8_t *)&now)[1] = rtc_date_time_bytes.raw[0];
                ((uint8_t *)&now)[0] = rtc_date_time_bytes.raw[1];
                t = card_type_tbl.card36[i].b8;
                p2 = swipe_char_buf + (uint8_t)(swipe_rx_fs_idx - 1) + t;
                if (t) {
                    if (*p2) {
                        ym = track2_parse_expiry_yymm(p2);
                        D = now - ym;
                        swipe_expiry_word.w = ym;
                        if (D > 0)
                            swipe_rx_validate_flags |= 4;
                    } else
                        swipe_rx_err_bits |= 0x20;
                } else {
                    swipe_expiry_word.w = 0;
                    if ((*p2 & 0x0f) == 0x0d)
                        p2++;
                }
                if (line_sub == 6)
                    p2 = swipe_char_buf + (uint8_t)(swipe_rx_fs_idx - 1);
                if ((*p2 & 0x0f) == 0x0d)
                    p2++;
                else
                    p2 += 4;
                m = dial_pack_flags_8a9c & 2;
                track2_pack_digits(p2, i, m);
                t = card_type_tbl.card36[i].b9;
                if (t) {
                    p2 = swipe_char_buf + (uint8_t)(swipe_rx_fs_idx - 1) + t;
                    if (*p2) {
                        ym = track2_parse_expiry_yymm(p2);
                        D = now - ym;
                        card_bin_8a4f.w = ym;
                        if (D < 0)
                            swipe_rx_validate_flags |= 8;
                    } else
                        swipe_rx_err_bits |= 0x20;
                } else
                    card_bin_8a4f.w = 0;
                if (swipe_rx_validate_flags || swipe_rx_err_bits) {
                    swipe_expiry_word.w = 0;
                    card_bin_8a4f.w = 0;
                    now = 0;
                    track2_pack_hi_nibble[0] = 0xee;
                    track2_pack_lo_nibble = 0xee;
                } else {
                    for (k = 0; k < 4; k++)
                        card_trailing_digits_4[k] = 0;
                    for (k = 0; k < 0x0b; k++)
                        card_digit_field_11[k] = 0;
                    t = card_type_tbl.card36[i].b10;
                    if (t) {
                        p2 = swipe_char_buf + (uint8_t)(swipe_rx_fs_idx - 1) + t;
                        if (line_sub != 9) {
                            for (k = 0; k < 4; k++)
                                card_trailing_digits_4[k] = *p2++;
                        } else {
                            for (k = 0; k < 0x0b; k++) {
                                card_digit_field_11[k] = *p2++ & 0x0f;
                                if (card_digit_field_11[k] == 0)
                                    card_digit_field_11[k] = 10;
                            }
                        }
                    }
                    call_mode_sel_code = card_type_tbl.card36[i].b20;
                    carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
                    dial_class_enable_flag = dial_class_flags_8952 & 1;
                    if (dial_class_enable_flag)
                        call_mode_sel_src = card_type_tbl.card36[i].b20;
                    call_coin_route_pending = dial_class_flags_8952 & 0x80;
                    coin_class_idx = call_mode_arg_8951;
                    card_slot_aux_byte = card_type_tbl.card36[i].b1f;
                    swipe_session_run();
                    found = 1;
                    swipe_rx_validate_flags = 0;
                    swipe_rx_err_bits = 0;
                    card_type_idx = i;
                }
            }
        }
        if (i == n) {
            if (swipe_rx_validate_flags == 0) {
                if (found == 0)
                    swipe_rx_validate_flags |= 1;
            }
            found = 1;
        }
        i++;
    }
    if (swipe_rx_validate_flags == 0) {
        if (call_mode_sel_code != 0xff) {
            if ((call_flags_a & 8) || dial_class_variant == 2) {
                if (!call_flag_bit_test())
                    swipe_rx_validate_flags |= 0x20;
            }
        }
    }
    return swipe_rx_validate_flags;
}

void swipe_bufs_init(void)
{
    uint8_t i;
    for (i = 0; i < 0x14; i++)
        card_swipe_field_buf[i] = 0xee;
    for (i = 0; i < 0x0a; i++)
        card_digits[i] = 0xee;
    for (i = 0; i < 0x18; i++)
        call_card_digits_out[i] = 0;
    cdr_pin_digits_rec.raw[0] = 0xee;
    cdr_pin_digits_rec.f.cdr_swipe_flag2_empty = 0xee;
}
