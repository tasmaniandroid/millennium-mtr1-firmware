/* PERTXQ.C -- MTR1 (PBAXS05) window 2 5000h-6162h: peripheral tx queue (full check, put bytes/char, flush frame),
 * rx frame handling, state machine and the peripheral main task handler (2.11 PERTXQ.C + PERMAIN.C, one module here).
 */
#include "TYPES.H"
#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "HW.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXDEV.H"
#include "BUFRING.H"
#include "EVTFLAG.H"
#include "HWBRDINI.H"
#include "KSCHED.H"
#include "KTIME.H"
#include "LINCTL.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "TMRSLOT.H"
/* prototypes from CRFMENU.H, KIPC.H, SIOCSIO.H, SIONCC1.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void csio_abort_reset(void);
extern void periph_txq_empty_flag_inc(void);   /* hand asm, ASM/SIOCSI_4.ASI */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal_grp(uint8_t task, uint16_t flags);   /* hand asm, RESIDENT/KIPC.ASM */

#include "CALSTATE.H"
#include "APDSESS.H"
#include "CALCHALW.H"
#include "CALCDRPF.H"
#include "CALEVENT.H"
#include "CRFMENU.H"
#include "LRCSTATE.H"
#include "UIMODE.H"
#include "SIONCC1.H"
#include "HWP40B3.H"
#include "HWPORTCC.H"

#include <STRING.H>   /* memcpy: library calls */

#undef diag_inc_thunk

#define diag_inc_thunk(a) ncc_diag_inc((uint16_t *)(uintptr_t)(a))

#define P24_Q (&ram_u8_880f)
#define CALL_INPUT_Q (&call_input_ringbuf)

/* MTR1: the 17-byte dial entries live in plain RAM (2.11 copied each one out of far memory with entry_fetch) */

extern struct dial_entry dial_entries[10];

/* ---- functions this module calls ---- */
extern void sig929d_clear_bits(uint8_t task, uint16_t v);
extern void sig929d_set_bits(uint8_t a, uint8_t b);
extern void task_clear_evt_bits(uint8_t task, uint16_t bits);
extern void task_clear_flags_alt(uint16_t a, uint16_t b);
extern void task_or_flags4_locked(uint8_t task, uint16_t bits);
extern void task_set_flags_alt(uint16_t a, uint16_t b, uint16_t c);

/* ---- functions defined in this module ---- */
uint8_t periph_txq_free_slots(void);
uint8_t periph_txq_check_full(void);
uint8_t periph_txq_put_bytes(const uint8_t *buf, uint8_t n);
uint8_t periph_txq_put_char(uint8_t ch);
uint8_t periph_txq_put_byte_flag10(uint8_t ch);
uint8_t periph_txq_flush_frame(void);
void periph_rx_frame_handle(uint8_t flags);
void periph_txq_get_error_report(uint8_t a, uint8_t n);
void periph_rxq_drain(void);
uint8_t periph_state_machine(void);
int periph_main_task_handler(uint16_t cmd);
void periph_cmd_disp_large(uint8_t cmd);
void periph_task_a_start_tmr_4b(void);
void task10_clear_evt_and_flags(void);


uint8_t periph_txq_free_slots(void)
{
    return (uint8_t)(0xa0 - periph_txq_used_count);
}

uint8_t periph_txq_check_full(void)
{
    uint8_t *p = &ram_u8_880f;
    irq_disable();
    if (p[2] > 0 && periph_txq_empty_flag == 0) {
        crit_exit_keep_ix();
        sig929d_set_bits(TASK_PERIPH_MAIN, 0x80);
        error_report(0x4045);
        return 1;
    }
    crit_exit_keep_ix();
    return 0;
}

uint8_t periph_txq_put_bytes(const uint8_t *buf, uint8_t n)
{
    uint8_t *q = &ram_u8_880f;
    if (periph_txq_check_full())
        return 3;
    if (n > (uint8_t)(0xa0 - q[2])) {
        error_report(0x4041);
        return 2;
    }
    if (*buf >= 0xc0 && buf[1] < 3) {
        error_report(0x4042);
        return 3;
    }
    while (n > 0) {
        ringbuf_push_byte_stkarg(q, *buf++);
        n--;
    }
    periph_txq_empty_flag_inc();
    return 4;
}

