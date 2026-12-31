/* UIDISP.C -- MTR1 (PBAXS05) window 0, 5000h-7806h: UI message tables, display helpers (packed nibbles,
 * formatted amounts, time digits, text lines) and the two-slot UI screen state machine (task 13h).
 * 2.11 counterpart: UIDISP.C (same functions; the message tables sit at the START of the module here).
 */
#include "TYPES.H"
#include "BUFPOOL.H"
#include "RAMBLKS.H"
#include "CARDSLOT.H"
#include "RAMVIEWS.H"
#include "CFGTYPE.H"
#include "APDUFN.H"
#include "KERNEL.H"
#include "CARD.H"
#include "GLOBALS.H"
#include "UI.H"
#include "AUXDEV.H"
#include "CFGSEL.H"
#include "EVTFLAG.H"
#include "LRCSTATE.H"
#include "MSGQ.H"
#include "PERTXQ.H"
#include "RATTARIF.H"
#include "TMRSLOT.H"
#include "UIDISP.H"
#include "VFDDRV.H"

/* this module's views of cells it reads at another type (the definition's type is in GLOBALS.H) */
#define call_period_charge (*(int16_t *)&call_period_charge)   /* this module's view of the cell */
#define call_amount_long (*(int32_t *)&call_amount_long)   /* this module's view of the cell */
/* prototypes from FARFETCH.H, KIPC.H, which this module does not include (it declares their functions
   with the shapes its ROM code was compiled against, as the 2.11 module does) */
extern void task_set_flags(uint8_t task, uint8_t idx, uint16_t ticks);   /* hand asm, RESIDENT/KIPC.ASM */
extern void task_clear_byte6(uint16_t a, uint16_t b);
extern void task_clear_flags(uint16_t a, uint16_t b);
extern void task_set_flags_cur();
extern void task_signal();

/* one UI screen slot: header + two field entries (2.11 has four) -- 12 bytes */
struct tpl_ent { uint8_t a; uint8_t b; uint8_t *p; };     /* a = field kind, b = column, p = value */


/* amount display format: currency symbol, minimum width, decimals, flags
   (bit0 = record valid, bit1 = symbol after the digits, bit2 = column is the left edge) */


/* prompt-id -> message text (lists end in a zero entry) */
struct ui_prompt_ent { uint8_t id; const char *msg; };

/* ---- RAM / resident CONST this module uses (MTR1 cells) ---- */

extern const char ui_prompt_en_7841[11][41];      /* defined below, 7841h */
extern const char ui_prompt_es_7a04[10][41];      /* defined below, 7A04h */

/* ---- functions defined in this module ---- */
void display_put_packed_nibbles(const uint8_t *s);
void amount_print_dollars(int v, int col);
void amount_print_fmt(int32_t v, int col);
void display_class_text_line20(void);
void display_format_time_digits(uint32_t *p, uint8_t mode);
void ui_slots_reset_task13(void);
void ui_slot_init(struct tpl *s, uint16_t st);
void ui_slot_fill_template(struct tpl *t, uint8_t op);
void ui_primary_slot_set(uint16_t st, uint8_t b);
void ui_state_post_notify(uint16_t st, uint8_t b, uint16_t ticks);
void ui_render_slots(uint8_t mask);
void ui_state_set_ex(uint16_t st, uint8_t b);
void ui_state_set(uint16_t st);
void display_text_line_from_tbl(uint8_t row, uint16_t v);
void display_text_line_ab08_tbl();
void ui_state_set_notify(uint16_t st, uint8_t b, uint16_t ticks);
void ui_task_start_reset(void);
void ui_secondary_slot_set(uint16_t st, uint8_t bits, uint8_t b);
void ui_secondary_state_set(uint16_t st, uint8_t bits, uint8_t b);
void ui_secondary_slot_show(uint16_t st, uint8_t bits, uint8_t b);
void ui_primary_slot_show(void);
int ui_task_handler(int unused);
uint8_t ui_prompt_lookup(uint16_t id, uint8_t *idx);

