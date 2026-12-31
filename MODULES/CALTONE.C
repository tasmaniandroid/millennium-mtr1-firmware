/* CALTONE.C -- MTR1 (PBAXS05) window 15, 5000h-6E11h: call tone-state select, dial buffer assemble, call-mode flag bit
 * test, dial marker build, dial record flags build, dial-class matching, nibble unpack, call-screen event helpers,
 * line-record slot start, call route buffers init, dial-string stack-top check, dial-string prefix parse and node
 * push/pop/advance, and the call route translate / select index / build dial string / finalise / rebuild string group.
 * Role: the dialling and call-routing half of window 15.  One module because call_build_dial_string (6BC5h, 2.11
 * CALROUTE) does `call 52CEh` to call_dial_marker_build (2.11 CALTONE) at 6C14h and 52CEh has no veneer slot, so
 * everything from 5000h to 6E11h is one module (call_route_copy_digits at 6E12h, with a slot, stays its own module).
 * The 2.11 sources it carries follow in ROM order, each under its own header comment.
 * 2.11 counterparts: CALTONE.C (call_tone_state_select, call_dial_buffer_assemble, call_flag_bit_test,
 * call_dial_marker_build, event_need_more, call_line_rec_plain_test, call_slot_start_or_busy_context,
 * call_line_slot_select_start, call_dial_rec_flags_build), CALRTINI.C (b2a_gap_6d23, call_route_buffers_init),
 * DIAVALID.C (dial_class_match_route, dialstr_stack_top_check; dial_class_match_route is hand assembly there),
 * DIAPARSE.C, CALROUTE.C, DIGPACK.C (nibble_unpack).
 * MTR1 differences: the call-class records are 20h bytes (2.11 rec33_table: 21h), so the flag bit test indexes by a shift
 * and has three bit-bank branches (2.11 four); route entries start at c508h (2.11 route_entry_pool.raw), and the
 * DIAPARSE functions use route_entry_pool.raw + 10Ah (ROUTE_ENT_BASE); dial_pattern_cmp is compiled C here (2.11: hand
 * assembly ASM\DIAVALID.ASI, no separate helper); dialstr_push_node_state and dialstr_push_node_flags are compiled C
 * (2.11 hand assembly); the route group has no route_select_by_rate_mode / route_select_byte functions, no CDR-field
 * part in call_route_translate, and its tail looks the line record up instead of using a rate triple. See the notes at
 * each function for the remaining per-function differences.
 */
#include "TYPES.H"

#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "DIALTYPE.H"
#include "CALLBUFS.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "DIGPACK.H"
#include "CALREC.H"
#include "CALACT.H"
#include "CALL.H"
#include "CALCLTBL.H"
#include "CALDIAL.H"
#include "CALDIGCP.H"
#include "CALROUTE.H"
#include "CALRTINI.H"
#include "CALTONE.H"
#include "DIANUM.H"
#include "DIAPARSE.H"
#include "KSCHED.H"
#include "MSGQ.H"
#include "NCCSESS.H"
#include "PERTXQ.H"
#include "AUXDEV.H"
#include "KIPC.H"

#include <STRING.H>   /* memcpy, memset_alt: library calls */

/* MTR1: route entries (index = byte offset) start 10Ah into route_entry_pool (C508h); 2.11: route_entry_pool + 0 */
#define ROUTE_ENT_BASE  (route_entry_pool.raw + 0x10a)

/* result record of dial_class_match_route */
#define RES ((match_result_t *)res)

/* ---- RAM this module uses ---- */
extern uint8_t dial_entries[][17];                 /* e195  dial-entry records of 0x11 bytes */

/* ---- functions this module calls (other modules) ---- */
extern void *memset_alt(void *d, uint8_t v, uint16_t n);
extern void ctrl_code_translate_copy(uint8_t *dst, uint8_t *src, uint8_t n);

/* ---- functions defined in this module (ROM order) ---- */
void call_tone_state_select(void);
void call_dial_buffer_assemble(void);
uint8_t call_flag_bit_test(void);
uint8_t call_dial_marker_build(uint8_t *p);
void call_dial_rec_flags_build(void);
uint8_t dial_pattern_cmp(uint8_t *pat, uint8_t *digits);
void dial_class_match_route(uint8_t *digits, uint8_t *res);
uint8_t nibble_unpack(const uint8_t *src, uint8_t *dst, uint8_t n);
void event_need_more(void);
uint8_t call_line_rec_plain_test(uint8_t v);
void call_slot_start_or_busy_context(uint8_t slot);
void call_line_slot_select_start(uint16_t flags, uint8_t slot);
void b2a_gap_6d23(uint16_t param_1);
void call_route_buffers_init(void);
void dialstr_stack_top_check(uint16_t flags, uint8_t *arg);
uint8_t msg_prio_compat_check_b15(uint8_t a, uint8_t b);
uint8_t dialstr_parse_prefix(const uint8_t *cur);
uint8_t dialstr_advance_node(const uint8_t **cur, uint8_t *res);
uint8_t dialstr_push_node_state(const uint8_t **cur, uint8_t *res);
uint8_t dialstr_push_node_flags(uint8_t *res);
uint8_t dialstr_pop_node(const uint8_t **cur, uint8_t *res);
void call_route_translate(void);
void call_route_translate_tail(void);
uint8_t call_route_select_index(uint8_t k);
void call_build_dial_string(void);
void call_route_finalize(void);
void call_route_rebuild_string(uint8_t sel);

