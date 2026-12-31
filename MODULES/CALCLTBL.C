/* CALCLTBL.C (MTR1 PBAXS05) -- window 4, 529Bh-53FEh: call class table scan and lookup.
 * 2 C functions in ROM order: call_class_table_scan (find a class record by its 16-bit code, returns the record
 * id), call_class_table_lookup (find a class record by id, returns its 16-bit code).  Both also set the flags
 * cell and the matched-record index.
 *
 * 2.11 counterpart: CALCLTBL (call_class_table_scan, call_class_table_lookup).  MTR1 differences: the table is
 * call_class_rows (a6b1h, records of 20h bytes, 15h of them; 2.11 rec33_table, 21h records of 21h bytes), the
 * flags byte is at +1Bh (2.11 +1Ch), the flags cell is 8952h.
 */
#include "TYPES.H"
#include "GLOBALS.H"

/* ---- RAM this module uses ---- */

/* ---- functions defined in this module ---- */
uint8_t call_class_table_scan(uint16_t code);
uint16_t call_class_table_lookup(uint8_t code);

uint8_t call_class_table_scan(uint16_t code)
{
    uint8_t r = 0xff;
    uint8_t i;
    uint16_t x;
    uint16_t w;
    dial_class_flags_8952 = 0;
    for (i = 0; i < 0x15; i++) {
        ((uint8_t *)&w)[0] = call_class_rows[i][1];
        ((uint8_t *)&w)[1] = call_class_rows[i][2];
        x = w;
        if (x == code) {
            r = call_class_rows[i][0];
            dial_class_flags_8952 = call_class_rows[i][0x1b];
            call_mode_arg_8951 = i;
            break;
        }
    }
    return r;
}

uint16_t call_class_table_lookup(uint8_t code)
{
    uint16_t result = 0;
    int      i;
    uint16_t w;

    dial_class_flags_8952 = 0;
    if (code == 0xff)
        return result;
    for (i = 0; i < 0x15; i++) {
        if (code == call_class_rows[i][0]) {
            ((uint8_t *)&w)[0] = call_class_rows[i][1];
            ((uint8_t *)&w)[1] = call_class_rows[i][2];
            result = w;
            dial_class_flags_8952 = call_class_rows[i][0x1b];
            call_mode_arg_8951 = (uint8_t)i;
            break;
        }
    }
    return result;
}
