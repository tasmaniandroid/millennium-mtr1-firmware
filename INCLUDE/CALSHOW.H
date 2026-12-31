/* CALSHOW.H -- prototypes of the functions CALSHOW.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CALSHOW_H
#define CALSHOW_H

#include "TYPES.H"
#include "CALL.H"

void call_stat_via_tariff_lkup(uint8_t a, uint8_t b);
void call_status_display_select(uint8_t a, uint8_t b);

#endif
