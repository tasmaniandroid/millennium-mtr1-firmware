/* TARIFOVR.H -- TARIFOVR */
#ifndef TARIFOVR_H
#define TARIFOVR_H
#include "TYPES.H"

uint8_t tariff_time_override_check(uint32_t t, uint32_t *next);
void tariff_override_ctx_load(uint8_t mode, struct tar_ctx *p);
uint8_t tariff_load_table_from_cmd(void);
#endif