uint8_t periph_txq_put_char(uint8_t ch)
{
    if (ch == '.' && call_input_mode == 3 && (call_phase == 0x10 || call_phase == 3))
        return 6;
    if (ui_dial_flag0_test() != 0 && ch == '&' && (periph_txq_option_flags & 2) != 0)
        ch = 0x27;
    return periph_txq_put_bytes(&ch, 1);
}

uint8_t periph_txq_put_byte_flag10(uint8_t ch)
{
    ch |= 0x10;
    return periph_txq_put_bytes(&ch, 1);
}

uint8_t periph_txq_flush_frame(void)
{
    uint8_t i, j, res, sum, tmp;

    res = 0;
    if (periph_txq_check_full() != 0)
        return 3;
    if (0x7e < periph_txq_free_slots()) {
    ringbuf_push_byte_stkarg(P24_Q, 0xc0);
    ringbuf_push_byte_stkarg(P24_Q, 0x7e);
    sum = 0;
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 5; j++) {
            sum = (tmp = *((uint16_t)i * 0x39 + line_records.raw + 1 + 1 + 1 + j)) + sum;
            ringbuf_push_byte_stkarg(P24_Q, tmp);
        }
        tmp = *((uint16_t)i * 0x39 + line_records.raw + 1 + 1 + 1 + j) & 0xf0;
        tmp |= *((uint16_t)i * 0x39 + line_records.raw) & 7;
        tmp |= (*((uint16_t)i * 0x39 + line_records.raw) >> 1) & 8;
        sum += tmp;
        ringbuf_push_byte_stkarg(P24_Q, tmp);
    }
    for (i = 0; i < 10; i++) {
        for (j = 0; j < 4; j++) {
            sum = (tmp = dial_entries[i].digits[j]) + sum;
            ringbuf_push_byte_stkarg(P24_Q, tmp);
        }
        if ((dial_entries[i].digits[4] & 0x0f) && dial_entries[i].len) {
            sum = (tmp = dial_entries[i].digits[4] & 0xf0) + sum;
            ringbuf_push_byte_stkarg(P24_Q, tmp);
            error_report(0x3034);
            res = 5;
            tmp = 0;
        } else {
            sum = (tmp = dial_entries[i].digits[4]) + sum;
            ringbuf_push_byte_stkarg(P24_Q, tmp);
            tmp = dial_entries[i].digits[5] & 0xf0;
        }
        tmp = dial_entries[i].len << 4;
        tmp |= dial_entries[i].flags & 7;
        tmp |= (dial_entries[i].flags >> 1) & 8;
        sum += tmp;
        ringbuf_push_byte_stkarg(P24_Q, tmp);
    }
    sum = sum + periph_txq_frame_checksum_word;
    ringbuf_push_byte_stkarg(P24_Q, periph_txq_frame_checksum_word);
    sum += (tmp = periph_txq_frame_checksum_word >> 8);
    ringbuf_push_byte_stkarg(P24_Q, tmp);
    sum += 3;
    ringbuf_push_byte_stkarg(P24_Q, 3);
    ringbuf_push_byte_stkarg(P24_Q, sum);
    periph_txq_empty_flag_inc();
    } else {
        error_report(0x4041);
        return 2;
    }
    if (res == 0)
        return 4;
    return res;
}

void periph_rx_frame_handle(uint8_t flags)
{
    if (flags & 1) {
        periph_rx_frame_cnt++;
        flags |= 2;
    }
    if (flags & 2) {
        if (periph_rx_frame_cnt > 0) {
            if ((craft_session_active == 0 && craft_menu_state != 0x0d) || (flags & 1)) {
                if (ring_has_room_u8((uint16_t)P24_Q, 0x7e) != 0xff) {
                    periph_txq_flush_frame();
                    if (flags & 1)
                        periph_rx_frame_cnt = 1;
                    else if (periph_rx_frame_cnt > 2)
                        periph_rx_frame_cnt = 2;
                }
            }
        }
    }
    if (flags & 4) {
        if (periph_rx_frame_cnt > 0)
            periph_rx_frame_cnt--;
        else {
            error_report(0x2030);
            periph_rx_frame_cnt = 0;
        }
    }
}

