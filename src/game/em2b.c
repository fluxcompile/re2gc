#include "enemy.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "oba.h"
#include "pad.h"
#include "sca.h"
#include "sound.h"
#include "status.h"
#include "sub.h"

/* Mr. X (Em2b), the event fight in the lab: the helpers come first, then the enemy itself. */

typedef struct EM2B_FREE {
  ulong Rno_bak;           /* 0x00 */
  ushort Attribute;        /* 0x04 */
  char Breast_Rno;         /* 0x06 */
  char Dm_wep;             /* 0x07 */
  void (*Dm_eff_func)();   /* 0x08 */
  void (*At_eff_func)();   /* 0x0C */
  uchar Dm_eff_rtn;        /* 0x10 */
  char At_eff_rtn;         /* 0x11 */
  char At_wait;            /* 0x12 */
  char Old_dir;            /* 0x13 */
  short Pold_x;            /* 0x14 */
  short Pold_z;            /* 0x16 */
  short Bak_x;             /* 0x18 */
  short Bak_z;             /* 0x1A */
  ushort Escape_cnt;       /* 0x1C */
  uchar Sub_move_flg;      /* 0x1E */
} EM2B_FREE;

typedef struct PARTS_FLY {
  ushort Parts_no;         /* 0x00 */
  short Dir_y;             /* 0x02 */
  short Spd;               /* 0x04 */
  short Add;               /* 0x06 */
  short Spd_y;             /* 0x08 */
  short Timer;             /* 0x0A */
  short Cdirspd;           /* 0x0C */
  short Cdiradd;           /* 0x0E */
  short Cflg;              /* 0x10 */
  short Smoke_flg;         /* 0x12 */
} PARTS_FLY;

#define EM2B_FP(pEm) ((EM2B_FREE *)&(pEm)->Free)

#define EM2B_MV_WALK 1
#define EM2B_MV_SLASH 2
#define EM2B_MV_SWIPE 3
#define EM2B_MV_DASH 4
#define EM2B_MV_IMPALE 5
#define EM2B_MV_TURN_AWAY 6
#define EM2B_MV_KILL 7
#define EM2B_MV_INTRO 8

#define EM2B_ATTR_DASHING 0x1
#define EM2B_ATTR_SHOT_KILL 0x2
#define EM2B_ATTR_DYING 0x4
#define EM2B_ATTR_PL_KILLED 0x8

static ushort Em2b_life = 250;
static ushort Em2b_life_easy = 200;
static ushort Em2b_life_us = 250;
static ushort Em2b_life_easy_us = 200;

static ulong Time_80166650 = 0;
static int Damage_no = 0;
static int Damage_old = 0;
static char Spark_cnt = 0;
static DM_ESP2 *pEsp2;
static ulong L_old_x;
static ulong L_old_z;
static ulong Tmp_x;
static ulong Tmp_z;
static ulong R_old_x;
static ulong R_old_z;
static VECTOR Vec;
static ulong Buf0;
static ulong Buf1;
static ulong Buf2;
static ulong Buf3;
static short Bak_pos_x;
static short Bak_pos_z;
static short Bak_dir_y;
static short Bak_cut_no;
static ulong Bak_random;

static PARTS_FLY Em2b_parts_fly[15] = {
  {1, 90, 200, 0, -200, 0, 0, 0, 0, 1},
  {2, 90, 200, 0, -200, 0, 0, 0, 0, 1},
  {4, 90, 200, 0, -200, 0, 0, 0, 0, 1},
  {6, 90, 200, 0, -200, 0, 0, 0, 0, 1},
  {8, 90, 200, 0, -200, 0, 0, 0, 0, 0},
  {9, 90, 200, 0, -200, 0, 0, 0, 0, 0},
  {10, 90, 200, 0, -200, 0, 0, 0, 0, 0},
  {11, 90, 200, 0, -200, 0, 0, 0, 0, 0},
  {12, 90, 200, 0, -200, 0, 0, 0, 0, 1},
  {14, 80, 200, 0, -200, 0, 0, 0, 0, 1},
  {15, 80, 200, 0, -200, 0, 0, 0, 0, 0},
  {16, 80, 200, 0, -200, 0, 0, 0, 0, 0},
  {17, 80, 200, 0, -200, 0, 0, 0, 0, 0},
  {18, 80, 200, 0, -200, 0, 0, 0, 0, 0},
  {19, 80, 200, 0, -200, 0, 0, 0, 0, 0},
};

static void Em2b_parts_fly_init(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  PARTS_FLY *pP_fly;
  SVECTOR Svec;
  ulong i;

  G.Random = 0x2de4;
  for (i = 0; i < 15; i++) {
    pP_fly = &Em2b_parts_fly[i];
    pParts = &pEm->pSin_parts_ptr[pP_fly->Parts_no];
    pParts->Be_flg |= PARTS_DETACH;
    pP_fly->Dir_y = Rnd() << 4;
    pP_fly->Spd = (char)Rnd() / 2 + 200;
    pP_fly->Spd_y = (char)Rnd() - 200;
    pP_fly->Cdirspd = (char)Rnd() * 2;
    pP_fly->Cdiradd = 0;
    Svec.vx = Svec.vy = Svec.vz = 0;
    Rot_add_matrix(&pParts->Pos_x, &pParts->Cdir_x, &pParts->Workm, &Svec);
    pParts->Cdir_z &= 0xfff;
    pP_fly->Cflg = pParts->Cdir_z >= 0x400 && pParts->Cdir_z < 0xc00;
    pP_fly->Timer = 0;
  }
}

static void Em2b_parts_fly_move(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  PARTS_FLY *pP_fly;
  SVECTOR Svec;
  ulong i;
  ulong Flg;

  for (i = 0; i < 15; i++) {
    pP_fly = &Em2b_parts_fly[i];
    pParts = &pEm->pSin_parts_ptr[pP_fly->Parts_no];
    pP_fly->Timer++;
    pP_fly->Spd_y += pP_fly->Timer * (pP_fly->Timer * 98) / 20 - (pP_fly->Timer - 1) * ((pP_fly->Timer - 1) * 98) / 20;
    if (pParts->Workm.t[1] >= 0) {
      pP_fly->Spd /= 20;
      pP_fly->Spd_y /= -28;
      pParts->Workm.t[1] = 0;
      pP_fly->Timer = 0;
      pParts->Cdir_z &= 0xfff;
      if (pParts->Cdir_z < 0x400 || pParts->Cdir_z >= 0xc00) {
        if (pParts->Cdir_z < 0x400) {
          pP_fly->Cdiradd = 10;
        } else {
          pP_fly->Cdiradd = -10;
        }
      } else if (pParts->Cdir_z > 0x800) {
        pP_fly->Cdiradd = 10;
      } else {
        pP_fly->Cdiradd = -10;
      }
    }
    pParts->Cdir_z += pP_fly->Cdirspd;
    pP_fly->Cdirspd += pP_fly->Cdiradd;
    pParts->Cdir_z &= 0xfff;
    Flg = pParts->Cdir_z >= 0x400 && pParts->Cdir_z < 0xc00;
    if (pP_fly->Cdiradd) {
      if (Flg != pP_fly->Cflg) {
        pP_fly->Cdirspd /= -20;
      }
    } else {
      pP_fly->Cflg = pParts->Cdir_z >= 0x400 && pParts->Cdir_z < 0xc00;
    }
    if (pP_fly->Cdirspd < 10 && pParts->Cdir_z > 1014 && pParts->Cdir_z < 1034) {
      pP_fly->Cdiradd = pP_fly->Cdirspd = 0;
    }
    if (pP_fly->Cdirspd < 10 && pParts->Cdir_z > 3062 && pParts->Cdir_z < 3082) {
      pP_fly->Cdiradd = pP_fly->Cdirspd = 0;
    }
    Svec.vx = pP_fly->Spd;
    Svec.vz = 0;
    Rot_vector(pEm->Cdir_y + pP_fly->Dir_y, &Svec, &Svec);
    pParts->Workm.t[0] += Svec.vx;
    pParts->Workm.t[1] += pP_fly->Spd_y;
    pParts->Workm.t[2] += Svec.vz;
    RotMatrix((SVECTOR *)&pParts->Cdir_x, &pParts->Workm);
    pP_fly->Spd += pP_fly->Add;
  }
}