/* ======== 2.11 CALTONE.C, first part (5000h-5413h): tone state select, dial buffer assemble, flag bit test, dial marker build ======== */

void call_tone_state_select(void)
{
    if (call_flags_8987 & 4) {
        if (line_records.rows[ui_call_screen_tab_index][0] & 2)
            call_tone_state = 2;
        else
            call_tone_state = 1;
    } else if (((uint8_t *)&call_route_hdr)[0] != 1) {
        call_tone_state = 2;
    } else if (call_route_hdr.dial_byte_9444 & 2) {
        call_tone_state = 2;
    } else {
        call_tone_state = 1;
    }
}

void call_dial_buffer_assemble(void)
{
    uint8_t i;
    uint8_t *dst;
    uint8_t n;
    dial_digit_cursor = dial_digit_buf;
    memset_alt(dial_class_entry_buf, 0, 0x34);
    dst = dial_class_entry_buf;
    call_route_hdr.call_state_9445 = 0x2f;
    if (call_mode_flags_8985 & 0x10) {
        for (i = 0; i < route_list_count; i++) {
            if (!(route_list.a0[i][1] & 1)) {
                line_rec_cur_ptr.p = route_entry_area + route_list.a0[i][0];
                n = line_rec_cur_ptr.p[5];
                if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x10) {
                    if (line_rec_cur_ptr.p[2] & 0x10) {
                        dial_digit_cursor += n;
                        line_rec_cur_ptr.p = route_entry_area + (line_rec_cur_ptr.p + 6)[n];
                        while ((line_rec_cur_ptr.p[3] & 0xf0) == 0x10) {
                            for (n = 0; n < line_rec_cur_ptr.p[5]; n++)
                                *dst++ = (line_rec_cur_ptr.p + 6)[n];
                            if (call_route_hdr.call_state_9445 == 0x2f)
                                call_route_hdr.call_state_9445 = line_rec_cur_ptr.p[4];
                            line_rec_cur_ptr.p = route_entry_area + (n = line_rec_cur_ptr.p[1]);
                            if (n != 0)
                                continue;
                            break;
                        }
                    } else {
                        dial_digit_cursor += n;
                        if (call_route_hdr.call_state_9445 == 0x2f)
                            call_route_hdr.call_state_9445 = line_rec_cur_ptr.p[4];
                    }
                } else {
                    while (n-- > 0)
                        *dst++ = *dial_digit_cursor++;
                    if (call_route_hdr.call_state_9445 == 0x2f)
                        call_route_hdr.call_state_9445 = line_rec_cur_ptr.p[4];
                }
            }
        }
        while (*dial_digit_cursor)
            *dst++ = *dial_digit_cursor++;
    }
    if ((call_class_a.type & 0x0f) == 8)
        call_route_hdr.call_state_9445 = (call_route_hdr.call_state_9445 & 0xf0) | 3;
}

uint8_t call_flag_bit_test(void)
{
    uint8_t v;
    uint8_t mask;

    mask = 1;
    if (call_mode_sel_code == 0xff)
        return 1;
    if (card_type_idx < 8) {
        mask <<= card_type_idx;
        v = call_class_rows[call_mode_arg_8951][3];
    } else if (card_type_idx < 0x10) {
        mask <<= card_type_idx - 8;
        v = *(call_class_rows[call_mode_arg_8951] + 1 + 1 + 1 + 1);
    } else {
        mask <<= card_type_idx - 16;
        v = *(call_class_rows[call_mode_arg_8951] + 1 + 1 + 1 + 1 + 1);
    }
    return (v & mask) ? 1 : 0;
}

uint8_t call_dial_marker_build(uint8_t *p)
{
    uint8_t t;
    *p++ = 1;
    *p++ = 0x0a;
    if ((carrier_code_nibbles.b.call_dial_marker_byte & 0x0f) != 0x0e)
        *p++ = 1;
    t = carrier_code_nibbles.b.lo & 0xf0;
    t = t >> 4;
    if (t & 0x0f)
        *p++ = t & 0x0f;
    else
        *p++ = 0x0a;
    if (carrier_code_nibbles.b.lo & 0x0f)
        *p++ = carrier_code_nibbles.b.lo & 0x0f;
    else
        *p++ = 0x0a;
    t = carrier_code_nibbles.b.call_dial_marker_byte & 0xf0;
    t = t >> 4;
    if (t & 0x0f)
        *p++ = t & 0x0f;
    else
        *p++ = 0x0a;
    if ((carrier_code_nibbles.b.call_dial_marker_byte & 0x0f) != 0x0e) {
        if (carrier_code_nibbles.b.call_dial_marker_byte & 0x0f)
            *p++ = carrier_code_nibbles.b.call_dial_marker_byte & 0x0f;
        else
            *p++ = 0x0a;
    }
    return (carrier_code_nibbles.b.call_dial_marker_byte & 0x0f) != 0x0e ? 1 : 0;
}

