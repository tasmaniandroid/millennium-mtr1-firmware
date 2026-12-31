/* RAM8000.C -- the RAM map 803Ch-8041h (segment RAM8, below the C library's BSS).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,RAM8)

/* early declarations, highest address first (see above) */
extern uint16_t sram_magic_8040;
extern uint16_t sram_magic_marker_a;
extern uint8_t hw_init_flag_803d;
extern uint8_t pad_803c[1];

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "RAMTYPES.H"

/* the map, in address order */
uint8_t pad_803c[1];                                 /* 803C: unused RAM 803C-803C */
uint8_t hw_init_flag_803d;                           /* 803D */
uint16_t sram_magic_marker_a;                        /* 803E */
uint16_t sram_magic_8040;                            /* 8040 */
