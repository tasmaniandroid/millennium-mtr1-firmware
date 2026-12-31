; RESIDENT\VORDER.ASM -- far-call veneer order: one reference per ROM veneer slot (3AF8h-4661h), in ROM order
	.z180
	.extern	_call_digits_display_loop
	.extern	_aux_dev_num_append_dial_rec
	.extern	_cdr_num_done_enter_state_b
	.extern	_des_encrypt_block
	.extern	_card_type_match_lookup
	.extern	_des_key_schedule
	.extern	_lrec_prev_copy_to_stage
	.extern	_card_value_decode_4b_table
	.extern	_scard_des_key_setup
	.extern	_scard_des_key_is_ready
	.extern	_card_bus_clk_low
	.extern	_card_bus_clk_high
	.extern	_card_bus_idle
	.extern	_card_bus_data_low
	.extern	_card_bus_data_high
	.extern	_card_bus_reset
	.extern	_card_bus_clk_pulse
	.extern	_card_bus_shift_in_byte
	.extern	_card_bus_data_pulse_clk_low
	.extern	_byte_bit_count
	.extern	_bit_prefix_mask
	.extern	_swipe_begin
	.extern	_aux_dev_nums_to_dial_buf
	.extern	_call_task26_tmr_or_cleanup
	.extern	_opt0_latched_set_if_on
	.extern	_opt_flag_set_bit7_cond
	.extern	_lrec_rec_differs_ref
	.extern	_call_evcode_44_46_by_arg
	.extern	_call_record_publish
	.extern	_digits_copy_key0_as_zero
	.extern	_dialstr_parse_prefix
	.extern	_call_route_select_index
	.extern	_call_route_finalize
	.extern	_call_charge_pending_commit
	.extern	_lrec_nvram_restore_block
	.extern	_cdr_call_record_build
	.extern	_call_gate_tail
	.extern	_rate_adj_card_or_cls_apply
	.extern	_cardslot_tstamp_validate
	.extern	_lrec_rec_equals_prev
	.extern	_lrec_rec_matches_prev
	.extern	_dtmf_sess_teardown_if_st3
	.extern	_snapshot_save_or_restore
	.extern	_call_record_snapshot_save
	.extern	_call_slot_busy_check
	.extern	_call_charge_card_check
	.extern	_aux_dev_reset_list
	.extern	_coin_accept
	.extern	_call_state_enter_3_sig_task
	.extern	_call_dial_driver
	.extern	_call_type_code_resolve_pub
	.extern	_call_dial_digit_append
	.extern	_call_line_rec_plain_test
	.extern	_call_tone
	.extern	_call_route_buffers_init
	.extern	_dialstr_stack_top_check
	.extern	_b2a_gap_6d23
	.extern	_call_enter_state3_943f_bit1
	.extern	_coin_vend_threshold_check
	.extern	_call_route_copy_digits
	.extern	_call_flag_bit_test
	.extern	_call_route_rebuild_string
	.extern	_call_setup_type_cls_resolve
	.extern	_call_event_flag_gate
	.extern	_call_gate_dispatch_check
	.extern	_call_mode_9465_select
	.extern	_packed_digits_append_bcd
	.extern	_call_dial_rec_flags_build
	.extern	_call_record_build
	.extern	_call_class_table_scan
	.extern	_call_dial_buffer_assemble
	.extern	_call_mode_set_bit2_dispatch
	.extern	_call_phase_update_by_event
	.extern	_call_release
	.extern	_call_enter_state_3_or_11
	.extern	_call_setup_dialed_number
	.extern	_call_save_dial_buf_by_type
	.extern	_call_dial_complete_route
	.extern	_call_cfg_flag_by_coinbox
	.extern	_call_alloc_route_code_gate
	.extern	_call_alloc_wrapper
	.extern	_cfg_charge_cells_clear
	.extern	_call_teardown_idle_state
	.extern	_call_task26_byte6_cleanup
	.extern	_call_aux_display_update
	.extern	_call_aux_rdy_far_b24_codes
	.extern	_aux_dev_state_init
	.extern	_call_cond_line_flg_bit3_set
	.extern	_call_record_setup
	.extern	_call_route_translate
	.extern	_dial_class_match_route
	.extern	_call_tone_state_select
	.extern	_call_phase_set_from_slot
	.extern	_ui_msg_request_4_a0_wrapper
	.extern	_call_acct_reset_partial
	.extern	_call_phase_nibble_validate
	.extern	_cdr_accum_fields_reset
	.extern	_call_accounting_reset_full
	.extern	_card_sess_block_init
	.extern	_swipe_state_run_if_active
	.extern	_cdr_open_record_stage
	.extern	_cdr_close_record_commit
	.extern	_call_charge_commit_seq
	.extern	_call_state_step
	.extern	_call_setup_compare
	.extern	_call_state_tail_check
	.extern	_call_event_entry_not_st12
	.extern	_call_event_dispatch_switch
	.extern	_call_reset_to_idle
	.extern	_periph_txq_put_byte_flag10
	.extern	_task10_clear_evt_and_flags
	.extern	_ui_msg_request_4_a0
	.extern	_p40_clear_bit3
	.extern	_msg_table_select_and_expand
	.extern	_call_evcodes_29_2a_28_arg
	.extern	_speech_phrase_strobe
	.extern	_dla_handoff_try_idle_check
	.extern	_ncc_pending_mask
	.extern	_call_end_cleanup_signal
	.extern	_line_tdown_tone_stop_slots
	.extern	_modem_write_cr0_1b_cr3_00
	.extern	_scard_des_key_cache_clear
	.extern	_timer20_window_arm_wrapper
	.extern	_line_call_state_update
	.extern	_index_image_rebuild_seal
	.extern	_ncc_tx_select
	.extern	_ncc_queue_slot_flag80_test
	.extern	_ncc_session_reset
	.extern	_ncc_link_event
	.extern	_ncc_tx_record_build
	.extern	_line_event_notify
	.extern	_ncc_diag_inc
	.extern	_provision_table_write
	.extern	_ncc_l2_reset
	.extern	_call_mode_chg_by_new_mode
	.extern	_periph_task_a_start_tmr_4b
	.extern	_stats_blk86a4_set_adj_sum
	.extern	_call_wait_tmr_poll_tariff
	.extern	_stats_blk_scratch_clear
	.extern	_stats_counter_add_by_index
	.extern	_stats_blk_accum_and_commit
	.extern	_periph_state_clear3
	.extern	_tariff_load_table_from_cmd
	.extern	_tariff_override_ctx_load
	.extern	_tariff_time_override_check
	.extern	_tariff_load_by_mode
	.extern	_tariff_table_normalize
	.extern	_tariff_amount_to_time_accum
	.extern	_tariff_rate_table_scan
	.extern	_call_rate_start_or_free
	.extern	_tariff_ctx_start
	.extern	_call_state_enter_11
	.extern	_aux_dev_ctrl_lines_set
	.extern	_aux_dev_ctrl_lines_clear
	.extern	_port40_set_bits_0_1
	.extern	_p40_set_bit0_clear_bit2
	.extern	_p40_clear_bit0_clear_bit2
	.extern	_line_timeout_200tick_check
	.extern	_keypad_tone_start
	.extern	_keypad_tone_stop
	.extern	_display_put_packed_nibbles
	.extern	_route_dig_merge_flags
	.extern	_aux_dev_number_snapshot
	.extern	_swipe_bufs_init
	.extern	_call_phase_set1_clear_tasks
	.extern	_call_rate_not2_or_flag_chk
	.extern	_call_cond_line_flg_bit3_clr
	.extern	_call_class_table_lookup
	.extern	_call_dial_reset_decode
	.extern	_card_sess_block_clear
	.extern	_call_alt_dial
	.extern	_call_pending_check_mode8
	.extern	_call_pending_post
	.extern	_dial_number_validate
	.extern	_digit_pairs_pack_nibbles
	.extern	_dial_class_select
	.extern	_dial_class_resolve_flags
	.extern	_call_no_tariff_zero_rate_end
	.extern	_charge_flag0_set_notify
	.extern	_line_rec_flag3_find
	.extern	_portc3_release_seq
	.extern	_call_timer_start_task_26
	.extern	_call_star_a_key_message
	.extern	_aux_dev_shutdown_clear_bufs
	.extern	_ui_dial_flag0_test
	.extern	_call_timing_fetch
	.extern	_lrec_retry_below_limit
	.extern	_ui_slots_reset_task13
	.extern	_call_state_enter_11_b
	.extern	_ui_slot_fill_template
	.extern	_lrec_rec_time_get
	.extern	_ui_screen_reset_to_1
	.extern	_ui_screen_enter_idle_by_sel
	.extern	_rate_type_is_0d
	.extern	_ui_idle_status_refresh
	.extern	_ui_call_charge_disp_update
	.extern	_call_phase_epilogue
	.extern	_call_line_slot_select_start
	.extern	_display_text_line_ab08_tbl
	.extern	_ui_task_start_reset
	.extern	_ui_state_set_ex
	.extern	_display_class_text_line20
	.extern	_ui_msg_request
	.extern	_ui_cancel_timer_1a
	.extern	_ui_mode_start_dispatch
	.extern	_swipe_is_active
	.extern	_dial_pack_state_is_2
	.extern	_ui_call_event_task_block
	.extern	_ui_call_event_task_start
	.extern	_ui_task_1e_block_clear_byte6
	.extern	_ui_call_input_task_signal
	.extern	_ui_task_19_block_clear_byte6
	.extern	_ui_input_tasks_block
	.extern	_ui_input_tasks_start_blocked
	.extern	_ui_secondary_state_set
	.extern	_ui_primary_slot_set
	.extern	_ui_slot_ctl_post_0x11
	.extern	_ui_input_tasks_reset
	.extern	_ui_task_1a_or_byte6_20
	.extern	_ui_slot_ctl
	.extern	_ui_show_msg_0f_2
	.extern	_msgq_reset_put_dial_digits
	.extern	_ui_call_event_task_reset
	.extern	_ui_tasks_19_1e_or_byte6_40
	.extern	_tariff_rate_lookup
	.extern	_card_sess_flag1_test
	.extern	_periph_task14_clear_notify
	.extern	_speech_prompt_state_reset
	.extern	_ui_secondary_slot_set
	.extern	_ui_screen_state_init
	.extern	_ui_mode_select_and_enter
	.extern	_ui_call_screen_enter_mode
	.extern	_ui_screen_poll_dispatch
	.extern	_ui_post_result_to_task10
	.extern	_ui_idle_prompt_start
	.extern	_periph_cmd_arg_dispatch
	.extern	_ui_state_post_notify
	.extern	_swipe_sensors_read
	.extern	_swipe_reset_restart_dma
	.extern	_swipe_rx_set_enable
	.extern	_craft_op_check_coin_unit_b
	.extern	_craft_op_check_coin_unit
	.extern	_craft_op_make_answer_call
	.extern	_nibble_pack_digits
	.extern	_display_text_line_from_tbl
	.extern	_msgq_init_buf_set_cursor
	.extern	_craft_digit_entry_handler
	.extern	_craft_digit_entry_prompt
	.extern	_craft_op_check_co_line
	.extern	_craft_op_answer_detection
	.extern	_craft_op_check_display
	.extern	_craft_op_check_dialpad
	.extern	_craft_serial_number_write
	.extern	_craft_op_run_shared
	.extern	_craft_op_run_shared_b
	.extern	_craft_op_vfd_brightness
	.extern	_craft_op_out_of_service
	.extern	_craft_install_complete
	.extern	_craft_op_check_memory
	.extern	_craft_op_output_debug
	.extern	_portc3_set_bit3
	.extern	_craft_ncc_number_show
	.extern	_craft_ncc_number_write
	.extern	_craft_string_write
	.extern	_craft_string_show
	.extern	_ui_dial_flag1_test
	.extern	_craft_tel_number_write
	.extern	_craft_tel_number_show
	.extern	_dla_handoff_try_complete
	.extern	_craft_op_cleanup_task_11
	.extern	_key_event_disp_by_code
	.extern	_dispatch_9032_if_c033_bit4
	.extern	_menu_node_opcode_number
	.extern	_task11_reinit_status
	.extern	_task11_status_timer_arm
	.extern	_task11_clear_lo4_flags
	.extern	_maint_state_regs_setup
	.extern	_task11_post_state_arm_tmo
	.extern	_call_state_post
	.extern	_ncc_maint_queue_scan
	.extern	_craft_op_fix_ncc_number
	.extern	_craft_op_fix_string
	.extern	_call_state_post_disp
	.extern	_dtmf_sess_entry_init
	.extern	_nibble_unpack
	.extern	_port40_clear_bits_0_2
	.extern	_slot_arm
	.extern	_slot_disarm
	.extern	_p40_set_bits_0_1_2
	.extern	_line_hook_release
	.extern	_ui_state_set_clear_aux
	.extern	_swipe_state_clear
	.extern	_swipe_disable
	.extern	_ui_state_set
	.extern	_dtmf_event_flags_update
	.extern	_call_end_periph_ph_teardown
	.extern	_call_end_disp_by_flag_arg
	.extern	_dtmf_sess_event_flags_hdlr
	.extern	_service_msg_language_cycle
	.extern	_state_vars_init
	.extern	_periph_link_reset
	.extern	_menu_state_reset
	.extern	_modem_regs_init_defaults
	.extern	_coin_uart_state_init
	.extern	_board_io_latches_init
	.extern	_board_port43_init
	.extern	_board_port60_init
	.extern	_eeprom_read_words_rel_far
	.extern	_eeprom_write_word
	.extern	_eeprom_read_words
	.extern	_periph_txq_put_char
	.extern	_periph_cmd_start_by_bits
	.extern	_periph_phase_request_push
	.extern	_config_blk_b340_init_cksum
	.extern	_config_blk_b2dc_init_cksum
	.extern	_sched_timer_snapshot_setup
	.extern	_ncc_queue_reset
	.extern	_stats_report_block_rebuild
	.extern	_ncc_queue_rebuild_pointers
	.extern	_stats_record_clear_and_seal
	.extern	_stats_alarm_leds_update
	.extern	_periph_rx_frame_handle
	.extern	_coin_enable_table_send_next
	.extern	_provision_tables_load_all
	.extern	_ui_secondary_slot_show
	.extern	_rate_msg_stop
	.extern	_rate_msg_start
	.extern	_ui_primary_slot_show
	.extern	_ui_dial_flag012_test
	.extern	_call_class_idx_get
	.extern	_call_teardown_clr_tsk_slots
	.extern	_error_counters_clear
	.extern	_term_check_b
	.extern	_term_check_a
	.extern	_config_blk_flush_if_stale
	.extern	_call_stats_sched_refresh
	.extern	_ncc_queue_pending
	.extern	_line_event_menu_notify
	.extern	_call_tick_1s_countdown
	.extern	_stats_block_commit_to_backup
	.extern	_stat_flags_update_by_op
	.extern	_nibble_array_put_next
	.extern	_tbl_entry_find_by_key
	.extern	_get_install_mode
	.extern	_sram_integrity_chk_repair
	.extern	_term_state_reset_all
	.extern	_io_shadow_update
	.extern	_nvram_time_window_adjust
	.extern	_boot_nvram_restore_q_init
	.extern	_rtc_time_sync_apply
	.extern	_startup_alarm_tmr_rearm
	.extern	_event_flag_set_counted
	.extern	_event_flag_clear
	.extern	_ncc_status_flags_merge
	.extern	_provision_flags_sync
	.extern	_ncc_queue_find_free_slot
	.extern	_seq_counter_next_nonzero
	.extern	_ncc_queue_slot_finalize
	.extern	_cdr_summary_accumulate_slot
	.extern	_cdr_summary_by_req
	.extern	_cdr_summary_slot_crc
	.extern	_cdr_summary_tmr_select
	.extern	_cdr_post_commit
	.extern	_vfd_put_char
	.extern	_vfd_put_int_base
	.extern	_put_nibble_glyph
	.extern	_vfd_set_cursor
	.extern	_vfd_col_save
	.extern	_vfd_col_restore
	.extern	_vfd_clear_screen
	.extern	_vfd_clear_line
	.extern	_vfd_last_char_reset
	.extern	_vfd_ctrl_cmd
	.extern	_vfd_write_byte
	.extern	_vfd_write_cursor
	.extern	_vfd_status_read
	.extern	_delay_loop_alt
	.extern	_coin_uart_tx_irq_enable
	.extern	_sig929d_clear_bits
	.extern	_sig929d_set_bits
	.extern	_call_input_pending_dec
	.extern	_periph_txq_empty_flag_inc
	.extern	_csio_abort_reset
	.extern	_itc_enable_int0
	.extern	_itc_disable_int0
	.extern	_modem_write_cr0_1b
	.extern	_modem_set_receive
	.extern	_modem_write_cr1_08_cr0_1b
	.extern	_modem_set_transmit
	.extern	_modem_write_cr3_00
	.extern	_modem_write_cr3_80
	.extern	_modem_reg_write_stk
	.extern	_io_port_store_byte
	.extern	_ring_has_room_u8
	.extern	_ringbuf_pop_byte
	.extern	_ringbuf_push_byte_stkarg
	.extern	_ringbuf_push_byte
	.extern	_asci1_tx_int_enable
	.extern	_asci1_set_rate_cfg
	.extern	_crc16_table_calc
	.extern	_speech_prompt_reset_wrapper
	.extern	_ui_event_handler
	.extern	_aux_dev_latch43_reset
	.extern	_port_in
	.extern	_cdr_summary_event_handler
	.extern	_card_async_sess_event_hdlr
	.extern	_call_state_event_handler_large
	.extern	_call_state_input_flags_dispatch
	.extern	_rate_msg_display_handler_large
	.extern	_dtmf_event_handler
	.extern	_dtmf_sess_poll
	.extern	_periph_poll_main_handler
	.extern	_card_sess_poll
	.extern	_call_tone_step_event_handler
	.extern	_call_ui_events_disp_substate
	.extern	_call_state_machine
	.extern	_periph_main_task_handler
	.extern	_call_input_event_loop
	.extern	_periph_ui_event_handler_task14
	.extern	_dla_handoff_check
	.extern	_line_call_step
	.extern	_ncc_session_task
	.extern	_ncc_l2_task_step_main
	.extern	_line_relay_seq_9129_release
	.extern	_line_relay_seq_912a_engage
	.extern	_line_relay_seq_9128_release
	.extern	_ui_call_screen_input_hdlr
	.extern	_ui_input_event_handler_large
	.extern	_ui_call_screen_event_hdlr
	.extern	_ui_call_screen_main_handler
	.extern	_ui_task_handler
	.extern	_craft_co_answer_test_task
	.extern	_menu_task_handler
	.extern	_terminal_status_commit
	.extern	_config_writeback_task
	.extern	_startup_state_handler
	.extern	_ram_table_audit_step
	.extern	_swipe_state_idle
	.extern	_startup_event_cnt_update
	.extern	_line_current_loss_cnt_tick
	.extern	_uptime_tick_service
	.extern	_rtc_round_down_to_unit_u32
	.extern	_rtc_datetime_to_epoch
	.extern	_rtc_epoch_to_field_4
	.extern	_seconds_to_duration3
	.extern	_rtc_field_to_epoch_0
	.extern	_rtc_field_to_epoch_1
	.extern	_rtc_field_to_epoch_2
	.extern	_duration3_to_seconds
	.extern	_rtc_field_to_epoch_3
	.extern	_rtc_field_to_epoch_5
	.extern	_date_leap_year_offset
	.extern	_rtc_epoch_to_datetime
	.extern	_hw_input_sense
	.extern	_config_blk_b340_wr_flagged
	.extern	_config_blk_b2dc_wr_flagged
	.extern	_event_flag_update
	.extern	_timer_slot_start
	.extern	_timer_cancel
	.extern	_timer_cancel_by_key
	.extern	_timer_list_expire_scan
	.extern	_clock_adjust_and_reschedule
	.extern	_rtc_increment_second
	.extern	_uptime_tick_watchdog_signal
	.extern	_boot_state_init
	.extern	_hw_init_flag_clear
	.extern	_term_state_check_flags
	.extern	_error_report
	.extern	_modem_write_cr3_or_90_cr0_1b
	.extern	_modem_set_receive_cr3_80
	.extern	_ncc_rx_timeout_reset_state
	.extern	_line_signal_poll_p41_bit7
	.extern	_line_signal_poll_p41_2c
	.extern	_dtmf_code_poll
	.extern	_dtmf_timeout_poll_a
	.extern	_line_hook_dtmf_poll
	.extern	_keypad_tone_key_poll
	.extern	_swipe_state_machine
	.extern	_csio_peer_link_fsm
	.extern	_modem_signal_debounce_tick
	.extern	_rst08_far_call
	.extern	_asci1_isr
	.extern	_hw_init_clear_ram
	.extern	_speech_queue_drain_step
	.extern	_coin_uart_isr
	.extern	_csio_transfer_isr
	.extern	_dma0_stop_post
	.defseg	VORDER
	.seg	VORDER
	.dw	_call_digits_display_loop		; 3af8
	.dw	_aux_dev_num_append_dial_rec		; 3afe
	.dw	_cdr_num_done_enter_state_b		; 3b04
	.dw	_des_encrypt_block		; 3b0a
	.dw	_card_type_match_lookup		; 3b10
	.dw	_des_key_schedule		; 3b16
	.dw	_lrec_prev_copy_to_stage		; 3b1c
	.dw	_card_value_decode_4b_table		; 3b22
	.dw	_scard_des_key_setup		; 3b28
	.dw	_scard_des_key_is_ready		; 3b2e
	.dw	_card_bus_clk_low		; 3b34
	.dw	_card_bus_clk_high		; 3b3a
	.dw	_card_bus_idle		; 3b40
	.dw	_card_bus_data_low		; 3b46
	.dw	_card_bus_data_high		; 3b4c
	.dw	_card_bus_reset		; 3b52
	.dw	_card_bus_clk_pulse		; 3b58
	.dw	_card_bus_shift_in_byte		; 3b5e
	.dw	_card_bus_data_pulse_clk_low		; 3b64
	.dw	_byte_bit_count		; 3b6a
	.dw	_bit_prefix_mask		; 3b70
	.dw	_swipe_begin		; 3b76
	.dw	_aux_dev_nums_to_dial_buf		; 3b7c
	.dw	_call_task26_tmr_or_cleanup		; 3b82
	.dw	_opt0_latched_set_if_on		; 3b88
	.dw	_opt_flag_set_bit7_cond		; 3b8e
	.dw	_lrec_rec_differs_ref		; 3b94
	.dw	_call_evcode_44_46_by_arg		; 3b9a
	.dw	_call_record_publish		; 3ba0
	.dw	_digits_copy_key0_as_zero		; 3ba6
	.dw	_dialstr_parse_prefix		; 3bac
	.dw	_call_route_select_index		; 3bb2
	.dw	_call_route_finalize		; 3bb8
	.dw	_call_charge_pending_commit		; 3bbe
	.dw	_lrec_nvram_restore_block		; 3bc4
	.dw	_cdr_call_record_build		; 3bca
	.dw	_call_gate_tail		; 3bd0
	.dw	_rate_adj_card_or_cls_apply		; 3bd6
	.dw	_cardslot_tstamp_validate		; 3bdc
	.dw	_lrec_rec_equals_prev		; 3be2
	.dw	_lrec_rec_matches_prev		; 3be8
	.dw	_dtmf_sess_teardown_if_st3		; 3bee
	.dw	_snapshot_save_or_restore		; 3bf4
	.dw	_call_record_snapshot_save		; 3bfa
	.dw	_call_slot_busy_check		; 3c00
	.dw	_call_charge_card_check		; 3c06
	.dw	_aux_dev_reset_list		; 3c0c
	.dw	_coin_accept		; 3c12
	.dw	_call_state_enter_3_sig_task		; 3c18
	.dw	_call_dial_driver		; 3c1e
	.dw	_call_type_code_resolve_pub		; 3c24
	.dw	_call_dial_digit_append		; 3c2a
	.dw	_call_line_rec_plain_test		; 3c30
	.dw	_call_tone		; 3c36
	.dw	_call_route_buffers_init		; 3c3c
	.dw	_dialstr_stack_top_check		; 3c42
	.dw	_b2a_gap_6d23		; 3c48
	.dw	_call_enter_state3_943f_bit1		; 3c4e
	.dw	_coin_vend_threshold_check		; 3c54
	.dw	_call_route_copy_digits		; 3c5a
	.dw	_call_flag_bit_test		; 3c60
	.dw	_call_route_rebuild_string		; 3c66
	.dw	_call_setup_type_cls_resolve		; 3c6c
	.dw	_call_event_flag_gate		; 3c72
	.dw	_call_gate_dispatch_check		; 3c78
	.dw	_call_mode_9465_select		; 3c7e
	.dw	_packed_digits_append_bcd		; 3c84
	.dw	_call_dial_rec_flags_build		; 3c8a
	.dw	_call_record_build		; 3c90
	.dw	_call_class_table_scan		; 3c96
	.dw	_call_dial_buffer_assemble		; 3c9c
	.dw	_call_mode_set_bit2_dispatch		; 3ca2
	.dw	_call_phase_update_by_event		; 3ca8
	.dw	_call_release		; 3cae
	.dw	_call_enter_state_3_or_11		; 3cb4
	.dw	_call_setup_dialed_number		; 3cba
	.dw	_call_save_dial_buf_by_type		; 3cc0
	.dw	_call_dial_complete_route		; 3cc6
	.dw	_call_cfg_flag_by_coinbox		; 3ccc
	.dw	_call_alloc_route_code_gate		; 3cd2
	.dw	_call_alloc_wrapper		; 3cd8
	.dw	_cfg_charge_cells_clear		; 3cde
	.dw	_call_teardown_idle_state		; 3ce4
	.dw	_call_task26_byte6_cleanup		; 3cea
	.dw	_call_aux_display_update		; 3cf0
	.dw	_call_aux_rdy_far_b24_codes		; 3cf6
	.dw	_aux_dev_state_init		; 3cfc
	.dw	_call_cond_line_flg_bit3_set		; 3d02
	.dw	_call_record_setup		; 3d08
	.dw	_call_route_translate		; 3d0e
	.dw	_dial_class_match_route		; 3d14
	.dw	_call_tone_state_select		; 3d1a
	.dw	_call_phase_set_from_slot		; 3d20
	.dw	_ui_msg_request_4_a0_wrapper		; 3d26
	.dw	_call_acct_reset_partial		; 3d2c
	.dw	_call_phase_nibble_validate		; 3d32
	.dw	_cdr_accum_fields_reset		; 3d38
	.dw	_call_accounting_reset_full		; 3d3e
	.dw	_card_sess_block_init		; 3d44
	.dw	_swipe_state_run_if_active		; 3d4a
	.dw	_cdr_open_record_stage		; 3d50
	.dw	_cdr_close_record_commit		; 3d56
	.dw	_call_charge_commit_seq		; 3d5c
	.dw	_call_state_step		; 3d62
	.dw	_call_setup_compare		; 3d68
	.dw	_call_state_tail_check		; 3d6e
	.dw	_call_event_entry_not_st12		; 3d74
	.dw	_call_event_dispatch_switch		; 3d7a
	.dw	_call_reset_to_idle		; 3d80
	.dw	_periph_txq_put_byte_flag10		; 3d86
	.dw	_task10_clear_evt_and_flags		; 3d8c
	.dw	_ui_msg_request_4_a0		; 3d92
	.dw	_p40_clear_bit3		; 3d98
	.dw	_msg_table_select_and_expand		; 3d9e
	.dw	_call_evcodes_29_2a_28_arg		; 3da4
	.dw	_speech_phrase_strobe		; 3daa
	.dw	_dla_handoff_try_idle_check		; 3db0
	.dw	_ncc_pending_mask		; 3db6
	.dw	_call_end_cleanup_signal		; 3dbc
	.dw	_line_tdown_tone_stop_slots		; 3dc2
	.dw	_modem_write_cr0_1b_cr3_00		; 3dc8
	.dw	_scard_des_key_cache_clear		; 3dce
	.dw	_timer20_window_arm_wrapper		; 3dd4
	.dw	_line_call_state_update		; 3dda
	.dw	_index_image_rebuild_seal		; 3de0
	.dw	_ncc_tx_select		; 3de6
	.dw	_ncc_queue_slot_flag80_test		; 3dec
	.dw	_ncc_session_reset		; 3df2
	.dw	_ncc_link_event		; 3df8
	.dw	_ncc_tx_record_build		; 3dfe
	.dw	_line_event_notify		; 3e04
	.dw	_ncc_diag_inc		; 3e0a
	.dw	_provision_table_write		; 3e10
	.dw	_ncc_l2_reset		; 3e16
	.dw	_call_mode_chg_by_new_mode		; 3e1c
	.dw	_periph_task_a_start_tmr_4b		; 3e22
	.dw	_stats_blk86a4_set_adj_sum		; 3e28
	.dw	_call_wait_tmr_poll_tariff		; 3e2e
	.dw	_stats_blk_scratch_clear		; 3e34
	.dw	_stats_counter_add_by_index		; 3e3a
	.dw	_stats_blk_accum_and_commit		; 3e40
	.dw	_periph_state_clear3		; 3e46
	.dw	_tariff_load_table_from_cmd		; 3e4c
	.dw	_tariff_override_ctx_load		; 3e52
	.dw	_tariff_time_override_check		; 3e58
	.dw	_tariff_load_by_mode		; 3e5e
	.dw	_tariff_table_normalize		; 3e64
	.dw	_tariff_amount_to_time_accum		; 3e6a
	.dw	_tariff_rate_table_scan		; 3e70
	.dw	_call_rate_start_or_free		; 3e76
	.dw	_tariff_ctx_start		; 3e7c
	.dw	_call_state_enter_11		; 3e82
	.dw	_aux_dev_ctrl_lines_set		; 3e88
	.dw	_aux_dev_ctrl_lines_clear		; 3e8e
	.dw	_port40_set_bits_0_1		; 3e94
	.dw	_p40_set_bit0_clear_bit2		; 3e9a
	.dw	_p40_clear_bit0_clear_bit2		; 3ea0
	.dw	_line_timeout_200tick_check		; 3ea6
	.dw	_keypad_tone_start		; 3eac
	.dw	_keypad_tone_stop		; 3eb2
	.dw	_display_put_packed_nibbles		; 3eb8
	.dw	_route_dig_merge_flags		; 3ebe
	.dw	_aux_dev_number_snapshot		; 3ec4
	.dw	_swipe_bufs_init		; 3eca
	.dw	_call_phase_set1_clear_tasks		; 3ed0
	.dw	_call_rate_not2_or_flag_chk		; 3ed6
	.dw	_call_cond_line_flg_bit3_clr		; 3edc
	.dw	_call_class_table_lookup		; 3ee2
	.dw	_call_dial_reset_decode		; 3ee8
	.dw	_card_sess_block_clear		; 3eee
	.dw	_call_alt_dial		; 3ef4
	.dw	_call_pending_check_mode8		; 3efa
	.dw	_call_pending_post		; 3f00
	.dw	_dial_number_validate		; 3f06
	.dw	_digit_pairs_pack_nibbles		; 3f0c
	.dw	_dial_class_select		; 3f12
	.dw	_dial_class_resolve_flags		; 3f18
	.dw	_call_no_tariff_zero_rate_end		; 3f1e
	.dw	_charge_flag0_set_notify		; 3f24
	.dw	_line_rec_flag3_find		; 3f2a
	.dw	_portc3_release_seq		; 3f30
	.dw	_call_timer_start_task_26		; 3f36
	.dw	_call_star_a_key_message		; 3f3c
	.dw	_aux_dev_shutdown_clear_bufs		; 3f42
	.dw	_ui_dial_flag0_test		; 3f48
	.dw	_call_timing_fetch		; 3f4e
	.dw	_lrec_retry_below_limit		; 3f54
	.dw	_ui_slots_reset_task13		; 3f5a
	.dw	_call_state_enter_11_b		; 3f60
	.dw	_ui_slot_fill_template		; 3f66
	.dw	_lrec_rec_time_get		; 3f6c
	.dw	_ui_screen_reset_to_1		; 3f72
	.dw	_ui_screen_enter_idle_by_sel		; 3f78
	.dw	_rate_type_is_0d		; 3f7e
	.dw	_ui_idle_status_refresh		; 3f84
	.dw	_ui_call_charge_disp_update		; 3f8a
	.dw	_call_phase_epilogue		; 3f90
	.dw	_call_line_slot_select_start		; 3f96
	.dw	_display_text_line_ab08_tbl		; 3f9c
	.dw	_ui_task_start_reset		; 3fa2
	.dw	_ui_state_set_ex		; 3fa8
	.dw	_display_class_text_line20		; 3fae
	.dw	_ui_msg_request		; 3fb4
	.dw	_ui_cancel_timer_1a		; 3fba
	.dw	_ui_mode_start_dispatch		; 3fc0
	.dw	_swipe_is_active		; 3fc6
	.dw	_dial_pack_state_is_2		; 3fcc
	.dw	_ui_call_event_task_block		; 3fd2
	.dw	_ui_call_event_task_start		; 3fd8
	.dw	_ui_task_1e_block_clear_byte6		; 3fde
	.dw	_ui_call_input_task_signal		; 3fe4
	.dw	_ui_task_19_block_clear_byte6		; 3fea
	.dw	_ui_input_tasks_block		; 3ff0
	.dw	_ui_input_tasks_start_blocked		; 3ff6
	.dw	_ui_secondary_state_set		; 3ffc
	.dw	_ui_primary_slot_set		; 4002
	.dw	_ui_slot_ctl_post_0x11		; 4008
	.dw	_ui_input_tasks_reset		; 400e
	.dw	_ui_task_1a_or_byte6_20		; 4014
	.dw	_ui_slot_ctl		; 401a
	.dw	_ui_show_msg_0f_2		; 4020
	.dw	_msgq_reset_put_dial_digits		; 4026
	.dw	_ui_call_event_task_reset		; 402c
	.dw	_ui_tasks_19_1e_or_byte6_40		; 4032
	.dw	_tariff_rate_lookup		; 4038
	.dw	_card_sess_flag1_test		; 403e
	.dw	_periph_task14_clear_notify		; 4044
	.dw	_speech_prompt_state_reset		; 404a
	.dw	_ui_secondary_slot_set		; 4050
	.dw	_ui_screen_state_init		; 4056
	.dw	_ui_mode_select_and_enter		; 405c
	.dw	_ui_call_screen_enter_mode		; 4062
	.dw	_ui_screen_poll_dispatch		; 4068
	.dw	_ui_post_result_to_task10		; 406e
	.dw	_ui_idle_prompt_start		; 4074
	.dw	_periph_cmd_arg_dispatch		; 407a
	.dw	_ui_state_post_notify		; 4080
	.dw	_swipe_sensors_read		; 4086
	.dw	_swipe_reset_restart_dma		; 408c
	.dw	_swipe_rx_set_enable		; 4092
	.dw	_craft_op_check_coin_unit_b		; 4098
	.dw	_craft_op_check_coin_unit		; 409e
	.dw	_craft_op_make_answer_call		; 40a4
	.dw	_nibble_pack_digits		; 40aa
	.dw	_display_text_line_from_tbl		; 40b0
	.dw	_msgq_init_buf_set_cursor		; 40b6
	.dw	_craft_digit_entry_handler		; 40bc
	.dw	_craft_digit_entry_prompt		; 40c2
	.dw	_craft_op_check_co_line		; 40c8
	.dw	_craft_op_answer_detection		; 40ce
	.dw	_craft_op_check_display		; 40d4
	.dw	_craft_op_check_dialpad		; 40da
	.dw	_craft_serial_number_write		; 40e0
	.dw	_craft_op_run_shared		; 40e6
	.dw	_craft_op_run_shared_b		; 40ec
	.dw	_craft_op_vfd_brightness		; 40f2
	.dw	_craft_op_out_of_service		; 40f8
	.dw	_craft_install_complete		; 40fe
	.dw	_craft_op_check_memory		; 4104
	.dw	_craft_op_output_debug		; 410a
	.dw	_portc3_set_bit3		; 4110
	.dw	_craft_ncc_number_show		; 4116
	.dw	_craft_ncc_number_write		; 411c
	.dw	_craft_string_write		; 4122
	.dw	_craft_string_show		; 4128
	.dw	_ui_dial_flag1_test		; 412e
	.dw	_craft_tel_number_write		; 4134
	.dw	_craft_tel_number_show		; 413a
	.dw	_dla_handoff_try_complete		; 4140
	.dw	_craft_op_cleanup_task_11		; 4146
	.dw	_key_event_disp_by_code		; 414c
	.dw	_dispatch_9032_if_c033_bit4		; 4152
	.dw	_menu_node_opcode_number		; 4158
	.dw	_task11_reinit_status		; 415e
	.dw	_task11_status_timer_arm		; 4164
	.dw	_task11_clear_lo4_flags		; 416a
	.dw	_maint_state_regs_setup		; 4170
	.dw	_task11_post_state_arm_tmo		; 4176
	.dw	_call_state_post		; 417c
	.dw	_ncc_maint_queue_scan		; 4182
	.dw	_craft_op_fix_ncc_number		; 4188
	.dw	_craft_op_fix_string		; 418e
	.dw	_call_state_post_disp		; 4194
	.dw	_dtmf_sess_entry_init		; 419a
	.dw	_nibble_unpack		; 41a0
	.dw	_port40_clear_bits_0_2		; 41a6
	.dw	_slot_arm		; 41ac
	.dw	_slot_disarm		; 41b2
	.dw	_p40_set_bits_0_1_2		; 41b8
	.dw	_line_hook_release		; 41be
	.dw	_ui_state_set_clear_aux		; 41c4
	.dw	_swipe_state_clear		; 41ca
	.dw	_swipe_disable		; 41d0
	.dw	_ui_state_set		; 41d6
	.dw	_dtmf_event_flags_update		; 41dc
	.dw	_call_end_periph_ph_teardown		; 41e2
	.dw	_call_end_disp_by_flag_arg		; 41e8
	.dw	_dtmf_sess_event_flags_hdlr		; 41ee
	.dw	_service_msg_language_cycle		; 41f4
	.dw	_state_vars_init		; 41fa
	.dw	_periph_link_reset		; 4200
	.dw	_menu_state_reset		; 4206
	.dw	_modem_regs_init_defaults		; 420c
	.dw	_coin_uart_state_init		; 4212
	.dw	_board_io_latches_init		; 4218
	.dw	_board_port43_init		; 421e
	.dw	_board_port60_init		; 4224
	.dw	_eeprom_read_words_rel_far		; 422a
	.dw	_eeprom_write_word		; 4230
	.dw	_eeprom_read_words		; 4236
	.dw	_periph_txq_put_char		; 423c
	.dw	_periph_cmd_start_by_bits		; 4242
	.dw	_periph_phase_request_push		; 4248
	.dw	_config_blk_b340_init_cksum		; 424e
	.dw	_config_blk_b2dc_init_cksum		; 4254
	.dw	_sched_timer_snapshot_setup		; 425a
	.dw	_ncc_queue_reset		; 4260
	.dw	_stats_report_block_rebuild		; 4266
	.dw	_ncc_queue_rebuild_pointers		; 426c
	.dw	_stats_record_clear_and_seal		; 4272
	.dw	_stats_alarm_leds_update		; 4278
	.dw	_periph_rx_frame_handle		; 427e
	.dw	_coin_enable_table_send_next		; 4284
	.dw	_provision_tables_load_all		; 428a
	.dw	_ui_secondary_slot_show		; 4290
	.dw	_rate_msg_stop		; 4296
	.dw	_rate_msg_start		; 429c
	.dw	_ui_primary_slot_show		; 42a2
	.dw	_ui_dial_flag012_test		; 42a8
	.dw	_call_class_idx_get		; 42ae
	.dw	_call_teardown_clr_tsk_slots		; 42b4
	.dw	_error_counters_clear		; 42ba
	.dw	_term_check_b		; 42c0
	.dw	_term_check_a		; 42c6
	.dw	_config_blk_flush_if_stale		; 42cc
	.dw	_call_stats_sched_refresh		; 42d2
	.dw	_ncc_queue_pending		; 42d8
	.dw	_line_event_menu_notify		; 42de
	.dw	_call_tick_1s_countdown		; 42e4
	.dw	_stats_block_commit_to_backup		; 42ea
	.dw	_stat_flags_update_by_op		; 42f0
	.dw	_nibble_array_put_next		; 42f6
	.dw	_tbl_entry_find_by_key		; 42fc
	.dw	_get_install_mode		; 4302
	.dw	_sram_integrity_chk_repair		; 4308
	.dw	_term_state_reset_all		; 430e
	.dw	_io_shadow_update		; 4314
	.dw	_nvram_time_window_adjust		; 431a
	.dw	_boot_nvram_restore_q_init		; 4320
	.dw	_rtc_time_sync_apply		; 4326
	.dw	_startup_alarm_tmr_rearm		; 432c
	.dw	_event_flag_set_counted		; 4332
	.dw	_event_flag_clear		; 4338
	.dw	_ncc_status_flags_merge		; 433e
	.dw	_provision_flags_sync		; 4344
	.dw	_ncc_queue_find_free_slot		; 434a
	.dw	_seq_counter_next_nonzero		; 4350
	.dw	_ncc_queue_slot_finalize		; 4356
	.dw	_cdr_summary_accumulate_slot		; 435c
	.dw	_cdr_summary_by_req		; 4362
	.dw	_cdr_summary_slot_crc		; 4368
	.dw	_cdr_summary_tmr_select		; 436e
	.dw	_cdr_post_commit		; 4374
	.dw	_vfd_put_char		; 437a
	.dw	_vfd_put_int_base		; 4380
	.dw	_put_nibble_glyph		; 4386
	.dw	_vfd_set_cursor		; 438c
	.dw	_vfd_col_save		; 4392
	.dw	_vfd_col_restore		; 4398
	.dw	_vfd_clear_screen		; 439e
	.dw	_vfd_clear_line		; 43a4
	.dw	_vfd_last_char_reset		; 43aa
	.dw	_vfd_ctrl_cmd		; 43b0
	.dw	_vfd_write_byte		; 43b6
	.dw	_vfd_write_cursor		; 43bc
	.dw	_vfd_status_read		; 43c2
	.dw	_delay_loop_alt		; 43c8
	.dw	_coin_uart_tx_irq_enable		; 43ce
	.dw	_sig929d_clear_bits		; 43d4
	.dw	_sig929d_set_bits		; 43da
	.dw	_call_input_pending_dec		; 43e0
	.dw	_periph_txq_empty_flag_inc		; 43e6
	.dw	_csio_abort_reset		; 43ec
	.dw	_itc_enable_int0		; 43f2
	.dw	_itc_disable_int0		; 43f8
	.dw	_modem_write_cr0_1b		; 43fe
	.dw	_modem_set_receive		; 4404
	.dw	_modem_write_cr1_08_cr0_1b		; 440a
	.dw	_modem_set_transmit		; 4410
	.dw	_modem_write_cr3_00		; 4416
	.dw	_modem_write_cr3_80		; 441c
	.dw	_modem_reg_write_stk		; 4422
	.dw	_io_port_store_byte		; 4428
	.dw	_ring_has_room_u8		; 442e
	.dw	_ringbuf_pop_byte		; 4434
	.dw	_ringbuf_push_byte_stkarg		; 443a
	.dw	_ringbuf_push_byte		; 4440
	.dw	_asci1_tx_int_enable		; 4446
	.dw	_asci1_set_rate_cfg		; 444c
	.dw	_crc16_table_calc		; 4452
	.dw	_speech_prompt_reset_wrapper		; 4458
	.dw	_ui_event_handler		; 445e
	.dw	_aux_dev_latch43_reset		; 4464
	.dw	_port_in		; 446a
	.dw	_cdr_summary_event_handler		; 4470
	.dw	_card_async_sess_event_hdlr		; 4476
	.dw	_call_state_event_handler_large		; 447c
	.dw	_call_state_input_flags_dispatch		; 4482
	.dw	_rate_msg_display_handler_large		; 4488
	.dw	_dtmf_event_handler		; 448e
	.dw	_dtmf_sess_poll		; 4494
	.dw	_periph_poll_main_handler		; 449a
	.dw	_card_sess_poll		; 44a0
	.dw	_call_tone_step_event_handler		; 44a6
	.dw	_call_ui_events_disp_substate		; 44ac
	.dw	_call_state_machine		; 44b2
	.dw	_periph_main_task_handler		; 44b8
	.dw	_call_input_event_loop		; 44be
	.dw	_periph_ui_event_handler_task14		; 44c4
	.dw	_dla_handoff_check		; 44ca
	.dw	_line_call_step		; 44d0
	.dw	_ncc_session_task		; 44d6
	.dw	_ncc_l2_task_step_main		; 44dc
	.dw	_line_relay_seq_9129_release		; 44e2
	.dw	_line_relay_seq_912a_engage		; 44e8
	.dw	_line_relay_seq_9128_release		; 44ee
	.dw	_ui_call_screen_input_hdlr		; 44f4
	.dw	_ui_input_event_handler_large		; 44fa
	.dw	_ui_call_screen_event_hdlr		; 4500
	.dw	_ui_call_screen_main_handler		; 4506
	.dw	_ui_task_handler		; 450c
	.dw	_craft_co_answer_test_task		; 4512
	.dw	_menu_task_handler		; 4518
	.dw	_terminal_status_commit		; 451e
	.dw	_config_writeback_task		; 4524
	.dw	_startup_state_handler		; 452a
	.dw	_ram_table_audit_step		; 4530
	.dw	_swipe_state_idle		; 4536
	.dw	_startup_event_cnt_update		; 453c
	.dw	_line_current_loss_cnt_tick		; 4542
	.dw	_uptime_tick_service		; 4548
	.dw	_rtc_round_down_to_unit_u32		; 454e
	.dw	_rtc_datetime_to_epoch		; 4554
	.dw	_rtc_epoch_to_field_4		; 455a
	.dw	_seconds_to_duration3		; 4560
	.dw	_rtc_field_to_epoch_0		; 4566
	.dw	_rtc_field_to_epoch_1		; 456c
	.dw	_rtc_field_to_epoch_2		; 4572
	.dw	_duration3_to_seconds		; 4578
	.dw	_rtc_field_to_epoch_3		; 457e
	.dw	_rtc_field_to_epoch_5		; 4584
	.dw	_date_leap_year_offset		; 458a
	.dw	_rtc_epoch_to_datetime		; 4590
	.dw	_hw_input_sense		; 4596
	.dw	_config_blk_b340_wr_flagged		; 459c
	.dw	_config_blk_b2dc_wr_flagged		; 45a2
	.dw	_event_flag_update		; 45a8
	.dw	_timer_slot_start		; 45ae
	.dw	_timer_cancel		; 45b4
	.dw	_timer_cancel_by_key		; 45ba
	.dw	_timer_list_expire_scan		; 45c0
	.dw	_clock_adjust_and_reschedule		; 45c6
	.dw	_rtc_increment_second		; 45cc
	.dw	_uptime_tick_watchdog_signal		; 45d2
	.dw	_boot_state_init		; 45d8
	.dw	_hw_init_flag_clear		; 45de
	.dw	_term_state_check_flags		; 45e4
	.dw	_error_report		; 45ea
	.dw	_modem_write_cr3_or_90_cr0_1b		; 45f0
	.dw	_modem_set_receive_cr3_80		; 45f6
	.dw	_ncc_rx_timeout_reset_state		; 45fc
	.dw	_line_signal_poll_p41_bit7		; 4602
	.dw	_line_signal_poll_p41_2c		; 4608
	.dw	_dtmf_code_poll		; 460e
	.dw	_dtmf_timeout_poll_a		; 4614
	.dw	_line_hook_dtmf_poll		; 461a
	.dw	_keypad_tone_key_poll		; 4620
	.dw	_swipe_state_machine		; 4626
	.dw	_csio_peer_link_fsm		; 462c
	.dw	_modem_signal_debounce_tick		; 4632
	jp	_rst08_far_call		; 4638  jump-only target (__bank_jump)
	.dw	_asci1_isr		; 463e
	.dw	_hw_init_clear_ram		; 4644
	.dw	_speech_queue_drain_step		; 464a
	.dw	_coin_uart_isr		; 4650
	.dw	_csio_transfer_isr		; 4656
	.dw	_dma0_stop_post		; 465c
	.end
