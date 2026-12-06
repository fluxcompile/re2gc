#include "em25.h"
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
#include "sce.h"
#include "sound.h"
#include "spl.h"
#include "sub.h"

static void Em25_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Move_floor(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv000(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static long Em25_mv08sp(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Move_ceiling(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv001(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv011(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv071(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Move_walldown(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_wall_init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall000(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall200(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall40(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall50(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall60(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall70(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static short Get_wallshot(ENEMY_WORK *pEm);
static void Em25_Move_wallset(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall001(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Mv_wall201(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl110(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl111(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl112(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl12(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl210(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_ftl211(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_combo(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_dm_fire2(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_nml100(ENEMY_WORK *pEm);
static void Em25_Die_nml101(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_nml1010(ENEMY_WORK *pEm);
static void Em25_Die_nml102(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_nml200(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_nml201(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_nml30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_ftl(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_ftl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_ftl10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_ftl20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_ftl200(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_ftl30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Die_break_set(ENEMY_WORK *pEm);
static void Em25_Die_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Die_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_Scenario(void);
static void Em25_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em25_kage_move(ENEMY_WORK *pEm);
static void Em25_float_move(ENEMY_WORK *pEm);
static void Em25_foot_set(ENEMY_WORK *pEm, uchar Flg);
static short Em25_goto00(ENEMY_WORK *pEm, short Add_dir);
static long Ck_lock_wall(ENEMY_WORK *pEm);
static void Em25_wall_rot(ENEMY_WORK *pEm, short Dir);
static void Em25_add_speed(ENEMY_WORK *pEm, long Add_x, long Add_y, long Add_z);
static long Ck_wall_edge(ENEMY_WORK *pEm, short Scdir);
static long Ck_near_wall(ENEMY_WORK *pEm, SCA_DATA *pSc, short dir);
static long Ck_wall_other(ENEMY_WORK *pEm, short R);
static short Ck_wall_to_pl(ENEMY_WORK *pEm, short Add_dir);
static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type);
static void Set_poison(ENEMY_WORK *pEm, ulong Type, short Dir);
static ulong atck_ck_main(ENEMY_WORK *pEm, ulong pl, long R);
static ulong Em25_atck_ck(ENEMY_WORK *pEm, long R, long H);
static long Foot_break_set(ENEMY_WORK *pEm);
static void Em25_Set_child(ENEMY_WORK *pEm, ushort type, uchar cnt);
static void Em25_Pl_to_dmg(ulong pl, uchar dir);
static void Em25_Pl_to_die(ulong Target);
static ENEMY_WORK * Get_target_pl(ENEMY_WORK *pEm);
static void Set_foot_se(ENEMY_WORK *pEm);
static void Chg_modelcol(ENEMY_WORK *pEm, ulong Rgb);
static long Ck_land(ENEMY_WORK *pEm, long Fe, long Fg, long Fw);
static void Em25_spark_move(ENEMY_WORK *pEm);
static void Set_gunrange(ENEMY_WORK *pEm);

static ushort Em25_life_jp[16] = {99, 99, 99, 99, 119, 99, 99, 119, 99, 99, 99, 119, 99, 89, 99, 99};

static ushort Em25_life_easy_jp[16] = {79, 89, 99, 79, 49, 89, 79, 69, 89, 69, 89, 89, 99, 69, 49, 79};

static ushort Em25_life[16] = {109, 109, 109, 109, 129, 109, 109, 129, 109, 109, 109, 129, 109, 99, 109, 109};

static ushort Em25_life_easy[16] = {79, 89, 99, 79, 49, 89, 79, 69, 89, 69, 89, 89, 99, 69, 49, 79};

static ATD Em25_hit_tbl[4] = {
  {0, 0, 0, 800, 800, 0, 0, -1400, 1000, 1000, 1400, 0},
  {0, 0, 0, 30, 30, 0, 0, -100, 1000, 1000, 1400, 0},
  {0, 0, 0, 30, 30, 0, 0, 0, 1000, 1000, 1400, 0},
  {0, 0, 0, 5, 5, 0, 0, -1, 5, 5, 1, 0},
};

static void (*Em25_routine_0[8])() = {
  Em25_Init, Em25_Move, Em25_Damage, Em25_Die, Em25_Scenario, 0, 0, Em25_Dead,
};

static void (*Em25_move_tbl[4])() = {
  Em25_Move_floor, Em25_Move_ceiling, Em25_Move_walldown, Em25_Move_wallset,
};

static void (*Em25_floor_tbl[10])() = {
  Em25_mv000, Em25_mv01, Em25_mv01, Em25_mv01, Em25_mv04, Em25_mv05, Em25_mv05, Em25_mv07,
  Em25_mv08, Em25_mv09,
};

static long Em25_mv01_tbl[3][3] = {{EM25_MOT_WALK, 48, 100}, {EM25_MOT_WALK_SLOW, 16, 60}, {EM25_MOT_WALK_SLOW, 16, 20}};

void Em125(ENEMY_WORK *pEm) {
  long y;

  if (!(G.Stop_flg & STOP_ENEMY)) {
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    if (EM25_FP(pEm)->No_fire) {
      EM25_FP(pEm)->No_fire--;
    }
    (*Em25_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    pEm->nFloor = -pEm->Pos_y / 1800;
    Oba_ck_em(pEm);
    Sca_ck_em(pEm, 0x600);
    Em25_kage_move(pEm);
    Em25_spark_move(pEm);
  } else if (EM25_FP(pEm)->Float_flg) {
    y = Water_ck(pEm->Pos_x, pEm->Pos_z);
    if (pEm->Ground > y + 70) {
      pEm->Pos_y = y + 70;
    } else {
      pEm->Pos_y = pEm->Ground;
    }
  }
}

static void Em25_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;
  ulong i;
  PARTS_W *pO_ptr;

  pEm->Be_flg |= BE_BLOOD_MASK;
  SET_ROUTINE(pEm, RT_MOVE, 0, 0, 0);
  if (G.System_flg & SYS_US) {
    pEm->Life = (G.System_flg & SYS_EASY ? Em25_life_easy[Rnd() & 0xf] : Em25_life[Rnd() & 0xf]) + (Rnd() & 3);
  } else {
    pEm->Life = (G.System_flg & SYS_EASY ? Em25_life_easy_jp[Rnd() & 0xf] : Em25_life_jp[Rnd() & 0xf]) + (Rnd() & 3);
  }
  pEm->D_life_u = 6;
  pEm->D_life_c = 6;
  pEm->D_life_d = 6;
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  for (i = 0; i < 12; i++) {
    (&pEm->Free)[i] = 0;
  }
  if (Hard_flg) {
    pEm->Life *= 2;
  }
  SET_MOTION(pEm, EM25_MOT_WALK_FAST, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  pO_ptr = &pEm->pSin_parts_ptr[8];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 8;
  NECK_FP(pO_ptr)->N_rot_y = 0;
  NECK_FP(pO_ptr)->N_rot_z = 0;
  NECK_FP(pO_ptr)->Add_dir_y = 96;
  NECK_FP(pO_ptr)->Add_dir_z = 96;
  NECK_FP(pO_ptr)->L_rot_y = 512;
  NECK_FP(pO_ptr)->L_rot_z = 312;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x3200320, 0, (VECTOR *)&pEm->Pos_x);
  pFp = EM25_FP(pEm);
  pFp->Foot_cnt = 8;
  pEm->nOba = 1;
  pEm->Atd[0] = Em25_hit_tbl[0];
  pEm->Eff_at_r = 800;
  if (!Ck_em_id(pEm, &pFp->pPartner, 37, 1)) {
    pFp->pPartner = 0;
  }
  switch (pEm->Type & 0xf) {
    case 0:
      pFp->Place = 0;
      pFp->Flip = 0;
      pEm->Be_flg |= (BE_JTG_MID | BE_JTG_LOW);
      break;
    case 2:
    case 3:
      pFp->Place = 1;
      pFp->Flip = 2048;
      pEm->Cdir_z = 2048;
      pEm->Atd[0].Ofs_y = 0;
      pEm->Be_flg |= BE_JTG_HIGH;
      pFp->Down_point = pEm->Pos_y + 1250;
      break;
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
    case 11:
      pFp->Place = 3;
      pFp->Flip = 2048;
      pFp->Wall_pos = ((uchar)pEm->Type - 4) >> 1;
      pEm->Cdir_y = pFp->Wall_pos << 10;
      pEm->Atd[0] = Em25_hit_tbl[2];
      Sca_ck_hit((VECTOR *)&pEm->Pos_x, 800, 1 << pEm->nFloor, 0x400);
      Ck_lock_wall(pEm);
      if (!(pEm->Type & 0xf0)) {
        pFp->Down_point = -3960;
      } else {
        pFp->Down_point = ((pEm->Type & 0xf0) >> 4) * -1800 + 1250;
      }
      pFp->Kage_routine = 1;
      break;
  }
}

static void Em25_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  Get_target_pl(pEm);
  (*Em25_move_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
  Set_gunrange(pEm);
  if (pFp->at_cnt) {
    pFp->at_cnt--;
  }
  if (pFp->Nowall_cnt) {
    pFp->Nowall_cnt--;
  }
  if (pFp->sch_flg) {
    pFp->sc_timer++;
  } else {
    pFp->sc_timer = 0;
    pFp->Rno1_bak = pEm->Routine_1;
    pFp->Rno2_bak = pEm->Routine_2;
    pFp->Rno3_bak = pEm->Routine_3;
  }
}

static void Em25_Move_floor(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em25_floor_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em25_mv_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM25_MOT_IDLE, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() + 10) & 0x1f;
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_WALK, 0, 0);
        if (Rnd() & 1) {
          SET_ROUTINE(pEm, RT_MOVE, EM25_MV_TURN, 0, 0);
        }
      }
      break;
  }
}

static void Em25_mv000(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir0;
  ushort LL;
  short Dir1;
  short Dir2;

  Em25_mv_taiki(pEm, Kan, Seq);
  LL = EM25_FP(pEm)->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl;
  Dir0 = Em25_goto00(pEm, 128);
  Dir2 = Em25_goto00(pEm, 256);
  Dir1 = Em25_goto00(pEm, 1024);
  if (Dir1 && LL < 8000) {
    SET_ROUTINE(pEm, RT_MOVE, EM25_MV_FACE, 0, 0);
  }
  if (G.Room_player_flg & ROOM_PL_SHOT) {
    SET_ROUTINE(pEm, RT_MOVE, EM25_MV_DODGE, 0, 0);
    if (Rnd() & 1) {
      SET_ROUTINE(pEm, RT_MOVE, EM25_MV_FACE, 0, 0);
    }
  }
  if (!EM25_FP(pEm)->at_cnt) {
    if (LL < 7500 && !Dir0 && LL > 3000) {
      SET_ROUTINE(pEm, RT_MOVE, EM25_MV_ATTACK, 0, 0);
    }
    if (LL < 6000 && !Dir0 && LL > 1000) {
      if ((1 << (Rnd() & 0xf) & 0x340)) {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_SPIT, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_ATTACK, 0, 0);
      }
    }
  }
}

static void Em25_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(Em25_mv01_tbl[pEm->Routine_1 - 1][0] + 0x30000);
      pEm->Routine_2 = 1;
      pEm->Spd_z = 0;
      pEm->Timer0 = Rnd() & 0x2e;
    case 1:
      pEm->Cdir_y += Em25_goto00(pEm, Em25_mv01_tbl[pEm->Routine_1 - 1][1]);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      Set_foot_se(pEm);
      Em25_foot_set(pEm, 1);
      pEm->Timer1 = pEm->Spd_x;
      pEm->Spd_x += Em25_mv01_tbl[pEm->Routine_1 - 1][2];
      if (pEm->Timer0-- == 0 || (!EM25_FP(pEm)->Place &&
                                  (EM25_FP(pEm)->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl) < 1500)) {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
      }
      break;
  }
  Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
}

static void Em25_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM25_MOT_WALK_SLOW, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() + 10) & 0x3f;
      pEm->Timer1 = 24;
      if (Rnd() & 1) {
        pEm->Timer1 = -24;
      }
      if (EM25_FP(pEm)->Place) {
        pEm->Timer1 = -pEm->Timer1;
      }
    case 1:
      pEm->Cdir_y += pEm->Timer1;
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      Set_foot_se(pEm);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
      }
      break;
  }
}

static void Em25_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Add_dir;
  long Em25_mv03_tbl[2][2] = {{EM25_MOT_WALK, 128}, {EM25_MOT_WALK_SLOW, 32}};

  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(Em25_mv03_tbl[pEm->Routine_1 - 5][0] + 0x30000);
      pEm->Routine_2 = 1;
      pEm->Timer1 = (Rnd() & 0x1f) + 60;
    case 1:
      Add_dir = Em25_goto00(pEm, Em25_mv03_tbl[pEm->Routine_1 - 5][1]);
      pEm->Cdir_y += Add_dir;
      if (pEm->Timer1-- == 0 || !Add_dir) {
        pEm->Routine_2 = 2;
      }
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      Set_foot_se(pEm);
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
      break;
  }
}

static void Em25_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  short Dir;

  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM25_MOT_REAR_UP, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_z = 0;
    case 1:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      pEm->Spd_x = 100;
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      SET_MOTION(pEm, EM25_MOT_REARED, 0, 3, 0);
      pEm->Timer0 = (Rnd() & 0x1f) + 20;
      pEm->Routine_2 = 3;
    case 3:
      Dir = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 64);
      pEm->Cdir_y += Dir;
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      if (!Dir) {
        pEm->Routine_2 = 4;
      }
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 6;
      }
      break;
    case 4:
      SET_MOTION(pEm, EM25_MOT_REARED, 0, 3, 0);
      pEm->Routine_2 = 5;
      pEm->Timer0 = (Rnd() & 0x1f) + 10;
      pEm->Spd_x = 300;
    case 5:
      Goto00(pEm, pTg->Pos_x, pTg->Pos_z, 16);
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      if (pEm->Timer0-- == 0 || pEm->At_em_no != 255 || (pEm->Sca_info & 1) ||
          Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 512)) {
        pEm->Routine_2 = 6;
      }
      if (Em25_atck_ck(pEm, 1500, 4300)) {
        pEm->Routine_2 = 6;
      }
      break;
    case 6:
      SET_MOTION(pEm, EM25_MOT_REAR_DOWN, 0, 3, 0);
      pEm->Spd_x = 100;
      pEm->Routine_2 = 7;
    case 7:
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 8:
      SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
      EM25_FP(pEm)->at_cnt = 15;
      break;
  }
  Set_foot_se(pEm);
}

static void Em25_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Off_sv;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM25_MOT_SPIT, 0, 3, 0);
      pEm->Routine_2 = 1;
      Set_poison(pEm, EM25_FP(pEm)->Place + 8, pEm->Cdir_y + EM25_FP(pEm)->Flip);
    case 1:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
      EM25_FP(pEm)->at_cnt = 15;
      break;
    case 3:
      if (Em25_mv08sp(pEm, Kan, Seq)) {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
        EM25_FP(pEm)->at_cnt = 15;
      }
      break;
  }
  Set_foot_se(pEm);
  Em_seq_sound(pEm);
}

static long Em25_mv08sp(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong type;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION(pEm, EM25_MOT_SPIT_HIGH, 0, 3, 0);
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      if (Get_le32(pEm->pNow_seq) & EM25_SEQ_SPIT) {
        pEm->Routine_3 = 2;
        Snd_se_enem(EM25_SE_SPIT, pEm);
        if (EM25_FP(pEm)->Place < 2) {
          Set_poison(pEm, EM25_FP(pEm)->Place + 8, pEm->Cdir_y + EM25_FP(pEm)->Flip);
          break;
        }
        type = (EM25_FP(pEm)->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl) < 3000 ? 137 : 136;
        Set_poison(pEm, type, Get_wallshot(pEm));
        break;
      }
      break;
    case 2:
      if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
        pEm->Routine_3 = 3;
      }
      break;
    case 3:
      return 1;
  }
  return 0;
}

static void Em25_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX Tm;
  SVECTOR Tsv;
  ENEMY_WORK *pTg;

  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM25_MOT_HOP, 0, 3, 0);
      pEm->Routine_2 = 1;
      Tsv.vy = Direction_ck(pEm->Pos_x, pEm->Pos_z, pTg->Pos_x, pTg->Pos_z);
      Tsv.vx = 0;
      Tsv.vy += Rnd() + 896 + (Rnd() & 1) * 0x800;
      Tsv.vz = 0;
      pEm->Timer0 = Tsv.vy;
      RotMatrix(&Tsv, &Tm);
      Tsv.vx = (Rnd() & 0x3f) + 400;
      Tsv.vy = 0;
      Tsv.vz = 0;
      ApplyMatrixSV(&Tm, &Tsv, (SVECTOR *)&pEm->Spd_x);
    case 1:
      pEm->Cdir_y += Em25_goto00(pEm, 96);
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip + pEm->Timer0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
      EM25_FP(pEm)->sc_timer = 0;
      break;
  }
}

static void (*Em25_ceiling_tbl[12])() = {
  Em25_mv001, Em25_mv011, Em25_mv011, Em25_mv011, Em25_mv04, Em25_mv05, Em25_mv05, Em25_mv071,
  Em25_mv08, Em25_mv09, Em25_mv0a, Em25_mv0b,
};

static void Em25_Move_ceiling(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em25_ceiling_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em25_mv001(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir0;
  ushort LL;
  short Dir2;
  short Dir1;

  Em25_mv_taiki(pEm, Kan, Seq);
  LL = EM25_FP(pEm)->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl;
  Dir0 = Em25_goto00(pEm, 128);
  Dir2 = Em25_goto00(pEm, 256);
  Dir1 = Em25_goto00(pEm, 1024);
  if (G.Room_player_flg & ROOM_PL_SHOT) {
    SET_ROUTINE(pEm, RT_MOVE, EM25_MV_DODGE, 0, 0);
    if (Rnd() & 1) {
      SET_ROUTINE(pEm, RT_MOVE, EM25_MV_FACE, 0, 0);
    }
  }
  if (!EM25_FP(pEm)->at_cnt) {
    if (LL < 7500 && LL > 3000) {
      if (!Dir0 && (1 << (Rnd() & 0xf) & 0x340)) {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_ATTACK, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_WALK, 0, 0);
      }
    }
    if (LL < 3000 && !Dir0) {
      if ((1 << (Rnd() & 0xf) & 0x340)) {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_SPIT, 0, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_ATTACK, 0, 0);
      }
    }
  }
}

static void Em25_mv011(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  long Dist;

  Dist = 9999;
  Em25_mv01(pEm, Kan, Seq);
  pTg = EM25_FP(pEm)->pPartner;
  if (pTg && pTg->Routine_0 != RT_DEAD) {
    Dist = SquareRoot0((pEm->Pos_x - pTg->Pos_x) * (pEm->Pos_x - pTg->Pos_x) +
                       (pEm->Pos_z - pTg->Pos_z) * (pEm->Pos_z - pTg->Pos_z));
    if (EM25_FP(pTg)->Place <= 1) {
      Dist = 9999;
    }
  }
  if (!Sca_ck_hit((VECTOR *)&pEm->Pos_x, 800, 1 << pEm->nFloor, 0x200) &&
      Sca_ck_hit((VECTOR *)&pEm->Pos_x, 800, 1 << pEm->nFloor, 0x400)) {
    if (Dist < 2500) {
      pEm->Routine_1 = pTg ? EM25_MV_AVOID : EM25_MV_TURN;
      SET_ROUTINE_2_3(pEm, 0, 0);
    } else if (!EM25_FP(pEm)->Nowall_cnt && !(G.Room_enemy_flg & ROOM_EM25_TO_WALL)) {
      if ((EM25_FP(pEm)->Wall_pos = Ck_lock_wall(pEm))) {
        EM25_FP(pEm)->Wall_pos--;
        if (!Ck_wall_edge(pEm, 1024) && !Ck_wall_edge(pEm, -1024) && Ck_near_wall(pEm, EM25_FP(pEm)->pWall, EM25_FP(pEm)->Wall_pos)) {
          pEm->Routine_1 = EM25_MV_TO_WALL;
          SET_ROUTINE_2_3(pEm, 0, 0);
          EM25_FP(pEm)->Cont_flg = 1;
          G.Room_enemy_flg |= ROOM_EM25_TO_WALL;
        }
      }
    } else {
      pEm->Routine_1 = EM25_MV_TURN;
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
  }
}

static void Em25_mv071(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Add_dir;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM25_MOT_REAR_UP, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_z = 0;
    case 1:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      pEm->Spd_x = 100;
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      break;
    case 2:
      SET_MOTION(pEm, EM25_MOT_REARED, 0, 3, 0);
      pEm->Timer0 = (Rnd() & 0x1f) + 45;
      pEm->Routine_2 = 3;
    case 3:
      Add_dir = Em25_goto00(pEm, 64);
      pEm->Cdir_y += Add_dir;
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      if (!Add_dir) {
        pEm->Routine_2 = 4;
      }
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 6;
      }
      break;
    case 4:
      SET_MOTION(pEm, EM25_MOT_REARED, 0, 3, 0);
      pEm->Routine_2 = 5;
      pEm->Timer0 = (Rnd() & 0x1f) + 10;
      pEm->Timer2 = 1;
      pEm->Spd_x = 300;
    case 5:
      pEm->Cdir_y += Em25_goto00(pEm, 16);
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      if (!--pEm->Timer2) {
        Snd_se_enem(EM25_SE_SPIT, pEm);
        Set_poison(pEm, 138, pEm->Cdir_y);
        pEm->Timer2 = 12;
      }
      if (pEm->Timer0-- == 0 || (short)Em25_goto00(pEm, 512) || (pEm->Sca_info & 1) || pEm->At_em_no != 255) {
        pEm->Routine_2 = 6;
      }
      break;
    case 6:
      SET_MOTION(pEm, EM25_MOT_REAR_DOWN, 0, 3, 0);
      pEm->Spd_x = 100;
      pEm->Routine_2 = 7;
    case 7:
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 8:
      SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
      EM25_FP(pEm)->at_cnt = 60;
      break;
  }
  Set_foot_se(pEm);
}

static void Em25_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Cdir_y &= 0xfff;
      pEm->Timer0 = (EM25_FP(pEm)->Sc_dir - pEm->Cdir_y) & 0xfff;
      pEm->Timer1 = 24;
      if (pEm->Timer0 & 0x800) {
        pEm->Timer0 = (pEm->Cdir_y - EM25_FP(pEm)->Sc_dir) & 0xfff;
        pEm->Timer1 = -pEm->Timer1;
      }
      SET_MOTION(pEm, EM25_MOT_WALK_SLOW, 0, 3, 0);
    case 1:
      if (pEm->Timer0 > 0) {
        pEm->Cdir_y += pEm->Timer1;
        pEm->Timer0 -= 24;
      } else {
        pEm->Routine_2 = 2;
        pEm->Cdir_y = EM25_FP(pEm)->Sc_dir;
      }
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      pEm->Routine_2 = 3;
      pEm->Spd_x = 25;
      pEm->Spd_z = 0;
      pEm->Atd[0] = Em25_hit_tbl[1];
      SET_MOTION(pEm, EM25_MOT_LEAP, 0, 3, 0);
    case 3:
      Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
      if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
        SET_ROUTINE(pEm, RT_MOVE, EM25_WALL_INIT, 0, 0);
        EM25_FP(pEm)->Place = 2;
        pEm->Spd_x = 450;
        Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
        pEm->Pos_y += 1250;
        EM25_FP(pEm)->Down_point = pEm->Pos_y;
        EM25_FP(pEm)->Cont_flg = 0;
        G.Room_enemy_flg &= ~ROOM_EM25_TO_WALL;
        Em25_Mv_wall000(pEm, Kan, Seq);
      }
      break;
  }
  Set_foot_se(pEm);
}

