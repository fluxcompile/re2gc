#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "gc_misc.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "oba.h"
#include "pad.h"
#include "sound.h"
#include "sub.h"

/* Em37: the tentacles of the G (stage 5) boss. Em36 is the body; the tentacles sit in
   G.pEnemy[3..6], each with a hitbox work (Type 8) at G.pEnemy[7..10]. */

typedef struct EM37_FREE {
  uchar No;              /* 0x00 */
  uchar Nemoto_no;       /* 0x01 */
  short Pos_x;           /* 0x02 */
  short Size_x;          /* 0x04 */
  short Px;              /* 0x06 */
  short etc_flg;         /* 0x08 */
  uchar Q_timer;         /* 0x0A */
  uchar Ex_rtn;          /* 0x0B */
  short Ex_timer;        /* 0x0C */

} EM37_FREE;

#define EM37_FP(pEm) ((EM37_FREE *)&(pEm)->Free)

static void Em37_after(ENEMY_WORK *pEm);
static void Em37_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv00_br(ENEMY_WORK *pEm);
static void Em37_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv01_br(ENEMY_WORK *pEm);
static void Em37_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv02_br(ENEMY_WORK *pEm);
static void Em37_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv03_br(ENEMY_WORK *pEm);
static void Em37_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv04_br(ENEMY_WORK *pEm);
static void Em37_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv05_br(ENEMY_WORK *pEm);
static void Em37_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv06_br(ENEMY_WORK *pEm);
static void Em37_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv07_br(ENEMY_WORK *pEm);
static void Em37_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv08_br(ENEMY_WORK *pEm);
static void Em37_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv09_br(ENEMY_WORK *pEm);
static void Em37_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv0a_br(ENEMY_WORK *pEm);
static void Em37_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv0b_br(ENEMY_WORK *pEm);
static void Em37_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv0c_br(ENEMY_WORK *pEm);
static void Em37_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv0d_br(void);
static void Em37_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv0e_br(void);
static void Em37_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_mv0f_br(void);
static void Em37_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldamege_Em137(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_pldm03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldie_Em137(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em37_trans(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em37_move(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static ulong G5s_Jh_init(ENEMY_WORK *pEm, ulong Mem_top);
static void G5s_Jh_move(ENEMY_WORK *pEm);
static void Goto00_x(ENEMY_WORK *pEm, long Vec_y, long Vec_z, short Add_dir);
static void Em37_ob_at(ENEMY_WORK *pEm);
static void Em37_ob_at1(ENEMY_WORK *pEm);
static ENEMY_WORK *EM37_Set_enemy_work(ulong Id, ENEMY_WORK *pMoto);
static void Em37_hari_quake(ENEMY_WORK *pEm);

static SVECTOR Em37_pos_xyz[4] = {
  {965, -2243, -1933, 0},
  {1615, -706, -2440, 0},
  {1409, -683, 2495, 2048},
  {957, -2426, 1958, 2048},
};

static void (*Em37_routine_0[8])() = {
  Em37_Init, Em37_Move, Em37_Damage, Em37_Die, Em37_Scenario, 0, 0, Em37_Dead,
};

static void (*Em37_Move_type[2])() = {
  Em37_Move_type00, Em37_Move_type00,
};

static void (*Em37_mv_br_type00[16])() = {
  Em37_mv00_br, Em37_mv01_br, Em37_mv02_br, Em37_mv03_br, Em37_mv04_br, Em37_mv05_br, Em37_mv06_br,
  Em37_mv07_br, Em37_mv08_br, Em37_mv09_br, Em37_mv0a_br, Em37_mv0b_br, Em37_mv0c_br,
  Em37_mv0d_br, Em37_mv0e_br, Em37_mv0f_br,
};

static void (*Em37_mv_type00[16])() = {
  Em37_mv00, Em37_mv01, Em37_mv02, Em37_mv03, Em37_mv04, Em37_mv05, Em37_mv06, Em37_mv07,
  Em37_mv08, Em37_mv09, Em37_mv0a, Em37_mv0b, Em37_mv0c, Em37_mv0d, Em37_mv0e,
  Em37_mv0f,
};

void Em137(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  PARTS_W *pS;
  SVECTOR Sv;
  GLOBAL *pG;

  pG = &G;
  if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  if (pEm->Type == 8) {
    Em37_ob_at1(pEm);
    pEm->Be_flg &= ~BE_ACTIVE;
    return;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (pEm->Routine_0) {
    switch (EM37_FP(pEm)->Nemoto_no) {
    case 0:
      pP_ptr = &pG->pEnemy[2]->pSin_parts_ptr[2];
      Sv = Em37_pos_xyz[EM37_FP(pEm)->No];
      ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Sv);
      pEm->Pos_x = pP_ptr->Workm.t[0] + Sv.vx;
      pEm->Pos_y = pP_ptr->Workm.t[1] + Sv.vy;
      pEm->Pos_z = pP_ptr->Workm.t[2] + Sv.vz;
      break;
    case 1:
      break;
    case 2:
      pP_ptr = &pG->pEnemy[2]->pSin_parts_ptr[2];
      Sv = Em37_pos_xyz[EM37_FP(pEm)->No];
      Sv.vz /= 2;
      Sv.vy /= 2;
      Sv.vy -= 0x514;
      if (EM37_FP(pEm)->No == 1 || EM37_FP(pEm)->No == 2) {
        Sv.vy -= 0xc8;
      }
      ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Sv);
      pEm->Pos_x = pP_ptr->Workm.t[0] + Sv.vx;
      pEm->Pos_y = pP_ptr->Workm.t[1] + Sv.vy;
      pEm->Pos_z = pP_ptr->Workm.t[2] + Sv.vz;
      break;
    }
  }
  Em37_routine_0[pEm->Routine_0](pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  Em37_hari_quake(pEm);
  if (!(EM37_FP(pEm)->etc_flg & 1)) {
    pS = pEm->pSin_parts_ptr;
    pS[1].Size_x = pS[0].Size_x;
    pS[2].Size_x = pS[0].Size_x;
    pS[3].Size_x = pS[0].Size_x;
  }
  Em_seq_sound(pEm);
  Em37_ob_at(pEm);
  G.pEnemy[EM37_FP(pEm)->No + 7]->Be_flg |= BE_ACTIVE;
  G.pEnemy[EM37_FP(pEm)->No + 7]->Be_flg &= ~BE_OBA_SOFT;
  if (pEm->Be_flg & BE_OBA_SOFT) {
    G.pEnemy[EM37_FP(pEm)->No + 7]->Be_flg |= BE_OBA_SOFT;
  }
}

static void Em37_after(ENEMY_WORK *pEm) {
  if (pEm->pSin_parts_ptr->Be_flg & PARTS_ON) {
    G5s_Jh_move(pEm);
  }
}

static void Em37_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long i;
  ENEMY_WORK *pWk;
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  MATRIX M;
  GLOBAL *pG;
  ENEMY_WORK *pMoto;

  pG = &G;
  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  pEm->Life = -1;
  pEm->D_life_u = -126;
  pEm->D_life_c = -126;
  pEm->D_life_d = -126;
  pEm->Neck_flg = 0;
  pEm->Neck_no = 3;
  EM37_FP(pEm)->Nemoto_no = 0;
  EM37_FP(pEm)->etc_flg = 0;
  EM37_FP(pEm)->Q_timer = 0;
  EM37_FP(pEm)->Ex_timer = 0;
  EM37_FP(pEm)->Ex_rtn = 0;
  pEm->Be_flg |= BE_NO_SCA;
  pEm->nOba = 0;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -500;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 500;
  pEm->Atd[0].At_h = 500;
  pEm->Atd[0].At_d = 500;
  pEm->Atd[0].W = 500;
  pEm->Atd[0].D = 500;
  pEm->Atd[1].Ofs_x = 0;
  pEm->Atd[1].Ofs_y = -500;
  pEm->Atd[1].Ofs_z = 0;
  pEm->Atd[1].At_w = 1200;
  pEm->Atd[1].At_h = 500;
  pEm->Atd[1].At_d = 1200;
  pEm->Atd[1].W = 1200;
  pEm->Atd[1].D = 1200;
  pEm->Atd[2].Ofs_x = 0;
  pEm->Atd[2].Ofs_y = -500;
  pEm->Atd[2].Ofs_z = 0;
  pEm->Atd[2].At_w = 600;
  pEm->Atd[2].At_h = 500;
  pEm->Atd[2].At_d = 600;
  pEm->Atd[2].W = 600;
  pEm->Atd[2].D = 600;
  pEm->Atd[3].Ofs_x = 0;
  pEm->Atd[3].Ofs_y = -500;
  pEm->Atd[3].Ofs_z = 0;
  pEm->Atd[3].At_w = 700;
  pEm->Atd[3].At_h = 500;
  pEm->Atd[3].At_d = 700;
  pEm->Atd[3].W = 700;
  pEm->Atd[3].D = 700;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0, 0, (VECTOR *)pEm->pSin_parts_ptr->Workm.t);
  for (i = 3; pEm != pG->pEnemy[i]; i++) {
  }
  EM37_FP(pEm)->No = i - 3;
  if (pEm->Type == 8) {
    pEm->nOba = 4;
    pEm->Atd[0].At_w = 800;
    pEm->Atd[0].At_d = 800;
    pEm->Atd[0].W = 800;
    pEm->Atd[0].D = 800;
    pEm->Atd[1].At_w = 600;
    pEm->Atd[1].At_d = 600;
    pEm->Atd[1].W = 600;
    pEm->Atd[1].D = 600;
    pEm->Atd[2].At_w = 600;
    pEm->Atd[2].At_d = 600;
    pEm->Atd[2].W = 600;
    pEm->Atd[2].D = 600;
    pEm->Atd[3].At_w = 600;
    pEm->Atd[3].At_d = 600;
    pEm->Atd[3].W = 600;
    pEm->Atd[3].D = 600;
    return;
  }
  pEm->Eff_at_r = 800;
  SET_MOTION(pEm, 0, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  G.pPldamage_Em[pEm->Id - 0x10] = (void *)Pldamege_Em137;
  G.pPldie_Em[pEm->Id - 0x10] = (void *)Pldie_Em137;
  pEm->Be_flg |= BE_NO_SCA | BE_NO_PUSH;
  pP_ptr = pEm->pSin_parts_ptr;
  pP_ptr[0].Be_flg |= PARTS_HIDE | PARTS_SCALE;
  pP_ptr[0].Size_x = 0;
  pP_ptr[0].Size_y = 0x1000;
  pP_ptr[0].Size_z = 0x1000;
  pP_ptr[1].Be_flg |= PARTS_HIDE | PARTS_OYA_SCALE;
  pP_ptr[1].Size_x = 0;
  pP_ptr[1].Size_y = 0x1000;
  pP_ptr[1].Size_z = 0x1000;
  pP_ptr[2].Be_flg |= PARTS_HIDE | PARTS_OYA_SCALE;
  pP_ptr[2].Size_x = 0;
  pP_ptr[2].Size_y = 0x1000;
  pP_ptr[2].Size_z = 0x1000;
  pP_ptr[3].Be_flg |= PARTS_HIDE | PARTS_OYA_SCALE;
  pP_ptr[3].Size_x = 0;
  pP_ptr[3].Size_y = 0x1000;
  pP_ptr[3].Size_z = 0x1000;
  if (!pEm->Pos_y) {
    G.pFree_work = (uchar *)G5s_Jh_init(pEm, (ulong)G.pFree_work);
  }
  pEm->pTafter_func = Em37_after;
  if (!(pEm->Type & 0xfff)) {
    Sv = Em37_pos_xyz[i - 3];
    RotMatrix((SVECTOR *)&pG->pEnemy[2]->Cdir_x, &M);
    ApplyMatrixSV(&M, &Sv, &Sv);
    pEm->Pos_x = pG->pEnemy[2]->Pos_x + Sv.vx;
    pEm->Pos_y = pG->pEnemy[2]->Pos_y + Sv.vy;
    pEm->Pos_z = pG->pEnemy[2]->Pos_z + Sv.vz;
  }
  pEm->Routine_1 = 8;
  pWk = EM37_Set_enemy_work(0x34, pEm);
  pWk->Be_flg = 0;
  pWk->Type = 8;
  pMoto = pEm;
  pEm = pWk;
  Em37_Init(pEm, Kan, Seq);
  pEm = pMoto;
  if ((pEm->Type & 0xfff) == 1) {
    pEm->Routine_1 = 15;
    EM37_FP(pEm)->Nemoto_no = 1;
  }
}

static void Em37_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em37_Move_type[pEm->Type & 0x3f])(pEm, Kan, Seq);
}

static void Em37_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em37_mv_br_type00[pEm->Routine_1])(pEm);
  (*Em37_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em37_mv00_br(ENEMY_WORK *pEm) {
}

static void Em37_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 63, 0);
    pEm->Routine_2 = 1;
    pEm->Neck_flg &= ~NECK_NO_YAW;
    pEm->Timer0 = (Rnd() & 0x3f) + 60;
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg &= ~PARTS_ON;
  case 1:
    break;
  }
}

