#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "main.h"
#include "pad.h"
#include "pc.h"
#include "prim.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "system.h"

/* The computer terminals: window frame, on-screen keyboard and the text console. */

void Spr_line_put(void *p, long a, long b, float f);
void Spr_sprt_put(SPRT *pS, long a, long b, long c);

ulong Keyboard(void);
ulong Get_moji_code(uchar Moji);
void Console_put(uchar Moji);
void Console_roll_up(void);

static ulong Window_type;
COM_WORK *pCom_work;

SP_WORK Init_work_tbl[364] = {
  {0, 0, 0xFF, 0x58, 0, 0x1E, 0x100, 3, 0, 0x80, 0},
  {0, 0, 0x18, 0x18, 0x10, 0x20, 0x100, 2, 0, 0x40, 0},
  {0, 0, 8, 0xA, 0xE0, 0xA, 0, 4, 2, 0x80, 0},
  {0xC, 0xA, 0xFC, 0x8B, 0, 0x75, 0x100, 6, 0, 0x80, 0},
  {0x10, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x15, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x1F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x29, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x33, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x3D, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x47, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x51, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x5B, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x65, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x6F, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x79, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x10, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x18, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x20, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x28, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x30, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x38, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x40, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x48, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x50, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x58, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x60, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x68, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x70, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x78, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x80, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x88, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x90, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0x98, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA0, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xA8, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB0, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xB8, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC0, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xC8, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD0, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xD8, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE0, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xE8, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF0, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
  {0xF8, 0x83, 8, 0xA, 0, 0, 0, 5, 2, 0x80, 0},
};

void Windows(void) {
  switch (pCtcb->Routine) {
    case 0:
      Task_suspend(0);
      Fade_off(0);
      pCtcb->Routine = 1;
      Window_type = G.Window_no & 3;
    case 1:
      switch (Window_type) {
        case 0:
          Computer200();
          if (!pCtcb->Stop) {
            goto sleep;
          }
          break;
        case 1:
          Computer613();
          if (pCtcb->Stop) {
            break;
          }
        sleep:
          Task_sleep(1);
          break;
        default:
          Task_signal(0);
          Task_exit();
          pCtcb->Routine = 0;
          break;
      }
      break;
  }
}

ulong Keyboard_Input(ulong Length, ulong Flg) {
  COM_WORK *pCom;
  ulong i;
  ulong Mend;

  pCom = pCom_work;
  Mend = 0;
  if (Keyboard()) {
    pCom->Key_input_flg = 1;
    if (pCom->Moji_code == 1) {
      pCom->nMoji = 0;
      goto Enter;
    }
    if (!Length) {
      switch (Flg) {
        case 0:
          pCom->In_buf[pCom->nMoji] = pCom->Moji_code;
          if (pCom->Moji_code == 26) {
            pCom->nMoji = 1;
            Console_put('Y');
            goto Enter;
          }
          if (pCom->Moji_code == 15) {
            pCom->nMoji = 1;
            Console_put('N');
            goto Enter;
          }
          break;
        case 1:
          pCom->In_buf[pCom->nMoji] = pCom->Moji_code;
          if (pCom->Moji_code == 2) {
            pCom->nMoji = 1;
            Console_put('A');
            goto Enter;
          }
          if (pCom->Moji_code == 3) {
            pCom->nMoji = 1;
            Console_put('B');
            goto Enter;
          }
          if (pCom->Moji_code == 4) {
            pCom->nMoji = 1;
            Console_put('C');
            goto Enter;
          }
          if (pCom->Moji_code == 5) {
            pCom->nMoji = 1;
            Console_put('D');
            goto Enter;
          }
          break;
        case 2:
          pCom->nMoji = 1;
          goto Enter;
      }
      return 0;
    }
    switch (pCom->Moji_code) {
      case 28:
      Enter:
        Cprint(0, (uchar *)"]", &Mend);
        for (i = 0; i < pCom->nMoji; i++) {
          pCom->In_buf[i] = (char)Get_moji_code(pCom->In_buf[i]);
        }
        pCom->In_buf[i] = 0;
        pCom->nMoji = 0;
        return 1;
      case 29:
        if (pCom->nMoji) {
          pCom->Cx--;
          pCom->nMoji--;
          Console_put(' ');
        }
        break;
      default:
        if (pCom->nMoji < Length) {
          if (Flg) {
            Console_put('*');
          } else {
            Console_put(Get_moji_code(pCom->Moji_code));
          }
          pCom->In_buf[pCom->nMoji] = pCom->Moji_code;
          pCom->Cx++;
          pCom->nMoji++;
        }
        break;
    }
  }
  return 0;
}

static void Keyboard_set(ulong Flg, ulong W, ulong H) {
  ulong Col;
  COM_WORK *pCom;
  SP_WORK *pSp;
  SP_WORK *pInit;

  Col = 128;
  DEBUG_PRINT("keyboard color %d", Col);
  pCom = pCom_work;
  pSp = &pCom->Sp_work[0];
  pInit = &Init_work_tbl[0];
  pSp->Be_flg = Flg;
  pSp->Col = Col;
  pSp->Pos_x = pInit->Pos_x + 0x30;
  pSp->Pos_y = pInit->Pos_y + 0x8e;
  pSp->W = W;
  pSp->H = H;
  pSp++;
  pSp->Be_flg = Flg;
  pCom->Kx = 1;
  pCom->Ky = 0;
  pCom->Key_input_flg = 0;
}

ulong Keyboard(void) {
  COM_WORK *pCom;
  ulong Key_flg;

  pCom = pCom_work;
  Key_flg = 0;
  Pad_rep_set(0xf000, 0x20a);
  if (G.System_flg & SYS_PAD_REPEAT) {
    if (G.Padd1 & PADD_UP) {
      pCom->Ky--;
      Key_flg = 1;
      if (pCom->Kx == 9 && pCom->Ky == 1) {
        pCom->Ky = 0;
      }
      if (pCom->Ky < 0) {
        pCom->Ky = 2;
      }
    }
    if (G.Padd1 & PADD_DOWN) {
      pCom->Ky++;
      Key_flg = 1;
      if (pCom->Ky > 2) {
        pCom->Ky = 0;
      }
    }
    if (G.Padd1 & PADD_LEFT) {
      pCom->Kx--;
      Key_flg = 1;
      if (pCom->Kx < 0) {
        pCom->Kx = 9;
      }
    }
    if (G.Padd1 & PADD_RIGHT) {
      pCom->Kx++;
      Key_flg = 1;
      if (pCom->Kx > 9) {
        pCom->Kx = 0;
      }
    }
    if (Key_flg) {
      Snd_se_stad(0x2100000, 0);
    }
  }
  pCom->Kcursor_disp += pCom->Kcursor_add;
  if (pCom->Kcursor_disp == 96 || pCom->Kcursor_disp == 64) {
    pCom->Kcursor_add *= -1;
  }
  pCom->Sp_work[1].Col = pCom->Kcursor_disp;
  pCom->Sp_work[1].Pos_x = pCom->Kx * 24 + 52;
  pCom->Sp_work[1].Pos_y = pCom->Ky * 24 + 154;
  pCom->Sp_work[1].U = pCom->Kx * 24 + 4;
  pCom->Sp_work[1].V = pCom->Ky * 24 + 42 - pCom->Key_input_flg;
  pCom->Sp_work[1].W = 24;
  pCom->Sp_work[1].H = 23 - pCom->Key_input_flg;
  if (pCom->Kx == 9 && pCom->Ky >= 1) {
    pCom->Sp_work[1].Pos_y = 178;
    pCom->Sp_work[1].V = 66 - pCom->Key_input_flg;
    pCom->Sp_work[1].H = 47 - pCom->Key_input_flg;
  }
  pCom->Key_input_flg = 0;
  if (G.Key_trg & KEY_CONFIRM) {
    Snd_se_stad(0x2090000, 0);
    pCom->Moji_code = pCom->Kx + pCom->Ky * 10;
    if (pCom->Moji_code == 9) {
      pCom->Moji_code = 30;
    }
    if (pCom->Moji_code < 9) {
      pCom->Moji_code++;
    }
    if (pCom->Moji_code == 19) {
      pCom->Moji_code = 29;
    }
    if (pCom->Moji_code > 19) {
      pCom->Moji_code--;
    }
    pCom->Cursor_disp = 16;
  } else {
    pCom->Moji_code = 0;
  }
  if (G.Key_trg & KEY_CANCEL) {
    pCom->Moji_code = 1;
  }
  return pCom->Moji_code;
}

ulong Wframe_in_out(void) {
  switch (G.Up_key_rtn) {
    case 1:
      Snd_se_stad(0x2060000, 0);
    case 5:
      G.Up_wnd_rtn = 0;
      G.Up_key_rtn = 5;
      if (Wframe_move(48, 142, 247, 87)) {
        return 1;
      }
      Keyboard_set(1, 247, 87);
      break;
    case 2:
      Snd_se_stad(0x2070000, 0);
    case 6:
      Keyboard_set(0, 0, 0);
      G.Up_wnd_rtn = 1;
      G.Up_key_rtn = 6;
      if (Wframe_move(48, 142, 247, 87)) {
        return 1;
      }
      break;
    case 3:
      Snd_se_stad(0x2060000, 0);
    case 7:
      G.Up_wnd_rtn = 0;
      G.Up_key_rtn = 7;
      if (Wframe_move(16, 21, 240, 120)) {
        return 1;
      }
      break;
    case 4:
      Snd_se_stad(0x2070000, 0);
    case 8:
      G.Up_wnd_rtn = 1;
      G.Up_key_rtn = 8;
      if (Wframe_move(16, 21, 240, 120)) {
        return 1;
      }
      break;
  }
  G.Up_key_rtn = 0;
  return 0;
}

static void Wframe_set(long x0, long y0, long x1, long y1) {
  COM_WORK *pCom;
  LINE_F2 *p;
  long i;

  pCom = pCom_work;
  p = pCom->Line_work[G.Cbuf_id];
  for (i = 0; i < 4; i++) {
    *(ulong *)&p[i].r0 = Swap32(0xffffff);
  }
  p[0].x0 = (short)x0;
  p[0].x1 = (short)x1;
  p[1].x0 = (short)x0;
  p[1].x1 = (short)x1;
  p[2].x0 = (short)x0;
  p[2].x1 = (short)x0;
  p[3].x0 = (short)x1;
  p[3].x1 = (short)x1;
  p[0].y0 = (short)y0;
  p[0].y1 = (short)y0;
  p[1].y0 = (short)y1;
  p[1].y1 = (short)y1;
  p[2].y0 = (short)y0;
  p[2].y1 = (short)y1;
  p[3].y0 = (short)y0;
  p[3].y1 = (short)y1;
  i = 3;
  do {
    pCom->Line_work[G.Cbuf_id][i].code = 0;
    Spr_line_put(&pCom->Line_work[G.Cbuf_id][i], 6, 0, 10.0f);
    i--;
  } while (i >= 0);
}

ulong Wframe_move(ulong X, ulong Y, ulong W, ulong H) {
  COM_WORK *pCom;

  pCom = pCom_work;
  switch (G.Up_wnd_rtn) {
    case 0:
      if (pCom->Key_timer > 12) {
        pCom->Key_timer = 0;
        G.Up_wnd_rtn = 0;
        return 0;
      }
      Wframe_set(X, Y, X + pCom->Key_timer * (W / 12), Y + pCom->Key_timer * (H / 12));
      pCom->Key_timer++;
      return 1;
    case 1:
      if (pCom->Key_timer > 12) {
        pCom->Key_timer = 0;
        G.Up_wnd_rtn = 0;
        return 0;
      }
      Wframe_set(X, Y, X + W - pCom->Key_timer * W / 12, Y + H - pCom->Key_timer * H / 12);
      pCom->Key_timer++;
      return 1;
  }
  return 0;
}

ulong Get_moji_code(uchar Moji) {
  return Moji + 0x3f;
}

ulong Cprint(ulong Speed, uchar *pMess, ulong *Mend) {
  uchar *pBuf;
  uchar Ret_flg;
  uchar n;
  COM_WORK *pCom;

  pCom = pCom_work;
  if (*Mend) {
    return 0;
  }
  if (pCom->pMess_start != pMess) {
    pCom->pMess_start = pMess;
    pCom->pMess = pMess;
    pCom->Wait = 1;
  }
  if (--pCom->Wait) {
    return 0;
  }
  pCom->Wait = Speed;
  Ret_flg = 0;
  while (*pCom->pMess) {
    switch (*pCom->pMess) {
      case ']':
        pCom->Cx = 0;
        pCom->Cy++;
        break;
      case '[':
        pCom->Wait = (*++pCom->pMess - '0') * 100;
        pCom->Wait += (*++pCom->pMess - '0') * 10;
        pCom->Wait += *++pCom->pMess - '0';
        pCom->pMess++;
        return 0;
      case '^':
        n = (*++pCom->pMess - '0') * 10;
        n += *++pCom->pMess - '0';
        pCom->Cx -= n;
        break;
      case '|':
        pCom->Ccol = *++pCom->pMess - '0';
        break;
      default:
        pBuf = &pCom->Con_buf[pCom->Cy][pCom->Cx];
        *pBuf = *pCom->pMess;
        pBuf = &pCom->Con_col_buf[pCom->Cy][pCom->Cx];
        *pBuf = pCom->Ccol;
        pCom->Cursor_disp = 16;
        pCom->Cx++;
        Ret_flg = 1;
        break;
    }
    if (pCom->Cx >= 30) {
      pCom->Cx = 0;
      pCom->Cy++;
    }
    if (pCom->Cy >= 12) {
      pCom->Cy--;
      Console_roll_up();
    }
    Snd_se_stad(0x2100000, 0);
    pCom->pMess++;
    if (Speed && Ret_flg) {
      return 0;
    }
  }
  pCom->pMess_start = 0;
  *Mend = 1;
  return 1;
}

void Console_put(uchar Moji) {
  COM_WORK *pCom;

  pCom = pCom_work;
  pCom->Con_buf[pCom->Cy][pCom->Cx] = Moji;
}

void Console_roll_up(void) {
  ulong i;
  COM_WORK *pCom;

  pCom = pCom_work;
  for (i = 0; i < 11; i++) {
    Memcpy(pCom->Con_buf[i], pCom->Con_buf[i + 1], 30);
    Memcpy(pCom->Con_col_buf[i], pCom->Con_col_buf[i + 1], 30);
  }
  for (i = 0; i < 30; i++) {
    pCom->Con_buf[11][i] = ' ';
    pCom->Con_col_buf[11][i] = 0;
  }
}

void Console_clr(void) {
  ulong i;
  COM_WORK *pCom;
  uchar *pCon;
  uchar *pCol;

  pCom = pCom_work;
  pCon = pCom->Con_buf[0];
  pCol = pCom->Con_col_buf[0];
  for (i = 0; i < 360; i++) {
    *pCon++ = ' ';
    *pCol++ = 0;
  }
  pCom->Ccol = 0;
  pCom->Cx = pCom->Cy = 0;
}

void Console_trans(ulong Be_flg) {
  COM_WORK *pCom;
  uchar *pCon;
  uchar *pCol;
  ushort Uv;
  SP_WORK *pSp;
  SP_WORK *pSp_end;

  pCom = pCom_work;
  pCon = pCom_work->Con_buf[0];
  pCol = pCom_work->Con_col_buf[0];
  pSp = &pCom->Sp_work[4];
  pSp_end = pSp + 360;
  do {
    Uv = *pCon - 32;
    *(ulong *)&pSp->W = Swap_half32(0xa0008);
    pSp->U = (Uv % 32) << 3;
    pSp->V = (Uv / 32) * 10;
    pSp->Clut = (((*pCol << 4) + 0x100) >> 4) | 0x7e00;
    pSp->Be_flg = Be_flg;
    pSp++;
    pCon++;
    pCol++;
  } while (pSp < pSp_end);
  pCom->Sp_work[2].Pos_x = pCom->Cx * 8 + 16;
  pCom->Sp_work[2].Pos_y = pCom->Cy * 10 + 21;
  pCom->Cursor_disp = (pCom->Cursor_disp + 1) & 0x1f;
  pCom->Sp_work[2].Clut = pCom->Ccol + 0x7e10;
  if (Be_flg) {
    pCom->Sp_work[2].Be_flg = pCom->Cursor_disp & 0x10;
  } else {
    pCom->Sp_work[2].Be_flg = 0;
  }
  pCom->Sp_work[3].Be_flg = Be_flg;
}

void Sprite_Trans(ulong nPacket) {
  SPRT *pP;
  SP_WORK *pSp;
  SP_WORK *pSp_end;
  COM_WORK *pCom;
  long Flg;

  pCom = pCom_work;
  pP = pCom->Packet[G.Cbuf_id];
  pSp = pCom->Sp_work;
  pSp_end = pSp + nPacket;
  Flg = 0;
  do {
    if (pSp->Be_flg) {
      *(ulong *)&pP->u0 = *(ulong *)&pSp->U;
      if (pP->u0 || pP->v0) {
        pP->tag = Swap32(0x4000000);
        *(ulong *)&pP->r0 = Swap32((pSp->Semi << 24) + 0x64000000 + pSp->Col + (pSp->Col << 8) + (pSp->Col << 16));
        *(ulong *)&pP->x0 = *(ulong *)&pSp->Pos_x;
        *(ulong *)&pP->w = *(ulong *)&pSp->W;
        pP->code = 0;
        if (pP->r0 != 0x80) {
          Spr_sprt_put(pP, 0x30, pSp->Pri, pP->clut);
        } else {
          Spr_sprt_put(pP, 0x30, pSp->Pri, pP->clut);
        }
        Flg = 1;
      }
      pP++;
    }
    pSp++;
  } while (pSp < pSp_end);
  if (Flg) {
    TILE t;

    t.r0 = 0;
    t.g0 = 0;
    t.b0 = 0;
    t.x0 = 12;
    t.y0 = 10;
    t.w = 252;
    t.h = 139;
    t.code = 2;
    t.tag = 0;
    Spr_tile_put(&t, 0, 1);
  }
}

void Set_sp_work(SP_WORK *pDst, SP_WORK *pSp) {
  ((ulong *)pDst)[0] = ((ulong *)pSp)[0];
  ((ulong *)pDst)[1] = ((ulong *)pSp)[1];
  pDst->U = pSp->U;
  pDst->V = pSp->V;
  pDst->Clut = (pSp->Clut >> 4) | 0x7e00;
  ((ulong *)pDst)[3] = Swap32(pSp->Pri + (pSp->Semi << 8) + (pSp->Col << 16) + (pSp->Be_flg << 24));
}
