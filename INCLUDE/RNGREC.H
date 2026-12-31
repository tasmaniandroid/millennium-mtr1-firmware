/* RNGREC.H -- prototypes of the functions RNGREC.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef RNGREC_H
#define RNGREC_H

#include "TYPES.H"
#include "BUFPOOL.H"
#include "NVSTORE.H"

void index_image_rebuild_seal(void);
void ring_post_pend_c38_idx_img(uint8_t x);
void ring_post_pending_class25(uint8_t x);
void ring_rec_commit_and_notify(uint16_t entry, const uint8_t *rec, uint8_t flag);

#endif
