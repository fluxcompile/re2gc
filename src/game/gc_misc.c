#include "re2.h"
#include "byteorder.h"
#include "camera.h"
#include "d_put.h"
#include "debug_print.h"
#include "em_sub.h"
#include "gc_misc.h"
#include "gx_func.h"
#include "gx_model.h"
#include "gx_types.h"
#include "gxt.h"
#include "heap.h"
#include "hsd_func.h"
#include "joint.h"
#include "main.h"
#include "mc_card.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"
#include "pad.h"
#include "shi_han.h"
#include "sound.h"
#include "sub.h"
#include "sys.h"
#include "system.h"
#include "tera.h"
#include "tmd.h"

/* Light data, the debug menu, the screen background and the memory card debug screen. */

typedef struct GC_MISC_V3 {
  float v[3];
} GC_MISC_V3;

/* Light position read by Light_data_set. */
typedef struct GC_MISC_SV3 {
  short v[3];
} GC_MISC_SV3;

typedef struct GC_MISC_V4 {
  float v[4];
} GC_MISC_V4;

/* TMD model data copied by Tmd_copy. */
typedef struct GC_MISC_SV {
  short v[4];
} GC_MISC_SV;

/* 0x20-byte work at pDbg_menu (Dbg_menu_init_task), with 9 items of 0x10 bytes. */
typedef struct GC_MISC_ITEM {
  short unk0;
  short unk2;
  long Val;
  float unk8;
  struct GC_MISC_TASK *pTask;
} GC_MISC_ITEM;

typedef struct GC_MISC_MENU {
  long Cursor;
  long unk4;
  long unk8;
  long unkC;
  long Reset_flg;
  long unk14;
  long Print_func;
  GC_MISC_ITEM *pItem; /* 0x1C */
} GC_MISC_MENU;

typedef struct GC_MISC_V16 {
  ushort v[8];
} GC_MISC_V16;

typedef struct GC_MISC_V12 {
  ushort v[4];
  ushort a;
  ushort b;
} GC_MISC_V12;

/* GXLightObj */
typedef struct GC_MISC_LIGHT {
  ulong w[0x10];
} GC_MISC_LIGHT;

/* Task work created by Sys_task_add_top (0x180 bytes); only the head is known. */
typedef struct GC_MISC_TASK {
  long Routine;
  long Mode;
  short No;
  short Src_no;
  long padC;
  long unk10;
  long pad14;
  float unk18;
  long pad1C;
  SHI_CAMERA Cam; /* 0x20, copied from D_put_cam3d_get */
} GC_MISC_TASK;

/* Task work of the memory card debug screen (Card_test_print, Card_test_task). */
typedef struct GC_MISC_CARD {
  long Routine;
  long pad4;
  short Pos_x;
  short Pos_y;
  ulong Dialog;
  long Menu_no;
  ulong Sel_flg;
  long Cursor;
  long unk1C;
  long unk20;
  long Chan;
  long Step;
  long Yes_flg;
  long unk30;
  long Cmd_no;
  uchar unk38[0xC];
  long List_y;
  uchar unk48[0xC];
  long Timer;
  uchar unk58[8];
  long Over_size;
  long Free_byte;
  long Free_file;
  long unk6C;
  long Block_num;
  uchar unk74[0x10];
  char *pName;
  CARDStat *pStat;
} GC_MISC_CARD;

/* Task work of Tim_test_task; pName has 0x800 file names. */
typedef struct GC_MISC_NAMES {
  long Routine;
  long pad4;
  short All_flg;
  short Auto_flg;
  uchar padC[0xC];
  char (*pName)[256];
  long Max;
  long No;
} GC_MISC_NAMES;

typedef struct GC_MISC_XY {
  short x;
  short y;
} GC_MISC_XY;

/* View of Sys_work: the debug screen's variables. */
typedef struct GC_MISC_DBG {
  uchar pad0[0x34];
  ulong Pad_frame;
  uchar pad38[0x28];
  long Val[88];
  float unk1C0[3];
} GC_MISC_DBG;

static inline void GXPosition2s8(char x, char y) {
  GXWGFifo.s8 = x;
  GXWGFifo.s8 = y;
}

static inline void GXColor1u32(ulong c) {
  GXWGFifo.u32 = c;
}

static inline void GXTexCoord2u8(uchar s, uchar u) {
  GXWGFifo.u8 = s;
  GXWGFifo.u8 = u;
}

void PSMTXConcat();
void Shi_menu_work_init();
void Camera_param_set(void *pCam, void *pUp, void *pA, void *pB, float a, float b);
void Matrix_to_view_mtx();
void D_put_tex_disp();
void Gxm_char_draw_all();
void Gxm_om_draw_all();
ulong Mc_get_encoding();
long Gxt_tex_free();
long Gxt_clut_id_get();
void Gxt_model_gx_set();
long Tera_fill_set(short a, short b, float x, float y, float z, short d, short e, short f, float g, uchar r,
                 uchar gg, uchar bb, uchar aa);
long Camera_ortho_task(GC_MISC_TASK *p, ulong flag);
long Camera_persp_task(GC_MISC_TASK *p, ulong flag);
long Camera_copy_task(GC_MISC_TASK *p, ulong flag);
long Camera_game_task(GC_MISC_TASK *p, ulong flag);
long Tim_test_task();
long Tim_test_draw_task(long *p, ulong flag);
long Tpage_draw_task(long *p, ulong flag);
void Dbg_menu_print(void *pArg);
void Dbg_menu_move(GC_MISC_MENU *m);
void Light_col_adjust(uchar *c, long n);
void Light_gx_load(void *m, GC_MISC_V3 *pV0, GC_MISC_V3 *pV1, GC_MISC_V3 *pV2);
long Card_banner_draw(long x, long y, char *pBuf, CARDStat *pStat);
long Card_icon_draw(long x, long y, long No, char *pBuf, CARDStat *pStat);
void Card_test_print(GC_MISC_CARD *p);

/* Color correction of the lights. */
uchar Light_r_tbl[256] = {
  5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
  32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
  48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
  64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
  80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,
  96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
  112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
  128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
  144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
  160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
  176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
  192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
  208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
  224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
  240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};
uchar Light_g_tbl[256] = {
  5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
  32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
  48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
  64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
  80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,
  96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
  112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
  128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
  144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
  160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
  176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
  192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
  208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
  224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
  240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};
uchar Light_b_tbl[256] = {
  5, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
  32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47,
  48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63,
  64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79,
  80, 81, 82, 83, 84, 85, 86, 87, 88, 89, 90, 91, 92, 93, 94, 95,
  96, 97, 98, 99, 100, 101, 102, 103, 104, 105, 106, 107, 108, 109, 110, 111,
  112, 113, 114, 115, 116, 117, 118, 119, 120, 121, 122, 123, 124, 125, 126, 127,
  128, 129, 130, 131, 132, 133, 134, 135, 136, 137, 138, 139, 140, 141, 142, 143,
  144, 145, 146, 147, 148, 149, 150, 151, 152, 153, 154, 155, 156, 157, 158, 159,
  160, 161, 162, 163, 164, 165, 166, 167, 168, 169, 170, 171, 172, 173, 174, 175,
  176, 177, 178, 179, 180, 181, 182, 183, 184, 185, 186, 187, 188, 189, 190, 191,
  192, 193, 194, 195, 196, 197, 198, 199, 200, 201, 202, 203, 204, 205, 206, 207,
  208, 209, 210, 211, 212, 213, 214, 215, 216, 217, 218, 219, 220, 221, 222, 223,
  224, 225, 226, 227, 228, 229, 230, 231, 232, 233, 234, 235, 236, 237, 238, 239,
  240, 241, 242, 243, 244, 245, 246, 247, 248, 249, 250, 251, 252, 253, 254, 255,
};

