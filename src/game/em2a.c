#include "enemy.h"
#include "byteorder.h"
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
#include "sub.h"

#pragma pool_data off

/* Tyrant (Em2a). */

typedef struct EM2A_FREE {
  ulong Rno_bak;           /* 0x00 */
  short Pold_x;            /* 0x04 */
  short Pold_z;            /* 0x06 */
  void (*Dm_eff_func)();   /* 0x08 */
  ushort Attribute;        /* 0x0C */
  ushort Old_dis;          /* 0x0E */
  uchar Dm_eff_rtn;        /* 0x10 */
  uchar Dm_wep;            /* 0x11 */
  uchar LRpunch_wait;      /* 0x12 */
  uchar Cfpunch_wait;      /* 0x13 */
  uchar Dm_wait;           /* 0x14 */
  uchar Turn_wait;         /* 0x15 */
  uchar pad16[2];          /* 0x16 */
  ulong Buf0;              /* 0x18 */
  ulong Buf1;              /* 0x1C */
} EM2A_FREE;

#define EM2A_FP(pEm) ((EM2A_FREE *)&(pEm)->Free)

/* EM2A_FREE.Attribute */
#define EM2A_ATTR_NO_FOLLOW_UP 0x20
#define EM2A_ATTR_FOLLOW_UP 0x40
#define EM2A_ATTR_NO_SEQ_SOUND 0x80
#define SCA_HIT(pEm) (*(SCA_DATA **)(pEm)->pSca_hit_data)
#define PT(pP, n) ((VECTOR *)(pP)[n].Workm.t)

static ulong Att_ck2(ENEMY_WORK *pEm, ulong Parts_no, ushort Start, ushort End, ulong At_dis, ulong At_w);
static long Dm_eff(ENEMY_WORK *pEm);
static void Dm_eff_blood(ENEMY_WORK *pEm, ulong No, ulong Id, ulong Type, ulong Zoom, ulong Atr);
static void Dm_eff_0f(ENEMY_WORK *pEm);
static void Dm_eff_flame(ENEMY_WORK *pEm);
static void Dm_eff_spark(ENEMY_WORK *pEm);

static void Em2a_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em12a_Pldamage(ENEMY_WORK *pEm, ulong *pKan, ulong *pSeq);

static void (*Em2a_routine_0[8])();
static void (*Em2a_damage[5])();
static void (*Em2a_die[1])();
static void (*Em2a_pldm_tbl[4])();
static void (*Em2a_mv_br[19])();
static void (*Em2a_mv[19])();
static uchar Em2a_sce_rtn[8];

static DM_ESP Blood_tbl[36];
static DM_ESP Flame_tbl[7];
static DM_ESP2 Spark_tbl[24];

static ushort Em2a_life_jp[10] = {250, 450, 300, 300, 220, 300, 400, 300, 400, 350};
static ushort Em2a_life_easy_jp[10] = {180, 340, 220, 240, 175, 240, 310, 240, 310, 300};
static ushort Em2a_life[10] = {250, 450, 300, 300, 220, 300, 400, 300, 400, 350};
static ushort Em2a_life_easy[10] = {180, 340, 220, 240, 175, 240, 310, 240, 310, 300};
static JH_TBL Ty_jh0_tbl[34] = {
  {0, 4096},  {1, 4096},  {2, 4096},  {3, 4096},  {4, 4096},  {5, 4096},  {6, 4096},  {7, 4096},
  {8, 4096},  {9, 4096},  {10, 4096}, {11, 4096}, {12, 4096}, {13, 4096}, {28, 4096}, {29, 4096},
  {36, 4096}, {37, 4096}, {40, 4096}, {41, 4096}, {46, 4096}, {47, 4096}, {50, 4096}, {55, 4096},
  {84, 4096}, {85, 4096}, {86, 4096}, {87, 4096}, {88, 4096}, {89, 4096}, {90, 4096}, {91, 4096},
  {24, 4096}, {42, 4096},
};
static JH_HEAD Ty_jh0_head = {0, 1, 34, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {26, -42, 335, 0}, Ty_jh0_tbl};
static JH_TBL Ty_jh1_tbl[38] = {
  {21, 4096}, {22, 4096}, {23, 4096}, {31, 4096}, {34, 4096}, {48, 4096}, {54, 4096}, {74, 4096},
  {75, 4096}, {76, 4096}, {65, 2048}, {66, 2048}, {67, 2048}, {68, 2048}, {69, 2048}, {70, 2048},
  {71, 2048}, {72, 0},    {73, 0},    {77, 0},    {14, 0},    {17, 0},    {19, 0},    {32, 0},
  {38, 0},    {49, 0},    {53, 0},    {92, 0},    {93, 0},    {94, 0},    {95, 0},    {96, 0},
  {97, 0},    {98, 0},    {99, 0},    {100, 0},   {101, 0},   {102, 0},
};
static JH_HEAD Ty_jh1_head = {1, 2, 38, 0, 0, 0, 0, {26, -42, 335, 0}, 0, 0, 0, 0, {17, -994, 315, 0}, Ty_jh1_tbl};
static JH_TBL Ty_jh2_tbl[38] = {
  {25, 4096}, {26, 4096}, {27, 4096}, {30, 4096}, {35, 4096}, {45, 4096}, {51, 4096}, {78, 4096},
  {79, 4096}, {80, 4096}, {58, 2048}, {59, 2048}, {60, 2048}, {61, 2048}, {62, 2048}, {63, 2048},
  {64, 2048}, {16, 0},    {18, 0},    {20, 0},    {33, 0},    {39, 0},    {44, 0},    {52, 0},
  {81, 0},    {82, 0},    {83, 0},    {103, 0},   {104, 0},   {105, 0},   {106, 0},   {107, 0},
  {108, 0},   {109, 0},   {110, 0},   {111, 0},   {112, 0},   {113, 0},
};
static JH_HEAD Ty_jh2_head = {4, 5, 38, 0, 0, 0, 0, {26, -42, -335, 0}, 0, 0, 0, 0, {17, -994, -315, 0}, Ty_jh2_tbl};
static JH_TBL Ty_jh3_tbl[2] = {{56, 2048}, {57, 2048}};
static JH_HEAD Ty_jh3_head = {1, 4, 2, 0, 0, 0, 0, {26, -42, 335, 0}, 0, 0, 0, 0, {26, -42, -335, 0}, Ty_jh3_tbl};
static JH_TBL Ty_jh4_tbl[2] = {{15, 2048}, {43, 2048}};
static JH_HEAD Ty_jh4_head = {2, 5, 2, 0, 0, 0, 0, {17, -994, 315, 0}, 0, 0, 0, 0, {17, -994, -315, 0}, Ty_jh4_tbl};

static DM_ESP2 *pEsp2;
static char Spark_cnt;
static int Damage_old;
static int Damage_no;

static ulong Att_ck2(ENEMY_WORK *pEm, ulong Parts_no, ushort Start, ushort End, ulong At_dis, ulong At_w) {
  PARTS_W *pP_ptr;
  ENEMY_WORK *pPl;
  short Old_x;
  short Old_z;
  ulong L;
  long Dir0;
  long Dir1;
  long Tmp;

  pPl = PL;
  pP_ptr = pEm->pSin_parts_ptr;
  Old_x = EM2A_FP(pEm)->Pold_x;
  Old_z = EM2A_FP(pEm)->Pold_z;
  EM2A_FP(pEm)->Pold_x = pP_ptr[Parts_no].Workm.t[0];
  EM2A_FP(pEm)->Pold_z = pP_ptr[Parts_no].Workm.t[2];
  if (pEm->Move_cnt < Start || pEm->Move_cnt > End) {
    return 0;
  }
  L = SquareRoot0((pEm->Pos_x - PT(pP_ptr, Parts_no)->vx) * (pEm->Pos_x - PT(pP_ptr, Parts_no)->vx) +
                  (pEm->Pos_z - PT(pP_ptr, Parts_no)->vz) * (pEm->Pos_z - PT(pP_ptr, Parts_no)->vz));
  L += SquareRoot0((pEm->Pos_x - Old_x) * (pEm->Pos_x - Old_x) + (pEm->Pos_z - Old_z) * (pEm->Pos_z - Old_z)) + 500 + At_w;
  L >>= 1;
  if (!pEm->Timer0 && pEm->L_pl < L) {
    Dir0 = Direction_ck(pEm->Pos_x, pEm->Pos_z, Old_x, Old_z);
    Dir1 = Direction_ck(pEm->Pos_x, pEm->Pos_z, pP_ptr[Parts_no].Workm.t[0], pP_ptr[Parts_no].Workm.t[2]);
    if (Dir0 > Dir1) {
      Tmp = Dir0;
      Dir0 = Dir1;
      Dir1 = Tmp;
    }
    Dir1 = (Dir1 - Dir0) & 0xfff;
    if (Dir1 >= 0x800) {
      Dir0 = Dir1 + Dir0 - 0x1000;
      Dir1 = 0x1000 - Dir1;
    }
    Dir0 -= At_dis;
    Dir1 += At_dis * 2;
    Tmp = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
    Tmp = (Tmp - Dir0) & 0xfff;
    if (Tmp > 0 && Tmp < Dir1) {
      pEm->Timer0 = 1;
      return 1;
    }
  }
  return 0;
}

