/* DIAVALID.H -- prototypes of the functions DIAVALID.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef DIAVALID_H
#define DIAVALID_H

#include "TYPES.H"
#include "CALL.H"

void dial_class_match_route(uint8_t *digits, uint8_t *res);   /* MTR1: compiled C (CALTONE.C); 2.11 hand asm */
void dialstr_stack_top_check(uint16_t flags, uint8_t *arg);   /* MTR1 shape: no result, pointer argument */

#endif
