/* HWP40B3C.C -- MTR1 (PBAXS05) window 11, 788Eh-7C04h: speech/message table expansion -- the UI message request
 * wrapper, the recursive message table entry expander and the table selector.
 * 3 C functions.  2.11 counterpart: HWP40B3.C (ui_msg_request_4_a0, msg_table_expand_entry,
 * msg_table_select_and_expand); the other two 2.11 functions of that module are the object HWP40B3B.
 *
 * MTR1 differences from 2.11:
 *  Amounts are 16-bit cells (call_credit_amount 8596h, call_charge_accum_b 85D1h) and the default entry is a
 *    16-bit cell (86E7h): the limits 8FCh / 100 / 200 compare as signed words; the cap value is 898h.
 *  msg_table_expand_entry is slotless and takes a byte index (the callers push a zero-extended byte).
 *  New case 6 of the expand switch (7A21h): the currency symbol pair from the amount format record at C640h
 *    (byte +4 selects the pair in the table at 38CCh when flag bit 0 of byte +7 is set, else the first pair).
 *  msg_table_select_and_expand: byte index; indexes >= A0h use the default table (36EEh) with idx + 60h (2.11
 *    idx - A0h); otherwise one of two tables (36F8h, 37E2h) by ui_language (2.11 four tables by
 *    config_sel_msg_current).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "RAMTYPES.H"
#include "GLOBALS.H"
#include "UISLOT.H"
#include "PERTXQ.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
struct amount_fmt_rec_v { uint8_t sym[4]; uint8_t sym_sel; uint8_t width; uint8_t decimals; uint8_t flags; };
#define amount_fmt_cfg (*(struct amount_fmt_rec_v *)&amount_fmt_cfg)   /* amount_fmt_cfg: this module's view of the cell */

/* ---- functions this module calls ---- */

/* ---- RAM cells and constants not in the headers ---- */
#define msg_table_expand_ptr (*(int16_t * *)&msg_table_expand_ptr)   /* this module's view of the cell */
   /* c640 */
extern const uint8_t msg_pair_tab_dflt[10];             /* 36ee  resident CONST */
extern const uint8_t msg_pair_tab_0[234];               /* 36f8  resident CONST */
extern const uint8_t msg_pair_tab_1[234];               /* 37e2  resident CONST */
extern const uint8_t msg_currency_tab[30];              /* 38cc  resident CONST: currency symbol pairs */
extern const uint8_t msg_char_map[23];                  /* 38ea  resident CONST */

/* ---- functions defined in this module ---- */
void ui_msg_request_4_a0(void);
void msg_table_expand_entry(uint8_t idx);
void msg_table_select_and_expand(uint8_t idx);

void ui_msg_request_4_a0(void) { ui_msg_request(4, 0xa0); }

void msg_table_expand_entry(uint8_t idx)
{
    uint8_t *p;
    uint8_t *q;
    struct amount_fmt_rec_v *f;

    p = (uint8_t *)((idx << 1) + msg_table_base_ptr);
    do {
        if (*p & 0x40) {
            switch (p[1]) {
            case 0:
                if (tariff_ctx.d != 0xff && tariff_ctx.d != 0) {
                    if (tariff_ctx.d == 1)
                        msg_table_expand_entry(0x37);
                    else
                        msg_table_expand_entry(0x39);
                }
                break;
            case 1:
                if (tariff_ctx.d != 0xff && tariff_ctx.d != 0) {
                    if (tariff_ctx.d == 1)
                        msg_table_expand_entry(0x37);
                    else
                        msg_table_expand_entry(0x3c);
                }
                break;
            case 2:
            case 3:
                if (p[1] == 3)
                    msg_table_expand_ptr = &call_charge_accum_b;
                else
                    msg_table_expand_ptr = &call_credit_amount;
                if (*msg_table_expand_ptr >= 0x8fc) {
                    msg_table_default_entry = 0x898;
                    msg_table_expand_ptr = &msg_table_default_entry;
                    error_report(0x52);
                    error_report(0x3031);
                }
                if (*msg_table_expand_ptr < 100) {
                    msg_table_expand_entry(0x2d);
                    break;
                }
                if (*msg_table_expand_ptr == 100) {
                    msg_table_expand_entry(0x2f);
                    break;
                }
                if (*msg_table_expand_ptr < 200) {
                    msg_table_expand_entry(0x30);
                    break;
                }
                q = (uint8_t *)((*(uint8_t *)(msg_char_map + (int)(*msg_table_expand_ptr / 100))) * 2 + msg_table_base_ptr);
                *msg_table_out_ptr.p = *q & 0xdf;
                msg_table_out_ptr.p[1] = q[1];
                msg_table_out_ptr.p += 2;
                if (*msg_table_expand_ptr % 100)
                    msg_table_expand_entry(0x34);
                else
                    msg_table_expand_entry(0x33);
                break;
            case 6:
                f = &amount_fmt_cfg;
                if (f->flags & 1) {
                    *msg_table_out_ptr.p = msg_currency_tab[f->sym_sel * 2] | 0x20;
                    msg_table_out_ptr.p[1] = (msg_currency_tab + f->sym_sel * 2)[1];
                } else {
                    *msg_table_out_ptr.p = msg_currency_tab[0] | 0x20;
                    msg_table_out_ptr.p[1] = msg_currency_tab[1];
                }
                msg_table_out_ptr.p += 2;
                break;
            case 4:
                q = (uint8_t *)(msg_char_map[tariff_ctx.d] * 2 + msg_table_base_ptr);
                if (tariff_ctx.d >= 0x17) {
                    q = (uint8_t *)((msg_char_map[22]) * 2 + msg_table_base_ptr);
                    error_report(0x52);
                    error_report(0x3031);
                }
                *msg_table_out_ptr.p = *q & 0xdf;
                msg_table_out_ptr.p[1] = q[1];
                msg_table_out_ptr.p += 2;
                break;
            case 5:
                q = (uint8_t *)((((int)(*msg_table_expand_ptr % 100)) / 5 + 0x50) * 2 + msg_table_base_ptr);
                *msg_table_out_ptr.p = *q & 0xdf;
                msg_table_out_ptr.p[1] = q[1];
                msg_table_out_ptr.p += 2;
                break;
            default:
                error_report(0x52);
                error_report(0x2030);
                return;
            }
        } else {
            *msg_table_out_ptr.p = *p & 0xdf;
            msg_table_out_ptr.p[1] = p[1];
            msg_table_out_ptr.p += 2;
        }
    } while ((*((p += 2) - 2) & 0x20) == 0);
}

void msg_table_select_and_expand(uint8_t idx)
{
    msg_table_out_ptr.p = &speech_port40_latch_lo;
    if (idx >= 0xa0) {
        msg_table_base_ptr = (uint16_t)msg_pair_tab_dflt;
        idx += 0x60;
    } else {
        msg_table_base_ptr = ui_language == 0 ? (uint16_t)msg_pair_tab_0 : (uint16_t)msg_pair_tab_1;
    }
    msg_table_expand_entry(idx);
    *(msg_table_out_ptr.p -= 2) |= 0x20;
}