static void Em25_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;

  pTg = EM25_FP(pEm)->pPartner;
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM25_MOT_WALK, 0, 3, 0);
    pEm->Timer0 = 60;
    pEm->Timer1 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 0x40);
  }
  pEm->Cdir_y += pEm->Timer1;
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  Set_foot_se(pEm);
  Em25_foot_set(pEm, 1);
  pEm->Spd_x += Em25_mv01_tbl[0][2];
  if (--pEm->Timer0 == 0) {
    SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
  }
  if (!(pEm->Sca_info & 1)) {
    Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
  }
}

static void (*move_wall_tbl[8])() = {
  Em25_Mv_wall000, Em25_Mv_wall10, Em25_Mv_wall200, Em25_Mv_wall30, Em25_Mv_wall40, Em25_Mv_wall50,
  Em25_Mv_wall60, Em25_Mv_wall70,
};

static short ceil_turn_tbl[8] = {64, -64, 64, -64, 32, -64, 64, -32};

static void Em25_Move_walldown(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;

  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  (*move_wall_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em25_wall_init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (EM25_FP(pEm)->Wall_pos & 1) {
    pEm->Cdir_x = pEm->Cdir_y;
    pEm->Cdir_z = 0;
  } else {
    pEm->Cdir_x = 0;
    pEm->Cdir_z = 1024;
  }
  pEm->Atd[0] = Em25_hit_tbl[2];
  EM25_FP(pEm)->Sc_dir = 0;
  EM25_FP(pEm)->Kage_routine = 1;
  SET_MOTION(pEm, EM25_MOT_IDLE, 0, 3, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
}

static void Em25_Mv_wall000(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long dist;
  long water;
  ENEMY_WORK *pTg;

  Em25_wall_init(pEm, Kan, Seq);
  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  dist = pTg->Pos_y - pEm->Pos_y;
  if (dist > 3500) {
    water = Water_ck(pEm->Pos_x, pEm->Pos_z);
    if (water >= pEm->Ground) {
      pEm->Timer0 = (dist - 3500) / 100;
    } else {
      if ((pEm->Timer0 = (water - 2200 - pEm->Pos_y) / 100) < 0) {
        pEm->Timer0 = 0;
      }
    }
    if (pEm->Timer0) {
      pEm->Timer0 += Rnd() & 3;
      pEm->Routine_1 = EM25_WALL_CRAWL;
      SET_ROUTINE_2_3(pEm, 0, 0);
      EM25_FP(pEm)->Em_next = 2;
      return;
    }
  }
  pEm->Routine_1 = EM25_WALL_WAIT;
  SET_ROUTINE_2_3(pEm, 1, 0);
  pEm->Timer0 = (Rnd() & 0xf) + 30;
}

static void Em25_Mv_wall10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pEm->Spd_x = 100;
    pEm->Spd_y = 0;
    pEm->Spd_z = 0;
    SET_MOTION(pEm, EM25_MOT_WALK, 0, 3, 0);
  }
  if (pEm->Timer0 != 0) {
    Em25_add_speed(pEm, 0, 0, 0);
    pEm->Timer0--;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  Set_foot_se(pEm);
  if (pEm->Timer0 == 0) {
    pEm->Routine_1 = EM25_FP(pEm)->Em_next;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pEm->Timer0 = (Rnd() & 0xf) + 0xf;
  }
}

static void Em25_Mv_wall200(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM25_MOT_IDLE, 0, 3, 0);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  if (!--pEm->Timer0) {
    if ((EM25_FP(pEm)->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl) < 3000 && (1 << (Rnd() & 0xf) & 0x340)) {
      pEm->Routine_1 = EM25_WALL_SPIT;
    } else {
      pEm->Routine_1 = EM25_WALL_TURN;
    }
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

static void Em25_Mv_wall30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer1 = Ck_wall_to_pl(pEm, 32);
      if (!pEm->Timer1) {
        pEm->Routine_1 = EM25_WALL_SPIT;
        SET_ROUTINE_2_3(pEm, 0, 0);
        break;
      }
      pEm->Timer0 = pEm->Timer1 > 0 ? 1024 : -1024;
      if (!EM25_FP(pEm)->Wall_pos) {
        pEm->Timer0 = -pEm->Timer0;
      }
    case 1:
      pEm->Routine_2 = 2;
      pEm->Timer2 = (Rnd() & 0xf) + 15;
      SET_MOTION(pEm, EM25_MOT_WALK, 0, 3, 0);
    case 2:
      Em25_wall_rot(pEm, pEm->Timer1);
      if ((EM25_FP(pEm)->Sc_dir & 0xfff) == (pEm->Timer0 & 0xfff)) {
        pEm->Routine_1 = EM25_WALL_ATTACK;
        SET_ROUTINE_2_3(pEm, 0, 0);
        break;
      }
      if (!--pEm->Timer2) {
        pEm->Routine_2 = 3;
        pEm->Timer2 = (Rnd() & 0xf) + 1;
        SET_MOTION(pEm, EM25_MOT_IDLE, 0, 3, 0);
      }
      break;
    case 3:
      if (!--pEm->Timer2) {
        pEm->Routine_2 = 1;
      }
      break;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  Set_foot_se(pEm);
}

static void Em25_Mv_wall40(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort dd;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer1 = !EM25_FP(pEm)->Em_next ? ceil_turn_tbl[Rnd() & 7] : 64;
      EM25_FP(pEm)->Cont_flg = 1;
    case 1:
      pEm->Routine_2 = 2;
      if (!EM25_FP(pEm)->Em_next) {
        pEm->Timer2 = (Rnd() & 0xf) + 15;
      } else {
        pEm->Timer2 = -1;
      }
      if (__abs(pEm->Timer1) == 32) {
        SET_MOTION(pEm, EM25_MOT_WALK, 0, 3, 0);
      } else {
        SET_MOTION(pEm, EM25_MOT_WALK_FAST, 0, 3, 0);
      }
    case 2:
      Em25_wall_rot(pEm, pEm->Timer1);
      dd = __abs(pEm->Timer1);
      if (((EM25_FP(pEm)->Sc_dir & 0xfff) - 2048 + dd & 0xfff) <= dd + dd) {
        if (G.Room_enemy_flg & ROOM_EM25_TO_WALL) {
          pEm->Routine_2 = 4;
          SET_MOTION(pEm, EM25_MOT_IDLE, 0, 3, 0);
        } else {
          pEm->Routine_2 = 5;
        }
      }
      if (!--pEm->Timer2) {
        pEm->Routine_2 = 3;
        pEm->Timer2 = (Rnd() & 0xf) + 15;
        SET_MOTION(pEm, EM25_MOT_IDLE, 0, 3, 0);
      }
      break;
    case 3:
      if (!--pEm->Timer2) {
        pEm->Routine_2 = 1;
      }
      break;
    case 4:
      if (G.Room_enemy_flg & ROOM_EM25_TO_WALL) {
        break;
      }
    case 5:
      pEm->Routine_2 = 6;
      EM25_FP(pEm)->Sc_dir = 2048;
      EM25_FP(pEm)->Cont_flg = 1;
      G.Room_enemy_flg |= ROOM_EM25_TO_WALL;
      pEm->Spd_x = 100;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      SET_MOTION(pEm, EM25_MOT_WALK, 0, 3, 0);
      break;
    case 6:
      Em25_add_speed(pEm, 0, 0, 0);
      if (pEm->Pos_y <= EM25_FP(pEm)->Down_point) {
        pEm->Pos_y = EM25_FP(pEm)->Down_point;
        pEm->Routine_1 = EM25_WALL_TO_CEIL;
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
      break;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  Set_foot_se(pEm);
}

static void Em25_Mv_wall50(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  long Dist;

  Dist = 9999;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      if (EM25_FP(pEm)->Wall_pos & 1) {
        pEm->Spd_x = 0;
        pEm->Spd_y = 25;
      } else {
        pEm->Spd_x = 25;
        pEm->Spd_y = 0;
      }
      pEm->Spd_z = 0;
      pEm->Atd[0] = Em25_hit_tbl[1];
      SET_MOTION(pEm, EM25_MOT_IDLE, 0, 3, 0);
    case 1:
      pTg = EM25_FP(pEm)->pPartner;
      if (pTg && pTg->Routine_0 != RT_DEAD) {
        Dist = SquareRoot0((pEm->Pos_x - pTg->Pos_x) * (pEm->Pos_x - pTg->Pos_x) +
                           (pEm->Pos_z - pTg->Pos_z) * (pEm->Pos_z - pTg->Pos_z));
        if (EM25_FP(pTg)->Place != 1) {
          Dist = 9999;
        }
      }
      if (Dist > 2500) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, EM25_MOT_LEAP, 0, 3, 0);
      }
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      Add_speedXYZ(pEm, 0, EM25_FP(pEm)->Sc_dir);
      if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
        EM25_FP(pEm)->Place = 1;
        EM25_FP(pEm)->Flip = 2048;
        if (EM25_FP(pEm)->Wall_pos & 1) {
          pEm->Cdir_y = pEm->Cdir_x + 2048;
        } else {
          pEm->Cdir_y += 2048;
        }
        pEm->Cdir_x = 0;
        pEm->Cdir_z = 2048;
        EM25_FP(pEm)->Nowall_cnt = 150;
        pEm->Pos_y -= 475;
        pEm->Spd_x = 1225;
        Add_speedXZ(pEm, EM25_FP(pEm)->Flip);
        pEm->Atd[0] = Em25_hit_tbl[0];
        pEm->Atd[0].Ofs_y = 0;
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
        EM25_FP(pEm)->Cont_flg = 0;
        G.Room_enemy_flg &= ~ROOM_EM25_TO_WALL;
        EM25_FP(pEm)->Kage_routine = 0;
      }
      break;
  }
  Set_foot_se(pEm);
}