/* Colors of the three lights and the ambient color. */
uchar Light_col[16] = {0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0, 0, 0, 0xFF, 0x80, 0x80, 0x80, 0xFF};
float Light_vec[9] = {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
long Light_sw[3] = {0, 0, 0};
#ifndef DOL
char Dbg_mes_lf[] = "\n";
#endif

#ifndef DOL
#pragma cplusplus on
extern "C" {
GXT_TEX *pDbg_tex;
GC_MISC_MENU *pDbg_menu;
long D_gc_misc_44960;
ulong Test_em_dummy[146];
ulong Test_em_mem_top;
ENEMY_WORK *pTest_em_old;
ENEMY_WORK *pTest_em_now;
CARDStat *Card_stat;  /* 0x7F entries */
char *Card_buf;
char Card_name[0x48];
}
#pragma cplusplus off
#endif

static inline void Vec_set(float *d, float x, float y, float z) {
  d[0] = x;
  d[1] = y;
  d[2] = z;
}

long Camera_ortho_task(GC_MISC_TASK *p, ulong flag) {
  GC_MISC_V3 Up = {{0.0f, 1.0f, 0.0f}};
  GC_MISC_V4 A = {{0.0f, 640.0f, 0.0f, 480.0f}};
  GC_MISC_V4 B = {{0.0f, 640.0f, 0.0f, 480.0f}};

  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    Camera_init(&p->Cam, 4);
    Camera_param_set(&p->Cam, &Up, &A, &B, 0.0f, 0.0f);
    ((float *)&p->Cam)[0xF] = 0.1f;
    ((float *)&p->Cam)[0x10] = 65536.0f;
    ((float *)&p->Cam)[0x11] = 8192.0f;
    ((short *)&p->Cam)[0xAE] = Disp_work.Ofs_x;
    ((short *)&p->Cam)[0xAF] = Disp_work.Ofs_y;
    D_put_cam2d_set(&p->Cam, p->No);
    p->Routine++;
  case 1:
    Camera_ortho_view_set(&p->Cam, 0);
    pCam_now = &p->Cam;
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}

GC_MISC_TASK *Camera_ortho_task_set(void) {
  GC_MISC_TASK *p;

  p = Sys_task_add_top(0xA, Camera_ortho_task, 0x180);
  if (p != 0) {
    p->Routine = 0;
    p->No = 0;
  }
  p = Sys_task_add_top(0x14, Camera_ortho_task, 0x180);
  if (p != 0) {
    p->Routine = 0;
    p->No = 1;
  }
  p = Sys_task_add_top(0x1D, Camera_ortho_task, 0x180);
  if (p != 0) {
    p->Routine = 0;
    p->No = 2;
  }
  D_put_flg_on(DPUT_SPR);
  return p;
}

#ifndef DOL
long Camera_persp_task(GC_MISC_TASK *p, ulong flag) {
  GC_MISC_V3 Up = {{0.0f, -1.0f, 0.0f}};
  GC_MISC_V4 A = {{0.0f, 640.0f, 0.0f, 480.0f}};
  GC_MISC_V4 B = {{0.0f, 640.0f, 0.0f, 480.0f}};
  float f;
  long Room;

  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    Camera_init(&p->Cam, 2);
    Camera_param_set(&p->Cam, &Up, &A, &B, 60.0f, 1.3333334f);
    ((short *)&p->Cam)[0] = p->Mode;
    ((float *)&p->Cam)[0xF] = 0.1f;
    ((float *)&p->Cam)[0x10] = 65536.0f;
    ((float *)&p->Cam)[0x11] = -8192.0f;
    ((short *)&p->Cam)[0xAE] = Disp_work.Ofs_x;
    ((short *)&p->Cam)[0xAF] = Disp_work.Ofs_y;
    f = ((float *)&p->Cam)[0x11];
    ((float *)&p->Cam)[0x18] = 0.0f;
    ((float *)&p->Cam)[0x19] = 0.0f;
    ((float *)&p->Cam)[0x1A] = f;
    ((float *)&p->Cam)[0x15] = 0.0f;
    ((float *)&p->Cam)[0x16] = 0.0f;
    ((float *)&p->Cam)[0x17] = 0.0f;
    D_put_cam3d_set(&p->Cam, p->No);
    p->unk10 = 0;
    p->unk18 = 480.0f;
    p->Routine++;
  case 1:
    switch (((short *)&p->Cam)[0]) {
    case 0:
      Camera_rot_move(&p->Cam);
      Camera_pos_move(&p->Cam);
      break;
    case 1:
      break;
    }
#ifdef CLAIRE
    if ((G.System_flg & SYS_DEMO) && G.Pdemo_no == 0) {
      ((ushort *)&p->Cam)[3] |= 0x8000;
      ((float *)&p->Cam)[0xF] = 500.0f;
    }
#endif
    if (((ushort *)&p->Cam)[3] & 0x8000) {
      ((ushort *)&p->Cam)[3] &= ~0x8000;
      ((float *)&p->Cam)[0xF] = 0.1f;
    }
    if ((G.System_flg & SYS_TOFU) || (G.System_flg & SYS_SURVIVOR)) {
      Room = Room_id_get(1);
      if (Room == 0xC011C) {
        ((ushort *)&p->Cam)[3] |= 0x4000;
        ((float *)&p->Cam)[0x10] = 16777215.0f;
      }
    } else if (((ushort *)&p->Cam)[3] & 0x4000) {
      ((ushort *)&p->Cam)[3] &= ~0x4000;
      ((float *)&p->Cam)[0x10] = 65536.0f;
    }
    Camera_persp_view_set(&p->Cam, 0);
    pCam_now = &p->Cam;
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL

long Camera_copy_task(GC_MISC_TASK *p, ulong flag) {
  SHI_CAMERA *pCam;

  pCam = D_put_cam3d_get(p->Src_no);
  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    p->Routine++;
  case 1:
    p->Cam = *pCam;
    Camera_persp_view_set(&p->Cam, 0);
    pCam_now = &p->Cam;
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
long Camera_game_task(GC_MISC_TASK *p, ulong flag) {
  SHI_CAMERA *pCam;

  pCam = D_put_cam3d_get(p->Src_no);
  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    D_put_cam3d_set(&p->Cam, p->No);
    p->Routine++;
  case 1:
    p->Cam = *pCam;
    Camera_persp_set(&p->Cam);
    Matrix_to_view_mtx(&GsMWSMATRIX, p->Cam.mV);
    pCam_now = &p->Cam;
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
GC_MISC_TASK *Camera_persp_task_set(long arg) {
  GC_MISC_TASK *p;

  p = Sys_task_add_top(0xF, Camera_persp_task, 0x180);
  if (p != 0) {
    p->Routine = 0;
    p->Mode = arg;
    p->No = 0;
  }
  p = Sys_task_add_top(0x12, Camera_game_task, 0x180);
  if (p != 0) {
    p->Routine = 0;
    p->Mode = arg;
    p->No = 1;
    p->Src_no = 0;
  }
  p = Sys_task_add_top(0x19, Camera_copy_task, 0x180);
  if (p != 0) {
    p->Routine = 0;
    p->Mode = arg;
    p->Src_no = 0;
  }
  D_put_flg_on(DPUT_PRIM);
  return p;
}
#endif

#ifndef DOL
void Camera_pos_set(long a, long *pV0, long *pV1) {
  SHI_CAMERA *pCam;

  pCam = D_put_cam3d_get(a);
  if (pCam != 0) {
    Vec_set((float *)pCam + 0x18, pV0[0], pV0[1], pV0[2]);
    Vec_set((float *)pCam + 0x15, pV1[0], pV1[1], pV1[2]);
  }
}

#endif

#ifndef DOL
void Camera_fov_set(long a, ushort b) {
  SHI_CAMERA *pCam;

  pCam = D_put_cam3d_get(a);
  if (pCam != 0) {
    ((float *)pCam)[0xD] = b & 0x7F;
  }
}

#endif

#ifndef DOL
#define DBG (*(GC_MISC_DBG *)&Sys_work)

/* Compiled-out debug print of one curve value. */
static inline void Curve_print(long i, ulong y) {
}

/* Debug screen: edits the three RGB curves with the pad, draws them, and steps through a list of TIM file names. */
long Tim_test_task(GC_MISC_NAMES *p, ulong flag) {
  char (**ppName)[256];
  SHI_SPLINE *pCrv;
  long i;
  long j;
  long k;
  long n;
  long Ok;
  float Step;
  float d;
  float t;
  Vec2 Pos;
  GC_MISC_XY Line[2];
  char *s;

  ppName = &p->pName;
  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    pDbg_tex = 0;
    *ppName = Sys_heap_alloc(&Sys_heap, 0x80000);
    if (*ppName == 0) {
      break;
    }
    memset(*ppName, 0, 0x80000);
    p->Max = p->No = -1;
    p->All_flg = 0;
    p->Auto_flg = 0;
    DBG.Val[24] = 0;
    DBG.Val[25] = 0;
    DBG.Val[26] = 0;
    DBG.Val[27] = 0;
    DBG.unk1C0[0] = 1.0f;
    DBG.unk1C0[1] = 1.0f;
    DBG.unk1C0[2] = 1.0f;
    p->Routine++;
  case 1:
    Pad_mode_select(2);
    if (Pad_status_all.Trg & PAD_STICK_LEFT) {
      DBG.Val[24]--;
    } else if (Pad_status_all.Trg & PAD_STICK_RIGHT) {
      DBG.Val[24]++;
    }
    if (DBG.Val[24] < 0) {
      DBG.Val[24] = 0;
    } else if (DBG.Val[24] > 4) {
      DBG.Val[24] = 4;
    }
    if (Pad_status_all.Trg & PAD_STICK_UP) {
      DBG.Val[DBG.Val[24] + 25]++;
    } else if (Pad_status_all.Trg & PAD_STICK_DOWN) {
      DBG.Val[DBG.Val[24] + 25]--;
    }
    if (DBG.Val[DBG.Val[24] + 25] < 0) {
      DBG.Val[DBG.Val[24] + 25] = 0;
    } else if (DBG.Val[DBG.Val[24] + 25] > 4) {
      DBG.Val[DBG.Val[24] + 25] = 4;
    }
    if (Pad_status[0].Down & PAD_BUTTON_DOWN) {
      p->Auto_flg ^= 1;
    }
    Dbg_print_pos_save(0x20, 0xF0, 0);
    if (DBG.Val[24] > 1) {
      pCrv = (SHI_SPLINE *)Emd_spline_get(DBG.Val[24]);
      if (Pad_status_all.Button & PAD_BUTTON_A) {
        if (Pad_status_all.Trg & 0x800000) {
          pCrv->h += 1.0f;
        } else if (Pad_status_all.Trg & 0x400000) {
          pCrv->h -= 1.0f;
        }
        if (pCrv->h < 1.0f) {
          pCrv->h = 1.0f;
        }
      } else {
        if (Pad_status_all.Button & PAD_TRIGGER_R) {
          Step = 1.0f;
        } else {
          Step = 0.1f;
        }
        if (Pad_status_all.Trg & 0x100000) {
          pCrv->pts[DBG.Val[DBG.Val[24] + 25]].y += Step;
        } else if (Pad_status_all.Trg & 0x200000) {
          pCrv->pts[DBG.Val[DBG.Val[24] + 25]].y -= Step;
        }
        if (Pad_status_all.Trg & 0x400000) {
          pCrv->pts[DBG.Val[DBG.Val[24] + 25]].x -= Step;
        } else if (Pad_status_all.Trg & 0x800000) {
          pCrv->pts[DBG.Val[DBG.Val[24] + 25]].x += Step;
        }
        if (Pad_status_all.Down & PAD_BUTTON_START) {
          switch (DBG.Val[DBG.Val[24] + 23]) {
          case 0:
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].x = 0.0f;
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].y = 0.0f;
            break;
          case 1:
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].x = 8.0f;
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].y = 8.0f;
            break;
          case 2:
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].x = 16.0f;
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].y = 16.0f;
            break;
          case 3:
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].x = 24.0f;
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].y = 24.0f;
            break;
          case 4:
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].x = 32.0f;
            pCrv->pts[DBG.Val[DBG.Val[24] + 23]].y = 32.0f;
            break;
          }
        }
      }
      Spline_init(pCrv, 0);
      if (Pad_status_all.Down & PAD_BUTTON_B) {
        switch (DBG.Val[24] - 2) {
        default:
          (void)0;
          break;
        case 1:
          (void)0;
          break;
        case 2:
          (void)0;
          break;
        }
        d = pCrv->h / 8.0f;
        for (i = 0; i < 0x20; i++) {
          if (i != 0 && i % 8 == 0) {
            (void)0;
          }
          if (i % 8 == 0) {
            (void)0;
          }
          t = d * (i % 8);
          Spline_point_get(pCrv, i / 8, t, &Pos);
          Curve_print(i, Pos.y);
          if (i != 0x1F) {
            (void)0;
          }
        }
      }
      switch (DBG.Val[24] - 2) {
      default:
        Dbg_printf("SELECT RGB R: SGM %f\n", pCrv->h);
        break;
      case 1:
        Dbg_printf("SELECT RGB G: SGM %f\n", pCrv->h);
        break;
      case 2:
        Dbg_printf("SELECT RGB B: SGM %f\n", pCrv->h);
        break;
      }
      Dbg_printf("POINT %d: %f,%f\n", DBG.Val[DBG.Val[24] + 23], pCrv->pts[DBG.Val[DBG.Val[24] + 23]].x,
                pCrv->pts[DBG.Val[DBG.Val[24] + 23]].y);
      pCrv = (SHI_SPLINE *)Emd_spline_get(0);
      for (k = 0; k < 3; k++) {
        Line[0].x = k * 48 * 4 + 0xA0;
        Line[0].y = 0x110;
        Line[1].x = k * 48 * 4 + 0xA0;
        Line[1].y = 0x190;
        D_put_spr_start(2, 0, 0);
        D_put_spr_flg_set(0x2000);
        D_put_spr_scale_set(6.0f);
        D_put_spr_line_set((struct D_RECT *)Line);
        D_put_spr_end();
        Line[0].x = k * 48 * 4 + 0x20;
        Line[0].y = 0x190;
        Line[1].x = k * 48 * 4 + 0xA0;
        Line[1].y = 0x190;
        D_put_spr_start(2, 0, 0);
        D_put_spr_flg_set(0x2000);
        D_put_spr_scale_set(6.0f);
        D_put_spr_line_set((struct D_RECT *)Line);
        D_put_spr_end();
        d = pCrv[k].h / 8.0f;
        for (i = 0; i < 0x20; i++) {
          t = d * (i % 8);
          Spline_point_get(&pCrv[k], i / 8, t, &Pos);
          Line[1].x = 4.0f * Pos.x + (k * 48 * 4 + 0x20);
          Line[1].y = 400.0f - 4.0f * Pos.y;
          D_put_spr_start(2, 0, 0xF);
          D_put_spr_flg_set(0x2000);
          D_put_spr_scale_set(6.0f);
          switch (k) {
          default:
            D_put_spr_rgb_set(0xFF, 0, 0);
            break;
          case 1:
            D_put_spr_rgb_set(0, 0xFF, 0);
            break;
          case 2:
            D_put_spr_rgb_set(0, 0, 0xFF);
            break;
          }
          D_put_spr_line_set((struct D_RECT *)Line);
          D_put_spr_end();
          Line[0] = Line[1];
        }
      }
    } else {
      if (DBG.Val[24]) {
        Dbg_printf("NORMAL RGB\n");
      } else {
        Dbg_printf("FILTER RGB\n");
      }
    }
    Dbg_print_pos_save(0, 0, 1);
    if (Pad_status[0].Button & PAD_TRIGGER_Z) {
      break;
    }
    if ((Pad_status[0].Trg & PAD_BUTTON_LEFT) && p->Max >= 0) {
      p->No--;
      if (p->All_flg) {
        if (p->No < 0) {
          p->No = 0x7FF;
        }
      } else {
        if (p->No < 0) {
          p->No = p->Max;
        }
      }
      s = (*ppName)[p->No];
      if (s[0]) {
        if (pDbg_tex) {
          Gxt_tex_free(pDbg_tex);
        }
        pDbg_tex = (GXT_TEX *)Gxt_tex_load_pos(s, 0, 0x200, 0, 2, 0, 0);
      }
    } else if (((Pad_status[0].Trg & PAD_BUTTON_RIGHT) && p->Max >= 0) ||
               (p->Auto_flg && Sys_work.Pad_frame % 20 == 0)) {
      p->No++;
      if (p->All_flg) {
        if (p->No >= 0x800) {
          p->No = 0;
        }
      } else {
        if (p->No > p->Max) {
          p->No = 0;
        }
      }
      s = (*ppName)[p->No];
      if (s[0]) {
        if (pDbg_tex) {
          Gxt_tex_free(pDbg_tex);
        }
        pDbg_tex = (GXT_TEX *)Gxt_tex_load_pos(s, 0, 0x200, 0, 2, 0, 0);
      }
    }
    if (Pad_status[0].Down & PAD_BUTTON_UP) {
      n = p->Max + 1;
      if (n >= 0x800) {
        n = 0;
      }
      s = (*ppName)[n];
      DEBUG_PRINT("tim %s", s);
      if (Dir_select(s, "tim", 0x10)) {
        if (pDbg_tex) {
          Gxt_tex_free(pDbg_tex);
        }
        pDbg_tex = (GXT_TEX *)Gxt_tex_load_pos(s, 0, 0x200, 0, 2, 0, 0);
        if (n) {
          Ok = 1;
          for (j = 0; j < n; j++) {
            if (strcmp(s, (*ppName)[j]) == 0) {
              Ok = 0;
              break;
            }
          }
        } else {
          Ok = 1;
          for (j = 0; j < n; j++) {
            if (strcmp(s, (*ppName)[j]) == 0) {
              Ok = 0;
              break;
            }
          }
          for (j = n + 1; j < 0x800; j++) {
            if (strcmp(s, (*ppName)[j]) == 0) {
              Ok = 0;
              break;
            }
          }
        }
        if (Ok) {
          p->Max++;
          if (p->Max >= 0x800) {
            p->Max = 0;
          }
          p->No = p->Max;
        } else {
          p->No = j;
        }
        (void)0;
      }
    }
    break;
  case 0xF0:
    p->Routine = 0xF1;
  case 0xF1:
    if (pDbg_tex) {
      Gxt_tex_free(pDbg_tex);
    }
    if (*ppName) {
      Sys_heap_free(&Sys_heap, *ppName);
    }
    Dir_exit();
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
long Tim_test_draw_task(long *p, ulong flag) {
  float m[3][4];

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
    break;
  case 1:
    if (pDbg_tex != 0) {
      GXInvalidateTexAll();
      if (Pad_status_all.Trg & 0x100000) {
        Sys_work.Dbg_ofs_y -= 1;
      } else if (Pad_status_all.Trg & 0x200000) {
        Sys_work.Dbg_ofs_y += 1;
      }
      if (Pad_status_all.Trg & 0x400000) {
        Sys_work.Dbg_ofs_x -= 1;
      } else if (Pad_status_all.Trg & 0x800000) {
        Sys_work.Dbg_ofs_x += 1;
      }
      Dbg_printf("offs %d,%d\n", Sys_work.Dbg_ofs_x, Sys_work.Dbg_ofs_y);
      PSMTXTrans(m, 0.0f, 0.0f, -57343.0f);
      PSMTXConcat(Camera_mtx_get(0x76), m, m);
      D_put_tex_disp(pDbg_tex, m,
                  Gxt_clut_id_get(pDbg_tex->clut_x, pDbg_tex->clut_y),
                  0);
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
void Tim_test_task_set(void) {
  long *p;

  p = Sys_task_add(5, Tim_test_task, 0x38);
  if (p != 0) {
    p[0] = 0;
  }
  p = Sys_task_add(0x15, Tim_test_draw_task, 0x38);
  if (p != 0) {
    p[0] = 0;
  }
}
#endif

#ifndef DOL
long Floor_draw_task(long *p, ulong flag) {
  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[6] = 0;
    p[0]++;
  case 1:
    if (p[6] != 0) {
      Camera_mtx_get(0x76);
      D_put_grid();
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
/* Enemy name of each Id. */
char *Em_name_tbl[62] = {
  "NONE", "ID_ZON_YASEPOLI", "ID_ZON_BRAD", "ID_ZON_SIMIN", "ID_ZON_WOMAN",
  "ID_ZON_KEN", "ID_ZON_MKEN", "ID_ZON_KUZURE", "ID_ZON_HAN1", "ID_POLICEMAN_ZON",
  "ID_ZON_HAN0", "ID_DOG", "ID_KARASU", "ID_BLIND", "ID_CROCODILE",
  "ID_BLIND_KAI", "ID_KUMO", "ID_KOKUMO", "ID_KG_YOU", "ID_KG_SEI",
  "ID_GOKI", "ID_TYRANT_A", "ID_TYRANT_B", "ID_TYRANT_C", "ID_ZON_HAND",
  "ID_IVY", "ID_IVYHAND", "ID_G1", "ID_G2", "ID_G3",
  "ID_G4", "ID_G5_HEAD", "ID_G5_SYO", "ID_DOKUIVY", "ID_MOTH",
  "ID_KOMOTH", "ID_ARM", "ID_PLUG", "ID_BRIAN_CRACK", "ID_ADA",
  "ID_BRIAN_WOUND", "ID_ADA_WOUND", "ID_BEN_CRACK", "ID_SHERRY", "ID_BEN",
  "ID_ANNET_CRACK", "ID_EMPLOYER", "ID_ANNET_WOUND", "ID_POLICEMAN", "ID_LADY",
  "ID_DUMMY2", "ID_DUMMY3", "ID_DUMMY4", "ID_SHERRY_JACKE", "ID_LEON",
  "ID_CLEA", "ID_LEON_WOUND", "ID_CLEA_JACKE", "ID_LEON_EX", "ID_CLEA_EX",
  "ID_LEON_EX2", "ID_CLEA_EX2",
};

void *Em_name_get(ulong i) {
  if (i > 0x3D) {
    i = 0;
  }
  return Em_name_tbl[i];
}
#endif

#ifndef DOL
ulong Dbg_menu_get(void) {
  return (ulong)pDbg_menu;
}
#endif

#ifndef DOL
long Tpage_draw_task(long *p, ulong flag) {
  float m[3][4];
  SHI_CAMERA *pCam;

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
  case 1:
    pCam = D_put_cam2d_get(0);
    GXInvalidateTexAll();
    PSMTXTrans(m, 0.0f, 0.0f, -1.0f);
    Camera_ortho_set(pCam);
    PSMTXConcat(pCam->mV, m, m);
    D_put_tex_disp(Gxt_page_tbl[p[6] & 0x1F], m,
                Gxt_clut_id_get(Gxt_page_tbl[p[6] & 0x1F]->clut_x,
                            Gxt_page_tbl[p[6] & 0x1F]->clut_y),
                1);
    p[0] = 0xF0;
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
static inline long func_169110_init(void) {
  GC_MISC_MENU *m;
  long i;

  m = pDbg_menu;
  m->Cursor = 0;
  m->unk4 = 0;
  m->unk8 = 0;
  m->unkC = 0;
  m->Reset_flg = 0;
  m->unk14 = 0;
  m->Print_func = 0;
  m->pItem = Sys_heap_alloc(&Sys_heap, 0x90);
  if (m->pItem != 0) {
    for (i = 0; i < 9; i++) {
      m->pItem[i].unk0 = m->pItem[i].unk2 = 0;
      m->pItem[i].Val = 0;
      m->pItem[i].unk8 = 0.0f;
      m->pItem[i].pTask = 0;
    }
  } else {
    return 1;
  }
  return 0;
}

long Dbg_menu_init_task(long *p, ulong flag) {
  GLOBAL *pG;
  GXRenderModeObj *pMode;
  GC_MISC_MENU *m;

  pG = &G;
  pMode = Video_rmode_get(0);
  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    pDbg_menu = Sys_heap_alloc(&Sys_heap, 0x20);
    if (pDbg_menu == 0) {
      break;
    }
    Sys_conf.Flg |= 0x2000;
    *pMode = *(GXRenderModeObj *)GXNtsc240Ds;
    p[6] = 0x1800000;
    p[7] = 0x1800000;
    p[8] = 0;
    p[0]++;
  case 1:
    if (func_169110_init() == 0) {
      pDbg_menu->pItem[0].pTask = (GC_MISC_TASK *)Sys_work.pFloor_task;
      pDbg_menu->pItem[1].pTask = (GC_MISC_TASK *)Sys_work.pPl_draw_task;
      pDbg_menu->pItem[2].pTask = (GC_MISC_TASK *)Sys_work.pEm_draw_task;
      pDbg_menu->pItem[3].pTask = (GC_MISC_TASK *)Sys_work.pPl_task;
      pDbg_menu->pItem[4].pTask = (GC_MISC_TASK *)Sys_work.pEm_task;
      p[0]++;
    }
    break;
  case 2:
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    if (pDbg_menu != 0) {
      if (pDbg_tex != 0) {
        Gxt_tex_free(pDbg_tex);
      }
      m = pDbg_menu;
      if (m != 0 && m->pItem != 0) {
        Sys_heap_free(&Sys_heap, m->pItem);
      }
      Sys_heap_free(&Sys_heap, pDbg_menu);
      pDbg_menu = 0;
    }
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
/* Strings of the debug menu. */
char Dbg_res_name_0[] = "NTSC_480_INT";
char Dbg_res_name_1[] = "NTSC_480_INT_DF";
char Dbg_res_name_2[] = "NTSC_480_INT_AA";
char Dbg_res_name_3[] = "NTSC_240_DS";
char Dbg_res_name_4[] = "NTSC_240_DS_AA";
char Dbg_res_name_5[] = "NTSC_240_INT";
char Dbg_res_name_6[] = "NTSC_240_INT_AA";
char Dbg_res_name_7[] = "NTSC_480_PROG";
char Dbg_res_name_8[] = "NTSC_480_PROG_AA";
char Dbg_menu_mes_cur[] = " > ";
char Dbg_menu_mes_nocur[] = "   ";
char Dbg_menu_mes_vsync[] = "VSYNC : %d\n";
char Dbg_menu_mes_near[] = "NEAR";
char Dbg_menu_mes_alpha[] = "ALPHA";
char Dbg_menu_mes_linear[] = "LINEAR";
char Dbg_menu_mes_tex[] = "TEX : %s\n";
char Dbg_menu_mes_tpage[] = "TPAGE : %d\n";
char Dbg_menu_mes_on[] = "ON";
char Dbg_menu_mes_off[] = "OFF";
char Dbg_menu_mes_floor[] = "FLOOR : %s\n";
char Dbg_menu_mes_res[] = "RES : %s\n";
char *Dbg_res_name_tbl[9] = {
  Dbg_res_name_0, Dbg_res_name_1, Dbg_res_name_2, Dbg_res_name_3, Dbg_res_name_4,
  Dbg_res_name_5, Dbg_res_name_6, Dbg_res_name_7, Dbg_res_name_8,
};

static inline char *Em_name(ulong Id) {
  if (Id > 61) {
    Id = 0;
  }
  return Em_name_tbl[Id];
}

/* Prints the five lines of the debug menu. */
void Dbg_menu_print(void *pArg) {
  GC_MISC_MENU *m;
  long i;
  char Buf[50];

  m = pArg;
  Dbg_print_pos_save(16, 16, 0);
  for (i = 0; i < 5; i++) {
    if (m->Cursor == i) {
      Dbg_printf(Dbg_menu_mes_cur);
    } else {
      Dbg_printf(Dbg_menu_mes_nocur);
    }
    switch (i) {
    case 0:
      Dbg_printf(Dbg_menu_mes_vsync, m->pItem[i].Val + 1);
      break;
    case 1:
      switch (m->pItem[i].Val) {
      case 1:
        sprintf(Buf, Dbg_menu_mes_near);
        break;
      case 2:
        sprintf(Buf, Dbg_menu_mes_alpha);
        break;
      case 0:
        sprintf(Buf, Dbg_menu_mes_linear);
        break;
      }
      Dbg_printf(Dbg_menu_mes_tex, Buf);
      break;
    case 2:
      if (m->pItem[i].Val) {
        sprintf(Buf, Dbg_menu_mes_on);
      } else {
        sprintf(Buf, Dbg_menu_mes_off);
      }
      Dbg_printf(Dbg_menu_mes_floor, Buf);
      break;
    case 16:
      Dbg_printf("PLAYER ID : %x\n", m->pItem[i].Val);
      break;
    case 3:
      Dbg_printf("ENEMY : %s\n", Em_name(m->pItem[i].Val));
      break;
    case 17:
      Dbg_printf(Dbg_menu_mes_tpage, m->pItem[i].Val);
      break;
    case 4:
      Dbg_printf(Dbg_menu_mes_res, Dbg_res_name_tbl[m->pItem[i].Val]);
      break;
    }
  }
  Dbg_print_pos_save(0, 0, 1);
}
#endif

#ifndef DOL
GXRenderModeObj *Dbg_rmode_tbl[2] = {&GXNtsc480Int, &GXNtsc480IntDf};

static inline void Msg_task_set(long Arg) {
  GC_MISC_TASK *p;

  p = Sys_task_add(0x14, Tpage_draw_task, 0x38);
  if (p != 0) {
    p->Routine = 0;
    ((long *)p)[6] = Arg;
  }
}

/* Debug menu: applies and edits the settings in its items. */
void Dbg_menu_move(GC_MISC_MENU *m) {
  long *pTask;
  long *pX;
  GC_MISC_TASK *p;
  GC_MISC_TASK *pEm;
  GC_MISC_TASK *pPl;
  GXRenderModeObj *pVi;
  long *pWork;

  pTask = (long *)m->pItem[0].pTask;
  pX = Dbg_work_get(0x69, 0);
  m->unk14 = 0;
  m->Print_func = (long)Dbg_menu_print;
  if (pDbg_menu->Reset_flg != 0) {
    pTask[6] = m->pItem[2].Val;
    if (m->pItem[3].pTask != 0) {
      p = m->pItem[3].pTask;
      p->Routine = 0xF0;
      Sys_task_call(p);
      m->pItem[3].pTask = 0;
    }
    if (pX[0] != 0x10) {
      p = (void *)Shiba_pl_task_set(pX[0], (struct SHIBA_TASK *)m->pItem[1].pTask, 1);
      m->pItem[3].pTask = p;
    } else {
      m->pItem[3].pTask = 0;
    }
    if (m->pItem[4].pTask != 0) {
      if (pX[1] == 0) {
        p = m->pItem[2].pTask;
        ((long *)p)[8] = 0;
      } else {
        p = m->pItem[4].pTask;
        if (p->No == pX[1]) {
          p = m->pItem[2].pTask;
          ((long *)p)[8] = 1;
        } else {
          p->Routine = 0xF0;
          Sys_task_call(p);
          m->pItem[4].pTask = 0;
          p = (void *)Shiba_em_task_set(pX[1], (struct SHIBA_TASK *)m->pItem[2].pTask, 1);
          m->pItem[4].pTask = p;
        }
      }
    }
    HSD_VISetConfigure(Dbg_rmode_tbl[m->pItem[4].Val]);
    pDbg_menu->Reset_flg = 0;
  } else {
    m->pItem[0].Val = Sys_work.Frame_wait - 1;
    m->pItem[2].Val = pTask[6];
    m->pItem[3].Val = pX[1];
  }
  pVi = (GXRenderModeObj *)&HSD_VIData;
  switch (pVi->viTVmode) {
  case 0:
    if (pVi->vfilter[0] != 0) {
      m->pItem[4].Val = 1;
    } else {
      m->pItem[4].Val = 0;
    }
    break;
  case 1:
  case 2:
    break;
  }
  Shi_menu_ud_sel_dpad((long *)m, 1, 5);
  switch (m->Cursor) {
  case 0:
    Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 4);
    break;
  case 1:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 3)) {
      switch (m->pItem[m->Cursor].Val) {
      case 1:
        Sys_conf.Flg |= 0x2000;
        Sys_conf.Flg &= ~0x4000;
        break;
      case 2:
        Sys_conf.Flg |= 0x4000;
        Sys_conf.Flg &= ~0x2000;
        break;
      case 0:
        Sys_conf.Flg &= ~0x6000;
        break;
      }
    }
    break;
  case 2:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 2)) {
      pTask[6] = m->pItem[m->Cursor].Val;
    }
    break;
  case 16:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 0x11)) {
      pX[0] = m->pItem[m->Cursor].Val;
      if (m->pItem[3].pTask != 0) {
        pPl = m->pItem[3].pTask;
        pPl->Routine = 0xF0;
        Sys_task_call(pPl);
        m->pItem[3].pTask = 0;
      }
      if (pX[0] != 0x10) {
        pPl = (void *)Shiba_pl_task_set(pX[0], (struct SHIBA_TASK *)m->pItem[1].pTask, 1);
        m->pItem[3].pTask = pPl;
      }
    }
    break;
  case 3:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 0x32)) {
      pX[1] = m->pItem[m->Cursor].Val;
      if (m->pItem[4].pTask != 0) {
        if (pX[1] == 0) {
          pEm = m->pItem[2].pTask;
          ((long *)pEm)[8] = 0;
          pEm = m->pItem[4].pTask;
          pWork = ((long **)pEm)[9];
          if (pWork != 0) {
            pWork[0x7C] = -1;
          }
        } else {
          pEm = m->pItem[4].pTask;
          if (pEm->No == pX[1]) {
            pEm = m->pItem[2].pTask;
            ((long *)pEm)[8] = 1;
          } else {
            pEm->Routine = 0xF0;
            Sys_task_call(pEm);
            pEm = (void *)Shiba_em_task_set(pX[1], (struct SHIBA_TASK *)m->pItem[2].pTask, 1);
            m->pItem[4].pTask = pEm;
          }
        }
      }
    }
    break;
  case 17:
    Shi_menu_lr_sel(&m->pItem[m->Cursor].Val, 1, 0x20);
    if (Pad_status_all.Button & PAD_BUTTON_A) {
      Msg_task_set(m->pItem[m->Cursor].Val);
    }
    break;
  case 4:
    if (Shi_menu_lr_sel_dpad(&m->pItem[m->Cursor].Val, 1, 2)) {
      HSD_VISetConfigure(Dbg_rmode_tbl[m->pItem[m->Cursor].Val]);
    }
    break;
  }
  ((void (*)(GC_MISC_MENU *))m->Print_func)(m);
  Sys_work.Frame_wait = m->pItem[0].Val + 1;
}
#endif

