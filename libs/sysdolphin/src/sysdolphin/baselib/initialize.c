#include "initialize.h"

#include <stdarg.h>

#include "aobj.h"
#include "class.h"
#include "debug.h"
#include "displayfunc.h"
#include "fobj.h"
#include "id.h"
#include "list.h"
#include "lobj.h"
#include "mtx.h"
#include "objalloc.h"
#include "random.h"
#include "robj.h"
#include "shadow.h"
#include "state.h"
#include "tev.h"
#include "video.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <dolphin/vi.h>

static void HSD_DVDInit(void);
static void HSD_GXInit(void);
static void HSD_OSInit(void);
static void HSD_ObjInit(void);

static void* FrameBuffer[HSD_VI_XFB_MAX];
static HSD_MemReport memReport;
static HSD_RenderPass current_render_pass;
static s32 invalidate_flags;
static s32 shown;
static int iparam_heap_max_size;
static s32 init_done;
static int current_pix_fmt;
static GXFifoObj* DefaultFifoObj;
static void* hsd_heap_next_arena_hi;
static void* hsd_heap_next_arena_lo;
static void* hsd_heap_arena_hi;
static void* hsd_heap_arena_lo;

static OSHeapHandle current_heap = -1;
static GXRenderModeObj* rmode = &GXNtsc480IntDf;
static int current_z_fmt = GX_ZC_MID;
static u32 iparam_fifo_size = HSD_DEFAULT_FIFO_SIZE;
static int iparam_xfb_max_num = HSD_DEFAULT_XFB_MAX_NUM;
static GXColor light_color = { 0 };

void HSD_InitComponent(void) {
  HSD_OSInit();
  {
    HSD_VIStatus vi_status;
    GXColor black = { 0, 0, 0, 0 };

    vi_status.rmode = *rmode;
    vi_status.black = GX_TRUE;
    vi_status.vf = GX_TRUE;
    vi_status.gamma = GX_GM_1_0;
    vi_status.clear_clr = black;
    vi_status.clear_z = GX_MAX_Z24;
    vi_status.update_clr = GX_ENABLE;
    vi_status.update_alpha = GX_ENABLE;
    vi_status.update_z = GX_ENABLE;

    HSD_VIInit(&vi_status, FrameBuffer[0], FrameBuffer[1], FrameBuffer[2]);
  }

  HSD_GXInit();
  HSD_DVDInit();
  HSD_IDSetup();
  VIWaitForRetrace();
  HSD_ObjInit();
  init_done = true;
}

void HSD_GXSetFifoObj(GXFifoObj* fifo) {
  memReport.gxfifo = iparam_fifo_size;
  DefaultFifoObj = fifo;
}

void HSD_DVDInit(void) {}

void** HSD_AllocateXFB(s32 nbuffer, GXRenderModeObj* rm) {
  s32 i;
  u32 fb_size;

  if (rm == NULL) {
    return NULL;
  }
  fb_size = ((rm->fbWidth + 0xF) & 0xFFF0) * rm->xfbHeight * 2;
  memReport.xfb = fb_size * nbuffer;
  for (i = 0; i < nbuffer; i++) {
    if ((FrameBuffer[i] = OSAllocFromArenaLo(fb_size, 32)) == NULL) {
      HSD_Panic(__FILE__, 232, "No memory space remains for XFB.\n");
    }
  }
  for (i = nbuffer; i < HSD_VI_XFB_MAX; i++) {
    FrameBuffer[i] = NULL;
  }
  return FrameBuffer;
}

GXFifoObj* HSD_AllocateFifo(u32 size) {
  GXFifoObj* fifo = OSAllocFromArenaLo(size, 32);

  if (fifo == NULL) {
    HSD_Panic(__FILE__, 251, "no space remains for gx fifo.\n");
  }
  return fifo;
}

static char str_missing_argument[] = "missing argument.\n";

void HSD_GXInit(void) {
  GXLightObj lightobj;
  int i;

  GXInitLightPos(&lightobj, 1, 0, 0);
  GXInitLightDir(&lightobj, 1, 0, 0);
  GXInitLightAttn(&lightobj, 1, 0, 0, 1, 0, 0);
  GXInitLightColor(&lightobj, light_color);

  for (i = 0; i < 8; i++) {
    GXLoadLightObjImm(&lightobj, HSD_Index2LightID(i));
  }
  HSD_StateInvalidate(-1);
}