static void Em25_Mv_wall60(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer0 = (Rnd() & 0xf) + 30;
      pEm->Spd_x = 300;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      SET_MOTION(pEm, EM25_MOT_REAR_UP, 0, 3, 0);
    case 1:
      if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, EM25_MOT_REARED, 0, 3, 0);
      }
      break;
    case 2:
      Em25_add_speed(pEm, 0, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      if (Ck_wall_edge(pEm, EM25_FP(pEm)->Sc_dir) || pEm->At_em_no != 255 || (pEm->Sca_info & 1)) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, EM25_MOT_REAR_DOWN, 0, 3, 0);
      }
      if (Em25_atck_ck(pEm, 2000, 4300)) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, EM25_MOT_REAR_DOWN, 0, 3, 0);
      }
      break;
    case 3:
      if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
        pEm->Routine_1 = EM25_WALL_CLIMB;
        SET_ROUTINE_2_3(pEm, 0, 0);
        EM25_FP(pEm)->Em_next = 0;
      }
      break;
  }
  Set_foot_se(pEm);
}

static void Em25_Mv_wall70(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short type;
  short ptype;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer0 = 16;
      SET_MOTION(pEm, EM25_MOT_WALK_FAST, 0, 3, 0);
    case 1:
      type = Ck_wall_to_pl(pEm, 64);
      Em25_wall_rot(pEm, type);
      if (!type || !--pEm->Timer0) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, EM25_MOT_SPIT, 0, 3, 0);
        ptype = (EM25_FP(pEm)->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl) < 3000 ? 137 : 136;
        Set_poison(pEm, ptype, Get_wallshot(pEm));
      }
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
        pEm->Routine_1 = EM25_WALL_CLIMB;
        SET_ROUTINE_2_3(pEm, 0, 0);
        EM25_FP(pEm)->Em_next = 0;
      }
      break;
    case 3:
      if (Em25_mv08sp(pEm, Kan, Seq)) {
        pEm->Routine_1 = EM25_WALL_CLIMB;
        SET_ROUTINE_2_3(pEm, 0, 0);
        EM25_FP(pEm)->Em_next = 0;
      }
      break;
  }
  Em_seq_sound(pEm);
}

