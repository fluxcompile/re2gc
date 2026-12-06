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

/* Em31: G, second form (William Birkin with the big claw arm). */

typedef struct EM31_FREE {
  uchar Dm_timer0;         /* 0x00 */
  uchar Dm_cnt;            /* 0x01 */
  uchar At_timer;          /* 0x02 */
  uchar plus_life;         /* 0x03 */
  ushort Etc_flg;          /* 0x04 */
  char Iki_timer;          /* 0x06 */
  char Me_timer1;          /* 0x07 */
  uchar Me_r_0;            /* 0x08 */
  uchar Me_r_1;            /* 0x09 */
  short Me_timer0;         /* 0x0A */
  ushort life_timer;       /* 0x0C */
  uchar Yane_cnt;          /* 0x0E */
  uchar Yane_no;           /* 0x0F */
  uchar ikaku_num;         /* 0x10 */
  uchar Mg_rout0;          /* 0x11 */
  char Mg_timer0;          /* 0x12 */
  short Mg_dir;            /* 0x14 */
  uchar Fire_c;            /* 0x16 */
} EM31_FREE;

#define EM31_FP(pEm) ((EM31_FREE *)&(pEm)->Free)

/* EM31_FREE.Etc_flg */
#define EM31_ETC_NO_DM_COUNT 0x1
#define EM31_ETC_DM_DECAY 0x2
#define EM31_ETC_LOW_LIFE 0x4
#define EM31_ETC_DEAD 0x10
#define EM31_ETC_BREATHING 0x20
#define EM31_ETC_CLAWS_TINTED 0x40
#define EM31_ETC_NO_FLINCH 0x80
#define EM31_ETC_MUTATED 0x100
#define EM31_ETC_FLINCHING 0x200