#ifndef DOL
uchar Test_em_id = 0xFF;
#endif

#ifndef DOL
static inline long func_169DBC_init(void) {
  GC_MISC_MENU *m;
  long i;

  m = pDbg_menu;
  m->Cursor = 0;
  m->unk4 = 0;
  m->unk8 = 0;
  m->unkC = 0;
  m->Reset_flg = 0;
  m->unk14 = 0;
  m->Print_func = 0;
  m->pItem = Sys_heap_alloc(&Sys_heap, 0x50);
  if (m->pItem != 0) {
    for (i = 0; i < 5; i++) {
      m->pItem[i].unk0 = m->pItem[i].unk2 = 0;
      m->pItem[i].Val = 0;
      m->pItem[i].unk8 = 0.0f;
      m->pItem[i].pTask = 0;
    }
  } else {
    return 1;
  }
  return 0;
}

static inline void func_169DBC_cam(void) {
  float *pCam;

  pCam = (float *)D_put_cam3d_get(0);
  pCam[0x12] = 0.0f;
  pCam[0x13] = -90.0f;
  pCam[0x11] = -8192.0f;
}

static inline void func_169DBC_free(GC_MISC_MENU *m) {
  if (m != 0 && m->pItem != 0) {
    Sys_heap_free(&Sys_heap, m->pItem);
  }
}

