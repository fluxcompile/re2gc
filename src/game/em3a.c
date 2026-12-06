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
#include "spl.h"

#pragma pool_data off

/* Em3a: giant moth (enemy type 0x3A). */

typedef struct EM3A_FREE {
  uchar Target_pl;       /* 0x00 */
  char Wing_free;        /* 0x01 */
  short Fwing_ang;       /* 0x02 */
  short Bwing_ang;       /* 0x04 */
  uchar Wroutine_0;      /* 0x06 */
  uchar Wroutine_1;      /* 0x07 */
  uchar Jump_flg;        /* 0x08 */
  uchar Wing_flg;        /* 0x09 */
  uchar Fly_type;        /* 0x0A */
  char Turn_rate;        /* 0x0B */
  uchar Rno1_stk;        /* 0x0C */
  uchar Rno2_stk;        /* 0x0D */
  uchar Rno3_stk;        /* 0x0E */
  uchar Dmg_set;         /* 0x0F */
  uchar Wall_ok;         /* 0x10 */
  uchar On_wall;         /* 0x11 */
  uchar Catch_ok;        /* 0x12 */
  uchar Atck_ok;         /* 0x13 */
  uchar No_catch;        /* 0x14 */
  uchar Esc_limit;       /* 0x15 */
  uchar Dmg_free;        /* 0x16 */
  char Burn_cnt;         /* 0x17 */
  uchar Fire_cnt;        /* 0x18 */
  uchar Kage_routine;    /* 0x19 */
  uchar No_fire;         /* 0x1A */
  uchar Biri_cnt;        /* 0x1B */
  short Spdx_stk;        /* 0x1C */
  short Spdy_stk;        /* 0x1E */
  short Spdz_stk;        /* 0x20 */
  uchar Old_dmg;         /* 0x22 */
  uchar No_snd;          /* 0x23 */
  short Em_keep;         /* 0x24 */
  short Posx_stk;        /* 0x26 */
  short Posz_stk;        /* 0x28 */
  uchar Stuck_cnt;       /* 0x2A */
  uchar Short_wait;      /* 0x2B */
} EM3A_FREE;

#define EM3A_FP(pEm) ((EM3A_FREE *)&(pEm)->Free)
#define EM3A_TARGET(pEm) (EM3A_FP(pEm)->Target_pl ? G.pEnemy[1] : PL)
#define EM3A_DIST(pEm) (EM3A_FP(pEm)->Target_pl ? (long)((ulong)(pEm)->L_spl & 0x3fffffff) : (long)(pEm)->L_pl)

#define EM3A_MV_WAIT 0
#define EM3A_MV_SELECT 1
#define EM3A_MV_GRAB 3
#define EM3A_MV_TURN 4
#define EM3A_MV_WALK 5
#define EM3A_MV_ESCAPE_TURN 6
#define EM3A_MV_WALL 7
#define EM3A_MV_THREATEN 8
#define EM3A_MV_CRAWL 9
#define EM3A_MV_WALL_SET 10
#define EM3A_MV_SHORT_FLY 11
#define EM3A_MV_STUCK_WALK 12

#define EM3A_MOT_IDLE 0
#define EM3A_MOT_TAKE_OFF 1
#define EM3A_MOT_CRAWL_SLOW 2
#define EM3A_MOT_CRAWL 3
#define EM3A_MOT_FLY 4
#define EM3A_MOT_LAND_ON_WALL 5
#define EM3A_MOT_DIE 7
#define EM3A_MOT_CLING_WALL 8
#define EM3A_MOT_GRAB 9
#define EM3A_MOT_GRAB_HOLD 10

#define EM3A_PL_GRABBED 0
#define EM3A_PL_HUNCH 1
#define EM3A_PL_STRUGGLE 2
#define EM3A_PL_RELEASE 3
#define EM3A_PL_RECOVER 4

#define EM3A_PLMOT_HUNCH 1
#define EM3A_PLMOT_STRUGGLE 2
#define EM3A_PLMOT_RECOVER 3

#define EM3A_SE_HURT 3
#define EM3A_SE_HIT 4
#define EM3A_SE_WING_FLAP 5
#define EM3A_SE_DIE 6
#define EM3A_SE_LAND 7

#define EM3A_WING_ON 0x1
#define EM3A_WING_ANIM 0x80
#define EM3A_SEQ_THRUST 0x10000

