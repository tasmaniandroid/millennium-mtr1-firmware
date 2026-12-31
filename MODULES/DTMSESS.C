/* DTMSESS.C (MTR1 PBAXS05) -- DTMF session init/poll/capture/teardown.
 * 7 C function(s), ROM order 7324h-7815h.  2.11 counterpart: DTMSESS.C.  MTR1 differences: no
 * dtmf_sess_start_capture_a and no poll state 5; the poll's state 2 always continues in capture_b; state 3 tests
 * the 2-stage send flag after setting stage bit 1 unconditionally; capture_b picks the prefix by
 * ui_dial_flag0_test() (2.11 by the busy flag and the craft test mode) and has no non-NCC branch; the entry
 * state check reads call_dial_flags_aab9 (2.11 dial_select_flags) and has no class-match / 9466h-bit2 branches.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "AUXDEV.H"
#include "DIGPACK.H"
#include "DTMSESS.H"
#include "EVTFLAG.H"
#include "HEAPTONE.H"
#include "LINCTL.H"
#include "PERTXQ.H"
#include "KIPC.H"

#include <STRING.H>

/* prototypes from KIPC.H, PERTXQ.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */

/* ---- functions this module calls ---- */

/* ---- data this module uses that the shared headers do not name (MTR1) ---- */

/* ---- functions defined in this module ---- */
uint8_t dtmf_sess_entry_init(uint8_t arg);
void dtmf_sess_teardown_if_st3(void);
uint16_t dtmf_sess_poll(uint8_t unused);
void dtmf_sess_start_capture_b(void);
uint8_t dtmf_sess_entry_state_check(void);
void dtmf_sess_signal_done(void);

uint8_t dtmf_sess_entry_init(uint8_t arg)
{
    uint8_t r;
    r = 1;
    sess_reply_task = arg;
    if (sess_state) {
        sess_result = 2;
        sess_state = 0;
        error_report(0x2030);
        r = 0;
    }
    provision_param_f92f = ledger_df24.b.lo;
    tone_param_f92e = ledger_df24.b.hi;
    task_signal(TASK_DTMF_SESS, 0x8000);
    return r;
}

void dtmf_sess_teardown_if_st3(void)
{
    if (dla_handoff_status == 3) {
        slot_disarm(0xff);
        tone_seq_stop();              /* 0bef, 0-arg in ROM (readable arg 0xff was wrong) */
        port40_clear_bits_0_2();
        line_timeout_200tick_check(0x80);               /* 3ece(0x80) -- readable mislabeled this as line_timeout */
        dla_handoff_status = 0;
        sess_state      = 0;
    }
    task_flags_reset_clr_slots(TASK_DTMF_SESS);
}

uint16_t dtmf_sess_poll(uint8_t unused)
{
    aux_dev_nums_to_dial_buf();
    switch (sess_state) {
    case 0:
        if ((event_grp23.w & 0x8000) || (event_grp0.b.ctl_events & 4)) {
            if (line_timeout_200tick_check(0x40)) {
                p40_set_bits_0_1_2();
                dla_handoff_status = 3;
                task_set_flags(TASK_DTMF_SESS, 1, cfg_task_evt_flags_1);
                slot_armed_mask = 0;
                sess_state = 1;
                if (ui_dial_flag0_test() && config_image.sig2 == CONFIG_SIG2_OK && cfg_dtmf_evt_flags != 0)
                    task_set_flags(TASK_DTMF_SESS, 4, cfg_dtmf_evt_flags);
                call_dial_stage_flags &= 0xFC;
            }
        } else {
            task_signal_grp(sess_reply_task, 0x20);
            sess_result = 2;
            error_report(0x2030);
        }
        break;
    case 1:
        if (event_grp0.b.ctl_events & 1) {
            slot_arm(0, 2, 0);
            task_set_flags(TASK_DTMF_SESS, 2, 0x258);
            sess_state = 2;
        }
        break;
    case 2:
        if (event_grp23.w & 1) {
            task_set_flags_cur(1, cfg_task_evt_flags_2);
        } else if ((event_grp0.b.ctl_events & 2) || (event_grp23.w & 2)) {
            dtmf_sess_teardown_if_st3();
            sess_result = 1;
            task_signal_grp(sess_reply_task, 0x20);
            if (line_call_step_retry_limit != 0 && craft_session_active == 1) {
                line_call_step_counter++;
                if (line_call_step_counter >= line_call_step_retry_limit)
                    event_flag_update(0x22, 1, 0);
            }
        } else if (event_grp0.b.ctl_events & 1) {
            task_clear_flags(TASK_DTMF_SESS, 2);
            if (line_call_step_retry_limit != 0 && craft_session_active == 1)
                line_call_step_counter = 0;
            dtmf_sess_start_capture_b();
        }
        break;
    case 4:
        if (event_grp0.b.line_call_status_flags & 4) {
            periph_txq_put_char(0x3e);
            call_tone_state_b_set_flag(dial_class_entry_buf);
            task_or_byte6(TASK_DTMF_SESS, 4);
            slot_disarm(0xff);
            sess_state = 3;
        }
        break;
    case 3:
        if (event_grp0.b.line_call_status_flags & 4) {
            task_clear_byte6(TASK_DTMF_SESS, 4);
            call_dial_stage_flags |= 2;
            if (ui_dial_flag0_test() && config_image.sig2 == CONFIG_SIG2_OK && cfg_dtmf_evt_flags != 0) {
                if ((event_grp0.b.ctl_events & 8) || (call_dial_stage_flags & 1))
                    dtmf_sess_signal_done();
            } else {
                dtmf_sess_signal_done();
            }
        }
        if (event_grp0.b.ctl_events & 8) {
            call_dial_stage_flags |= 1;
            if (ui_dial_flag0_test() && config_image.sig2 == CONFIG_SIG2_OK && cfg_dtmf_evt_flags != 0 &&
                (call_dial_stage_flags & 2))
                dtmf_sess_signal_done();
        }
        break;
    default:
        sess_result = 2;
        task_signal_grp(sess_reply_task, 0x20);
        break;
    }
    return 0;
}

