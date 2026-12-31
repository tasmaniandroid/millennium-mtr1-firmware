/* HWPORTCD.C -- MTR1 (PBAXS05) window 11, 76F9h-780Bh: card async session events -- port 40h bit 7 set/clear
 * (shadow ctrl40_out_shadow, written through io_port_store_byte) and the session release sequence.
 * 2.11 counterpart: HWPORTC3.C (card_async_sess_event_hdlr, portc3_clear_bit3/set_bit3, portc3_release_*).
 * MTR1 differences: the latch is port 40h bit 7 (2.11 port C3h bit 3, shadow card_c3_shadow); no PRT1 start/reload,
 * no card_c3 bit 2 set/clear around the session; portc3_release_signal_task and portc3_release_seq are one body
 * (77CDh, veneer 3F30h); the task id is 21h (2.11 27h); card_async_task27_notify and prt1_* are not in this module.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "PCHANST.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "PCHAN.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "Z180.H"

#include "CPUZ180.H"
#include "CMDTAB.H"
#include "KTIME.H"
#include "LRCSTATE.H"
#include "PCHBMAIN.H"
#include "BUFRING.H"
/* prototypes from KIPC.H, which this module does not include */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- RAM cells and constants not in the headers ---- */

/* ---- functions this module calls ---- */
extern void task_clear_flags_lo4_all();
extern void task_set_flags_alt(uint16_t a, uint16_t b, uint16_t c);

/* ---- functions defined in this module ---- */
uint16_t card_async_sess_event_hdlr(uint16_t unused);
void portc3_clear_bit3(void);
void portc3_set_bit3(void);
void portc3_release_seq(void);

uint16_t card_async_sess_event_hdlr(uint16_t unused)
{
    if (ui_screen_id == 1) {
        if (event_grp0.b.ctl_events & 1) {
            if (cfg_cdr_full_no_error & 4)
                dtmf_sess_active_flag = 0;
            portc3_clear_bit3();
            task_set_flags_alt(TASK_CARD_ASYNC_SESS, 2, card_async_timeout_d);
            task_set_flags_alt(TASK_CARD_ASYNC_SESS, 4, card_async_timeout_c);
        }
        if (event_grp0.b.ctl_events & 2) {
            portc3_set_bit3();
            task_set_flags_alt(TASK_CARD_ASYNC_SESS, 3, card_async_timeout_e);
        }
        if (event_grp0.b.ctl_events & 4) {
            portc3_clear_bit3();
            task_set_flags_alt(TASK_CARD_ASYNC_SESS, 2, card_async_timeout_d);
        }
        if (event_grp0.b.ctl_events & 8)
            portc3_release_seq();
    }
    return 0;
}

void portc3_clear_bit3(void)
{
    irq_disable();
    ctrl40_out_shadow &= 0x7f;
    io_port_store_byte(0x40, ctrl40_out_shadow);
    crit_exit_keep_ix();
}

void portc3_set_bit3(void)
{
    irq_disable();
    ctrl40_out_shadow |= 0x80;
    io_port_store_byte(0x40, ctrl40_out_shadow);
    crit_exit_keep_ix();
}

void portc3_release_seq(void)
{
    if (card_async_timeout_c > 0) {
        if (craft_session_active == 0 && ui_screen_id == 1) {
            if (aab7_mode == 0)
                dtmf_sess_active_flag = 0;
            else
                dtmf_sess_active_flag = 1;
        }
        task_flags_mask_sig_wrap(TASK_DTMF_EVENT);
        task_clear_flags_lo4_all(TASK_CARD_ASYNC_SESS);
        portc3_set_bit3();
    }
}
