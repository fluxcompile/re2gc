#include "re2.h"
#include "debug_print.h"
#include "gx_func.h"
#include "gx_types.h"
#include "heap.h"
#include "hsd_func.h"
#include "mc_card.h"
#include "msl_func.h"
#include "os_func.h"
#include "pad.h"
#include "sys.h"
#include "sys_dvd.h"
#include "system.h"
#include "va_args.h"

/* System code: heap reports, the reset check, the file mode and system allocations. */

typedef struct MEM_INFO {
  ulong Total;            /* 0x00 */
  ulong System;           /* 0x04 */
  ulong Xfb;              /* 0x08 */
  ulong Gxinfo;           /* 0x0C */
  ulong Heap;             /* 0x10 */
} MEM_INFO;

typedef struct MEM_BAR_ENT {
  float Pos;              /* 0x0 */
  GXColor Col;              /* 0x4 */
} MEM_BAR_ENT;

/* Memory use bar (Sys_mem_bar_item fills it in). */
typedef struct MEM_BAR {
  long *pData;            /* 0x00 */
  long unk4;              /* 0x04 */
  long Size;              /* 0x08 */
  GXColor Col;              /* 0x0C */
  long unk10;             /* 0x10 */
  uchar pad14[0x74];      /* 0x14 */
  long unk88;             /* 0x88 */
  long unk8C;             /* 0x8C */
  MEM_BAR_ENT Ent[16];    /* 0x90 */
} MEM_BAR;

void Sys_mem_info_report(void);
void F_SetModeDvd(void);
long F_GetSystemAllocNum(void);

static GXColor Mem_bar_col_sys = {0xFF, 0xFF, 0xFF, 0xFF};
static GXColor Mem_bar_col_xfb = {0x60, 0x60, 0x60, 0xFF};
static GXColor Mem_bar_col_gx = {0xFF, 0x00, 0x00, 0xFF};
static GXColor Mem_bar_col_heap = {0x00, 0xFF, 0x00, 0xFF};

typedef struct F_ENT {
  long unk0;              /* 0x0 */
  long unk4;              /* 0x4 */
  long unk8;              /* 0x8 */
} F_ENT;

typedef struct F_TABLE {
  short Init;             /* 0x00 */
  short Stat;             /* 0x02 */
  short Num;              /* 0x04 */
  F_ENT *pEnt;            /* 0x08 */
  long Size;              /* 0x0C */
  long Buf;               /* 0x10 */
  long Cur;               /* 0x14 */
} F_TABLE;

#pragma cplusplus on
extern "C" {
MEM_BAR Mem_bar;
#ifdef DOL
ulong Rand_seed[2];
#endif
short F_mode;
long F_system_alloc_num;
#ifdef DOL
long D_sys_mem_5DB8;
#endif
F_TABLE F_cache;
}
#pragma cplusplus off

void Sys_mem_report(long Lv) {
  ulong Size;
  ulong Remain;

  if (Lv == 0) {
    Lv = Sys_conf.Debug;
  }
  if (Lv != 0) {
    HSD_LeakCheck(0);
    hsdDumpClassStat(0, 1, 1);
    HSD_ObjGetHeapInfo(&Size, &Remain);
    HSD_ObjAllocGetTotalSize();
    HSD_ObjGetHeapRemain();
    HSD_ObjAllocGetUsedSize();
    HSD_ObjAllocGetFreeSize();
    HSD_ObjDumpStat();
    Sys_mem_info_report();
    if (Lv > 2) {
      Sys_heap_report(&Sys_heap);
    }
    Aram_cache_report(0);
    Dump_work_report(0);
  }
  Sys_heap_used_num(&Sys_heap);
  Sys_heap_free_num(&Sys_heap);
  Sys_task_num();
}

#ifdef DOL
void F_SetMode(long Mode);

void Sys_reset_code_ck(void) {
  if (OSGetResetCode() == 0x80000000 && DVDCheckDisk() == 0) {
    OSResetSystem(1, 0, 0);
  }
}
#endif

void Sys_reset_ck(long Mode) {
  if ((Sys_work.Flg & SYSF_RESET) && Dvd_queue_num() == 0 && (Sys_work.Flg & (SYSF_NO_RESET | SYSF_BUSY)) == 0) {
    HSD_PadReset();
    Pad_rumble_off();
    HSD_VISetUserPreRetraceCallback(0);
    HSD_VISetUserPostRetraceCallback(0);
    HSD_VISetBlack(1);
    Sys_render(0);
    Sys_render(0);
    GXFlush();
    if (Mode != 0) {
      if (Mode > 0) {
        OSResetSystem(1, 0, 1);
      } else {
        OSResetSystem(1, 0, 0);
      }
    } else {
      OSResetSystem(0, 0, 0);
    }
    while (1) {
    }
  }
}

