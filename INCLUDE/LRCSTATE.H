/* LRCSTATE.H -- prototypes of the functions LRCSTATE.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef LRCSTATE_H
#define LRCSTATE_H

#include "TYPES.H"
#include "CALL.H"

uint32_t cardslot_time_ref_get(void);
uint8_t cardslot_tstamp_validate(uint8_t *rec, uint16_t t, uint8_t f);
void lrec_clear(void);
void lrec_noop_stub(void);
uint8_t slot_find_first_active(uint8_t unused);

#endif
