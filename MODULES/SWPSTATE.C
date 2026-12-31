/* SWPSTATE.C -- Swipe card reader state machine: idle/run, event classification, DMA channel setup, track 2
 * symbol decode and parity repair, line-current-loss tick (window 8, 72FBh-7FB4h).
 * 18 C functions.  2.11 shape: SWPSTATE.C without the record-collect path (track2_collect_compare), the
 * buffer-empty check and the DMA 0/1 routine pairs; all DMA register writes go through io_port_store_byte.
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CPUZ180.H"
#include "SWPTRK2.H"
#include "SWPCTL.H"
#include "BUFRING.H"
#include "EVTFLAG.H"
#include "LRCSTATE.H"
#include "CARDSESS.H"
#include "KIPC.H"

/* MTR1: the card-slot task is 1Dh (KERNEL.H carries the 2.11 value) */

/* MTR1 cell (812Ch): card-slot session flags; bit 3 = a session is in use */

/* ---- functions defined in this module ---- */
void swipe_state_run_if_active(void);
uint16_t swipe_state_idle(uint16_t unused);
uint16_t swipe_state_machine(void);
void swipe_state_transition(uint16_t ev);
void swipe_char_buf_reset(uint8_t full);
void swipe_state_clear(void);
void swipe_dma_setup(void);
void swipe_dma1_stop(void);
void swipe_dma1_start(void);
void swipe_sample_setup(uint16_t x);
void swipe_sensors_read(void);
uint16_t track2_symbol_accept(uint8_t mode);
void track2_symbol_validate(uint8_t mode);
uint16_t track2_parity_check(uint8_t x);
uint16_t track2_classify_event(uint8_t mode);
int16_t track2_single_bit_repair(uint8_t idx, uint8_t a, uint8_t b);
void swipe_reset_restart_dma(void);
void line_current_loss_cnt_tick(void);

/* with a swipe status pending, wake the card-slot task and run the transition for the current class */
void swipe_state_run_if_active(void)
{
    if (swipe_rx_status_code) {
        task_signal(TASK_CARDSLOT, 8);
        swipe_state_transition(swipe_rx_event_class);
    }
}

uint16_t swipe_state_idle(uint16_t unused)
{
    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x04)) {
        swipe_sensors_read();
        return 0;
    }
    if (event_grp23.b.queue_events & 0x08) {
        if (call_input_mode == 1)
            return 0;
    }
    if (event_grp23.b.queue_events & 0x80) {
        swipe_rx_status_code = 0;
        swipe_rx_event_class = 0;
        swipe_same_count_agree = 0;
        swipe_event_count = 0;
        swipe_rx_err_bits = 0;
        swipe_rx_validate_flags = 0;
        swipe_es_retry_count = 0;
        swipe_validate_flag_a = 0;
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)
            rx_9597_state.w = TASK_UI_INPUT;
        else if (ui_cardslot_flags.b.lo & 0x08)
            rx_9597_state.w = TASK_MENU;
        else
            rx_9597_state.w = 0;
        swipe_sensors_read();
        if (card_cmd_enable_flag == 1) {
            swipe_rx_dir_mode = 3;
            swipe_rx_err_bits = 1;
        } else
            swipe_rx_dir_mode = 1;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
    }
    if (event_grp23.b.queue_events & 0x08)
        swipe_state_transition(swipe_rx_event_class);
    if (event_grp23.b.queue_events & 0x10)
        swipe_event_count++;
    return 0;
}

/* classify the reader state; on a change of class record it and wake the swipe and card-slot tasks */
uint16_t swipe_state_machine(void)
{
    uint8_t cls;
    uint8_t flag;
    flag = 0;
    if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x04)) {
        swipe_sensors_read();
        return 0;
    }
    cls = track2_classify_event(swipe_rx_dir_mode);
    if (cls != swipe_rx_event_class)
        swipe_same_count_agree = 0;
    switch (cls) {
    case 1:
        if (swipe_rx_event_class == 1 || swipe_rx_event_class == 0x10)
            break;
        swipe_rx_event_class = 1;
        flag = 1;
        break;
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 0x10:
        if (swipe_rx_event_class != cls) {
            swipe_rx_event_class = cls;
            flag = 1;
        }
        break;
    case 7:
        break;
    }
    if (flag) {
        task_signal(TASK_SWIPE, 8);
        task_signal(TASK_CARDSLOT, 8);
    }
    return 0;
}