static inline ulong Em2a_Att_ck(ENEMY_WORK *pEm, ulong Parts_no, ushort Start, ushort End, ulong At_dis) {
  PARTS_W *pP_ptr;
  ulong L;

  pP_ptr = pEm->pSin_parts_ptr;
  L = SquareRoot0((PL->Pos_x - pP_ptr[Parts_no].Workm.t[0]) * (PL->Pos_x - pP_ptr[Parts_no].Workm.t[0]) +
                  (PL->Pos_z - pP_ptr[Parts_no].Workm.t[2]) * (PL->Pos_z - pP_ptr[Parts_no].Workm.t[2]));
  EM2A_FP(pEm)->Pold_x = pP_ptr[Parts_no].Workm.t[0];
  EM2A_FP(pEm)->Pold_z = pP_ptr[Parts_no].Workm.t[2];
  if (pEm->Move_cnt >= Start && pEm->Move_cnt <= End && !pEm->Timer0 && L <= At_dis) {
    pEm->Timer0 = 1;
    return 1;
  }
  return 0;
}

static inline void Em2a_add_dm(ulong Att) {
  long Ret;

  Ret = Pl_life_down(Att, 0);
  if (Ret & 2) {
    SET_ROUTINE(PL, 3, 0, 0, 0);
  }
}

static inline void Pl_dm_set_normal(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;

  pPl = PL;
  SET_ROUTINE(pPl, 2, 0, 0, 0);
  pPl->Routine_1 += Cdir_ck(pPl, pEm);
  pPl->pEnemy_ptr = pEm;
}

static inline void Pl_dm_set(ENEMY_WORK *pEm, SVECTOR *pSv, ulong Parts_no) {
  PARTS_W *pP_ptr;
  ENEMY_WORK *pPl;
  short Dir;

  pP_ptr = &pEm->pSin_parts_ptr[Parts_no];
  pPl = PL;
  SET_ROUTINE(pPl, 5, 0, 0, 0);
  Dir = Direction_ck(pSv->vx, pSv->vz, pPl->Old_x, pPl->Old_z);
  if (((Dir - pPl->Cdir_y + 0x400) & 0xfff) < 0x800) {
    Goto01(pPl, pEm->Cdir_y, 0x200);
    pSv->vx = pPl->Pos_x + (pP_ptr->Workm.t[0] - pSv->vx);
    pSv->vz = pPl->Pos_z + (pP_ptr->Workm.t[2] - pSv->vz);
    pPl->Routine_1++;
  } else {
    Goto01(pPl, pEm->Cdir_y - 0x800, 0x200);
    pSv->vx = pPl->Pos_x - (pP_ptr->Workm.t[0] - pSv->vx);
    pSv->vz = pPl->Pos_z - (pP_ptr->Workm.t[2] - pSv->vz);
  }
  pPl->pEnemy_ptr = pEm;
  pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
  pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
}

static inline ulong S_rnd(uchar N, ulong *pBuf, ulong *pBuf2) {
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

static inline void Goto00_r(ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir) {
  short Dir;
  ushort Sa;

  Dir = (Direction_ck(pEm->Pos_x, pEm->Pos_z, Vec_x, Vec_z) + 0x800) & 0xfff;
  if (Add_dir & 0x8000) {
    Add_dir *= -1;
    Dir = (Dir + 0x800) & 0xfff;
  }
  Sa = (Add_dir + (Dir - pEm->Cdir_y)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    pEm->Cdir_y = Dir;
  } else {
    pEm->Cdir_y -= Add_dir;
    if (Sa <= 0x800) {
      pEm->Cdir_y += Add_dir + Add_dir;
    }
  }
}

static inline long Get_dir_pl(ENEMY_WORK *pEm) {
  short Dir;
  ENEMY_WORK *pPl = PL;

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
  Dir = (Dir - pEm->Cdir_y) & 0xfff;
  if (Dir > 0x800) {
    Dir = Dir - 0x1000;
  }
  return Dir;
}

static inline long Sca_escape(ENEMY_WORK *pEm) {
  short Dir;
  SCA_DATA *pSca;

  pSca = SCA_HIT(pEm);
  if (!pSca) {
    return 1;
  }
  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pSca->X + pSca->W / 2, pSca->Z + pSca->D / 2);
  Dir = (Dir - pEm->Cdir_y) & 0xfff;
  if (Dir > 0x800) {
    Dir = Dir - 0x1000;
  }
  if (Dir > 0) {
    return -1;
  }
  return 1;
}

static long Dm_eff(ENEMY_WORK *pEm) {
  EM2A_FP(pEm)->Dm_eff_rtn = 0;
  switch (EM2A_FP(pEm)->Dm_wep) {
    case 1:
      break;
    case 2:
    case 3:
    case 4:
      Dm_eff_blood(pEm, 1, 0, 6, 0x1000, 3);
      break;
    case 5:
    case 6:
      Dm_eff_blood(pEm, 1, 0, 6, 0x1600, 3);
      break;
    case 7:
      Dm_eff_blood(pEm, 4, 0, 6, 0x1500, 3);
      Dm_eff_blood(pEm, 2, 0, 6, 0x1400, 2);
      break;
    case 8:
      Dm_eff_blood(pEm, 4, 0, 6, 0x1500, 3);
      Dm_eff_blood(pEm, 4, 0, 6, 0x1400, 2);
      break;
    case 9:
      Dm_eff_blood(pEm, 5, 5, 4, 0x1000, 3);
      break;
    case 10:
      Dm_eff_flame(pEm);
      break;
    case 11:
      Dm_eff_blood(pEm, 5, 4, 9, 0x1500, 3);
      break;
    case 12:
      break;
    case 13:
      Dm_eff_blood(pEm, 1, 0, 6, 0x1000, 3);
      break;
    case 14:
      Dm_eff_spark(pEm);
      break;
    case 15:
      Dm_eff_0f(pEm);
      break;
    case 16:
      Dm_eff_blood(pEm, 5, 5, 4, 0x1600, 3);
      break;
    case 17:
    case 19:
      break;
    case 18:
      Dm_eff_0f(pEm);
      break;
  }
  return 0;
}

static void Dm_eff_blood(ENEMY_WORK *pEm, ulong No, ulong Id, ulong Type, ulong Zoom, ulong Atr) {
  DM_ESP *pEsp;
  PARTS_W *pParts;
  ulong Ofs;
  ulong Mask;
  ulong i;
  MATRIX *pMat;
  ulong Unused;

  pParts = pEm->pSin_parts_ptr;
  Ofs = 0;
  Mask = 36;
  Unused = 0;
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
    pEsp = &Blood_tbl[i];
    pMat = &pParts[pEsp->Parts].Workm;
    if (Blood_clut && !Id) {
      Esp_call(ESP_BIT(Id, Type | 0x10, Zoom), pEm->Cdir_y + pEsp->Dir_y, pMat, (SVECTOR *)pEsp);
    } else {
      Esp_call(ESP_BIT(Id, Type, Zoom), pEm->Cdir_y + pEsp->Dir_y, pMat, (SVECTOR *)pEsp);
    }
  }
}

static void Dm_eff_0f(ENEMY_WORK *pEm) {
  switch (EM2A_FP(pEm)->Dm_eff_rtn) {
    case 0:
      Damage_no = pEm->Damage_no;
      Dm_eff_blood(pEm, 1, 0, 6, 0x1000, 3);
      EM2A_FP(pEm)->Dm_eff_func = Dm_eff_0f;
      EM2A_FP(pEm)->Dm_eff_rtn++;
      break;
    case 4:
    case 7:
    case 10:
      Damage_old = pEm->Damage_no;
      pEm->Damage_no = Damage_no;
      if (G.Key & KEY_FIRE) {
        Dm_eff_blood(pEm, 1, 0, 6, 0x1000, 3);
      }
      pEm->Damage_no = Damage_old;
      if (EM2A_FP(pEm)->Dm_eff_rtn == 10) {
        EM2A_FP(pEm)->Dm_eff_func = 0;
      }
    default:
      EM2A_FP(pEm)->Dm_eff_rtn++;
      break;
  }
}