/* ======== 2.11 CALTONE.C call_dial_rec_flags_build (5414h) and the dial-class match pair 5978h-5E50h (2.11 DIAVALID hand assembly, C here) ======== */

/* MTR1 differences from the 2.11 function: no line_flags_93cc bit 2 / triple_b copy; a type-2 record accumulates the
 * dialled area code (weights 100, 10, 1) into tariff_cmd_npa; type 3 and 4 records look the tariff command table
 * (code 4Bh..50h) up into tariff_cmd_index; the call mode bits are merged before bit 3 clears bit 0; no digit-buffer
 * flag for type 1 records. */
void call_dial_rec_flags_build(void)
{
    uint8_t i;
    uint8_t j;
    uint8_t *dst;
    uint8_t *p;
    uint8_t cnt;
    uint8_t len;
    uint8_t k;
    uint16_t w;
    cnt = 0;
    w = 100;
    tariff_cmd_index = -1;
    tariff_cmd_npa = -1;
    memset_alt(route_scratch_a.raw, 0, 0x34);
    dst = route_scratch_a.raw;
    dial_digit_cursor = dial_digit_buf;
    for (i = 0; i < route_list_count; i++) {
        if (!(route_list.a0[i][1] & 1)) {
            line_rec_cur_ptr.p = route_entry_area + route_list.a0[i][0];
            if ((line_rec_cur_ptr.p[3] & 0xf0) != 0x30) {
                if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x20 && call_class_a.status == 1 && (call_class_a.flags & 1)) {
                    while (*dial_digit_cursor)
                        *dst++ = *dial_digit_cursor++;
                } else {
                    dial_digit_cursor += line_rec_cur_ptr.p[5];
                }
            } else {
                if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x30) {
                    if ((line_rec_cur_ptr.p[3] & 0x0f) == 1) {
                        ctrl_code_translate_copy(route_triple_a, dial_digit_cursor, 3);
                        line_flags_88f3 |= 1;
                    }
                    if ((line_rec_cur_ptr.p[3] & 0x0f) == 2) {
                        j = 0;
                        p = dial_digit_cursor;
                        while ((j < line_rec_cur_ptr.p[5] || ((line_rec_cur_ptr.p[2] & 2) && p)) && cnt < 3) {
                            if (tariff_cmd_npa == -1)
                                tariff_cmd_npa = 0;
                            tariff_cmd_npa += (*p == 10 ? 0 : *p) * w;
                            cnt++;
                            j++;
                            p++;
                            w = w / 10;
                        }
                    } else if ((line_rec_cur_ptr.p[3] & 0x0f) == 3) {
                        p = line_rec_cur_ptr.p[5] + (line_rec_cur_ptr.p + 6);
                        if (line_rec_cur_ptr.p[2] & 2)
                            p++;
                        if (line_rec_cur_ptr.p[2] & 0x10)
                            p++;
                        if (tariff_cmd_index == -1) {
                            for (k = 0; k < 7; k++) {
                                if (tariff_cmd_tbl[k][3] == *p && *p >= 0x4b && *p <= 0x50) {
                                    if (ncc_queue_slot_flag80_test(*p)) {
                                        tariff_cmd_index = k;
                                        break;
                                    }
                                }
                            }
                        }
                        len = *++p;
                        j = len;
                        p = dial_digit_cursor + len;
                        while ((j < line_rec_cur_ptr.p[5] || ((line_rec_cur_ptr.p[2] & 2) && p)) && cnt < 3) {
                            if (tariff_cmd_npa == -1)
                                tariff_cmd_npa = 0;
                            tariff_cmd_npa += (*p == 10 ? 0 : *p) * w;
                            cnt++;
                            j++;
                            p++;
                            w = w / 10;
                        }
                    } else if ((line_rec_cur_ptr.p[3] & 0x0f) == 4) {
                        p = line_rec_cur_ptr.p[5] + (line_rec_cur_ptr.p + 6);
                        if (line_rec_cur_ptr.p[2] & 2)
                            p++;
                        if (line_rec_cur_ptr.p[2] & 0x10)
                            p++;
                        if (tariff_cmd_index == -1) {
                            for (k = 0; k < 7; k++) {
                                if (tariff_cmd_tbl[k][3] == *p && *p >= 0x4b && *p <= 0x50) {
                                    if (ncc_queue_slot_flag80_test(*p)) {
                                        tariff_cmd_index = k;
                                        break;
                                    }
                                }
                            }
                        }
                    }
                    for (j = 0; j < line_rec_cur_ptr.p[5]; j++)
                        *dst++ = *dial_digit_cursor++;
                } else {
                    dial_digit_cursor += line_rec_cur_ptr.p[5];
                }
            }
            if (call_class_a.type == 0x2f)
                call_class_a.type = line_rec_cur_ptr.p[4];
            if ((call_class_a.type & 0x0f) == 0x0b && call_dial_rec_byte == 0x2f)
                call_dial_rec_byte = line_rec_cur_ptr.p[4];
            call_mode_flags_8985 |= line_rec_cur_ptr.p[2] & 0x30;
            if (line_rec_cur_ptr.p[2] & 8)
                call_mode_flags_8985 &= 0xfe;
            if (line_rec_cur_ptr.p[2] & 0x40)
                call_mode_flags_8985 |= 1;
            if (line_rec_cur_ptr.p[4] & 0x80)
                call_mode_flags_8985 |= 2;
            if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x20) {
                call_flags_a |= 8;
                call_dial_record_type_flag = 0;
            }
            if ((line_rec_cur_ptr.p[3] & 0xf0) == 0x40) {
                call_flags_a |= 8;
                call_dial_record_type_flag = 1;
            }
        }
    }
    if (call_flags_a & 8)
        call_msg_flags |= 1;
    switch (call_class_a.type & 0x0f) {
    case 4:
        break;
    case 8:
        call_msg_flags |= 8;
        break;
    }
    while (*dial_digit_cursor)
        *dst++ = *dial_digit_cursor++;
}