static void Em37_mv01_br(ENEMY_WORK *pEm) {
}

static void Em37_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  PARTS_W *pTa;
  long X;
  long Z;
  long L;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 9, 0, 0, 0);
    pEm->Routine_2 = 1;
    pEm->Neck_flg &= ~NECK_NO_YAW;
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg |= PARTS_ON;
    pTa = PL->pSin_parts_ptr;
    X = pTa->Workm.t[1] - pEm->Pos_y;
    Z = pTa->Workm.t[2] - pEm->Pos_z;
    Z = SquareRoot0(X * X + Z * Z);
    L = pTa->Workm.t[0] - pEm->Pos_x;
    pEm->Cdir_z = catan((Z << 12) / L);
    pTa = PL->pSin_parts_ptr;
    pEm->Cdir_x = Direction_ck(pEm->Pos_y, -pEm->Pos_z, pTa->Workm.t[1], -pTa->Workm.t[2]);
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += 256;
    if (pP_ptr->Size_x > 0x800) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, 0, 0, 15, 0);
    }
    break;
  case 2:
    (uchar)Joint_move(pEm, Kan, Seq, 0x100);
    pP_ptr->Size_x += 256;
    if (pP_ptr->Size_x > 0x1000) {
      pP_ptr->Size_x = 0x1000;
      pEm->Routine_2 = 3;
      pEm->Timer0 = (Rnd() & 0xf) + 10;
    }
    break;
  case 3:
    if (pEm->Timer0-- != 0) {
      break;
    }
    pEm->Routine_2 = 4;
    SET_MOTION(pEm, 0, 0, 15, 0);
    break;
  case 4:
    (uchar)Joint_move(pEm, Kan, Seq, 125);
    pP_ptr->Size_x -= 512;
    if (pP_ptr->Size_x < 0) {
      pP_ptr->Size_x = 0;
      SET_ROUTINE(pEm, 1, 0, 0, 0);
    }
  }
}

static void Em37_mv02_br(ENEMY_WORK *pEm) {
}

static void Em37_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  PARTS_W *pTa;
  long X;
  SVECTOR Sv0;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0, 0);
    pEm->Routine_2 = 1;
    pEm->Neck_flg &= ~NECK_NO_YAW;
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg |= PARTS_ON;
    pTa = PL->pSin_parts_ptr;
    Goto00(pEm, pTa->Workm.t[0], pTa->Workm.t[2], 0x800);
    pEm->Cdir_z = -64;
    pEm->Timer1 = 40;
    pEm->Timer2 = 0;
    pEm->Timer0 = 0;
    pEm->Cdir_x = 0;
    pEm->Timer3 = 0;
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += pEm->Timer0;
    pEm->Timer0 += 2;
    if (pP_ptr->Size_x > 3548) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, 1, 0, 63, 0);
    }
    if (pP_ptr->Size_x > 0x800 && !pEm->Timer3) {
      SET_MOTION(pEm, 9, 0, 63, 0);
      pEm->Timer3 = 1;
    }
    if (!pEm->Timer2) {
      pEm->Cdir_z -= pEm->Timer1;
      pEm->Timer1 -= 1;
    }
    break;
  case 2:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += pEm->Timer0;
    if (pP_ptr->Size_x > 0x1000) {
      pP_ptr->Size_x = 0x1000;
      pEm->Routine_2 = 3;
      pEm->Timer0 = (Rnd() & 0xf) + 10;
    }
    if (!pEm->Timer2) {
      pEm->Cdir_z -= pEm->Timer1;
      pEm->Timer1 -= 8;
    }
    Em37_trans(pEm, pEm->pSin_parts_ptr);
    pP_ptr = &pEm->pSin_parts_ptr[3];
    Sv0.vx = 1500;
    Sv0.vy = 0;
    Sv0.vz = 0;
    ApplyMatrixSV(&pP_ptr->Workm, &Sv0, &Sv0);
    Sv0.vy += pP_ptr->Workm.t[1];
    Sv0.vz += pP_ptr->Workm.t[2];
    if (Sv0.vy > -400 && !pEm->Timer2) {
      pEm->Routine_2 = 4;
      pEm->Timer0 = (Rnd() & 0xf) + 30;
      pEm->Timer2 = 1;
      pEm->Timer1 = 64;
    }
    if (EM37_FP(pEm)->etc_flg & 2 && !PL->Damage_cnt) {
      SET_ROUTINE(PL, 2, 2, 0, 0);
      PL->Damage_cnt |= DAMAGE_LOCK;
      PL->pEnemy_ptr = pEm;
      Rumble_pulse(3, 0);
      Rumble_set(10, 250, 0);
    }
    if (Sv0.vz < -27000) {
      pEm->Cdir_y -= 32;
    }
    if (Sv0.vz > -19800) {
      pEm->Cdir_y += 32;
    }
    break;
  case 3:
    if (!pEm->Timer2) {
      pEm->Cdir_z -= pEm->Timer1;
      pEm->Timer1 -= 8;
    }
    Em37_trans(pEm, pEm->pSin_parts_ptr);
    pP_ptr = &pEm->pSin_parts_ptr[3];
    Sv0.vx = 1500;
    Sv0.vy = 0;
    Sv0.vz = 0;
    ApplyMatrixSV(&pP_ptr->Workm, &Sv0, &Sv0);
    Sv0.vy += pP_ptr->Workm.t[1];
    Sv0.vz += pP_ptr->Workm.t[2];
    if (Sv0.vz < -27000) {
      pEm->Cdir_y -= 32;
    }
    if (Sv0.vz > -19800) {
      pEm->Cdir_y += 32;
    }
    if (Sv0.vy > -400 && !pEm->Timer2) {
      pEm->Timer2 = 1;
      pEm->Timer1 = 64;
      pEm->Timer0 = (Rnd() & 0xf) + 20;
      pEm->Routine_2 = 4;
    }
    if (EM37_FP(pEm)->etc_flg & 2 && !PL->Damage_cnt) {
      SET_ROUTINE(PL, 2, 2, 0, 0);
      PL->Damage_cnt |= DAMAGE_LOCK;
      PL->pEnemy_ptr = pEm;
      Rumble_pulse(3, 0);
      Rumble_set(10, 250, 0);
    }
    break;
  case 4:
    if (pEm->Timer0-- == 0) {
      pEm->Routine_2 = 5;
      SET_MOTION(pEm, 0, 0, 63, 0);
      pEm->Timer0 = 8;
    }
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr[0].Cdir_z += pEm->Timer1;
    pP_ptr[1].Cdir_z -= pEm->Timer1;
    pP_ptr[2].Cdir_z -= pEm->Timer1;
    pP_ptr[3].Cdir_z -= pEm->Timer1 >> 1;
    pEm->Timer1 -= pEm->Timer2 * 2;
    Em37_move(pEm, pEm->pSin_parts_ptr);
    pP_ptr = pEm->pSin_parts_ptr;
    X = pEm->Cdir_z + pP_ptr[0].Cdir_z + pP_ptr[1].Cdir_z + pP_ptr[2].Cdir_z + pP_ptr[3].Cdir_z;
    X &= 0xfff;
    if (X < 0x1000 && X > 0x800) {
      pP_ptr[0].Cdir_z -= pEm->Timer1;
      pP_ptr[1].Cdir_z += pEm->Timer1;
      pP_ptr[2].Cdir_z += pEm->Timer1;
      pP_ptr[3].Cdir_z += pEm->Timer1 >> 1;
      Em37_move(pEm, pEm->pSin_parts_ptr);
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      pEm->Timer0 = 5;
    }
    break;
  case 5:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x -= pEm->Timer0;
    pEm->Timer0 += 8;
    pEm->Cdir_z += 4;
    if (pP_ptr->Size_x < 0) {
      pP_ptr->Size_x = 0;
      SET_ROUTINE(pEm, 1, 0, 0, 0);
    }
  }
}

