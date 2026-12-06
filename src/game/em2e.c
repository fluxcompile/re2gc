#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "oba.h"
#include "pad.h"
#include "sca.h"
#include "sound.h"
#include "spl.h"
#include "sub.h"

/* Ivy (Em2e): the plant body. Its arms are separate enemies (Em2f). */

#define TARGET(pEm) (EM2E_FP(pEm)->Target_pl ? G.pEnemy[1] : PL)
#define TARGET_L(pEm) (EM2E_FP(pEm)->Target_pl ? (pEm)->L_spl & 0x3fffffff : (pEm)->L_pl)
#define KAGE_P(pEm) ((ulong *)&(pEm)->pKage_work)

typedef struct B25_RANGE {
  ushort Part;
  short Range;
} B25_RANGE;

typedef struct B25_SET {
  uchar Type;
  uchar Twins_flg;
  short Nomove_flg;
  short Flower_flg;
  short Flower_rate;
} B25_SET;

typedef void (*B25_FUNC)(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
typedef void (*B25_FFUNC)(ENEMY_WORK *pEm, EM2E_FREE *pFp);

void Em2e_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die_ck(ENEMY_WORK *pEm);
void Em2e_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv02_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv02_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv02_br(ENEMY_WORK *pEm);
void Em2e_mv02_end(ENEMY_WORK *pEm);
void Em2e_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv04_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv04_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv04_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv04_end(ENEMY_WORK *pEm);
void Em2e_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv05_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv05_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv05_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv05_03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv06_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv06_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv06_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv06_br(ENEMY_WORK *pEm);
void Em2e_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv08_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv08_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv08_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv0a_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv0a_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv0a_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv0b_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_mv0b_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_dm03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_dm08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_dm09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_dm0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_dm0a_dm10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_dm0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_dm0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_dm10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die00_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die00_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die08_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_die10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pcolor_dec(ENEMY_WORK *pEm);
void Pldamege_Em12e(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldie_Em12e(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_pldie01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_pldie02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em2e_kage_move(ENEMY_WORK *pEm);
void Em2e_kuchi_move(ENEMY_WORK *pEm);
void Em2e_kuchi_stop(ENEMY_WORK *pEm, EM2E_FREE *pFp);
void Em2e_kuchi_open(ENEMY_WORK *pEm, EM2E_FREE *pFp);
void Em2e_kuchi_close(ENEMY_WORK *pEm, EM2E_FREE *pFp);
ENEMY_WORK *Em2e_target_get(ENEMY_WORK *pEm);
long Em2e_bite_ck(ENEMY_WORK *pEm);
void Em2e_pl_damage_set(ENEMY_WORK *pEm, uchar No);
void Em2e_Pl_to_die(ENEMY_WORK *pEm);
void Em2e_kuchi_rot(ENEMY_WORK *pEm);
long Em2e_mv07_br(ENEMY_WORK *pEm);
long Em2e_hand_atck_ck(ENEMY_WORK *pEm);
static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type);
static long Ck_schit(ENEMY_WORK *pEm, ulong no, long r);
short Em2e_goto_ck(ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir);
void Em2e_parts_mtx(ENEMY_WORK *pEm);
void Em2e_hold_pos(ENEMY_WORK *pEm, ENEMY_WORK *pSrc, long Dist);
short Em2e_part_goto_ck(ENEMY_WORK *pEm, ulong Part, short Add_dir, long *pL);
void Em2e_oba_ck(ENEMY_WORK *pEm);

extern ushort Em2e_life_jp[16];
extern ushort Em2e_life_easy_jp[16];
extern ushort Em2e_life[16];
extern ushort Em2e_life_easy[16];
extern B25_RANGE Em2e_bite_tbl[4];
extern B25_SET Em2e_hand_set_tbl[8];
extern uchar Em2e_hand_sel_tbl[16];
extern uchar Em2e_blood_parts[16];
extern B25_FUNC Em2e_routine_0[8];
extern uchar Em2e_type_set[8];
extern B25_FUNC Em2e_mv[12];
extern uchar Em2e_no_atck_tbl[8];
extern B25_FUNC Em2e_mv04_tbl[3];
extern B25_FUNC Em2e_mv05_tbl[4];
extern uchar Em2e_no_poison_tbl[8];
extern B25_FUNC Em2e_mv06_tbl[3];
extern B25_FUNC Em2e_mv08_tbl[3];
extern B25_FUNC Em2e_mv0a_tbl[3];
extern B25_FUNC Em2e_mv0b_tbl[2];
extern B25_FUNC Em2e_dm_jp[19];
extern B25_FUNC Em2e_dm[19];
extern uchar Em2e_dm03_blood_parts[8];
extern B25_FUNC Em2e_die[19];
extern B25_FUNC Pldamage_Em2e_tbl[3];
extern B25_FUNC Pldie_Em2e_tbl[3];
extern B25_FFUNC Em2e_kuchi_tbl[3];
static EM_BLOOD_TBL blood_id_tbl[12];

void Em12e(ENEMY_WORK *pEm) {
  if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  if (EM2E_FP(pEm)->Hand_req) {
    EM2E_FP(pEm)->Hand_req = 0;
    EM2E_FP(pEm)->Req_att = 0;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (EM2E_FP(pEm)->No_fire) {
    EM2E_FP(pEm)->No_fire--;
  }
  Em2e_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  if (EM2E_FP(pEm)->Biri_cnt) {
    EM2E_FP(pEm)->Biri_cnt--;
    Set_blood(pEm, Em2e_blood_parts[Rnd() & 0xf], 9);
  }
  if (EM2E_FP(pEm)->Nomove_flg) {
    Em2e_oba_ck(pEm);
  } else {
    Oba_ck_em(pEm);
  }
  Sca_ck_em(pEm, 0x400);
  Em2e_parts_mtx(pEm);
  if (pEm->Pos_x == pEm->Old_x && pEm->Pos_z == pEm->Old_z) {
    EM2E_FP(pEm)->Stay++;
  } else {
    EM2E_FP(pEm)->Stay = 0;
  }
}

void Em2e_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp;
  uchar i;
  uchar k;
  short Down;
  uchar *pTbl;
  B25_SET *pSet;
  ENEMY_WORK *pWk;
  PARTS_W *pP;

  *(ulong *)&pEm->Routine_0 = Swap32((Em2e_type_set[pEm->Type & 0xf] << 8) + 1);
  pFp = EM2E_FP(pEm);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  for (i = 0; i < 12; i++) {
    EM_FREE(pEm)[i] = 0;
  }
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  if (G.System_flg & SYS_US) {
    if (G.System_flg & SYS_EASY) {
      pEm->Life = Em2e_life_easy[Rnd() & 0xf];
      Down = 20;
    } else {
      pEm->Life = Em2e_life[Rnd() & 0xf];
      Down = 50;
    }
    pEm->Life += Rnd() & 3;
  } else {
    if (G.System_flg & SYS_EASY) {
      pEm->Life = Em2e_life_easy_jp[Rnd() & 0xf];
      Down = 20;
    } else {
      pEm->Life = Em2e_life_jp[Rnd() & 0xf];
      Down = 50;
    }
    pEm->Life += Rnd() & 3;
  }
  if (Hard_flg) {
    pEm->Life *= 2;
  }
  if (Flg_ck(G.Common_flg, 164)) {
    pEm->Life -= Down;
  }
  pEm->D_life_u = 13;
  pEm->D_life_c = 13;
  pEm->D_life_d = 13;
  pFp->Life_half = pEm->Life >> 1;
  pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
  pEm->pEnemy_ptr = PL;
  pEm->Neck_flg = 0;
  pEm->Neck_no = 9;
  pP = &pEm->pSin_parts_ptr[9];
  NECK_FP(pP)->N_rot_y = 0;
  NECK_FP(pP)->N_rot_z = 0;
  NECK_FP(pP)->Add_dir_y = 12;
  NECK_FP(pP)->Add_dir_z = 0;
  NECK_FP(pP)->L_rot_y = 0x200;
  NECK_FP(pP)->L_rot_z = 0;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 800;
  pEm->Atd[0].Ofs_y = -1500;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 700;
  pEm->Atd[0].At_d = 600;
  pEm->Atd[0].At_h = 1500;
  pEm->Atd[0].W = 800;
  pEm->Atd[0].D = 800;
  pEm->Eff_at_r = 800;
  for (i = 0; i < 26; i++) {
    pP = &pEm->pSin_parts_ptr[i];
    pP->Be_flg |= PARTS_CULL;
  }
  pFp->Twins_flg = Ck_em_id(pEm, &pFp->pTg_em, 0x2e, 1);
  pFp->Stick_cnt = 90;
  pTbl = &Em2e_hand_sel_tbl[(Rnd() & 3) * 4];
  k = Rnd() & 3;
  for (i = 0; i < ((pEm->Type & 0x10) ? 3 : 4); i++) {
    pSet = &Em2e_hand_set_tbl[*pTbl++];
    pWk = Set_enemy_work(0x2f);
    if (pWk) {
      pWk->Type = pSet->Type + 1;
      EM2E_FP(pWk)->Twins_flg = pSet->Twins_flg;
      *(short *)&EM2E_FP(pWk)->Nomove_flg = pSet->Nomove_flg;
      *(short *)&EM2E_FP(pWk)->Flower_flg = pSet->Flower_flg;
      EM2E_FP(pWk)->Flower_rate = pSet->Flower_rate;
      pWk->pEnemy_ptr = pEm;
      pWk->nFloor = pEm->nFloor;
      EM2E_FP(pWk)->Target_pl = i;
      EM2E_FP(pWk)->Stick_cnt = i == k ? 1 : 0;
      pFp->Hand_rest |= 1 << i;
      Kage_work_set(KAGE_P(pWk), 0, 0x320190, 0, (VECTOR *)&pWk->Pos_x);
    }
  }
  pEm->Type &= 0xff0f;
  if (pEm->Id == 0x2e) {
    G.pPldamage_Em[0x2e - 0x10] = (void *)Pldamege_Em12e;
    G.pPldie_Em[0x2e - 0x10] = (void *)Pldie_Em12e;
  } else {
    G.pPldamage_Em[0x39 - 0x10] = (void *)Pldamege_Em12e;
    G.pPldie_Em[0x39 - 0x10] = (void *)Pldie_Em12e;
  }
  switch (pEm->Type) {
    case 0x6004:
    case 0x6005:
      SET_MOTION(pEm, 12, 90, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      pEm->Be_flg |= BE_NO_SHADOW | BE_NO_SCA;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pP = &pEm->pSin_parts_ptr[10];
      Kage_work_set(KAGE_P(pEm), 0xfe0c, 0x3840708, 0, (VECTOR *)pP->Workm.t);
      break;
    case 6:
      pEm->Be_flg &= ~(BE_JTG_HIGH | BE_JTG_MID);
      Kage_work_set(KAGE_P(pEm), 0xfd440000, 0x7080384, 0, (VECTOR *)&pEm->Pos_x);
      pEm->Atd[0].Ofs_x = 100;
      pEm->Atd[0].Ofs_z = -300;
      pEm->Atd[0].At_w = 1000;
      pEm->Atd[0].At_d = 500;
      break;
    default:
      SET_MOTION(pEm, 0, 0, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      pP = &pEm->pSin_parts_ptr[10];
      Kage_work_set(KAGE_P(pEm), 0xfe70, 0x3e80898, 0, (VECTOR *)pP->Workm.t);
      break;
  }
  pEm->Be_flg |= BE_BLOOD(2);
}

void Em2e_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  if (pFp->No_atck) {
    pFp->No_atck--;
  }
  if (pFp->No_catch) {
    pFp->No_catch--;
  }
  if (pFp->No_poison) {
    pFp->No_poison--;
  }
  if (pFp->No_atck2[0]) {
    pFp->No_atck2[0]--;
  }
  if (pFp->No_atck2[1]) {
    pFp->No_atck2[1]--;
  }
  if (pFp->No_rev) {
    pFp->No_rev--;
  }
  Em2e_target_get(pEm);
  Em2e_mv[pEm->Routine_1](pEm, Kan, Seq);
  Em2e_hand_atck_ck(pEm);
  Em2e_kuchi_move(pEm);
  Rot_neck_em(pEm, pEm->Cdir_y + (EM2E_FP(pEm)->Rev_flg << 11));
  Em2e_kuchi_rot(pEm);
  EM2E_FP(pEm)->Rno1_stk = pEm->Routine_1;
  EM2E_FP(pEm)->Rno2_stk = pEm->Routine_2;
  EM2E_FP(pEm)->Rno3_stk = pEm->Routine_3;
  if (pFp->Twins_flg && pFp->pTg_em->Life < 0) {
    pFp->Twins_flg = 0;
  }
  if ((G.Room_enemy_flg & ROOM_EM2E_PL_LAST) && G.Player_Life > 0) {
    G.Room_enemy_flg &= ~ROOM_EM2E_PL_LAST;
  }
}

void Em2e_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = TARGET(pEm);
  switch (pEm->Routine_2) {
    case 0:
      if (pEm->Type == 0x6002) {
        if (!pEm->Sce_free0) {
          return;
        }
        pEm->Type &= 0xfff;
      }
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13, 0, 0x3f, 0);
      pEm->Neck_flg |= NECK_NO_YAW;
      EM2E_FP(pEm)->Hand_req = 1;
      EM2E_FP(pEm)->Req_att = 3;
      G.Room_enemy_flg &= ~0x40;
      EM2E_FP(pEm)->Nomove_flg = 1;
    case 1:
      if (TARGET_L(pEm) < 10000) {
        if (pPl->Life < 0) {
          break;
        }
        pEm->Routine_2 = 2;
        pEm->Timer0 = 30;
        pEm->Neck_flg &= ~NECK_NO_YAW;
        EM2E_FP(pEm)->Hand_req = 3;
        EM2E_FP(pEm)->Req_att = 3;
      }
      break;
    case 2:
      if (!--pEm->Timer0) {
        pEm->Routine_1 = 1;
        SET_ROUTINE_2_3(pEm, 0, 0);
        EM2E_FP(pEm)->Stay = 0;
      }
      break;
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x40);
  Em2e_mv07_br(pEm);
  Em2e_die_ck(pEm);
}

void Em2e_die_ck(ENEMY_WORK *pEm) {
  if (EM2E_FP(pEm)->Die_cnt == 0x8000) {
    if (!EM2E_FP(pEm)->Sick_flg) {
      SET_ROUTINE(pEm, 3, 10, 0, 0);
    } else {
      SET_ROUTINE(pEm, 7, 0, 0, 0);
    }
  }
}

void Em2e_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  EM2E_FREE *pFp;
  short Ck;
  ulong L;

  pPl = TARGET(pEm);
  pFp = EM2E_FP(pEm);
  L = TARGET_L(pEm);
  switch (pEm->Routine_2) {
    case 0:
      if (pEm->Type == 0x6002) {
        if (!pEm->Sce_free0) {
          return;
        }
        pEm->Type &= 0xfff;
      }
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 1, 0, 0x3f, 0);
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      pEm->Neck_flg &= ~NECK_NO_YAW;
      pFp->Hand_req = 3;
      pFp->Req_att = 3;
      G.Room_enemy_flg &= ~0x40;
      pEm->Be_flg &= ~BE_NO_PUSH;
      pFp->Nomove_flg = 0;
      EM2E_FP(pEm)->Stay = 0;
      break;
    case 1:
      Root_ck(pEm, (VECTOR *)&pPl->Pos_x, 0, 0);
      Ck = Em2e_goto_ck(pEm, pEm->Dest_x, pEm->Dest_z, 6);
      pEm->Cdir_y += Ck;
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      Add_speedXZ(pEm, 0);
      if (!pFp->Stick_cnt) {
        pEm->Routine_2 = 2;
      }
      if (pFp->Stay > 0x78) {
        pEm->Routine_1 = 3;
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
      break;
    case 2:
      pEm->Routine_2 = 3;
      pEm->Timer0 = 90;
    case 3:
      Root_ck(pEm, (VECTOR *)&pPl->Pos_x, 0, 0);
      Ck = Em2e_goto_ck(pEm, pEm->Dest_x, pEm->Dest_z, 6);
      pEm->Cdir_y += Ck;
      pFp->No_atck = 0;
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      if (!--pEm->Timer0) {
        pEm->Routine_2 = 1;
        EM2E_FP(pEm)->Stay = 0;
      }
      break;
  }
  Em2e_mv02_br(pEm);
}