typedef void (*EM31_FUNC)(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
typedef void (*EM31_BR_FUNC)(ENEMY_WORK *pEm);
typedef void (*EM31_ME_FUNC)(ENEMY_WORK *pEm, PARTS_W *pP_ptr);

static void Em31_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_Move_type02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv00_br(ENEMY_WORK *pEm);
static void Em31_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv01_br(ENEMY_WORK *pEm);
static void Em31_mv01_br1(ENEMY_WORK *pEm);
static void Em31_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv02_br(ENEMY_WORK *pEm);
static void Em31_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv03_br(ENEMY_WORK *pEm);
static void Em31_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv04_br(ENEMY_WORK *pEm);
static void Em31_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv05_br(ENEMY_WORK *pEm);
static void Em31_mv05_br1(ENEMY_WORK *pEm);
static void Em31_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv06_br(ENEMY_WORK *pEm);
static void Em31_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv07_br(ENEMY_WORK *pEm);
static void Em31_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv08_br(ENEMY_WORK *pEm);
static void Em31_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv09_br(ENEMY_WORK *pEm);
static void Em31_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv0a_br(ENEMY_WORK *pEm);
static void Em31_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv0b_br(ENEMY_WORK *pEm);
static void Em31_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_mv0c_br(ENEMY_WORK *pEm);
static void Em31_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_Tume_color(ENEMY_WORK *pEm);
static void Em31_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_firedm(ENEMY_WORK *pEm);
static void Em31_ryudm(ENEMY_WORK *pEm);
static void Em31_bomdm(ENEMY_WORK *pEm);
static void Em31_rocketdm(ENEMY_WORK *pEm);
static void Em31_spdm(ENEMY_WORK *pEm);
static void Em31_mgdm(ENEMY_WORK *pEm);
static void Em31_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldamege_Em131(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldie_Em131(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em31_core_me_mv(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em31_core_me_sa(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em31_core_mv00(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em31_core_mv01(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em31_core_mv02(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em31_hand(ENEMY_WORK *pEm, MATRIX *pM);
static void Em31_hand_left(ENEMY_WORK *pEm, MATRIX *pM);

static EM31_FUNC Em31_routine_0[8] = {
  Em31_Init, Em31_Move, Em31_Damage, Em31_Die, Em31_Scenario, 0, 0, Em31_Dead,
};
static char Em31_iki[64] = {
  12, 23, 35, 43, 51, 60, 66, 71, 75, 79, 82, 86, 89, 92, 94, 96, 97, 98, 99, 100, 99, 98, 97, 96, 94, 92, 89, 87, 85,
  83, 80, 78, 75, 72, 68, 65, 62, 58, 54, 49, 44, 39, 34, 29, 24, 19, 13, 7, 0, -6, -15, -11, -26, -30, -32, -34, -35,
  -35, -34, -31, -25, -20, -10, 0
};
static char Em31_me_tate = 0;
static char Em31_me_yoko = 0;
static short Em31_me_tate_mv = 0;
static short Em31_me_yoko_mv = 0;
static short Em31_me_tate_a = 0;
static short Em31_me_yoko_a = 0;
static char Em31_me_tate_d = 0;
static char Em31_me_yoko_d = 0;
static EM31_FUNC Em31_Move_type[4] = {
  Em31_Move_type00, Em31_Move_type01, Em31_Move_type02, Em31_Move_type00,
};
static EM31_BR_FUNC Em31_mv_br_type00[10] = {
  Em31_mv00_br, Em31_mv01_br, Em31_mv02_br, Em31_mv03_br, Em31_mv04_br, Em31_mv05_br, Em31_mv07_br,
  Em31_mv0a_br, Em31_mv0b_br, Em31_mv0c_br,
};
static EM31_FUNC Em31_mv_type00[10] = {
  Em31_mv00, Em31_mv01, Em31_mv02, Em31_mv03, Em31_mv04, Em31_mv05, Em31_mv07, Em31_mv0a,
  Em31_mv0b, Em31_mv0c,
};
static EM31_BR_FUNC Em31_mv_br_type01[7] = {
  Em31_mv00_br, Em31_mv01_br1, Em31_mv06_br, 0, Em31_mv06_br, Em31_mv05_br1, Em31_mv07_br,
};
static EM31_FUNC Em31_mv_type01[7] = {
  Em31_mv00, Em31_mv01, Em31_mv06, 0, Em31_mv06, Em31_mv05, Em31_mv07,
};
static EM31_BR_FUNC Em31_mv_br_type02[2] = {
  Em31_mv08_br, Em31_mv09_br,
};
static EM31_FUNC Em31_mv_type02[2] = {
  Em31_mv08, Em31_mv09,
};

void Em131(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  VECTOR Pv;
  short Max_life[2] = {500, 0};
  short Rot;

  Pv = *(VECTOR *)&PL->Pos_x;
  Root_ck(pEm, &Pv, 0, 0);
  if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (EM31_FP(pEm)->Etc_flg & EM31_ETC_DM_DECAY && EM31_FP(pEm)->Dm_timer0-- == 0) {
    if (EM31_FP(pEm)->Dm_cnt) {
      EM31_FP(pEm)->Dm_cnt--;
    }
    EM31_FP(pEm)->Dm_timer0 = 15;
    if (!EM31_FP(pEm)->Dm_cnt) {
      EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_DM_DECAY;
    }
  }
  if (pEm->Life <= 500 && EM31_FP(pEm)->life_timer) {
    EM31_FP(pEm)->life_timer--;
  }
  if (!(G.System_flg & SYS_EASY) && EM31_FP(pEm)->plus_life-- == 0 && EM31_FP(pEm)->life_timer) {
    EM31_FP(pEm)->plus_life = 7;
    if (pEm->Life > 0 && pEm->Life < Max_life[pEm->Type & 1]) {
      pEm->Life++;
    }
  }
  if (EM31_FP(pEm)->At_timer) {
    EM31_FP(pEm)->At_timer--;
  }
  if (EM31_FP(pEm)->Fire_c) {
    EM31_FP(pEm)->Fire_c--;
  }
  if (EM31_FP(pEm)->Etc_flg & EM31_ETC_BREATHING) {
    pP_ptr = &pEm->pSin_parts_ptr[1];
    SA_RATE(pP_ptr, 0) = 0x1000 - Em31_iki[EM31_FP(pEm)->Iki_timer] * 16;
    Sa_parts_allmv(pEm, pP_ptr);
    pP_ptr = &pEm->pSin_parts_ptr[2];
    SA_RATE(pP_ptr, 0) -= (1 - (EM31_FP(pEm)->Iki_timer & 1) * 2) * 128;
    SA_RATE(pP_ptr, 1) += (1 - (EM31_FP(pEm)->Iki_timer & 1) * 2) * 128;
    Sa_parts_allmv(pEm, pP_ptr);
    EM31_FP(pEm)->Iki_timer++;
    EM31_FP(pEm)->Iki_timer &= 0x3f;
    if (EM31_FP(pEm)->Iki_timer & 0x10) {
      Em31_me_tate_d = 15 - Rnd() % 30;
      Em31_me_yoko_d = 15 - Rnd() % 30;
    }
  }
  Em31_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  Em31_mgdm(pEm);
  pEm->pEnemy_ptr = PL;
  Rot_neck_em_n(pEm, pEm->Cdir_y, &Rot);
  Rot &= 0xfff;
  if (Rot > 0x800) {
    Rot -= 0xfff;
  }
  pP_ptr = &pEm->pSin_parts_ptr[3];
  pP_ptr->Cdir_y += Rot;
  RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
  pP_ptr->Cdir_y -= Rot;
  Em31_core_me_mv(pEm, &pEm->pSin_parts_ptr[4]);
  Em31_core_me_sa(pEm, &pEm->pSin_parts_ptr[4]);
  Em_seq_sound(pEm);
  Oba_ck_em(pEm);
  Sca_ck_em(pEm, 0x400);
}

static void Em31_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  char Tbl[15] = {14, 19, 22, 24, 25, 26, 27, 35, 36, 37, 38, 39, 40, 42, 50};
  PARTS_W *pP_ptr;
  ulong i;

  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  if (G.System_flg & SYS_US) {
    pEm->Life = 700;
    if (G.System_flg & SYS_EASY) {
      pEm->Life = 600;
    }
  } else {
    pEm->Life = 700;
    if (G.System_flg & SYS_EASY) {
      pEm->Life = 600;
    }
  }
  if (Hard_flg) {
    pEm->Life = 1200;
  }
  pEm->D_life_u = 0;
  pEm->D_life_c = 0;
  pEm->D_life_d = 0;
  pP_ptr = &pEm->pSin_parts_ptr[3];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 3;
  NECK_FP(pP_ptr)->N_rot_y = 0;
  NECK_FP(pP_ptr)->N_rot_z = 0;
  NECK_FP(pP_ptr)->Add_dir_y = 32;
  NECK_FP(pP_ptr)->Add_dir_z = 32;
  NECK_FP(pP_ptr)->L_rot_y = 612;
  NECK_FP(pP_ptr)->L_rot_z = 312;
  EM31_FP(pEm)->Dm_timer0 = 0;
  EM31_FP(pEm)->Dm_cnt = 0;
  EM31_FP(pEm)->At_timer = 0;
  EM31_FP(pEm)->Etc_flg = 0;
  EM31_FP(pEm)->Iki_timer = 0;
  EM31_FP(pEm)->Me_r_0 = 0;
  EM31_FP(pEm)->Me_r_1 = 0;
  EM31_FP(pEm)->plus_life = 5;
  EM31_FP(pEm)->life_timer = 2000;
  EM31_FP(pEm)->Yane_cnt = 0;
  EM31_FP(pEm)->Yane_no = 0;
  EM31_FP(pEm)->ikaku_num = 0;
  Em31_me_tate = 0;
  Em31_me_yoko = 0;
  Em31_me_tate_mv = 0;
  Em31_me_yoko_mv = 0;
  Em31_me_tate_a = 0;
  Em31_me_yoko_a = 0;
  Em31_me_tate_d = 0;
  Em31_me_yoko_d = 0;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -1500;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 900;
  pEm->Atd[0].At_h = 1500;
  pEm->Atd[0].At_d = 900;
  pEm->Atd[0].W = 900;
  pEm->Atd[0].D = 900;
  pEm->Eff_at_r = 800;
  pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
  SET_MOTION(pEm, 0, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x3200384, 0, (VECTOR *)pEm->pSin_parts_ptr->Workm.t);
  G.pPldamage_Em[pEm->Id - 16] = (void *)Pldamege_Em131;
  G.pPldie_Em[pEm->Id - 16] = (void *)Pldie_Em131;
  pEm->Be_flg |= BE_NO_PUSH;
  i = 18;
  pP_ptr = pEm->pSin_parts_ptr;
  do {
    pP_ptr->Poly_rgb = 0x808080;
    pP_ptr++;
  } while (--i != 0);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  SA_RATE(pP_ptr, 0) = 0;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  SA_RATE(pP_ptr, 0) = 0;
  SA_RATE(pP_ptr, 1) = 0;
  Sa_parts_allmv(pEm, pP_ptr);
  pEm->Routine_1 = 7;
  SET_MOTION(pEm, 19, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  SA_RATE(pP_ptr, 0) = 0x1000;
  SA_RATE(pP_ptr, 1) = 0;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  SA_RATE(pP_ptr, 0) = 0x1000;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[6];
  pP_ptr->Be_flg |= PARTS_SCALE;
  pP_ptr->Size_x = 0x800;
  pP_ptr->Size_y = 0x200;
  pP_ptr->Size_z = 0x800;
  pP_ptr = &pEm->pSin_parts_ptr[7];
  pP_ptr->Be_flg |= PARTS_SCALE;
  pP_ptr->Size_x = 0x800;
  pP_ptr->Size_y = 0x200;
  pP_ptr->Size_z = 0x800;
  pP_ptr = &pEm->pSin_parts_ptr[8];
  pP_ptr->Be_flg |= PARTS_SCALE;
  pP_ptr->Size_x = 0x800;
  pP_ptr->Size_y = 0x200;
  pP_ptr->Size_z = 0x800;
  pP_ptr = &pEm->pSin_parts_ptr[3];
  pP_ptr->Be_flg |= PARTS_SCALE;
  pP_ptr->Size_x = 0x1000;
  pP_ptr->Size_y = 0x200;
  pP_ptr->Size_z = 0x1000;
  if ((pEm->Type & 0xfff) == 2) {
    pEm->Timer0 = 60;
    pEm->Life = 5000;
    pEm->Be_flg |= BE_NO_OBA;
    EM31_FP(pEm)->Yane_no |= (Rnd() & 1) << 4;
    pEm->pKage_work->Use = 0;
    pEm->Routine_1 = 0;
    pEm->Routine_2 = 3;
    i = 18;
    pP_ptr = pEm->pSin_parts_ptr;
    do {
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr++;
    } while (--i != 0);
    pP_ptr = &pEm->pSin_parts_ptr[6];
    pP_ptr->Be_flg &= ~PARTS_SCALE;
    pP_ptr = &pEm->pSin_parts_ptr[7];
    pP_ptr->Be_flg &= ~PARTS_SCALE;
    pP_ptr = &pEm->pSin_parts_ptr[8];
    pP_ptr->Be_flg &= ~PARTS_SCALE;
  }
  if ((pEm->Type & 0xfff) == 3) {
    pEm->Life = 5000;
    pEm->Be_flg |= BE_NO_SCA | BE_NO_OBA;
    pEm->pKage_work->Use = 0;
    pEm->Routine_1 = 9;
    pEm->Routine_2 = 0;
    i = 18;
    pP_ptr = pEm->pSin_parts_ptr;
    do {
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr++;
    } while (--i != 0);
    pP_ptr = &pEm->pSin_parts_ptr[6];
    pP_ptr->Be_flg &= ~PARTS_SCALE;
    pP_ptr = &pEm->pSin_parts_ptr[7];
    pP_ptr->Be_flg &= ~PARTS_SCALE;
    pP_ptr = &pEm->pSin_parts_ptr[8];
    pP_ptr->Be_flg &= ~PARTS_SCALE;
  }
}

static void Em31_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em31_Move_type[pEm->Type & 0x3f](pEm, Kan, Seq);
}

static void Em31_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em31_mv_br_type00[pEm->Routine_1](pEm);
  Em31_mv_type00[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em31_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em31_mv_br_type01[pEm->Routine_1](pEm);
  Em31_mv_type01[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em31_Move_type02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em31_mv_br_type02[pEm->Routine_1](pEm);
  Em31_mv_type02[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em31_mv00_br(ENEMY_WORK *pEm) {
  short ck;
  short Dir1;
  ulong LL;

  LL = pEm->L_pl;
  ck = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 800);
  pEm->Routine_1 = 1;
}

static void Em31_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 31, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      pEm->Timer3 = 1;
      pEm->Timer2 = 1;
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      break;
  }
}

static void Em31_mv01_br(ENEMY_WORK *pEm) {
  short Dir0;
  short Dir1;
  short Dir2;
  ulong LL;
  ulong Ck;

  Ck = 0;
  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1224);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 624);
  Dir2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  if (!EM31_FP(pEm)->life_timer) {
    pEm->Type = 1;
    SET_ROUTINE(pEm, 1, 6, 0, 0);
    return;
  }
  if (pEm->Life < 100) {
    pEm->Type = 1;
    SET_ROUTINE(pEm, 1, 6, 0, 0);
    return;
  }
  if (!Dir2 && LL < 1500) {
    SET_ROUTINE(pEm, 1, 5, 0, 0);
    pEm->Timer0 = 40;
    return;
  }
  if (!EM31_FP(pEm)->At_timer && !PL->Damage_cnt) {
    if (!Dir2 && LL < 3400 && LL > 2500) {
      SET_ROUTINE(pEm, 1, 2, 0, 0);
      Ck = 1;
    }
  }
  if (LL < 2500 && !Dir0 && !PL->Damage_cnt && EM31_FP(pEm)->At_timer < 10) {
    SET_ROUTINE(pEm, 1, 4, 0, 0);
    Ck = 1;
  }
  if (EM31_FP(pEm)->At_timer && !PL->Damage_cnt && !Dir1 && LL < 3400 && (G.Room_player_flg & ROOM_PL_RUN) &&
      !(Rnd() & 3)) {
    SET_ROUTINE(pEm, 1, 8, 0, 0);
    Ck = 1;
  }
  if (PL->Life && PL->Life < 60 && Ck == 1) {
    EM31_FP(pEm)->ikaku_num++;
    if (EM31_FP(pEm)->ikaku_num < 3) {
      SET_ROUTINE(pEm, 1, 3, 0, 0);
    } else {
      EM31_FP(pEm)->ikaku_num = 0;
    }
  }
}

static void Em31_mv01_br1(ENEMY_WORK *pEm) {
  short ck;
  short Dir1;
  ulong LL;
  short Dir0;

  LL = pEm->L_pl;
  ck = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1524);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 624);
  Dir0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  if (!Dir0 && LL < 1500) {
    SET_ROUTINE(pEm, 1, 5, 0, 0);
  }
  if (!EM31_FP(pEm)->At_timer && !PL->Damage_cnt && !Dir1 && LL < 3000) {
    SET_ROUTINE(pEm, 1, 2, 0, 0);
  }
}

static void Em31_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 31, 0);
      if (pEm->Type & 1) {
        SET_MOTION(pEm, 2, 0, 31, 0);
      }
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
    case 1:
      if (!(pEm->Type & 1)) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 32);
        if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 824)) {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 48);
        }
      } else {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
        if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 824)) {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
        }
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Hokan_flg > 15) {
        pEm->Spd_x >>= 1;
      }
      if (!Hit_ck_point4((VECTOR *)&pEm->Pos_x, G.Cccut)) {
        pEm->Spd_x += 20;
      }
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Timer0++;
        if ((pEm->Type & 1) && (Rnd() & 1)) {
          Snd_se_enem(9, pEm);
        }
        if (!(pEm->Type & 1) && !(pEm->Timer0 & 1)) {
          Snd_se_enem(13, pEm);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em31_mv02_br(ENEMY_WORK *pEm) {
}

static void Em31_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;
  SVECTOR Sv1;
  PARTS_W *pP_ptr;
  short Dir;
  uchar Ck;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 15, 0);
      pEm->Routine_2 = 1;
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Timer3 = 0;
      pEm->Timer2 = 0;
      pEm->Timer1 = 0;
      if (PL->Life > 60) {
        pEm->Move_cnt = 15;
        Spd_get(pEm, Kan, Seq, 0);
      }
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Hokan_flg) {
        pEm->Spd_x >>= 1;
        pEm->Spd_z >>= 1;
      }
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM31_FP(pEm)->At_timer = 20;
        EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_NO_FLINCH;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt > 5 && pEm->Move_cnt < 19 && !pEm->Timer3) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 8);
        if (pEm->L_pl > 3800 || Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1424)) {
          SET_ROUTINE(pEm, 1, 1, 0, 0);
          EM31_FP(pEm)->At_timer = 10;
        }
      }
      if (pEm->Move_cnt == 40 && pEm->L_pl < 3000 && !pEm->Timer3) {
        SET_MOTION(pEm, 7, 0, 15, 0);
        pEm->Timer3 = 1;
        if (PL->Damage_cnt & DAMAGE_LOCK && PL->Life > 0) {
          PL->Damage_cnt = 0;
        }
      }
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        EM31_FP(pEm)->Etc_flg |= EM31_ETC_NO_FLINCH;
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
        if (pEm->Timer3 && Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1024)) {
          pEm->Cdir_y += 128;
        }
        Sv0.vx = 0;
        Sv0.vy = -300;
        Sv0.vz = 0;
        Sv1.vx = 0;
        Sv1.vy = 400;
        Sv1.vz = 0;
        Em31_hand(pEm, &M);
        if ((L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 1200, &Sv0) || L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 1200, &Sv1)) &&
            !PL->Damage_cnt) {
          Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z) - 1024;
          Ck = 0;
          if (((PL->Cdir_y - Dir + 1024) & 0xfff) < 2048) {
            Ck = 1;
          }
          if (pEm->Timer3) {
            Ck ^= 1;
            Dir -= 2048;
          }
          if (!Us_flg) {
            if (Hard_flg) {
              Pl_life_down(20, 1);
            } else {
              Pl_life_down(15, 1);
            }
          } else {
            Pl_life_down(20, 1);
          }
          SET_ROUTINE(PL, 2, Ck + 2, 0, 0);
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_NO_DM_COUNT;
          pEm->Timer2 = 6;
          Snd_se_enem(3, pEm);
          Em31_Tume_color(pEm);
          Rumble_pulse(8, 0);
          Rumble_set(8, 250, 4);
        }
        Sv0.vx = 0;
        Sv0.vy = 1000;
        Sv0.vz = 0;
        ApplyMatrixSV(&M, &Sv0, &Sv0);
        M.t[0] += Sv0.vx;
        M.t[1] += Sv0.vy;
        M.t[2] += Sv0.vz;
        Sca_get_ground((VECTOR *)M.t, 600, 0x8000, 1);
        if (Ground_in_flg) {
          pP_ptr = &pEm->pSin_parts_ptr[6];
          Sv0.vx = 0;
          Sv0.vy = 1000;
          Sv0.vz = 0;
          pP_ptr->Workm = M;
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vx += 64 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vy += 128 - (Rnd() & 0xff);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vz += 64 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          if (!pEm->Timer1) {
            Snd_se_enem(7, pEm);
            pEm->Timer1 = 7;
          }
        }
      }
      G.Status_flg &= ~STAT_QUAKE1;
      if (pEm->Timer1) {
        pEm->Timer1--;
        G.Status_flg |= STAT_QUAKE1;
      }
      if (pEm->Timer2) {
        pEm->Timer2--;
        Em31_hand(pEm, &M);
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 1256 - Rnd() * 2;
        Sv0.vz = 256 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        pP_ptr->Workm = M;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        pP_ptr = PL->pSin_parts_ptr;
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 0;
        Sv0.vz = 256 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 4096), 0, &pP_ptr->Workm, &Sv0);
      }
      break;
  }
}