static short Get_wallshot(ENEMY_WORK *pEm) {
  short dir;

  dir = EM25_FP(pEm)->Sc_dir;
  if (EM25_FP(pEm)->Wall_pos == 0) {
    dir = -dir;
  }
  return (EM25_FP(pEm)->Wall_pos * 0x400 + (dir - (dir >> 2))) & 0xfff;
}

static void (*move_wallset_tbl[8])() = {
  Em25_Mv_wall001, Em25_Mv_wall10, Em25_Mv_wall201, Em25_Mv_wall30, Em25_Mv_wall40, Em25_Mv_wall50,
  Em25_Mv_wall60, Em25_Mv_wall70,
};

static void Em25_Move_wallset(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*move_wallset_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em25_Mv_wall001(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em25_wall_init(pEm, Kan, Seq);
  pEm->Routine_1 = EM25_WALL_WAIT;
  SET_ROUTINE_2_3(pEm, 0, 0);
}

static void Em25_Mv_wall201(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  if ((EM25_FP(pEm)->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl) < 7200 ||
      Ck_near_wall(pEm, EM25_FP(pEm)->pWall, EM25_FP(pEm)->Wall_pos)) {
    if ((EM25_FP(pEm)->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl) < 3000) {
      pEm->Routine_1 = EM25_WALL_SPIT;
    } else {
      pEm->Routine_1 = EM25_WALL_TURN;
    }
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

static void (*Em25_dm[19])() = {
  Em25_dm_nml, Em25_dm_nml, Em25_dm_nml, Em25_dm_combo, Em25_dm_ftl, Em25_dm_ftl, Em25_dm_ftl,
  Em25_dm_ftl, Em25_dm_gnml, Em25_dm_fire, Em25_dm_H2SO4, Em25_dm_nml, Em25_dm_nml, Em25_dm_spark,
  Em25_dm_combo, Em25_dm_fire2, Em25_dm_ftl, Em25_dm_combo, Em25_dm_nml,
};

static void (*dmg_nml_tbl[4])() = {
  Em25_dm_nml00, Em25_dm_nml10, Em25_dm_nml20, Em25_dm_nml20,
};

static uchar next_rtn_tbl[8] = {1, 9, 1, 9, 1, 5, 1, 5};

static void (*dmg_ftl_tbl[4])() = {
  Em25_dm_ftl00, Em25_dm_ftl10, Em25_dm_ftl20, Em25_dm_ftl20,
};

static void (*dm_ftl11_tbl[3])() = {
  Em25_dm_ftl110, Em25_dm_ftl111, Em25_dm_ftl112,
};

static void (*dm_ftl21_tbl[3])() = {
  Em25_dm_ftl210, Em25_dm_ftl211, Em25_dm_ftl112,
};

static uchar hitmark_tbl00[4] = {0, 1, 2, 19};

static void (*em25_die_tbl[19])() = {
  Em25_Die_nml, Em25_Die_nml, Em25_Die_nml, Em25_Die_nml, Em25_Die_ftl, Em25_Die_ftl, Em25_Die_ftl,
  Em25_Die_ftl, Em25_Die_gnml, Em25_Die_fire, Em25_Die_H2SO4, Em25_Die_nml, Em25_Die_nml,
  Em25_Die_spark, Em25_Die_nml, Em25_Die_fire, Em25_Die_ftl, Em25_Die_nml, Em25_Die_nml,
};

static void (*die_nml_tbl[4])() = {
  Em25_Die_nml00, Em25_Die_nml10, Em25_Die_nml20, Em25_Die_nml20,
};

static void (*die_nml10_tbl[3])() = {
  Em25_Die_nml100, Em25_Die_nml101, Em25_Die_nml102,
};

static SVECTOR shibuki_tbl[8] = {
  {0, 0, 0, 0},
  {250, 0, 500, 0},
  {250, 0, -500, 0},
  {500, 0, 1000, 0},
  {500, 0, -1000, 0},
  {750, 0, 500, 0},
  {750, 0, -500, 0},
  {1000, 0, 0, 0},
};

static void (*die_nml20_tbl[3])() = {
  Em25_Die_nml200, Em25_Die_nml201, Em25_Die_nml102,
};

static void (*die_ftl_tbl[4])() = {
  Em25_Die_ftl00, Em25_Die_ftl10, Em25_Die_ftl20, Em25_Die_ftl20,
};

static void (*die_ftl20_tbl[3])() = {
  Em25_Die_ftl200, Em25_Die_nml201, Em25_Die_nml102,
};

static uchar float_fy[8] = {0, 8, 16, 32, 32, 16, 8, 0};

static EM_BLOOD_TBL blood_id_tbl[11] = {
  {0x00, 0x19, 0x000, 0x2000},
  {0x00, 0x19, 0x000, 0x2800},
  {0x09, 0x0a, 0x200, 0x0800},
  {0x00, 0x09, 0x000, 0x1000},
  {0x85, 0x03, 0x000, 0x1400},
  {0x85, 0x04, 0x000, 0x1000},
  {0x84, 0x0f, 0x000, 0x0c00},
  {0x84, 0x0f, 0x000, 0x1400},
  {0x1a, 0x00, 0x000, 0x1800},
  {0x86, 0x00, 0x000, 0x1000},
  {0x84, 0x0c, 0x000, 0x1000},
};

static uchar foot_se_tbl[4] = {EM25_SE_STEP_A, EM25_SE_STEP_B, EM25_SE_STEP_C, EM25_SE_STEP_B};

static uchar biripos_tbl[8] = {0, 3, 6, 9, 11, 0, 16, 19};

static void Em25_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    EM25_FP(pEm)->Dmg_type = pEm->Routine_1;
  }
  if (!pEm->Water) {
    pEm->Water = Water_ck(pEm->Pos_x, pEm->Pos_z);
  }
  Em25_dm[pEm->Routine_1 - 1](pEm, Kan, Seq);
}

static void Em25_dm_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*dmg_nml_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
}

static void Em25_dm_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, EM25_MOT_WALK_FAST, 0, 3, 0);
      if (EM25_FP(pEm)->Dmg_type != 1) {
        Set_blood(pEm, 0, 0);
      }
    case 1:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      if (pEm->Routine_1 - 1 == 0 || DMG_RANGE(pEm->Damage_no) == DMG_RANGE_NEAR) {
        SET_ROUTINE(pEm, RT_MOVE, EM25_MV_DODGE, 0, 0);
      } else {
        *(ulong *)&pEm->Routine_0 = Swap32((next_rtn_tbl[Rnd() & 7] << 8) + 1);
      }
      break;
  }
}

static void Em25_dm_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Cont_flg) {
    *(ulong *)&pEm->Routine_0 = Swap32((pFp->Rno2_bak << 16) + (pFp->Rno1_bak << 8) + 1 + (pFp->Rno3_bak << 24));
    if (EM25_FP(pEm)->Dmg_type != 1) {
      Set_blood(pEm, 0, 0);
    }
    Em25_Move(pEm, Kan, Seq);
    return;
  } else {
    Em25_dm_nml00(pEm, Kan, Seq);
  }
}

static void Em25_dm_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (EM25_FP(pEm)->Dmg_type != 1) {
    Set_blood(pEm, 1, 0);
  }
  if (pFp->Cont_flg) {
    *(ulong *)&pEm->Routine_0 = Swap32((pFp->Rno2_bak << 16) + (pFp->Rno1_bak << 8) + 1 + (pFp->Rno3_bak << 24));
    Em25_Move(pEm, Kan, Seq);
  } else {
    pFp->Em_next = 1;
    SET_ROUTINE(pEm, RT_MOVE, EM25_WALL_CLIMB, 0, 0);
  }
}