void Em2e_mv02_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  short Ck;
  long L;

  pPl = TARGET(pEm);
  L = TARGET_L(pEm);
  Em_seq_sound(pEm);
  pEm->Cdir_y += 0x800 + (EM2E_FP(pEm)->Rev_flg << 11);
  Ck = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x200);
  pEm->Cdir_y -= 0x800 + (EM2E_FP(pEm)->Rev_flg << 11);
  if (L < 3000 && !Ck && !EM2E_FP(pEm)->No_rev) {
    pEm->Routine_1 = 2;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  if (pPl->Life < 0) {
    pEm->Routine_1 = 0;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  Em2e_mv06_br(pEm);
  Em2e_mv07_br(pEm);
  Em2e_die_ck(pEm);
}

void Em2e_mv06_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  EM2E_FREE *pFp;
  long L;
  short Rot;
  short Ck;
  short Ck2;
  long Dist;
  PARTS_W *pP;
  EM2E_FREE *pTp;

  pPl = TARGET(pEm);
  pFp = EM2E_FP(pEm);
  L = TARGET_L(pEm);
  if (pPl->Life < 0) {
    return;
  }
  if (G.Room_enemy_flg & ROOM_EM2E_CATCH) {
    pFp->No_catch = 30;
    pFp->No_atck = 30;
    pFp->No_catch = 30;
    return;
  }
  pP = &pEm->pSin_parts_ptr[pEm->Neck_no];
  Rot = pP->Cdir_y;
  if (!pFp->Target_pl && (G.Room_enemy_flg & ROOM_EM2E_PL_LAST) && !(EM2E_FP(pEm)->Die_cnt & 0x8000) && !pFp->Rev_flg) {
    Ck = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, (EM2E_FP(pEm)->Rev_flg << 11) + 0x100);
    if (L <= 2700 && !Ck && !pPl->Life) {
      pEm->Routine_1 = 6;
      SET_ROUTINE_2_3(pEm, 0, 0);
      pPl->Life = -1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
    }
    return;
  }
  if (pFp->Twins_flg) {
    pTp = EM2E_FP(pFp->pTg_em);
    if (!pTp->Rev_flg && (G.Room_enemy_flg & ROOM_EM2E_PL_LAST)) {
      return;
    }
  }
  if (!pFp->No_catch) {
    Ck2 = Em2e_part_goto_ck(pEm, 11, 1, &Dist);
    Ck = Em2e_part_goto_ck(pEm, 11, 0x200, &Dist);
    if (Dist <= 1500 && !Ck && -(Rot - 0x800) * Ck2 >= 0 && !(EM2E_FP(pEm)->Die_cnt & 0x8000) && !pFp->Target_pl &&
        !(pPl->Damage_cnt & DAMAGE_LOCK)) {
      pEm->Routine_1 = 10;
      SET_ROUTINE_2_3(pEm, 0, 0);
      G.Room_enemy_flg |= ROOM_EM2E_CATCH;
      Rumble_pulse(3, 0);
      Rumble_set(6, 150, 0);
      return;
    }
  }
  pEm->Cdir_y += Rot;
  Ck = Em2e_goto_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  pEm->Cdir_y -= Rot;
  if (L <= 4000 && !Ck && !pFp->No_atck && !(G.Room_enemy_flg & 0x40) && pPl->Routine_0 == 1 && pPl->Routine_1 != 2) {
    pEm->Routine_1 = 4;
    SET_ROUTINE_2_3(pEm, 0, 0);
    return;
  }
  pEm->Cdir_y += Rot;
  Ck = Em2e_goto_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  pEm->Cdir_y -= Rot;
  if (L <= 9000 && L >= 4000 && !Ck && !pFp->No_poison && !(EM2E_FP(pEm)->Die_cnt & 0x8000)) {
    pEm->Routine_1 = 5;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pFp->Poison_type = 0;
  }
}

void Em2e_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Em2e_mv02_00(pEm, Kan, Seq);
  } else {
    Em2e_mv02_01(pEm, Kan, Seq);
  }
}

