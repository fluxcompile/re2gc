#include "enemy.h"
#include "byteorder.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"
#include "libgte.h"
#include "om.h"
#include "sca.h"
#include "sound.h"
#include "spl.h"
#include "sub.h"

/* Sub player AI: Ada and Sherry following the player. */

#define AIDA_MV_IDLE 0
#define AIDA_MV_WALK 1
#define AIDA_MV_RUN 2
#define AIDA_MV_MAKE_WAY 3
#define AIDA_MV_FACE_PLAYER 4
#define AIDA_MV_SHOOT 5
#define AIDA_MV_ALIGN 11
#define AIDA_MV_BACK_STEP 12
#define AIDA_MV_FACE_DEST 13

#define SPL_MOT_DIE_FACE_DOWN 2
#define SPL_MOT_STAGGER_BACK 3
#define SPL_MOT_DAMAGE 5
#define SPL_MOT_CROUCH 6
#define SPL_MOT_BACK_WALK_HURT 9

#define SPL_SUB0_MOT_WALK 0
#define SPL_SUB0_MOT_RUN 1
#define SPL_SUB0_MOT_IDLE 2
#define SPL_SUB0_MOT_WALK_CAUTION 3
#define SPL_SUB0_MOT_RUN_CAUTION 4
#define SPL_SUB0_MOT_IDLE_CAUTION 5
#define SPL_SUB0_MOT_WALK_DANGER 6
#define SPL_SUB0_MOT_RUN_DANGER 7
#define SPL_SUB0_MOT_IDLE_DANGER 8

#define ADA_SUB0_MOT_RAISE_GUN 9
#define ADA_SUB0_MOT_FIRE 10
#define ADA_SUB0_MOT_AIM 11
#define ADA_SUB0_MOT_FIRE_UP 12
#define ADA_SUB0_MOT_AIM_UP 13
#define ADA_SUB0_MOT_FIRE_DOWN 14
#define ADA_SUB0_MOT_AIM_DOWN 15
#define ADA_SUB0_MOT_RELOAD 16

#define SHERRY_SUB0_MOT_TURN_RIGHT 9
#define SHERRY_SUB0_MOT_TURN_LEFT 11

#define SPL_ROOM_MOT_ASCEND_START 0
#define SPL_ROOM_MOT_DESCEND_START 3
#define SPL_ROOM_MOT_CLIMB_UP 6
#define SPL_ROOM_MOT_JUMP_DOWN 7
#define SPL_ROOM_MOT_FALL 8
#define SPL_ROOM_MOT_LAND 9

typedef struct { ushort v[3]; } PL_TAIKI_MOT_T;
typedef struct { uchar v[3]; } PL_RUN_MOT_T;
typedef struct { uchar v[3]; } PL_BACKWALK_MOT_T;

void Aida_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_Move_type0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_em10_at00_pl(ENEMY_WORK *pEm, ulong Type);
void Aida_em10_at00_spl(ENEMY_WORK *pEm, ulong Type);
void Aida_em25_at00_pl(ENEMY_WORK *pEm, ulong Type);
void Aida_em25_at00_spl(ENEMY_WORK *pEm, ulong Type);
void Aida_em26_at00_pl(ENEMY_WORK *pEm, ulong Type);
void Aida_em26_at00_spl(ENEMY_WORK *pEm, ulong Type);
void Aida_mv00_br(ENEMY_WORK *pEm);
void Aida_mv00_br_1(ENEMY_WORK *pEm);
void Aida_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_em10_at01(ENEMY_WORK *pEm, ulong Type);
void Aida_em25_at01(ENEMY_WORK *pEm, ulong Type);
void Aida_em26_at01(void);
void Aida_mv01_br(ENEMY_WORK *pEm);
void Aida_mv01_br_1(ENEMY_WORK *pEm);
void Aida_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv02_br(ENEMY_WORK *pEm);
void Aida_mv02_br_1(ENEMY_WORK *pEm);
void Aida_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv03_br(ENEMY_WORK *pEm);
void Aida_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv04_br(ENEMY_WORK *pEm);
void Aida_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv05_br(ENEMY_WORK *pEm);
void Aida_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv05_w1(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv05_w1_t0_br(ENEMY_WORK *pEm);
void Aida_mv05_w1_t0(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em_parent_routine_set(ENEMY_WORK *pEm);
void Aida_mv05_w1_t1_br(ENEMY_WORK *pEm);
void Aida_mv05_w1_t1(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv05_w1_t2_br(void);
void Aida_mv05_w1_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv05_w1_t3_br(ENEMY_WORK *pEm);
void Aida_mv05_w1_t3(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv05_w1_t4_br(void);
void Aida_mv05_w1_t4(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv05_w1_t5_br(void);
void Aida_mv05_w1_t5(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv06_br(ENEMY_WORK *pEm);
void Aida_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv07_br(ENEMY_WORK *pEm);
void Aida_mv08_br(ENEMY_WORK *pEm);
void Aida_mv09_br(ENEMY_WORK *pEm);
void Aida_mv0a_br(ENEMY_WORK *pEm);
void Aida_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv0b_br(ENEMY_WORK *pEm);
void Aida_mv0b_br_1(ENEMY_WORK *pEm);
void Aida_mv0c_br(ENEMY_WORK *pEm);
void Aida_mv0c_br_1(ENEMY_WORK *pEm);
void Aida_mv0d_br(ENEMY_WORK *pEm);
void Sherry_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_Move_type0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_mv00_br(ENEMY_WORK *pEm);
void Sherry_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Sherry_mv01_br(ENEMY_WORK *pEm);
void Sherry_mv02_br(ENEMY_WORK *pEm);
void Sherry_mv06_br(ENEMY_WORK *pEm);
void Sherry_mv0b_br(ENEMY_WORK *pEm);
void Sherry_mv0c_br(ENEMY_WORK *pEm);
ulong Spl_soba_pos_set(short ll, short dir, short dir2, SVECTOR *pPos);
void Spl_enemy_ck(ENEMY_WORK *pEm);
ulong Spl_em_pos_ck(ENEMY_WORK *pEm, ulong Lim);
ENEMY_WORK *Spl_em_cdir_ck(ENEMY_WORK *pEm);
ENEMY_WORK *Spl_pllock_get(ENEMY_WORK *pEm, ENEMY_WORK *pYo);

short Spl_r_pos[2][6] = {{0x3E8, 0x514, -0x514, 0x320, 0x780, 0x780}, {0x2BC, 0x44C, -0x44C, 0x258, 0x880, 0x780}};
void (*Aida_Move_type[11])() = {
  Aida_Move_type00, Aida_Move_type01, Aida_Move_type02, Aida_Move_type03, Aida_Move_type04, Aida_Move_type05,
  Aida_Move_type06, Aida_Move_type07, Aida_Move_type08, Aida_Move_type09, Aida_Move_type0a
};
uchar Aida_St_pos[11] = {0, 0, 0, 2, 2, 0, 0, 2, 2, 2, 2};
uchar Spl_pos_ck_timer = 15;
void (*Aida_mv_br_type00[14])() = {
  Aida_mv00_br, Aida_mv01_br_1, Aida_mv02_br_1, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br_1, Aida_mv0d_br
};
void (*Aida_mv_type00[14])() = {
  Aida_mv00, Aida_mv01, Aida_mv02, Aida_mv03, Aida_mv04, Aida_mv05, Aida_mv06, Aida_mv07, Aida_mv08, Aida_mv09,
  Aida_mv0a, Aida_mv04, Aida_mv03, Aida_mv04
};
void (*Aida_mv_br_type01[14])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br, Aida_mv0d_br
};
void (*Aida_mv_br_type02[14])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br, Aida_mv0d_br
};
void (*Aida_mv_br_type03[14])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br
};
void (*Aida_mv_br_type04[14])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br
};
void (*Aida_mv_br_type05[14])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br, Aida_mv0d_br
};
void (*Aida_mv_br_type06[14])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br, Aida_mv0c_br, Aida_mv0d_br
};
void (*Aida_mv_br_type07[14])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br
};
void (*Aida_mv_br_type08[14])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br
};
void (*Aida_mv_br_type09[14])() = {
  Aida_mv00_br_1, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br
};
void (*Aida_mv_br_type0a[14])() = {
  Aida_mv00_br, Aida_mv01_br, Aida_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Aida_mv06_br, Aida_mv07_br,
  Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Aida_mv0b_br_1, Aida_mv0c_br, Aida_mv0d_br
};
uchar E_A_at_tbl[48] = {
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  0, 0, 0, 0, 0, 0, 0, 0, 0
};
void (*Aida_em_at00_pl[3])() = {Aida_em10_at00_pl, Aida_em25_at00_pl, Aida_em26_at00_pl};
void (*Aida_em_at00_spl[3])() = {Aida_em10_at00_spl, Aida_em25_at00_spl, Aida_em26_at00_spl};
void (*Aida_em_at01[3])() = {Aida_em10_at01, Aida_em25_at01, Aida_em26_at01};
void (*Aida_mv05_w1_br_tbl[6])() = {Aida_mv05_w1_t0_br, Aida_mv05_w1_t1_br, Aida_mv05_w1_t2_br,
                                                   Aida_mv05_w1_t3_br, Aida_mv05_w1_t4_br, Aida_mv05_w1_t5_br};