void dtmf_sess_start_capture_b(void)
{
    uint8_t i;
    uint8_t tmp[10];
    uint8_t loaded = 0;

    memset(tmp, 0, 10);
    memset(dial_session_string_buf, 0, 0x15);

    if (dtmf_sess_entry_state_check() != 0) {
        if (ui_dial_flag0_test())
            nibble_unpack(dial_prefix_a_packed, dial_session_string_buf, 8);
        else
            nibble_unpack(dial_prefix_block, dial_session_string_buf, 8);
        if ((dial_session_string_buf[0] & 0xff) != 0) {
            call_tone_state_b_set_flag(dial_session_string_buf);
            sess_state = 4;
            loaded = 1;
        }
    }

    if (!loaded) {
        if (config_image.sig2 != CONFIG_SIG2_OK) {
            memcpy(tmp, call_dial_number_buf, 10);
            nibble_unpack(tmp, dial_session_string_buf, 0x14);
            call_tone_state_b_set_flag(dial_session_string_buf);
        } else {
            call_tone_state_b_set_flag(dial_class_entry_buf);
        }
        sess_state = 3;
    }

    periph_txq_put_char(0x3e);                       /* start-of-dial marker */
    task_or_byte6(TASK_DTMF_SESS, 4);
    if (!ui_dial_flag0_test()) {                         /* normal path: emit every queued key code */
        for (i = 0; dial_class_entry_buf[i] != 0; i++)
            periph_txq_put_byte_flag10(dial_class_entry_buf[i]);
    }
    slot_disarm(0xff);
    task_signal_grp(sess_reply_task, 0x10);
}

uint8_t dtmf_sess_entry_state_check(void)
{
    uint8_t r = 0;
    if (config_image.sig2 != 0x1f2e) goto done;
    if (call_dial_flags_c6da & 8) { if (call_flags_a & 1) goto done; r = 1; goto done; }
    if (call_dial_flags_c6da & 1) { if ((call_route_hdr.call_state_9445 & 0xf) == 3) goto done; r = 1; goto done; }
    if ((call_route_hdr.call_state_9445 & 0xf) == 7) goto done;
    if ((call_route_hdr.call_state_9445 & 0xf) == 8) goto done;
    if (call_mode_sel_code != 0 && call_mode_sel_code != 0xff) goto done;
    if (call_flags_8987 & 0x40) goto done;
    if (call_mode_flags_8985 & 2) { if (!(call_dial_flags_c6da & 4)) goto done; r = 1; goto done; }
    if ((call_route_hdr.call_state_9445 & 0xf) == 4 || (call_route_hdr.call_state_9445 & 0xf) == 5 || (call_route_hdr.call_state_9445 & 0xf) == 0xa) {
        if (call_dial_flags_c6da & 2) r = 1;
    }
done:
    return r;
}

void dtmf_sess_signal_done(void)
{
    task_signal_grp(sess_reply_task, 0x40);
    sess_state = 0;
}