/* dial_pattern_cmp: compare the packed-nibble pattern at pat (16 nibbles, 0 ends it, 0fh matches any digit) with the
 * digit string; result = digits consumed * 8 | 1 (pattern ended with the digits), 2 (digits ended first),
 * 3 (pattern ended first), 0 on a mismatch */
uint8_t dial_pattern_cmp(uint8_t *pat, uint8_t *digits)
{
    uint8_t i;
    uint8_t n;
    for (i = 0; i < 16; i++) {
        n = (i & 1) ? (*pat++ & 0x0f) : (*pat >> 4);
        if (n == 0) {
            if (*digits == 0)
                return (i << 3) | 1;
            return (i << 3) | 3;
        }
        if (*digits == 0)
            return (i << 3) | 2;
        if (n != *digits++ && n != 0x0f)
            return 0;
    }
    if (*digits == 0)
        return (i << 3) | 1;
    return (i << 3) | 3;
}

/* dial_class_match_route: scan the 60 dial entries for the best match of the digit string; *res = 0 none, 1 full, 2 partial;
 * res[1..3] copy entry bytes 0..2, res[4..5] a word built from entry bytes 0ch/0dh */
void dial_class_match_route(uint8_t *digits, uint8_t *res)
{
    uint8_t i;
    uint8_t best;
    uint8_t m;
    uint8_t hi;
    uint16_t t;
    best = 0;
    RES->status = 0;
    for (i = 0; i < 0x3c; i++) {
        if (!(dial_entries[i][0] & 8)) {
            m = dial_pattern_cmp(dial_entries[i] + 4, digits);
            switch (m & 7) {
            case 1:
                if (dial_entries[i][3] == 0) {
                    RES->status = 1;
                    RES->flags = dial_entries[i][0];
                    RES->type = dial_entries[i][1];
                    RES->b3 = dial_entries[i][2];
                    hi = *(uint16_t *)&dial_entries[i][12] >> 8;
                    t = *(uint16_t *)&dial_entries[i][12] << 8;
                    RES->w4 = hi + t;
                    dial_entry_sel_idx = i;
                    return;
                }
                if (dial_entries[i][3] != 0x0f) {
                    RES->status = 2;
                    best = m >> 3;
                } else {
                    if ((m = m >> 3) > best) {
                        RES->status = 1;
                        RES->flags = dial_entries[i][0];
                        RES->type = dial_entries[i][1];
                        RES->b3 = dial_entries[i][2];
                        hi = *(uint16_t *)&dial_entries[i][12] >> 8;
                        t = *(uint16_t *)&dial_entries[i][12] << 8;
                        RES->w4 = hi + t;
                        best = m;
                    }
                }
                dial_entry_sel_idx = i;
                break;
            case 2:
                if ((m = m >> 3) >= best) {
                    RES->status = 2;
                    best = m;
                }
                break;
            case 3:
                if (dial_entries[i][3] != 0) {
                    if ((m = m >> 3) > best) {
                        if (dial_entries[i][3] != 0x0f) {
                            if (call_digits_fed_count == (uint8_t)(m + dial_entries[i][3])) {
                                RES->status = 1;
                            } else if ((uint8_t)(m + dial_entries[i][3] + 1) > call_digits_fed_count) {
                                RES->status = 2;
                            } else {
                                break;
                            }
                        } else {
                            RES->status = 1;
                        }
                        RES->flags = dial_entries[i][0];
                        RES->type = dial_entries[i][1];
                        RES->b3 = dial_entries[i][2];
                        hi = *(uint16_t *)&dial_entries[i][12] >> 8;
                        t = *(uint16_t *)&dial_entries[i][12] << 8;
                        RES->w4 = hi + t;
                        best = m;
                    }
                    dial_entry_sel_idx = i;
                }
                break;
            }
        }
    }
}

