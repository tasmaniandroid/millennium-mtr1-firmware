/* VFDDRV.C -- VFD low-level driver: byte write, status read, put char/int, cursor, clear screen.
 * 10 C functions (the low-level byte/cursor/delay routines are far, in window 3).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "UI.H"
#include "CARD.H"
#include "GLOBALS.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "KUTIL.H"
extern void error_report();   /* K&R: the ROM callers push default-promoted words */
#include "VFDDRV.H"

/* ---- functions this module calls ---- */
extern void delay_loop_alt();

/* ---- functions defined in this module ---- */
void vfd_put_char(uint8_t ch);
void vfd_put_int_base(int value, int base, uint8_t width);
void put_nibble_glyph(uint8_t v);
void vfd_set_cursor(uint8_t col);
void vfd_col_save(void);
void vfd_col_restore(void);
void vfd_clear_screen(void);
void vfd_clear_line(uint8_t row);
void vfd_last_char_reset(void);
void vfd_ctrl_cmd(uint8_t code, uint8_t arg);

void vfd_put_char(uint8_t ch)
{
    vfd_write_byte(ch);
    delay_loop_alt(10);
    vfd_column++;
}

void vfd_put_int_base(int value, int base, uint8_t width)
{
    char    buf[16];
    uint8_t n;
    uint8_t neg;
    int     v;

    v = value;
    neg = 0;
    if (base < 0) {                  /* negative base = signed conversion */
        neg = 1;
        if (value < 0)
            v = -value;
        else
            neg = 0;
        base = -base;
    }
    if (base < 2 || base > 16)
        return;
    n = 0;
    while (v != 0) {
        buf[n++] = *(char *)(0x14a + (uint8_t)v % base);   /* digit table "0123456789ABCDEF" @014a */
        v = v / base;
        if (width != 0 && (uint8_t)(n + neg) >= width)
            break;
    }
    if (neg)
        vfd_put_char('-');
    while (width-- > n)
        vfd_put_char('0');
    while (n != 0)
        vfd_put_char(buf[--n]);
}

/* put_nibble_glyph: a put routine between vfd routines -- the ROM places it here (link order kept) */

void put_nibble_glyph(uint8_t v)  { vfd_put_char(vfd_glyph_tab[v]); }

void vfd_set_cursor(uint8_t col)
{
    /* fold the store into the call arg so col (left in A) is reused, not reloaded from (ix+4) */
    vfd_write_cursor(vfd_column = col);
    delay_loop_alt(4);
}

void vfd_col_save(void)
{
    vfd_col_saved = vfd_column;
}

void vfd_col_restore(void)
{
    vfd_set_cursor(vfd_column = vfd_col_saved);
}

void vfd_clear_screen(void)
{
    vfd_write_byte(VFD_CLEAR);
    delay_loop_alt(0x38);
    vfd_set_cursor(0);
}

void vfd_clear_line(uint8_t row)
{
    uint8_t i;
    vfd_set_cursor((uint8_t)(row * VFD_COLS));  
    for (i = 0; i < VFD_COLS; i++)
        vfd_put_char(' ');
    vfd_set_cursor((uint8_t)(row * VFD_COLS));
}

void vfd_last_char_reset(void)    { vfd_last_cmd = 0xff; }

void vfd_ctrl_cmd(uint8_t code, uint8_t arg)
{
    if (vfd_last_cmd != code || code == 0x16) {
        /* fold the store into the call arg so code (in A) is reused, not reloaded from (ix+4) */
        vfd_write_byte(vfd_last_cmd = code);
        switch (code) {
        case 0x11: case 0x12: delay_loop_alt(0x0c); break;
        case 0x13: case 0x14: delay_loop_alt(0x0a); break;
        case 0x16:                                   /* two-byte command */
            delay_loop_alt(9);
            vfd_write_byte(arg);
            delay_loop_alt(7);
            break;
        case 0x15: case 0x17: delay_loop_alt(9); break;
        default:
            error_report(0x51);
            error_report(0x2030);
        }
    }
}
