/* RATSTART.C -- rated-call start: tariff context set-up from the period table,
 * the free-call / rated-call branch at call start, the state-0x11 entry, and the rate-type-0x0D test.
 * 4 C function(s), ROM order (window 7, 6683h-6800h).
 */
#include "TYPES.H"
#include "TASK_IDS.H"
#include "RAMBLKS.H"   /* struct tar_ctx: the context type RATTARIF's routines take */
#include "KIPC.H"
#include "RAMTYPES.H"
#include "GLOBALS.H"
#include "RATTARIF.H"
#include "TARIFOVR.H"
#include "UISTATE.H"

#include <STRING.H>   /* memset: library call */

/* tariff period entry (6 B): the period table at edf6h holds 3 of them (+1 pad byte, cleared as 0x13 B) */


/* tariff context (14 B, 8c2fh): same layout as the 2.11 tar_ctx plus 2 trailing bytes */
struct rat_ctx {
    uint8_t  k;              /* +0 rate element type the context was built for */
    int16_t  a;              /* +1 */
    int16_t  b;              /* +3 */
    int16_t  c;              /* +5 */
    uint8_t  d;              /* +7 */
    int16_t  e;              /* +8 */
    struct rat_ent *ptr;     /* +a current period entry (tariff_table_normalize steps it by 6) */
    uint8_t  rsv[2];         /* +c */
};

/* ---- RAM this module uses ---- */
extern struct rat_ctx call_timing_block;                /* 8c2f */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void call_rate_start_or_free(void);
void tariff_ctx_start(void);
void call_state_enter_11(void);
uint8_t rate_type_is_0d(void);

void call_rate_start_or_free(void)
{
    if (tariff_load_state)
        tariff_amount_to_time_accum();
    else {
        task_signal(TASK_UI_CALL_EVENT, 0x800);
        call_state = 3;
        ui_prompt_mode_flags = 0;
    }
}

void tariff_ctx_start(void)
{
    uint32_t t;

    t = dl_schedule_timer_arg.l;
    memset(&call_timing_block, 0, 14);
    call_timing_block.k = tariff_mode;
    t += tariff_period_tbl[0].a;
    if (tariff_time_override_check(t, (uint32_t *)0)) {
        tariff_override_ctx_load(1, (struct tar_ctx *)&call_timing_block);
        call_timing_block.ptr = tariff_period_tbl;
    } else if ((tariff_period_tbl[0].c > tariff_period_tbl[0].a && tariff_period_tbl[0].c != tariff_period_tbl[0].a)
               || tariff_period_tbl[0].c == -1 || tariff_mode == 0x0c) {
        call_timing_block.ptr = (struct rat_ent *)((uint16_t)tariff_period_tbl + 0xfffau);
        tariff_table_normalize((struct tar_ctx *)&call_timing_block);
        if (tariff_period_tbl[0].c != -1)
            call_timing_block.c -= call_timing_block.a;
    } else {
        call_timing_block.ptr = tariff_period_tbl;
        tariff_table_normalize((struct tar_ctx *)&call_timing_block);
    }
}

void call_state_enter_11(void)
{
    task_signal_grp(TASK_UI_CALL_SCREEN, 0x1000);
    task_signal(TASK_UI_CALL_EVENT, 0x800);
    ui_event_handler(4, 0);
    call_state = 0x11;
    ui_prompt_mode_flags &= ~2;
    task_block(TASK_CALL_UI_EVENTS);
}

uint8_t rate_type_is_0d(void)
{
    uint8_t r;

    r = 0;
    switch (tariff_mode) {
    case 0x0d:
        r = 1;
        break;
    default:
        r = 0;
        break;
    }
    return r;
}