void Em3a_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_select(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Ck_esc_set(ENEMY_WORK *pEm);
void Em3a_Move_fly(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_fly00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Set_under_smoke(ENEMY_WORK *pEm);
void Em3a_Mv_fly10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_fly20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_fly30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_atck(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_atck00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_atck10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_atck20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_turn(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_escturn(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_wall(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_wall00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_wall10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_wall20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_ikaku(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_walk2(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_wallset(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_wallset00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_wallset10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_newfly(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_newfly10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Mv_newfly30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Move_walk3(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Esc_dmg_ck(ENEMY_WORK *pEm);
void Em3a_dmg_ftl(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_ftl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Dmg_ftl00_0(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_combo(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_fire00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_fire10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_fire20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_fire30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_fire2(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_dmg_fire200(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die_fire00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Die_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_kage_move(ENEMY_WORK *pEm);
void Pldamage_Em13a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3a_Wing(ENEMY_WORK *pEm);
void Em3a_Wing_dmg(ENEMY_WORK *pEm, EM3A_FREE *pFp);
void Em3a_Wing_cont(ENEMY_WORK *pEm, EM3A_FREE *pFp);
void Em3a_Wing_right(ENEMY_WORK *pEm, EM3A_FREE *pFp);
static void Wing_fast_main(ENEMY_WORK *pEm, EM3A_FREE *pFp);
static ENEMY_WORK *Get_target_pl(ENEMY_WORK *pEm);
static ulong Touch_ck_main(ENEMY_WORK *pEm, ulong Pl, long Range, short Dir);
static long Bodyatck_ck(ENEMY_WORK *pEm);
void Em3a_Pl_to_dmg(ulong pl, uchar dir);
void Em3a_Pl_to_die(ulong pl);
static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type);
static void Set_fire(ENEMY_WORK *pEm, ulong Type, ulong Tbl);
static void Set_smoke(ENEMY_WORK *pEm, ulong Type, SVECTOR *pBs, SVECTOR *pOf);
static void Set_schit(ENEMY_WORK *pEm, ulong Type);

extern void (*Em3a_routine_0[8])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*Em3a_move_tbl[13])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static uchar atck_rnd00[8];
static uchar atck_rnd01[8];
static void (*move_fly_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static short fly_spd_tbl[4][4];
static short body_rot_tbl[8];
static void (*move_atck_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static uchar atck_mset_tbl[4];
static void (*move_wall_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static char wall_time_tbl[8];
static void (*move_wallset_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void (*move_newfly_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*em3a_dmg_tbl[19])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static uchar dieblood_type_tbl[20];
static uchar dieblood_ofs_tbl[20];
static void (*dmg_ftl_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void (*dmg_fire_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static ulong wing_rgb_tbl[3];
static void (*dmg_fire2_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*em3a_die_tbl[19])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void (*die_nml_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void (*die_fire_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static uchar dmg_parts_rnd[4];
static void (*wing_move_tbl[3])(ENEMY_WORK *pEm, EM3A_FREE *pFp);
static EM_BLOOD_TBL blood_id_tbl[14];
static short fire_ofs_tbl[18][4];

void Em13a(ENEMY_WORK *pEm) {
  EM3A_FREE *pFp;
  ulong d0;

  pFp = EM3A_FP(pEm);
  if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  } else {
    pFp->Old_dmg = 0;
  }
  if (pFp->No_fire) {
    pFp->No_fire--;
  }
  Em3a_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  Em3a_Wing(pEm);
  if (pFp->Biri_cnt) {
    if ((d0 = Rnd() & 3)) {
      Set_blood(pEm, d0 - 1, 10);
    } else {
      Set_fire(pEm, 10, Rnd() & 3);
      Set_fire(pEm, 10, (Rnd() & 3) + 4);
    }
    pFp->Biri_cnt--;
  }
  pEm->Be_flg &= ~BE_JTG_MASK;
  if (pFp->Jump_flg || pFp->On_wall) {
    pEm->Be_flg |= BE_JTG_HIGH | BE_JTG_MID;
  } else {
    pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
  }
  Oba_ck_em(pEm);
  Sca_ck_em(pEm, 1024);
}

void Em3a_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM3A_FREE *pFp;
  PARTS_W *pP_ptr;
  ulong i;

  SET_ROUTINE(pEm, RT_MOVE, EM3A_MV_WAIT, 0, 0);
  pEm->Be_flg |= BE_BLOOD_MASK;
  pFp = EM3A_FP(pEm);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  for (i = 0; i < 12; i++) {
    ((EM_FREE_W *)pEm)->Free[i] = 0;
  }
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  pEm->Life = (G.System_flg & SYS_EASY) ? 100 : 150;
  if (Hard_flg) {
    pEm->Life = 200;
  }
  pEm->D_life_u = pEm->D_life_c = pEm->D_life_d = pEm->Life / 3;
  pEm->Be_flg |= (BE_JTG_MID | BE_JTG_LOW);
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x57807d0, 0, (VECTOR *)&pEm->Pos_x);
  pEm->pEnemy_ptr = PL;
  pEm->Neck_flg = NECK_OFF;
  pEm->Neck_no = 0;
  pP_ptr = pEm->pSin_parts_ptr;
  NECK_FP(pP_ptr)->N_rot_y = 0;
  NECK_FP(pP_ptr)->N_rot_z = 0;
  NECK_FP(pP_ptr)->Add_dir_y = 8;
  NECK_FP(pP_ptr)->Add_dir_z = 0;
  NECK_FP(pP_ptr)->L_rot_y = 256;
  NECK_FP(pP_ptr)->L_rot_z = 0;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -800;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 800;
  pEm->Atd[0].At_d = 1400;
  pEm->Atd[0].At_h = 1000;
  pEm->Atd[0].W = 800;
  pEm->Atd[0].D = 1400;
  pEm->Eff_at_r = 900;
  Set_schit(pEm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[13];
  for (i = 0; i < 4; pP_ptr++, i++) {
    pP_ptr->Be_flg |= PARTS_HIDE;
  }
  EM3A_FP(pEm)->Wing_flg = EM3A_WING_ON;
  EM3A_FP(pEm)->Esc_limit = 2;
  EM3A_FP(pEm)->Burn_cnt = 30;
  if (pEm->Type & 0x10) {
    pEm->Routine_1 = EM3A_MV_WALL_SET;
    SET_MOTION(pEm, EM3A_MOT_CLING_WALL, 0, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
    EM3A_FP(pEm)->On_wall = 1;
    EM3A_FP(pEm)->Jump_flg = 1;
    pEm->Sce_free0 = 0;
  } else {
    SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
  G.pPldamage_Em[0x2a] = (void (*)(ENEMY_WORK *, ulong *, ulong *))Pldamage_Em13a;
}

void Em3a_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM3A_FREE *pFp = EM3A_FP(pEm);

  Get_target_pl(pEm);
  if (pFp->No_catch) {
    pFp->No_catch--;
  }
  Em3a_move_tbl[pEm->Routine_1](pEm, Kan, Seq);
  pFp->Rno1_stk = pEm->Routine_1;
  pFp->Rno2_stk = pEm->Routine_2;
  pFp->Rno3_stk = pEm->Routine_3;
  pFp->Spdx_stk = pEm->Spd_x;
  pFp->Spdy_stk = pEm->Spd_y;
  pFp->Spdz_stk = pEm->Spd_z;
  if (G.Room_enemy_flg & ROOM_EM3A_CATCH) {
    pFp->No_catch = 60;
  }
}

void Em3a_Move_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    if (!EM3A_FP(pEm)->Short_wait) {
      pEm->Timer0 = (Rnd() & 0x1f) + 30;
    } else {
      pEm->Timer0 = 20;
    }
    EM3A_FP(pEm)->Short_wait = 0;
    SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 15, 0);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  if (--pEm->Timer0 == 0) {
    pEm->Routine_1 = EM3A_MV_SELECT;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

void Em3a_Move_select(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  EM3A_FREE *pFp;
  long dist;

  pTg = PL;
  pFp = EM3A_FP(pEm);
  dist = EM3A_DIST(pEm);
  if (dist > 10000) {
    pFp->Fly_type = 0;
    pEm->Routine_1 = atck_rnd00[Rnd() & 7];
    if (!(pFp->Wing_flg & EM3A_WING_ON)) {
      pEm->Routine_1 = EM3A_MV_CRAWL;
    }
    pFp->Atck_ok = 1;
    pFp->Catch_ok = 0;
  } else if (dist > 6000 || pFp->No_catch) {
    pFp->Fly_type = 1;
    pEm->Routine_1 = atck_rnd00[Rnd() & 7];
    if (!(pFp->Wing_flg & EM3A_WING_ON)) {
      pEm->Routine_1 = EM3A_MV_CRAWL;
    }
    pFp->Atck_ok = 1;
    pFp->Catch_ok = 0;
  } else {
    EM3A_FP(pEm)->Fly_type = 2;
    pEm->Routine_1 = EM3A_MV_TURN;
    if (pFp->Wing_flg & EM3A_WING_ON) {
      pEm->Routine_1 = atck_rnd01[Rnd() & 7];
    }
    pFp->Atck_ok = 0;
    pFp->Catch_ok = 1;
  }
  SET_ROUTINE_2_3(pEm, 0, 0);
  pEm->Cdir_x = 0;
  Ck_esc_set(pEm);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
}

static void Ck_esc_set(ENEMY_WORK *pEm) {
  if (!(pEm->Type & 1) && EM3A_FP(pEm)->Dmg_set && (EM3A_FP(pEm)->Wing_flg & EM3A_WING_ON)) {
    SET_ROUTINE(pEm, RT_MOVE, EM3A_MV_ESCAPE_TURN, 0, 0);
  }
}

void Em3a_Move_fly(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_fly_tbl[pEm->Routine_2](pEm, Kan, Seq);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Em_seq_sound(pEm);
}

void Em3a_Mv_fly00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long i;

  i = EM3A_FP(pEm)->Fly_type << 2;
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    pEm->Spd_x = 0;
    pEm->Spd_y = -20;
    pEm->Spd_z = 0;
    pEm->Timer0 = fly_spd_tbl[0][i + 2];
    SET_MOTION(pEm, EM3A_MOT_TAKE_OFF, 0, 7, 0);
    pEm->Cdir_x = 0;
    EM3A_FP(pEm)->Jump_flg = 1;
    pEm->Timer3 = 0;
    EM3A_FP(pEm)->Posx_stk = pEm->Pos_x;
    EM3A_FP(pEm)->Posz_stk = pEm->Pos_z;
    Set_under_smoke(pEm);
  }
  pEm->Spd_y -= 20;
  pEm->Pos_y += (pEm->Spd_y >> 4) - 54;
  if (pEm->Spd_y < fly_spd_tbl[0][i + 1]) {
    pEm->Spd_x = fly_spd_tbl[0][i];
    SET_ROUTINE_2_3(pEm, 1, 0);
    SET_MOTION(pEm, EM3A_MOT_FLY, 0, 7, 0);
  }
}

static void Set_under_smoke(ENEMY_WORK *pEm) {
  Set_fire(pEm, 0x86, 1);
  Set_fire(pEm, 0x86, 8);
  Set_fire(pEm, 0x86, 3);
  Set_fire(pEm, 0x86, 10);
  Set_fire(pEm, 0x86, 6);
  Set_fire(pEm, 0x86, 7);
}

void Em3a_Mv_fly10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  long d;

  pTg = EM3A_TARGET(pEm);
  if (pEm->Timer3 == 0 && EM3A_FP(pEm)->Atck_ok) {
    pEm->Cdir_y += Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 4);
    if ((pEm->Timer3 = Bodyatck_ck(pEm))) {
      pEm->Cdir_y += (Rnd() & 1) ? 128 : -128;
    }
  }
  pEm->Spd_y += pEm->Timer0;
  Add_speedXYZ(pEm, 0, 0);
  if (pEm->Spd_y >= 0 && pEm->Pos_y + 783 >= pEm->Ground) {
    SET_ROUTINE_2_3(pEm, 2, 0);
  } else {
    if (__abs(pEm->Spd_y) < pEm->Timer0 * 2) {
      if (EM3A_FP(pEm)->Wall_ok && (pEm->Sca_info & 1)) {
        pEm->Routine_1 = EM3A_MV_WALL;
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
      if (EM3A_FP(pEm)->Catch_ok && Touch_ck_main(pEm, 0, 1850, 384)) {
        pEm->Damage_cnt |= DAMAGE_LOCK;
        pTg->Damage_cnt |= DAMAGE_LOCK;
        pEm->Routine_1 = EM3A_MV_GRAB;
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
    }
  }
}

void Em3a_Mv_fly20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    pEm->Pos_y = pEm->Ground;
    SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 7, 0);
    Set_under_smoke(pEm);
    pEm->Spd_y = -80;
    Snd_se_enem(EM3A_SE_LAND, pEm);
  }
  Add_speedXYZ(pEm, 0, 0);
  pEm->Spd_x -= 10;
  if (pEm->Spd_x <= 10) {
    pEm->Spd_x = 5;
  }
  pEm->Spd_y += 30;
  if (pEm->Spd_y > 0 && pEm->Pos_y >= pEm->Ground) {
    pEm->Pos_y = pEm->Ground;
    SET_ROUTINE_2_3(pEm, 3, 0);
    EM3A_FP(pEm)->Jump_flg = 0;
    Snd_se_enem(EM3A_SE_LAND, pEm);
  }
}

void Em3a_Mv_fly30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    pEm->Timer0 = (Rnd() & 0xf) + 15;
  }
  if (--pEm->Timer0 == 0) {
    SET_ROUTINE(pEm, RT_MOVE, EM3A_MV_SELECT, 0, 0);
    if (PL->Life < 0) {
      SET_ROUTINE(pEm, RT_MOVE, EM3A_MV_CRAWL, 0, 0);
    }
  }
  Ck_esc_set(pEm);
}

void Em3a_Move_atck(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_atck_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

void Em3a_Mv_atck00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  long dist;
  long limit;

  SET_ROUTINE_2_3(pEm, 1, 0);
  pEm->Be_flg |= BE_NO_OBA;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  pPl = PL;
  pPl->pEnemy_ptr = pEm;
  SET_ROUTINE(pPl, RT_EM_DAMAGE, EM3A_PL_GRABBED, 0, 0);
  pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
  pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
  pPl->Damage_cnt |= DAMAGE_LOCK;
  SET_MOTION(pEm, EM3A_MOT_GRAB, 0, 15, 0);
  dist = EM3A_DIST(pEm);
  limit = Cdir_ck(pEm, PL) ? 500 : 1000;
  pEm->Spd_x = (dist - limit) / 26;
  pEm->Cdir_x = 0;
  EM3A_FP(pEm)->Stuck_cnt = 0;
}

void Em3a_Mv_atck10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
      pEm->Routine_3 = 1;
      pEm->Timer0 = 20;
      pEm->Timer2 = 0;
      pEm->Timer3 = 20;
      SET_MOTION(pEm, EM3A_MOT_GRAB_HOLD, 0, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
      PL->Routine_2 = 1;
    }
    Add_speedXZ(pEm, 0);
    Goto00(pEm, PL->Pos_x, PL->Pos_z, 24);
    if (!(EM3A_FP(pEm)->Wing_flg & EM3A_WING_ON)) {
      pEm->Pos_y -= 55;
    }
  } else {
    pEm->Timer0 -= Gacha_ch();
    if (pEm->Timer0 <= 0 || pEm->Timer3 <= 0) {
      SET_ROUTINE_2_3(pEm, 2, 0);
      PL->Routine_1 = EM3A_PL_RELEASE;
    } else {
      if ((Rnd() & 7) == 0) {
        Set_blood(pEm, atck_mset_tbl[Rnd() & 3], 2);
      }
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
      Em_seq_sound(pEm);
      pEm->Pos_y += (pEm->Timer2++ & 2) ? 32 : -32;
      if ((pEm->Timer2 % 4) == 0) {
        if (Hard_flg) {
          pEm->Timer3 -= 1;
          if (Pl_life_down(1, LIFE_DOWN_CAN_KILL) == LIFE_DEAD) {
            Em3a_Pl_to_die(0);
            SET_ROUTINE_2_3(pEm, 2, 0);
          }
        } else {
          pEm->Timer3 -= 3;
          if (Pl_life_down(3, LIFE_DOWN_CAN_KILL) == LIFE_DEAD) {
            Em3a_Pl_to_die(0);
            SET_ROUTINE_2_3(pEm, 2, 0);
          }
        }
      }
    }
  }
}

void Em3a_Mv_atck20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    pEm->Spd_x = -100;
    pEm->Spd_y = 40;
    pEm->Timer0 = pEm->Cdir_y;
    pEm->Timer2 = (Rnd() & 1) ? 0x80 : -0x80;
    SET_MOTION(pEm, EM3A_MOT_FLY, 0, 15, 0);
  case 1:
    if (pEm->Spd_y < 500) {
      pEm->Spd_y += 40;
    }
    pEm->Cdir_y += pEm->Timer2;
    Add_speedXYZ(pEm, pEm->Timer0 - pEm->Cdir_y, 0);
    if (pEm->Spd_y >= 0 && pEm->Pos_y + 783 >= pEm->Ground) {
      pEm->Pos_y = pEm->Ground;
      pEm->Be_flg &= ~BE_NO_OBA;
      EM3A_FP(pEm)->Jump_flg = 0;
      Snd_se_enem(EM3A_SE_LAND, pEm);
      G.Room_enemy_flg &= ~ROOM_EM3A_CATCH;
      if (EM3A_FP(pEm)->Wing_flg & EM3A_WING_ON) {
        pEm->Routine_1 = EM3A_MV_SELECT;
        SET_ROUTINE_2_3(pEm, 0, 0);
        EM3A_FP(pEm)->No_catch = 120;
        SET_MOTION(pEm, EM3A_MOT_FLY, 0, 0, 0);
      } else {
        pEm->Routine_3 = 2;
        pEm->Timer0 = 30;
        SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 0, 0);
      }
    }
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
    break;
  case 2:
    if (--pEm->Timer0 == 0) {
      pEm->Routine_1 = EM3A_MV_SELECT;
      SET_ROUTINE_2_3(pEm, 0, 0);
      EM3A_FP(pEm)->No_catch = 60;
    }
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
    break;
  }
}

void Em3a_Move_turn(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  short dir;

  pTg = EM3A_TARGET(pEm);
  dir = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 48);
  if (pTg->Life < 0) {
    dir = -dir;
  }
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    EM3A_FP(pEm)->Turn_rate = dir;
    pEm->Timer1 = 60;
    pEm->Cdir_x = 0;
  case 1:
    pEm->Routine_2 = 2;
    pEm->Timer0 = (Rnd() & 0xf) + 15;
    SET_MOTION(pEm, EM3A_MOT_CRAWL, 0, 15, 0);
  case 2:
    pEm->Cdir_y += EM3A_FP(pEm)->Turn_rate;
    pEm->Cdir_x = body_rot_tbl[pEm->Timer0 & 7];
    if (--pEm->Timer0 == 0) {
      pEm->Routine_2 = 3;
    }
    break;
  case 3:
    pEm->Routine_2 = 4;
    SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 15, 0);
    pEm->Timer0 = (Rnd() & 0xf) + 15;
    pEm->Cdir_x = 0;
  case 4:
    if (--pEm->Timer0 == 0) {
      pEm->Routine_2 = 1;
    }
    break;
  }
  if (--pEm->Timer1 == 0 || dir == 0) {
    if ((EM3A_FP(pEm)->Wing_flg & EM3A_WING_ON) && PL->Life >= 0) {
      pEm->Routine_1 = EM3A_MV_SHORT_FLY;
    } else {
      pEm->Routine_1 = EM3A_MV_CRAWL;
    }
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  if (!(EM3A_FP(pEm)->Wing_flg & EM3A_WING_ON) && !EM3A_FP(pEm)->No_catch && Touch_ck_main(pEm, 0, 1850, 384)) {
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pTg->Damage_cnt |= DAMAGE_LOCK;
    pEm->Routine_1 = EM3A_MV_GRAB;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  Ck_esc_set(pEm);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Em_seq_sound(pEm);
}

static inline void Walk_move_main(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  EM3A_FREE *pFp;
  short dir;

  pFp = EM3A_FP(pEm);
  pTg = PL;
  Root_ck(pEm, (VECTOR *)&pTg->Pos_x, 0, 0);
  dir = Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, pFp->Turn_rate);
  pEm->Cdir_y += pTg->Life >= 0 ? dir : -dir;
  pEm->Cdir_x = body_rot_tbl[(pEm->Timer0 & 0xf) >> 1];
  pEm->Spd_x = (pFp->Wing_flg & EM3A_WING_ON) ? 50 : 75;
  if (!(Get_le32(pEm->pNow_seq) & EM3A_SEQ_THRUST)) {
    pEm->Spd_x = pEm->Spd_x >> 1;
  }
  Add_speedXZ(pEm, 0);
}

void Em3a_Move_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  EM3A_FREE *pFp;
  long dist;

  pFp = EM3A_FP(pEm);
  pTg = PL;
  dist = EM3A_DIST(pEm);
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM3A_MOT_CRAWL_SLOW, 0, 15, 0);
    pEm->Spd_x = 50;
    pEm->Timer0 = (dist >> 1) / 50;
    pFp->Turn_rate = 16;
    pEm->Spd_y = pEm->Spd_z = 0;
    pEm->Cdir_x = 0;
  }
  Walk_move_main(pEm, Kan, Seq);
  if (--pEm->Timer0 == 0) {
    pEm->Routine_1 = EM3A_MV_SHORT_FLY;
    switch (pFp->Fly_type) {
    case 0:
      if (dist > 10000) {
        pEm->Routine_1 = EM3A_MV_SELECT;
      }
      break;
    case 1:
      if (dist > 6000) {
        pEm->Routine_1 = EM3A_MV_SELECT;
      } else {
        pFp->Atck_ok = 0;
        pFp->Catch_ok = 1;
      }
      break;
    }
    pFp->Fly_type++;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  Ck_esc_set(pEm);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Em_seq_sound(pEm);
}

void Em3a_Move_escturn(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  short Dir;

  pTg = EM3A_TARGET(pEm);
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pEm->Cdir_y &= 0xfff;
    Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pTg->Pos_x, pTg->Pos_z);
    Dir = (Dir + 0x800) & 0xfff;
    pEm->Timer0 = (Dir & 0xfc00) + (long)(Dir & 0x200) * 2;
    pEm->Timer1 = __abs(pEm->Cdir_y - pEm->Timer0);
    pEm->Timer2 = pEm->Cdir_y < pEm->Timer0 ? 48 : -48;
    if (pEm->Timer1 & 0x800) {
      pEm->Timer1 = 0xfff - pEm->Timer1;
      pEm->Timer2 = -pEm->Timer2;
    }
    pEm->Timer3 = 0;
    SET_MOTION(pEm, EM3A_MOT_CRAWL, 0, 15, 0);
  }
  pEm->Cdir_y += pEm->Timer2;
  pEm->Cdir_x = body_rot_tbl[pEm->Timer3++ & 7];
  pEm->Timer1 -= 48;
  if (pEm->Timer1 <= 0) {
    pEm->Cdir_y = pEm->Timer0;
    EM3A_FP(pEm)->Wall_ok = 1;
    pEm->Routine_1 = EM3A_MV_SHORT_FLY;
    SET_ROUTINE_2_3(pEm, 0, 0);
    EM3A_FP(pEm)->Fly_type = 1;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
}

void Em3a_Move_wall(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_wall_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

void Em3a_Mv_wall00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, EM3A_MOT_LAND_ON_WALL, 0, 15, 0);
    Set_schit(pEm, 1);
    EM3A_FP(pEm)->On_wall = 1;
    pEm->Cdir_x = 0;
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
    SET_ROUTINE_2_3(pEm, 1, 0);
    pEm->Be_flg |= BE_NO_PUSH;
    Set_schit(pEm, 1);
    pEm->Spd_x = 783;
    Add_speedXZ(pEm, 0);
    pEm->Cdir_z -= 1024;
    SET_MOTION(pEm, EM3A_MOT_CLING_WALL, 0, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
}

void Em3a_Mv_wall10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    pEm->Timer0 = 150 + wall_time_tbl[Rnd() & 7];
    EM3A_FP(pEm)->Dmg_set = 0;
  }
  if (--pEm->Timer0 == 0 || EM3A_FP(pEm)->Dmg_set) {
    SET_ROUTINE_2_3(pEm, 2, 0);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
}

void Em3a_Mv_wall20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short d0;

  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    pEm->Spd_x = -70;
    pEm->Spd_y = 0;
    pEm->Timer0 = pEm->Cdir_y;
    pEm->Timer2 = (Rnd() & 1) ? 64 : -64;
    SET_MOTION(pEm, EM3A_MOT_FLY, 0, 15, 0);
  }
  if (pEm->Cdir_z < 0) {
    pEm->Cdir_z += 128;
  } else {
    pEm->Cdir_z = 0;
    EM3A_FP(pEm)->On_wall = 0;
  }
  pEm->Cdir_y += pEm->Timer2;
  if (pEm->Spd_y < 500) {
    pEm->Spd_y += 10;
  }
  d0 = pEm->Cdir_z;
  pEm->Cdir_z = 0;
  Add_speedXYZ(pEm, pEm->Timer0 - pEm->Cdir_y, 0);
  pEm->Cdir_z = d0;
  if (pEm->Pos_y + 783 >= pEm->Ground) {
    pEm->Pos_y = pEm->Ground - 783;
    EM3A_FP(pEm)->Jump_flg = 0;
    Snd_se_enem(EM3A_SE_LAND, pEm);
    if (pEm->Cdir_z >= 0) {
      if (pEm->Routine_0 == RT_MOVE) {
        pEm->Routine_1 = EM3A_MV_WAIT;
        SET_ROUTINE_2_3(pEm, 0, 0);
      } else {
        SET_ROUTINE_2_3(pEm, 2, 0);
      }
      pEm->Be_flg &= ~BE_NO_PUSH;
      Set_schit(pEm, 0);
      EM3A_FP(pEm)->Wall_ok = 0;
      EM3A_FP(pEm)->Dmg_set = 0;
      pEm->Pos_y = pEm->Ground;
      SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 15, 0);
    }
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Em_seq_sound(pEm);
}

void Em3a_Move_ikaku(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  SVECTOR Sv2;
  MATRIX M;

  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    pEm->Spd_y = 0;
    EM3A_FP(pEm)->Jump_flg = 1;
    pEm->Timer1 = 6;
    pEm->Timer2 = 15;
    pEm->Timer3 = -8;
    SET_MOTION(pEm, EM3A_MOT_FLY, 0, 15, 0);
    pEm->Cdir_x = 0;
    Set_under_smoke(pEm);
  case 1:
    if (pEm->Routine_3 == 0) {
      pEm->Pos_y -= 111;
      if (pEm->Pos_y <= pEm->Ground - 783) {
        pEm->Routine_3 = 1;
      }
    } else {
      pEm->Pos_y += pEm->Timer3;
      if (pEm->Timer2 == 15 || pEm->Timer2 == 7) {
        Snd_se_enem(EM3A_SE_WING_FLAP, pEm);
      }
      if (--pEm->Timer2 == 0) {
        pEm->Timer2 = 15;
        pEm->Timer3 *= -1;
        if (--pEm->Timer1 == 0) {
          pEm->Routine_2 = 2;
          SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 15, 0);
        }
      }
    }
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
    if (pEm->Timer1 < 6) {
      Sv.vx = pEm->Pos_x;
      Sv.vy = pEm->Pos_y;
      Sv.vz = pEm->Pos_z;
      Sv2.vx = 0x400 - (short)(Rnd() * 16);
      Sv2.vy = pEm->Ground - 50 - (Rnd() & 0x1f) * 8;
      Sv2.vz = Rnd() * 16 - 0x600;
      Set_smoke(pEm, 5, &Sv, &Sv2);
    }
    break;
  case 2:
    if (pEm->Pos_y < pEm->Ground) {
      pEm->Pos_y += 111;
    }
    if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
      pEm->Pos_y = pEm->Ground;
      EM3A_FP(pEm)->Jump_flg = 0;
      pEm->Routine_1 = EM3A_MV_SELECT;
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
    break;
  }
}

