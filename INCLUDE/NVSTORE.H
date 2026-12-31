/* NVSTORE.H -- battery-RAM record rings and NV store */
#ifndef NVSTORE_H
#define NVSTORE_H

#include "TYPES.H"
#include "NCCRING.H"
#include "CONST_TA.H"

/* slot marker byte (slot+0), observed values */
#define SLOT_FREE       0x00   /* free / retired */
#define SLOT_COMMITTED  0x80   /* written by ring_commit_slot, waiting to be sent */
#define SLOT_SENT       0x81   /* emitted into the tx frame, waiting for the ack */
#define RING_T_INDEX    0x05   /* the special ring type whose emit path is ring_index_table_update */

/* ---- cross-bank callees ---- */

/* ---- functions defined in bank_72.c ---- */

/* ---- names as the C modules call them ---- */
#ifdef BANK72_SRC_ALIASES
/* cdr.c: cdr_list_alloc(count): the real routine takes the ring descriptor (the `count` in the
 * src extern is a mis-recovered argument); returns the slot address or 0 when the ring is full. */
#define cdr_list_alloc(count) ((void *)(uintptr_t)ring_poll_pending_flush(&cdr_list_ring.f))
#define cdr_post_record(entry, rec, flag)  ring_rec_commit_and_notify((uint16_t)(uintptr_t)(entry), (rec), (flag))
/* 2-arg callers leave the third stack word undefined in the original; assumed 0 here */
#define record_copy_to_slot(entry, rec)    ring_rec_commit_and_notify((uint16_t)(uintptr_t)(entry), (rec), 0)
#define ncc_ring_emit(ring)                ring_rec_write_with_header((struct ring *)(ring))
#define ncc_ring_retire(ring)              ring_record_validate_read((struct ring *)(ring))
#define bcd_cmp_3a48(p, n, k)              bcd_luhn_check_digit((p), (n), (k))
#endif

/* ---- functions: one prototype each, as defined ---- */

#endif
