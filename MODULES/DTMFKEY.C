/* DTMFKEY.C -- MTR1 (PBAXS05) window 9, 62D5h-63A7h: DTMF-strobe polls for the line hook and the keypad tone.
 * 2.11 counterpart: none (the neighbouring DTMPOLL polls are the 2.11 aux-device capture polls; these two read the same
 * receiver strobe, port E0h bit 5, with the digit in the low nibble, and signal task TASK_CALL_INPUT_FLAGS).
 *  line_hook_dtmf_poll   -- while the line hook is seized (line_hook_flag_a): on a strobe with the hook-latch
 *                           (line_hook_flag_b) clear, digit Dh signals event 10h and digit Fh event 20h, then the
 *                           latch is set; on no strobe the latch is cleared again.
 *  keypad_tone_key_poll  -- while the keypad tone generator runs: count down keypad_tone_ticks (and clear
 *                           keypad_tone_started); at zero, a strobe after a quiet sample stores the digit in
 *                           keypad_tone_key and signals event 40h, a quiet sample re-arms keypad_tone_started.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "BUFRING.H"

extern void task_signal(uint16_t task, uint16_t events);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- RAM cells not in the headers ---- */

/* ---- functions defined in this module ---- */
void line_hook_dtmf_poll(void);
void keypad_tone_key_poll(void);

void line_hook_dtmf_poll(void)
{
    uint8_t v;
    uint8_t d;
    if (line_hook_flag_a) {
        v = port_in(0xe0);
        if (v & 0x20) {
            if (!line_hook_flag_b) {
                d = v & 0x0f;
                if (d == 0x0d)
                    task_signal(TASK_CALL_INPUT_FLAGS, 0x10);
                if (d == 0x0f)
                    task_signal(TASK_CALL_INPUT_FLAGS, 0x20);
                line_hook_flag_b = 1;
            }
        } else if (line_hook_flag_b == 1) {
            line_hook_flag_b = 0;
        }
    }
}

void keypad_tone_key_poll(void)
{
    uint8_t v;
    if (keypad_tone_active) {
        if (keypad_tone_ticks > 0) {
            keypad_tone_ticks--;
            keypad_tone_started = 0;
        } else {
            v = port_in(0xe0);
            if (v & 0x20) {
                if (keypad_tone_started == 1) {
                    keypad_tone_key = v & 0x0f;
                    task_signal(TASK_CALL_INPUT_FLAGS, 0x40);
                    keypad_tone_started = 0;
                }
            } else if (!keypad_tone_started) {
                keypad_tone_started = 1;
            }
        }
    }
}
