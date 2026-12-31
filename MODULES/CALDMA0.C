/* CALDMA0.C -- no-tariff zero-rate call end check; DMA0 end interrupt (window 1 tail, 7F9Fh-7FF2h).
 * 2 C functions, 1 assembly routine.  No 2.11 shape match.
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "CARDSLOT.H"
#include "NCCPROV.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"

/* MTR1 cell (8C40h): the per-unit call rate amount; compared against call_credit_remaining in the tariff
   accumulator (w07:617Fh) and tested for nonzero in w01:7BE6h. */

/* ---- functions defined in this module ---- */
uint8_t call_no_tariff_zero_rate_end(void);
void ret_stub_w01_7ff2(void);

/* With no usable tariff (ui_prompt_mode_flags 4000h, set by the 2.11-style tariff prime failure) and a zero
   unit rate, flag the call for ending (call_flags_a bit 0, as the 2.11 callers do before call_end_request_post)
   and report it. */
uint8_t call_no_tariff_zero_rate_end(void)
{
    if ((ui_prompt_mode_flags & 0x4000) && call_tariff_unit_rate == 0) {
        call_flags_a |= 1;
        return 1;
    }
    return 0;
}

/* dma0_stop_post (w01:7fc1) -- hand assembly, ASM\CALDMA0.ASI */
#asm
	.cseg
	.include	"ASM\CALDMA0.ASI"
#endasm

/* ret_stub_w01_7ff2: an empty routine closing the module (no references) */
void ret_stub_w01_7ff2(void)
{
}
