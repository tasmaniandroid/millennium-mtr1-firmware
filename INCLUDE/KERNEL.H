/* KERNEL.H -- tasks, events, software timers, RTC/date and boot state */
#ifndef KERNEL_H
#define KERNEL_H

#include "TYPES.H"
#include "CONST_TA.H"

/* task_ids.h -- kernel task ids of FW 2.11 NKA1X02 (descriptor table @29ac, 0x36 slots), derived from the ROM's task descriptor table.
 * TASK_<role> = the position of <role>'s entry in that table: the id the scheduler dispatches to <role>'s handler
 * (comment = handler). The FW 2.11 and FW 2.12 headers define the same names (a task removed in FW 2.12 is a comment there).
 * Do not edit by hand: regenerated from the descriptor table. */
#include "TASK_IDS.H"   /* the kernel task ids (TASK_COUNT, TASK_<role>) */

/* constants moved from boot.c for the allocator extractor */
#define BSF_STAGE34_DONE   0x40
#define BSF_RESET_HANDLED  0x80
#define BSF_STAGE_MASK     0x3c
#define BSF_NOSTART_MASK   0x4a
#define BSF_JUMP_MASK      0xac
#define CRAFT_TASK_ID      TASK_MENU /* task signalled with the smartcard-check verdict (menu task: 2.11 0x11) */
#define CARD_MSG_TASK_ID TASK_CARD_MSG /* task id of card_msg_task (2.11 0x21) */

/* ---- ROM handler bodies installed into the slots (bank_00 resident code, hand asm) ---- */

/* ---- ROM constants ---- */
#define SECS_PER_DAY   86400UL            /* u32 at ROM 246d (80 51 01 00) */
#define TASK_PERIPH TASK_PERIPH_POLL   /* keypad / peripheral poll task (2.11 0x1b) */
#define PCHAN_A_TASK        TASK_PCHAN_A   /* 2.11 0x33 */
#define PCHAN_B_TASK        TASK_PCHAN_B   /* 2.11 0x35 */

/* ---- types the modules of one bank shared (one definition each) ---- */
typedef struct { uint8_t b0, b1, rd, wr; } ring_hdr_b03;
struct ent { uint8_t state; };
struct flagbyte { uint8_t b; };
struct lcfg { uint8_t b0, b1, b2, b3; };
struct msg_reply_c72 { uint8_t pad[3]; uint16_t len; uint8_t data[1]; };
struct nvh { uint16_t w0; uint16_t w2; uint8_t type; uint8_t b5; };
struct nvh7 { uint16_t w0; uint16_t w2; uint8_t type; uint16_t len; };
struct opc_rec { uint8_t cls; uint8_t b1; uint16_t size; uint16_t dst; uint16_t len; uint16_t src; };
struct rng_ent { uint16_t w0, w1, w2; };
struct w72_date { uint16_t year; uint8_t f[5]; };
struct w72_hdr { uint8_t tag; uint8_t b1; uint16_t w; };

/* ---- data declared by more than one module (one declaration each) ---- */

/* ---- functions: one prototype each, as defined ---- */
unsigned long strtoul(const char *s, char **end, int base);   /* SC180.LIB STRTOUL */
void uart1_idle_handlers_on_reset(void);

#endif
