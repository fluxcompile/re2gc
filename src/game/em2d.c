#include "enemy.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"
#include "main.h"
#include "oba.h"
#include "pad.h"
#include "sca.h"
#include "sound.h"

/* Em2d: the hands that reach out of the wall and grab the player. */

typedef struct EM2D_FREE {
  short Dir_y;             /* 0x00 */
  short pad2;              /* 0x02 */
  long Pos_x;              /* 0x04 */
  long Pos_z;              /* 0x08 */
  short Se_first;          /* 0x0C */
} EM2D_FREE;

#define EM2D_FP(pEm) ((EM2D_FREE *)&(pEm)->Free)

static void Em2d_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv00_br(ENEMY_WORK *pEm);
static void Em2d_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv01_br(ENEMY_WORK *pEm);
static void Em2d_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv02_br(void);
static void Em2d_mv02(void);
static void Em2d_mv03_br(ENEMY_WORK *pEm);
static void Em2d_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv04_br(void);
static void Em2d_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv05_br(void);
static void Em2d_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv06_br(void);
static void Em2d_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_mv07_br(void);
static void Em2d_mv07(void);
static void Em2d_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_Dead(void);
static void Hand_display(ENEMY_WORK *pEm, uchar L_r, uchar On_off);
static void Pldamege_Em12d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2d_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

static uchar P_hand[2][7] = {
  {1, 2, 3, 4, 5, 6, 7},
  {8, 9, 10, 11, 12, 13, 14},
};

static void (*Em2d_routine_0[8])() = {
  Em2d_Init, Em2d_Move, Em2d_Damage, Em2d_Die, Em2d_Scenario, 0, 0, Em2d_Dead,
};

static void (*Em2d_Move_type[2])() = {
  Em2d_Move_type00, Em2d_Move_type01,
};

static void (*Em2d_mv_br_type00[8])() = {
  Em2d_mv00_br, Em2d_mv01_br, Em2d_mv02_br, Em2d_mv03_br, Em2d_mv04_br, Em2d_mv05_br, Em2d_mv06_br,
  Em2d_mv07_br,
};

static void (*Em2d_mv_type00[8])() = {
  Em2d_mv00, Em2d_mv01, Em2d_mv02, Em2d_mv03, Em2d_mv04, Em2d_mv05, Em2d_mv06, Em2d_mv07,
};

static void (*Em2d_mv_br_type01[8])() = {
  Em2d_mv00_br, Em2d_mv01_br, Em2d_mv02_br, Em2d_mv03_br, Em2d_mv04_br, Em2d_mv05_br, Em2d_mv06_br,
  Em2d_mv07_br,
};

static void (*Em2d_mv_type01[8])() = {
  Em2d_mv00, Em2d_mv01, Em2d_mv02, Em2d_mv03, Em2d_mv04, Em2d_mv05, Em2d_mv06, Em2d_mv07,
};

static void (*Em2d_dm[9])() = {
  Em2d_dm00, Em2d_dm00, 0, Em2d_dm00, Em2d_dm00, 0, Em2d_dm00, Em2d_dm00, 0,
};

static void (*Em2d_die[9])() = {
  Em2d_die00, Em2d_die00, 0, Em2d_die00, Em2d_die00, 0, Em2d_die00, Em2d_die00, 0,
};

static void (*Em2d_sce[1])() = {
  0,
};

static void (*Pldamage_Em2d_tbl[5])() = {
  Em2d_pldm00, Em2d_pldm00, Em2d_pldm00, Em2d_pldm00, 0,
};

static uchar Se_call;