void Em3a_Move_walk2(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  EM3A_FREE *pFp;
  long dist;
  short dir;

  pFp = EM3A_FP(pEm);
  pTg = PL;
  dist = EM3A_DIST(pEm);
  dir = Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, pFp->Turn_rate);
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM3A_MOT_CRAWL, 0, 15, 0);
    pEm->Spd_x = 75;
    pEm->Timer0 = dist / 75;
    pEm->Timer1 = (Rnd() & 0xf) + 31;
    pFp->Turn_rate = 24;
    pEm->Spd_y = pEm->Spd_z = 0;
    pEm->Cdir_x = 0;
  case 1:
    Root_ck(pEm, (VECTOR *)&pTg->Pos_x, 0, 0);
    pEm->Cdir_y += dir;
    pEm->Cdir_x = body_rot_tbl[(pEm->Timer0 & 0xf) >> 1];
    pEm->Spd_x = 75;
    if (!(Get_le32(pEm->pNow_seq) & EM3A_SEQ_THRUST)) {
      pEm->Spd_x = pEm->Spd_x >> 1;
    }
    Add_speedXZ(pEm, 0);
    if (--pEm->Timer1 == 0) {
      SET_ROUTINE_2_3(pEm, 2, 0);
      pEm->Timer1 = (Rnd() & 0x1f) + 15;
      pEm->Cdir_x = 0;
      SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 15, 0);
    }
    if (--pEm->Timer0 == 0) {
      pEm->Routine_1 = EM3A_MV_TURN;
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
    break;
  case 2:
    if (--pEm->Timer1 == 0 || dist < 3000) {
      SET_ROUTINE_2_3(pEm, 1, 0);
      pEm->Timer1 = (Rnd() & 0x1f) + 15;
      SET_MOTION(pEm, EM3A_MOT_CRAWL, 0, 15, 0);
    }
    break;
  }
  if (!pFp->No_catch && !(G.Room_enemy_flg & ROOM_EM3A_CATCH) && Touch_ck_main(pEm, 0, 1850, 384)) {
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pTg->Damage_cnt |= DAMAGE_LOCK;
    pEm->Routine_1 = EM3A_MV_GRAB;
    SET_ROUTINE_2_3(pEm, 0, 0);
    G.Room_enemy_flg |= ROOM_EM3A_CATCH;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Em_seq_sound(pEm);
}