void Em2e_mv02_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    pEm->Neck_flg |= NECK_NO_YAW;
    SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 7, 0, 0x3f, 0);
    Spd_get(pEm, Kan, Seq, 0);
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    G.Room_enemy_flg &= ~0x40;
    pEm->Be_flg &= ~BE_NO_PUSH;
    pFp->Nomove_flg = 1;
  } else {
    Spd_get(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, 0x40)) {
      Em2e_mv02_end(pEm);
      return;
    }
    Add_speedXZ(pEm, 0);
  }
  pEm->Atd[0].Ofs_x -= pEm->Spd_x;
}

void Em2e_mv02_end(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl;
  EM2E_FREE *pFp;

  pPl = TARGET(pEm);
  pFp = EM2E_FP(pEm);
  pFp->Rev_flg ^= 1;
  pEm->Atd[0].Ofs_x = !pFp->Rev_flg ? 800 : -800;
  pFp->No_rev = 60;
  pEm->Routine_1 = 1;
  SET_ROUTINE_2_3(pEm, 0, 0);
  pEm->Neck_flg &= ~NECK_NO_YAW;
  Em2e_mv07_br(pEm);
  if (pPl->Routine_0 == 1 && pPl->Routine_1 == 2 && (1 << (Rnd() & 0xf)) & 0xbd0) {
    pEm->Routine_1 = 5;
    pFp->Poison_type = 1;
  }
  pFp->No_poison = 0;
  pFp->No_atck = 0;
  pFp->No_catch = 0;
}

void Em2e_mv02_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    pEm->Neck_flg |= NECK_NO_YAW;
    G.Room_enemy_flg &= ~0x40;
    SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 5, 0, 0, 0);
  }
  pEm->Atd[0].Ofs_x += pFp->Rev_flg ? 43 : -43;
  if (Joint_move(pEm, Kan, Seq, 0x40)) {
    EM2E_FP(pEm)->No_atck = Em2e_no_atck_tbl[Rnd() & 7];
    Em2e_mv02_end(pEm);
  }
}

void Em2e_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = TARGET(pEm);
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    pEm->Timer0 = -Em2e_goto_ck(pEm, pPl->Pos_x, pPl->Pos_z, 1);
    if (!pEm->Timer0) {
      pEm->Timer0 = (Rnd() & 1) ? 1 : -1;
    }
    pEm->Timer0 *= 6;
    pEm->Timer1 = 0x400;
  }
  pEm->Cdir_y += pEm->Timer0;
  pEm->Timer1 -= 6;
  Spd_get(pEm, Kan, Seq, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x40);
  if (pEm->Timer1 < 0) {
    pEm->Routine_1 = 1;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  Em2e_mv02_br(pEm);
}

void Em2e_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2e_mv04_tbl[pEm->Routine_2](pEm, Kan, Seq);
  Em2e_die_ck(pEm);
}

void Em2e_mv04_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Routine_2 = 1;
  SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 2, 0, 0x3f, 0);
  pEm->Neck_flg &= ~NECK_NO_YAW;
  if (Hard_flg) {
    EM2E_FP(pEm)->Dmg_point = 30;
  } else {
    EM2E_FP(pEm)->Dmg_point = 15;
  }
  Spd_get(pEm, Kan, Seq, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x40);
  pEm->Spd_x = pEm->Spd_z = 0;
  G.Room_enemy_flg |= 0x40;
  pEm->Timer2 = 0;
  EM2E_FP(pEm)->Stick_cnt = 90;
  EM2E_FP(pEm)->Nomove_flg = 0;
}

void Em2e_mv04_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp;
  ENEMY_WORK *pPl;
  short Ck;
  short Ck2;
  short Done;
  long Fr;

  pFp = EM2E_FP(pEm);
  pPl = TARGET(pEm);
  Ck = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x40);
  Ck2 = Em2e_goto_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x300);
  Spd_get(pEm, Kan, Seq, 0);
  Done = (uchar)Joint_move(pEm, Kan, Seq, 0x40);
  Add_speedXZ(pEm, 0);
  pEm->Atd[0].Ofs_x -= pEm->Spd_x;
  Fr = Get_le32(pEm->pNow_seq);
  Em_seq_sound(pEm);
  if ((Fr & 0x10000) && !pEm->Timer2) {
    pEm->Timer2 = Em2e_bite_ck(pEm);
  }
  if (Fr & 0x20000) {
    G.Room_enemy_flg &= ~0x40;
    EM2E_FP(pEm)->No_atck2[0]++;
    EM2E_FP(pEm)->No_atck2[1]++;
    if (Ck_schit(pEm, 0x11, 0x28) || Ck_schit(pEm, 0x17, 0x28)) {
      SET_ROUTINE_2_3(pEm, 2, 0);
    }
  }
  if (Done) {
    Em2e_mv04_end(pEm);
  }
}

void Em2e_mv04_end(ENEMY_WORK *pEm) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  pFp->No_atck = Em2e_no_atck_tbl[Rnd() & 7];
  pFp->No_poison = Em2e_no_atck_tbl[Rnd() & 7] + 30;
  pFp->No_catch = pEm->Timer2 ? 15 : 0;
  pEm->Atd[0].Ofs_x = !EM2E_FP(pEm)->Rev_flg ? 800 : -800;
  pEm->Routine_1 = 1;
  SET_ROUTINE_2_3(pEm, 0, 0);
  Em2e_mv07_br(pEm);
}

void Em2e_mv04_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 6, 0, 0x3f, 0);
  }
  Spd_get(pEm, Kan, Seq, 0);
  if (Joint_move(pEm, Kan, Seq, 0x40)) {
    Em2e_mv04_end(pEm);
  }
  Add_speedXZ(pEm, 0);
  if ((Get_le32(pEm->pNow_seq) & 0x10000) && !pEm->Timer2) {
    pEm->Timer2 = Em2e_bite_ck(pEm);
  }
}

void Em2e_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2e_mv05_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

void Em2e_mv05_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  pFp->Em_next = pFp->Poison_type + (pEm->Id == 0x2e ? 0 : 8);
  pFp->Stick_cnt = 90;
  pEm->Be_flg &= ~BE_NO_PUSH;
  pFp->Nomove_flg = 0;
  SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13, 0, 0x3f, 0);
  SET_ROUTINE_2_3(pEm, 1, 0);
  if (!pFp->Flower_flg) {
    SET_ROUTINE_2_3(pEm, 2, 0);
    pFp->Flower_r0 = 1;
    pFp->Flower_r1 = 0;
    pFp->Flower_free = 0x20;
  }
}

void Em2e_mv05_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  SVECTOR v;
  long Fr;
  long Dir;

  (uchar)Joint_move(pEm, Kan, Seq, 0x40);
  Fr = Get_le32(pEm->pNow_seq);
  if (!pEm->Routine_3) {
    if (Fr & 0x10000) {
      pEm->Routine_3 = 1;
      pP = &pEm->pSin_parts_ptr[pEm->Neck_no];
      Dir = pEm->Cdir_y + pP->Cdir_y + ((short)EM2E_FP(pEm)->Rev_flg << 11);
      pP = &pEm->pSin_parts_ptr[11];
      v.vx = v.vy = v.vz = 0;
      Esp_call(ESP_BIT(29, EM2E_FP(pEm)->Em_next, 0xc00), Dir, &pP->Workm, &v);
      Snd_se_enem(3, pEm);
    }
  } else if (Fr & 0x20000) {
    Em2e_mv05_03(pEm, Kan, Seq);
  }
}

void Em2e_mv05_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);
  PARTS_W *pP;
  SVECTOR v;
  long Dir;

  switch (pEm->Routine_3) {
    case 0:
      if (!pFp->Flower_r1) {
        break;
      }
    case 1:
      pEm->Routine_3 = 2;
      pFp->Flower_r0 = 2;
      pFp->Flower_r1 = 0;
      pFp->Flower_free = 0x20;
      pP = &pEm->pSin_parts_ptr[9];
      Dir = (short)(pEm->Cdir_y + pP->Cdir_y + ((short)EM2E_FP(pEm)->Rev_flg << 11));
      pP = &pEm->pSin_parts_ptr[11];
      v.vx = v.vy = v.vz = 0;
      Esp_call(ESP_BIT(29, EM2E_FP(pEm)->Em_next, 0xc00), Dir, &pP->Workm, &v);
      Snd_se_enem(3, pEm);
      break;
    case 2:
      if (pFp->Flower_r1) {
        Em2e_mv05_03(pEm, Kan, Seq);
      }
      break;
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x40);
}

void Em2e_mv05_03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FP(pEm)->No_poison = Em2e_no_poison_tbl[Rnd() & 7] + 60;
  pEm->Routine_1 = 1;
  SET_ROUTINE_2_3(pEm, 0, 0);
  pEm->Spd_x = pEm->Spd_z = 0;
}

void Em2e_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2e_mv06_tbl[pEm->Routine_2](pEm, Kan, Seq);
  EM2E_FP(pEm)->No_atck2[0] = 1;
  EM2E_FP(pEm)->No_atck2[1] = 1;
}

void Em2e_mv06_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Flag = 0;
  ENEMY_WORK *pPl = PL;
  short Ck;
  short Dir;

  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    EM2E_FP(pEm)->Hand_req = 5;
    EM2E_FP(pEm)->Req_att = 3;
    pEm->Be_flg |= BE_NO_OBA;
    pEm->Neck_flg |= NECK_NO_YAW;
    SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13, 0, 0x3f, 0);
    G.Room_enemy_flg |= 0x40;
    pEm->Be_flg &= ~BE_NO_PUSH;
    pPl->pEnemy_ptr = pEm;
    SET_ROUTINE(pPl, 6, 0, 0, 0);
    pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
    pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    pPl->Be_flg |= BE_NO_OMA | BE_NO_OBA;
    pPl->Spd_x = 100;
    pPl->Spd_z = 0;
    Snd_se_enem(12, pEm);
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x40);
  Ck = Goto00_ck(pPl, pEm->Pos_x, pEm->Pos_z, 0x100);
  if (Ck) {
    pPl->Cdir_y += Ck;
  } else {
    Flag |= 1;
  }
  if (pEm->L_pl > 1500) {
    Dir = Direction_ck(pPl->Pos_x, pPl->Pos_z, pEm->Pos_x, pEm->Pos_z);
    Dir = Dir;
    Add_speedXZ(pPl, Dir - pPl->Cdir_y);
  } else {
    Flag |= 2;
  }
  if (Flag == 3) {
    SET_ROUTINE_2_3(pEm, 1, 0);
    EM2E_FP(pEm)->Req_att = 0xff;
  }
}

