/* CRFOPS.C -- Craft op steps: digit entry, number write/show, co-line / answer / display / dialpad checks, run, brightness,
 * out-of-service, install complete, memory check, debug output (MTR1 PBAXS05, window 13 5000h-67ACh).
 * 23 C function(s).
 *
 * 2.11 counterpart: CRFOPS.C.  MTR1 differences, function by function:
 *  - craft_digit_entry_handler has no output-pointer argument and no key-handling case (ev 0/1 share one body, digit 0x36 -> 1).
 *  - the three step machines (co_line / answer_detection / display) switch on craft_op_step first and test op inside;
 *    there is no "case 0" start-up arm (the caller sets the step).
 *  - install_wizard_digit_entry (2.11: emit_digit_char_dash_fmt + install_wizard_digit_entry) is one function with the
 *    digit emit inlined; it takes six arguments (no out pointer) and has no timer re-arm.
 *  - the number writers end with task_signal(TASK_CFG_WRITE, mask) instead of config_block_rw; no amp number routines;
 *    ncc_number_show / string_show take only (op, key) and use the MTR1 number buffers.
 *  - nibble_concat_pack (5E33h) is a function of this module (2.11: nibble_append_bounded, in DIGPACK).
 *  - run_shared is one step function (5EE5h) with a variant flag, entered through two thin wrappers.
 *  - no craft_op_fw_version.
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_craft_digit_entry_handler
	.public	_craft_digit_entry_prompt
	.public	_craft_op_check_co_line
	.public	_craft_op_answer_detection
	.public	_craft_op_check_display
	.public	_craft_op_check_dialpad
	.public	_craft_serial_number_write
	.public	_craft_op_run_shared
	.public	_craft_op_run_shared_b
	.public	_craft_op_vfd_brightness
	.public	_craft_op_out_of_service
	.public	_craft_install_complete
	.public	_craft_op_check_memory
	.public	_craft_op_output_debug
	.public	_craft_ncc_number_show
	.public	_craft_ncc_number_write
	.public	_craft_string_write
	.public	_craft_string_show
	.public	_craft_tel_number_write
	.public	_craft_tel_number_show
#endasm

#include "TYPES.H"

/* declarations this module makes itself, in the order its ROM far-call table fixes; shapes are those its
   code was compiled against (SC180 emits externs in reverse order of first declaration -- do not reorder) */
extern void dla_handoff_try_complete();   /* K&R, void: the ROM restores hl after the call (pop hl), so this module was compiled against a void declaration; the definition (DLAHAND.C) returns uint16_t -- booked in ALIASES.TXT */
extern void display_text_line_from_tbl();

#include "TIMERREQ.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "NCCRECS.H"
#include "NCCQDESC.H"
#include "CFGTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "HW.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "EVTFLAG.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "VFDDRV.H"
#include "CRAFT.H"
#include "ERRCTR.H"
#include "PERTXQ.H"
#include "RATMSG.H"
#include "CRFMENU.H"
#include "HWP40B3.H"
#include "CDRSUM.H"
#include "NCCSESS.H"
#include "DIGPACK.H"
#include "NIBPACK.H"
#include "SIONCC1.H"
/* prototypes from CFGEEP.H, CRFMENU.H, DIGPACK.H, HWBOOT.H, KIPC.H, ERRCTR.H, CDRSUM.H, NCCSESS.H, which this module does not
   include (it declares them with the shape its ROM code was compiled against) */
extern uint8_t hw_input_sense(uint8_t sel);

#include <STRING.H>   /* memcpy, memset, strlen, strncat: library calls */

/* ---- cells and functions of other modules ---- */
extern void task_clear_flags4_locked(int a, int b);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flag40(uint8_t task);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_signal(uint8_t task, uint16_t mask);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags(uint8_t task, uint16_t val, uint16_t deadline);
extern void context_push(uint16_t a, uint16_t b, uint16_t c);
extern uint8_t get_install_mode(void);
extern void nibble_array_put_next(uint8_t *, uint8_t *, uint8_t);


