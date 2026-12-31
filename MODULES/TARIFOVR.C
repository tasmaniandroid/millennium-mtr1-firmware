/* TARIFOVR.C (MTR1 PBAXS05) -- tariff time-override module: loads the rate-element index for the dialled command
 * (NPA within the selected command table), resolves the tariff mode of that element, decides from the wall-clock
 * time whether a time-of-day / day-type override is in force (and when it next changes), and loads the override
 * context into a tariff context.
 * 8 C function(s), ROM order (window 12, 5000h-590Ch).
 *
 * No 2.11 module has this shape: the 2.11 tariff code reads the rate elements through far_rate_elt_fetch and has
 * no time-override schedule.  The nearest relatives are RATTARIF (tariff_load_table_from_cmd,
 * tariff_default_block_select, tariff_load_by_mode) and CALWINDW (time_window_clip_u32_pairs).
 */
#include "TYPES.H"
#include "DT6.H"
#include "RAMBLKS.H"
#include "PERTXQ.H"
#include "RATTARIF.H"

#include <STRING.H>   /* memcpy: library call */

/* ---- RAM this module uses ---- */
extern int16_t tariff_cmd_index;                 /* 8989  command table select */
extern int16_t tariff_cmd_npa;                  /* 898b  dialled area code, 200..999 */
extern uint8_t call_class_a_type;                /* 8963  low nibble: call class */
extern uint8_t rate_elt_index_last;              /* 8c2a  rate element index the command lookup found */
extern uint8_t rate_elt_index_ovr;               /* 8c29  rate element index the time override selected */
extern uint8_t tariff_mode;                      /* 8c4b  type byte of the loaded rate element */
extern uint8_t tariff_load_state;                /* 8c59 */
extern rate_elt_t *rate_elt_cur_ptr;             /* 8c5a */
extern rate_elt_t rate_elt_table[];          /* c064 */
extern uint8_t tariff_day_tbl[];                 /* a969  3 call classes x 4 day types x 10 bytes */
extern uint8_t tariff_cfg_flags;                 /* aa2f  bit0: the schedule bytes are ASCII digits */
extern uint8_t tariff_cfg_stride;                /* aa30  rate elements per schedule slot (ASCII digit if bit0) */
extern uint8_t tariff_holiday_tbl[100][2];       /* aa31  (month, day) pairs */
struct tcmd_rec {                                /* per command table, 0x336 bytes */
    uint8_t hdr[3];
    struct {
        uint8_t pad[0x13];
        uint8_t rate_idx[800];                   /* rate element index per NPA 200..999 */
    } npa;
};
extern struct tcmd_rec tariff_cmd_tbl[];         /* a953 */

/* ---- functions this module calls ---- */
extern uint8_t rtc_epoch_to_datetime(const uint32_t *src, struct dt6 *dst);
extern void rtc_round_down_to_unit_u32(uint32_t *dst, const uint32_t *src);
extern void rtc_field_to_epoch_3(const uint8_t *f, uint32_t *out);

/* ---- functions defined in this module ---- */
uint8_t tariff_load_table_from_cmd(void);
uint8_t tariff_rate_index_lookup(void);
int32_t tariff_window_end_after(int32_t start, int32_t end, int32_t t, int32_t midnight);
uint8_t tariff_time_override_check(uint32_t t, uint32_t *next);
uint8_t tariff_default_mode_apply(void);
uint8_t tariff_mode_status(uint8_t mode);
uint8_t tariff_rate_elt_select(void);
void tariff_override_ctx_load(uint8_t mode, struct tar_ctx *p);

uint8_t tariff_load_table_from_cmd(void)
{
    uint8_t r;

    r = tariff_rate_index_lookup();
    if (r != 0)
        return r;
    return tariff_default_mode_apply();
}

uint8_t tariff_rate_index_lookup(void)
{
    if (tariff_cmd_npa >= 200 && tariff_cmd_npa <= 999) {
        rate_elt_index_last = tariff_cmd_tbl[tariff_cmd_index].npa.rate_idx[tariff_cmd_npa - 200];
        return 0;
    }
    error_report(0x3032);
    return 5;
}

int32_t tariff_window_end_after(int32_t start, int32_t end, int32_t t, int32_t midnight)
{
    int32_t r = 0;
    int32_t tomorrow = midnight + 86400L;

    if (start < end) {
        if (t >= start) {
            if (t < end)
                r = end;
        }
    } else {
        if (t >= start) {
            if (t < tomorrow)
                r = tomorrow;
        }
        if (t >= midnight) {
            if (t < end)
                r = end;
        }
    }
    return r;
}