void Em12d(ENEMY_WORK *pEm) {
  Root_ck(pEm, (VECTOR *)&PL->Pos_x, 0, 0);
  if (!(G.Stop_flg & STOP_ENEMY)) {
    if (G.Room_enemy_flg && (pEm->Type & 0x10)) {
      G.Room_enemy_flg--;
    }
    if (Se_call && (pEm->Type & 0x10)) {
      Se_call--;
    }
    (*Em2d_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    Oba_ck_em(pEm);
  }
}

static void Em2d_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  uchar i;
  GLOBAL *pG;

  pG = &G;
  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  pEm->Spd_x = 0;
  pEm->Spd_z = 0;
  pEm->Spd_y = 0;
  pG->pPldamage_Em[0x1d] = (void (*)(ENEMY_WORK *, ulong *, ulong *))Pldamege_Em12d;
  pEm->Timer0 = Rnd() & 0xf;
  EM2D_FP(pEm)->Dir_y = pEm->Cdir_y;
  EM2D_FP(pEm)->Pos_x = pEm->Pos_x;
  EM2D_FP(pEm)->Pos_z = pEm->Pos_z;
  EM2D_FP(pEm)->Se_first = 0;
  pEm->Life = 250;
  pEm->D_life_u = -126;
  pEm->D_life_c = -126;
  pEm->D_life_d = -126;
  if (pEm->Type & 1) {
    pP_ptr = &pEm->pSin_parts_ptr[P_hand[1][0]];
    pEm->Neck_flg = 0;
    pEm->Neck_no = P_hand[1][0];
    NECK_FP(pP_ptr)->N_rot_y = 0;
    NECK_FP(pP_ptr)->N_rot_z = 0;
    NECK_FP(pP_ptr)->Add_dir_y = 96;
    NECK_FP(pP_ptr)->Add_dir_z = 96;
    NECK_FP(pP_ptr)->L_rot_y = 512;
    NECK_FP(pP_ptr)->L_rot_z = 312;
    i = 7;
    do {
      pP_ptr = &pEm->pSin_parts_ptr[P_hand[0][i - 1]];
      pP_ptr->Be_flg = 0;
    } while (--i);
    Hand_display(pEm, 1, 0);
  } else {
    pP_ptr = &pEm->pSin_parts_ptr[P_hand[0][0]];
    pEm->Neck_flg = 0;
    pEm->Neck_no = P_hand[0][0];
    NECK_FP(pP_ptr)->N_rot_y = 0;
    NECK_FP(pP_ptr)->N_rot_z = 0;
    NECK_FP(pP_ptr)->Add_dir_y = 96;
    NECK_FP(pP_ptr)->Add_dir_z = 96;
    NECK_FP(pP_ptr)->L_rot_y = 512;
    NECK_FP(pP_ptr)->L_rot_z = 312;
    i = 7;
    do {
      pP_ptr = &pEm->pSin_parts_ptr[P_hand[1][i - 1]];
      pP_ptr->Be_flg = 0;
    } while (--i);
    Hand_display(pEm, 0, 0);
  }
  G.Room_enemy_flg = 0;
  Se_call = 0;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = 0;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 800;
  pEm->Atd[0].At_h = 500;
  pEm->Atd[0].At_d = 800;
  pEm->Atd[0].W = 800;
  pEm->Atd[0].D = 800;
  pEm->Eff_at_r = 800;
  pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
  SET_MOTION(pEm, 0, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  pEm->Be_flg |= BE_GRAB | BE_NO_SHADOW | BE_NO_PUSH;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x2bc0258, 0, (VECTOR *)pEm->pSin_parts_ptr->Workm.t);
}

static void Em2d_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_Move_type[pEm->Type & 1])(pEm, Kan, Seq);
}

static void Em2d_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_mv_br_type00[pEm->Routine_1])(pEm);
  (*Em2d_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em2d_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_mv_br_type01[pEm->Routine_1])(pEm);
  (*Em2d_mv_type01[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em2d_mv00_br(ENEMY_WORK *pEm) {
  short Dir0;
  short Dir1;
  ulong LL;

  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x2f8);
  if (LL < 2500 && !Dir0 && pEm->Routine_2 >= 2) {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
    Hand_display(pEm, pEm->Type & 1, 1);
    pEm->Damage_cnt = 0;
    pEm->Pos_x = EM2D_FP(pEm)->Pos_x;
    pEm->Pos_z = EM2D_FP(pEm)->Pos_z;
    if (EM2D_FP(pEm)->Se_first == 1) {
      if (!Se_call) {
        Snd_se_enem(4, pEm);
        Se_call = 60;
      }
    } else {
      EM2D_FP(pEm)->Se_first = 1;
    }
    return;
  } else if (LL < 3000 && !Dir1 && pEm->Routine_2 == 2) {
    pEm->Routine_2 = 3;
    Hand_display(pEm, pEm->Type & 1, 1);
    pEm->Damage_cnt = 0;
    if (EM2D_FP(pEm)->Se_first == 1) {
      if (!Se_call) {
        Snd_se_enem(4, pEm);
        Se_call = 60;
      }
    } else {
      EM2D_FP(pEm)->Se_first = 1;
    }
    return;
  }
}

static void Em2d_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 15, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Routine_2 = 1;
      pEm->Cdir_y = EM2D_FP(pEm)->Dir_y;
      pEm->Pos_x = EM2D_FP(pEm)->Pos_x;
      pEm->Pos_z = EM2D_FP(pEm)->Pos_z;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Spd_x = 400;
      pEm->Spd_z = 0;
      pEm->Spd_y = 0;
      Add_speedXZ(pEm, 0x800);
    case 1:
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      break;
    case 3:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Pos_x = EM2D_FP(pEm)->Pos_x;
        pEm->Pos_z = EM2D_FP(pEm)->Pos_z;
      } else if (pEm->Move_cnt < 11) {
        pEm->Spd_x = 50;
        pEm->Spd_z = 0;
        pEm->Spd_y = 0;
        Add_speedXZ(pEm, 0);
      }
      break;
  }
}

