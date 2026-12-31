/* CRAFT.H -- craft (installer) menu */
#ifndef CRAFT_H
#define CRAFT_H

#include "TYPES.H"

/* result codes handed to craft_smartcard_result_sig (same 0xA0xx family as the card/apdu codes) */
#define CRAFT_SC_RES_PASS  0xA013u   /* signalled as 0x0100 to task 0x11 [inferred: smartcard check ok]   */
#define CRAFT_SC_RES_FAIL  0xA014u   /* signalled as 0x0200 to task 0x11 [inferred: smartcard check failed] */

/* menu engine (CRFMENU.C), shared with the craft operations (CRFOPS.C, CRFNUMOP.C) */

/* one item of the list table at 3971h (9 bytes; 2.11 l0c_item without the aux pointer) */
typedef struct menu_ent {
    uint16_t id;      /* +0 */
    uint8_t flags;    /* +2: bit0 = list-only (no screen of its own) */
    uint16_t msg_a;   /* +3: message shown when the item is current */
    uint16_t msg_b;   /* +5: message shown on entry */
    uint8_t (*handler)(int, int);   /* +7 */
} menu_ent;

/* one entry of the maintenance state table at 3A0Dh (4 bytes) */
typedef struct menu_node_ent {
    uint16_t msg;     /* +0 */
    uint8_t (*fn)(int, int);   /* +2 */
} menu_node_ent;

extern menu_ent *menu_cur_prev;   /* 864c: item shown before the last list-only item */
extern menu_ent *menu_cur;   /* 864e: current list item */
extern menu_node_ent *menu_node_p;   /* 8650: current maintenance state entry */
extern uint8_t (*menu_node_fn)(int, int);   /* 865f: handler of the current screen */

#endif