long Dbg_menu_task(long *p, ulong flag) {
  long *pX;

  pX = Dbg_work_get(0x69, 0);
  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    pDbg_menu = Sys_heap_alloc(&Sys_heap, 0x20);
    if (pDbg_menu == 0) {
      break;
    }
    p[0]++;
  case 1:
    if (func_169DBC_init() == 0) {
      pDbg_menu->Cursor = 0;
      pDbg_menu->unk8 = 0;
      pDbg_menu->unkC = 0;
      pDbg_menu->Reset_flg = 0;
      pDbg_menu->pItem[0].pTask = (GC_MISC_TASK *)Sys_work.pFloor_task;
      pDbg_menu->pItem[1].pTask = (GC_MISC_TASK *)Sys_work.pPl_draw_task;
      pDbg_menu->pItem[2].pTask = (GC_MISC_TASK *)Sys_work.pEm_draw_task;
      pDbg_menu->pItem[3].pTask = (GC_MISC_TASK *)Sys_work.pPl_task;
      pDbg_menu->pItem[4].pTask = (GC_MISC_TASK *)Sys_work.pEm_task;
      p[0]++;
    }
    break;
  case 2:
    Ambient_scale_set(G.pRoom->pLight[G.Cut_no].Ambient[0], G.pRoom->pLight[G.Cut_no].Ambient[1],
                G.pRoom->pLight[G.Cut_no].Ambient[2]);
    G.pObj_work_end = G.Ob_model;
    Dbg_menu_move(pDbg_menu);
    if (Pad_status_all.Down & PAD_BUTTON_START) {
      if ((Pad_status_all.Button & (PAD_TRIGGER_L | PAD_TRIGGER_R)) == (PAD_TRIGGER_L | PAD_TRIGGER_R) &&
          (Pad_status_all.Down & PAD_BUTTON_START)) {
        Sys_work.Routine = -1;
        return 1;
      }
      pDbg_menu->Cursor = 0;
      pDbg_menu->Reset_flg = 1;
      pDbg_menu->pItem[0].Val = 1;
      pDbg_menu->pItem[1].Val = 0;
      pDbg_menu->pItem[2].Val = 0;
      pDbg_menu->pItem[3].Val = pX[1] = 1;
      pDbg_menu->pItem[4].Val = 1;
      func_169DBC_cam();
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    if (pDbg_menu != 0) {
      func_169DBC_free(pDbg_menu);
      Sys_heap_free(&Sys_heap, pDbg_menu);
      pDbg_menu = 0;
    }
    Sys_task_del(p);
    break;
  }
  return 0;
}

#endif

uchar *Light_col_get(long i) {
  switch (i) {
  case 0:
  default:
    return Light_col;
  case 1:
    return Light_col + 4;
  case 2:
    return Light_col + 8;
  case 3:
    return Light_col + 0xC;
  }
}

#ifndef DOL
void Light_amb_set(uchar r, uchar g, uchar b, uchar a) {
  Light_col[0xC] = r;
  Light_col[0xD] = g;
  Light_col[0xE] = b;
  Light_col[0xF] = a;
}
#endif

GXColor *Light_amb_get(void) {
  return (GXColor *)(Light_col + 0xC);
}

float *Light_vec_get(long i) {
  switch (i) {
  case 0:
  default:
    return Light_vec;
  case 1:
    return Light_vec + 3;
  case 2:
    return Light_vec + 6;
  }
}

void Light_mtx_save(ulong No) {
  Matrix_copy(&LIGHTMATRIX, Light_mtx_get(No));
  Matrix_copy(&COLORMATRIX, Light_col_mtx_get(No));
}

#ifndef DOL
void Light_mtx_set(ulong No, MATRIX *a, MATRIX *b) {
  Matrix_copy(a, Light_mtx_get(No));
  Matrix_copy(b, Light_col_mtx_get(No));
}
#endif

static inline void Vec_scale(float *v, float s) {
  v[0] *= s;
  v[1] *= s;
  v[2] *= s;
}

static inline void Light_sw_set(long i, long Sw) {
  if (i > 2) {
    i = 0;
  }
  Light_sw[i] = Sw;
}

/* Copies light data No into the three color and position entries; the bits of Flg skip positions (0-2) and
   colors (4-6). */
void Light_data_set(ulong No, long Flg) {
  long i;
  uchar *pCol;
  short *pXyz;
  short *pSrc;
  MATRIX *pL;
  void *pPos;
  float Pos[3];
  uchar Col[3];

  for (i = 0; i < 3; i++) {
    pPos = Light_vec_get(i);
    pCol = Light_col_get(i);
    pXyz = ((GC_MISC_SV3 *)Light_mtx_get(No))[i].v;
    pL = Light_col_mtx_get(No);
    pSrc = &pL->m[0][i];
    Col[0] = pSrc[0] >> 4;
    Col[1] = pSrc[3] >> 4;
    Col[2] = pSrc[6] >> 4;
    Vec_set(Pos, pXyz[0], pXyz[1], pXyz[2]);
    if (pL->t[i] == 0) {
      if (!(Flg & (1 << (i + 4)))) {
        pCol[0] = Col[0];
      }
      pCol[1] = Col[1];
      pCol[2] = Col[2];
      Light_sw_set(i, 0);
    } else {
      if (!(Flg & (1 << (i + 4)))) {
        pCol[0] = Col[0];
        pCol[1] = Col[1];
        pCol[2] = Col[2];
      }
      Light_sw_set(i, 1);
    }
    if (!(Flg & (1 << i))) {
      Vec_normalize((Vec *)Pos, (Vec *)Pos, 0x79);
      Vec_scale(Pos, 65536.0f);
      ((float *)pPos)[0] = Pos[0];
      ((float *)pPos)[1] = Pos[1];
      ((float *)pPos)[2] = Pos[2];
    }
  }
}

#ifndef DOL
/* As Light_data_set, with positions kept unnormalized and every light switched off. */
void Light_data_set_raw(ulong No, long Flg) {
  long i;
  uchar *pCol;
  short *pXyz;
  short *pSrc;
  MATRIX *pL;
  void *pPos;
  float Pos[3];
  uchar Col[3];

  for (i = 0; i < 3; i++) {
    pPos = Light_vec_get(i);
    pCol = Light_col_get(i);
    pXyz = ((GC_MISC_SV3 *)Light_mtx_get(No))[i].v;
    pL = Light_col_mtx_get(No);
    pSrc = &pL->m[0][i];
    Col[0] = pSrc[0] >> 4;
    Col[1] = pSrc[3] >> 4;
    Col[2] = pSrc[6] >> 4;
    Vec_set(Pos, pXyz[0], pXyz[1], pXyz[2]);
    if (!(Flg & (1 << (i + 4)))) {
      pCol[0] = Col[0];
      pCol[1] = Col[1];
      pCol[2] = Col[2];
    }
    Light_sw_set(i, 0);
    if (!(Flg & (1 << i))) {
      Vec_scale(Pos, 1.0f);
      ((float *)pPos)[0] = Pos[0];
      ((float *)pPos)[1] = Pos[1];
      ((float *)pPos)[2] = Pos[2];
    }
  }
}
#endif

static inline uchar *Col_tbl(long i) {
  switch (i) {
  case 0:
  default:
    return Light_r_tbl;
  case 1:
    return Light_g_tbl;
  case 2:
    return Light_b_tbl;
  }
}

void Light_col_adjust(uchar *c, long n) {
  float f;
  float Scale;
  ulong Room;
  uchar *pR;
  uchar *pG;
  uchar *pB;

  Room = Room_id_get(1);
  pR = Col_tbl(0);
  pG = Col_tbl(1);
  pB = Col_tbl(2);
  Scale = 1.0f;
  if (Room == 0x5040A) {
    if (n == 0) {
      Scale = 0.5f;
    }
  } else if ((ushort)Room == 0x702) {
    if (n == 2 && c[0] != 0 && c[2] == 0) {
      Scale = 0.5f;
    } else {
      Scale = 1.0f;
    }
    Scale *= 1.2f;
  }
  f = pR[c[0]];
  f *= Scale;
  if (f > 255.0f) {
    f = 255.0f;
  }
  c[0] = f;
  f = pG[c[1]];
  f *= Scale;
  if (f > 255.0f) {
    f = 255.0f;
  }
  c[1] = f;
  f = pB[c[2]];
  f *= Scale;
  if (f > 255.0f) {
    f = 255.0f;
  }
  c[2] = f;
}

void Light_gx_load(void *m, GC_MISC_V3 *pV0, GC_MISC_V3 *pV1, GC_MISC_V3 *pV2) {
  GC_MISC_LIGHT Lt;
  GC_MISC_V3 Pos;

  Light_col_adjust(Light_col, 0);
  Light_col_adjust(Light_col + 4, 1);
  Light_col_adjust(Light_col + 8, 2);
  if (pV0 != 0) {
    PSMTXMultVecSR(m, pV0, &Pos);
  } else {
    PSMTXMultVecSR(m, Light_vec, &Pos);
  }
  GXInitLightColor(&Lt, *(GXColor *)&Light_col[0]);
  GXInitLightPos(&Lt, Pos.v[0], Pos.v[1], Pos.v[2]);
  GXInitLightAttn(&Lt, 1.0f, 0.0f, 0.0f,
                  0.5f, 0.0f, 0.0f);
  GXLoadLightObjImm(&Lt, 1);
  if (pV1 != 0) {
    PSMTXMultVecSR(m, pV1, &Pos);
  } else {
    PSMTXMultVecSR(m, (GC_MISC_V3 *)Light_vec + 1, &Pos);
  }
  GXInitLightColor(&Lt, *(GXColor *)&Light_col[4]);
  GXInitLightPos(&Lt, Pos.v[0], Pos.v[1], Pos.v[2]);
  GXInitLightAttn(&Lt, 1.0f, 0.0f, 0.0f,
                  0.5f, 0.0f, 0.0f);
  GXLoadLightObjImm(&Lt, 2);
  if (pV2 != 0) {
    PSMTXMultVecSR(m, pV2, &Pos);
  } else {
    PSMTXMultVecSR(m, (GC_MISC_V3 *)Light_vec + 2, &Pos);
  }
  GXInitLightColor(&Lt, *(GXColor *)&Light_col[8]);
  GXInitLightPos(&Lt, Pos.v[0], Pos.v[1], Pos.v[2]);
  GXInitLightAttn(&Lt, 1.0f, 0.0f, 0.0f,
                  0.5f, 0.0f, 0.0f);
  GXLoadLightObjImm(&Lt, 4);
}