static void Em2d_mv01_br(ENEMY_WORK *pEm) {
  short Ck;
  PARTS_W *pPt;

  pPt = &pEm->pSin_parts_ptr[P_hand[pEm->Type & 1][2]];
  Ck = L_pos_ckXZ((VECTOR *)&PL->Pos_x, (VECTOR *)pPt->Workm.t, 900);
  if (Ck) {
    SET_ROUTINE(pEm, 1, 3, 0, 0);
  }
}

static void Em2d_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, (Rnd() & 1) + 1, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() & 0x1f) + 60;
      if (Rnd() & 1) {
        if (Rnd() & 1) {
          Snd_se_enem(0, pEm);
        } else {
          Snd_se_enem(1, pEm);
        }
      }
    case 1:
      pEm->Cdir_y += Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x20);
      if (pEm->Cdir_y > EM2D_FP(pEm)->Dir_y + 0x180) {
        pEm->Cdir_y = EM2D_FP(pEm)->Dir_y + 0x180;
      }
      if (pEm->Cdir_y < EM2D_FP(pEm)->Dir_y - 0x180) {
        pEm->Cdir_y = EM2D_FP(pEm)->Dir_y - 0x180;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, 1, 5, 0, 0);
      }
      break;
  }
}

static void Em2d_mv02_br(void) {
}

static void Em2d_mv02(void) {
}

static void Em2d_mv03_br(ENEMY_WORK *pEm) {
  short Ck;
  PARTS_W *pPt;

  pPt = &pEm->pSin_parts_ptr[P_hand[pEm->Type & 1][2]];
  Ck = L_pos_ckXZ((VECTOR *)&PL->Pos_x, (VECTOR *)pPt->Workm.t, 600);
  if (Ck && pEm->Move_cnt > 4 && !G.Room_enemy_flg) {
    if (!(PL->Damage_cnt & DAMAGE_LOCK)) {
      SET_ROUTINE(pEm, 1, 4, 0, 0);
      PL->Damage_cnt |= DAMAGE_LOCK;
    } else {
      SET_ROUTINE(pEm, 1, 6, 0, 0);
    }
  }
}

static void Em2d_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 3, 0, 15, 0);
      pEm->Routine_2 = 1;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x30);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_ROUTINE(pEm, 1, 5, 0, 0);
      break;
  }
}

static void Em2d_mv04_br(void) {
}

static void Em2d_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pPt;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 15, 0);
      pEm->Routine_2 = 1;
      pPt = &pEm->pSin_parts_ptr[P_hand[pEm->Type & 1][2]];
      PL->Pos_x = pPt->Workm.t[0];
      PL->Pos_z = pPt->Workm.t[2];
      PL->pEnemy_ptr = pEm;
      SET_ROUTINE(PL, 5, 0, 0, 0);
      PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      Rumble_pulse(4, 0);
      Rumble_set(4, 0xfa, 0);
      Rumble_ramp(100, 50, 150, 0);
      pEm->Timer1 = 150;
      if (PL->Life > 100) {
        pEm->Timer1 = 150;
      }
      break;
    case 1:
      if (!pEm->Move_cnt) {
        Rumble_pulse(2, 0);
        Rumble_set(1, 0xb4, 0);
        Rumble_set(2, 0xfa, 1);
        if (Rnd() & 1) {
          Snd_se_enem(5, pEm);
        } else {
          Snd_se_enem(7, pEm);
        }
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Timer1 = pEm->Timer1 - (Gacha_ch() * 2 + 1);
      if (pEm->Timer1 < 0) {
        pEm->Routine_2 = 2;
        PL->Routine_2 = 2;
      }
      break;
    case 2:
      G.Room_enemy_flg = 120;
      SET_ROUTINE(pEm, 1, 5, 0, 0);
      break;
  }
}