void (*Aida_mv05_w1_tbl[6])() = {Aida_mv05_w1_t0, Aida_mv05_w1_t1, Aida_mv05_w1_t2, Aida_mv05_w1_t3, Aida_mv05_w1_t4,
                                 Aida_mv05_w1_t5};
void (*Aida_em_at05[2])() = {Em_parent_routine_set, Em_parent_routine_set};
ENEMY_WORK *pSpl_near_em[3];
short Em_dir[3];
ushort Em_l[3];

void Spl_Root_ck_sys(ENEMY_WORK *pEm) {
  VECTOR Tv0;
  SVECTOR Sv0;
  ulong Type;
  long Dx;
  long Dz;

  Type = 0;
  if (pEm->Id == SPL_SHERRY || pEm->Id == SPL_SHERRY2) {
    Type = 1;
  }
  if (!(G.Status_flg & STAT_SUB_PLAYER) || pEm != G.pEnemy[1]) {
    Tv0.vx = pEm->Sce_free2;
    Tv0.vz = pEm->Sce_free3;
    Tv0.vy = 0;
    Root_ck(pEm, &Tv0, 0, 0);
    return;
  }
  switch (SPL_FP(pEm)->Move_flg & MOVEF_ST_POS_MASK) {
    case 0:
      Spl_soba_pos_set(Spl_r_pos[Type][0], Spl_r_pos[Type][1], Spl_r_pos[Type][2], &Sv0);
      Tv0.vx = Sv0.vx;
      SPL_FP(pEm)->Dest_x = Tv0.vx;
      Tv0.vy = Sv0.vy;
      Tv0.vz = Sv0.vz;
      SPL_FP(pEm)->Dest_z = Tv0.vz;
      break;
    case 1:
      Tv0.vx = SPL_FP(pEm)->Dest_x;
      Tv0.vy = 0;
      Tv0.vz = SPL_FP(pEm)->Dest_z;
      break;
    case 2:
      Spl_soba_pos_set(Spl_r_pos[Type][3], Spl_r_pos[Type][4], Spl_r_pos[Type][5], &Sv0);
      Tv0.vx = Sv0.vx;
      SPL_FP(pEm)->Dest_x = Tv0.vx;
      Tv0.vy = Sv0.vy;
      Tv0.vz = Sv0.vz;
      SPL_FP(pEm)->Dest_z = Tv0.vz;
      break;
  }
  if ((uchar)Guide_check(Tv0.vx, Tv0.vz) == 0xff) {
    SPL_FP(pEm)->Dest_x = PL->Pos_x;
    SPL_FP(pEm)->Dest_z = PL->Pos_z;
    Tv0.vx = PL->Pos_x;
    Tv0.vz = PL->Pos_z;
  }
  Root_ck(pEm, &Tv0, 0, 0);
  pEm->pEnemy_neck = (ulong *)PL;
  Dx = pEm->Pos_x - SPL_FP(pEm)->Dest_x;
  Dz = pEm->Pos_z - SPL_FP(pEm)->Dest_z;
  SPL_FP(pEm)->Dest_ll = SquareRoot0(Dx * Dx + Dz * Dz);
}

void Spl_Auto(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->At_em_flg & 0x8000) {
    SPL_FP(pEm)->Em_pos_flg++;
    SPL_FP(pEm)->Em_pos_flg &= 0x7f;
    if (SPL_FP(pEm)->Em_pos_flg > 60) {
      SPL_FP(pEm)->Em_pos_flg |= 0x80;
    }
  } else {
    SPL_FP(pEm)->Em_pos_flg = 0;
  }
  if (SPL_FP(pEm)->Wait_timer) {
    SPL_FP(pEm)->Wait_timer--;
  }
  if (pEm->Id == SPL_SHERRY || pEm->Id == SPL_SHERRY2) {
    Sherry_move(pEm, Kan, Seq);
  } else {
    Aida_move(pEm, Kan, Seq);
  }
}

void Aida_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Type;

  Spl_enemy_ck(pEm);
  if (Spl_pos_ck_timer == 0) {
    Type = pEm->Type & 0xf;
    pEm->Type &= 0xff00;
    pEm->Type |= Spl_em_pos_ck(pEm, 3000);
    SPL_FP(pEm)->Move_flg &= ~MOVEF_TYPE_CHANGED;
    if (Type != (pEm->Type & 0xf)) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_ST_POS_MASK;
      SPL_FP(pEm)->Move_flg |= Aida_St_pos[pEm->Type & 0xf];
      SPL_FP(pEm)->Move_flg |= MOVEF_TYPE_CHANGED;
    }
    Spl_pos_ck_timer = 15;
  } else {
    Spl_pos_ck_timer--;
  }
  (*Aida_Move_type[pEm->Type & 0xf])(pEm, Kan, Seq);
}

void Aida_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type00[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type01[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type02[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type03[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type04[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type05[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type06[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type07[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type08[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type09[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_Move_type0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv_br_type0a[pEm->Routine_1])(pEm);
  (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
}

void Aida_em10_at00_pl(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (SPL_FP(pEm)->Wait_timer) {
    return;
  }
  if ((Type & 0xf) == 10) {
    pTa = Spl_em_cdir_ck(pEm);
    if (pTa) {
      if (pTa->Life < 0 || (pTa->Type & TYPE_NO_TARGET)) {
        pTa = Spl_pllock_get(pEm, pTa);
      }
    }
  }
  if (!pTa) {
    return;
  }
  if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    pEm->Status_flg &= ~ACT_AIM_MASK;
    pEm->Status_flg |= ACT_AIM_LEVEL;
  } else if (pTa->Life >= 0 && (pTa->Type & 1) && (pTa->Be_flg & BE_JTG_LOW)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    pEm->Status_flg &= ~ACT_AIM_MASK;
    pEm->Status_flg |= ACT_AIM_DOWN;
  }
}

void Aida_em10_at00_spl(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (SPL_FP(pEm)->Wait_timer) {
    return;
  }
  if (pTa) {
    if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET)) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_LEVEL;
      return;
    } else if (pTa->Life >= 0 && (pTa->Type & 1) && (pTa->Be_flg & BE_JTG_LOW)) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_DOWN;
    }
  }
  pTa = pSpl_near_em[1];
  L = Em_l[1];
  if (pTa && pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && L < 3000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    pEm->Status_flg &= ~ACT_AIM_MASK;
    pEm->Status_flg |= ACT_AIM_LEVEL;
    return;
  }
}

void Aida_em25_at00_pl(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa;
  ulong L;
  short Dy;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if ((Type & 0xf) == 10) {
    pTa = Spl_em_cdir_ck(pEm);
    if (pTa) {
      if (pTa->Life < 0) {
        pTa = Spl_pllock_get(pEm, pTa);
      }
    }
  }
  if (!pTa) {
    return;
  }
  Dy = pTa->Pos_y - pEm->Pos_y;
  if (pTa->Life >= 0 && L < 1500 && Dy > -5000 && Dy < 2000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    pEm->Status_flg &= ~ACT_AIM_MASK;
    pEm->Status_flg |= ACT_AIM_LEVEL;
    if (Dy < -2000 && Dy > -5000) {
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_UP;
    }
    if (Dy < 2000 && Dy > -500) {
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_DOWN;
    }
    return;
  }
}

void Aida_em25_at00_spl(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa;
  ulong L;
  short Dy;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (pTa) {
    Dy = pTa->Pos_y - pEm->Pos_y;
    if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && Dy > -5000 && Dy < 2000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
      pEm->pEnemy_ptr = pTa;
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_LEVEL;
      Dy = pTa->Pos_y - pEm->Pos_y;
      if (Dy < -2000 && Dy > -5000) {
        pEm->Status_flg &= ~ACT_AIM_MASK;
        pEm->Status_flg |= ACT_AIM_UP;
      }
      if (Dy < 2000 && Dy > -500) {
        pEm->Status_flg &= ~ACT_AIM_MASK;
        pEm->Status_flg |= ACT_AIM_DOWN;
      }
      return;
    }
  }
  pTa = pSpl_near_em[1];
  L = Em_l[1];
  if (!pTa) {
    return;
  }
  Dy = pTa->Pos_y - pEm->Pos_y;
  if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && L < 2000 && Dy > -5000 && Dy < 2000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    pEm->Status_flg &= ~ACT_AIM_MASK;
    pEm->Status_flg |= ACT_AIM_LEVEL;
    if (Dy < -2000 && Dy > -5000) {
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_UP;
    }
    if (Dy < 2000 && Dy > -500) {
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_DOWN;
    }
    return;
  }
}

void Aida_em26_at00_pl(ENEMY_WORK *pEm, ulong Type) {
}

void Aida_em26_at00_spl(ENEMY_WORK *pEm, ulong Type) {
}

void Aida_mv00_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;
  ulong Flg;
  long Ck;

  if (!pEm->Routine_2) {
    Ck = pEm->Life;
    Ck <<= 12;
    Ck /= pEm->Max_life;
    pEm->D_life_u = 0;
    if (G.Partner_poison & 1) {
      pEm->D_life_u = 1;
    }
    if (Ck < 2000) {
      pEm->D_life_u = 1;
    }
    if (Ck < 800) {
      pEm->D_life_u = 2;
    }
  }
  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (pTa && (G.Room_player_flg & ROOM_PL_SHOT)) {
    (*Aida_em_at00_pl[E_A_at_tbl[pTa->Id - 16]])(pEm, pEm->Type);
  }
  Flg = Goto00_ck(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, 0x400);
  if (SPL_FP(pEm)->Move_flg & MOVEF_TYPE_CHANGED) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_STEP, 0, 0);
    }
    return;
  }
  if ((pEm->Type & 0xf) == 10 && SPL_FP(pEm)->Dest_ll > 500) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_STEP, 0, 0);
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 3000) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_STEP, 0, 0);
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 6000) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    return;
  }
  if (pEm->L_pl < 4000 && PL->Routine_1 == PL_MV_RUN && !Cdir_ck2(pEm, PL) &&
      !Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x200)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
    return;
  }
  if (pEm->L_pl < 1000 && PL->Routine_1 == PL_MV_WALK && !Cdir_ck2(pEm, PL) &&
      !Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x200)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
    return;
  }
}