/* ---- functions defined in this module ---- */
uint8_t craft_digit_entry_handler(uint8_t ev, uint8_t digit, uint8_t n, int mode, uint16_t p);
void craft_digit_entry_prompt(uint8_t a, uint8_t b, uint8_t c, uint16_t d, uint8_t e);
uint8_t craft_op_check_co_line(uint8_t op, uint8_t key);
uint8_t craft_op_answer_detection(uint8_t op, uint8_t key);
uint8_t craft_op_check_display(uint8_t op, uint8_t key);
uint8_t craft_op_check_dialpad(uint8_t op, uint8_t key);
uint8_t install_wizard_digit_entry(uint8_t ev, uint8_t key, uint8_t n, uint8_t mode, uint16_t id, uint8_t p3);
uint8_t craft_tel_number_write(uint8_t a, uint8_t b);
uint8_t craft_string_write(uint8_t a, uint8_t b);
uint8_t craft_serial_number_write(uint8_t a, uint8_t b);
uint8_t craft_ncc_number_write(uint8_t a, uint8_t b);
void craft_tel_number_show(uint8_t a, uint8_t b);
void craft_ncc_number_show(uint8_t a, uint8_t b);
void nibble_concat_pack(uint8_t *dst, uint8_t n1, uint8_t *src1, uint8_t n2, uint8_t *src2);
void craft_string_show(uint8_t a, uint8_t b);
uint8_t craft_op_run_shared_step(uint8_t op, uint8_t key, uint8_t variant);
uint8_t craft_op_run_shared(uint8_t op, uint8_t key);
uint8_t craft_op_run_shared_b(uint8_t op, uint8_t key);
uint8_t craft_op_vfd_brightness(uint8_t op, uint8_t key);
uint8_t craft_op_out_of_service(uint8_t op, uint8_t key);
uint8_t craft_install_complete(uint8_t op, uint8_t key);
uint8_t craft_op_check_memory(uint8_t op, uint8_t key);
uint8_t craft_op_output_debug(uint8_t op, uint8_t key);

uint8_t craft_digit_entry_handler(uint8_t ev, uint8_t digit, uint8_t n, int mode, uint16_t p)
{
    uint8_t x = 0x0e;
    if (ev > 1)
        return 0;
    switch (digit) {
    case 0:
        craft_display_index = 0;
        vfd_set_cursor(3);
        switch ((uint8_t)mode) {
        case 3:
            if (menu_cur->id == 0x26e || call_mode_word_8c19 != 0x1f2e) {
                msgq_init_buf_set_cursor(0);
            } else if (menu_cur->id == 0x2e1) {
                msgq_init_buf_set_cursor(6);
            } else {
                msgq_init_buf_set_cursor(3);
            }
            x = 0;
            break;
        case 5:
            craft_display_index = 1;
        case 4:
            vfd_set_cursor(0);
            break;
        case 6:
            vfd_set_cursor((uint8_t)(0x14 - n));
            vfd_put_int_base(p, 0x10, n);
            return 0;
        }
        for (;;) {
            if (n != 0 && craft_display_index == n) break;
            digit = *(uint8_t *)p;
            if (!(craft_display_index & 1)) {
                digit = digit >> 4;
            } else {
                digit = digit & 0x0f;
                p++;
            }
            if (digit == x) break;
            craft_display_index++;
            switch ((uint8_t)mode) {
            case 2:
                if (craft_display_index == 4 || craft_display_index == 7)
                    vfd_put_char(0x2d);
            case 1:
            case 4:
                vfd_put_char(digit + 0x30);
                break;
            case 3:
                if (digit == 10) digit = 0;
                vfd_put_char(digit + 0x30);
                break;
            case 5:
                if (digit >= 10) return 0;
                vfd_put_char(digit + 0x30);
                break;
            }
        }
        return 0;
    case 0x36:
        return 1;
    }
    return 0;
}

void craft_digit_entry_prompt(uint8_t a, uint8_t b, uint8_t c, uint16_t d, uint8_t e)
{
    if (a == 0)
        call_state_post(e ? 0x131 : 0x130);
    craft_digit_entry_handler(a, b, c, 6, d);
}