static void Em25_dm_ftl(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*dmg_ftl_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
}

static void Em25_dm_ftl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION(pEm, EM25_MOT_WALK_FAST, 0, 3, 0);
      Foot_break_set(pEm);
    case 1:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      SET_ROUTINE(pEm, RT_MOVE, EM25_MV_DODGE, 0, 0);
      break;
  }
}

static void Em25_dm_ftl10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Cont_flg) {
    Foot_break_set(pEm);
    *(ulong *)&pEm->Routine_0 = Swap32((pFp->Rno2_bak << 16) + (pFp->Rno1_bak << 8) + 1 + (pFp->Rno3_bak << 24));
    Em25_Move(pEm, Kan, Seq);
    return;
  } else if (!(pEm->Type & 1)) {
    (*dm_ftl11_tbl[pEm->Routine_2])(pEm, Kan, Seq);
  } else {
    Em25_dm_ftl12(pEm, Kan, Seq);
  }
}

static void Em25_dm_ftl110(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  pEm->Routine_2 = 1;
  pEm->Spd_x = 0;
  pEm->Spd_y = 40;
  pEm->Spd_z = 0;
  pEm->Timer0 = 2048;
  SET_MOTION(pEm, EM25_MOT_WALK_FAST, 0, 3, 0);
  pFp->Jump_flg = 1;
  pFp->Flip = 0;
  pEm->Be_flg &= ~BE_JTG_MASK;
  pEm->Damage_cnt |= DAMAGE_LOCK;
  Foot_break_set(pEm);
  Em25_Set_child(pEm, 8196, (Rnd() & 1) + 1);
}

static void Em25_dm_ftl111(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Add_speedXYZ(pEm, 0, pEm->Timer0);
  pEm->Spd_y += 40;
  if (pEm->Timer0) {
    pEm->Cdir_z += 0x200;
    pEm->Timer0 -= 0x200;
  }
  if (pEm->Pos_y >= pEm->Ground) {
    pEm->Pos_y = pEm->Ground;
    pEm->Be_flg &= ~BE_JTG_HIGH;
    pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
    if (!pEm->Timer0) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, EM25_MOT_LAND, 0, 3, 0);
    }
    Snd_se_enem(EM25_FP(pEm)->Hitline < 0 ? EM25_SE_LAND_WATER : EM25_SE_LAND, pEm);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
}

static void Em25_dm_ftl112(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
    pFp->Jump_flg = 0;
    pFp->Place = 0;
    pEm->Be_flg |= (BE_JTG_MID | BE_JTG_LOW);
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    SET_ROUTINE(pEm, RT_MOVE, EM25_MV_IDLE, 0, 0);
  }
}

static void Em25_dm_ftl12(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    Em25_Set_child(pEm, 0x2004, (Rnd() & 1) + 1);
  }
  Em25_dm_ftl00(pEm, Kan, Seq);
}

static void Em25_dm_ftl20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Cont_flg) {
    Foot_break_set(pEm);
    *(ulong *)&pEm->Routine_0 = Swap32((pFp->Rno2_bak << 16) + (pFp->Rno1_bak << 8) + 1 + (pFp->Rno3_bak << 24));
    Em25_Move(pEm, Kan, Seq);
    return;
  } else if (!(pEm->Type & 1)) {
    (*dm_ftl21_tbl[pEm->Routine_2])(pEm, Kan, Seq);
  } else {
    Foot_break_set(pEm);
    Em25_Set_child(pEm, 8196, (Rnd() & 1) + 1);
    pFp->Em_next = 1;
    SET_ROUTINE(pEm, RT_MOVE, EM25_WALL_CLIMB, 0, 0);
  }
}

static void Em25_dm_ftl210(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em25_dm_ftl110(pEm, Kan, Seq);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  pEm->Spd_x = 480;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  if (EM25_FP(pEm)->Wall_pos & 1) {
    pEm->Timer0 = 0;
    pEm->Timer1 = -pEm->Cdir_y + (EM25_FP(pEm)->Wall_pos << 10);
  } else {
    pEm->Timer0 = -pEm->Cdir_x;
    pEm->Timer1 = 0;
  }
  pEm->Be_flg &= ~BE_JTG_MASK;
}

static void Em25_dm_ftl211(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em25_add_speed(pEm, pEm->Timer0, pEm->Timer1, 0);
  pEm->Spd_x += 40;
  if (pEm->Pos_y + 400 >= pEm->Ground) {
    pEm->Cdir_x = 0;
    pEm->Cdir_z = 0;
    pEm->Cdir_y = -(EM25_FP(pEm)->Sc_dir + (EM25_FP(pEm)->Wall_pos << 10) * (EM25_FP(pEm)->Wall_pos & 1));
    pEm->Pos_y = pEm->Ground;
    pEm->Be_flg &= ~BE_JTG_HIGH;
    pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
    pEm->Routine_2 = 2;
    SET_MOTION(pEm, EM25_MOT_LAND, 0, 3, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
    pEm->Atd[0] = Em25_hit_tbl[0];
    EM25_FP(pEm)->Kage_routine = 0;
    Snd_se_enem(EM25_FP(pEm)->Hitline < 0 ? EM25_SE_LAND_WATER : EM25_SE_LAND, pEm);
  }
}

static void Em25_dm_combo(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong no;

  if (!pEm->Routine_2) {
    Set_blood(pEm, hitmark_tbl00[Rnd() & 3], 3);
    no = Rnd() & 7;
    if (!(EM25_FP(pEm)->Foot_flg & 1 << no)) {
      Set_blood(pEm, no * 2 + 3, 3);
    }
    if (pEm->D_life_u < 0 || pEm->D_life_c < 0 || pEm->D_life_d < 0) {
      Foot_break_set(pEm);
      pEm->D_life_u = 6;
      pEm->D_life_c = 6;
      pEm->D_life_d = 6;
    }
  }
  Em25_dm_nml(pEm, Kan, Seq);
}

static void Em25_dm_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong d0;

  pEm->Routine_1 = ITEM_SHOTGUN;
  Em25_dm_ftl(pEm, Kan, Seq);
  for (i = 0; i < DMG_RANGE_FAR - DMG_RANGE(pEm->Damage_no); i++) {
    d0 = (Rnd() & 0xf) + 3;
    pP_ptr = &pEm->pSin_parts_ptr[d0];
    if ((pP_ptr->Be_flg & PARTS_ON) && !(pP_ptr->Be_flg & PARTS_BURST)) {
      Set_blood(pEm, d0, 5);
    }
  }
}

static void Em25_dm_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong d0;
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  for (i = 0; i < 5; i++) {
    d0 = (Rnd() & 0xf) + 3;
    pP_ptr = &pEm->pSin_parts_ptr[d0];
    if ((pP_ptr->Be_flg & PARTS_ON) && !(pP_ptr->Be_flg & PARTS_BURST)) {
      Set_blood(pEm, d0, 5);
    }
  }
  pEm->Routine_1 = ITEM_HANDGUN_LEON;
  Em25_dm_nml(pEm, Kan, Seq);
}

static void Em25_dm_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong base;
  ulong no;
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  no = Rnd() & 7;
  base = no * 2 + 3;
  if (pFp->Foot_cnt > 2 && !(pFp->Foot_flg & 1 << no)) {
    pFp->Foot_flg |= 1 << no;
    pFp->Foot_cnt--;
    pP_ptr = &(&pEm->pSin_parts_ptr[base])[1];
    pP_ptr->Be_flg |= PARTS_FLY_OFF;
    pP_ptr->Poly_rgb = 0x101f3f;
    pP_ptr->Old_x = pEm->Cdir_y + 0x800;
    pP_ptr->Timer3 = 0;
    pP_ptr->Old_z = 100;
    pP_ptr->Old_y = 0;
    pP_ptr->Timer1 = 30;
    pP_ptr->Old_x2 = 0;
    pP_ptr->Old_y2 = pEm->Cdir_y;
    pP_ptr->Old_z2 = 0x400;
  }
  Set_blood(pEm, base, 7);
  pP_ptr = &pEm->pSin_parts_ptr[base];
  pP_ptr->Poly_rgb = 0x102f4f;
  pEm->Routine_1 = ITEM_HANDGUN_LEON;
  Em25_dm_nml(pEm, Kan, Seq);
}

static void Em25_dm_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FP(pEm)->Spark_cnt = 20;
  Set_blood(pEm, 0, 10);
  pEm->Routine_1 = ITEM_SHOTGUN;
  Em25_dm_ftl(pEm, Kan, Seq);
}

static void Em25_dm_fire2(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  EM25_FREE *pFp;
  ulong i;
  ulong d0;

  pFp = EM25_FP(pEm);
  if (!pFp->No_fire) {
    for (i = 0; i < 5; i++) {
      d0 = (Rnd() & 0xf) + 3;
      pP_ptr = &pEm->pSin_parts_ptr[d0];
      if ((pP_ptr->Be_flg & PARTS_ON) && !(pP_ptr->Be_flg & PARTS_BURST)) {
        Set_blood(pEm, d0, 5);
      }
    }
    pFp->No_fire = 30;
  }
  *(ulong *)&pEm->Routine_0 = Swap32((pFp->Rno2_bak << 16) + (pFp->Rno1_bak << 8) + 1 + (pFp->Rno3_bak << 24));
  Em25_Move(pEm, Kan, Seq);
}

static void Em25_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    EM25_FP(pEm)->Dmg_type = pEm->Routine_1;
  }
  if (pEm->Water == 0) {
    pEm->Water = Water_ck(pEm->Pos_x, pEm->Pos_z);
  }
  em25_die_tbl[pEm->Routine_1 - 1](pEm, Kan, Seq);
  Em25_float_move(pEm);
  Em_dead_flg_on(pEm);
}

static void Em25_Die_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!EM25_FP(pEm)->Die_weak) {
    (*die_nml_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
  } else {
    Em25_Die_nml30(pEm, Kan, Seq);
  }
}

static void Em25_Die_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM25_MOT_DIE_FLIP_OVER, 0, 7, 0);
    if (EM25_FP(pEm)->Dmg_type != 1) {
      Set_blood(pEm, 0, 0);
    }
    pEm->Be_flg |= (BE_NO_OMA | BE_NO_OBA);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  if (Get_le32(pEm->pNow_seq) & EM25_SEQ_DOWN) {
    pEm->Be_flg &= ~BE_JTG_MASK;
    if (pEm->Water) {
      switch (EM25_FP(pEm)->Dmg_type) {
        case 9:
        case 10:
        case 16:
          Set_blood(pEm, 0, 7);
          break;
      }
      EM25_FP(pEm)->Hitline = -1;
      if (!EM25_FP(pEm)->Water_rno) {
        EM25_FP(pEm)->Water_rno = 3;
        EM25_FP(pEm)->Float_flg = 1;
      }
    }
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    if (!pFp->No_redie) {
      pEm->Life = 1;
      pFp->Die_weak = 1;
    }
  }
}