void Aida_mv00_br_1(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;
  ulong Flg;
  long Ck;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (!pEm->Routine_2) {
    Ck = pEm->Life;
    Ck <<= 12;
    Ck /= pEm->Max_life;
    pEm->D_life_u = 0;
    if (G.Partner_poison & 1) {
      pEm->D_life_u = 1;
    }
    if (Ck < 2000) {
      pEm->D_life_u = 1;
    }
    if (Ck < 800) {
      pEm->D_life_u = 2;
    }
  }
  if (pTa) {
    (*Aida_em_at00_spl[E_A_at_tbl[pTa->Id - 16]])(pEm, pEm->Type);
  }
  Flg = Goto00_ck(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, 0x400);
  if (SPL_FP(pEm)->Dest_ll > 3000) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_STEP, 0, 0);
    }
    return;
  } else if (SPL_FP(pEm)->Dest_ll > 6000) {
    if (!Flg) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    return;
  }
}

void Aida_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PL_TAIKI_MOT_T Pl_taiki_mot = {{SPL_SUB0_MOT_IDLE, SPL_SUB0_MOT_IDLE_CAUTION, SPL_SUB0_MOT_IDLE_DANGER}};

  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(Pl_taiki_mot.v[pEm->D_life_u] + 0x70000);
      pEm->Routine_2 = 1;
    case 1:
      (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, JOINT_BLEND(8));
      break;
  }
}

void Aida_em10_at01(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (SPL_FP(pEm)->Wait_timer) {
    return;
  }
  if (!pTa) {
    return;
  }
  if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && L < 2500) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    pEm->Status_flg &= ~ACT_AIM_MASK;
    pEm->Status_flg |= ACT_AIM_LEVEL;
    return;
  }
  if (pTa->Life >= 0 && (pTa->Type & 1) && (pTa->Be_flg & BE_JTG_LOW)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    pEm->Status_flg &= ~ACT_AIM_MASK;
    pEm->Status_flg |= ACT_AIM_DOWN;
  }
}

void Aida_em25_at01(ENEMY_WORK *pEm, ulong Type) {
  ENEMY_WORK *pTa;
  ulong L;
  short Dy;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (!pTa) {
    return;
  }
  Dy = pTa->Pos_y - pEm->Pos_y;
  if (pTa->Life >= 0 && !(pTa->Type & TYPE_NO_TARGET) && L < 2500 && Dy > -5000 && Dy < 2000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_SHOOT, 0, 0);
    pEm->pEnemy_ptr = pTa;
    pEm->Status_flg &= ~ACT_AIM_MASK;
    pEm->Status_flg |= ACT_AIM_LEVEL;
    if (Dy < -2000 && Dy > -5000) {
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_UP;
    }
    if (Dy < 2000 && Dy > -500) {
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_DOWN;
    }
    return;
  }
}

void Aida_em26_at01(void) {
}

void Aida_mv01_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if ((pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && (SPL_FP(pEm)->Sake_timer++, SPL_FP(pEm)->Sake_timer > 60)) {
    SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
    SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 0x880 - ((Rnd() >> (Rnd() & 3)) & 1) * 0x100;
    SPL_FP(pEm)->Sake_timer = 30;
    return;
  }
  if (!(pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if ((SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && SPL_FP(pEm)->Sake_timer) {
    Goto01(pEm, SPL_FP(pEm)->Sake_dir, 40);
    SPL_FP(pEm)->Sake_timer--;
    if (SPL_FP(pEm)->Sake_timer == 0) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    }
    return;
  }
  if (pTa) {
    if (pEm->D_life_u) {
      (*Aida_em_at01[E_A_at_tbl[pTa->Id - 16]])(pEm, pEm->Type);
    }
  }
  if (pTa && L < 2000 && pEm->L_pl > L) {
    (*Aida_em_at01[E_A_at_tbl[pTa->Id - 16]])(pEm, pEm->Type);
  }
  if (SPL_FP(pEm)->Dest_ll < 300) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
  } else if (SPL_FP(pEm)->Dest_ll > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
  } else if (SPL_FP(pEm)->Dest_ll < 2000 && PL->Routine_1 == PL_MV_RUN &&
             !Cdir_ck2(pEm, PL)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
  } else {
    if (L < 1500 && !Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 1200) && !(pEm->Sca_info & 1)) {
      Goto00(pEm, pTa->Pos_x, pTa->Pos_z, -40);
    } else {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
    }
    Oma_Spl_updown_ck(pEm);
  }
}

void Aida_mv01_br_1(ENEMY_WORK *pEm) {
  if ((pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && (SPL_FP(pEm)->Sake_timer++, SPL_FP(pEm)->Sake_timer > 60)) {
    SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
    SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 0x880 - ((Rnd() >> (Rnd() & 3)) & 1) * 0x100;
    SPL_FP(pEm)->Sake_timer = 30;
    return;
  }
  if (!(pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if ((SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && SPL_FP(pEm)->Sake_timer) {
    Goto01(pEm, SPL_FP(pEm)->Sake_dir, 40);
    SPL_FP(pEm)->Sake_timer--;
    if (SPL_FP(pEm)->Sake_timer == 0) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll < 300) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
  } else if (SPL_FP(pEm)->Dest_ll > 5000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
  } else if (SPL_FP(pEm)->Dest_ll < 2000 && PL->Routine_1 == PL_MV_RUN &&
             !Cdir_ck2(pEm, PL)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
    Oma_Spl_updown_ck(pEm);
  }
}

void Aida_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PL_WALK_MOT_T Pl_walk_mot = {{SPL_SUB0_MOT_WALK, SPL_SUB0_MOT_WALK_CAUTION, SPL_SUB0_MOT_WALK_DANGER}};

  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(Pl_walk_mot.v[pEm->D_life_u] + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 60;
      pEm->Timer1 = 60;
    case 1:
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, JOINT_BLEND(8));
      if (Get_le32(pEm->pNow_seq) & SEQF_STEP) {
        Snd_se_walk(0, ((Get_le32(pEm->pNow_seq) & SEQF_OTHER_FOOT) >> 13) * 3 + 4, pEm);
      }
      if (SPL_FP(pEm)->Dest_ll < 1500 && (pEm->Sca_info & 1)) {
        pEm->Timer0--;
        if (pEm->Timer0 == 0) {
          SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_PLAYER, 0, 0);
        }
      } else {
        pEm->Timer0 = 60;
      }
      if (pEm->L_pl < 1500) {
        pEm->Timer1--;
        if (pEm->Timer1 == 0) {
          SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_PLAYER, 0, 0);
        }
      } else {
        pEm->Timer1 = 60;
      }
      break;
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

void Aida_mv02_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if ((pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && (SPL_FP(pEm)->Sake_timer++, SPL_FP(pEm)->Sake_timer > 60)) {
    SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
    SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 0x880 - ((Rnd() >> (Rnd() & 3)) & 1) * 0x100;
    SPL_FP(pEm)->Sake_timer = 15;
    return;
  }
  if (!(pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if ((SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && SPL_FP(pEm)->Sake_timer) {
    Goto01(pEm, SPL_FP(pEm)->Sake_dir, 80);
    SPL_FP(pEm)->Sake_timer--;
    if (SPL_FP(pEm)->Sake_timer == 0) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll < 3000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    return;
  }
  if (L < 2000 && !Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 0x400) && !(pEm->Sca_info & 1)) {
    Goto00(pEm, pTa->Pos_x, pTa->Pos_z, -56);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 56);
  }
  Oma_Spl_updown_ck(pEm);
}

void Aida_mv02_br_1(ENEMY_WORK *pEm) {
  if ((pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && (SPL_FP(pEm)->Sake_timer++, SPL_FP(pEm)->Sake_timer > 60)) {
    SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
    SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 0x880 - ((Rnd() >> (Rnd() & 3)) & 1) * 0x100;
    SPL_FP(pEm)->Sake_timer = 15;
    return;
  }
  if (!(pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if ((SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && SPL_FP(pEm)->Sake_timer) {
    Goto01(pEm, SPL_FP(pEm)->Sake_dir, 80);
    SPL_FP(pEm)->Sake_timer--;
    if (SPL_FP(pEm)->Sake_timer == 0) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll < 3000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 56);
    Oma_Spl_updown_ck(pEm);
  }
}

void Aida_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PL_RUN_MOT_T Pl_run_mot = {{SPL_SUB0_MOT_RUN, SPL_SUB0_MOT_RUN_CAUTION, SPL_SUB0_MOT_RUN_DANGER}};

  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(Pl_run_mot.v[pEm->D_life_u] + 0x70000);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
      (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, JOINT_BLEND(8));
      if (Get_le32(pEm->pNow_seq) & SEQF_STEP) {
        Snd_se_walk(1, ((Get_le32(pEm->pNow_seq) & SEQF_OTHER_FOOT) >> 13) * 3 + 4, pEm);
      }
      break;
  }
  if (pEm->Hokan_flg) {
    pEm->Spd_x >>= 1;
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

void Aida_mv03_br(ENEMY_WORK *pEm) {
  if (pEm->Routine_2 == 0) {
    pEm->Timer1 = Goto00_ck(PL, pEm->Pos_x, pEm->Pos_z, 1) * 0x60;
    if (pEm->Timer1 == 0) {
      pEm->Timer1 = 0x60;
    }
    pEm->Timer2 = 0;
  }
  if (Goto01_ck(pEm, PL->Cdir_y, 0x200) == 0 && pEm->Timer2 > 5) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  }
  if (pEm->Timer2 > 0x78) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  }
  pEm->Cdir_y += pEm->Timer1;
}

void Aida_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PL_BACKWALK_MOT_T Pl_backwalk_mot = {{SPL_MOT_BACK_WALK, SPL_MOT_BACK_WALK_HURT, SPL_MOT_BACK_WALK_HURT}};

  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(Pl_backwalk_mot.v[pEm->D_life_u] + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
      pEm->Timer1 = Goto00_ck(PL, pEm->Pos_x, pEm->Pos_z, 1) << 7;
      if (!pEm->Timer1) {
        pEm->Timer1 = 0x80;
      }
      pEm->Timer0 = 60;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      if (Get_le32(pEm->pNow_seq) & SEQF_STEP) {
        Snd_se_walk(0, ((Get_le32(pEm->pNow_seq) & SEQF_OTHER_FOOT) >> 13) * 3 + 4, pEm);
      }
      pEm->Timer2++;
      break;
  }
  if (pEm->Hokan_flg) {
    pEm->Spd_x >>= 1;
  }
  Add_speedXZ(pEm, 0);
}

void Aida_mv04_br(ENEMY_WORK *pEm) {
  if (!Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x50)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  } else {
    Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x50);
  }
}