#ifndef DOL
long Model_draw_task(long *p, ulong flag) {
  long a;
  long b;

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
    break;
  case 1:
    if (Movie_rtn == 0) {
      if (Sys_work.Draw_flg & 0x1000) {
        Sys_work.Draw_flg &= ~0x8000;
      }
      if ((G.System_flg & SYS_DOOR) && (!(G.System_flg & SYS_EX) || !Flg_ck(G.Zapping_flg, 0x3F))) {
        if (!(Sys_work.Draw_flg & 0x8000)) {
          GXColor c0 = {0xFF, 0xFF, 0xFF, 0xFF};

          GXInvalidateTexAll();
          Gxt_model_gx_set(0, *(GXColor *)&Light_col[0xC], c0);
          Door_draw();
        }
      } else {
        GXColor c1 = {0x80, 0x80, 0x80, 0xFF};

        GXInvalidateTexAll();
        Gxt_model_gx_set(0, *(GXColor *)&Light_col[0xC], c1);
        if (!(Sys_work.Draw_flg & 0x600) && (Sys_work.Draw_flg & 0x1000)) {
          a = b = 0;
        } else {
          a = Sys_work.Draw_flg & 2;
          b = !(Sys_work.Draw_flg & 0x8000) && (Sys_work.Draw_flg & 4);
        }
        if (a != 0 && Draw_wait == 0) {
          Gxm_char_draw_all(0, 0, Camera_mtx_get(0x76), 0);
        }
        if (b != 0 && Draw_wait == 0) {
          Gxm_om_draw_all(0, 0, Camera_mtx_get(0x76));
        }
        if (Sys_work.Draw_flg & 8) {
          GXSetChanMatColor(0, c1);
          Gxm_file_draw(0, 0, *Camera_mtx_get(0x76));
        }
        if ((Sys_work.Draw_flg & 0x10) && (G.System_flg & SYS_EX) && Draw_wait == 0) {
          Gxm_sel_draw(0, 0, Camera_mtx_get(0x76), 0);
        }
      }
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
long Model_draw_late_task(long *p, ulong flag) {

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
    break;
  case 1:
    if (Movie_rtn == 0 && (Sys_work.Draw_flg & 0x8000) && Draw_wait == 0) {
      GXColor c = {0xFF, 0xFF, 0xFF, 0xFF};

      GXInvalidateTexAll();
      Gxt_model_gx_set(0, *(GXColor *)&Light_col[0xC], c);
      if ((G.System_flg & SYS_DOOR) && (!(G.System_flg & SYS_EX) || !Flg_ck(G.Zapping_flg, 0x3F))) {
        Door_draw();
      } else {
        Gxm_om_draw_all(0, 0, Camera_mtx_get(0x76));
      }
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
long Mirror_draw_task(long *p, ulong flag) {

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
    break;
  case 1:
    if (Movie_rtn == 0 && (Sys_work.Draw_flg & 0x4000) && Draw_wait == 0) {
      GXColor c = {0xFF, 0xFF, 0xFF, 0xFF};

      GXInvalidateTexAll();
      Gxt_model_gx_set(0, *(GXColor *)&Light_col[0xC], c);
      if (!(G.System_flg & SYS_DOOR) && (Sys_work.Draw_flg & 2)) {
        Gxm_char_draw_all(0, 0, Camera_mtx_get(0x76), 1);
      }
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
/* Corner n of a POLY_FT4, as an offset from its top left corner. */
#define SET_XY(p, n, x, y, dx, dy) (p)->x##n = (x) + (dx), (p)->y##n = (y) + (dy)
#define SET_UV(p, n, u, v, du, dv) (p)->u##n = (u) + (du), (p)->v##n = (v) + (dv)
#define setXYWH(p, x, y, w, h)                                                                                           SET_XY(p, 0, x, y, 0, 0), SET_XY(p, 1, x, y, w, 0), SET_XY(p, 2, x, y, 0, h), SET_XY(p, 3, x, y, w, h)
#define setUVWH(p, u, v, w, h)                                                                                           SET_UV(p, 0, u, v, 0, 0), SET_UV(p, 1, u, v, w, 0), SET_UV(p, 2, u, v, 0, h), SET_UV(p, 3, u, v, w, h)

/* Draws the screen background: the movie buffers as textured quads, or a plain color. */
long Bg_draw_task(long *p, ulong flag) {
  long Mv;
  long a;
  long b;

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    p[0]++;
    break;
  case 1:
    a = 0;
    b = 0;
    if (Main.Bg_mode == 0 && (Sys_work.Draw_flg & 0x600)) {
      b = 1;
    }
    if (b && !(Sys_work.Draw_flg & 0x1000)) {
      a = 1;
    }
    Mv = a;
    if (Draw_wait != 0) {
      break;
    }
    if (G.pRoom != 0 && (G.System_flg & SYS_GAME)) {
      if (G.System_flg & SYS_DOOR) {
        if ((G.System_flg & SYS_EX) && Bg_tex_mode == 2 && Main.Bg_mode == 0) {
          POLY_FT4 P0;
          short x;
          short y;
          short w;
          short h;
          short u;
          short v;
          short tw;
          short th;

          memset(&P0, 0, sizeof(P0));
          P0.r0 = P0.g0 = P0.b0 = 0x80;
          P0.code = 0xFF;
          x = 0;
          y = G.Scrl_y;
          w = 0x200;
          h = 0x1E0;
          u = 0;
          v = 0;
          tw = 0xFF;
          th = 0xF0;
          setXYWH(&P0, x, y, w, h);
          setUVWH(&P0, u, v, tw, th);
          Tera_bg_set(0xFF, 0xFF, &P0, 0xBB, -16769022.0f, 0);
          x = 0x200;
          y = G.Scrl_y * 2;
          w = 0x80;
          h = 0x100;
          u = 0;
          v = 0x20;
          tw = 0x3F;
          th = 0x80;
          setXYWH(&P0, x, y, w, h);
          setUVWH(&P0, u, v, tw, th);
          Tera_bg_set(0xFF, 0xFF, &P0, 0xBC, -16769022.0f, 0);
          x = 0x200;
          y = (G.Scrl_y + 0x80) * 2;
          w = 0x80;
          h = 0xE0;
          u = 0x40;
          v = 0x20;
          tw = 0x3F;
          th = 0x6F;
          setXYWH(&P0, x, y, w, h);
          setUVWH(&P0, u, v, tw, th);
          Tera_bg_set(0xFF, 0xFF, &P0, 0xBC, -16769022.0f, 0);
        }
      } else {
        if (Mv) {
          POLY_FT4 P1;
          short x;
          short y;
          short w;
          short h;
          short u;
          short v;
          short tw;
          short th;

          memset(&P1, 0, sizeof(P1));
          P1.r0 = P1.g0 = P1.b0 = 0x80;
          P1.code = 0xFF;
          if (Bg_tex_mode == 0) {
            Tera_quad_set(0xFF, 0xFF, 320.0f, 240.0f, -16769022.0f, 0x280, 0x1E0, 0, 1.0f, 0xFF, 0, 0xFF, 0xFF, 0xBB);
          } else {
            x = 0;
            y = G.Scrl_y * 2;
            w = 0x200;
            h = 0x1E0;
            u = 0;
            v = 0;
            tw = 0xFF;
            th = 0xF0;
            setXYWH(&P1, x, y, w, h);
            setUVWH(&P1, u, v, tw, th);
            Tera_bg_set(0xFF, 0xFF, &P1, 0xBB, -16769022.0f, 0);
            x = 0x200;
            y = G.Scrl_y * 2;
            w = 0x80;
            h = 0x100;
            u = 0;
            v = 0x20;
            tw = 0x3F;
            th = 0x80;
            setXYWH(&P1, x, y, w, h);
            setUVWH(&P1, u, v, tw, th);
            Tera_bg_set(0xFF, 0xFF, &P1, 0xBC, -16769022.0f, 0);
            x = 0x200;
            y = (G.Scrl_y + 0x80) * 2;
            w = 0x80;
            h = 0xE0;
            u = 0x40;
            v = 0x20;
            tw = 0x3F;
            th = 0x6F;
            setXYWH(&P1, x, y, w, h);
            setUVWH(&P1, u, v, tw, th);
            Tera_bg_set(0xFF, 0xFF, &P1, 0xBC, -16769022.0f, 0);
            if ((G.Stage_no == 1 && G.Room_no == 0 && G.Cut_no == 0xB) ||
                (G.Stage_no == 1 && G.Room_no == 0x16 && G.Cut_no == 8)) {
              x = 0;
              y = (G.Scrl_y - 0xF0) * 2;
              w = 0x200;
              h = 0x1E0;
              u = 0;
              v = 0;
              tw = 0xFF;
              th = 0xF0;
              setXYWH(&P1, x, y, w, h);
              setUVWH(&P1, u, v, tw, th);
              Tera_bg_set(0xFF, 0xFF, &P1, 0xBD, -16769022.0f, 0);
              x = 0x200;
              y = (G.Scrl_y - 0xF0) * 2;
              w = 0x80;
              h = 0x100;
              u = 0;
              v = 0x20;
              tw = 0x3F;
              th = 0x80;
              setXYWH(&P1, x, y, w, h);
              setUVWH(&P1, u, v, tw, th);
              Tera_bg_set(0xFF, 0xFF, &P1, 0xBE, -16769022.0f, 0);
              x = 0x200;
              y = (G.Scrl_y - 0x70) * 2;
              w = 0x80;
              h = 0xE0;
              u = 0x40;
              v = 0x20;
              tw = 0x3F;
              th = 0x6F;
              setXYWH(&P1, x, y, w, h);
              setUVWH(&P1, u, v, tw, th);
              Tera_bg_set(0xFF, 0xFF, &P1, 0xBE, -16769022.0f, 0);
            }
            if ((G.Status_flg & STAT_BOW_GAS) && Bow_gas_flg != 0 && G.Stage_no == 5) {
              Tera_fill_set(6, 6, 320.0f, 240.0f, 0.0f, 0x280, 0x1E0, 0, 1.0f, 0, 0x30, 0, 0x40);
            }
          }
        } else {
          uchar r;
          uchar g;
          uchar b;

          r = Main.Bg[0].r0;
          g = Main.Bg[0].g0;
          b = Main.Bg[0].b0;
          Tera_fill_set(0xFF, 0xFF, 320.0f, 240.0f, -16769022.0f, 0x280, 0x1E0, 0, 1.0f, r, g, b, 0xFF);
        }
        Tera_draw_bg();
      }
    } else {
      if (Mv) {
        POLY_FT4 P2;
        short x;
        short y;
        short w;
        short h;
        short u;
        short v;
        short tw;
        short th;

        memset(&P2, 0, sizeof(P2));
        P2.r0 = P2.g0 = P2.b0 = 0x80;
        P2.code = 0xFF;
        if (Bg_tex_mode == 0) {
          Tera_quad_set(0xFF, 0xFF, 320.0f, 240.0f, -16769022.0f, 0x280, 0x1E0, 0, 1.0f, 0xFF, 0, 0xFF, 0xFF, 0xBB);
        } else {
          x = 0;
          y = G.Scrl_y * 2;
          w = 0x200;
          h = 0x1E0;
          u = 0;
          v = 0;
          tw = 0xFF;
          th = 0xF0;
          setXYWH(&P2, x, y, w, h);
          setUVWH(&P2, u, v, tw, th);
          Tera_bg_set(0xFF, 0xFF, &P2, 0xBB, -16769022.0f, 0);
          x = 0x200;
          y = G.Scrl_y * 2;
          w = 0x80;
          h = 0x100;
          u = 0;
          v = 0x20;
          tw = 0x3F;
          th = 0x80;
          setXYWH(&P2, x, y, w, h);
          setUVWH(&P2, u, v, tw, th);
          Tera_bg_set(0xFF, 0xFF, &P2, 0xBC, -16769022.0f, 0);
          x = 0x200;
          y = (G.Scrl_y + 0x80) * 2;
          w = 0x80;
          h = 0xE0;
          u = 0x40;
          v = 0x20;
          tw = 0x3F;
          th = 0x6F;
          setXYWH(&P2, x, y, w, h);
          setUVWH(&P2, u, v, tw, th);
          Tera_bg_set(0xFF, 0xFF, &P2, 0xBC, -16769022.0f, 0);
        }
      } else {
        uchar r;
        uchar g;
        uchar b;

        r = Main.Bg[0].r0;
        g = Main.Bg[0].g0;
        b = Main.Bg[0].b0;
        Tera_fill_set(0xFF, 0xFF, 320.0f, 240.0f, -16769022.0f, 0x280, 0x1E0, 0, 1.0f, r, g, b, 0xFF);
      }
      Tera_draw_bg();
    }
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
long Efb_draw_task(long *p, ulong flag) {
  long Ok;
  ulong Room;

  if (flag) {
    if (flag & 1) {
      p[0] = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p[0]) {
  case 0:
    *(float *)&p[10] = -16769022.0f;
    p[6] = 0;
    p[7] = 0;
    p[0]++;
    break;
  case 1:
    Room = Room_id_get(1);
    if (Room == 0x60612 || Room == 0x50507) {
      Sys_work.Line_cnt = 0;
    }
    Ok = 1;
    if (G.pRoom != 0 && (G.System_flg & SYS_GAME)) {
      D_put_flg_on(DPUT_EFB_EXT | 0x100 | DPUT_EFB_REQ);
      if (!(G.System_flg & SYS_DOOR) && !(G.System_flg & SYS_MOVIE) && !(Sys_work.Draw_flg & 0x600) &&
          (Sys_work.Draw_flg & 0x1000)) {
        Ok = 0;
      }
    }
    if (!Fade_status(0) || (!Fade_status(1) && ((Main.Fade[1].Kido >> 7) & 0xFF) != 0) ||
        (!Fade_status(2) && ((Main.Fade[2].Kido >> 7) & 0xFF) != 0) ||
        (!Fade_status(3) && ((Main.Fade[3].Kido >> 7) & 0xFF) != 0)) {
      p[6] &= ~0x100;
      p[7] = 0;
      if ((ushort)Room == 0x60D) {
        p[6] |= 0x100;
      }
    }
    if (Ok != 0 && Draw_wait == 0) {
      Tera_draw();
      if (!(p[6] & 1)) {
        p[6] |= 1;
      }
      if (!(p[6] & 0x100)) {
        if (p[7] > 3) {
          p[6] |= 0x100;
          p[7] = 0;
        } else {
          p[7]++;
        }
      }
      break;
    }
    if (G.Status_flg & STAT_EVENT) {
      p[6] |= 0x10;
    } else if (p[6] & 0x10) {
      p[6] &= ~0x11;
    }
    if ((Sys_work.Draw_flg & 0x1000) && !(G.System_flg & SYS_CONFIG) && !(G.System_flg & SYS_PL_DEAD) &&
        !(G.System_flg & SYS_DOOR) && !(G.System_flg & SYS_ENDING) && !(G.System_flg & SYS_MOVIE) &&
        !(G.Status_flg & STAT_STATUS_SCREEN)) {
      Ok = 1;
    } else {
      Ok = 0;
    }
    DEBUG_PRINT("ok %d, flag %x, fade %d %d %d %d", Ok, p[6] & 0x101, Fade_status(0), Fade_status(1), Fade_status(2),
                Fade_status(3));
    if (Ok != 0) {
      if ((p[6] & 0x101) == 0x101) {
        D_put_flg_and(-0x101);
        if (D_put_flg_ck(DPUT_EFB_READY)) {
          D_put_spr_start(2, 0, 0);
          D_put_spr_pos_set(0, 0);
          D_put_spr_size_set(0x280, 0x1E0);
          D_put_spr_mode_set(0x10);
          D_put_spr_end();
        }
      } else {
        p[6] |= 0x101;
      }
    } else {
      p[6] &= ~1;
    }
    Tera_list_clr();
    break;
  case 0xF0:
    p[0] = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
long Test_em_trans(ENEMY_WORK *pArg) {
  ENEMY_WORK *pEm;
  GLOBAL *pG;

  pG = &G;
  pEm = pArg;
  pG->pEm = pEm;
  if (pEm->Be_flg & BE_ACTIVE) {
    if (pEm->pTbefore_func != 0) {
      ((void (*)(ENEMY_WORK *))pEm->pTbefore_func)(pEm);
    }
    Joint_trans2(pEm, pEm->pSin_parts_ptr, pEm->Be_flg, &pEm->Pos_x);
    if (pEm->pTafter_func != 0) {
      ((void (*)(ENEMY_WORK *))pEm->pTafter_func)(pEm);
    }
    pEm->Old_x = pEm->Pos_x;
    pEm->Old_y = pEm->Pos_y;
    pEm->Old_z = pEm->Pos_z;
    pEm->Old_x2 = pEm->Atd[0].X;
    pEm->Old_y2 = pEm->Atd[0].Y;
    pEm->Old_z2 = pEm->Atd[0].Z;
    return 1;
  }
  return 0;
}
#endif

#ifndef DOL
void Test_em_add(ENEMY_WORK *pEm) {
  register ENEMY_WORK *p = pEm;

  if (p != 0) {
    G.pEnemy[G.Enemy_num + 2] = p;
    G.Enemy_num++;
    G.ppEnemy_end = &G.pEnemy[G.Enemy_num + 2];
  } else {
    G.Player_Be_flg = 0;
    Test_em_dummy[0] = 0;
    G.pEnemy[0] = (ENEMY_WORK *)&G.Player_Be_flg;
    G.pEnemy[1] = (ENEMY_WORK *)Test_em_dummy;
    G.Enemy_num = 0;
    G.ppEnemy_end = &G.pEnemy[2];
  }
}
#endif

#ifndef DOL
void Test_em_del(ENEMY_WORK *pEm) {
  long i;
  long j;
  ENEMY_WORK *p;

  if (pEm != 0) {
    for (i = 0; i < G.Enemy_num; i++) {
      p = G.pEnemy[i + 2];
      if (p == pEm) {
        for (j = i + 1; j < G.Enemy_num; j++) {
          G.pEnemy[j + 1] = G.pEnemy[j + 2];
        }
        G.Enemy_num--;
        G.ppEnemy_end = &G.pEnemy[G.Enemy_num + 2];
      }
    }
  }
}
#endif

#ifndef DOL
long Test_em_set(ENEMY_WORK *pArg, uchar Id) {
  ENEMY_WORK *pEm;
  GLOBAL *pG;

  pG = &G;
  pEm = pArg;
  if (pArg == 0) {
    Test_em_id = 0xFF;
    return 0;
  }
  pEm->Be_flg = BE_ACTIVE;
  pEm->Work_no = 0;
  pEm->Pos_x = pEm->Old_x = 0;
  pEm->Pos_y = pEm->Old_y = 0;
  pEm->Pos_z = pEm->Old_z = 0;
  pEm->Cdir_x = 0;
  pEm->Cdir_y = 0;
  pEm->Cdir_z = 0;
  pEm->Id = Id;
  pEm->Type = 0;
  pEm->Model_type = 0;
  pEm->nFloor = 0;
  pEm->Ground = 0;
  *(ulong *)&pEm->Routine_0 = 0;
  pEm->Damage_flg = 0;
  pEm->Damage_cnt = 0;
  pEm->Status_flg = 0;
  pEm->In_screen = 0;
  pEm->Sce_flg = 0;
  pEm->Spl_flg = 0;
  pEm->Parts0_pos_y = 0x1000;
  pEm->Sce_free0 = 0;
  pEm->Sce_free1 = 0;
  pEm->Sce_free2 = 0;
  pEm->Sce_free3 = 0;
  pEm->Timer0 = 0;
  pEm->Timer1 = 0;
  pEm->L_spl = 0;
  pEm->pTbefore_func = 0;
  pEm->pTafter_func = 0;
  pEm->pOn_om = 0;
  if (pEm->Id < 0x40) {
    pEm->Sc_id = 4;
  } else if (pEm->Id == 0x45) {
    pEm->Sc_id = 8;
  } else {
    pEm->Sc_id = 0x10;
  }
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -0x5FA;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 0x1C2;
  pEm->Atd[0].At_h = 0x5FA;
  pEm->Atd[0].At_d = 0x1C2;
  pEm->Atd[0].W = 0x1C2;
  pEm->Atd[0].D = 0x1C2;
  pEm->Root_ck_cnt = 0;
  Test_em_mem_top = (ulong)pG->pFree_work;
  if (pEm->Id != Test_em_id) {
    Test_em_id = pEm->Id;
    pTest_em_old = pTest_em_now;
    pTest_em_now = pEm;
    Test_em_mem_top = Emd_load(Test_em_id, pEm, Test_em_mem_top, 0);
    if (pEm->Model_type & 0x80) {
      pEm->pSub0_kan_t_ptr = pTest_em_old->pSub0_kan_t_ptr;
      pEm->pSub0_seq_t_ptr = pTest_em_old->pSub0_seq_t_ptr;
      pEm->pSub1_kan_t_ptr = pTest_em_old->pSub1_kan_t_ptr;
      pEm->pSub1_seq_t_ptr = pTest_em_old->pSub1_seq_t_ptr;
    }
  } else {
    pEm->pKan_t_ptr = pTest_em_now->pKan_t_ptr;
    pEm->pSeq_t_ptr = pTest_em_now->pSeq_t_ptr;
    pEm->pTmd = pTest_em_now->pTmd;
    pEm->pTmd2 = pTest_em_now->pTmd2;
    pEm->pSub0_kan_t_ptr = pTest_em_now->pSub0_kan_t_ptr;
    pEm->pSub0_seq_t_ptr = pTest_em_now->pSub0_seq_t_ptr;
    pEm->pSub1_kan_t_ptr = pTest_em_now->pSub1_kan_t_ptr;
    pEm->pSub1_seq_t_ptr = pTest_em_now->pSub1_seq_t_ptr;
    pEm->pSa_dat = pTest_em_now->pSa_dat;
    pEm->Tpage = pTest_em_now->Tpage;
    pEm->Clut = pTest_em_now->Clut;
  }
  Test_em_mem_top = PartsWork_set(pEm, Test_em_mem_top);
  Test_em_mem_top = PartsWork_link(pEm, Test_em_mem_top, pEm->pKan_t_ptr, 0);
  return 0;
}
#endif

#ifdef DOL
void dol_80022F68(void) {
  Draw_wait_add(1);
}
#endif

void Loading_mess_disp(void) {
  D_put_text_select(0);
  D_put_text_pos_set(0x10, 0x1A4);
  D_put_text_flg_on(0x13);
  D_put_text_size_set(0x18, 0x18);
  switch (Sys_work.Language) {
  case 0:
    if (Sys_work.Chara != 0) {
      D_put_text_print("\202k\202\217\202\201\202\204\202\211\202\216\202\207  "
                       "\202b\202\214\202\201\202\211\202\222\202\205'\202\223  \202\223\202\224\202\217\202\222\202\231\201D\201D\201D\n");
    } else {
      D_put_text_print("\202k\202\217\202\201\202\204\202\211\202\216\202\207  "
                       "\202k\202\205\202\217\202\216'\202\223  \202\223\202\224\202\217\202\222\202\231\201D\201D\201D\n");
    }
    break;
  case 1:
    if (Sys_work.Chara != 0) {
      D_put_text_print("Loading Claire's story...\n");
    } else {
      D_put_text_print("Loading Leon's story...\n");
    }
    break;
  }
  D_put_text_flg_and(-0x14);
}

#ifndef DOL
VTX_DESC Card_banner_vtx[4] = {
  {9, 1, 0, 1, 0, 0, 0},
  {11, 1, 1, 5, 0, 0, 0},
  {13, 1, 1, 0, 7, 0, 0},
  {0xFF, 2, 0, 4, 0, 0, 0},
};
VTX_DESC Card_icon_vtx[4] = {
  {9, 1, 0, 1, 0, 0, 0},
  {11, 1, 1, 5, 0, 0, 0},
  {13, 1, 1, 0, 7, 0, 0},
  {0xFF, 2, 0, 4, 0, 0, 0},
};

/* Draws the banner of a card file. */
long Card_banner_draw(long x, long y, char *pBuf, CARDStat *pStat) {
  char *pImg;
  char *pTlut;
  float m[3][4];
  GXTexObj Tex;
  GXTlutObj Tlut;

  if ((pStat->bannerFormat & 3) == 0) {
    return 1;
  }
  D_put_vtx_desc_set(0, Card_banner_vtx);
  PSMTXIdentity(m);
  GXSetNumTexGens(1);
  GXLoadTexMtxImm(m, 0x1E, 1);
  GXSetTexCoordGen2(0, 1, 4, 0x1E, 0, 0x7D);
  GXInvalidateTexAll();
  pImg = pBuf + pStat->offsetBanner;
  if ((pStat->bannerFormat & 3) == 1) {
    pTlut = pBuf + pStat->offsetBannerTlut;
    GXInitTlutObj(&Tlut, pTlut, 2, 256);
    GXLoadTlut(&Tlut, 0);
    GXInitTexObjCI(&Tex, pImg, 96, 32, 9, 0, 0, 0, 0);
  } else {
    GXInitTexObj(&Tex, pImg, 96, 32, 5, 0, 0, 0);
  }
  GXLoadTexObj(&Tex, 0);
  GXInitTexObjLOD(&Tex, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0, 0, 4);
  D_put_tev_set(0, 0);
  D_put_blend_set(0x26, 0);
  m[0][3] = x;
  m[1][3] = y;
  m[2][3] = -100.0f;
  GXLoadPosMtxImm(m, 0);
  GXSetCurrentMtx(0);
  GXBegin(0x80, 0, 4);
  GXPosition2s8(-96, -32);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(0, 0);
  GXPosition2s8(95, -32);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(128, 0);
  GXPosition2s8(95, 31);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(128, 128);
  GXPosition2s8(-96, 31);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(0, 128);
  return 0;
}
#endif

#ifndef DOL
/* Draws icon No of a card file. */
long Card_icon_draw(long x, long y, long No, char *pBuf, CARDStat *pStat) {
  long i;
  ushort Speed;
  char *pImg;
  char *pTlut;
  float m[3][4];
  GXTexObj Tex;
  GXTlutObj Tlut;

  Speed = pStat->iconSpeed;
  for (i = 0; i < 8; i++) {
    if ((Speed & 3) == 0) {
      break;
    }
    Speed = Speed >> 2;
  }
  if (No >= i) {
    return 1;
  }
  D_put_vtx_desc_set(0, Card_icon_vtx);
  PSMTXIdentity(m);
  GXSetNumTexGens(1);
  GXLoadTexMtxImm(m, 0x1E, 1);
  GXSetTexCoordGen2(0, 1, 4, 0x1E, 0, 0x7D);
  GXInvalidateTexAll();
  pImg = pBuf + pStat->offsetIcon[No];
  if (((pStat->iconFormat >> (No * 2)) & 3) == 1) {
    pTlut = pBuf + pStat->offsetIconTlut;
    GXInitTlutObj(&Tlut, pTlut, 2, 256);
    GXLoadTlut(&Tlut, 0);
    GXInitTexObjCI(&Tex, pImg, 32, 32, 9, 0, 0, 0, 0);
  } else {
    GXInitTexObj(&Tex, pImg, 32, 32, 5, 0, 0, 0);
  }
  GXLoadTexObj(&Tex, 0);
  GXInitTexObjLOD(&Tex, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0, 0, 4);
  D_put_tev_set(0, 0);
  D_put_blend_set(0x26, 0);
  m[0][3] = x;
  m[1][3] = y;
  m[2][3] = -100.0f;
  GXLoadPosMtxImm(m, 0);
  GXSetCurrentMtx(0);
  GXBegin(0x80, 0, 4);
  GXPosition2s8(-32, -32);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(0, 0);
  GXPosition2s8(31, -32);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(128, 0);
  GXPosition2s8(31, 31);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(128, 128);
  GXPosition2s8(-32, 31);
  GXColor1u32(0xFFFFFFFF);
  GXTexCoord2u8(0, 128);
  return 0;
}
#endif

#ifndef DOL
/* Memory card debug screen: prints the current state. */
void Card_test_print(GC_MISC_CARD *p) {
  long i;
  CARDStat *pStat;

  Dbg_print_pos_save(p->Pos_x, p->Pos_y, 0);
  Dbg_print_color_set(0xFF, 0xFF, 0xFF, 0xFF);
  Dbg_printf("MEMRY CARD : ");
  if (OSGetFontEncode() == 1) {
    Dbg_printf("JAPAN\n");
  } else {
    Dbg_printf("OVERSEAS\n");
  }
  Dbg_printf("SLOT CHECK %d : ", p->Chan);
  if (Mc_insert_ck(p->Chan)) {
    Dbg_printf("ERROR\n");
  } else {
    Dbg_printf("OK\n");
  }
  Dbg_printf("MOUNT CHECK : ");
  if (Mc_mount_ck(p->Chan)) {
    Dbg_printf("ERROR\n");
    return;
  }
  Dbg_printf("OK\n");
  if (p->Menu_no == -1) {
    if (p->Sel_flg & 1) {
      if (p->Sel_flg & 2) {
        Dbg_printf_color(0xFF0000FF, "FORMAT...");
        if (p->Dialog == 1) {
          Dbg_printf("OK\n");
        } else if (p->Dialog == 2) {
          Dbg_printf("ERROR\n");
        } else {
          Dbg_printf(Dbg_mes_lf);
        }
      } else {
        Dbg_printf("FORMAT\n");
        if (p->Cursor) {
          Dbg_printf("\n[YES]  NO \n");
        } else {
          Dbg_printf("\n YES  [NO]\n");
        }
      }
    } else {
      Dbg_printf_color(0xFFFF00FF, "FORMAT\n");
    }
  } else {
    Dbg_printf("MEMORYSIZE %d MBIT : SECTOR %d BYTE\n", Mc_get_mem_size(p->Chan), Mc_get_sector_size(p->Chan));
    if (p->Sel_flg & 1) {
      switch (p->Menu_no) {
      case 0:
        Dbg_printf("FILE %d\n", p->unk6C);
        Dbg_printf("FREE MEMORY %d BLOCKS(%d BYTE) : FILE %d\n", p->Free_byte / 8192, p->Free_byte, p->Free_file);
        pStat = p->pStat;
        switch (p->Step) {
        case 0:
        case 1:
          break;
        case 2:
          Dbg_print_pos_set(32, p->List_y);
          for (i = 0; i < p->unk6C; i++) {
            if (p->Cursor == i) {
              Dbg_printf_color(0xFFFF00FF, "%s : %d BLOCKS\n", pStat[i].fileName, pStat[i].length >> 13);
            } else {
              Dbg_printf("%s : %d BLOCKS\n", pStat[i].fileName, pStat[i].length >> 13);
            }
          }
          break;
        case 3:
          Dbg_printf_color(0xFFFF00FF, "%s : %d BLOCKS\n", pStat[p->Cursor].fileName, pStat[p->Cursor].length >> 13);
          for (i = 0; i < 5; i++) {
            switch (i) {
            case 0:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "USB LOAD\n");
              } else {
                Dbg_printf("USB LOAD\n");
              }
              break;
            case 1:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "USB SAVE\n");
              } else {
                Dbg_printf("USB SAVE\n");
              }
              break;
            case 2:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "DELETE\n");
              } else {
                Dbg_printf("DELETE\n");
              }
              break;
            case 3:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "BANNER\n");
              } else {
                Dbg_printf("BANNER\n");
              }
              break;
            case 4:
              if (p->Cmd_no == i) {
                Dbg_printf_color(0xFFFF00FF, "ICON\n");
              } else {
                Dbg_printf("ICON\n");
              }
              break;
            }
          }
          break;
        case 4:
          Dbg_printf_color(0xFFFF00FF, "%s : %d BLOCKS\n", pStat[p->Cursor].fileName, pStat[p->Cursor].length >> 13);
          if (p->Sel_flg & 2) {
            switch (p->Cmd_no) {
            case 0:
              Dbg_printf("USB LOAD...");
              break;
            case 1:
              Dbg_printf("USB SAVE...");
              break;
            case 2:
              Dbg_printf("  DELETE...");
              break;
            case 3:
              Dbg_printf(" BANNER ");
              break;
            case 4:
              Dbg_printf("  ICON  ");
              break;
            }
            if (p->Dialog == 1) {
              Dbg_printf("OK\n");
            } else if (p->Dialog == 2) {
              Dbg_printf("ERROR\n");
            } else {
              Dbg_printf(Dbg_mes_lf);
            }
          } else {
            switch (p->Cmd_no) {
            case 0:
              Dbg_printf("USB LOAD\n");
              break;
            case 1:
              Dbg_printf("USB SAVE\n");
              break;
            case 2:
              Dbg_printf("  DELETE\n");
              break;
            case 3:
              Dbg_printf(" BANNER \n");
              break;
            case 4:
              Dbg_printf("  ICON  \n");
              break;
            }
            if (p->Yes_flg) {
              Dbg_printf("\n[YES]  NO \n");
            } else {
              Dbg_printf("\n YES  [NO]\n");
            }
          }
          break;
        }
        break;
      case 1:
        Dbg_printf("CREATE\n");
        Dbg_printf("FILENAME : %s\n", p->pName);
        Dbg_printf("FREE MEMORY %d BLOCKS(%d BYTE) : FILE %d\n", p->Free_byte / 8192, p->Free_byte, p->Free_file);
        Dbg_printf("USE BLOCKS %d  BNR %x ICON %x BLOCK %d\n", p->Block_num + 1, p->unk6C & 3,
                   (p->unk6C >> 4) & 0xF, Mc_head_blocks(p->unk6C));
        if (p->Sel_flg & 2) {
          Dbg_printf_color(0xFF0000FF, "SAVE...");
          if (p->Dialog == 1) {
            Dbg_printf("OK\n");
          } else if (p->Dialog == 2) {
            Dbg_printf("ERROR\n");
          } else if (p->Dialog == 3) {
            Dbg_printf("ERROR OVER BLOCK %d\n", p->Over_size);
          } else {
            Dbg_printf(Dbg_mes_lf);
          }
        } else {
          if (p->Cursor) {
            Dbg_printf("\n[YES]  NO \n");
          } else {
            Dbg_printf("\n YES  [NO]\n");
          }
        }
        break;
      case 2:
        if (p->Sel_flg & 2) {
          Dbg_printf_color(0xFF0000FF, "FORMAT...");
          if (p->Dialog == 1) {
            Dbg_printf("OK\n");
          } else if (p->Dialog == 2) {
            Dbg_printf("ERROR\n");
          } else {
            Dbg_printf(Dbg_mes_lf);
          }
        } else {
          Dbg_printf("FORMAT\n");
          if (p->Cursor) {
            Dbg_printf("\n[YES]  NO \n");
          } else {
            Dbg_printf("\n YES  [NO]\n");
          }
        }
        break;
      }
    } else {
      for (i = 0; i < 3; i++) {
        switch (i) {
        case 0:
          if (p->Menu_no == i) {
            Dbg_printf_color(0xFFFF00FF, "FILE\n");
          } else {
            Dbg_printf("FILE\n");
          }
          break;
        case 1:
          if (p->Menu_no == i) {
            Dbg_printf_color(0xFFFF00FF, "CREATE\n");
          } else {
            Dbg_printf("CREATE\n");
          }
          break;
        case 2:
          if (p->Menu_no == i) {
            Dbg_printf_color(0xFFFF00FF, "FORMAT\n");
          } else {
            Dbg_printf("FORMAT\n");
          }
          break;
        }
      }
    }
  }
}
#endif

#ifndef DOL
MC_INFO Card_test_info = {
  "MEMORY CARD TEST",
  "FILE CREATE TEST",
  "Memory Card Create Test Sample Data",
};

static inline void Card_stat_free(void) {
  Sys_heap_free(&Sys_heap, Card_stat);
  Card_stat = 0;
}

static inline void Card_buf_free(void) {
  Sys_heap_free(&Sys_heap, Card_buf);
  Card_buf = 0;
}

/* Memory card debug screen task. */
long Card_test_task(GC_MISC_CARD *p, ulong flag) {
  OSCalendarTime Td;
  long long t;
  long Size;
  long i;
  long Ret;

  if (flag) {
    if (flag & 1) {
      p->Routine = 0xF0;
      return 1;
    }
    return 0;
  }
  switch (p->Routine) {
  case 0:
    Shi_menu_work_init(p, Card_test_print, 0x10, 0x20);
    Mc_init(1);
    p->pName = Card_name;
    Mc_main_probe(p->Chan);
    p->Routine++;
    break;
  case 1:
    if (Mc_pull_ck(p->Chan)) {
      Shi_menu_lr_sel(&p->Chan, 1, 2);
      Mc_main_probe(p->Chan);
    } else if (Mc_mount_ck(p->Chan)) {
      if (Shi_menu_lr_sel(&p->Chan, 1, 2) == 0) {
        Ret = Mc_main_mount(p->Chan);
        if (Ret == 0) {
          Mc_main_check(p->Chan);
        } else if (Ret == 0x2F) {
          p->Menu_no = -1;
        } else {
          Mc_unmount(p->Chan);
          p->Menu_no = 0;
        }
      }
    } else if (p->Menu_no == -1) {
      if (p->Sel_flg & 1) {
        if (p->Sel_flg & 2) {
          if (p->Dialog) {
            if (--p->Timer < 0) {
              p->Sel_flg &= ~3;
              Mc_unmount(p->Chan);
              p->Menu_no = 0;
            }
          } else {
            if (--p->Timer < 0) {
              if (Mc_main_format(p->Chan)) {
                p->Dialog = 2;
              } else {
                p->Dialog = 1;
              }
              p->Timer = 0x3C;
            }
          }
        } else {
          Shi_menu_lr_sel(&p->Cursor, 1, 2);
          if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 2)) {
            if (p->Cursor) {
              p->Timer = 0x3C;
            } else {
              p->Sel_flg &= ~3;
            }
          } else {
            Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 1);
          }
        }
      } else {
        Ret = p->Chan;
        if (Shi_menu_lr_sel(&p->Chan, 1, 2)) {
          if (Mc_mount_ck(Ret) == 0) {
            Mc_unmount(Ret);
          }
          p->Menu_no = 0;
        }
        if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 1)) {
          p->Dialog = 0;
          p->Cursor = 0;
          p->Sel_flg &= ~2;
        }
      }
    } else {
      if (Mc_get_mem_size(p->Chan) == 0 || Mc_get_sector_size(p->Chan) != 0x2000 ||
          Mc_get_encoding(p->Chan) == 0xFFFF) {
        Mc_main_check(p->Chan);
        Mc_unmount(p->Chan);
        break;
      }
      if (p->Sel_flg & 1) {
        switch (p->Menu_no) {
        case 0:
          if (Mc_free_space(p->Chan, &p->Free_byte, &p->Free_file)) {
            if (Card_stat) {
              Card_stat_free();
            }
            p->Sel_flg &= ~3;
            break;
          }
          switch (p->Step) {
          case 0:
            Card_stat = Sys_heap_alloc(&Sys_heap, 0x3594);
            if (Card_stat == 0) {
              p->Sel_flg &= ~1;
              break;
            }
            p->Step++;
          case 1:
            p->unk6C = 0;
            for (i = 0; i < 0x7F; i++) {
              while ((Ret = CARDGetStatus(p->Chan, i, &Card_stat[p->unk6C])) == -1) {
              }
              if (Ret == 0) {
                p->unk6C++;
              }
            }
            if (p->unk6C == 0) {
              Card_stat_free();
              p->Sel_flg &= ~1;
              break;
            }
            p->pStat = Card_stat;
            p->Cmd_no = 0;
            p->List_y = 0x68;
            p->Step++;
            break;
          case 2:
            Shi_menu_lr_clamp(&p->List_y, -4, 0);
            Shi_menu_ud_sel(&p->Cursor, 1, p->unk6C);
            if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 1)) {
              p->Step++;
            } else if (Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 1)) {
              Card_stat_free();
            }
            break;
          case 3:
            Shi_menu_ud_sel(&p->Cmd_no, 1, 5);
            if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 1)) {
              p->Yes_flg = 0;
              p->Step++;
            } else if (Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 2)) {
              p->Step--;
            }
            break;
          case 4:
            if (p->Sel_flg & 2) {
              if (p->Dialog) {
                if (p->Cmd_no > 2 && p->Dialog == 1) {
                  if (Shi_menu_trg_flg_off(&p->Sel_flg, 0x300, 2)) {
                    Card_buf_free();
                    p->Dialog = 0;
                  } else if (p->Cmd_no == 3) {
                    if (Card_banner_draw(0x80, 0xF0, Card_buf, &Card_stat[p->Cursor])) {
                      Card_buf_free();
                      p->Sel_flg &= ~2;
                      p->Dialog = 0;
                    }
                  } else {
                    for (i = 0; Card_icon_draw(i * 64 + 0x40, 0xF0, i, Card_buf, &Card_stat[p->Cursor]) == 0; i++) {
                    }
                  }
                } else if (--p->Timer < 0) {
                  p->Sel_flg &= ~2;
                  p->Dialog = 0;
                  p->Cursor = 0;
                  p->Step = 1;
                }
              } else if (--p->Timer < 0) {
                p->Timer = 0x3C;
                switch (p->Cmd_no) {
                case 0:
                  if (Usb_load(&Card_stat[p->Cursor], &Card_buf, &Size)) {
                    p->Dialog = 2;
                  } else if (Mc_main_open(p->Chan, Card_stat[p->Cursor].fileName, (Size + 0x1FFF) / 0x2000)) {
                    p->Dialog = 2;
                    Card_buf_free();
                  } else {
                    if (Mc_write(p->Chan, Card_buf, (Size + 0x1FFF) / 0x2000, 0, 2)) {
                      p->Dialog = 2;
                    } else {
                      p->Dialog = 1;
                    }
                    Card_buf_free();
                    Mc_close(p->Chan);
                  }
                  break;
                case 1:
                  if (Mc_main_open(p->Chan, Card_stat[p->Cursor].fileName, Card_stat[p->Cursor].length / 0x2000)) {
                    p->Dialog = 2;
                    break;
                  }
                  Card_buf = Sys_heap_alloc(&Sys_heap, Card_stat[p->Cursor].length);
                  if (Card_buf == 0) {
                    Mc_close(p->Chan);
                    p->Dialog = 2;
                    break;
                  }
                  if (Mc_read(p->Chan, Card_buf, Card_stat[p->Cursor].length / 0x2000, 0, 2)) {
                    Card_buf_free();
                    Mc_close(p->Chan);
                    p->Dialog = 2;
                    break;
                  }
                  if (Usb_save(&Card_stat[p->Cursor], 0, 0, 0) == 0) {
                    Usb_save(0, Card_buf, Card_stat[p->Cursor].length, 1);
                    Usb_save(0, 0, 0, 4);
                    p->Dialog = 1;
                  } else {
                    p->Dialog = 2;
                  }
                  Card_buf_free();
                  Mc_close(p->Chan);
                  break;
                case 2:
                  if (Mc_delete(p->Chan, Card_stat[p->Cursor].fileName) == 0) {
                    p->Dialog = 1;
                  } else {
                    p->Dialog = 2;
                  }
                  Mc_main_check(p->Chan);
                  break;
                case 3:
                case 4:
                  if (Mc_main_open(p->Chan, Card_stat[p->Cursor].fileName, Card_stat[p->Cursor].length / 0x2000)) {
                    p->Dialog = 2;
                    Mc_get_error(p->Chan);
                    break;
                  }
                  DEBUG_PRINT("%c length %d time %d banner %d icon %x %d %d comment %x data %x offset %x %x %x %x",
                              Card_stat[p->Cursor].fileName[0], Card_stat[p->Cursor].length, Card_stat[p->Cursor].time,
                              Card_stat[p->Cursor].bannerFormat, Card_stat[p->Cursor].iconAddr,
                              Card_stat[p->Cursor].iconFormat, Card_stat[p->Cursor].iconSpeed,
                              Card_stat[p->Cursor].commentAddr, Card_stat[p->Cursor].offsetData,
                              Card_stat[p->Cursor].offsetBanner, Card_stat[p->Cursor].offsetBannerTlut,
                              Card_stat[p->Cursor].offsetIcon[0], Card_stat[p->Cursor].offsetIconTlut);

                  Card_buf = Sys_heap_alloc(&Sys_heap, Card_stat[p->Cursor].length);
                  if (Card_buf == 0) {
                    Mc_close(p->Chan);
                    p->Dialog = 2;
                    break;
                  }
                  if (Mc_read(p->Chan, Card_buf, Card_stat[p->Cursor].length / 0x2000, 0, 2)) {
                    Card_buf_free();
                    Mc_close(p->Chan);
                    p->Dialog = 2;
                    break;
                  }
                  Mc_close(p->Chan);
                  p->Dialog = 1;
                  break;
                }
              }
            } else {
              Shi_menu_lr_sel(&p->Yes_flg, 1, 2);
              if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 2)) {
                if (p->Yes_flg) {
                  p->Timer = 0x3C;
                } else {
                  p->Sel_flg &= ~2;
                  p->Step--;
                }
              } else if (Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 2)) {
                p->Step--;
              }
            }
            break;
          }
          break;
        case 1:
          if (Mc_free_space(p->Chan, &p->Free_byte, &p->Free_file) == 0) {
            if (p->Sel_flg & 2) {
              if (p->Dialog) {
                if (--p->Timer < 0) {
                  p->Sel_flg &= ~3;
                }
              } else if (--p->Timer < 0) {
                p->Timer = 0x3C;
                if (Mc_main_create(p->Chan, Card_name, p->Block_num + 1)) {
                  p->Dialog = 2;
                  break;
                }
                if (Mc_get_status(p->Chan)) {
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Dialog = 2;
                  break;
                }
                Card_buf = Sys_heap_alloc(&Sys_heap, (p->Block_num + 1) * Mc_get_sector_size(p->Chan));
                if (Card_buf == 0) {
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Dialog = 2;
                  break;
                }
                memset(Card_buf, 0, (p->Block_num + 1) * Mc_get_sector_size(p->Chan));
                Mc_icon_load(&Card_test_info, p->unk6C);
                p->Over_size =
                  Mc_head_make(&Card_test_info, Card_buf, (p->Block_num + 1) * Mc_get_sector_size(p->Chan), 0);
                Mc_tpl_free();
                if (p->Over_size) {
                  Card_buf_free();
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Over_size = (p->Over_size + 0x1FFF) / 0x2000;
                  p->Dialog = 3;
                  break;
                }
                Mc_stat_icon_set(p->Chan, &Card_test_info);
                if (Mc_write(p->Chan, Card_buf, p->Block_num + 1, 0, 2)) {
                  Card_buf_free();
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Dialog = 2;
                  break;
                }
                if (Mc_set_status(p->Chan)) {
                  Mc_close(p->Chan);
                  Mc_delete(p->Chan, Card_name);
                  p->Dialog = 2;
                } else {
                  Mc_close(p->Chan);
                  p->Dialog = 1;
                }
                Card_buf_free();
              }
            } else {
              if (Pad_status_all.Button & PAD_BUTTON_X) {
                Shi_menu_lr_clamp(&p->Block_num, 1, 0x20);
              } else if (Pad_status_all.Button & PAD_BUTTON_Y) {
                Ret = p->unk6C & 3;
                p->unk6C &= 0xFC;
                if (Pad_status_all.Trg & PAD_BUTTON_LEFT) {
                  Ret--;
                } else if (Pad_status_all.Trg & PAD_BUTTON_RIGHT) {
                  Ret++;
                }
                Ret &= 3;
                p->unk6C |= Ret;
                if (Pad_status_all.Trg & PAD_BUTTON_UP) {
                  p->unk6C -= 0x10;
                } else if (Pad_status_all.Trg & PAD_BUTTON_DOWN) {
                  p->unk6C += 0x10;
                }
                if (p->unk6C < 0) {
                  p->unk6C += 0x30;
                } else if (p->unk6C >= 0x30) {
                  p->unk6C -= 0x30;
                }
              } else {
                Shi_menu_lr_sel(&p->Cursor, 1, 2);
              }
              if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 2)) {
                if (p->Cursor && p->Free_file && p->Free_byte >= (p->Block_num + 1) * 0x2000) {
                  p->Timer = 0x3C;
                } else {
                  p->Sel_flg &= ~3;
                }
              } else {
                Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 1);
              }
            }
          } else {
            p->Sel_flg &= ~1;
          }
          break;
        case 2:
          if (p->Sel_flg & 2) {
            if (p->Dialog) {
              if (--p->Timer < 0) {
                p->Sel_flg &= ~3;
              }
            } else {
              if (--p->Timer < 0) {
                if (Mc_main_format(p->Chan)) {
                  p->Dialog = 2;
                } else {
                  p->Dialog = 1;
                }
                p->Timer = 0x3C;
              }
            }
          } else {
            Shi_menu_lr_sel(&p->Cursor, 1, 2);
            if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 2)) {
              if (p->Cursor) {
                p->Timer = 0x3C;
              } else {
                p->Sel_flg &= ~3;
              }
            } else {
              Shi_menu_trg_flg_off(&p->Sel_flg, 0x200, 1);
            }
          }
          break;
        }
      } else {
        Ret = p->Chan;
        if (Shi_menu_lr_sel(&p->Chan, 1, 2)) {
          if (Mc_mount_ck(Ret) == 0) {
            Mc_unmount(Ret);
          }
          p->Menu_no = 0;
        } else {
          Shi_menu_ud_sel(&p->Menu_no, 1, 3);
        }
        if (Shi_menu_trg_flg_on(&p->Sel_flg, 0x100, 1)) {
          t = OSGetTime();
          OSTicksToCalendarTime(t, &Td);
          sprintf(Card_name, "%04d_%02d_%02d_%02d_%02d_%02d", Td.year, Td.mon + 1, Td.mday, Td.hour, Td.min, Td.sec);
          p->Dialog = 0;
          p->Cursor = 0;
          p->Step = 0;
          p->unk6C = 0;
          p->Block_num = 0;
          p->Sel_flg &= ~2;
        }
      }
    }
    Shi_menu_print((struct SHI_WORK *)p);
    break;
  case 0xF0:
    if (Mc_mount_ck(0) == 0) {
      Mc_unmount(0);
    }
    if (Mc_mount_ck(1) == 0) {
      Mc_unmount(1);
    }
    p->Routine = 0xF1;
  case 0xF1:
    Sys_task_del(p);
    break;
  }
  return 0;
}
#endif

