/*
 *  Resident Evil 2 DUAL SHOCK Version (1998)
 *  Complete Decompilation (MIPS R3000A ASM -> C)
 *
 *  Sony PlayStation (1994)
 *  SLUS-00748 (Leon), SLUS-00756 (Claire)
 *
 *  D:\Bio2\prog\def\MEM_MAP.H
 */

#ifndef MEM_MAP_H
#define MEM_MAP_H

#include "TYPES.H"

// PS1 RAM addresses: PSX_ADDR() is the address itself on the PS1; the PC port remaps it into
// psx_ram, its stand-in for the PS1 main RAM (pc/include/psyq/psx_port.h)
#if defined(PLATFORM_PC)
#include "psx_port.h"
#else
#define PSX_ADDR(a) (a)
#endif

// PC port: buffers moved out of the PS1 memory map because they grew on the 64-bit host (PsyZ
// primitives are 12 bytes larger than the PS1's). They live in the extension of psx_ram past the
// PS1's 2 MB (PS1-style addresses 0x80200000 on), so they keep 32-bit game addresses.
#if defined(PLATFORM_PC)
#define PC_EXT_ADDR(o) ((uintptr_t)&psx_ram[0x200000 + (o)])
#define PC_PLD_PACKET_BUF PC_EXT_ADDR(0x000000)  // player model packets (PS1: PLDFile .. +0xDA00), 0x40000
#define PC_ST_FILE_PACKET_BUF PC_EXT_ADDR(0x040000)  // file-screen model packets (PS1: St_tmd_c, 0x2FE8 bytes; PC ~0x3B28), 0x8000
#define PC_DIE_SPR_WORK PC_EXT_ADDR(0x058000)  // DIESPR work (PS1: Die_spr_work, ~0xE758 bytes; PC 0x13360 runs into PLDFile), 0x14000
// the room free work area (ROOM.H Free_work_base .. EM_WORK_LIMIT): the stage file's offset, the RDT,
// enemy works and model packets. PS1: 0x8011A000 .. 0x80190000 (~480 KB); the PC's larger packets and
// works overran it into the background buffers, so the PC gives it 1 MB of the extension
#define PC_FREE_WORK_BASE PC_EXT_ADDR(0x100000)
#define PC_FREE_WORK_LIMIT PC_EXT_ADDR(0x200000)
#endif

// status-screen primitive pools (ST_SUB01.C, ST_SUB04.C), addressed by constant and packed for the PS1
// primitive sizes in 0x80198000..0x8019C400. On the PC they move to the psx_ram extension with every
// offset from 0x80198000 doubled (PsyZ SPRT, LINE_F2, POLY_F4 and POLY_FT4 are at most 2x their PS1
// size), so pools that are disjoint on the PS1 stay disjoint: PC_EXT_ADDR(0x48000 .. 0x50800)
#if defined(PLATFORM_PC)
#define ST_PRIM_POOL(a) PC_EXT_ADDR(0x048000 + ((a) - 0x80198000) * 2)
#else
#define ST_PRIM_POOL(a) PSX_ADDR(a)
#endif

// scratchpad memory (0x400 bytes)
#if defined(PLATFORM_PC)
#define ScratchPad ((UCHAR*)psx_scratchpad)
#else
#define ScratchPad ((UCHAR*)0x1F800000)
#endif

/*
    fixed RAM addresses of the shared load buffers: RDTFile holds room (RDT) data,
    BSSFile and TIMFile are the 320x240 background and texture buffers, LZin is the
    compressed TIM input (same address as TIMFile), and LZout is where a decompressed
    TIM is written. PLDFile and VBFile share the same address.
 */
#define RDTFile  PSX_ADDR(0x8011A000)  // RDT Buffer
#define BSSFile  PSX_ADDR(0x80190000)  // 320x240 BS Buffer
#define TIMFile  PSX_ADDR(0x80198000)  // 320x240 TIM Buffer
#define LZin     PSX_ADDR(0x80198000)  // Compressed TIM Buffer
#define LZout    PSX_ADDR(0x801A5800)  // Decompressed TIM Buffer
#define PLDFile  PSX_ADDR(0x801BFA14)  // PLD Buffer
#define VBFile   PSX_ADDR(0x801BFA14)  // VB Buffer

// initial stack-top addresses for the three task threads (MONITOR.H)
#define TASK0_STACK_TOP PSX_ADDR(0x801FFB00)
#define TASK1_STACK_TOP PSX_ADDR(0x801FF400)
#define TASK2_STACK_TOP PSX_ADDR(0x801FED00)

// fixed RAM buffers addressed by constant in Bg_draw (MAIN.C)
#define BG_BS_BUF       PSX_ADDR(0x80190000)
#define BG_BS_INFO_BASE PSX_ADDR(0x8018FFF8)  // Bs_buf - 8: the BS_INFO entry is the last 8 bytes of the chunk
#define BG_IMG_BUF      PSX_ADDR(0x80198000)
#define BG_DCT_IN_BUF   PSX_ADDR(0x80199E00)
#define BG_TIM_BUF      PSX_ADDR(0x801A5800)

// top of the free work area: enemy works / parts packets must stay below the overlay load area,
// a fixed placement limit rather than a data object
#if defined(PLATFORM_PC)
#define EM_WORK_LIMIT PC_FREE_WORK_LIMIT
#else
#define EM_WORK_LIMIT PSX_ADDR(0x80190000)
#endif