void Em2e_mv06_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION(pEm, 8, 0, 63, 0);
      EM2E_FP(pEm)->Flower_flg = 0;
      pEm->Cdir_y += (short)EM2E_FP(pEm)->Rev_flg << 11;
      Set_base_pos(pPl, Kan, Seq, 0);
      pPl->Cdir_y = pEm->Cdir_y + 0x800;
      pPl->Routine_1 = 1;
      pPl->Routine_2 = 0;
      pPl->Routine_3 = 0;
      G.System_flg |= SYS_EM_KILL;
      G.System_flg |= SYS_PL_DEAD;
      Rumble_pulse(3, 0);
      Rumble_pulse(4, 8);
      Rumble_pulse(3, 20);
      Rumble_set(20, 200, 0);
      Rumble_ramp(30, 200, 50, 20);
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        pEm->Routine_3 = 2;
        SET_MOTION(pEm, 9, 0, 63, 0);
      }
      break;
    case 2:
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        SET_ROUTINE_2_3(pEm, 2, 0);
      }
      break;
  }
}

void Em2e_mv06_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ENEMY_WORK *pPl = PL;
  ulong Fr;
  ulong i;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION(pEm, 10, 0, 63, 0);
      Rumble_set(20, 120, 0);
      Rumble_ramp(30, 120, 40, 20);
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        pEm->Routine_3 = 2;
        SET_MOTION(pEm, 0, 0, 63, 0);
      }
      Fr = Get_le32(pEm->pNow_seq);
      if (Fr & 0x10000) {
        Rumble_pulse(30, 0);
        Rumble_set(3, 200, 5);
        Rumble_set(3, 200, 15);
        Rumble_set(8, 200, 25);
        Rumble_ramp(60, 200, 0, 33);
        pP = &pPl->pSin_parts_ptr[8];
        pP->Be_flg &= ~PARTS_ON;
        if (pPl->Id & 1) {
          for (i = 15; i <= 18; i++) {
            pP = &pPl->pSin_parts_ptr[i];
            pP->Be_flg &= ~PARTS_ON;
          }
        }
        Snd_se_enem(7, pEm);
        Set_blood(pPl, 8, 8);
      }
      if (Fr & 0x20000) {
        Set_blood(pEm, (uchar)Rnd() % 3 + 11, 4);
        if (!(Rnd() & 3)) {
          Set_blood(pEm, (uchar)Rnd() % 3 + 11, 5);
        }
      }
      if (Fr & 0x40000) {
        Set_blood(pPl, 8, 8);
      }
      break;
    case 2:
      EM2E_FP(pEm)->Flower_flg = 1;
      EM2E_FP(pEm)->Flower_rate = 0x100;
      if (!(Rnd() & 0xf)) {
        Set_blood(pEm, (uchar)Rnd() % 3 + 11, 4);
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      break;
  }
}

void Em2e_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13, 0, 0x3f, 0);
    pEm->Neck_flg |= NECK_NO_YAW;
    pFp->Flower_r0 = 1;
    pFp->Flower_r1 = 0;
    pFp->Flower_free = 8;
    G.Room_enemy_flg &= ~0x40;
    pFp->Nomove_flg = 0;
  } else {
    if (!(Rnd() & 7)) {
      Set_blood(pEm, (uchar)Rnd() % 3 + 11, 4);
    }
    if (pFp->Flower_r1) {
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    }
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x40);
}

void Em2e_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2e_mv08_tbl[pEm->Routine_2](pEm, Kan, Seq);
  EM2E_FP(pEm)->No_atck2[0] = 1;
  EM2E_FP(pEm)->No_atck2[1] = 1;
}

void Em2e_mv08_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = TARGET(pEm);
  pEm->Neck_no = 0;
  pEm->Neck_flg = NECK_OFF;
  if (pEm->Type == 0x6005) {
    if (pEm->Sce_free0) {
      SET_ROUTINE_2_3(pEm, 1, 0);
    }
  } else if (TARGET_L(pEm) < 4000) {
    if (pPl->Life >= 0) {
      SET_ROUTINE_2_3(pEm, 1, 0);
    }
  }
  pEm->Cdir_y = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)pPl->Pos_x, (short)pPl->Pos_z);
  EM2E_FP(pEm)->Hand_req = 8;
  EM2E_FP(pEm)->Req_att = 3;
}

void Em2e_mv08_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    pEm->Spd_y = 240;
    pEm->Be_flg &= ~BE_NO_SHADOW;
    pEm->Be_flg |= BE_NO_PUSH;
    EM2E_FP(pEm)->Nomove_flg = 0;
  }
  pEm->Spd_y += 80;
  if (pEm->Spd_y > 640) {
    pEm->Spd_y = 640;
  }
  Add_speedXYZ(pEm, 0, 0);
  if (pEm->Pos_y >= pEm->Ground) {
    SET_ROUTINE_2_3(pEm, 2, 0);
    pEm->Be_flg &= ~BE_NO_SCA;
    pEm->Type &= 0xfff;
    pEm->Pos_y = pEm->Ground;
    Snd_se_enem(10, pEm);
  }
}

void Em2e_mv08_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Timer0 = 15;
      pEm->Neck_no = 9;
      pEm->Neck_flg &= ~NECK_OFF;
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x40) || Joint_move(pEm, Kan, Seq, 0x40)) {
        pEm->Routine_3 = 2;
        SET_MOTION(pEm, 12, 0, 0, 0);
        (uchar)Joint_move(pEm, Kan, Seq, 0x10040);
        EM2E_FP(pEm)->Hand_req = 0x44;
        EM2E_FP(pEm)->Req_att = 3;
      }
      break;
    case 2:
      (uchar)Joint_move(pEm, Kan, Seq, 0x10040);
      (uchar)Joint_move(pEm, Kan, Seq, 0x10040);
      if (Get_le32(pEm->pNow_seq) & 0x20000) {
        pEm->Routine_1 = 1;
        SET_ROUTINE_2_3(pEm, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      break;
  }
}

void Em2e_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_NO_YAW;
      pEm->Be_flg |= BE_SCALE | BE_NO_PUSH;
      SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 12, 0x76, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pFp->Hand_req = 9;
      pFp->Req_att = 3;
      pFp->Flower_flg = 1;
      pFp->Flower_rate = 0x60;
      pFp->Sick_flg = 1;
      pEm->Size = 0x1000;
      break;
    case 1:
      pEm->Size += 4;
      if (pEm->Size > 0x1100) {
        pEm->Routine_2 = 2;
        pEm->Size = 0x1100;
      }
      break;
    case 2:
      pEm->Size -= 4;
      if (pEm->Size <= 0x1000) {
        pEm->Routine_2 = 1;
        pEm->Size = 0x1000;
      }
      break;
  }
  pFp->No_atck2[0] = 1;
  pFp->No_atck2[1] = 1;
  Em2e_die_ck(pEm);
}

void Em2e_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2e_mv0a_tbl[pEm->Routine_2](pEm, Kan, Seq);
  EM2E_FP(pEm)->No_atck2[0] = 1;
  EM2E_FP(pEm)->No_atck2[1] = 1;
}

void Em2e_mv0a_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  short Ck;

  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 8, 0, 0x3f, 0);
    EM2E_FP(pEm)->Em_next = EM2E_FP(pEm)->Flower_flg;
    EM2E_FP(pEm)->Flower_flg = 0;
    pEm->Neck_flg |= NECK_NO_YAW;
    EM2E_FP(pEm)->Nomove_flg = 1;
    pEm->Timer0 = 30;
    pEm->Timer1 = 45;
    EM2E_FP(pEm)->Catch_cnt = 0x83;
    EM2E_FP(pEm)->Hand_req = 5;
    EM2E_FP(pEm)->Req_att = 3;
    EM2E_FP(pEm)->Stick_cnt = 90;
    pPl->pEnemy_ptr = pEm;
    SET_ROUTINE(pPl, 5, 0, 0, 0);
    pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
    pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    pPl->Be_flg |= BE_NO_OMA | BE_NO_OBA;
    Set_base_pos(pPl, Kan, Seq, 0);
    Snd_se_enem(13, pEm);
  }
  Ck = Goto00_ck(pPl, pEm->Pos_x, pEm->Pos_z, 0x100);
  if (Ck) {
    pPl->Cdir_y += Ck;
  }
  if (Joint_move(pEm, Kan, Seq, 0x40)) {
    SET_ROUTINE_2_3(pEm, 1, 0);
    pPl->Cdir_y = pEm->Cdir_y + ((EM2E_FP(pEm)->Rev_flg ^ 1) << 11);
  }
}