void Aida_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PL_WALK_MOT_T Pl_rot_mot = {{SPL_SUB0_MOT_WALK, SPL_SUB0_MOT_WALK_CAUTION, SPL_SUB0_MOT_WALK_DANGER}};

  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(Pl_rot_mot.v[pEm->D_life_u] + 0x70000);
      pEm->Routine_2 = 1;
      *(ulong *)&pEm->Spd_x = 0;
      pEm->Spd_z = 0;
    case 1:
      (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, JOINT_BLEND(8));
      if (Get_le32(pEm->pNow_seq) & SEQF_STEP) {
        Snd_se_walk(0, ((Get_le32(pEm->pNow_seq) & SEQF_OTHER_FOOT) >> 13) * 3 + 4, pEm);
      }
  }
}

void Aida_mv05_br(ENEMY_WORK *pEm) {
  (*Aida_mv05_w1_br_tbl[pEm->Routine_2])(pEm);
}

void Aida_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Aida_mv05_w1(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr);
  if (pEm->Routine_2 || !pEm->Hokan_flg) {
    Foot_set_pl(pEm, 0, 1);
  }
}

void Aida_mv05_w1(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Aida_mv05_w1_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

void Aida_mv05_w1_t0_br(ENEMY_WORK *pEm) {
}

void Aida_mv05_w1_t0(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTa;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION(pEm, ADA_SUB0_MOT_RAISE_GUN, 0, 7, 0);
      pEm->Neck_flg |= NECK_FORWARD;
      pEm->Timer3 = 6;
      SPL_FP(pEm)->Move_flg |= MOVEF_KEEP_FIRING;
      if (pEm->Water && pEm->Water < pEm->Ground) {
        Pl_water(pEm);
      }
    case 1:
      pTa = pEm->pEnemy_ptr;
      if (pTa != pEm) {
        Goto00(pEm, pTa->Pos_x, pTa->Pos_z, 216);
      }
      pEm->Routine_3 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      break;
    case 2:
      SET_ROUTINE_2_3(pEm, 1, 0);
      pEm->Hokan_flg = 7;
      break;
  }
}

void Em_parent_routine_set(ENEMY_WORK *pEm) {
  ENEMY_WORK *pP;

  pP = pEm->pEnemy_ptr;
  if (pP->Damage_cnt) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
  if (pP->Life >= 0 && !(pP->Type & TYPE_NO_TARGET)) {
    pEm->Timer3--;
    if (pEm->Timer3 >= 0) {
      SET_ROUTINE_2_3(pEm, 2, 0);
      return;
    }
    SET_ROUTINE_2_3(pEm, 2, 0);
    pEm->Timer3 = 13;
    return;
  }
  if (pP->Life >= 0 && (pP->Type & TYPE_NO_TARGET) && (pEm->Type & 1) && (pEm->Status_flg & ACT_AIM_DOWN)) {
    pEm->Timer3--;
    if (pEm->Timer3 >= 0) {
      SET_ROUTINE_2_3(pEm, 2, 0);
      return;
    }
    SET_ROUTINE_2_3(pEm, 2, 0);
    pEm->Timer3 = 13;
    return;
  }
  if (pP->Life < 0 || (pP->Type & TYPE_NO_TARGET)) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
}

void Aida_mv05_w1_t1_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;

  if (!(SPL_FP(pEm)->Move_flg & MOVEF_KEEP_FIRING)) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
  if ((pEm->Status_flg & (ACT_AIM_UP | ACT_AIM_DOWN)) && pEm->Hokan_flg) {
    return;
  }
  pTa = pEm->pEnemy_ptr;
  (*Aida_em_at05[E_A_at_tbl[pTa->Id - 0x10]])(pEm, pEm->Type);
}

void Aida_mv05_w1_t1(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort Jtg_no;
  short Gun_taiki_mot[5] = {0, ADA_SUB0_MOT_AIM_DOWN, ADA_SUB0_MOT_AIM, 0, ADA_SUB0_MOT_AIM_UP};

  Jtg_no = (pEm->Status_flg & ACT_AIM_MASK) >> 13;
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    *(ulong *)&pEm->Move_no = Swap32(Gun_taiki_mot[Jtg_no] + 0x70000);
    pEm->Timer0 = 30;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  pEm->Timer0--;
  if (pEm->Timer0 == 0) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    return;
  }
}

void Aida_mv05_w1_t2_br(void) {
}

void Aida_mv05_w1_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Gun_at_mot[5] = {0, ADA_SUB0_MOT_FIRE_DOWN, ADA_SUB0_MOT_FIRE, 0, ADA_SUB0_MOT_FIRE_UP};
  uchar Tmp_id;
  ulong Ck;
  uchar Jtg;
  SVECTOR Sv;
  PARTS_W *pP;

  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    *(ulong *)&pEm->Move_no = Swap32(Gun_at_mot[(pEm->Status_flg & ACT_AIM_MASK) >> 13] + 0x70000);
    Tmp_id = pEm->Id;
    pEm->Id = 1;
    Hand_ck(pEm, pEm->pSin_parts_ptr[14].Workm.t[1], 3);
    pEm->Id = Tmp_id;
    Jtg = pEm->Be_flg & 7;
    init_Weapon_at(pEm, &Pl_weapon_tbl[2][Gun_jtg_bit[Jtg]]);
    SPL_FP(pEm)->Move_flg &= ~MOVEF_KEEP_FIRING;
    if (pEm->Water && pEm->Water < pEm->Ground) {
      Pl_water(pEm);
    }
    pP = &pEm->pSin_parts_ptr[11];
    Sv.vx = 138;
    Sv.vy = 615;
    Sv.vz = 8;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xa, 0xe00), 0, &pP->Workm, &Sv);
    Esp[(uchar)Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0xe00), 0, &pP->Workm, &Sv)].Padd0 = 1;
  }
  Jtg = pEm->Be_flg & 7;
  Ck = Weapon_at_ck(pEm, Jtg | 0x20000, &Pl_weapon_tbl[2][Gun_jtg_bit[Jtg]]);
  if (Ck && Ck != 0xff) {
    SPL_FP(pEm)->Move_flg |= MOVEF_KEEP_FIRING;
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
    SET_ROUTINE_2_3(pEm, 1, 0);
  }
}

void Aida_mv05_w1_t3_br(ENEMY_WORK *pEm) {
}

void Aida_mv05_w1_t3(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, ADA_SUB0_MOT_RAISE_GUN, 1, 15, 0);
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_REVERSE | JOINT_BLEND(16))) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
    pEm->Neck_flg &= ~NECK_FORWARD;
    SPL_FP(pEm)->Wait_timer = 30;
  }
}

