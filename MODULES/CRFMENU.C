/* CRFMENU.C -- Craft menu engine: task handler, key dispatch, node handlers, list navigation, status reinit, queue scan
 * (MTR1 PBAXS05, window 13 67ADh-7D82h).
 * 21 C function(s).
 *
 * 2.11 counterpart: CRFMENU.C.  MTR1 is the older, table-less form of the same engine; differences, function by function:
 *  - menu_task_handler (4518) has no 0x10/0x20 queue-event reinit pair and no 0x80 menu-arm; it routes the pending
 *    event word by craft_menu_state (0Ch/0Dh/0Eh/0Fh/10h/11h/14h) to the node handlers below.
 *  - the menu is not a group/item table walked by pointer: craft_menu_state is a screen index (1..11h) and each screen
 *    has its own routine: 0Ch/10h menu_list_event (list over the 9-byte item table at 3971h), 0Dh menu_maint_group_event
 *    (4-byte state table at 3A0Dh), 0Eh task11_reinit_status, 0Fh/11h menu_node_opcode_number.
 *  - key_event_disp_by_code has no menu_flags / ncc_dla_state_flags&1 gate; it switches on craft_menu_state through a
 *    jump table to menu_access_code_key / menu_pin_entry_key / menu_node_opcode_number / menu_home_key / ...
 *  - menu_state_reset (4206) is the 2.11 config_table_find_by_id: it enters a screen by number (the 2.11 id walk is gone).
 *  - menu_node_opcode_number takes (op, key) only; craft_menu_state 11h (not craft_op_step 4) selects the 103h reset.
 *  - task11_post_state_arm_tmo takes a second argument; call_state_post / ncc_maint_queue_scan / maint_state_regs_setup /
 *    task11_clear_lo4_flags / line_event_menu_notify are the 2.11 bodies with MTR1 cells (no ring_flags / menu_flags
 *    gate in line_event_menu_notify, no portc3 release outside the card timeout test).
 *  - menu_home_key_alt (702Bh) is never called (no veneer slot, no caller).
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_key_event_disp_by_code
	.public	_dispatch_9032_if_c033_bit4
	.public	_menu_node_opcode_number
	.public	_task11_reinit_status
	.public	_task11_status_timer_arm
	.public	_task11_clear_lo4_flags
	.public	_maint_state_regs_setup
	.public	_task11_post_state_arm_tmo
	.public	_call_state_post
	.public	_ncc_maint_queue_scan
	.public	_menu_state_reset
	.public	_line_event_menu_notify
	.public	_menu_task_handler
#endasm

#include "TYPES.H"

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "NCCRING.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "HW.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "AUXDEV.H"
#include "CFGSEL.H"
#include "CRFCMD.H"
#include "DLAHAND.H"
#include "DTMEVT.H"
#include "EVTFLAG.H"
#include "HWBOOT.H"
#include "HWPORTC3.H"
#include "PERLINK.H"
#include "PERTXQ.H"
#include "PRVTAB.H"
#include "SIONCC1.H"
#include "SVCMODE.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "VFDDRV.H"
#include "CRAFT.H"
#include "NCCQDESC.H"
#include "CALL.H"   /* struct ncc_qslot */
#include "KSCHED.H"
#include "NCCSESS.H"

#include <STRING.H>


/* prototypes from KIPC.H, KSCHED.H, which this module does not include (it declares them with the
   shape its ROM code was compiled against) */
