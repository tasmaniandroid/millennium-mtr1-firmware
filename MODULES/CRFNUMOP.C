/* CRFNUMOP.C -- MTR1 (PBAXS05) window 13, 7D83h-7E7Eh: craft menu "fix number" op handlers for the telephone
 * number, NCC number and string entries (each runs the entry's show routine on op 0 and its write
 * routine on op 1).
 * 2.11 counterpart: CRFMENU.C craft_op_fix_tel_number / craft_op_fix_ncc_number / craft_op_fix_string
 * (no shape match by the automatic pass; relatives found by the show/write call pair).
 *
 * MTR1 differences from 2.11:
 *  The step byte craft_op_step is replaced by a word cell (865Fh) that holds the write routine's far-call
 *    slot: on the confirm key (58h) the handler stores the slot of its write routine and calls it once
 *    with (0, 0), then returns 0 (2.11 sets the step to 4 after the call).
 *  None of the handlers uses an out-byte parameter; the show/write routines are called with two arguments
 *    (default-promoted, hence K&R declarations).
 *  Key 36h returns 1 without calling the write routine (as in 2.11's step-2 case).
 */
#include "TYPES.H"

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "KERNEL.H"
#include "GLOBALS.H"

#include "CRAFT.H"
#include "CRFOPS.H"   /* the show/write routines of the CRFOPS module */


uint8_t craft_op_fix_tel_number(uint8_t op, uint8_t key);
uint8_t craft_op_fix_ncc_number(uint8_t op, uint8_t key);
uint8_t craft_op_fix_string(uint8_t op, uint8_t key);

uint8_t craft_op_fix_tel_number(uint8_t op, uint8_t key)
{
    switch (op) {
    case 0:
        craft_tel_number_show(op, key);
        break;
    case 1:
        if (key == 0x36) return 1;
        if (key == 0x58) {
            menu_node_fn = (uint8_t (*)(int, int))craft_tel_number_write;   /* the far-call slot of the write routine */
            craft_tel_number_write(0, 0);
        }
        break;
    }
    return 0;
}

uint8_t craft_op_fix_ncc_number(uint8_t op, uint8_t key)
{
    switch (op) {
    case 0:
        craft_ncc_number_show(op, key);
        break;
    case 1:
        if (key == 0x36) return 1;
        if (key == 0x58) {
            menu_node_fn = (uint8_t (*)(int, int))craft_ncc_number_write;   /* the far-call slot of the write routine */
            craft_ncc_number_write(0, 0);
        }
        break;
    }
    return 0;
}

uint8_t craft_op_fix_string(uint8_t op, uint8_t key)
{
    switch (op) {
    case 0:
        craft_string_show(op, key);
        break;
    case 1:
        if (key == 0x36) return 1;
        if (key == 0x58) {
            menu_node_fn = (uint8_t (*)(int, int))craft_string_write;   /* the far-call slot of the write routine */
            craft_string_write(0, 0);
        }
        break;
    }
    return 0;
}
