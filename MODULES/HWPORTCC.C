/* HWPORTCC.C -- MTR1 (PBAXS05) window 8, 69F7h-6A3Fh: keypad_tone_stop.
 * 2.11 counterpart: none (the 2.11 HWPORTC3 shape match is spurious).  Stops the keypad tone generator started by
 * keypad_tone_start (w8:695C): if keypad_tone_active is set, clear it, switch port 40h bits 0/2 off (port 60h, shadow
 * F450h) and port 42h bit 4 on (shadow F451h).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "KTIME.H"
#include "BUFRING.H"


/* ---- RAM cells not in the headers ---- */

void keypad_tone_stop(void);

void keypad_tone_stop(void)
{
    if (keypad_tone_active) {
        keypad_tone_active = 0;
        irq_disable();
        port40_out_shadow &= 0xfe;
        port40_out_shadow &= 0xfb;
        io_port_store_byte(0x60, port40_out_shadow);
        ctrl42_out_shadow |= 0x10;
        io_port_store_byte(0x42, ctrl42_out_shadow);
        crit_exit_keep_ix();
    }
}