void Sys_reset_func_set(void (*Func)(long a)) {
  Sys_work.Reset_func = Func;
}

void Sys_soft_reset_ck(void) {
  if (Sys_work.Reset_func && (Sys_work.Flg & SYSF_RESET) && Dvd_queue_num() == 0 &&
      (Sys_work.Flg & (SYSF_NO_RESET | SYSF_BUSY)) == 0) {
    HSD_PadReset();
    Pad_rumble_off();
    ((uchar *)&HSD_VIData)[0x50] = 1;
    Mc_unmount_all();
    Sys_work.Flg &= ~(SYSF_RESET | SYSF_RESET_DOWN);
    if (Sys_work.Reset_func) {
      Sys_work.Reset_func(0);
    }
  }
}

void Sys_panic(char *fmt, ...) {
  va_list ap;

  va_start(ap, fmt);
  *(long *)1 = 0;
}

MEM_BAR *Sys_mem_bar_item(void) {
  MEM_INFO *pInfo;
  long Mb;
  long Free;
  float Pos;

  if (Sys_conf.Debug <= 1) {
    return 0;
  }
  pInfo = HSD_GetMemReport();
  Free = OSCheckHeap(HSD_GetHeap());
  Mb = (pInfo->Total + 0xfffff) >> 20;
  if (Mb == 0) {
    return 0;
  }
  Mem_bar.unk4 = 1;
  Mem_bar.Size = Mb;
  Mem_bar.Col = Mem_bar_col_sys;
  Mem_bar.unk10 = -1;
  Mem_bar.pData = &Mem_bar.unk88;
  Mem_bar.unk8C = 2;
  Pos = (float)(pInfo->System + 0x80000) / 1048576.0f / Mb;
  if (Pos > 1.0f) {
    Pos = 1.0f;
  }
  Mem_bar.Ent[0].Pos = Pos;
  Mem_bar.Ent[0].Col = Mem_bar_col_sys;
  Pos += (float)pInfo->Xfb / 1048576.0f / Mb;
  if (Pos > 1.0f) {
    Pos = 1.0f;
  }
  Mem_bar.Ent[1].Pos = Pos;
  Mem_bar.Ent[1].Col = Mem_bar_col_xfb;
  Pos += (float)pInfo->Gxinfo / 1048576.0f / Mb;
  if (Pos > 1.0f) {
    Pos = 1.0f;
  }
  Mem_bar.Ent[2].Pos = Pos;
  Mem_bar.Ent[2].Col = Mem_bar_col_gx;
  Pos += (float)(pInfo->Heap - Free) / 1048576.0f / Mb;
  if (Pos > 1.0f) {
    Pos = 1.0f;
  }
  Mem_bar.Ent[3].Pos = Pos;
  Mem_bar.Ent[3].Col = Mem_bar_col_heap;
  Mem_bar.Ent[4].Pos = -1.0f;
  Mem_bar.unk88 = 0;
  return &Mem_bar;
}

#ifndef DOL
void Sys_mem_info_print(void) {
  MEM_INFO *pInfo;
  ulong Free;
  ulong Kb;

  if (Sys_conf.Debug > 1) {
    pInfo = HSD_GetMemReport();
    Free = OSCheckHeap(HSD_GetHeap());
    Kb = pInfo->Total >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    Dbg_printf("TOTAL     %5.5dKB\n", Kb);
    Kb = (pInfo->System + 0x80000) >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    Dbg_printf("SYSTEM    %5.5dKB\n", Kb);
    Kb = pInfo->Xfb >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    Dbg_printf("XFB       %5.5dKB\n", Kb);
    Kb = pInfo->Gxinfo >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    Dbg_printf("GXINFO    %5.5dKB\n", Kb);
    Kb = pInfo->Heap >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    Dbg_printf("HEAPTOTAL %5.5dKB (%d)\n", Kb, pInfo->Heap);
    Kb = (pInfo->Heap - Free) >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    Dbg_printf("HEAPUSE   %5.5dKB (%d)\n", Kb, pInfo->Heap - Free);
    Kb = Free >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    Dbg_printf("HEAPFREE  %5.5dKB (%d)\n", Kb, Free);
    Dbg_printf("F_SystemAlloc (%d)\n", F_GetSystemAllocNum());
  }
}