static void Em31_mv03_br(ENEMY_WORK *pEm) {
  short Dir2;
  ulong LL;

  if (!EM31_FP(pEm)->life_timer) {
    pEm->Type = 1;
    SET_ROUTINE(pEm, 1, 6, 0, 0);
    return;
  }
  if (pEm->Life < 100) {
    pEm->Type = 1;
    SET_ROUTINE(pEm, 1, 6, 0, 0);
    return;
  }
  LL = pEm->L_pl;
  Dir2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  if (!PL->Damage_cnt && pEm->Move_cnt > 10) {
    if (!Dir2 && LL < 1500) {
      if (PL->Spd_x > 0 && !Cdir_ck(pEm, PL)) {
        SET_ROUTINE(pEm, 1, 4, 0, 0);
        EM31_FP(pEm)->ikaku_num = 0;
      }
      if (PL->Spd_x < 0 && Cdir_ck(pEm, PL)) {
        SET_ROUTINE(pEm, 1, 4, 0, 0);
        EM31_FP(pEm)->ikaku_num = 0;
      }
    }
  }
  if ((Dir2 || LL > 5000) && pEm->Move_cnt > 25) {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
    EM31_FP(pEm)->At_timer = 10;
  }
}

static void Em31_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 23, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 60;
    case 1:
      if (pEm->Hokan_flg) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
      }
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        if (pEm->L_pl < 3400) {
          if (!(Rnd() & 3)) {
            SET_MOTION(pEm, 6, 0, 15, 0);
            pEm->Routine_2 = 3;
            break;
          }
          SET_ROUTINE(pEm, 1, 2, 0, 0);
          break;
        }
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM31_FP(pEm)->At_timer = 15;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 18) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM31_FP(pEm)->At_timer = 15;
      }
      break;
  }
}

static void Em31_mv04_br(ENEMY_WORK *pEm) {
}

static void Em31_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;
  SVECTOR Sv1;
  PARTS_W *pP_ptr;

  EM31_FP(pEm)->Etc_flg |= EM31_ETC_NO_FLINCH;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 15, 0);
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 = 1;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
      pEm->Timer3 = 0;
      pEm->Timer2 = 0;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        PL->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Routine_2 = 2;
        if (PL->Life > 20) {
          pEm->Routine_2 = 5;
          pEm->Timer2 = 0;
          if (!((Rnd() >> (Rnd() & 3)) & 3)) {
            SET_ROUTINE(pEm, 1, 2, 0, 0);
          }
        }
        if (!pEm->Timer3) {
          SET_ROUTINE(pEm, 1, 1, 0, 0);
          EM31_FP(pEm)->At_timer = 15;
        }
      }
      Add_speedXZ(pEm, 0);
      Em31_hand_left(pEm, &M);
      pP_ptr = &pEm->pSin_parts_ptr[9];
      pP_ptr->Workm = M;
      if (Get_le32(pEm->pNow_seq) & 0x30000 && !pEm->Timer3) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 128);
        Sv0.vx = 0;
        Sv0.vy = 0;
        Sv0.vz = 0;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        if (L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 800, &Sv0) && !PL->Damage_cnt) {
          SET_ROUTINE(PL, 5, 0, 0, 0);
          PL->Neck_flg |= NECK_FORWARD;
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_NO_DM_COUNT;
          pEm->Timer3 = 1;
          Snd_se_enem(8, pEm);
          Rumble_pulse(2, 0);
          Rumble_set(15, 120, 0);
        }
      }
      if (pEm->Timer3 && Get_le32(pEm->pNow_seq) & 0x30000) {
        PL->Pos_x = M.t[0];
        PL->Pos_z = M.t[2];
        if (!(pEm->Move_cnt & 3)) {
          pP_ptr = &PL->pSin_parts_ptr[4];
          Esp_call(ESP_BIT(ESP_SMOKE, 0xb, 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
          pP_ptr = &PL->pSin_parts_ptr[7];
          Esp_call(ESP_BIT(ESP_SMOKE, 0xb, 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        }
      }
      if (!(Get_le32(pEm->pNow_seq) & 0x30000) && pEm->Timer3 && !pEm->Timer2) {
        SET_ROUTINE(PL, 1, 0, 0, 0);
        PL->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Be_flg &= ~BE_GRAB;
        PL->Be_flg &= ~BE_GRAB;
      }
      if (!(Get_le32(pEm->pNow_seq) & 0x30000) && pEm->Timer3) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 64);
      }
      break;
    case 2:
      SET_MOTION(pEm, 9, 0, 7, 0);
      pEm->Routine_2 = 3;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 2048);
      PL->pEnemy_ptr = pEm;
      Set_base_pos(PL, Kan, Seq, 0);
      SET_ROUTINE(PL, 6, 0, 0, 0);
      PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      PL->Damage_cnt |= DAMAGE_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Be_flg |= BE_GRAB;
      PL->Be_flg |= BE_GRAB;
      PL->Cdir_y = pEm->Cdir_y + 2048;
      G.System_flg |= SYS_EM_KILL;
      Pl_life_down(500, 0);
    case 3:
      Null_pos_set(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_MOTION(pEm, 23, 0, 15, 0);
        pEm->Routine_2 = 4;
      }
      if (pEm->Move_cnt == 6) {
        Snd_se_enem(5, pEm);
        Em31_Tume_color(pEm);
      }
      Em31_hand(pEm, &M);
      pP_ptr = &pEm->pSin_parts_ptr[6];
      pP_ptr->Workm = M;
      if (pEm->Move_cnt > 6 && !(pEm->Move_cnt & 3)) {
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 328 - Rnd();
        Sv0.vz = 256 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
      }
      break;
    case 4:
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Hokan_flg = 15;
      }
      break;
    case 5:
      SET_MOTION(pEm, 9, 1, 7, 0);
      pEm->Routine_2 = 6;
      pEm->Timer3 = 0;
      Spd_get(pEm, Kan, Seq, 0);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
      pEm->Timer2 = 0;
      pEm->Timer1 = 0;
    case 6:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM31_FP(pEm)->At_timer = 30;
        EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_NO_FLINCH;
        if (pEm->Timer3) {
          EM31_FP(pEm)->At_timer = (Rnd() & 7) + 10;
        }
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      Add_speedXZ(pEm, 0);
      Em31_hand(pEm, &M);
      pP_ptr = &pEm->pSin_parts_ptr[6];
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
        Sv0.vx = 0;
        Sv0.vy = 0;
        Sv0.vz = 0;
        Sv1.vx = 0;
        Sv1.vy = 500;
        Sv1.vz = 0;
        if ((L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 800, &Sv0) || L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 800, &Sv1)) &&
            !PL->Damage_cnt) {
          if (Hard_flg) {
            Pl_life_down(25, 1);
          } else {
            Pl_life_down(15, 1);
          }
          SET_ROUTINE(PL, 2, 2, 0, 0);
          PL->Neck_flg |= NECK_FORWARD;
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_NO_DM_COUNT;
          pEm->Timer2 = 5;
          Snd_se_enem(4, pEm);
          Em31_Tume_color(pEm);
          pEm->Timer3 = 1;
          Rumble_pulse(8, 0);
          Rumble_set(8, 250, 4);
        }
        Sv0.vx = 0;
        Sv0.vy = 1000;
        Sv0.vz = 0;
        ApplyMatrixSV(&M, &Sv0, &Sv0);
        M.t[0] += Sv0.vx;
        M.t[1] += Sv0.vy;
        M.t[2] += Sv0.vz;
        Sca_get_ground((VECTOR *)M.t, 600, 0x8000, 1);
        if (Ground_in_flg) {
          pP_ptr = &pEm->pSin_parts_ptr[6];
          Sv0.vx = 0;
          Sv0.vy = 1000;
          Sv0.vz = 0;
          pP_ptr->Workm = M;
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vx += 64 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vy += 128 - (Rnd() & 0xff);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vz += 64 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          if (!pEm->Timer1) {
            Snd_se_enem(7, pEm);
            pEm->Timer1 = 7;
          }
        }
      }
      G.Status_flg &= ~STAT_QUAKE1;
      if (pEm->Timer1) {
        pEm->Timer1--;
        G.Status_flg |= STAT_QUAKE1;
      }
      if (pEm->Timer2) {
        pEm->Timer2--;
        Em31_hand(pEm, &M);
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 1256 - Rnd() * 2;
        Sv0.vz = 256 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        pP_ptr->Workm = M;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        pP_ptr = PL->pSin_parts_ptr;
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 0;
        Sv0.vz = 256 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 4096), 0, &pP_ptr->Workm, &Sv0);
      }
      if (pEm->Move_cnt == 10 && !pEm->Timer3) {
        SET_MOTION(pEm, 11, 0, 7, 0);
        pEm->Timer3 = 1;
      }
      break;
  }
}

static void Em31_mv05_br(ENEMY_WORK *pEm) {
  short Dir2;
  ulong LL;
  short ck0;
  short ck1;

  LL = pEm->L_pl;
  ck0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1524);
  ck1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 824);
  Dir2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  if (!EM31_FP(pEm)->life_timer) {
    pEm->Type = 1;
    SET_ROUTINE(pEm, 1, 6, 0, 0);
    return;
  }
  if (pEm->Life < 100) {
    pEm->Type = 1;
    SET_ROUTINE(pEm, 1, 6, 0, 0);
    return;
  }
  if (!Dir2 && LL > 2500) {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
  }
  if (!PL->Damage_cnt && pEm->Timer0 < 10 && !Dir2 && LL < 2500 && (G.Room_player_flg & ROOM_PL_RUN)) {
    SET_ROUTINE(pEm, 1, 4, 0, 0);
  }
}

