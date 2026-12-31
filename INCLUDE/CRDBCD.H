/* CRDBCD.H -- CRDBCD */
#ifndef CRDBCD_H
#define CRDBCD_H
#include "TYPES.H"

uint8_t lrec_rec_differs_ref(uint8_t *rec);
void cfg_charge_cells_clear(void);
int16_t lrec_rec_time_get(uint8_t *rec);
uint8_t lrec_rec_matches_prev(uint8_t *rec);
uint8_t lrec_rec_equals_prev(uint8_t *rec);
uint8_t lrec_retry_below_limit(void);
uint8_t line_rec_flag3_find(void);
void charge_flag0_set_notify(void);
void card_sess_block_clear(void);
void card_sess_block_init(void);
void call_charge_card_check(void);
uint8_t scard_des_key_is_ready(uint8_t i);
void scard_des_key_setup(uint8_t slot);
int16_t card_value_decode_4b_table(uint8_t *cells);
#endif