uint8_t craft_op_check_co_line(uint8_t op, uint8_t key)
{
    uint16_t d;
    switch (craft_op_step) {
    case 4:
    case 5:
        if (op == 1) {
            if (key == 0x36) {
                if (craft_op_step != 4 && craft_menu_state == 0x0d)
                    goto l_case1;
                if (!craft_session_active)
                    return 1;
                call_state_post(0x10c);
                craft_op_step = 6;
            }
        }
        break;
    case 1:
l_case1:
        if (!craft_session_active) {
            craft_op_step = 2;
            call_state_post(0x10a);
            break;
        }
    case 2:
        if (craft_session_active) {
            call_state_post(0x10b);
            craft_test_mode = 1;
            context_push(TASK_CRAFT_TEST, 0x8000, 0);
            craft_op_step = 3;
            craft_op_answer_flags.b.craft_op_status_flags |= 0x11;
            task11_clear_lo4_flags(0xf);
        }
        break;
    case 3:
        if (op == 1) {
            context_push(TASK_CRAFT_TEST, 0x4000, key);
            break;
        }
        if (op == 3) {
            if (key & 0x20) {
                d = 0x41;
                craft_op_step = 5;
            } else if (key & 0x40) {
                d = 0x42;
                craft_op_step = 5;
            } else if (key & 0x10) {
                d = 0;
                craft_op_step = 4;
            } else {
                break;
            }
            craft_digit_entry_prompt(0, 0, 2, d, craft_op_step - 4);
            craft_op_answer_flags.b.craft_op_status_flags &= 0xef;
        }
        break;
    case 6:
        if (craft_session_active != 1)
            return 1;
        break;
    }
    return 0;
}

uint8_t craft_op_answer_detection(uint8_t op, uint8_t key)
{
    uint16_t d;
    if (craft_menu_state == 0x0d) {
        if (craft_op_answer_flags.b.craft_op_status_flags & 0x40)
            return 1;
    }
    switch (craft_op_step) {
    case 4:
    case 5:
        if (op == 1) {
            if (key == 0x36) {
                if (craft_op_step != 4 && craft_menu_state == 0x0d)
                    goto l_case1;
                if (!craft_session_active) {
                    craft_op_answer_flags.b.craft_op_status_flags |= 0x40;
                    return 1;
                }
                call_state_post(0x10c);
                craft_op_step = 6;
            }
        }
        break;
    case 1:
l_case1:
        if (call_mode_word_8c19 != 0x1f2e) {
            call_state_post(0x13e);
            craft_op_step = 0x0a;
            break;
        }
        if (!craft_session_active) {
            craft_op_step = 2;
            call_state_post(0x112);
            break;
        }
    case 2:
        if (craft_session_active) {
            call_state_post(0x113);
            craft_test_mode = 2;
            task_signal(TASK_CRAFT_TEST, 0x8000);
            craft_op_step = 3;
            craft_op_answer_flags.b.craft_op_status_flags |= 0x11;
            task11_clear_lo4_flags(0xf);
        }
        break;
    case 3:
        if (op == 1) {
            context_push(TASK_CRAFT_TEST, 0x4000, key);
            break;
        }
        if (op == 3) {
            if (key & 0x20) {
                d = 0x51;
                craft_op_step = 5;
                line_hook_release();
            } else if (key & 0x10) {
                d = 0;
                craft_op_step = 4;
            } else {
                break;
            }
            craft_digit_entry_prompt(0, 0, 2, d, craft_op_step - 4);
            craft_op_answer_flags.b.craft_op_status_flags &= 0xef;
        }
        break;
    case 0x0a:
        if (key == 0x22) {
            if (!craft_session_active) {
                craft_op_step = 2;
                call_state_post(0x112);
                break;
            }
            call_state_post(0x113);
            craft_test_mode = 2;
            task_signal(TASK_CRAFT_TEST, 0x8000);
            craft_op_step = 3;
            craft_op_answer_flags.b.craft_op_status_flags |= 0x11;
            task11_clear_lo4_flags(0xf);
        } else if (key == 0x36) {
            if (!craft_session_active) {
                craft_op_answer_flags.b.craft_op_status_flags |= 0x40;
                return 1;
            }
            call_state_post(0x10c);
            craft_op_step = 6;
        }
        break;
    case 6:
        if (craft_session_active != 1) {
            craft_op_answer_flags.b.craft_op_status_flags |= 0x40;
            return 1;
        }
        break;
    }
    return 0;
}