static void Em31_mv05_br1(ENEMY_WORK *pEm) {
  short Dir;
  ulong LL;

  LL = pEm->L_pl;
  Dir = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  if (!Dir && LL > 2500) {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
  }
}

static void Em31_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 31, 0);
      if (pEm->Type & 1) {
        SET_MOTION(pEm, 2, 0, 31, 0);
      }
      pEm->Routine_2 = 1;
      pEm->Timer0 = 40;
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
        if (!Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400) && pEm->L_pl < 3000) {
          SET_ROUTINE(pEm, 1, 2, 0, 0);
          if (Rnd() & 1 || PL->Life <= 0) {
            SET_ROUTINE(pEm, 1, 4, 0, 0);
          }
        }
      }
  }
}

static void Em31_mv06_br(ENEMY_WORK *pEm) {
}

static void Em31_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;
  SVECTOR Sv1;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, (Rnd() & 1) + 12, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 8);
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM31_FP(pEm)->At_timer = 20;
        EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_NO_FLINCH;
      }
      Add_speedXZ(pEm, 0);
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        EM31_FP(pEm)->Etc_flg |= EM31_ETC_NO_FLINCH;
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
        Sv0.vx = 0;
        Sv0.vy = 0;
        Sv0.vz = 0;
        Sv1.vx = 0;
        Sv1.vy = 500;
        Sv1.vz = 0;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        if ((L_pos_ckXZM(&pP_ptr->Workm, (VECTOR *)&PL->Pos_x, 800, &Sv0) ||
             L_pos_ckXZM(&pP_ptr->Workm, (VECTOR *)&PL->Pos_x, 800, &Sv1)) &&
            !PL->Damage_cnt) {
          if (Hard_flg) {
            Pl_life_down(10, 0);
          } else {
            Pl_life_down(5, 0);
          }
          if (Pl_life_down(5, 0) == 2) {
            SET_ROUTINE(PL, 3, 0, 0, 0);
          } else {
            SET_ROUTINE(PL, 2, 0, 0, 0);
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          pEm->Timer2 = 2;
          Snd_se_enem(6, pEm);
          Em31_Tume_color(pEm);
          Rumble_pulse(6, 0);
          Rumble_set(8, 150, 4);
        }
      }
      if (pEm->Timer2) {
        pEm->Timer2--;
        Em31_hand(pEm, &M);
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 628 - Rnd();
        Sv0.vz = 256 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        pP_ptr->Workm = M;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 3096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        pP_ptr = PL->pSin_parts_ptr;
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 0;
        Sv0.vz = 256 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 0x1000), 0, &pP_ptr->Workm, &Sv0);
      }
      break;
  }
}

static void Em31_mv07_br(ENEMY_WORK *pEm) {
}

static void Em31_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;

  EM31_FP(pEm)->Dm_cnt = 0;
  EM31_FP(pEm)->Etc_flg |= EM31_ETC_NO_FLINCH;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 14, 0, 15, 0);
      pEm->Routine_2 = 1;
      pP_ptr = &pEm->pSin_parts_ptr[3];
      Sv.vx = 400;
      Sv.vy = 100;
      Sv.vz = 0;
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, 5072), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
      pEm->Neck_flg |= NECK_NO_YAW;
      pEm->Timer1 = pEm->Life;
      Snd_se_enem(12, pEm);
      G.Status_flg &= ~STAT_QUAKE1;
    case 1:
      if (pEm->Move_cnt == 30 || pEm->Move_cnt == 35 || pEm->Move_cnt == 50) {
        pP_ptr = &pEm->pSin_parts_ptr[3];
        Sv.vx = 300;
        Sv.vy = 0;
        Sv.vz = 0;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, 5072), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
      }
      if (pEm->Move_cnt > 5 && pEm->Move_cnt < 25) {
        pP_ptr = &pEm->pSin_parts_ptr[2];
        Sv.vx = 400;
        Sv.vy = -44 - Rnd() * 2;
        Sv.vz = 128 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, 6072), Rnd() << 4, &pP_ptr->Workm, &Sv);
        Sv.vy = -44 - Rnd() * 2;
        Sv.vz = 128 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 0x17b8), Rnd() << 4, &pP_ptr->Workm, &Sv);
        if (pEm->Move_cnt == 15) {
          pP_ptr->Be_flg |= PARTS_COLOR_CH;
          COLOR_CH_FP(pP_ptr)->Color1 = 0x101030;
          COLOR_CH_FP(pP_ptr)->Color2 = 0x101020;
        }
      }
      if (pEm->Atd[0].At_w < 1100) {
        pEm->Atd[0].At_w += 5;
        pEm->Atd[0].At_d += 5;
        pEm->Atd[0].W += 5;
        pEm->Atd[0].D += 5;
      }
      pP_ptr = &pEm->pSin_parts_ptr[2];
      SA_RATE(pP_ptr, 1) -= (pEm->Move_cnt & 1) * 128;
      if (pEm->Move_cnt > 60 && pEm->Move_cnt < 92) {
        SA_RATE(pP_ptr, 1) += 64;
        SA_RATE(pP_ptr, 0) += 128;
      }
      Sa_parts_allmv(pEm, pP_ptr);
      SA_RATE(pP_ptr, 1) += (pEm->Move_cnt & 1) * 128;
      if (pEm->Move_cnt > 20) {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        SA_RATE(pP_ptr, 0) += 64;
        if (SA_RATE(pP_ptr, 0) > 4096) {
          SA_RATE(pP_ptr, 0) = 4096;
          EM31_FP(pEm)->Etc_flg |= EM31_ETC_BREATHING;
        }
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Move_cnt > 20 && pEm->Move_cnt < 62 && !(pEm->Move_cnt & 3)) {
        pP_ptr = &pEm->pSin_parts_ptr[2];
        Sv.vx = 364 - (Rnd() & 0x7f);
        Sv.vy = 200;
        Sv.vz = 364 - (Rnd() & 0x7f);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, 5072), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
        Sv.vz = -236 - (Rnd() & 0x7f);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, 5072), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
      }
      if (pEm->Move_cnt == 40) {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x101040;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x101020;
      }
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM31_FP(pEm)->At_timer = 10;
        pEm->Neck_flg &= ~NECK_NO_YAW;
        EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_NO_FLINCH;
        EM31_FP(pEm)->Etc_flg |= EM31_ETC_MUTATED;
        pEm->Life = pEm->Timer1;
        if (pEm->Life > 100) {
          pEm->Life = 100;
        }
        return;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
  pEm->Life = 9000;
}

static short Em31_mv08_pod[6][2] = {
  {-25056, -22878},
  {-20574, -23130},
  {-16020, -23040},
  {-25020, -25344},
  {-22014, -25200},
  {-15948, -25596},
};

static void Em31_mv08_br(ENEMY_WORK *pEm) {
  short No;

  if (pEm->Sce_free0 & 0x10) {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
    No = pEm->Sce_free0 & 0xf;
    pEm->Pos_x = Em31_mv08_pod[No][0];
    pEm->Pos_z = Em31_mv08_pod[No][1];
  }
}

static void Em31_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short No;

  pEm->Damage_cnt |= DAMAGE_LOCK;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 16, 0, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Routine_2 = 1;
      EM31_FP(pEm)->Etc_flg |= EM31_ETC_NO_DM_COUNT;
      pEm->Timer1 = 5;
      pEm->Type &= ~TYPE_SCE;
    case 1:
      if (pEm->Timer1-- == 0) {
        No = Rnd() % 3;
        pEm->Pos_x = Em31_mv08_pod[No][0];
        pEm->Pos_z = Em31_mv08_pod[No][1];
        pEm->Timer1 = (Rnd() & 0xf) + 15;
        pEm->Cdir_y = Rnd() << 4;
      }
      break;
    case 2:
      pEm->Type |= TYPE_SCE;
      pEm->Life = -1;
      break;
    case 3:
      if ((((G.Stage_no + 1) << 8) | (G.Room_no & 0xff)) == 0x500) {
        EM31_FP(pEm)->Etc_flg |= EM31_ETC_NO_DM_COUNT;
      }
      pEm->Timer0 = 10;
      break;
  }
}

static void Em31_mv09_br(ENEMY_WORK *pEm) {
}