static void Em25_Die_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*die_nml10_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

static void Em25_Die_nml100(ENEMY_WORK *pEm) {
  pEm->Routine_2 = 1;
  pEm->Spd_x = 0;
  pEm->Spd_y = 40;
  pEm->Spd_z = 0;
  pEm->Cdir_z = 0;
  pEm->Pos_y += 800;
  SET_MOTION(pEm, EM25_MOT_DIE_FLIP_OVER, 9, 0, 0);
  if (EM25_FP(pEm)->Dmg_type != 1) {
    Set_blood(pEm, 0, 0);
  }
}

static void Em25_Die_nml101(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  Add_speedXYZ(pEm, 0, 0);
  pEm->Spd_y += 40;
  if (Ck_land(pEm, 0, 0, 0)) {
    pEm->Routine_2 = 2;
    pEm->Be_flg &= ~(BE_JTG_HIGH | BE_JTG_MID);
    pEm->Be_flg |= BE_JTG_LOW;
    pFp->Place = 0;
    pEm->Be_flg |= (BE_NO_OMA | BE_NO_OBA);
    Snd_se_enem(EM25_FP(pEm)->Hitline < 0 ? EM25_SE_LAND_WATER : EM25_SE_LAND, pEm);
    Em25_Die_nml1010(pEm);
    if (pFp->Hitline < 0) {
      switch (pFp->Dmg_type) {
        case 9:
        case 10:
        case 16:
          Set_blood(pEm, 0, 7);
          break;
      }
    }
  }
}

static void Em25_Die_nml1010(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  ulong i;

  if (EM25_FP(pEm)->Cont_flg) {
    G.Room_enemy_flg &= ~ROOM_EM25_TO_WALL;
  }
  if (EM25_FP(pEm)->Hitline <= 0) {
    pP_ptr = pEm->pSin_parts_ptr;
    for (i = 0; i < 8; i++) {
      Sv.vx = pP_ptr->Workm.t[0] + shibuki_tbl[i].vx;
      Sv.vy = pEm->Water;
      Sv.vz = pP_ptr->Workm.t[2] + shibuki_tbl[i].vz;
      Esp_call(ESP_BIT(ESP_SPLASH, 0x0, 0x2000), (short)pEm->Cdir_y, &GsIDMATRIX, &Sv);
    }
    EM25_FP(pEm)->Water_rno = 1;
    EM25_FP(pEm)->Float_flg = 1;
  }
}

static void Em25_Die_nml102(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  if (Get_le32(pEm->pNow_seq) & EM25_SEQ_DOWN) {
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    pEm->Be_flg &= ~BE_JTG_MASK;
    if (!EM25_FP(pEm)->No_redie) {
      pEm->Life = 1;
      EM25_FP(pEm)->Die_weak = 1;
    }
  }
}

static void Em25_Die_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*die_nml20_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

static void Em25_Die_nml200(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Routine_2 = 1;
  pEm->Timer0 = 0x800;
  SET_MOTION(pEm, EM25_MOT_WALK_FAST, 9, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  EM25_FP(pEm)->Jump_flg = 1;
  EM25_FP(pEm)->Flip = 0;
  pEm->Spd_x = 480;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  if (EM25_FP(pEm)->Wall_pos & 1) {
    pEm->Timer0 = 0;
    pEm->Timer1 = -pEm->Cdir_y + (EM25_FP(pEm)->Wall_pos << 10);
  } else {
    pEm->Timer0 = -pEm->Cdir_x;
    pEm->Timer1 = 0;
  }
  if (EM25_FP(pEm)->Dmg_type != 1) {
    Set_blood(pEm, 0, 0);
  }
}

static void Em25_Die_nml201(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  Em25_add_speed(pEm, pEm->Timer0, pEm->Timer1, 0);
  pEm->Spd_x += 40;
  if (Ck_land(pEm, 400, 0, 0)) {
    pEm->Cdir_x = 0;
    pEm->Cdir_z = 0;
    pEm->Cdir_y = -(EM25_FP(pEm)->Sc_dir + (EM25_FP(pEm)->Wall_pos << 10) * (EM25_FP(pEm)->Wall_pos & 1));
    pEm->Routine_2 = 2;
    pFp->Place = 0;
    pEm->Be_flg |= (BE_NO_OMA | BE_NO_OBA);
    SET_MOTION(pEm, EM25_MOT_DIE_FLIP_OVER, 9, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
    pEm->Atd[0] = Em25_hit_tbl[0];
    pFp->Kage_routine = 0;
    Snd_se_enem(EM25_FP(pEm)->Hitline < 0 ? EM25_SE_LAND_WATER : EM25_SE_LAND, pEm);
    Em25_Die_nml1010(pEm);
    if (pFp->Hitline < 0) {
      switch (pFp->Dmg_type) {
        case 9:
        case 10:
        case 16:
          Set_blood(pEm, 0, 7);
          break;
      }
    }
  }
}

static void Em25_Die_nml30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SET_MOTION(pEm, EM25_MOT_DEAD_FLIPPED, 0, 7, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  Em25_Set_child(pEm, 0x2002, (Rnd() & 3) + 1);
  Set_blood(pEm, 0, 0);
  SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  pEm->Be_flg |= (BE_NO_OMA | BE_NO_OBA);
  if (EM25_FP(pEm)->Hitline < 0) {
    pEm->Pos_y = pEm->Water + 70;
  }
}

static void Em25_Die_ftl(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!EM25_FP(pEm)->Die_weak) {
    (*die_ftl_tbl[EM25_FP(pEm)->Place])(pEm, Kan, Seq);
  } else {
    Em25_Die_ftl30(pEm, Kan, Seq);
  }
}

static void Em25_Die_ftl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pEm->Be_flg |= BE_NO_OBA;
    EM25_FP(pEm)->Hitline = 1;
    SET_MOTION(pEm, EM25_MOT_DIE_FLIP_OVER, 0, 7, 0);
    Set_blood(pEm, 0x13, 1);
    Die_break_set(pEm);
    Em25_Set_child(pEm, 0x2002, (Rnd() & 3) + 6);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  if ((Get_le32(pEm->pNow_seq) & EM25_SEQ_FTL_DOWN) != 0) {
    if (pEm->Water) {
      switch (EM25_FP(pEm)->Dmg_type) {
        case 9:
        case 10:
        case 16:
          Set_blood(pEm, 0, 7);
          break;
      }
      EM25_FP(pEm)->Hitline = -1;
      if (!EM25_FP(pEm)->Water_rno) {
        EM25_FP(pEm)->Water_rno = 3;
        EM25_FP(pEm)->Float_flg = 1;
      }
    }
    SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  }
}

static void Em25_Die_ftl10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Set_blood(pEm, 19, 1);
    Die_break_set(pEm);
    Em25_Set_child(pEm, 8196, (Rnd() & 3) + 6);
  }
  Em25_Die_nml10(pEm, Kan, Seq);
}

static void Em25_Die_ftl20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*die_ftl20_tbl[pEm->Routine_2])(pEm, Kan, Seq);
}

static void Em25_Die_ftl200(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Routine_2 = 1;
  pEm->Timer0 = 0x800;
  SET_MOTION(pEm, EM25_MOT_WALK_FAST, 9, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
  EM25_FP(pEm)->Jump_flg = 1;
  EM25_FP(pEm)->Flip = 0;
  pEm->Spd_x = 480;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  if (EM25_FP(pEm)->Wall_pos & 1) {
    pEm->Timer0 = 0;
    pEm->Timer1 = -pEm->Cdir_y + (EM25_FP(pEm)->Wall_pos << 10);
  } else {
    pEm->Timer0 = -pEm->Cdir_x;
    pEm->Timer1 = 0;
  }
  Die_break_set(pEm);
  Set_blood(pEm, 19, 1);
  Em25_Set_child(pEm, 0x2004, (Rnd() & 3) + 6);
}

static void Em25_Die_ftl30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SET_MOTION(pEm, EM25_MOT_DEAD_FLIPPED, 0, 7, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  Em25_Set_child(pEm, 0x2002, (Rnd() & 3) + 6);
  Set_blood(pEm, 19, 1);
  Die_break_set(pEm);
  pEm->Be_flg |= (BE_NO_OMA | BE_NO_OBA);
  SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
  if (EM25_FP(pEm)->Hitline < 0) {
    pEm->Pos_y = pEm->Water + 70;
  }
}

static void Die_break_set(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong i;

  pEm->Neck_flg |= NECK_OFF;
  pP = &pEm->pSin_parts_ptr[19];
  pP->Be_flg |= PARTS_BURST;
  BOMB_FP(pP)->V0_x = pEm->Cdir_y + 0x800;
  BOMB_FP(pP)->Cnt0 = 0;
  BOMB_FP(pP)->V0_z = 0;
  BOMB_FP(pP)->V0_y = -240;
  BOMB_FP(pP)->G = 15;
  BOMB_FP(pP)->Gxz = 0;
  pP->Poly_rgb = 0x2f2f2f;
  Set_blood(pEm, 19, 1);
  for (i = 0; i < 4; i++) {
    Set_blood(pEm, 19, 2);
  }
}

static void Em25_Die_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong d0;
  ulong d1;

  if (!pEm->Routine_2 && !EM25_FP(pEm)->Die_weak) {
    d1 = pEm->Water ? 5 : 4;
    Set_blood(pEm, 0, d1);
    for (i = 0; i < 3; i++) {
      d0 = (Rnd() & 0xf) + 3;
      pP_ptr = &pEm->pSin_parts_ptr[d0];
      if ((pP_ptr->Be_flg & PARTS_ON) && !(pP_ptr->Be_flg & PARTS_BURST)) {
        Set_blood(pEm, d0, d1);
        Set_blood(pEm, d0, 5);
      }
    }
  }
  Em25_Die_ftl(pEm, Kan, Seq);
}

static void Em25_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong d0;
  ulong d1;

  if (!pEm->Routine_2 && !EM25_FP(pEm)->Die_weak) {
    d1 = pEm->Water ? 5 : 4;
    Set_blood(pEm, 0, d1);
    for (i = 0; i < 4; i++) {
      d0 = (Rnd() & 0xf) + 3;
      pP_ptr = &pEm->pSin_parts_ptr[d0];
      if ((pP_ptr->Be_flg & PARTS_ON) && !(pP_ptr->Be_flg & PARTS_BURST)) {
        Set_blood(pEm, d0, d1);
        Set_blood(pEm, d0, 5);
      }
    }
    Chg_modelcol(pEm, 0x202f2f);
  }
  Em25_Die_nml(pEm, Kan, Seq);
}

