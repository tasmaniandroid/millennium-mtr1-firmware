/* RAMC09.C -- the RAM map E23Fh-E678h (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t pad_e657[34];
extern uint16_t call_rate_limit_e655;
extern uint16_t call_rate_limit_e653;
extern uint16_t card_type_nibble_tbl[15];
extern uint8_t scard_key_tab[20][8];
extern uint8_t pad_e23f[854];

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "RAMTYPES.H"

/* the map, in address order */
uint8_t pad_e23f[854];                               /* E23F: unused RAM E23F-E594 */
uint8_t scard_key_tab[20][8];                        /* E595 */
uint16_t card_type_nibble_tbl[15];                   /* E635  (MTR1 extent) */
uint16_t call_rate_limit_e653;                       /* E653 */
uint16_t call_rate_limit_e655;                       /* E655 */
uint8_t pad_e657[34];                                /* E657: unused RAM E657-E678 */
