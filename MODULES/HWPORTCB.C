/* HWPORTCB.C -- MTR1 (PBAXS05) window 8, 61BCh-692Bh: line control -- port 40h line-relay bits (written through
 * io_port_store_byte, port 60h), the three line-relay sequence tasks (0Dh/0Eh/0Fh), timer/tone slot arm/disarm,
 * the 200-tick line timeout check and the line hook seize.
 * 2.11 counterpart: LINCTL.C (same function order).  One module (two objects of the object table): 6288h calls the
 * slotless line_hook_seize (68FAh) and 6560h the slotless p40_clear_bit1_sync_aux (61F0h).
 * MTR1 differences: the 2.11 di/modem-register/ei wrappers are plain "port 40h shadow bit, io_port_store_byte(0x60)";
 * p40_set_bits_0_1_2 (61A0h) is a separate object (CALCDRPB, veneer 41B8h) and is called near.
 */
#include "TYPES.H"
#include "SLOTTAB.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "APDUFN.H"
#include "HW.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "CALL.H"
#include "AUXDEV.H"
#include "KTIME.H"
#include "PERTXQ.H"
#include "SIOCSIO.H"
#include "BUFRING.H"
#include "LINCTL.H"
#include "CONST_TA.H"   /* slot_bit_tbl */
/* prototypes from KIPC.H, which this module does not include (it declares some of
   their functions with the shape its ROM code was compiled against) */