extern void cur_tcb_clear_all_flags6(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags4_locked(uint8_t task, uint16_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_flags_lo4_all(uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_evt_clear_locked(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void tcb_clear_bits_ix9_by_id(uint8_t task, uint8_t bits);   /* hand asm, RESIDENT/KIPC.ASM */
extern void rst_trap_common(uint16_t code);   /* resident, 0043h */


/* ---- cells of this module (MTR1 addresses) ---- */

typedef struct l0c_qrec { uint8_t tag; uint8_t pad_01[3]; uint16_t unk_04; uint8_t data[1]; } l0c_qrec;   /* ncc queue record */

#define W4(x) (*(uint16_t *)((uint8_t *)(x) + 1 + 1 + 1 + 1))   /* ncc queue record word at +4 */

/* ---- functions defined in this module ---- */
int menu_task_handler(void);
void key_event_disp_by_code(uint8_t code);
void dispatch_9032_if_c033_bit4(uint8_t a, uint8_t b);
void menu_access_code_key(uint8_t key);
void menu_pin_entry_key(uint8_t key);
uint8_t menu_node_opcode_number(uint8_t op, uint8_t key);
void call_state_reset_post_103(void);
int menu_gate_maint_list(void);
void menu_home_key_alt(uint8_t key);
void menu_home_key(uint8_t key);
void menu_maint_group_event(uint8_t op, uint8_t key);
void menu_list_event(uint8_t ev, uint8_t key);
void menu_state_reset(uint8_t mode);
void task11_reinit_status(uint8_t arg);
void line_event_menu_notify(uint8_t flag);
void task11_status_timer_arm(void);
void task11_clear_lo4_flags(uint8_t mask);
void maint_state_regs_setup(uint8_t flag);
void task11_post_state_arm_tmo(int msg, int arg);
void call_state_post(uint16_t msg);
uint8_t ncc_maint_queue_scan(uint16_t id);

int menu_task_handler(void)
{
    int (*fn)(int, int);
    int ev;

    event_grp23.w |= event_grp0.w & 0xff0f;
    if (event_grp23.b.queue_events & 0x40) {
        if (craft_install_check_code == 0x15) craft_install_done_flag = 1;
        return 0;
    }
    if (event_grp23.b.queue_events & 0x80) {
        config_sel_tbl_index = ui_screen_cfg_flags & 1;
        if (craft_menu_state == 8) craft_menu_state = 0;
        if ((craft_op_answer_flags.b.lo & 0x22) == 0x22) {
            if (ncc_dla_state_flags.b.lo & 1) {
                menu_state_reset(7);
            } else {
                ui_state_set(0x22);
                menu_state_reset(3);
            }
        } else if (hw_input_sense(0)) {
            if (ncc_dla_state_flags.b.lo & 1) {
                if (config_image.sig2 == 0x1f2e) menu_state_reset(3);
                else menu_state_reset(1);
            } else {
                ui_state_set(0x22);
                menu_state_reset(3);
            }
        } else {
            task11_reinit_status(0);
        }
        return 0;
    }
    if ((ui_cardslot_flags.b.lo & 8) || craft_menu_state == 2) {
        if (event_grp23.b.queue_events & 0x10) {
            ui_state_set(0x22);
            craft_menu_state = 0x7f;
            menu_state_reset(2);
            return 0;
        }
        if (event_grp23.b.queue_events & 0x20) {
            craft_menu_state = 0x7f;
            menu_state_reset(1);
            return 0;
        }
    }
    if (event_grp23.b.queue_events & 8) event_grp23.b.menu_event_flags |= 1;
    if ((int)event_grp23.b.menu_event_flags & 0xff) {
        craft_op_answer_flags.b.craft_op_status_flags &= 0xfe;
        if (craft_menu_state == 9) {
            if ((int)event_grp23.b.menu_event_flags & 0xe0)
                menu_state_reset(7);
            return 0;
        }
        if (craft_menu_state == 0x0c) fn = (int (*)(int, int))menu_list_event;
        else if (craft_menu_state == 0x0d) fn = (int (*)(int, int))menu_maint_group_event;
        else fn = 0;
        if (fn) {
            ev = (int)event_grp23.b.menu_event_flags & 0xff;
            fn(3, ev);
        }
    }
    if (event_grp23.b.queue_events & 1) {
        if (craft_display_copy == craft_display_src) {
            switch (craft_menu_state) {
            case 0x0e:
                task11_reinit_status(0);
                return 0;
            case 0x0f:
            case 0x11:
                menu_node_opcode_number(2, 2);
                break;
            case 0x0c:
            case 0x10:
                menu_list_event(2, 2);
                break;
            case 0x0d:
                menu_maint_group_event(2, 2);
                break;
            case 0x14:
                rst_trap_common(6);
                break;
            }
        }
    }
    if (event_grp23.b.queue_events & 6) {
        if (craft_menu_state == 0) {
            craft_display_index = 0;
        } else {
            task11_reinit_status(0);
            if (hw_input_sense(0)) {
                if (menu_prev_state == 2 || menu_prev_state == 3)
                    craft_menu_state = 8;
            }
        }
    }
    return 0;
}

void key_event_disp_by_code(uint8_t code)
{
    if (ui_dial_flag1_test()) {
        if (config_image.sig2 == 0x1f2e) {
            if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) return;
        }
    }
    if (!(ring_flags.b.lo & 0x10)) return;
    if (!(craft_op_answer_flags.b.craft_op_status_flags & 0x10)) {
        if (code > 0x62) return;
    }
    if (code == 0x60) {
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x18) {
            ncc_dla_state_flags.b.craft_call_mode_flags &= 0xe7;
            if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)
                stat_flags_update_by_op(0, 0);
        }
    }
    if (code == 0x62)
        vfd_ctrl_cmd(0x14, 0);
    switch (craft_menu_state) {
    case 8:
        if (code != 0x5a) break;
    case 0:
        menu_access_code_key(code);
        break;
    case 14:
        break;
    case 1:
    case 2:
    case 3:
        menu_pin_entry_key(code);
        break;
    case 5:
        if (code != 0x36 && code != 0x38) break;
        task11_reinit_status(0);
        break;
    case 4:
    case 17:
        menu_node_opcode_number(1, code);
        break;
    case 6:
    case 7:
        menu_home_key(code);
        break;
    case 12:
    case 16:
        menu_list_event(1, code);
        break;
    case 13:
        menu_maint_group_event(1, code);
        break;
    }
}

void dispatch_9032_if_c033_bit4(uint8_t a, uint8_t b)
{
    if (!(ring_flags.b.lo & 0x10)) return;
    if (!(craft_op_answer_flags.b.craft_op_status_flags & 8)) return;
    switch (craft_menu_state) {
    case 0x0c:
    case 0x10:
        menu_list_event(4, b);
        break;
    case 0x0d:
        menu_maint_group_event(4, b);
        break;
    }
}

void menu_access_code_key(uint8_t key)
{
    switch (key) {
    case 0x5a:
        if (!(ncc_dla_state_flags.b.craft_call_mode_flags & 0x20))
            service_msg_language_cycle();
        return;
    case 0x34:
        key = 0x20;
    case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a:
    case 0x2c: case 0x2e: case 0x30: case 0x32:
        task_set_flags(TASK_MENU, 2, 0x4b0);
        nibble_array_put_next(access_digit_buf, &craft_display_index, (uint8_t)(key + 0xe0) >> 1);
        if (craft_display_index == 7) {
            nibble_array_put_next(access_digit_buf, &craft_display_index, 0x0e);
            if (!memcmp(access_digit_buf, access_code_stored, 4)) {
                task11_clear_lo4_flags(0x0f);
                menu_state_reset(1);
            }
            break;
        }
        return;
    }
    craft_display_index = 0;
}

void menu_pin_entry_key(uint8_t key)
{
    uint8_t t = 0;

    task11_status_timer_arm();
    switch (key) {
    case 0x34:
        key = 0x20;
    case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a:
    case 0x2c: case 0x2e: case 0x30: case 0x32:
        if (craft_display_index == 5) break;
        key = (uint8_t)(key + 0xe0) >> 1;
        nibble_array_put_next(menu_pin_nibbles, &craft_display_index, key);
        if (craft_menu_state == 1)
            vfd_put_char(key + 0x30);
        return;
    case 0x36:
        if (craft_display_index != 5) break;
        nibble_array_put_next(menu_pin_nibbles, &craft_display_index, 0x0e);
        task_clear_flags(TASK_MENU, 3);
        craft_op_answer_flags.b.lo &= 0xfb;
        key = (uint16_t)menu_pin_nibbles[0] >> 4;
        if (key < 4) {
            if (!(svc_terminal_status & 0x80) && !hw_input_sense(0)) {
                craft_menu_state = 4;
                craft_op_answer_flags.b.lo |= 1;
                task_clear_flags(TASK_MENU, 2);
                menu_node_opcode_number(0, 0);
            } else {
                t = 1;
            }
        } else if (key < 8) {
            menu_state_reset(7);
        } else {
            t = 1;
        }
        if (!t) return;
        if (craft_menu_state != 1) break;
        task11_post_state_arm_tmo(0x137, 0x0e);
        return;
    case 0x5a:
        if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20) return;
        config_sel_tbl_index = 1 - config_sel_tbl_index;
        if (craft_menu_state != 1) {
            if (craft_menu_state != 2) return;
            service_msg_language_cycle();
            config_sel_tbl_index = ui_language;
            return;
        }
    case 0x58:
        if (craft_menu_state == 1) {
            menu_state_reset(craft_menu_state);
            return;
        }
    case 0x38:
        craft_menu_state = 0;
        break;
    }
    if (craft_menu_state != 1) {
        task11_reinit_status(0);
        if (hw_input_sense(0))
            craft_menu_state = 8;
    }
}