static void Em37_mv03_br(ENEMY_WORK *pEm) {
}

static uchar Em37_mv03_tbl[2][4] = {
  {30, 55, 60, 70},
  {38, 50, 52, 60},
};

static short Em37_mv03_dir_tbl[4] = {896, 1088, 2976, 3200};

static void Em37_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  long Ck;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0, 0);
    pEm->Routine_2 = 1;
    pEm->Neck_flg &= ~NECK_NO_YAW;
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg |= PARTS_ON;
    pEm->Cdir_z = -576;
    pEm->Cdir_y = 0;
    pEm->Cdir_x = Em37_mv03_dir_tbl[EM37_FP(pEm)->No];
    EM36_FP(G.pEnemy[2])->Syoku_flg |= 1 << (EM37_FP(pEm)->No + 4);
    Snd_se_enem(0, pEm);
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += 64;
    if (pP_ptr->Size_x > 0xc00) {
      pEm->Routine_2 = 2;
      pEm->Timer3 = Rnd() & 1;
      *(ulong *)&pEm->Move_no = Swap32(pEm->Timer3 + 7 + 0x1f0000);
    }
    if (pP_ptr->Size_x > 0x7e8) {
      pEm->Cdir_z += 32;
      if (pEm->Cdir_z > 32) {
        pEm->Cdir_z = 32;
      }
    }
    break;
  case 2:
    (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    pP_ptr->Size_x += 64;
    if (pP_ptr->Size_x > 0x1000) {
      pP_ptr->Size_x = 0x1000;
      pEm->Routine_2 = 3;
      pEm->Timer0 = (Rnd() & 0xf) + 10;
    }
    if (Em37_mv03_tbl[pEm->Timer3][0] < pEm->Move_cnt && Em37_mv03_tbl[pEm->Timer3][1] > pEm->Move_cnt) {
      pEm->Cdir_z += 8;
    }
    break;
  case 3:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Routine_2 = 4;
      SET_MOTION(pEm, 0, 0, 31, 0);
    }
    if (Em37_mv03_tbl[pEm->Timer3][0] < pEm->Move_cnt && Em37_mv03_tbl[pEm->Timer3][1] > pEm->Move_cnt) {
      pEm->Cdir_z += 8;
    }
    if (Em37_mv03_tbl[pEm->Timer3][2] < pEm->Move_cnt && Em37_mv03_tbl[pEm->Timer3][3] > pEm->Move_cnt) {
      pEm->Cdir_z += 4;
      if (EM37_FP(pEm)->etc_flg & 4 && !PL->Damage_cnt && G.pEnemy[2]->Life >= 0) {
        if (Pl_life_down(15, 0) == 2) {
          SET_ROUTINE(PL, 3, 0, 0, 0);
        } else {
          Ck = Cdir_ck(pEm, PL);
          *(ulong *)&PL->Routine_0 = Swap32(((~Ck & 1) << 8) + 5);
          if (pEm->L_pl > 6000) {
            SET_ROUTINE(PL, 5, 2, 0, 0);
            PL->Cdir_y = 0xd80;
            if (EM37_FP(pEm)->No < 2) {
              PL->Cdir_y = 0x280;
            }
          }
        }
        PL->Damage_cnt |= DAMAGE_LOCK;
        PL->pEnemy_ptr = pEm;
        PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        Snd_se_enem(3, pEm);
        Rumble_pulse(3, 0);
        Rumble_set(10, 250, 0);
      }
    }
    break;
  case 4:
    (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    pP_ptr->Size_x -= 64;
    if (pP_ptr->Size_x < 0) {
      pP_ptr->Size_x = 0;
      SET_ROUTINE(pEm, 1, 0, 0, 0);
      EM36_FP(G.pEnemy[2])->Syoku_flg &= ~(1 << (EM37_FP(pEm)->No + 4));
    }
  }
}

static void Em37_mv04_br(ENEMY_WORK *pEm) {
}

static void Em37_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  PARTS_W *pTa;
  long M;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    M = Rnd() & 3;
    *(ulong *)&pEm->Move_no = Swap32((M + 9) + ((((uchar)Rnd() % 90) << 8) + 0x3f0000));
    pEm->Routine_2 = 1;
    pEm->Timer1 = (Rnd() & 0xf) + 60;
    pEm->Timer2 = 3;
  case 1:
    pTa = PL->pSin_parts_ptr;
    Goto00_x(pEm, pTa->Workm.t[1], pTa->Workm.t[2], 8);
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    if (pEm->Timer1-- == 0) {
      M = (uchar)Rnd() % 3;
      *(ulong *)&pEm->Move_no = Swap32((M + 9) + ((((uchar)Rnd() % 90) << 8) + 0x3f0000));

      pEm->Timer0 = (Rnd() & 0xf) + 60;
    }
  }
}

static void Em37_mv05_br(ENEMY_WORK *pEm) {
}

static void Em37_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  PARTS_W *pTa;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0, 0);
    pEm->Routine_2 = 1;
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg |= PARTS_ON;
    pEm->Cdir_z = -32;
    pEm->Cdir_y = 0;
    pTa = PL->pSin_parts_ptr;
    pEm->Cdir_x = Direction_ck(pEm->Pos_y, -pEm->Pos_z, pTa->Workm.t[1], -pTa->Workm.t[2]);
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += 64;
    if (pP_ptr->Size_x > 0x800) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, 9, 0, 31, 0);
    }
    break;
  case 2:
    (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    pP_ptr->Size_x += 64;
    if (pP_ptr->Size_x > 0x1000) {
      pP_ptr->Size_x = 0x1000;
      SET_ROUTINE(pEm, 1, 4, 0, 0);
    }
  }
}

static void Em37_mv06_br(ENEMY_WORK *pEm) {
}

static void Em37_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 31, 0);
    pEm->Routine_2 = 1;
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    pP_ptr->Size_x -= 64;
    if (pP_ptr->Size_x < 0) {
      pP_ptr->Size_x = 0;
      SET_ROUTINE(pEm, 1, 0, 0, 0);
    }
  }
}

static void Em37_mv07_br(ENEMY_WORK *pEm) {
}

static void Em37_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  PARTS_W *pTa;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, 7, 0, 31, 0);
  case 1:
    pTa = PL->pSin_parts_ptr;
    Goto00_x(pEm, pTa->Workm.t[1] - 500, pTa->Workm.t[2], 64);
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x80)) {
      SET_ROUTINE(pEm, 1, 4, 0, 0);
    }
  }
}

static void Em37_mv08_br(ENEMY_WORK *pEm) {
}

static short Em37_mv08_tbl[4][6] = {
  {768, 0, 32, 2304, 0, 128},
  {1536, 0, 32, 2816, 0, 128},
  {2560, 0, 32, 64, 0, -64},
  {3584, 0, 32, 1920, 0, 128},
};

static void Em37_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  uchar Mot_tbl[4] = {14, 14, 16, 15};

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    *(ulong *)&pEm->Move_no = Swap32(Mot_tbl[EM37_FP(pEm)->No]);
    pP_ptr->Be_flg |= PARTS_ON;
    if (EM37_FP(pEm)->No == 1) {
      pP_ptr->Be_flg |= PARTS_HIDE;
      EM37_FP(pEm)->Nemoto_no = 2;
    }
    pEm->Cdir_x = 0;
    pEm->Cdir_y = 0;
    pEm->Cdir_z = 0;
    pP_ptr->Size_x = 0;
    break;
  case 1:
    pEm->Routine_2 = 2;
    EM37_FP(pEm)->Nemoto_no = 1;
    Snd_se_enem(0, pEm);
  case 2:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
    pP_ptr->Size_x += 256;
    if (pP_ptr->Size_x > 0x1000) {
      pP_ptr->Size_x = 0x1000;
    }
    break;
  case 3:
    SET_MOTION(pEm, 0, 0, 7, 0);
    pEm->Timer0 = 0;
    pEm->Routine_2 = 4;
    Snd_se_enem(2, pEm);
    EM37_FP(pEm)->Q_timer = 7;
  case 4:
    if (pEm->Timer0 < 5) {
      pEm->Pos_x -= pEm->Timer0 * 10;
    }
    if (pEm->Timer0 > 5 && pEm->Timer0 < 35) {
      pEm->Pos_x += 10;
    }
    if (pEm->Timer0 == 36) {
      pEm->Routine_2 = 5;
    }
    pEm->Timer0++;
    break;
  case 5:
    pEm->Timer0 = 0;
    break;
  case 6:
    if (pEm->Timer0 < 20) {
      pEm->Pos_x -= pEm->Timer0;
    }
    if (pEm->Timer0 > 15 && pEm->Timer0 < 180) {
      pEm->Pos_x += (Rnd() & 0xf) * (1 - (pEm->Timer0 & 1) * 2);
      pEm->Pos_y += (Rnd() & 0xf) * (1 - (pEm->Timer0 & 1) * 2);
      pEm->Pos_z += (Rnd() & 0xf) * (1 - (pEm->Timer0 & 1) * 2);
    }
    if (pEm->Timer0 > 160) {
      pEm->Pos_x += 5;
    }
    if (pEm->Timer0 == 180) {
      pEm->Routine_2 = 7;
    }
    pEm->Timer0++;
    if (pEm->Timer0 & 7) {
    }
    break;
  case 8:
    (uchar)Joint_move(pEm, Kan, Seq, 0x200);
    pP_ptr->Size_x -= 64;
    if (EM37_FP(pEm)->No > 1) {
      pEm->Cdir_y += 16;
    } else {
      pEm->Cdir_y -= 16;
    }
    if (pP_ptr->Size_x < 0x800) {
      pP_ptr->Size_x = 0;
      pEm->Routine_2 = 9;
      Snd_se_enem(0, pEm);
    }
    break;
  case 9:
    break;
  }
}

