/* Debug model and texture viewer. */
#include "d_put.h"
#include "gc_misc.h"
#include "gx_func.h"
#include "gx_types.h"
#include "gxt.h"
#include "heap.h"
#include "hsd_func.h"
#include "pad.h"
#include "sys.h"
#include "system.h"

void PSMTXConcat();
void PSMTXMultVec();
void Gxt_tex_free();
void Gxt_model_gx_set();
long Emd_test_main();
long Emd_test_bg_load();
long Emd_test_model_load();
long Emd_test_move(long *pTask, ulong Msg);
long Emd_test_draw(long *pTask, ulong Msg);

/* Background pictures. */
char *Emd_test_bg_tbl[49] = {
  "cut/tim/stage1/rc1000.tim", "cut/tim/stage1/rc1007.tim", "cut/tim/stage1/rc1023.tim", "cut/tim/stage1/rc1024.tim",
  "cut/tim/stage1/rc1033.tim", "cut/tim/stage1/rc1039.tim", "cut/tim/stage1/rc1041.tim", "cut/tim/stage1/rc1056.tim",
  "cut/tim/stage1/rc1065.tim", "cut/tim/stage1/rc1071.tim", "cut/tim/stage1/rc1073.tim", "cut/tim/stage1/rc1080.tim",
  "cut/tim/stage1/rc1082.tim", "cut/tim/stage1/rc1085.tim", "cut/tim/stage1/rc1086.tim", "cut/tim/stage1/rc1089.tim",
  "cut/tim/stage1/rc108b.tim", "cut/tim/stage1/rc1093.tim", "cut/tim/stage1/rc10a1.tim", "cut/tim/stage1/rc10a4.tim",
  "cut/tim/stage1/rc10aa.tim", "cut/tim/stage1/rc10b3.tim", "cut/tim/stage1/rc10b8.tim", "cut/tim/stage1/rc10ba.tim",
  "cut/tim/stage1/rc10ca.tim", "cut/tim/stage1/rc1100.tim", "cut/tim/stage1/rc110c.tim", "cut/tim/stage1/rc1116.tim",
  "cut/tim/stage1/rc1158.tim", "cut/tim/stage1/rc11a1.tim", "cut/tim/stage1/rc11ca.tim", "cut/tim/stage1/rc11cd.tim",
  "cut/tim/stage2/rc200f.tim", "cut/tim/stage2/rc2027.tim", "cut/tim/stage2/rc2047.tim", "cut/tim/stage2/rc205a.tim",
  "cut/tim/stage2/rc2086.tim", "cut/tim/stage2/rc2088.tim", "cut/tim/stage2/rc20bf.tim", "cut/tim/stage3/rc3032.tim",
  "cut/tim/stage3/rc3053.tim", "cut/tim/stage4/rc40ac.tim", "cut/tim/stage4/rc40b1.tim", "cut/tim/stage5/rc501b.tim",
  "cut/tim/stage6/rc6091.tim", "cut/tim/stage6/rc60d0.tim", "cut/tim/stage7/rc700a.tim", "cut/tim/stage7/rc7030.tim",
  "cut/tim/stage7/rc7034.tim",
};

char *Emd_test_model_tbl[16] = {
  "emd/em1000.tmd", "emd/em1001.tmd", "emd/em1002.tmd", "emd/em1003.tmd",
  "emd/em1004.tmd", "emd/em1005.tmd", "emd/em1006.tmd", "emd/em1007.tmd",
  "emd/em1008.tmd", "emd/em1009.tmd", "emd/em1010.tmd", "emd/em1011.tmd",
  "emd/em1012.tmd", "emd/em1013.tmd", "emd/em1014.tmd", "emd/em1015.tmd",
};

GXColor Emd_test_amb_color = {0x80, 0x80, 0x80, 0xFF};
GXColor Emd_test_mat_color = {0xFF, 0xFF, 0xFF, 0xFF};
GXColor Emd_test_light_color = {0xFF, 0xC0, 0x40, 0xFF};
Vec Emd_test_light_pos = {20000.0f, 0.0f, 0.0f};

