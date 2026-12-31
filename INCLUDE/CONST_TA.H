/* CONST_TA.H -- the resident CONST pool 123Bh-3A53h of MTR1 PBAXS05: the record types and one declaration of every pool
 * object the modules address by name (defined in RESIDENT\CPOOL.C, in address order; the 2.11 const_tables.h model). */
#ifndef CONST_TABLES_H
#define CONST_TABLES_H
#include "TYPES.H"
#include "CRAFT.H"   /* menu_ent, menu_node_ent: the craft menu tables */

/* NCC record descriptor (10 B): ncc_rec_tab_a / ncc_rec_tab_b */
struct ncc_rec { uint8_t id; uint8_t type; uint16_t len; uint16_t ref; uint16_t w6; const uint8_t *dflt; };
/* task descriptor (8 B): the first 6 bytes seed the TCB, entry = the task handler */
struct task_desc { uint8_t flags; uint8_t period; uint16_t w2; uint16_t w4; void (*entry)(); };
/* craft operation sub-record (13 B) */
struct craft_sub_rec { uint8_t b[11]; void (*poll)(); };
/* craft menu record (11 B): node code, flag, message numbers, node handler, sub-record */
struct menu_rec { uint16_t node; uint8_t flag; uint16_t msg; uint16_t msg2; void (*handler)(); const struct craft_sub_rec *sub; };
typedef int (*menu_fn)();
typedef void (*far_fn)();   /* a far entry: 16-bit, the veneer address of the function */
/* craft menu group (15 B): group code, flags, timer cell, its records, gate / done / leave hooks */
struct menu_group { uint16_t code; uint8_t mode; uint8_t level; const uint16_t *tmo; const struct menu_rec *recs; uint8_t count;
                    menu_fn enter; menu_fn done; menu_fn leave; };
/* call-route step entry (4 B): step kind, step handler */
struct step_ent { uint16_t kind; uint8_t (*fn)(uint16_t flags, uint8_t *p); };
/* config write-back table entry (CFGWRBK.C): mask, lengths, RAM cell, image, default source */
struct cfg_wb_ent {
    uint16_t mask;
    uint8_t len;
    uint8_t count;
    uint8_t *addr;
    uint8_t *img;
    const uint8_t *src;
};

/* VFD message record (32 B): 20-character text and 12 parameter bytes (vfd_msg_tab) */
struct vfd_msg_rec { char text[20]; uint8_t param[12]; };

