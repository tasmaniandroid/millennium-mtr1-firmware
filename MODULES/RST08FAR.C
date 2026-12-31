/* RST08FAR.C (MTR1 PBAXS05) -- RST 08h far-call trampoline (window 10, 7F98h-7FFEh).
 * 0 C function(s), 3 assembly routine(s) in one fragment.  No 2.11 counterpart.
 * The reset-vector table jumps from 0008h to the jump veneer 4638h, which lands on rst08_far_call.
 * See ASM\RST08FAR.ASI for the frame protocol.
 */
/* public names in the order the ROM's far-call table lists them */
#asm
	.public	_RST08_FAR_CALL
#endasm

/* rst08_far_call (w10:7f98), rst08_far_return (w10:7fd6), rst08_fetch_target (w10:7ff6) -- hand assembly */
#asm
	.cseg
	.include	"ASM\RST08FAR.ASI"
#endasm