void swipe_state_transition(uint16_t ev)
{
    switch ((uint8_t)ev) {
    case 3:
        swipe_rx_status_code = 0;
        evt_bcast_pending_set(0x40);
        swipe_rx_dir_mode = 1;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    case 4:
        swipe_rx_status_code = 1;
        evt_bcast_pending_set(0x40);
        break;
    case 1:
        if (card_sess_flag1_test()) {
            swipe_rx_status_code = 0x0a;
            evt_bcast_pending_set(0x40);
        } else if (!(swipe_rx_err_bits & 0x10)) {
            swipe_rx_status_code = 2;
            evt_bcast_pending_set(0x40);
            if (swipe_rx_enable) {
                swipe_dma1_stop();
                track2_symbol_accept(swipe_rx_dir_mode);
            }
        } else if (swipe_rx_enable || swipe_is_active()) {
            swipe_rx_status_code = 9;
            evt_bcast_pending_set(0x40);
        }
        swipe_rx_dir_mode = 3;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    case 2:
        swipe_rx_status_code = 1;
        evt_bcast_pending_set(0x40);
        break;
    case 6:
        if (card_sess_flag1_test()) {
            swipe_rx_event_class = 1;
            swipe_rx_status_code = 0x0a;
            evt_bcast_pending_set(0x40);
        } else if (swipe_rx_enable || swipe_is_active()) {
            swipe_rx_status_code = 3;
            evt_bcast_pending_set(0x40);
            swipe_rx_event_class = 1;
            swipe_rx_err_bits |= 0x10;
        }
        swipe_rx_dir_mode = 3;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    case 5:
        if (swipe_rx_enable && !(swipe_rx_err_bits & 0x10)) {
            if (swipe_char_buf_fresh_flag == 1) {
                swipe_dma1_stop();
                track2_symbol_accept(swipe_rx_dir_mode);
            }
            if (!swipe_rx_err_bits) {
                swipe_begin();
                if (!swipe_rx_err_bits) {
                    if (swipe_rx_validate_flags) {
                        if (swipe_rx_validate_flags & 0x04) {
                            swipe_rx_status_code = 5;
                            dial_pack_state_8aa1 = 1;
                        } else if (swipe_rx_validate_flags & 0x20) {
                            swipe_rx_status_code = 8;
                            dial_pack_state_8aa1 = 1;
                        } else {
                            swipe_rx_status_code = 4;
                            dial_pack_state_8aa1 = 1;
                        }
                    } else {
                        swipe_rx_status_code = 7;
                        dial_pack_state_8aa1 = 2;
                        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)
                            task_signal(TASK_CALL_STATE, 0x4000);
                        swipe_disable();
                        lrec_clear();
                    }
                }
            }
            if (swipe_rx_err_bits)
                swipe_rx_status_code = 6;
            evt_bcast_pending_set(0x40);
        }
        swipe_rx_dir_mode = 1;
        swipe_char_buf_reset(swipe_rx_dir_mode);
        break;
    case 0x10:
        swipe_es_retry_count++;
        if (rx_9597_state.w) {
            if (rx_9597_state.w == TASK_MENU)
                swipe_rx_status_code = 0x10;
            else
                swipe_rx_status_code = 2;
            evt_bcast_pending_set(0x40);
        }
        swipe_rx_dir_mode = 3;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    default:
        swipe_rx_dir_mode = 1;
        swipe_dma1_stop();
        swipe_char_buf_reset(swipe_rx_dir_mode);
        swipe_dma1_start();
        break;
    }
}

void swipe_char_buf_reset(uint8_t full)
{
    uint8_t i;
    swipe_char_wr_ptr = swipe_char_buf;
    if (full == 1) {
        swipe_char_buf_fresh_flag = 1;
        for (i = 0; i < CHAR_BUF_LEN; i++) *swipe_char_wr_ptr++ = 0;
        swipe_rx_err_bits = 0;
    } else {
        if (swipe_rx_err_bits == 0 && swipe_char_buf[0] != 0) {
            swipe_char_buf_fresh_flag = 0;
        } else {
            swipe_char_buf_fresh_flag = 1;
            for (i = 0; i < CHAR_BUF_LEN; i++) *swipe_char_wr_ptr++ = 0;
        }
        if (!(swipe_rx_err_bits & 0x10)) swipe_rx_err_bits = 0;
    }
    swipe_dma_setup();
    swipe_dma_prev_count = 0;
}

void swipe_state_clear(void) { swipe_rx_status_code = 0; dial_pack_state_8aa1 = 0; }