// DIESPR.C's death-sprite buffers
#if defined(PLATFORM_PC)
#define Die_spr_work ((UCHAR*)PC_DIE_SPR_WORK)    // PC port: the PsyZ-sized DIESPR outgrows 0x801AD000 .. PLDFile
#else
#define Die_spr_work ((UCHAR*)PSX_ADDR(0x801AD000)) // TIM/sprite work buffer address
#endif
#define Die_vh_src   ((UCHAR*)PSX_ADDR(0x801A4220)) // death-sound VH source, 0xC68 bytes
#define Die_vb_buf   ((UCHAR*)PSX_ADDR(0x801A4E88)) // death-sound VB body: the tail of the DIEDxx.DIE file after the 0xC68-byte VH block

// DOOR.C/DOOR_EX.C's door-memory buffers; pDoor's door memory block: 10 DOOR_WORK slots follow
// directly after the DOOR block
#define DOOR_DATA_ADDR ((DOOR_DATA_BUF*)PSX_ADDR(0x801A1000))
#define DOOR_MEM_ADDR ((DOOR*)PSX_ADDR(0x801BD000))
#define DOOR_SND_HEAD_ADDR ((DOOR_SND_HEAD*)PSX_ADDR(0x801FB700))   // EDT/VH staging block
#define DOOR_EX_DATA_ADDR ((UCHAR*)PSX_ADDR(0x80190000))             // clear-screen file buffer

// RESULT.C's free work area and save-data init template
#define RESULT_FREE_WORK_BASE ((UCHAR*)PSX_ADDR(0x80160000))    // start of the free work area; Result_bgm_end stores it into G.pFree_work once the BGM fade-out timer expires
#define RESULT_SAVE_INIT_SRC  ((ULONG*)PSX_ADDR(0x8011C5F8))     // 0x798-byte initial SaveData template, copied into G.SaveData by Result_inittbl_load after the init table file is read

// SELECT.C's work heap
#define SELECT_HEAP_BASE ((ULONG*)PSX_ADDR(0x80100000))

// SND.C's EDT/VH and BGM load buffers
#define Core_edt_buf    ((UCHAR*)PSX_ADDR(0x801F9D10))    // CORE EDT/VH load buffer
#define Arms_edt_buf    ((UCHAR*)PSX_ADDR(0x801FAA00))    // arms EDT/VH load buffer (also death-sound VH)
#define Bgm_main_vh_buf ((UCHAR*)PSX_ADDR(0x801F2E00))    // main BGM VH/seq buffer
#define Bgm_sub_vh_buf  ((UCHAR*)PSX_ADDR(0x801ECE00))    // sub BGM VH/seq buffer

// CONFIG.C's CONFIG.TIM second CLUT row: the bytes that follow the TIM's 128x256 image in Bg_img_buf
#define CNF_PAL_BUF ((ULONG*)PSX_ADDR(0x801A8220))

// ESP.C's CORE00.ESP load buffer
#define ESP_CORE_BUF ((UCHAR*)PSX_ADDR(0x801FC400))

// STATUS/ST_SUBxx shared CD/TIM load buffers and item-image/table buffers
#define St_load_buf  ((UCHAR*)PSX_ADDR(0x801A0000))                // overlay CD/TIM load buffer
#define St_load_buf2 ((UCHAR*)PSX_ADDR(0x801A8220))                // second overlay CD/TIM load buffer
// SPRT pool (one SPRT = 0x14 bytes); St_sprt_b, the map sprite pool, follows it at the constant 0x8019D000
// with no pointer variable of its own (10 fixed sprites, then 2 x Room_num room cells)
#define St_sprt_a    ((UCHAR*)PSX_ADDR(0x8019C000))
#define St_tmd_c     ((UCHAR*)PSX_ADDR(0x8019C9D8))  // model work buffer
#define St_item_img  ((UCHAR*)PSX_ADDR(0x8019C000)) // item image buffer, 0x4B0 bytes per item id
#define St_item_tbl  ((UCHAR*)PSX_ADDR(0x801A21A0))  // item table buffer passed to Set_item
#define St_img_buf   ((ULONG*)PSX_ADDR(0x80198000))      // shared CD load buffer, addressed by constant
#define St_tim_buf2  ((ULONG*)PSX_ADDR(0x801A8820))      // TIM buffer uploaded by Status_init_m
#define St_pltex_buf ((ULONG*)PSX_ADDR(0x801B5000))      // VRAM save buffer for St_pltex_operation

// TIM buffers used by Opening_init and the timelines; fixed-RAM load buffers addressed directly,
// with no pointer variable
#define Opening_scene_tim_buf ((ULONG*)PSX_ADDR(0x8013F814))  // 0x25800 bytes: OPEN11/OPEN14 (floc size)
#define Opening_tim_load_buf  ((ULONG*)PSX_ADDR(0x80165028))  // 0x25C20 bytes: OPEN01_TIM, the largest bank TIM (floc size)
#define OPENING_TEX_BUF       ((ULONG*)PSX_ADDR(0x8011A000))  // same address as Tex_tim_buf
#define OPENING_BG_BUF        ((ULONG*)PSX_ADDR(0x80198000))  // same address as Bg_img_buf

#endif      // MEM_MAP_H