uint8_t craft_op_check_display(uint8_t op, uint8_t key)
{
    if (op != 0 && op != 2) {
        task11_clear_lo4_flags(0x0e);
        return 0;
    }
    switch (craft_op_step) {
    case 1:
        vfd_clear_screen();
        task11_clear_lo4_flags(0x0e);
        craft_display_copy = craft_display_src;
        craft_display_index = 0;
        while (craft_display_index < 0x28) {
            vfd_put_char(0xb8);
            craft_display_index++;
        }
        task_set_flags(TASK_MENU, 1, 0x1f4);
        break;
    case 2:
        vfd_clear_screen();
        task_set_flags(TASK_MENU, 1, 0x64);
        craft_display_index = 0;
        break;
    case 3:
        vfd_set_cursor(craft_display_index);
        vfd_put_char(0xb8);
        task_set_flags(TASK_MENU, 1, 0x32);
        break;
    case 4:
        vfd_set_cursor(craft_display_index);
        vfd_put_char(0x20);
        if (++craft_display_index == 0x28) {
            task11_status_timer_arm();
            return 1;
        }
        task_set_flags(TASK_MENU, 1, 0x0c);
        craft_op_step = 3;
        return 0;
    }
    craft_op_step++;
    return 0;
}

uint8_t craft_op_check_dialpad(uint8_t op, uint8_t key)
{
    if (op > 1)
        return 0;
    switch (craft_op_step) {
    case 1:
        if (!craft_session_active)
            return 0;
        call_state_post(0x133);
        vfd_set_cursor(0);
        vfd_ctrl_cmd(0x15, 0);
        craft_op_step = 2;
        break;
    case 2:
        switch (key) {
        case 0x34:
            key = 0x20;
        case 0x22: case 0x24: case 0x26: case 0x28: case 0x2a:
        case 0x2c: case 0x2e: case 0x30: case 0x32:
            key = ((uint8_t)(key - 0x20) >> 1) + 0x30;
            break;
        case 0x20:
            key = 0x38;
        case 0x3a: case 0x3c: case 0x3e:
            key = ((uint8_t)(key - 0x38) >> 1) + 0x41;
            break;
        case 0x52:
            key = 0x3e;
        case 0x40: case 0x42: case 0x44: case 0x46: case 0x48:
        case 0x4a: case 0x4c: case 0x4e: case 0x50:
            vfd_put_char(0x41);
            key = ((uint8_t)(key - 0x3e) >> 1) + 0x30;
            break;
        case 0x54:
        case 0x56:
            vfd_put_char(0x56);
            key = (key == 0x54) ? 0x2d : 0x2b;
            break;
        case 0x36:
            key = 0x2a;
            break;
        case 0x38:
            key = 0x23;
            break;
        case 0x58:
            key = 0xb7;
            break;
        case 0x5a:
            key = 0x4c;
            break;
        case 0x60:
            return 1;
        default:
            return 0;
        }
        vfd_put_char(key);
        break;
    }
    return 0;
}

