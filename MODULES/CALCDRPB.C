/* CALCDRPB.C -- MTR1 (PBAXS05) window 8, 61A0h-61BBh: raise the three line-relay bits of the port 40h output shadow.
 * One C function.  Same idiom as call_port40_bit0_set (CALCDRPF, window 5): interrupts off, shadow bit set, value
 * written through io_port_store_byte to port 60h (2.11: out0 to port 40h), interrupts restored.
 * 2.11 counterpart: p40_set_bits_0_1_2 (LINCTL), which also calls modem_regs_init_full; MTR1 has no such call.
 * Veneer slot 41B8h; called near from line_relay_seq_912a_engage (63C7h).
 */
#include "TYPES.H"
#include "GLOBALS.H"
#include "KTIME.H"


extern void __di(void);
extern void io_port_store_byte(uint16_t port, uint16_t val);   /* hand asm, ASM/BUFRIN_5.ASI */

void p40_set_bits_0_1_2(void);

void p40_set_bits_0_1_2(void)
{
    __di();
    io_port_store_byte(0x60, port40_out_shadow |= 7);
    crit_exit_keep_ix();
}