uint8_t tariff_time_override_check(uint32_t t, uint32_t *next)
{
    int32_t midnight;
    uint8_t i, stride;
    int32_t w1s, w1e, w2s, w2e;
    struct dt6 dt;
    int8_t dow;
    uint8_t (*hol)[2];
    uint8_t *p;
    uint8_t ov, sel;
    int32_t best, c, b, a;
    uint8_t tbl[10];

    ov = 0;
    sel = 0;
    best = 0;
    dow = rtc_epoch_to_datetime(&t, &dt);
    stride = 0;
    b = 0;
    a = 0;
    if (tariff_cfg_flags & 1) {
        dt.mo += 0x30;
        dt.d += 0x30;
        stride = tariff_cfg_stride - 0x30;
    } else {
        stride = tariff_cfg_stride;
    }
    hol = tariff_holiday_tbl;
    for (i = 0; i < 100; i++) {
        if ((*hol)[0] == dt.mo && (*hol)[1] == dt.d) {
            dow = -1;
            break;
        }
        hol++;
    }
    p = tariff_day_tbl;
    switch (dow) {
    case 0:
        p += 20;
        break;
    case 6:
        p += 10;
        break;
    case -1:
        p += 30;
        break;
    default:
        p += 0;
        break;
    }
    if ((call_class_a_type & 0x0f) == 6)
        p += 80;
    if ((call_class_a_type & 0x0f) == 4)
        p += 40;
    memcpy(tbl, p, 10);
    if (tariff_cfg_flags & 1) {
        p = tbl;
        for (i = 0; i < 10; i++) {
            if (*p < 0x30)
                *p = 0;
            else
                *p -= 0x30;
            p++;
        }
    }
    rtc_field_to_epoch_3(&tbl[0], (uint32_t *)&w1s);
    rtc_field_to_epoch_3(&tbl[2], (uint32_t *)&w1e);
    rtc_field_to_epoch_3(&tbl[5], (uint32_t *)&w2s);
    rtc_field_to_epoch_3(&tbl[7], (uint32_t *)&w2e);
    rtc_round_down_to_unit_u32((uint32_t *)&midnight, &t);
    c = midnight + 86400L;
    w1s += midnight;
    w1e += midnight;
    w2s += midnight;
    w2e += midnight;
    if (tbl[4])
        b = tariff_window_end_after(w1s, w1e, (int32_t)t, midnight);
    if (tbl[9])
        a = tariff_window_end_after(w2s, w2e, (int32_t)t, midnight);
    if (b != a) {
        ov = 1;
        if (b != 0)
            sel = tbl[4];
        else
            sel = tbl[9];
    }
    if (next) {
        if (ov) {
            if (b != 0)
                best = b;
            else
                best = a;
        } else {
            if ((int32_t)t <= w1s || (int32_t)t <= w2s) {
                if (tbl[9] != 0) {
                    if (tbl[4] != 0) {
                        if ((int32_t)t <= w2s) {
                            if (w2s < w1s || (int32_t)t > w1s)
                                best = w2s;
                            else
                                best = w1s;
                        } else {
                            best = w1s;
                        }
                    } else {
                        best = w2s;
                    }
                } else {
                    if (tbl[4] != 0)
                        best = w1s;
                }
            } else {
                best = c;
            }
        }
        *next = (uint32_t)best;
    }
    if (ov)
        rate_elt_index_ovr = rate_elt_index_last + (uint8_t)(stride * sel);
    return ov;
}

uint8_t tariff_default_mode_apply(void)
{
    uint8_t r;

    if (tariff_rate_elt_select() != 0)
        r = 1;
    else
        r = tariff_mode_status(tariff_mode);
    return r;
}

uint8_t tariff_mode_status(uint8_t mode)
{
    uint8_t r = 0;

    switch (mode) {
    case 1:
    case 2:
    case 5:
    case 6:
    case 13:
        r = 0;
        tariff_load_state = 1;
        break;
    case 0:
    case 3:
    case 4:
    case 7:
    case 8:
    case 0xff:
        r = 5;
        break;
    default:
        r = 0;
        break;
    }
    return r;
}

uint8_t tariff_rate_elt_select(void)
{
    if (rate_elt_index_last < 0x80) {
        rate_elt_cur_ptr = &rate_elt_table[rate_elt_index_last];
        tariff_mode = rate_elt_cur_ptr->rsv_0;
    } else {
        error_report(0x3032);
        return 5;
    }
    return 0;
}

void tariff_override_ctx_load(uint8_t mode, struct tar_ctx *p)
{
    rate_elt_t *e;

    if (mode) {
        e = &rate_elt_table[rate_elt_index_ovr];
        p->k = 0x0c;
        p->a = e->rate_init_period;
        p->b = e->rate_init_charge;
        p->e = e->rate_init_period;
        p->c = -1;
    } else if (p->k == 0x0c) {
        p->c = 0;
        p->ptr -= 6;
        tariff_table_normalize(p);
        p->k = 0;
    }
}