/* ---- the pool objects, in address order (generated with the tree; RESIDENT\CPOOL.C defines them) ---- */
extern const uint8_t vfd_bringup_msg_a[7];                     /* 123b */
extern const uint8_t vfd_bringup_msg_b[7];                     /* 1242 */
extern const uint16_t ram_audit_ptr_tab[5];                    /* 1249 */
extern const uint8_t ncc_audit_default_rows[63];               /* 1253 */
extern const char fw_ident_mark[1];                            /* 1292 */
extern const char fw_load_id_text[7];                          /* 1293 */
extern const char fw_version_text[20];                         /* 129a */
extern const uint8_t prov_default_blk_16[597];                 /* 12ae */
extern const uint16_t prov_default_len_16;                     /* 1503 */
extern const uint8_t vfd_msg_tab_hdr[10];                      /* 1505 */
extern const struct vfd_msg_rec vfd_msg_tab[20];               /* 150f */
extern const uint8_t call_tone_param_tab[5];                   /* 17aa */
extern const uint16_t call_tone_timeout;                       /* 17af */
extern const uint16_t call_tone_timeout_b;                     /* 17b1 */
extern const uint16_t startup_state_tab[21];                   /* 181a */
extern const char txt_en_insert_card[627];                     /* 1a54 */
extern const char txt_en_calling[85];                          /* 1cc7 */
extern const char txt_en_dial_next_call[159];                  /* 1d1c */
extern const char txt_en_use_button[14];                       /* 1dbb */
extern const char txt_en_no_charge[229];                       /* 1dc9 */
extern const char txt_en_emergency_only[242];                  /* 1eae */
extern const char txt_en_board_not_responding[349];            /* 1fa0 */
extern const char txt_en_insert_remove_card[1095];             /* 20fd */
extern const uint8_t prov_default_tag_1b[1];                   /* 2544 */
extern const uint16_t prov_default_len_1b;                     /* 2545 */
extern const char txt_es_inserte_tarjeta[244];                 /* 2547 */
extern const char txt_es_tarjeta_invertida[392];               /* 263b */
extern const char txt_es_llamando[76];                         /* 27c3 */
extern const char txt_es_marque_siguiente[164];                /* 280f */
extern const char txt_es_proxima_llamada[22];                  /* 28b3 */
extern const char txt_es_no_se_cobro[219];                     /* 28c9 */
extern const char txt_es_solo_emergencia[69];                  /* 29a4 */
extern const char txt_es_servicio_monedas[40];                 /* 29e9 */
extern const char txt_es_llamada_entrante[128];                /* 2a11 */
extern const char txt_es_tarjeta_no_responde[365];             /* 2a91 */
extern const char txt_es_espere_tarifa[558];                   /* 2bfe */
extern const char txt_es_marque_numero[523];                   /* 2e2c */
extern const uint8_t timer_slot_zero_src[23];                  /* 3037 */
extern const uint16_t prov_default_len_1d;                     /* 3050 */
extern const uint8_t prov_default_tag_1d[1];                   /* 3052 */
extern const uint8_t cfg_ee_default[0x2c];                     /* 3053 */
extern const struct cfg_wb_ent cfg_wb_tab[12];                 /* 307f */
extern const struct cfg_wb_ent * cfg_wb_tab_end;               /* 30f9 */
extern const uint8_t stat_flags_zero_src[24];                  /* 30fd */
extern const uint8_t install_mode_phase_map[4];                /* 3115 */
extern const int32_t secs_per_day;                             /* 311d */
extern const uint8_t rtc_month_len[24];                        /* 3123 */
extern uint8_t *ui_msg_ram_tab[2];                             /* 313b */
extern const uint8_t ncc_slots_end_ptr[2];                     /* 313f */
extern const uint16_t crc16_arc_res_tbl[256];                  /* 3141 */
extern const struct ncc_rec ncc_rec_tab_a[59];                 /* 3341 */
extern const struct ncc_rec *ncc_rec_tab_a_end_w;              /* 35b8 */
extern const struct task_desc task_desc_table[38];             /* 35ba */
extern const uint8_t slot_bit_tbl[4];                          /* 36ea */
extern const uint8_t msg_pair_tab_dflt[10];                    /* 36ee */
extern const uint8_t msg_pair_tab_0[234];                      /* 36f8 */
extern const uint8_t msg_pair_tab_1[234];                      /* 37e2 */
extern const uint8_t msg_currency_tab[30];                     /* 38cc */
extern const uint8_t msg_char_map[23];                         /* 38ea */
extern const uint8_t vfd_glyph_tab[17];                        /* 3901 */
extern const uint8_t coin_code_chars[16];                      /* 3912 */
extern const uint8_t tariff_call_mode_idx[16];                 /* 3922 */
extern const uint8_t card_bit_mask_tbl[8];                     /* 3932 */
extern const uint16_t card_unit_weight_a[5];                   /* 393a */
extern const uint16_t card_unit_weight_b[5];                   /* 3944 */
extern const uint16_t card_unit_weight[5];                     /* 394e */
extern const uint8_t card_mult_lut[4];                         /* 3958 */
extern const uint16_t menu_tmo_default;                        /* 395c */
extern const uint16_t menu_tmo_short;                          /* 395e */
extern const uint16_t menu_session_tmo;                        /* 3960 */
extern const uint16_t menu_tmo_mid;                            /* 3962 */
extern const uint8_t craft_op_msg_tbl[13];                     /* 3964 */
extern menu_ent menu_item_tab[17];                             /* 3971 */
extern const uint8_t menu_item_tab_count;                      /* 3a0a */
extern menu_ent *menu_item_tab_end;                            /* 3a0b */
extern menu_node_ent menu_state_tab[9];                        /* 3a0d */
extern const uint8_t menu_state_tab_count;                     /* 3a31 */
extern menu_node_ent *menu_state_tab_end;                      /* 3a32 */
extern const uint16_t err_class_tab[8];                        /* 3a34 */
extern const uint16_t des_key_xor_tbl[8];                      /* 3a44 */
/* ---- end of the generated declarations ---- */

/* reader views of pool objects (the same object, read with another element type) */
#define NCC_REC_TAB_A_BYTES  ((const uint8_t *)ncc_rec_tab_a)   /* the 10-byte records walked as bytes */

#endif
