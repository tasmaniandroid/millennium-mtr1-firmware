/* LRCSTATB.C -- MTR1 (PBAXS05) window 14, 503Bh-5060h: line-record copies (13-byte record blocks).
 * 2 C functions.  2.11 counterpart: none in LRCSTATE.C (its lrec_nvram_restore_block there is a timer cancel; the
 * MTR1 routine of that name, the one the finished modules call, restores lrec_cur from lrec_prev).
 *
 * lrec_nvram_restore_block 503Bh slot 3BC4: memcpy(lrec_cur, lrec_prev, 13)  (the window-9 table label for 6482h
 *                                           was wrong; 6482h is stats_blk_scratch_clear)
 * lrec_prev_copy_to_stage  504Eh slot 3B1C: memcpy(lrec_stage, lrec_prev, 13)
 */
#include "TYPES.H"
#include "GLOBALS.H"
#include <STRING.H>   /* memcpy: library call */


/* ---- functions defined in this module ---- */
void lrec_nvram_restore_block(void);
void lrec_prev_copy_to_stage(void);

void lrec_nvram_restore_block(void) { memcpy(lrec_cur, lrec_prev, 13); }

void lrec_prev_copy_to_stage(void) { memcpy(lrec_stage, lrec_prev, 13); }