void periph_txq_get_error_report(uint8_t a, uint8_t n)
{
    error_report(0x4043);
    if (a >= 0xc0) {
        if (n <= 0 && (n = ringbuf_pop_byte(CALL_INPUT_Q)) == 0xff)
            goto fail;
        if (n > periph_txq_count) {
            sig929d_set_bits(TASK_PERIPH_MAIN, 4);
        } else {
            n -= 2;
            while (n > 0) {
                if (ringbuf_pop_byte(CALL_INPUT_Q) == 0xffff) {
                    sig929d_set_bits(TASK_PERIPH_MAIN, 4);
                    break;
                }
                n--;
            }
        }
        return;
    fail:
        sig929d_set_bits(TASK_PERIPH_MAIN, 4);
    }
}

void periph_rxq_drain(void)
{
    while (ringbuf_pop_byte(CALL_INPUT_Q) != 0xffffu)
        ;
    call_input_pending_cnt = 0;
    task_flags_mask_sig_wrap(TASK_CALL_INPUT);
}

uint8_t periph_state_machine(void)
{
    switch (periph_sm_state) {
    case 0:
    case 6:
    case 7:
        return 2;
    case 1:
        if (event_grp0.b.ctl_events & 1) {
            irq_disable();
            io_port_store_byte(0x60, port40_out_shadow |= 0x20);
            crit_exit_keep_ix();
            task_set_flags(TASK_PERIPH_MAIN, 2, 6);
            periph_sm_state = 2;
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 2) {
            sig929d_clear_bits(TASK_PERIPH_MAIN, 2);
            task_set_flags(TASK_PERIPH_MAIN, 1, 0x64);
        }
        if (event_grp0.b.ctl_events & 1) {
            periph_main_event_flags |= 1;
            if (periph_sm_retry_cnt++ == 0) {
                sig929d_set_bits(TASK_PERIPH_MAIN, 2);
            } else if (periph_sm_retry_cnt <= 3) {
                task_set_flags(TASK_PERIPH_MAIN, 2, 2);
                periph_sm_state = 3;
                break;
            } else {
                periph_main_event_flags |= 4;
                periph_sm_state = 6;
                return 3;
            }
        }
        if ((event_grp0.b.line_call_status_flags & 0x80) && (periph_main_cmd_flags & 2)) {
            port40_set_bits_0_1();
            task_set_flags(TASK_PERIPH_MAIN, 2, 5);
            periph_sm_state = 3;
        }
        break;
    case 3:
        if (event_grp0.b.ctl_events & 2) {
            irq_disable();
            io_port_store_byte(0x60, port40_out_shadow &= 0xdf);
            crit_exit_keep_ix();
            task_set_flags(TASK_PERIPH_MAIN, 1, 0x0f);
            periph_sm_state = 1;
        }
        break;
    case 4:
        if ((event_grp0.b.line_call_status_flags & 0x80) && (periph_main_cmd_flags & 2)) {
            port40_set_bits_0_1();
            task_set_flags(TASK_PERIPH_MAIN, 2, 5);
            periph_sm_state = 5;
        }
        break;
    case 5:
        if (event_grp0.b.ctl_events & 2) {
            if (periph_main_event_flags & 1) {
                periph_sm_state = 6;
                return 4;
            }
            sig929d_clear_bits(TASK_PERIPH_MAIN, 2);
            periph_txq_put_char('0');
            periph_txq_put_char('3');
            periph_txq_put_char('8');
            periph_txq_put_char('1');
            periph_sm_state = 7;
            return 2;
        }
        break;
    }
    return 1;
}