uint8_t menu_node_opcode_number(uint8_t op, uint8_t key)
{
    task11_status_timer_arm();
    if (op == 1 && craft_op_step == 0x0f) return 0;
    switch (key) {
    case 0x34:
        key = 0x20;
    case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a:
    case 0x2c: case 0x2e: case 0x30: case 0x32:
        if (craft_display_index == 3) return 0;
        if (craft_menu_state == 0x11) call_state_reset_post_103();
        key = (uint8_t)(key + 0xe0) >> 1;
        craft_op_out_of_service_msg = craft_op_out_of_service_msg * 10 + key;
        vfd_put_char(key + 0x30);
        craft_display_index = craft_display_index + 1;
        return 0;
    case 0x38:
        if (craft_display_index == 0) break;
    case 0x36:
        if (craft_display_index == 0) return 0;
        if (craft_op_out_of_service_msg >= 0x384) {
            if (!(craft_op_answer_flags.b.lo & 2)) {
                task11_post_state_arm_tmo(0x104, 0x11);
                craft_display_index = 0;
                return 0;
            }
        }
        if (ncc_maint_queue_scan(craft_op_out_of_service_msg)) {
            task11_post_state_arm_tmo(0x105, 0);
            craft_op_step = 0x0f;
            if (!(craft_op_answer_flags.b.lo & 2)) craft_menu_state = 0x0f;
            return 0;
        }
        if (key == 0x38) break;
    case 0x5a:
        if (key == 0x5a) config_sel_tbl_index = 1 - config_sel_tbl_index;
    case 0:
    case 0x58:
        call_state_reset_post_103();
        return 0;
    case 2:
        if (craft_op_step == 0x0f) break;
        call_state_reset_post_103();
        return 0;
    default:
        return 0;
    }
    if (!(craft_op_answer_flags.b.lo & 2))
        task11_reinit_status(0);
    return 1;
}