#pragma cplusplus on
extern "C" {
long Emd_test_filter_on;
long Emd_test_filter;
long Emd_test_frame_cnt;
ulong Emd_test_model_no;
long Emd_test_bg_tex;
long Emd_test_model[16];
float Emd_test_model_mtx[16][3][4];
float Emd_test_all_mtx[3][4];
long D_emd_test_5911C;
}
#pragma cplusplus off

/* Frame counter of the viewer loop (Sys_work + 0x3C). */
#define EMD_WAIT (Sys_work.Frame_rest)

static inline void Emd_vtx(short x, short y, short u, short v) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
  GXWGFifo.s16 = u;
  GXWGFifo.s16 = v;
}

const Vec Emd_ortho_up = {0.0f, 1.0f, 0.0f};
const Vec Emd_ortho_eye = {0.0f, 0.0f, 4096.0f};
const Vec Emd_ortho_at = {0.0f, 0.0f, 0.0f};

/* Screen-sized orthographic camera for the background picture. */
static void Emd_camera_ortho(float (*pView)[4]) {
  Vec Up = Emd_ortho_up;
  Vec Eye = Emd_ortho_eye;
  Vec At = Emd_ortho_at;
  float P[4][4];
  float Top = 0.0f;
  float Bottom = 480.0f;
  float Left = 0.0f;
  float Right = 640.0f;
  float Near = 0.1f;
  float Far = 16777215.0f;
  float W = Right - Left;
  float H = Bottom - Top;

  GXSetViewport(Left, Top, W, H, 0.0f, 1.0f);
  GXSetScissor(Left, Top, W, H);
  C_MTXOrtho(P, Top, Bottom, Left, Right, Near, Far);
  GXSetProjection(P, 1);
  C_MTXLookAt(pView, &Eye, &Up, &At);
}

static void Emd_bg_draw(float (*pView)[4]) {
  float M[3][4];
  float T[3][4];

  GXSetNumTexGens(1);
  GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
  Gxt_tex_set((struct GXT_TEX *)Emd_test_bg_tex, 4, 0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOp(0, 3);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  PSMTXTrans(T, 0.0f, 0.0f, -16773118.0f);
  PSMTXConcat(pView, T, M);
  GXLoadPosMtxImm(M, 0);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXBegin(0x80, 1, 4);
  Emd_vtx(0, 0, 0, 0);
  Emd_vtx(640, 0, 0x100, 0);
  Emd_vtx(640, 480, 0x100, 0x100);
  Emd_vtx(0, 480, 0, 0x100);
}

const Vec Emd_persp_up = {0.0f, 1.0f, 0.0f};
const Vec Emd_persp_eye = {0.0f, 0.0f, 4096.0f};
const Vec Emd_persp_at = {0.0f, 0.0f, 0.0f};

/* Perspective camera for the models. */
static void Emd_camera_persp(float (*pView)[4]) {
  Vec Up = Emd_persp_up;
  Vec Eye = Emd_persp_eye;
  Vec At = Emd_persp_at;
  float P[4][4];
  float Top = 0.0f;
  float Bottom = 480.0f;
  float Left = 0.0f;
  float Right = 640.0f;
  float Near = 0.1f;
  float Far = 32768.0f;
  float W = Right - Left;
  float H = Bottom - Top;

  GXSetViewport(Left, Top, W, H, 0.0f, 1.0f);
  GXSetScissor(Left, Top, W, H);
  C_MTXPerspective(P, 60.0f, 4.0f / 3.0f, Near, Far);
  GXSetProjection(P, 0);
  C_MTXLookAt(pView, &Eye, &Up, &At);
}

static void Emd_light_set(float (*pView)[4]) {
  Vec Pos = Emd_test_light_pos;
  ulong Light[16];

  PSMTXMultVec(pView, &Pos, &Pos);
  GXInitLightPos(Light, Pos.x, Pos.y, Pos.z);
  GXInitLightColor(Light, Emd_test_light_color);
  GXLoadLightObjImm(Light, 1);
}

static void Emd_model_draw(float (*pView)[4]) {
  ulong i;
  float M[3][4];
  float MN[3][4];

  Gxt_model_gx_set(2, Emd_test_amb_color, Emd_test_mat_color);
  Emd_test_filter = 1;
  for (i = 0; i < 16; i++) {
    PSMTXConcat(pView, Emd_test_all_mtx, M);
    PSMTXConcat(M, Emd_test_model_mtx[i], M);
    GXLoadPosMtxImm(M, 0);
    PSMTXInverse(M, MN);
    PSMTXTranspose(MN, M);
    GXLoadNrmMtxImm(M, 0);
    Gxt_tmd_draw((struct TMD *)Emd_test_model[i], 2, 1, 0, M);
  }
}

long Emd_test_main() {
  long *pTask;
  long i;

  Sys_debug_init(0);
  Sys_vi_start();
  Gxt_init(1);
  Emd_test_bg_load();
  Emd_test_model_load();
  D_put_gx_init();
  pTask = Sys_task_add(5, Emd_test_move, 0x38);
  *pTask = 0;
  pTask = Sys_task_add(0x15, Emd_test_draw, 0x38);
  *pTask = 0;
  Dbg_print_pos_set(0x10, 0x10);
  while (1) {
    EMD_WAIT = 0;
    Sys_frame_wait(0);
    Sys_reset_ck(0);
    Pad_status_read();
    if (Pad_status_all.Down & PAD_BUTTON_START) {
      break;
    }
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    Sys_render(0);
    EMD_WAIT = (uchar)HSD_PadGetRawQueueCount();
    while (EMD_WAIT != 0) {
      Pad_status_read();
      Sys_task_run(0, 5);
      Sys_task_run(5, 10);
      EMD_WAIT--;
    }
  }
  for (i = 0; i < 0x10; i++) {
    Sys_heap_free(&Sys_heap, (void *)Emd_test_model[i]);
  }
  Gxt_exit();
  Sys_task_send(1);
  Sys_task_run_all();
  Sys_vi_stop();
  Sys_debug_exit();
}

long Emd_test_bg_load() {
  Emd_test_bg_tex = Gxt_tex_load_pos("cut/tim/stage1/rc1000.tim", 0, 0x200, 0, 2, 0, 0);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 0xd, 1, 3, 8);
}