int periph_main_task_handler(uint16_t cmd)
{
    uint8_t st;

    if ((event_grp0.b.line_call_status_flags & 0x80) != 0) {
        if ((periph_main_cmd_flags & 4) != 0) {
            error_report(0x4043);
            periph_rxq_drain();
        }
        if ((periph_main_cmd_flags & 8) != 0) {
            error_report(0x4044);
            periph_rxq_drain();
        }
        if ((periph_main_cmd_flags & 0x10) != 0) {
            error_report(0x4044);
        }
        if ((periph_main_cmd_flags & 0xdd) != 0) {
            if ((periph_main_cmd_flags & 0x80) != 0) {
                irq_disable();
                state_vars_init();
                csio_abort_reset();
                crit_exit_keep_ix();
            }
            task_set_flags(TASK_PERIPH_MAIN, 3, 5);
            irq_disable();
            periph_main_cmd_flags = periph_main_cmd_flags & 0x62;
            periph_main_cmd_flags = periph_main_cmd_flags | 0x40;
            crit_exit_keep_ix();
        }
    }
    if ((event_grp0.b.ctl_events & 4) != 0) {
        if ((periph_main_cmd_flags & 0x40) != 0)
            sig929d_clear_bits(TASK_PERIPH_MAIN, 0x40);
    }
    if ((event_grp23.w & 0x300) != 0) {
        irq_disable();
        state_vars_init();
        csio_abort_reset();
        crit_exit_keep_ix();
        if ((event_grp23.w & 0x100) != 0) {
            periph_main_phase = 1;
            periph_cmd_flag_87df = 0;
            periph_cmd_timeout_count = 0;
            periph_cmd_retry_count = 0;
            periph_main_event_flags = 0;
            task_or_flags4_locked(TASK_PERIPH_MAIN, 0x400);
        } else {
            periph_main_phase = 2;
        }
        irq_disable();
        periph_main_cmd_flags = periph_main_cmd_flags | 2;
        io_port_store_byte(0x60, port40_out_shadow &= 0xdf);
        crit_exit_keep_ix();
        task_set_flags(TASK_PERIPH_MAIN, 1, 0xf);
        periph_sm_retry_cnt = 0;
        periph_sm_state = 1;
        task_or_flags4_locked(TASK_PERIPH_MAIN, 0x2200);
    }
    if ((event_grp23.w & 0x400) != 0) {
        if ((periph_main_event_flags & 4) != 0) {
            periph_main_phase = 4;
            task_clear_evt_bits(TASK_PERIPH_MAIN, 0x200);
        } else {
            periph_main_phase = 3;
            periph_sm_state = 0;
            if ((periph_main_event_flags & 1) != 0) {
                if ((periph_main_event_flags & 8) != 0) {
                    timer_slot_start(TASK_PERIPH_MAIN, 0x200, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 5, 0, 0);
                    periph_main_event_flags = 0x10;
                    task_clear_evt_bits(TASK_PERIPH_MAIN, 0x200);
                } else {
                    task_clear_evt_bits(TASK_PERIPH_MAIN, 0x2200);
                    periph_txq_put_char(0x30);
                }
            } else {
                task_clear_evt_bits(TASK_PERIPH_MAIN, 0x2200);
            }
        }
    }
    if (periph_main_phase == 1) {
        if ((st = periph_state_machine()) == 3) {
            task_signal_grp(TASK_STARTUP, 1);
            task_signal(TASK_PERIPH_MAIN, 0x200);
            task_clear_evt_bits(TASK_PERIPH_MAIN, 0x400);
            periph_main_phase = 4;
            periph_cmd_flag_87df = 4;
        } else if (st == 4) {
            task_signal_grp(TASK_STARTUP, 1);
            task_clear_evt_bits(TASK_PERIPH_MAIN, 0x400);
            periph_main_phase = 4;
        }
    }
    if (periph_main_phase == 2) {
        if ((st = periph_state_machine()) != 1) {
            task_clear_evt_bits(TASK_PERIPH_MAIN, 0x200);
            if (st == 3 && periph_cmd_flag_87df != 0) {
                periph_cmd_flag_87df = periph_cmd_flag_87df - 1;
                task_signal(TASK_PERIPH_MAIN, 0x200);
            } else if (st == 4) {
                if ((periph_main_event_flags & 8) != 0) {
                    timer_slot_start(TASK_PERIPH_MAIN, 0x200, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, 5, 0, 0);
                    periph_main_event_flags = 0;
                }
            } else {
                task_clear_evt_bits(TASK_PERIPH_MAIN, 0x2000);
                periph_main_phase = 3;
            }
        }
    }
    if ((event_grp23.w & 0x2000) != 0) {
        periph_txq_put_char(0x38);
        periph_txq_put_char(0x3b);
        task_set_flags(TASK_PERIPH_MAIN, 4, 0x12c);
        if (craft_session_active == 0)
            periph_txq_put_char(0x3a);
        periph_rx_frame_handle(2);
    }
    if ((event_grp0.b.ctl_events & 8) != 0) {
        if (++periph_cmd_flag_87df >= 3) {
            periph_cmd_flag_87df = 0;
            event_flag_update(0x101, 1, 0);
            task_signal(TASK_PERIPH_MAIN, 0x200);
        } else {
            periph_txq_put_char(0x38);
            task_set_flags(TASK_PERIPH_MAIN, 4, 0x12c);
        }
    }
    if ((event_grp23.w & 0x40) != 0) {
        switch (cmd) {
        case 0x70:
            task_clear_flags(TASK_PERIPH_MAIN, 1);
            periph_main_event_flags = periph_main_event_flags | 8;
            periph_main_event_flags = periph_main_event_flags & 0xef;
            periph_main_event_flags = periph_main_event_flags & 0xfb;
            if (periph_main_phase == 1 || periph_main_phase == 2) {
                sig929d_set_bits(TASK_PERIPH_MAIN, 2);
                periph_sm_state = 4;
            } else {
                error_report(0x4044);
                error_report(0x1c28);
            }
            break;
        case 0x72:
            periph_main_event_flags = periph_main_event_flags & 0xfb;
            if ((periph_main_event_flags & 0x11) != 0 && (periph_main_event_flags = periph_main_event_flags | 2, periph_main_phase == 1)) {
                task_signal_grp(TASK_STARTUP, 1);
                task_clear_evt_bits(TASK_PERIPH_MAIN, 0x400);
                periph_main_phase = 4;
                task_clear_flags(TASK_PERIPH_MAIN, 1);
            } else if (periph_main_phase == 1) {
                periph_txq_put_char(0x30);
                periph_txq_put_char(0x33);
                periph_txq_put_char(0x38);
                periph_txq_put_char(0x31);
                task_set_flags(TASK_PERIPH_MAIN, 1, 0x12c);
                periph_sm_state = 7;
            } else if (periph_main_phase == 2) {
                periph_txq_put_char(0x30);
                periph_txq_put_char(0x38);
                periph_main_phase = 3;
                periph_sm_state = 0;
                task_clear_flags(TASK_PERIPH_MAIN, 1);
                task_clear_evt_bits(TASK_PERIPH_MAIN, 0x2200);
            }
            break;
        case 0x74:
            periph_rx_frame_handle(4);
            break;
        case 0x7a:
            if (periph_main_phase == 1) {
            }
            break;
        case 0x7c:
            if (periph_main_phase == 1)
                startup_state_flags = startup_state_flags | 1;
            break;
        case 0x80:
        case 0x82:
        case 0x84:
        case 0x86:
            break;
        case 0xc0:
            if (periph_main_phase == 1) {
                timer_now_adjust.l = (uint32_t)periph_main_value_u16;
                pm_864a.w = pm_87e4.w;
                if ((call_state_mode_flags & 0x23) == 2)
                    startup_state_flags = startup_state_flags | 6;
                task_signal(TASK_STARTUP, 2);
                task_clear_evt_bits(TASK_PERIPH_MAIN, 0x400);
            }
            break;
        }
    }
    return 0;
}