void call_state_reset_post_103(void)
{
    if (craft_menu_state == 0x11) craft_menu_state = menu_prev_state;
    craft_op_step = 0;
    call_state_post(0x103);
    vfd_set_cursor(0x11);
    craft_op_out_of_service_msg = 0;
    craft_display_index = 0;
}

int menu_gate_maint_list(void)
{
    uint8_t t;

    craft_op_answer_flags.b.craft_op_status_flags |= 2;
    t = svc_terminal_status;
    maint_state_regs_setup(0);
    if (!(t & 0x80)) return 0;
    task11_post_state_arm_tmo(0x138, 0x14);
    return 1;
}

void menu_home_key_alt(uint8_t key)
{
    task11_status_timer_arm();
    menu_node_fn = 0;
    switch (key) {
    case 0x36:
        if (craft_menu_state == 6) break;
        if (menu_gate_maint_list()) break;
        menu_cur = 0;
        menu_list_event(1, 0x36);
        break;
    case 0x5a:
        config_sel_tbl_index = 1 - config_sel_tbl_index;
        call_state_post(craft_display_src);
        break;
    case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a: case 0x2c:
    case 0x2e: case 0x30: case 0x32: case 0x34:
        break;
    }
}

void menu_home_key(uint8_t key)
{
    task11_status_timer_arm();
    menu_node_fn = 0;
    switch (key) {
    case 0x24: case 0x26: case 0x28: case 0x2a: case 0x2c:
    case 0x2e: case 0x30: case 0x32:
        if (craft_menu_state == 6) break;
        if (menu_gate_maint_list()) break;
        menu_list_event(0, 0);
        menu_list_event(1, key);
        break;
    case 0x36:
        if (craft_menu_state == 6) break;
        if (menu_gate_maint_list()) break;
        menu_cur = 0;
        menu_list_event(1, 0x36);
        break;
    case 0x38:
        if (menu_gate_maint_list()) break;
        ncc_provision_flags |= 1;
        menu_maint_group_event(0, 0);
        break;
    case 0x5a:
        config_sel_tbl_index = 1 - config_sel_tbl_index;
        call_state_post(craft_display_src);
        break;
    case 0x22: case 0x34:
        break;
    }
}