/* ======== 2.11 DIGPACK.C nibble_unpack (5E51h) ======== */

uint8_t nibble_unpack(const uint8_t *src, uint8_t *dst, uint8_t n)
{
    uint8_t cnt = 0;

    while (n > 0) {
        if ((*dst++ = (uint8_t)((*src & 0xf0) >> 4)) == 0)
            return cnt;                 /* the stored 0 is the terminator */
        if ((*dst++ = *src++ & 0x0f) == 0 || --n == 0) {
            *dst = 0;
            return ++cnt;           /* pre-inc returns the new cnt in A (no reload), matching ROM */
        }
        cnt += 2;
        n--;
    }
    *dst = 0;
    return cnt;
}

/* ======== 2.11 CALTONE.C, second part (5EF0h-60CDh): call-screen event helpers, line-record slot start ======== */

void event_need_more(void)
{
    periph_txq_put_char(0x2d);
    periph_txq_put_char(0x36);
    periph_txq_put_char(0x40);
    context_push(TASK_UI_CALL_SCREEN, 8, 0);
    call_state = 3;
}

uint8_t call_line_rec_plain_test(uint8_t v)
{
    if ((line_records.rows[v][3] >> 4) == 0) {
        if (line_records.rows[v][0] & 0x40)
            return 0;
        return 1;
    }
    return 0;
}

void call_slot_start_or_busy_context(uint8_t slot)
{
    if (line_records.rows[slot][0] & 0x40)
        context_push(TASK_UI_CALL_SCREEN, 2, 0);
    else {
        nibble_unpack(line_records.rows[slot] + 3, dial_digit_cursor, 0x10);
        route_dig_merge_flags(dial_digit_cursor, 3);
        event_need_more();
    }
}

void call_line_slot_select_start(uint16_t flags, uint8_t slot)
{
    if (flags & 2) {
        ui_call_screen_tab_index = slot;
        call_line_rec_in_use = 1;
        if (line_records.rows[ui_call_screen_tab_index][0] & 0x40) {
            context_push(TASK_UI_CALL_SCREEN, 2, 0);
            call_flags_8987 |= 4;
            call_slot_busy_check();
            return;
        }
        dial_digit_cursor = dial_digit_buf;
        nibble_unpack(line_records.rows[ui_call_screen_tab_index = slot] + 3, dial_digit_cursor, 0x10);
        if (line_records.rows[ui_call_screen_tab_index][0] & 4) {
            call_flags_a |= 8;
            context_push(TASK_UI_CALL_SCREEN, 1, 0);
            dialstr_stack_top_check(0x30, dial_digit_cursor);
        } else {
            call_flags_8987 |= 4;
            context_push(TASK_UI_CALL_SCREEN, 2, 0);
        }
    }
    if (flags & 4)
        dialstr_stack_top_check(0x10, dial_digit_cursor);
}

/* ======== 2.11 CALRTINI.C (60CEh-6178h): b2a_gap_6d23, call_route_buffers_init ======== */

void b2a_gap_6d23(uint16_t param_1) { (void)param_1; }

void call_route_buffers_init(void)
{
    memset_alt(dial_digit_save_buf, 0, 0x34);
    dial_digit_save_head_ptr = (uint16_t)dial_digit_save_buf;
    memset_alt(dial_digit_buf, 0, 0x34);
    memset_alt(dial_class_entry_buf, 0, 0x34);
    dial_digit_cursor = dial_digit_buf;
    call_digits_fed_count = 0;
    call_class_a.type = 0x2f;
    call_class_a.flags = 0;
    call_class_a.status = 0;
    call_class_a.w4 = 0;
    call_route_hdr.call_state_9445 = 0x2f;
    call_route_hdr.dial_byte_9444 = 0;
    ((uint8_t *)&call_route_hdr)[0] = 0;
    call_class_a.w4 = 0;
    call_dial_rec_byte = 0x2f;
    memset_alt(route_triple_a, 0, 6);
    memset_alt(&dial_match_flags, 0, 0x16);
    line_rec_cur_ptr.p = route_entry_area;
    line_flags_88f3 = 0;
}

/* ======== 2.11 DIAVALID.C dialstr_stack_top_check (6179h) ======== */