static void Em2b_parts_smoke(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  PARTS_FLY *pP_fly;
  SVECTOR Svec;
  ulong i;

  for (i = 0; i < 15; i++) {
    pP_fly = &Em2b_parts_fly[i];
    pParts = &pEm->pSin_parts_ptr[pP_fly->Parts_no];
    if (pP_fly->Smoke_flg) {
      Svec.vx = Svec.vy = Svec.vz = 0;
      Esp_call(ESP_BIT(4, 0xe, 0x2000), Rnd() << 4, &pParts->Workm, &Svec);
    }
  }
}

static void Color_chg(ENEMY_WORK *pEm, ulong Num, ulong r, ulong g, ulong b) {
  PARTS_W *pParts;

  pParts = pEm->pSin_parts_ptr;
  pParts[Num].Poly_rgb = (pParts[Num].Poly_rgb & 0xff000000) | (b << 16 | g << 8 | r);
}

static void Em2b_parts_fly_end(ENEMY_WORK *pEm, short X, short Z) {
  PARTS_W *pParts;
  PARTS_FLY *pP_fly;
  VECTOR Pos;
  ulong i;
  long Ox;
  long Oz;

  for (i = 0; i < 15; i++) {
    pP_fly = &Em2b_parts_fly[i];
    pParts = &pEm->pSin_parts_ptr[pP_fly->Parts_no];
    pParts->Workm.t[0] = X + (pParts->Workm.t[0] + 14547);
    pParts->Workm.t[2] = Z + (pParts->Workm.t[2] + 14636);
    Pos.vx = pParts->Workm.t[0];
    Pos.vy = 0;
    Pos.vz = pParts->Workm.t[2];
    if (Sca_ck_hit(&Pos, 0, 1 << pEm->nFloor, 0x400)) {
      pParts->Be_flg = 0;
    }
    Color_chg(pEm, pP_fly->Parts_no, 0x40, 0x40, 0x40);
  }
}

static ulong Em2b_att_ck2(ENEMY_WORK *pEm, ulong Parts_no, ushort Start, ushort End, ulong At_dis, ulong At_w) {
  PARTS_W *pParts;
  ulong Dis;
  long Dir0;
  long Dir1;
  long Dir3;
  short Old_x;
  short Old_z;
  SVECTOR Svec;
  ENEMY_WORK *pPl;

  pPl = PL;
  pParts = pEm->pSin_parts_ptr;
  Old_x = EM2B_FP(pEm)->Pold_x;
  Old_z = EM2B_FP(pEm)->Pold_z;
  EM2B_FP(pEm)->Pold_x = pParts[Parts_no].Workm.t[0];
  EM2B_FP(pEm)->Pold_z = pParts[Parts_no].Workm.t[2];
  if (pEm->Move_cnt < Start || pEm->Move_cnt > End) {
    return 0;
  }
  Dis = SquareRoot0((pEm->Pos_x - ((VECTOR *)pParts[Parts_no].Workm.t)->vx) *
                        (pEm->Pos_x - ((VECTOR *)pParts[Parts_no].Workm.t)->vx) +
                    (pEm->Pos_z - ((VECTOR *)pParts[Parts_no].Workm.t)->vz) *
                        (pEm->Pos_z - ((VECTOR *)pParts[Parts_no].Workm.t)->vz));
  Dis += SquareRoot0((pEm->Pos_x - Old_x) * (pEm->Pos_x - Old_x) + (pEm->Pos_z - Old_z) * (pEm->Pos_z - Old_z));
  Dis = At_w + Dis;
  Dis += 500;
  Dis >>= 1;
  Dir0 = Dir0;
  Parts_no = Parts_no;
  if (!pEm->Timer0 && pEm->L_pl < Dis) {
  Dir0 = Direction_ck(pEm->Pos_x, pEm->Pos_z, Old_x, Old_z);
  Dir1 = Direction_ck(pEm->Pos_x, pEm->Pos_z, pParts[Parts_no].Workm.t[0], pParts[Parts_no].Workm.t[2]);
  if (Dir0 > Dir1) {
    Dir3 = Dir0;
    Dir0 = Dir1;
    Dir1 = Dir3;
  }
  Dir1 = (Dir1 - Dir0) & 0xfff;
  if (Dir1 >= 0x800) {
    Dir0 = Dir1 + Dir0 - 0x1000;
    Dir1 = 0x1000 - Dir1;
  }
  Dir0 -= At_dis;
  Dir1 += At_dis * 2;
  Dir3 = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
  Dir3 = (Dir3 - Dir0) & 0xfff;
  if (Dir3 > 0 && Dir3 < Dir1) {
    Svec.vx = PL->Pos_x;
    Svec.vy = pParts[Parts_no].Workm.t[1];
    Svec.vz = PL->Pos_z;
    Esp_call(ESP_BIT(0, 0x6, 0x2800), (short)(long)pEm->Cdir_y, &GsIDMATRIX, &Svec);
    pEm->Timer0 = 1;
    return 1;
  }
  }
  return 0;
}

static long Get_dir_pl(ENEMY_WORK *pEm) {
  short Dir;
  ENEMY_WORK *pPl = PL;

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
  Dir = (Dir - pEm->Cdir_y) & 0xfff;
  if (Dir > 0x800) {
    Dir = Dir - 0x1000;
  }
  return Dir;
}

static void Foot_set(ENEMY_WORK *pEm, ulong Foot_no) {
  PARTS_W *pP_ptr;
  MATRIX M;

  pP_ptr = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &M);
  pP_ptr += Foot_no * 17 + 3;
  CompM(&M, (MATRIX *)pP_ptr[-2].M, &M);
  CompM(&M, (MATRIX *)pP_ptr[-1].M, &M);
  CompM(&M, (MATRIX *)pP_ptr->M, &M);
  pEm->Pos_x -= M.t[0] - pP_ptr->Workm.t[0];
  pEm->Pos_z -= M.t[2] - pP_ptr->Workm.t[2];
}

static void Em2b_add_dm(ulong Att) {
  long Ck;

  Ck = Pl_life_down(Att, 0);
  if (Ck & 2) {
    SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
  }
}

static void Breast_move(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr = pEm->pSin_parts_ptr + 5;

  switch (EM2B_FP(pEm)->Breast_Rno) {
    case 0:
      Time_80166650 = 0;
      EM2B_FP(pEm)->Breast_Rno++;
    case 1:
      SA_RATE(pP_ptr, 0) = Time_80166650 * (Time_80166650 * 0x800) / 100;
      Sa_parts_allmv(pEm, pP_ptr);
      Time_80166650++;
      if (Time_80166650 == 10) {
        EM2B_FP(pEm)->Breast_Rno++;
      }
      break;
    case 2:
      Time_80166650--;
      if (Time_80166650 == 0) {
        EM2B_FP(pEm)->Breast_Rno++;
      }
      SA_RATE(pP_ptr, 0) = 0x1000 - Time_80166650 * (Time_80166650 * 0x800) / 100;
      Sa_parts_allmv(pEm, pP_ptr);
      break;
    case 3:
      SA_RATE(pP_ptr, 0) = 0x1000 - Time_80166650 * (Time_80166650 * 0x800) / 100;
      Sa_parts_allmv(pEm, pP_ptr);
      Time_80166650++;
      if (Time_80166650 == 10) {
        EM2B_FP(pEm)->Breast_Rno++;
      }
      break;
    case 4:
      Time_80166650--;
      if (Time_80166650 == 0) {
        EM2B_FP(pEm)->Breast_Rno = 1;
      }
      SA_RATE(pP_ptr, 0) = Time_80166650 * (Time_80166650 * 0x800) / 100;
      Sa_parts_allmv(pEm, pP_ptr);
      break;
  }
}

static ulong S_rnd(uchar N, ulong *pBuf, ulong *pBuf2) {
  long Ck;

  if (*pBuf > 32 || --*pBuf == 0) {
    *pBuf = N;
    *pBuf2 = 0x80000000 >> Rnd() % N;
  }
  Ck = *pBuf2;
  *pBuf2 <<= 1;
  if (Ck < 0) {
    return 1;
  }
  return 0;
}

static void Set_esp_w(ENEMY_WORK *pEm, ulong Id, ulong Type, ulong Zoom, ulong Cdir_y, ulong Parts_no, SVECTOR *pSvec) {
  PARTS_W *pParts;
  SVECTOR Sv;

  DEBUG_PRINT("esp dir %d\n", (long)Cdir_y);
  pParts = pEm->pSin_parts_ptr;
  ApplyMatrixSV(&pParts[Parts_no].Workm, pSvec, &Sv);
  Sv.vx += pParts[Parts_no].Workm.t[0];
  Sv.vy += pParts[Parts_no].Workm.t[1];
  Sv.vz += pParts[Parts_no].Workm.t[2];
  Esp_call(ESP_BIT(Id, Type | (Id == 0 ? Blood_clut : 0), Zoom), Cdir_y, &GsIDMATRIX, &Sv);
}