static void Dm_eff_flame(ENEMY_WORK *pEm) {
  DM_ESP *pEsp;
  PARTS_W *pParts;
  ulong No;
  MATRIX *pMat;

  pParts = pEm->pSin_parts_ptr;
  pEsp = Flame_tbl;
  for (No = 0; No < 7; No++) {
    pMat = &pParts[pEsp->Parts].Workm;
    Esp_call(ESP_BIT(ESP_FIRE, 0x4, pEsp->Dir_y), (long)pEm->Cdir_y, pMat, (SVECTOR *)pEsp);
    pEsp++;
  }
}

static void Dm_eff_spark(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  MATRIX *pMat;
  ulong Next;

  pParts = pEm->pSin_parts_ptr;
  switch (EM2A_FP(pEm)->Dm_eff_rtn) {
  case 0:
    pEsp2 = Spark_tbl;
    Spark_cnt = 0;
    EM2A_FP(pEm)->Dm_eff_func = Dm_eff_spark;
    EM2A_FP(pEm)->Dm_eff_rtn++;
    break;
  default:
    do {
      if (!(pEsp2->Next_flg & 2)) {
        pMat = &pParts[pEsp2->Parts].Workm;
        Esp_call(ESP_BIT(ESP_SPARK, 0x0, (Rnd() << 1) + 0x1000), 0, pMat, (SVECTOR *)pEsp2);
      }
      if (pEsp2->Next_flg & 1) {
        Next = 1;
      } else {
        Next = 0;
      }
      pEsp2++;
      Spark_cnt++;
      if (Spark_cnt >= 24) {
        pEsp2 = Spark_tbl;
        Spark_cnt = 0;
      }
    } while (Next);
    if (EM2A_FP(pEm)->Dm_eff_rtn == 24) {
      EM2A_FP(pEm)->Dm_eff_func = 0;
    }
    EM2A_FP(pEm)->Dm_eff_rtn++;
    break;
  }
}

static DM_ESP Blood_tbl[36] = {
  {200, 400, -200, 16384, 0},     {200, 600, 300, 16384, 0},      {200, 900, 0, 16384, 0},
  {200, 700, -100, 16384, 0},     {200, 1100, 500, 16384, 0},     {200, 1100, -300, 16384, 0},
  {200, 100, 200, 16384, 8},      {200, 200, -100, 16384, 0},     {200, 0, 100, 16384, 8},
  {200, 0, 100, 16384, 0},        {200, -100, 400, 16000, 8},     {300, 200, 100, 16405, 11},
  {200, -300, 200, 16384, 8},     {200, -300, -100, 16384, 8},    {200, -200, -300, 16384, 8},
  {200, 0, -100, 16384, 8},       {100, 200, 200, 16000, 13},     {300, -58, -59, 16406, 9},
  {-300, 500, 200, 18500, 0},     {-300, 700, -200, 18500, 0},    {-300, 900, 0, 18500, 0},
  {-300, 1100, -400, 18500, 0},   {-300, 600, -500, 18500, 0},    {-300, 1100, 400, 18500, 0},
  {-300, -200, -100, 18500, 8},   {-300, 0, 200, 18500, 8},       {-300, 100, -100, 18500, 8},
  {-300, -100, 100, 18500, 0},    {-300, 100, -300, 18500, 0},    {-300, 300, 0, 18500, 0},
  {-200, -300, 200, 18300, 8},    {-150, -200, -100, 18300, 8},   {-200, 0, -200, 18300, 8},
  {-120, -200, 300, 18500, 8},    {-100, 300, -100, 18500, 10},   {-150, -100, -100, 18300, 9},
};
static DM_ESP Flame_tbl[7] = {
  {330, 100, 200, 6834, 8},  {290, -300, -300, 5734, 8}, {300, 0, 0, 6476, 2}, {-400, 0, 0, 6476, 2},
  {-300, -400, 0, 6476, 6}, {300, -100, 0, 6476, 5},    {100, 100, 0, 5256, 13},
};
static DM_ESP2 Spark_tbl[24] = {
  {0, 0, 0, 0, 0, 2},         {0, 0, 0, 0, 0, 2},    {-500, 0, 0, 0, 0, 0},    {0, 0, 0, 0, 0, 2},
  {300, 0, 0, 0, 0, 0},       {0, 0, 0, 0, 0, 2},    {-500, 100, 0, 0, 5, 0},  {0, 0, 0, 0, 0, 2},
  {-400, -500, 100, 0, 7, 0}, {0, 0, 0, 0, 0, 2},    {0, 0, 0, 0, 0, 2},       {350, -400, 100, 0, 8, 0},
  {0, 0, 0, 0, 0, 2},         {0, 0, 0, 0, 0, 2},    {0, 0, -100, 0, 10, 0},   {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},         {0, 0, 0, 0, 0, 2},    {0, 0, 0, 0, 0, 2},       {0, 0, 0, 0, 0, 2},
  {300, -200, 0, 0, 3, 0},    {0, 0, 0, 0, 0, 2},    {350, 500, 100, 0, 4, 0}, {0, 0, 0, 0, 0, 2},
};
static uchar Em2a_sce_rtn[8] = {9, 10, 11, 12, 13, 14, 15, 17};

void Em12a(ENEMY_WORK *pEm) {
  Root_ck(pEm, (VECTOR *)&PL->Pos_x, 0, 0);
  if (!(G.Stop_flg & STOP_ENEMY)) {
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    (*Em2a_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    if (EM2A_FP(pEm)->LRpunch_wait) {
      EM2A_FP(pEm)->LRpunch_wait--;
    }
    if (EM2A_FP(pEm)->Cfpunch_wait) {
      EM2A_FP(pEm)->Cfpunch_wait--;
    }
    if (EM2A_FP(pEm)->Dm_wait) {
      EM2A_FP(pEm)->Dm_wait--;
    }
    if (EM2A_FP(pEm)->Turn_wait) {
      EM2A_FP(pEm)->Turn_wait--;
    }
    if (EM2A_FP(pEm)->Dm_eff_func) {
      EM2A_FP(pEm)->Dm_eff_func(pEm);
    }
    if (!(EM2A_FP(pEm)->Attribute & EM2A_ATTR_NO_SEQ_SOUND)) {
      Em_seq_sound(pEm);
    }
    Oba_ck_em(pEm);
    Sca_ck_em(pEm, 0x400);
    EM2A_FP(pEm)->Old_dis = SquareRoot0((pEm->Pos_x - pEm->Old_x) * (pEm->Pos_x - pEm->Old_x) +
                                        (pEm->Pos_z - pEm->Old_z) * (pEm->Pos_z - pEm->Old_z));
  }
}

static inline void Ty_Jh_move(ENEMY_WORK *pEm) {
  MulJh(pEm, pEm->pSin_parts_ptr, &Ty_jh0_head);
  MulJh(pEm, pEm->pSin_parts_ptr, &Ty_jh1_head);
  MulJh(pEm, pEm->pSin_parts_ptr, &Ty_jh2_head);
  MulJh(pEm, pEm->pSin_parts_ptr, &Ty_jh3_head);
  MulJh(pEm, pEm->pSin_parts_ptr, &Ty_jh4_head);
  Jh_sort(pEm, pEm->pSin_parts_ptr);
}

static void Em2a_after(ENEMY_WORK *pEm) {
  Ty_Jh_move(pEm);
}

static inline ulong Ty_Jh_init(ENEMY_WORK *pEm, ulong Mem_top) {
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, &Ty_jh0_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, &Ty_jh1_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, &Ty_jh2_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, &Ty_jh3_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, &Ty_jh4_head, Mem_top);
  return Mem_top;
}

