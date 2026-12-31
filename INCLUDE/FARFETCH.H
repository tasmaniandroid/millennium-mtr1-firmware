/* FARFETCH.H -- prototypes of the functions FARFETCH.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef FARFETCH_H
#define FARFETCH_H

#include "TYPES.H"
#include "CALL.H"
#include "KERNEL.H"

void call_rec_tmp_nv_byte_copy(uint8_t *dst);
void entry_fetch(uint8_t *out, uint8_t index);
void far_rate_elt_fetch(uint8_t *dst, uint8_t idx);

#endif