void Em3a_Move_wallset(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_wallset_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

void Em3a_Mv_wallset00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SET_ROUTINE_2_3(pEm, 1, 0);
  pEm->Cdir_x = 0;
  pEm->Be_flg |= BE_NO_PUSH;
  Set_schit(pEm, 1);
  pEm->Spd_x = 783;
  pEm->Spd_z = 0;
  Add_speedXZ(pEm, 0);
  pEm->Cdir_z = -1024;
  SET_MOTION(pEm, EM3A_MOT_CLING_WALL, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
}

void Em3a_Mv_wallset10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    EM3A_FP(pEm)->Dmg_set = 0;
  }
  if (pEm->Sce_free0 || EM3A_FP(pEm)->Dmg_set) {
    SET_ROUTINE_2_3(pEm, 2, 0);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
}

void Em3a_Move_newfly(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_newfly_tbl[pEm->Routine_2](pEm, Kan, Seq);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  Em_seq_sound(pEm);
}

void Em3a_Mv_newfly10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;

  pTg = EM3A_TARGET(pEm);
  if (pEm->Timer3 == 0 && EM3A_FP(pEm)->Atck_ok) {
    pEm->Cdir_y += Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 4);
    if ((pEm->Timer3 = Bodyatck_ck(pEm))) {
      pEm->Cdir_y += (Rnd() & 1) ? 128 : -128;
    }
  }
  pEm->Spd_y += pEm->Timer0;
  Add_speedXYZ(pEm, 0, 0);
  switch (pEm->Routine_3) {
  case 0:
    if (pEm->Spd_y >= 0) {
      pEm->Routine_3 = 1;
      EM3A_FP(pEm)->Em_keep = (pEm->Pos_y - pEm->Ground) >> 1;
    }
    break;
  case 1:
    if (pEm->Pos_y >= EM3A_FP(pEm)->Em_keep) {
      pEm->Routine_3 = 2;
      pEm->Timer0 = -pEm->Timer0;
    }
    break;
  case 2:
    if (pEm->Pos_y + 195 >= pEm->Ground) {
      SET_ROUTINE_2_3(pEm, 2, 0);
      return;
    }
    if ((short)pEm->Spd_y <= pEm->Timer0) {
      pEm->Routine_3 = 3;
      pEm->Spd_y = __abs(pEm->Timer0);
      pEm->Timer0 = 0;
    }
    break;
  case 3:
    if (pEm->Pos_y + 195 >= pEm->Ground) {
      SET_ROUTINE_2_3(pEm, 2, 0);
      return;
    }
    break;
  }
  if (__abs(pEm->Spd_y) < pEm->Timer0 * 2 && pEm->Routine_3 < 2) {
    if (EM3A_FP(pEm)->Wall_ok && (pEm->Sca_info & 1)) {
      pEm->Routine_1 = EM3A_MV_WALL;
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
    if (EM3A_FP(pEm)->Catch_ok && Touch_ck_main(pEm, 0, 1850, 384)) {
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pTg->Damage_cnt |= DAMAGE_LOCK;
      pEm->Routine_1 = EM3A_MV_GRAB;
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
  }
}

void Em3a_Mv_newfly30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    pEm->Timer0 = 15;
    SET_MOTION(pEm, EM3A_MOT_CRAWL, 0, 7, 0);
    pEm->Spd_z = 0;
    if (__abs(pEm->Pos_x - EM3A_FP(pEm)->Posx_stk) < 800 && __abs(pEm->Pos_z - EM3A_FP(pEm)->Posz_stk) < 800) {
      if (++EM3A_FP(pEm)->Stuck_cnt >= 3) {
        SET_ROUTINE(pEm, RT_MOVE, EM3A_MV_STUCK_WALK, 0, 0);
        return;
      }
    } else {
      EM3A_FP(pEm)->Stuck_cnt = 0;
    }
  case 1:
    pEm->Spd_x = 75;
    if (!(Get_le32(pEm->pNow_seq) & EM3A_SEQ_THRUST)) {
      pEm->Spd_x = pEm->Spd_x >> 1;
    }
    Add_speedXZ(pEm, 0);
    if (--pEm->Timer0 == 0 || (pEm->Sca_info & 1)) {
      pEm->Routine_3 = 2;
      SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 7, 0);
      pEm->Timer0 = (Rnd() & 0xf) + 15;
    }
    Em_seq_sound(pEm);
    break;
  case 2:
    if (--pEm->Timer0 == 0) {
      SET_ROUTINE(pEm, RT_MOVE, EM3A_MV_SELECT, 0, 0);
      if (PL->Life < 0) {
        SET_ROUTINE(pEm, RT_MOVE, EM3A_MV_CRAWL, 0, 0);
      }
    }
    break;
  }
  Ck_esc_set(pEm);
}