static void Em2a_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts = pEm->pSin_parts_ptr;
  ulong St_room;
  ulong *Bak;
  PARTS_W *pNeck;
  ushort *pLife;

  if ((pEm->Type & 0xf) != 7) {
    Bak = pEm->pSub0_kan_t_ptr;
    pEm->pSub0_kan_t_ptr = pEm->pKan_t_ptr;
    pEm->pKan_t_ptr = Bak;
    Kan = (ulong)Bak;
    Bak = pEm->pSub0_seq_t_ptr;
    pEm->pSub0_seq_t_ptr = pEm->pSeq_t_ptr;
    pEm->pSeq_t_ptr = Bak;
    Seq = (ulong)Bak;
  }
  G.pPldamage_Em[0x1a] = Em12a_Pldamage;
  EM2A_FP(pEm)->Attribute = 0;
  SET_ROUTINE(pEm, 1, 1, 0, 0);
  SET_MOTION(pEm, 255, 0, 0, 0);
  if (pEm->Type & TYPE_SCE) {
    pEm->Routine_1 = Em2a_sce_rtn[pEm->Type & 0xf];
  }
  if (G.System_flg & SYS_US) {
    if (G.System_flg & SYS_EASY) {
      pLife = Em2a_life_easy;
    } else {
      pLife = Em2a_life;
    }
  } else {
    if (G.System_flg & SYS_EASY) {
      pLife = Em2a_life_easy_jp;
    } else {
      pLife = Em2a_life_jp;
    }
  }
  switch ((pEm->Type & 0x300) >> 8) {
    case 0:
      pEm->Life = 20250;
      break;
    case 1:
      EM2A_FP(pEm)->Attribute |= 6;
      pEm->Life = pLife[0] + 20000;
      break;
    case 2:
      EM2A_FP(pEm)->Attribute |= 0x4b;
      pEm->Life = pLife[1] + 20000;
      break;
    case 3:
      EM2A_FP(pEm)->Attribute |= 0x1a;
      pEm->Life = pLife[2] + 20000;
      break;
  }
  St_room = ((G.Stage_no + 1) << 8) + G.Room_no;
  if (St_room == 0x117) {
    pEm->Life = pLife[3] + 20000;
    pEm->Type = (pEm->Type & ~0x300) | 0x100;
  }
  if (St_room == 0x10d) {
    pEm->Life = pLife[4] + 20000;
    pEm->Type = (pEm->Type & ~0x300) | 0x100;
  }
  if (St_room == 0x507) {
    pEm->Life = pLife[5] + 20000;
    pEm->Type = (pEm->Type & ~0x300) | 0x100;
  }
  if (St_room == 0x109) {
    pEm->Life = pLife[6] + 20000;
    pEm->Type = (pEm->Type & ~0x300) | 0x100;
  }
  if (St_room == 0x20d) {
    pEm->Life = pLife[7] + 20000;
    pEm->Type = (pEm->Type & ~0x300) | 0x100;
  }
  if (St_room == 0x20c) {
    pEm->Life = pLife[8] + 20000;
    pEm->Type = (pEm->Type & ~0x300) | 0x200;
  }
  if (St_room == 0x602) {
    pEm->Life = pLife[9] + 20000;
    pEm->Type = (pEm->Type & ~0x300) | 0x200;
  }
  if (Hard_flg) {
    pEm->Life += 150;
  }
  pEm->Be_flg = BE_ACTIVE;
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  EM2A_FP(pEm)->Pold_x = EM2A_FP(pEm)->Pold_z = 0;
  EM2A_FP(pEm)->Dm_eff_rtn = 0;
  EM2A_FP(pEm)->Dm_eff_func = 0;
  EM2A_FP(pEm)->LRpunch_wait = 0;
  EM2A_FP(pEm)->Cfpunch_wait = 0;
  EM2A_FP(pEm)->Dm_wait = 0;
  EM2A_FP(pEm)->Turn_wait = 0;
  PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
  PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
  pNeck = &pEm->pSin_parts_ptr[9];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 9;
  pEm->pEnemy_neck = (ulong *)PL;
  NECK_FP(pNeck)->N_rot_y = 0;
  NECK_FP(pNeck)->N_rot_z = 0;
  NECK_FP(pNeck)->Add_dir_y = 20;
  NECK_FP(pNeck)->Add_dir_z = 20;
  NECK_FP(pNeck)->L_rot_y = 560;
  NECK_FP(pNeck)->L_rot_z = 312;
  SET_MOTION(pEm, 1, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  pParts->Be_flg |= PARTS_HIDE;
  pEm->pTafter_func = Em2a_after;
  G.pFree_work = (uchar *)Ty_Jh_init(pEm, (ulong)G.pFree_work);
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -1700;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = pEm->Atd[0].W = 700;
  pEm->Atd[0].At_h = 1700;
  pEm->Atd[0].At_d = pEm->Atd[0].D = 700;
  pEm->Eff_at_r = 800;
  pEm->Be_flg |= BE_JTG_MASK;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x2ee0226, 0, (VECTOR *)&pEm->Pos_x);
}

static void Em2a_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2a_mv_br[pEm->Routine_1])(pEm);
  (*Em2a_mv[pEm->Routine_1])(pEm, Kan, Seq);
  Mot_play_init(pEm, EM2A_FP(pEm)->Rno_bak);
  EM2A_FP(pEm)->Rno_bak = *(ulong *)&pEm->Routine_0;
}

static void Em2a_brain(ENEMY_WORK *pEm) {
  short Dir;
  short Dir2;
  SVECTOR Svec;
  VECTOR Vec;

  if (PL->Routine_0 == 5) {
    if (PL->Routine_1 == 1) {
      return;
    }
  }
  if (PL->Life < 0) {
    return;
  }
  Dir2 = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
  Dir = Get_dir_pl(pEm);
  if (__abs(Dir) < 682 && pEm->L_pl < 2000 && PL->Life <= 70) {
    Svec.vx = PL->Atd[0].At_w + 300;
    Svec.vz = 0;
    Rot_vector(Dir2, &Svec, &Svec);
    Vec.vx = Svec.vx + PL->Pos_x;
    Vec.vz = Svec.vz + PL->Pos_z;
    if (!PL->Damage_cnt && Sca_ck_hit(&Vec, 0, 1 << PL->nFloor, 0x8000)) {
      SET_ROUTINE(pEm, 1, 6, 0, 0);
      return;
    }
  }
  if (Hard_flg) {
    if (PL->Life <= 80 && !EM2A_FP(pEm)->Turn_wait && __abs(Dir) < 682 && pEm->L_pl < 2200) {
      SET_ROUTINE(pEm, 1, 3, 0, 0);
      return;
    }
  } else if (PL->Life <= 50 && !EM2A_FP(pEm)->Turn_wait && __abs(Dir) < 682 && pEm->L_pl < 2200) {
    if (!PL->Damage_cnt) {
      SET_ROUTINE(pEm, 1, 3, 0, 0);
    }
    return;
  }
  if (EM2A_FP(pEm)->LRpunch_wait && !EM2A_FP(pEm)->Dm_wait && __abs(Dir) < 682 && pEm->L_pl < 2200) {
    if (!PL->Damage_cnt) {
      SET_ROUTINE(pEm, 1, 6, 0, 0);
    }
    return;
  }
  if (PL->Life > 40) {
    if (!EM2A_FP(pEm)->LRpunch_wait && pEm->L_pl < 2200) {
      if (!PL->Damage_cnt && __abs(Dir) < 800 && (__abs(Dir) > 35 || pEm->L_pl < 1600)) {
        if ((EM2A_FP(pEm)->Attribute & EM2A_ATTR_FOLLOW_UP) && (Rnd() & 2)) {
          EM2A_FP(pEm)->Attribute &= ~EM2A_ATTR_NO_FOLLOW_UP;
        } else {
          EM2A_FP(pEm)->Attribute |= EM2A_ATTR_NO_FOLLOW_UP;
        }
        if (Dir > 0) {
          SET_ROUTINE(pEm, 1, 4, 0, 0);
        } else {
          SET_ROUTINE(pEm, 1, 5, 0, 0);
        }
        return;
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
    }
  } else if (!EM2A_FP(pEm)->LRpunch_wait && pEm->L_pl < 2000) {
    if (!PL->Damage_cnt && __abs(Dir) < 500) {
      EM2A_FP(pEm)->Attribute |= EM2A_ATTR_NO_FOLLOW_UP;
      if (Dir > 0) {
        SET_ROUTINE(pEm, 1, 4, 0, 0);
      } else {
        SET_ROUTINE(pEm, 1, 5, 0, 0);
      }
      return;
    }
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
  }
  if (!EM2A_FP(pEm)->Cfpunch_wait && (pEm->Type & 0x300) != 0x100 && pEm->Routine_1 != 2 && PL->Life > 80 &&
      (Rnd() & 0x1f) == 8 && !PL->Damage_cnt && pEm->L_pl < 3700 && pEm->L_pl > 3200 && __abs(Dir) < 200) {
    SET_ROUTINE(pEm, 1, 8, 0, 0);
    return;
  }
}

static void Em2a_taiki_br(ENEMY_WORK *pEm) {
}

static void Em2a_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      break;
  }
}

static void Em2a_walk_br(ENEMY_WORK *pEm) {
}

static void Em2a_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long d;
  long Dir;

  if (PL->Life < 0) {
    SET_ROUTINE(pEm, 1, 18, 0, 0);
    return;
  }
  Em2a_brain(pEm);
  if ((pEm->Type & 0x300) == 0x100) {
    if (pEm->L_pl > 6500) {
      SET_ROUTINE(pEm, 1, 2, 0, 0);
      return;
    }
  } else if (pEm->L_pl > 5500) {
    SET_ROUTINE(pEm, 1, 2, 0, 0);
    return;
  }
  Dir = Get_dir_pl(pEm);
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      pEm->Move_cnt = 0;
      pEm->Routine_2++;
    case 1:
      Mot_play_sp(pEm, 1, 15, 0);
      if (SCA_HIT(pEm)) {
        d = (Sca_get_dir((VECTOR *)&pEm->Pos_x, SCA_HIT(pEm)) << 10) + 0x800;
        if (!Goto01_ck(pEm, d, 80)) {
          pEm->Timer0++;
        } else if (pEm->Timer0 < 16) {
          pEm->Timer0 = 0;
        }
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 48);
      if (pEm->Timer0 > 60) {
        pEm->Cdir_y += Sca_escape(pEm) * 32;
        if (pEm->Timer0 > 92) {
          pEm->Timer0 = 0;
        }
      }
  }
}