static void Em31_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;
  PARTS_W *pP_ptr;

  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK && pEm->Routine_2 < 4) {
    if (pEm->Routine_2 > 1) {
      pEm->Routine_2 = 4;
    }
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 16, 0, 0, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Timer2 = 0;
      Snd_se_enem(3, pEm);
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Poly_rgb = 0x404040;
      pP_ptr = &pEm->pSin_parts_ptr[5];
      pP_ptr->Poly_rgb = 0x606060;
    case 1:
      pEm->Cdir_y -= 2048;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 128);
      pEm->Cdir_y += 2048;
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Move_cnt == 4) {
        pP_ptr = &pEm->pSin_parts_ptr[4];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[5];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[7];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[8];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
      }
      if (pEm->Move_cnt > 4 && pEm->Move_cnt < 10) {
        pEm->Pos_y += 300;
      }
      if (pEm->Move_cnt == 8) {
        Snd_se_enem(1, pEm);
      }
      Em31_hand(pEm, &M);
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        Sv0.vx = 0;
        Sv0.vy = 0;
        Sv0.vz = 0;
        if (L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 800, &Sv0) && !PL->Damage_cnt) {
          if (Hard_flg) {
            Pl_life_down(10, 0);
          } else {
            Pl_life_down(5, 0);
          }
          if (Pl_life_down(5, 0) == 2) {
            SET_ROUTINE(PL, 3, 0, 0, 0);
          } else {
            SET_ROUTINE(PL, 2, 2, 0, 0);
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          pEm->Timer2 = 5;
          Em31_Tume_color(pEm);
          Snd_se_enem(2, pEm);
          Rumble_pulse(8, 0);
          Rumble_set(6, 150, 4);
        }
      }
      if (pEm->Timer2) {
        pEm->Timer2--;
        Em31_hand(pEm, &M);
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 628 - Rnd();
        Sv0.vz = 256 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        pP_ptr->Workm = M;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 3096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        pP_ptr = &PL->pSin_parts_ptr[8];
        Sv0.vx = 64 - (Rnd() >> 1);
        Sv0.vy = 64 - (Rnd() >> 1);
        Sv0.vz = 64 - (Rnd() >> 1);
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 4096), 0, &pP_ptr->Workm, &Sv0);
      }
      break;
    case 2:
      pEm->Timer0 = 20;
      pEm->Routine_2 = 3;
      SET_MOTION(pEm, 18, 0, 0, 0);
      pEm->Timer2 = 0;
    case 3:
      if (pEm->Move_cnt > 20 && pEm->Move_cnt < 34) {
        pEm->Cdir_y -= 2048;
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 8);
        pEm->Cdir_y += 2048;
      }
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 4;
        if (pEm->Sce_free0 & 0x20) {
          pEm->Routine_2 = 7;
        }
      }
      Em31_hand(pEm, &M);
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        Sv0.vx = 0;
        Sv0.vy = 0;
        Sv0.vz = 0;
        if (L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 500, &Sv0) && !PL->Damage_cnt) {
          if (Hard_flg) {
            Pl_life_down(10, 0);
          } else {
            Pl_life_down(5, 0);
          }
          if (Pl_life_down(2, 0) == 2) {
            SET_ROUTINE(PL, 3, 0, 0, 0);
          } else {
            SET_ROUTINE(PL, 2, 2, 0, 0);
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          pEm->Timer2 = 5;
          Em31_Tume_color(pEm);
          Snd_se_enem(2, pEm);
          Rumble_pulse(8, 0);
          Rumble_set(6, 150, 4);
        }
      }
      if (pEm->Timer2) {
        pEm->Timer2--;
        Em31_hand(pEm, &M);
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 628 - Rnd();
        Sv0.vz = 256 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        pP_ptr->Workm = M;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 3096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        pP_ptr = &PL->pSin_parts_ptr[8];
        Sv0.vx = 64 - (Rnd() >> 1);
        Sv0.vy = 64 - (Rnd() >> 1);
        Sv0.vz = 64 - (Rnd() >> 1);
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 4096), 0, &pP_ptr->Workm, &Sv0);
      }
      break;
    case 4:
      SET_MOTION(pEm, 17, 0, 0, 0);
      pEm->Routine_2 = 5;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Timer3 = 5;
    case 5:
      if (pEm->Timer3) {
        pEm->Timer3--;
        if (!(pEm->Sce_free0 & 0x20)) {
          pEm->Pos_y -= 300;
        }
      }
      if (pEm->Sce_free0 & 0x20) {
        pEm->Pos_y -= 10;
      }
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 6:
      SET_ROUTINE(pEm, 1, 0, 0, 0);
      pEm->Sce_free0 &= ~0x10;
      if (pEm->Sce_free0 & 0x20) {
        SET_ROUTINE(pEm, 1, 0, 2, 0);
      }
      pEm->Timer0 = 60;
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[5];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[6];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[7];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[8];
      pP_ptr->Be_flg |= PARTS_HIDE;
      break;
    case 7:
      pEm->Routine_2 = 8;
      pEm->Timer0 = 20;
    case 8:
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 4;
      }
      break;
  }
}

static void Em31_mv0a_br(ENEMY_WORK *pEm) {
}

static void Em31_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 19, 0, 0, 0);
      pEm->Routine_2 = 1;
      pEm->Timer3 = 0;
      pEm->Neck_flg |= NECK_NO_YAW;
      pP_ptr = &pEm->pSin_parts_ptr[2];
      pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
      pP_ptr->Size_x = 4096;
      pP_ptr->Size_y = 4096;
      pP_ptr->Size_z = 4096;
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Be_flg |= PARTS_OYA_SCALE;
      pP_ptr = &pEm->pSin_parts_ptr[3];
      pP_ptr->Be_flg |= PARTS_HIDE | PARTS_OYA_SCALE;
      pP_ptr = &pEm->pSin_parts_ptr[9];
      pP_ptr->Be_flg |= PARTS_OYA_SCALE;
      pP_ptr = &pEm->pSin_parts_ptr[1];
      pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
      pP_ptr->Size_x = 4096;
      pP_ptr->Size_y = 4096;
      pP_ptr->Size_z = 4096;
      pP_ptr = pEm->pSin_parts_ptr;
      pP_ptr[0].Be_flg |= PARTS_SCALE;
      pP_ptr[0].Size_x = 4096;
      pP_ptr[0].Size_y = 4096;
      pP_ptr[0].Size_z = 4096;
      pEm->Timer0 = 150;
      pEm->Timer2 = 0;
    case 1:
      if (pEm->Sce_free0 & 1) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      pP_ptr = &pEm->pSin_parts_ptr[2];
      if (pEm->Move_cnt > 5 && pEm->Move_cnt < 35) {
        SA_RATE(pP_ptr, 0) -= (pEm->Move_cnt - 10) * 8;
        SA_RATE(pP_ptr, 1) += (pEm->Move_cnt - 10) * 8;
      }
      if (pEm->Move_cnt > 35 && pEm->Move_cnt < 60) {
        SA_RATE(pP_ptr, 0) += (pEm->Move_cnt - 35) * 4;
        SA_RATE(pP_ptr, 1) -= (pEm->Move_cnt - 35) * 4;
      }
      if (pEm->Move_cnt > 60 && pEm->Move_cnt < 75) {
        SA_RATE(pP_ptr, 0) -= (pEm->Move_cnt - 60) * 8;
        SA_RATE(pP_ptr, 1) += (pEm->Move_cnt - 60) * 8;
      }
      if (pEm->Move_cnt > 75) {
        SA_RATE(pP_ptr, 0) += (pEm->Move_cnt - 75) * 2;
        SA_RATE(pP_ptr, 1) -= (pEm->Move_cnt - 75) * 2;
      }
      SA_RATE(pP_ptr, 0) -= ((pEm->Move_cnt & 1) * 2 - 1) * 60;
      SA_RATE(pP_ptr, 1) += ((pEm->Move_cnt & 1) * 2 - 1) * 60;
      Sa_parts_allmv(pEm, pP_ptr);
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_MOTION(pEm, 20, 0, 15, 0);
        pEm->Routine_2 = 3;
        pEm->Timer3 = 0;
        pEm->Timer0 = 0;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      if (!pEm->Move_cnt) {
        pEm->Move_cnt++;
        Spd_get(pEm, Kan, Seq, 0);
        pEm->Move_cnt--;
        pEm->Hokan_flg = 15;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      pP_ptr = &pEm->pSin_parts_ptr[2];
      if (pEm->Timer0 > 30 && !(pEm->Timer3 & 1)) {
        SA_RATE(pP_ptr, 0) -= (pEm->Timer0 - 30) * 4;
        SA_RATE(pP_ptr, 1) += (pEm->Timer0 - 30) * 4;
        if (SA_RATE(pP_ptr, 1) > 4096) {
          SA_RATE(pP_ptr, 1) = 4096;
          SA_RATE(pP_ptr, 0) = 0;
          pEm->Timer3 |= 1;
        }
      }
      if (pEm->Timer3 & 1 && !(pEm->Timer3 & 4)) {
        SA_RATE(pP_ptr, 1) -= 128;
        if (SA_RATE(pP_ptr, 1) < 0) {
          SA_RATE(pP_ptr, 1) = 0;
          pEm->Timer3 |= 4;
        }
      }
      SA_RATE(pP_ptr, 0) += ((pEm->Move_cnt & 1) * 2 - 1) * 120;
      SA_RATE(pP_ptr, 1) -= ((pEm->Move_cnt & 1) * 2 - 1) * 120;
      Sa_parts_allmv(pEm, pP_ptr);
      if (pEm->Timer0 == 41) {
        pP_ptr = &pEm->pSin_parts_ptr[3];
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 3, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      if (pEm->Timer0 > 45) {
        pP_ptr = &pEm->pSin_parts_ptr[3];
        if (pP_ptr->Be_flg & PARTS_SCALE) {
          pP_ptr->Be_flg &= ~PARTS_HIDE;
          pP_ptr->Size_y += (pEm->Timer0 - 45) * 2;
          if (pP_ptr->Size_y >= 4096) {
            pP_ptr->Be_flg &= ~PARTS_SCALE;
            SET_MOTION(pEm, 21, 0, 15, 0);
            pEm->Routine_2 = 4;
            pEm->Timer3 = 0;
          }
        }
      }
      pEm->Timer0++;
      break;
    case 4:
      Spd_get(pEm, Kan, Seq, 0);
      if (!pEm->Move_cnt) {
        pEm->Move_cnt++;
        Spd_get(pEm, Kan, Seq, 0);
        pEm->Move_cnt--;
      }
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_MOTION(pEm, 22, 0, 15, 0);
        pEm->Routine_2 = 5;
        pEm->Timer3 = 0;
        pEm->Timer0 = 0;
        pEm->Neck_flg &= ~NECK_NO_YAW;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 5:
      if (pEm->Timer0++ == 45) {
        pEm->Timer3 = 0;
        pEm->Routine_2 = 6;
        pEm->Neck_flg |= NECK_NO_YAW;
        Em31_me_tate_d = 0;
        Em31_me_yoko_d = 0;
      }
      if (pEm->Timer0 == 20) {
        Em31_me_tate_d = -15;
        Em31_me_yoko_d = 0;
      }
      if (pEm->Timer0 == 30) {
        Em31_me_tate_d = -15;
        Em31_me_yoko_d = 8;
      }
      pP_ptr = &pEm->pSin_parts_ptr[4];
      if (pEm->Timer0 > 0 && !(pEm->Timer3 & 1)) {
        SA_RATE(pP_ptr, 0) -= pEm->Timer0 * 16;
        if (SA_RATE(pP_ptr, 0) < 0) {
          SA_RATE(pP_ptr, 0) = 0;
          pEm->Timer3 |= 1;
        }
      }
      Sa_parts_allmv(pEm, pP_ptr);
      break;
    case 6:
      Sv.vx = -100;
      Sv.vy = 100;
      Sv.vz = 0;
      pP_ptr = &pEm->pSin_parts_ptr[8];
      if (pEm->Move_cnt > 15 && (pP_ptr->Be_flg & PARTS_SCALE)) {
        pP_ptr->Size_y += (pEm->Move_cnt - 15) * 32;
        if (pP_ptr->Size_y >= 4096) {
          pP_ptr->Be_flg &= ~PARTS_SCALE;
        }
        pP_ptr->Size_x += (pEm->Move_cnt - 15) * 32;
        pP_ptr->Size_z += (pEm->Move_cnt - 15) * 32;
        if (pP_ptr->Size_y >= 4096) {
          pP_ptr->Size_x = 4096;
          pP_ptr->Size_z = 4096;
        }
        if (pEm->Move_cnt & 1) {
          Esp_call(ESP_BIT(ESP_BLOOD, 0x14, (Rnd() << 3) + 2048), 0, &pP_ptr->Workm, &Sv);
        }
      }

      pP_ptr = &pEm->pSin_parts_ptr[6];
      if (pEm->Move_cnt > 20 && (pP_ptr->Be_flg & PARTS_SCALE)) {
        pP_ptr->Size_y += (pEm->Move_cnt - 20) * 32;
        if (pP_ptr->Size_y >= 4096) {
          pP_ptr->Be_flg &= ~PARTS_SCALE;
        }
        pP_ptr->Size_x += (pEm->Move_cnt - 20) * 32;
        pP_ptr->Size_z += (pEm->Move_cnt - 20) * 32;
        if (pP_ptr->Size_y >= 4096) {
          pP_ptr->Size_x = 4096;
          pP_ptr->Size_z = 4096;
        }
        if (pEm->Move_cnt & 1) {
          Esp_call(ESP_BIT(ESP_BLOOD, 0x14, (Rnd() << 3) + 2048), 0, &pP_ptr->Workm, &Sv);
        }
      }

      pP_ptr = &pEm->pSin_parts_ptr[7];
      if (pEm->Move_cnt > 40 && (pP_ptr->Be_flg & PARTS_SCALE)) {
        pP_ptr->Size_y += (pEm->Move_cnt - 40) * 32;
        if (pP_ptr->Size_y >= 4096) {
          pP_ptr->Be_flg &= ~PARTS_SCALE;
        }
        pP_ptr->Size_x += (pEm->Move_cnt - 40) * 32;
        pP_ptr->Size_z += (pEm->Move_cnt - 40) * 32;
        if (pP_ptr->Size_y >= 4096) {
          pP_ptr->Size_x = 4096;
          pP_ptr->Size_z = 4096;
        }
        if (pEm->Move_cnt & 1) {
          Esp_call(ESP_BIT(ESP_BLOOD, 0x14, (Rnd() << 3) + 2048), 0, &pP_ptr->Workm, &Sv);
        }
      }
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 7;
        pEm->Timer0 = 0;
        pEm->Sce_free0 |= 2;
        SET_MOTION(pEm, 0, 0, 255, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
    case 7:
      if (pEm->Timer0 > 30) {
        (uchar)Joint_move(pEm, Kan, Seq, 0x10);
      }
      pEm->Timer0++;
      if (pEm->Sce_free0 & 4) {
        pEm->Routine_2 = 8;
        pEm->Spd_x = 200;
        pEm->Spd_y = 0;
        pEm->Spd_z = 0;
        pEm->Timer0 = 0;
        SET_MOTION(pEm, 15, 0, 0, 0);
        (uchar)Joint_move(pEm, Kan, Seq, 0x100);
        pP_ptr = &pEm->pSin_parts_ptr[2];
        pP_ptr->Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
        pP_ptr = &pEm->pSin_parts_ptr[4];
        pP_ptr->Be_flg &= ~PARTS_OYA_SCALE;
        pP_ptr = &pEm->pSin_parts_ptr[3];
        pP_ptr->Be_flg &= ~(PARTS_HIDE | PARTS_OYA_SCALE);
        pP_ptr = &pEm->pSin_parts_ptr[9];
        pP_ptr->Be_flg &= ~PARTS_OYA_SCALE;
        pP_ptr = &pEm->pSin_parts_ptr[1];
        pP_ptr->Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
        pP_ptr = &pEm->pSin_parts_ptr[0];
        pP_ptr->Be_flg &= ~PARTS_SCALE;
        Snd_se_enem(9, pEm);
      }
      break;
    case 8:
      pEm->Pos_y += pEm->Timer0 * 30;
      pEm->Timer0++;
      if (pEm->Pos_y > -2000) {
        pEm->Routine_2 = 9;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 9:
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 10;
        pEm->Neck_flg &= ~NECK_NO_YAW;
      }
      pEm->Pos_y += pEm->Timer0 * 30;
      pEm->Timer0++;
      if (pEm->Pos_y > -400) {
        pEm->Pos_y = 0;
      }
      if (pEm->Move_cnt < 12) {
        Add_speedXZ(pEm, 0);
      }
      break;
    case 10:
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      EM31_FP(pEm)->At_timer = 10;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      break;
  }
  pP_ptr = &pEm->pSin_parts_ptr[2];
  pP_ptr->Size_x = 4096 - Em31_iki[pEm->Timer2];
  pP_ptr->Size_y = 4096 - Em31_iki[pEm->Timer2];
  pP_ptr->Size_z = 4096 - Em31_iki[pEm->Timer2];

  pP_ptr = &pEm->pSin_parts_ptr[1];
  pP_ptr->Size_x = 4096 - Em31_iki[pEm->Timer2];
  pP_ptr->Size_y = 4096 - Em31_iki[pEm->Timer2];
  pP_ptr->Size_z = 4096 - Em31_iki[pEm->Timer2];
  pP_ptr = pEm->pSin_parts_ptr;
  pP_ptr[0].Size_x = 4096 - Em31_iki[pEm->Timer2];
  pP_ptr[0].Size_y = 4096 - Em31_iki[pEm->Timer2];
  pP_ptr[0].Size_z = 4096 - Em31_iki[pEm->Timer2];
  pEm->Timer2++;
  pEm->Timer2 &= 0x3f;
}

static void Em31_mv0b_br(ENEMY_WORK *pEm) {
}

static void Em31_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;
  SVECTOR Sv1;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 9, 1, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer3 = 0;
      Spd_get(pEm, Kan, Seq, 0);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
      pEm->Timer2 = 0;
      pEm->Timer1 = 0;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM31_FP(pEm)->At_timer = 10;
        EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_NO_FLINCH;
      }
      Add_speedXZ(pEm, 0);
      if (!pEm->Timer3) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
      }
      Em31_hand(pEm, &M);
      pP_ptr = &pEm->pSin_parts_ptr[6];
      if (Get_le32(pEm->pNow_seq) & 0x30000) {
        EM31_FP(pEm)->Etc_flg |= EM31_ETC_NO_FLINCH;
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
        Sv0.vx = 0;
        Sv0.vy = 0;
        Sv0.vz = 0;
        Sv1.vx = 0;
        Sv1.vy = 500;
        Sv1.vz = 0;
        if ((L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 800, &Sv0) || L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 800, &Sv1)) &&
            !PL->Damage_cnt) {
          if (Hard_flg) {
            Pl_life_down(45, 1);
          } else {
            Pl_life_down(30, 1);
          }
          SET_ROUTINE(PL, 2, 2, 0, 0);
          PL->Neck_flg |= NECK_FORWARD;
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_NO_DM_COUNT;
          pEm->Timer2 = 5;
          Snd_se_enem(4, pEm);
          Rumble_pulse(8, 0);
          Rumble_set(8, 250, 4);
        }
        Sv0.vx = 0;
        Sv0.vy = 1000;
        Sv0.vz = 0;
        ApplyMatrixSV(&M, &Sv0, &Sv0);
        M.t[0] += Sv0.vx;
        M.t[1] += Sv0.vy;
        M.t[2] += Sv0.vz;
        Sca_get_ground((VECTOR *)M.t, 600, 0x8000, 1);
        if (Ground_in_flg) {
          pP_ptr = &pEm->pSin_parts_ptr[6];
          Sv0.vx = 0;
          Sv0.vy = 1000;
          Sv0.vz = 0;
          pP_ptr->Workm = M;
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vx += 64 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vy += 128 - (Rnd() & 0xff);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vz += 64 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          if (!pEm->Timer1) {
            Snd_se_enem(7, pEm);
            pEm->Timer1 = 7;
          }
        }
      }
      G.Status_flg &= ~STAT_QUAKE1;
      if (pEm->Timer1) {
        pEm->Timer1--;
        G.Status_flg |= STAT_QUAKE1;
      }
      if (pEm->Timer2) {
        pEm->Timer2--;
        Em31_hand(pEm, &M);
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 1256 - Rnd() * 2;
        Sv0.vz = 256 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        pP_ptr->Workm = M;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        pP_ptr = PL->pSin_parts_ptr;
        Sv0.vx = 256 - Rnd() * 2;
        Sv0.vy = 0;
        Sv0.vz = 256 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 4096), 0, &pP_ptr->Workm, &Sv0);
      }
      if (pEm->Move_cnt == 10 && !pEm->Timer3) {
        SET_MOTION(pEm, 11, 0, 7, 0);
        pEm->Timer3 = 1;
      }
      break;
  }
}