void Em3a_Move_walk3(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  EM3A_FREE *pFp;
  long dist;

  pFp = EM3A_FP(pEm);
  pTg = PL;
  dist = EM3A_DIST(pEm);
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM3A_MOT_CRAWL_SLOW, 0, 15, 0);
    pEm->Spd_x = 50;
    pEm->Timer0 = 450;
    pFp->Turn_rate = 16;
    pEm->Spd_y = pEm->Spd_z = 0;
    pEm->Cdir_x = 0;
    pFp->Stuck_cnt = 0;
  }
  Walk_move_main(pEm, Kan, Seq);
  if (--pEm->Timer0 == 0 || dist < 1700) {
    pEm->Routine_1 = EM3A_MV_SELECT;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  Ck_esc_set(pEm);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Em_seq_sound(pEm);
}

void Em3a_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Cdir_x = 0;
  em3a_dmg_tbl[pEm->Routine_1 - 1](pEm, Kan, Seq);
}

void Em3a_dmg_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM3A_FREE *pFp;
  uchar Ofs;

  pFp = EM3A_FP(pEm);
  if ((Ofs = dieblood_ofs_tbl[pEm->Routine_1 - 1]) && !pFp->On_wall) {
    Set_fire(pEm, dieblood_type_tbl[pEm->Routine_1 - 1], Ofs);
  } else {
    Set_blood(pEm, 0, dieblood_type_tbl[pEm->Routine_1 - 1]);
  }
  if (!pFp->No_snd) {
    Snd_se_enem(EM3A_SE_HURT, pEm);
  }
  pFp->No_snd = 0;
  Esc_dmg_ck(pEm);
  EM3A_FP(pEm)->Old_dmg = pEm->Routine_1;
  *(ulong *)&pEm->Routine_0 = Swap32((pFp->Rno3_stk << 24) + ((pFp->Rno2_stk << 16) + (pFp->Rno1_stk << 8) + 1));
  pEm->Spd_x = pFp->Spdx_stk;
  pEm->Spd_y = pFp->Spdy_stk;
  pEm->Spd_z = pFp->Spdz_stk;
  Em3a_move_tbl[pEm->Routine_1](pEm, Kan, Seq);
  pFp->Rno1_stk = pEm->Routine_1;
  pFp->Rno2_stk = pEm->Routine_2;
  pFp->Rno3_stk = pEm->Routine_3;
  pFp->Spdx_stk = pEm->Spd_x;
  pFp->Spdy_stk = pEm->Spd_y;
  pFp->Spdz_stk = pEm->Spd_z;
}

static void Esc_dmg_ck(ENEMY_WORK *pEm) {
  EM3A_FREE *pFp = EM3A_FP(pEm);
  ulong max;

  if (pFp->On_wall) {
    pFp->Dmg_set = 1;
  }
  max = (G.System_flg & SYS_EASY) ? 100 : 150;
  if (pFp->Esc_limit && !pFp->Dmg_set && (pFp->Wing_flg & EM3A_WING_ON) && pEm->Life < (pFp->Esc_limit * max) / 3) {
    pFp->Dmg_set = 1;
    pFp->Esc_limit--;
  }
}

void Em3a_dmg_ftl(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM3A_FREE *pFp = EM3A_FP(pEm);

  dmg_ftl_tbl[pEm->Routine_2](pEm, Kan, Seq);
  if (pEm->Routine_2) {
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
  pFp->Spdx_stk = pEm->Spd_x;
  pFp->Spdy_stk = pEm->Spd_y;
  pFp->Spdz_stk = pEm->Spd_z;
}

void Em3a_dmg_ftl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM3A_FREE *pFp = EM3A_FP(pEm);

  Snd_se_enem(EM3A_SE_HURT, pEm);
  pFp->Stuck_cnt = 0;
  if (EM3A_FP(pEm)->Jump_flg == 0) {
    EM3A_FP(pEm)->Wroutine_0 = 0;
    EM3A_FP(pEm)->Wroutine_1 = 0;
    EM3A_FP(pEm)->Wing_flg |= EM3A_WING_ANIM;
    SET_MOTION(pEm, EM3A_MOT_CRAWL, 0, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
    SET_ROUTINE(pEm, RT_MOVE, EM3A_MV_WAIT, 0, 0);
    pFp->Short_wait = 1;
    pFp->No_catch = 0;
    pFp->Rno1_stk = pEm->Routine_1;
    pFp->Rno2_stk = pEm->Routine_2;
    pFp->Rno3_stk = pEm->Routine_3;
  } else if (EM3A_FP(pEm)->On_wall) {
    Em3a_dmg_nml(pEm, Kan, Seq);
  } else {
    pEm->Routine_2 = 1;
    if (!EM3A_FP(pEm)->No_snd) {
      Snd_se_enem(EM3A_SE_HURT, pEm);
    }
    EM3A_FP(pEm)->No_snd = 0;
    Set_blood(pEm, 0, dieblood_type_tbl[pEm->Routine_1 - 1]);
    Dmg_ftl00_0(pEm, Kan, Seq);
  }
}

static void Dmg_ftl00_0(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  EM3A_FREE *pFp;

  pTg = EM3A_TARGET(pEm);
  pFp = EM3A_FP(pEm);
  pEm->Spd_x = 0;
  pEm->Spd_y = pFp->Spdy_stk;
  pEm->Spd_z = pFp->Spdz_stk;
  if (pEm->Spd_y < 0) {
    pEm->Spd_y = 40;
  }
  pEm->Timer0 = 40;
  Goto00(pEm, pTg->Pos_x, pTg->Pos_z, -256);
  pFp->Atck_ok = 0;
  pFp->Catch_ok = 0;
  pFp->Wall_ok = 0;
  Esc_dmg_ck(pEm);
  EM3A_FP(pEm)->Old_dmg = pEm->Routine_1;
  if (pEm->Move_no != EM3A_MOT_FLY) {
    SET_MOTION(pEm, EM3A_MOT_FLY, 0, 15, 0);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  EM3A_FP(pEm)->No_snd = 0;
}

void Em3a_dmg_combo(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Set_blood(pEm, (Rnd() + 1) & 1, 0);
  Em3a_dmg_nml(pEm, Kan, Seq);
}

void Em3a_dmg_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    Set_blood(pEm, 0, 7);
    Em3a_dmg_ftl00(pEm, Kan, Seq);
  } else {
    dmg_ftl_tbl[pEm->Routine_2](pEm, Kan, Seq);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
}

void Em3a_dmg_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  dmg_fire_tbl[pEm->Routine_2](pEm, Kan, Seq);
  if (pEm->Routine_2 != 3) {
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
  EM3A_FP(pEm)->Spdx_stk = pEm->Spd_x;
  EM3A_FP(pEm)->Spdy_stk = pEm->Spd_y;
  EM3A_FP(pEm)->Spdz_stk = pEm->Spd_z;
}

void Em3a_dmg_fire00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;
  PARTS_W *pP_ptr;

  Snd_se_enem(EM3A_SE_HURT, pEm);
  EM3A_FP(pEm)->Old_dmg = pEm->Routine_1;
  if (!(EM3A_FP(pEm)->Wing_flg & EM3A_WING_ON)) {
    pEm->Routine_1 = 7;
    Set_blood(pEm, 0, 3);
    return;
  }
  pEm->Damage_cnt |= DAMAGE_LOCK;
  if ((EM3A_FP(pEm)->Burn_cnt -= 15) < 0) {
    EM3A_FP(pEm)->Burn_cnt = 0;
  }
  if (EM3A_FP(pEm)->Burn_cnt == 0) {
    for (i = 3; i < 7; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Poly_rgb = wing_rgb_tbl[EM3A_FP(pEm)->Burn_cnt / 10];
    }
  }
  if (EM3A_FP(pEm)->Jump_flg == 0) {
    SET_ROUTINE_2_3(pEm, 2, 0);
  } else if (EM3A_FP(pEm)->On_wall) {
    SET_ROUTINE_2_3(pEm, 3, 0);
  } else {
    SET_ROUTINE_2_3(pEm, 1, 0);
    Dmg_ftl00_0(pEm, Kan, Seq);
  }
}

void Em3a_dmg_fire10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em3a_Mv_fly10(pEm, Kan, Seq);
  Set_fire(pEm, 3, Rnd() & 7);
}