void Aida_mv05_w1_t4_br(void) {
}

void Aida_mv05_w1_t4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, ADA_SUB0_MOT_RELOAD, 0, 7, 0);
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
    SET_ROUTINE_2_3(pEm, 1, 0);
  }
  if (Get_le32(pEm->pNow_seq) & 0x100000) {
  }
  if (Get_le32(pEm->pNow_seq) & 0x200000) {
  }
}

void Aida_mv05_w1_t5_br(void) {
}

void Aida_mv05_w1_t5(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTa;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pTa = pEm->pEnemy_ptr;
      SET_MOTION(pEm, ADA_SUB0_MOT_RAISE_GUN, 3, 15, 0);
    case 1:
      pTa = pEm->pEnemy_ptr;
      Goto00(pEm, pTa->Pos_x, pTa->Pos_z, 0xd8);
      if (Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 0x10) == 0) {
        SET_ROUTINE_2_3(pEm, 1, 0);
      }
  }
}

void Aida_mv06_br(ENEMY_WORK *pEm) {
}

void Aida_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, SPL_MOT_CROUCH, 0, 7, 0);
      pEm->Routine_2 = 1;
      *(ulong *)&pEm->Spd_x = 0;
    case 1:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      break;
    case 2:
      pEm->Routine_2 = 4;
      break;
    case 4:
      SET_MOTION(pEm, SPL_MOT_CROUCH, 0, 7, 0);
      pEm->Routine_2 = 5;
    case 5:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_REVERSE | JOINT_BLEND(8));
      break;
    case 6:
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  }
}

void Aida_mv07_br(ENEMY_WORK *pEm) {
}

void Aida_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar pl_mv07_mot[2] = {SPL_ROOM_MOT_ASCEND_START, SPL_ROOM_MOT_DESCEND_START};

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, SPL_SUB0_MOT_WALK, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
    case 1:
      Goto01(pEm, pEm->Timer0, 80);
      if (!Goto01_ck(pEm, pEm->Timer0, 40)) {
        pEm->Routine_2 = 2;
        Goto01(pEm, pEm->Timer0, 80);
      }
      (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, JOINT_BLEND(8));
      break;
    case 2:
      *(ulong *)&pEm->Move_no = Swap32(pl_mv07_mot[pEm->Timer2] + 0x30000);
      pEm->Routine_2 = 3;
      pEm->nFloor += pEm->Timer1;
      if (pEm->Timer2) {
        pEm->nFloor -= pEm->Timer1 << 1;
      }
    case 3:
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(4))) {
        pEm->Routine_2 = 4;
        SET_MOTION(pEm, pl_mv07_mot[pEm->Timer2] + 1, 0, 0, 0);
        pEm->Timer1--;
        if (!pEm->Timer1) {
          pEm->Routine_2 = 5;
          SET_MOTION(pEm, pl_mv07_mot[pEm->Timer2] + 2, 0, 0, 0);
        }
      }
      Add_speedXYZ(pEm, 0, 0);
      break;
    case 4:
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(8))) {
        pEm->Timer1--;
        if (!pEm->Timer1) {
          pEm->Routine_2 = 5;
          SET_MOTION(pEm, pl_mv07_mot[pEm->Timer2] + 2, 0, 0, 0);
        }
      }
      Add_speedXYZ(pEm, 0, 0);
      break;
    case 5:
      Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
      if (Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(8))) {
        pEm->Be_flg &= ~BE_NO_SCA;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        Flg_on(G.Room_flg, pEm->Set_flg_no);
        pEm->Routine_1 = 6;
        pEm->Routine_2 = 0;
      }
      Add_speedXYZ(pEm, 0, 0);
      break;
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_STEP) {
    Snd_se_walk(1, ((Get_le32(pEm->pNow_seq) & SEQF_OTHER_FOOT) >> 13) * 3 + 4, pEm);
    G.Room_player_flg |= ROOM_PL_RUN;
  }
}

void Aida_mv08_br(ENEMY_WORK *pEm) {
}

void Aida_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  pP = &pEm->pSin_parts_ptr[3];
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Move_no = SPL_ROOM_MOT_CLIMB_UP;
      if (pEm->Routine_2 & 2) {
        pEm->Move_no = SPL_ROOM_MOT_JUMP_DOWN;
      }
      pEm->Move_cnt = 0;
      pEm->Hokan_flg = 7;
      pEm->Cdir_y = pEm->Cdir_y_keep;
      SET_MOTION(pEm, SPL_SUB0_MOT_WALK, 0, 7, 0);
      pEm->Spd_x = 50;
      pEm->Be_flg |= BE_NO_PUSH;
    case 1:
      (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, JOINT_BLEND(8));
      if (pEm->Cdir_y & 0x200) {
        pEm->Cdir_y += (pEm->Cdir_y >> 2) & 0xff;
      } else {
        pEm->Cdir_y -= (pEm->Cdir_y >> 2) & 0xff;
      }
      if (!(pEm->Cdir_y & 0x3e0)) {
        pEm->Cdir_y &= 0xff00;
        pEm->Routine_3 = 2;
        if (pEm->Routine_2 & 2) {
          pEm->Routine_1++;
          pEm->Routine_3 = 0;
        }
        return;
      }
      return;
    case 2:
      pEm->Routine_3 = 3;
      pEm->Move_no = SPL_ROOM_MOT_CLIMB_UP;
      pEm->Hokan_flg = 3;
    case 3:
      if (pEm->Move_cnt == 17) {
        pEm->Damage_cnt |= DAMAGE_LOCK;
      }
      if (pEm->Id == SPL_SHERRY || pEm->Id == SPL_SHERRY2) {
        if (pEm->Move_cnt == 99) {
          pEm->Hokan_flg = 0;
          if (pEm->Id < 16) {
            pEm->Spd_x = Up_add_Spl_tbl[pEm->Id + 16];
          } else {
            pEm->Spd_x = Up_add_Spl_tbl[pEm->Id - 64];
          }
          Add_speedXZ(pEm, 0);
          pEm->Pos_y -= 1800;
          pEm->Ground -= 1800;
          pEm->nFloor++;
          pEm->Old_x = pEm->Sca_old_x = pEm->Pos_x;
          pEm->Old_z = pEm->Sca_old_z = pEm->Pos_z;
          pEm->Old_y = pEm->Pos_y;
        }
        if (pEm->Move_cnt == 119) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          pEm->Be_flg &= ~BE_NO_PUSH;
        }
      } else {
        if (pEm->Move_cnt == 29) {
          if (pEm->Id < 16) {
            pEm->Spd_x = Up_add_Spl_tbl[pEm->Id + 16];
          } else {
            pEm->Spd_x = Up_add_Spl_tbl[pEm->Id - 64];
          }
          Add_speedXZ(pEm, 0);
          pEm->Pos_y -= 1800;
          pEm->Ground -= 1800;
          pEm->nFloor++;
          pEm->Old_x = pEm->Sca_old_x = pEm->Pos_x;
          pEm->Old_z = pEm->Sca_old_z = pEm->Pos_z;
          pEm->Old_y = pEm->Pos_y;
        }
        if (pEm->Move_cnt == 49) {
          pEm->Damage_cnt &= ~DAMAGE_LOCK;
          pEm->Be_flg &= ~BE_NO_PUSH;
        }
      }
      pEm->Routine_3 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr,
                                          JOINT_BLEND(4));
      break;
    case 4:
      if (!(G.Status_flg & STAT_SUB_PLAYER) || pEm != G.pEnemy[1]) {
        if (pEm->Routine_1 == SPL_SCE_WALK_UPDOWN) {
          pEm->Routine_1 = SPL_SCE_WALK_TO;
        } else {
          pEm->Routine_1 = SPL_SCE_RUN_TO;
        }
        pEm->Routine_2 = 0;
        pEm->Routine_3 = 0;
      } else {
        pEm->Routine_1 = AIDA_MV_IDLE;
        pEm->Routine_2 = 0;
        pEm->Routine_3 = 0;
      }
      return;
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_STEP) {
    Snd_se_walk(1, ((Get_le32(pEm->pNow_seq) & SEQF_OTHER_FOOT) >> 13) * 3 + 4, pEm);
    G.Room_player_flg |= ROOM_PL_RUN;
  }
}

void Aida_mv09_br(ENEMY_WORK *pEm) {
}