static void Em25_Die_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  if (!pEm->Routine_2 && !EM25_FP(pEm)->Die_weak) {
    pP_ptr = &pEm->pSin_parts_ptr[19];
    pP_ptr->Be_flg |= PARTS_RYU;
    RYU_FP(pP_ptr)->Gt3_y = 0;
    RYU_FP(pP_ptr)->Gt4_y = 0;
    RYU_FP(pP_ptr)->R_timer = 90;
    RYU_FP(pP_ptr)->Gt3_gy = 100;
    RYU_FP(pP_ptr)->Gt4_gy = 100;
    Chg_modelcol(pEm, 0x101f3f);
    Set_blood(pEm, 19, 7);
    Set_blood(pEm, 0, 6);
    Set_blood(pEm, 1, 6);
    EM25_FP(pEm)->No_redie = 1;
  }
  Em25_Die_nml(pEm, Kan, Seq);
}

static void Em25_Die_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!EM25_FP(pEm)->Die_weak) {
    Chg_modelcol(pEm, 0x3f3f3f);
    EM25_FP(pEm)->Spark_cnt = 30;
    Set_blood(pEm, 19, 10);
    Set_blood(pEm, 0, 10);
  }
  pEm->Routine_1 = ITEM_HANDGUN_LEON;
  Em25_Die_nml(pEm, Kan, Seq);
}

static void Em25_Scenario(void) {
}

static void Em25_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 == 0) {
    if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
      pEm->Routine_1 = 1;
      pEm->Timer2 = (Rnd() & 0x1f) + 30;
    }
  } else if (--pEm->Timer2 == 0) {
    SET_MOTION(pEm, EM25_MOT_DEAD_FLIPPED, 0, 7, 0);
    pEm->Routine_1 = 0;
  }
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    EM25_FP(pEm)->Kage_routine = 2;
    pEm->Timer1 = 0;
  }
  if (EM25_FP(pEm)->Hitline < 0) {
    Em25_float_move(pEm);
  }
  pEm->Be_flg |= BE_JTG_LOW;
  if (pEm->Pos_y < PL->Pos_y) {
    pEm->Be_flg |= BE_JTG_MID;
  }
}

static void Em25_kage_move(ENEMY_WORK *pEm) {
  KAGE_WORK *pKage;

  pKage = pEm->pKage_work;
  switch (EM25_FP(pEm)->Kage_routine) {
    case 0:
      if (!Water_ck(pEm->Pos_x, pEm->Pos_z)) {
        pEm->Be_flg &= ~BE_NO_SHADOW;
        break;
      }
    case 1:
      pEm->Be_flg |= BE_NO_SHADOW;
      break;
    case 2:
      if (Water_ck(pEm->Pos_x, pEm->Pos_z)) {
        break;
      }
      EM25_FP(pEm)->Kage_routine = 3;
      *(ulong *)&pKage->Prim[0].r0 &= Swap32(0xff000000);
      *(ulong *)&pKage->Prim[0].r0 |= Swap32(0xbf10bf);
      *(ulong *)&pKage->Prim[1].r0 &= Swap32(0xff000000);
      *(ulong *)&pKage->Prim[1].r0 |= Swap32(0xbf10bf);
      pEm->Be_flg &= ~BE_NO_SHADOW;
      pEm->Timer3 = 90;
    case 3:
      pKage->Half_x += 8;
      pKage->Half_z += 8;
      if (!--pEm->Timer3) {
        EM25_FP(pEm)->Kage_routine = 4;
      }
      break;
    case 4:
      break;
  }
}

static void Em25_float_move(ENEMY_WORK *pEm) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (!pFp->Water_rno) {
    return;
  }
  if (!pEm->Water) {
    pFp->Hitline = 1;
    pFp->Float_flg = 0;
    pEm->Pos_y = pEm->Ground;
    return;
  }
  switch (pFp->Water_rno) {
    case 1:
      pFp->Water_rno = 2;
      pEm->Spd_y = 140;
      pFp->Water_ofs_y = 0;
    case 2:
      pFp->Water_ofs_y += pEm->Spd_y;
      pEm->Pos_y = pEm->Water + 70 + pFp->Water_ofs_y;
      pEm->Spd_y -= 15;
      if (pEm->Spd_y <= 0) {
        if (pEm->Spd_y < -70) {
          pEm->Spd_y = -70;
        }
        if (pEm->Pos_y <= pEm->Water) {
          pEm->Pos_y = pEm->Water;
          pFp->Water_rno = 3;
        }
      } else if (pEm->Pos_y >= pEm->Ground) {
        pEm->Pos_y = pEm->Ground;
        pEm->Spd_y = 0;
      }
      break;
    case 3:
      pEm->Pos_y = pEm->Water + 70 + float_fy[(pEm->Timer1++ & 0x3f) >> 3];
      break;
  }
}

static void Em25_foot_set(ENEMY_WORK *pEm, uchar Flg) {
  PARTS_W *pP_ptr;
  uchar no;
  MATRIX Tm;
  short dx;
  short dz;

  pP_ptr = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &Tm);
  pP_ptr = &pP_ptr[(Flg << 3) + 4];
  no = Flg << 2;
  if (EM25_FP(pEm)->Foot_flg & 1 << no) {
    pEm->Spd_x = 0;
  } else {
    CompM(&Tm, (MATRIX *)pP_ptr[-1].M, &Tm);
    CompM(&Tm, (MATRIX *)pP_ptr->M, &Tm);
    dx = Tm.t[0] - pP_ptr->Workm.t[0];
    dz = Tm.t[2] - pP_ptr->Workm.t[2];
    pEm->Spd_x = SquareRoot0(dx * dx + dz * dz);
  }
}

static short Em25_goto00(ENEMY_WORK *pEm, short Add_dir) {
  ENEMY_WORK *pPl;
  long dx;
  long dz;

  pPl = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  if (!EM25_FP(pEm)->Place) {
    return Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, Add_dir);
  }
  dx = pPl->Pos_x - pEm->Pos_x;
  dz = pPl->Pos_z - pEm->Pos_z;
  return Goto00_ck(pEm, pEm->Pos_x - dx, pEm->Pos_z - dz, Add_dir);
}

static long Ck_lock_wall(ENEMY_WORK *pEm) {
  SCA_DATA **ppScd;
  EM25_FREE *pFp;
  ushort pos;
  ushort dir;

  ppScd = G.pSca_hit_data;
  pFp = EM25_FP(pEm);
  while (*ppScd) {
    pos = Sca_get_dir((VECTOR *)&pEm->Pos_x, *ppScd);
    pFp->pWall = *ppScd++;
    pFp->Sc_dir = pos << 10;
    dir = pEm->Cdir_y + 512 & 0xfff;
    if (pFp->Sc_dir == (dir & 0xc00) && pFp->pWall->Floor >= -pEm->Pos_y / 1800) {
      return pos + 1;
    }
  }
  return 0;
}

static void Em25_wall_rot(ENEMY_WORK *pEm, short Dir) {
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Wall_pos & 1) {
    pEm->Cdir_y += Dir;
  } else {
    if (!(pFp->Wall_pos & 2)) {
      Dir = -Dir;
    }
    pEm->Cdir_x += Dir;
  }
  pFp->Sc_dir += Dir;
}

static void Em25_add_speed(ENEMY_WORK *pEm, long Add_x, long Add_y, long Add_z) {
  SVECTOR Sv;
  MATRIX M;

  Sv.vx = pEm->Cdir_x + Add_x;
  Sv.vy = pEm->Cdir_y + Add_y;
  Sv.vz = pEm->Cdir_z + Add_z;
  RotMatrix(&Sv, &M);
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv);
  pEm->Pos_x += Sv.vx;
  pEm->Pos_y += Sv.vy;
  pEm->Pos_z += Sv.vz;
}

static long Ck_wall_edge(ENEMY_WORK *pEm, short Scdir) {
  SCA_DATA *pSc;
  short wall;
  long edge;

  pSc = EM25_FP(pEm)->pWall;
  wall = EM25_FP(pEm)->Wall_pos;
  if (wall & 1) {
    Scdir = (wall << 10) - 1024 + Scdir;
    if (Scdir == 1024) {
      edge = Sca_get_pos(2, pSc);
      return pEm->Pos_x < edge + 2500 ? 1 : 0;
    } else {
      edge = Sca_get_pos(0, pSc);
      return pEm->Pos_x > edge - 2500 ? 1 : 0;
    }
  }
  if (Scdir == 1024) {
    edge = Sca_get_pos(3, pSc);
    return pEm->Pos_z > edge - 2500 ? 1 : 0;
  } else {
    edge = Sca_get_pos(1, pSc);
    return pEm->Pos_z < edge + 2500 ? 1 : 0;
  }
}

static long Ck_near_wall(ENEMY_WORK *pEm, SCA_DATA *pSc, short dir) {
  long edge;
  ENEMY_WORK *pTg;

  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  edge = Sca_get_pos(dir, pSc);
  if (dir & 1) {
    if (__abs(pTg->Pos_z - edge) < 3000) {
      return 1;
    }
  } else if (__abs(pTg->Pos_x - edge) < 3000) {
    return 1;
  }
  return 0;
}

static long Ck_wall_other(ENEMY_WORK *pEm, short R) {
  SCA_DATA **ppSca;

  if (Sca_ck_hit((VECTOR *)&pEm->Pos_x, R, 1 << pEm->nFloor, 0x400)) {
    for (ppSca = G.pSca_hit_data; *ppSca; ppSca++) {
      if (*ppSca != EM25_FP(pEm)->pWall && (ulong)(-pEm->Pos_y / 1800) <= (*ppSca)->Floor) {
        return 1;
      }
    }
  }
  return 0;
}

static short Ck_wall_to_pl(ENEMY_WORK *pEm, short Add_dir) {
  ENEMY_WORK *pPl;
  short Ck;
  short Cdir_x;
  short Cdir_y;
  short Cdir_z;

  pPl = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  Cdir_x = pEm->Cdir_x;
  Cdir_y = pEm->Cdir_y;
  Cdir_z = pEm->Cdir_z;
  pEm->Cdir_x = 0;
  pEm->Cdir_y = EM25_FP(pEm)->Wall_pos << 10 & 0xfff;
  pEm->Cdir_z = 0;
  Ck = Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, Add_dir);
  pEm->Cdir_x = Cdir_x;
  pEm->Cdir_y = Cdir_y;
  pEm->Cdir_z = Cdir_z;
  return Ck;
}