void Em3a_dmg_fire20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;
  PARTS_W *pP_ptr;
  PARTS_W *pQ_ptr;
  EM3A_FREE *pFp;

  pFp = EM3A_FP(pEm);
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, EM3A_MOT_IDLE, 0, 0, 0);
    pEm->Pos_y = pEm->Ground;
    pFp->Wroutine_0 = 1;
    pFp->Wroutine_1 = 0;
    pFp->Wing_flg |= EM3A_WING_ANIM;
    if (pFp->Burn_cnt == 0) {
      for (i = 3; i < 7; i++) {
        pP_ptr = &pEm->pSin_parts_ptr[i];
        pP_ptr->Be_flg |= PARTS_SCALE;
        pP_ptr->Size_x = pP_ptr->Size_y = pP_ptr->Size_z = 0xfff;
      }
      pFp->Fire_cnt = 32;
    }
  case 1:
    for (i = 3; i < 7; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Size_x -= 128;
      pP_ptr->Size_y -= 128;
      pP_ptr->Size_z -= 128;
    }
    if (pP_ptr->Size_x <= 0x400) {
      pEm->Routine_3 = 2;
    }
    break;
  case 2:
    if (EM3A_FP(pEm)->Burn_cnt == 0) {
      pP_ptr = &pEm->pSin_parts_ptr[13];
      pQ_ptr = &pEm->pSin_parts_ptr[3];
      for (i = 0; i < 4; i++, pP_ptr++, pQ_ptr++) {
        pQ_ptr->Be_flg &= ~PARTS_SCALE;
        pQ_ptr->pTmd = pP_ptr->pTmd;
        pQ_ptr->pTmd2 = pP_ptr->pTmd2;
        pQ_ptr->pPacket = pP_ptr->pPacket;
        pQ_ptr->pPacket2 = pP_ptr->pPacket2;
        pQ_ptr->Poly_rgb = pP_ptr->Poly_rgb;
      }
      EM3A_FP(pEm)->Wing_flg = 0;
    } else {
      EM3A_FP(pEm)->Fire_cnt = 16;
    }
    EM3A_FP(pEm)->Wing_flg &= 0x7f;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    SET_ROUTINE(pEm, RT_MOVE, EM3A_MV_SELECT, 0, 0);
    pFp->Rno1_stk = pEm->Routine_1;
    pFp->Rno2_stk = pEm->Routine_2;
    pFp->Rno3_stk = pEm->Routine_3;
    break;
  }
}

void Em3a_dmg_fire30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em3a_Mv_wall20(pEm, Kan, Seq);
  Set_fire(pEm, 3, Rnd() & 7);
}

void Em3a_dmg_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    Set_fire(pEm, 8, Rnd() & 3);
    Set_fire(pEm, 8, (Rnd() & 3) + 4);
    Em3a_dmg_ftl00(pEm, Kan, Seq);
  } else {
    dmg_ftl_tbl[pEm->Routine_2](pEm, Kan, Seq);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
}

void Em3a_dmg_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    Em3a_dmg_ftl00(pEm, Kan, Seq);
    EM3A_FP(pEm)->Biri_cnt = 20;
  } else {
    dmg_ftl_tbl[pEm->Routine_2](pEm, Kan, Seq);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
}

void Em3a_dmg_fire2(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  dmg_fire2_tbl[pEm->Routine_2](pEm, Kan, Seq);
  if (pEm->Routine_2 != 3) {
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
  EM3A_FP(pEm)->Spdx_stk = pEm->Spd_x;
  EM3A_FP(pEm)->Spdy_stk = pEm->Spd_y;
  EM3A_FP(pEm)->Spdz_stk = pEm->Spd_z;
}

void Em3a_dmg_fire200(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;
  PARTS_W *pP_ptr;

  if (pEm->Routine_1 == EM3A_FP(pEm)->Old_dmg) {
    EM3A_FP(pEm)->No_snd = 1;
  }
  if ((EM3A_FP(pEm)->Burn_cnt -= 6) < 0) {
    EM3A_FP(pEm)->Burn_cnt = 0;
  }
  if (!(EM3A_FP(pEm)->Wing_flg & EM3A_WING_ON) || EM3A_FP(pEm)->Burn_cnt) {
    if (EM3A_FP(pEm)->No_fire == 0) {
      Set_fire(pEm, 3, Rnd() & 7);
      EM3A_FP(pEm)->No_fire = 15;
    }
    Em3a_dmg_nml(pEm, Kan, Seq);
  } else {
    pEm->Damage_cnt |= DAMAGE_LOCK;
    EM3A_FP(pEm)->Old_dmg = pEm->Routine_1;
    if (EM3A_FP(pEm)->Burn_cnt == 0) {
      for (i = 3; i < 7; i++) {
        pP_ptr = &pEm->pSin_parts_ptr[i];
        pP_ptr->Poly_rgb = wing_rgb_tbl[EM3A_FP(pEm)->Burn_cnt / 10];
      }
    }
    if (EM3A_FP(pEm)->No_snd == 0) {
      Snd_se_enem(EM3A_SE_HURT, pEm);
    }
    EM3A_FP(pEm)->No_snd = 0;
    if (EM3A_FP(pEm)->Jump_flg == 0) {
      SET_ROUTINE_2_3(pEm, 2, 0);
    } else if (EM3A_FP(pEm)->On_wall) {
      SET_ROUTINE_2_3(pEm, 3, 0);
    } else {
      SET_ROUTINE_2_3(pEm, 1, 0);
      Dmg_ftl00_0(pEm, Kan, Seq);
    }
  }
}

void Em3a_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Cdir_x = 0;
  em3a_die_tbl[pEm->Routine_1 - 1](pEm, Kan, Seq);
  Em_dead_flg_on(pEm);
}

void Em3a_Die_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  die_nml_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

void Em3a_Die_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Set_blood(pEm, 0, dieblood_type_tbl[pEm->Routine_1 - 1]);
  Snd_se_enem(EM3A_SE_DIE, pEm);
  if (EM3A_FP(pEm)->Jump_flg == 0) {
    SET_ROUTINE_2_3(pEm, 2, 0);
    Em3a_Die_nml20(pEm, Kan, Seq);
  } else {
    if (EM3A_FP(pEm)->On_wall) {
      pEm->Cdir_z = 0;
      Set_schit(pEm, 0);
    }
    SET_ROUTINE_2_3(pEm, 1, 0);
    Dmg_ftl00_0(pEm, Kan, Seq);
  }
}

void Em3a_Die_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em3a_Mv_fly10(pEm, Kan, Seq);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
}

void Em3a_Die_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    pEm->Pos_y = pEm->Ground;
    SET_MOTION(pEm, EM3A_MOT_DIE, 0, 15, 0);
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  }
}

void Em3a_Die_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong Dmg;

  Dmg = pEm->Routine_1;
  if (pEm->Routine_2 == 0) {
    if (Dmg == 9) {
      Set_blood(pEm, 0, 4);
    }
    Set_blood(pEm, 2, 1);
    if (pEm->Damage_no < 3 || Dmg != 9) {
      if (Dmg == 9 || Dmg == 17 || Dmg == 19) {
        for (i = 0; i < 13; i++) {
          pP_ptr = &pEm->pSin_parts_ptr[i];
          pP_ptr->Poly_rgb = 0x502040;
        }
        Set_blood(pEm, 0, 13);
      }
      pP_ptr = &pEm->pSin_parts_ptr[2];
      pP_ptr->Be_flg |= PARTS_BURST | PARTS_SCALE;
      BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y;
      BOMB_FP(pP_ptr)->Cnt0 = 0;
      BOMB_FP(pP_ptr)->V0_z = -30;
      BOMB_FP(pP_ptr)->V0_y = -20;
      BOMB_FP(pP_ptr)->G = 2;
      BOMB_FP(pP_ptr)->Gxz = -5;
      pP_ptr->Poly_rgb = 0x101010;
      pP_ptr->Size_x = 0xc00;
      pP_ptr->Size_y = 0xc00;
      pP_ptr->Size_z = 0xc00;
      for (i = 14; i < 18; i++) {
        Set_fire(pEm, 1, i);
        Set_fire(pEm, 12, i);
      }
    }
    Em3a_Die_nml00(pEm, Kan, Seq);
  } else {
    die_nml_tbl[pEm->Routine_2](pEm, Kan, Seq);
  }
}

void Em3a_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  die_fire_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

void Em3a_Die_fire00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  if (EM3A_FP(pEm)->Wing_flg & EM3A_WING_ON) {
    for (i = 0; i < 4; i++) {
      Set_fire(pEm, 4, Rnd() & 7);
      Set_fire(pEm, 3, Rnd() & 7);
    }
  }
  for (i = 0; i < 4; i++) {
    Set_fire(pEm, 4, i + 12);
  }
  for (i = 0; i < 13; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[i];
    pP_ptr->Poly_rgb = 0x3f3f3f;
  }
  Em3a_Die_nml00(pEm, Kan, Seq);
}

void Em3a_Die_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  if (pEm->Routine_2 == 0) {
    Set_fire(pEm, 8, Rnd() & 3);
    Set_fire(pEm, 8, (Rnd() & 3) + 4);
    Set_fire(pEm, 9, Rnd() & 3);
    Set_fire(pEm, 9, (Rnd() & 3) + 4);
    for (i = 0; i < 13; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Be_flg |= PARTS_SCALE;
      pP_ptr->Poly_rgb = 0x301040;
      pP_ptr->Size_x = 0x1000;
      pP_ptr->Size_y = 0x1000;
      pP_ptr->Size_z = 0x1000;
    }
    pP_ptr = &pEm->pSin_parts_ptr[1];
    pP_ptr->Be_flg |= PARTS_RYU;
    RYU_FP(pP_ptr)->Gt3_y = 0;
    RYU_FP(pP_ptr)->Gt4_y = 0;
    RYU_FP(pP_ptr)->R_timer = 30;
    RYU_FP(pP_ptr)->Gt3_gy = 30;
    RYU_FP(pP_ptr)->Gt4_gy = 30;
    Em3a_Die_nml00(pEm, Kan, Seq);
  } else {
    die_nml_tbl[pEm->Routine_2](pEm, Kan, Seq);
  }
  if (EM3A_FP(pEm)->Wing_flg) {
    for (i = 3; i < 7; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      if (pP_ptr->Size_x > 0xc00) {
        pP_ptr->Size_x -= 64;
        pP_ptr->Size_y -= 64;
        pP_ptr->Size_z -= 64;
      }
    }
  }
}