void menu_maint_group_event(uint8_t op, uint8_t key)
{
    if (op != 2 || !(craft_op_answer_flags.b.craft_op_status_flags & 0x20))
        task11_status_timer_arm();
    craft_op_answer_flags.b.craft_op_status_flags &= 0xdf;
    if (op == 0) {
        term_aux_word_8679 = 0;
        task_signal(TASK_CFG_WRITE, 0x0800);
        craft_menu_state = 0x0d;
        menu_node_p = (menu_node_ent *)((uint16_t)menu_state_tab + 0xfffc);
        periph_txq_put_char(0x3d);
        provision_tables_load_all();
        menu_gate_cfg_block_cmd = 2;
        crc16_table_calc(0x48, &menu_gate_crc_in_a, (uint16_t *)&menu_gate_crc_in_b);
        task_signal(TASK_CFG_WRITE, 0x18);
        periph_txq_put_char(0x34);
        periph_phase_request_push(0x0b);
    }
    for (;;) {
        if (op == 0) {
            if (++menu_node_p == menu_state_tab_end) break;
            menu_node_fn = menu_node_p->fn;
            if (menu_node_p->msg)
                call_state_post(menu_node_p->msg);
            craft_op_step = 1;
        }
        if (!menu_node_fn(op, key)) break;
        op = key = 0;
    }
}

void menu_list_event(uint8_t ev, uint8_t key)
{
    menu_ent *q;

    menu_prev_state = craft_menu_state;
    craft_menu_state = 0x0c;
    if (!(craft_op_answer_flags.b.lo & 0x80)) {
        craft_op_answer_flags.b.lo |= 0x80;
        dtmf_sess_event_flags_hdlr(4);
    }
    if (ev != 2 || !(craft_op_answer_flags.b.craft_op_status_flags & 0x20))
        task11_status_timer_arm();
    craft_op_answer_flags.b.craft_op_status_flags &= 0xdf;
    if (menu_node_fn) {
        if (!menu_node_fn(ev, key)) return;
        menu_node_fn = 0;
        ev = 1;
        key = 0x58;
    }
    switch (key) {
    case 0:
        menu_cur = menu_item_tab;
        menu_cur_prev = 0;
        break;
    case 0x22:
        if (craft_display_index != 0) return;
        if (menu_prev_state != 0x10) {
            menu_node_fn = menu_cur->handler;
            if (menu_cur->msg_b)
                call_state_post(menu_cur->msg_b);
            craft_op_step = 1;
            if (!menu_node_fn(0, 0)) return;
        }
        call_state_post(menu_cur->msg_a);
        break;
    case 0x24: case 0x26: case 0x28: case 0x2a: case 0x2c:
    case 0x2e: case 0x30: case 0x32:
        key = (uint8_t)(key + 0xe0) >> 1;
        menu_list_key_entry = menu_list_key_entry * 10 + key;
        if (++craft_display_index == 1) {
            call_state_post(0x108);
            vfd_set_cursor(0x11);
        }
        vfd_put_char(key + 0x30);
        if (craft_display_index != 3) return;
        for (q = menu_item_tab; q < menu_item_tab_end; q++) {
            if (q->id == menu_list_key_entry) {
                if (!menu_cur->flags) menu_cur_prev = menu_cur;
                menu_cur = q;
                q = 0;
                call_state_post(menu_cur->msg_a);
                break;
            }
        }
        if (q != 0)
            task11_post_state_arm_tmo(0x109, 0x10);
        break;
    case 0x54:
        if (menu_cur == 0) break;
        if (menu_cur->flags) return;
        if (menu_cur == menu_item_tab) return;
        menu_cur--;
        call_state_post(menu_cur->msg_a);
        break;
    case 0x36:
    case 0x56:
        if (menu_cur)
            menu_cur++;
        else
            menu_cur = menu_item_tab;
        if (menu_cur->flags)
            menu_cur = menu_item_tab;
    case 0x5a:
        if (key == 0x5a) {
            if (menu_cur == 0) break;
            config_sel_tbl_index = 1 - config_sel_tbl_index;
        }
    case 2:
    case 0x58:
        call_state_post(menu_cur->msg_a);
        break;
    case 0x38:
        if (menu_cur == 0) return;
        if (!menu_cur->flags) return;
        if (menu_cur_prev != 0 && !menu_cur_prev->flags) {
            menu_cur = menu_cur_prev;
            call_state_post(menu_cur->msg_a);
        } else {
            craft_menu_state = 7;
            call_state_post(0x106);
        }
        break;
    default:
        return;
    }
    menu_list_key_entry = 0;
    craft_display_index = 0;
}

