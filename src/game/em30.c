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

/* Em30: G, first form (the big arm and the eye on the shoulder). */

typedef struct EM30_FREE {
  uchar Dm_timer0;         /* 0x00 */
  uchar Dm_cnt;            /* 0x01 */
  uchar At_timer;          /* 0x02 */
  uchar Nige;              /* 0x03 */
  ushort Etc_flg;          /* 0x04 */
  char Iki_timer;          /* 0x06 */
  char Me_timer1;          /* 0x07 */
  uchar Me_r_0;            /* 0x08 */
  uchar Me_r_1;            /* 0x09 */
  short Me_timer0;         /* 0x0A */
  uchar K_timer;           /* 0x0C */
  uchar K_seq;             /* 0x0D */
  uchar K_zan;             /* 0x0E */
  uchar Mg_rout0;          /* 0x0F */
  char Mg_timer0;          /* 0x10 */
  short Mg_dir;            /* 0x12 */
  uchar Fire_c;            /* 0x14 */
} EM30_FREE;

typedef struct EM30_ME4_T {
  uchar v[15];
} EM30_ME4_T;

typedef struct EM30_ME3_T {
  uchar v[7];
} EM30_ME3_T;

#define EM30_FP(pEm) ((EM30_FREE *)&(pEm)->Free)

/* EM30_FREE.Etc_flg */
#define EM30_ETC_ENRAGED 0x1
#define EM30_ETC_DM_DECAY 0x2
#define EM30_ETC_LOW_LIFE 0x4
#define EM30_ETC_FLEEING 0x8
#define EM30_ETC_DEAD 0x10
#define EM30_ETC_SWING2_NEXT 0x20
#define EM30_ETC_NO_SEQ_SOUND 0x40
#define EM30_ETC_FLINCHING 0x80

typedef void (*EM30_FUNC)(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
typedef void (*EM30_BR_FUNC)(ENEMY_WORK *pEm);
typedef void (*EM30_PFUNC)(ENEMY_WORK *pEm, PARTS_W *pP_ptr);

MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);

