/* RATLKUP.C (MTR1 PBAXS05) -- rate-table lookup against the previous card record (window 10, 7E8Bh-7EF7h).
 * 1 C function.  2.11 counterpart: tariff_rate_lookup in RATTARIF.C.  MTR1 differences: the card time comes from
 * lrec_rec_time_get(lrec_prev) as a 16-bit signed value (2.11: the 32-bit cardslot_time_ref_get) and is compared
 * inline (2.11 calls rate_time_limit_gate), so 1 is returned when 0 < time <= the table limit.
 */
#include "TYPES.H"
#include "RATTARIF.H"
#include "GLOBALS.H"
#include "CARDSESS.H"
#include "CRDBCD.H"

/* ---- RAM cells / functions this module uses ---- */

/* ---- functions defined in this module ---- */
uint8_t tariff_rate_lookup(uint16_t *out);

uint8_t tariff_rate_lookup(uint16_t *out)
{
    int16_t v;

    if (card_sess_flag1_test()) {
        *out = tariff_rate_table_scan();
        if (*out == 0)
            return 0;
        v = lrec_rec_time_get(lrec_prev);
        if (v > 0 && v <= *out)
            return 1;
        return 0;
    }
    return 0;
}