void menu_state_reset(uint8_t mode)
{
    craft_display_index = 0;
    craft_display_copy = 0;
    craft_display_src = 0xff;
    if (mode == 0) {
        craft_op_answer_flags.w &= 2;
        config_sel_tbl_index = 0;
        craft_display_index = 0;
        return;
    }
    if (((int16_t)ui_menu_timeout_b_ticks) < 0xbb8)
        craft_task11_flag_arg = 0xbb8;
    else
        craft_task11_flag_arg = ((int16_t)ui_menu_timeout_b_ticks);
    menu_timeout_save = ui_menu_timeout_ticks;
    craft_op_step = 0;
    menu_cur = 0;
    menu_node_fn = 0;
    craft_op_answer_flags.b.lo &= 0xfb;
    craft_op_answer_flags.b.craft_op_status_flags &= 0xe6;
    if (mode != 2)
        ui_cardslot_flags.b.lo |= 8;
    if (ncc_dla_state_flags.b.craft_call_mode_flags & 0x20)
        config_sel_tbl_index = ui_language;
    if (ui_cardslot_flags.b.lo & 8) {
        context_push(TASK_TERMINAL_STATUS, 0x40, 0);
        ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
    }
    if (!((int)craft_op_answer_flags.b.craft_op_status_flags & 0x80)) {
        dtmf_sess_event_flags_hdlr(9);
        craft_op_answer_flags.b.craft_op_status_flags = (int)craft_op_answer_flags.b.craft_op_status_flags | 0x80;
        craft_op_answer_flags.w &= 0xfd2f;
    }
    menu_prev_state = craft_menu_state;
    craft_menu_state = mode;
    switch (craft_menu_state) {
    case 1:
        call_state_post(0x100);
        vfd_set_cursor(0x0f);
        craft_op_answer_flags.b.lo |= 4;
        task11_clear_lo4_flags(6);
        break;
    case 2:
    case 3:
        if (menu_prev_state == 2) break;
        if (menu_prev_state == 3) break;
        task_set_flags(TASK_MENU, 3, craft_task11_flag_arg);
        craft_op_answer_flags.b.lo |= 4;
        break;
    case 7:
        craft_op_answer_flags.b.lo |= 2;
        task11_clear_lo4_flags(6);
        if (!hw_input_sense(0)) {
            call_state_post(0x101);
            craft_menu_state = 5;
            if (boot_ev_latched_flags_ee5f & 1) break;
            craft_op_answer_flags.b.lo |= 0x40;
            break;
        }
        craft_op_answer_flags.b.lo |= 8;
        if (dla_handoff_status == 2 || (stream_guard && !dla_handoff_try_complete(7))) {
            call_state_post(0x102);
            craft_menu_state = 9;
            craft_op_answer_flags.b.craft_op_status_flags |= 1;
            task11_clear_lo4_flags(0x0f);
            return;
        }
        task_clear_flags4_locked(TASK_MENU, 0xe000);
        if ((svc_terminal_status & 0x80) || (!(input_status_ee48 & 0x20) && config_image.sig2 == 0x1f2e)) {
            call_state_post(0x106);
        } else {
            call_state_post(0x107);
            craft_menu_state = 6;
        }
        break;
    }
    task11_status_timer_arm();
}