static void Em30_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_Move_type05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv00_br(ENEMY_WORK *pEm);
static void Em30_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv01_br(ENEMY_WORK *pEm);
static void Em30_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv02_br(ENEMY_WORK *pEm);
static void Em30_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv03_br(ENEMY_WORK *pEm);
static void Em30_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv04_br(ENEMY_WORK *pEm);
static void Em30_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv05_br(ENEMY_WORK *pEm);
static void Em30_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv06_br(ENEMY_WORK *pEm);
static void Em30_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv07_br(ENEMY_WORK *pEm);
static void Em30_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv08_br(ENEMY_WORK *pEm);
static void Em30_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv09_br(ENEMY_WORK *pEm);
static void Em30_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv0a_br(ENEMY_WORK *pEm);
static void Em30_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_san(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_san_mv00(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_san_mv01(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_san_mv02(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_mv0b_br(ENEMY_WORK *pEm);
static void Em30_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_mv0c_br(ENEMY_WORK *pEm);
static void Em30_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_firedm(ENEMY_WORK *pEm);
static void Em30_ryudm(ENEMY_WORK *pEm);
static void Em30_bomdm(ENEMY_WORK *pEm);
static void Em30_rocketdm(ENEMY_WORK *pEm);
static void Em30_spdm(ENEMY_WORK *pEm);
static void Em30_mgdm(ENEMY_WORK *pEm);
static void Em30_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldamege_Em130(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldie_Em130(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em30_core_me_mv(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_kuchi_mv(ENEMY_WORK *pEm, PARTS_W *pP_ptr, uchar *pK_tbl);
static void Em30_core_me_sa(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_core_mv00(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_core_mv01(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_core_mv02(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_syoku(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em30_hand(ENEMY_WORK *pEm, MATRIX *pM);

extern EM30_FUNC Em30_Move_type[6];
extern EM30_BR_FUNC Em30_mv_br_type00[14];
extern EM30_FUNC Em30_mv_type00[14];

extern short Em30_dest[2][2];
extern short Em30_dest303[5][2];

static EM30_FUNC Em30_routine_0[8] = {
  Em30_Init, Em30_Move, Em30_Damage, Em30_Die, Em30_Scenario, 0, 0, Em30_Dead,
};
char Em30_me_tate = 0;
char Em30_me_yoko = 0;
short Em30_me_tate_mv = 0;
short Em30_me_yoko_mv = 0;
short Em30_me_tate_a = 0;
short Em30_me_yoko_a = 0;
char Em30_me_tate_d = 0;
char Em30_me_yoko_d = 0;

void Em130(ENEMY_WORK *pEm) {
  VECTOR Pos;
  short Neck;
  PARTS_W *pP_ptr;

  Pos = *(VECTOR *)&PL->Pos_x;
  if (EM30_FP(pEm)->Etc_flg & EM30_ETC_FLEEING) {
    if (G.Room_no != 3) {
      Pos.vx = Em30_dest[EM30_FP(pEm)->Nige & 0xf][0];
      Pos.vz = Em30_dest[EM30_FP(pEm)->Nige & 0xf][1];
    } else {
      Pos.vx = Em30_dest303[EM30_FP(pEm)->Nige & 0xf][0];
      Pos.vz = Em30_dest303[EM30_FP(pEm)->Nige & 0xf][1];
    }
  }
  Root_ck(pEm, &Pos, 0, 0);
  if (!(G.Stop_flg & STOP_ENEMY)) {
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    if (EM30_FP(pEm)->Etc_flg & EM30_ETC_DM_DECAY && EM30_FP(pEm)->Dm_timer0-- == 0) {
      if (EM30_FP(pEm)->Dm_cnt) {
        EM30_FP(pEm)->Dm_cnt--;
      }
      EM30_FP(pEm)->Dm_timer0 = 15;
      if (!EM30_FP(pEm)->Dm_cnt) {
        EM30_FP(pEm)->Etc_flg &= ~EM30_ETC_DM_DECAY;
      }
    }
    if (EM30_FP(pEm)->Etc_flg & EM30_ETC_LOW_LIFE) {
      EM30_FP(pEm)->Etc_flg |= EM30_ETC_ENRAGED;
    }
    if (EM30_FP(pEm)->At_timer) {
      EM30_FP(pEm)->At_timer--;
    }
    if (EM30_FP(pEm)->Fire_c) {
      EM30_FP(pEm)->Fire_c--;
    }
    EM30_FP(pEm)->Iki_timer++;
    EM30_FP(pEm)->Iki_timer &= 0x3f;
    Em30_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
    Em30_mgdm(pEm);
    pEm->pEnemy_ptr = PL;
    Rot_neck_em_n(pEm, pEm->Cdir_y, &Neck);
    Neck &= 0xfff;
    if (Neck > 0x800) {
      Neck -= 0xfff;
    }
    pP_ptr = &pEm->pSin_parts_ptr[3];
    pP_ptr->Cdir_y += Neck;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
    pP_ptr->Cdir_y -= Neck;
    Em30_core_me_mv(pEm, &pEm->pSin_parts_ptr[4]);
    Em30_core_me_sa(pEm, &pEm->pSin_parts_ptr[4]);
    if (!(EM30_FP(pEm)->Etc_flg & EM30_ETC_NO_SEQ_SOUND)) {
      Em_seq_sound(pEm);
    }
    Oba_ck_em(pEm);
    Sca_ck_em(pEm, 0x400);
  }
}

short Em30_dest[2][2] = {
  {-8800, -8000},
  {-8800, 1200},
};
short Em30_dest303[5][2] = {
  {-25000, -25400},
  {-12200, -25300},
  {-17800, -19700},
  {-23600, -14500},
  {-12300, -14500},
};

static void Em30_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  PARTS_W *pO_ptr;
  ulong i;
  ulong Tmp;
  EM30_ME4_T Me4 = {{14, 19, 22, 24, 25, 26, 27, 35, 36, 37, 38, 39, 40, 42, 50}};

  pP_ptr = pP_ptr;
  pP_ptr = pP_ptr;
  pP_ptr = pP_ptr;
  pP_ptr = pP_ptr;
  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  if (G.System_flg & SYS_US) {
    pEm->Life = 500;
    if (G.System_flg & SYS_EASY) {
      pEm->Life = 400;
    }
  } else {
    pEm->Life = 500;
    if (G.System_flg & SYS_EASY) {
      pEm->Life = 400;
    }
  }
  if (Hard_flg) {
    pEm->Life = 800;
  }
  pEm->D_life_u = -126;
  pEm->D_life_c = -126;
  pEm->D_life_d = -126;
  pP_ptr = &pEm->pSin_parts_ptr[3];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 3;
  NECK_FP(pP_ptr)->N_rot_y = 0;
  NECK_FP(pP_ptr)->N_rot_z = 0;
  NECK_FP(pP_ptr)->Add_dir_y = 32;
  NECK_FP(pP_ptr)->Add_dir_z = 32;
  NECK_FP(pP_ptr)->L_rot_y = 612;
  NECK_FP(pP_ptr)->L_rot_z = 312;
  EM30_FP(pEm)->Dm_timer0 = 0;
  EM30_FP(pEm)->Dm_cnt = 0;
  EM30_FP(pEm)->At_timer = 0;
  EM30_FP(pEm)->Etc_flg = 0;
  EM30_FP(pEm)->Iki_timer = 0;
  EM30_FP(pEm)->Me_r_0 = 0;
  EM30_FP(pEm)->Me_r_1 = 0;
  EM30_FP(pEm)->Mg_rout0 = 0;
  EM30_FP(pEm)->Fire_c = 0;
  Em30_me_tate = 0;
  Em30_me_yoko = 0;
  Em30_me_tate_mv = 0;
  Em30_me_yoko_mv = 0;
  Em30_me_tate_a = 0;
  Em30_me_yoko_a = 0;
  Em30_me_tate_d = 0;
  Em30_me_yoko_d = 0;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -1500;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 800;
  pEm->Atd[0].At_h = 1500;
  pEm->Atd[0].At_d = 800;
  pEm->Atd[0].W = 800;
  pEm->Atd[0].D = 800;
  pEm->Eff_at_r = 500;
  pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
  SET_MOTION(pEm, 0, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x2bc0320, 0, (VECTOR *)pEm->pSin_parts_ptr->Workm.t);
  G.pPldamage_Em[pEm->Id - 16] = (void *)Pldamege_Em130;
  G.pPldie_Em[pEm->Id - 16] = (void *)Pldie_Em130;
  pEm->Be_flg |= BE_NO_PUSH;
  pP_ptr = &pEm->pSin_parts_ptr[16];
  pP_ptr->Be_flg |= PARTS_HIDE;
  pP_ptr = &pEm->pSin_parts_ptr[17];
  pO_ptr = &pEm->pSin_parts_ptr[6];
  pP_ptr->Be_flg = 0;
  pP_ptr->pSuper = &pO_ptr->Workm;
  pP_ptr->pOya_parts = (ulong *)pO_ptr;
  pP_ptr->Pos_x = 12;
  pP_ptr->Pos_y = 134;
  pP_ptr->Pos_z = 30;
  pP_ptr->Cdir_x = -200;
  pP_ptr->Cdir_y = 0;
  pP_ptr->Cdir_z = 0;
  RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
  pP_ptr = &pEm->pSin_parts_ptr[18];
  pP_ptr->Be_flg = 0;
  if ((pEm->Type & 0xfff) == 1) {
    pEm->Routine_1 = 1;
    return;
  }
  if ((pEm->Type & 0xfff) == 3) {
    pEm->Routine_1 = 12;
    pEm->Type &= ~0xfff;
    return;
  }
  pEm->Routine_1 = 10;
  pEm->Type |= TYPE_SCE;
  pEm->Parts0_pos_y = 3768;
  pP_ptr = &pEm->pSin_parts_ptr[1];
  SA_RATE(pP_ptr, 0) = 0x1000;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  SA_RATE(pP_ptr, 0) = 0x1000;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  SA_RATE(pP_ptr, 0) = 0x1000;
  SA_RATE(pP_ptr, 1) = 0;
  Sa_parts_allmv(pEm, pP_ptr);
  Sa_parts_offset_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  SA_RATE(pP_ptr, 0) = 0x1000;
  Sa_parts_allmv(pEm, pP_ptr);
  i = 16;
  pP_ptr = pEm->pSin_parts_ptr;
  do {
    pP_ptr->Be_flg |= PARTS_SCALE;
    pP_ptr->Size_x = 3112;
    pP_ptr->Size_y = 3768;
    pP_ptr->Size_z = 3112;
    pP_ptr++;
  } while (--i != 0);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  pP_ptr->Be_flg &= ~PARTS_SCALE;
  pP_ptr = &pEm->pSin_parts_ptr[2];
  pP_ptr->Be_flg &= ~PARTS_SCALE;
  pP_ptr = &pEm->pSin_parts_ptr[4];
  pP_ptr->Be_flg &= ~PARTS_SCALE;
  pP_ptr = &pEm->pSin_parts_ptr[5];
  pP_ptr->Be_flg &= ~PARTS_SCALE;
  pP_ptr = &pEm->pSin_parts_ptr[6];
  pP_ptr->Be_flg &= ~PARTS_SCALE;
  pP_ptr = &pEm->pSin_parts_ptr[16];
  pP_ptr->Be_flg |= PARTS_HIDE;
  pO_ptr = &pEm->pSin_parts_ptr[6];
  Tmp = pO_ptr->pTmd;
  pO_ptr->pTmd = pP_ptr->pTmd;
  pP_ptr->pTmd = Tmp;
  Tmp = pO_ptr->pTmd2;
  pO_ptr->pTmd2 = pP_ptr->pTmd2;
  pP_ptr->pTmd2 = Tmp;
  Tmp = pO_ptr->pPacket;
  pO_ptr->pPacket = pP_ptr->pPacket;
  pP_ptr->pPacket = Tmp;
  Tmp = pO_ptr->pPacket2;
  pO_ptr->pPacket2 = pP_ptr->pPacket2;
  pP_ptr->pPacket2 = Tmp;
  if (G.pEnemy[2]->Be_flg) {
    pP_ptr = &pEm->pSin_parts_ptr[18];
    pO_ptr = &G.pEnemy[2]->pSin_parts_ptr[8];
    pP_ptr->pSuper = &pO_ptr->Workm;
    pP_ptr->pOya_parts = (ulong *)pO_ptr;
    pP_ptr->Pos_x = 235;
    pP_ptr->Pos_y = -183;
    pP_ptr->Pos_z = 0;
    if (G.pEnemy[2]->Id == 0x44) {
      pP_ptr->Pos_x = 246;
      pP_ptr->Pos_y = -251;
      pP_ptr->Pos_z = 0;
    }
  }
  if ((pEm->Type & 0xfff) == 2) {
    pP_ptr = &pEm->pSin_parts_ptr[17];
    pP_ptr->Be_flg = PARTS_ON;
    pEm->Routine_1 = 11;
    pP_ptr->Be_flg |= PARTS_SCALE;
    pP_ptr->Size_x = 0x1000;
    pP_ptr->Size_y = 0x1000;
    pP_ptr->Size_z = 0;
    pP_ptr = &pEm->pSin_parts_ptr[18];
    pP_ptr->Be_flg = PARTS_ON;
    pP_ptr->Be_flg |= PARTS_SCALE;
    pP_ptr->Be_flg |= PARTS_HIDE;
    pP_ptr->Size_x = 0x1000;
    pP_ptr->Size_y = 0x1000;
    pP_ptr->Size_z = 0x1000;
    pEm->Timer3 = 0;
    SA_RATE(pP_ptr, 0) = 0;
    SA_RATE(pP_ptr, 1) = 0x1000;
    pEm->Type |= TYPE_SCE;
    SET_MOTION(pEm, 20, 0, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  }
  if ((pEm->Type & 0xfff) == 5) {
    pP_ptr = &pEm->pSin_parts_ptr[18];
    pP_ptr->pSuper = &pEm->pSin_parts_ptr->Workm;
    pP_ptr->pOya_parts = (ulong *)pEm->pSin_parts_ptr;
    pP_ptr->Be_flg = PARTS_ON;
    SA_RATE(pP_ptr, 0) = 0x1000;
    SA_RATE(pP_ptr, 1) = 0;
    Sa_parts_allmv(pEm, pP_ptr);
    pP_ptr->Pos_x = 0;
    pP_ptr->Pos_y = 0;
    pP_ptr->Pos_z = 0;
    pEm->Routine_1 = 0;
    pEm->Be_flg |= BE_NO_SCA | BE_NO_OBA;
    pEm->pKage_work->Use = 0;
    i = 16;
    pP_ptr = pEm->pSin_parts_ptr;
    do {
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr++;
    } while (--i != 0);
  }
  if ((pEm->Type & 0xfff) == 4) {
    pEm->Routine_1 = 13;
    pEm->Type &= ~0xfff;
    return;
  }
}

static void Em30_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em30_Move_type[pEm->Type & 0x3f](pEm, Kan, Seq);
}

static void Em30_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em30_mv_br_type00[pEm->Routine_1](pEm);
  Em30_mv_type00[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em30_Move_type05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em30_syoku(pEm, &pEm->pSin_parts_ptr[18]);
}

static void Em30_mv00_br(ENEMY_WORK *pEm) {
  ulong LL;
  short Ck1;
  short Ck2;

  LL = pEm->L_pl;
  Ck1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1024);
  Ck2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 800);
}

static void Em30_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 31, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      pEm->Timer3 = 1;
      pEm->Timer2 = 1;
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      i = 16;
      pP_ptr = pEm->pSin_parts_ptr;
      do {
        pP_ptr->Size_x += pEm->Timer3 * 35;
        pP_ptr->Size_y += pEm->Timer3 * 35;
        pP_ptr->Size_z += pEm->Timer3 * 35;
        pP_ptr++;
      } while (--i != 0);
      pEm->Parts0_pos_y += pEm->Timer3 * 16;
      pP_ptr = &pEm->pSin_parts_ptr[1];
      SA_RATE(pP_ptr, 0) -= pEm->Timer3 * 200;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[2];
      SA_RATE(pP_ptr, 0) -= pEm->Timer3 * 200;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[5];
      SA_RATE(pP_ptr, 0) -= pEm->Timer3 * 200;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[4];
      SA_RATE(pP_ptr, 0) -= pEm->Timer3 * 200;
      SA_RATE(pP_ptr, 1) += pEm->Timer3 * 200;
      if (SA_RATE(pP_ptr, 0) < 0) {
        pEm->Timer3 *= -1;
      }
      if (SA_RATE(pP_ptr, 0) > 4096) {
        pEm->Timer3 *= -1;
      }
      Sa_parts_allmv(pEm, pP_ptr);
      Sa_parts_offset_allmv(pEm, pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[1];
      SA_RATE(pP_ptr, 0) -= pEm->Timer3 * 200;
      Sa_parts_allmv(pEm, pP_ptr);
      break;
  }
}

static void Em30_mv01_br(ENEMY_WORK *pEm) {
  ulong LL;
  short Ck1;
  short Ck2;
  short Ck0;

  LL = pEm->L_pl;
  Ck0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1524);
  Ck1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 624);
  Ck2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 824);
  if (Ck2 == 0 && LL < 1500) {
    SET_ROUTINE(pEm, 1, 5, 0, 0);
    if (EM30_FP(pEm)->At_timer < 10 && (Rnd() & 1)) {
      SET_ROUTINE(pEm, 1, 3, 0, 0);
    }
  }
  if (EM30_FP(pEm)->At_timer == 0 && PL->Damage_cnt == 0) {
    if (Ck2 == 0 && LL < 3000 && LL > 1800) {
      SET_ROUTINE(pEm, 1, 2, 0, 0);
      if (EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED && (Rnd() & 3)) {
        SET_ROUTINE(pEm, 1, 7, 0, 0);
      }
      if (EM30_FP(pEm)->Etc_flg & EM30_ETC_SWING2_NEXT) {
        SET_ROUTINE(pEm, 1, 7, 0, 0);
      }
    }
    if (Ck1 == 0 && LL < 2500 && LL > 1800 && !(Rnd() & 3)) {
      SET_ROUTINE(pEm, 1, 7, 0, 0);
    }
    if (Ck2 == 0 && LL < 1800) {
      SET_ROUTINE(pEm, 1, 3, 0, 0);
    }
  }
  if (PL->Damage_cnt && LL < 3000) {
    SET_ROUTINE(pEm, 1, 4, 0, 0);
  }
}

static void Em30_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 31, 0);
      if (EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED) {
        SET_MOTION(pEm, 12, 0, 31, 0);
      }
      pEm->Routine_2 = 1;
    case 1:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 824)) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Hokan_flg > 15) {
        pEm->Spd_x >>= 1;
      }
      if (Hit_ck_point4((VECTOR *)&pEm->Pos_x, G.Cccut) == 0) {
        pEm->Spd_x += 40;
      }
      if (Joint_move(pEm, Kan, Seq, 0x80) && (Rnd() & 3) == 0) {
        Snd_se_enem(7, pEm);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em30_mv02_br(ENEMY_WORK *pEm) {
}

short Em30_hani[2][4] = {
  {-12000, -17000, 6200, 19400},
  {-18100, -1400, 5200, 6300},
};
short Em30_hani303[5][4] = {
  {-25500, -26500, 4100, 2700},
  {-14100, -26600, 3000, 2500},
  {-19200, -21400, 2700, 3800},
  {-25300, -15600, 3900, 2400},
  {-14500, -15600, 3400, 2700},
};
EM30_FUNC Em30_Move_type[6] = {
  Em30_Move_type00, Em30_Move_type00, Em30_Move_type00, Em30_Move_type00, Em30_Move_type00, Em30_Move_type05,
};
EM30_BR_FUNC Em30_mv_br_type00[14] = {
  Em30_mv00_br, Em30_mv01_br, Em30_mv02_br, Em30_mv03_br, Em30_mv04_br, Em30_mv05_br, Em30_mv06_br,
  Em30_mv02_br, Em30_mv07_br, Em30_mv08_br, Em30_mv09_br, Em30_mv0a_br, Em30_mv0b_br, Em30_mv0c_br,
};
EM30_FUNC Em30_mv_type00[14] = {
  Em30_mv00, Em30_mv01, Em30_mv02, Em30_mv03, Em30_mv04, Em30_mv05, Em30_mv06, Em30_mv02,
  Em30_mv07, Em30_mv08, Em30_mv09, Em30_mv0a, Em30_mv0b, Em30_mv0c,
};

static void Em30_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv0;
  SVECTOR Sv1;
  MATRIX M;
  uchar Ck;
  long Dir;
  uchar Em30_mv02_end[2] = {30, 20};
  ushort Em30_mv02_ikari[4][3] = {{15, 0, 256}, {3, 33, 1024}, {15, 0, 256}, {3, 17, 1024}};

  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no =
          Swap32((Em30_mv02_ikari[EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED][0] << 16) +
                 (Em30_mv02_ikari[EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED][1] << 8) + 4);
      if (EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED) {
        Snd_se_enem(3, pEm);
      }
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
      if (pEm->Routine_1 == 7) {
        *(ulong *)&pEm->Move_no =
            Swap32((Em30_mv02_ikari[(EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED) + 2][0] << 16) +
                   (Em30_mv02_ikari[(EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED) + 2][1] << 8) + 11);
        pEm->Timer2 = 1;
        EM30_FP(pEm)->Etc_flg &= ~EM30_ETC_SWING2_NEXT;
      }
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Timer3 = 0;
      pEm->Timer1 = 0;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Hokan_flg) {
        pEm->Spd_x >>= 1;
        pEm->Spd_z >>= 1;
      }
      if ((uchar)Joint_move(pEm, Kan, Seq, Em30_mv02_ikari[EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED][2])) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM30_FP(pEm)->At_timer = pEm->Timer1 + 30;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt > 5 && pEm->Move_cnt < Em30_mv02_end[pEm->Timer2] && pEm->Timer3 == 0) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
        if (pEm->L_pl > 3800 || Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1324)) {
          SET_ROUTINE(pEm, 1, 1, 0, 0);
          EM30_FP(pEm)->At_timer = 10;
          if (!(Rnd() & 3)) {
            SET_ROUTINE(pEm, 1, 8, 0, 0);
          }
        }
      }
      if (pEm->Timer2 == 0) {
        if (pEm->Move_cnt == 46 && (pEm->Timer3 == 0 || (Rnd() & 3) == 0)) {
          SET_MOTION(pEm, 8, 0, Em30_mv02_ikari[EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED][0], 0);
          pEm->Timer3 = 1;
        }
      } else {
        if (pEm->Move_cnt == 30 && pEm->Timer3 == 0) {
          SET_MOTION(pEm, 8, 0, Em30_mv02_ikari[EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED][0], 0);
          pEm->Timer3 = 1;
        }
      }
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        PARTS_W *pP;

        Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
        if (pEm->Timer3 && Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1024)) {
          pEm->Cdir_y += 128;
        }
        Sv0.vx = 500;
        Sv0.vy = 387;
        Sv0.vz = 0;
        Sv1.vx = 1100;
        Sv1.vy = 387;
        Sv1.vz = 0;
        Em30_hand(pEm, &M);
        if ((L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 900, &Sv0) || L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 900, &Sv1)) &&
            PL->Damage_cnt == 0) {
          Dir = (short)(Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z) - 1024);
          Ck = 0;
          if (((PL->Cdir_y - (short)Dir + 1024) & 0xfff) < 2048) {
            Ck = 1;
          }
          if (pEm->Timer3) {
            Ck ^= 1;
            Dir -= 2048;
          }
          if (Hard_flg) {
            Pl_life_down(45, 1);
          } else {
            Pl_life_down(30, 1);
          }
          if (pEm->Timer2 == 0) {
            SET_ROUTINE(PL, 2, Ck + 4, 0, 0);
            if (!Ck) {
              PL->Cdir_y = Dir + 2048 - (Ck << 11);
            }
          } else {
            SET_ROUTINE(PL, 2, Ck + 4, 0, 0);
            if (!Ck && pEm->Timer3 == 0) {
              SET_ROUTINE(PL, 2, 5, 1, 0);
              PL->Move_no = 5;
              PL->Move_cnt = 5;
              PL->Hokan_flg = 3;
              PL->Spd_x = 150;
              PL->Spd_y = 0;
              PL->Spd_z = 0;
            } else if (pEm->Timer3 && !Ck) {
              PL->Cdir_y = Dir + 2048 - (Ck << 11);
            }
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          pEm->Timer3 = 1;
          EM30_FP(pEm)->Etc_flg &= ~EM30_ETC_ENRAGED;
          Snd_se_enem(6, pEm);
          pEm->Timer1 = 15;
          Rumble_pulse(2, 0);
          Rumble_set(6, 250, 0);
        }
        Sv0.vx = 800;
        Sv0.vy = 387;
        Sv0.vz = 0;
        ApplyMatrixSV(&M, &Sv0, &Sv0);
        M.t[0] = M.t[0] + Sv0.vx;
        M.t[1] += Sv0.vy + 150;
        M.t[2] = M.t[2] + Sv0.vz;
        Sca_get_ground((VECTOR *)M.t, 400, 0x8000, 1);
        if (Ground_in_flg) {
          SET_ROUTINE(pEm, 1, 6, 0, 0);
          EM30_FP(pEm)->At_timer = 30;
          pP = &pEm->pSin_parts_ptr[6];
          Sv0.vx = 800;
          Sv0.vy = 387;
          Sv0.vz = 0;
          pP->Workm = M;
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP->Workm, &Sv0);
          Sv0.vx += 64 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP->Workm, &Sv0);
          Sv0.vy += 128 - (Rnd() & 0xff);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP->Workm, &Sv0);
          Sv0.vz += 64 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP->Workm, &Sv0);
        }
      }
      break;
  }
}

