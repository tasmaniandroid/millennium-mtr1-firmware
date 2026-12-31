/* RAMC06.C -- the RAM map A6B1h-A952h (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t pad_a951[2];
extern uint8_t call_class_rows[21][0x20];

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "RAMTYPES.H"

/* the map, in address order */
uint8_t call_class_rows[21][0x20];                   /* A6B1 */
uint8_t pad_a951[2];                                 /* A951: unused RAM A951-A952 */
