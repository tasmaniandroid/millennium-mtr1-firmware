/* RAMC05.C -- the RAM map 8CA3h-A6ADh (the ordinary BSS, right after the C library's ERRNO and MMU180 at 8042h-80BDh).
   Every RAM cell of the range is defined once, in address order, the unused gaps as pad_XXXX arrays; a cell that contains
   other cells is laid down with them as labels in the RAMAnn.ASM unit that precedes or follows this one in FW.LNK.  The
   modules see each cell's declaration in GLOBALS.H or declare it themselves.  Generated from the RAM map table of the
   project record (kept outside this tree).

   SC180 lays a unit's BSS out in REVERSE order of first declaration (headers included), so the block below declares
   every object of this file highest address first, before anything else declares it: do not reorder it. */
#include "TYPES.H"

#pragma SEG(BSS,BSS)

/* early declarations, highest address first (see above) */
extern uint8_t pad_a6a6[8];
extern uint8_t msg_record_bytes_a6a5[1];
extern uint8_t pad_a689[28];
extern uint8_t call_input_mode_src;
extern uint8_t tariff_cmd_table_buf[0x198];
extern uint8_t pad_92ab[4677];
extern uint8_t ring_big_buf[0x3c9];
extern union table_ack_ring_view table_ack_ring;
extern uint8_t ring_rec_index_image[0x18];
extern union ncc_maint_queue_view ncc_maint_queue;
extern union ncc_alarm_queue_view ncc_alarm_queue;
extern uint8_t ring_rec_pending_class25[0x18];
extern uint8_t ring_rec_pending_class38[0x18];
extern union cdr_list_ring_view cdr_list_ring;
extern uint8_t ncc_slot_table[360];
extern uint8_t cdr_pending_flag_8cd1;
extern uint8_t cdr_flags_8cd0;
extern uint8_t call_snapshot_aux_buf[0x19];
extern uint8_t call_card_digits_backup[0x14];

/* the type headers (after the early block: a header may declare a cell of this unit) */
#include "RAMTYPES.H"
#include "RAMVIEWS.H"

/* the map, in address order */
uint8_t call_card_digits_backup[0x14];               /* 8CA3 */
uint8_t call_snapshot_aux_buf[0x19];                 /* 8CB7 */
uint8_t cdr_flags_8cd0;                              /* 8CD0 */
uint8_t cdr_pending_flag_8cd1;                       /* 8CD1 */
uint8_t ncc_slot_table[360];                         /* 8CD2 */
union cdr_list_ring_view cdr_list_ring;              /* 8E3A */
uint8_t ring_rec_pending_class38[0x18];              /* 8E52 */
uint8_t ring_rec_pending_class25[0x18];              /* 8E6A */
union ncc_alarm_queue_view ncc_alarm_queue;          /* 8E82 */
union ncc_maint_queue_view ncc_maint_queue;          /* 8E9A */
uint8_t ring_rec_index_image[0x18];                  /* 8EB2 */
union table_ack_ring_view table_ack_ring;            /* 8ECA */
uint8_t ring_big_buf[0x3c9];                         /* 8EE2 */
uint8_t pad_92ab[4677];                              /* 92AB: unused RAM 92AB-A4EF */
uint8_t tariff_cmd_table_buf[0x198];                 /* A4F0 */
uint8_t call_input_mode_src;                         /* A688 */
uint8_t pad_a689[28];                                /* A689: unused RAM A689-A6A4 */
uint8_t msg_record_bytes_a6a5[1];                    /* A6A5 */
uint8_t pad_a6a6[8];                                 /* A6A6: unused RAM A6A6-A6AD */