static void Set_esp_s(ENEMY_WORK *pEm, ulong Id, ulong Type, ulong Zoom, ulong Cdir_y, ulong Parts_no, SVECTOR *pSvec) {
  PARTS_W *pParts;

  pParts = pEm->pSin_parts_ptr;
  Esp_call(ESP_BIT(Id, Type, Zoom), Cdir_y, &pParts[Parts_no].Workm, pSvec);
}

static DM_ESP Em2b_blood_tbl[36] = {
  {200, 600, 100, 0, 1},
  {100, 400, 0, 300, 2},
  {200, 600, 200, -100, 18},
  {200, 200, 0, 400, 19},
  {100, 700, 100, -100, 19},
  {100, 700, 100, -100, 2},
  {200, 0, 300, -200, 0},
  {200, 100, 0, 200, 18},
  {400, -200, 100, 0, 4},
  {500, -400, -100, 200, 4},
  {300, 600, 100, -400, 1},
  {300, 400, 200, 100, 18},
  {500, -100, 300, 0, 1},
  {100, 0, 100, -400, 7},
  {300, -200, 50, 400, 13},
  {300, -300, 150, -200, 4},
  {500, -200, -250, 300, 5},
  {200, 100, 0, -400, 6},
  {-200, 500, -150, 1901, 2},
  {-200, 100, 50, 2601, 2},
  {-200, 500, -200, 2000, 1},
  {-300, 300, 0, 1601, 18},
  {-200, 100, -100, 1601, 18},
  {-200, 600, 0, 2301, 19},
  {-300, 400, -300, 2001, 1},
  {-400, 100, -400, 1901, 0},
  {-300, -200, 200, 2501, 4},
  {-300, 100, -300, 1701, 5},
  {-200, 400, 100, -1499, 7},
  {-200, 500, -200, -2099, 13},
  {-200, 100, -100, -2299, 5},
  {-200, -100, 100, -1799, 5},
  {-300, -400, -400, -2399, 5},
  {-300, -400, 400, -1699, 5},
  {-200, -200, -100, -1999, 7},
  {-100, -200, -100, -2199, 13},
};

static void Dm_eff_blood(ENEMY_WORK *pEm, ulong No, ulong Id, ulong Type, ulong Zoom, ulong Atr) {
  DM_ESP *pEsp;
  ulong Ofs;
  ulong Mask;
  ulong i;

  Ofs = 0;
  Mask = 36;
  if (Atr & 2) {
    if (Cdir_ck(pEm, PL)) {
      Ofs += 18;
    }
    Mask = 18;
  }
  if (Atr & 1) {
    Ofs += (pEm->Damage_no % 3) * 6;
    Mask = 6;
  }
  while (No--) {
    i = Ofs + Rnd() % Mask;
    pEsp = &Em2b_blood_tbl[i];
    if (Atr & 4) {
      Set_esp_s(pEm, Id, Type, Zoom, pEm->Cdir_y + pEsp->Dir_y, pEsp->Parts, (SVECTOR *)pEsp);
    } else {
      Set_esp_w(pEm, Id, Type, Zoom, pEm->Cdir_y + pEsp->Dir_y, pEsp->Parts, (SVECTOR *)pEsp);
    }
  }
}

static void Dm_eff_0f(ENEMY_WORK *pEm) {
  switch (EM2B_FP(pEm)->Dm_eff_rtn) {
    case 0:
      Damage_no = pEm->Damage_no;
      Dm_eff_blood(pEm, 1, 0, 6, 0x2000, 3);
      EM2B_FP(pEm)->Dm_eff_func = Dm_eff_0f;
      EM2B_FP(pEm)->Dm_eff_rtn++;
      break;
    case 4:
    case 7:
    case 10:
      Damage_old = pEm->Damage_no;
      pEm->Damage_no = Damage_no;
      if (G.Key & KEY_FIRE) {
        Dm_eff_blood(pEm, 1, 0, 6, 0x1800, 3);
      }
      pEm->Damage_no = Damage_old;
      if (EM2B_FP(pEm)->Dm_eff_rtn == 10) {
        EM2B_FP(pEm)->Dm_eff_func = 0;
      }
    default:
      EM2B_FP(pEm)->Dm_eff_rtn++;
      break;
  }
}

static void Pl_dm_set(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;

  pPl = PL;
  pPl->pEnemy_ptr = pEm;
  SET_ROUTINE(pPl, RT_DAMAGE, 0, 0, 0);
  pPl->Routine_1 += Cdir_ck(pEm, pPl);
}

static void Pl_dm_set_push(ENEMY_WORK *pEm, short Old_x, short Old_z, ulong Parts_no) {
  ENEMY_WORK *pPl;
  PARTS_W *pParts;

  pParts = &pEm->pSin_parts_ptr[Parts_no];
  pPl = PL;
  SET_ROUTINE(pPl, RT_EM_DAMAGE, 1, 0, 0);
  if (Cdir_ck(pEm, pPl)) {
    Goto01(pPl, pEm->Cdir_y, 0x200);
    pPl->Routine_1++;
  } else {
    Goto01(pPl, pEm->Cdir_y - 0x800, 0x200);
  }
  pPl->pEnemy_ptr = pEm;
  pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
  pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
}

static DM_ESP2 Em2b_spark_tbl[24] = {
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {600, -500, -400, 0, 5, 0},
  {0, 0, 0, 0, 0, 2},
  {100, -200, 0, 0, 13, 0},
  {0, 0, 0, 0, 0, 2},
  {100, -300, 0, 0, 2, 0},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {-400, 0, -200, 0, 5, 0},
  {0, 0, 0, 0, 0, 2},
  {0, 500, 0, 0, 19, 0},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 300, 0, 6, 0},
  {0, 0, 0, 0, 0, 2},
  {-100, -100, -200, 0, 14, 0},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {300, -300, 200, 0, 4, 0},
  {0, 0, 0, 0, 0, 2},
  {-400, -200, 100, 0, 8, 0},
  {0, 0, 0, 0, 0, 2},
};

static void Dm_eff_spark(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  MATRIX *pMat;
  ulong Next;

  pParts = pEm->pSin_parts_ptr;
  switch (EM2B_FP(pEm)->Dm_eff_rtn) {
    case 0:
      pEsp2 = Em2b_spark_tbl;
      Spark_cnt = 0;
      EM2B_FP(pEm)->Dm_eff_func = Dm_eff_spark;
      EM2B_FP(pEm)->Dm_eff_rtn++;
      break;
    default:
      do {
        if (!(pEsp2->Next_flg & 2)) {
          pMat = &pParts[pEsp2->Parts].Workm;
          Esp_call(ESP_BIT(6, 0x0, (Rnd() << 1) + 0x1400), 0, pMat, (SVECTOR *)pEsp2);
        }
        if (pEsp2->Next_flg & 1) {
          Next = 1;
        } else {
          Next = 0;
        }
        pEsp2++;
        Spark_cnt++;
        if (Spark_cnt >= 24) {
          pEsp2 = Em2b_spark_tbl;
          Spark_cnt = 0;
        }
      } while (Next);
      if (EM2B_FP(pEm)->Dm_eff_rtn == 21) {
        EM2B_FP(pEm)->Dm_eff_func = 0;
      }
      EM2B_FP(pEm)->Dm_eff_rtn++;
      break;
  }
}

static DM_ESP Flame_tbl[14] = {
  {0, -100, 0, 12288, 5},
  {-350, -300, 0, 7297, 4},
  {390, -200, 400, 5097, 5},
  {300, -100, -70, 7197, 4},
  {100, 0, 0, 5545, 13},
  {600, -200, -250, 9661, 5},
  {-300, -200, -200, 7515, 5},
  {-300, -100, 330, 5346, 5},
  {-150, 300, 280, 5946, 6},
  {0, 300, -300, 5946, 12},
  {300, 600, 0, 6246, 13},
  {-70, 800, -200, 6346, 13},
  {0, 0, 0, 6137, 8},
  {-400, -300, 0, 6137, 8},
};

static void Set_flame(ENEMY_WORK *pEm) {
  ulong i;
  DM_ESP *pEsp;
  PARTS_W *pParts;

  pParts = pEm->pSin_parts_ptr;
  for (i = 0; i < 14; i++) {
    pEsp = &Flame_tbl[i];
    Esp_call2(ESP_BIT(5, 0x3, pEsp->Dir_y), pEm->Cdir_y << 16 | (i + 144), &pParts[pEsp->Parts].Workm,
              (SVECTOR *)pEsp);
  }
}

