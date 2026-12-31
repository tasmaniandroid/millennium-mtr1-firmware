/* PCHAN.H -- peripheral-channel A/B sessions and frame protocol */
#ifndef PCHAN_H
#define PCHAN_H

#include "TYPES.H"
#include "PCHANQ.H"
#include "PCHANREC.H"
#include "RAMBLKS.H"
#include "PCHANST.H"

#define B4E_NSTATES 4                 /* cb98 <= 3 indexes the handler table */
#define B4E_LOGMOD  0x0b              /* event_log_post module id (label far_b3c_7301(0xb, 7, 0xc, ..)) */
#define B4E_LOG_BADSTATE 7            /* log code, len 0xc */

/* ROM table at bank_4e:6b2c, 4 words: 5bc0 5d59 64d5 6a62 (verified bytes) */
#define BUFH_IS_NULL(h)   ((h).lo == 0 && (h).hi == 0)

/* ------------------------------------------------------------------------------------------
 * Event codes (inferred from the dispatch in task_main / rx_* and the ROM type table at 45:5298)
 * ------------------------------------------------------------------------------------------ */
#define PCHAN_A_EV_CMD_F7      7      /* queue-3 command opcode 0xf7                               */
#define PCHAN_A_EV_CMD_F8      8      /* queue-3 command opcode 0xf8                               */
#define PCHAN_A_EV_CMD_F9      9      /* queue-3 command opcode 0xf9                               */
#define PCHAN_A_EV_PEER_CAN   10      /* five consecutive 0x18 bytes on the wire (peer abort)       */
#define PCHAN_A_EV_NONE     0x14      /* header type with no event (ignored)                       */
/* A rx header type -> event code table at bank_45:5298 (19 entries, index = header type 0..18):
 *   type  1 -> 0x0b   3 -> 0x0c   5 -> 0x0d   6 -> 0x0e   7 -> 0x0f   8 -> 0x10   9 -> 0x11
 *   type 12 -> 0x12  14 -> 0x13   every other type -> 0x14 (none) */

#define PCHAN_B_EV_CMD_FA      5      /* queue-3 command opcode 0xfa                               */
#define PCHAN_B_EV_CMD_FB      6      /* queue-3 command opcode 0xfb                               */
#define PCHAN_B_EV_FRAME_ETB   7      /* STX..ETB BCC frame                                         */
#define PCHAN_B_EV_FRAME_ETX   8      /* STX..ETX BCC frame                                         */
#define PCHAN_B_EV_FRAME_EOT   9      /* STX..EOT BCC frame (the else-branch; see NOTES)           */
#define PCHAN_B_EV_BAD_FRAME  10      /* BCC / escape / overflow error                              */
#define PCHAN_B_EV_ENQ      0x0b
#define PCHAN_B_EV_ACK      0x0c
#define PCHAN_B_EV_NAK      0x0d
#define PCHAN_B_EV_EOT      0x0e
#define PCHAN_B_EV_NONE     0x0f

/* Channel state byte (A: cb5d, B: cb98). Closed value differs per channel. */
#define PCHAN_A_CLOSED         5
#define PCHAN_B_CLOSED         4
#define PCHAN_OPEN             0
#define PCHAN_A_LOGMOD         8
#define PCHAN_B_LOGMOD        10

/* ZMODEM framing bytes used by channel A (inferred). */
#define ZPAD   0x2a            /* '*'  */
#define ZDLE   0x18            /* CAN  */
#define ZBIN   0x41            /* 'A'  */
#define ZHEX   0x42            /* 'B'  */
#define XON    0x11
/* ZMODEM header types as the corpus uses them (index into the 45:5298 table). */
enum { ZRQINIT = 0, ZRINIT, ZSINIT, ZACK, ZFILE, ZSKIP, ZNAK, ZABORT, ZFIN, ZRPOS,
       ZDATA, ZEOF, ZFERR, ZCRC, ZCHALLENGE, ZCOMPL, ZCAN, ZFREECNT, ZCOMMAND };
/* channel B */

/* Task event groups of the current task (snapshot read by task_main) */

/* ROM templates copied by state_init */

/* ROM tables / templates */
typedef uint8_t crc_row_t[2];
typedef struct { uint8_t c[3]; } tmpl3_t;
typedef struct { uint8_t b[4]; } quad_t;

#define B48_NSTATES 5                 /* cb5d <= 4 indexes the handler table; larger = invalid state */
#define B48_LOGMOD  9                 /* event_log_post module id used by this bank */
#define B48_LOG_BADSTATE 0x14         /* log code: "event in invalid session state", len 0xc */

/* ROM table at bank_48:6f58, 5 words: 53d3 585c 5d44 62d8 6e29 (verified bytes) */

/* ---- types the modules of one bank shared (one definition each) ---- */
typedef struct { uint8_t code; uint8_t kind; uint32_t h; } b48_evt32_t;
typedef struct { uint8_t b[2]; } b48_hdr2_t;
typedef uint8_t (*b48_sfn32)(b48_evt32_t *);
typedef struct { uint8_t b[11]; } b_rx_blk_t;
struct pchan_a_params { uint8_t kind; uint16_t stash; };
typedef struct { uint8_t c[4]; } tmpl4_t;
typedef struct { uint8_t c[5]; } tmpl5_t;

/* ---- data declared by more than one module (one declaration each) ---- */

#endif