static void Em30_mv03_br(ENEMY_WORK *pEm) {
}

static void Em30_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv0;
  SVECTOR Sv1;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 15, 0);
      if (EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED) {
        SET_MOTION(pEm, 2, 10, 15, 0);
      }
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 = 1;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 8);
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM30_FP(pEm)->At_timer = 15;
      }
      Add_speedXZ(pEm, 0);
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
        Sv0.vx = 500;
        Sv0.vy = 387;
        Sv0.vz = 0;
        Sv1.vx = 1000;
        Sv1.vy = 387;
        Sv1.vz = 0;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        if ((L_pos_ckXZM(&pP_ptr->Workm, (VECTOR *)&PL->Pos_x, 800, &Sv0) ||
             L_pos_ckXZM(&pP_ptr->Workm, (VECTOR *)&PL->Pos_x, 800, &Sv1)) &&
            !PL->Damage_cnt) {
          if (Us_flg == 0) {
            if (Hard_flg) {
              Pl_life_down(20, 1);
            } else {
              Pl_life_down(15, 1);
            }
          } else {
            Pl_life_down(20, 1);
          }
          SET_ROUTINE(PL, 2, 5, 1, 0);
          PL->Move_no = 5;
          PL->Move_cnt = 5;
          PL->Hokan_flg = 3;
          PL->Spd_x = 150;
          PL->Spd_y = 0;
          PL->Spd_z = 0;
          PL->Neck_flg |= NECK_FORWARD;
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          EM30_FP(pEm)->Etc_flg &= ~EM30_ETC_ENRAGED;
          Snd_se_enem(6, pEm);
          Rumble_pulse(2, 0);
          Rumble_set(6, 250, 0);
        }
      }
      break;
  }
}

static void Em30_mv04_br(ENEMY_WORK *pEm) {
}

static void Em30_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv0;
  SVECTOR Sv1;
  MATRIX M;
  ulong LL;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 31, 0);
      if (EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED) {
        SET_MOTION(pEm, 12, 0, 31, 0);
      }
      pEm->Routine_2 = 1;
      pEm->Timer0 = 60;
      pEm->Timer1 = 90;
      pEm->Timer3 = 0;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
      Spd_get(pEm, Kan, Seq, 1);
      if (pEm->Hokan_flg > 20) {
        pEm->Spd_x >>= 1;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x10080);
      LL = pEm->L_pl;
      if (LL > 2400) {
        pEm->Spd_x >>= 1;
      }
      if (pEm->Timer0) {
        pEm->Timer0--;
      }
      if (pEm->Timer0 == 0 && LL > 2000 && LL < 3300 && !Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 256)) {
        pEm->Routine_2 = 2;
      }
      if (LL > 2000 && LL < 3300 && !Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 256)) {
        pEm->Timer3 = 1;
      }
      if (pEm->Timer1-- == 0) {
        if (pEm->Timer3 == 0) {
          SET_ROUTINE(pEm, 1, 1, 0, 0);
          if (!(Rnd() & 1)) {
            SET_ROUTINE(pEm, 1, 8, 0, 0);
          }
        } else {
          pEm->Routine_2 = 2;
        }
        EM30_FP(pEm)->At_timer = 10;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      SET_MOTION(pEm, 6, 0, 15, 0);
      if (EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED) {
        pEm->Move_cnt = 10;
      }
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 = 3;
      pEm->Timer3 = 0;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 4;
        if (pEm->Timer3 == 0) {
          SET_ROUTINE(pEm, 1, 1, 0, 0);
          EM30_FP(pEm)->At_timer = 10;
          if (!(Rnd() & 1)) {
            SET_ROUTINE(pEm, 1, 8, 0, 0);
          }
        }
      }
      Add_speedXZ(pEm, 0);
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        Em30_hand(pEm, &M);
        if (Get_le32(pEm->pNow_seq) & 0x10000) {
          Sca_get_ground((VECTOR *)M.t, 200, 0x8000, 1);
          if (Ground_in_flg) {
            SET_ROUTINE(pEm, 1, 6, 0, 0);
            EM30_FP(pEm)->At_timer = 30;
            pP_ptr = &pEm->pSin_parts_ptr[6];
            Sv0.vx = 800;
            Sv0.vy = 387;
            Sv0.vz = 0;
            pP_ptr->Workm = M;
            Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
            Sv0.vx += 64 - (Rnd() & 0x7f);
            Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
            Sv0.vy += 128 - (Rnd() & 0xff);
            Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
            Sv0.vz += 64 - (Rnd() & 0x7f);
            Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
            return;
          }
        }
        Sv0.vx = 300;
        Sv0.vy = 387;
        Sv0.vz = 0;
        Sv1.vx = 1100;
        Sv1.vy = 387;
        Sv1.vz = 0;
        if ((L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 600, &Sv0) || L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 600, &Sv1)) &&
            PL->Life >= 0) {
          Pl_life_down(500, 0);
          G.System_flg |= SYS_EM_KILL;
          SET_ROUTINE(PL, 6, 0, 0, 0);
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          EM30_FP(pEm)->Etc_flg &= ~EM30_ETC_ENRAGED;
          pEm->Timer3 = 1;
          Snd_se_enem(1, pEm);
        }
      }
      break;
    case 4:
      SET_MOTION(pEm, 1, 0, 31, 0);
      pEm->Routine_2 = 5;
      pEm->Timer0 = 60;
    case 5:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
      Spd_get(pEm, Kan, Seq, 1);
      if (pEm->Hokan_flg > 20) {
        pEm->Spd_x >>= 1;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x10080);
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 6;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 6:
      SET_MOTION(pEm, 6, 0, 15, 0);
      pEm->Routine_2 = 7;
      pEm->Timer3 = 0;
    case 7:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 8;
      }
      if ((Get_le32(pEm->pNow_seq) & 0x20000) && pEm->Timer3 == 0) {
        Snd_se_enem(1, pEm);
        pEm->Timer3 = 1;
        pP_ptr = PL->pSin_parts_ptr;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x2, 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        pP_ptr = PL->pSin_parts_ptr + 8;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x2, 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
    case 8:
      pEm->Routine_2 = 9;
      SET_MOTION(pEm, 19, 0, 31, 0);
    case 9:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Hokan_flg = 28;
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      break;
    case 10:
      SET_MOTION(pEm, 1, 0, 31, 0);
      pEm->Routine_2 = 11;
    case 11:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -32);
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em30_mv05_br(ENEMY_WORK *pEm) {
  short Ck0;
  short Ck1;
  short Ck2;
  ulong LL;

  LL = pEm->L_pl;
  Ck0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1524);
  Ck1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 824);
  Ck2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1024);
  if (Ck2 == 0 && LL > 2500) {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
  }
}

