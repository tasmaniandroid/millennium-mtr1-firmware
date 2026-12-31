/* RAMC11.C -- the RAM map EE0Eh-EE34h (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t ncc_req10_timestamp[6];
extern uint8_t ncc_session_flag_ee2e;
extern uint8_t ncc_tx_slot_sel;
extern uint8_t ncc_call_reason_code_copy;
extern uint8_t ncc_req11_timestamp[4];
extern uint8_t ncc_session_flag_ee27;
extern uint8_t pad_ee25[2];
extern uint8_t call_rec_pub_flags;
extern uint8_t opt0_latched_flag;
extern uint8_t call_mode_param_ee22[1];
extern uint8_t call_rec_pub_route_index;
extern uint8_t call_rec_pub_date6[6];
extern uint8_t pad_ee13[8];
extern union call_rec_dial_digits_u call_rec_dial_digits;
extern uint8_t call_rec_pub_flag_bit1;
extern uint8_t call_rec_pub_tmp_byte;
extern uint8_t call_rec_pub_const_3f;

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "CDRRECT.H"
#include "RAMTYPES.H"

/* the map, in address order */
uint8_t call_rec_pub_const_3f;                       /* EE0E */
uint8_t call_rec_pub_tmp_byte;                       /* EE0F */
uint8_t call_rec_pub_flag_bit1;                      /* EE10 */
union call_rec_dial_digits_u call_rec_dial_digits;   /* EE11 */
uint8_t pad_ee13[8];                                 /* EE13: unused RAM EE13-EE1A */
uint8_t call_rec_pub_date6[6];                       /* EE1B */
uint8_t call_rec_pub_route_index;                    /* EE21 */
uint8_t call_mode_param_ee22[1];                     /* EE22 */
uint8_t opt0_latched_flag;                           /* EE23 */
uint8_t call_rec_pub_flags;                          /* EE24 */
uint8_t pad_ee25[2];                                 /* EE25: unused RAM EE25-EE26 */
uint8_t ncc_session_flag_ee27;                       /* EE27 */
uint8_t ncc_req11_timestamp[4];                      /* EE28 */
uint8_t ncc_call_reason_code_copy;                   /* EE2C */
uint8_t ncc_tx_slot_sel;                             /* EE2D */
uint8_t ncc_session_flag_ee2e;                       /* EE2E */
uint8_t ncc_req10_timestamp[6];                      /* EE2F */