void dialstr_stack_top_check(uint16_t flags, uint8_t *arg)
{
    uint8_t cnt;

    if ((flags & 0x20) != 0) {
        if ((flags & 0x10) != 0)
            route_dig_merge_flags(arg, 3);
        else
            route_dig_merge_flags(arg, 1);
    }
    if ((flags & 0x150) != 0) {
        task_clear_flags(TASK_CALL_STATE, 1);
        flags &= 0xfffe;
        if ((((dial_match_flags & 2) && (call_dial_match_flags & 1)) || ((dial_match_flags & 4) && (call_dial_match_flags & 2))) && *arg == dial_send_key_code) {
            if (call_dial_rec_pre_byte == 0) {
                call_mode_flags_8985 |= 1;
                call_release();
            }
        } else {
            if (flags & 0x50) {
                cnt = 0;
                while (*arg) {
                    *dial_digit_cursor++ = *arg++;
                    cnt++;
                }
                dial_digit_cursor -= cnt;
                call_digits_fed_count += cnt;
            } else {
                if (dial_digit_cursor == dial_digit_buf && (ui_dial_flags & 1) == 0 && (periph_txq_option_flags & 1)) {
                    if (*arg != 0x0c && (ui_dial_flags & 8)) {
                        *dial_digit_cursor = 0x0c;
                        call_digits_fed_count++;
                        ui_dial_flags |= 0x10;
                    }
                    if (*arg == 0x0c) {
                        if ((ui_dial_flags & 8) == 0) {
                            ui_dial_flags |= 8;
                            return;
                        }
                        if (ui_dial_flags & 8) {
                            ui_dial_flags |= 1;
                            aux_dev_reset_list();
                            return;
                        }
                    }
                }
                if ((ui_dial_flags & 0x10) == 0) {
                    *dial_digit_cursor = *arg;
                    call_digits_fed_count++;
                }
            }
            if ((dial_match_flags & 4) && (flags & 0x100)) {
                call_class_a.status = 0;
                call_class_a.flags = 0;
                call_class_a.type = 0x2f;
                call_class_a.b3 = 0;
            }
            dial_match_flags &= 0xfb;
            if (call_line_rec_in_use != 0) {
                if ((line_records.raw[(uint16_t)ui_call_screen_tab_index * 0x39] & 1) == 0)
                    dial_class_match_route(dial_digit_buf, (uint8_t *)&call_class_a);
            } else {
                dial_class_match_route(dial_digit_buf, (uint8_t *)&call_class_a);
            }
            switch (dialstr_parse_prefix(dial_digit_cursor)) {
            case 1:
                if (!((call_line_rec_in_use == 0 || (line_records.raw[(uint16_t)ui_call_screen_tab_index * 0x39] & 1) != 0) && call_line_rec_in_use != 0)) {
                    if (call_class_a.status == 0)
                        event_need_more();
                    else if (call_class_a.status == 1)
                        call_release();
                } else {
                    call_release();
                }
                call_dial_rec_pre_byte = 1;
                break;
            case 2:
                if (call_class_a.status == 1) {
                    if ((call_class_a.flags & 0x20) != 0 && (call_flags_8987 & 4) == 0)
                        task_set_flags(TASK_CALL_STATE, 1, dialstr_task_timeout);
                    else
                        call_release();
                } else if (call_line_rec_in_use != 0) {
                    if ((line_records.raw[(uint16_t)ui_call_screen_tab_index * 0x39] & 1) != 0)
                        call_release();
                }
                break;
            case 3:
                if (call_dial_rec_pre_byte == 0)
                    call_release();
                break;
            case 4:
                if (call_class_a.status == 1) {
                    if ((call_class_a.flags & 0x20) != 0 && (call_flags_8987 & 4) == 0) {
                        task_set_flags(TASK_CALL_STATE, 1, dialstr_task_timeout);
                    } else {
                        call_release();
                        break;
                    }
                } else {
                    if (call_flags_8987 & 4) {
                        call_release();
                        break;
                    }
                    task_set_flags(TASK_CALL_STATE, 1, dial_length_limit_c4ed);
                }
                dial_match_flags |= 4;
                break;
            default:
                error_report(0x53);
                error_report(0x2030);
                event_need_more();
                break;
            }
            dial_digit_cursor = dial_digit_buf + call_digits_fed_count;
        }
    }
    if ((flags & 1) != 0) {
        if (call_dial_rec_pre_byte == 0)
            call_release();
    }
}

/* ======== 2.11 DIAPARSE.C (6507h-6A3Ah): prefix parse and node push/pop/advance ======== */

uint8_t msg_prio_compat_check_b15(uint8_t a, uint8_t b)
{
    if (b == a || a == 0x14 || (b != 0x0b && b != 0x0c && a == 0x11))
        return 1;
    else if (b == 0x0a) {
        if (a == 0x10 || a == 0x13)
            return 1;
    } else if (b == 0x01) {
        if (a == 0x10)
            return 1;
    } else if (b != 0x0b && b != 0x0c) {
        if (a == 0x12 || a == 0x13)
            return 1;
    }
    return 0;
}

uint8_t dialstr_parse_prefix(const uint8_t *cur)
{
    uint8_t r;
    uint8_t res = 2;

    if (call_dial_rec_pre_byte != 0) return 1;
    for (;;) {
        if (*cur == 0) break;
        if (dial_match_flags & 8)
            *(route_list.raw + (uint8_t)(route_list_count - 1) * 2 + 1) &= 0xFB;
        if (dial_match_flags & 2) {
            r = dialstr_advance_node(&cur, &res);
            if (r == 1) break;
            if (r == 2) continue;
        } else {
            if (msg_prio_compat_check_b15(line_rec_cur_ptr.route_ent->data[dial_match_pos] & 0x1F, *cur & 0x1F)) {
                r = dialstr_push_node_state(&cur, &res);
                if (r == 1) break;
                if (r == 2) continue;
            }
        }
        r = dialstr_pop_node(&cur, &res);
        if (r == 1) break;
    }
    return res;
}