uint8_t install_wizard_digit_entry(uint8_t ev, uint8_t key, uint8_t n, uint8_t mode, uint16_t id, uint8_t p3)
{
    uint8_t c;
    if (ev > 1)
        return 0;
    switch (key) {
    case 0x34:
        if (mode == 2 && craft_display_index == 0)
            return 0;
        if (mode != 3)
            key = 0x20;
    case 0x22:
        if (mode == 2 && craft_display_index == 0)
            return 0;
    case 0x24: case 0x26: case 0x28: case 0x2a:
    case 0x2c: case 0x2e: case 0x30: case 0x32:
        if (craft_op_step != 3) {
            vfd_col_save();
            display_text_line_from_tbl(1, 0x010e);
            vfd_col_restore();
            craft_op_step = 3;
        }
        if (craft_display_index >= n)
            break;
        key = (uint8_t)(key - 0x20) >> 1;
        nibble_array_put_next(call_dial_number_buf, &craft_display_index, key);
        switch (mode) {
        case 2:
            if (craft_display_index == 4 || craft_display_index == 7)
                vfd_put_char(0x2d);
        case 1:
            vfd_put_char(key + 0x30);
            break;
        case 3:
            if (key == 10)
                key = 0;
            vfd_put_char(key + 0x30);
            break;
        }
        break;
    case 0x36:
        if (mode != 3) {
            if (craft_display_index == n)
                return 1;
        } else if (mode == 3 && (id != 0x111 || craft_display_index != 0)) {
            return 1;
        }
        vfd_col_save();
        display_text_line_from_tbl(1, 0x10f);
        vfd_col_restore();
        craft_op_step = 4;
        break;
    case 0x5a:
        config_sel_tbl_index = 1 - config_sel_tbl_index;
    case 0:
    case 0x58:
        if (mode == 3) {
            memset(call_dial_number_buf, 0, 10);
            if (call_mode_word_8c19 == 0x1f2e)
                msgq_init_buf_set_cursor(3);
            else
                msgq_init_buf_set_cursor(0);
        }
        call_state_post(id);
        vfd_set_cursor(p3);
        craft_display_index = 0;
        craft_op_step = 2;
        break;
    case 0x40: case 0x42: case 0x44:
        if (craft_op_step != 3) {
            vfd_col_save();
            display_text_line_from_tbl(1, 0x010e);
            vfd_col_restore();
            craft_op_step = 3;
        }
        if (craft_display_index >= n)
            break;
        if (menu_cur->id == 0x26e || menu_cur->id == 0x2e1 || menu_cur->id == 0x16a
            || menu_node_p == &menu_state_tab[3]) {
            switch (key) {
            case 0x40:
                key = 0x36;
                key = (uint8_t)(key - 0x20) >> 1;
                c = 0x3b;
                break;
            case 0x42:
                key = 0x38;
                key = (uint8_t)(key - 0x20) >> 1;
                c = 0x3c;
                break;
            case 0x44:
                key = 0x0d;
                c = 0x3d;
                break;
            }
            nibble_array_put_next(call_dial_number_buf, &craft_display_index, key);
            vfd_put_char(c);
        }
        break;
    }
    return 0;
}

uint8_t craft_tel_number_write(uint8_t a, uint8_t b)
{
    if (!install_wizard_digit_entry(a, b, 10, 2, 0x10d, 3))
        return 0;
    memcpy(craft_tel_number_rec.raw, call_dial_number_buf, 5);
    if (crc16_table_calc(0x12, (uint8_t *)0xe910, (uint16_t *)0xe90e))
        error_report(0x0d97);
    task_signal(TASK_CFG_WRITE, 0x20);
    return 1;
}

uint8_t craft_string_write(uint8_t a, uint8_t b)
{
    if (!install_wizard_digit_entry(a, b, 8, 3, 0x13c, 6))
        return 0;
    memcpy(dial_prefix_a_packed, call_dial_number_buf, 4);
    memcpy(dial_prefix_block, call_dial_number_buf, 4);
    if (crc16_table_calc(0x25, (uint8_t *)0xc6d0, (uint16_t *)0xc6ce))
        error_report(0x0d97);
    task_signal(TASK_CFG_WRITE, 4);
    return 1;
}

uint8_t craft_serial_number_write(uint8_t a, uint8_t b)
{
    if (!install_wizard_digit_entry(a, b, 0xa, 1, 0x110, 3))
        return 0;
    memcpy(msg_record_bytes_a6a5, call_dial_number_buf, 5);
    if (crc16_table_calc(6, (uint8_t *)0xa6a4, (uint16_t *)0xa6a2))
        error_report(0x0d97);
    task_signal(TASK_CFG_WRITE, 0x100);
    return 1;
}

uint8_t craft_ncc_number_write(uint8_t a, uint8_t b)
{
    uint8_t n;
    if (call_mode_word_8c19 == 0x1f2e)
        n = 0x0c;
    else
        n = 0x14;
    if (!install_wizard_digit_entry(a, b, n, 3, 0x111, 0))
        return 0;
    if (craft_display_index & 1)
        nibble_array_put_next(call_dial_number_buf, &craft_display_index, 0);
    memcpy(craft_ncc_num1_head, call_dial_number_buf, 6);
    memcpy(craft_ncc_num2_head, call_dial_number_buf, 6);
    if (crc16_table_calc(0x12, (uint8_t *)0xe910, (uint16_t *)0xe90e))
        error_report(0x0d97);
    task_signal(TASK_CFG_WRITE, 0x40);
    return 1;
}