void Em3a_Die_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  if (pEm->Routine_2 == 0) {
    Set_blood(pEm, 2, 11);
    EM3A_FP(pEm)->Biri_cnt = 45;
    for (i = 0; i < 13; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Poly_rgb = 0x3f3f4f;
    }
    Em3a_Die_nml00(pEm, Kan, Seq);
  } else {
    die_nml_tbl[pEm->Routine_2](pEm, Kan, Seq);
  }
}

void Em3a_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Em3a_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 == 0) {
    pEm->Routine_1 = 1;
    pEm->Be_flg |= (BE_NO_OMA | BE_NO_OBA);
    G.Room_enemy_flg &= ~ROOM_EM3A_CATCH;
  }
  Em3a_kage_move(pEm);
}

static inline void Kage_color_set(KAGE_WORK *pKage, ulong Rgb) {
  *(ulong *)&pKage->Prim[0].r0 &= Swap32(0xff000000);
  *(ulong *)&pKage->Prim[0].r0 |= Swap32(Rgb);
  *(ulong *)&pKage->Prim[1].r0 &= Swap32(0xff000000);
  *(ulong *)&pKage->Prim[1].r0 |= Swap32(Rgb);
}

void Em3a_kage_move(ENEMY_WORK *pEm) {
  KAGE_WORK *pKage;

  pKage = (KAGE_WORK *)pEm->pKage_work;
  switch (EM3A_FP(pEm)->Kage_routine) {
  case 0:
    EM3A_FP(pEm)->Kage_routine = 1;
    Kage_color_set(pKage, 0xaf4faf);
    pEm->Timer3 = 90;
  case 1:
    pKage->Half_x += 10;
    pKage->Half_z += 14;
    if (!--pEm->Timer3) {
      EM3A_FP(pEm)->Kage_routine = 2;
    }
    break;
  case 2:
    break;
  }
}

void Pldamage_Em13a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_1) {
  case EM3A_PL_GRABBED:
    pEm->Routine_1 = EM3A_PL_HUNCH;
    SET_MOTION(pEm, EM3A_PLMOT_HUNCH, 0, 15, 0);
    pEm->Neck_flg |= NECK_OFF;
    Rumble_pulse(10, 0);
    Rumble_set(30, 150, 0);
  case EM3A_PL_HUNCH:
    if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
      pEm->Routine_1 = EM3A_PL_STRUGGLE;
      SET_MOTION(pEm, EM3A_PLMOT_STRUGGLE, 0, 15, 0);
    }
    break;
  case EM3A_PL_STRUGGLE:
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
    if (!(Rnd() & 7)) {
      Set_blood(pEm, dmg_parts_rnd[Rnd() & 3], 2);
      Rumble_pulse((Rnd() & 3) + 3, Rnd() & 3);
      Rumble_set((Rnd() & 3) + 2, 250, Rnd() & 3);
      Rumble_pulse((Rnd() & 3) + 3, (Rnd() & 3) + 3);
      Rumble_set((Rnd() & 3) + 2, 250, (Rnd() & 3) + 3);
    }
    break;
  case EM3A_PL_RELEASE:
    pEm->Routine_1 = EM3A_PL_RECOVER;
    SET_MOTION(pEm, EM3A_PLMOT_RECOVER, 0, 15, 0);
    Rumble_set(3, 120, 0);
    Rumble_set(10, 120, 0);
  case EM3A_PL_RECOVER:
    if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
      pEm->Neck_flg &= ~NECK_OFF;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Be_flg &= ~(BE_NO_OMA | BE_NO_OBA);
      SET_ROUTINE(pEm, RT_MOVE, PL_MV_IDLE, 0, 0);
    }
    break;
  }
  if (pEm->Routine_2) {
    pEm->Routine_2 = 0;
    Snd_se_stad(0x4020001, (VECTOR *)&pEm->Pos_x);
  }
}

static inline void Wing_set(ENEMY_WORK *pEm, ulong No, short Rx, short Ry) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[No & 0x3f];
  if (!(No & 0x40)) {
    pP_ptr->Cdir_x = -Rx;
    pP_ptr->Cdir_y = -Ry;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
  }
  pP_ptr += 2;
  if (!(No & 0x80)) {
    pP_ptr->Cdir_x = Rx;
    pP_ptr->Cdir_y = Ry;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
  }
}

void Em3a_Wing(ENEMY_WORK *pEm) {
  EM3A_FREE *pFp;

  pFp = EM3A_FP(pEm);
  if (pFp->Fire_cnt) {
    pFp->Fire_cnt--;
    if ((pFp->Wing_flg & EM3A_WING_ON) && (pFp->Fire_cnt & 1)) {
      Set_fire(pEm, 3, Rnd() & 7);
    }
  }
  if (pFp->Wing_flg & EM3A_WING_ANIM) {
    wing_move_tbl[pFp->Wroutine_0](pEm, pFp);
  }
}

void Em3a_Wing_dmg(ENEMY_WORK *pEm, EM3A_FREE *pFp) {
  if (pFp->Wroutine_1 == 0) {
    pFp->Wing_free = 12;
  }
  Wing_fast_main(pEm, pFp);
  if (--pFp->Wing_free == 0) {
    pFp->Wing_flg &= 0x7f;
  }
  Wing_set(pEm, 3, pFp->Fwing_ang, 0);
  Wing_set(pEm, 4, pFp->Bwing_ang, 0);
}

void Em3a_Wing_cont(ENEMY_WORK *pEm, EM3A_FREE *pFp) {
  Wing_fast_main(pEm, pFp);
  Wing_set(pEm, 3, pFp->Fwing_ang, 0);
  Wing_set(pEm, 4, pFp->Bwing_ang, 0);
}

void Em3a_Wing_right(ENEMY_WORK *pEm, EM3A_FREE *pFp) {
  if (pFp->Wroutine_1 == 0) {
    pFp->Wing_free = 0;
  }
  Wing_fast_main(pEm, pFp);
  if (pFp->Wing_free == 0) {
    if (pFp->Wroutine_1 == 2) {
      pFp->Wing_free = 1;
    }
  } else if (pFp->Wroutine_1 == 1) {
    pFp->Wing_flg &= 0x7f;
  }
  Wing_set(pEm, 0x83, pFp->Fwing_ang, 0);
  Wing_set(pEm, 0x84, pFp->Bwing_ang, 0);
}

static void Wing_fast_main(ENEMY_WORK *pEm, EM3A_FREE *pFp) {
  switch (pFp->Wroutine_1) {
  case 0:
    pFp->Wroutine_1 = 1;
    pFp->Bwing_ang = pFp->Fwing_ang = -256;
  case 1:
    pFp->Fwing_ang += 512;
    if (pFp->Fwing_ang >= 768) {
      pFp->Wroutine_1 = 2;
      pFp->Fwing_ang = 768;
    }
    break;
  case 2:
    pFp->Fwing_ang -= 512;
    if (pFp->Fwing_ang <= -256) {
      pFp->Wroutine_1 = 1;
      pFp->Fwing_ang = -256;
    }
    break;
  }
  pFp->Bwing_ang = pFp->Fwing_ang;
}

static ENEMY_WORK *Get_target_pl(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;

  pTg = PL;
  EM3A_FP(pEm)->Target_pl = 0;
  if ((G.Status_flg & STAT_SUB_PLAYER) && ((ulong)pEm->L_spl & 0xc0000000) == 0x40000000 &&
      (ulong)pEm->L_pl > ((ulong)pEm->L_spl & 0x3fffffff)) {
    pTg = G.pEnemy[1];
    EM3A_FP(pEm)->Target_pl = 1;
  }
  return pTg;
}

static ulong Touch_ck_main(ENEMY_WORK *pEm, ulong Pl, long Range, short Dir) {
  ENEMY_WORK *pTg;
  long dist;
  long ck;

  if (Pl) {
    pTg = G.pEnemy[1];
    dist = (ulong)pEm->L_spl & 0x3fffffff;
  } else {
    pTg = PL;
    dist = (long)pEm->L_pl;
  }
  ck = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, Dir);
  if (dist < Range && !ck && pTg->Life >= 0 && !(pTg->Damage_cnt & DAMAGE_LOCK)) {
    return 1;
  }
  return 0;
}

static long Bodyatck_ck(ENEMY_WORK *pEm) {
  if (Touch_ck_main(pEm, 0, 1850, 384)) {
    Snd_se_enem(EM3A_SE_HIT, pEm);
    if (Hard_flg) {
      if (Pl_life_down(20, LIFE_DOWN_CAN_KILL) != LIFE_DEAD) {
        Em3a_Pl_to_dmg(0, Cdir_ck(pEm, PL));
        Rumble_pulse(3, 0);
        Rumble_set(8, 0xfa, 0);
        return 1;
      }
      Em3a_Pl_to_die(0);
      PL->Be_flg |= BE_NO_OBA;
      Rumble_pulse(3, 0);
      Rumble_set(8, 0xfa, 0);
      return 2;
    } else {
      if (Pl_life_down(14, LIFE_DOWN_CAN_KILL) != LIFE_DEAD) {
        Em3a_Pl_to_dmg(0, Cdir_ck(pEm, PL));
        return 1;
      }
      Em3a_Pl_to_die(0);
      PL->Be_flg |= BE_NO_OBA;
      return 2;
    }
  }
  if ((G.Status_flg & STAT_SUB_PLAYER) && Touch_ck_main(pEm, 1, 1850, 384)) {
    Snd_se_enem(EM3A_SE_HIT, pEm);
    if (Hard_flg) {
      if (Spl_life_down(pEm, 14, LIFE_DOWN_CAN_KILL) != LIFE_DEAD) {
        Em3a_Pl_to_dmg(1, Cdir_ck(pEm, G.pEnemy[1]));
        return 1;
      }
      Em3a_Pl_to_die(1);
      return 2;
    } else {
      if (Spl_life_down(pEm, 14, LIFE_DOWN_CAN_KILL) != LIFE_DEAD) {
        Em3a_Pl_to_dmg(1, Cdir_ck(pEm, G.pEnemy[1]));
        return 1;
      }
      Em3a_Pl_to_die(1);
      return 2;
    }
  }
  return 0;
}

