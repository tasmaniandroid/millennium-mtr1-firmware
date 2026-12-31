/* HWBTSTAT.C -- MTR1 (PBAXS05) window 11, 7003h-71C9h: boot state-variable initialisation (boot_state_init, veneer
 * slot 45D8, called from the start-up sequence).
 * 1 C function.  2.11 counterpart: HWBTSTAT.C boot_state_init.
 * MTR1 differences: 38 task control blocks (TASK_COUNT 26h; 2.11 36h) copied from the descriptor table at 35BAh;
 * the board/modem/coin helpers it calls are the window-11 objects HWBRDINI (board_port60_init 75FCh,
 * board_port43_init 760Fh, board_io_latches_init 761Dh, state_vars_init 7657h), CNUART16 (coin_uart_state_init
 * 7699h) and MDMDEF (modem_regs_init_defaults 75D4h), called near (2.11 calls ret_stub_b06_7c4f/7c50,
 * board_io_latches_init, modem_probe_variant, modem_pulse_reg1, coin_uart_state_init, state_vars_init,
 * modem_regs_init_defaults); no uart1_idle_handlers_on_reset, no cdr_pending_flags_983c / call_tone_state_b /
 * call_period_timer_armed / dla_handoff_block_flag clears, no card_buffers_clear / card_slots_init /
 * dialstr_clear_state / all_clear_pending_clear / cmd_table_reset / menu_disarm calls; new clears of E970h (word),
 * cfg_wb_pending, 8998h, 86DBh, the line hook / seize bytes, keypad_tone_active and the card_sess_flags bit 3;
 * ncc_call_req_active_flag is cleared unconditionally; menu_state_reset(0) (w13:7582, veneer 4206) and
 * periph_link_reset() sit before dla_handoff_status (2.11 after), and the closing port write is
 * io_port_store_byte(60h, port40_out_shadow &= F7h) (2.11 the same through port 40h).
 */
#include "TYPES.H"

#include "TCB.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "NCCFRAME.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "NCC.H"
#include "CARD.H"
#include "EEPROM.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "BUFRING.H"
#include "KTIME.H"
#include "MDMDEF.H"
#include "PERLINK.H"
#include "VFDDRV.H"
#include "HWBRDINI.H"
#include "CNUART16.H"
#include "CRFMENU.H"

#include <STRING.H>

/* MTR1 task count (2.11 0x36) */

/* ---- RAM cells not in the headers ---- */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void boot_state_init(void);

void boot_state_init(void)
{
    uint8_t *src; /* ix-2 */

    board_port60_init();
    board_port43_init();
    board_io_latches_init();
    coin_uart_state_init();
    state_vars_init();
    modem_regs_init_defaults();
    wdog_strobe();
    memset(task_table, 0, TASK_COUNT * sizeof(Tcb));
    cur_tcb = task_table;
    for (src = (const uint8_t *)task_desc_table; cur_tcb < &task_table[TASK_COUNT]; src += 8) {
        memcpy(cur_tcb, src, 6);
        cur_tcb++;
    }
    boot_stage_flags = 0;
    ncc_dla_state_flags.w = 0;
    hw_input3_sense_level = 0;
    timer_hw_input_sense_level = 0;
    terminal_status_phase = 0;
    ncc_call_req_cur.w = 0;
    line_retry_count = 0;
    call_rec_ptr_e970.w = 0;
    ram_8be9 = 0;
    cfg_wb_pending = 0;
    ram_8998 = 0;
    call_tone_state_b = 0;
    craft_session_active = 0;
    slot_any_armed_flag = 0;
    line_event_flag = 0;
    ncc_call_req_pend = 0;
    line_call_state = 0;
    sess_state = 0;
    stream_guard = 0;
    dla_handoff_flags = 0;
    ui_mode_phase_request = 0;
    line_poll_p41_2c_latch = 0;
    call_dial_restart_flag = 0;
    vfd_last_char_reset();
    line_hook_flag_a = 0;
    line_hook_flag_b = 0;
    line_seize_flags = 0;
    keypad_tone_active = 0;
    dla_handoff_pending_a = 0;
    asci1_b03_tx_count.w = asci1_b03_tx_len.w = 0;   /* chain r-to-l: F442h second, F22Bh first (ROM) */
    asci1_b03_tx_abort = 0;
    ram_ef0e = 0;
    asci1_b03_tx_cur = 0;
    dla_handoff_pending_b.b.lo = 0;
    ncc_rx_state = 0;
    ncc_data_frame_buf.ram_854e = 2;
    ncc_ctl_frame_buf.ram_8447 = 2;
    ncc_ctl_frame_buf.ram_8449 = 5;
    call_hold_pending_flag = 0;
    call_state_wake_req = 0;
    call_state_m_9431_clear = 0;
    line_current_loss_tick_count = 0;
    line_current_loss_cnt.w = 0;
    card_sess_flags &= 0xf7;
    ncc_tx_suppress_flag = 0;
    ncc_call_req_active_flag = 0;
    line_call_step_counter = 0;
    ncc_cdr_pending_bits &= 0xfc;
    periph_link_mode = 0;
    ui_dial_flags &= ~2;
    call_event_hold_flag = 0;
    swipe_rx_enable_alt = 0;
    wdog_strobe();
    menu_state_reset(0);
    dla_handoff_status = 4;
    memset(&startup_state_flags, 0, 7);
    memset(&pm_87e4, 0, 6);
    dla_handoff_pending_flag = 1;
    dial_pack_flag_f930 = 0;
    periph_link_reset();
    ui_task_phase_counter = 0;
    io_port_store_byte(0x60, port40_out_shadow &= 0xf7);
}