/* ui_msg_en_5000 / ui_msg_es_59d8: 63 two-line (2 x 20 chars) messages per language, typed data at
   their ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char ui_msg_en_5000[63][40] = {
    "Enter PIN:     \270\270\270\270\270\267=FIX,*=SAVE,#=STOP ",
    "Please use key now  & open the terminal ",
    "  Maintenance mode  *   Please wait    *",
    "Enter op code:   \270\270\270\267=FIX,*=SAVE,#=STOP ",
    "Not a valid opcode        Try again     ",
    "Last code not saved Maximum of 8 codes  ",
    "Use *=MENU,#=INSTALLor dial item number ",
    "Not installed       Use # to INSTALL    ",
    "Menu selection:  \270\270\270\267 = FIX             ",
    "Not a valid menu    item. Try again     ",
    "C.O.  line check    Go offhook          ",
    "Checking C.O.       connection          ",
    "Go back onhook                          ",
    "   \270\270\270-\270\270\270-\270\270\270\270     Enter line tel. num ",
    "   XXX-XXX-XXXX      Use \267= FIX, *= SAVE",
    "                      Enter ALL digits  ",
    "   \270\270\270\270\270\270\270\270\270\270       Enter serial number ",
    "                    Enter NCC tel.number",
    "Answer detect check Go offhook          ",
    "Checking answer     detection           ",
    "Press * to start NCC     download       ",
    "*   Please wait    *                    ",
    "                    Fix Number\077  *=Y,#=N",
    "Download in progress*   Please wait    *",
    "Go offhook,press allbuttons, then onhook",
    "Card reader problem Check for blockage  ",
    "Sensor error. Try   cleaning or replace ",
    "Clean and try again May need replacement",
    "Install is complete  close terminal now ",
    "227.Check cardreaderUse 1= DO IT, *=NEXT",
    "546. Check C.O. lineUse 1= DO IT, *=NEXT",
    "347. Check display  Use 1= DO IT, *=NEXT",
    "539. Check dialpad  Use 1= DO IT, *=NEXT",
    "225.Make/Answer callUse 1= DO IT, *=NEXT",
    "835.Show tel. numberUse 1= DO IT, *=NEXT",
    "                    To continue, press *",
    "622. Show NCC numberUse 1= DO IT, *=NEXT",
    "673. Enter op codes Use 1= DO IT, *=NEXT",
    "369. Force download Use 1= DO IT, *=NEXT",
    "732. Call records   Use 1= DO IT, *=NEXT",
    "Call records presentPress * for NCC call",
    "No call records     To continue, press *",
    "688. Out of service Use 1= DO IT, *=NEXT",
    "Press 1=card reader 2=coin, 3=whole set ",
    "Message activated   Op code sent to NCC ",
    "274. VFD brightness Use 1= DO IT, *=NEXT",
    "Choose level: 1=100%2 = 75%, 3 = 50%    ",
    "636. Check memory   Use 1= DO IT, *=NEXT",
    "Completed:          To continue, press *",
    "Failed:             Press * to try again",
    "349. Fix tel. numberUse 1= DO IT, #=BACK",
    "                    Go onhook when done ",
    "Deposit a           calibration coin    ",
    "Deposit a coin      to test escrow unit ",
    "264. Check coin unitUse 1= DO IT, *=NEXT",
    "Not a valid PIN     Access denied       ",
    "Memory errors       Attempting reboot   ",
    "737. Fix string     Use 1= DO IT, #=BACK",
    "                     Use \267= FIX, *= SAVE",
    "362. Fix NCC number Use 1= DO IT, #=BACK",
    "                    Enter predial string",
    "324. Output debug   Use 1= DO IT, #=BACK",
    "267.Answer DetectionUse 1= DO IT, *=NEXT",
};
const char ui_msg_es_59d8[63][40] = {
    "Ingrese Clave: \270\270\270\270\270\267=CAMB,*=GRAB,#=PARA",
    "Use la llave ahora yabra el terminal    ",
    "* Por favor, espere*  El Mantenimiento  ",
    "Marque cod. Op.: \270\270\270\267=CAMB,*=GRAB,#=PARA",
    "C\261digo inv\242lido     Por favor Reintente ",
    "Ultimo cod. no grab\261M\242ximo 8 d\251gitos    ",
    "Use*=MENU #=INSTALARo marque N\377 de item ",
    "No instalado        Use # para INSTALAR ",
    "Menu:            \270\270\270\267 = CAMBIAR         ",
    "Selecci\261n Inv\242lida  Por favor Reintente ",
    "Chequeo de l\251nea    Descuelgue Auricular",
    "Chequeando conexi\261n de l\251nea telef\261nica ",
    "Cuelgue el Auricular                    ",
    "   \270\270\270-\270\270\270-\270\270\270\270     Ingrese N\377 Terminal ",
    "   XXX-XXX-XXXX     Use \267=CAMB, *=GRAB  ",
    "                    Entre todo el n\256mero",
    "   \270\270\270\270\270\270\270\270\270\270       Entre N\377 de serial  ",
    "                    Ingrese N\377 de NCC   ",
    "Detectando superv.  de l\251nea, descuelgue",
    "Detectando superv.  de respuesta        ",
    "Pulse * para iniciarcarga desde NCC     ",
    "* Espere por favor *                    ",
    "                    \265Correg.N\377\077 *=S\251#=No",
    "Carga en Progreso   * Por favor espere *",
    "Descuelgue,pres.todatecla, luego cuelgue",
    "Probl.Lector tarjetaChequear bloqueo    ",
    "Error en el sensor  Limpiar o replazar  ",
    "Limpiar y reintentaro reemplazar tarjeta",
    "Instalaci\261n completacierra el terminal  ",
    "227.Cheq.Lector tarjUse 1=Cheq.,*=Seguir",
    "546.Cheq l\251nea Tel  Use 1=Cheq.,*=Seguir",
    "347.Cheq Display    Use 1=Cheq.,*=Seguir",
    "539.Cheq Teclas     Use 1=Cheq.,*=Seguir",
    "225.Llamada prueba  Use 1=Cheq.,*=Seguir",
    "835.Mostrar N\377 Tel  Use 1=Cheq.,*=Seguir",
    "                    Para seguir, pulse *",
    "622.Mostrar N\377 NCC  Use 1=Cheq.,*=Seguir",
    "673.Marque cod. op. Use 1=Cheq.,*=Seguir",
    "369.Carga sistema   Use 1=Cheq.,*=Seguir",
    "732.Env\251a registros Use 1=Cheq.,*=Seguir",
    "Hay registros       Pulse * llamada NCC ",
    "No hay registros    Para seguir, pulse *",
    "688.Parar servicio  Use 1=Hacer,*=Seguir",
    "Pulse 1=lector tarj.2=moneda, 3=completo",
    "Mensaje activado    Cod. Oper. Enviado  ",
    "274.Brillo display  Use 1=Cheq.,*=Seguir",
    "Elija nivel:        1=100%  2=75%  3=50%",
    "636.Cheq memoria    Use 1=Cheq.,*=Seguir",
    "Completado:         Para seguir, pulse *",
    "Fall\261:              Pulse * y reintente ",
    "349.Corregir N\377 Tel.1=Proceda, #=Regrese",
    "                    Colgar al terminar  ",
    "Deposite moneda paraprobar validador    ",
    "Deposite moneda paraprobar unidad escrow",
    "264.Cheq. Moneda    Use 1=Cheq.,*=Seguir",
    "Clave inv\242lido      Acceso denegado     ",
    "Error en la memoria Intentando reiniciar",
    "737.Arregle prefijo 1=Proceda, #=Regrese",
    "                    Use \267=CAMB, *=GRAB  ",
    "362.Arreglar N\377 NCC 1=Proceda, #=Regrese",
    "                    Ingresar prefijo    ",
    "324.Depurar datos   1=Proceda, #=Regrese",
    "267.Cheq. superv.   Use 1=Cheq.,*=Seguir",
};
const char ui_msg_es_tail_63b0[2] = "\077";
uint8_t *tab_63b2[2] = { (uint8_t *)ui_msg_en_5000, (uint8_t *)ui_msg_es_59d8 };
const struct amount_fmt amount_fmt_default = { "$", 5, 2, 1 };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void display_put_packed_nibbles(const uint8_t *s)
{
    while (*s != 0) {
        if (*s & 0x40) put_nibble_glyph(0x10);
        put_nibble_glyph(*s & 0x0f);
        if (*s++ & 0x80) put_nibble_glyph(0x10);
    }
}

void amount_print_dollars(int v, int col)
{
    if (v < 0) {
        error_report(0x51);
        error_report(0x3031);
        v = 0;
    }
    if (v >= 10000) {
        error_report(0x51);
        error_report(0x3031);
        v = 9999;
    }
    amount_print_fmt(v, col);
}

void amount_print_fmt(int32_t v, int col)
{
    int j;
    int i;
    int k;
    char buf[20];
    struct amount_fmt *f;

    k = 0;
    f = &amount_fmt_cfg;
    if (!(f->flags & 1))
        f = (struct amount_fmt *)&amount_fmt_default;
    for (i = 0; i < 4 && f->sym[i] != 0; i++)
        ;
    if (f->flags & 2)
        for (j = i - 1; j >= 0; j--)
            buf[k++] = f->sym[j];
    for (j = 0; j < f->decimals && j < 10; j++) {
        buf[k++] = (uint8_t)(v % 10) + '0';
        v /= 10;
    }
    if (f->decimals > 0)
        buf[k++] = '.';
    do {
        buf[k++] = (uint8_t)(v % 10) + '0';
        v /= 10;
    } while (v > 0);
    while (k < f->width && k < 10)
        buf[k++] = ' ';
    if (!(f->flags & 2))
        for (j = i - 1; j >= 0; j--)
            buf[k++] = f->sym[j];
    k--;
    if (f->flags & 4)
        vfd_set_cursor(col);
    else
        vfd_set_cursor(col - k);
    for (j = k; j >= 0; j--)
        vfd_put_char(buf[j]);
}

void display_class_text_line20(void)
{
    uint8_t i;
    vfd_set_cursor(0x14);
    for (i = 0; i < 0x14; i++)
        vfd_put_char((call_class_rows[call_mode_arg_8951] + 6)[i]);
}

void display_format_time_digits(uint32_t *p, uint8_t mode)
{
    uint16_t v;
    /* clamp written as a conditional expression: the else arm's value lands in hl (ROM 6817h ex de,hl) */
    *p >= 60000UL ? (v = 60000) : (v = *p);
    if (v >= 6000) {
        if (mode == 10) {
            error_report(0x51);
            error_report(0x3031);
            v = 5999;
        }
    }
    if (v >= 60000) {
        if (mode == 0x15) {
            error_report(0x51);
            error_report(0x3031);
            v = 59999;
        }
    }
    if (v >= 100) {
        if (mode == 11) {
            error_report(0x51);
            error_report(0x3031);
            v = 99;
        }
    }
    if (mode == 0x15) {
        if (v / 60 >= 100) {
            vfd_put_char(v / 6000 + '0');
            v = v % 6000;
        } else {
            vfd_put_char(0x20);
            mode = 10;
        }
    }
    if (mode == 10 || mode == 0x15) {
        if (mode == 0x15 || v / 60 >= 10) {
            vfd_put_char(v / 600 + '0');
            mode = 10;
        } else {
            vfd_put_char(0x20);
        }
        vfd_put_char(v / 60 % 10 + '0');
        vfd_put_char(':');
    }
    if (mode == 10) {
        vfd_put_char((v = v % 60) / 10 + '0');
    } else {
        if (v >= 10)
            vfd_put_char(v / 10 + '0');
        else
            vfd_put_char(0x20);
    }
    vfd_put_char(v % 10 + '0');
}

