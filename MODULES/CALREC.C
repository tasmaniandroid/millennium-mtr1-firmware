/* CALREC.C (MTR1 PBAXS05) -- window 4, 54AEh-56FDh: call record setup / build / publish.
 * 4 C functions in ROM order: call_record_setup (call-start fields of the open call record), call_record_build
 * (dial digit fields of the record, packed), a module-local helper that packs the dialled digits buffer into
 * the record, call_record_publish (record header fields before it is posted).
 *
 * 2.11 counterpart: CALREC (call_record_setup, call_record_build, call_record_publish; 2.11 also has
 * call_slot_busy_check first, which MTR1 does not have).  MTR1 differences: call_phase_update_by_event takes two
 * arguments (the status pointer is gone) at 557Ah and 56C7h; call_record_build packs the digits through the
 * local helper 5656h (a single packed_digits_append_bcd call over the 14h-byte dial buffer; 2.11 selects between
 * three append variants); call_record_publish reads the byte at C043h directly where 2.11 calls
 * call_rec_tmp_nv_byte_copy, and its dial-record byte is 894Ah.
 */
#include "TYPES.H"
#include "CALLBUFS.H"
#include "CDRRECT.H"
#include "GLOBALS.H"
#include "AUXDEV.H"
#include "CALROUTE.H"
#include "DIGPACK.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
#define cdr_pin_digits_rec (*(cdr_pin_digits_rec_lv *)&cdr_pin_digits_rec)   /* this module's view of the cell */
#define cdr_card_digits2_rec (*(cdr_card_digits2_rec_lv *)&cdr_card_digits2_rec)   /* this module's view of the cell */
#define dial_digits (*(dial_digits_lv *)&dial_digits)   /* this module's view of the cell */
#define call_rec_dial_digits (*(call_rec_dial_digits_lv *)&call_rec_dial_digits)   /* this module's view of the cell */
#define rtc_date_time_bytes (*(rtc_date_time_bytes_lv *)&rtc_date_time_bytes)   /* this module's view of the cell */
#include <STRING.H>

/* declarations this module makes itself, in the order its ROM far-call table fixes */
extern void call_phase_update_by_event(uint8_t *p, uint8_t fl);

/* ---- RAM this module uses ---- */
typedef uint8_t cdr_pin_digits_rec_lv[2];
typedef uint8_t cdr_card_digits2_rec_lv[2];
typedef uint8_t dial_digits_lv[];
typedef uint8_t call_rec_dial_digits_lv[];
typedef uint8_t rtc_date_time_bytes_lv[];

/* ---- functions defined in this module ---- */
void call_record_setup(void);
void call_record_build(void);
void call_record_digits_pack(void);
void call_record_publish(void);

void call_record_setup(void)
{
    if (call_phase == 0x10) {
        dial_pack_flag_f930 = 0;
        cdr_accum_state_flags &= 0xfe;
        cdr_accum_state_flags |= 0x20;
        cdr_pin_digits_rec[0] = 0xee;
        cdr_pin_digits_rec[1] = 0xee;
        cdr_card_digits2_rec[0] = 0xee;
        cdr_card_digits2_rec[1] = 0xee;
    }
    opt_flag_set_bit7_cond();
    if (dial_pack_flag_f930 == 0)
        memcpy(cdr_card_digits_rec, card_digits, 0x0a);
    else
        memcpy(cdr_card_digits_rec, card_swipe_field_buf, 0x14);
    ram_u8_ee7c = 2;
    cdr_card_slot_aux_byte = card_slot_aux_byte;
    if (call_mode_flags_8985 & 2) {
        cdr_accum_state_flags |= 2;
        if (call_mode_flag_c4f7)
            dial_class_variant = 2;
        else
            dial_class_variant = 1;
    }
    cdr_call_record_byte = call_route_select_index(cdr_call_mode_code);
    if (call_flags_8aa3 & 2)
        cdr_accum_state_flags |= 0x10;
    if ((call_class_a_type & 0x0f) != 8)
        cdr_call_mode_code = call_class_a_type;
    else
        cdr_call_mode_code = (call_class_a_type & 0xf0) | 3;
    call_phase_update_by_event(&cdr_call_mode_code, 3);
    if (call_flags_8987 & 0x80)
        cdr_accum_state_flags |= 4;
    if (dial_pack_flags_8a9c & 0x40) {
        if (call_mode_flags_8985 & 2)
            cdr_accum_state_flags |= 8;
    }
}

void call_record_build(void)
{
    uint8_t buf[20];
    uint8_t c;

    if (call_mode_sel_code == 0xff) {
        if (call_route_index_sel == 0xff) {
            if (dial_class_variant == 2)
                c = rate_triple_0_cfg_a6b0;
            else
                c = 0;
        } else
            c = call_route_index_sel;
    } else
        c = call_mode_sel_code;
    if (call_mode_flags_8985 & 2)
        cdr_accum_state_flags |= 2;
    if (call_flags_8987 & 0x80)
        cdr_accum_state_flags |= 4;
    memset(dial_digits, 0xee, 10);
    memset(call_rec_dial_digits, 0xee, 10);
    memset(buf, 0x0e, 0x14);
    call_record_digits_pack();
    memcpy(call_rec_dial_digits, dial_digits, 10);
    cdr_call_record_byte = c;
}

void call_record_digits_pack(void)
{
    packed_digits_append_bcd(dial_digits, dial_digit_buf, 0x14);
}

void call_record_publish(void)
{
    call_rec_pub_const_3f = 0x3f;
    call_rec_pub_flag_bit1 = (call_mode_flags_8985 & 2) ? 1 : 0;
    if (call_rec_pub_flag_bit1) {
        if (call_mode_flag_c4f7)
            dial_class_variant = 2;
        else
            dial_class_variant = 1;
    }
    call_mode_param_ee22[0] = call_class_a_type;
    switch (call_class_a_type & 0xf) {
    case 0xb:
        call_mode_param_ee22[0] = call_dial_rec_byte;
        break;
    case 8:
        call_mode_param_ee22[0] = (call_class_a_type & 0xf0) | 3;
        break;
    }
    call_phase_update_by_event(&call_mode_param_ee22[0], 3);
    call_rec_pub_tmp_byte = call_rec_nv_byte_c043;
    call_rec_pub_route_index = call_route_select_index(call_mode_param_ee22[0]);
    memcpy(call_rec_pub_date6, rtc_date_time_bytes, 6);
    opt0_latched_set_if_on();
    call_rec_pub_flags |= 1;
}
