/* CRFCMD.C -- Craft op checks (two coin-unit step machines) and the value compare they share (MTR1 PBAXS05, window 4 7619h-7EE9h).
 * 3 C function(s).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "CFGTYPE.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "CRFCMD.H"
#include "CRFOPS.H"
#include "PERLINK.H"
#include "SWPCTL.H"
#include "SWPSTATE.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "VFDDRV.H"
#include "CRFMENU.H"
/* prototypes from KIPC.H, which this module does not include (it declares one of
   their functions with the shape its ROM code was compiled against) */
extern void tcb_or_flags4_by_id_locked(uint16_t a, uint16_t b);   /* hand asm, RESIDENT/KIPC.ASM */


/* ---- functions this module calls ---- */
extern void tcb_clear_bits_ix9_by_id(uint16_t a, uint16_t b);
extern void task_set_flags(uint8_t task, uint16_t val, uint16_t deadline);

/* ---- functions defined in this module ---- */
uint8_t craft_op_check_coin_unit_b(uint8_t a, uint8_t b);
uint8_t craft_op_check_coin_unit(uint8_t a, uint8_t b);
uint8_t craft_value_cmp_code_62_63(uint8_t a, uint8_t b);

uint8_t craft_op_check_coin_unit_b(uint8_t a, uint8_t b)
{
    uint8_t r;

    switch (a) {
    case 3:
        if (!(b & 1))
            return 0;
        break;
    case 1:
        if (b == 0x36)
            break;
        if (b == 0x38 && craft_menu_state != 0x0d)
            break;
    case 2:
        return 0;
    }
    switch (craft_op_step) {
    case 6:
    case 9:
    case 12:
    case 13:
        if (a == 3) {
            craft_cardreader_check_flag |= 1;
            craft_op_answer_flags.b.craft_op_status_flags &= 0xf7;
        } else if (a == 1) {
            if (craft_cardreader_check_flag == 0)
                vfd_clear_screen();
            if (b == 0x36)
                craft_cardreader_check_flag |= 2;
            if (b == 0x38)
                craft_cardreader_check_flag |= 4;
        }
        if (craft_cardreader_check_flag == 5)
            return 1;
        if (craft_cardreader_check_flag != 3)
            return 0;
        if (craft_op_step == 0x0d)
            return 1;
    case 3:
        if (craft_op_step == 3) {
            if (a != 1)
                return 0;
            craft_op_answer_flags.b.craft_op_status_flags &= 0xf7;
            if (b == 0x38)
                return 1;
            if (b != 0x36)
                return 0;
        }
    case 1:
        if (install_mode_cur == 1)
            return 1;
        vfd_clear_screen();
        craft_op_answer_flags.b.craft_op_status_flags |= 8;
        periph_cmd_arg_dispatch(0x67);
        task_set_flags(TASK_MENU, 4, 0x64);
        craft_op_step = 2;
        break;
    case 2:
        if (a == 4 && b == 0x41) {
            periph_phase_request_push(6);
            task_set_flags(TASK_MENU, 4, 0x64);
            craft_op_step = 4;
            break;
        }
        if (a == 4 && b == 0x45) {
            craft_digit_entry_prompt(0, 0, 2, 0x66, 1);
            craft_op_step = 3;
            break;
        }
        if (a == 4 || a == 3) {
            craft_digit_entry_prompt(0, 0, 2, 0x61, 1);
            craft_op_step = 3;
            break;
        }
        break;
    case 4:
    case 7:
        call_state_post(0x134);
        task_set_flags(TASK_MENU, 4, 0x3e8);
        craft_op_step++;
        break;
    case 5:
    case 8:
        if (a == 1)
            return 0;
        if (a == 3)
            r = 0x65;
        else if ((r = craft_value_cmp_code_62_63(b, 0x68)) != 0)
            if ((r = craft_value_cmp_code_62_63(b, 0x69)) != 0)
                r = craft_value_cmp_code_62_63(b, 0xff);
        if (r == 0x69)
            break;
        if (r == 0) {
            craft_op_step += 2;
            vfd_clear_screen();
            task_set_flags(TASK_MENU, 4, 0x64);
            break;
        }
        craft_digit_entry_prompt(0, 0, 2, r, 1);
        periph_phase_request_push(3);
        task_set_flags(TASK_MENU, 4, 0x190);
        craft_op_step++;
        craft_cardreader_check_flag = 0;
        break;
    case 10:
        call_state_post(0x135);
        task_set_flags(TASK_MENU, 4, 0x3e8);
        craft_op_step++;
        break;
    case 11:
        if (a == 1)
            return 0;
        if (a == 3)
            r = 0x65;
        else
            r = craft_value_cmp_code_62_63(b, 0xff);
        if (r == 0x69)
            break;
        periph_phase_request_push(3);
        task_set_flags(TASK_MENU, 4, 0x190);
        if (r == 0)
            craft_op_step += 2;
        else
            craft_op_step++;
        craft_digit_entry_prompt(0, 0, 2, r, craft_op_step == 0x0c);
        craft_cardreader_check_flag = 0;
        break;
    }
    return 0;
}