static void Em_explosion_set(ENEMY_WORK *pEm, ulong Parts_no) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[Parts_no];
  pP_ptr->Be_flg |= PARTS_BURST;
  BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y + 0x800;
  BOMB_FP(pP_ptr)->Cnt0 = 0x8000;
  BOMB_FP(pP_ptr)->V0_z = 0;
  BOMB_FP(pP_ptr)->V0_y = -10;
  BOMB_FP(pP_ptr)->G = 0;
  BOMB_FP(pP_ptr)->Gxz = 0;
  pP_ptr->Poly_rgb = 0x202038;
}

static void Pl_launcher_set(ENEMY_WORK *pEm, ulong Dis) {
  SVECTOR Svec;
  ENEMY_WORK *pPl = PL;

  Svec.vx = Dis;
  Svec.vy = 0;
  Svec.vz = 0;
  Rot_vector(pEm->Cdir_y, &Svec, &Svec);
  Svec.vx += pEm->Pos_x;
  Svec.vz += pEm->Pos_z;
  pPl->Pos_x = Svec.vx;
  pPl->Pos_z = Svec.vz;
  pPl->Cdir_y = Direction_ck(pPl->Pos_x, pPl->Pos_z, pEm->Pos_x, pEm->Pos_z) - 50;
}

static void Add_spdXZ(ENEMY_WORK *pEm, long Dir) {
  SVECTOR Sv;
  MATRIX M;

  Sv.vx = 0;
  Sv.vy = Dir;
  Sv.vz = 0;
  RotMatrix(&Sv, &M);
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv);
  pEm->Pos_x += Sv.vx;
  pEm->Pos_z += Sv.vz;
}

static void Set_flame_light(ENEMY_WORK *pEm) {
  LIGHT_CUT_DATA *pLight;

  pLight = &G.pRoom->pLight[G.Cut_no];
  if (G.Cbuf_id) {
    pLight->Col[2][0] = 200;
    pLight->Col[2][1] = 95;
    pLight->Col[2][2] = 0;
    pLight->L[2] = 10000;
  } else {
    pLight->Col[2][0] = 170;
    pLight->Col[2][1] = 70;
    pLight->Col[2][2] = 0;
    pLight->L[2] = 7000;
  }
  pLight->Mode[2] = 0;
  pLight->Pos[2][0] = pEm->Pos_x;
  pLight->Pos[2][1] = pEm->Pos_y - 4500;
  pLight->Pos[2][2] = pEm->Pos_z;
}

extern void (*Em2b_routine_0[4])();
extern void (*Em2b_mv_br[9])();
extern void (*Em2b_mv[9])();
extern void (*Em2b_damage[3])();
extern void (*Em2b_die[1])();
extern void (*Em2b_pldm_tbl[4])();

static void Em12b_Pldm(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

void Em12b(ENEMY_WORK *pEm) {
  short Dir;

  Root_ck(pEm, (VECTOR *)&PL->Pos_x, 0, 0);
  if (!(G.Stop_flg & STOP_ENEMY)) {
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    if (PL->Type == 0x11) {
      pEm->Damage_cnt |= DAMAGE_LOCK;
    } else {
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    }
    if ((EM2B_FP(pEm)->Attribute & EM2B_ATTR_SHOT_KILL) && (G.Status_flg & STAT_PL_SHOT) &&
        Tama_ck_i(PL->Type & PL_TYPE_WEAPON_MASK)) {
      G.Status_flg &= ~STAT_PL_SHOT;
      if (!(pEm->Type & TYPE_SCE)) {
        Dir = Direction_ck((short)PL->Pos_x, (short)PL->Pos_z, (short)pEm->Pos_x, (short)pEm->Pos_z);
        Dir = (Dir - PL->Cdir_y) & 0xfff;
        if (Dir > 0x800) {
          Dir = Dir - 0x1000;
        }
        if ((G.Key & KEY_FIRE) && __abs(Dir) < 300) {
          SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
          G.Key &= ~KEY_FIRE;
        }
      }
    }
    pEm->Sce_free3 = 0;
    (*Em2b_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    if (!(EM2B_FP(pEm)->Attribute & EM2B_ATTR_DYING)) {
      Breast_move(pEm);
    }
    if (EM2B_FP(pEm)->Sub_move_flg) {
      Set_flame_light(pEm);
    }
    Em_seq_sound(pEm);
    if (EM2B_FP(pEm)->Dm_eff_func) {
      EM2B_FP(pEm)->Dm_eff_func(pEm);
    }
    if (EM2B_FP(pEm)->At_eff_func) {
      EM2B_FP(pEm)->At_eff_func(pEm);
    }
    Oba_ck_em(pEm);
    Sca_ck_em(pEm, 0x400);
    if (pEm->Life < 20000) {
      pEm->Sce_free2 = 1;
    }
    if (pEm->Life < 10000) {
      pEm->Life = 10000;
    }
    if (EM2B_FP(pEm)->At_wait > 0) {
      EM2B_FP(pEm)->At_wait--;
    }
    EM2B_FP(pEm)->Escape_cnt++;
  }
}

static void Em2b_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;

  pParts = pEm->pSin_parts_ptr;
  G.pPldamage_Em[27] = (void (*)(ENEMY_WORK *, ulong *, ulong *))Em12b_Pldm;
  SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_INTRO, 0, 0);
  SET_MOTION(pEm, 0, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x1000);
  pEm->Be_flg |= BE_JTG_MASK;
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Neck_no = 5;
  if (G.System_flg & SYS_US) {
    if (G.System_flg & SYS_EASY) {
      pEm->Life = Em2b_life_us + 20000;
    } else {
      pEm->Life = Em2b_life_easy_us + 20000;
    }
  } else if (G.System_flg & SYS_EASY) {
    pEm->Life = Em2b_life + 20000;
  } else {
    pEm->Life = Em2b_life_easy + 20000;
  }
  EM2B_FP(pEm)->Attribute = EM2B_ATTR_SHOT_KILL;
  EM2B_FP(pEm)->Breast_Rno = 0;
  EM2B_FP(pEm)->Dm_eff_rtn = 0;
  EM2B_FP(pEm)->At_eff_rtn = 0;
  EM2B_FP(pEm)->Dm_eff_func = 0;
  EM2B_FP(pEm)->At_eff_func = 0;
  EM2B_FP(pEm)->At_wait = 0;
  EM2B_FP(pEm)->Escape_cnt = 0;
  EM2B_FP(pEm)->Sub_move_flg = 0;
  pEm->Sce_free0 = 0;
  pEm->Sce_free1 = 0;
  pEm->Sce_free2 = 0;
  pEm->Sce_free3 = 0;
  if (Hard_flg) {
    pEm->Life++;
  }
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -1800;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = pEm->Atd[0].W = 1000;
  pEm->Atd[0].At_h = 1800;
  pEm->Atd[0].At_d = pEm->Atd[0].D = 1000;
  pEm->Eff_at_r = 800;
  Set_flame(pEm);
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x2ee0226, 0, (VECTOR *)&pEm->Pos_x);
}

static void Em2b_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2b_mv_br[pEm->Routine_1])(pEm);
  (*Em2b_mv[pEm->Routine_1])(pEm, Kan, Seq);
  Mot_play_init(pEm, EM2B_FP(pEm)->Rno_bak);
  EM2B_FP(pEm)->Rno_bak = *(ulong *)&pEm->Routine_0;
}

static void Em2b_taiki_br(void) {
}

static void Em2b_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 10, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x1000);
      break;
  }
}

static void Em2b_walk_br(void) {
}

static void Em2b_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;
  short Check_dis;

  Dir = Get_dir_pl(pEm);
  if (pEm->L_pl > 2800) {
    pEm->Sce_free3 = 1;
  }
  if (PL->Life < 0) {
    SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_TURN_AWAY, 0, 0);
    return;
  }
  if (EM2B_FP(pEm)->Escape_cnt > 220 && __abs(Dir) < 300 && pEm->L_pl > 3500) {
    SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_DASH, 0, 0);
    EM2B_FP(pEm)->Escape_cnt = 0;
  } else if (PL->Life >= 0 && !EM2B_FP(pEm)->At_wait) {
    Check_dis = 2300;
    if ((Rnd() & 0x3f) == 1) {
      Check_dis = 2600;
    }
    if (PL->Life < 81) {
      Check_dis = 1900;
    }
    if (pEm->L_pl < Check_dis) {
      if (PL->Life <= 40) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_SWIPE, 0, 0);
      } else {
        if (__abs(Dir) >= 400) {
          goto Far;
        }
        if (Dir > EM2B_FP(pEm)->Old_dir && (Rnd() & 3) < 3) {
          SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_SWIPE, 0, 0);
        } else if (Dir < 140 && (Rnd() & 3) < 3) {
          SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_SLASH, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_SWIPE, 0, 0);
        }
      }
    } else {
    Far:
      Check_dis = 6500;
      if ((Rnd() & 0x3f) == 23) {
        Check_dis = 5500;
      }
      if (pEm->L_pl > Check_dis && pEm->L_pl < 7500 && __abs(Dir) < 300 && !EM2B_FP(pEm)->At_wait) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_DASH, 0, 0);
      } else {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x20);
      }
    }
  }
  switch (pEm->Routine_2) {
    case 0:
      Mot_play_sp(pEm, 1, 15, 0);
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x20);
      break;
  }
  EM2B_FP(pEm)->Old_dir = Dir;
}

