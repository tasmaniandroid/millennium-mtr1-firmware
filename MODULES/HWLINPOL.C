/* HWLINPOL.C -- MTR1 (PBAXS05) window 9, 5E09h-5F08h: line-signal polls on the input port (port E0h = 2.11 port 41h).
 * 2.11 counterpart: HWLINPOL, source unchanged apart from the port read: inp(0x41) -> port_in(0xe0) and the task id
 * TASK_DTMF_EVENT / TASK_CALL_STATE as in KERNEL.H (17h / 09h in the ROM).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "BUFRING.H"


/* ---- functions this module calls ---- */

extern void task_signal(uint16_t task, uint16_t events);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions defined in this module ---- */
void line_signal_poll_p41_bit7(void);
void line_signal_poll_p41_2c(void);

void line_signal_poll_p41_bit7(void)
{
    if (dtmf_sess_active_flag == 0)
        return;
    if ((unsigned)port_in(0xe0) & 0x80) {
        if (dtmf_event_line_state == 0 || dtmf_event_line_state == 2) {
            if (++dtmf_event_line_poll_cnt < 0x0a)
                return;
            task_signal(TASK_DTMF_EVENT, 0x10);
            dtmf_event_line_poll_cnt = 0;
            dtmf_event_line_state = 1;
        } else {
            dtmf_event_line_poll_cnt = 0;
        }
    } else {
        if (dtmf_event_line_state == 1) {
            if (++dtmf_event_line_poll_cnt < 6)
                return;
            task_signal(TASK_DTMF_EVENT, 0x20);
            dtmf_event_line_poll_cnt = 0;
            line_poll_bit7_tick_cnt = 0;
            dtmf_event_line_state = 2;
        } else {
            if (dtmf_event_line_poll_cnt > 0)
                dtmf_event_line_poll_cnt--;
            if (dtmf_event_line_state == 2) {
                if (++line_poll_bit7_tick_cnt < 0xfa)
                    return;
                task_signal(TASK_DTMF_EVENT, 0x40);
                dtmf_event_line_poll_cnt = 0;
                dtmf_event_line_state = 0;
            }
        }
    }
}

void line_signal_poll_p41_2c(void)
{
    if (call_dial_restart_flag == 0)
        return;
    if ((port_in(0xe0) & 0x2c) == 0x2c) {
        if (line_poll_p41_2c_latch == 0) {
            task_signal(TASK_CALL_STATE, 0x80);
            line_poll_p41_2c_latch = 1;
        }
    } else {
        if (line_poll_p41_2c_latch == 1) {
            task_signal(TASK_CALL_STATE, 0x40);
            line_poll_p41_2c_latch = 0;
        }
    }
}