void task11_reinit_status(uint8_t arg)
{
    uint16_t alerts;

    menu_prev_state = craft_menu_state;
    task11_clear_lo4_flags(0x0f);
    cur_tcb_clear_all_flags6(TASK_MENU);
    tcb_clear_bits_ix9_by_id(TASK_MENU, 8);
    task_evt_clear_locked(TASK_MENU);
    ncc_dla_state_flags.b.craft_call_mode_flags |= 0x40;
    ncc_dla_state_flags.b.craft_call_mode_flags &= 0xfe;
    craft_display_index = 0;
    craft_menu_state = 0;
    craft_op_step = 0;
    periph_fault_debounced_bits = 0;
    if (ncc_dla_state_flags.b.craft_call_mode_flags & 4)
        craft_op_cleanup_task_11();
    if (ui_cardslot_flags.b.lo & 8) {
        ui_language = ui_screen_cfg_flags & 1;
        if ((craft_op_answer_flags.b.lo & 0x1a) == 0x0a) ncc_maint_queue_scan(0x3e4);
        if (craft_op_answer_flags.b.craft_op_status_flags & 0x02) maint_state_regs_setup(1);
        ui_cardslot_flags.b.lo &= 0xf7;
        alerts = 0;
        if (ncc_queue_pending((struct ncc_queue_desc *)ncc_alarm_queue.raw, 0)) alerts |= 0x0800;
        if (ncc_queue_pending((struct ncc_queue_desc *)ncc_maint_queue.raw, 0)) alerts |= 0x0040;
        if (ncc_call_req_pend) alerts |= 0x8000;
        if (term_fault_word_b.b.lo & 3) { alerts |= 0x1000; craft_status_flags_8c6c |= 8; }
        if (config_image.sig2 == 0x1f2e) {
            if (alerts != 0)
                task_signal(TASK_DLA, alerts);
        }
        if (craft_op_answer_flags.b.lo & 0x40) boot_ev_reported_flags_ee54 |= 1;
        if (arg == 0) {
            if (menu_prev_state == 3 && hw_input_sense(0) && !(boot_ev_latched_flags_ee5f & 1))
                event_flag_set_counted(0x198, 0);
            else
                stat_flags_update_by_op(0, 0);
        }
        craft_op_answer_flags.w = 0;
    }
}

void line_event_menu_notify(uint8_t flag)
{
    if (flag == 0) {
        if (craft_menu_state == 8) craft_menu_state = 0;
    }
    task_signal(TASK_CALL_INPUT_FLAGS, 4);
    if (card_async_timeout_c > 0 && flag != 0) {
        task_clear_flags_lo4_all(TASK_CARD_ASYNC_SESS);
        portc3_release_signal_task();
    }
    if (ui_cardslot_flags.b.lo & 8) {
        if (flag != 0) {
            if (craft_menu_state == 5) {
                craft_op_answer_flags.b.lo |= 8;
                menu_state_reset(7);
            }
            if (craft_op_answer_flags.b.lo & 2) return;
            if (craft_menu_state == 3) return;
            if (craft_menu_state == 1 && config_image.sig2 != 0x1f2e) return;
        }
        task11_reinit_status(1);
    }
    if (flag != 0) {
        if (craft_menu_state != 8)
            menu_state_reset(2);
    } else {
        if (craft_menu_state == 2)
            task11_reinit_status(1);
    }
    craft_display_index = 0;
}

