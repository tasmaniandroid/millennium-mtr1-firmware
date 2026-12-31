/* PROVFLAG.C -- MTR1 (PBAXS05) window 10, 6436h-6584h: provisioning-table fault flags.
 * 1 C function.  2.11 counterpart: provision_flags_sync in EVTFLAG.C, with ctl_table_scan_hij_flags (OPCBUF.C)
 * inlined, only its first (resident) record table scanned.
 *
 * provision_flags_sync: walks the resident NCC record table ncc_rec_tab_a (ten-byte records) and sets a flag
 *  for each type 48h / 49h / 4Ah record whose referenced byte (record ref - 3) is zero; the three flags go to
 *  bit 0 of term_fault_word_b low / term_fault_word_a low / term_fault_word_a high, craft_call_mode_flags bit 7
 *  is cleared, and the function returns 1 when a fault word changed or any flag is set while mode is 0.
 *  2.11 scans a second, far-memory table (ncc_rec_tab_b) through dma_block_copy_farmem_alt2; MTR1 has none.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "KERNEL.H"
#include "GLOBALS.H"
#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */

/* ---- functions defined in this module ---- */
uint8_t provision_flags_sync(uint8_t mode);

uint8_t provision_flags_sync(uint8_t mode)
{
    const struct ncc_rec *p;
    uint16_t a;
    uint8_t f;
    uint8_t rv;
    uint16_t s52, s50;
    f = 0;
    rv = 0;
    for (p = ncc_rec_tab_a; p < ncc_rec_tab_a_end_w; p++) {
        a = p->ref - 3;
        if (p->type == 0x48 && *(uint8_t *)a == 0)
            f |= 1;
        else if (p->type == 0x49 && *(uint8_t *)a == 0)
            f |= 2;
        else if (p->type == 0x4a && *(uint8_t *)a == 0)
            f |= 4;
    }
    s52 = term_fault_word_b.w;
    s50 = term_fault_word_a.w;
    if (f & 1)
        term_fault_word_b.b.lo |= 1;
    else
        term_fault_word_b.b.lo &= 0xfe;
    if (f & 2)
        term_fault_word_a.b.lo |= 1;
    else
        term_fault_word_a.b.lo &= 0xfe;
    if (f & 4)
        term_fault_word_a.b.craft_oos_flags |= 1;
    else
        term_fault_word_a.b.craft_oos_flags &= 0xfe;
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xff7f;
    if (term_fault_word_b.w != s52 || term_fault_word_a.w != s50 || (f && mode == 0))
        rv = 1;
    return rv;
}
