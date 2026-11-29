/*
 *  Resident Evil 2 DUAL SHOCK Version (1998)
 *  Complete Decompilation (MIPS R3000A ASM -> C)
 *
 *  Sony PlayStation (1994)
 *  SLUS-00748 (Leon), SLUS-00756 (Claire)
 *
 *  D:\Bio2\prog\def\MEM_OVL.C
 */

#include "TYPES.H"

#define RDATA RAM_SECTION(".rdata")

// overlay load areas: linker symbols at fixed PS1 addresses (Makefile.link). The PC port has no
// fixed-address link groups; the areas are the same offsets inside psx_ram.
#if defined(PLATFORM_PC)
#define OVL_AREA(sym, addr) ((ULONG*)PSX_ADDR(addr))
#else
#define OVL_AREA(sym, addr) (&sym)
#endif

extern ULONG _TITLE_obj;    // TITLE.BIN load address symbol
extern ULONG _DIEDEMO_obj;    // DIEDEMO.BIN load address symbol
extern ULONG _ENDING_obj;    // ENDING.BIN load address symbol
extern ULONG _MEM_CARD_obj;    // MEM_CARD.BIN load address symbol
extern ULONG _SELECT_obj;    // SELECT.BIN load address symbol
extern ULONG _CONFIG_obj;    // CONFIG.BIN load address symbol
extern ULONG _OPENING_obj;    // OPENING.BIN load address symbol
extern ULONG _STAGE1_obj;    // STAGE1.BIN load address symbol
extern ULONG _RESULT_obj;    // RESULT.BIN load address symbol
extern ULONG __sbss_obj;    // overlay .sbss start address symbol

static ULONG* Rdata_org RDATA = (ULONG*)PSX_ADDR(0x80200000);    // base of the overlay load-address area
ULONG* Block_adr RDATA = (ULONG*)PSX_ADDR(0x80200000);    // Block table load destination
ULONG* Floor_adr RDATA = (ULONG*)PSX_ADDR(0x80200000);    // Floor table load destination
ULONG* T_Psp_adr RDATA = (ULONG*)PSX_ADDR(0x80200000);    // T_Psp table load destination
ULONG* Light_adr RDATA = (ULONG*)PSX_ADDR(0x80200000);    // Light table load destination
ULONG* Sc_atari_adr RDATA = (ULONG*)PSX_ADDR(0x80200000);    // Sc_atari table load destination
ULONG* T_Snd_adr RDATA = (ULONG*)PSX_ADDR(0x80200000);    // T_Snd table load destination
ULONG* T_Esp_adr RDATA = (ULONG*)PSX_ADDR(0x80200000);    // T_Esp table load destination
ULONG* T_em_set_adr RDATA = (ULONG*)PSX_ADDR(0x80200000);    // T_em_set table load destination
ULONG* T_sce_at_adr RDATA = (ULONG*)PSX_ADDR(0x80200000);    // T_sce_at table load destination
ULONG* pTitle_adr RDATA = OVL_AREA(_TITLE_obj, 0x80190000);    // TITLE.BIN load destination
ULONG* Diedemo_adr RDATA = OVL_AREA(_DIEDEMO_obj, 0x80190000);    // DIEDEMO.BIN load destination
ULONG* pEnding_adr RDATA = OVL_AREA(_ENDING_obj, 0x8011A000);    // ENDING.BIN load destination
ULONG* pMemCard_adr RDATA = OVL_AREA(_MEM_CARD_obj, 0x801BFA18);    // MEM_CARD.BIN load destination
ULONG* pSelect_adr RDATA = OVL_AREA(_SELECT_obj, 0x801BFA18);    // SELECT.BIN load destination
ULONG* pConfig_adr RDATA = OVL_AREA(_CONFIG_obj, 0x801BFA18);    // CONFIG.BIN load destination
ULONG* pOpening_adr RDATA = OVL_AREA(_OPENING_obj, 0x801BFA18);    // OPENING.BIN load destination
CODE_PTR pStage6_sce RDATA = 0;    // STAGE6 scenario entry point, set once Stage6_main is loaded
ULONG* pUnknown RDATA = (ULONG*)0x80703B50;    // fixed RAM pointer, unreferenced by game code
ULONG* pResult_adr RDATA = OVL_AREA(_RESULT_obj, 0x80158000);    // RESULT.BIN load destination
ULONG* pStage_adr RDATA = OVL_AREA(_STAGE1_obj, 0x8011A000);    // STAGE1..STAGE7.BIN load destination
#if !defined(PLATFORM_PC)
static ULONG* Sbss_org RDATA = &__sbss_obj;    // overlay .sbss start address
#endif