static void Em31_mv0c_br(ENEMY_WORK *pEm) {
}

static void Em31_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 7, 0);
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Poly_rgb = 0x404040;
      pP_ptr = &pEm->pSin_parts_ptr[5];
      pP_ptr->Poly_rgb = 0x606060;
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      pEm->Timer1 = 5;
      if (pEm->Sce_free0 & 1) {
        pEm->Routine_2 = 1;
      }
      break;
    case 1:
      if (pEm->Move_cnt == 17) {
        pP_ptr = &pEm->pSin_parts_ptr[4];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
      }
      if (pEm->Move_cnt == 14) {
        pP_ptr = &pEm->pSin_parts_ptr[5];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
      }
      if (pEm->Move_cnt == 11) {
        pP_ptr = &pEm->pSin_parts_ptr[6];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[7];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[8];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
      }
      if ((uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200)) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 1, 0, 7, 0);
        pEm->Timer0 = 10;
        pEm->Timer1 = 5;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt > 10) {
        pEm->Spd_x += 70;
      }
      break;
    case 2:
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 3;
        pEm->Spd_x = 0;
      }
      pEm->Pos_x += 16 - (Rnd() & 0x1f);
      pEm->Pos_z += 16 - (Rnd() & 0x1f);
      break;
    case 3:
      if ((uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200)) {
        pEm->Routine_2 = 4;
        SET_MOTION(pEm, 1, 0, 7, 0);
      }
      Add_speedXZ(pEm, 0);
      pEm->Spd_x -= 4;
      if (pEm->Move_cnt == 25) {
        pP_ptr = &pEm->pSin_parts_ptr[4];
        pP_ptr->Be_flg |= PARTS_HIDE;
      }
      if (pEm->Move_cnt == 30) {
        pP_ptr = &pEm->pSin_parts_ptr[5];
        pP_ptr->Be_flg |= PARTS_HIDE;
      }
      break;
    case 4:
      pEm->Routine_2 = 0;
      pP_ptr = &pEm->pSin_parts_ptr[6];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[7];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[8];
      pP_ptr->Be_flg |= PARTS_HIDE;
      break;
  }
}

static void Em31_Tume_color(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  if (!(EM31_FP(pEm)->Etc_flg & EM31_ETC_CLAWS_TINTED)) {
    pP = &pEm->pSin_parts_ptr[6];
    pP->Be_flg |= PARTS_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x40;
    COLOR_CH_FP(pP)->Color2 = 0x30;
    pP++;
    pP->Be_flg |= PARTS_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x40;
    COLOR_CH_FP(pP)->Color2 = 0x30;
    pP++;
    pP->Be_flg |= PARTS_COLOR_CH;
    COLOR_CH_FP(pP)->Color1 = 0x40;
    COLOR_CH_FP(pP)->Color2 = 0x30;
    EM31_FP(pEm)->Etc_flg |= EM31_ETC_CLAWS_TINTED;
  }
}

static uchar Em31_Dm_cnt[18] = {1, 4, 4, 3, 10, 20, 6, 10, 8, 20, 8, 3, 2, 20, 1, 0, 20, 2};