void Em2e_mv0a_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;
  SVECTOR v;
  ulong r;
  PARTS_W *pP;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 9, 0, 0x3f, 0);
      EM2E_FP(pEm)->Hand_req = 3;
      EM2E_FP(pEm)->Req_att = 3;
    case 1:
      if (!--pEm->Timer1) {
        pEm->Routine_3 = 2;
        EM2E_FP(pEm)->Catch_cnt--;
      }
      break;
    case 2:
      if ((G.Room_enemy_flg & ROOM_EM2E_PL_LAST) && !EM2E_FP(pEm)->Rev_flg) {
        pEm->Routine_1 = 6;
        SET_ROUTINE_2_3(pEm, 2, 0);
        Set_base_pos(pPl, Kan, Seq, 0);
        Em2e_mv06_02(pEm, Kan, Seq);
        pPl->Routine_0 = 6;
        pPl->Routine_1 = 2;
        pPl->Routine_2 = 0;
        pPl->Routine_3 = 0;
        G.System_flg |= SYS_EM_KILL;
        G.System_flg |= SYS_PL_DEAD;
        return;
      }
      pEm->Routine_3 = 3;
      pEm->Timer2 = 3;
      pEm->Timer3 = 1;
      Snd_se_enem(3, pEm);
    case 3:
      if (--pEm->Timer3) {
        break;
      }
      pP = &pEm->pSin_parts_ptr[11];
      v.vx = EM2E_FP(pEm)->Rev_flg ? -200 : 200;
      v.vy = -450;
      v.vz = 0;
      Esp_call(ESP_BIT(29, 3, 0xc00), pEm->Cdir_y + (EM2E_FP(pEm)->Rev_flg << 11), &pP->Workm, &v);
      pEm->Timer3 = 4;
      if (--pEm->Timer2) {
        break;
      }
      pEm->Routine_3 = 1;
      pEm->Timer1 = 25;
      if (Hard_flg) {
        r = Pl_life_down(20, 0);
        if (r != 2) {
          pPl->Routine_2 = 2;
          pPl->Routine_3 = 0;
          if (r) {
            G.Room_enemy_flg |= ROOM_EM2E_PL_LAST;
          }
        } else {
          pPl->Be_flg &= ~(BE_NO_OMA | BE_NO_OBA);
          Em2e_Pl_to_die(pPl);
          pEm->Atd[0].At_w = 300;
          pEm->Atd[0].At_d = 300;
          pEm->Be_flg |= BE_NO_PUSH;
          pEm->Be_flg &= ~BE_NO_OBA;
          SET_ROUTINE_2_3(pEm, 2, 0);
        }
      } else {
        r = Pl_life_down(40, 0);
        if (r != 2) {
          pPl->Routine_2 = 2;
          pPl->Routine_3 = 0;
          if (r) {
            G.Room_enemy_flg |= ROOM_EM2E_PL_LAST;
          }
        } else {
          pPl->Be_flg &= ~(BE_NO_OMA | BE_NO_OBA);
          Em2e_Pl_to_die(pPl);
          pEm->Atd[0].At_w = 300;
          pEm->Atd[0].At_d = 300;
          pEm->Be_flg |= BE_NO_PUSH;
          pEm->Be_flg &= ~BE_NO_OBA;
          SET_ROUTINE_2_3(pEm, 2, 0);
        }
      }
      break;
  }
  if (Joint_move(pEm, Kan, Seq, 0x40)) {
    pEm->Hokan_flg = 0x3f;
  }
  pEm->Timer0 -= Gacha_ch();
  if ((pEm->Timer0 < 0 && pPl->Life >= 0) || !(EM2E_FP(pEm)->Catch_cnt & 0x7f)) {
    SET_ROUTINE_2_3(pEm, 2, 0);
    pPl->Routine_1 = 2;
    pPl->Routine_2 = 0;
    pPl->Routine_3 = 0;
    EM2E_FP(pEm)->Catch_cnt = 0;
  }
}

void Em2e_mv0a_02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 11, 0, 0x3f, 0);
    pFp->Flower_flg = pFp->Em_next;
  }
  if (Joint_move(pEm, Kan, Seq, 0x40)) {
    pEm->Routine_1 = 1;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pFp->No_atck = 30;
    pFp->No_poison = 30;
    pFp->No_catch = 45;
    G.Room_enemy_flg &= ~ROOM_EM2E_CATCH;
    pEm->Be_flg &= ~(BE_NO_OMA | BE_NO_OBA);
    EM2E_FP(pEm)->Nomove_flg = 0;
  }
}

void Em2e_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2e_mv0b_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

void Em2e_mv0b_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    pEm->Neck_flg |= NECK_NO_YAW;
    SET_MOTION(pEm, 12, 0, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, 0x10040);
    EM2E_FP(pEm)->Hand_req = 8;
    EM2E_FP(pEm)->Req_att = 3;
  }
  if (Flg_ck(G.Common_flg, 95)) {
    SET_ROUTINE_2_3(pEm, 1, 0);
  }
}

void Em2e_mv0b_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Timer0 = 0x33;
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x10040)) {
        SET_MOTION(pEm, 0, 0, 127, 0);
        pEm->Routine_3 = 2;
      }
      if (pEm->Timer0) {
        pEm->Timer0--;
        pFp->Hand_req = 4;
        pFp->Req_att = 3;
      }
      break;
    case 2:
      (uchar)Joint_move(pEm, Kan, Seq, 0x20);
      if (pEm->Sce_free0) {
        pEm->Routine_1 = 1;
        SET_ROUTINE_2_3(pEm, 0, 0);
        EM2E_FP(pEm)->Stay = 0;
        pEm->Type &= 0xfff;
        pFp->No_poison = 45;
      }
      break;
  }
}

void Em2e_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!Us_flg) {
    if (Hard_flg) {
      Em2e_dm[pEm->Routine_1 - 1](pEm, Kan, Seq);
    } else {
      Em2e_dm_jp[pEm->Routine_1 - 1](pEm, Kan, Seq);
    }
  } else {
    Em2e_dm[pEm->Routine_1 - 1](pEm, Kan, Seq);
  }
  Em2e_hand_atck_ck(pEm);
  Em2e_kuchi_move(pEm);
  Rot_neck_em(pEm, pEm->Cdir_y + (EM2E_FP(pEm)->Rev_flg << 11));
  Em2e_kuchi_rot(pEm);
}

void Em2e_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!EM2E_FP(pEm)->Sick_flg) {
    EM2E_FP(pEm)->Hand_req = 6;
    EM2E_FP(pEm)->Req_att = 3;
  }
  if (pEm->Routine_1 - 1 != 0) {
    if (pEm->Damage_no % 3 != 0 || EM2E_FP(pEm)->Sick_flg) {
      Set_blood(pEm, 10, 1);
    } else {
      Set_blood(pEm, ((Rnd() & 1) << 2) + 3, 1);
    }
  }
  if (pEm->Routine_1 != 16) {
    Snd_se_enem(2, pEm);
  }
  Spd_get(pEm, Kan, Seq, 0);
  if (EM2E_FP(pEm)->Rno1_stk) {
    *(ulong *)&pEm->Routine_0 = Swap32((EM2E_FP(pEm)->Rno2_stk << 16) + (EM2E_FP(pEm)->Rno1_stk << 8) + 1 +
                                            (EM2E_FP(pEm)->Rno3_stk << 24));
  } else {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
    pEm->Neck_flg &= ~NECK_NO_YAW;
    EM2E_FP(pEm)->Hand_req = 3;
    EM2E_FP(pEm)->Req_att = 3;
  }
}

void Em2e_dm10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Rev;

  Rev = EM2E_FP(pEm)->Rev_flg;
  if (EM2E_FP(pEm)->Sick_flg) {
    Em2e_dm00(pEm, Kan, Seq);
    return;
  }
  if (!pEm->Routine_2) {
    SET_ROUTINE_2_3(pEm, 1, 0);
    G.Room_enemy_flg &= ~0x40;
    SET_MOTION(pEm, 3 + Cdir_ck(pEm, PL) + EM2E_FP(pEm)->Rev_flg * 13, 0, 0, 0);
    Spd_get(pEm, Kan, Seq, 0);
    (uchar)Joint_move(pEm, Kan, Seq, 0x400);
    *(ulong *)&pEm->Spd_base_x = Swap32(0);
    pEm->Spd_base_z = 0;
    if (!EM2E_FP(pEm)->Sick_flg) {
      EM2E_FP(pEm)->Hand_req = 6;
      EM2E_FP(pEm)->Req_att = 3;
    }
    if (pEm->Damage_no % 3 != 0 || EM2E_FP(pEm)->Sick_flg) {
      Set_blood(pEm, 10, 0);
    } else {
      Set_blood(pEm, ((Rnd() & 1) << 2) + 3, 0);
    }
    Snd_se_enem(11, pEm);
    pEm->Be_flg &= ~BE_NO_PUSH;
    return;
  }
  Spd_get(pEm, Kan, Seq, 0);
  if (Joint_move(pEm, Kan, Seq, 0x400)) {
    if (EM2E_FP(pEm)->Sick_flg) {
      SET_ROUTINE(pEm, 1, 9, 0, 0);
    } else {
      SET_ROUTINE(pEm, 1, 1, 0, 0);
    }
    pEm->Atd[0].Ofs_x = !EM2E_FP(pEm)->Rev_flg ? 800 : -800;
    return;
  }
  Add_speedXZ(pEm, 0);
}

void Em2e_dm03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!EM2E_FP(pEm)->Sick_flg) {
    EM2E_FP(pEm)->Hand_req = 6;
    EM2E_FP(pEm)->Req_att = 3;
  }
  Set_blood(pEm, Em2e_dm03_blood_parts[Rnd() & 7], 0);
  if (pEm->Routine_1 == 18) {
    Set_blood(pEm, Em2e_dm03_blood_parts[Rnd() & 7], 1);
  }
  Snd_se_enem(2, pEm);
  *(ulong *)&pEm->Routine_0 = Swap32((EM2E_FP(pEm)->Rno2_stk << 16) + (EM2E_FP(pEm)->Rno1_stk << 8) + 1 +
                                          (EM2E_FP(pEm)->Rno3_stk << 24));
}

void Em2e_dm08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    if (pEm->Damage_no % 3 != 0 || EM2E_FP(pEm)->Sick_flg) {
      Set_blood(pEm, 11, 2);
    } else {
      Set_blood(pEm, 5, 2);
    }
  }
  if (Hard_flg) {
    Em2e_dm00(pEm, Kan, Seq);
  } else {
    Em2e_dm10(pEm, Kan, Seq);
  }
}

static void Em2e_blood_rnd(ENEMY_WORK *pEm, ulong Type, ulong Num) {
  ulong i;
  ulong r;

  r = Rnd() & 7;
  for (i = 0; i < Num; i++) {
    Set_blood(pEm, Em2e_blood_parts[r + i], Type);
  }
}

void Em2e_dm09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Em2e_blood_rnd(pEm, 2, 6);
  }
  if (!Us_flg) {
    if (Hard_flg) {
      Em2e_dm00(pEm, Kan, Seq);
    } else {
      Em2e_dm10(pEm, Kan, Seq);
    }
  } else {
    Em2e_dm00(pEm, Kan, Seq);
  }
}

void Em2e_dm0a_dm10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2e_dm10(pEm, Kan, Seq);
  if (!pEm->Routine_3 || EM2E_FP(pEm)->Sick_flg) {
    pEm->Routine_3 = 1;
    EM2E_FP(pEm)->Hand_req = 0xc5;
    EM2E_FP(pEm)->Req_att = Rnd() & 3;
    Em2e_blood_rnd(pEm, 7, 2);
  }
}

void Em2e_dm0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2e_dm00(pEm, Kan, Seq);
  EM2E_FP(pEm)->Hand_req = 0xc5;
  EM2E_FP(pEm)->Req_att = Rnd() & 3;
  Em2e_blood_rnd(pEm, 7, 2);
}

void Em2e_dm0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Set_blood(pEm, Em2e_blood_parts[Rnd() & 0xf], 10);
  Set_blood(pEm, Em2e_blood_parts[Rnd() & 0xf], 10);
  EM2E_FP(pEm)->Biri_cnt = 15;
  Em2e_dm00(pEm, Kan, Seq);
}

