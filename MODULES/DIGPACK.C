/* DIGPACK.C -- MTR1 (PBAXS05) window 4, 5130h-5234h: append digit codes into a packed-BCD buffer.
 * 2.11 counterpart: DIGPACK.C, packed_digits_append_bcd only (the other 2.11 DIGPACK helpers are object DIGPACKB).
 * MTR1 differences: the loop stops on a 0 digit code and advances the source, the count and the index for every
 * digit (2.11 only when a free nibble took it); the destination pointer advances on every odd index.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "DIGPACK.H"

/* ---- functions defined in this module ---- */
uint8_t packed_digits_append_bcd(uint8_t *d, uint8_t *s, uint8_t n);

uint8_t packed_digits_append_bcd(uint8_t *d, uint8_t *s, uint8_t n)
{
    uint8_t i;
    i = 0;
    while (n > 0) {
        if (*s == 0)
            return i;
        if (i & 1) {
            if ((*d & 0xf) == 0xe) {
                *d = *d & 0xf0;
                if (*s != 10)
                    *d = *d | *s;
                d++;
            } else {
                d++;
            }
        } else {
            if ((uint16_t)(*d & 0xf0) == 0xe0) {
                *d = *d & 0xf;
                if (*s != 10)
                    *d = (*s << 4) | *d;
            }
        }
        i++;
        n--;
        s++;
    }
    return i;
}
