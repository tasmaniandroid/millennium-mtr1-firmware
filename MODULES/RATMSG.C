/* RATMSG.C -- MTR1 PBAXS05 window 2 piece of the 2.11 RATMSG module: message-feed buffer init.
 * 1 C function.  (The rest of the 2.11 RATMSG module -- rate-message display task -- is object
 * RATMSGB in window 12.)
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CALLBUFS.H"
#include "UI.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "RATMSG.H"
#include "VFDDRV.H"

/* MTR1: the message-node area starts 0x1be into route_entry_pool (2.11: +180) */
#define MSGQ_NODE_BASE  (route_entry_pool.raw + 0x1be)

/* ---- functions this module calls ---- */
extern void *_memset();

/* ---- functions defined in this module ---- */
void msgq_init_buf_set_cursor(uint8_t col);

void msgq_init_buf_set_cursor(uint8_t col)
{
    ram_86c8 = (struct mnode *)MSGQ_NODE_BASE;
    dial_digits_merge_flags = 0;
    dial_digits_merge_tab_index  = 0;
    _memset(dial_digits_merge_out_ptr = msgq_buf, 0, MSGQ_LEN);
    /* fold the store into the call arg so col (in A) is reused, not reloaded from (ix+4) */
    vfd_set_cursor(msgq_cursor_col = col);
}
