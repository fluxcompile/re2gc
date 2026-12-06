#include "re2.h"
#include "d_put.h"
#include "gx_func.h"
#include "gx_types.h"
#include "gxt.h"
#include "heap.h"
#include "hsd_func.h"
#include "os_func.h"
#include "shi_han.h"
#include "sys.h"
#include "sys_dvd.h"

extern ulong seed;

ulong D_sys_main_0[2]; /* only [0] is used; [1] pads D_sys_main_8 to 0x8 */

static inline ulong *Rand_seed_ptr_set(ulong *p) {
  ulong *old;

  old = HSD_RandSeedPtr;
  HSD_RandSeedPtr = p;
  return old;
}

void Sys_vi_start(void) {
  Pad_queue_flush(0);
  HSD_VISetBlack(0);
  HSD_VISetUserPostRetraceCallback(Vi_retrace_cb);
  (void)Rand_seed_ptr_set(&seed);
}

void Sys_vi_stop(void) {
  HSD_VISetBlack(1);
  HSD_VISetUserPostRetraceCallback(0);
}

void func_1760(long a);
void Sys_render_pass(ulong Flg);

#ifndef DOL
ulong Sys_vcount_get(long a) {
  if (a == 0) {
    D_sys_main_0[0] = VIGetRetraceCount();
  }
  return D_sys_main_0[0];
}
#endif

ulong Sys_frame_wait(long n) {
  ulong t;
  long r;

  if (Sys_conf.Debug) {
    HSD_PerfSetTotalTime();
  }
  if (n >= 0) {
    if (n != 0) {
      do {
        t = D_sys_main_0[0];
      } while (VIGetRetraceCount() - t < n);
      r = (uchar)HSD_PadGetRawQueueCount();
    } else {
      do {
        r = (uchar)HSD_PadGetRawQueueCount();
      } while (r == 0);
    }
    D_sys_main_0[0] = VIGetRetraceCount();
  }
  if (Sys_conf.Debug) {
    HSD_PerfInitStat();
  }
  if (Sys_conf.Debug) {
    HSD_PerfSetStartTime();
  }
  return r;
}

typedef struct HSD_CLASS_INFO {
  void (*info_init)(void); /* 0x00 */
  ulong flags;            /* 0x04 */
  char *library_name;     /* 0x08 */
  char *class_name;       /* 0x0C */
  short obj_size;         /* 0x10 */
  short info_size;        /* 0x12 */
  struct HSD_CLASS_INFO *parent; /* 0x14 */
  struct HSD_CLASS_INFO *next; /* 0x18 */
  struct HSD_CLASS_INFO *child; /* 0x1C */
  ulong nb_exist;         /* 0x20 */
  ulong nb_peak;          /* 0x24 */
  void *(*alloc)(struct HSD_CLASS_INFO *c); /* 0x28 */
  long (*init)(void *o);  /* 0x2C */
  void (*release)(void *o); /* 0x30 */
  void (*destroy)(void *o); /* 0x34 */
} HSD_CLASS_INFO;

typedef struct HSD_COBJ {
  HSD_CLASS_INFO *class_info; /* 0x0 */
  ushort ref_count;       /* 0x4 */
} HSD_COBJ;

void Sys_debug_draw(long Flg);

HSD_COBJ *D_sys_main_8;

#define VEC_SET(p, a, b, c) ((p)->x = (a), (p)->y = (b), (p)->z = (c), (p))

static inline HSD_COBJ *CObj_ref(HSD_COBJ *c) {
  if (c) {
  }
  return c;
}

void Sys_render(long a) {
  VI_DATA *pR;

  Sys_work.Render_cnt++;
  if (Sys_conf.Debug) {
    HSD_PerfSetCPUTime();
  }
  func_1760(0);
  if (HSD_VIGetEFBDrawEnable()) {
    pR = &HSD_VIData;
    (void)Rand_seed_ptr_set(&HSD_RandMax);
    if (pR->rmode.xfbHeight <= 0x108 || pR->rmode.aa == 0) {
      HSD_StartRender(0);
      Sys_render_pass(0);
      HSD_Init_803755A8();
      Video_bright_set(G.Option_flg);
      if (Sys_conf.Debug) {
        HSD_PerfSetDrawTime();
      }
      Sys_task_run(0x1e, 0x23);
      HSD_VISetEFBDrawDone();
      HSD_VICopyXFBAsync(0);
      HSD_VISetXFBDrawDone();
    } else {
      HSD_StartRender(1);
      Sys_render_pass(0);
      HSD_Init_803755A8();
      HSD_VICopyXFBAsync(1);
      HSD_StartRender(2);
      Sys_render_pass(0);
      HSD_Init_803755A8();
      Video_bright_set(G.Option_flg);
      if (Sys_conf.Debug) {
        HSD_PerfSetDrawTime();
      }
      Sys_task_run(0x1e, 0x23);
      HSD_VISetEFBDrawDone();
      HSD_VICopyXFBAsync(2);
      HSD_VISetXFBDrawDone();
    }
    (void)Rand_seed_ptr_set(&seed);
  }
  D_put_reset();
  Video_bright_reset();
}