void ui_slots_reset_task13(void)
{
    ui_slot_status_flags = 0;
    ui_slot_a.flags = 0;
    ui_slot_a.s[0].a = 0;
    ui_slot_a.s[1].a = 0;
    ui_slot_a.cmd = 0x11;
    ui_slot_b.flags = 0;
    ui_slot_b.s[0].a = 0;
    ui_slot_b.s[1].a = 0;
    ui_slot_b.cmd = 0x11;
    task_clear_flags(TASK_UI, 1);
    task_clear_flags(TASK_UI, 2);
    task_clear_byte6(TASK_UI, 0x21);
}

void ui_slot_init(struct tpl *s, uint16_t st)
{
    s->flags |= 1;
    s->flags &= 0xf9;
    s->state = st;
    s->cmd = 0x11;
}

void ui_slot_fill_template(struct tpl *t, uint8_t op)
{
    struct tpl_ent *e;
    if (!t->s[0].a)
        e = &t->s[0];
    else
        e = &t->s[1];
    switch (op) {
    case 0:
        break;
    case 2:
        e->a = 9;
        e->b = 0;
        e->p = &msgq_buf[0];
        break;
    case 3:
        if (!(ui_call_screen_flags & 1))
            break;
        e->a = 9;
        e->b = 0x16;
        if (ui_dial_flag0_test() && !call_coin_route_pending)
            msgq_reset_put_dial_digits(&dial_digit_buf[0]);
        else if (ui_dial_flag0_test() && call_coin_route_pending)
            msgq_reset_put_dial_digits(&aux_dev_dtmf_buf_d[0]);
        e->p = &msgq_buf[0];
        break;
    case 4:
        e->a = 4;
        e->b = 0x1d;
        e->p = &pin_buf[0];
        break;
    case 18:
        e->a = 0x12;
        e->b = 0;
        e->p = call_class_rows[call_mode_arg_8951] + 6;
        break;
    case 7:
        e->a = 0xc;
        e->b = 0x27;
        e->p = (uint8_t *)&call_credit_amount;
        break;
    case 17:
        e->a = 0xc;
        e->b = 0x13;
        e->p = (uint8_t *)&call_credit_amount;
        break;
    case 8:
        e->a = 0xc;
        e->b = 0x27;
        e->p = (uint8_t *)&call_charge_accum_b;
        break;
    case 19:
        e->a = 0xc;
        e->b = 0x13;
        e->p = (uint8_t *)&call_charge_accum_b;
        break;
    case 22:
        e->a = 0x16;
        e->b = 0xe;
        e->p = (uint8_t *)&tariff_ctx.a;
        if (*(int16_t *)e->p == -1)
            break;
        if (*(int16_t *)e->p / 60 < 100)
            break;
        e->b--;
        break;
    case 20:
        e->a = 0xc;
        e->b = 0x27;
        e->p = (uint8_t *)&call_period_charge;
        break;
    case 5:
        e->a = 0x15;
        e->b = 0xe;
        e->p = &ui_prompt_elapsed_snapshot.b.b0;
        break;
    case 6:
        e->a = 0x10;
        e->b = 0;
        e->p = &call_open_count_a;
        break;
    case 15:
        e->a = 0xb;
        e->b = 0xd;
        e->p = &ui_prompt_elapsed_snapshot.b.b0;
        break;
    case 13:
        t->flags |= 2;
        break;
    case 14:
        t->flags |= 4;
        break;
    case 23:
        e->a = 0x17;
        e->b = 0x27;
        e->p = (uint8_t *)&call_amount_long;
        break;
    default:
        error_report(0x51);
        error_report(0x2030);
        break;
    }
}