uint8_t craft_op_check_coin_unit(uint8_t a, uint8_t b)
{
    uint8_t r;

    switch (a) {
    case 3:
        if (!(b & 1))
            return 0;
        break;
    case 1:
        if (b == 0x36)
            break;
        if (b == 0x38 && craft_menu_state != 0x0d)
            break;
    case 2:
        return 0;
    }
    switch (craft_op_step) {
    case 1:
        if (install_mode_cur == 1)
            return 1;
        vfd_clear_screen();
        craft_op_answer_flags.b.craft_op_status_flags |= 8;
        periph_cmd_arg_dispatch(0x67);
        task_set_flags(TASK_MENU, 4, 0x64);
        craft_op_step = 2;
        break;
    case 2:
        if (a == 4 && (b == 0x41 || b == 0x44 || b == 0x49)) {
            periph_cmd_arg_dispatch(0x6c);
            task_set_flags(TASK_MENU, 4, 0x12c);
            craft_op_step = 4;
            break;
        }
        if (a == 4 && b == 0x45) {
            periph_cmd_arg_dispatch(0x6b);
            craft_digit_entry_prompt(0, 0, 2, 0x66, 1);
            craft_op_step = 3;
            break;
        }
        if (a == 4 || a == 3) {
            craft_digit_entry_prompt(0, 0, 2, 0x61, 1);
            craft_op_step = 3;
            break;
        }
        break;
    case 3:
        if (a != 1)
            return 0;
        craft_op_answer_flags.b.craft_op_status_flags &= 0xf7;
        if (b == 0x38)
            return 1;
        if (b != 0x36)
            break;
        craft_op_step = 1;
        return craft_op_check_coin_unit(0, 0);
    case 4:
        if (a == 3) {
            periph_cmd_arg_dispatch(0x6b);
            task_set_flags(TASK_MENU, 4, 0x19);
            craft_op_step = 6;
            break;
        }
        if (a == 4)
            craft_op_step = 5;
        break;
    case 6:
        if (a == 3) {
            periph_cmd_arg_dispatch(0x67);
            task_set_flags(TASK_MENU, 4, 0x64);
            craft_op_step = 7;
            break;
        }
        if (a == 4)
            craft_op_step = 5;
        break;
    case 5:
        if (a == 3) {
            craft_digit_entry_prompt(0, 0, 2, 0x61, 1);
            craft_op_step = 3;
        }
        break;
    case 7:
        if (a == 4 && b == 0x41) {
            periph_phase_request_push(6);
            call_state_post(0x134);
            task_set_flags(TASK_MENU, 4, 0x3e8);
            craft_op_step = 9;
            break;
        }
        if (a == 4 || a == 3) {
            craft_digit_entry_prompt(0, 0, 2, 0x61, 1);
            craft_op_step = 3;
            break;
        }
        break;
    case 9:
    case 10:
        if (a == 1)
            return 0;
        if (a == 3)
            r = 0x65;
        else {
            if (!craft_value_cmp_code_62_63(b, 0x68))
                break;
            if (!craft_value_cmp_code_62_63(b, 0x69))
                break;
            r = craft_value_cmp_code_62_63(b, 0xff);
        }
        if (r == 0x69)
            break;
        if (r == 0) {
            vfd_clear_screen();
            task_set_flags(TASK_MENU, 4, 0x44c);
            if (craft_op_step == 9) {
                ui_state_post_notify(0x134, 0, 0x64);
                craft_op_step = 0x0a;
                break;
            }
            ui_state_post_notify(0x135, 0, 0x64);
            craft_op_step = 0x0b;
            break;
        }
        craft_digit_entry_prompt(0, 0, 2, r, 1);
        periph_phase_request_push(3);
        task_set_flags(TASK_MENU, 4, 0x190);
        tcb_or_flags4_by_id_locked(TASK_MENU, 8);
        craft_op_step = 8;
        break;
    case 11:
        if (a == 1)
            return 0;
        if (a == 3)
            r = 0x65;
        else
            r = craft_value_cmp_code_62_63(b, 0xff);
        if (r == 0x69)
            break;
        if (r == 0) {
            vfd_clear_screen();
            craft_op_answer_flags.b.craft_op_status_flags &= 0xf7;
            periph_phase_request_push(0x0b);
            craft_op_step = 0x0c;
        } else {
            tcb_or_flags4_by_id_locked(TASK_MENU, 8);
            craft_op_step = 8;
        }
        craft_digit_entry_prompt(0, 0, 2, r, craft_op_step == 8);
        periph_phase_request_push(3);
        task_set_flags(TASK_MENU, 4, 0x190);
        break;
    case 8:
        if (a == 1) {
            craft_op_answer_flags.b.craft_op_status_flags &= 0xf7;
            vfd_clear_screen();
            if (b == 0x38) {
                tcb_clear_bits_ix9_by_id(TASK_MENU, 8);
                craft_op_step = 0x0c;
                return 0;
            }
            if (b == 0x36) {
                tcb_clear_bits_ix9_by_id(TASK_MENU, 8);
                return 0;
            }
        }
        if (a == 3) {
            craft_op_answer_flags.b.craft_op_status_flags |= 8;
            periph_cmd_arg_dispatch(0x67);
            task_set_flags(TASK_MENU, 4, 0x64);
            craft_op_step = 7;
            break;
        }
        break;
    case 12:
        if (a == 3)
            return 1;
        break;
    }
    return 0;
}

uint8_t craft_value_cmp_code_62_63(uint8_t a, uint8_t b)
{
    if (a == 0x30) return 0x63;
    if (a >= 0 && a <= 0x0f) {
        if (b == 0xff) return 0;
        if (a == b) return 0;
        return 0x62;
    }
    if (a == 0x68) return 0;
    if (a == 0x69) return 0;
    if (a == 0x44) return 0x68;
    if (a == 0x49) return 0x67;
    if (a == 0x4a) return 0x67;
    if (a == 0x47) return 0x64;
    return 0x69;
}
