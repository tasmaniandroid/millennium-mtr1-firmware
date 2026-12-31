/* CALDIGCB.C -- MTR1 (PBAXS05) window 15, 6E12h-6E69h: route digit copy (last function of window 15).
 * 2.11 counterpart: CALDIGCP.C call_route_copy_digits (the teardown pair of that module is window 4, object CALDIGCP).
 * MTR1 differences: the digits are taken from dial_digits_buf + 1 (type 0) / + 3 (type 1), four packed nibbles each
 * (2.11: + 2 / + 3, three).  The ROM image holds nothing after 6E69h in this window (00h fill to 7FFFh).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALCLTBL.H"
#include "CALDIGCP.H"
#include "DIGPACK.H"

#include <STRING.H>   /* memset_alt: library call */

/* ---- functions this module calls ---- */
extern void *memset_alt(void *d, uint8_t v, uint16_t n);

/* ---- functions defined in this module ---- */
uint8_t call_route_copy_digits(void);

uint8_t call_route_copy_digits(void)
{
    uint16_t v;
    memset_alt(&v, 0xee, 2);
    if (call_dial_record_type_flag == 1)
        packed_digits_append_bcd((uint8_t *)&v, &dial_digit_buf[3], 4);
    else
        packed_digits_append_bcd((uint8_t *)&v, &dial_digit_buf[1], 4);
    return call_class_table_scan(v);
}