void HSD_OSInit(void) {
  u32 arena_lo;
  u32 arena_hi;
  u32 limit;

  OSGetArenaLo();
  OSGetArenaHi();
  memReport.total = OSGetPhysicalMemSize();
  memReport.system = memReport.total - (u32) OSGetArenaHi() +
                     (u32) OSGetArenaLo() - memReport.xfb -
                     memReport.gxfifo;

  if (hsd_heap_next_arena_lo != NULL && hsd_heap_next_arena_hi != NULL) {
    hsd_heap_arena_lo = hsd_heap_next_arena_lo;
    hsd_heap_arena_hi = hsd_heap_next_arena_hi;
    hsd_heap_next_arena_lo = NULL;
    hsd_heap_next_arena_hi = NULL;
    current_heap = OSCreateHeap(hsd_heap_arena_lo, hsd_heap_arena_hi);
    OSSetCurrentHeap(current_heap);
    memReport.heap = (u32) hsd_heap_arena_hi - (u32) hsd_heap_arena_lo;
    HSD_ObjSetHeap(memReport.heap, NULL);
  } else {
    arena_lo = OSRoundUp32B(OSGetArenaLo());
    arena_hi = (u32) OSGetArenaHi();
    hsd_heap_arena_lo = (void*) arena_lo;
    if (iparam_heap_max_size > 0) {
      hsd_heap_arena_hi = (void*) (arena_lo + iparam_heap_max_size);
      if ((u32) hsd_heap_arena_hi > arena_hi) {
        hsd_heap_arena_hi = (void*) arena_hi;
      }
      hsd_heap_arena_hi = (void*) OSRoundDown32B(hsd_heap_arena_hi);
    } else {
      hsd_heap_arena_hi = (void*) OSRoundDown32B(arena_hi);
    }
    current_heap = OSCreateHeap(hsd_heap_arena_lo, hsd_heap_arena_hi);
    OSSetCurrentHeap(current_heap);
    memReport.heap = (u32) hsd_heap_arena_hi - (u32) hsd_heap_arena_lo;
    HSD_ObjSetHeap(memReport.heap, NULL);
    OSSetArenaLo(hsd_heap_arena_hi);
  }
}

OSHeapHandle HSD_GetHeap(void) {
  return current_heap;
}

void HSD_ResetHeap(void) {
  void (*cb_table[])(void* lo, void* hi) = {
    _HSD_AObjForgetMemory,
    _HSD_DispForgetMemory,
    _HSD_IDForgetMemory,
    _HSD_ObjAllocForgetMemory,
    _HSD_RandForgetMemory,
    _HSD_RObjForgetMemory,
    NULL,
  };
  uintptr_t heap_top;
  int i;

  hsdForgetClassLibrary("sysdolphin_base_library");
  HSD_ObjInit();
  for (i = 0; cb_table[i] != NULL; i++) {
    cb_table[i](hsd_heap_arena_lo, hsd_heap_arena_hi);
  }
  OSDestroyHeap(current_heap);
  if (hsd_heap_next_arena_lo != NULL && hsd_heap_next_arena_hi != NULL) {
    hsd_heap_arena_lo = hsd_heap_next_arena_lo;
    hsd_heap_arena_hi = hsd_heap_next_arena_hi;
    hsd_heap_next_arena_lo = NULL;
    hsd_heap_next_arena_hi = NULL;
  }
  current_heap = OSCreateHeap(hsd_heap_arena_lo, hsd_heap_arena_hi);
  OSSetCurrentHeap(current_heap);
  memReport.heap = (u32) hsd_heap_arena_hi - (u32) hsd_heap_arena_lo;
  HSD_ObjGetHeapInfo(NULL, &heap_top);
  if (heap_top == 0) {
    HSD_ObjSetHeap(memReport.heap, NULL);
  }
}

HSD_MemReport* HSD_GetMemReport(void) {
  return &memReport;
}

HSD_RenderPass HSD_GetCurrentRenderPass(void) {
  return current_render_pass;
}

void HSD_StartRender(HSD_RenderPass pass) {
  GXRenderModeObj* rmode = HSD_VIGetRenderMode();
  current_render_pass = pass;
  if (rmode->aa) {
    GXSetPixelFmt(GX_PF_RGB565_Z16, current_z_fmt);
  } else {
    GXSetPixelFmt(current_pix_fmt, GX_ZC_LINEAR);
  }
  GXSetFieldMode(rmode->field_rendering, rmode->xfbHeight < rmode->viHeight);
  if (invalidate_flags != 0) {
    if (invalidate_flags & 1) {
      GXInvalidateVtxCache();
    }
    if (invalidate_flags & 2) {
      GXInvalidateTexAll();
    }
    invalidate_flags = 0;
  }
}