uint8_t dialstr_advance_node(const uint8_t **cur, uint8_t *res)
{
    uint8_t r = 0;

    if (msg_prio_compat_check_b15(line_rec_cur_ptr.route_ent->data[(uint8_t)(line_rec_cur_ptr.route_ent->len - 1)] & 0x1F, **cur & 0x1F)) {
        if (++dial_match_pos >= line_rec_cur_ptr.route_ent->data[line_rec_cur_ptr.route_ent->len]) {
            (*cur)++;
            *res = (**cur == 0) ? 3 : 1;
            r = 1;
        } else {
            *res = 4; (*cur)++; r = 2;
        }
    } else {
        if (++dial_match_pos >= line_rec_cur_ptr.route_ent->data[line_rec_cur_ptr.route_ent->len]) {
            *res = 1; r = 1;
        } else {
            (*cur)++;
        }
    }
    return r;
}

uint8_t dialstr_push_node_state(const uint8_t **cur, uint8_t *res)
{
    uint8_t r = 0;

    if (dial_match_pos == 0 && (line_rec_cur_ptr.route_ent->flags & 1) && !(dial_match_flags & 1)) {
        if (route_list_count >= 8) {
            error_report(0x853);
            *res = 1;
            r = 1;
        } else {
            route_list.raw[route_list_count * 2] = dial_match_entry_idx;
            *(route_list.raw + route_list_count++ * 2 + 1) = line_rec_cur_ptr.route_ent->flags;
        }
    } else {
        if (++dial_match_pos == line_rec_cur_ptr.route_ent->len)
            r = dialstr_push_node_flags(res);
        if (r != 1) {
            (*cur)++;
            r = 2;
        }
    }
    return r;
}

uint8_t dialstr_push_node_flags(uint8_t *res)
{
    uint8_t r = 0;
    uint8_t i;

    if (route_list_count >= 8) {
        error_report(0x853);
        *res = 1;
        return 1;
    }
    if ((*(route_list.raw + route_list_count * 2 + 1) = line_rec_cur_ptr.route_ent->flags) & 1)
        *(route_list.raw + route_list_count * 2 + 1) &= 0xFA;
    route_list.raw[route_list_count++ * 2] = dial_match_entry_idx;
    if (line_rec_cur_ptr.route_ent->next != 0) {
        dial_match_entry_idx = line_rec_cur_ptr.route_ent->next;
        line_rec_cur_ptr.route_ent = (route_ent_t *)(ROUTE_ENT_BASE + dial_match_entry_idx);
        if (dial_match_entry_idx >= 0xB4) {
            error_report(0x853);
            *res = 1;
            r = 1;
        } else
            dial_match_pos = 0;
    } else if (line_rec_cur_ptr.route_ent->flags & 2) {
        dial_match_flags |= 2;
        *res = 4;
    } else {
        dial_match_flags |= 8;
        *res = 3;
        for (i = 0; i != route_list_count; i++) {
            if (*(route_list.raw + i * 2 + 1) & 4) {
                *res = 4;
                break;
            }
        }
    }
    return r;
}

uint8_t dialstr_pop_node(const uint8_t **cur, uint8_t *res)
{
    uint8_t r = 0;

    *res = 2;
    *cur -= dial_match_pos;
    if (dial_match_flags & 0x0A) route_list_count--;
    dial_match_pos = 0;
    dial_match_flags = 0;
    dial_match_entry_idx = line_rec_cur_ptr.route_ent->prev;
    line_rec_cur_ptr.route_ent  = (route_ent_t *)(ROUTE_ENT_BASE + dial_match_entry_idx);
    if (dial_match_entry_idx >= 0xB4) {
        error_report(0x853);
        *res = 1;
        return 1;
    }
    while (dial_match_entry_idx == 0) {
        if (route_list_count > 0) {
            line_rec_cur_ptr.route_ent  = (route_ent_t *)(ROUTE_ENT_BASE + (dial_match_entry_idx = route_list.raw[--route_list_count * 2]));
            if (*(route_list.raw + route_list_count * 2 + 1) & 1) {
                dial_match_flags |= 1;
            } else {
                *cur -= line_rec_cur_ptr.route_ent->len;
                dial_match_entry_idx = line_rec_cur_ptr.route_ent->prev;
                line_rec_cur_ptr.route_ent  = (route_ent_t *)(ROUTE_ENT_BASE + dial_match_entry_idx);
            }
        } else {
            *res = 1;
            return 1;
        }
    }
    return r;
}

/* ======== 2.11 CALROUTE.C (6A3Bh-6E11h): translate, select index, build dial string, finalise, rebuild string ======== */

