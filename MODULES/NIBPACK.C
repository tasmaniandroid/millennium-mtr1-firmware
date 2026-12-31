/* NIBPACK.C (MTR1 PBAXS05) -- window 4, 53FFh-54ADh: nibble packer.
 * 1 C function: nibble_pack_digits(dst, src, n) stores the digit codes at src (one per byte) as packed nibbles
 * (high nibble first) into dst, stopping after n digits or at the end code 0Eh.  It is the inverse of
 * nibble_unpack and works on the nibbles of a record that is already filled (it only replaces the nibbles it
 * writes).
 *
 * 2.11 counterpart: none (the nearest 2.11 code is packed_digits_append_bcd in DIGPACK, which only overwrites
 * 0Eh fill nibbles and takes a 0 byte as its end).
 */
#include "TYPES.H"

/* ---- functions defined in this module ---- */
void nibble_pack_digits(uint8_t *dst, uint8_t *src, uint8_t n);

void nibble_pack_digits(uint8_t *dst, uint8_t *src, uint8_t n)
{
    uint8_t i = 0;

    while (n > 0 && *src != 0x0e) {
        if (i & 1) {
            *dst = *dst & 0xf0;
            *dst++ |= *src;
        } else {
            *dst = *dst & 0x0f;
            *dst = (*src << 4) | *dst;
        }
        i++;
        n--;
        src++;
    }
}