void HSD_Init_803755A8(void) {
  if (current_render_pass != HSD_RP_OFFSCREEN) {
    return;
  }
}

void HSD_ObjInit(void) {
  HSD_ListInitAllocData();
  HSD_AObjInitAllocData();
  HSD_FObjInitAllocData();
  HSD_IDInitAllocData();
  HSD_VecInitAllocData();
  HSD_MtxInitAllocData();
  HSD_RObjInitAllocData();
  HSD_RenderInitAllocData();
  HSD_ShadowInitAllocData();
  HSD_ZListInitAllocData();
}

#ifdef MUST_MATCH
static char str_pix_fmt_neq_gx_pf_rgb565_z16[] = "pix_fmt != GX_PF_RGB565_Z16";
#endif

struct HSD_ObjDumpStat_types {
  HSD_ObjAllocData* (*func)(void);
  char* label;
};

void HSD_ObjDumpStat(void) {
  struct HSD_ObjDumpStat_types types[] = {
    { HSD_AObjGetAllocData, "aobj" },
    { HSD_FObjGetAllocData, "fobj" },
    { HSD_IDGetAllocData, "id" },
    { HSD_SListGetAllocData, "slist" },
    { HSD_DListGetAllocData, "dlist" },
    { HSD_VecGetAllocData, "vec" },
    { HSD_MtxGetAllocData, "mtx" },
    { HSD_RObjGetAllocData, "robj" },
    { HSD_RvalueObjGetAllocData, "rval" },
    { HSD_ShadowGetAllocData, "shadow" },
    { HSD_RenderGetAllocData, "render" },
    { HSD_ChanGetAllocData, "chan" },
    { HSD_TevRegGetAllocData, "tevreg" },
    { NULL, NULL }
  };
  int i;

  for (i = 0; types[i].label; i++) {
    OSReport("objalloc: %s\tusing %d\tfreed %d\tpeak %d\n", types[i].label,
             HSD_ObjAllocGetUsing(types[i].func()),
             HSD_ObjAllocGetFreed(types[i].func()),
             HSD_ObjAllocGetPeak(types[i].func()));
  }
}

bool HSD_SetInitParameter(HSD_InitParam param, ...) {
  va_list ap;
  bool ok = false;

  if (init_done) {
    if (!shown) {
      OSReport(
          "init parameter should be set before invoking HSD_Init().\n");
      shown = true;
    }
    return false;
  }

  va_start(ap, param);
  switch (param) {
  case HSD_INIT_FIFO_SIZE: {
    u32 fifo_size = va_arg(ap, u32);
    if (fifo_size > 0) {
      iparam_fifo_size = fifo_size;
      ok = true;
    }
  } break;

  case HSD_INIT_XFB_MAX_NUM: {
    u32 xfb_max_num = va_arg(ap, u32);
    if (xfb_max_num > 0) {
      iparam_xfb_max_num = xfb_max_num;
      ok = true;
    }
  } break;

  case HSD_INIT_HEAP_MAX_SIZE: {
    u32 heap_size = va_arg(ap, u32);
    if (heap_size < OSGetPhysicalMemSize()) {
      iparam_heap_max_size = heap_size;
      ok = true;
    }
  } break;

  case HSD_INIT_HEAP_ARENA: {
    void* lo = va_arg(ap, void*);
    void* hi = va_arg(ap, void*);
    hsd_heap_next_arena_lo = lo;
    hsd_heap_next_arena_hi = hi;
    ok = true;
  } break;

  case HSD_INIT_RENDER_MODE_OBJ: {
    GXRenderModeObj* rm = va_arg(ap, GXRenderModeObj*);
    if (rm != NULL) {
      rmode = rm;
      ok = true;
    }
  } break;

  case HSD_INIT_HEAP_MAX_NUM:
    OSReport("ERROR in HSD_SetInitParameter():\n");
    OSReport("  HSD_INIT_HEAP_MAX_NUM is obsolete since 1.3.0.0. \n");
    if (va_arg(ap, int) == 0) {
      ok = true;
    }
    break;

  case HSD_INIT_AUDIO_HEAP_SIZE:
    OSReport("ERROR in HSD_SetInitParameter():\n");
    OSReport("  HSD_INIT_AUDIO_HEAP_SIZE is obsolete since 1.3.0.0. \n");
    break;
  }
  va_end(ap);

  return ok;
}
