/* UTLCONV.C -- MTR1 (PBAXS05) window 11, 734Ah-749Fh: string translate / nibble-code converters.
 * 2 C functions: str_translate_strtoul (734Ah) and nibble_codes_to_digit_codes (73BBh).  Neither has a veneer slot.
 * 2.11 counterpart: UTLCONV.C; the other three 2.11 functions are not in this object (config_blk_flush_if_stale is
 * in STACLOSE; str_ultoa_fixed_width and nibble_codes_to_chars are not in the MTR1 ROM).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "EEPROM.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions defined in this module ---- */
uint32_t str_translate_strtoul(uint8_t *s, uint8_t n);
void nibble_codes_to_digit_codes(uint8_t *d, uint8_t *s, uint8_t n);

uint32_t str_translate_strtoul(uint8_t *s, uint8_t n)
{
    uint8_t buf[32];
    uint8_t i;
    i = 0;
    while (i < n) {
        if (!*s)
            break;
        buf[i] = vfd_glyph_tab[*s++];
        i++;
    }
    buf[i] = 0;
    return strtoul((const char *)buf, (char **)0, 10);
}

void nibble_codes_to_digit_codes(uint8_t *d, uint8_t *s, uint8_t n)
{
    while (n-- > 0) {
        if (((*s >> 4) & 0xf) == 0xe) {
            *d = 0;
            break;
        }
        if (*s & 0xf0)
            *d++ = (*s >> 4) & 0xf;
        else
            *d++ = 10;
        if ((*s & 0xf) == 0xe) {
            *d = 0;
            break;
        }
        if (*s & 0xf)
            *d++ = *s & 0xf;
        else
            *d++ = 10;
        s++;
    }
}
