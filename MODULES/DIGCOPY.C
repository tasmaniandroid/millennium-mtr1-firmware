/* DIGCOPY.C -- MTR1 (PBAXS05) window 4, 5235h-529Ah: copy a digit-code string, the keypad '0' code (0Ah) stored as 0.
 * No 2.11 counterpart (the 2.11 DIGPACK ctrl_code_translate_copy is the nearest relative: it maps 0Ah to 0 and 0 to 0Eh).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

/* ---- functions defined in this module ---- */
void digits_copy_key0_as_zero(uint8_t *dst, uint8_t *src, uint8_t n);

void digits_copy_key0_as_zero(uint8_t *dst, uint8_t *src, uint8_t n)
{
    while (n-- > 0) {
        if (*src == 0)
            break;
        if (*src != 10)
            *dst++ = *src;
        else
            *dst++ = 0;
        src++;
    }
}