void ui_primary_slot_set(uint16_t st, uint8_t b)
{
    ui_slot_init(&ui_slot_a, st);
    ui_slot_fill_template(&ui_slot_a, b);
}

void ui_state_post_notify(uint16_t st, uint8_t b, uint16_t ticks)
{
    ui_slots_reset_task13();
    ui_primary_slot_set(st, b);
    ui_slot_status_flags |= 1;
    task_set_flags(TASK_UI, 2, ticks);
}

/* screen texts and prompt tables, typed data at their ROM position (bank CODE) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char ui_oos_en_6e00[40] = "                    *  out of service  *";
const char ui_oos_es_6e28[40] = "                    *Fuera de servicio *";
uint8_t *ui_oos_tab[2] = { (uint8_t *)ui_oos_en_6e00, (uint8_t *)ui_oos_es_6e28 };
const struct ui_prompt_ent ui_prompt_tab_en[12] = {
    { 0x64, ui_prompt_en_7841[0] },
    { 0x65, ui_prompt_en_7841[1] },
    { 0x66, ui_prompt_en_7841[2] },
    { 0x67, ui_prompt_en_7841[3] },
    { 0x68, ui_prompt_en_7841[4] },
    { 0x69, ui_prompt_en_7841[5] },
    { 0x6a, ui_prompt_en_7841[6] },
    { 0x6b, ui_prompt_en_7841[7] },
    { 0x6c, ui_prompt_en_7841[8] },
    { 0x6d, ui_prompt_en_7841[9] },
    { 0x71, ui_prompt_en_7841[10] },
    { 0, 0 },
};
const struct ui_prompt_ent ui_prompt_tab_es[12] = {
    { 0x64, ui_prompt_es_7a04[0] },
    { 0x65, ui_prompt_en_7841[1] },     /* no Spanish text: the English row */
    { 0x66, ui_prompt_es_7a04[1] },
    { 0x67, ui_prompt_es_7a04[2] },
    { 0x68, ui_prompt_es_7a04[3] },
    { 0x69, ui_prompt_es_7a04[4] },
    { 0x6a, ui_prompt_es_7a04[5] },
    { 0x6b, ui_prompt_es_7a04[6] },
    { 0x6c, ui_prompt_es_7a04[7] },
    { 0x6d, ui_prompt_es_7a04[8] },
    { 0x71, ui_prompt_es_7a04[9] },
    { 0, 0 },
};
const struct ui_prompt_ent *ui_prompt_tabs[2] = { ui_prompt_tab_en, ui_prompt_tab_es };
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)

