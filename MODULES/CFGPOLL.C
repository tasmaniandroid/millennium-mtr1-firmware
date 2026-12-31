/* CFGPOLL.C (MTR1 PBAXS05) -- window 1, 5796h-583Ah: config/statistics record initialisers.
 * 2 C function(s), ROM order.  MTR1 form of the 2.11 CFGPOLL module: the two config-block initialisers
 * (b340 first in ROM); the 2.11 CDR pending poll / timer status poll are not in this range.
 */
#include "TYPES.H"
#include "CDRRECT.H"
#include "CALLBUFS.H"
#include "GLOBALS.H"
#include "KUTIL.H"
#include "RNGREC.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
union index_image_hdr_u_v { uint16_t w; uint8_t *p; };
#define index_image_hdr (*(union index_image_hdr_u_v *)&index_image_hdr)   /* index_image_hdr: this module's view of the cell */

#include <STRING.H>   /* memcpy, memset: library calls */

/* ---- RAM this module uses (MTR1 layout; 2.11 names where the role matches) ---- */
   /* e96a  sealed index image (checksum byte); 0 = invalid */

/* ---- functions this module calls ---- */

/* ---- functions defined in this module ---- */
void config_blk_b340_init_cksum(void);
void config_blk_b2dc_init_cksum(void);

void config_blk_b340_init_cksum(void)
{
    call_stats_record_ptr.w = 0;
    memset((call_stats_record_buf.raw + 1), 0, 0x51);
    call_stats_record_buf.raw[1] = 0x38;
    memcpy((call_stats_record_buf.raw + 2), rtc_date_time_bytes.raw, 6);
    call_stats_record_buf.raw[0] = sum8_buf((call_stats_record_buf.raw + 1), 0x51);
    call_stats_record_ptr.p = call_stats_record_buf.raw;
    index_image_hdr.w = 0;
    index_image_rebuild_seal();
    ui_cardslot_flags.b.lo &= 0xfd;
}

void config_blk_b2dc_init_cksum(void)
{
    rec_b2d2_hdr.w = 0;
    memset(&startup_rec_b2db_buf[1], 0, 0x63);
    startup_rec_b2db_buf[1] = 0x25;
    memcpy(&startup_rec_b2db_buf[2], rtc_date_time_bytes.raw, 6);
    startup_rec_b2db_buf[0] = sum8_buf(&startup_rec_b2db_buf[1], 0x63);
    rec_b2d2_hdr.p = startup_rec_b2db_buf;
    ui_cardslot_flags.b.lo &= 0xfb;
}