void craft_tel_number_show(uint8_t a, uint8_t b)
{
    craft_digit_entry_handler(a, b, 10, 2, (uint16_t)craft_tel_number_rec.raw);
}

void craft_ncc_number_show(uint8_t a, uint8_t b)
{
    uint8_t buf[10];
    uint8_t n = 0x0c;
    memset(buf, 0, 10);
    if (ncc_busy_flag_8bf7) {
        if (menu_cur->id == 0x26e && (call_dial_flags_c6da & 9)) {
            nibble_concat_pack(buf, 8, dial_prefix_a_packed, 12, craft_ncc_num2_head);
            n = 0x14;
        } else {
            memcpy(buf, craft_ncc_num2_head, 6);
        }
    } else if (call_mode_word_8c19 == 0x1f2e) {
        if (menu_cur->id == 0x26e && (call_dial_flags_c6da & 9)) {
            nibble_concat_pack(buf, 8, dial_prefix_a_packed, 12, craft_ncc_num1_head);
            n = 0x14;
        } else {
            memcpy(buf, craft_ncc_num1_head, 6);
        }
    } else {
        memcpy(buf, call_dial_number_buf, 10);
        n = 0x14;
    }
    craft_digit_entry_handler(a, b, n, 3, (uint16_t)buf);
}

void nibble_concat_pack(uint8_t *dst, uint8_t n1, uint8_t *src1, uint8_t n2, uint8_t *src2)
{
    uint8_t tmp1[21];
    uint8_t tmp2[13];
    uint8_t len;
    nibble_unpack(src1, tmp1, n1);
    nibble_unpack(src2, tmp2, n2);
    len = strlen(tmp2);
    strncat(tmp1, tmp2, len);
    len = strlen(tmp1);
    nibble_pack_digits(dst, tmp1, len);
}

void craft_string_show(uint8_t a, uint8_t b)
{
    craft_digit_entry_handler(a, b, 8, 3, (uint16_t)dial_prefix_a_packed);
}