void ui_render_slots(uint8_t mask)
{
    uint8_t i;
    uint8_t idx;
    uint8_t *line;
    struct tpl_ent *ent;
    struct tpl *s;

    if (ui_slot_status_flags & 1)
        s = &ui_slot_a;
    else if (ui_slot_status_flags & 2)
        s = &ui_slot_b;
    else
        return;
    if (mask & 1) {
        vfd_ctrl_cmd(0x11, 0);
        vfd_ctrl_cmd(0x17, 0);
        if (s->flags & 2) {
            vfd_ctrl_cmd(0x16, 0);
            vfd_ctrl_cmd(0x16, 0x13);
        }
        if (s->flags & 4) {
            vfd_ctrl_cmd(0x16, 0x14);
            vfd_ctrl_cmd(0x16, 0x27);
        }
        vfd_set_cursor(0);
        i = s->state;
        if (s->state == 0xfe)
            line = ui_oos_tab[ui_language];
        else if (ui_prompt_lookup(s->state, &idx))
            line = (uint8_t *)ui_prompt_tabs[ui_language][idx].msg;
        else if (s->state & 0x100)
            line = tab_63b2[config_sel_tbl_index] + i * 2 * 20;
        else
            line = ui_msg_ram_tab[ui_language] + i * 2 * 20;
        for (i = 0; i < 0x28; i++)
            vfd_put_char(*line++);
    }
    vfd_ctrl_cmd(s->cmd, 0);
    for (i = 0; i < 2; i++) {
        ent = &s->s[i];
        if (!ent->a)
            continue;
        vfd_set_cursor(ent->b);
        switch (ent->a) {
        case 9:
            vfd_ctrl_cmd(0x15, 0);
            display_put_packed_nibbles(ent->p);
            break;
        case 4:
            if (!(mask & 0x10))
                break;
            call_pin_digits_remaining = 4;
            ui_cursor_offset = 4;
            call_state = 0x13;
            break;
        case 0x12:
            if (!(mask & 8))
                break;
            display_class_text_line20();
            break;
        case 0xc:
            if (!(mask & 2))
                break;
            amount_print_dollars(*(int16_t *)ent->p, ent->b);
            break;
        case 0x17:
            amount_print_fmt(*(int32_t *)ent->p, ent->b);
            break;
        case 0xa:
            if (!(mask & 4))
                break;
            display_format_time_digits((uint32_t *)ent->p, 0xa);
            break;
        case 0x15:
            if (!(mask & 4))
                break;
            vfd_set_cursor(ent->b);
            display_format_time_digits((uint32_t *)ent->p, 0x15);
            break;
        case 0xb:
            if (!(mask & 4))
                break;
            display_format_time_digits((uint32_t *)ent->p, 0xb);
            break;
        case 0x10:
            if ((i = *ent->p % 100) < 10)
                vfd_put_char(0x20);
            else
                vfd_put_char(i / 10 + '0');
            vfd_put_char('0' + i % 10);
            break;
        default:
            error_report(0x51);
            error_report(0x2030);
            break;
        }
    }
}

