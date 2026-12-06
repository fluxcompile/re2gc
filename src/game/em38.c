#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "joint.h"
#include "oba.h"
#include "sca.h"
#include "sound.h"

/* Em38 (enemy 0x38): turns towards the player; one player-damage reaction, no attacks of its own. */

static void Em38_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_mv00_br(ENEMY_WORK *pEm);
static void Em38_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_mv01_br(ENEMY_WORK *pEm);
static void Em38_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldamege_Em138(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em38_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldie_Em138(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

static void (*Em38_routine_0[8])() = {
  Em38_Init, Em38_Move, Em38_Damage, Em38_Die, Em38_Scenario, 0, 0, Em38_Dead,
};

static void (*Em38_Move_type[2])() = {Em38_Move_type00, Em38_Move_type01};

static void (*Em38_mv_br_type00[2])() = {Em38_mv00_br, Em38_mv01_br};

static void (*Em38_mv_type00[2])() = {Em38_mv00, Em38_mv01};

static void (*Em38_mv_br_type01[1])() = {0};

static void (*Em38_mv_type01[1])() = {0};

#define EM38_DM_ROW {Em38_dm01, Em38_dm01, 0, Em38_dm01, Em38_dm01, 0, Em38_dm01, Em38_dm01, 0}
#define EM38_DIE_ROW {Em38_die00, Em38_die00, 0, Em38_die00, Em38_die00, 0, Em38_die00, Em38_die00, 0}

static void (*Em38_dm[17][9])() = {
  EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW,
  EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW,
  EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW, EM38_DM_ROW,
};

static void (*Em38_die[17][9])() = {
  EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW,
  EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW,
  EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW, EM38_DIE_ROW,
};

static void (*Em38_sce[1])() = {0};

static void (*Pldamage_Em38_tbl[2])() = {Em38_pldm00, Em38_pldm00};

static void (*Pldie_Em38_tbl[1])() = {0};

void Em138(ENEMY_WORK *pEm) {
  Root_ck(pEm, (VECTOR *)&PL->Pos_x, 0, 0);
  if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  (*Em38_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  Oba_ck_em(pEm);
  Sca_ck_em(pEm, 0x400);
}

static void Em38_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  pEm->Life = 200;
  pEm->D_life_u = -126;
  pEm->D_life_c = -126;
  pEm->D_life_d = -126;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -1500;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 800;
  pEm->Atd[0].At_h = 1500;
  pEm->Atd[0].At_d = 800;
  pEm->Atd[0].W = 800;
  pEm->Atd[0].D = 800;
  pEm->Eff_at_r = 800;
  pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x2bc0320, 0, (VECTOR *)pEm->pSin_parts_ptr->Workm.t);
  G.pPldamage_Em[pEm->Id - 16] = (void *)Pldamege_Em138;
  G.pPldie_Em[pEm->Id - 16] = (void *)Pldie_Em138;
  pEm->Be_flg |= BE_NO_PUSH;
}

static void Em38_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em38_Move_type[pEm->Type & 0x3f])(pEm, Kan, Seq);
}

static void Em38_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em38_mv_br_type00[pEm->Routine_1])(pEm);
  (*Em38_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em38_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em38_mv_br_type01[pEm->Routine_1])(pEm);
  (*Em38_mv_type01[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em38_mv00_br(ENEMY_WORK *pEm) {
  long L;
  short Ck0;
  short Ck1;

  L = pEm->L_pl;
  Ck0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  Ck1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x320);
  pEm->Routine_1 = 1;
}

static void Em38_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 7, 0);
    pEm->Routine_2 = 1;
    pEm->Neck_flg &= ~NECK_NO_YAW;
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x200);
    break;
  }
}

static void Em38_mv01_br(ENEMY_WORK *pEm) {
  long L;
  short Ck0;
  short Ck1;
  short Ck2;

  L = pEm->L_pl;
  Ck0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x5f4);
  Ck1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x338);
  Ck2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
}

static void Em38_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Em38_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em38_dm[pEm->Routine_1 - 1][pEm->Damage_no](pEm, Kan, Seq);
}

static void Em38_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Em38_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em38_die[pEm->Routine_1 - 1][pEm->Damage_no](pEm, Kan, Seq);
}

static void Em38_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Em38_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em38_sce[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em38_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Pldamege_Em138(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldamage_Em38_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em38_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    *(ulong *)&pEm->Move_no = Swap32(pEm->Routine_1 + 0x30000);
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
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
      SET_ROUTINE(pEm, 1, 0, 0, 0);
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Neck_flg = 0;
      G.Status_flg &= ~STAT_STATUS_LOCK;
    }
    Add_speedXZ(pEm, 0);
    break;
  }
}

static void Pldie_Em138(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldie_Em38_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}