uint8_t craft_op_run_shared_step(uint8_t op, uint8_t key, uint8_t variant)
{
    uint16_t m;
    switch (op) {
    case 0:
        if (variant) {
            if (ncc_queue_find_free_slot(&cdr_list_ring.d))
                cdr_summary_by_req(1);
            ncc_queue_rebuild_pointers(&cdr_list_ring.d);
            ncc_cdr_pending_bits &= 0xfc;
            if (*(uint16_t *)(cdr_list_ring.raw + 0x0a) != 0 || prov_checksum_shadow.l != call_amount_long) {
                m = 0x128;
                craft_op_step = 2;
            } else {
                m = 0x129;
                craft_op_step = 8;
            }
            call_state_post(m);
        } else {
            craft_op_step = 2;
        }
        break;
    case 1:
        switch (craft_op_step) {
        case 6:
            if (key != 0x38)
                return 0;
            task11_post_state_arm_tmo(0x115, 0);
            craft_op_step = 7;
        case 7:
            break;
        case 3:
            if (key == 0x36) {
                menu_node_p += -3;
                return 1;
            }
            if (key != 0x38)
                return 0;
            call_state_post(0x114);
            craft_op_step = 2;
            break;
        case 2:
            if (key == 0x38) {
                if (craft_menu_state != 0x0d)
                    return 1;
                call_state_post(0x116);
                craft_ncc_number_show(0, 0);
                craft_op_step = 3;
                return 0;
            }
            if (key != 0x36)
                return 0;
            ncc_dla_state_flags.b.craft_call_mode_flags |= 0x40;
            if (variant)
                craft_status_bytes.f.craft_status_flags_9843 |= 2;
            else if (craft_menu_state != 0x0d)
                craft_status_flags_9845 |= 1;
            else
                craft_status_flags_9845 |= 2;
            task_signal(TASK_DLA, 0x1000);
            call_state_post(0x115);
            craft_op_answer_flags.b.craft_op_status_flags |= 1;
            task11_clear_lo4_flags(0xf);
            craft_op_step = 4;
            break;
        case 9:
            if (key != 0x36)
                return 0;
            if (craft_menu_state != 0x0d)
                return 1;
        case 4:
        case 5:
            if (craft_op_step != 9) {
                if (key != 0x38)
                    return 0;
                ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
                dla_handoff_try_complete(8);
                task_clear_flags4_locked(TASK_MENU, 0xff00);
                timer_cancel(TASK_MENU, TREQ_ABSOLUTE, TREQ_ANY_CLASS);
                if (craft_menu_state != 0x0d)
                    return 1;
            }
            call_state_post(0x116);
            craft_ncc_number_show(0, 0);
            craft_op_step = 3;
            break;
        case 8:
            if (key != 0x36)
                break;
            ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
            return 1;
        }
        break;
    case 2:
        if (craft_op_step != 7)
            return 0;
        call_state_post(0x117);
        craft_op_step = 6;
        break;
    case 3:
        if (craft_op_step < 4)
            break;
        ncc_dla_state_flags.b.craft_call_mode_flags &= 0xbf;
        timer_cancel(TASK_MENU, TREQ_ABSOLUTE, TREQ_ANY_CLASS);
        task_clear_flags4_locked(TASK_MENU, 0x100);
        if (key == 0x10) {
            call_state_post(0x117);
            craft_op_step = 6;
            craft_op_answer_flags.b.craft_op_status_flags |= 1;
            task11_clear_lo4_flags(0xf);
            break;
        }
        if (key & 0x20) {
            craft_op_step = 8;
            if (variant)
                m = 0;
            else
                m = get_install_mode();
        }
        if (variant) {
            if (ncc_queue_find_free_slot(&cdr_list_ring.d))
                cdr_summary_by_req(1);
            ncc_queue_rebuild_pointers(&cdr_list_ring.d);
            if (*(uint16_t *)(cdr_list_ring.raw + 0x0a) != 0) {
                m = 0x35;
                craft_op_step = 9;
            }
        } else {
            if (provision_flags_sync(0)) {
                m = 0x34;
                craft_op_step = 9;
            }
        }
        if (install_mode_cur == 0 || install_mode_cur > 3) {
            m = 0x32;
            craft_op_step = 9;
        }
        if (install_mode_cur != 2) {
            m = 0x32;
            craft_op_step = 9;
        }
        if ((int)key & 0x80) {
            m = 0x33;
            craft_op_step = 9;
        }
        if (key & 0x40) {
            m = craft_op_msg_tbl[craft_op_msg_index];
            craft_op_step = 9;
        }
        craft_digit_entry_prompt(0, 0, 2, m, craft_op_step - 8);
        task11_status_timer_arm();
        break;
    }
    return 0;
}

uint8_t craft_op_run_shared(uint8_t op, uint8_t key)
{
    return craft_op_run_shared_step(op, key, 0);
}

uint8_t craft_op_run_shared_b(uint8_t op, uint8_t key)
{
    return craft_op_run_shared_step(op, key, 1);
}

uint8_t craft_op_vfd_brightness(uint8_t op, uint8_t key)
{
    if (op != 1)
        return 0;
    craft_vfd_brightness_level = (uint8_t)(key - 0x22) >> 1;
    if ((int)craft_vfd_brightness_level < 0 || (int)craft_vfd_brightness_level > 2)
        return 0;
    craft_vfd_brightness_level = craft_vfd_brightness_level * 16;
    task_signal(TASK_CFG_WRITE, 0x400);
    vfd_put_char(0x1a);
    vfd_put_char(craft_vfd_brightness_level);
    return 1;
}

uint8_t craft_op_out_of_service(uint8_t op, uint8_t key)
{
    switch (craft_op_step) {
    case 1:
        craft_op_step = 2;
        break;
    case 2:
        if (op != 1)
            break;
        if (key == 0x36 || key == 0x38)
            return 1;
        if (key == 0x22 && install_mode_cur != 3) {
            craft_op_out_of_service_msg = 0x3e6;
            term_fault_word_a.b.lo |= 2;
        } else if (key == 0x24 && install_mode_cur != 1) {
            craft_op_out_of_service_msg = 0x3e5;
            term_fault_word_a.b.craft_oos_flags |= 2;
        } else if (key == 0x26) {
            craft_op_out_of_service_msg = 0x3e7;
            term_fault_word_b.b.craft_change_flags |= 1;
        } else {
            break;
        }
        craft_op_step = 3;
        ncc_maint_queue_scan(craft_op_out_of_service_msg);
        task11_post_state_arm_tmo(0x12c, 0);
        break;
    case 3:
        if (op == 2)
            return 1;
        break;
    }
    return 0;
}

