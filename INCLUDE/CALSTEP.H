/* CALSTEP.H -- prototypes of the functions CALSTEP.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALSTEP_H
#define CALSTEP_H

#include "TYPES.H"
#include "CALL.H"

void call_step_advance_save(void);
void call_step_table_run_P2a(uint16_t flags, uint8_t *ptr);

#endif