void Aida_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Tmp; /* set, never read */

  Tmp = 5;
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Move_no = SPL_ROOM_MOT_JUMP_DOWN;
      pEm->Hokan_flg = 7;
      pEm->Move_cnt = 0;
      pEm->Be_flg |= BE_NO_PUSH;
    case 1:
      (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(8));
      if (pEm->Id == SPL_SHERRY || pEm->Id == SPL_SHERRY2) {
        if (pEm->Move_cnt == 29) {
          pEm->Routine_3 = 2;
        }
      } else if (pEm->Move_cnt == 14) {
        pEm->Routine_3 = 2;
      }
      return;
    case 2:
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Routine_3 = 3;
      pEm->Move_no = SPL_ROOM_MOT_FALL;
      pEm->Move_cnt = 0;
      pEm->Hokan_flg = 0;
      pEm->Timer0 = 0;
      if (pEm->Id < 16) {
        pEm->Spd_x = Down_add_Spl_tbl[pEm->Id + 16];
      } else {
        pEm->Spd_x = Down_add_Spl_tbl[pEm->Id - 64];
      }
      pEm->Spd_z = 0;
      Add_speedXZ(pEm, 0);
      pEm->Pos_y += 550;
      pEm->nFloor--;
      pEm->Old_x = pEm->Sca_old_x = pEm->Pos_x;
      pEm->Old_z = pEm->Sca_old_z = pEm->Pos_z;
      pEm->Old_y = pEm->Pos_y;
      pEm->Timer0 = 5;
    case 3:
      pEm->Pos_y += pEm->Timer0++ * 30;
      pEm->Ground = Sca_get_ground((VECTOR *)&pEm->Pos_x, 400, 0x8000, 1);
      pEm->nFloor = pEm->Pos_y / -1800;
      pEm->Old_x = pEm->Sca_old_x = pEm->Pos_x;
      pEm->Old_z = pEm->Sca_old_z = pEm->Pos_z;
      pEm->Old_y = pEm->Pos_y;
      Sca_ck_hit((VECTOR *)&pEm->Pos_x, 400, 1 << (pEm->Pos_y / -1800), 0x8000);
      (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(8));
      if (pEm->Pos_y > pEm->Ground - 300) {
        pEm->Routine_3 = 4;
      }
      break;
    case 4:
      pEm->Routine_3 = 5;
      pEm->Move_no = SPL_ROOM_MOT_LAND;
      if (((pEm->Routine_2 & 0xc) >> 2) > 1) {
        pEm->Move_no = SPL_ROOM_MOT_JUMP_DOWN;
      }
      pEm->Move_cnt = 4;
      pEm->Hokan_flg = 7;
      pEm->Pos_y = pEm->Ground;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Be_flg &= ~BE_NO_PUSH;
      Snd_se_walk(1, 4, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    case 5:
      pEm->nFloor = pEm->Pos_y / -1800;
      pEm->Routine_3 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr,
                                          JOINT_BLEND(8));
      break;
    case 6:
      if (!(G.Status_flg & STAT_SUB_PLAYER) || pEm != G.pEnemy[1]) {
        if (pEm->Routine_1 == SPL_SCE_WALK_JUMP_DOWN) {
          pEm->Routine_1 = SPL_SCE_WALK_TO;
        } else {
          pEm->Routine_1 = SPL_SCE_RUN_TO;
        }
        pEm->Routine_2 = 0;
        pEm->Routine_3 = 0;
      } else {
        pEm->Routine_1 = AIDA_MV_IDLE;
        pEm->Routine_2 = 0;
        pEm->Routine_3 = 0;
      }
      return;
  }
}

void Aida_mv0a_br(ENEMY_WORK *pEm) {
}

void Aida_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Aida_mv0b_br(ENEMY_WORK *pEm) {
  if (!Goto01_ck(pEm, PL->Cdir_y, 0x50)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  } else {
    Goto01(pEm, PL->Cdir_y, 0xa0);
  }
}

void Aida_mv0b_br_1(ENEMY_WORK *pEm) {
  if (!Goto01_ck(pEm, PL->Cdir_y + 0x800, 0x50)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  } else {
    Goto01(pEm, PL->Cdir_y + 0x800, 0xa0);
  }
}

void Aida_mv0c_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (!pEm->Routine_2) {
    pEm->Timer0 = 60;
  }
  if (pEm->Timer0) {
    pEm->Timer0--;
  }
  if (SPL_FP(pEm)->Dest_ll < 200) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
    return;
  }
  if (pEm->Timer0 < 30 && SPL_FP(pEm)->Dest_ll > 1000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 700 && PL->Spd_x > 100) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
  }
  if (!pEm->Timer0) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
  }
  if (L < 1500 && !(pEm->Sca_info & 1)) {
    Goto00(pEm, pTa->Pos_x, pEm->Pos_z, 48);
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -48);
  }
}

void Aida_mv0c_br_1(ENEMY_WORK *pEm) {
  if (pEm->Routine_2 == 0) {
    pEm->Timer0 = 60;
  }
  if (pEm->Timer0) {
    pEm->Timer0--;
  }
  if (SPL_FP(pEm)->Dest_ll < 200) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
  } else if (pEm->Timer0 < 30 && SPL_FP(pEm)->Dest_ll > 1000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
  } else {
    if (SPL_FP(pEm)->Dest_ll > 700 && PL->Spd_x > 100) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    if (pEm->Timer0 == 0) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -48);
  }
}

void Aida_mv0d_br(ENEMY_WORK *pEm) {
  if (!Goto00_ck(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, 0x50)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
  } else {
    Goto00(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, 0xa0);
  }
}

void (*Sherry_Move_type[11])() = {
  Sherry_Move_type00, Sherry_Move_type01, Sherry_Move_type02, Sherry_Move_type03, Sherry_Move_type04,
  Sherry_Move_type05, Sherry_Move_type06, Sherry_Move_type07, Sherry_Move_type08, Sherry_Move_type09, Sherry_Move_type0a
};
uchar Sherry_St_pos[12] = {0, 2, 2, 0, 0, 2, 2, 0, 0, 2, 2, 0};
void (*Sherry_mv_br_type00[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type01[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type02[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type03[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type04[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type05[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type06[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type07[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type08[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type09[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};
void (*Sherry_mv_br_type0a[14])() = {
  Sherry_mv00_br, Sherry_mv01_br, Sherry_mv02_br, Aida_mv03_br, Aida_mv04_br, Aida_mv05_br, Sherry_mv06_br,
  Aida_mv07_br, Aida_mv08_br, Aida_mv09_br, Aida_mv0a_br, Sherry_mv0b_br, Sherry_mv0c_br, Aida_mv0d_br
};

void Sherry_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Type;

  Spl_enemy_ck(pEm);
  if (Spl_pos_ck_timer == 0) {
    Type = pEm->Type & 0xf;
    pEm->Type &= 0xff00;
    pEm->Type |= Spl_em_pos_ck(pEm, 3000);
    SPL_FP(pEm)->Move_flg &= ~MOVEF_TYPE_CHANGED;
    if (Type != (pEm->Type & 0xf)) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_ST_POS_MASK;
      SPL_FP(pEm)->Move_flg |= Sherry_St_pos[pEm->Type & 0xf];
      SPL_FP(pEm)->Move_flg |= MOVEF_TYPE_CHANGED;
    }
    Spl_pos_ck_timer = 15;
  } else {
    Spl_pos_ck_timer--;
  }
  (*Sherry_Move_type[pEm->Type & 0xf])(pEm, Kan, Seq);
}

void Sherry_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type00[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type01[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type02[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type03[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type04[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type05[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type06[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type07[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type08[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type09[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_Move_type0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Sherry_mv_br_type0a[pEm->Routine_1])(pEm);
  if (pEm->Routine_1 == AIDA_MV_IDLE) {
    Sherry_mv00(pEm, Kan, Seq);
  } else {
    (*Aida_mv_type00[pEm->Routine_1])(pEm, Kan, Seq);
  }
}

void Sherry_mv00_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;
  long Ck;
  ulong Flg;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  Flg = Goto00_ck(pEm, SPL_FP(pEm)->Dest_x, SPL_FP(pEm)->Dest_z, 0x400);
  if (!pEm->Routine_2) {
    Ck = pEm->Life;
    Ck <<= 12;
    Ck /= pEm->Max_life;
    pEm->D_life_u = 0;
    if (G.Partner_poison & 1) {
      pEm->D_life_u = 1;
    }
    if (Ck < 2000) {
      pEm->D_life_u = 1;
    }
    if (Ck < 800) {
      pEm->D_life_u = 2;
    }
  }
  if (SPL_FP(pEm)->Move_flg & MOVEF_SEPARATED) {
    if (pTa && L < 6000) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
    }
    if (SPL_FP(pEm)->Dest_ll < 3000) {
      if (pEm->Routine_2 == 5) {
        pEm->Routine_2 = 6;
      }
      if (pEm->Routine_2 == 1) {
        pEm->Routine_2 = 0;
        SPL_FP(pEm)->Move_flg &= ~MOVEF_SEPARATED;
      }
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll < 8000) {
    if (SPL_FP(pEm)->Dest_ll > 1500) {
      if (!Flg) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_BACK_STEP, 0, 0);
      }
      return;
    } else if (SPL_FP(pEm)->Dest_ll > 2000) {
      if (!Flg) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
      }
      return;
    }
  } else {
    SPL_FP(pEm)->Move_flg |= MOVEF_SEPARATED;
    pEm->Timer0 = 0;
    SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
  }
  if (SPL_FP(pEm)->Dest_ll < 200 && pEm->Routine_2 < 2) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 2, 0);
  }
  if (SPL_FP(pEm)->Dest_ll > 400 && pEm->Routine_2 > 1) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  }
}

void Sherry_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PL_TAIKI_MOT_T Pl_taiki_mot = {{SPL_SUB0_MOT_IDLE, SPL_SUB0_MOT_IDLE_CAUTION, SPL_SUB0_MOT_IDLE_DANGER}};
  short Dir;

  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(Pl_taiki_mot.v[pEm->D_life_u] + 0x70000);
      pEm->Routine_2 = 1;
      pEm->Neck_flg &= ~NECK_FORWARD;
      if (SPL_FP(pEm)->Move_flg & MOVEF_SEPARATED) {
        SET_MOTION(pEm, SPL_MOT_CROUCH, 0, 7, 0);
        pEm->Routine_2 = 4;
        *(ulong *)&pEm->Spd_x = 0;
        pEm->Neck_flg |= NECK_FORWARD;
        if (pEm->Water && pEm->Water < pEm->Ground - 500) {
          *(ulong *)&pEm->Move_no = Swap32(Pl_taiki_mot.v[pEm->D_life_u] + 0x70000);
          pEm->Routine_2 = 1;
        }
        return;
      }
    case 1:
      (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, JOINT_BLEND(8));
      break;
    case 2:
      Dir = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1);
      SET_MOTION(pEm, SHERRY_SUB0_MOT_TURN_RIGHT, 0, 7, 0);
      if (Dir < 0) {
        SET_MOTION(pEm, SHERRY_SUB0_MOT_TURN_LEFT, 0, 7, 0);
      }
      pEm->Routine_2 = 3;
      pEm->Timer3 = 0;
    case 3:
      if (Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, JOINT_BLEND(8)) && !pEm->Timer3) {
        pEm->Move_no++;
        pEm->Timer3 = 1;
      }
      break;
    case 4:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      break;
    case 5:
      pEm->Neck_flg &= ~NECK_FORWARD;
      if (SPL_FP(pEm)->Dest_ll > 6000) {
        pEm->Neck_flg |= NECK_FORWARD;
      }
      SET_MOTION(pEm, SPL_MOT_CROUCH, 0, 7, 0);
      break;
    case 6:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_REVERSE | JOINT_BLEND(8));
      break;
    case 7:
      pEm->Routine_2 = 0;
      SPL_FP(pEm)->Move_flg &= ~MOVEF_SEPARATED;
      break;
  }
}

void Sherry_mv01_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if ((pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && (SPL_FP(pEm)->Sake_timer++, SPL_FP(pEm)->Sake_timer > 60)) {
    SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
    SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 0x880 - ((Rnd() >> (Rnd() & 3)) & 1) * 0x100;
    SPL_FP(pEm)->Sake_timer = 15;
    if (pTa && L < 3000) {
      SPL_FP(pEm)->Sake_dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pTa->Pos_x, pTa->Pos_z);
      SPL_FP(pEm)->Sake_timer = 30;
    }
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    return;
  }
  if (!(pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if (SPL_FP(pEm)->Move_flg & MOVEF_SEPARATED) {
    if (pTa) {
      if (L < 5000) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
        return;
      }
      if (L > 7000) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
        return;
      }
      Goto00(pEm, pTa->Pos_x, pTa->Pos_z, -40);
    }
    if (SPL_FP(pEm)->Dest_ll < 4000) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_SEPARATED;
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 8000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
    SPL_FP(pEm)->Move_flg |= MOVEF_SEPARATED;
    pEm->Timer0 = 0;
    SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    return;
  }
  if (SPL_FP(pEm)->Dest_ll < 150) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 2000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    return;
  }
  if (SPL_FP(pEm)->Dest_ll < 2000 && PL->Routine_1 == PL_MV_RUN && !Cdir_ck2(pEm, PL)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_MAKE_WAY, 0, 0);
    return;
  }
  if (pTa) {
    if (L < 1500 && !Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 1200) && !(pEm->Sca_info & 1)) {
      Goto00(pEm, pTa->Pos_x, pTa->Pos_z, -40);
    } else {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
    }
  } else {
    Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 40);
  }
  Oma_Spl_updown_ck(pEm);
}