void ui_state_set_ex(uint16_t st, uint8_t b)
{
    ui_slots_reset_task13();
    ui_primary_slot_set(st, b);
    ui_slot_status_flags |= 1;
    ui_render_slots(0x1f);
}

void ui_state_set(uint16_t st)
{
    ui_state_set_ex(st, 0);
}

void display_text_line_from_tbl(uint8_t row, uint16_t v)
{
    uint8_t *line;
    uint8_t idx;
    if (v & 0x100)
        line = tab_63b2[config_sel_tbl_index] + (v & 0xff) * 2 * 20;
    else if (ui_prompt_lookup(v, &idx))
        line = (uint8_t *)ui_prompt_tabs[ui_language][idx].msg;
    else
        line = ui_msg_ram_tab[ui_language] + (v & 0xff) * 2 * 20;
    vfd_ctrl_cmd(0x11, 0);
    if (!row) {
        vfd_set_cursor(0);
    } else {
        vfd_set_cursor(0x14);
        line += 0x14;
    }
    row = 0;
    while (row < 0x14) {
        vfd_put_char(*line++);
        row++;
    }
}

void display_text_line_ab08_tbl(half)
uint8_t half;
{
    uint8_t *src;

    vfd_ctrl_cmd(0x11, 0);
    if (half == 0) {
        vfd_set_cursor(0);
        src = (uint8_t *)(line_records.raw + (uint16_t)ui_call_screen_tab_index * 0x39 + 0x0b);
    } else {
        vfd_set_cursor(0x14);
        src = (uint8_t *)(line_records.raw + (uint16_t)ui_call_screen_tab_index * 0x39 + 0x1f);
    }
    for (half = 0; half < 0x14; half++)
        vfd_put_char(*src++);
}

