/* MDMDEF.C -- MTR1 (PBAXS05) window 11, 75D4h-75FBh: modem register default initialisation.
 * 1 C function: modem_regs_init_defaults (slot 420C), called from boot_state_init (7003h).
 * 2.11 counterpart: MDMDEF.C modem_regs_init_defaults, source unchanged; the register-write entry it calls is
 * modem_reg_write_stk (7263h, object MDMREGB; 2.11 name b03_gap_64af).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions this module calls ---- */
extern void modem_reg_write_stk(uint8_t reg, uint8_t val);   /* hand asm, ASM/MDMREGB.ASI (7263h) */

/* ---- functions defined in this module ---- */
void modem_regs_init_defaults(void);

void modem_regs_init_defaults(void)
{
    modem_reg_write_stk(0, 0x19);
    modem_reg_write_stk(1, 0x08);
    modem_reg_write_stk(3, 0x80);
}