void periph_cmd_disp_large(uint8_t cmd)
{
    uint8_t n;
    uint8_t *p;
    uint8_t sum;
    uint8_t buf[11];

    switch (sum = cmd) {
    case 0x70:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x70);
        break;
    case 0x72:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x72);
        break;
    case 0x74:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x74);
        break;
    case 0x7a:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x7a);
        break;
    case 0x7c:
        context_push(TASK_PERIPH_MAIN, 0x40, 0x7c);
        break;
    case 0x80:
    case 0x82:
    case 0x84:
    case 0x86:
        periph_cmd_type = cmd & 3;
        context_push(TASK_PERIPH_MAIN, 0x40, cmd);
        if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) == 0) {
            key_event_disp_by_code(cmd);
        } else if (craft_session_active == 0) {
            key_event_disp_by_code(cmd);
        }
        break;
    case 0x88:
        periph_cmd_timeout_count = 0;
        event_flag_update(0x19, 0, 0);
        break;
    case 0x8a:
        if (craft_session_active == 0) {
            if (craft_menu_state == 0) {
                if (++periph_cmd_timeout_count >= 0x1e)
                    event_flag_update(0x19, 1, 0);
            }
        }
        break;
    case 0x8c:
        event_flag_update(0x100, 0, 0);
        periph_cmd_retry_count = 0;
        break;
    case 0x8e:
        if (++periph_cmd_retry_count == 5)
            event_flag_update(0x100, 1, 0);
        break;
    case 0xc0:
        sum += (n = ringbuf_pop_byte(CALL_INPUT_Q));
        if (n != 8) {
            periph_txq_get_error_report(cmd, n);
            break;
        }
        p = (uint8_t *)&pm_87e4;
        n += 0xfd;
        while (n > 0) {
            sum += (*p = ringbuf_pop_byte(CALL_INPUT_Q));
            n--;
            p++;
        }
        if (ringbuf_pop_byte(CALL_INPUT_Q) != sum) {
            error_report(0x4040);
            break;
        }
        context_push(TASK_PERIPH_MAIN, 0x40, 0xc0);
        break;
    case 0xc4:
        event_flag_update(0x101, 0, 0);
        task_clear_flags(TASK_PERIPH_MAIN, 4);
        periph_cmd_flag_87df = 0;
        sum += (n = ringbuf_pop_byte(CALL_INPUT_Q));
        if (n != 4) {
            periph_txq_get_error_report(cmd, n);
            break;
        }
        sum += (periph_cmd_read_byte = ringbuf_pop_byte(CALL_INPUT_Q));
        if (ringbuf_pop_byte(CALL_INPUT_Q) != sum) {
            error_report(0x4040);
            break;
        }
        if (periph_cmd_read_byte == 0)
            break;
        error_report(0x4047);
        if (periph_cmd_read_byte & 1)
            periph_rx_frame_handle(1);
        periph_txq_put_char(0x39);
        break;
    case 0xc2:
        p = buf;
        sum += (n = ringbuf_pop_byte(CALL_INPUT_Q));
        if (n != 0x0e) {
            periph_txq_get_error_report(cmd, n);
            break;
        }
        n += 0xfd;
        while (n > 0) {
            sum += (*p = ringbuf_pop_byte(CALL_INPUT_Q));
            n--;
            p++;
        }
        if (ringbuf_pop_byte(CALL_INPUT_Q) != sum) {
            error_report(0x4040);
            break;
        }
        memcpy((ncc_record_b40a_base.raw + 12), buf, 0x0b);
        crc16_table_calc(0x1c, ncc_record_b40a_base.raw, (uint16_t *)periph_crc16_result);
        break;
    default:
        periph_txq_get_error_report(cmd, 0);
        sig929d_set_bits(TASK_PERIPH_MAIN, 1);
        break;
    }
}

