/* HWFLAG.C -- MTR1 (PBAXS05) window 11, 71CAh-71CEh: one-statement start-up stub.
 * 1 C function: hw_init_flag_clear (slot 45DE), called by hw_init_clear_ram (7C05h, after `ei` at 7C9Bh) and
 * clearing the byte 803Dh, which nothing else in the ROM reads or writes.  No 2.11 counterpart (the 2.11 start-up
 * code has no such cell).
 */
#include "TYPES.H"
#include "GLOBALS.H"

/* RAM cell (803Dh: below the error-number cell) */

void hw_init_flag_clear(void);

void hw_init_flag_clear(void)
{
    hw_init_flag_803d = 0;
}