static void Em30_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 31, 0);
      if (EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED) {
        SET_MOTION(pEm, 12, 0, 31, 0);
      }
      pEm->Routine_2 = 1;
      pEm->Timer0 = 60;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
      Spd_get(pEm, Kan, Seq, 1);
      if (pEm->Hokan_flg > 20) {
        pEm->Spd_x >>= 1;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x10080);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      break;
  }
}

static void Em30_mv06_br(ENEMY_WORK *pEm) {
}

static void Em30_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 7, 0, 2, 0);
      pEm->Routine_2 = 1;
      EM30_FP(pEm)->Etc_flg |= EM30_ETC_SWING2_NEXT;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM30_FP(pEm)->At_timer = 40;
        if (!(Rnd() & 1)) {
          SET_ROUTINE(pEm, 1, 8, 0, 0);
        }
        if ((Rnd() & 1) == 0 && PL->Damage_cnt == 0 && Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 256) == 0) {
          SET_ROUTINE(pEm, 1, 4, 2, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em30_mv07_br(ENEMY_WORK *pEm) {
}

static void Em30_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 17, 0, 7, 0);
      pEm->Routine_2 = 1;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 64);
      EM30_FP(pEm)->Etc_flg |= EM30_ETC_ENRAGED;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM30_FP(pEm)->At_timer = 10;
        EM30_FP(pEm)->Etc_flg |= EM30_ETC_ENRAGED;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static short Em30_dir[2] = {0, 0};
static short Em30_dir303[5] = {3072, 3072, 0, 1024, 1024};
static char Em30_iki[64] = {
  12, 23, 35, 43, 51, 60, 66, 71, 75, 79, 82, 86, 89, 92, 94, 96, 97, 98, 99, 100, 99, 98, 97, 96, 94, 92, 89, 87, 85,
  83, 80, 78, 75, 72, 68, 65, 62, 58, 54, 49, 44, 39, 34, 29, 24, 19, 13, 7, 0, -6, -15, -11, -26, -30, -32, -34, -35,
  -35, -34, -31, -25, -20, -10, 0
};
static uchar Em30_kuchi_mv09[12] = {0, 5, 1, 4, 2, 40, 1, 4, 0, 2, 255, 0};
static uchar Em30_kuchi_mv09_01[12] = {0, 5, 1, 4, 2, 64, 1, 4, 0, 2, 255, 0};

static void Em30_mv08_br(ENEMY_WORK *pEm) {
}

static void Em30_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long i;
  long x;
  long z;
  ulong Min;
  ulong L;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 14, 0, 31, 0);
      pEm->Routine_2 = 1;
      if (G.Room_no != 3) {
        i = 2;
        Min = 0x7fffffff;
        do {
          x = pEm->Pos_x - Em30_dest[i - 1][0];
          z = pEm->Pos_z - Em30_dest[i - 1][1];
          L = SquareRoot0(x * x + z * z);
          if (Min > L) {
            Min = L;
            EM30_FP(pEm)->Nige = i - 1;
          }
        } while (--i != 0);
      } else {
        i = 5;
        Min = 0x7fffffff;
        do {
          x = pEm->Pos_x - Em30_dest303[i - 1][0];
          z = pEm->Pos_z - Em30_dest303[i - 1][1];
          L = SquareRoot0(x * x + z * z);
          if (Min > L) {
            Min = L;
            EM30_FP(pEm)->Nige = i - 1;
          }
        } while (--i != 0);
      }
      EM30_FP(pEm)->Etc_flg |= EM30_ETC_FLEEING;
    case 1:
      if (G.Room_no != 3) {
        i = 2;
        do {
          if (Hani_ck((VECTOR *)&pEm->Pos_x, Em30_hani[i - 1])) {
            pEm->Routine_2 = 2;
            pEm->Timer1 = Em30_dir[i - 1];
          }
        } while (--i != 0);
      } else {
        i = 5;
        do {
          if (Hani_ck((VECTOR *)&pEm->Pos_x, Em30_hani303[i - 1])) {
            pEm->Routine_2 = 2;
            pEm->Timer1 = Em30_dir303[i - 1];
          }
        } while (--i != 0);
      }
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x10);
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      pEm->Life = 0;
      break;
    case 2:
      Goto01(pEm, pEm->Timer1, 0x20);
      if (G.Room_no == 3) {
        if (!Goto01_ck(pEm, pEm->Timer1, 0x10) && (pEm->Sca_info & 1)) {
          pEm->Routine_2 = 3;
          pEm->Be_flg |= BE_NO_SCA;
        }
      } else if (!Goto01_ck(pEm, pEm->Timer1, 0x10) && (pEm->Sca_info & 1) && pEm->Pos_x > -0x2134) {
        pEm->Routine_2 = 3;
        pEm->Be_flg |= BE_NO_SCA;
      }
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      pEm->Life = 0;
      break;
    case 3:
      SET_MOTION(pEm, 16, 0, 31, 0);
      pEm->Routine_2 = 4;
      pEm->Life = -1;
    case 4:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Routine_2 = 5;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 5:
      break;
  }
}

static void Em30_mv09_br(ENEMY_WORK *pEm) {
}

static void Em30_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong Tmp;
  SVECTOR Sv;

  if (pEm->Routine_2 < 4) {
    pP_ptr = &pEm->pSin_parts_ptr[1];
    SA_RATE(pP_ptr, 0) = 4096 - Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
    Sa_parts_allmv(pEm, pP_ptr);
    pP_ptr = &pEm->pSin_parts_ptr[2];
    SA_RATE(pP_ptr, 0) = 4096 - Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
    Sa_parts_allmv(pEm, pP_ptr);
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 14, 0, 31, 0);
      pEm->Timer0 = 120;
      pEm->Neck_flg |= NECK_NO_YAW;
      if (pEm->Sce_free0 & 0x1) {
        pEm->Routine_2 = 1;
      }
      return;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 18, 0, 31, 0);
        pEm->Timer3 = 0;
        pEm->Timer0 = 80;
        pEm->Timer1 = 5;
        pEm->Timer2 = 1;
      }
      break;
    case 2:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 15, 0, 31, 0);
        pEm->Timer0 = 90;
        pEm->Timer1 = 5;
        pEm->Timer2 = 1;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 118) {
        PARTS_W *pP;

        pP_ptr = &pEm->pSin_parts_ptr[16];
        pP = &pEm->pSin_parts_ptr[6];
        Tmp = pP->pTmd;
        pP->pTmd = pP_ptr->pTmd;
        pP_ptr->pTmd = Tmp;
        Tmp = pP->pTmd2;
        pP->pTmd2 = pP_ptr->pTmd2;
        pP_ptr->pTmd2 = Tmp;
        Tmp = pP->pPacket;
        pP->pPacket = pP_ptr->pPacket;
        pP_ptr->pPacket = Tmp;
        Tmp = pP->pPacket2;
        pP->pPacket2 = pP_ptr->pPacket2;
        pP_ptr->pPacket2 = Tmp;
      }
      break;
    case 3:
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 4;
        EM30_FP(pEm)->K_timer = 0;
        EM30_FP(pEm)->K_seq = 0;
        EM30_FP(pEm)->K_zan = 0;
      }
      if (pEm->Timer0 < 40) {
        pP_ptr = &pEm->pSin_parts_ptr[2];
        SA_RATE(pP_ptr, 0) += pEm->Timer1 * pEm->Timer2;
        pEm->Timer1 += 5;
        pEm->Timer2 *= -1;
        Sa_parts_allmv(pEm, pP_ptr);
      }
      break;
    case 4:
      pEm->Parts0_pos_y = 4096;
      i = 16;
      pP_ptr = pEm->pSin_parts_ptr;
      do {
        pP_ptr->Size_x += 30;
        pP_ptr->Size_y += 10;
        pP_ptr->Size_z += 30;
        if (pP_ptr->Size_z > 4096) {
          pP_ptr->Be_flg &= ~PARTS_SCALE;
        }
        pP_ptr++;
      } while (--i != 0);
      if (pEm->Move_cnt == 15) {
        pP_ptr = &pEm->pSin_parts_ptr[2];
        Sv.vx = 100;
        Sv.vy = 0;
        Sv.vz = -200;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
        Sv.vy = -200;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
        Sv.vy = -400;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, 3096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
        Sv.vy = -600;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, 2096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
        Sv.vy = 200;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 0x830), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
      }
      if (pEm->Move_cnt > 20) {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        SA_RATE(pP_ptr, 0) -= 200;
        if (SA_RATE(pP_ptr, 0) < 0) {
          SA_RATE(pP_ptr, 0) = 0;
        }
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[2];
        SA_RATE(pP_ptr, 0) -= 200;
        if (SA_RATE(pP_ptr, 0) < 0) {
          SA_RATE(pP_ptr, 0) = 0;
        }
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[4];
        SA_RATE(pP_ptr, 0) -= 200;
        SA_RATE(pP_ptr, 1) += 200;
        if (SA_RATE(pP_ptr, 0) < 0) {
          SA_RATE(pP_ptr, 0) = 0;
          SA_RATE(pP_ptr, 1) = 4096;
        }
        Sa_parts_allmv(pEm, pP_ptr);
      }
      pP_ptr = &pEm->pSin_parts_ptr[2];
      SA_RATE(pP_ptr, 0) += pEm->Timer1 * pEm->Timer2;
      pEm->Timer2 *= -1;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[5];
      SA_RATE(pP_ptr, 0) -= 100;
      if (SA_RATE(pP_ptr, 0) < 0) {
        SA_RATE(pP_ptr, 0) = 0;
      }
      Sa_parts_allmv(pEm, pP_ptr);
      Sa_parts_offset_allmv(pEm, pP_ptr);
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Routine_2 = 5;
        SET_MOTION(pEm, 19, 0, 31, 0);
        pEm->Timer0 = 90;
        pEm->Timer3 = 10;
        EM30_FP(pEm)->Iki_timer = 0;
        pEm->Neck_flg &= ~NECK_NO_YAW;
      }
      Add_speedXZ(pEm, 0);
      Em30_kuchi_mv(pEm, &pEm->pSin_parts_ptr[3], Em30_kuchi_mv09_01);
      break;
    case 5:
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 6;
        Em30_me_tate_d = 0;
        Em30_me_yoko_d = 0;
        EM30_FP(pEm)->K_timer = 0;
        EM30_FP(pEm)->K_seq = 0;
        EM30_FP(pEm)->K_zan = 0;
        EM30_FP(pEm)->Etc_flg |= EM30_ETC_NO_SEQ_SOUND;
      }
      pP_ptr = &pEm->pSin_parts_ptr[1];
      SA_RATE(pP_ptr, 0) = -Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[2];
      SA_RATE(pP_ptr, 0) = -Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
      Sa_parts_allmv(pEm, pP_ptr);
      if (pEm->Timer1 > 0) {
        pP_ptr = &pEm->pSin_parts_ptr[2];
        SA_RATE(pP_ptr, 0) += pEm->Timer1 * pEm->Timer2;
        pEm->Timer1 -= 10;
        pEm->Timer2 *= -1;
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Timer0 < 70) {
        pP_ptr = &pEm->pSin_parts_ptr[4];
        SA_RATE(pP_ptr, 1) -= pEm->Timer3 * 10;
        pEm->Timer3++;
        if (SA_RATE(pP_ptr, 1) < 0) {
          SA_RATE(pP_ptr, 1) = 0;
        }
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Timer0 == 40) {
        Em30_me_tate_d = -10;
        Em30_me_yoko_d = 14;
      }
      if (pEm->Timer0 == 10) {
        Em30_me_tate_d = -10;
        Em30_me_yoko_d = -14;
      }
      break;
    case 6:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Hokan_flg = 28;
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      if (pEm->Move_cnt == 50) {
        pEm->Routine_2 = 7;
        SET_MOTION(pEm, 19, 0, 31, 0);
        EM30_FP(pEm)->K_timer = 0;
        EM30_FP(pEm)->K_seq = 0;
      }
      Add_speedXZ(pEm, 0);
      pP_ptr = &pEm->pSin_parts_ptr[5];
      Sa_parts_offset_allmv(pEm, pP_ptr);
      Em30_kuchi_mv(pEm, &pEm->pSin_parts_ptr[3], Em30_kuchi_mv09);
      break;
    case 7:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Type &= ~TYPE_SCE;
        EM30_FP(pEm)->Etc_flg &= ~EM30_ETC_NO_SEQ_SOUND;
      }
      Add_speedXZ(pEm, 0);
      pP_ptr = &pEm->pSin_parts_ptr[5];
      Sa_parts_offset_allmv(pEm, pP_ptr);
      Em30_kuchi_mv(pEm, &pEm->pSin_parts_ptr[3], Em30_kuchi_mv09);
      break;
  }
}