void call_route_translate(void)
{
    if (call_mode_flags_8985 & 2) {
        if (call_mode_flag_c4f7)
            dial_class_variant = 2;
        else
            dial_class_variant = 1;
    }
    if (call_cond_line_flg_bit3_clr() && line_sub == 9)
        call_mode_sel_code = 0;
    else if (!(call_flags_8987 & 0x40) && !dial_class_select()) {
        if (call_flags_a & 1)
            call_route_translate_tail();
        else {
            call_mode_sel_code = call_route_select_index(call_route_hdr.call_state_9445);
            call_build_dial_string();
        }
    }
}

void call_route_translate_tail(void)
{
    if ((call_class_a.type & 0x0f) == 7 && dial_class_entry_buf[0] == 0x0a && dial_class_entry_buf[1] == 0x0a)
        call_mode_sel_code = rate_triple_0.raw[0];
    else if (call_flags_8987 & 4) {
        if (call_flags_a & 8)
            call_mode_sel_code = call_route_copy_digits();
        else if (line_records.raw[(uint16_t)ui_call_screen_tab_index * (uint16_t)0x39] & 0x80)
            call_mode_sel_code = 0xff;
        else
            call_mode_sel_code = 0;
    } else
        call_mode_sel_code = 0;
    carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
}

uint8_t call_route_select_index(uint8_t k)
{
    uint8_t r;
    k &= 0x0f;
    if (dial_pack_state_8aa1 == 2 && dial_class_enable_flag != 0) {
        if (call_rate_not2_or_flag_chk() && (dial_class_flags_8952 & 0x20) && k != 7)
            r = 0;
        else
            r = call_mode_sel_src;
    } else if (call_mode_sel_code != 0 &&
               (((call_flags_a & 8) && k == 8) || k == 7 ||
                (call_route_index_sel != 0xff && call_alloc_route_code_gate())))
        r = call_route_index_sel;
    else if (dial_class_variant == 2) {
        switch (dial_pack_state_8aa1) {
        case 2:
            if (call_cond_line_flg_bit3_set())
                r = rate_triple_0.f.cdr_accum_byte_cfg;
            else
                r = rate_triple_0.raw[0];
            break;
        default:
            if (k == 8 || k == 7)
                r = rate_triple_0.raw[0];
            else
                r = rate_triple_0.raw[1];
            break;
        }
    } else
        r = 0;
    return r;
}

void call_build_dial_string(void)
{
    uint8_t *dst;
    uint8_t buf[0x34];
    uint8_t *src;

    dst = buf;
    src = dial_class_entry_buf;
    carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
    memset_alt(buf, 0, 0x34);
    if (call_mode_sel_code != 0xff) {
        if (call_mode_sel_code) {
            if (call_dial_marker_build(dst) == 0)
                dst += 5;
            else
                dst += 7;
        }
        if (call_flags_a & 8) {
            if (call_dial_record_type_flag == 1)
                src += 7;
            else
                src += 5;
        }
        while (*src)
            *dst++ = *src++;
        memcpy(dial_class_entry_buf, buf, 0x34);
    }
}

void call_route_finalize(void)
{
    uint8_t sel;

    if (!(call_flags_a & 8))
        return;
    if (call_flags_8987 & 4)
        return;
    if (call_line_rec_in_use)
        return;
    if (call_cond_line_flg_bit3_clr()) {
        if (call_coin_route_pending)
            return;
        if (line_sub == 9)
            return;
    }
    sel = call_route_copy_digits();
    if (sel != 0xff) {
        if ((dial_class_variant == 0 && (call_class_rows[call_mode_arg_8951][0x1a] & 2)) ||
            (dial_class_variant == 1 && (call_class_rows[call_mode_arg_8951][0x1a] & 4)))
            call_route_rebuild_string(sel);
    }
    if (dial_pack_state_8aa1 == 2 && dial_class_enable_flag != 0)
        carrier_code_nibbles.w = call_class_table_lookup(call_mode_sel_code);
}

void call_route_rebuild_string(uint8_t sel)
{
    uint8_t buf[0x34];
    uint8_t *dst;
    uint8_t idx;

    if (sel == 0xff)
        return;
    memset_alt(buf, 0, 0x34);
    if (call_dial_record_type_flag == 1)
        idx = 7;
    else
        idx = 5;
    dst = buf;
    dial_digit_cursor = dial_digit_buf + idx;
    while (*dial_digit_cursor)
        *dst++ = *dial_digit_cursor++;
    call_flags_a &= 0xf7;
    call_route_index_sel = 0xff;
    if (dial_pack_state_8aa1 != 2 || dial_class_enable_flag == 0) {
        call_mode_sel_code = 0xff;
        dial_class_flags_8952 = 0;
    }
    call_route_buffers_init();
    memcpy(dial_digit_buf, buf, 0x34);
    dialstr_parse_prefix(dial_digit_buf);
    call_dial_rec_flags_build();
    call_dial_buffer_assemble();
}
