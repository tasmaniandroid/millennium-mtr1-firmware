MTR1 PBAXS05 V1.0 -- source tree
=================================

This tree is the source of the Nortel Millennium MTR1 payphone firmware PBAXS05 V1.0, reconstructed so that the Softools
toolchain of its era rebuilds the EPROM image byte for byte.  Every module is C (or the resident kernel's hand assembly)
under role names; the documents below are generated from the tree.

FIRMWARE OVERVIEW
  The Nortel Millennium MTR1 payphone controller (Z180, a 256 KB EPROM of which 227,722 bytes are used, banked through
  12 KB windows at logical 5000h) runs this firmware.  A resident kernel (RESIDENT\*.ASM: CRT0 start-up and vectors, KSCHED
  cooperative task scheduler, KISR interrupt service, KIPC/KTIME/KUTIL kernel services, TONESEQ tone sequencer) starts at
  reset in CRT0, initialises the hardware and enters the scheduler loop, which runs the tasks of the task descriptor table
  (CONST pool, RESIDENT\CPOOL.C).  The application lives in 17 banked windows (MODULES\*.C): call handling (CAL*),
  dialling (DIA*/DTM*), coin hardware (CN*), smartcard and swipe (CRD*/SWP*), the NCC data link and its UART (NCC*/SIO*),
  display/keypad UI (UI*/VFD*), call detail records (CDR*), configuration/EEPROM (CFG*), craft menu (CRF*), rates and
  tariffs (RAT*/TAR*) and peripherals (PER*).  Resident code reaches banked code through the 6-byte far-call entries
  ("veneers") that SLINK generates at 3AF8h; banked code reaches other banks the same way.  MAP.TXT lists every module
  (window, address range, purpose, functions) by subsystem; RAMMAP.TXT lists the RAM cells.

Toolchain required: Softools SC180 1.60d (C compiler), SASM (assembler) and SLINK 2.99b (banking linker) with DOS4GW.EXE and
the kit's 1993 SC180.LIB.  They come from the Softools kit and are not in this tree; other versions change the code or the
veneer order (NOTES.TXT, Toolchain).

Build (DOS / dosemu / DOSBox-X, Softools 1.60d kit):
  copy SC180.EXE SASM.EXE SLINK.EXE DOS4GW.EXE SC180.LIB into this directory,
  copy the kit's INCLUDE\*.H into SYSINC\, then run BUILD.BAT.  No other step; BUILD.BAT starts from an empty OBJ\.
  Output: FW.BIN = the 227,722-byte EPROM image (the link output, not a padded dump), FW.MAP, BUILD.LOG, LINK.LOG.
  Reference ROM (PBAXS05 V1.0, 227,722 B; the dump itself is not part of this tree) sha256:
      de5dd9a11a7fc77f96db330984945d9db2b04e3729ac6949c9cdbe91954e85d1
  Expected FW.BIN sha256 = the same value (the build target is a byte-identical image; the link reports the three
  Warning 184 booked in ALIASES.TXT and nothing else).

Where edits go: this tree is the source.  Edit the modules/headers here and rebuild; keep FW.BIN identical unless a change
is intended (a different declaration shape or object grouping moves code or the veneer table, see NOTES.TXT).

Layout
  RESIDENT\*.ASM       resident kernel 0000h-0C33h: CRT0, KSCHED, KISR, KIPC, KTIME, KUTIL, TONESEQ (hand assembly, the register-convention kernel)
  RESIDENT\CPOOL.C     the resident CONST pool 123Bh-3A53h as typed C (CONST_TA.H declares every pool object)
  RESIDENT\VORDER.ASM  the far-call veneer order (487 slots, 3AF8h-4661h), linked first so it owns the table (NOTES.TXT, Link form)
  RESIDENT\ABSSYMS.ASM 3 absolute equates: resident CONST words no object labels (ram_0023, ram_0024_s, k_long60_001b)
  SC180.LIB            runtime library 0C34h-123Ah (41 members, pulled by reference) and MMU180 3A54h-3AF7h (banking runtime)
  MODULES\<ROLE>.C     118 banked C modules named by role (glossary below), one per object of the original link, in ROM order
  MODULES\RAM8000.C, RAMCnn.C, RAMAnn.ASM  the RAM map 8000h-F9FFh as linker-placed definitions (770 cells: 14 C units, 14 assembly units for
                       the cells that contain cells; RAMMAP.TXT, NOTES.TXT RAM)
  ASM\<ROLE>.ASI       43 hand-assembly fragments, included by their module at their ROM position (register-convention routines)
  INCLUDE\<MOD>.H      one header per module: the prototypes of the functions <MOD>.C defines, as defined (82 of 173 headers)
  INCLUDE\<SUBSYS>.H   subsystem headers: types, macros and ROM-object declarations; GLOBALS.H the RAM cells (generated from the
                       RAM map), RAMTYPES.H their record types, CONST_TA.H the CONST pool, TASK_IDS.H the 38 task ids
  FW.LNK               the single banked link: VORDER, the resident objects, SC180.LIB, CPOOL, ABSSYMS, the RAM map units, then the
                       banked modules window by window in ROM order (NOTES.TXT, Link form)
  The project record (the decisions by window and phase, the tables the generators read) is kept outside this tree.

Module name prefixes
  AUX  auxiliary device
  BUF  buffers, rings, chains
  CAL  call engine (state, phase, route, charge)
  CDR  call detail records
  CFG  configuration and EEPROM config block
  CN   coin hardware
  CRD  smartcard (ASCI0, T=0/T=1, ATR, card ops)
  CRF  craft/installer menu and operations
  DES  DES tables
  DIA  dialling (digits, strings, parse)
  DIG  packed-digit helpers
  DLA  DLA hand-off
  DTM  DTMF
  ERR  error counters
  EVT  events and event log
  HK   hook tables
  HW   hardware and boot (ports, board, CPU setup)
  KEY  keypad
  LIN  line control and line events
  LRC  line record state
  MDM  modem chip
  MSG  UI messages and queue
  NCC  NCC network link
  NIB  nibble packing
  PER  peripheral link, queue and tasks
  PORT I/O port access
  PRV  provisioning
  RAT  rates and tariff
  RNG  ring records
  RTC  real-time clock
  SIO  serial I/O (ASCI, CSIO)
  SPC  speech
  STA  statistics
  SVC  service handles
  SWP  card swipe
  TAR  tariff tables
  TMR  timers
  UI   user interface (screens, state, tasks)
  UTL  utilities
  VFD  VFD driver
  (no prefix) CARDBUS.C, CARDSESS.C, PROVFLAG.C, RST08FAR.C

What the ROM forces on the source
  Three declaration shapes: a caller's extern that differs from the definition because the ROM's bytes require it, each one
  Warning 184 at the link (ALIASES.TXT, "Forced declaration shapes"): ui_dial_flag0_test (CALWINDW.C, word result),
  call_aux_rdy_far_b24_codes (CALSTATE.C, tested result), dla_handoff_try_complete (CRFOPS.C, K&R void).
  No compiler-floor exception remains: every routine in the windows is compiled C.  slot_arm (MODULES\HWPORTCB.C, window 8,
  677Ch) was once a hand-assembly fragment because SC180 1.60d compiled one store three bytes short; with the RAM cells at
  their MTR1 types (slot_cfg_c693 uint8_t[5][3] inside route_entry_pool, slot_tab struct slot_ent[4]) the compiler emits
  the ROM's sequence from the C text (NOTES.TXT, Compiler floor).

Design notes (why the tree is shaped the way it is, SC180 facts, the RAM units, the link form): NOTES.TXT.
Names that still carry an address (the generated name floor): NAMES.TXT.  Spellings the ROM forces, the -R bindings of
FW.LNK and the three declaration shapes: ALIASES.TXT.
