/* CMDTAB.H -- prototypes of the functions CMDTAB.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here. */
#ifndef CMDTAB_H
#define CMDTAB_H

#include "TYPES.H"
#include "APDU.H"

void cmd_table_reset(void);
uint8_t line_cfg_b2_get(uint8_t idx);
void modreg_init_all(uint8_t mode);
void cmd_cursor_rescan_hdlr_0e(void);

#endif
