/* HWBRDINI.C -- MTR1 (PBAXS05) window 11, 75FCh-7698h: board output-latch initialisation and the peripheral
 * queue / call-input state reset, called from boot_state_init (HWBTSTAT, 7003h).
 * 4 C functions.  2.11 counterpart: HWBRDINI.C (ret_stub_b06_7c4f, ret_stub_b06_7c50, board_io_latches_init,
 * state_vars_init): the two empty stubs of 2.11 are real latch writes here (board_port60_init, board_port43_init)
 * and board_io_latches_init writes three latches through io_port_store_byte; state_vars_init is the 2.11 body at
 * the MTR1 addresses.  The four functions are one module by 2.11 module identity (same four, same call order in
 * boot_state_init, contiguous in the ROM; every one has a veneer slot, so no slotless reference decides it).
 * MTR1 differences: no card_power_lines_off, no port 63h/C0h/C2h/C3h writes, no card_slot_select_index clear;
 * output latches 40h/41h/42h are the shadows F453h/F452h/F451h (2.11 41h/42h/43h with the 63h shadow); the
 * hardware port writes go through io_port_store_byte.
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
#include "AUXDEV.H"
#include "BUFRING.H"

/* ---- RAM cells not in the headers ---- */

/* ---- functions defined in this module ---- */
void board_port60_init(void);
void board_port43_init(void);
void board_io_latches_init(void);
void state_vars_init(void);

/* 75FCh: port 60h (the 2.11 port-40h latch) to 84h through the shadow F450h */
void board_port60_init(void)
{
    io_port_store_byte(0x60, port40_out_shadow = 0x84);
}

/* 760Fh: port 43h to 81h (no shadow) */
void board_port43_init(void)
{
    io_port_store_byte(0x43, 0x81);
}

/* 761Dh: ports 40h / 41h / 42h to their power-up values (shadows F453h / F452h / F451h), aux device latch reset
   between the first two */
void board_io_latches_init(void)
{
    io_port_store_byte(0x40, ctrl40_out_shadow = 0xbf);
    aux_dev_latch43_reset();
    io_port_store_byte(0x41, eeprom_ctrl_shadow = 0x3f);
    io_port_store_byte(0x42, ctrl42_out_shadow = 0xdf);
}

void state_vars_init(void)
{
    call_input_ringbuf[0] = call_input_ringbuf[1] = 0;
    call_input_ringbuf[2] = 0;
    periph_txq_count = 0x20;
    call_input_pending_cnt = 0;
    ram_u8_880f = ram_u8_8810 = 0;
    periph_txq_used_count = 0;
    periph_txq_capacity = 0xa0;
    periph_txq_empty_flag = 0;
    ram_u8_88bd = 0;
    ram_u8_88bc = 0;
    ram_u8_88b3 = 8;
    ram_u8_88b9 = 0;
    ram_u8_88ba = 0;
    periph_main_cmd_flags = 0;
}
