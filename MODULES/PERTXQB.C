/* PERTXQB.C -- MTR1 (PBAXS05) window 10 7AABh-7CD9h: error_report, the error/event report entry point.
 * In FW 2.11 error_report is the hand-assembly routine PERTXQ.ASI (ASM); here it is a C function (far, slot 45EAh).
 * 1 C function.
 */
#include "TYPES.H"
#include "NCCQDESC.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "NCCQUEUE.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "EVTFLAG.H"
#include "KSCHED.H"
#include "NCCSESS.H"

/* MTR1 cell addresses in the comments */

/* ---- functions this module calls ---- */
struct ncc_queue_desc;
extern void rst_trap_common(uint16_t code);   /* resident, 0043h */

/* ---- functions defined in this module ---- */
/* K&R definition on purpose: callers in other modules declare it both `extern void error_report();` (default-promoted
   arguments) and through PERTXQ.H with a uint16_t prototype */
void error_report();

void error_report(err)
uint16_t err;
{
    uint8_t code;
    uint8_t *p;
    uint16_t w;
    uint8_t bit;

    code = err & 0x7f;
    if (ring_flags.b.craft_error_flags & 0x20)
        err = 0x1c28;
    else
        craft_install_check_code = code;
    ring_flags.b.craft_error_flags |= 0x20;
    if (err & 0x8000) {
        if (event_error_count >= 0xc8)
            err = 0x0d97;
        else
            event_error_count++;
    }
    if (svc_terminal_status & 0x80)
        rst_trap_common(5);
    if (code <= 0x27) {
        ncc_alarm_queue.f.err = 1;
        ncc_queue_rebuild_pointers(&ncc_alarm_queue.d);
        if (err == 0x0d97) {
            if (ncc_alarm_queue.f.unacked == *(uint16_t *)(ncc_alarm_queue.raw + 1))
                ncc_queue_reset(&ncc_alarm_queue.f);
            ncc_input_status_rec.raw[8] &= 0x7f;
        }
        event_flag_set_counted(err & 0x3ff, (uint8_t)((err & 0x0400) >> 8));
        if (err == 0x0d97) {
            ui_cardslot_flags.b.lo |= 0x80;
            rst_trap_common(5);
        }
    } else {
        p = cfg_ram_block + code;
        if (*p != 0xff)
            (*p)++;
        if ((code = (uint8_t)((err & 0x7000) >> 12)) != 0) {
            if ((w = err_class_tab[code]) != 0) {
                p = cfg_ram_block + (w & 0x7f);
                if (*p != 0xff)
                    (*p)++;
                bit = (uint8_t)(1 << (w & 7));
                code = (uint8_t)((w & 0x7f) >> 3);
                p = ev_bits_a + code;
                *p = *p | bit;
                p = ev_bits_b + code;
                *p = *p | bit;
            }
        }
    }
    if (ui_cardslot_flags.b.lo & 8)
        context_push(TASK_MENU, 0x40, 0);
    if (err & 0x0400)
        rst_trap_common(9);
    ring_flags.b.craft_error_flags &= 0xdf;
}
