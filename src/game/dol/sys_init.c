/* Start-up of the Dolphin OS, the game heap and the sin/atan tables. */

#include "debug_print.h"
#include "heap.h"
#include "msl_func.h"
#include "os_func.h"
#include "sys.h"
#include "trig.h"
#include "types.h"

extern ushort *pAtan_tbl;

void *pSys_heap_buf;

void Sys_os_init(void) {
  OSInit();
  VIInit();
  DVDInit();
}

void Sys_os_exit(void) {
}

void Sys_heap_create(ulong Size) {
  void *lo;
  void *hi;

  lo = OSGetArenaLo();
  hi = OSGetArenaHi();
  lo = OSInitAlloc(lo, hi, 4);
  OSSetArenaLo(lo);
  DEBUG_PRINT("heap size %x", Size);
  pSys_heap_buf = OSAllocFromArenaLo(Size, 4);
  Sys_heap_init(&Sys_heap, pSys_heap_buf, Size);
  OSGetArenaLo();
  OSGetArenaHi();
}

void Sys_trig_tbl_init(void) {
  long i;
  float s;
  float a;

  pSin_tbl = Sys_heap_alloc(&Sys_heap, 0x10000);
  pAtan_tbl = Sys_heap_alloc(&Sys_heap, 0x1002);
  for (i = 0; i < 0x4000; i++) {
    s = sin(0.017453292f * ((360.0f * i) / 16384.0f));
    pSin_tbl[i] = s;
  }
  for (i = 0; i < 0x800; i++) {
    a = atan(i / 2048.0f);
    pAtan_tbl[i] = (ushort)(long)(10430.378f * a);
  }
  pAtan_tbl[0x800] = 0x2000;
}