#ifndef DOL
ulong Tmd_swap(ulong pTmd) {
  TMD_HEAD *pHdr;
  TMD_OBJ *pObj;
  ulong Top;
  long i;
  GC_MISC_SV *pV;
  GC_MISC_SV *pN;
  ulong New;
  ulong j;
  ulong k;
  ulong New2;
  GC_MISC_V16 *p16;
  GC_MISC_V16 *q16;
  GC_MISC_V12 *p12;
  GC_MISC_V12 *q12;
  ulong n[4];
  ulong Seen[4][0x100];

  if (pTmd == 0) {
    return 0;
  }
  pHdr = (TMD_HEAD *)pTmd;
  pHdr->Size = Swap32(pHdr->Size);
  pHdr->Flg = Swap32(pHdr->Flg);
  pHdr->nObj = Swap32(pHdr->nObj);
  pObj = (TMD_OBJ *)(pHdr + 1);
  Top = (ulong)pObj;
  n[0] = n[1] = n[2] = n[3] = 0;
  for (i = 0; i < pHdr->nObj; i++) {
    pObj->pVert = (GC_MISC_SV *)(Top + Swap32((ulong)pObj->pVert));
    pObj->nVert = Swap32(pObj->nVert);
    pObj->pNormal = (GC_MISC_SV *)(Top + Swap32((ulong)pObj->pNormal));
    pObj->nNormal = Swap32(pObj->nNormal);
    pObj->pPrim = (void *)(Top + Swap32((ulong)pObj->pPrim));
    pObj->nPrim = Swap32(pObj->nPrim);
    pObj->pPrim2 = (void *)(Top + Swap32((ulong)pObj->pPrim2));
    if (pObj->nVert != 0) {
      pV = pObj->pVert;
      New = 1;
      for (j = 0; j < n[0]; j++) {
        if ((ulong)pV == Seen[0][j]) {
          New = 0;
          break;
        }
      }
      if (New) {
        for (k = 0; k < pObj->nVert; k++) {
          pV->v[0] = (short)Get_le16(&pV->v[0]);
          pV->v[1] = (short)Get_le16(&pV->v[1]);
          pV->v[2] = (short)Get_le16(&pV->v[2]);
          pV->v[3] = (short)Get_le16(&pV->v[3]);
          pV++;
        }
        Seen[0][n[0]] = (ulong)pObj->pVert;
        n[0]++;
      }
    }
    if (pObj->nNormal != 0) {
      pN = pObj->pNormal;
      New = 1;
      for (j = 0; j < n[1]; j++) {
        if (Seen[1][j] == (ulong)pN) {
          New = 0;
          break;
        }
      }
      if (New) {
        for (k = 0; k < pObj->nNormal; k++) {
          pN->v[0] = (short)Get_le16(&pN->v[0]);
          pN->v[1] = (short)Get_le16(&pN->v[1]);
          pN->v[2] = (short)Get_le16(&pN->v[2]);
          pN->v[3] = (short)Get_le16(&pN->v[3]);
          pN++;
        }
        Seen[1][n[1]] = (ulong)pObj->pNormal;
        n[1]++;
      }
    }
    if (pObj->nPrim != 0) {
      New = New2 = 1;
      if (i & 1) {
        p16 = pObj->pPrim;
        q16 = pObj->pPrim2;
        for (j = 0; j < n[2]; j++) {
          if (Seen[2][j] == (ulong)p16) {
            New = 0;
            break;
          }
        }
        for (j = 0; j < n[3]; j++) {
          if (Seen[3][j] == (ulong)q16) {
            New2 = 0;
            break;
          }
        }
        for (k = 0; k < pObj->nPrim; k++) {
          if (New) {
            p16->v[1] = Swap16(p16->v[1]);
            p16->v[0] = Swap16(p16->v[0]);
            p16->v[3] = Swap16(p16->v[3]);
            p16->v[2] = Swap16(p16->v[2]);
            p16->v[5] = Swap16(p16->v[5]);
            p16->v[4] = Swap16(p16->v[4]);
            p16->v[7] = Swap16(p16->v[7]);
            p16->v[6] = Swap16(p16->v[6]);
          }
          if (New2) {
            q16->v[1] = Swap16(q16->v[1]);
            q16->v[3] = Swap16(q16->v[3]);
          }
          p16++;
          q16++;
        }
      } else {
        p12 = pObj->pPrim;
        q12 = pObj->pPrim2;
        for (j = 0; j < n[2]; j++) {
          if (Seen[2][j] == (ulong)p12) {
            New = 0;
            break;
          }
        }
        for (j = 0; j < n[3]; j++) {
          if (Seen[3][j] == (ulong)q12) {
            New2 = 0;
            break;
          }
        }
        for (k = 0; k < pObj->nPrim; k++) {
          if (New) {
            p12->v[1] = Swap16(p12->v[1]);
            p12->v[0] = Swap16(p12->v[0]);
            p12->v[3] = Swap16(p12->v[3]);
            p12->v[2] = Swap16(p12->v[2]);
            p12->b = Swap16(p12->b);
            p12->a = Swap16(p12->a);
          }
          if (New2) {
            q12->v[1] = Swap16(q12->v[1]);
            q12->v[3] = Swap16(q12->v[3]);
          }
          p12++;
          q12++;
        }
      }
      if (New) {
        Seen[2][n[2]] = (ulong)pObj->pPrim;
        n[2]++;
      }
      if (New2) {
        Seen[3][n[3]] = (ulong)pObj->pPrim2;
        n[3]++;
      }
    }
    pObj++;
  }
  return pHdr->Size;
}
#endif

