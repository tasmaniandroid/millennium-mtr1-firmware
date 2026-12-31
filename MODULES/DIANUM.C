/* DIANUM.C -- MTR1 (PBAXS05) window 9, 57C5h-5E08h: pending-call check, dial number validate/length/pack, dial class
 * select/resolve/lookup and the display line writes.  2.11 counterpart: DIANUM; differences:
 *  - the dialled digits live in aux_dev_number_copy (88F4h), not the 2.11 call_msg_digit_buf tail;
 *  - the resident task helpers are the plain task_set_flags / task_clear_flags, and periph_txq_put_char replaces the
 *    2.11 _alt aliases;
 *  - dial_class_select (5C69h): case 8 is just call_rate_not2_or_flag_chk() -> 2 (2.11 has the class-4/class-3 entry tests);
 *  - dial_class_resolve_flags (5CCAh): no call_dial_reset_decode_alt test, only class 2 sets call_flags_a bit 2 and calls
 *    call_alt_dial(0); the entry flag test reads dial_entries[r][0] directly (no entry_fetch copy);
 *  - dial_class_entry_lookup_by_type (5D20h): class 2 or default only, entry bytes read in place from dial_entries.
 */
#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern uint8_t call_alt_dial(uint8_t key);                 /* far w09:7816 */
extern void call_dial_reset_decode(void);                  /* far w10:7694 */
extern uint8_t dial_entries[][17];   /* E195 */

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "AUXDEV.H"
#include "CALCLTBL.H"
#include "CALDIAL.H"
#include "CALPHSET.H"
#include "FARFETCH.H"
#include "LRCSTATE.H"
#include "PERTXQ.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "SWPTRK2.H"
#include "UIDISP.H"
#include "VFDDRV.H"
#include "DIANUM.H"
#include "KIPC.H"
#include "UISLOT.H"
/* prototypes from DIAALT.H, DIANUM.H, KIPC.H, UISLOT.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */

#include <STRING.H>   /* strlen: library calls */

#define B93CD aux_dev_number_copy   /* kept from the 2.11 name of the cell */

/* ---- functions this module calls ---- */


/* ---- functions defined in this module ---- */
uint8_t call_pending_check_mode8(void);
void call_pending_post(void);
void dial_number_validate(uint8_t *arg);
uint8_t dial_number_length_check(uint8_t max, uint8_t min, uint16_t flg, uint8_t *p);
void display_write_fill_line(uint8_t fill, uint8_t n, uint8_t row);
void display_write_line_20_chars(uint8_t row, uint8_t *s);
void dial_number_pack_bcd(void);
void digit_pairs_pack_nibbles(uint8_t len, uint8_t *src, uint8_t *dst);
uint8_t dial_class_select(void);
void dial_class_resolve_flags(uint8_t t);
uint8_t dial_class_entry_lookup_by_type(uint8_t t);

uint8_t call_pending_check_mode8(void)
{
    uint8_t r;

    r = 0;
    if ((dial_option_flags_df10 & 4) && !(call_flags_a & 8) && !call_cond_line_flg_bit3_clr()) {
        switch (call_route_hdr.call_state_9445 & 0x0f) {
        case 8:
            if (call_rate_not2_or_flag_chk())
                r = 2;
            break;
        }
    }
    return r;
}

void call_pending_post(void)
{
    aux_dev_number_copy[0] = 0;
    call_state = 5;
    call_flags_a |= 0x80;
    if (ui_dial_flag0_test())
        aux_dev_number_snapshot();
    if (!(ui_dial_flags & 0x2000)) {
        ui_state_set(0x13);
        ui_slot_ctl(0x0c, 1, 0xa1);
        periph_txq_put_char(0x2e);
        task_set_flags(TASK_CALL_STATE, 3, dial_length_limit_c4ed);
    } else {
        dial_number_validate(call_card_digits_out);
    }
}

void dial_number_validate(uint8_t *arg)
{
    uint8_t r;
    r = dial_number_length_check(dial_number_len_param_a, dial_number_len_param_b, dial_length_limit_c4ed, arg);
    if (aux_dev_number_copy[0] == 10)
        r = 0;
    if (r == 0) {
        call_flags_a &= 0x7f;
        periph_txq_put_char(0x2d);
        if (dial_option_flags_df10 & 0x10) {
            dial_class_resolve_flags(2);
        } else {
            call_dial_reset_decode();
            dial_valid_flag_8993 = 1;
        }
    } else if (r != 0xff) {
        dial_number_pack_bcd();
    }
}

