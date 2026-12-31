/* CALVEND.C (MTR1 PBAXS05) -- window 8 5000h-5172h: coin-vend threshold check, the charge-step amount helper and
 * the empty rate-adjust hook.
 *
 * Against 2.11 CALGATE.coin_vend_threshold_check: the card time comes from a staged copy of the previous card record
 * (lrec_prev_copy_to_stage, then lrec_rec_time_get(lrec_stage)) instead of cardslot_time_ref_get, the quantities are
 * 16 bits, and the charge step is computed by call_charge_step_amount (50DCh, no veneer slot, called only from here).
 * rate_adj_card_or_cls_apply (5172h) is an empty function (2.11 RATADJ body absent).
 */
#include "TYPES.H"
#include "GLOBALS.H"
#include "LRCSTATB.H"
#include "CRDBCD.H"
#include "RATLKUP.H"
#include "CALGATE.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
#define call_charge_accum_b (*(uint16_t *)&call_charge_accum_b)   /* this module's view of the cell */

/* ---- RAM this module uses (MTR1 layout) ---- */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
uint8_t coin_vend_threshold_check(void);
uint16_t call_charge_step_amount(void);
void rate_adj_card_or_cls_apply(void);

uint8_t coin_vend_threshold_check(void)
{
    int16_t a;
    int16_t b;
    int16_t tmp;
    uint8_t r;
    a = 0;
    b = 0;
    tmp = 0;
    r = 1;
    lrec_prev_copy_to_stage();
    a = lrec_rec_time_get(lrec_stage);
    if (call_event_flag_gate()) {
        if (ui_prompt_mode_flags & 0x1000)
            b = call_charge_step_amount();
        if (!(ui_prompt_mode_flags & 2) || (ui_prompt_mode_flags & 0x1000)) {
            if (b > a && (ui_prompt_mode_flags & 0x1000)) {
                if (tariff_rate_lookup((uint16_t *)&tmp) && tmp == b)
                    r = 1;
                else
                    r = 0;
            } else {
                if (a == 0)
                    r = 0;
            }
        }
        if (a == 0)
            r = 0;
    }
    return r;
}

uint16_t call_charge_step_amount(void)
{
    uint16_t r;
    uint16_t lim;
    r = 0;
    if (call_mode_flags_8985 & 2)
        lim = call_rate_limit_e655;
    else
        lim = call_rate_limit_e653;
    if (tariff_mode != 1 && tariff_mode != 2 && tariff_mode != 8 && call_tariff_rate_amount > lim
        && (uint16_t)(call_charge_accum_b - lim) <= lrec_rec_time_get(lrec_stage))
        r = call_charge_accum_b - lim;
    else
        r = call_charge_accum_b;
    return r;
}

void rate_adj_card_or_cls_apply(void)
{
}