void Em2e_dm0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2 && !EM2E_FP(pEm)->No_fire) {
    EM2E_FP(pEm)->No_fire = 60;
    Em2e_blood_rnd(pEm, 2, 6);
  }
  Em2e_dm00(pEm, Kan, Seq);
}

void Em2e_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2e_die[pEm->Routine_1 - 1](pEm, Kan, Seq);
  Rot_neck_em(pEm, pEm->Cdir_y + (EM2E_FP(pEm)->Rev_flg << 11));
  Em_dead_flg_on(pEm);
}

void Em2e_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Em2e_die00_00(pEm, Kan, Seq);
    if (pEm->Routine_1 - 1 != 0) {
      Set_blood(pEm, 10, 1);
    }
  } else {
    Em2e_die00_01(pEm, Kan, Seq);
  }
}

void Em2e_die00_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  if (EM2E_FP(pEm)->Catch_cnt) {
    pPl->Routine_1 = 2;
    pPl->Routine_2 = 0;
    pPl->Routine_3 = 0;
    EM2E_FP(pEm)->Catch_cnt = 0;
  }
  if (EM2E_FP(pEm)->Sick_flg) {
    SET_ROUTINE(pEm, 7, 0, 0, 0);
    return;
  }
  pEm->Routine_2 = 1;
  SET_MOTION(pEm, EM2E_FP(pEm)->Rev_flg * 13 + 12, 0, 0x3f, 0);
  G.Room_enemy_flg &= ~0x40;
  pEm->Neck_flg |= NECK_NO_YAW;
  pEm->Be_flg |= BE_NO_PUSH;
}

void Em2e_die00_01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Spd_get(pEm, Kan, Seq, 0);
  if (Joint_move(pEm, Kan, Seq, 0x40)) {
    SET_ROUTINE(pEm, 7, 0, 0, 0);
  }
  Add_speedXZ(pEm, 0);
  Em_seq_sound(pEm);
  if (!EM2E_FP(pEm)->Sick_flg) {
    EM2E_FP(pEm)->Hand_req = 6;
    EM2E_FP(pEm)->Req_att = 3;
  }
  if (Get_le32(pEm->pNow_seq) & 0x10000) {
    EM2E_FP(pEm)->Hand_req = 0x41;
    EM2E_FP(pEm)->Req_att = 3;
  }
}

static void Em2e_parts_fall_set(ENEMY_WORK *pEm, ulong From, ulong To) {
  ulong i;
  PARTS_W *pP_ptr;

  for (i = From; i < To; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[i];
    pP_ptr->Be_flg |= PARTS_BURST;
    pP_ptr->Be_flg &= ~PARTS_CULL;
    BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y;
    BOMB_FP(pP_ptr)->Cnt0 = 0;
    BOMB_FP(pP_ptr)->V0_z = 300;
    BOMB_FP(pP_ptr)->V0_y = -150;
    BOMB_FP(pP_ptr)->G = 10;
    BOMB_FP(pP_ptr)->Gxz = -100;
    pP_ptr->Poly_rgb = 0x104010;
  }
}

void Em2e_die04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong From;
  ulong To;
  ulong r1 = pEm->Routine_1;

  if (!pEm->Routine_2) {
    Em2e_die00_00(pEm, Kan, Seq);
    pEm->Neck_flg |= NECK_OFF;
    if (pEm->Damage_no % 3 != 0 || EM2E_FP(pEm)->Sick_flg) {
      From = 12;
      To = 14;
    } else {
      From = 6;
      To = 9;
    }
    Set_blood(pEm, From - 1, 0);
    if (pEm->Damage_no < 3 || r1 == 6 || r1 == 8) {
      Em2e_parts_fall_set(pEm, From, To);
    }
  } else {
    Em2e_die00_01(pEm, Kan, Seq);
  }
}

void Em2e_die08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Em2e_die08_00(pEm, Kan, Seq);
    EM2E_FP(pEm)->Hand_req = 0x46;
    EM2E_FP(pEm)->Req_att = (uchar)Rnd() % 3 | 0x80;
  } else {
    Em2e_die00_01(pEm, Kan, Seq);
  }
}

void Em2e_die08_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong From;
  ulong To;

  Em2e_die00_00(pEm, Kan, Seq);
  pEm->Neck_flg |= NECK_OFF;
  if (pEm->Damage_no % 3 != 0 || EM2E_FP(pEm)->Sick_flg) {
    From = 12;
    To = 14;
  } else {
    From = 6;
    To = 9;
  }
  Set_blood(pEm, From - 1, 0);
  Set_blood(pEm, From - 1, 3);
  Em2e_parts_fall_set(pEm, From, To);
}

void Em2e_die09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);

  if (!pFp->Sick_flg) {
    if (!pEm->Routine_2) {
      Em2e_blood_rnd(pEm, 3, 6);
      Em2e_blood_rnd(pEm, 3, 6);
      pEm->Be_flg &= ~BE_NO_PUSH;
      Em2e_die00_00(pEm, Kan, Seq);
      G.Room_enemy_flg &= ~0x40;
      pFp->Hand_req = 7;
      pFp->Req_att = 3;
      pFp->Die_cnt = 1;
    } else {
      Em2e_die00_01(pEm, Kan, Seq);
    }
  } else if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    pEm->Timer0 = 120;
    Em2e_blood_rnd(pEm, 3, 6);
    Em2e_blood_rnd(pEm, 3, 6);
    pFp->Hand_req = 7;
    pFp->Req_att = 3;
    pFp->Die_cnt = 1;
  } else if (!--pEm->Timer0) {
    SET_ROUTINE(pEm, 7, 0, 0, 0);
  }
  Pcolor_dec(pEm);
}

void Em2e_die0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;
  PARTS_W *pP;

  if (!pEm->Routine_2) {
    Em2e_die00_00(pEm, Kan, Seq);
    EM2E_FP(pEm)->Hand_req = 0x45;
    EM2E_FP(pEm)->Req_att = 3;
    Em2e_blood_rnd(pEm, 8, 4);
    for (i = 0; i < 26; i++) {
      pP = &pEm->pSin_parts_ptr[i];
      pP->Poly_rgb = 0x3f2f5f;
    }
  } else {
    Em2e_die00_01(pEm, Kan, Seq);
  }
}

void Em2e_die0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pFp = EM2E_FP(pEm);
  ulong i;
  PARTS_W *pP;

  if (!pEm->Routine_2) {
    Em2e_die00_00(pEm, Kan, Seq);
    Set_blood(pEm, Em2e_blood_parts[Rnd() & 0xf], 10);
    Set_blood(pEm, Em2e_blood_parts[Rnd() & 0xf], 10);
    Set_blood(pEm, Em2e_blood_parts[Rnd() & 0xf], 10);
    pEm->Neck_no = 0;
    pFp->Biri_cnt = 45;
    pFp->Hand_req = 7;
    pFp->Req_att = 3;
    for (i = 0; i < 26; i++) {
      pP = &pEm->pSin_parts_ptr[i];
      pP->Poly_rgb = 0x3f3f3f;
    }
  } else {
    Em2e_die00_01(pEm, Kan, Seq);
  }
  pFp->Die_cnt = 1;
}

static void Pcolor_dec(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong r;
  ulong g;
  ulong b;
  ulong i;

  for (i = 0; i < 26; i++) {
    pP = &pEm->pSin_parts_ptr[i];
    r = pP->Poly_rgb & 0xff;
    if (r) {
      r--;
    }
    g = pP->Poly_rgb & 0xff00;
    if (g & 0xff00) {
      g -= 0x100;
    }
    b = pP->Poly_rgb & 0xff0000;
    if (b & 0xff0000) {
      b -= 0x10000;
    }
    pP->Poly_rgb = b | g | r;
  }
}

void Em2e_die10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Em2e_die08_00(pEm, Kan, Seq);
    EM2E_FP(pEm)->Hand_req = 0x46;
    EM2E_FP(pEm)->Req_att = 3;
    if (Rnd() & 1) {
      Em2e_parts_fall_set(pEm, 14, 20);
      Set_blood(pEm, 14, 0);
    } else {
      Em2e_parts_fall_set(pEm, 20, 26);
      Set_blood(pEm, 20, 0);
    }
  } else {
    Em2e_die00_01(pEm, Kan, Seq);
  }
}

void Em2e_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Pldamege_Em12e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldamage_Em2e_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

void Em2e_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pT = pEm->pEnemy_ptr;
  long d;

  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, 0, 0, 63, 0);
    pEm->Neck_flg |= NECK_OFF;
    pEm->Timer1 = SquareRoot0((pEm->Pos_x - pT->Pos_x) * (pEm->Pos_x - pT->Pos_x) +
                              (pEm->Pos_z - pT->Pos_z) * (pEm->Pos_z - pT->Pos_z)) -
                  0x5bf;
    pEm->Timer2 = 7;
    Snd_se_stad(0x4010001, &pEm->Pos_x);
  }
  if (pEm->Timer2) {
    d = pEm->Timer2 * (pEm->Timer1 >> 3);
    pEm->Timer2--;
  } else {
    d = 0;
  }
  Em2e_hold_pos(pEm, pT, d + 0x5bf);
  if (Joint_move(pEm, Kan, Seq, 0x40)) {
    pEm->Routine_1 = 1;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

void Em2e_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pT = pEm->pEnemy_ptr;
  long d;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, 1, 0, 31, 0);
      pEm->Timer2 = 31;
      Rumble_set(20, 120, 0);
      Rumble_ramp(30, 120, 40, 20);
      break;
    case 1:
      break;
    case 2:
      if (!pEm->Routine_3) {
        pEm->Routine_3 = 1;
        pEm->Timer3 = 1;
      }
      if (!--pEm->Timer3) {
        SET_ROUTINE_2_3(pEm, 1, 0);
        Snd_se_stad(0x4020001, &pEm->Pos_x);
        Set_blood(pEm, 0, 8);
        Rumble_pulse(10, 0);
        Rumble_set(6, 250, 2);
        Rumble_set(20, 120, 8);
        Rumble_ramp(20, 120, 40, 28);
      }
      break;
  }
  if (pEm->Timer2) {
    d = pEm->Timer2 * 284 / 31;
    pEm->Timer2--;
  } else {
    d = 0;
  }
  Em2e_hold_pos(pEm, pT, d + 0x4a3);
  if (Joint_move(pEm, Kan, Seq, 0x80)) {
    pEm->Hokan_flg = 31;
  }
}