void Sherry_mv02_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if ((pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && (SPL_FP(pEm)->Sake_timer++, SPL_FP(pEm)->Sake_timer > 60)) {
    SPL_FP(pEm)->Move_flg |= MOVEF_UNSTICK;
    SPL_FP(pEm)->Sake_dir = pEm->Cdir_y + 0x880 - ((Rnd() >> (Rnd() & 3)) & 1) * 0x100;
    SPL_FP(pEm)->Sake_timer = 15;
    if (pTa && L < 3000) {
      SPL_FP(pEm)->Sake_dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pTa->Pos_x, pTa->Pos_z);
      SPL_FP(pEm)->Sake_timer = 30;
    }
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_RUN, 0, 0);
    return;
  }
  if (!(pEm->Sca_info & 1) && !(SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK)) {
    SPL_FP(pEm)->Sake_timer = 0;
  }
  if ((SPL_FP(pEm)->Move_flg & MOVEF_UNSTICK) && SPL_FP(pEm)->Sake_timer) {
    Goto01(pEm, SPL_FP(pEm)->Sake_dir, 80);
    SPL_FP(pEm)->Sake_timer--;
    if (SPL_FP(pEm)->Sake_timer == 0) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
    }
    return;
  }
  if (SPL_FP(pEm)->Move_flg & MOVEF_SEPARATED) {
    if (pTa) {
      if (L > 7000) {
        SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
        return;
      }
      Goto00(pEm, pTa->Pos_x, pTa->Pos_z, -56);
    }
    if (SPL_FP(pEm)->Dest_ll < 3000) {
      SPL_FP(pEm)->Move_flg &= ~MOVEF_SEPARATED;
    }
    return;
  }
  if (SPL_FP(pEm)->Dest_ll > 8000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
    SPL_FP(pEm)->Move_flg |= MOVEF_SEPARATED;
    pEm->Timer0 = 0;
    SPL_FP(pEm)->Move_flg &= ~MOVEF_UNSTICK;
  } else if (SPL_FP(pEm)->Dest_ll < 1000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_WALK, 0, 0);
  } else {
    if (pTa) {
      if (L < 2000 && !Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 0x400) && !(pEm->Sca_info & 1)) {
        Goto00(pEm, pTa->Pos_x, pTa->Pos_z, -72);
      } else {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 72);
      }
    } else {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 72);
    }
    Oma_Spl_updown_ck(pEm);
  }
}

void Sherry_mv06_br(ENEMY_WORK *pEm) {
}

void Sherry_mv0b_br(ENEMY_WORK *pEm) {
  if (!Goto01_ck(pEm, PL->Cdir_y, 0x50)) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
  } else {
    Goto01(pEm, PL->Cdir_y, 0xa0);
  }
}

void Sherry_mv0c_br(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTa;
  ulong L;

  pTa = pSpl_near_em[0];
  L = Em_l[0];
  if (pEm->Routine_2 == 0) {
    pEm->Timer0 = 50;
  }
  if (pEm->Timer0) {
    pEm->Timer0--;
  }
  if (SPL_FP(pEm)->Dest_ll < 100) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_ALIGN, 0, 0);
  } else if (pEm->Timer0 < 30 && SPL_FP(pEm)->Dest_ll > 1000) {
    SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
  } else {
    if (pEm->Timer0 == 0) {
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_FACE_DEST, 0, 0);
    }
    if (L < 1500 && !(pEm->Sca_info & 1)) {
      Goto00(pEm, pEm->Pos_x, pEm->Pos_z, 48);
    } else {
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, -48);
    }
  }
}

void Spl_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, SPL_MOT_DAMAGE, 0, 3, 0);
      pEm->Routine_2 = 1;
      *(ulong *)&pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
      Snd_se_enem(0, pEm);
      pEm->Be_flg &= ~BE_NO_PUSH;
    case 1:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
      break;
  }
}

void Spl_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32((pEm->Routine_1 & 1) + SPL_MOT_STAGGER_BACK + 0x30000);
      pEm->Routine_2 = 1;
      *(ulong *)&pEm->Spd_x = Swap_half32((pEm->Routine_1 & 1) * 400 - 200);
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
      Snd_se_enem(pEm->Routine_2 - 1, pEm);
      pEm->Be_flg &= ~BE_NO_PUSH;
    case 1:
      if (pEm->Hokan_flg) {
        Add_speedXZ(pEm, 0);
      }
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, AIDA_MV_IDLE, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
      break;
  }
}

void Spl_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, SPL_MOT_DIE_FACE_DOWN, 0, 7, 0);
      pEm->Routine_2 = 1;
      *(ulong *)&pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg = NECK_OFF;
      Snd_se_enem(3, pEm);
      G.System_flg |= SYS_PL_DEAD;
    case 1:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      break;
    case 2:
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
      break;
  }
  if (!pEm->Hokan_flg) {
    Foot_set_pl(pEm, 0, 1);
  }
}

void Aida_before(ENEMY_WORK *pEm) {
  Aida_Jh_move(pEm);
}

void Aida_after(ENEMY_WORK *pEm) {
}