void Sys_debug_init(long a) {
  Vec v;
  float Vp[4];
  float Sc[2];
  HSD_COBJ *cobj;

  cobj = HSD_CObjAlloc();
  HSD_CObjSetFlags(cobj, 0);
  HSD_CObjSetProjectionType(cobj, 3);
  HSD_CObjGetViewportf(cobj, Vp);
  HSD_CObjGetScissor(cobj, (ushort *)Sc);
  HSD_CObjSetViewportfx4(cobj, 0.0f, 640.0f, 0.0f, 480.0f);
  HSD_CObjSetScissorx4(cobj, 0, 640, 0, 480);
  HSD_CObjSetEyePosition(cobj, VEC_SET(&v, 0.0f, 0.0f, 5000.0f));
  HSD_CObjSetInterest(cobj, VEC_SET(&v, 0.0f, 0.0f, 0.0f));
  HSD_CObjSetRoll(cobj, 0.0f);
  HSD_CObjSetNear(cobj, 1.0f);
  HSD_CObjSetFar(cobj, 10000.0f);
  HSD_CObjSetOrtho(cobj, 0.0f, 480.0f, 0.0f, 640.0f);
  D_sys_main_8 = CObj_ref(cobj);
  HSD_DebugPerfSetDisp(2, 1, 0);
  HSD_DebugDispAddFunc((void (*)())Sys_mem_bar_item);
  HSD_DebugDispAddFunc(HSD_DebugPerfGetItems);
  Dbg_print_init(0, 0x100);
}

static inline long Obj_ref_dec(HSD_COBJ *o) {
  long ret;

  ret = o->ref_count == (ushort)-1;
  if (ret) {
    return ret;
  }
  ret = o->ref_count == 0;
  o->ref_count--;
  return ret;
}

void Sys_debug_exit(void) {
  HSD_COBJ *cobj;

  Dbg_print_exit();
  HSD_DebugDispRemoveFunc((void (*)())Sys_mem_bar_item);
  HSD_DebugDispRemoveFunc(HSD_DebugPerfGetItems);
  cobj = D_sys_main_8;
  if (cobj && Obj_ref_dec(cobj) && cobj) {
    cobj->class_info->release(cobj);
    cobj->class_info->destroy(cobj);
  }
}

void func_1760(long a) {
}

void Sys_render_pass(ulong Flg) {
  if (Sys_work.Flg & SYSF_DVD_ERR) {
    Dvd_err_draw();
  } else {
    Gxt_tlut_cache_clear();
    Sys_task_run(10, 0x1e);
  }
  HSD_StateInvalidate(-1);
  D_put_flg_and(-4);
  Sys_work.Draw_flg &= 0xfff82001;
  Sys_debug_draw(Flg);
}

void Sys_debug_draw(long Flg) {
  if (!(Sys_conf.Flg & CONF_DEBUG_DISP)) {
    Flg |= 3;
  }
  if (Sys_conf.Debug == 0) {
    Flg |= 3;
  }
  if (Sys_conf.Debug == 1) {
    Flg |= 2;
  }
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 1, 0, 2, 2);
  if (!(Flg & 1)) {
    HSD_CObjSetOrtho(D_sys_main_8, -445.0f, 35.0f, -20.0f, 620.0f);
    HSD_CObjSetCurrent(D_sys_main_8);
    HSD_DebugPerfUpdate();
    HSD_DebugDispDraw();
  }
  if (!(Flg & 2)) {
    HSD_CObjSetOrtho(D_sys_main_8, 0.0f, 480.0f, 0.0f, 640.0f);
    HSD_CObjSetCurrent(D_sys_main_8);
    if (Sys_conf.Flg & CONF_HEAP_BAR) {
      Sys_heap_draw(&Sys_heap, 0x14, 0x1a8);
    } else {
      Sys_heap_draw(&Sys_heap, 0x14, 0x1c6);
    }
  }
  if (!(Flg & 4)) {
    HSD_CObjSetOrtho(D_sys_main_8, 0.0f, 480.0f, 0.0f, 640.0f);
    HSD_CObjSetCurrent(D_sys_main_8);
    Dbg_print_draw();
    HSD_CObjEndCurrent();
  }
}
