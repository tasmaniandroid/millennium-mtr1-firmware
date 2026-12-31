/* CRDTYPE.C (MTR1 PBAXS05) -- window 8 52BEh-58CFh: card-type table lookup against the previous card record
 * (lrec_prev, 817bh) and the DES check value.  6 C functions.
 *
 * Against 2.11 CRDTYPE: the lookup and the three matchers take no record pointer (they read lrec_prev, 817bh, and
 * the 3-byte probe at 8a85h), the type table has 21h-byte entries (2.11 24h), and the nibble-table match no longer
 * stores card_type_match_word.  card_type_match_lookup sets bit0 of call_flags_9540 and copies the entry's
 * flags byte to dial_pack_flags_9586 on a hit.  The DES-check matcher (5451h) has a second, non-DES branch (card_sess_flags
 * bit5 clear) that classifies the record's byte 4 (0xb0 / 0xa0 prefix) into card_type_hit_flags (8112h).  The
 * 2.11 scard_des_key_* helpers are not in this object: they are far (w14:680d, 68abh), as is des_encrypt_block (w16:700e).
 */
#include "TYPES.H"
#include "KTIME.H"
#include "CRDBCD.H"
#include "DESSPTBL.H"

/* ---- RAM and tables this module uses (MTR1 layout) ---- */
/* one card-type table entry, 0x21 bytes (2.11: 0x24) */
struct card_type_sub {
    uint8_t a[6];        /* +00 DES check selectors (0f = unused, high nibble = prefix, low nibble = key slot) */
    uint8_t b[8];        /* +06 nibble-table selectors, two per byte */
    uint8_t t[5];        /* +0e prefix bytes */
    uint8_t pad_t;
};
struct card_type_rec {
    uint8_t lo[3];       /* +00 low end of the BCD range, big-endian */
    uint8_t hi[3];       /* +03 high end */
    uint8_t pad6;
    uint8_t flags7;      /* +07 bit1: prefix test is positive (clear: inverted) */
    uint8_t pad8[3];
    struct card_type_sub sub;   /* +0b */
    uint8_t aux;         /* +1f copied to card_slot_aux_byte by the 1f prefix match */
    uint8_t pad_end;
};
extern struct card_type_rec card_type_tbl[0x20];        /* e679 */
extern uint16_t card_type_nibble_tbl[];             /* e635  2-byte entries */
extern uint8_t lrec_prev[13];                           /* 817b  previous card record */
extern uint8_t card_type_probe[];                      /* 8a85  key being looked up, one byte per entry of a[] reversed */
extern uint8_t card_sess_flags;                         /* 812c  bit5: DES record format */
extern uint8_t card_type_hit_flags;                     /* 8112 */
extern uint8_t card_mult;                               /* 8120  unit multiplier */
extern uint8_t call_flags_8aa3;                         /* 8aa3 */
extern uint8_t dial_pack_flags_8a9c;                    /* 8a9c */
extern uint8_t card_slot_aux_byte;                      /* 8a58 */
extern uint8_t des_key_cache[][0x81];                    /* 8188  0x81-byte DES key cache records, byte0 = ready */
extern const uint8_t card_mult_lut[4];                  /* 3958  resident CONST pool */

/* ---- functions this module calls ---- */

#include <STRING.H>   /* memcpy: library calls */

/* ---- functions defined in this module ---- */
uint8_t card_type_match_lookup(void);
uint8_t card_type_scard_des_check(uint8_t n);
uint8_t card_type_match_nibble_table(uint8_t n);
uint8_t card_type_prefix_match_e0(uint8_t n);
uint8_t card_type_prefix_match_1f(uint8_t n);
uint8_t scard_des_encrypt(uint8_t slot);

uint8_t card_type_match_lookup(void)
{
    uint8_t n;
    uint8_t i;
    uint8_t found;
    uint32_t A;
    uint32_t B;
    uint32_t C;
    n = 0;
    A = 0;
    B = 0;
    C = 0;
    found = 0;
    call_flags_8aa3 &= 0xfe;
    for (i = 0; i < 3; i++)
        ((uint8_t *)&C)[2 - i] = card_type_probe[i];
    while (n != 0x14 && found != 1) {
        for (i = 0; i < 3; i++) {
            ((uint8_t *)&A)[2 - i] = card_type_tbl[n].lo[i];
            ((uint8_t *)&B)[2 - i] = card_type_tbl[n].hi[i];
        }
        if (C >= A && C <= B) {
            if (card_type_scard_des_check(n))
                if (card_type_match_nibble_table(n))
                    if (card_type_prefix_match_1f(n)) {
                        found = 1;
                        call_flags_8aa3 |= 1;
                        dial_pack_flags_8a9c = card_type_tbl[n].flags7;
                    }
        }
        n++;
    }
    return found;
}