void periph_task_a_start_tmr_4b(void) { task_or_flags4_locked(TASK_CALL_INPUT, 1); task_set_flags_alt(TASK_CALL_INPUT, 1, 0x4b); }

void task10_clear_evt_and_flags(void)
{
    task_clear_evt_bits(TASK_CALL_INPUT, 1);
    task_clear_flags_alt(TASK_CALL_INPUT, 1);
}

/* ==== 6163h-665Eh: call input event loop (2.11 CALLOOP).  Same module: it calls periph_cmd_disp_large
   (5D5Eh), which has no far-call veneer, so no other module references it. ==== */
/* ---- functions this module calls ---- */
extern void call_input_pending_dec(void);   /* hand asm, w7:7cc5 (SIOCSIO) */

/* ---- keypad tone generator cells (set up by w8:695c, ticked down by w9:6341) ---- */

/* ---- functions defined in this module ---- */
uint16_t call_input_event_loop(void);

uint16_t call_input_event_loop(void)
{
    uint8_t c;
    uint16_t p;
    uint8_t t;
    if (event_grp0.b.ctl_events & 1)
        task10_clear_evt_and_flags();
    if (event_grp23.w & 1) {
        while (call_input_pending_cnt > 0) {
            call_input_pending_dec();
            if ((p = ringbuf_pop_byte(call_input_ringbuf)) != 0xffff) {
                c = (uint8_t)p;
                if (c == 0x60 || c == 0x6c) {
                    craft_session_active = 0;
                    if (periph_main_event_flags & 2) {
                        periph_main_event_flags = 0x10;
                        timer_slot_start(TASK_PERIPH_MAIN, 0x200, 0x108, 5, 0, 0);
                        sig929d_set_bits(TASK_PERIPH_MAIN, 2);
                    }
                } else if (c == 0x62 || c == 0x6e) {
                    craft_session_active = 1;
                    if (ui_dial_flag1_test()) {
                        call_acct_poll_count = call_acct_poll_count + 1;
                        if (aux_dev_capture_armed_flag != 0 || call_aux_stage == 1 || call_aux_stage == 2 || call_acct_poll_count > 10) {
                            aux_dev_shutdown_clear_bufs();
                            if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)
                                call_event_dispatch_switch(0);
                        }
                    }
                }
                wdog_strobe();
                switch (c) {
                case 0x20: case 0x3a: case 0x3c: case 0x3e:
                    error_report(0x4043);
                    break;
                case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a: case 0x2c:
                case 0x2e: case 0x30: case 0x32: case 0x34: case 0x36: case 0x38:
                    t = tone_seq_table[(uint8_t)(c - 0x20) >> 1];
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || craft_session_active == 0) {
                        key_event_disp_by_code(c);
                    } else if (craft_session_active == 1) {
                        context_push(TASK_CALL_STATE, 1, t);
                        task_signal(TASK_CALL_TONE, 0x10);
                        if (keypad_tone_active) {
                            keypad_tone_ticks = (uint8_t)(keypad_tone_ticks + 8);
                            keypad_tone_key = t;
                            task_signal(TASK_CALL_INPUT_FLAGS, 0x40);
                        }
                    }
                    break;
                case 0x40: case 0x42: case 0x44: case 0x46: case 0x48: case 0x4a:
                case 0x4c: case 0x4e: case 0x50: case 0x52:
                    t = ((uint8_t)(c - 0x40) >> 1) + 1;
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || craft_session_active == 0) {
                        key_event_disp_by_code(c);
                    } else if (craft_session_active == 1) {
                        context_push(TASK_CALL_STATE, 2, t - 1);
                    }
                    break;
                case 0x54:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || craft_session_active == 0)
                        key_event_disp_by_code(c);
                    break;
                case 0x56:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) || craft_session_active == 0)
                        key_event_disp_by_code(c);
                    break;
                case 0x58:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        if (!(ui_cardslot_flags.b.lo & 8) && !(dla_handoff_flags & 2)) {
                            line_hook_release();
                            keypad_tone_stop();
                        }
                        call_event_entry_not_st12();
                    }
                    break;
                case 0x5a:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        ui_screen_poll_dispatch();
                        if (ui_dial_flag1_test() && call_state == 0x0d) {
                            call_acct_poll_count = call_acct_poll_count + 1;
                            if (call_acct_poll_count > 10) {
                                aux_dev_shutdown_clear_bufs();
                                if ((ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) && craft_session_active == 0)
                                    call_event_dispatch_switch(0);
                                else if (craft_session_active == 1)
                                    call_phase_epilogue();
                            }
                        }
                    }
                    break;
                case 0x5e:
                    break;
                case 0x60:
                    key_event_disp_by_code(c);
                    if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)
                        call_event_dispatch_switch(0);
                    if (!(ui_cardslot_flags.b.lo & 8) && !(dla_handoff_flags & 2)) {
                        line_hook_release();
                        keypad_tone_stop();
                    }
                    break;
                case 0x62:
                    key_event_disp_by_code(c);
                    if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)
                        call_reset_to_idle();
                    break;
                case 0x64:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        context_push(TASK_CALL_TONE, 8, 0);
                    }
                    break;
                case 0x66:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        context_push(TASK_CALL_TONE, 8, 1);
                    }
                    break;
                case 0x68:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        if (call_event_hold_flag == 0)
                            context_push(TASK_CALL_TONE, 8, 2);
                    }
                    break;
                case 0x6a:
                    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)) {
                        key_event_disp_by_code(c);
                    } else {
                        if (craft_session_active == 0)
                            key_event_disp_by_code(c);
                        if (call_event_hold_flag == 0)
                            context_push(TASK_CALL_TONE, 8, 2);
                    }
                    break;
                case 0x6c:
                    key_event_disp_by_code(c);
                    break;
                case 0x6e:
                    break;
                default:
                    periph_cmd_disp_large(c);
                    break;
                }
            } else {
                error_report(0x4046);
            }
        }
    }
    return 0;
}