void task11_status_timer_arm(void)
{
    if (craft_op_answer_flags.b.craft_op_status_flags & 1) return;
    if (craft_op_answer_flags.b.lo & 2) {
        if (craft_op_answer_flags.b.lo & 8)
            timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_default, 0, 0);
        else
            timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_mid, 0, 0);
    } else if (craft_op_answer_flags.b.lo & 1) {
        timer_slot_start(TASK_MENU, 2, TREQ_ABSOLUTE | TREQ_RTC_RELATIVE, menu_tmo_short, 0, 0);
    } else {
        task_set_flags(TASK_MENU, 2, craft_task11_flag_arg);
    }
}

void task11_clear_lo4_flags(uint8_t mask)
{
    task_clear_flags_lo4(TASK_MENU, mask);
    timer_cancel(TASK_MENU, 2, 0xc000);
}

void maint_state_regs_setup(uint8_t flag)
{
    uint8_t r;
    io_shadow_update(0, 0x7f, 0);
    io_shadow_update(1, 0x1e, 0);
    r = 0;
    if (!(svc_terminal_status & 0x80)) {
        cdr_list_ring.f.err = 1;
        ncc_queue_rebuild_pointers((struct ncc_queue_desc *)cdr_list_ring.raw);
        if (cdr_list_ring.f.stored.u == cdr_list_ring.f.capacity.u) r = 0x10;
    }
    if (flag) r |= 0x20;
    io_shadow_update(2, (uint8_t)~r, 0);
    io_shadow_update(3, 0x82, 0);
    io_shadow_update(4, 0xff, 0);
    svc_terminal_status &= 0x1f;
    if (!flag) {
        craft_install_done_flag = 0;
        term_fault_word_b.w &= 0x0603;
        term_fault_word_a.w &= 0x0101;
    } else {
        term_fault_word_b.w &= 0x0f03;
        term_fault_word_a.w &= 0x0303;
    }
}

void task11_post_state_arm_tmo(int msg, int arg)
{
    if (msg != 0) {
        craft_display_copy = msg;
        call_state_post(msg);
    }
    task_set_flags(TASK_MENU, 1, menu_timeout_save);
    if ((uint8_t)arg != 0) {
        menu_prev_state = craft_menu_state;
        craft_menu_state = arg;
    }
}

void call_state_post(uint16_t msg)
{
    craft_display_src = msg;
    ui_state_set(msg);
}

uint8_t ncc_maint_queue_scan(uint16_t id)
{
    l0c_qrec *fr;
    l0c_qrec *p;

    if ((fr = (l0c_qrec *)ncc_queue_find_free_slot((struct ncc_queue_desc *)ncc_maint_queue.raw)) == 0) {
        if (id < 0x384) return 1;
        ncc_queue_rebuild_pointers((struct ncc_queue_desc *)ncc_maint_queue.raw);
        for (p = (l0c_qrec *)ncc_maint_queue.f.base; p < (l0c_qrec *)ncc_maint_queue.f.end; p = (l0c_qrec *)(ncc_maint_queue.f.stride + (uint16_t)p)) {
            if (p->tag == 0 || (p->tag == 0x80 && W4(p) < 0x384)) {
                fr = p;
                break;
            }
            if (p->tag == 0x80 && W4(p) < id) {
                if (fr == 0 || W4(fr) > W4(p))
                    fr = p;
            }
        }
        if (fr == 0) return 1;
        ncc_maint_queue.f.err = 1;
        fr->tag = 0;
        ncc_maint_queue.f.unacked--;
        ncc_maint_queue.f.free_slots--;
    }
    craft_op_answer_flags.b.lo |= 0x10;
    W4(fr) = id;
    memcpy(((uint8_t *)fr + 1 + 1 + 1 + 1 + 1 + 1), menu_pin_nibbles, 3);
    ncc_queue_slot_finalize((struct ncc_queue_desc *)ncc_maint_queue.raw, (struct ncc_qslot *)fr, 0);
    ncc_queue_rebuild_pointers((struct ncc_queue_desc *)ncc_maint_queue.raw);
    return 0;
}
