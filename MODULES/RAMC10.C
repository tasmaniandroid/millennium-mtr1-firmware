/* RAMC10.C -- the RAM map EC46h-EDF4h (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t ncc_tx_pending_flag;
extern uint8_t cfg_ram_block[0x60];
extern uint8_t ncc_session_tx_flag;
extern uint16_t cfg_ram_init_magic;
extern union ncc_record_b40a_base_u ncc_record_b40a_base;
extern uint8_t periph_crc16_result[2];
extern uint8_t pad_ed72[1];
extern union cdr_call_record_buf_u cdr_call_record_buf;
extern struct cdr_open_record_buf_s cdr_open_record_buf;
extern union call_stats_record_buf_u call_stats_record_buf;
extern uint8_t startup_rec_b2db_buf[0x64];

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "CDRRECT.H"
#include "NCCRECS.H"
#include "RAMTYPES.H"

/* the map, in address order */
uint8_t startup_rec_b2db_buf[0x64];                  /* EC46 */
union call_stats_record_buf_u call_stats_record_buf; /* ECAA */
struct cdr_open_record_buf_s cdr_open_record_buf;    /* ECFC */
union cdr_call_record_buf_u cdr_call_record_buf;     /* ED37 */
uint8_t pad_ed72[1];                                 /* ED72: unused RAM ED72-ED72 */
uint8_t periph_crc16_result[2];                      /* ED73 */
union ncc_record_b40a_base_u ncc_record_b40a_base;   /* ED75 */
uint16_t cfg_ram_init_magic;                         /* ED91 */
uint8_t ncc_session_tx_flag;                         /* ED93 */
uint8_t cfg_ram_block[0x60];                         /* ED94 */
uint8_t ncc_tx_pending_flag;                         /* EDF4 */