static void Em37_mv09_br(ENEMY_WORK *pEm) {
}

static void Em37_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  long X;
  SVECTOR Sv0;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0, 0);
    pEm->Cdir_x = Em37_mv08_tbl[EM37_FP(pEm)->No][3];
    pEm->Cdir_y = Em37_mv08_tbl[EM37_FP(pEm)->No][4];
    pEm->Cdir_z = Em37_mv08_tbl[EM37_FP(pEm)->No][5];
    pEm->Timer1 = 64;
    pEm->Timer2 = 0;
    pEm->Timer0 = 0;
    EM37_FP(pEm)->Nemoto_no = 2;
    pEm->Routine_2 = 1;
    pP_ptr->Be_flg |= PARTS_ON;
    pP_ptr->Size_x = 0;
    pEm->nOba = 4;
    Snd_se_enem(0, pEm);
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += pEm->Timer0;
    pEm->Timer0 += 8;
    if (pP_ptr->Size_x > 0xc00) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, 2, 0, 31, 0);
    }
    pEm->Cdir_z -= pEm->Timer1;
    pEm->Timer1 -= 4;
    break;
  case 2:
    (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    pP_ptr->Size_x += pEm->Timer0;
    pEm->Timer0 += 16;
    if (pP_ptr->Size_x > 0x1000) {
      pP_ptr->Size_x = 0x1000;
      pEm->Routine_2 = 3;
      Snd_se_enem(15, pEm);
    }
  case 3:
    pEm->Cdir_z -= pEm->Timer1;
    if (pEm->Routine_2 == 3) {
      pEm->Timer1 -= 4;
    }
    Em37_trans(pEm, pEm->pSin_parts_ptr);
    pP_ptr = &pEm->pSin_parts_ptr[3];
    Sv0.vx = 1500;
    Sv0.vy = 0;
    Sv0.vz = 0;
    ApplyMatrixSV(&pP_ptr->Workm, &Sv0, &Sv0);
    Sv0.vy += pP_ptr->Workm.t[1];
    Sv0.vz += pP_ptr->Workm.t[2];
    if (Sv0.vy > 0 && !pEm->Timer2) {
      pEm->Routine_2 = 4;
    }
    if (Sv0.vy < -5000 && !pEm->Timer2) {
      pEm->Routine_2 = 4;
    }
    if (Sv0.vz < -27000 && !pEm->Timer2) {
      pEm->Routine_2 = 4;
    }
    if (Sv0.vz > -19800 && !pEm->Timer2) {
      pEm->Routine_2 = 4;
    }
    break;
  case 4:
    pEm->Timer1 = 64;
    pEm->Timer0 = 60;
    pEm->Routine_2 = 5;
    pEm->Timer2 = 1;
    EM37_FP(pEm)->Nemoto_no = 1;
    Snd_se_enem(2, pEm);
    EM37_FP(pEm)->Q_timer = 7;
  case 5:
    if (pEm->Timer0-- == 0) {
      pEm->Routine_2 = 6;
      SET_MOTION(pEm, 0, 0, 63, 0);
      pEm->Timer0 = 8;
      EM37_FP(pEm)->Pos_x = pP_ptr[3].Workm.t[0] - pP_ptr->Workm.t[0];
      EM37_FP(pEm)->Size_x = pP_ptr->Size_x;
      EM37_FP(pEm)->Px = pP_ptr->Workm.t[0];
    }
    pP_ptr[0].Cdir_z += pEm->Timer1;
    pP_ptr[1].Cdir_z -= pEm->Timer1;
    pP_ptr[2].Cdir_z -= pEm->Timer1;
    pP_ptr[3].Cdir_z -= pEm->Timer1 >> 1;
    pEm->Timer1 -= pEm->Timer2 * 2;
    if (!pEm->Timer1) {
      pEm->Timer0 = 0;
    }
    Em37_move(pEm, pEm->pSin_parts_ptr);
    pP_ptr = pEm->pSin_parts_ptr;
    X = pEm->Cdir_z + pP_ptr[0].Cdir_z + pP_ptr[1].Cdir_z + pP_ptr[2].Cdir_z + pP_ptr[3].Cdir_z;
    X &= 0xfff;
    if (X < 0x1000 && X > 0x800) {
      pP_ptr[0].Cdir_z -= pEm->Timer1;
      pP_ptr[1].Cdir_z += pEm->Timer1;
      pP_ptr[2].Cdir_z += pEm->Timer1;
      pP_ptr[3].Cdir_z += pEm->Timer1 >> 1;
      Em37_move(pEm, pEm->pSin_parts_ptr);
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
    }
    break;
  case 6:
    pEm->Timer0 = 0;
    break;
  case 7:
    if (pEm->Timer0 < 10) {
      pP_ptr[0].Cdir_z -= pEm->Timer0 * 2;
      pP_ptr[1].Cdir_z += pEm->Timer0 * 2;
      pP_ptr[2].Cdir_z += pEm->Timer0 * 2;
      pP_ptr[3].Cdir_z = pP_ptr[3].Cdir_z + pEm->Timer0;
      Em37_move(pEm, pEm->pSin_parts_ptr);
    }
    if (pEm->Timer0 > 7 && pEm->Timer0 < 175) {
      pEm->Pos_x += (Rnd() & 0xf) * (1 - (pEm->Timer0 & 1) * 2);
      pEm->Pos_y += (Rnd() & 0xf) * (1 - (pEm->Timer0 & 1) * 2);
      pEm->Pos_z += (Rnd() & 0xf) * (1 - (pEm->Timer0 & 1) * 2);
    }
    if (pEm->Timer0 > 165) {
      pP_ptr[0].Cdir_z += 4;
      pP_ptr[1].Cdir_z -= 4;
      pP_ptr[2].Cdir_z -= 4;
      pP_ptr[3].Cdir_z -= 2;
      Em37_move(pEm, pEm->pSin_parts_ptr);
    }
    if (pEm->Timer0 == 180) {
      pEm->Routine_2 = 8;
    }
    pEm->Timer0++;
    if (pEm->Timer0 & 0x1f) {
    }
    break;
  case 9:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x -= pEm->Timer0;
    pEm->Timer0 += 4;
    pEm->Cdir_z += 8;
    if (pP_ptr->Size_x < 0) {
      pP_ptr->Size_x = 0;
      pEm->Routine_2 = 10;
      Snd_se_enem(0, pEm);
    }
  }
}

static void Em37_mv0a_br(ENEMY_WORK *pEm) {
}

static void Em37_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  long M;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0, 0);
    pEm->Routine_2 = 1;
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg |= PARTS_ON;
    pEm->Cdir_x = Em37_mv08_tbl[EM37_FP(pEm)->No][0];
    pEm->Cdir_y = Em37_mv08_tbl[EM37_FP(pEm)->No][1];
    pEm->Cdir_z = Em37_mv08_tbl[EM37_FP(pEm)->No][2];
    EM37_FP(pEm)->Nemoto_no = 0;
    Snd_se_enem(0, pEm);
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += 64;
    if (pP_ptr->Size_x > 0x800) {
      pEm->Routine_2 = 2;
      *(ulong *)&pEm->Move_no = Swap32(EM37_FP(pEm)->No % 3 + 9 + 0x1f0000);
    }
    break;
  case 2:
    (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    pP_ptr->Size_x += 64;
    if (pP_ptr->Size_x > 0x1000) {
      pP_ptr->Size_x = 0x1000;
      pEm->Routine_2 = 3;
      pEm->Timer0 = (Rnd() & 0xf) + 30;
    }
    break;
  case 3:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    if (pEm->Timer0-- == 0) {
      M = (uchar)Rnd() % 3;
      *(ulong *)&pEm->Move_no = Swap32((M + 9) + ((((uchar)Rnd() % 90) << 8) + 0x3f0000));
      pEm->Timer0 = (Rnd() & 0xf) + 60;
    }
    break;
  case 4:
    pEm->Routine_2 = 5;
    *(ulong *)&pEm->Move_no = Swap32((Rnd() & 1) + 7 + 0x1f0000);
  case 5:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x80)) {
      pEm->Routine_2 = 3;
      *(ulong *)&pEm->Move_no = Swap32((uchar)Rnd() % 3 + 9 + 0x3f0000);
      pEm->Timer0 = (Rnd() & 0xf) + 30;
    }
    break;
  }
}

static void Em37_mv0b_br(ENEMY_WORK *pEm) {
}