void ui_state_set_notify(uint16_t st, uint8_t b, uint16_t ticks)
{
    ui_state_set_ex(st, b);
    task_set_flags(TASK_UI, 1, ticks);
}

void ui_task_start_reset(void) { ui_slots_reset_task13(); vfd_clear_screen(); vfd_ctrl_cmd(0x17, 0); }

void ui_secondary_slot_set(uint16_t st, uint8_t bits, uint8_t b)
{
    ui_slot_init(&ui_slot_b, st);
    ui_slot_status_flags |= bits;
    ui_slot_fill_template(&ui_slot_b, b);
    task_set_flags(TASK_UI, 1, ui_secondary_slot_timeout);
}

void ui_secondary_state_set(uint16_t st, uint8_t bits, uint8_t b)
{
    ui_slots_reset_task13();
    ui_secondary_slot_set(st, bits, b);
    ui_slot_status_flags |= 2;
    ui_render_slots(0x1f);
}

void ui_secondary_slot_show(uint16_t st, uint8_t bits, uint8_t b)
{
    ui_slot_init(&ui_slot_b, st);
    ui_slot_fill_template(&ui_slot_b, b);
    ui_slot_status_flags &= 0xfe;
    ui_slot_status_flags |= 2;
    ui_render_slots(0x1f);
}

void ui_primary_slot_show(void)
{
    ui_slot_status_flags |= 1;
    ui_slot_status_flags &= 0xfd;
    ui_render_slots(0x1f);
}

int ui_task_handler(int unused)
{
    if (event_grp23.w & 3) {
        if (vfd_status_read() & 2) {
            if (++ui_task_phase_counter == 5) {
                event_flag_update(9, 1, 0);
                ui_task_phase_counter = 6;
            }
            timer_slot_start(TASK_UI, 2, 0x108, 0x1e, 0, 0);
        } else {
            timer_cancel(TASK_UI, 2, 0xc000);
            event_flag_update(9, 0, 0);
            ui_task_phase_counter = 0;
        }
    }
    if (event_grp0.b.ctl_events & 1) {
        if (ui_slot_status_flags & 2) {
            ui_slot_status_flags &= 0xfd;
            if (ui_slot_a.flags & 1) {
                ui_slot_status_flags |= 1;
                if (ui_slot_a.flags & 8)
                    task_signal(TASK_PERIPH_UI, 1);
                if (ui_slot_a.flags & 0x10)
                    task_set_flags(TASK_PERIPH_UI, 4, ui_slot_task_arg_c6ff);
            }
            if (ui_slot_status_flags & 4)
                task_set_flags(TASK_UI, 1, ui_menu_timeout_ticks);
            ui_render_slots(0x1f);
            return 0;
        } else if (ui_slot_b.flags & 1) {
            ui_slot_status_flags = (ui_slot_status_flags & 0xfe) | 2;
            if (ui_slot_b.flags & 8)
                task_signal(TASK_PERIPH_UI, 1);
            if (ui_slot_b.flags & 0x10)
                task_set_flags(TASK_PERIPH_UI, 4, ui_slot_task_arg_c6ff);
            task_set_flags(TASK_UI, 1, ui_menu_timeout_ticks);
            ui_render_slots(0x1f);
            return 0;
        } else if (ui_slot_status_flags & 1) {
            ui_task_start_reset();
            return 0;
        }
    }
    if ((event_grp0.w & 0x80) || (event_grp0.b.ctl_events & 2)) {
        ui_render_slots(0x1f);
        task_signal(TASK_CALL_STATE_EVENT, 1);   /* call-state event task: 23h in MTR1 (2.11 TASK_CALL_STATE_EVENT = 26h) */
    }
    if (event_grp0.b.line_call_status_flags & 0x20)
        ui_render_slots(2);
    if (event_grp0.b.line_call_status_flags & 1)
        ui_render_slots(4);
    if (event_grp0.b.ctl_events & 8) {
        if (ui_task_aux_state == 1) {
            task_set_flags_cur(4, 0x7d);
            ui_render_slots(0x1f);
            ui_task_aux_state = 0;
        } else if (ui_task_aux_state == 0) {
            task_set_flags_cur(4, 0x19);
            vfd_clear_screen();
            ui_task_aux_state = 1;
        }
    }
    return 0;
}