static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type) {
  MATRIX M;
  SVECTOR Sv;
  SVECTOR Sv2;
  ENEMY_WORK *pTg;
  EM_BLOOD_TBL *tbl;
  PARTS_W *pP_ptr;
  ENEMY_WORK *pWk;
  long dir;
  long Id;

  tbl = &blood_id_tbl[type & 0x7f];
  pWk = pEm;
  pTg = EM25_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pWk->Pos_x, pWk->Pos_z);
  pP_ptr = pWk->pSin_parts_ptr;
  pP_ptr += parts;
  Id = tbl->Id & 0x7f;
  if (tbl->Id & 0x80) {
    Sv.vx = 0;
    Sv.vy = -100;
    Sv.vz = 0;
    Esp_call(ESP_BIT(Id, tbl->Type, tbl->Zoom), dir, &pP_ptr->Workm, &Sv);
  } else {
    Sv.vx = 0;
    Sv.vy = dir;
    Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv2.vx = Sv2.vy = Sv2.vz = 0;
    switch (EM25_FP(pEm)->Place) {
      case 1:
        Sv2.vy = 800;
        break;
      case 2:
      case 3:
        Sv2.vx = 400;
        break;
    }
    ApplyMatrixSV(&M, &Sv2, &Sv);
    Sv.vx += pP_ptr->Workm.t[0];
    Sv.vy += pP_ptr->Workm.t[1];
    Sv.vz += pP_ptr->Workm.t[2];
    if (type & 0x80) {
      Sv.vy = pEm->Water;
    }
    Esp_call(ESP_BIT(Id, tbl->Type, tbl->Zoom), dir, &GsIDMATRIX, &Sv);
  }
}

static void Set_poison(ENEMY_WORK *pEm, ulong Type, short Dir) {
  MATRIX M;
  SVECTOR sv;
  SVECTOR sv2;
  PARTS_W *pP_ptr;

  Type = Type;
  pP_ptr = pEm->pSin_parts_ptr;
  Sca_get_ground((VECTOR *)&pEm->Pos_x, 100, 0x400, 0);
  DEBUG_PRINT("ceiling %d\n", Ceiling > Ceiling_in_pos ? Ceiling : Ceiling_in_pos);
  if (!(Type & 0x80)) {
    sv.vx = 1000;
    sv.vy = 0;
    sv.vz = -100;
    Esp_call(ESP_BIT(ESP_POISON, Type, 0x1000), (short)Dir, &pP_ptr->Workm, &sv);
  } else {
    sv.vx = pEm->Cdir_x;
    sv.vy = pEm->Cdir_y;
    sv.vz = pEm->Cdir_z;
    RotMatrix(&sv, &M);
    sv2.vx = 1000;
    sv2.vy = 0;
    sv2.vz = -100;
    ApplyMatrixSV(&M, &sv2, &sv);
    sv.vx += pP_ptr->Workm.t[0];
    sv.vy += pP_ptr->Workm.t[1];
    sv.vz += pP_ptr->Workm.t[2];
    Esp_call(ESP_BIT(ESP_POISON, Type & 0x7f, 0x1000), (short)Dir, &GsIDMATRIX, &sv);
  }
}

static ulong atck_ck_main(ENEMY_WORK *pEm, ulong pl, long R) {
  ENEMY_WORK *pTg;
  long dist;
  long ck;

  if (pl) {
    pTg = G.pEnemy[1];
    dist = pEm->L_spl & 0x3fffffff;
  } else {
    pTg = PL;
    dist = pEm->L_pl;
  }
  if (dist < R && !(pTg->Damage_cnt & DAMAGE_LOCK)) {
    if (Hard_flg) {
      ck = pl ? Spl_life_down(pEm, 30, LIFE_DOWN_CAN_KILL) : Pl_life_down(30, LIFE_DOWN_CAN_KILL);
    } else {
      ck = pl ? Spl_life_down(pEm, 20, LIFE_DOWN_CAN_KILL) : Pl_life_down(20, LIFE_DOWN_CAN_KILL);
    }
    if (ck != 2) {
      Em25_Pl_to_dmg(pl, Cdir_ck(pEm, pTg));
    } else {
      Em25_Pl_to_die(pl);
    }
    return 1;
  }
  return 0;
}

static ulong Em25_atck_ck(ENEMY_WORK *pEm, long R, long H) {
  if (__abs(pEm->Pos_y - PL->Pos_y) < H && atck_ck_main(pEm, 0, R)) {
    Snd_se_enem(EM25_SE_ATTACK_HIT, pEm);
    Rumble_pulse(2, 0);
    Rumble_set(8, 200, 0);
    return 1;
  }
  if ((G.Status_flg & STAT_SUB_PLAYER) && __abs(pEm->Pos_y - G.pEnemy[1]->Pos_y) < H && atck_ck_main(pEm, 1, R)) {
    Snd_se_enem(EM25_SE_ATTACK_HIT, pEm);
    return 1;
  }
  return 0;
}

static long Foot_break_set(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  ulong i;
  ulong base;
  ulong no;
  EM25_FREE *pFp;

  pFp = EM25_FP(pEm);
  if (pFp->Dmg_type == 14) {
    return 1;
  }
  no = Rnd() & 7;
  if (pFp->Foot_cnt > 2 && !(pFp->Foot_flg & 1 << no)) {
    pFp->Foot_flg |= 1 << no;
    pFp->Foot_cnt--;
    base = no * 2 + 3;
    for (i = base; i <= base + 1; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Be_flg |= PARTS_BURST;
      BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y + 2048;
      BOMB_FP(pP_ptr)->Cnt0 = 0;
      BOMB_FP(pP_ptr)->V0_z = 600;
      BOMB_FP(pP_ptr)->V0_y = -120;
      BOMB_FP(pP_ptr)->G = 10;
      BOMB_FP(pP_ptr)->Gxz = -100;
      pP_ptr->Poly_rgb = 0x2f2f2f;
    }
    Set_blood(pEm, base, 1);
    return 0;
  }
  Set_blood(pEm, 19, 1);
  return 1;
}

static void Em25_Set_child(ENEMY_WORK *pEm, ushort type, uchar cnt) {
  ENEMY_WORK *pWk;
  ulong total;

  if ((G.System_flg & SYS_EX) && (Rnd() & 3)) {
    return;
  }
  if (EM25_FP(pEm)->Dmg_type == 14) {
    return;
  }
  total = Ck_em_id(pEm, 0, EM_SPIDER_CHILD, 0);
  if (total + cnt > 17) {
    if (!(cnt = 17 - total)) {
      return;
    }
  }
  while (cnt--) {
    pWk = Set_enemy_work(EM_SPIDER_CHILD);
    if (pWk) {
      pWk->Type = type | (pEm->Water ? 1 : 0);
      pWk->Pos_x = pEm->Pos_x;
      pWk->Pos_y = pEm->Pos_y;
      pWk->Pos_z = pEm->Pos_z;
      if (EM25_FP(pEm)->Place <= 1) {
        pWk->Cdir_y = Rnd() << 4;
      } else {
        pWk->Cdir_y = (Rnd() << 2) - 512 + (EM25_FP(pEm)->Wall_pos << 10);
      }
      pWk->nOba = 1;
      pWk->Atd[0] = Em25_hit_tbl[3];
      (*G.Em_move_tbl[pWk->Id - 0x10])(pWk);
    } else {
      return;
    }
  }
}

static void Em25_Pl_to_dmg(ulong pl, uchar dir) {
  ENEMY_WORK *pPl;

  pPl = pl ? G.pEnemy[1] : PL;
  pPl->Routine_0 = RT_DAMAGE;
  pPl->Routine_1 = dir + PL_DM_STAGGER;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
  pPl->Damage_cnt |= DAMAGE_LOCK;
}

static void Em25_Pl_to_die(ulong Target) {
  ENEMY_WORK *pPl;

  pPl = Target ? G.pEnemy[1] : PL;
  pPl->Routine_0 = RT_DIE;
  pPl->Routine_1 = 0;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
}

static ENEMY_WORK *Get_target_pl(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;

  pTg = PL;
  EM25_FP(pEm)->Target_pl = 0;
  if ((G.Status_flg & STAT_SUB_PLAYER) && (pEm->L_spl & 0xc0000000) == 0x40000000 &&
      pEm->L_pl > (pEm->L_spl & 0x3fffffff)) {
    pTg = G.pEnemy[1];
    EM25_FP(pEm)->Target_pl = 1;
  }
  return pTg;
}

static void Set_foot_se(ENEMY_WORK *pEm) {
  if (Get_le32(pEm->pNow_seq) & EM25_SEQ_STEP) {
    if (!pEm->Water) {
      Snd_se_enem(foot_se_tbl[EM25_FP(pEm)->Foot_se], pEm);
    } else {
      Snd_se_enem(EM25_SE_STEP_WATER, pEm);
    }
    EM25_FP(pEm)->Foot_se = (EM25_FP(pEm)->Foot_se + 1) % 3;
  }
}

static void Chg_modelcol(ENEMY_WORK *pEm, ulong Rgb) {
  PARTS_W *pP_ptr;
  ulong i;

  for (i = 0; i < 20; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[i];
    pP_ptr->Poly_rgb = Rgb;
  }
}

static long Ck_land(ENEMY_WORK *pEm, long Fe, long Fg, long Fw) {
  if (pEm->Water < pEm->Ground) {
    if (pEm->Pos_y + Fe >= pEm->Water) {
      pEm->Pos_y = pEm->Water + Fw;
      EM25_FP(pEm)->Hitline = -1;
      return -1;
    }
    return 0;
  }
  if (pEm->Pos_y + Fe >= pEm->Ground) {
    pEm->Pos_y = pEm->Ground + Fg;
    EM25_FP(pEm)->Hitline = 1;
    return 1;
  }
  return 0;
}

static void Em25_spark_move(ENEMY_WORK *pEm) {
  ulong i;
  ulong No;
  PARTS_W *pP;

  if (EM25_FP(pEm)->Spark_cnt) {
    if (--EM25_FP(pEm)->Spark_cnt & 1) {
      for (i = 0; i < 3; i++) {
        No = biripos_tbl[Rnd() & 7];
        pP = &pEm->pSin_parts_ptr[No];
        if ((pP->Be_flg & PARTS_ON) && !(pP->Be_flg & PARTS_BURST)) {
          Set_blood(pEm, No, 9);
        }
      }
    }
  }
}

static void Set_gunrange(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;
  long dh;

  pTg = PL;
  pEm->Be_flg &= ~BE_JTG_MASK;
  switch (EM25_FP(pEm)->Place) {
    case 0:
      pEm->Be_flg |= (BE_JTG_MID | BE_JTG_LOW);
      break;
    case 1:
      pEm->Be_flg |= BE_JTG_HIGH;
      break;
    case 2:
    case 3:
      dh = pTg->Pos_y - pEm->Pos_y;
      if (dh > 4200) {
        pEm->Be_flg |= BE_JTG_HIGH;
      } else {
        pEm->Be_flg |= (BE_JTG_HIGH | BE_JTG_MID);
        if (dh < 2100) {
          pEm->Be_flg |= BE_JTG_LOW;
        }
      }
      break;
  }
}
