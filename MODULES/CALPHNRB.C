/* CALPHNRB.C (MTR1 PBAXS05) -- call-type byte update by event (window 10, 7D6Ch-7E8Ah).
 * 1 C function.  2.11 counterpart: call_phase_update_by_event in CALPHNRM.C.  MTR1 differences: the function takes
 * two arguments (the call-type byte pointer p and the event mask fl; 2.11 has a status pointer q between them),
 * so the 2.11 q[2] mode lookup is gone: for fl & 2 dial_class_variant 0 selects nothing and variants 1/2 give
 * low nibbles 4/5 as before; phase 0x10 gives the constant high nibble 0x60 (2.11 asks slot_find_first_active /
 * line_cfg_b2_get); the call_mode_flags_9464 bit-1 tail sets (*p & 0x70) | 6 unconditionally (2.11 tests the line
 * config and the call-event flags first).
 */
#include "TYPES.H"
#include "GLOBALS.H"

/* ---- functions defined in this module ---- */
void call_phase_update_by_event(uint8_t *p, uint8_t fl);

void call_phase_update_by_event(uint8_t *p, uint8_t fl)
{
    uint8_t hi;

    if (fl & 1) {
        if ((call_flags_a & 1) || (call_flags_8987 & 0x40) || (*p & 0xf) == 7 || (*p & 0xf) == 8) {
            hi = 0x20;
        } else {
            switch (call_phase) {
            case 3:
                hi = 0x30;
                break;
            case 1:
                if (dial_pack_state_8aa1 != 2) {
                    hi = (uint8_t)(call_phase_flags_df2d << 4);
                } else {
                    hi = 0x40;
                    if (!(dial_pack_flags_8a9c & 8) || (cdr_accum_state_flags & 0x10))
                        hi = 0x50;
                }
                break;
            case 0x10:
                hi = 0x60;
                break;
            default:
                hi = (uint8_t)(call_phase_flags_df2d << 4);
                break;
            }
        }
        *p = (*p & 0xf) | hi;
    }
    if (fl & 2) {
        if ((*p & 0xf) == 8)
            return;
        switch (dial_class_variant) {
        case 1:
            *p = (*p & 0xf0) | 4;
            break;
        case 2:
            *p = (*p & 0xf0) | 5;
            break;
        }
        if (call_mode_flags_8985 & 2)
            *p = (*p & 0x70) | 6;
    }
}