void Em2e_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, 4, 0, 31, 0);
    Spd_get(pEm, Kan, Seq, 0);
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pEm->Timer0 = 0x4a3;
    return;
  }
  Spd_get(pEm, Kan, Seq, 0);
  if (Joint_move(pEm, Kan, Seq, 0x40)) {
    SET_ROUTINE(pEm, 1, 0, 0, 0);
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    pEm->Be_flg &= ~(BE_NO_OMA | BE_NO_OBA);
  }
  Add_speedXZ(pEm, 0x800);
  pEm->Timer0 += pEm->Spd_x;
  if (pEm->Timer0 >= 0x73a) {
    pEm->Be_flg &= ~(BE_NO_OMA | BE_NO_OBA);
  }
}

void Pldie_Em12e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldie_Em2e_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

void Em2e_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, 3, 0, 63, 0);
    pEm->Neck_flg |= NECK_OFF;
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x40);
}

void Em2e_pldie01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, 0, 0, 63, 0);
      pEm->Neck_flg |= NECK_OFF;
    case 1:
      pEm->Cdir_y += 0x800;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= 0x800;
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 1, 0, 63, 0);
      }
      break;
    case 2:
      pEm->Cdir_y += 0x800;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= 0x800;
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        pEm->Routine_1 = 2;
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
      break;
  }
}

void Em2e_pldie02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Be_flg |= BE_NO_SCA;
      SET_MOTION(pEm, 2, 0, 63, 0);
    case 1:
      pEm->Cdir_y += 0x800;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= 0x800;
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      break;
    case 2:
      break;
  }
}

void Em2e_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FP(pEm)->Die_cnt = 0;
  pEm->Be_flg |= BE_NO_OMA | BE_NO_OBA;
  Em2e_kage_move(pEm);
}

void Em2e_kage_move(ENEMY_WORK *pEm) {
  KAGE_WORK *pKage = pEm->pKage_work;

  switch (EM2E_FP(pEm)->Kage_routine) {
    case 0:
      EM2E_FP(pEm)->Kage_routine = 1;
      *(ulong *)&pKage->Prim[0].r0 &= Swap32(0xff000000);
      *(ulong *)&pKage->Prim[0].r0 |= Swap32(0x3f3f6f);
      *(ulong *)&pKage->Prim[1].r0 &= Swap32(0xff000000);
      *(ulong *)&pKage->Prim[1].r0 |= Swap32(0x3f3f6f);
      pEm->Timer3 = 90;
    case 1:
      pKage->Half_x += 8;
      pKage->Half_z += 8;
      if (--pEm->Timer3 == 0) {
        EM2E_FP(pEm)->Kage_routine = 2;
      }
      break;
    case 2:
      break;
  }
}

void Em2e_kuchi_move(ENEMY_WORK *pEm) {
  Em2e_kuchi_tbl[EM2E_FP(pEm)->Flower_r0](pEm, EM2E_FP(pEm));
}

void Em2e_kuchi_stop(ENEMY_WORK *pEm, EM2E_FREE *pFp) {
}

void Em2e_kuchi_open(ENEMY_WORK *pEm, EM2E_FREE *pFp) {
  if (!pFp->Flower_r1) {
    pFp->Flower_flg = 1;
    pFp->Flower_rate += pFp->Flower_free;
    if (pFp->Flower_rate >= 0x100) {
      pFp->Flower_r1 = 1;
      pFp->Flower_rate = 0x100;
    }
  }
}

void Em2e_kuchi_close(ENEMY_WORK *pEm, EM2E_FREE *pFp) {
  if (!pFp->Flower_r1) {
    pFp->Flower_flg = 1;
    pFp->Flower_rate -= pFp->Flower_free;
    if (pFp->Flower_rate <= 0) {
      pFp->Flower_r1 = 1;
      pFp->Flower_rate = 0;
      pFp->Flower_flg = 0;
    }
  }
}

ENEMY_WORK *Em2e_target_get(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  long Pl;
  long Spl;

  pTg = PL;
  EM2E_FP(pEm)->Target_pl = 0;
  Pl = pEm->L_pl;
  Spl = pEm->L_spl & 0x3fffffff;
  if ((G.Status_flg & STAT_SUB_PLAYER) && (Pl > 6000 || Spl > 6000) && (pEm->L_spl & 0xc0000000) == 0x40000000 &&
      Pl > Spl) {
    pTg = G.pEnemy[1];
    EM2E_FP(pEm)->Target_pl = 1;
  }
  return pTg;
}

static long Em2e_bite_hit(ENEMY_WORK *pEm, ENEMY_WORK *pPl, ulong Part, long Range) {
  PARTS_W *pP = &pEm->pSin_parts_ptr[Part];
  long r;
  ulong Mode = (EM2E_FP(pEm)->Die_cnt & 0x8000) ? 1 : 0;

  if (L_pos_ckXZ((VECTOR *)&pPl->Pos_x, (VECTOR *)pP->Workm.t, Range) && !(pPl->Damage_cnt & DAMAGE_LOCK) &&
      pEm->nFloor == pPl->nFloor) {
    if (pPl->Life >= 0) {
      if (pPl == PL) {
        r = Pl_life_down(EM2E_FP(pEm)->Dmg_point, Mode);
      } else {
        r = Spl_life_down(pEm, EM2E_FP(pEm)->Dmg_point, Mode);
      }
      switch (r) {
        case 1:
          G.Room_enemy_flg |= ROOM_EM2E_PL_LAST;
        case 0:
          Em2e_pl_damage_set(pPl, EM2E_FP(pEm)->Rev_flg ^ Cdir_ck(pEm, pPl));
          break;
        case 2:
          Em2e_Pl_to_die(pPl);
          break;
      }
    }
    Snd_se_enem(1, pEm);
    return 1;
  }
  return 0;
}

long Em2e_bite_ck(ENEMY_WORK *pEm) {
  ulong i;
  B25_RANGE *p;

  p = Em2e_bite_tbl;
  for (i = 0; i < 4; i++) {
    if (Em2e_bite_hit(pEm, PL, p->Part, p->Range)) {
      return 1;
    }
    if ((G.Status_flg & STAT_SUB_PLAYER) && Em2e_bite_hit(pEm, G.pEnemy[1], p->Part, p->Range)) {
      return 1;
    }
    p++;
  }
  return 0;
}

void Em2e_pl_damage_set(ENEMY_WORK *pEm, uchar No) {
  pEm->Routine_0 = 2;
  pEm->Routine_1 = No + 2;
  pEm->Routine_2 = 0;
  pEm->Routine_3 = 0;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  Rumble_pulse(3, 0);
  Rumble_set(8, 200, 0);
}

void Em2e_Pl_to_die(ENEMY_WORK *pEm) {
  pEm->Routine_0 = 3;
  pEm->Routine_1 = 0;
  pEm->Routine_2 = 0;
  pEm->Routine_3 = 0;
}

void Em2e_kuchi_rot(ENEMY_WORK *pEm) {
  PARTS_W *pQ;
  short Dir;

  if (EM2E_FP(pEm)->Flower_flg) {
    pQ = &pEm->pSin_parts_ptr[11];
    Dir = EM2E_FP(pEm)->Flower_rate;
    pQ->Cdir_z = -Dir;
    RotMatrix((SVECTOR *)&pQ->Cdir_x, (MATRIX *)pQ->M);
    pQ++;
    pQ->Cdir_y = Dir;
    pQ->Cdir_z = Dir << 1;
    RotMatrix((SVECTOR *)&pQ->Cdir_x, (MATRIX *)pQ->M);
    pQ++;
    pQ->Cdir_y = -Dir;
    pQ->Cdir_z = Dir << 1;
    RotMatrix((SVECTOR *)&pQ->Cdir_x, (MATRIX *)pQ->M);
  }
}

long Em2e_mv07_br(ENEMY_WORK *pEm) {
  if (pEm->Life <= EM2E_FP(pEm)->Life_half && pEm->Life >= 0 && !EM2E_FP(pEm)->Flower_flg) {
    pEm->Routine_1 = 7;
    SET_ROUTINE_2_3(pEm, 0, 0);
    return 1;
  }
  return 0;
}

long Em2e_hand_atck_ck(ENEMY_WORK *pEm) {
  EM2E_FREE *pFp = EM2E_FP(pEm);
  ENEMY_WORK *pPl;
  long L;
  short Ck;
  short Ck2;
  short k;

  pPl = TARGET(pEm);
  L = TARGET_L(pEm);
  Ck = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x100);
  Ck2 = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 0x700);
  if (pPl->Life < 0) {
    return 0;
  }
  if (L > 1500) {
    pFp->Stick_cnt = 90;
    return 0;
  }
  if (pFp->Stick_cnt) {
    pFp->Stick_cnt--;
    return 0;
  }
  k = (Ck < 0) ? 1 : 2;
  if (!pFp->No_atck2[k - 1] && !(G.Room_enemy_flg & ROOM_EM2E_CATCH)) {
    pFp->Hand_req = 4;
    pFp->Req_att = k;
    pFp->No_atck2[pFp->Req_att - 1] = 15;
    return 1;
  }
  return 0;
}

static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type) {
  PARTS_W *pP_ptr;
  ENEMY_WORK *pTg;
  ENEMY_WORK *pPl;
  SVECTOR Sv;
  long dir;
  long Id;
  EM_BLOOD_TBL *tbl;

  tbl = &blood_id_tbl[type];
  pTg = pEm;
  pPl = TARGET(pEm);
  dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
  pP_ptr = &pTg->pSin_parts_ptr[parts];
  Id = tbl->Id & 0x7f;
  if (!(tbl->Id & 0x80)) {
    Sv.vx = pP_ptr->Workm.t[0];
    Sv.vy = pP_ptr->Workm.t[1];
    Sv.vz = pP_ptr->Workm.t[2];
    Esp_call(ESP_BIT(Id, tbl->Type + tbl->Dir, tbl->Zoom), dir, &GsIDMATRIX, &Sv);
  } else {
    Sv.vx = Sv.vy = Sv.vz = 0;
    Esp_call(ESP_BIT(Id, tbl->Type + tbl->Dir, tbl->Zoom), dir, &pP_ptr->Workm, &Sv);
  }
}

static long Ck_schit(ENEMY_WORK *pEm, ulong no, long r) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[no];
  return Sca_ck_hit((VECTOR *)pP_ptr->Workm.t, r, 1 << pEm->nFloor, 0x400);
}