#endif

void Sys_mem_info_report(void) {
  MEM_INFO *pInfo;
  ulong Kb;
  ulong Free;

  if (Sys_conf.Debug > 1) {
    pInfo = HSD_GetMemReport();
    Free = OSCheckHeap(HSD_GetHeap());
    Kb = pInfo->Total >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    DEBUG_PRINT("TOTAL     %5.5dKB\n", Kb);
    Kb = (pInfo->System + 0x80000) >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    DEBUG_PRINT("SYSTEM    %5.5dKB\n", Kb);
    Kb = pInfo->Xfb >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    DEBUG_PRINT("XFB       %5.5dKB\n", Kb);
    Kb = pInfo->Gxinfo >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    DEBUG_PRINT("GXINFO    %5.5dKB\n", Kb);
    Kb = pInfo->Heap >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    DEBUG_PRINT("HEAPTOTAL %5.5dKB (%d)\n", Kb, pInfo->Heap);
    Kb = (pInfo->Heap - Free) >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    DEBUG_PRINT("HEAPUSE   %5.5dKB (%d)\n", Kb, pInfo->Heap - Free);
    Kb = Free >> 10;
    if (Kb > 99999) {
      Kb = 99999;
    }
    DEBUG_PRINT("HEAPFREE  %5.5dKB (%d)\n", Kb, Free);
    DEBUG_PRINT("F_SystemAlloc (%d)\n", F_GetSystemAllocNum());
  }
}

#ifdef DOL
static inline void Rand_seed_set(ulong Seed) {
  *HSD_RandSeedPtr = Seed;
}

void Sys_rand_init(long Seed) {
  DEBUG_PRINT("random seed %x\n", Seed);
  if (Seed == 0) {
    Seed++;
  }
  Rand_seed[0] = Seed;
  srand(Seed);
  Rand_seed_set(Seed);
}

void F_Init(long Mode) {
  DEBUG_PRINT("file mode %d\n", Mode);
  F_SetMode(Mode);
  F_CacheInit(0, 0);
  Dump_work_init(0);
  Aram_cache_init(0);
}
#endif

void F_SetMode(long Mode) {
  F_mode = Mode;
  switch (F_mode) {
  case 0:
  case 2:
    break;
  case 1:
    F_SetModeDvd();
    break;
  default:
    Sys_panic("F_SetMode: file mode error\n");
    break;
  }
}

#ifndef DOL
long F_GetMode(void) {
  return F_mode;
}

#endif

long F_GetSystemAllocNum(void) {
  return F_system_alloc_num;
}

#ifdef DOL
void F_CacheInit(long Num, long Size) {
  long i;

  if (Num == 0) {
    D_sys_mem_5DB8 = 0;
    F_cache.Init = 0;
    F_cache.Stat = 0;
    F_cache.pEnt = 0;
    F_cache.Size = 0;
    F_cache.Buf = 0;
    F_cache.Cur = 0;
  } else {
    F_cache.Init = 1;
    F_cache.Stat = 0;
    F_cache.Num = Num - 1;
    F_cache.pEnt = Sys_heap_alloc(&Sys_heap, Num * 12);
    for (i = 0; i < Num; i++) {
      F_cache.pEnt[i].unk0 = 0;
      F_cache.pEnt[i].unk4 = 0;
      F_cache.pEnt[i].unk8 = 0;
    }
    if (Size > 0) {
      F_cache.Size = Size;
      F_cache.Cur = F_cache.Buf = (long)Sys_heap_alloc(&Sys_heap, Size);
    } else {
      F_cache.Size = 0;
      F_cache.Cur = F_cache.Buf = 0;
    }
  }
}
#else
void *F_SystemAlloc(ulong Size) {
  void *p = OSAllocFromHeap((long)HSD_GetHeap(), Size);
  F_system_alloc_num++;
  return p;
}

void F_CacheClear(void) {
  long i;

  if (F_cache.Init != 0) {
    F_cache.Init = 1;
    F_cache.Stat = 0;
    for (i = 0; i < F_cache.Num; i++) {
      F_cache.pEnt[i].unk0 = 0;
      F_cache.pEnt[i].unk4 = 0;
      F_cache.pEnt[i].unk8 = 0;
    }
    F_cache.Cur = F_cache.Buf;
  }
}

long F_CacheGetNum(void) {
  if (F_cache.Init == 0) {
    return -2;
  }
  return F_cache.Stat;
}

#endif

void F_SetModeDvd(void) {
}