static void Em30_mv0a_br(ENEMY_WORK *pEm) {
}

static void Em30_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Lim;
  PARTS_W *pP_ptr;
  ulong i;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 20, 0, 0, 0);
      pEm->Timer2 = 60;
      pEm->Routine_2 = 1;
      pP_ptr = &pEm->pSin_parts_ptr[18];
      EM30_FP(pEm)->Dm_timer0 = 0;
      EM30_FP(pEm)->Dm_cnt = 0;
      pP_ptr->Timer0 = 0;
      pP_ptr->Timer1 = 0;
      i = 16;
      pP_ptr = pEm->pSin_parts_ptr;
      do {
        pP_ptr->Be_flg |= PARTS_HIDE;
        pP_ptr++;
      } while (--i != 0);
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[5];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[6];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[10];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[11];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[12];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[13];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[14];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[15];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[4];
      SA_RATE(pP_ptr, 0) = 0;
      SA_RATE(pP_ptr, 1) = 4096;
      Sa_parts_allmv(pEm, pP_ptr);
    case 1:
      pEm->Spd_x = pEm->Timer2 >> 2;
      pEm->Spd_z = 0;
      if (pEm->Sce_free0 & 0x1) {
        pEm->Routine_2 = 2;
        pEm->Timer3 = 1;
      }
      break;
    case 2:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pP_ptr = &pEm->pSin_parts_ptr[17];
      pP_ptr->Size_z += 409;
      SA_RATE(pP_ptr, 0) = 4096 - pEm->Timer3 * 4096;
      SA_RATE(pP_ptr, 1) = pEm->Timer3 * 4096;
      Sa_parts_allmv(pEm, pP_ptr);
      pEm->Timer3++;
      pEm->Timer3 &= 1;
      break;
    case 3:
      pEm->Timer0 = 45;
      pEm->Routine_2 = 4;
      pEm->Timer1 = 128;
      pEm->Timer2 = 6;
      pEm->Timer0 = 0;
    case 4:
      pP_ptr = &pEm->pSin_parts_ptr[17];
      SA_RATE(pP_ptr, 0) -= pEm->Timer1;
      Sa_parts_allmv(pEm, pP_ptr);
      if (pEm->Timer2-- == 0) {
        pEm->Timer2 = 6;
        pEm->Timer1 *= -1;
      }
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 5;
        pEm->Timer0 = 30;
        pEm->Timer0 = 0;
      }
      break;
    case 5:
      pP_ptr = &pEm->pSin_parts_ptr[17];
      if (pEm->Timer0 > 15) {
        pP_ptr->Size_z += 20;
        SA_RATE(pP_ptr, 0) -= 512;
        Sa_parts_allmv(pEm, pP_ptr);
      } else {
        SA_RATE(pP_ptr, 0) += 256;
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr->Size_z -= 20;
      }
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 6;
        pEm->Timer0 = 30;
        pEm->Timer1 = 0;
        pP_ptr = &pEm->pSin_parts_ptr[18];
        EM30_FP(pEm)->Dm_timer0 = 1;
        EM30_FP(pEm)->Dm_cnt = 0;
        pP_ptr->Timer0 = 0;
        pP_ptr->Timer1 = 0;
      }
      break;
    case 6:
      pP_ptr = &pEm->pSin_parts_ptr[17];
      SA_RATE(pP_ptr, 1) += 256;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr->Cdir_x += pEm->Timer1;
      pEm->Timer1 += 3;
      if (pEm->Timer0 < 5) {
        pEm->Timer1 -= 6;
      }
      RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
      if (pEm->Timer0-- == 0) {
        pP_ptr = &pEm->pSin_parts_ptr[17];
        pP_ptr->Be_flg |= PARTS_CULL | PARTS_DETACH;
        pP_ptr->Cdir_x = 600;
        pP_ptr->Cdir_y = 0;
        pP_ptr->Cdir_z = 1024;
        RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
        MulMatrix(&pP_ptr->Workm, (MATRIX *)pP_ptr->M);
        pP_ptr->Workm.t[0] = -13635;
        pP_ptr->Workm.t[2] = -17488;
        pEm->Timer3 = 1;
        if (G.pEnemy[2]->Id == 0x44) {
          pP_ptr->Workm.t[0] = -20922;
          pP_ptr->Workm.t[2] = -25020;
          pEm->Timer3 = 0;
        }
        pEm->Routine_2 = 7;
        pEm->Timer0 = 30;
        pEm->Timer2 = 3;
        SET_MOTION(pEm, 0, 0, 31, 0);
        if (pEm->Timer3) {
          pP_ptr->Workm.t[1] -= 2000;
        }
      }
      break;
    case 7:
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      pP_ptr = &pEm->pSin_parts_ptr[17];
      pP_ptr->Cdir_x = pEm->Timer1;
      pP_ptr->Cdir_y = 0;
      pP_ptr->Cdir_z = 0;
      pEm->Timer1 -= 2;
      RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
      MulMatrix2((MATRIX *)pP_ptr->M, &pP_ptr->Workm);
      pP_ptr->Workm.t[1] += pEm->Timer0;
      pEm->Timer0 += 9;
      Lim = 0;
      if (pEm->Timer3) {
        Lim = 150;
      }
      if (pP_ptr->Workm.t[1] > Lim) {
        pP_ptr->Workm.t[1] = Lim;
        pEm->Timer0 = pEm->Timer0 >> 3;
        pEm->Timer0 *= -1;
        if (pEm->Timer2-- == 0) {
          pEm->Routine_2 = 8;
          pEm->Timer0 = 8;
          SET_MOTION(pEm, 1, 0, 31, 0);
          pEm->Timer3 = 0;
          pEm->Timer2 = 0;
        }
        SA_RATE(pP_ptr, 1) -= 256;
      }
      SA_RATE(pP_ptr, 1) -= 256;
      Sa_parts_allmv(pEm, pP_ptr);
      pEm->Spd_x = -20;
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      break;
    case 8:
      pP_ptr = &pEm->pSin_parts_ptr[17];
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 9;
        pEm->Timer0 = 8;
      }
      SA_RATE(pP_ptr, 1) += 64;
      Sa_parts_allmv(pEm, pP_ptr);
      if (pEm->Sce_free0 & 0x2) {
        pP_ptr = &pEm->pSin_parts_ptr[4];
        SA_RATE(pP_ptr, 1) -= pEm->Timer3 * 10;
        if (pEm->Timer3 < 90) {
          pEm->Timer3++;
        }
        if (SA_RATE(pP_ptr, 1) < 0) {
          SA_RATE(pP_ptr, 1) = 0;
        }
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Sce_free0 & 0x4) {
        Spd_get(pEm, Kan, Seq, 0);
        (uchar)Joint_move(pEm, Kan, Seq, 0x80);
        Add_speedXZ(pEm, 0);
      }
      break;
    case 9:
      pP_ptr = &pEm->pSin_parts_ptr[17];
      SA_RATE(pP_ptr, 1) -= 64;
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 8;
        pEm->Timer0 = 8;
      }
      Sa_parts_allmv(pEm, pP_ptr);
      if (pEm->Sce_free0 & 0x2) {
        pP_ptr = &pEm->pSin_parts_ptr[4];
        SA_RATE(pP_ptr, 1) -= pEm->Timer3 * 10;
        if (pEm->Timer3 < 90) {
          pEm->Timer3++;
        }
        if (SA_RATE(pP_ptr, 1) < 0) {
          SA_RATE(pP_ptr, 1) = 0;
        }
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Sce_free0 & 0x4) {
        Spd_get(pEm, Kan, Seq, 0);
        (uchar)Joint_move(pEm, Kan, Seq, 0x80);
        Add_speedXZ(pEm, 0);
      }
      break;
  }
  if (pEm->Sce_free0 & 0x20) {
    Em30_me_tate_d = -10;
    Em30_me_yoko_d = 14;
  }
  if (pEm->Sce_free0 & 0x40) {
    Em30_me_tate_d = -10;
    Em30_me_yoko_d = -14;
  }
  if (pEm->Sce_free0 & 0x80) {
    Em30_me_tate_d = 0;
    Em30_me_yoko_d = 0;
  }
  if (pEm->Sce_free0 & 0x100) {
    pP_ptr = &pEm->pSin_parts_ptr[4];
    SA_RATE(pP_ptr, 1) += pEm->Timer2 * 10;
    if (pEm->Timer2 < 90) {
      pEm->Timer2++;
    }
    if (SA_RATE(pP_ptr, 1) > 4096) {
      SA_RATE(pP_ptr, 1) = 4096;
    }
    Sa_parts_allmv(pEm, pP_ptr);
  }
  Em30_san(pEm, &pEm->pSin_parts_ptr[18]);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  SA_RATE(pP_ptr, 0) = 4096 - Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  SA_RATE(pP_ptr, 0) = 4096 - Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
  Sa_parts_allmv(pEm, pP_ptr);
}

