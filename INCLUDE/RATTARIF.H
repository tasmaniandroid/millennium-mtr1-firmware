/* RATTARIF.H (MTR1 PBAXS05) -- prototypes of the functions RATTARIF.C defines (one header per module).
   Replaces the 2.11 header for MTR1: tariff_load_by_mode takes the mode only (the 2.11 FSM step / mode apply /
   commit are folded into it), tariff_amount_to_time_accum takes no amount, and the 2.11-only functions
   (period queries, rate lookup, sum-zero check, FSM step) do not exist.  RATTARIF.C itself does not include
   this header (it declares what it uses itself); it is for the callers. */
#ifndef RATTARIF_H
#define RATTARIF_H

#include "TYPES.H"
#include "RAMBLKS.H"

uint8_t tariff_load_by_mode(uint8_t mode);                       /* far w07:5cbf */
void tariff_table_normalize(struct tar_ctx *p);                  /* far w07:5fd2 */
void tariff_amount_to_time_accum(void);                          /* far w07:617f */
uint16_t tariff_rate_table_scan(void);                           /* far w07:652c */
uint8_t tariff_nibble_extract_by_index(int idx, uint8_t *buf);   /*  */
void tariff_table_init(void);                                    /*  */

#endif