static void Em2a_att_t_br(void) {
}

static void Em2a_att_t(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Svec = {100, 0, 200};
  VECTOR Vec;
  short Dir;

  Dir = Get_dir_pl(pEm);
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Move_cnt = 0;
      pEm->Routine_2++;
    case 1:
      if (Em2b_att_ck2(pEm, 10, 14, 19, 200, PL->Atd[0].At_w)) {
        Rumble_pulse(8, 0);
        Rumble_ramp(13, 200, 40, 2);
        Pl_dm_set(pEm);
        Snd_se_enem(5, pEm);
        EM2B_FP(pEm)->At_wait = 30;
        if (!(EM2B_FP(pEm)->Attribute & EM2B_ATTR_PL_KILLED)) {
          EM2B_FP(pEm)->Escape_cnt = 0;
          if (Hard_flg) {
            Em2b_add_dm(30);
          } else {
            Em2b_add_dm(15);
          }
        }
      }
      pEm->Routine_2 += Mot_play_sp(pEm, 2, 15, 0);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x10);
      if (EM2B_FP(pEm)->Attribute & EM2B_ATTR_PL_KILLED) {
        G.Stop_flg |= STOP_PAD;
        if (pEm->Timer0 && Dir < 300 && Dir > -150 && pEm->L_pl < 1800) {
          Goto00(PL, pEm->Pos_x, pEm->Pos_z, 0x80);
          Rot_vector(pEm->Cdir_y, &Svec, &Svec);
          Vec.vx = pEm->Pos_x + Svec.vx;
          Vec.vz = pEm->Pos_z + Svec.vz;
          Approach((VECTOR *)&PL->Pos_x, &Vec, 150);
        }
      }
      if (pEm->Move_cnt == 20 && pEm->Timer0 && PL->Life >= 0 && Dir < 300 && Dir > -150 && pEm->L_pl < 1800) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_IMPALE, 0, 0);
      }
      if (pEm->Move_cnt == 20 && (EM2B_FP(pEm)->Attribute & EM2B_ATTR_PL_KILLED)) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_IMPALE, 0, 0);
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      break;
  }
}

static void Em2a_att_w_br(void) {
}

static void Em2a_att_w(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Tmp;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Move_cnt = 0;
      pEm->Routine_2++;
    case 1:
      EM2B_FP(pEm)->Pold_x = L_old_x;
      EM2B_FP(pEm)->Pold_z = L_old_z;
      Tmp = Em2b_att_ck2(pEm, 10, 15, 19, 170, PL->Atd[0].At_w * 3);
      Tmp_x = EM2B_FP(pEm)->Pold_x;
      Tmp_z = EM2B_FP(pEm)->Pold_z;
      EM2B_FP(pEm)->Pold_x = R_old_x;
      EM2B_FP(pEm)->Pold_z = R_old_z;
      Tmp |= Em2b_att_ck2(pEm, 16, 15, 19, 170, PL->Atd[0].At_w * 3) << 1;
      if (Tmp) {
        Rumble_pulse(5, 0);
        Rumble_ramp(18, 200, 40, 1);
        if (Hard_flg) {
          Em2b_add_dm(30);
        } else {
          Em2b_add_dm(15);
        }
        Snd_se_enem(5, pEm);
        EM2B_FP(pEm)->Escape_cnt = 0;
        EM2B_FP(pEm)->At_wait = 48;
        if (PL->Life < 0) {
          EM2B_FP(pEm)->Attribute |= EM2B_ATTR_PL_KILLED;
          G.System_flg |= SYS_PL_DEAD;
          G.System_flg |= SYS_EM_KILL;
          SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_KILL, 0, 0);
          G.Stop_flg |= STOP_PAD;
          Pl_dm_set(pEm);
        } else if (Tmp & 1) {
          Pl_dm_set_push(pEm, L_old_x, L_old_z, 10);
        } else {
          Pl_dm_set_push(pEm, R_old_x, R_old_z, 16);
        }
      }
      L_old_x = Tmp_x;
      L_old_z = Tmp_z;
      R_old_x = EM2B_FP(pEm)->Pold_x;
      R_old_z = EM2B_FP(pEm)->Pold_z;
      if (PL->Life > 80 && pEm->Move_cnt > 9 && pEm->Move_cnt < 13 && pEm->L_pl > 2900) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      } else if (pEm->Move_cnt == 30 && !pEm->Timer0) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x20);
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      } else {
        pEm->Routine_2 += Mot_play_sp(pEm, 4, 15, 0);
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 8);
      }
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      break;
  }
}

static void Em2b_dash_br(void) {
}

static void Em2b_dash(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Svec;

  switch (pEm->Routine_2) {
    case 0:
      EM2B_FP(pEm)->Attribute |= EM2B_ATTR_DASHING;
      pEm->Timer0 = 0;
      pEm->Move_cnt = 0;
      pEm->Routine_2++;
    case 1:
      if (pEm->Move_cnt < 27 && Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 700)) {
        EM2B_FP(pEm)->Attribute &= ~EM2B_ATTR_DASHING;
        pEm->Move_cnt = 27;
        pEm->Hokan_flg = 0;
        Spd_get(pEm, Kan, Seq, 0);
      }
      if (pEm->Move_cnt > 21 && pEm->Move_cnt < 26) {
        Svec.vx = 0;
        Svec.vy = 0;
        Svec.vz = 0;
        Set_esp_w(pEm, 1, 6, 0x800, pEm->Cdir_y, 9, &Svec);
        Set_esp_w(pEm, 1, 6, 0x800, pEm->Cdir_y, 10, &Svec);
        Set_esp_w(pEm, 1, 6, 0x800, pEm->Cdir_y, 11, &Svec);
      }
      if (Mot_play_sp(pEm, 8, 15, 0)) {
        EM2B_FP(pEm)->Attribute &= ~EM2B_ATTR_DASHING;
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      }
      if (Em2b_att_ck2(pEm, 10, 27, 33, 400, PL->Atd[0].At_w * 2)) {
        Pl_dm_set_push(pEm, EM2B_FP(pEm)->Pold_x, EM2B_FP(pEm)->Pold_z, 10);
        Snd_se_enem(5, pEm);
        EM2B_FP(pEm)->Escape_cnt = 0;
        Rumble_pulse(4, 0);
        Rumble_ramp(18, 220, 40, 1);
        if (Hard_flg) {
          Em2b_add_dm(35);
        } else {
          Em2b_add_dm(15);
        }
      }
      if (pEm->Move_cnt < 20) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x40);
      } else {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x10);
      }
      break;
  }
}

static void Em2a_att_t2_br(void) {
}

