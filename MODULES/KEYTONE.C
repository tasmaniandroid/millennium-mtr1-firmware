/* KEYTONE.C -- MTR1 (PBAXS05) window 8, 695Ch-69F6h: keypad_tone_start.
 * 2.11 counterpart: none.  Starts the keypad tone generator when the call dial option bits (C6DAh & 0Fh) are set,
 * the call mode word is 1F2Eh, no dial flag 0 and the line handoff is not busy: it sets the tone cells that
 * PERTXQ documents (8715h ticks, 8716h key, 8723h active), clears the 9-byte tone buffer, unpacks the 8 nibbles
 * at C6E1h into it and switches port 40h bits 0/2 on and port 42h bit 4 off (shadows F450h/F451h, port 60h/42h).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "AUXDEV.H"
#include "KTIME.H"
#include "BUFRING.H"
#include "DIGPACK.H"
#include <STRING.H>   /* memset: library call */


/* ---- RAM cells not in the headers ---- */

void keypad_tone_start(void);

void keypad_tone_start(void)
{
    if (call_dial_flags_c6da & 0x0f) {
        if (call_mode_word_8c19 == 0x1f2e) {
            if (!ui_dial_flag0_test()) {
                if (!(dla_handoff_flags & 2)) {
                    keypad_tone_started = 1;
                    keypad_tone_active = 1;
                    keypad_tone_ticks = 0;
                    memset(keypad_tone_buf, 0, 9);
                    keypad_tone_ptr = keypad_tone_buf;
                    nibble_unpack(dial_prefix_block, keypad_tone_buf, 8);
                    irq_disable();
                    port40_out_shadow |= 1;
                    port40_out_shadow |= 4;
                    io_port_store_byte(0x60, port40_out_shadow);
                    ctrl42_out_shadow &= 0xef;
                    io_port_store_byte(0x42, ctrl42_out_shadow);
                    crit_exit_keep_ix();
                }
            }
        }
    }
}
