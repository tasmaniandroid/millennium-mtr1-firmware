/* CRFMENU.H -- prototypes of the functions CRFMENU.C defines (one header per module, the period idiom foo.h for
   foo.c).  The types they use come from the subsystem header(s)
   included here.  MTR1: the table-less menu engine (screen index craft_menu_state); no config_table_find_by_id,
   list_item_action, list_cursor_step_11b or menu_cur_item_id_get. */
#ifndef CRFMENU_H
#define CRFMENU_H

#include "TYPES.H"
#include "CRAFT.H"

int menu_task_handler(void);
void key_event_disp_by_code(uint8_t code);
void dispatch_9032_if_c033_bit4(uint8_t a, uint8_t b);
uint8_t menu_node_opcode_number(uint8_t op, uint8_t key);
void menu_state_reset(uint8_t mode);
void task11_reinit_status(uint8_t arg);
void line_event_menu_notify(uint8_t flag);
void task11_status_timer_arm(void);
void task11_clear_lo4_flags(uint8_t mask);
void maint_state_regs_setup(uint8_t flag);
void task11_post_state_arm_tmo(int msg, int arg);
void call_state_post(uint16_t msg);
uint8_t ncc_maint_queue_scan(uint16_t id);

#endif
