/* SWPCTL.H -- prototypes of the functions SWPCTL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef SWPCTL_H
#define SWPCTL_H

#include "TYPES.H"
#include "CARD.H"

void swipe_disable(void);
void swipe_rx_set_enable(void);

uint8_t dial_pack_state_is_2(void);
#endif