short Em2e_goto_ck(ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir) {
  short Dir;
  short Ret;

  Dir = pEm->Cdir_y;
  pEm->Cdir_y += EM2E_FP(pEm)->Rev_flg << 11;
  Ret = Goto00_ck(pEm, Vec_x, Vec_z, Add_dir);
  pEm->Cdir_y = Dir;
  return Ret;
}

void Em2e_parts_mtx(ENEMY_WORK *pEm) {
  PARTS_W *pP = pEm->pSin_parts_ptr;

  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP[0].M, &pP[0].Workm);
  CompM(&pP[0].Workm, (MATRIX *)pP[1].M, &pP[1].Workm);
  CompM(&pP[0].Workm, (MATRIX *)pP[5].M, &pP[5].Workm);
  CompM(&pP[0].Workm, (MATRIX *)pP[9].M, &pP[9].Workm);
  CompM(&pP[9].Workm, (MATRIX *)pP[10].M, &pP[10].Workm);
  CompM(&pP[10].Workm, (MATRIX *)pP[14].M, &pP[14].Workm);
  CompM(&pP[14].Workm, (MATRIX *)pP[15].M, &pP[15].Workm);
  CompM(&pP[10].Workm, (MATRIX *)pP[20].M, &pP[20].Workm);
  CompM(&pP[20].Workm, (MATRIX *)pP[21].M, &pP[21].Workm);
}

void Em2e_hold_pos(ENEMY_WORK *pEm, ENEMY_WORK *pSrc, long Dist) {
  SVECTOR Rot;
  SVECTOR v;
  MATRIX M;
  PARTS_W *pP;

  pP = &pSrc->pSin_parts_ptr[pSrc->Neck_no];
  Rot.vx = pSrc->Cdir_x;
  Rot.vy = (pSrc->Cdir_y + pP->Cdir_y + NECK_FP(pP)->N_rot_y + (EM2E_FP(pSrc)->Rev_flg << 11)) & 0xfff;
  Rot.vz = pSrc->Cdir_z;
  RotMatrix(&Rot, &M);
  v.vx = Dist;
  v.vy = v.vz = 0;
  ApplyMatrixSV(&M, &v, &Rot);
  pEm->Pos_x = pSrc->Pos_x + Rot.vx;
  pEm->Pos_z = pSrc->Pos_z + Rot.vz;
}

short Em2e_part_goto_ck(ENEMY_WORK *pEm, ulong Part, short Add_dir, long *pL) {
  ENEMY_WORK *pPl = PL;
  long x = pEm->Pos_x;
  long z = pEm->Pos_z;
  long Dir = pEm->Cdir_y;
  PARTS_W *pP = &pEm->pSin_parts_ptr[Part];

  pEm->Pos_x = pP->Workm.t[0];
  pEm->Pos_z = pP->Workm.t[2];
  if (Part >= 9) {
    pP = &pEm->pSin_parts_ptr[pEm->Neck_no];
    pEm->Cdir_y += NECK_FP(pP)->N_rot_y;
  }
  *pL = SquareRoot0((pEm->Pos_x - pPl->Pos_x) * (pEm->Pos_x - pPl->Pos_x) +
                    (pEm->Pos_z - pPl->Pos_z) * (pEm->Pos_z - pPl->Pos_z));
  Add_dir = Em2e_goto_ck(pEm, pPl->Pos_x, pPl->Pos_z, Add_dir);
  pEm->Pos_x = x;
  pEm->Pos_z = z;
  pEm->Cdir_y = Dir;
  return Add_dir;
}

void Em2e_oba_ck(ENEMY_WORK *pEm) {
  ENEMY_WORK *pEm2;
  ENEMY_WORK **ppEm;

  Oba_set_ofs(pEm, (VECTOR *)&pEm->Pos_x);
  pEm->At_em_no = 0xff;
  for (ppEm = &G.pEnemy[2]; ppEm != G.ppEnemy_end; ppEm++) {
    pEm2 = *ppEm;
    if (pEm != pEm2 && (pEm2->Be_flg & BE_ACTIVE)) {
      Oba_ck_hit(pEm2, pEm);
    }
  }
}

ushort Em2e_life_jp[16] = {0x61, 0x77, 0x61, 0x5a, 0x61, 0x5a, 0x77, 0x61,
                           0x5a, 0x5a, 0x59, 0x77, 0x45, 0x5a, 0x59, 0x77};
ushort Em2e_life_easy_jp[16] = {0x59, 0x45, 0x59, 0x4f, 0x63, 0x45, 0x4f, 0x3b,
                           0x45, 0x3b, 0x3b, 0x45, 0x3b, 0x3b, 0x3b, 0x45};
ushort Em2e_life[16] = {107, 100, 107, 129, 107, 100, 129, 100, 129, 100, 99, 129, 79, 100, 99, 129};
ushort Em2e_life_easy[16] = {99, 79, 99, 89, 109, 79, 89, 109, 109, 69, 109, 79, 69, 69, 69, 79};
B25_RANGE Em2e_bite_tbl[4] = {{21, 1000}, {23, 800}, {15, 1000}, {17, 800}};
B25_SET Em2e_hand_set_tbl[8] = {{14, 2, 0, 0x00C8, 0x0000}, {15, 2, 0, 0x0000, 0x0000}, {20, 1, 0, 0x012C, 0x0000},
                                {21, 1, 0, 0x0000, 0x0000}, {1, 2, 0, 0x0000, 0x0000},  {5, 1, 0, 0x0000, 0x0000},
                                {9, 2, 0, 0xFFF6, 0xFF9C},  {10, 1, 0, 0xFFEC, 0x0096}};
uchar Em2e_hand_sel_tbl[16] = {2, 3, 5, 6, 0, 1, 4, 7, 0, 3, 6, 7, 1, 2, 6, 7};
uchar Em2e_blood_parts[16] = {0, 1, 9, 14, 5, 10, 20, 17, 2, 21, 10, 0, 7, 15, 3, 9};
B25_FUNC Em2e_routine_0[8] = {Em2e_Init, Em2e_Move, Em2e_Damage, Em2e_Die, Em2e_Scenario, 0, 0, Em2e_Dead};
uchar Em2e_type_set[8] = {0, 1, 0, 1, 8, 8, 9, 11};
B25_FUNC Em2e_mv[12] = {Em2e_mv00, Em2e_mv01, Em2e_mv02, Em2e_mv03, Em2e_mv04, Em2e_mv05,
                        Em2e_mv06, Em2e_mv07, Em2e_mv08, Em2e_mv09, Em2e_mv0a, Em2e_mv0b};
uchar Em2e_no_atck_tbl[8] = {15, 30, 60, 45, 15, 30, 60, 45};
B25_FUNC Em2e_mv04_tbl[3] = {Em2e_mv04_00, Em2e_mv04_01, Em2e_mv04_02};
B25_FUNC Em2e_mv05_tbl[4] = {Em2e_mv05_00, Em2e_mv05_01, Em2e_mv05_02, Em2e_mv05_03};
uchar Em2e_no_poison_tbl[8] = {30, 15, 0, 15, 15, 0, 15, 30};
B25_FUNC Em2e_mv06_tbl[3] = {Em2e_mv06_00, Em2e_mv06_01, Em2e_mv06_02};
B25_FUNC Em2e_mv08_tbl[3] = {Em2e_mv08_00, Em2e_mv08_01, Em2e_mv08_02};
B25_FUNC Em2e_mv0a_tbl[3] = {Em2e_mv0a_00, Em2e_mv0a_01, Em2e_mv0a_02};
B25_FUNC Em2e_mv0b_tbl[2] = {Em2e_mv0b_00, Em2e_mv0b_01};
B25_FUNC Em2e_dm_jp[19] = {Em2e_dm00, Em2e_dm00, Em2e_dm00, Em2e_dm03, Em2e_dm10, Em2e_dm10, Em2e_dm10,
                             Em2e_dm10, Em2e_dm08, Em2e_dm09, Em2e_dm0a_dm10, Em2e_dm00, Em2e_dm00, Em2e_dm0d,
                             Em2e_dm03, Em2e_dm0f, Em2e_dm10, Em2e_dm03, Em2e_dm10};
B25_FUNC Em2e_dm[19] = {Em2e_dm00, Em2e_dm00, Em2e_dm00, Em2e_dm03, Em2e_dm00, Em2e_dm00, Em2e_dm00,
                        Em2e_dm00, Em2e_dm08, Em2e_dm09, Em2e_dm0a, Em2e_dm00, Em2e_dm00, Em2e_dm0d,
                        Em2e_dm03, Em2e_dm0f, Em2e_dm10, Em2e_dm03, Em2e_dm10};
uchar Em2e_dm03_blood_parts[8] = {11, 10, 14, 20, 0, 1, 5, 21};
B25_FUNC Em2e_die[19] = {Em2e_die00, Em2e_die00, Em2e_die00, Em2e_die00, Em2e_die04, Em2e_die04, Em2e_die04,
                         Em2e_die04, Em2e_die08, Em2e_die09, Em2e_die0a, Em2e_die00, Em2e_die00, Em2e_die0d,
                         Em2e_die00, Em2e_die09, Em2e_die10, Em2e_die00, Em2e_die10};
B25_FUNC Pldamage_Em2e_tbl[3] = {Em2e_pldm00, Em2e_pldm01, Em2e_pldm02};
B25_FUNC Pldie_Em2e_tbl[3] = {Em2e_pldie00, Em2e_pldie01, Em2e_pldie02};
B25_FFUNC Em2e_kuchi_tbl[3] = {Em2e_kuchi_stop, Em2e_kuchi_open, Em2e_kuchi_close};
static EM_BLOOD_TBL blood_id_tbl[12] = {
  {0x00, 0x01, 0x0010, 0x1800}, {0x00, 0x01, 0x0010, 0x1000}, {0x85, 0x04, 0x0000, 0x1000},
  {0x85, 0x01, 0x0000, 0x1000}, {0x00, 0x05, 0x0018, 0x1000}, {0x00, 0x05, 0x0000, 0x0800},
  {0x00, 0x05, 0x0018, 0x1800}, {0x84, 0x07, 0x0008, 0x0C00}, {0x84, 0x07, 0x0008, 0x1400},
  {0x86, 0x00, 0x0000, 0x1000}, {0x84, 0x0C, 0x0000, 0x1800}, {0},
};
