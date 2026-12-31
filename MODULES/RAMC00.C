/* RAMC00.C -- the RAM map 80BEh-812Dh (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t card_sess_state;
extern uint8_t card_sess_flags;
extern uint8_t card_scan_byte;
extern uint8_t card_scan_bit;
extern uint8_t card_read_retry;
extern uint8_t card_scan_state;
extern uint8_t lrec_count_8127;
extern uint8_t lrec_count_8126;
extern uint8_t lrec_flag_8125;
extern uint8_t pad_8121[4];
extern uint8_t card_mult;
extern uint8_t pad_811a[6];
extern uint8_t call_last_key_8119;
extern int16_t cfg_charge_bias_8117;
extern int16_t cfg_charge_cell_8115;
extern uint16_t cfg_charge_flags_8113;
extern uint8_t card_type_hit_flags;
extern uint8_t call_dial_stage_flags;
extern uint16_t ui_dial_flags;
extern uint16_t call_aux_stage;
extern uint8_t call_acct_poll_count;
extern uint16_t sram_integrity_magic_810a;
extern uint8_t pad_80ca[64];
extern uint16_t sram_magic_marker_d;
extern uint16_t rst_save_hl;
extern uint16_t rst_save_de;
extern uint16_t rst_save_bc;
extern uint16_t rst_frame_ptr;
extern uint16_t sram_magic_marker_c;

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "RAMTYPES.H"

/* the map, in address order */
uint16_t sram_magic_marker_c;                        /* 80BE */
uint16_t rst_frame_ptr;                              /* 80C0  (ram-draft width) */
uint16_t rst_save_bc;                                /* 80C2  (ram-draft width) */
uint16_t rst_save_de;                                /* 80C4  (ram-draft width) */
uint16_t rst_save_hl;                                /* 80C6  (ram-draft width) */
uint16_t sram_magic_marker_d;                        /* 80C8 */
uint8_t pad_80ca[64];                                /* 80CA: unused RAM 80CA-8109 */
uint16_t sram_integrity_magic_810a;                  /* 810A */
uint8_t call_acct_poll_count;                        /* 810C */
uint16_t call_aux_stage;                             /* 810D */
uint16_t ui_dial_flags;                              /* 810F */
uint8_t call_dial_stage_flags;                       /* 8111 */
uint8_t card_type_hit_flags;                         /* 8112 */
uint16_t cfg_charge_flags_8113;                      /* 8113 */
int16_t cfg_charge_cell_8115;                        /* 8115 */
int16_t cfg_charge_bias_8117;                        /* 8117 */
uint8_t call_last_key_8119;                          /* 8119 */
uint8_t pad_811a[6];                                 /* 811A: unused RAM 811A-811F */
uint8_t card_mult;                                   /* 8120 */
uint8_t pad_8121[4];                                 /* 8121: unused RAM 8121-8124 */
uint8_t lrec_flag_8125;                              /* 8125 */
uint8_t lrec_count_8126;                             /* 8126 */
uint8_t lrec_count_8127;                             /* 8127 */
uint8_t card_scan_state;                             /* 8128 */
uint8_t card_read_retry;                             /* 8129 */
uint8_t card_scan_bit;                               /* 812A */
uint8_t card_scan_byte;                              /* 812B */
uint8_t card_sess_flags;                             /* 812C */
uint8_t card_sess_state;                             /* 812D */
