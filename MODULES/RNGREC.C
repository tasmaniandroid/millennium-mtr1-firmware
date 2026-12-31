/* RNGREC.C (MTR1 PBAXS05) -- window 1, 583Bh-58F2h: index image rebuild + seal.
 * 1 C function.  The 2.11 RNGREC routine index_image_rebuild_seal; MTR1 builds the image in RAM (2.11 writes it
 * to the ring by DMA).  The 2.11 RNGREC family continues in the next object (ring_append_record 58F3h ...).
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

/* ---- functions defined in this module ---- */
void index_image_rebuild_seal(void);

void index_image_rebuild_seal(void)
{
    uint8_t i;
    if (!(ring_flags_c674 & 2))
        return;
    memset(&index_image.tag, 0, 0x2d1);
    index_image.tag = 0x39;
    memcpy(index_image.stamp, rtc_date_time_bytes.raw, 6);
    for (i = 1; i < 12; i++) {
        if (call_class_rows[i][0] != 0)
            index_image.rec[i].cls = call_class_rows[i][0];
        else
            index_image.rec[i].cls = 0xfe;
    }
    index_image.rec[11].cls = 0xff;
    index_image.cksum = sum8_buf(&index_image.tag, 0x2d1);
    index_image_hdr.p = &index_image.cksum;
}