static SVECTOR Em37_mv0b_tbl[16] = {
  {1920, 0, 128, 0},
  {64, 0, -64, 0},
  {64, 0, -64, 0},
  {1536, 0, 128, 0},
  {2048, 0, 128, 0},
  {2560, 0, 128, 0},
  {896, 0, 128, 0},
  {2048, 0, 128, 0},
  {2944, 0, 128, 0},
  {3072, 0, 128, 0},
  {896, 0, 128, 0},
  {1280, 0, 128, 0},
  {2304, 0, 128, 0},
  {2816, 0, 128, 0},
  {64, 0, -64, 0},
  {1920, 0, 128, 0},
};

static void Em37_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  long X;
  long T;
  long Ck;
  SVECTOR Sv0;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0, 0);
    X = (Rnd() & 3) * 4;
    pEm->Cdir_x = Em37_mv0b_tbl[EM37_FP(pEm)->No + X].vx;
    pEm->Cdir_y = Em37_mv0b_tbl[EM37_FP(pEm)->No + X].vy;
    pEm->Cdir_z = Em37_mv0b_tbl[EM37_FP(pEm)->No + X].vz;
    pEm->Timer1 = 64;
    pEm->Timer2 = 0;
    pEm->Timer0 = 0;
    EM37_FP(pEm)->Nemoto_no = 0;
    pEm->Routine_2 = 1;
    pP_ptr->Be_flg |= PARTS_ON;
    pP_ptr->Size_x = 0;
    Snd_se_enem(0, pEm);
    EM36_FP(G.pEnemy[2])->Syoku_flg &= ~(1 << (EM37_FP(pEm)->No + 4));
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += pEm->Timer0;
    pEm->Timer0 += 8;
    if (pP_ptr->Size_x > 0xc00) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, 2, 0, 31, 0);
    }
    pEm->Cdir_z -= pEm->Timer1;
    pEm->Timer1 -= 4;
    break;
  case 2:
    (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    pP_ptr->Size_x += pEm->Timer0;
    pEm->Timer0 += 16;
    if (pP_ptr->Size_x > 0x1000) {
      pP_ptr->Size_x = 0x1000;
      pEm->Routine_2 = 3;
      Snd_se_enem(15, pEm);
    }
  case 3:
    pEm->Cdir_z -= pEm->Timer1;
    if (pEm->Routine_2 == 3) {
      pEm->Timer1 -= 4;
    }
    Em37_trans(pEm, pEm->pSin_parts_ptr);
    pP_ptr = &pEm->pSin_parts_ptr[3];
    Sv0.vx = 1500;
    Sv0.vy = 0;
    Sv0.vz = 0;
    ApplyMatrixSV(&pP_ptr->Workm, &Sv0, &Sv0);
    Sv0.vy += pP_ptr->Workm.t[1];
    Sv0.vz += pP_ptr->Workm.t[2];
    if (Sv0.vy > 0 && !pEm->Timer2) {
      pEm->Routine_2 = 4;
    }
    if (Sv0.vy < -5000 && !pEm->Timer2) {
      pEm->Routine_2 = 4;
    }
    if (Sv0.vz < -27000 && !pEm->Timer2) {
      pEm->Routine_2 = 4;
    }
    if (Sv0.vz > -19800 && !pEm->Timer2) {
      pEm->Routine_2 = 4;
    }
    if (EM37_FP(pEm)->etc_flg & 2 && !PL->Damage_cnt) {
      Pl_life_down(15, 1);
      Ck = Cdir_ck(pEm, PL);
      *(ulong *)&PL->Routine_0 = Swap32(((~Ck & 1) << 8) + 5);
      PL->Damage_cnt |= DAMAGE_LOCK;
      PL->pEnemy_ptr = pEm;
      PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;

      Rumble_pulse(3, 0);
      Rumble_set(5, 250, 0);
    }
    break;
  case 4:
    pEm->Timer1 = 64;
    pEm->Timer0 = 60;
    pEm->Routine_2 = 5;
    pEm->Timer2 = 1;
    Snd_se_enem(2, pEm);
    EM37_FP(pEm)->Q_timer = 7;
    EM37_FP(pEm)->Ex_rtn = 1;
  case 5:
    if (pEm->Timer0-- == 0) {
      pEm->Routine_2 = 6;
      SET_MOTION(pEm, 0, 0, 63, 0);
      pEm->Timer0 = 8;
      EM37_FP(pEm)->Pos_x = pEm->Pos_x + 0x2000;
      EM37_FP(pEm)->Size_x = pP_ptr->Size_x;
    }
    pP_ptr[0].Cdir_z += pEm->Timer1;
    pP_ptr[1].Cdir_z -= pEm->Timer1;
    pP_ptr[2].Cdir_z -= pEm->Timer1;
    pP_ptr[3].Cdir_z -= pEm->Timer1 >> 1;
    pEm->Timer1 -= pEm->Timer2 * 2;
    if (!pEm->Timer1) {
      pEm->Timer0 = 0;
    }
    Em37_move(pEm, pEm->pSin_parts_ptr);
    pP_ptr = pEm->pSin_parts_ptr;
    T = pEm->Cdir_z + pP_ptr[0].Cdir_z + pP_ptr[1].Cdir_z + pP_ptr[2].Cdir_z + pP_ptr[3].Cdir_z;
    T &= 0xfff;
    if (T < 0x1000 && T > 0x800) {

      pP_ptr[0].Cdir_z -= pEm->Timer1;
      pP_ptr[1].Cdir_z += pEm->Timer1;
      pP_ptr[2].Cdir_z += pEm->Timer1;
      pP_ptr[3].Cdir_z += pEm->Timer1 >> 1;
      Em37_move(pEm, pEm->pSin_parts_ptr);
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
    }
    break;
  case 6:
    EM37_FP(pEm)->etc_flg |= 1;
    pP_ptr->Be_flg &= ~PARTS_SCALE;
    pP_ptr->Be_flg |= PARTS_WSCALE;
    pP_ptr[1].Be_flg &= ~PARTS_OYA_SCALE;
    Ck = EM37_FP(pEm)->Pos_x - pEm->Pos_x;
    pP_ptr->Size_x = ((Ck << 8) / 8192 * EM37_FP(pEm)->Size_x) >> 8;
    pEm->Timer0 = 0;
    break;
  case 7:
    if (pEm->Timer0 < 10) {
      pP_ptr[0].Cdir_z -= pEm->Timer0 * 2;
      pP_ptr[1].Cdir_z += pEm->Timer0 * 2;
      pP_ptr[2].Cdir_z += pEm->Timer0 * 2;
      pP_ptr[3].Cdir_z = pP_ptr[3].Cdir_z + pEm->Timer0;
      Em37_move(pEm, pEm->pSin_parts_ptr);
    }
    if (pEm->Timer0 > 5 && pEm->Timer0 < 80) {
      pEm->Pos_x += (Rnd() & 0xf) * (1 - (pEm->Timer0 & 1) * 2);
      pEm->Pos_y += (Rnd() & 0xf) * (1 - (pEm->Timer0 & 1) * 2);
      pEm->Pos_z += (Rnd() & 0xf) * (1 - (pEm->Timer0 & 1) * 2);
    }
    if (pEm->Timer0 > 80) {
      pP_ptr[0].Cdir_z += 4;
      pP_ptr[1].Cdir_z -= 4;
      pP_ptr[2].Cdir_z -= 4;
      pP_ptr[3].Cdir_z -= 2;
      Em37_move(pEm, pEm->pSin_parts_ptr);
    }
    if (pEm->Timer0 == 90) {
      pEm->Routine_2 = 8;
    }
    Ck = EM37_FP(pEm)->Pos_x - pEm->Pos_x;
    pP_ptr->Size_x = ((Ck << 8) / 8192 * EM37_FP(pEm)->Size_x) >> 8;
    pEm->Timer0++;
  case 8:
    pEm->Timer2 = 0;
    SET_MOTION(pEm, 0, 0, 63, 0);
    Ck = EM37_FP(pEm)->Pos_x - pEm->Pos_x;
    pP_ptr->Size_x = ((Ck << 8) / 8192 * EM37_FP(pEm)->Size_x) >> 8;
    break;
  case 9:
    pEm->Cdir_z -= 1;
    pP_ptr->Size_x += 128;
    if (pP_ptr->Size_x > EM37_FP(pEm)->Size_x) {
      pP_ptr->Size_x = EM37_FP(pEm)->Size_x;
      pP_ptr->Be_flg |= PARTS_SCALE;
      pP_ptr->Be_flg &= ~PARTS_WSCALE;
      pP_ptr[1].Be_flg |= PARTS_OYA_SCALE;
      EM37_FP(pEm)->etc_flg &= ~1;
      pEm->Routine_2 = 10;

      Snd_se_enem(0, pEm);
    }
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    break;
  case 10:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x -= pEm->Timer0;
    pEm->Timer0 += 1;
    pEm->Cdir_z -= 1;
    if (pP_ptr->Size_x < 0) {
      pP_ptr->Size_x = 0;
      SET_ROUTINE(pEm, 1, 0, 0, 0);
    }
  }
}

static void Em37_mv0c_br(ENEMY_WORK *pEm) {
}

static void Em37_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0, 0);
    pEm->Routine_2 = 1;
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg |= PARTS_ON;
    pEm->Cdir_z = 64;
    pEm->Cdir_y = 0;
    pEm->Cdir_x = Em37_mv03_dir_tbl[EM37_FP(pEm)->No];
    pEm->Cdir_x -= 0x400;
    EM36_FP(G.pEnemy[2])->Syoku_flg |= 1 << (EM37_FP(pEm)->No + 4);
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += 64;
    if (pP_ptr->Size_x > 0x1000) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, 22, 0, 31, 0);
      pP_ptr->Size_x = 0x1000;
    }
    break;
  case 2:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    pEm->Cdir_z += 8;
    break;
  case 3:
    pEm->Routine_2 = 4;
    SET_MOTION(pEm, 0, 0, 63, 0);
  case 4:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x -= 128;
    if (pP_ptr->Size_x < 0) {
      pP_ptr->Size_x = 0;
      SET_ROUTINE(pEm, 1, 0, 0, 0);
      EM36_FP(G.pEnemy[2])->Syoku_flg &= ~(1 << (EM37_FP(pEm)->No + 4));
    }
    pEm->Cdir_z -= 4;
  }
}