uint8_t craft_install_complete(uint8_t op, uint8_t key)
{
    switch (craft_op_step) {
    case 1:
        if (!craft_install_done_flag) {
            task11_post_state_arm_tmo(0x11c, 0);
            term_aux_word_8679 = 0x1f2e;
            periph_rx_frame_handle(10);
            task_signal(TASK_CFG_WRITE, 0x800);
            craft_op_step = 3;
            return 0;
        } else {
            craft_digit_entry_prompt(0, 0, 2, 0x71, 1);
            craft_op_step = 2;
        }
        break;
    case 2:
        if (op == 1) {
            if (key == 0x36) {
                menu_node_p = (menu_node_ent *)((uint16_t)menu_state_tab + 0xfffc);   /* &menu_state_tab[-1]: written as a word add, since the compiler folds the pointer form to 3A09h */
                maint_state_regs_setup(0);
                return 1;
            }
        }
        break;
    case 3:
    case 4:
    case 5:
    case 6:
        if (op == 2) {
            if (!hw_input_sense(0))
                return 1;
            if (craft_op_step++ != 6)
                task11_post_state_arm_tmo(0, 0);
            else
                menu_state_reset(7);
        }
        break;
    }
    return 0;
}

uint8_t craft_op_check_memory(uint8_t op, uint8_t key)
{
    uint16_t d;
    uint8_t flag;
    switch (op) {
    case 0:
        call_state_post(0x115);
        craft_op_step = 2;
        craft_error_count_clear = 0;
        ring_flags.b.craft_error_flags |= 0x10;
        craft_op_answer_flags.b.craft_op_status_flags |= 1;
        task11_clear_lo4_flags(0xf);
        task_set_flag40(TASK_RAM_AUDIT);
        break;
    case 3:
        flag = 0;
        craft_op_step = 3;
        if (key & 0x20) {
            flag = 1;
            d = 0x12;
        } else if (craft_op_answer_flags.b.craft_op_status_flags & 4) {
            d = 0x11;
        } else {
            d = 0;
        }
        op = key = 0;
    case 1:
        if (craft_op_step == 3) {
            craft_digit_entry_prompt(op, key, 2, d, flag);
            return;
        }
        break;
    }
    return 0;
}

uint8_t craft_op_output_debug(uint8_t op, uint8_t key)
{
    uint8_t c;
    uint8_t *p;
    switch (key) {
    case 0:
    case 0x36:
        break;
    case 0x38:
        return 1;
    case 0x54:
        if (craft_op_step < 2)
            return 0;
        if (craft_op_step == 2)
            craft_op_step--;
        else
            craft_op_step -= 2;
        break;
    case 0x56:
        break;
    case 0x58:
        error_counters_clear(1);
        break;
    default:
        return 0;
    }
    switch (craft_op_step) {
    case 1:
        vfd_clear_screen();
        vfd_set_cursor(1);
        vfd_put_int_base(ui_cardslot_flags.w, 0x10, 4);
        vfd_put_char(0x20);
        vfd_put_int_base(ncc_dla_state_flags.w, 0x10, 4);
        vfd_put_char(0x20);
        vfd_put_int_base(term_fault_word_b.w, 0x10, 4);
        vfd_put_char(0x20);
        vfd_put_int_base(term_fault_word_a.w, 0x10, 4);
        vfd_set_cursor(0x16);
        for (p = (uint8_t *)ev_bits_a; p < (uint8_t *)&boot_state_tab_copy_c; p++) {
            vfd_put_char(0x20);
            vfd_put_int_base(*p, 0x10, 2);
        }
        break;
    default:
        if (craft_op_step > 0xd)
            return 0;
        c = (craft_op_step - 2) * 8;
        p = cfg_ram_block + c;
        vfd_clear_screen();
        vfd_put_int_base(c, 0xa, 2);
        vfd_set_cursor(4);
        c = 0;
        while (c < 8) {
            vfd_put_char(0x20);
            vfd_put_int_base(*p, 0x10, 2);
            if (c == 3)
                vfd_set_cursor(0x18);
            c++;
            p++;
        }
        break;
    }
    craft_op_step++;
    return 0;
}
