/* CARDSESS.H -- prototypes of the functions CARDSESS.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CARDSESS_H
#define CARDSESS_H

#include "TYPES.H"

uint8_t swipe_is_active(void);
uint8_t card_sess_flag1_test(void);
uint8_t card_sess_flag0_test(void);

#endif
