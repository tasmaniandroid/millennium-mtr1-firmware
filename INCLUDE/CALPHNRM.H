/* CALPHNRM.H -- prototypes of the functions CALPHNRM.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALPHNRM_H
#define CALPHNRM_H

#include "TYPES.H"
#include "CALL.H"

void call_phase_update_by_event(uint8_t *p, uint8_t fl);
uint8_t call_tariff_prime_remaining(uint8_t flag);
void snapshot_save_or_restore(void);

void call_record_snapshot_save(void);
#endif
