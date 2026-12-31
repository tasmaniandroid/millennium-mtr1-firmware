/* CARDSESS.C -- MTR1 (PBAXS05) window 14, 5000h-503Ah: card-session flag tests (card_sess_flags, 812Ch).
 * 3 C functions.  No 2.11 counterpart module: 2.11 has swipe_is_active in SWPCTL.C (here dial_pack_state_is_2
 * lives in window 8 and 5000h is the same test under the name the finished modules use for slot 3FC6) and has no
 * card_sess_flags tests.
 *
 * swipe_is_active    5000h  slot 3FC6   card_sess_flags bit 2 as 0/1
 * card_sess_flag1_test 500Eh slot 403E  re-reads the swipe sensors (which refresh card_cmd_enable_flag); with the
 *                                       enable flag clear, drops bit 1 (debit session); returns bit 1 as 0/1
 * card_sess_flag0_test 502Dh (no slot)  bit 0 as 0/1
 */
#include "TYPES.H"
#include "CARDSESS.H"
#include "GLOBALS.H"
#include "SWPSTATE.H"


/* ---- functions this module calls ---- */

uint8_t swipe_is_active(void)
{
    if (card_sess_flags & 4)
        return 1;
    return 0;
}

uint8_t card_sess_flag1_test(void)
{
    swipe_sensors_read();
    if (card_cmd_enable_flag == 0)
        card_sess_flags &= 0xfd;
    if (card_sess_flags & 2)
        return 1;
    return 0;
}

uint8_t card_sess_flag0_test(void)
{
    if (card_sess_flags & 1)
        return 1;
    return 0;
}
