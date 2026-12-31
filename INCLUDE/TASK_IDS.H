/* TASK_IDS.H -- the kernel task ids of MTR1 PBAXS05 (task descriptor table task_desc_table, 38 entries; task ids are
 * < TASK_COUNT).  Generated from the task table of the project record and the descriptor table; the 2.11
 * role names flow forward where the byte-exact objects proved the pairing (TASK_CARDSLOT 1Dh, TASK_CARD_ASYNC_SESS 21h,
 * TASK_CDR_SUMMARY 22h and TASK_CALL_STATE_EVENT 23h differ from 2.11).  Do not edit by hand. */
#ifndef TASK_IDS_H
#define TASK_IDS_H

#define TASK_COUNT               0x26   /* entries of the task descriptor table (TCBs) */
#define TASK_IDLE                0x00   /* idle task */
#define TASK_UPTIME              0x01   /* no handler (empty descriptor) */
#define TASK_RAM_AUDIT           0x02   /* no handler (empty descriptor); role inferred from the handler */
#define TASK_STARTUP             0x03   /* no handler (empty descriptor) */
#define TASK_CFG_WRITE           0x04   /* no handler (empty descriptor); role inferred from the handler */
#define TASK_NCC_L2              0x05   /* no handler (empty descriptor) */
#define TASK_NCC_SESSION         0x06   /* no handler (empty descriptor) */
#define TASK_LINE_CALL           0x07   /* no handler (empty descriptor) */
#define TASK_DLA                 0x08   /* no handler (empty descriptor) */
#define TASK_CALL_STATE          0x09   /* no handler (empty descriptor) */
#define TASK_CALL_INPUT          0x0a   /* no handler (empty descriptor) */
#define TASK_PERIPH_MAIN         0x0b   /* no handler (empty descriptor) */
#define TASK_DTMF_SESS           0x0c   /* no handler (empty descriptor) */
#define TASK_RELAY_SEQ_A         0x0d   /* no handler (empty descriptor) */
#define TASK_RELAY_SEQ_B         0x0e   /* no handler (empty descriptor) */
#define TASK_RELAY_SEQ_C         0x0f   /* no handler (empty descriptor) */
#define TASK_UI_CALL_SCREEN      0x10   /* no handler (empty descriptor) */
#define TASK_MENU                0x11   /* no handler (empty descriptor) */
#define TASK_CRAFT_TEST          0x12   /* no handler (empty descriptor) */
#define TASK_UI                  0x13   /* no handler (empty descriptor) */
#define TASK_PERIPH_UI           0x14   /* no handler (empty descriptor) */
#define TASK_TERMINAL_STATUS     0x15   /* no handler (empty descriptor) */
#define TASK_SWIPE               0x16   /* no handler (empty descriptor) */
#define TASK_DTMF_EVENT          0x17   /* no handler (empty descriptor) */
#define TASK_CALL_TONE           0x18   /* no handler (empty descriptor) */
#define TASK_UI_INPUT            0x19   /* no handler (empty descriptor) */
#define TASK_UI_CALL_EVENT       0x1a   /* no handler (empty descriptor) */
#define TASK_PERIPH_POLL         0x1b   /* no handler (empty descriptor) */
#define TASK_CALL_UI_EVENTS      0x1c   /* no handler (empty descriptor) */
#define TASK_CARDSLOT            0x1d   /* no handler (empty descriptor) */
#define TASK_UI_CALL_INPUT       0x1e   /* no handler (empty descriptor) */
#define TASK_RATE_MSG            0x1f   /* no handler (empty descriptor) */
#define TASK_CALL_INPUT_FLAGS    0x20   /* no handler (empty descriptor) */
#define TASK_CARD_ASYNC_SESS     0x21   /* no handler (empty descriptor) */
#define TASK_CDR_SUMMARY         0x22   /* no handler (empty descriptor) */
#define TASK_CALL_STATE_EVENT    0x23   /* no handler (empty descriptor) */
#define TASK_24                  0x24   /* no handler (empty descriptor) */
#define TASK_25                  0x25   /* no handler (empty descriptor) */

#endif
