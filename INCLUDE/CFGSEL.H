/* CFGSEL.H -- prototypes of the functions CFGSEL.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CFGSEL_H
#define CFGSEL_H

#include "TYPES.H"
#include "EEPROM.H"

void config_sel_cycle_next_b(void);
void config_sel_init_b(void);
uint8_t config_sel_pick_first_b(void);

#endif