/* program the DMA channel 0 registers (destination = swipe sample buffer, 255 bytes) and channel 1 */
void swipe_dma_setup(void)
{
    uint8_t i;
    uint16_t p;
    p = 0x20;
    io_port_store_byte(p, 0x80);
    p = 0x21;
    io_port_store_byte(p, 0);
    p = 0x22;
    io_port_store_byte(p, 0);
    p = 0x23;
    swipe_sample_setup((uint16_t)swipe_sample_buf);
    i = 0;
    while (i < 3)
        io_port_store_byte(p++, ((uint8_t *)&swipe_dma_phys_addr_acc.v)[i++]);
    p = 0x26;
    io_port_store_byte(p, 0xff);
    p = 0x27;
    io_port_store_byte(p, 0);
    p = 0x31;
    io_port_store_byte(p, 0x0c);
    p = 0x32;
    io_port_store_byte(p, 0xf4);
}

void swipe_dma1_stop(void)
{
    uint16_t p;
    p = 0x30;
    io_port_store_byte(p, 0);
}

void swipe_dma1_start(void)
{
    uint16_t p;
    p = 0x30;
    io_port_store_byte(p, 0x64);
}

void swipe_sample_setup(uint16_t x)
{
    uint8_t v;
    swipe_dma_phys_addr_acc.v = 0;
    v = port_in(0x38);
    swipe_dma_phys_addr_acc.m.swipe_dma_cbr_lo_shifted = (v & 0x0f) << 4;
    swipe_dma_phys_addr_acc.m.swipe_dma_cbr_hi_shifted = (v & 0xf0) >> 4;
    swipe_dma_phys_addr_acc.v += x;
}

void swipe_sensors_read(void)
{
    uint8_t r;
    uint16_t x = 0x80;
    r = port_in(x);
    if (r & 2) swipe_sensor_p40b1 = 1; else swipe_sensor_p40b1 = 0;
    if (r & 4) card_cmd_enable_flag = 1; else card_cmd_enable_flag = 0;
    swipe_sensor_any = swipe_sensor_p40b1 | card_cmd_enable_flag;
}

uint16_t track2_symbol_accept(uint8_t mode)
{
    uint8_t sym;
    uint8_t lrc;
    uint8_t done;
    uint8_t cnt;
    uint8_t tmp;
    uint8_t pcnt;
    uint8_t last;
    int16_t r;
    cnt = 0;
    if (mode == 1) {
        swipe_sample_rd_ptr = swipe_sample_buf;
        while (!(*swipe_sample_rd_ptr & 1) && cnt < 0xff) {
            swipe_sample_rd_ptr++;
            cnt++;
        }
    }
    if (mode == 3) {
        tmp = 0xff - port_in(0x26);
        swipe_sample_rd_ptr = swipe_sample_buf + tmp;
        while (!(*swipe_sample_rd_ptr & 1) && cnt < 0xff) {
            swipe_sample_rd_ptr--;
            cnt++;
        }
    }
    if (cnt == 0xff) {
        swipe_rx_err_bits |= 0x08;
        return 0;
    }
    swipe_char_wr_ptr = swipe_char_buf;
    swipe_rx_fs_idx = 0;
    last = 0;
    done = 0;
    cnt = 0;
    lrc = 0;
    pcnt = 0;
    while (done == 0 && cnt <= 0x28) {
        track2_symbol_validate(mode);
        sym = *swipe_char_wr_ptr++;
        tmp = track2_parity_check(sym);
        if (tmp) {
            last = cnt;
            pcnt++;
        }
        if (cnt++ >= 0x28)
            swipe_rx_err_bits |= 0x08;
        if (cnt == 1 && sym != 0x0b)
            swipe_rx_err_bits |= 0x04;
        if (sym == 0x0d && swipe_rx_fs_idx == 0)
            swipe_rx_fs_idx = cnt;
        if (sym == 0x1a || sym == 0x1c || sym == 0x0e)
            swipe_rx_err_bits |= 0x04;
        if (sym == 0x1f) {
            if (cnt >= 6) {
                done = 1;
                swipe_rx_es_idx = cnt;
            }
        }
        lrc ^= sym;
    }
    if (swipe_rx_fs_idx == 0)
        swipe_rx_fs_idx = cnt;
    track2_symbol_validate(mode);
    sym = *swipe_char_wr_ptr++;
    pcnt += (uint8_t)track2_parity_check(sym);
    if (pcnt == 1) {
        r = track2_single_bit_repair(last, lrc, sym);
        if (r >= 0) {
            pcnt = 0;
            lrc = r;
        }
    }
    if (pcnt)
        swipe_rx_err_bits |= 0x01;
    if ((lrc & 0x0f) != (sym & 0x0f))
        swipe_rx_err_bits |= 0x02;
    swipe_sample_rd_ptr = swipe_sample_buf;
    for (cnt = 0; cnt < 0xff; cnt++)
        *swipe_sample_rd_ptr++ = 0;
    return 0;
}