static void Em31_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv;
  SVECTOR Sv0;
  PARTS_W *pP_ptr;
  short Ck;

  if (pEm->Routine_2 == 0) {
    pP_ptr = &pEm->pSin_parts_ptr[1];
    Ck = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
    if (pEm->Type != 2) {
      Sv.vx = 0;
      Sv.vy = Ck;
      Sv.vz = 0;
      RotMatrix(&Sv, &M);
      Sv.vx = 200;
      Sv.vy = -200;
      Sv0.vx = (pEm->Spd_x << 2) + 300;
      Sv0.vy = 0;
      Sv0.vz = 0;
      if (pEm->Damage_no % 3 == 0) {
        Sv.vx = 150;
        Sv.vy = 700;
        Sv0.vx = (pEm->Spd_x << 1) + 150;
        Sv0.vy = 700;
      }
      ApplyMatrixSV(&M, &Sv, &Sv);
      Sv.vx += pP_ptr->Workm.t[0];
      Sv.vy += pP_ptr->Workm.t[1];
      Sv.vz += pP_ptr->Workm.t[2];
      ApplyMatrixSV(&M, &Sv0, &Sv0);
      Sv0.vx += pP_ptr->Workm.t[0];
      Sv0.vy += pP_ptr->Workm.t[1];
      Sv0.vz += pP_ptr->Workm.t[2];
      if (pEm->Routine_1 != 16 && pEm->Routine_1 != 12) {
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, (Rnd() << 3) + 6096), (short)Ck, &GsIDMATRIX, &Sv);
        Sv.vy += 64 - (Rnd() & 0x3f);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, (Rnd() << 3) + 6096), (short)Ck, &GsIDMATRIX, &Sv);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, (Rnd() << 3) + 6096), (short)Ck, &GsIDMATRIX, &Sv0);
        Sv.vy += 64 - (Rnd() & 0x3f);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, (Rnd() << 3) + 6096), (short)Ck, &GsIDMATRIX, &Sv0);
        if (pEm->Routine_1 != 1) {
          Snd_se_enem(2, pEm);
        }
      }
    } else {
      pP_ptr = &pEm->pSin_parts_ptr[5];
      Sv.vx = 64 - (Rnd() >> 1);
      Sv.vy = 0;
      Sv.vz = 64 - (Rnd() >> 1);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, (Rnd() << 3) + 6096), (short)Ck, &pP_ptr->Workm, &Sv);
      Sv.vy += 64 - (Rnd() & 0x3f);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, (Rnd() << 3) + 6096), (short)Ck, &pP_ptr->Workm, &Sv);
      pP_ptr = &pEm->pSin_parts_ptr[6];
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, (Rnd() << 3) + 6096), (short)Ck, &pP_ptr->Workm, &Sv);
      Snd_se_enem(4, pEm);
    }
    EM31_FP(pEm)->Me_r_0 = 1;
    EM31_FP(pEm)->Me_r_1 = 0;
    if (pEm->Routine_1 == 5 || pEm->Routine_1 == 6) {
      EM31_FP(pEm)->Mg_rout0 = 1;
    }
    if (pEm->Damage_no < 3) {
      if (pEm->Routine_1 == 9) {
        Em31_bomdm(pEm);
      }
      if (pEm->Routine_1 == 17) {
        Em31_rocketdm(pEm);
      }
      if (pEm->Routine_1 == 10) {
        Em31_firedm(pEm);
      }
      if (pEm->Routine_1 == 11) {
        Em31_ryudm(pEm);
      }
    }
    if (pEm->Routine_1 == 14) {
      Em31_spdm(pEm);
    }
    if (pEm->Routine_1 == 16 && !EM31_FP(pEm)->Fire_c) {
      Em31_firedm(pEm);
      EM31_FP(pEm)->Fire_c = 45;
    }
    if (!(EM31_FP(pEm)->Etc_flg & EM31_ETC_LOW_LIFE) && pEm->Life < 200) {
      EM31_FP(pEm)->Dm_cnt = 50;
      EM31_FP(pEm)->Etc_flg |= EM31_ETC_LOW_LIFE;
    }
    if (EM31_FP(pEm)->Etc_flg & EM31_ETC_FLINCHING) {
      *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
      Em31_dm00(pEm, Kan, Seq);
      return;
    }
    if (!(EM31_FP(pEm)->Etc_flg & EM31_ETC_NO_DM_COUNT)) {
      EM31_FP(pEm)->Dm_cnt += Em31_Dm_cnt[pEm->Routine_1 - 1];
      if (!(EM31_FP(pEm)->Etc_flg & EM31_ETC_DM_DECAY)) {
        EM31_FP(pEm)->Etc_flg |= EM31_ETC_DM_DECAY;
        EM31_FP(pEm)->Dm_timer0 = 15;
      }
    }
    if (EM31_FP(pEm)->Etc_flg & EM31_ETC_NO_FLINCH) {
      *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
      Em31_Move(pEm, Kan, Seq);
      return;
    }
    if (EM31_FP(pEm)->Dm_cnt < 12) {
      *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
      Em31_Move(pEm, Kan, Seq);
      return;
    }
    EM31_FP(pEm)->Dm_cnt = 0;
    EM31_FP(pEm)->Dm_timer0 = 0;
    EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_DM_DECAY;
  }
  Em31_dm00(pEm, Kan, Seq);
}

static void Em31_firedm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x3af8), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x2770), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[13];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[3];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em31_ryudm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em31_bomdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1bb8), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x830), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x448), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x448), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em31_rocketdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x3af8), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x2770), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[3];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em31_spdm(ENEMY_WORK *pEm) {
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
  pP_ptr = &pEm->pSin_parts_ptr[12];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[13];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[10];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[16];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[12];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em31_mgdm(ENEMY_WORK *pEm) {
  MATRIX M;
  SVECTOR Sv0;
  SVECTOR Sv1;
  SVECTOR Sv2;
  PARTS_W *pP_ptr;
  short Dir;

  switch (EM31_FP(pEm)->Mg_rout0) {
    case 0:
      break;
    case 1:
      EM31_FP(pEm)->Mg_rout0 = 2;
      EM31_FP(pEm)->Mg_timer0 = 0;
      EM31_FP(pEm)->Mg_dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
    case 2:
      Sv0.vx = 0;
      Dir = Sv0.vy = EM31_FP(pEm)->Mg_dir;
      Sv0.vz = 0;
      RotMatrix(&Sv0, &M);
      Sv0.vx = EM31_FP(pEm)->Mg_timer0 * -100;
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
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 1628 - EM31_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM31_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1 - (Rnd() & 1), 1628 - EM31_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      if (EM31_FP(pEm)->Mg_timer0 == 1) {
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 2, 0x17d0), Dir + 2048, &GsIDMATRIX, &Sv0);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 2, 0xc18), Dir + 2048, &GsIDMATRIX, &Sv0);
      }
      EM31_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + (Sv2.vx << 1);
      Sv0.vz = pEm->Pos_z + Sv1.vz + (Sv2.vz << 1);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 1628 - EM31_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM31_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 3 + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 3 + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1 - (Rnd() & 1), 1628 - EM31_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM31_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + (Sv2.vx << 2);
      Sv0.vz = pEm->Pos_z + Sv1.vz + (Sv2.vz << 2);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 1628 - EM31_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM31_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 5 + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 5 + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1 - (Rnd() & 1), 1628 - EM31_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM31_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 6;
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 6;
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 1628 - EM31_FP(pEm)->Mg_timer0 * 36 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM31_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 7 + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 7 + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1 - (Rnd() & 1), 1628 - EM31_FP(pEm)->Mg_timer0 * 30 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      if (EM31_FP(pEm)->Mg_timer0++ > 16) {
        EM31_FP(pEm)->Mg_rout0 = 0;
      }
      break;
  }
}

static void Em31_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4 - Cdir_ck(pEm, PL), 0, 3, 0);
      pEm->Routine_2 = 1;
      Snd_se_enem(9, pEm);
      EM31_FP(pEm)->ikaku_num++;
      EM31_FP(pEm)->Etc_flg |= EM31_ETC_FLINCHING;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 15) {
        if (pEm->Routine_1 == 14) {
          Em31_spdm(pEm);
        }
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_FLINCHING;
      }
      break;
  }
}

static void Em31_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em31_die00(pEm, Kan, Seq);
}

static void Em31_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv;
  uchar Ck;
  KAGE_WORK *pKage = pEm->pKage_work;
  PARTS_W *pParts;

  switch (pEm->Routine_2) {
    case 0:
      pParts = &pEm->pSin_parts_ptr[1];
      Ck = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
      Sv.vx = 0;
      Sv.vy = Ck;
      Sv.vz = 0;
      RotMatrix(&Sv, &M);
      Sv.vx = 100;
      Sv.vy = 0;
      if (pEm->Damage_no % 3 == 0) {
        Sv.vx = 100;
        Sv.vy = 700;
      }
      ApplyMatrixSV(&M, &Sv, &Sv);
      Sv.vx += pParts->Workm.t[0];
      Sv.vy += pParts->Workm.t[1];
      Sv.vz += pParts->Workm.t[2];
      if (pEm->Routine_1 != 16) {
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, (Rnd() << 3) + 6096), Ck, &GsIDMATRIX, &Sv);
        Sv.vy += 64 - (Rnd() & 0x3f);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, (Rnd() << 3) + 6096), Ck, &GsIDMATRIX, &Sv);
      }
      if (pEm->Routine_1 == 5 || pEm->Routine_1 == 6) {
        EM31_FP(pEm)->Mg_rout0 = 1;
      }
      if (pEm->Damage_no < 3) {
        if (pEm->Routine_1 == 9) {
          Em31_bomdm(pEm);
        }
        if (pEm->Routine_1 == 17) {
          Em31_rocketdm(pEm);
        }
        if (pEm->Routine_1 == 10) {
          Em31_firedm(pEm);
        }
        if (pEm->Routine_1 == 11) {
          Em31_ryudm(pEm);
        }
      }
      if (pEm->Routine_1 == 14) {
        Em31_spdm(pEm);
      }
      if (pEm->Routine_1 == 16) {
        Em31_firedm(pEm);
      }
      if (!(EM31_FP(pEm)->Etc_flg & EM31_ETC_MUTATED)) {
        pEm->Life = 10;
        *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
        break;
      }
      SET_MOTION(pEm, 10, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      EM31_FP(pEm)->Etc_flg |= EM31_ETC_DEAD | EM31_ETC_NO_DM_COUNT;
      EM31_FP(pEm)->Me_r_0 = 2;
      EM31_FP(pEm)->Me_r_1 = 0;
      Em_dead_flg_on(pEm);
      pEm->Neck_flg |= NECK_NO_YAW;
    case 1:
      if (pEm->Move_cnt < 15) {
        pParts = &pEm->pSin_parts_ptr[3];
        Sv.vx = 64 - (Rnd() >> 1);
        Sv.vy = 0;
        Sv.vz = 64 - (Rnd() >> 1);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), 0xc00), Rnd() << 4, &pParts->Workm, &Sv);
      }
      if (pEm->Move_cnt > 80 && pEm->Move_cnt < 109) {
        if (pEm->Move_cnt == 81) {
          Snd_se_enem(9, pEm);
        }
        pParts = &pEm->pSin_parts_ptr[3];
        Sv.vx = 64 - (Rnd() >> 1);
        Sv.vy = -200;
        Sv.vz = 64 - (Rnd() >> 1);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), 0xc00), Rnd() << 4, &pParts->Workm, &Sv);
        pParts = &pEm->pSin_parts_ptr[2];
        Sv.vx = 256 - Rnd() * 2;
        Sv.vy = 212 - Rnd() * 4;
        Sv.vz = 256 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), 0x17b8), Rnd() << 4, &pParts->Workm, &Sv);
      }
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
        pEm->Routine_2 = 2;
        EM31_FP(pEm)->Etc_flg &= ~EM31_ETC_BREATHING;
        pEm->Be_flg |= BE_NO_OBA;
        EM31_FP(pEm)->Me_r_0 = 0;
        EM31_FP(pEm)->Me_r_1 = 0;
        pEm->Timer0 = 210;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      if (Blood_clut) {
        if (pKage->Prim[0].g0 != 16) {
          pKage->Prim[0].g0--;
          pKage->Prim[1].g0--;
        }
        if (Get_le32((ulong *)&pKage->Prim[1].r0) & 1) {
          *(ulong *)&pKage->Prim[0].r0 += Swap32(0x10001);
          *(ulong *)&pKage->Prim[1].r0 += Swap32(0x10001);
        }
      } else {
        if (pKage->Prim[0].r0 != 16) {
          pKage->Prim[0].r0--;
          pKage->Prim[1].r0--;
        }
        if (Get_le32((ulong *)&pKage->Prim[1].r0) & 1) {
          *(ulong *)&pKage->Prim[0].r0 += Swap32(0x10100);
          *(ulong *)&pKage->Prim[1].r0 += Swap32(0x10100);
        }
      }
      if (pEm->Timer0) {
        pKage->Half_x += 5;
        pKage->Half_z += 5;
        pEm->Timer0--;
      }
      break;
  }
}