void Em3a_Pl_to_dmg(ulong pl, uchar dir) {
  ENEMY_WORK *pPl;

  pPl = pl ? G.pEnemy[1] : PL;
  pPl->Routine_0 = RT_DAMAGE;
  pPl->Routine_1 = dir + PL_DM_STAGGER;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
  pPl->Damage_cnt |= DAMAGE_LOCK;
}

void Em3a_Pl_to_die(ulong pl) {
  ENEMY_WORK *pPl;

  pPl = pl ? G.pEnemy[1] : PL;
  pPl->Routine_0 = RT_DIE;
  pPl->Routine_1 = 0;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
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
  pPl = EM3A_TARGET(pEm);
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

static void Set_fire(ENEMY_WORK *pEm, ulong Type, ulong Tbl) {
  short *pTbl;
  EM_BLOOD_TBL *pTbl2;
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  SVECTOR Sv2;

  pTbl = &fire_ofs_tbl[0][Tbl * 4];
  pTbl2 = &blood_id_tbl[Type & 0x7f];
  pP_ptr = &pEm->pSin_parts_ptr[*pTbl++];
  if (!(Type & 0x80)) {
    Sv.vx = *pTbl++;
    Sv.vy = *pTbl++;
    Sv.vz = *pTbl;
    Esp_call(ESP_BIT(pTbl2->Id & 0x7f, pTbl2->Type + pTbl2->Dir, pTbl2->Zoom), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  } else {
    Sv.vx = pP_ptr->Workm.t[0];
    Sv.vy = pEm->Ground;
    Sv.vz = pP_ptr->Workm.t[2];
    Sv2.vx = pTbl[0];
    Sv2.vy = 0;
    Sv2.vz = pTbl[2];
    Set_smoke(pEm, Type & 0x7f, &Sv, &Sv2);
  }
}

static void Set_smoke(ENEMY_WORK *pEm, ulong Type, SVECTOR *pBs, SVECTOR *pOf) {
  EM_BLOOD_TBL *pTbl;
  SVECTOR Sv;
  MATRIX M;

  pTbl = &blood_id_tbl[Type & 0x7f];
  RotMatrix((SVECTOR *)&pEm->Cdir_x, &M);
  ApplyMatrixSV(&M, pOf, &Sv);
  Sv.vx += pBs->vx;
  Sv.vy += pBs->vy;
  Sv.vz += pBs->vz;
  Esp_call(ESP_BIT(pTbl->Id & 0x7f, pTbl->Type + pTbl->Dir, pTbl->Zoom), (short)pEm->Cdir_y, &GsIDMATRIX, &Sv);
}

static void Set_schit(ENEMY_WORK *pEm, ulong Type) {
  if (Type == 0) {
    pEm->Atd[0].Ofs_y = -800;
    pEm->Atd[0].At_h = 1000;
    pEm->Atd[0].W = 800;
    pEm->Atd[0].D = 1400;
  } else {
    pEm->Atd[0].Ofs_y = 0;
    pEm->Atd[0].At_h = 2000;
    pEm->Atd[0].W = 4;
    pEm->Atd[0].D = 4;
  }
}

void (*Em3a_routine_0[8])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Init, Em3a_Move, Em3a_Damage, Em3a_Die, Em3a_Scenario, 0, 0, Em3a_Dead,
};

void (*Em3a_move_tbl[13])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Move_taiki, Em3a_Move_select, Em3a_Move_fly, Em3a_Move_atck, Em3a_Move_turn, Em3a_Move_walk,
  Em3a_Move_escturn, Em3a_Move_wall, Em3a_Move_ikaku, Em3a_Move_walk2, Em3a_Move_wallset,
  Em3a_Move_newfly, Em3a_Move_walk3,
};

static uchar atck_rnd00[8] = {
  EM3A_MV_WALK, EM3A_MV_TURN, EM3A_MV_WALK, EM3A_MV_TURN, EM3A_MV_WALK, EM3A_MV_TURN, EM3A_MV_WALK, EM3A_MV_TURN,
};

static uchar atck_rnd01[8] = {
  EM3A_MV_THREATEN, EM3A_MV_TURN, EM3A_MV_TURN, EM3A_MV_TURN, EM3A_MV_TURN, EM3A_MV_TURN, EM3A_MV_TURN, EM3A_MV_TURN,
};

static void (*move_fly_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Mv_fly00, Em3a_Mv_fly10, Em3a_Mv_fly20, Em3a_Mv_fly30,
};

static short fly_spd_tbl[4][4] = {
  {500, -140, 10, 0},
  {360, -340, 30, 0},
  {180, -320, 40, 0},
  {10, -200, 40, 0},
};

static short body_rot_tbl[8] = {0, 12, 24, 12, 0, -12, -24, -12};

static void (*move_atck_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Mv_atck00, Em3a_Mv_atck10, Em3a_Mv_atck20,
};

static uchar atck_mset_tbl[4] = {12, 9, 9, 12};

static void (*move_wall_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Mv_wall00, Em3a_Mv_wall10, Em3a_Mv_wall20,
};

static char wall_time_tbl[8] = {0, 15, 0, -15, 0, 15, 0, -15};

static void (*move_wallset_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Mv_wallset00, Em3a_Mv_wallset10, Em3a_Mv_wall20,
};

static void (*move_newfly_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Mv_fly00, Em3a_Mv_newfly10, Em3a_Mv_fly20, Em3a_Mv_newfly30,
};

void (*em3a_dmg_tbl[19])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_dmg_nml, Em3a_dmg_nml, Em3a_dmg_nml, Em3a_dmg_nml, Em3a_dmg_ftl, Em3a_dmg_ftl, Em3a_dmg_ftl,
  Em3a_dmg_ftl, Em3a_dmg_gnml, Em3a_dmg_fire, Em3a_dmg_H2SO4, Em3a_dmg_ftl, Em3a_dmg_nml,
  Em3a_dmg_spark, Em3a_dmg_combo, Em3a_dmg_fire2, Em3a_dmg_gnml, Em3a_dmg_combo, Em3a_dmg_gnml,
};

static uchar dieblood_type_tbl[20] = {0, 0, 0, 0, 1, 1, 1, 1, 3, 3, 9, 1, 1, 11, 0, 3, 3, 0, 3, 0};

static uchar dieblood_ofs_tbl[20] = {0, 12, 12, 12, 12, 12, 12, 12, 12, 0, 0, 0, 12, 0, 12, 0, 12, 0, 0, 0};

static void (*dmg_ftl_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_dmg_ftl00, Em3a_Mv_fly10, Em3a_Mv_fly20, Em3a_Mv_fly30,
};

static void (*dmg_fire_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_dmg_fire00, Em3a_dmg_fire10, Em3a_dmg_fire20, Em3a_dmg_fire30,
};

static ulong wing_rgb_tbl[3] = {0x1f1f1f, 0x2f2f2f, 0x3f3f3f};

static void (*dmg_fire2_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_dmg_fire200, Em3a_dmg_fire10, Em3a_dmg_fire20, Em3a_dmg_fire30,
};

void (*em3a_die_tbl[19])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Die_nml, Em3a_Die_nml, Em3a_Die_nml, Em3a_Die_nml, Em3a_Die_gnml, Em3a_Die_gnml,
  Em3a_Die_gnml, Em3a_Die_gnml, Em3a_Die_gnml, Em3a_Die_fire, Em3a_Die_H2SO4, Em3a_Die_nml,
  Em3a_Die_nml, Em3a_Die_spark, Em3a_Die_nml, Em3a_Die_fire, Em3a_Die_gnml, Em3a_Die_nml,
  Em3a_Die_gnml,
};

static void (*die_nml_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Die_nml00, Em3a_Die_nml10, Em3a_Die_nml20,
};

static void (*die_fire_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3a_Die_fire00, Em3a_Die_nml10, Em3a_Die_nml20,
};

static uchar dmg_parts_rnd[4] = {8, 9, 8, 12};

static void (*wing_move_tbl[3])(ENEMY_WORK *pEm, EM3A_FREE *pFp) = {
  Em3a_Wing_dmg, Em3a_Wing_cont, Em3a_Wing_right,
};

static EM_BLOOD_TBL blood_id_tbl[14] = {
  {0, 1, 24, 8192},
  {0, 1, 24, 10240},
  {0, 1, 0, 6144},
  {133, 4, 0, 4096},
  {133, 1, 0, 4096},
  {32, 0, 0, 10240},
  {33, 0, 0, 8192},
  {133, 4, 0, 6144},
  {132, 7, 8, 4096},
  {132, 7, 8, 6144},
  {134, 0, 0, 4096},
  {132, 4, 8, 8192},
  {0, 1, 8, 10240},
  {133, 1, 0, 6144},
};

static short fire_ofs_tbl[18][4] = {
  {3, 0, 0, 0},
  {3, -200, 0, -1400},
  {3, 400, 0, -800},
  {4, 0, 0, -500},
  {5, 0, 0, 0},
  {5, 200, 0, 1300},
  {5, -300, 0, 900},
  {6, 0, 0, 400},
  {3, -600, -200, -1300},
  {3, 500, -100, -1400},
  {5, 700, -300, 1500},
  {5, -400, -200, 1600},
  {0, 0, -300, 0},
  {0, 0, -290, 0},
  {0, -500, -300, 600},
  {0, -750, 50, -450},
  {0, -900, -50, 200},
  {0, -1000, 300, -700},
};