void track2_symbol_validate(uint8_t mode)
{
    uint8_t r;
    uint8_t t;
    uint8_t i;
    r = 0;
    if (mode == 1) {
        for (i = 0; i <= 4; i++) {
            t = (*swipe_sample_rd_ptr++ & 1) << i;
            r |= t;
        }
    }
    if (mode == 3) {
        for (i = 0; i <= 4; i++) {
            t = (*swipe_sample_rd_ptr-- & 1) << i;
            r |= t;
        }
    }
    *swipe_char_wr_ptr = r;
}

uint16_t track2_parity_check(uint8_t x)
{
    uint8_t mask;
    uint8_t i;
    uint8_t cnt;
    uint16_t ret;
    mask = 1;
    cnt = 0;
    ret = 0;
    for (i = 1; i <= 5; i++) {
        if (mask & x)
            cnt++;
        mask <<= 1;
    }
    if (!(cnt & 1))
        ret = 1;
    return ret;
}

uint16_t track2_classify_event(uint8_t mode)
{
    uint8_t cur;
    uint16_t ret;
    cur = port_in(0x26);
    swipe_sensors_read();
    if (mode == 1) {
        if (swipe_sensor_p40b1 == 1) {
            if (card_cmd_enable_flag == 1) {
                if (cur == 0xff && swipe_rx_event_class != 1)
                    ret = 6;
                else
                    ret = 1;
            } else if (cur == swipe_dma_prev_count)
                ret = 2;
            else {
                swipe_dma_prev_count = cur;
                ret = 7;
            }
        } else if (card_cmd_enable_flag != 1) {
            if (cur == swipe_dma_prev_count) {
                if (swipe_rx_event_class == 2)
                    ret = 5;
                else if (swipe_rx_event_class == 5) {
                    if (++swipe_same_count_agree > 4)
                        ret = 3;
                    else
                        ret = 5;
                } else
                    ret = 3;
            } else {
                swipe_dma_prev_count = cur;
                ret = 7;
            }
        } else if (cur == swipe_dma_prev_count)
            ret = 0x10;
        else {
            swipe_dma_prev_count = cur;
            ret = 7;
        }
    } else if (mode == 3) {
        if (card_cmd_enable_flag != 1) {
            if (cur == swipe_dma_prev_count) {
                if (swipe_sensor_p40b1 != 1)
                    ret = 5;
                else
                    ret = 4;
            } else {
                swipe_dma_prev_count = cur;
                ret = 7;
            }
        } else
            ret = 1;
    } else {
        ret = 3;
        swipe_rx_dir_mode = 1;
    }
    return ret;
}

int16_t track2_single_bit_repair(uint8_t idx, uint8_t a, uint8_t b)
{
    uint8_t d;
    uint8_t t;
    int16_t ret;
    ret = 0;
    swipe_sample_rd_ptr = swipe_char_buf + idx;
    d = (a ^ b) & 0x0f;
    if (d == 0) {
        *swipe_sample_rd_ptr ^= 0x10;
        ret = a;
    } else {
        t = d;
        while (!(t & 1))
            t >>= 1;
        if (t == 1) {
            *swipe_sample_rd_ptr ^= d;
            ret = a ^ d;
        } else
            ret = -1;
    }
    return ret;
}

void swipe_reset_restart_dma(void)
{
    dial_pack_state_8aa1 = 0;
    swipe_event_count = 0;
    swipe_dma1_stop();
    swipe_char_buf_reset(swipe_rx_dir_mode);
    swipe_dma1_start();
}

void line_current_loss_cnt_tick(void)
{
    if (!((craft_session_active == 0 || call_state == 0x11) && (ui_cardslot_flags.b.lo & 8) == 0 &&
          call_state != 0x0D && line_current_loss_limit > 0))
        return;

    if (((card_sess_flags & 8) || card_sess_flag1_test() != 0) && (ncc_dla_state_flags.b.craft_call_mode_flags & 4)) {
        line_current_loss_tick_count = 0; line_current_loss_cnt.w = 0;
    } else if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 4)) {
        if (swipe_sensor_any != 0) {
            line_current_loss_tick_count = 0; line_current_loss_cnt.w = 0;
        } else {
            if (line_current_loss_tick_count++ >= 2) { event_flag_update(0x0C, 0, 0); line_current_loss_cnt.w = 0; line_current_loss_tick_count = 0; }
        }
    } else if (swipe_sensor_any != 0) {
        if (line_current_loss_cnt.w++ < line_current_loss_limit) return;
        event_flag_update(0x0C, 1, 0);
    } else {
        line_current_loss_tick_count = 0; line_current_loss_cnt.w = 0;
    }
}