static EM30_PFUNC Em30_san_tbl[3] = {
  Em30_san_mv00, Em30_san_mv01, Em30_san_mv02,
};

static void Em30_san(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  Em30_san_tbl[EM30_FP(pEm)->Dm_timer0](pEm, pP_ptr);
}

static void Em30_san_mv00(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  pP_ptr->Be_flg |= PARTS_HIDE;
}

static void Em30_san_mv01(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  SVECTOR Sv;

  switch (EM30_FP(pEm)->Dm_cnt) {
    case 0:
      pP_ptr->Timer0 = 0x1000;
      EM30_FP(pEm)->Dm_cnt = 1;
      pP_ptr->Timer2 = 1;
      pP_ptr->Timer3 = (Rnd() & 3) + 1;
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr->Timer1 = 30;
    case 1:
      if (pP_ptr->Timer1-- == 0) {
        EM30_FP(pEm)->Dm_cnt = 2;
        pP_ptr->Timer1 = 60;
      }
      break;
    case 2:
      pP_ptr->Size_x -= 20;
      if (pP_ptr->Timer1-- == 0) {
        EM30_FP(pEm)->Dm_cnt = 3;
      }
      break;
    case 3:
      pP_ptr->Size_x -= 0x200;
      if (pP_ptr->Size_x < 0) {
        EM30_FP(pEm)->Dm_cnt = 4;
        pP_ptr->Be_flg |= PARTS_HIDE;
      }
      break;
    case 4:
      break;
  }
  SA_RATE(pP_ptr, 0) = 0x1000 - pP_ptr->Timer0;
  SA_RATE(pP_ptr, 1) = pP_ptr->Timer0;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr->Timer0 += pP_ptr->Timer2 * 0x400;
  Sv.vx = 16;
  Sv.vy = 112;
  Sv.vz = 0;
  if (EM30_FP(pEm)->Dm_cnt < 4) {
    if (pP_ptr->Timer3-- == 0) {
      pP_ptr->Timer2 *= -1;
      pP_ptr->Timer3 = (Rnd() & 3) + 1;
      Esp_call(ESP_BIT(ESP_BLOOD, 0x14, Rnd() + 0xddc), 0, &pP_ptr->Workm, &Sv);
    }
    if (pP_ptr->Timer0 < 0) {
      pP_ptr->Timer2 = 1;
      pP_ptr->Timer3 = (Rnd() & 3) + 1;
      pP_ptr->Timer0 += pP_ptr->Timer2 * 0x400;
      Esp_call(ESP_BIT(ESP_BLOOD, 0x14, Rnd() + 0xddc), 0, &pP_ptr->Workm, &Sv);
    }
    if (pP_ptr->Timer0 > 0x1000) {
      pP_ptr->Timer2 = -1;
      pP_ptr->Timer3 = (Rnd() & 3) + 1;
      pP_ptr->Timer0 += pP_ptr->Timer2 * 0x400;
      Esp_call(ESP_BIT(ESP_BLOOD, 0x14, Rnd() + 0xddc), 0, &pP_ptr->Workm, &Sv);
    }
  }
}

static void Em30_san_mv02(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
}

static void Em30_mv0b_br(ENEMY_WORK *pEm) {
}

static void Em30_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 31, 0);
      pEm->Timer0 = 60;
      pEm->Neck_flg = 0;
      if (pEm->Sce_free0 & 1) {
        pEm->Routine_2 = 1;
      }
      break;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (pEm->Sce_free0 & 2) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      SET_MOTION(pEm, 0, 0, 31, 0);
      pEm->Routine_2 = 3;
    case 3:
      Kan = (ulong)pEm->pRoom_kan_t_ptr;
      Seq = (ulong)pEm->pRoom_seq_t_ptr;
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (pEm->Sce_free0 & 4) {
        pEm->Routine_2 = 4;
      }
      break;
    case 4:
      SET_MOTION(pEm, 1, 0, 31, 0);
      pEm->Timer0 = 60;
      pEm->Routine_2 = 5;
    case 5:
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      break;
  }
  pP_ptr = pP_ptr;
  pP_ptr = &pEm->pSin_parts_ptr[1];
  SA_RATE(pP_ptr, 0) = 4096 - Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  SA_RATE(pP_ptr, 0) = 4096 - Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
  Sa_parts_allmv(pEm, pP_ptr);
}

static void Em30_mv0c_br(ENEMY_WORK *pEm) {
}

static void Em30_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 31, 0);
      pEm->Timer0 = 60;
      pEm->Neck_flg = 0;
      pEm->Timer3 = 0;
      pEm->Timer2 = 0;
      if (pEm->Sce_free0 & 1) {
        pEm->Routine_2 = 1;
      }
      i = 16;
      pP_ptr = pEm->pSin_parts_ptr;
      do {
        pP_ptr->Be_flg |= PARTS_HIDE;
        pP_ptr++;
      } while (--i);
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[5];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[6];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[10];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[11];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[12];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[13];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[14];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[15];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[4];
      SA_RATE(pP_ptr, 0) = 0;
      SA_RATE(pP_ptr, 1) = 4096;
      Sa_parts_allmv(pEm, pP_ptr);
      break;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (pEm->Sce_free0 & 2) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      SET_MOTION(pEm, 0, 0, 31, 0);
      pEm->Routine_2 = 3;
    case 3:
      Kan = (ulong)pEm->pRoom_kan_t_ptr;
      Seq = (ulong)pEm->pRoom_seq_t_ptr;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      SET_MOTION(pEm, 1, 0, 31, 0);
      pEm->Timer0 = 60;
      if (pEm->Sce_free0 & 4) {
        pEm->Routine_2 = 5;
      }
      break;
    case 5:
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      if (pEm->Sce_free0 & 0x10) {
        pEm->Routine_2 = 6;
        SET_MOTION(pEm, 0, 0, 0, 0);
        (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      }
      break;
    case 6:
      break;
  }
  if (pEm->Sce_free0 & 8) {
    pP_ptr = &pEm->pSin_parts_ptr[4];
    SA_RATE(pP_ptr, 1) -= pEm->Timer3 * 10;
    if (pEm->Timer3 < 90) {
      pEm->Timer3++;
    }
    if (SA_RATE(pP_ptr, 1) < 0) {
      SA_RATE(pP_ptr, 1) = 0;
    }
    Sa_parts_allmv(pEm, pP_ptr);
  }
  if (pEm->Sce_free0 & 0x20) {
    Em30_me_tate_d = -10;
    Em30_me_yoko_d = 14;
  }
  if (pEm->Sce_free0 & 0x40) {
    Em30_me_tate_d = -10;
    Em30_me_yoko_d = -14;
  }
  if (pEm->Sce_free0 & 0x80) {
    Em30_me_tate_d = 0;
    Em30_me_yoko_d = 0;
  }
  if (pEm->Sce_free0 & 0x100) {
    pP_ptr = &pEm->pSin_parts_ptr[4];
    SA_RATE(pP_ptr, 1) += pEm->Timer2 * 10;
    if (pEm->Timer2 < 90) {
      pEm->Timer2++;
    }
    if (SA_RATE(pP_ptr, 1) > 4096) {
      SA_RATE(pP_ptr, 1) = 4096;
    }
    Sa_parts_allmv(pEm, pP_ptr);
  }
  pP_ptr = &pEm->pSin_parts_ptr[1];
  SA_RATE(pP_ptr, 0) = 4096 - Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  SA_RATE(pP_ptr, 0) = 4096 - Em30_iki[EM30_FP(pEm)->Iki_timer] * 5;
  Sa_parts_allmv(pEm, pP_ptr);
}

static uchar Em30_Dm_cnt[18] = {1, 4, 4, 4, 10, 20, 6, 7, 10, 10, 20, 6, 4, 20, 1, 0, 20, 2};

static void Em30_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  MATRIX M;
  PARTS_W *pP;
  short Dir;

  if (pEm->Routine_2 == 0) {
    pP = &pEm->pSin_parts_ptr[1];
    Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
    Sv.vx = 0;
    Sv.vy = Dir;
    Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv.vx = 100;
    Sv.vy = 256 - Rnd() * 2;
    Sv.vz = 128 - Rnd();
    if (pEm->Damage_no % 3 == 0) {
      Sv.vx = 100;
      Sv.vy = 956 - Rnd() * 2;
    }
    ApplyMatrixSV(&M, &Sv, &Sv);
    Sv.vx += pP->Workm.t[0];
    Sv.vy += pP->Workm.t[1];
    Sv.vz += pP->Workm.t[2];
    if (pEm->Routine_1 != 16) {
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, Rnd() * 8 + 6096), (short)Dir, &GsIDMATRIX, &Sv);
      Sv.vy += 64 - (Rnd() & 0x3f);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 6096), (short)Dir, &GsIDMATRIX, &Sv);
      if (pEm->Routine_1 != 1) {
        Snd_se_enem(8, pEm);
      }
    }
    EM30_FP(pEm)->Me_r_0 = 1;
    EM30_FP(pEm)->Me_r_1 = 0;
    if (pEm->Damage_no < 3) {
      if (pEm->Routine_1 == 9) {
        Em30_bomdm(pEm);
      }
      if (pEm->Routine_1 == 17) {
        Em30_rocketdm(pEm);
      }
      if (pEm->Routine_1 == 10) {
        Em30_firedm(pEm);
      }
      if (pEm->Routine_1 == 11) {
        Em30_ryudm(pEm);
      }
    }
    if (pEm->Routine_1 == 16 && EM30_FP(pEm)->Fire_c == 0) {
      Em30_firedm(pEm);
      EM30_FP(pEm)->Fire_c = 45;
    }
    if (pEm->Routine_1 == 5 || pEm->Routine_1 == 6) {
      EM30_FP(pEm)->Mg_rout0 = 1;
    }
    if (pEm->Routine_1 == 14) {
      Em30_spdm(pEm);
    }
    if (Hard_flg) {
      if (!(EM30_FP(pEm)->Etc_flg & EM30_ETC_LOW_LIFE) && pEm->Life < 350) {
        EM30_FP(pEm)->Dm_cnt = 50;
        EM30_FP(pEm)->Etc_flg |= EM30_ETC_LOW_LIFE;
      }
    } else {
      if (!(EM30_FP(pEm)->Etc_flg & EM30_ETC_LOW_LIFE) && pEm->Life < 200) {
        EM30_FP(pEm)->Dm_cnt = 50;
        EM30_FP(pEm)->Etc_flg |= EM30_ETC_LOW_LIFE;
      }
    }
    if (EM30_FP(pEm)->Etc_flg & EM30_ETC_FLINCHING) {
      *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
      Em30_dm00(pEm, Kan, Seq);
      return;
    }
    if (!(EM30_FP(pEm)->Etc_flg & EM30_ETC_ENRAGED)) {
      if (pEm->Routine_1 == 9) {
        EM30_FP(pEm)->Dm_cnt += Em30_Dm_cnt[pEm->Routine_1 - 1] >> 1;
        if (pEm->Damage_no < 3) {
          EM30_FP(pEm)->Dm_cnt += Em30_Dm_cnt[pEm->Routine_1 - 1] >> 1;
        }
      } else {
        EM30_FP(pEm)->Dm_cnt += Em30_Dm_cnt[pEm->Routine_1 - 1];
      }
      if (!(EM30_FP(pEm)->Etc_flg & EM30_ETC_DM_DECAY)) {
        EM30_FP(pEm)->Etc_flg |= EM30_ETC_DM_DECAY;
        EM30_FP(pEm)->Dm_timer0 = 15;
      }
    }
    if (EM30_FP(pEm)->Dm_cnt < 12) {
      *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
      Em30_Move(pEm, Kan, Seq);
      return;
    }
    EM30_FP(pEm)->Dm_cnt = 0;
    EM30_FP(pEm)->Dm_timer0 = 0;
    EM30_FP(pEm)->Etc_flg &= ~EM30_ETC_DM_DECAY;
  }
  Em30_dm00(pEm, Kan, Seq);
}

