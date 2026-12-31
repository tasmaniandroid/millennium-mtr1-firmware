/* SIONCC1.C -- ASCI1 interrupt entry, tx-int enable/next byte and rate config, NCC rx parse/timeout,
 * CRC16 byte update / buffer CRC (MTR1 PBAXS05, window 3 7CA7h-7FE0h).
 * 1 C function(s), 8 assembly routine(s).  The CRC table is the resident crc16_arc_res_tbl (MTR1 has no
 * bank-03 copy of the table nor of the slot-end word that follows it in 2.11).
 */
/* Z180 port numbers for the in0/out0 intrinsics */
#asm
STAT1	.equ	005h
#endasm

#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "NCC.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "Z180.H"

#include "CONST_TA.H"   /* resident CONST pool objects: one declaration each */
#include "SIONCC1.H"

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void asci1_tx_int_enable(void);

/* asci1_isr (03:7ca7; 2.11 b03_gap_5000) -- hand assembly, ASM\SIONCC1.ASI */
#asm
	.cseg
	.include	"ASM\SIONCC1.ASI"
#endasm

void asci1_tx_int_enable(void)
{
    di();
    out0(STAT1, (uint8_t)((in0(STAT1) | 0x01) & 0xfb));
    modem_asci1_tx_next_byte();
    ei();
}

/* modem_asci1_tx_next_byte (03:7cf4): hand-written routine in ASM\SIONCC_2.ASI, given a C definition here so the
 * call from asci1_tx_int_enable stays local (an .extern would give it a far-call veneer, which the ROM does not
 * have); the fragment holds its body without the entry label and the final ret. */
void modem_asci1_tx_next_byte(void)
{
#asm
	.include	"ASM\SIONCC_2.ASI"
#endasm
}

/* ncc_rx_timeout_reset_state (03:7d3f) -- hand assembly, ASM\SIONCC_3.ASI */
#asm
	.cseg
	.include	"ASM\SIONCC_3.ASI"
#endasm

/* ncc_rx_parse_byte (03:7d85) -- hand assembly, ASM\SIONCC_4.ASI */
#asm
	.cseg
	.include	"ASM\SIONCC_4.ASI"
#endasm

/* ncc_rx_err_post_code7 (03:7f49; 2.11 b03_gap_5284) -- hand assembly, ASM\SIONCC_5.ASI */
#asm
	.cseg
	.include	"ASM\SIONCC_5.ASI"
#endasm

/* asci1_set_rate_cfg (03:7f5c) -- hand assembly, ASM\SIONCC_6.ASI */
#asm
	.cseg
	.include	"ASM\SIONCC_6.ASI"
#endasm

/* crc16_update_byte (03:7f7a) -- hand assembly, ASM\SIONCC_7.ASI */
#asm
	.cseg
	.include	"ASM\SIONCC_7.ASI"
#endasm

/* crc16_table_calc (03:7f94-7fe0) -- hand assembly, ASM\SIONCC_8.ASI */
#asm
	.cseg
	.include	"ASM\SIONCC_8.ASI"
#endasm