static void Em37_mv0d_br(void) {
}

static short Em37_mv0d_tbl[4][3] = {
  {23, -128, 34},
  {21, -256, 32},
  {21, -256, 32},
  {23, -128, 34},
};

static void Em37_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0, 0);
    pEm->Routine_2 = 1;
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg |= PARTS_ON;
    pEm->Cdir_z = Em37_mv0d_tbl[EM37_FP(pEm)->No][1];
    Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
    pEm->Cdir_x = 0;
    EM36_FP(G.pEnemy[2])->Syoku_flg |= 1 << (EM37_FP(pEm)->No + 4);
    Snd_se_enem(0, pEm);
    pEm->Be_flg |= BE_OBA_SOFT;
  case 1:
    Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += 64;
    if (pP_ptr->Size_x > 0xdf4) {
      pEm->Routine_2 = 2;
      *(ulong *)&pEm->Move_no = Swap32(Em37_mv0d_tbl[EM37_FP(pEm)->No][0] + 0x1f0000);
      pEm->Timer1 = 0;
    }
    pEm->Cdir_z -= 8;
    break;
  case 2:
    pP_ptr->Size_x += 64;
    if (pP_ptr->Size_x > 0x1000) {
      pEm->Routine_2 = 3;
      pP_ptr->Size_x = 0x1000;
    }
    pEm->Timer3 = 0;
  case 3:
    if (pEm->Move_cnt > 20) {
      pEm->Cdir_z += pEm->Timer1;
      pEm->Timer1 += 8;
      if (pEm->Cdir_z > 0) {
        pEm->Cdir_z = 0;
      }
    }
    if (pEm->Move_cnt > 25 && pEm->Move_cnt < 33) {
      if (EM37_FP(pEm)->etc_flg & 4 && !PL->Damage_cnt) {
        Pl_life_down(15, 1);
        SET_ROUTINE(PL, 5, 3, 0, 0);
        PL->Damage_cnt |= DAMAGE_LOCK;
        PL->pEnemy_ptr = pEm;
        PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        Snd_se_enem(3, pEm);
        pEm->Timer3 = 1;
        Rumble_pulse(3, 0);
        Rumble_set(10, 250, 0);
      }
      if (EM37_FP(pEm)->etc_flg & 4 && PL->Damage_cnt && !pEm->Timer3 && PL->Life >= 0) {
        Pl_life_down(10, 1);
        SET_ROUTINE(PL, 5, 4, 0, 0);
        PL->Damage_cnt |= DAMAGE_LOCK;
        PL->pEnemy_ptr = pEm;
        PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        Snd_se_enem(3, pEm);
        pEm->Timer3 = 1;
        Rumble_pulse(3, 0);
        Rumble_set(10, 250, 0);
      }
    }
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    break;
  case 4:
    pEm->Routine_2 = 5;
    SET_MOTION(pEm, 0, 0, 63, 0);
  case 5:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x -= 128;
    if (pP_ptr->Size_x < 0) {
      pP_ptr->Size_x = 0;
      SET_ROUTINE(pEm, 1, 0, 0, 0);
      EM36_FP(G.pEnemy[2])->Syoku_flg &= ~(1 << (EM37_FP(pEm)->No + 4));
      pEm->Be_flg &= ~BE_OBA_SOFT;
    }
  }
}

static void Em37_mv0e_br(void) {
}

static void Em37_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;

  pP_ptr = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 0, 0, 0, 0);
    pEm->Routine_2 = 1;
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg |= PARTS_ON;
    pEm->Cdir_z = 0;
    pEm->Cdir_y = 0;
    pEm->Cdir_x = 0;
    EM36_FP(G.pEnemy[2])->Syoku_flg |= 1 << (EM37_FP(pEm)->No + 4);
    pEm->Be_flg |= BE_NO_OBA;
    G.pEnemy[EM37_FP(pEm)->No + 7]->Be_flg |= BE_NO_OBA;
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pP_ptr->Size_x += 256;
    if (pP_ptr->Size_x > 0x800) {
      pEm->Routine_2 = 2;
      *(ulong *)&pEm->Move_no = Swap32((Rnd() & 3) + 17 + 0x1f0000);
    }
    if (!(pEm->Move_cnt & 1)) {
      Sv.vx = 0x80 - Rnd();
      Sv.vy = 0x80 - Rnd();
      Sv.vz = 0x80 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, (Rnd() & 1) + 0x10, Rnd() * 8 + 0x2770), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
    }
    break;
  case 2:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x80);
    pP_ptr->Size_x += 256;
    if (pP_ptr->Size_x > 0x1000) {
      pEm->Routine_2 = 3;
      *(ulong *)&pEm->Move_no = Swap32((Rnd() & 1) + 17 + 0x1f0000);
      EM37_FP(pEm)->Nemoto_no = 1;
      pEm->Timer0 = (Rnd() & 0x1f) + 100;
      pEm->Timer1 = 0;
      pEm->Timer2 = 3;
    }
    if (!(pEm->Move_cnt & 3)) {
      Sv.vx = 0x80 - Rnd();
      Sv.vy = 0x80 - Rnd();
      Sv.vz = 0x80 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, (Rnd() & 1) + 0x10, Rnd() * 8 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
    }
    break;
  case 3:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x80)) {
      *(ulong *)&pEm->Move_no = Swap32((Rnd() & 1) + 17 + 0x1f0000);
    }
    if (pEm->Timer0-- == 0) {
      pEm->Routine_2 = 4;
      *(ulong *)&pEm->Move_no = Swap32((Rnd() & 1) + 19 + 0x3f0000);
      pEm->Timer2 = 3;
    }
    if (!(pEm->Move_cnt & 7)) {
      Sv.vx = 0x80 - Rnd();
      Sv.vy = 0x80 - Rnd();
      Sv.vz = 0x80 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
    }
    break;
  case 4:
    (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    pEm->Pos_y += pEm->Timer0;
    pEm->Timer0 += 2;
    if (pEm->Timer0 > 60) {
      pEm->Timer0 += 30;
    } else {
      if (!(pEm->Move_cnt & 1)) {
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      if (!(pEm->Move_cnt & 7)) {
        Sv.vx = 0x80 - Rnd();
        Sv.vy = 0x80 - Rnd();
        Sv.vz = 0x80 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, (Rnd() & 1) + 0x10, Rnd() * 8 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
      }
    }
    if (pEm->Pos_y > -50) {
      pEm->Pos_y -= pEm->Timer0;
      pEm->Timer0 = pEm->Timer0 * -1;
      pEm->Timer0 = pEm->Timer0 >> 4;
      if (pEm->Timer2-- == 0) {
        pEm->Routine_2 = 5;
        pEm->Timer0 = 150;
      }
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr[0].Workm, 0);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr[1].Workm, 0);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr[2].Workm, 0);
      Snd_se_enem(1, pEm);
      Rumble_pulse(3, 0);
      Rumble_set(10, 250, 0);
    }
    break;
  case 5:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x40)) {
      *(ulong *)&pEm->Move_no = Swap32((Rnd() & 1) + 19 + 0x3f0000);
    }
    if (pEm->Timer0-- == 0) {
      *(ulong *)&pEm->Move_no = Swap32((Rnd() + Rnd()) % 3 + 9 + 0x7f0000);
      pEm->Routine_2 = 6;
    }
    if (!(pEm->Timer0 & 3)) {
      pP_ptr->Poly_rgb += 0xfffefeff;
    }
    if (!(pEm->Move_cnt & 1)) {
      Sv.vx = 0x80 - Rnd();
      Sv.vy = 0x80 - Rnd();
      Sv.vz = 0x80 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
    }
    break;
  case 6:
    (uchar)Joint_move(pEm, Kan, Seq, 0x20);
    pP_ptr->Size_x -= 6;
    pP_ptr->Size_y -= 32;
    pP_ptr->Size_z += 16;
    if ((pP_ptr->Poly_rgb & 0xff) != 0x20) {
      pP_ptr->Poly_rgb -= 1;
    }
    if (pP_ptr->Poly_rgb & 0xff00) {
      pP_ptr->Poly_rgb -= 0x100;
    }
    if ((pP_ptr->Poly_rgb & 0xff0000) != 0x300000) {
      pP_ptr->Poly_rgb -= 0x10000;
    }
    if (pEm->Hokan_flg == 64) {
      pEm->Routine_2 = 7;
    }
    break;
  case 7:
    break;
  }
}

static void Em37_mv0f_br(void) {
}

static void Em37_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP = pEm->pSin_parts_ptr;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 13, 0, 0, 0);
    pEm->Cdir_z = 0;
    pEm->Cdir_y = 0;
    pEm->Cdir_x = 0;
    pEm->Be_flg |= BE_NO_OBA;
    G.pEnemy[EM37_FP(pEm)->No + 7]->Be_flg |= BE_NO_OBA;
    pP->Size_x = 0x1000;
    if (pEm->Sce_free0 & 1) {
      pEm->Routine_2 = 1;
    }
    break;
  case 1:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x40);
    break;
  case 2:
    SET_ROUTINE(pEm, 1, 8, 0, 0);
    EM37_FP(pEm)->Nemoto_no = 0;
    pP->Size_x = 0;
    pEm->Be_flg &= ~BE_NO_OBA;
    G.pEnemy[EM37_FP(pEm)->No + 7]->Be_flg &= ~BE_NO_OBA;
    break;
  }
}

static void (*Em37_dm[1][9])() = {0};

static void (*Em37_die[1][9])() = {0};