static void Em2a_walkf_br(ENEMY_WORK *pEm) {
}

static void Em2a_walkf(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long d;
  long Dir;

  Em2a_brain(pEm);
  if (PL->Life >= 0 && pEm->L_pl < 3800) {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
    return;
  }
  Dir = Get_dir_pl(pEm);
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      pEm->Routine_2++;
    case 1:
      Mot_play_sp(pEm, 8, 15, 0);
      if (SCA_HIT(pEm)) {
        d = (Sca_get_dir((VECTOR *)&pEm->Pos_x, SCA_HIT(pEm)) << 10) + 0x800;
        if (!Goto01_ck(pEm, d, 80)) {
          pEm->Timer0++;
        } else if (pEm->Timer0 < 16) {
          pEm->Timer0 = 0;
        }
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
      if (pEm->Timer0 > 60) {
        pEm->Cdir_y += Sca_escape(pEm) * 32;
        if (pEm->Timer0 > 48) {
          pEm->Timer0 = 0;
        }
      }
  }
}

static void Em2a_att_c_br(ENEMY_WORK *pEm) {
}

static void Em2a_att_c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;
  SVECTOR Svec;
  short Dir;
  ENEMY_WORK *pPl;
  SVECTOR Bpos;

  pParts = pEm->pSin_parts_ptr;
  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
    case 1:
      Dir = Get_dir_pl(pEm);
      if (pEm->Move_cnt && pEm->Move_cnt < 52 && (__abs(Dir) > 850 || pEm->L_pl > 4200)) {
        pEm->Routine_2 = 3;
        EM2A_FP(pEm)->Turn_wait = 30;
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        break;
      }
      pEm->Routine_2 += Mot_play_sp(pEm, 2, 15, 0);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 4);
      Svec.vx = EM2A_FP(pEm)->Pold_x;
      Svec.vz = EM2A_FP(pEm)->Pold_z;
      if (Em2a_Att_ck(pEm, 12, 56, 59, 850)) {
        Snd_se_enem(2, pEm);
        Rumble_pulse(3, 0);
        Rumble_set(8, 255, 0);
        Rumble_ramp(4, 255, 40, 8);
        Pl_dm_set(pEm, &Svec, 12);
        Bpos.vx = pParts[12].Workm.t[0];
        Bpos.vy = pParts[12].Workm.t[1];
        Bpos.vz = pParts[12].Workm.t[2];
        if (Bpos.vy < pEm->Ground - 3000) {
          Bpos.vy = pEm->Ground - 3000;
        }
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2400), 0, &GsIDMATRIX, &Bpos);
        if (Hard_flg) {
          Em2a_add_dm(80);
        } else {
          Em2a_add_dm(50);
        }
        if (PL->Life < 0) {
          PL->Life = -1;
          G.System_flg |= SYS_PL_DEAD;
          G.System_flg |= SYS_EM_KILL;
          SET_ROUTINE(pPl, 5, 2, 0, 0);
          SET_ROUTINE(pEm, 1, 16, 0, 0);
        }
      }
      break;
    case 2:
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      break;
    case 3:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 4);
      pEm->Move_cnt = 0;
      Mot_play(pEm, 2, 15, 0);
      if (!--pEm->Timer0) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      break;
  }
}

static void Em2a_att2_r_br(ENEMY_WORK *pEm) {
}

static void Em2a_att2_r(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;
  SVECTOR Svec;
  ENEMY_WORK *pPl;
  SVECTOR Bpos;

  pParts = pEm->pSin_parts_ptr;
  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Routine_2++;
    case 1:
      if (Mot_play_sp(pEm, 6, 3, 0)) {
        EM2A_FP(pEm)->LRpunch_wait = 35;
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
      Svec.vx = EM2A_FP(pEm)->Pold_x;
      Svec.vz = EM2A_FP(pEm)->Pold_z;
      if (Att_ck2(pEm, 12, 5, 14, 600, pPl->Atd[0].At_w * 2)) {
        Snd_se_enem(2, pEm);
        Rumble_pulse(3, 0);
        Rumble_set(5, 220, 0);
        Rumble_ramp(4, 220, 40, 5);
        Pl_dm_set(pEm, &Svec, 12);
        Bpos.vx = pParts[12].Workm.t[0];
        Bpos.vy = pParts[12].Workm.t[1];
        Bpos.vz = pParts[12].Workm.t[2];
        if (Bpos.vy < pEm->Ground - 3000) {
          Bpos.vy = pEm->Ground - 3000;
        }
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2400), 0, &GsIDMATRIX, &Bpos);
        if (Hard_flg) {
          Em2a_add_dm(30);
        } else {
          Em2a_add_dm(20);
        }
      }
      pEm->Spd_z = 100;
      break;
  }
}

static void Em2a_att2_l_br(ENEMY_WORK *pEm) {
}

static void Em2a_att2_l(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;
  SVECTOR Svec;
  ENEMY_WORK *pPl;
  SVECTOR Bpos;

  pParts = pEm->pSin_parts_ptr;
  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Routine_2++;
    case 1:
      if (Mot_play_sp(pEm, 7, 3, 0)) {
        EM2A_FP(pEm)->LRpunch_wait = 35;
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
      Svec.vx = EM2A_FP(pEm)->Pold_x;
      Svec.vz = EM2A_FP(pEm)->Pold_z;
      if (Att_ck2(pEm, 15, 5, 14, 600, pPl->Atd[0].At_w * 2)) {
        Snd_se_enem(2, pEm);
        Rumble_pulse(3, 0);
        Rumble_set(5, 220, 0);
        Rumble_ramp(4, 220, 40, 5);
        Pl_dm_set(pEm, &Svec, 15);
        Bpos.vx = pParts[15].Workm.t[0];
        Bpos.vy = pParts[15].Workm.t[1];
        Bpos.vz = pParts[15].Workm.t[2];
        if (Bpos.vy < pEm->Ground - 3000) {
          Bpos.vy = pEm->Ground - 3000;
        }
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2400), 0, &GsIDMATRIX, &Bpos);
        if (Hard_flg) {
          Em2a_add_dm(30);
        } else {
          Em2a_add_dm(20);
        }
      }
      break;
  }
}

static void Em2a_att_w_br(ENEMY_WORK *pEm) {
}

static void Em2a_att_w(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;
  SVECTOR Bpos;

  pParts = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Routine_2++;
      pEm->Be_flg |= BE_NO_PUSH;
    case 1:
      pEm->Routine_2 += Mot_play_sp(pEm, 12, 15, 0);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 8);
      if (Em2a_Att_ck(pEm, 12, 47, 50, 550)) {
        Snd_se_enem(2, pEm);
        SET_ROUTINE(PL, 2, 0, 0, 0);
        PL->Routine_1 += Cdir_ck(pEm, PL);
        Bpos.vx = pParts[12].Workm.t[0];
        Bpos.vy = pParts[12].Workm.t[1];
        Bpos.vz = pParts[12].Workm.t[2];
        if (Bpos.vy < pEm->Ground - 3000) {
          Bpos.vy = pEm->Ground - 3000;
        }
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2400), 0, &GsIDMATRIX, &Bpos);
        Bpos.vy += 100;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2b00), 0, &GsIDMATRIX, &Bpos);
        Rumble_pulse(3, 0);
        Rumble_set(8, 255, 0);
        Rumble_ramp(4, 255, 40, 8);
        if (Hard_flg) {
          Em2a_add_dm(60);
        } else {
          Em2a_add_dm(40);
        }
      }
      break;
    case 2:
      pEm->Be_flg &= ~BE_NO_PUSH;
      EM2A_FP(pEm)->Dm_wait = 50;
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      break;
  }
}

static void Em2a_att_t_br(ENEMY_WORK *pEm) {
}