long Emd_test_model_load() {
  ulong i;

  Gxt_vram_load((long)("emd/em1000.tim"), 0, 1, 0, 0);
  Gxt_vram_load((long)("emd/em1001.tim"), 0, 1, 0, 0);
  for (i = 0; i < 0x10; i++) {
    Emd_test_model[i] = (long)Gxt_tmd_load((ulong *)Emd_test_model_tbl[i], 0, 0);
    PSMTXTrans(Emd_test_model_mtx[i], 0.0f, 0.0f, 0.0f);
  }
  PSMTXTrans(Emd_test_all_mtx, 0.0f, 0.0f, 0.0f);
  Gxt_model_gx_set(2, Emd_test_amb_color, Emd_test_mat_color);
}

#define EMD_FILTER_SET() \
  GXInitTexObjLOD(((void **)Emd_test_bg_tex)[7], Emd_test_filter, Emd_test_filter, 0.0f, 0.0f, 0.0f, 0, 0, 0)

/* Render modes to choose from, and the current one. */
GXRenderModeObj *Emd_test_rmode_tbl[3] = {&GXNtsc480Int, &GXNtsc480IntDf, &GXNtsc480IntAa};
long Emd_test_rmode_no = -1;

/* Task: background picture and model selection, model rotation. */
long Emd_test_move(long *pTask, ulong Msg) {
  float (*pM)[4];
  long i;
  float M1[3][4];
  float M0[3][4];
  GXRenderModeObj Rmode;

  if (Msg) {
    if (Msg & 1) {
      pTask[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (pTask[0]) {
  case 0:
    pTask[6] = 0;
    pTask[0]++;
  case 1:
    if (Pad_status[0].Trg & PAD_BUTTON_RIGHT) {
      Gxt_tex_free(Emd_test_bg_tex);
      if (pTask[6] >= 48) {
        pTask[6] = 0;
      } else {
        pTask[6]++;
      }
      Emd_test_bg_tex = Gxt_tex_load_pos(Emd_test_bg_tbl[pTask[6]], 0, 0x200, 0, 2, 0, 0);
      EMD_FILTER_SET();
    }
    if (Pad_status[0].Trg & PAD_BUTTON_LEFT) {
      Gxt_tex_free(Emd_test_bg_tex);
      if (pTask[6] <= 0) {
        pTask[6] = 48;
      } else {
        pTask[6]--;
      }
      Emd_test_bg_tex = Gxt_tex_load_pos(Emd_test_bg_tbl[pTask[6]], 0, 0x200, 0, 2, 0, 0);
      EMD_FILTER_SET();
    }
    if (Pad_status[0].Down & PAD_BUTTON_B) {
      Emd_test_filter_on = !Emd_test_filter_on;
      Emd_test_filter = Emd_test_filter_on ? 1 : 0;
      EMD_FILTER_SET();
    }
    if (Pad_status[0].Down & PAD_BUTTON_UP) {
      Emd_test_rmode_no++;
      Rmode = *Emd_test_rmode_tbl[Emd_test_rmode_no % 3];
      for (i = 0; i < 7; i++) {
      }
      HSD_VISetConfigure(&Rmode);
    }
    Dbg_printf("res %d\n", Emd_test_rmode_no % 3);
    if (Pad_status[0].Down & PAD_BUTTON_A) {
      if (Emd_test_model_no == 15) {
        Emd_test_model_no = 0;
      } else {
        Emd_test_model_no++;
      }
    }
    if (Pad_status[0].Button & PAD_TRIGGER_Z) {
      pM = Emd_test_all_mtx;
    } else {
      pM = Emd_test_model_mtx[Emd_test_model_no];
    }
    if (Pad_status[0].Button & PAD_BUTTON_X) {
      PSMTXTrans(M0, 0.0f, 16.0f * Pad_status[0].Stick[0], 12.0f * Pad_status[0].Stick[1]);
    } else if (Pad_status[0].Button & PAD_BUTTON_Y) {
      PSMTXTrans(M0, 16.0f * Pad_status[0].Stick[0], 0.0f, 12.0f * Pad_status[0].Stick[1]);
    } else {
      PSMTXTrans(M0, 16.0f * Pad_status[0].Stick[0], 12.0f * Pad_status[0].Stick[1], 0.0f);
    }
    MTXRotRad(M1, 'y', 0.017453292f * (180.0f * Pad_status[0].Stick[2]));
    MTXRotRad(pM, 'x', 0.017453292f * (-180.0f * Pad_status[0].Stick[3]));
    PSMTXConcat(M1, pM, pM);
    pM[0][3] = 100.0f * M0[0][3];
    pM[1][3] = 100.0f * M0[1][3];
    pM[2][3] = 1000.0f * M0[2][3];
    Dbg_printf("POS %8.4f,%8.4f,%8.4f\n", pM[0][3], pM[1][3], pM[2][3]);
    Emd_test_frame_cnt++;
    break;
  case 0xF0:
    pTask[0] = 0xF1;
  case 0xF1:
    Gxt_tex_free(Emd_test_bg_tex);
    Sys_task_del(pTask);
    break;
  }
  return 0;
}

/* Task: draws the models and the background picture. */
long Emd_test_draw(long *pTask, ulong Msg) {
  float View[3][4];
  float View_bg[3][4];

  if (Msg) {
    if (Msg & 1) {
      pTask[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (pTask[0]) {
  case 0:
    pTask[0]++;
  case 1:
    Emd_camera_persp(View);
    Emd_light_set(View);
    Emd_model_draw(View);
    D_put_grid(View);
    Emd_camera_ortho(View_bg);
    Emd_bg_draw(View_bg);
    break;
  case 0xF0:
    pTask[0] = 0xF1;
  case 0xF1:
    Sys_task_del(pTask);
    break;
  }
  return 0;
}

long Emd_spline_get(void) {
  return 0;
}