static void (*Em37_sce[1])() = {0};

static void (*Pldamage_Em37_tbl[5])() = {
  Em37_pldm00, Em37_pldm00, Em37_pldm01, Em37_pldm02, Em37_pldm03,
};

static void (*Pldie_Em37_tbl[1])() = {0};

static void Em37_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em37_dm[pEm->Routine_1 - 1][pEm->Damage_no](pEm, Kan, Seq);
}

static void Em37_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em37_die[pEm->Routine_1 - 1][pEm->Damage_no](pEm, Kan, Seq);
}

static void Em37_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em37_sce[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em37_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Pldamege_Em137(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldamage_Em37_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em37_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;

  switch (pEm->Routine_2) {
  case 0:
    *(ulong *)&pEm->Move_no = Swap32((pEm->Routine_1 & 1) + 3 + 0x30000);
    pEm->Routine_2 = 1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    Snd_se_stad(((pEm->Routine_1 & 1) + 1) << 16 | 0x4000000 | 1, &pEm->Pos_x);
    pEm->Neck_flg |= NECK_FORWARD;
    Sv0.vy = Direction_ck(pEm->Pos_x, pEm->Pos_z, G.pEnemy[2]->Pos_x, G.pEnemy[2]->Pos_z);
    Sv0.vx = 0;
    Sv0.vz = 0;
    RotMatrix(&Sv0, &M);
    Sv0.vx = 800;
    Sv0.vy = 0;
    ApplyMatrixSV(&M, &Sv0, (SVECTOR *)&pEm->Spd_x);
  case 1:
    pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
    pEm->Pos_x += pEm->Spd_x;
    pEm->Pos_z += pEm->Spd_z;
    pEm->Spd_x >>= 1;
    pEm->Spd_z >>= 1;
    break;
  case 2:
    SET_ROUTINE(pEm, 1, 0, 0, 0);
    pEm->Damage_cnt = 0;
    pEm->Neck_flg &= ~NECK_FORWARD;
  }
}

static void Em37_pldm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 2, 6, 3, 0);
    pEm->Routine_2 = 1;
    pEm->Spd_x = 800;
    pEm->Spd_z = 0;
    G.Status_flg |= STAT_STATUS_LOCK;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg = NECK_OFF;
    pEm->Be_flg |= BE_NO_OBA;
    Snd_se_stad(0x4010001, &pEm->Pos_x);
    pEm->Timer2 = 5;
  case 1:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x400);
  case 2:
    pEm->Pos_x -= 100;
    if (pEm->Timer2) {
      pEm->Timer2--;
    }
    if (pEm->Sca_info & 1 && !pEm->Timer2) {
      pEm->Routine_2 = 3;
      SET_MOTION(pEm, 0, 0, 3, 0);
      pEm->Spd_x = 0;
      Snd_se_stad(0x4020001, &pEm->Pos_x);
      Snd_se_stad(0x2290001, &pEm->Pos_x);
      Rumble_pulse(3, 0);
      Rumble_set(6, 0xfa, 0);
    }
    break;
  case 3:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
      SET_MOTION(pEm, 1, 0, 3, 0);
      pEm->Routine_2 = 4;
    }
    break;
  case 4:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Routine_2 = 5;
      pEm->Be_flg &= ~BE_NO_OBA;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Neck_flg = 0;
      G.Status_flg &= ~STAT_STATUS_LOCK;
    }
    break;
  case 5:
    if ((uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10200)) {
      SET_ROUTINE(pEm, 1, 0, 0, 0);
    }
  }
  Add_speedXZ(pEm, 0x800);
}

static void Em37_pldm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 4, 7, 7, 0);
    pEm->Routine_2 = 1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    Snd_se_stad(0x4020001, &pEm->Pos_x);
    pEm->Neck_flg |= NECK_FORWARD;
    Sv0.vy = Direction_ck(pEm->Pos_x, pEm->Pos_z, G.pEnemy[2]->Pos_x, G.pEnemy[2]->Pos_z);
    Sv0.vx = 0;
    Sv0.vz = 0;
    RotMatrix(&Sv0, &M);
    Sv0.vx = 600;
    Sv0.vy = 0;
    ApplyMatrixSV(&M, &Sv0, (SVECTOR *)&pEm->Spd_x);
  case 1:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_MOTION(pEm, 3, 0, 3, 0);
      pEm->Routine_2 = 2;
      pEm->Timer0 = 15;
    }
    pEm->Pos_x += pEm->Spd_x;
    pEm->Pos_z += pEm->Spd_z;
    pEm->Spd_x >>= 1;
    pEm->Spd_z >>= 1;
    break;
  case 2:
    (uchar)Joint_move(pEm, Kan, Seq, 0x400);
    if (pEm->Timer0-- == 0) {
      SET_MOTION(pEm, 1, 0, 3, 0);
      pEm->Routine_2 = 3;
    }
    break;
  case 3:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Routine_2 = 4;
      pEm->Be_flg &= ~BE_NO_OBA;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Neck_flg = 0;
      G.Status_flg &= ~STAT_STATUS_LOCK;
    }
    break;
  case 4:
    if ((uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10200)) {
      SET_ROUTINE(pEm, 1, 0, 0, 0);
    }
  }
}

static void Em37_pldm03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION(pEm, 5, 0, 7, 0);
    pEm->Routine_2 = 1;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    Snd_se_stad(0x4020001, &pEm->Pos_x);
    pEm->Neck_flg |= NECK_FORWARD;
    Sv0.vy = Direction_ck(pEm->Pos_x, pEm->Pos_z, G.pEnemy[2]->Pos_x, G.pEnemy[2]->Pos_z);
    Sv0.vx = 0;
    Sv0.vz = 0;
    RotMatrix(&Sv0, &M);
    Sv0.vx = 600;
    Sv0.vy = 0;
    ApplyMatrixSV(&M, &Sv0, (SVECTOR *)&pEm->Spd_x);
  case 1:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
      SET_MOTION(pEm, 3, 0, 3, 0);
      pEm->Routine_2 = 2;
      pEm->Timer0 = 15;
    }
    pEm->Pos_x += pEm->Spd_x;
    pEm->Pos_z += pEm->Spd_z;
    pEm->Spd_x >>= 1;
    pEm->Spd_z >>= 1;
    if (pEm->Move_cnt == 3 || pEm->Move_cnt == 11) {
      Snd_se_walk(2, 0, pEm);
    }
    break;
  case 2:
    (uchar)Joint_move(pEm, Kan, Seq, 0x400);
    if (pEm->Timer0-- == 0) {
      SET_MOTION(pEm, 1, 0, 3, 0);
      pEm->Routine_2 = 3;
    }
    break;
  case 3:
    if ((uchar)Joint_move(pEm, Kan, Seq, 0x400)) {
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Routine_2 = 4;
      pEm->Be_flg &= ~BE_NO_OBA;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Neck_flg = 0;
      G.Status_flg &= ~STAT_STATUS_LOCK;
    }
    break;
  case 4:
    if ((uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10200)) {
      SET_ROUTINE(pEm, 1, 0, 0, 0);
    }
  }
}

static void Pldie_Em137(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pldie_Em37_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em37_trans(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &pP_ptr->Workm);
  CompM(&pP_ptr->Workm, (MATRIX *)pP_ptr[1].M, &pP_ptr[1].Workm);
  CompM(&pP_ptr[1].Workm, (MATRIX *)pP_ptr[2].M, &pP_ptr[2].Workm);
  CompM(&pP_ptr[2].Workm, (MATRIX *)pP_ptr[3].M, &pP_ptr[3].Workm);
}

static void Em37_move(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
  RotMatrix((SVECTOR *)&pP_ptr[1].Cdir_x, (MATRIX *)pP_ptr[1].M);
  RotMatrix((SVECTOR *)&pP_ptr[2].Cdir_x, (MATRIX *)pP_ptr[2].M);
  RotMatrix((SVECTOR *)&pP_ptr[3].Cdir_x, (MATRIX *)pP_ptr[3].M);
}

static JH_TBL G5s_jh0_tbl[30] = {
  {1, 0x1000},  {13, 0x1000}, {25, 0x1000}, {37, 0x1000}, {49, 0x1000}, {2, 0xCE0},
  {14, 0xCE0},  {26, 0xCE0},  {38, 0xCE0},  {50, 0xCE0},  {3, 0x9C0},   {15, 0x9C0},
  {27, 0x9C0},  {39, 0x9C0},  {51, 0x9C0},  {4, 0x640},   {16, 0x640},  {28, 0x640},
  {40, 0x640},  {52, 0x640},  {5, 0x320},   {17, 0x320},  {29, 0x320},  {41, 0x320},
  {53, 0x320},  {6, 0},       {18, 0},      {30, 0},      {42, 0},      {54, 0},
};

static JH_HEAD G5s_jh0_head[1] = {
  {0, 1, 30, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {-3750, 0, 0, 0}, G5s_jh0_tbl},
};

static JH_TBL G5s_jh1_tbl[20] = {
  {7, 0xC00},  {19, 0xC00}, {31, 0xC00}, {43, 0xC00}, {55, 0xC00}, {8, 0x800},  {20, 0x800},
  {32, 0x800}, {44, 0x800}, {56, 0x800}, {9, 0x400},  {21, 0x400}, {33, 0x400}, {45, 0x400},
  {57, 0x400}, {10, 0},     {22, 0},     {34, 0},     {46, 0},     {58, 0},
};

static JH_HEAD G5s_jh1_head[1] = {
  {1, 2, 20, 0, 0, 0, 0, {-3750, 0, 0, 0}, 0, 0, 0, 0, {-6753, 0, 0, 0}, G5s_jh1_tbl},
};