static void Em30_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 10 - Cdir_ck(pEm, PL), 0, 3, 0);
      pEm->Routine_2 = 1;
      EM30_FP(pEm)->Etc_flg |= EM30_ETC_FLINCHING;
      if (pEm->Routine_1 == 11) {
        Snd_se_enem(0, pEm);
      }
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, 1, 8, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM30_FP(pEm)->Etc_flg &= ~EM30_ETC_FLINCHING;
        Snd_se_enem(7, pEm);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em30_firedm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em30_ryudm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[3];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[3];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[7];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em30_bomdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 2096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 2096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 1096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em30_rocketdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 15096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 10096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[3];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[8];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em30_spdm(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Sv.vx = 128 - Rnd();
  Sv.vy = -472 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 7096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 7096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[13];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[7];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em30_mgdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  SVECTOR Sv0;
  SVECTOR Sv1;
  SVECTOR Sv2;
  MATRIX M;
  short Dir;

  switch (EM30_FP(pEm)->Mg_rout0) {
    case 0:
      break;
    case 1:
      EM30_FP(pEm)->Mg_rout0 = 2;
      EM30_FP(pEm)->Mg_timer0 = 0;
      EM30_FP(pEm)->Mg_dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
    case 2:
      Sv0.vx = 0;
      Dir = Sv0.vy = EM30_FP(pEm)->Mg_dir;
      Sv0.vz = 0;
      RotMatrix(&Sv0, &M);
      Sv0.vx = EM30_FP(pEm)->Mg_timer0 * -100;
      Sv0.vy = 200;
      ApplyMatrixSV(&M, &Sv0, &Sv1);
      Sv0.vx = -100;
      Sv0.vy = -500;
      Sv0.vz = 0;
      if (pEm->Damage_no % 3 == 0) {
        Sv0.vy = 500;
      }
      ApplyMatrixSV(&M, &Sv0, &Sv2);
      pP_ptr = &pEm->pSin_parts_ptr[2];
      Sv0.vx = pEm->Pos_x + Sv1.vx;
      Sv0.vy = pP_ptr->Workm.t[1] + Sv1.vy;
      Sv0.vz = pEm->Pos_z + Sv1.vz;
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 1628 - EM30_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM30_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (1 - (Rnd() & 1)), 1628 - EM30_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      if (EM30_FP(pEm)->Mg_timer0 == 1) {
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 2, 0x17d0), Dir + 2048, &GsIDMATRIX, &Sv0);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 2, 0xc18), Dir + 2048, &GsIDMATRIX, &Sv0);
      }
      EM30_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + (Sv2.vx << 1);
      Sv0.vz = pEm->Pos_z + Sv1.vz + (Sv2.vz << 1);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 1628 - EM30_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM30_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 3 + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 3 + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (1 - (Rnd() & 1)), 1628 - EM30_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM30_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + (Sv2.vx << 2);
      Sv0.vz = pEm->Pos_z + Sv1.vz + (Sv2.vz << 2);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 1628 - EM30_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM30_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 5 + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 5 + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (1 - (Rnd() & 1)), 1628 - EM30_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM30_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 6;
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 6;
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 1628 - EM30_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM30_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 7 + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 7 + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (1 - (Rnd() & 1)), 1628 - EM30_FP(pEm)->Mg_timer0 * 30 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      if (EM30_FP(pEm)->Mg_timer0++ > 16) {
        EM30_FP(pEm)->Mg_rout0 = 0;
      }
      break;
  }
}

static void Em30_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  MATRIX M;

  if ((EM30_FP(pEm)->Etc_flg & EM30_ETC_DEAD) && pEm->Routine_2 == 0) {
    PARTS_W *pP;
    short Dir;

    pP = &pEm->pSin_parts_ptr[1];
    Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
    Sv.vx = 0;
    Sv.vy = Dir;
    Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv.vx = 100;
    Sv.vy = 256 - Rnd() * 2;
    Sv.vz = 128 - Rnd();
    if (pEm->Damage_no % 3 == 0) {
      Sv.vx = 100;
      Sv.vy = 956 - Rnd() * 2;
    }
    ApplyMatrixSV(&M, &Sv, &Sv);
    Sv.vx += pP->Workm.t[0];
    Sv.vy += pP->Workm.t[1];
    Sv.vz += pP->Workm.t[2];
    if (pEm->Routine_1 != 16) {
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, Rnd() * 8 + 6096), (short)Dir, &GsIDMATRIX, &Sv);
      Sv.vy += 64 - (Rnd() & 0x3f);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 6096), (short)Dir, &GsIDMATRIX, &Sv);
      if (pEm->Routine_1 != 1) {
        Snd_se_enem(8, pEm);
      }
    }
    if (pEm->Damage_no < 3) {
      if (pEm->Routine_1 == 9) {
        Em30_bomdm(pEm);
      }
      if (pEm->Routine_1 == 17) {
        Em30_rocketdm(pEm);
      }
      if (pEm->Routine_1 == 10) {
        Em30_firedm(pEm);
      }
      if (pEm->Routine_1 == 11) {
        Em30_ryudm(pEm);
      }
    }
    if (pEm->Routine_1 == 14) {
      Em30_spdm(pEm);
    }
    if (pEm->Routine_1 == 5 || pEm->Routine_1 == 6) {
      EM30_FP(pEm)->Mg_rout0 = 1;
    }
    if (pEm->Routine_1 == 16) {
      Em30_firedm(pEm);
    }
    *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
    if (*(ushort *)&pEm->Routine_0 == Swap16(0x901)) {
      Em30_mv08(pEm, Kan, Seq);
      return;
    }
  }
  Em30_die00(pEm, Kan, Seq);
}

static void Em30_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;
  SVECTOR Sv1;
  short Dir;
  uchar Ck;

  pEm->Life = 0;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 10 - Cdir_ck(pEm, PL), 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      EM30_FP(pEm)->Etc_flg |= EM30_ETC_DEAD | EM30_ETC_ENRAGED;
      EM30_FP(pEm)->Me_r_0 = 2;
      EM30_FP(pEm)->Me_r_1 = 0;
      Em_dead_flg_on(pEm);
      if (pEm->Damage_no < 3) {
        if (pEm->Routine_1 == 9) {
          Em30_bomdm(pEm);
        }
        if (pEm->Routine_1 == 17) {
          Em30_rocketdm(pEm);
        }
        if (pEm->Routine_1 == 10) {
          Em30_firedm(pEm);
        }
        if (pEm->Routine_1 == 11) {
          Em30_ryudm(pEm);
        }
      }
      if (pEm->Routine_1 == 14) {
        Em30_spdm(pEm);
      }
      if (pEm->Routine_1 == 5 || pEm->Routine_1 == 6) {
        EM30_FP(pEm)->Mg_rout0 = 1;
      }
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_MOTION(pEm, 17, 0, 7, 0);
        pEm->Routine_2 = 2;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
      Spd_get(pEm, Kan, Seq, 0);
      Add_speedXZ(pEm, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_MOTION(pEm, 4, 33, 3, 0);
        pEm->Routine_2 = 3;
        Spd_get(pEm, Kan, Seq, 0);
        pEm->Timer3 = 0;
        Snd_se_enem(3, pEm);
      }
      break;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, 1, 9, 0, 0);
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 46 && pEm->Timer3 == 0) {
        SET_MOTION(pEm, 8, 0, 3, 0);
        pEm->Timer3 = 1;
      }
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
        if (pEm->Timer3 && Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1024)) {
          pEm->Cdir_y += 128;
        }
        Sv0.vx = 500;
        Sv0.vy = 387;
        Sv0.vz = 0;
        Sv1.vx = 1100;
        Sv1.vy = 387;
        Sv1.vz = 0;
        Em30_hand(pEm, &M);
        if ((L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 900, &Sv0) || L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 900, &Sv1)) &&
            PL->Damage_cnt == 0) {
          Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z) - 1024;
          Ck = 0;
          if (((PL->Cdir_y - (short)Dir + 1024) & 0xfff) < 2048) {
            Ck = 1;
          }
          if (pEm->Timer3) {
            Ck ^= 1;
            Dir -= 2048;
          }
          if (Hard_flg) {
            Pl_life_down(45, 1);
          } else {
            Pl_life_down(30, 1);
          }
          *(ulong *)&PL->Routine_0 = Swap32(((Ck + 4) << 8) + 2);
          if (!Ck) {
            PL->Cdir_y = Dir + 2048 - (Ck << 11);
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          Snd_se_enem(6, pEm);
        }
      }
      break;
  }
}

static EM30_FUNC Em30_sce[1] = {0};