uint8_t dial_number_length_check(uint8_t max, uint8_t min, uint16_t flg, uint8_t *p)
{
    uint8_t n, flag = 0;
    n = strlen(B93CD);
    if ((event_grp23.w & 1) || (ui_dial_flags & 0x2000)) {
        if ((ui_dial_flags & 0x2000) == 0) {
            if (n >= max && *p == 0x0c) {
                flag = 1;
            } else {
                B93CD[n++] = *p;
                B93CD[n] = 0;
            }
        } else {
            if (n >= max)
                flag = 1;
            B93CD[n] = 0;
        }
        task_clear_flags(TASK_CALL_STATE, 3);
        if (n < min && flag == 0)
            n = 0xff;
    } else {
        if (event_grp0.b.ctl_events & 4) {
            if (n > 0) {
                if (n < max)
                    n = 0xff;
            }
        } else {
            n = 0xff;
        }
    }
    if (n == 0xff)
        task_set_flags(TASK_CALL_STATE, 3, flg);
    return n;
}

void display_write_fill_line(uint8_t fill, uint8_t n, uint8_t row)
{
    uint8_t buf[20];
    uint8_t i;
    for (i = 0; i < 0x14; i++)
        buf[i] = 0x20;
    if (n > 0x14)
        n = 0x14;
    for (i = 0; i < n; i++)
        buf[i] = fill;
    display_write_line_20_chars(row, buf);
}

void display_write_line_20_chars(uint8_t row, uint8_t *s)
{
    vfd_ctrl_cmd(0x11, 0);
    if (row == 0)
        vfd_set_cursor(0);
    else
        vfd_set_cursor(0x14);
    for (row = 0; row < 0x14; row++)
        vfd_put_char(*s++);
}

void dial_number_pack_bcd(void)
{
    uint8_t i;
    periph_txq_put_char(0x2d);
    swipe_bufs_init();
    swipe_rx_set_enable();
    swipe_reset_restart_dma();
    for (i = 0; i < strlen(B93CD); i++)
        (call_card_digits_out)[i] = B93CD[i] & 0x0f;
    digit_pairs_pack_nibbles(strlen(B93CD), B93CD, card_digits);
    dial_pack_state_8aa1 = 2;
    dial_pack_flag_f930 = 0;
    ui_call_screen_state = 0;
    dial_pack_flags_8a9c = 1;
    if (dial_option_flags_df10 & 8)
        dial_pack_flags_8a9c |= 4;
    if (dial_pack_flags_df0f & 0x80)
        dial_pack_flags_8a9c |= 0x10;
    if (dial_option_flags_df10 & 2)
        dial_pack_flags_8a9c |= 0x80;
    call_flags_8aa3 |= 2;
    call_phase_set1_clear_tasks();
    task_signal(TASK_CALL_STATE, 0x4000);
    swipe_disable();
    lrec_clear();
}


void digit_pairs_pack_nibbles(uint8_t len, uint8_t *src, uint8_t *dst)
{
    uint8_t half, i, hi, lo, t;
    half = len >> 1;
    for (i = 1; i <= half; i++) {
        hi = *src++ & 0x0f;
        if (hi == 10)
            hi = 0;
        lo = *src++ & 0x0f;
        if (lo == 10)
            lo = 0;
        *dst++ = (hi << 4) | lo;
    }
    if (len & 1) {
        t = *src++ & 0x0f;
        if (t == 10)
            t = 0;
        t = t << 4;
        *dst &= 0x0f;
        *dst |= t;
    }
}

uint8_t dial_class_select(void)
{
    uint8_t r = 0;
    if (dial_option_flags_df10 & 0x10) {
        if (!(call_flags_a & 9)) {
            if (!dial_class_enable_flag || (dial_class_flags_8952 & 0x20)) {
                switch (call_route_hdr.call_state_9445 & 0x0f) {
                case 7:
                    if ((call_mode_flags_8985 & 0x20) && !dial_class_enable_flag)
                        r = 1;
                    break;
                case 8:
                    if (call_rate_not2_or_flag_chk())
                        r = 2;
                    break;
                }
            }
        }
    }
    return r;
}

void dial_class_resolve_flags(uint8_t t)
{
    uint8_t r;

    r = dial_class_entry_lookup_by_type(t);
    call_dial_reset_decode();
    if (t == 2) {
        call_flags_a |= 4;
        dial_valid_flag_8993 = 1;
        call_alt_dial(0);
    }
    if (dial_entries[r][0] & 4)
        periph_txq_put_char(0x2e);
}

uint8_t dial_class_entry_lookup_by_type(uint8_t t)
{
    uint8_t *p;
    uint8_t i, v, r;

    if (t == 2) r = dial_class_entry_type2 - 1;
    else r = dial_class_entry_default - 1;
    memcpy(dial_class_entry_copy, dial_class_entry_buf, 0x34);
    if (dial_entries[r][2] != 0xff) call_mode_sel_code = dial_entries[r][2];
    else call_mode_sel_code = 0;
    call_class_table_lookup(call_mode_sel_code);
    p = dial_entries[r] + 4;
    i = 0;
    while (i < 16) {
        v = (i & 1) ? (*p++ & 0x0f) : (*p >> 4);
        dial_class_entry_buf[i] = v;
        if (v == 0) break;
        i++;
    }
    return r;
}