uint8_t card_type_scard_des_check(uint8_t n)
{
    uint8_t found;
    uint8_t i;
    uint8_t t;
    uint8_t r;
    uint8_t *p = lrec_prev;
    uint8_t *q;
    i = 0;
    found = 0;
    while (i < 6 && found != 1) {
        t = card_type_tbl[n].sub.a[i];
        if (t != 0x0f) {
            q = p + 3;
            if (!(card_sess_flags & 0x20))
                q = p + 4;
            if ((t & 0xf0) == (*q & 0xf0)) {
                if (!(card_sess_flags & 0x20)) {
                    card_type_hit_flags = 0;
                    q = p + 4;
                    if ((*q & 0xb0) == 0xb0) {
                        card_type_hit_flags |= 2;
                        if ((*q & 0x08) == 0x08)
                            card_type_hit_flags |= 1;
                        found = 1;
                    } else if ((*q & 0xa0) == 0xa0) {
                        if ((*q & 0x06) == 0x06)
                            card_type_hit_flags |= 1;
                        found = 1;
                    }
                } else {
                    r = scard_des_encrypt(card_type_tbl[n].sub.a[i] & 0x0f);
                    q = p + 7;
                    if (r == *q)
                        found = 1;
                }
            }
        }
        i++;
    }
    return found;
}

uint8_t card_type_match_nibble_table(uint8_t n)
{
    uint8_t found;
    uint8_t t;
    uint8_t buf[2];
    uint8_t j;
    uint8_t mask;
    uint8_t i;
    uint8_t k;
    int16_t w;
    uint8_t bits;
    int16_t val;
    uint8_t *p = lrec_prev;
    uint8_t *q;
    uint8_t x;
    q = p + 3;
    x = *q;
    if (!(card_sess_flags & 0x20)) {
        q = p + 4;
        x = (*q >> 4) & 0x0f;
    }
    j = 0;
    k = 0;
    w = 0;
    i = 0;
    found = 0;
    while (i < 8 && found != 1) {
        if (j == 0)
            mask = 0xf0;
        else
            mask = 0x0f;
        if ((x & 0x0f) == k) {
            if ((t = card_type_tbl[n].sub.b[i] & mask) != mask) {
                if (j == 0)
                    t = (t >> 4) & 0x0f;
                memcpy(buf, &card_type_nibble_tbl[t], 2);
                val = buf[0];
                val = (val << 8) | buf[1];
                bits = val & 3;
                w = (val >> 2) & 0x3fff;
                if (card_value_decode_4b_table(lrec_prev + 8) <= w) {
                    found = 1;
                    card_mult = card_mult_lut[bits];
                }
            }
        }
        if (++j >= 2) {
            j = 0;
            i++;
        }
        k++;
    }
    return found;
}

uint8_t card_type_prefix_match_e0(uint8_t n)
{
    uint8_t found;
    uint8_t i;
    i = 0;
    found = 0;
    while (found != 1 && i < 5) {
        if ((card_type_tbl[n].sub.t[i] & 0xe0) == (lrec_prev[1] & 0xe0))
            found = 1;
        i++;
    }
    if (!(card_type_tbl[n].flags7 & 2))
        found = (found == 0);
    return found;
}

uint8_t card_type_prefix_match_1f(uint8_t n)
{
    uint8_t found;
    uint8_t i;
    i = 0;
    found = 0;
    while (i < 5 && found != 1) {
        if ((card_type_tbl[n].sub.t[i] & 0x1f) == (lrec_prev[1] & 0x1f)) {
            found = 1;
            card_slot_aux_byte = card_type_tbl[n].aux;
        }
        i++;
    }
    if (!(card_type_tbl[n].flags7 & 2))
        found = (found == 0);
    return found;
}

uint8_t scard_des_encrypt(uint8_t slot)
{
    uint8_t out[8];
    uint8_t blk[8];
    wdog_strobe();
    if (!scard_des_key_is_ready(slot))
        scard_des_key_setup(slot);
    memcpy(blk, lrec_prev, 7);
    blk[7] = 0xff;
    des_encrypt_block(&des_key_cache[slot][1], blk, out);
    return out[0];
}
