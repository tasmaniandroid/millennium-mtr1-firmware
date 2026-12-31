/* NCCSESS.H -- prototypes of the functions NCCSESS.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef NCCSESS_H
#define NCCSESS_H

#include "TYPES.H"
#include "CALL.H"
#include "NCC.H"

void ncc_session_reset(void);
void provision_table_write(struct ncc_rec_hdr *rec, uint16_t a, uint16_t b, uint16_t c, uint32_t d);
void ncc_diag_inc(uint16_t *counter);
uint8_t ncc_tx_record_build(void);
void read_b2a3_b2a4_pair_delay(uint8_t *p);
void sched_timer_snapshot_setup(uint16_t *p, uint16_t delta);
uint16_t seq_counter_next_nonzero(void);

uint8_t ncc_queue_slot_flag80_test(uint8_t id);
uint8_t * ncc_queue_find_free_slot(struct ncc_queue_desc *q);
void ncc_queue_slot_finalize(struct ncc_queue_desc *q, struct ncc_qslot *s, uint16_t *clr);
uint8_t ncc_queue_pending(struct ncc_queue_desc *q, uint8_t flags);
void ncc_queue_rebuild_pointers(struct ncc_queue_desc *q);
void ncc_queue_reset(struct NccQueue *q);
#endif