ulong Spl_soba_pos_set(short ll, short dir, short dir2, SVECTOR *pPos) {
  MATRIX Tm;
  SVECTOR Tsv0;
  SVECTOR Tsv1;
  SVECTOR Tsv2;
  SVECTOR Tsv3;
  ulong L_max;
  ulong Tmp;
  short Dx;
  short Dz;
  GLOBAL *pG;

  pG = &G;
  Tsv0.vy = PLAYER(pG)->Cdir_y + dir;
  Tsv0.vx = Tsv0.vz = 0;
  RotMatrix(&Tsv0, &Tm);
  Tsv1.vx = ll;
  Tsv1.vy = Tsv1.vz = 0;
  ApplyMatrixSV(&Tm, &Tsv1, &Tsv2);
  Dx = pG->pEm->Pos_x - (PLAYER(pG)->Pos_x + Tsv2.vx);
  Dz = pG->pEm->Pos_z - (PLAYER(pG)->Pos_z + Tsv2.vz);
  L_max = SquareRoot0(Dx * Dx + Dz * Dz);
  Tsv0.vy = PLAYER(pG)->Cdir_y + dir2;
  RotMatrix(&Tsv0, &Tm);
  ApplyMatrixSV(&Tm, &Tsv1, &Tsv3);
  Dx = pG->pEm->Pos_x - (PLAYER(pG)->Pos_x + Tsv3.vx);
  Dz = pG->pEm->Pos_z - (PLAYER(pG)->Pos_z + Tsv3.vz);
  Tmp = SquareRoot0(Dx * Dx + Dz * Dz);
  pPos->vx = PLAYER(pG)->Pos_x + Tsv2.vx;
  pPos->vz = PLAYER(pG)->Pos_z + Tsv2.vz;
  if (L_max > Tmp) {
    pPos->vx = PLAYER(pG)->Pos_x + Tsv3.vx;
    pPos->vz = PLAYER(pG)->Pos_z + Tsv3.vz;
    L_max = Tmp;
  }
  return L_max;
}

void Spl_enemy_ck(ENEMY_WORK *pEm) {
  GLOBAL *pG = &G;
  ulong Em_num;
  ENEMY_WORK **ppEm;
  long x;
  long z;
  ulong L0max = 0x7fffffff;
  ulong L1max = 0x7fffffff;
  ulong L2max = 0x7fffffff;
  ulong L3max = 0x7fffffff;
  ulong Cnt = 0;
  ulong L;
  ENEMY_WORK *pAem;
  ENEMY_WORK *pNear_em[3] = {0, 0, 0};

  pSpl_near_em[0] = 0;
  pSpl_near_em[1] = 0;
  pSpl_near_em[2] = 0;
  Em_num = pG->Enemy_num;
  if (Em_num) {
    ppEm = &G.pEnemy[2];
    do {
      pAem = *ppEm;
      if (!(pAem->Be_flg & BE_ACTIVE)) {
        ppEm++;
        continue;
      }
      if (pAem->Type & (TYPE_SCE | TYPE_NO_MOVE)) {
        ppEm++;
        continue;
      }
      x = pAem->Pos_x - pEm->Pos_x;
      z = pAem->Pos_z - pEm->Pos_z;
      L = SquareRoot0(x * x + z * z);
      pAem->L_spl = L;
      if (!Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t,
                       (VECTOR *)pAem->pSin_parts_ptr[pAem->Neck_no].Workm.t, 0x2080, 1)
          && pAem->Life >= 0) {
        if (L0max > L) {
          L2max = L1max;
          pNear_em[2] = pNear_em[1];
          L1max = L0max;
          pNear_em[1] = pNear_em[0];
          pNear_em[0] = pAem;
          ppEm++;
          L0max = L;
          continue;
        }
        if (L1max > L) {
          L2max = L1max;
          pNear_em[2] = pNear_em[1];
          pNear_em[1] = pAem;
          ppEm++;
          L1max = L;
          continue;
        }
        if (L2max > L) {
          pNear_em[2] = pAem;
          ppEm++;
          L2max = L;
          continue;
        }
      }
      ppEm++;
    } while (ppEm != pG->ppEnemy_end);
    Em_l[0] = L0max;
    Em_l[1] = L1max;
    Em_l[2] = L2max;
    pSpl_near_em[0] = pNear_em[0];
    pSpl_near_em[1] = pNear_em[1];
    pSpl_near_em[2] = pNear_em[2];
    if (pNear_em[0]) {
      Em_dir[0] = Direction_ck(pEm->Pos_x, pEm->Pos_z, pNear_em[0]->Pos_x, pNear_em[0]->Pos_z);
      pNear_em[0]->L_spl |= 0x40000000;
      pNear_em[0]->Dir_spl = (Em_dir[0] + 0x800) & 0xfff;
    }
    if (pNear_em[1]) {
      Em_dir[1] = Direction_ck(pEm->Pos_x, pEm->Pos_z, pNear_em[1]->Pos_x, pNear_em[1]->Pos_z);
      pNear_em[1]->L_spl |= 0x80000000;
      pNear_em[1]->Dir_spl = (Em_dir[1] + 0x800) & 0xfff;
    }
    if (pNear_em[2]) {
      Em_dir[2] = Direction_ck(pEm->Pos_x, pEm->Pos_z, pNear_em[2]->Pos_x, pNear_em[2]->Pos_z);
      pNear_em[2]->L_spl |= 0xc0000000;
      pNear_em[2]->Dir_spl = (Em_dir[2] + 0x800) & 0xfff;
    }
  }
}

ulong Spl_em_pos_ck(ENEMY_WORK *pEm, ulong Lim) {
  ulong i;
  ulong Em_num;
  ulong Sem_num;
  ulong Pos_flg;
  ENEMY_WORK *pTa;
  ulong j;
  ENEMY_WORK *pPl;

  Pos_flg = 0;
  pPl = PL;
  Em_num = 0;
  i = 3;
  do {
    if (pSpl_near_em[i - 1]) {
      Em_num++;
    }
  } while (--i != 0);
  i = Em_num;
  j = 0;
  Sem_num = 0;
  while (i--) {
    pTa = pSpl_near_em[j];
    if (Em_l[j] < Lim) {
      if (!Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 0x400)) {
        Pos_flg |= 0x10000;
      } else {
        Pos_flg |= 0x20000;
      }
      Sem_num++;
    }
    if (!Goto00_ck(pPl, pTa->Pos_x, pTa->Pos_z, 0x400)) {
      Pos_flg |= 1;
    } else {
      Pos_flg |= 2;
    }
    j++;
  }
  if (!Em_num) {
    return 0;
  }
  if (Pos_flg & 0xffff0000) {
    if (Sem_num > 1) {
      return (Pos_flg >> 15) + 3;
    }
    return (Pos_flg >> 15) - 1;
  }
  if (Em_num > 1) {
    return (Pos_flg << 1) + 4;
  }
  return Pos_flg << 1;
}

ENEMY_WORK *Spl_em_cdir_ck(ENEMY_WORK *pEm) {
  ulong i;
  ulong L_a;
  ulong L_b;
  ENEMY_WORK *pTa;
  ENEMY_WORK *pLm;
  ulong Ck;
  ENEMY_WORK *pLm_b;
  ulong j;

  L_a = 0x7fffffff;
  L_b = 0x7fffffff;
  pLm = 0;
  pLm_b = 0;
  i = 3;
  j = 0;
  while (i--) {
    pTa = pSpl_near_em[j];
    Ck = 0;
    if (!pTa) {
      break;
    }
    Ck = Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 0x400);
    if (!Ck) {
      if (L_a > Em_l[j]) {
        pLm = pTa;
      }
    } else if (L_b > Em_l[j]) {
      pLm_b = pTa;
    }
    j++;
  }
  if (pLm) {
    return pLm;
  }
  return pLm_b;
}

ENEMY_WORK *Spl_pllock_get(ENEMY_WORK *pEm, ENEMY_WORK *pYo) {
  ulong i;
  ulong Flg;
  ENEMY_WORK *pTa;
  ENEMY_WORK *pLm;
  ulong j;

  Flg = 0;
  pLm = 0;
  i = 3;
  j = 0;
  while (i--) {
    pTa = pSpl_near_em[j];
    if (!pTa) {
      j++;
      continue;
    }
    if (PL->pEnemy_ptr == pTa) {
      j++;
      Flg = 1;
      continue;
    }
    if (pYo == pTa) {
      j++;
      continue;
    }
    pLm = pTa;
    j++;
  }
  if (pLm) {
    return pLm;
  }
  if (Flg) {
    return PL->pEnemy_ptr;
  }
  return 0;
}

ulong Spl_life_down(ENEMY_WORK *pEm, long Down_life, ulong Mode) {
  ENEMY_WORK *pSpl;

  pSpl = G.pEnemy[1];
  if (pSpl->Damage_cnt) {
    return 0;
  }
  pSpl->Life -= Down_life;
  G.Partner_life -= Down_life;
  SET_ROUTINE(pSpl, RT_DAMAGE, 0, 0, 0);
  if (Mode & LIFE_DOWN_STAGGER) {
    pSpl->Routine_1 = PL_DM_STAGGER;
  }
  pSpl->Routine_1 += Cdir_ck(pEm, pSpl);
  if ((Mode & LIFE_DOWN_NO_KILL) == LIFE_DOWN_NO_KILL) {
    if (pSpl->Life < 0) {
      pSpl->Life = 0;
      G.Partner_life = 0;
    }
    return 0;
  }
  if (Mode == LIFE_DOWN_CAN_KILL) {
    if (pSpl->Life < 0) {
      SET_ROUTINE(pSpl, RT_DIE, 0, 0, 0);
      return LIFE_DEAD;
    }
    return 0;
  }
  return 0;
}
