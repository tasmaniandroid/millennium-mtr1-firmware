/* OPCBUF.H -- prototypes of the functions OPCBUF.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef OPCBUF_H
#define OPCBUF_H

#include "TYPES.H"
#include "BUFPOOL.H"
#include "KERNEL.H"

uint8_t ctl_table_scan_hij_flags(void);
void opcode_flag_byte_set(const uint8_t *p, uint8_t val);

#endif