#ifndef DOL
uchar *Tmd_prim_copy(TMD_OBJ *pTmd, uchar *pDst, long Wide) {
  TMD_OBJ *p;
  ulong Size;
  ulong i;
  GC_MISC_V16 *s16;
  GC_MISC_V16 *d16;
  GC_MISC_V12 *s12;
  GC_MISC_V12 *d12;

  p = pTmd;
  Size = 0;
  if (p->nPrim != 0) {
    if (Wide != 0) {
      s16 = p->pPrim2;
      d16 = (GC_MISC_V16 *)pDst;
      for (i = 0; i < p->nPrim; i++) {
        *d16++ = *s16++;
        Size += 0x10;
      }
    } else {
      s12 = p->pPrim2;
      d12 = (GC_MISC_V12 *)pDst;
      for (i = 0; i < p->nPrim; i++) {
        *d12++ = *s12++;
        Size += 0xC;
      }
    }
  }
  if (Size != 0) {
    DCStoreRange(pDst, Size);
  }
  return pDst + Size;
}
#endif

#ifndef DOL
ulong Tmd_copy(ulong pTmd, ulong Mem_top) {
  TMD_OBJ *pSrc;
  TMD_OBJ *pDst;
  ulong j;
  GC_MISC_SV *pW;
  ulong k;
  GC_MISC_SV *pV;
  ulong i;
  ulong Size;
  TMD_HEAD *pHdr;
  ulong New;
  TMD_HEAD *pTop;
  ulong n[2];
  GC_MISC_SV *Src[2][0x100];
  GC_MISC_SV *Dst[2][0x100];

  pSrc = (TMD_OBJ *)pTmd;
  pHdr = (TMD_HEAD *)(pTmd - 0xC);
  pTop = (TMD_HEAD *)Mem_top;
  *pTop = *pHdr;
  Mem_top += 0xC;
  Size = 0xC;
  n[0] = n[1] = 0;
  pDst = (TMD_OBJ *)Mem_top;
  for (i = 0; i < pHdr->nObj; i++) {
    Mem_top += 0x1C;
    Size += 0x1C;
  }
  for (i = 0; i < pHdr->nObj; i++) {
    *pDst = *pSrc;
    pW = pSrc->pVert;
    New = 1;
    for (j = 0; j < n[0]; j++) {
      if (pW == Src[0][j]) {
        New = 0;
        break;
      }
    }
    if (New) {
      pDst->pVert = (GC_MISC_SV *)Mem_top;
      Mem_top += pSrc->nVert * 8;
      Size += pSrc->nVert * 8;
      pV = pDst->pVert;
      for (k = 0; k < pSrc->nVert; k++) {
        pV[k] = pW[k];
      }
      Src[0][n[0]] = pSrc->pVert;
      Dst[0][j] = pV;
      n[0]++;
    } else {
      pDst->pVert = Dst[0][j];
    }
    pW = pSrc->pNormal;
    New = 1;
    for (j = 0; j < n[1]; j++) {
      if (Src[1][j] == pW) {
        New = 0;
        break;
      }
    }
    if (New) {
      pDst->pNormal = (GC_MISC_SV *)Mem_top;
      Mem_top += pSrc->nNormal * 8;
      Size += pSrc->nNormal * 8;
      pV = pDst->pNormal;
      for (k = 0; k < pSrc->nNormal; k++) {
        pV[k] = pW[k];
      }
      Src[1][n[1]] = pSrc->pNormal;
      Dst[1][j] = pV;
      n[1]++;
    } else {
      pDst->pNormal = Dst[1][j];
    }
    pSrc++;
    pDst++;
  }
  DCStoreRange(pTop, Size);
  return Mem_top;
}
#endif

#ifdef DOL
void dol_80023060(void) {
  Sys_render(1);
  Draw_wait_add(-1);
  Sys_work.Frame_rest = 0;
  Sys_frame_wait(0);
  Pad_status_read();
}
#endif
