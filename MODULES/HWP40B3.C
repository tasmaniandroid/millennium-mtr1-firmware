/* HWP40B3.C -- MTR1 (PBAXS05) window 8, 692Ch-695Bh: line_hook_release.
 * 2.11 counterpart: none (2.11 HWP40B3 is the unrelated p40_clear_bit3 / speech phrase module).
 * Mirror of line_hook_seize (w8:68FA, in the module before): periph command 26h, clear the line hook flags and the
 * line seize state, port 40h bit 0 off through io_port_store_byte (port 60h).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "KTIME.H"
#include "PERTXQ.H"
#include "BUFRING.H"


/* ---- RAM cells not in the headers ---- */

void line_hook_release(void);

void line_hook_release(void)
{
    periph_txq_put_char(0x26);
    line_hook_flag_a = 0;
    line_hook_flag_b = 0;
    line_seize_flags = 0;
    irq_disable();
    io_port_store_byte(0x60, port40_out_shadow &= 0xfe);
    crit_exit_keep_ix();
}