static JH_TBL G5s_jh2_tbl[16] = {
  {11, 0xC00}, {23, 0xC00}, {35, 0xC00}, {47, 0xC00}, {59, 0xC00}, {12, 0x800}, {24, 0x800}, {36, 0x800},
  {48, 0x800}, {60, 0x800}, {61, 0x400}, {62, 0x400}, {63, 0x400}, {64, 0x400}, {65, 0x400}, {0, 0},
};

static JH_HEAD G5s_jh2_head[1] = {
  {2, 3, 16, 0, 0, 0, 0, {-6753, 0, 0, 0}, 0, 0, 0, 0, {-8261, 0, 0, 0}, G5s_jh2_tbl},
};

static ulong G5s_Jh_init(ENEMY_WORK *pEm, ulong Mem_top) {
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, G5s_jh0_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, G5s_jh1_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, G5s_jh2_head, Mem_top);
  return Mem_top;
}

static void G5s_Jh_move(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr;
  MulJh(pEm, pP_ptr, G5s_jh0_head);
  MulJh(pEm, pP_ptr, G5s_jh1_head);
  MulJh(pEm, pP_ptr, G5s_jh2_head);
  Jh_sort(pEm, pP_ptr);
}

static void Goto00_x(ENEMY_WORK *pEm, long Vec_y, long Vec_z, short Add_dir) {
  ushort Sa;
  short Dir;

  Dir = Direction_ck(pEm->Pos_y, -pEm->Pos_z, Vec_y, -Vec_z);
  Sa = (Add_dir + (Dir - pEm->Cdir_x)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    pEm->Cdir_x = Dir;
  } else {
    pEm->Cdir_x -= Add_dir;
    if (Sa <= 0x800) {
      pEm->Cdir_x = Add_dir + Add_dir + pEm->Cdir_x;
    }
  }
}

static void Em37_ob_at(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP;

  pP = &pEm->pSin_parts_ptr[1];
  pEm->Atd[0].X = pP->Workm.t[0];
  pEm->Atd[0].Y = pP->Workm.t[1];
  pEm->Atd[0].Z = pP->Workm.t[2];
  pP--;
  pEm->Atd[1].X = pP->Workm.t[0];
  pEm->Atd[1].Y = pP->Workm.t[1];
  pEm->Atd[1].Z = pP->Workm.t[2];
  Sv.vx = pEm->Atd[1].X - pEm->Atd[0].X;
  Sv.vy = pEm->Atd[1].Y - pEm->Atd[0].Y;
  Sv.vz = pEm->Atd[1].Z - pEm->Atd[0].Z;
  pEm->Atd[2].X = pEm->Atd[0].X + (Sv.vx >> 2);
  pEm->Atd[2].Y = pEm->Atd[0].Y + (Sv.vy >> 2);
  pEm->Atd[2].Z = pEm->Atd[0].Z + (Sv.vz >> 2);
  pEm->Atd[3].X = pEm->Atd[0].X + (Sv.vx >> 1);
  pEm->Atd[3].Y = pEm->Atd[0].Y + (Sv.vy >> 1);
  pEm->Atd[3].Z = pEm->Atd[0].Z + (Sv.vz >> 1);
  pEm->At_em_no = 255;
  EM37_FP(pEm)->etc_flg &= ~6;
  EM37_FP(pEm)->etc_flg |= Oba_ck_hit(PL, pEm) << 1;
}

static void Em37_ob_at1(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  ENEMY_WORK *pO;
  PARTS_W *pT;

  pO = G.pEnemy[EM37_FP(pEm)->No - 1];
  pT = &G.pEnemy[EM37_FP(pEm)->No - 1]->pSin_parts_ptr[3];
  pEm->Atd[0].X = pT->Workm.t[0];
  pEm->Atd[0].Y = pT->Workm.t[1];
  pEm->Atd[0].Z = pT->Workm.t[2];
  pT--;
  pEm->Atd[1].X = pT->Workm.t[0];
  pEm->Atd[1].Y = pT->Workm.t[1];
  pEm->Atd[1].Z = pT->Workm.t[2];
  pT--;
  pEm->Atd[2].X = pT->Workm.t[0];
  pEm->Atd[2].Y = pT->Workm.t[1];
  pEm->Atd[2].Z = pT->Workm.t[2];
  Sv.vx = pEm->Atd[1].X - pEm->Atd[2].X;
  Sv.vy = pEm->Atd[1].Y - pEm->Atd[2].Y;
  Sv.vz = pEm->Atd[1].Z - pEm->Atd[2].Z;
  pEm->Atd[3].X = pEm->Atd[2].X + (Sv.vx >> 1);
  pEm->Atd[3].Y = pEm->Atd[2].Y + (Sv.vy >> 1);
  pEm->Atd[3].Z = pEm->Atd[2].Z + (Sv.vz >> 1);
  pEm->At_em_no = 255;
  EM37_FP(pO)->etc_flg &= ~6;
  EM37_FP(pO)->etc_flg |= Oba_ck_hit(pEm, PL) * 6;
}

static ENEMY_WORK *EM37_Set_enemy_work(ulong Id, ENEMY_WORK *pMoto) {
  long i;
  ENEMY_WORK *pEm;
  ENEMY_WORK **ppEm;
  GLOBAL *pG;
  ulong Mem_top;
  long Flg;
  long Dummy;
  ENEMY_WORK **ppOld;

  Flg = 0;
  Dummy = 0;
  pG = &G;
  i = 32;
  pEm = 0;
  ppEm = &pG->pEnemy[2];
  do {
    if (!((*ppEm)->Be_flg & BE_ACTIVE)) {
      pEm = *ppEm;
      break;
    }
    ppEm++;
  } while (--i != 0);
  if (ppEm >= pG->ppEnemy_end) {
    ppOld = pG->ppEnemy_end;
    pG->ppEnemy_end = ppEm + 1;
    Flg = 1;
  }
  Mem_top = (ulong)pG->pFree_work;
  *ppEm = (ENEMY_WORK *)Mem_top;
  pEm = *ppEm;
  Mem_top += 0x248;
  pG->Enemy_num++;
  pEm->pSa_dat = pMoto->pSa_dat;
  pEm->pSeq_t_ptr = pMoto->pSeq_t_ptr;
  pEm->pKan_t_ptr = pMoto->pKan_t_ptr;
  pEm->pSub0_seq_t_ptr = pMoto->pSub0_seq_t_ptr;
  pEm->pSub0_kan_t_ptr = pMoto->pSub0_kan_t_ptr;
  pEm->pSub1_seq_t_ptr = pMoto->pSub1_seq_t_ptr;
  pEm->pSub1_kan_t_ptr = pMoto->pSub1_kan_t_ptr;
  pEm->pRoom_seq_t_ptr = pMoto->pRoom_seq_t_ptr;
  pEm->pRoom_kan_t_ptr = pMoto->pRoom_kan_t_ptr;
  pEm->pTmd = Mem_top + 0xc;
  Mem_top = Tmd_copy(pMoto->pTmd, Mem_top);
  pEm->Poly_rgb = 0x808080;
  pEm->Model_type = pMoto->Model_type;
  pEm->Clut = pMoto->Clut;
  pEm->Tpage = pMoto->Tpage;
  pEm->pTmd2 = pEm->pTmd + 0x1c;
  pEm->Id = pMoto->Id;
  pEm->Type = pMoto->Type;
  pEm->nFloor = pMoto->nFloor;
  pEm->Ground = pMoto->Ground;
  pEm->pTbefore_func = pMoto->pTbefore_func;
  pEm->pTafter_func = pMoto->pTafter_func;
  pEm->Sc_id = pMoto->Sc_id;
  pEm->Atd[0] = pMoto->Atd[0];
  pEm->Atd[1] = pMoto->Atd[1];
  pEm->Atd[2] = pMoto->Atd[2];
  pEm->Super_matrix = pMoto->Super_matrix;
  pEm->Super_vector = pMoto->Super_vector;
  pEm->pSuper = pMoto->pSuper;
  pEm->Old_x = pMoto->Old_x;
  pEm->Old_y = pMoto->Old_y;
  pEm->Old_z = pMoto->Old_z;
  pEm->Size = pMoto->Size;
  pEm->Em_set_flg = pMoto->Em_set_flg;
  pEm->nOba = pMoto->nOba;
  pEm->Pos_x = pMoto->Pos_x;
  pEm->Pos_y = pMoto->Pos_y;
  pEm->Pos_z = pMoto->Pos_z;
  pEm->Cdir_x = 0;
  pEm->Cdir_y = 0;
  pEm->Cdir_z = 0;
  *(ulong *)&pEm->M[0][0] = Swap_half32(0x1000);
  *(ulong *)&pEm->M[0][2] = Swap_half32(0);
  *(ulong *)&pEm->M[1][1] = Swap_half32(0x1000);
  *(ulong *)&pEm->M[2][0] = Swap_half32(0);
  *(ulong *)&pEm->M[2][2] = Swap_half32(0x1000);
  pEm->Be_flg = BE_ACTIVE;
  pEm->Work_no = i;
  SET_ROUTINE(pEm, 0, 0, 0, 0);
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
  pEm->Root_ck_cnt = pG->Enemy_num & 7;
  pEm->pTbefore_func = 0;
  pEm->pTafter_func = 0;
  pEm->pOn_om = 0;
  Mem_top = PartsWork_set(pEm, Mem_top);
  pG->pFree_work = (uchar *)Mem_top;
  return pEm;
}

static void Em37_hari_quake(ENEMY_WORK *pEm) {
  EM36_FP(G.pEnemy[2])->Q0_t &= ~(2 << EM37_FP(pEm)->No);
  if (EM37_FP(pEm)->Q_timer) {
    EM37_FP(pEm)->Q_timer--;
    EM36_FP(G.pEnemy[2])->Q0_t |= 2 << EM37_FP(pEm)->No;
    Rumble_set(3, 0x82, 0);
    Rumble_ramp(25, 0x82, 0, 3);
  }
}