static void Em2a_att_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts = pEm->pSin_parts_ptr;
  ENEMY_WORK *pPl = PL;
  SVECTOR Svec = {900, 0, -180};
  ulong Dis;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      Rot_vector(pEm->Cdir_y, &Svec, &Svec);
      Vec.vx = pEm->Pos_x + Svec.vx;
      Vec.vz = pEm->Pos_z + Svec.vz;
      pEm->Routine_2++;
    case 1:
      if (Em2b_att_ck2(pEm, 10, 6, 10, 200, pPl->Atd[0].At_w)) {
        Pl_dm_set(pEm);
        Rumble_pulse(3, 0);
        Rumble_ramp(12, 180, 40, 0);
        Snd_se_enem(5, pEm);
        if (Hard_flg) {
          if (!(EM2B_FP(pEm)->Attribute & EM2B_ATTR_PL_KILLED)) {
            Em2b_add_dm(20);
          }
        } else if (!(EM2B_FP(pEm)->Attribute & EM2B_ATTR_PL_KILLED)) {
          Em2b_add_dm(10);
        }
      }
      if (pEm->Move_cnt == 15 && !(EM2B_FP(pEm)->Attribute & EM2B_ATTR_PL_KILLED)) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
        EM2B_FP(pEm)->At_wait = 30;
      }
      Mot_play_sp(pEm, 9, 3, 0);
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 0x20);
      if (EM2B_FP(pEm)->Attribute & EM2B_ATTR_PL_KILLED) {
        Approach((VECTOR *)&pPl->Pos_x, &Vec, 200);
      }
      Dis = SquareRoot0((pEm->Pos_x - Vec.vx) * (pEm->Pos_x - Vec.vx) + (pEm->Pos_z - Vec.vz) * (pEm->Pos_z - Vec.vz));
      if (pEm->Move_cnt == 41 && (EM2B_FP(pEm)->Attribute & EM2B_ATTR_PL_KILLED)) {
        pEm->Move_cnt = 10;
        pEm->Routine_2++;
      }
      break;
    case 2:
      if (pEm->Move_cnt == 11) {
        Rumble_pulse(6, 2);
        Rumble_ramp(30, 240, 120, 1);
        Rumble_set(50, 120, 30);
        Rumble_ramp(20, 255, 100, 0x60);
        Rumble_ramp(17, 180, 50, 0x74);
        SET_ROUTINE(pPl, RT_EM_DAMAGE, 0, 0, 0);
        pPl->pEnemy_ptr = pEm;
        pPl->Cdir_y = pEm->Cdir_y + 0x800;
        pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        Set_base_pos(pPl, Kan, Seq, 0);
        Color_chg(pEm, 8, 0xd0, 80, 80);
        Color_chg(pEm, 9, 0xd0, 80, 80);
        Color_chg(pEm, 10, 0xd0, 80, 80);
        Color_chg(pEm, 11, 0xd0, 80, 80);
      }
      pEm->Move_no = 3;
      if (Mot_play(pEm, 3, 3, 0)) {
        if (EM2B_FP(pEm)->Attribute & EM2B_ATTR_PL_KILLED) {
          SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_TURN_AWAY, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
        }
      }
      if (pEm->Move_cnt > 11) {
        Null_pos_set(pEm, Kan, Seq, 0);
      } else {
        Foot_set(pEm, 0);
      }
      break;
  }
}

static void Em2a_where_br(void) {
}

static void Em2a_where(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;

  Dir = Direction_ck((short)PL->Pos_x, (short)PL->Pos_z, (short)pEm->Pos_x, (short)pEm->Pos_z);
  switch (pEm->Routine_2) {
    case 0:
      if (G.Cbuf_id) {
        Mot_play_sp(pEm, 1, 3, 0);
      }
      Goto01(pEm, Dir, 8);
      break;
  }
}

static void Em2a_critical_br(void) {
}

static void Em2a_critical(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Svec = {2000, 0, 0};
  VECTOR Vec;

  Rot_vector(pEm->Cdir_y, &Svec, &Svec);
  Vec.vx = pEm->Pos_x + Svec.vx;
  Vec.vz = pEm->Pos_z + Svec.vz;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      pEm->Be_flg |= BE_NO_SCA | BE_NO_OBA;
      PL->Be_flg |= BE_NO_SCA | BE_NO_OBA;
      pEm->Routine_2++;
    case 1:
      if (++pEm->Timer0 == 7) {
        pEm->Timer0 = 0;
        pEm->Routine_2++;
      }
      if (pEm->Timer1 == 0) {
        pEm->Timer1 = Approach((VECTOR *)&PL->Pos_x, &Vec, 400);
      }
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x100);
      Goto00(PL, pEm->Pos_x, pEm->Pos_z, 0x100);
      pEm->Move_cnt = 0;
      Mot_play(pEm, 2, 15, 0);
      break;
    case 2:
      if (++pEm->Timer0 == 15) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_SLASH, 0, 0);
      }
      pEm->Move_cnt = 0;
      Mot_play(pEm, 2, 15, 0);
      break;
  }
}

static void Em2a_opening_br(void) {
}

static void Em2a_opening(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Move_cnt = 0;
      pEm->Type |= TYPE_SCE;
      Mot_play_sp(pEm, 10, 0, 0);
      pEm->Routine_2++;
      pEm->Timer0 = 0;
    case 1:
      if (pEm->Sce_free0 == 1) {
        pEm->Type &= ~TYPE_SCE;
        pEm->Routine_2++;
        pEm->Move_cnt = 1;
        EM2B_FP(pEm)->Sub_move_flg = 1;
      }
      break;
    case 2:
      pEm->Move_no = 10;
      if (pEm->Move_cnt < 16) {
        Mot_play_sp(pEm, 10, 0, 0);
      } else if (pEm->Sce_free0 == 2) {
        pEm->Routine_2++;
      }
      break;
    case 3:
      pEm->Move_no = 10;
      pEm->Routine_2 += Mot_play_sp(pEm, 10, 0, 0);
      if (pEm->Sce_free0 == 3) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      }
      break;
    case 4:
      if (++pEm->Timer0 > 5) {
        pEm->Routine_2++;
      }
      if (pEm->Sce_free0 == 3) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      }
      break;
    case 5:
      Mot_play(pEm, 10, 3, 1);
      if (pEm->Sce_free0 == 3) {
        SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      }
      break;
  }
}

static void Em2b_damage_ck(ENEMY_WORK *pEm) {
  ulong Rnd_adv;

  Rnd_adv = 0;
  EM2B_FP(pEm)->Escape_cnt = 0;
  EM2B_FP(pEm)->Dm_eff_rtn = 0;
  switch (EM2B_FP(pEm)->Dm_wep) {
    case 2:
    case 3:
    case 4:
      Dm_eff_blood(pEm, 1, 0, 6, 0x2000, 3);
      Rnd_adv = 1;
      break;
    case 5:
      Dm_eff_blood(pEm, 1, 0, 6, 0x2000, 3);
      break;
    case 6:
      Dm_eff_blood(pEm, 1, 0, 6, 0x2000, 3);
      break;
    case 7:
      Dm_eff_blood(pEm, 4, 0, 6, 0x2400, 3);
      Dm_eff_blood(pEm, 2, 0, 6, 0x2300, 2);
      Rnd_adv = 2;
      break;
    case 8:
      Dm_eff_blood(pEm, 4, 0, 6, 0x2600, 3);
      Dm_eff_blood(pEm, 4, 0, 6, 0x2500, 2);
      Rnd_adv = 2;
      break;
    case 9:
      Dm_eff_blood(pEm, 3, 4, 6, 0x1100, 7);
      Rnd_adv = 2;
      break;
    case 10:
      Dm_eff_blood(pEm, 5, 4, 6, 0x1100, 7);
      pEm->Damage_no = 0;
      Rnd_adv = 1;
      break;
    case 11:
      Dm_eff_blood(pEm, 3, 4, 9, 0x1100, 7);
      Rnd_adv = 2;
      break;
    case 12:
      Rnd_adv = 1;
      break;
    case 13:
      Dm_eff_blood(pEm, 1, 0, 6, 0x2000, 3);
      break;
    case 14:
      Dm_eff_spark(pEm);
      Rnd_adv = 2;
      break;
    case 15:
      Dm_eff_0f(pEm);
      Rnd_adv = 1;
      break;
    case 16:
      pEm->Damage_no = 0;
      break;
    case 18:
      Dm_eff_0f(pEm);
      break;
    case 1:
    case 17:
    case 19:
      break;
  }
  if (EM2B_FP(pEm)->Attribute & EM2B_ATTR_DASHING) {
    pEm->Damage_no = 0;
    return;
  }
  switch (Rnd_adv) {
    case 0:
      if (S_rnd(4, &Buf0, &Buf1)) {
        if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
          pEm->Damage_no = 2;
        } else {
          pEm->Damage_no = 1;
        }
        return;
      }
      break;
    case 2:
      if (S_rnd(3, &Buf2, &Buf3)) {
        if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
          pEm->Damage_no = 2;
        } else {
          pEm->Damage_no = 1;
        }
        return;
      }
      break;
    case 1:
      break;
  }
  pEm->Damage_no = 0;
}

static void Em2b_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 != 0xff) {
    EM2B_FP(pEm)->Dm_wep = pEm->Routine_1;
    pEm->Routine_1 = 0xff;
    Em2b_damage_ck(pEm);
  }
  (*Em2b_damage[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em2b_dm_no(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
  if (pEm->Routine_0 == RT_MOVE) {
    (*Em2b_mv[pEm->Routine_1])(pEm, Kan, Seq);
  } else {
    SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
  }
}

static void Em2b_dm_f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Timer0 = Rnd() & 1;
    case 1:
      pEm->Routine_3 += Mot_play_sp(pEm, pEm->Timer0 + 6, 3, 0);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 8);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      break;
  }
}

