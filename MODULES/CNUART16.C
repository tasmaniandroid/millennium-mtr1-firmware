/* CNUART16.C -- MTR1 (PBAXS05) window 11, 7699h-76F8h: coin UART soft state reset and line-control setup.
 * 1 C function: coin_uart_state_init (slot 4212), called from boot_state_init (7003h).
 * 2.11 counterpart: CNUART16.C coin_uart_state_init: the same three field groups and the two trailing byte
 * clears, with the soft-state block at 85EBh (2.11 8FD0h).  MTR1 differences: the three port writes (port 4 = 08h,
 * port 0 = 64h, port 2 = 0Ch) go through io_port_store_byte (2.11 outp to CNTLA0 64h / CNTLB0 0Dh); no 16550
 * initialisation (coin_uart_init_16550 is not in this ROM), no coin_task_flag / coin_link_ack_flag clears.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "COINUART.H"
#include "APDUFN.H"
#include "HW.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"
#include "BUFRING.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions defined in this module ---- */
void coin_uart_state_init(void);

void coin_uart_state_init(void)
{
#define CB(a) ((uint8_t *)&coin_uart_soft_state)[(a) - 0x85eb]
    /* each group's first pair is CHAINED (shares one xor a; right-to-left -> higher addr stores
     * first), then a separate zero store (own xor a), then the non-zero seed. */
    CB(0x860a) = CB(0x860b) = 0; CB(0x860c) = 0; CB(0x860d) = 0x08;
    CB(0x8616) = CB(0x8617) = 0; CB(0x8618) = 0; CB(0x8619) = 0x28;
    CB(0x85f6) = CB(0x85f7) = 0; CB(0x85f8) = 0; CB(0x85f9) = 0x10;
    CB(0x85ec) = 0; CB(0x85eb) = 0;
#undef CB
    io_port_store_byte(4, 0x08);
    io_port_store_byte(0, 0x64);
    io_port_store_byte(2, 0x0c);
}