static void Em2a_att_t(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;
  SVECTOR Svec;
  ENEMY_WORK *pPl;
  SVECTOR Bpos;
  SVECTOR Bpos2;

  pParts = pEm->pSin_parts_ptr;
  pPl = PL;
  pParts = pParts;
  pPl = pPl;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Routine_2++;
    case 1:
      if (Mot_play_sp(pEm, 15, 15, 0)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
      Svec.vx = EM2A_FP(pEm)->Pold_x;
      Svec.vz = EM2A_FP(pEm)->Pold_z;
      if (Em2a_Att_ck(pEm, 15, 14, 19, 950)) {
        Snd_se_enem(2, pEm);
        Goto00(pPl, pEm->Pos_x, pEm->Pos_z, 0x100);
        SET_ROUTINE(pPl, 2, 0, 0, 0);
        Bpos.vx = pParts[15].Workm.t[0];
        Bpos.vy = pParts[15].Workm.t[1];
        Bpos.vz = pParts[15].Workm.t[2];
        if (Bpos.vy < pEm->Ground - 3000) {
          Bpos.vy = pEm->Ground - 3000;
        }
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2400), 0, &GsIDMATRIX, &Bpos);
        Rumble_pulse(3, 0);
        Rumble_set(8, 220, 0);
        Rumble_ramp(6, 220, 40, 8);
        if (Hard_flg) {
          Em2a_add_dm(20);
        } else {
          Em2a_add_dm(10);
        }
        EM2A_FP(pEm)->Attribute |= EM2A_ATTR_NO_FOLLOW_UP;
      }
      break;
    case 2:
      pEm->Move_no = 15;
      if (Mot_play_sp(pEm, 15, 0, 1)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      Goto00(pEm, pPl->Pos_x, pPl->Pos_z, 8);
      if (pEm->Move_cnt == 22) {
        Snd_se_enem(2, pEm);
        Goto00(pPl, pEm->Pos_x, pEm->Pos_z, 0x100);
        Pl_dm_set_normal(pEm);
        Bpos2.vx = pParts[15].Workm.t[0];
        Bpos2.vy = pParts[15].Workm.t[1];
        Bpos2.vz = pParts[15].Workm.t[2];
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2400), 0, &GsIDMATRIX, &Bpos2);
        Rumble_pulse(3, 0);
        Rumble_ramp(12, 160, 40, 0);
        if (Hard_flg) {
          Em2a_add_dm(20);
        } else {
          Em2a_add_dm(10);
        }
      }
      break;
  }
}

static void Em2a_att_cf_br(ENEMY_WORK *pEm) {
}

static void Em2a_att_cf(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;
  ENEMY_WORK *pPl;
  SVECTOR Svec;
  SVECTOR Bpos;

  pParts = pEm->pSin_parts_ptr;
  pPl = PL;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      EM2A_FP(pEm)->Cfpunch_wait = 200;
      pEm->Timer0 = 0;
    case 1:
      pEm->Routine_2 += Mot_play_sp(pEm, 3, 15, 0);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 24);
      Svec.vx = EM2A_FP(pEm)->Pold_x;
      Svec.vz = EM2A_FP(pEm)->Pold_z;
      if (Em2a_Att_ck(pEm, 12, 21, 25, 750)) {
        Snd_se_enem(2, pEm);
        Rumble_pulse(3, 0);
        Rumble_set(8, 220, 0);
        Rumble_ramp(4, 220, 40, 8);
        Pl_dm_set(pEm, &Svec, 12);
        Bpos.vx = pParts[12].Workm.t[0];
        Bpos.vy = pParts[12].Workm.t[1];
        Bpos.vz = pParts[12].Workm.t[2];
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2400), 0, &GsIDMATRIX, &Bpos);
        if (Hard_flg) {
          Em2a_add_dm(40);
        } else {
          Em2a_add_dm(30);
        }
      }
      break;
    case 2:
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      break;
  }
}

static void Em2a_117_br(ENEMY_WORK *pEm) {
}

static void Em2a_117(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Sce_free0 = 0;
      pEm->Routine_2++;
      pEm->Timer0 = 10;
      pEm->Be_flg |= BE_NO_SHADOW | BE_NO_SCA;
    case 1:
      if (!pEm->Sce_free0) {
        break;
      }
      G.Status_flg |= STAT_CUT_LOCK;
      pEm->Pos_x = -23867;
      pEm->Pos_y = -11400;
      pEm->Pos_z = 504;
      pEm->Cdir_y = 0x800;
      pEm->Routine_2++;
      break;
    case 2:
      if (Mot_play_sp(pEm, 14, 0, 0)) {
        pEm->Be_flg &= ~(BE_NO_SHADOW | BE_NO_SCA);
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      if (pEm->Move_cnt == 51) {
        if (pEm->Timer0) {
          pEm->Timer0--;
          pEm->Pos_y -= 1000;
          if (!pEm->Timer0) {
            pEm->Sce_free1 = 1;
          }
          pEm->Move_cnt = 50;
        } else {
          pEm->Pos_x = -25650;
          pEm->Pos_y = -14401;
          pEm->Pos_z = -4200;
          pEm->Cdir_y = 3104;
          pEm->Type &= ~TYPE_SCE;
        }
      }
      break;
  }
}

static void Em2a_30a_br(ENEMY_WORK *pEm) {
}

static void Em2a_30a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Sce_free0 = 0;
      pEm->Neck_flg |= NECK_LOOK_POINT;
      pEm->Routine_2++;
      pEm->Be_flg |= BE_NO_SCA;
    case 1:
      if (!(pEm->Sce_free0 & 1)) {
        break;
      }
      pEm->Routine_2++;
    case 2:
      Mot_play_sp(pEm, 1, 0, 0);
      if (pEm->Sce_free0 & 2) {
        pEm->Routine_2++;
        SET_MOTION(pEm, 0, 0, 31, 0);
      }
      break;
    case 3:
      pEm->Move_no = 0;
      (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x80);
      if (pEm->Sce_free0 & 4) {
        pEm->Routine_2++;
      }
      break;
    case 4:
      Mot_play_sp(pEm, 1, 31, 0);
      break;
  }
}

static void Em2a_602_br(ENEMY_WORK *pEm) {
}

static void Em2a_602(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Sce_free0 = 0;
      pEm->Sce_free1 = 0;
      pEm->Routine_2++;
    case 1:
      if (!pEm->Sce_free0) {
        break;
      }
      pEm->Type &= ~TYPE_SCE;
      pEm->Pos_y = -4000;
      pEm->Routine_2++;
      SET_MOTION(pEm, 14, 51, 0, 0);
    case 2:
      pEm->Move_no = 14;
      pEm->Move_cnt = 51;
      (uchar)Joint_move(pEm, Kan, Seq, 0x1000);
      pEm->Pos_y += 1000;
      if (pEm->Pos_y == 0) {
        pEm->Routine_2++;
      }
      break;
    case 3:
      pEm->Move_no = 14;
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x1000);
      break;
    case 4:
      if (pEm->Sce_free1) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      break;
  }
}

static void Em2a_507_br(ENEMY_WORK *pEm) {
}

static void Em2a_507(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Sce_free0 = 0;
      pEm->Routine_2++;
    case 1:
      if (pEm->Sce_free0 & 8) {
        pEm->Routine_2 = 5;
        break;
      }
      if (!pEm->Sce_free0) {
        break;
      }
      pEm->Routine_2++;
    case 2:
      Mot_play_sp(pEm, 1, 15, 0);
      if (!(pEm->Sce_free0 & 2)) {
        break;
      }
      pEm->Routine_2++;
    case 3:
      Mot_play(pEm, 12, 31, 0);
      pEm->Move_cnt = 1;
      if (!(pEm->Sce_free0 & 4)) {
        break;
      }
      pEm->Move_cnt = 0;
      pEm->Routine_2++;
    case 4:
      pEm->Routine_2 += Mot_play_sp(pEm, 12, 15, 0);
      break;
    case 5:
      if (pEm->Sce_free0 & 8) {
        pEm->Type &= ~TYPE_SCE;
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      break;
  }
}

static void Em2a_604l_br(ENEMY_WORK *pEm) {
}