static void Em2b_dm_b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 += Mot_play_sp(pEm, 5, 15, 0);
      break;
    case 1:
      SET_ROUTINE(pEm, RT_MOVE, EM2B_MV_WALK, 0, 0);
      break;
  }
}

static void Em2b_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2b_die[0])(pEm, Kan, Seq);
}

static void Em2b_dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Rstart;
  PARTS_W *pEm_Parts;
  PARTS_W *pParts;

  pParts = PL->pSin_parts_ptr;
  pEm_Parts = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Be_flg |= BE_NO_SCA | BE_NO_OBA;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      EM2B_FP(pEm)->Bak_x = pEm->Pos_x;
      EM2B_FP(pEm)->Bak_z = pEm->Pos_z;
      pEm->Pos_x = -14547;
      pEm->Pos_z = -14636;
      pEm->Cdir_y = 0x598;
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      EM2B_FP(pEm)->Attribute |= EM2B_ATTR_DYING;
      SET_MOTION(pEm, 5, 10, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x1000);
      G.Stop_flg |= STOP_PLAYER;
      G.Stop_flg |= STOP_PAD;
      G.Status_flg |= STAT_EVENT;
      Bak_pos_x = PL->Pos_x;
      Bak_pos_z = PL->Pos_z;
      Bak_dir_y = PL->Cdir_y;
      Bak_cut_no = G.Cut_no;
      PL->Pos_x = -19025;
      PL->Pos_y = 200;
      PL->Pos_z = -20861;
      PL->Cdir_y = 0x1151;
      G.Status_flg |= STAT_CUT_LOCK;
      Cut_change(11);
      Main.Bg_chg_flg = 1;
      pEm->Sce_free1 = 1;
      pEm->Timer0 = 0;
      pEm->Routine_2++;
    case 1:
      if (pEm->Timer1) {
        G.Key |= KEY_AIM;
      } else {
        G.Key |= KEY_FIRE | KEY_AIM;
        pEm->Timer2 = 1;
      }
      if (pEm->Timer2 == 8) {
        Esp_kill(2, 13, 0);
      }
      if (pEm->Timer2 > 0) {
        pEm->Timer2++;
      }
      if (pEm->Sce_free1 == 2) {
        pEm->Timer1 = 1;
        G.Stop_flg &= ~STOP_PLAYER;
      }
      if (pEm->Sce_free1 != 3) {
        break;
      }
      G.Stop_flg |= STOP_PLAYER;
      Cut_change(8);
      Main.Bg_chg_flg = 1;
      PL->Be_flg |= BE_NO_DRAW | BE_NO_SHADOW;
      Pl_launcher_set(pEm, 10000);
      pEm->Timer0 = 0;
      pEm->Routine_2++;
    case 2:
      Rstart.vx = 600;
      Rstart.vz = 400;
      Rstart.vy = 0;
      if (pEm->Timer0 == 1) {
        Esp_call2(ESP_BIT(2, 0xd, 0x1000), 0x80, &pParts[11].Workm, &Rstart);
        Snd_se_stad(SE_BIT(1, 0, 1), &PL->Pos_x);
      }
      if (pEm->Timer0 == 15) {
        G.Stop_flg |= STOP_ESP;
      }
      if (++pEm->Timer0 == 40) {
        pEm->Routine_2++;
      }
      break;
    case 3:
      G.Stop_flg &= ~STOP_ESP;
      Esp_kill(3, 10, 0);
      Esp_kill2(0x80);
      Cut_change(9);
      Main.Bg_chg_flg = 1;
      Pl_launcher_set(pEm, 5000);
      pEm->Timer0 = 0;
      pEm->Routine_2++;
    case 4:
      Rstart.vx = 600;
      Rstart.vz = 400;
      Rstart.vy = 0;
      if (pEm->Timer0 == 1) {
        Esp_call2(ESP_BIT(2, 0xd, 0x1000), 0x81, &pParts[11].Workm, &Rstart);
        Snd_se_stad(SE_BIT(1, 0, 1), &PL->Pos_x);
      }
      if (pEm->Timer0 == 7) {
        G.Stop_flg |= STOP_ESP;
      }
      if (++pEm->Timer0 == 32) {
        pEm->Routine_2++;
      }
      break;
    case 5:
      G.Stop_flg &= ~STOP_ESP;
      Esp_kill(3, 10, 0);
      Esp_kill2(0x81);
      Cut_change(10);
      Main.Bg_chg_flg = 1;
      Pl_launcher_set(pEm, 3000);
      pEm->Timer0 = 0;
      pEm->Routine_2++;
    case 6:
      Rstart.vx = 600;
      Rstart.vz = 400;
      Rstart.vy = 0;
      if (pEm->Timer0 == 1) {
        Esp_call2(ESP_BIT(39, 0xa, 0x1000), 0x82, &pParts[11].Workm, &Rstart);
        Snd_se_stad(SE_BIT(1, 0, 1), &PL->Pos_x);
      }
      if (++pEm->Timer0 == 10) {
        pEm->Routine_2++;
        Esp_kill2(0x82);
        Rumble_pulse(6, 3);
        Rumble_ramp(60, 250, 0, 0);
      }
      break;
    case 7:
      Esp_kill2(0x82);
      Main.Vloop = 5;
      G.Status_flg |= STAT_QUAKE2;
      pEm->Be_flg |= BE_NO_SHADOW;
      Rstart.vx = pEm->Pos_x;
      Rstart.vy = -1800;
      Rstart.vz = pEm->Pos_z;
      Esp_call(ESP_BIT(3, 0x1f, 0x5000), 0, &GsIDMATRIX, &Rstart);
      Snd_se_stad(SE_BIT(1, 10, 1), &pEm->Pos_x);
      Snd_se_stad(SE_BIT(2, 15, 1), &pEm->Pos_x);
      Bak_random = G.Random;
      Esp_kill2(0x90);
      Esp_kill2(0x91);
      Esp_kill2(0x92);
      Esp_kill2(0x93);
      Esp_kill2(0x94);
      Esp_kill2(0x95);
      Esp_kill2(0x96);
      Esp_kill2(0x97);
      Esp_kill2(0x98);
      Esp_kill2(0x99);
      Esp_kill2(0x9a);
      Esp_kill2(0x9b);
      Esp_kill2(0x9c);
      Esp_kill2(0x9d);
      Esp_kill2(0x9e);
      Xa_play(0, 3);
      G.Status_flg |= STAT_XA_PLAY;
      Em2b_parts_fly_init(pEm);
      Em_explosion_set(pEm, 0);
      Em_explosion_set(pEm, 3);
      Em_explosion_set(pEm, 5);
      Em_explosion_set(pEm, 7);
      Em_explosion_set(pEm, 13);
      Em_explosion_set(pEm, 20);
      pEm->Timer0 = 0;
      pEm->Type |= TYPE_SCE;
      pEm->Routine_2++;
    case 8:
      Em2b_parts_fly_move(pEm);
      if (pEm->Timer0++ < 14) {
        Rstart.vx = pEm->Pos_x + (char)Rnd() * 20;
        Rstart.vy = (char)Rnd() * 20 - 2500;
        Rstart.vz = pEm->Pos_z + (char)Rnd() * 20;
        Esp_call(ESP_BIT(3, 0x1f, 0x5000), 0, &GsIDMATRIX, &Rstart);
      }
      if (pEm->Timer0 == 16) {
        G.Status_flg &= ~STAT_QUAKE2;
        pEm_Parts[0].Be_flg = 0;
        pEm_Parts[3].Be_flg = 0;
        pEm_Parts[5].Be_flg = 0;
        pEm_Parts[7].Be_flg = 0;
        pEm_Parts[13].Be_flg = 0;
        pEm_Parts[20].Be_flg = 0;
        Em2b_parts_smoke(pEm);
      }
      if (pEm->Timer0 >= 80) {
        Em_dead_flg_on(pEm);
        PL->Pos_x = Bak_pos_x;
        PL->Pos_y = 0;
        PL->Pos_z = Bak_pos_z;
        PL->Cdir_y = Bak_dir_y;
        pEm->Routine_2++;
        EM2B_FP(pEm)->Sub_move_flg = 0;
      }
      break;
    case 9:
      if (pEm->Sce_free1 == 4) {
        Main.Vloop = 2;
        Em2b_parts_fly_end(pEm, EM2B_FP(pEm)->Bak_x, EM2B_FP(pEm)->Bak_z);
        pEm->Pos_x = EM2B_FP(pEm)->Bak_x;
        pEm->Pos_z = EM2B_FP(pEm)->Bak_z;
        Cut_change(Bak_cut_no);
        G.Stop_flg &= ~STOP_PLAYER;
        G.Stop_flg &= ~STOP_PAD;
        PL->Be_flg &= ~(BE_NO_DRAW | BE_NO_SHADOW);
        Main.Bg_chg_flg = 1;
        pEm->Routine_2++;
      }
      break;
  }
}