extern void task_block(uint16_t);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_flags_mask_sig_wrap(uint16_t a);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_set_flags_cur(uint8_t timer, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */

/* ---- functions this module calls ---- */
extern void evt_bcast_pending_set(uint16_t);

/* ---- RAM cells and constants not in the headers ---- */

/* ---- functions defined in this module ---- */
void port40_clear_bits_0_2(void);
void p40_clear_bit1_sync_aux(void);
void port40_set_bits_0_1(void);
void p40_set_bit0_clear_bit2(void);
void p40_clear_bit0_clear_bit2(void);
uint16_t line_relay_seq_9129_release(uint16_t unused);
uint16_t line_relay_seq_912a_engage(uint16_t unused);
void line_relay_seq_912a_bits_0_2(void);
uint16_t line_relay_seq_9128_release(uint16_t unused);
void line_relay_seq_clear_bits12(void);
void slot_arm(uint8_t a, uint8_t b, uint8_t c);
void slot_disarm(uint8_t idx);
uint8_t line_timeout_200tick_check(uint8_t flags);
void line_hook_seize(void);

void port40_clear_bits_0_2(void)
{
    irq_disable();
    io_port_store_byte(0x60, port40_out_shadow &= 0xfe);
    port40_out_shadow &= 0xfb;
    io_port_store_byte(0x60, port40_out_shadow);
    crit_exit_keep_ix();
}

void p40_clear_bit1_sync_aux(void)
{
    irq_disable();
    io_port_store_byte(0x60, port40_out_shadow &= 0xfd);
    if (ui_dial_flag0_test())
        aux_dev_ctrl_lines_clear();
    crit_exit_keep_ix();
}

void port40_set_bits_0_1(void)
{
    irq_disable();
    io_port_store_byte(0x60, port40_out_shadow |= 0x02);
    if (ui_dial_flag0_test())
        aux_dev_ctrl_lines_set();
    crit_exit_keep_ix();
}

void p40_set_bit0_clear_bit2(void)
{
    irq_disable();
    port40_out_shadow |= 0x01;
    port40_out_shadow &= 0xfb;
    io_port_store_byte(0x60, port40_out_shadow);
    crit_exit_keep_ix();
}

void p40_clear_bit0_clear_bit2(void)
{
    irq_disable();
    port40_out_shadow &= 0xfe;
    port40_out_shadow &= 0xfb;
    io_port_store_byte(0x60, port40_out_shadow);
    crit_exit_keep_ix();
}

uint16_t line_relay_seq_9129_release(uint16_t unused)
{
    if (event_grp23.w & 1) {
        line_relay_seq_state_86e1 = 1;
        task_block(TASK_RELAY_SEQ_B);
        sig929d_set_bits(TASK_RELAY_SEQ_A, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_86e1) {
    case 1:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            p40_clear_bit1_sync_aux();
            dla_handoff_status = 4;
            line_relay_seq_state_86e1 = 2;
        } else {
            error_report(0x2048);
            break;
        }
        if (ui_dial_flag0_test())
            port40_clear_bits_0_2();
        port40_clear_bits_0_2();
        task_set_flags_cur(1, 2);
        line_relay_seq_state_86e1 = 3;
        break;
    case 3:
        if (event_grp0.b.ctl_events & 1) {
            evt_bcast_pending_set(2);
            sig929d_clear_bits(TASK_RELAY_SEQ_A, 0x20);
            task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
            line_relay_seq_state_86e1 = 0;
            line_hook_seize();
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(TASK_RELAY_SEQ_A, 0x20);
        task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
        line_relay_seq_state_86e1 = 0;
        break;
    }
done:
    return 0;
}

uint16_t line_relay_seq_912a_engage(uint16_t unused)
{
    if (ui_dial_flag012_test()) {
        if (call_state == 0x0d || call_state == 0x0b || call_state == 9) {
            if (craft_session_active == 1) {
                line_relay_seq_912a_bits_0_2();
                return 0;
            }
        }
    }
    if (event_grp23.w & 1) {
        line_relay_seq_state_86e2 = 1;
        sig929d_set_bits(TASK_RELAY_SEQ_B, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_86e2) {
    case 1:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            p40_set_bits_0_1_2();
            line_relay_seq_state_86e2 = 2;
        } else {
            error_report(0x2048);
            break;
        }
        port40_set_bits_0_1();
        line_relay_seq_state_86e2 = 3;
        port40_clear_bits_0_2();
        task_set_flags_cur(1, 2);
        line_relay_seq_state_86e2 = 4;
        break;
    case 4:
        if (event_grp0.b.ctl_events & 1) {
            dla_handoff_status = 0;
            line_timeout_200tick_check(0x80);
            evt_bcast_pending_set(2);
            sig929d_clear_bits(TASK_RELAY_SEQ_B, 0x20);
            line_relay_seq_state_86e2 = 0;
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(TASK_RELAY_SEQ_B, 0x20);
        line_relay_seq_state_86e2 = 0;
        break;
    }
done:
    return 0;
}

void line_relay_seq_912a_bits_0_2(void)
{
    if (event_grp23.w & 1) {
        line_relay_seq_state_86e2 = 0;
        task_block(TASK_RELAY_SEQ_A);
        sig929d_set_bits(TASK_RELAY_SEQ_B, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_86e2) {
    case 0:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            irq_disable();
            port40_out_shadow |= 5;
            io_port_store_byte(0x60, port40_out_shadow);
            crit_exit_keep_ix();
            task_set_flags_cur(1, 4);
            line_relay_seq_state_86e2 = 2;
        } else {
            error_report(0x2048);
        }
        break;
    case 1:
        if (event_grp0.b.ctl_events & 1) {
            evt_bcast_pending_set(2);
            task_flags_mask_sig_wrap(TASK_RELAY_SEQ_A);
            sig929d_clear_bits(TASK_RELAY_SEQ_B, 0x20);
            line_relay_seq_state_86e2 = 0;
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            irq_disable();
            io_port_store_byte(0x60, port40_out_shadow |= 2);
            crit_exit_keep_ix();
            line_relay_seq_state_86e2 = 1;
            task_set_flags_cur(1, 4);
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(TASK_RELAY_SEQ_B, 0x20);
        task_flags_mask_sig_wrap(TASK_RELAY_SEQ_A);
        line_relay_seq_state_86e2 = 0;
        break;
    }
done:
    return;
}

uint16_t line_relay_seq_9128_release(uint16_t unused)
{
    if (ui_dial_flag012_test()) {
        if (call_state == 0x0d || call_state == 0x0b || call_state == 9) {
            if (craft_session_active == 1) {
                line_relay_seq_clear_bits12();
                return 0;
            }
        }
    }
    if (event_grp23.w & 1) {
        line_relay_seq_state_86e0 = 1;
        task_block(TASK_RELAY_SEQ_B);
        sig929d_set_bits(TASK_RELAY_SEQ_C, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_86e0) {
    case 1:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            p40_clear_bit1_sync_aux();
            dla_handoff_status = 4;
            if (call_state == 0x10 && call_cfg_flag_df12)
                task_set_flags_cur(1, 0x14);
            else
                task_set_flags_cur(1, 2);
            line_relay_seq_state_86e0 = 2;
        } else {
            error_report(0x2048);
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            evt_bcast_pending_set(2);
            sig929d_clear_bits(TASK_RELAY_SEQ_C, 0x20);
            task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
            line_relay_seq_state_86e0 = 0;
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(TASK_RELAY_SEQ_C, 0x20);
        task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
        line_relay_seq_state_86e0 = 0;
        break;
    }
done:
    return 0;
}

void line_relay_seq_clear_bits12(void)
{
    if (event_grp23.w & 1) {
        line_relay_seq_state_86e0 = 0;
        task_block(TASK_RELAY_SEQ_B);
        sig929d_set_bits(TASK_RELAY_SEQ_C, 0x20);
        goto done;
    }
    switch (line_relay_seq_state_86e0) {
    case 0:
        if (event_grp0.b.line_call_status_flags & 0x80) {
            irq_disable();
            io_port_store_byte(0x60, port40_out_shadow &= 0xfd);
            crit_exit_keep_ix();
            task_set_flags_cur(1, 2);
            dla_handoff_status = 4;
            line_relay_seq_state_86e0 = 1;
        } else {
            error_report(0x2048);
        }
        break;
    case 1:
        if (event_grp0.b.ctl_events & 1) {
            irq_disable();
            port40_out_shadow &= 0xfb;
            io_port_store_byte(0x60, port40_out_shadow);
            crit_exit_keep_ix();
            line_relay_seq_state_86e0 = 2;
            task_set_flags_cur(1, 2);
        }
        break;
    case 2:
        if (event_grp0.b.ctl_events & 1) {
            evt_bcast_pending_set(2);
            sig929d_clear_bits(TASK_RELAY_SEQ_C, 0x20);
            task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
            line_relay_seq_state_86e0 = 0;
        }
        break;
    default:
        error_report(0x2048);
        sig929d_clear_bits(TASK_RELAY_SEQ_C, 0x20);
        task_flags_mask_sig_wrap(TASK_RELAY_SEQ_B);
        line_relay_seq_state_86e0 = 0;
        break;
    }
done:
    return;
}

/* slot_arm (677Ch, 245 B).  Once the one hand-assembly exception of this tree: compiled against the 2.11-era declarations,
 * SC180 1.60d emitted the second store of the first statement three bytes short of the ROM.  With the cells at their MTR1
 * types (slot_cfg_c693 uint8_t[5][3] inside route_entry_pool, slot_tab struct slot_ent[4]) the C text compiles to the ROM's
 * bytes (NOTES.TXT "Compiler floor"). */
void slot_arm(uint8_t a, uint8_t b, uint8_t c)
{
    /* no locals: every slot_tab[a] / slot_cfg_c693[c] is re-indexed, as in the ROM */
    slot_tab[a].type = slot_tab[a].cfg5 = slot_cfg_c693[c][0];
    slot_tab[a].flag = 0;
    slot_tab[a].arg = b;
    slot_tab[a].zero3 = 0;
    slot_tab[a].cfg6 = slot_cfg_c693[c][1];
    slot_tab[a].zero4 = 0;
    slot_tab[a].cfg7 = slot_cfg_c693[c][2];
    line_slot_arm_tick = cur_task_id;
    slot_armed_mask |= slot_bit_tbl[a];
    slot_any_armed_flag = 1;
}

void slot_disarm(uint8_t idx)
{
    if (idx == 0xff) {
        slot_armed_mask = 0;
        slot_any_armed_flag = 0;
    } else {
        /* fold the mask into the test so the masked value in A is reused, not reloaded */
        if ((slot_armed_mask &= (uint8_t)~slot_bit_tbl[idx]) == 0)
            slot_any_armed_flag = 0;
    }
}

uint8_t line_timeout_200tick_check(uint8_t flags)
{
    uint16_t el;
    if (flags & 0x80)
        line_timeout_tick_ref = tick_get();
    if (flags & 0x40) {
        if ((el = tick_elapsed(line_timeout_tick_ref)) >= 200)
            return 1;
        task_set_flags_cur(3, (uint16_t)(200 - el));   /* 0629(3, remaining) [role inferred] */
    }
    return 0;
}

/* line_hook_seize: periph command 27h, mark the line seized, port 40h bit 0 on (the mirror of line_hook_release,
   w8:692c) */
void line_hook_seize(void)
{
    periph_txq_put_char(0x27);
    line_hook_flag_a = 1;
    line_hook_flag_b = 1;
    line_seize_flags = 0;
    irq_disable();
    io_port_store_byte(0x60, port40_out_shadow |= 1);
    crit_exit_keep_ix();
}