static EM31_FUNC Em31_sce[1] = {0};
static EM31_FUNC Pldamage_Em31_tbl[2] = {
  Em31_pldm00, Em31_pldm00,
};
static EM31_FUNC Pldie_Em31_tbl[1] = {
  Em31_pldie00,
};
static EM31_ME_FUNC Em31_core_me_sa_tbl[3] = {
  Em31_core_mv00, Em31_core_mv01, Em31_core_mv02,
};

static void Em31_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em31_sce[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em31_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Pldamege_Em131(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldamage_Em31_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em31_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 3, 0);
      pEm->Routine_2 = 1;
      G.Status_flg |= STAT_STATUS_LOCK;
      pEm->Neck_flg = NECK_OFF;
      Snd_se_stad(0x4000001, &pEm->Pos_x);
    case 1:
      pEm->Move_cnt = 0;
      (uchar)Joint_move(pEm, Kan, Seq, 0x400);
      Goto00(pEm, G.pEnemy[2]->Pos_x, G.pEnemy[2]->Pos_z, 0x100);
      break;
  }
}

static void Pldie_Em131(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldie_Em31_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em31_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv0;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 7, 0);
      G.Status_flg |= STAT_STATUS_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg = NECK_OFF;
      pEm->Routine_2 = 1;
      Rumble_pulse(30, 0);
      Rumble_set(15, 120, 15);
    case 1:
      if (pEm->Move_cnt == 10) {
        Snd_se_stad(0x4030001, &pEm->Pos_x);
        pP_ptr = &pEm->pSin_parts_ptr[8];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 48;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x101030;
        pP_ptr = pEm->pSin_parts_ptr;
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 96;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x101030;
        Rumble_set(10, 250, 0);
        Rumble_ramp(30, 250, 110, 10);
        Rumble_set(40, 110, 40);
        Rumble_pulse(8, 10);
        Rumble_pulse(3, 20);
        Rumble_pulse(2, 25);
        Rumble_pulse(3, 30);
        Rumble_pulse(3, 35);
        Rumble_pulse(5, 40);
        Rumble_pulse(3, 55);
        Rumble_pulse(3, 70);
      }
      PL->Cdir_y += 0x800;
      Null_pos_set(pEm, Kan, Seq, 0);
      PL->Cdir_y -= 0x800;
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Move_cnt > 6 && !(pEm->Move_cnt & 3)) {
        pP_ptr = pEm->pSin_parts_ptr;
        Sv0.vx = 200;
        Sv0.vy = 328 - Rnd();
        Sv0.vz = 256 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
      }
      if (pEm->Move_cnt == 89 || pEm->Move_cnt == 98) {
        Snd_se_walk(2, 0, pEm);
        pP_ptr = pEm->pSin_parts_ptr;
        Sv0.vx = 128 - Rnd();
        Sv0.vy = 328 - Rnd();
        Sv0.vz = 128 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, (Rnd() << 2) + 0x1000), Rnd() << 4, &pP_ptr->Workm, &Sv0);
        Sv0.vx = 128 - Rnd();
        Sv0.vy = 328 - Rnd();
        Sv0.vz = 128 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, 0x1, (Rnd() << 2) + 0x1000), Rnd() << 4, &pP_ptr->Workm, &Sv0);
        Rumble_pulse(3, 0);
        Rumble_set(6, 250, 0);
        if (pEm->Move_cnt == 98) {
          Rumble_ramp(60, 250, 0, 6);
        }
      }
      break;
    case 2:
      pEm->Timer0 = 30;
      pEm->Routine_2 = 3;
    case 3:
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 4;
      }
      break;
    case 4:
      break;
  }
}

static void Em31_core_me_mv(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  char Tbl0[3] = {2, 46, 54};
  char Tbl1[15] = {14, 23, 26, 28, 29, 30, 31, 32, 41, 42, 43, 44, 45, 46, 48};
  short Tmp_t;
  short Tmp_y;

  Tmp_t = Em31_me_tate_a;
  Tmp_y = Em31_me_yoko_a;
  if (Em31_me_tate > Em31_me_tate_d) {
    Em31_me_tate_a = -1;
  }
  if (Em31_me_tate < Em31_me_tate_d) {
    Em31_me_tate_a = 1;
  }
  if (Em31_me_yoko > Em31_me_yoko_d) {
    Em31_me_yoko_a = -1;
  }
  if (Em31_me_yoko < Em31_me_yoko_d) {
    Em31_me_yoko_a = 1;
  }
  if (Tmp_t == Em31_me_tate_a * -1) {
    Em31_me_tate_mv = Em31_me_tate_mv * 2 / 3;
  }
  if (Tmp_y == Em31_me_yoko_a * -1) {
    Em31_me_yoko_mv = Em31_me_yoko_mv * 2 / 3;
  }
  if (Em31_me_tate == Em31_me_tate_d && __abs(Em31_me_tate_mv) < 3) {
    Em31_me_tate = Em31_me_tate_d;
    Em31_me_tate_a = 0;
    Em31_me_tate_mv = 0;
  }
  if (Em31_me_yoko == Em31_me_yoko_d && __abs(Em31_me_yoko_mv) < 3) {
    Em31_me_yoko = Em31_me_yoko_d;
    Em31_me_yoko_a = 0;
    Em31_me_yoko_mv = 0;
  }
  Em31_me_tate_mv += Em31_me_tate_a;
  Em31_me_yoko_mv += Em31_me_yoko_a;
  Tmp_t = Em31_me_tate;
  Tmp_y = Em31_me_yoko;
  Em31_me_tate += Em31_me_tate_mv;
  Em31_me_yoko += Em31_me_yoko_mv;
  if (Em31_me_tate > 20) {
    Em31_me_tate = 20;
  }
  if (Em31_me_tate < -17) {
    Em31_me_tate = -17;
  }
  if (Em31_me_yoko > 20) {
    Em31_me_yoko = 20;
  }
  if (Em31_me_yoko < -17) {
    Em31_me_yoko = -17;
  }
  Tmp_t = Em31_me_tate - Tmp_t;
  Tmp_y = Em31_me_yoko - Tmp_y;
  Texture_Move_GT3(&pP_ptr->Attribute, pEm->Tpage + 2, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e2, (long)Tbl0);
  Texture_Move_GT4(&pP_ptr->Attribute, pEm->Tpage + 2, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e2, (long)Tbl1);
}

static void Em31_core_me_sa(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  Em31_core_me_sa_tbl[EM31_FP(pEm)->Me_r_0](pEm, pP_ptr);
}

static void Em31_core_mv00(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
}

static void Em31_core_mv01(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  pP_ptr = pP_ptr;
  switch (EM31_FP(pEm)->Me_r_1) {
    case 0:
      SA_RATE(pP_ptr, 0) += 1024;
      if (SA_RATE(pP_ptr, 0) > 4096) {
        SA_RATE(pP_ptr, 0) = 4096;
        EM31_FP(pEm)->Me_r_1 = 1;
        EM31_FP(pEm)->Me_timer0 = 0;
        Em31_me_yoko_d = 14 - Rnd() % 28;
        Em31_me_tate_d = 14 - Rnd() % 28;
      }
      break;
    case 1:
      SA_RATE(pP_ptr, 0) -= EM31_FP(pEm)->Me_timer0;
      EM31_FP(pEm)->Me_timer0 += 100;
      if (SA_RATE(pP_ptr, 0) < 0) {
        SA_RATE(pP_ptr, 0) = 0;
        EM31_FP(pEm)->Me_r_0 = 0;
        EM31_FP(pEm)->Me_r_1 = 0;
        Em31_me_yoko_d = 0;
        Em31_me_tate_d = 0;
      }
      break;
  }
  Sa_parts_allmv(pEm, pP_ptr);
}

static void Em31_core_mv02(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  switch (EM31_FP(pEm)->Me_r_1) {
    case 0:
      SA_RATE(pP_ptr, 0) += 1024;
      if (SA_RATE(pP_ptr, 0) > 3072) {
        SA_RATE(pP_ptr, 0) = 3072;
        EM31_FP(pEm)->Me_r_1 = 1;
        EM31_FP(pEm)->Me_timer0 = 0;
        EM31_FP(pEm)->Me_timer1 = 3;
      }
      break;
    case 1:
      SA_RATE(pP_ptr, 0) -= 500;
      EM31_FP(pEm)->Me_timer0 += 100;
      if (EM31_FP(pEm)->Me_timer1-- == 0) {
        EM31_FP(pEm)->Me_timer1 = 3;
        EM31_FP(pEm)->Me_r_1 = 2;
      }
      break;
    case 2:
      SA_RATE(pP_ptr, 0) += 500;
      EM31_FP(pEm)->Me_timer0 -= 100;
      if (EM31_FP(pEm)->Me_timer1-- == 0) {
        EM31_FP(pEm)->Me_timer1 = 3;
        EM31_FP(pEm)->Me_r_1 = 1;
      }
      break;
  }
  Em31_me_yoko_d = 14 - Rnd() % 28;
  Em31_me_tate_d = 14 - Rnd() % 28;
  Sa_parts_allmv(pEm, pP_ptr);
}

static void Em31_hand(ENEMY_WORK *pEm, MATRIX *pM) {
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

static void Em31_hand_left(ENEMY_WORK *pEm, MATRIX *pM) {
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr[0].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[1].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[2].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[9].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[10].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[11].M, pM);
}
