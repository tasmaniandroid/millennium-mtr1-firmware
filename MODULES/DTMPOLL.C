/* DTMPOLL.C -- MTR1 (PBAXS05) window 9, 5F09h-62D4h: DTMF capture polls on the input port (port E0h = 2.11 port 41h).
 * 2.11 counterpart: DTMPOLL.  dtmf_code_poll has three capture phases (2.11 four: no phase with buffer a, no
 * ui_event_handler(0x10,0) after a captured digit); the state bits that 2.11 keeps in aux_dev_state_flags are bits of
 * ui_dial_flags here (phase 0 first digit 4000h, phase 0 captured 40h, phase 1 80h, phase 2 100h).  dtmf_timeout_poll_a
 * sets bit 40h.  dtmf_timeout_poll_b of 2.11 is not present.  Task id 23h written as TASK_CALL_STATE_EVENT below.
 */
#include "TYPES.H"

/* declarations in the order the ROM far-call table fixes (SC180 emits externs in reverse order of first declaration) */

#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "BUFRING.H"

#include "AUXDEV.H"
#include "CALWTMR.H"
#include "UISTATE.H"
#include "CALEV44.H"

/* ---- functions this module calls ---- */

extern void task_signal(uint16_t task, uint16_t events);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions defined in this module ---- */
void dtmf_code_poll(void);
void dtmf_timeout_poll_a(void);

void dtmf_code_poll(void)
{
    uint8_t v;
    uint8_t d;
    if (aux_dev_capture_active_flag) {
        v = port_in(0xe0);
        if (v & 0x20) {
            if (aux_dev_capture_phase == 0) {
                if (aux_dev_capture_armed_flag == 1) {
                    d = v & 0x0f;
                    if (aux_dev_digit_count < 0x1d)
                        *aux_dev_dtmf_wr_ptr_c++ = d, aux_dev_digit_count++;
                    if (!(ui_dial_flags & 0x4000)) {
                        ui_dial_flags |= 0x4000;
                        speech_prompt_reset_wrapper();
                    }
                    ui_dial_flags |= 0x40;
                    aux_dev_capture_armed_flag = 0;
                    aux_dev_capture_tick_count = 0;
                }
            } else if (aux_dev_capture_phase == 1) {
                if (aux_dev_capture_armed_flag == 1) {
                    if (aux_dev_number_len_c == 0x64)
                        aux_dev_number_len_c = aux_dev_capture_tick_count;
                    d = v & 0x0f;
                    if (aux_dev_digit_count < 0x15)
                        *aux_dev_8743.p++ = d, aux_dev_digit_count++;
                    ui_dial_flags |= 0x80;
                    aux_dev_capture_armed_flag = 0;
                    aux_dev_capture_tick_count = 0;
                }
            } else {
                if (aux_dev_capture_armed_flag == 1) {
                    if (aux_dev_number_len_b == 0x64)
                        aux_dev_number_len_b = aux_dev_capture_tick_count;
                    d = v & 0x0f;
                    if (aux_dev_digit_count < 0x15)
                        *aux_dev_dtmf_wr_ptr_b++ = d, aux_dev_digit_count++;
                    ui_dial_flags |= 0x100;
                    aux_dev_capture_armed_flag = 0;
                    aux_dev_capture_tick_count = 0;
                }
            }
        } else {
            if (aux_dev_capture_phase == 0) {
                if (!aux_dev_capture_armed_flag)
                    aux_dev_capture_armed_flag = 1;
                if (ui_dial_flags & 0x40) {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                        *aux_dev_dtmf_wr_ptr_c = 0;
                        aux_dev_dtmf_wr_ptr_c = aux_dev_dtmf_buf_d;
                        task_signal(TASK_CALL_STATE_EVENT, 2);
                        aux_dev_capture_phase = 1;
                        aux_dev_digit_count = 0;
                    }
                } else {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= 0x4b0) {
                        aux_dev_capture_active_flag = 0;
                        aux_dev_latch43_reset();
                        ui_event_handler(4, 0);
                    }
                }
            } else if (aux_dev_capture_phase == 1) {
                if (!aux_dev_capture_armed_flag)
                    aux_dev_capture_armed_flag = 1;
                if (ui_dial_flags & 0x80) {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                        *aux_dev_8743.p = 0;
                        aux_dev_8743.p = aux_dev_dtmf_buf_c;
                        aux_dev_capture_phase = 2;
                        aux_dev_digit_count = 0;
                        if (ui_dial_flags & 0x10) {
                            aux_dev_capture_active_flag = 0;
                            task_signal(TASK_CALL_STATE_EVENT, 4);
                        }
                    }
                } else {
                    aux_dev_capture_tick_count++;
                    if (ui_dial_flags & 0x200) {
                        if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_a) {
                            aux_dev_capture_active_flag = 0;
                            task_signal(TASK_CALL_STATE_EVENT, 4);
                        }
                    } else if (!(ui_dial_flags & 0x1000)) {
                        aux_dev_capture_active_flag = 0;
                        task_signal(TASK_CALL_STATE_EVENT, 4);
                    }
                }
            } else if (aux_dev_capture_phase == 2) {
                if (!aux_dev_capture_armed_flag)
                    aux_dev_capture_armed_flag = 1;
                if (ui_dial_flags & 0x100) {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                        *aux_dev_dtmf_wr_ptr_b = 0;
                        aux_dev_dtmf_wr_ptr_b = aux_dev_dtmf_buf_b;
                        aux_dev_capture_phase = 3;
                        aux_dev_digit_count = 0;
                    }
                } else {
                    aux_dev_capture_tick_count++;
                    if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_a) {
                        aux_dev_capture_active_flag = 0;
                        task_signal(TASK_CALL_STATE_EVENT, 4);
                    }
                }
            } else {
                aux_dev_capture_tick_count++;
                if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                    aux_dev_capture_active_flag = 0;
                    task_signal(TASK_CALL_STATE_EVENT, 4);
                }
            }
        }
    }
}

void dtmf_timeout_poll_a(void)
{
    uint8_t v;
    uint8_t d;
    if (dtmf_poll_a_pending) {
        v = port_in(0xe0);
        if (v & 0x20) {
            if (!aux_dev_capture_phase && aux_dev_capture_armed_flag == 1) {
                d = v & 0x0f;
                if (aux_dev_digit_count < 0x15)
                    *aux_dev_8743.p++ = d, aux_dev_digit_count++;
                ui_dial_flags |= 0x40;
                aux_dev_capture_armed_flag = 0;
                aux_dev_capture_tick_count = 0;
            }
        } else if (!aux_dev_capture_phase) {
            if (!aux_dev_capture_armed_flag)
                aux_dev_capture_armed_flag = 1;
            if (ui_dial_flags & 0x40) {
                aux_dev_capture_tick_count++;
                if (aux_dev_capture_tick_count >= aux_dev_capture_threshold_b) {
                    *aux_dev_8743.p = 0;
                    aux_dev_8743.p = dial_digit_save_buf;
                    dtmf_poll_a_pending = 0;
                    task_signal(TASK_CALL_STATE_EVENT, 8);
                }
            } else {
                aux_dev_capture_tick_count++;
                if (aux_dev_capture_tick_count >= 0x4b0)
                    dtmf_poll_a_pending = 0;
            }
        }
    }
}
