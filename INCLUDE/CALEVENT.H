/* CALEVENT.H -- prototypes of the functions CALEVENT.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALEVENT_H
#define CALEVENT_H

#include "TYPES.H"
#include "CALL.H"

void call_dial_reset_decode(void);
void call_event_entry_not_st12(void);
uint8_t call_setup_compare(uint8_t kind);

void call_state_tail_check(void);
#endif