uint8_t ui_prompt_lookup(uint16_t id, uint8_t *idx)
{
    uint8_t n;
    const struct ui_prompt_ent *e;

    n = 0;
    *idx = 0;
    for (e = ui_prompt_tabs[ui_language]; e->msg != 0; e++, n++) {
        if (e->id == id) {
            *idx = n;
            return 1;
        }
    }
    return 0;
}

/* ---- 7807h-7B9Dh: ui_state_set_clear_aux and the call-prompt texts (same object: the prompt tables at
   6E54h/6E78h point here directly, which only a same-module reference gives -- an extern would get a veneer) ---- */



/* ---- functions defined in this module ---- */
void ui_state_set_clear_aux(uint8_t arg);

void ui_state_set_clear_aux(uint8_t arg)
{
    uint8_t v = arg;
    if (ui_call_screen_flags & 2) {
        ui_task_aux_state = 0;
        task_set_flags(TASK_UI, 4, 0x7d);
    }
    ui_state_set(v);
}

/* call-prompt texts, 2 VFD lines of 20 chars + NUL; row order = prompt id 64h..6dh, 71h
   (\267 = '#'-key glyph, \270 = '*'-key glyph, \261 = Spanish accented o in the VFD font) */
#pragma SEG(DATA,CODE)
#pragma SEG(CONST,CODE)
const char ui_prompt_en_7841[11][41] = {
    { "Please lift receiver                    " },   /* 64 */
    { "Messaging service   not available use \267 " },   /* 65 (also the Spanish 65 row) */
    { "Connect equipment   and start call      " },   /* 66 */
    { "                    Lost connection     " },   /* 67 */
    { "Acessing Bell Star  Messenger           " },   /* 68 */
    { "                    Replace receiver    " },   /* 69 */
    { "                    Datajack in service " },   /* 6a */
    { "Time for call       Use \270 to change card" },   /* 6b */
    { "Time for call          Card is empty    " },   /* 6c */
    { "Time for call       Card is being debit " },   /* 6d */
    { "Maintenance Mode    Credit:             " },   /* 71 */
};
const char ui_prompt_es_7a04[10][41] = {
    { "Levante el receptor                     " },   /* 64 */
    { "Conecte el equipo   e inicie la llamada " },   /* 66 */
    { "                    Perdi\261 conexi\261n     " },   /* 67 */
    { "Accessing Bell      Star Messenger      " },   /* 68 */
    { "                    Raccrochez          " },   /* 69 */
    { "                    Enchuf de datos actv" },   /* 6a */
    { "Duracion            \270 para nueva tarjeta" },   /* 6b */
    { "Duracion             Tarjeta sin fondos " },   /* 6c */
    { "Duracion             Debitando tarjeta  " },   /* 6d */
    { "En mantenimiento    Alcancia:           " },   /* 71 */
};
#pragma SEG(DATA,DATA)
#pragma SEG(CONST,CONST)
