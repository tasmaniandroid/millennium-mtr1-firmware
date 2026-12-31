/* HWP40B3B.C -- MTR1 (PBAXS05) window 11, 780Ch-788Dh: speech phrase strobe, port 40h bit 3 clear.
 * 2 C functions.  2.11 counterpart: HWP40B3.C (speech_phrase_strobe, p40_clear_bit3; the other three 2.11 functions
 * of that module are the object W11_788E).
 * MTR1 differences: port numbers 60h (2.11 40h), 41h (2.11 42h), C0h (2.11 61h); the speech latch bytes are the
 * cells 86F5h/86F6h (2.11 9142h/9143h); p40_clear_bit3 stores the shadow in place.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "BUFRING.H"
#include "KTIME.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "SPCITC.H"
#include "UISLOT.H"

/* ---- functions this module calls ---- */
extern void __ei_keep(void);

/* ---- functions defined in this module ---- */
void speech_phrase_strobe(void);
void p40_clear_bit3(void);

void speech_phrase_strobe(void)
{
    msg_table_out_ptr.w = (uint16_t)&speech_port40_latch_lo;
    irq_disable();
    io_port_store_byte(0x60, (uint8_t)(port40_out_shadow & 0xf7));
    io_port_store_byte(0x41, eeprom_ctrl_shadow =
                 (uint8_t)((eeprom_ctrl_shadow & 0xf1) | (speech_port40_latch_lo & 0x0e)));
    io_port_store_byte(0x60, port40_out_shadow |= 0x08);
    io_port_store_byte(0xc0, speech_port40_latch_b);
    __ei_keep();
    itc_enable_int0();
}

void p40_clear_bit3(void)
{
    itc_disable_int0();
    irq_disable();
    io_port_store_byte(0x60, port40_out_shadow &= 0xf7);
    crit_exit_keep_ix();
}