static void Em2a_604l(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Sce_free0 = 0;
      pEm->Timer0 = 0;
      pEm->Pos_y = -25000;
      pEm->Be_flg |= (BE_NO_SCA | BE_NO_OBA);
      pEm->Routine_2++;
    case 1:
      if (pEm->Sce_free0 != 1) {
        break;
      }
      pEm->Pos_y = -24000;
      pEm->Routine_2++;
      SET_MOTION(pEm, 14, 51, 0, 0);
    case 2:
      pEm->Move_no = 14;
      pEm->Move_cnt = 51;
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(1));
      pEm->Pos_y += 1000;
      if (pEm->Pos_y == -18000) {
        pEm->Routine_2++;
      }
      break;
    case 3:
      pEm->Move_no = 14;
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(1));
      break;
    case 4:
      if (pEm->Sce_free0 != 2) {
        break;
      }
      pEm->Routine_2++;
    case 5:
      Mot_play_sp(pEm, 1, 15, 0);
      if (pEm->Sce_free0 == 3) {
        pEm->Routine_2++;
      }
      break;
    case 6:
      pEm->Routine_2 += Mot_play_sp(pEm, 9, 15, 0);
      break;
    case 7:
      if (pEm->Sce_free0 != 4) {
        break;
      }
      SET_MOTION(pEm, 1, 0, 15, 0);
      pEm->Routine_2++;
    case 8:
      pEm->Move_no = 1;
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr,
                                          JOINT_BLEND(16));
      Add_speedXZ(pEm, 0);
      break;
    case 9:
      if (pEm->Sce_free0 != 5) {
        break;
      }
      pEm->Cdir_y += 0x800;
      pEm->Routine_2++;
      SET_MOTION(pEm, 1, 0, 0, 0);
      (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(1));
      break;
    case 10:
      Mot_play_sp(pEm, 8, 3, 0);
      if (pEm->Sce_free0 != 6) {
        break;
      }
      SET_MOTION(pEm, 2, 0, 3, 0);
      pEm->Routine_2++;
    case 11:
      pEm->Move_no = 2;
      if (pEm->Sce_free0 == 7) {
        pEm->Routine_2++;
        SET_MOTION(pEm, 3, 0, 3, 0);
      }
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(4))) {
        pEm->Move_cnt = 25;
      }
      break;
    case 12:
      pEm->Move_no = 3;
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(4))) {
        pEm->Routine_2++;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 13:
      if (pEm->Sce_free0 != 8) {
        break;
      }
      pEm->Cdir_y += 0x800;
      SET_MOTION(pEm, 4, 0, 0, 0);
      pEm->Routine_2++;
    case 14:
      (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(1));
      if (pEm->Sce_free0 == 8) {
        SET_MOTION(pEm, 4, 0, 0, 0);
        pEm->Routine_2++;
      }
      break;
    case 15:
      pEm->Routine_2++;
      break;
    case 16:
      pEm->Move_no = 4;
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(1))) {
        SET_MOTION(pEm, 0, 0, 3, 0);
        pEm->Routine_2++;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 17:
      pEm->Move_no = 0;
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr,
                                          JOINT_BLEND(4));
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em2a_604c_br(ENEMY_WORK *pEm) {
}

static void Em2a_604c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Sce_free0 = 0;
      pEm->Be_flg |= (BE_NO_SCA | BE_NO_OBA);
      pEm->Routine_2++;
    case 1:
      if (pEm->Sce_free0 != 1) {
        break;
      }
      pEm->Routine_2++;
    case 2:
      Mot_play_sp(pEm, 1, 15, 0);
      if (pEm->Sce_free0 != 2) {
        break;
      }
      pEm->Routine_2++;
    case 3:
      pEm->Routine_2 += Mot_play_sp(pEm, 2, 15, 0);
      break;
    case 4:
      if (pEm->Sce_free0 != 6) {
        break;
      }
      pEm->Routine_2++;
    case 5:
      Mot_play_sp(pEm, 1, 15, 0);
      if (pEm->Sce_free0 != 3) {
        break;
      }
      pEm->Routine_2++;
      SET_MOTION(pEm, 1, 0, 7, 0);
      break;
    case 6:
      pEm->Move_no = 1;
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr,
                                          JOINT_BLEND(8));
      Add_speedXZ(pEm, 0);
    case 7:
      if (pEm->Sce_free0 != 4) {
        break;
      }
      pEm->Cdir_y += 0x800;
      pEm->Routine_2++;
      SET_MOTION(pEm, 1, 0, 0, 0);
      (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(1));
      break;
    case 8:
      Mot_play_sp(pEm, 1, 15, 0);
      if (pEm->Sce_free0 != 5) {
        break;
      }
      pEm->Routine_2++;
      SET_MOTION(pEm, 4, 0, 0, 0);
    case 9:
      pEm->Move_no = 4;
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(1))) {
        SET_MOTION(pEm, 0, 10, 0, 0);
        Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
        pEm->Routine_2++;
        break;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 10:
      pEm->Cdir_y += 0x400;
      pEm->Routine_2++;
    case 11:
      pEm->Move_no = 0;
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr,
                                          JOINT_BLEND(1));
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em2a_20d_br(ENEMY_WORK *pEm) {
}

static void Em2a_20d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Sce_free0 = 0;
      pEm->Be_flg |= BE_NO_SCA;
      pEm->Routine_2++;
      pEm->Move_cnt = 0;
    case 1:
      if (pEm->Sce_free0 != 1) {
        break;
      }
      pEm->Move_cnt = 26;
      pEm->Move_no = 16;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2++;
    case 2:
      pEm->Move_no = 16;
      pEm->Routine_2 += Mot_play_sp(pEm, 16, 7, 0);
      break;
    case 3:
      pEm->Be_flg &= ~BE_NO_SCA;
      pEm->Type &= ~TYPE_SCE;
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      break;
  }
}

static void Em2a_cri_br(ENEMY_WORK *pEm) {
}

static void Em2a_cri(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;
  SVECTOR Svec;
  SVECTOR Bpos;
  VECTOR Vec;
  short Dir;
  short Flg;

  pParts = pEm->pSin_parts_ptr;
  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
  Flg = Cdir_ck(PL, pEm);
  if (Flg) {
    Svec.vx = 1600;
    Svec.vz = 300;
  } else {
    Svec.vx = 2000;
    Svec.vz = 270;
    Approach_one(&pEm->Pos_y, PL->Pos_y + 130, 1);
  }
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Be_flg |= BE_NO_SCA | BE_NO_OBA;
      pEm->Routine_2++;
    case 1:
      pEm->Move_no = 2;
      pEm->Routine_2 += Mot_play_sp(pEm, 2, 3, 0);
      Rot_vector(pEm->Cdir_y, &Svec, &Svec);
      Vec.vx = pEm->Pos_x + Svec.vx;
      Vec.vz = pEm->Pos_z + Svec.vz;
      Approach((VECTOR *)&PL->Pos_x, &Vec, 300);
      pEm->Pos_y += 25;
      Goto01(pEm, Dir + 96, 48);
      if (++pEm->Timer0 > 6) {
        pEm->Move_cnt = 9;
        pEm->Routine_2++;
      }
      break;
    case 2:
      pEm->Move_no = 12;
      pEm->Routine_2 += Mot_play(pEm, 12, 3, 0);
      if (pEm->Move_cnt == 63) {
        pEm->Routine_2++;
      }
      Rot_vector(pEm->Cdir_y, &Svec, &Svec);
      Vec.vx = pEm->Pos_x + Svec.vx;
      Vec.vz = pEm->Pos_z + Svec.vz;
      Approach((VECTOR *)&PL->Pos_x, &Vec, 250);
      if (pEm->Move_cnt == 50) {
        Snd_se_enem(2, pEm);
        Bpos.vx = pParts[12].Workm.t[0];
        Bpos.vy = pParts[12].Workm.t[1];
        Bpos.vz = pParts[12].Workm.t[2];
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2800), 0, &GsIDMATRIX, &Bpos);
      }
      if (pEm->Move_cnt == 47) {
        Snd_se_enem(2, pEm);
      }
      if (pEm->Move_cnt == 45) {
        Rumble_pulse(4, 0);
        Rumble_set(10, 255, 0);
        Rumble_ramp(8, 255, 40, 10);
        Rumble_pulse(3, 46);
        Rumble_ramp(16, 200, 90, 46);
        Rumble_ramp(40, 100, 40, 62);
      }
      break;
    case 3:
      Goto01(pEm, Dir + 96, 48);
      pEm->Routine_2 += Mot_play(pEm, 13, 3, 0);
      if (pEm->Move_cnt == 149) {
        pEm->Move_cnt = 116;
      }
      break;
  }
}

static void Em2a_612_br(ENEMY_WORK *pEm) {
}

static void Em2a_612(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Attribute |= 0x80;
      pEm->Sce_free0 = 0;
      pEm->Routine_2++;
      Mot_play_sp(pEm, 0, 0, 0);
      pEm->Be_flg |= BE_NO_SCA;
    case 1:
      if (!pEm->Sce_free0) {
        break;
      }
      pEm->Routine_2++;
    case 2:
      Mot_play_sp(pEm, 0, 0, 0);
      if (pEm->Sce_free0 == 2) {
        pEm->Routine_2++;
      }
      break;
  }
}

static void Em2a_turn_br(ENEMY_WORK *pEm) {
}

static void Em2a_turn(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;

  Dir = Direction_ck(PL->Pos_x, PL->Pos_z, pEm->Pos_x, pEm->Pos_z);
  switch (pEm->Routine_2) {
    case 0:
      if (G.Cbuf_id) {
        Mot_play_sp(pEm, 1, 15, 0);
      }
      Goto01(pEm, Dir, 8);
      break;
  }
}

