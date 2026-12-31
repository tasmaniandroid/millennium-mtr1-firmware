/* CFGEEP.C -- MTR1 (PBAXS05) window 11, 74A0h-75D3h: serial EEPROM word access.  2 C functions (the clock and
 * clock-low latch pulses), the rest hand assembly.
 * 2.11 counterpart: CFGEEP.C, whose assembly part (eeprom_read_words / eeprom_read_words_rel_far,
 * eeprom_write_word, eeprom_deselect, eeprom_send_cmd, eeprom_shift_out_word, eeprom_shift_out_bits) is the same
 * code here; the C half of 2.11 (config_save, config_verify_word, config_read_range, config_validate,
 * config_block_rw) is object CFGWRBK in this ROM.  eeprom_read_words (74A0h) jumps into the body of
 * eeprom_read_words_rel_far (74CFh) and so belongs to this module (in 2.11 both labels sit in one routine).
 * MTR1 differences: the data input is bit 3 of port 80h (2.11 port 40h), the data-out / chip-enable bit is port 40h
 * bit 0 (read-modify-write with in0/out0; 2.11 shadow port41_out_shadow with out0 41h), the chip-select latch is
 * port 60h through the shadow port40_out_shadow F450h (2.11 port 40h), the clock line is port 41h bit 0 (2.11 port
 * 42h bit 7 with the shadow F452h); no `di` in eeprom_deselect / eeprom_clock_bit / eeprom_sk_low; the command is
 * one 8-bit word after the start bit (2.11 two words).
 */
#include "TYPES.H"
#include "CPUZ180.H"

/* eeprom_read_words (74A0h), eeprom_read_words_rel_far (74B9h), unnamed write enable/disable (7504h),
   eeprom_write_word (7524h), eeprom_deselect (7565h) -- hand assembly, ASM\CFGEEP.ASI */
#asm
	.cseg
	.include	"ASM\CFGEEP.ASI"
#endasm

/* 757Eh: raise and drop the serial clock line (port 41h bit 0) */
void eeprom_clock_bit(void)
{
    out0(0x41, in0(0x41) | 1);
    nop();
    nop();
    _asm ("\tand\ta,0feh\n\tout0\t(41h),a");
}

/* 758Eh: serial clock line low */
void eeprom_sk_low(void)
{
    out0(0x41, in0(0x41) & 0xfe);
    nop();
    nop();
}

/* eeprom_send_cmd (7599h), eeprom_shift_out_word (75BDh), eeprom_shift_out_bits (75C3h) -- hand assembly */
#asm
	.cseg
	.include	"ASM\CFGEEP_3.ASI"
#endasm
