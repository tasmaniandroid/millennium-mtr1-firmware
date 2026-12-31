/* RAMC07.C -- the RAM map AC89h-C3FDh (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t pad_c210[494];
extern uint16_t cfg_charge_allowance;
extern uint8_t pad_c20b[3];
extern struct rate_elt_u rate_elt_table[47];
extern uint8_t pad_c044[32];
extern uint8_t call_rec_nv_byte_c043;
extern uint8_t pad_c02f[20];
extern uint16_t call_rate_threshold;
extern uint8_t pad_c02b[2];
extern int32_t stats_blk_total_limit;
extern uint16_t stats_blk_count_limit;
extern uint16_t stats_counter_limit;
extern uint16_t provision_percent_c021;
extern uint8_t coin_unit_flags_tab[0x10];
extern uint16_t stats_count_increment_table[0x10];
extern int16_t charge_increment_table[0x10];
extern uint8_t pad_ac89[4936];

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "RAMBLKS.H"
#include "RAMTYPES.H"

/* the map, in address order */
uint8_t pad_ac89[4936];                              /* AC89: unused RAM AC89-BFD0 */
int16_t charge_increment_table[0x10];                /* BFD1 */
uint16_t stats_count_increment_table[0x10];          /* BFF1 */
uint8_t coin_unit_flags_tab[0x10];                   /* C011 */
uint16_t provision_percent_c021;                     /* C021 */
uint16_t stats_counter_limit;                        /* C023 */
uint16_t stats_blk_count_limit;                      /* C025 */
int32_t stats_blk_total_limit;                       /* C027 */
uint8_t pad_c02b[2];                                 /* C02B: unused RAM C02B-C02C */
uint16_t call_rate_threshold;                        /* C02D */
uint8_t pad_c02f[20];                                /* C02F: unused RAM C02F-C042 */
uint8_t call_rec_nv_byte_c043;                       /* C043 */
uint8_t pad_c044[32];                                /* C044: unused RAM C044-C063 */
rate_elt_t rate_elt_table[47];                       /* C064  (MTR1 extent) */
uint8_t pad_c20b[3];                                 /* C20B: unused RAM C20B-C20D */
uint16_t cfg_charge_allowance;                       /* C20E */
uint8_t pad_c210[494];                               /* C210: unused RAM C210-C3FD */