static void Em2a_pl_dm_c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pEnemy;
  short Dir;

  pEnemy = pEm->pEnemy_ptr;
  Dir = Cdir_ck(pEm, pEnemy);
  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32((pEm->Routine_1 & 1) + 3 + (3 << 16));
      pEm->Be_flg |= BE_NO_SCA | BE_NO_OBA;
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      Snd_se_stad((Dir + 1) << 16 | 0x4000000 | 1, &pEm->Pos_x);
      pEm->Neck_flg |= NECK_FORWARD;
    case 1:
      if (Dir) {
        Goto00_r(pEm, pEnemy->Pos_x, pEnemy->Pos_z, 64);
      } else {
        Goto00(pEm, pEnemy->Pos_x, pEnemy->Pos_z, 64);
      }
      if (pEm->Move_cnt > 5) {
        if (G.Cbuf_id) {
          (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
        }
      } else {
        (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      }
      if (pEm->Move_cnt == 26) {
        pEm->Routine_2++;
      }
      break;
    case 2:
      if (PL->Life >= 0) {
        Snd_se_stad((Dir + 1) << 16 | 0x4000000 | 1, &pEm->Pos_x);
      }
      SET_MOTION(pEm, 0, 16, 3, 0);
      pEm->Routine_2++;
    case 3:
      if (Dir) {
        Goto00_r(pEm, pEnemy->Pos_x, pEnemy->Pos_z, 16);
      } else {
        Goto00(pEm, pEnemy->Pos_x, pEnemy->Pos_z, 16);
      }
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr,
                                          JOINT_BLEND(4));
      break;
    case 4:
      if (++pEm->Timer0 > 35) {
        pEm->Routine_2++;
      }
      break;
    case 5:
      if (PL->Life >= 0) {
        Snd_se_stad((Dir + 1) << 16 | 0x4000000 | 1, &pEm->Pos_x);
      }
      SET_MOTION(pEm, 5, 0, 3, 0);
      pEm->Routine_2++;
    case 6:
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr,
                                          JOINT_BLEND(4));
      if (pEm->Move_cnt == 12) {
        pEm->Routine_2++;
      }
      break;
  }
}

static inline void Em2a_damage_ck(ENEMY_WORK *pEm) {
  if (pEm->Life < 20000) {
    pEm->Damage_no = 3;
  } else if (S_rnd(4, &EM2A_FP(pEm)->Buf0, &EM2A_FP(pEm)->Buf1)) {
    if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
      pEm->Damage_no = 1;
    } else {
      pEm->Damage_no = 0;
    }
  } else {
    switch (EM2A_FP(pEm)->Dm_wep) {
      case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8: case 9: case 10:
      case 11: case 12: case 13: case 14: case 15: case 16: case 17: case 18: case 19:
        break;
    }
    pEm->Damage_no = 4;
  }
}

static void Em2a_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 != 0xff) {
    EM2A_FP(pEm)->Dm_wep = pEm->Routine_1;
    Dm_eff(pEm);
    pEm->Routine_1 = 0xff;
    Em2a_damage_ck(pEm);
  }
  (*Em2a_damage[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em2a_dm_f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Timer0 = Rnd() & 1;
    case 1:
      pEm->Routine_3 += Mot_play_sp(pEm, pEm->Timer0 + 4, 15, 0);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 8);
      break;
    case 2:
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      break;
  }
}

static void Em2a_dm_b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 += Mot_play_sp(pEm, 9, 15, 0);
      break;
    case 1:
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      break;
  }
}

static void Em2a_dm_down(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      Em_dead_flg_on(pEm);
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Type |= TYPE_SCE;
      pEm->Sce_free0 = 0;
      pEm->Routine_3++;
    case 1:
      pEm->Routine_3 += Mot_play_sp(pEm, 10, 15, 0);
      break;
    case 2:
      pEm->Be_flg |= BE_NO_OBA;
      if (pEm->Sce_free0) {
        pEm->Sce_free0 = 0;
        pEm->Routine_3 = 3;
      }
      break;
    case 3:
      pEm->Move_cnt = 0;
      Mot_play(pEm, 11, 0, 0);
      if (pEm->Sce_free0) {
        pEm->Routine_3++;
      }
      break;
    case 4:
      pEm->Routine_3 += Mot_play(pEm, 11, 0, 0);
      break;
    case 5:
      break;
  }
}

static void Em2a_dm_no(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
  if (pEm->Routine_0 == 1) {
    (*Em2a_mv[pEm->Routine_1])(pEm, Kan, Seq);
  } else {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
  }
}

static inline void Em2a_die_ck(ENEMY_WORK *pEm) {
  pEm->Damage_no = 0;
}

static void Em2a_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 != 0xff) {
    pEm->Routine_1 = 0xff;
    Em2a_die_ck(pEm);
  }
  (*Em2a_die[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em12a_Pldamage(ENEMY_WORK *pEm, ulong *pKan, ulong *pSeq) {
  (*Em2a_pldm_tbl[pEm->Routine_1])(pEm, pKan, pSeq);
}

static void Em2a_pl_dm(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong End;

  switch (pEm->Routine_2) {
    case 0:
      Snd_se_stad(0x4000001 | 1 << 16, &pEm->Pos_x);
      SET_MOTION(pEm, 2, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_x = -600;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
    case 1:
      if (!pEm->Hokan_flg) {
        pEm->Routine_2 = 2;
      }
      Add_speedXZ(pEm, 0);
      (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, JOINT_BLEND(4));
      pEm->Spd_x += 112;
      break;
    case 2:
      SET_MOTION(pEm, 3, 0, 3, 0);
      pEm->Routine_2 = 3;
    case 3:
      Add_speedXZ(pEm, 0);
      End = Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, JOINT_BLEND(4));
      End += Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, JOINT_BLEND(4));
      pEm->Routine_2 += End;
      pEm->Spd_x += 15;
      if (pEm->Spd_x > 0) {
        pEm->Spd_x = 0;
      }
      break;
    case 4:
      SET_ROUTINE(pEm, 1, 0, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
      break;
  }
}

static void Em2a_pl_dm_b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong End;

  switch (pEm->Routine_2) {
    case 0:
      Snd_se_stad(0x4000001 | 2 << 16, &pEm->Pos_x);
      SET_MOTION(pEm, 4, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_x = 500;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
    case 1:
      Add_speedXZ(pEm, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr,
                                          JOINT_BLEND(4));
      if (pEm->Hokan_flg) {
        pEm->Spd_x -= 30;
      } else {
        pEm->Spd_x -= 60;
      }
      if (pEm->Spd_x < 0) {
        pEm->Spd_x = 0;
      }
      break;
    case 2:
    case 4:
      SET_MOTION(pEm, 1, 0, 3, 0);
      pEm->Routine_2 = 5;
      pEm->Damage_cnt = 0;
    case 5:
      End = Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, JOINT_BLEND(4));
      End += Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, JOINT_BLEND(4));
      if (End) {
        pEm->Routine_2 = 6;
        SET_MOTION(pEm, 6, 0, 3, 0);
      }
      break;
    case 3:
      break;
    case 6:
      if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10000 | JOINT_BLEND(4))) {
        SET_ROUTINE(pEm, 1, 0, 0, 0);
        pEm->Damage_cnt = 0;
        pEm->Neck_flg &= ~NECK_FORWARD;
      }
      break;
  }
}

static void Em2a_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Em2a_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void (*Em2a_routine_0[8])() = {
  Em2a_Init, Em2a_Move, Em2a_Damage, Em2a_Die, Em2a_Scenario, 0, 0, Em2a_Dead,
};
static void (*Em2a_mv_br[19])() = {
  Em2a_taiki_br,  Em2a_walk_br, Em2a_walkf_br, Em2a_att_c_br, Em2a_att2_r_br, Em2a_att2_l_br, Em2a_att_w_br,
  Em2a_att_t_br,  Em2a_att_cf_br, Em2a_117_br, Em2a_30a_br,   Em2a_602_br,    Em2a_507_br,    Em2a_604l_br,
  Em2a_604c_br,   Em2a_20d_br,  Em2a_cri_br,   Em2a_612_br,   Em2a_turn_br,
};
static void (*Em2a_mv[19])() = {
  Em2a_taiki,  Em2a_walk,  Em2a_walkf, Em2a_att_c, Em2a_att2_r, Em2a_att2_l, Em2a_att_w,
  Em2a_att_t,  Em2a_att_cf, Em2a_117,  Em2a_30a,   Em2a_602,    Em2a_507,    Em2a_604l,
  Em2a_604c,   Em2a_20d,   Em2a_cri,   Em2a_612,   Em2a_turn,
};
static void (*Em2a_damage[5])() = {
  Em2a_dm_f, Em2a_dm_b, 0, Em2a_dm_down, Em2a_dm_no,
};
static void (*Em2a_die[1])() = {
  0,
};
static void (*Em2a_pldm_tbl[4])() = {
  Em2a_pl_dm, Em2a_pl_dm_b, Em2a_pl_dm_c, 0,
};