static void Em12b_Pldm(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2b_pldm_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em2b_pl_die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Svec;
  PARTS_W *pParts;

  pParts = pEm->pSin_parts_ptr;
  Svec.vy = -300;
  Svec.vz = 0;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      Svec.vx = 250;
      Esp_call(ESP_BIT(0, 0x6, 0x2300), 0, &pParts->Workm, &Svec);
      Esp_call(ESP_BIT(0, 0x6, 0x2300), 0, &pParts->Workm, &Svec);
      Svec.vx = 250;
      Esp_call(ESP_BIT(0, 0x6, 0x2300), 0x800, &pParts->Workm, &Svec);
      Esp_call(ESP_BIT(0, 0x6, 0x2300), 0x800, &pParts->Workm, &Svec);
      pEm->Routine_2++;
    case 1:
      SET_MOTION(pEm, 0, 0, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x1000);
      pEm->Cdir_y += 0x800;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= 0x800;
      pEm->Routine_2++;
      break;
    case 2:
      (uchar)Joint_move(pEm, Kan, Seq, 0x1000);
      if (pEm->Move_cnt == 108) {
        pEm->Routine_2++;
      }
      pEm->Timer1++;
      if (pEm->Timer1 == 2) {
        if (pEm->Timer0) {
          Svec.vx = 250;
        } else {
          Svec.vx = -250;
        }
        pEm->Timer0 ^= 1;
        pEm->Timer1 = 0;
      }
      if (pEm->Move_cnt < 80) {
        Esp_call(ESP_BIT(0, 0x3, 0x2000), 0, &pParts->Workm, &Svec);
        Esp_call(ESP_BIT(0, 0x6, 0x2000), 0, &pParts->Workm, &Svec);
      }
      pEm->Cdir_y += 0x800;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= 0x800;
      break;
    case 3:
      break;
  }
}

static void Em2b_pl_dm_f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Tmp;
  short Dir;
  ENEMY_WORK *pEnemy;
  SVECTOR Sv;

  pEnemy = pEm->pEnemy_ptr;
  Dir = pEnemy->Cdir_y;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 3, 0, 3, 0);
      Snd_se_stad(SE_BIT(4, 1, 1), &pEm->Pos_x);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 5;
      pEm->Timer1 = 0;
      pEm->Timer2 = 1;
      pEm->Spd_x = 700;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
    case 1:
      Add_spdXZ(pEm, Dir);
      if (!pEm->Timer1) {
        pEm->Timer1 = (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
        if (!pEm->Timer1) {
          pEm->Timer1 = (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
        }
      }
      if (--pEm->Timer0 == 0) {
        pEm->Routine_2++;
      }
      pEm->Spd_x -= 100;
      if (pEm->Sca_info & 1) {
        pEm->Routine_2 = 5;
        pEm->Timer2 = 0;
      }
      break;
    case 2:
      SET_MOTION(pEm, 4, 0, 3, 0);
      pEm->Timer0 = 0;
      pEm->Timer2 = 0;
      Snd_se_stad(SE_BIT(2, 42, 1), &pEm->Pos_x);
      pEm->Routine_2 = 3;
    case 3:
      Add_spdXZ(pEm, Dir);
      Tmp = (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
      Tmp += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
      pEm->Routine_2 += Tmp;
      Sv.vx = Sv.vz = 0;
      Sv.vy = 100;
      pEm->Timer0++;
      if (pEm->Timer0 > 5 && pEm->Timer0 < 14) {
        Set_esp_w(pEm, 4, 0x55, 0x448, 0, 4, &Sv);
        Set_esp_w(pEm, 4, 0x55, 0x448, 0, 7, &Sv);
      }
      pEm->Spd_x -= 10;
      if (pEm->Spd_x < 0) {
        pEm->Spd_x = 0;
      }
      break;
    case 4:
      SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
      break;
    case 5:
      SET_MOTION(pEm, 1, 0, 3, 0);
      pEm->Routine_2++;
      Snd_se_stad(SE_BIT(4, 2, 1), &pEm->Pos_x);
      Snd_se_stad(SE_BIT(2, 41, 1), &pEm->Pos_x);
    case 6:
      Tmp = (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
      Tmp += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
      if (Tmp) {
        pEm->Routine_2++;
      }
      break;
    case 7:
      SET_MOTION(pEm, 5, 0, 3, 0);
      pEm->Routine_2++;
      pEm->Timer0 = 0;
    case 8:
      (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x10000 | 0x400);
      pEm->Timer0 -= Gacha_ch() * 5 + 1;
      if (pEm->Timer0 < 0) {
        pEm->Routine_2 = 9;
      }
      break;
    case 9:
      SET_MOTION(pEm, 2, 0, 3, 0);
      pEm->Routine_2++;
      pEm->Damage_cnt = 0;
    case 10:
      Tmp = (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
      if (Tmp) {
        pEm->Routine_2 = 11;
        SET_MOTION(pEm, 6, 0, 3, 0);
      }
      break;
    case 11:
      Tmp = (uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10000 | 0x400);
      if (!Tmp) {
        Tmp = (uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10000 | 0x400);
      }
      if (Tmp) {
        pEm->Routine_2 = 4;
      }
      break;
  }
  if (pEm->Timer2) {
    Goto00(pEm, pEnemy->Pos_x, pEnemy->Pos_z, 0x20);
  }
}

static void Em2b_pl_dm_b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Tmp;
  short Dir;
  ENEMY_WORK *pEnemy;

  pEnemy = pEm->pEnemy_ptr;
  Dir = pEnemy->Cdir_y;
  switch (pEm->Routine_2) {
    case 0:
      Snd_se_stad(SE_BIT(4, 2, 1), &pEm->Pos_x);
      SET_MOTION(pEm, 6, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Timer1 = 10;
      pEm->Timer2 = 1;
      pEm->Spd_x = 300;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
    case 1:
      Add_spdXZ(pEm, Dir);
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
      if (--pEm->Timer1 > 0) {
        pEm->Spd_x -= 15;
      } else {
        pEm->Spd_x -= 25;
      }
      if (pEm->Spd_x < 0) {
        pEm->Spd_x = 0;
      }
      break;
    case 2:
      SET_MOTION(pEm, 2, 0, 3, 0);
      pEm->Routine_2++;
      pEm->Timer2 = 0;
      pEm->Damage_cnt = 0;
    case 3:
      Tmp = (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
      Tmp += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
      if (Tmp) {
        pEm->Routine_2++;
        SET_MOTION(pEm, 6, 0, 3, 0);
      }
      break;
    case 4:
      Tmp = (uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10000 | 0x400);
      if (!Tmp) {
        Tmp = (uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10000 | 0x400);
      }
      if (Tmp) {
        SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
        pEm->Damage_cnt = 0;
        pEm->Neck_flg &= ~NECK_FORWARD;
      }
      break;
  }
  if (pEm->Timer2) {
    Goto01(pEm, Dir, 0x20);
  }
}

void (*Em2b_routine_0[4])() = {
  Em2b_Init, Em2b_Move, Em2b_Damage, Em2b_Die,
};

void (*Em2b_mv_br[9])() = {
  Em2b_taiki_br, Em2b_walk_br, Em2a_att_t_br, Em2a_att_w_br, Em2b_dash_br, Em2a_att_t2_br,
  Em2a_where_br, Em2a_critical_br, Em2a_opening_br,
};

void (*Em2b_mv[9])() = {
  Em2b_taiki, Em2b_walk, Em2a_att_t, Em2a_att_w, Em2b_dash, Em2a_att_t2, Em2a_where, Em2a_critical,
  Em2a_opening,
};

void (*Em2b_damage[3])() = {
  Em2b_dm_no, Em2b_dm_f, Em2b_dm_b,
};

void (*Em2b_die[1])() = {
  Em2b_dead,
};

void (*Em2b_pldm_tbl[4])() = {
  Em2b_pl_die, Em2b_pl_dm_f, Em2b_pl_dm_b, 0,
};