static void Em2d_mv05_br(void) {
}

static void Em2d_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Snd_se_enem(6, pEm);
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Timer0 = (Rnd() & 0x1f) + 30;
        Hand_display(pEm, pEm->Type & 1, 0);
        SET_ROUTINE(pEm, 1, 7, 0, 0);
        pEm->Life = -1;
        pEm->Damage_cnt |= DAMAGE_LOCK;
      }
      pEm->Spd_x = 30;
      pEm->Spd_z = 0;
      pEm->Spd_y = 0;
      Add_speedXZ(pEm, 0x800);
      break;
  }
}

static void Em2d_mv06_br(void) {
}

static void Em2d_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 15, 0);
      pEm->Routine_2 = 1;
      break;
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      if (!(PL->Damage_cnt & DAMAGE_LOCK)) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      break;
  }
}

static void Em2d_mv07_br(void) {
}

static void Em2d_mv07(void) {
}

static void Em2d_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_dm[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em2d_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong L;

  L = pEm->L_pl;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  SET_ROUTINE(pEm, 1, 5, 0, 0);
  if (Rnd() & 1) {
    Snd_se_enem(2, pEm);
  } else {
    Snd_se_enem(3, pEm);
  }
}

static void Em2d_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_die[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em2d_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pPt;
  SVECTOR Sv;

  pPt = &pEm->pSin_parts_ptr[P_hand[pEm->Type & 1][0]];
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  if (Blood_clut) {
    Esp_call(ESP_BIT(ESP_BLOOD, 0x12, 0x1000), (short)pEm->Cdir_y, &pPt->Workm, &Sv);
  } else {
    Esp_call(ESP_BIT(ESP_BLOOD, 0x2, 0x1000), (short)pEm->Cdir_y, &pPt->Workm, &Sv);
  }
  pEm->Life = 250;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  SET_ROUTINE(pEm, 1, 5, 0, 0);
  if (Rnd() & 1) {
    Snd_se_enem(2, pEm);
  } else {
    Snd_se_enem(3, pEm);
  }
}

static void Em2d_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em2d_sce[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em2d_Dead(void) {
}

static void Hand_display(ENEMY_WORK *pEm, uchar L_r, uchar On_off) {
  PARTS_W *pP_ptr;
  uchar i;

  i = 7;
  do {
    pP_ptr = &pEm->pSin_parts_ptr[P_hand[L_r][i - 1]];
    if (On_off) {
      pP_ptr->Be_flg |= PARTS_ON;
    } else {
      pP_ptr->Be_flg &= ~PARTS_ON;
    }
  } while (--i);
  if (On_off) {
    pEm->Be_flg &= ~BE_NO_OBA;
  } else {
    pEm->Be_flg |= BE_NO_OBA;
  }
}

static void Pldamege_Em12d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldamage_Em2d_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em2d_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pAi;
  uchar Cdir_ck_flg;

  pAi = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 15, 0);
      pEm->Routine_2 = 1;
      Snd_se_stad(((Rnd() & 1) + 1) << 16 | 0x4000000 | 1, &pEm->Pos_x);
      Cdir_ck_flg = Cdir_ck(pEm, pAi);
      Goto00(pEm, pAi->Pos_x, pAi->Pos_z, 0x800);
      if (Cdir_ck_flg) {
        pEm->Cdir_y += 0x800;
      }
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      SET_MOTION(pEm, 1, 0, 7, 0);
      pEm->Routine_2 = 3;
    case 3:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 4:
      SET_ROUTINE(pEm, 1, 0, 0, 0);
      PL->Damage_cnt &= ~DAMAGE_LOCK;
      break;
  }
}