static void Em30_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em30_sce[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em30_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static EM30_FUNC Pldamage_Em30_tbl[2] = {
  Em30_pldm00, Em30_pldm00,
};

static void Pldamege_Em130(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldamage_Em30_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em30_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, pEm->Routine_1, 0, 3, 0);
      pEm->Routine_2 = 1;
      G.Status_flg |= STAT_STATUS_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg = NECK_OFF;
      if (pEm->Routine_1 == 0) {
        Snd_se_stad(0x4000001, &pEm->Pos_x);
      } else {
        Snd_se_stad(0x4010001, &pEm->Pos_x);
      }
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, 1, 0, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Neck_flg = 0;
        G.Status_flg &= ~STAT_STATUS_LOCK;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static EM30_FUNC Pldie_Em30_tbl[1] = {
  Em30_pldie00,
};
static void Pldie_Em130(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldie_Em30_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em30_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  uchar Ofs;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 7, 0, 3, 0);
      pEm->Routine_2 = 1;
      G.Status_flg |= STAT_STATUS_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg = NECK_OFF;
      G.Player_Life = -1;
      if (!(G.System_flg & SYS_PL_DEAD)) {
        G.System_flg |= SYS_PL_DEAD;
      }
      pP_ptr = &pEm->pSin_parts_ptr[8];
      Esp_call(ESP_BIT(ESP_BLOOD, 0x2, 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      Snd_se_stad(0x4020001, &pEm->Pos_x);
      Rumble_pulse(2, 0);
      Rumble_set(10, 250, 0);
      Rumble_ramp(30, 250, 80, 10);
      Ofs = 0;
      if (G.System_flg & 0x800) {
        Ofs = 15;
      }
      Rumble_pulse(2, 55 - Ofs);
      Rumble_pulse(3, 60 - Ofs);
      Rumble_pulse(3, 66 - Ofs);
      Rumble_pulse(8, 75 - Ofs);
      Rumble_set(30, 120, 45 - Ofs);
      Rumble_ramp(30, 120, 0, 75 - Ofs);
      Rumble_set(5, 250, 170);
      Rumble_ramp(60, 250, 0, 175);
    case 1:
      if (pEm->Move_cnt == 23) {
        Snd_se_stad(0x4030001, &pEm->Pos_x);
      }
      if (pEm->Move_cnt < 10) {
        pP_ptr = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(ESP_BLOOD, Rnd() & 1, 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        pP_ptr = &pEm->pSin_parts_ptr[8];
        Esp_call(ESP_BIT(ESP_BLOOD, Rnd() & 1, 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      if (pEm->Move_cnt == 5) {
        pP_ptr = &pEm->pSin_parts_ptr[8];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202030;
        pP_ptr = pEm->pSin_parts_ptr;
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x80;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x101030;
      }
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        pEm->Routine_2 = 2;
        pEm->Be_flg |= BE_NO_OBA;
      }
      break;
    case 2:
      break;
  }
}

static void Em30_core_me_mv(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  EM30_ME3_T Me3 = {{6, 48, 55, 59, 62, 64, 79}};
  EM30_ME4_T Me4 = {{14, 19, 22, 24, 25, 26, 27, 35, 36, 37, 38, 39, 40, 42, 50}};
  short Tmp_t;
  short Tmp_y;

  Tmp_t = Em30_me_tate_a;
  Tmp_y = Em30_me_yoko_a;
  if (Em30_me_tate > Em30_me_tate_d) {
    Em30_me_tate_a = -1;
  }
  if (Em30_me_tate < Em30_me_tate_d) {
    Em30_me_tate_a = 1;
  }
  if (Em30_me_yoko > Em30_me_yoko_d) {
    Em30_me_yoko_a = -1;
  }
  if (Em30_me_yoko < Em30_me_yoko_d) {
    Em30_me_yoko_a = 1;
  }
  if (Tmp_t == Em30_me_tate_a * -1) {
    Em30_me_tate_mv = Em30_me_tate_mv * 2 / 3;
  }
  if (Tmp_y == Em30_me_yoko_a * -1) {
    Em30_me_yoko_mv = Em30_me_yoko_mv * 2 / 3;
  }
  if (Em30_me_tate == Em30_me_tate_d && __abs(Em30_me_tate_mv) < 3) {
    Em30_me_tate = Em30_me_tate_d;
    Em30_me_tate_a = 0;
    Em30_me_tate_mv = 0;
  }
  if (Em30_me_yoko == Em30_me_yoko_d && __abs(Em30_me_yoko_mv) < 3) {
    Em30_me_yoko = Em30_me_yoko_d;
    Em30_me_yoko_a = 0;
    Em30_me_yoko_mv = 0;
  }
  Em30_me_tate_mv += Em30_me_tate_a;
  Em30_me_yoko_mv += Em30_me_yoko_a;
  Tmp_t = Em30_me_tate;
  Tmp_y = Em30_me_yoko;
  Em30_me_tate += Em30_me_tate_mv;
  Em30_me_yoko += Em30_me_yoko_mv;
  if (Em30_me_tate > 20) {
    Em30_me_tate = 20;
  }
  if (Em30_me_tate < -17) {
    Em30_me_tate = -17;
  }
  if (Em30_me_yoko > 20) {
    Em30_me_yoko = 20;
  }
  if (Em30_me_yoko < -17) {
    Em30_me_yoko = -17;
  }
  Tmp_t = Em30_me_tate - Tmp_t;
  Tmp_y = Em30_me_yoko - Tmp_y;
  Texture_Move_GT3(&pP_ptr->Attribute, pEm->Tpage + 2, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e2, (long)Me3.v);
  Texture_Move_GT4(&pP_ptr->Attribute, pEm->Tpage + 2, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e2, (long)Me4.v);
}

typedef struct EM30_K5_T {
  uchar v[5];
} EM30_K5_T;
typedef struct EM30_K3_T {
  uchar v[3];
} EM30_K3_T;
typedef struct EM30_K6_T {
  uchar v[3][2];
} EM30_K6_T;

static const EM30_K5_T Em30_kuchi0_init = {{0x04, 0x20, 0x55, 0x5c, 0x68}};
static const EM30_K3_T Em30_kuchi1_init = {{0x02, 0x09, 0x16}};
static const EM30_K6_T Em30_kuchi2_init = {{{0x00, 0x2f}, {0x3e, 0x43}, {0x5f, 0x43}}};

static void Em30_kuchi_mv(ENEMY_WORK *pEm, PARTS_W *pP_ptr, uchar *pK_tbl) {
  EM30_K5_T Kuchi0 = Em30_kuchi0_init;
  EM30_K3_T Kuchi1 = Em30_kuchi1_init;
  EM30_K6_T Kuchi2 = Em30_kuchi2_init;
  uchar Zan;
  short Tmp_t;
  short Tmp_y;

  pK_tbl = pK_tbl;
  Zan = pK_tbl[EM30_FP(pEm)->K_seq * 2];
  if (Zan != 0xff) {
    Tmp_t = ((uchar (*)[2])pK_tbl)[EM30_FP(pEm)->K_seq][1];
    if (Tmp_t == 0xff) {
      EM30_FP(pEm)->K_timer = 0;
      EM30_FP(pEm)->K_seq = 0;
    } else if (EM30_FP(pEm)->K_timer) {
      EM30_FP(pEm)->K_timer--;
    } else {
      EM30_FP(pEm)->K_timer = Tmp_t;
      EM30_FP(pEm)->K_seq++;
      Tmp_t = Kuchi2.v[Zan][1] - Kuchi2.v[EM30_FP(pEm)->K_zan][1];
      Tmp_y = Kuchi2.v[Zan][0] - Kuchi2.v[EM30_FP(pEm)->K_zan][0];
      EM30_FP(pEm)->K_zan = Zan;
      Texture_Move_GT3(&pP_ptr->Attribute, pEm->Tpage + 0, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e0,
                       (long)Kuchi0.v);
      Texture_Move_GT4(&pP_ptr->Attribute, pEm->Tpage + 0, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e0,
                       (long)Kuchi1.v);
    }
  }
}

static EM30_PFUNC Em30_core_me_sa_tbl[4] = {
  Em30_core_mv00, Em30_core_mv01, Em30_core_mv02, 0,
};

static void Em30_core_me_sa(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  Em30_core_me_sa_tbl[EM30_FP(pEm)->Me_r_0](pEm, pP_ptr);
}

static void Em30_core_mv00(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
}

static void Em30_core_mv01(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  pP_ptr = pP_ptr;
  pP_ptr = pP_ptr;
  pP_ptr = pP_ptr;
  switch (EM30_FP(pEm)->Me_r_1) {
    case 0:
      SA_RATE(pP_ptr, 1) += 1024;
      if (SA_RATE(pP_ptr, 1) > 4096) {
        SA_RATE(pP_ptr, 1) = 4096;
        EM30_FP(pEm)->Me_r_1 = 1;
        EM30_FP(pEm)->Me_timer0 = 0;
        Em30_me_yoko_d = 14 - Rnd() % 28;
        Em30_me_tate_d = 14 - Rnd() % 28;
      }
      break;
    case 1:
      SA_RATE(pP_ptr, 1) -= EM30_FP(pEm)->Me_timer0;
      EM30_FP(pEm)->Me_timer0 += 100;
      if (SA_RATE(pP_ptr, 1) < 0) {
        SA_RATE(pP_ptr, 1) = 0;
        EM30_FP(pEm)->Me_r_0 = 0;
        EM30_FP(pEm)->Me_r_1 = 0;
        Em30_me_yoko_d = 0;
        Em30_me_tate_d = 0;
      }
      break;
  }
  Sa_parts_allmv(pEm, pP_ptr);
}

static void Em30_core_mv02(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  switch (EM30_FP(pEm)->Me_r_1) {
    case 0:
      SA_RATE(pP_ptr, 1) += 1024;
      if (SA_RATE(pP_ptr, 1) > 3072) {
        SA_RATE(pP_ptr, 1) = 3072;
        EM30_FP(pEm)->Me_r_1 = 1;
        EM30_FP(pEm)->Me_timer0 = 0;
        EM30_FP(pEm)->Me_timer1 = 3;
      }
      break;
    case 1:
      SA_RATE(pP_ptr, 1) -= 500;
      EM30_FP(pEm)->Me_timer0 += 100;
      if (EM30_FP(pEm)->Me_timer1-- == 0) {
        EM30_FP(pEm)->Me_timer1 = 3;
        EM30_FP(pEm)->Me_r_1 = 2;
      }
      break;
    case 2:
      SA_RATE(pP_ptr, 1) += 500;
      EM30_FP(pEm)->Me_timer0 -= 100;
      if (EM30_FP(pEm)->Me_timer1-- == 0) {
        EM30_FP(pEm)->Me_timer1 = 3;
        EM30_FP(pEm)->Me_r_1 = 1;
      }
      break;
  }
  Em30_me_yoko_d = 14 - Rnd() % 28;
  Em30_me_tate_d = 14 - Rnd() % 28;
  Sa_parts_allmv(pEm, pP_ptr);
}

static void Em30_syoku(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  switch (pEm->Routine_1) {
    case 0:
      pEm->Timer0 = 512;
      pEm->Routine_1 = 1;
    case 1:
      SA_RATE(pP_ptr, 0) -= pEm->Timer0;
      SA_RATE(pP_ptr, 1) += pEm->Timer0;
      if (SA_RATE(pP_ptr, 1) > 1572) {
        pEm->Timer0 -= 64;
        if (pEm->Timer0 < 192) {
          pEm->Routine_1 = 2;
          pEm->Timer0 = 192;
        }
      } else {
        pEm->Timer0 += 64;
        if (pEm->Timer0 > 384) {
          pEm->Timer0 = 384;
        }
      }
      break;
    case 2:
      SA_RATE(pP_ptr, 0) += pEm->Timer0;
      SA_RATE(pP_ptr, 1) -= pEm->Timer0;
      if (SA_RATE(pP_ptr, 1) < 512) {
        pEm->Timer0 -= 48;
        if (pEm->Timer0 < 144) {
          pEm->Routine_1 = 1;
          pEm->Timer0 = 256;
        }
      } else {
        pEm->Timer0 += 48;
        if (pEm->Timer0 > 256) {
          pEm->Timer0 = 256;
        }
      }
      break;
  }
  Sa_parts_allmv(pEm, pP_ptr);
}

static void Em30_hand(ENEMY_WORK *pEm, MATRIX *pM) {
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr[0].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[1].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[2].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[4].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[5].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[6].M, pM);
}
