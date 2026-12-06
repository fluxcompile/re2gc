#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"
#include "main.h"
#include "oba.h"
#include "sca.h"
#include "sound.h"
#include "sub.h"

/* Em3b: moth larvae (enemy type 0x3B) and their spawners. */

typedef struct EM3B_FREE {
  uchar Target_pl;       /* 0x0 */
  uchar No_set;          /* 0x1 */
  uchar Set_cnt;         /* 0x2 */
  uchar Ck_cnt;          /* 0x3 */
  uchar No_atck;         /* 0x4 */
  uchar Em_keep;         /* 0x5 */
  short Keep_x;          /* 0x6 */
  short Keep_z;          /* 0x8 */
  uchar Set_max;         /* 0xA */
  uchar Area_type;       /* 0xB */
  uchar Flgset;          /* 0xC */
} EM3B_FREE;

#define EM3B_FP(pEm) ((EM3B_FREE *)&(pEm)->Free)

#define EM3B_MV_CRAWL 0
#define EM3B_MV_FALL 1
#define EM3B_MV_SPAWNER 2
#define EM3B_MV_WALL 3
#define EM3B_MV_SCENE_SPAWNER 4
#define EM3B_MV_CIRCLE 5

#define EM3B_TYPE_FALL 1
#define EM3B_TYPE_SPAWNER 2
#define EM3B_TYPE_WALL_ROT_Z 3
#define EM3B_TYPE_WALL_ROT_X 4
#define EM3B_TYPE_WALL_ROT_Z_NEG 5
#define EM3B_TYPE_WALL_ROT_X_NEG 6
#define EM3B_TYPE_CIRCLE 8

#define EM3B_MOT_CRAWL 0
#define EM3B_MOT_REAR_UP 1

#define EM3B_SE_SPIT 0
#define EM3B_SE_LAND 1

void Em3b_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em3b_Init_wall(ENEMY_WORK *pEm, short rx, short ry, short rz);
void Em3b_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_Move_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_mv_move00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_mv_move10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_Move_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_Move_oya(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_mv_oya00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_mv_oya10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_mv_oya20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Ck_total(ENEMY_WORK *pEm);
void Em3b_Move_wall(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_Move_loop(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_Move_oya2(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_mv_oya200(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_mv_oya220(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3b_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type);
static ENEMY_WORK *Set_child(ENEMY_WORK *pEm, ulong Type, long Px, long Pz);

extern void (*Em3b_routine_0[8])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static uchar init_routine_tbl[12];
static uchar set_max_tbl[4];
extern void (*em3b_move_tbl[6])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void (*move_oya_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static uchar set_int_tbl[8];
static void (*move_oya2_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static uchar dieblood_type_tbl[20];
static uchar die_time_tbl[20];
static EM_BLOOD_TBL blood_id_tbl[5];

void Em13b(ENEMY_WORK *pEm) {
  if (!(G.Stop_flg & STOP_ENEMY)) {
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    Em3b_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
    Oba_ck_em(pEm);
    Sca_ck_em(pEm, 0x400);
  }
}

void Em3b_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM3B_FREE *pFp;
  ulong i;

  *(ulong *)&pEm->Routine_0 = Swap32((init_routine_tbl[pEm->Type & 0xf] << 8) + RT_MOVE);
  pFp = EM3B_FP(pEm);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  for (i = 0; i < 12; i++) {
    ((EM_FREE_W *)pEm)->Free[i] = 0;
  }
  pEm->Life = 1;
  pEm->D_life_u = 13;
  pEm->D_life_c = 13;
  pEm->D_life_d = 13;
  pEm->Be_flg |= BE_JTG_LOW | BE_BLOOD_1 | BE_NO_OBA;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0xc801f4, 0, (VECTOR *)&pEm->Pos_x);
  pEm->pEnemy_ptr = PL;
  pEm->Neck_flg = NECK_OFF;
  pEm->Neck_no = 0;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -200;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 100;
  pEm->Atd[0].At_d = 100;
  pEm->Atd[0].At_h = 200;
  pEm->Atd[0].W = 200;
  pEm->Atd[0].D = 200;
  pEm->Eff_at_r = 200;
  pEm->nFloor = 0;
  pFp->Set_cnt = 0;
  pFp->Ck_cnt = 15;
  pFp->No_atck = 0;
  SET_MOTION(pEm, EM3B_MOT_CRAWL, Rnd() & 0xf, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
  pEm->Be_flg |= BE_BLOOD_1;
  switch (pEm->Type) {
  case TYPE_SCE | TYPE_NO_TARGET | EM3B_TYPE_FALL:
    pEm->Be_flg |= BE_NO_SHADOW;
    pEm->Old_x = pEm->Spd_x;
    pEm->Old_z = pEm->Spd_z;
    pEm->Cdir_x = pEm->Cdir_z = 0;
    pEm->Cdir_y = Rnd() << 4;
    break;
  case TYPE_SCE | TYPE_NO_TARGET | EM3B_TYPE_SPAWNER:
    pEm->Be_flg |= (BE_NO_DRAW | BE_NO_SHADOW);
    pFp->Set_max = set_max_tbl[Ck_em_id(pEm, 0, 58, 0)];
    break;
  case TYPE_NO_TARGET | EM3B_TYPE_WALL_ROT_Z:
    Em3b_Init_wall(pEm, Rnd() << 4, 0, 0x400);
    break;
  case TYPE_NO_TARGET | EM3B_TYPE_WALL_ROT_X:
    Em3b_Init_wall(pEm, 0x400, (Rnd() << 4) + 0x400, 0);
    break;
  case TYPE_NO_TARGET | EM3B_TYPE_WALL_ROT_Z_NEG:
    Em3b_Init_wall(pEm, Rnd() << 4, 0, -0x400);
    break;
  case TYPE_NO_TARGET | EM3B_TYPE_WALL_ROT_X_NEG:
    Em3b_Init_wall(pEm, -0x400, (Rnd() << 4) + 0x400, 0);
    break;
  case TYPE_NO_TARGET | EM3B_TYPE_CIRCLE:
    EM3B_FP(pEm)->Flgset = 1;
  default:
    pEm->Cdir_y = Rnd() << 4;
    break;
  }
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
}

static void Em3b_Init_wall(ENEMY_WORK *pEm, short rx, short ry, short rz) {
  pEm->Cdir_x = rx;
  pEm->Cdir_y = ry;
  pEm->Cdir_z = rz;
  pEm->Be_flg |= (BE_JTG_MID | BE_NO_SHADOW | BE_NO_SCA | BE_NO_PUSH);
  pEm->Atd[0].Ofs_y = 0;
  pEm->Eff_at_r = 400;
  EM3B_FP(pEm)->Flgset = 1;
  if (PL->Pos_y - 3600 < pEm->Pos_y) {
    pEm->Be_flg |= BE_JTG_LOW;
  }
}

void Em3b_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM3B_FREE *pFp;

  pFp = EM3B_FP(pEm);
  if (pFp->No_atck && --pFp->No_atck == 0) {
    G.Room_enemy_flg &= ~ROOM_EM3B_ATTACK;
  }
  if (pFp->No_set) {
    pFp->No_set--;
  }
  em3b_move_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

void Em3b_Move_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!Flg_ck(G.Room_flg, 31)) {
    if (pEm->Routine_2 == 0) {
      Em3b_mv_move00(pEm, Kan, Seq);
    } else {
      Em3b_mv_move10(pEm, Kan, Seq);
    }
  }
}

void Em3b_mv_move00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short dir;
  ENEMY_WORK *pPl;
  EM3B_FREE *pFp;
  VECTOR goal;

  pPl = PL;
  pFp = EM3B_FP(pEm);
  goal.vx = pPl->Pos_x;
  goal.vz = pPl->Pos_z;
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    pEm->Spd_x = 2;
    pEm->Timer2 = (Rnd() + 1) & 7;
  case 1:
    dir = 0;
    if (!pEm->Timer2) {
      dir = Goto00_ck(pEm, goal.vx, goal.vz, 2);
      pEm->Timer2 = 4;
    }
    break;
  case 2:
    goal.vy = 0;
    Root_ck(pEm, &goal, 0, 0);
    dir = Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 2);
    if (--pEm->Timer0 == 0) {
      pEm->Routine_3 = 1;
    }
    break;
  }
  pEm->Timer2--;
  pEm->Cdir_y += pFp->No_atck == 0 ? dir : -dir;
  Add_speedXZ(pEm, 0);
  if (!EM3B_FP(pEm)->No_atck && !(G.Room_enemy_flg & ROOM_EM3B_ATTACK) &&
      !Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 256) && pEm->L_pl < 1800 &&
      (1 << (Rnd() & 0xf)) & 0x27e4) {
    G.Room_enemy_flg |= ROOM_EM3B_ATTACK;
    pFp->No_atck = 90;
    SET_ROUTINE_2_3(pEm, 1, 0);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
}

void Em3b_mv_move10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Ofs;
  SVECTOR Rot;
  PARTS_W *pP;

  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, EM3B_MOT_REAR_UP, 0, 63, 0);
    pEm->Timer0 = 30;
  case 1:
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(64));
    if (--pEm->Timer0 == 0) {
      pEm->Routine_3 = 2;
    }
    break;
  case 2:
    pEm->Routine_3 = 3;
    pP = &pEm->pSin_parts_ptr[2];
    Ofs.vx = 0;
    Ofs.vy = 0;
    Ofs.vz = 0;
    Rot.vx = 0;
    Rot.vy = 0;
    Rot.vz = 0;
    Esp_call3D(ESP_BIT(ESP_POISON3, 0x0, 0x1000), (short)pEm->Cdir_y, &pP->Workm, &Ofs, &Rot);
    SET_MOTION(pEm, EM3B_MOT_CRAWL, 0, 63, 0);
    Snd_se_enem(EM3B_SE_SPIT, pEm);
  case 3:
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(64));
    if (!pEm->Hokan_flg) {
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
  }
}

void Em3b_Move_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (Flg_ck(G.Room_flg, 31)) {
    return;
  }
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pEm->Spd_x = pEm->Spd_z = 0;
    pEm->Spd_y = 40;
    pEm->Cdir_z = 0x200;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Type &= ~TYPE_SCE;
  }
  if (pEm->Spd_y < 600) {
    pEm->Spd_y += 40;
  }
  Add_speedXYZ(pEm, 0, -pEm->Cdir_z);
  if (pEm->Pos_y >= pEm->Ground) {
    pEm->Pos_y = pEm->Ground;
    pEm->Cdir_z = 0;
    pEm->Routine_1 = EM3B_MV_CRAWL;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    Snd_se_enem(EM3B_SE_LAND, pEm);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
}

void Em3b_Move_oya(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_oya_tbl[pEm->Routine_2](pEm, Kan, Seq);
  Ck_total(pEm);
}

void Em3b_mv_oya00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  EM3B_FREE *pFp;

  pTg = PL;
  pFp = EM3B_FP(pEm);
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    pEm->Timer0 = 300 - (Rnd() & 0x1f);
  }
  if (pEm->Sce_free0 == 0) {
    return;
  }
  if ((pTg->Routine_0 == 1 && pTg->Routine_1 == 1) || (pTg->Routine_0 == 1 && pTg->Routine_1 == 3)) {
    pEm->Timer0 -= 10;
  } else if (pTg->Routine_0 == 1 && pTg->Routine_1 == 2) {
    pEm->Timer0 -= 15;
  }
  if (--pEm->Timer0 <= 0 || pTg->Life < 0) {
    if ((1 << (Rnd() & 0xf)) & 0x5335) {
      pFp->Em_keep = (1 << (Rnd() & 0xf)) & 0x990 ? 5 : 2;
      pFp->Keep_x = pTg->Pos_x;
      pFp->Keep_z = pTg->Pos_z;
      SET_ROUTINE_2_3(pEm, 1, 0);
    }
    pEm->Timer0 = 0;
  }
}

void Em3b_mv_oya10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pWk;
  EM3B_FREE *pFp;
  long x;
  long z;

  pFp = EM3B_FP(pEm);
  if (pEm->Routine_3 == 0) {
    while (pFp->Em_keep--) {
      x = pFp->Keep_x + ((Rnd() & 0xf) - 7) * 16;
      z = pFp->Keep_z + ((Rnd() & 0xf) - 7) * 16;
      pWk = Set_child(pEm, 0x6001, x, z);
      if (pWk != 0) {
        pWk->Spd_x = pFp->Keep_x;
        pWk->Spd_z = pFp->Keep_z;
      } else {
        pEm->Routine_2++;
        pEm->Routine_3 = 0;
        return;
      }
      pEm->Timer0 = set_int_tbl[Rnd() & 7];
      if (pEm->Timer0) {
        pEm->Routine_3 = 1;
        return;
      }
    }
    pEm->Routine_2++;
    pEm->Routine_3 = 0;
  } else if (--pEm->Timer0 == 0) {
    pEm->Routine_3 = 0;
  }
}

void Em3b_mv_oya20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SET_ROUTINE_2_3(pEm, 0, 0);
}

static void Ck_total(ENEMY_WORK *pEm) {
  EM3B_FREE *pFree = EM3B_FP(pEm);

  if (pFree->Ck_cnt == 0) {
    pFree->Set_cnt = Ck_em_id(pEm, 0, 59, 0);
    pFree->Ck_cnt = 15;
  } else {
    pFree->Ck_cnt--;
  }
}

void Em3b_Move_wall(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
}

void Em3b_Move_loop(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM3B_FREE *pFp;

  pFp = EM3B_FP(pEm);
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pEm->Spd_x = 2;
    pEm->Spd_y = pEm->Spd_z = 0;
    pFp->Keep_x = Rnd() & 1 ? 2 : -2;
    pEm->Timer0 = 0x1000;
  }
  pEm->Cdir_y += pFp->Keep_x;
  Add_speedXZ(pEm, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
  pEm->Timer0 -= 2;
  if (pEm->Timer0 < 0) {
    pFp->Keep_x *= -1;
    pEm->Timer0 = 0x1000;
  }
  if (PL->Type == ITEM_ROCKET_LAUNCHER) {
    pEm->Atd[0].Ofs_y = pEm->Pos_y;
    pEm->Atd[0].At_h = -pEm->Pos_y;
  } else {
    pEm->Atd[0].Ofs_y = -200;
    pEm->Atd[0].At_h = 200;
  }
}

void Em3b_Move_oya2(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_oya2_tbl[pEm->Routine_2](pEm, Kan, Seq);
  Ck_total(pEm);
}

void Em3b_mv_oya200(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM3B_FREE *pFree = EM3B_FP(pEm);

  if (pEm->Sce_free0) {
    pEm->Sce_free0 = 0;
    pFree->Em_keep = 5;
    pFree->Keep_x = pEm->Pos_x;
    pFree->Keep_z = pEm->Pos_z;
    SET_ROUTINE_2_3(pEm, 1, 0);
  }
}

void Em3b_mv_oya220(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SET_ROUTINE_2_3(pEm, 0, 0);
}

void Em3b_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Em3b_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage;
  PARTS_W *pP_ptr;
  ulong i;

  pKage = pEm->pKage_work;
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM3B_MOT_CRAWL, 0, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
    Set_blood(pEm, 0, dieblood_type_tbl[pEm->Routine_1 - 1]);
    *(ulong *)&pKage->Prim[0].r0 &= Swap32(0xff000000);
    *(ulong *)&pKage->Prim[0].r0 |= Swap32(0xaf4faf);
    *(ulong *)&pKage->Prim[1].r0 &= Swap32(0xff000000);
    *(ulong *)&pKage->Prim[1].r0 |= Swap32(0xaf4faf);
    if (EM3B_FP(pEm)->Flgset) {
      Em_dead_flg_on(pEm);
    }
    pEm->Timer0 = 0x1000;
    for (i = 0; i < 3; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Be_flg |= PARTS_SCALE | PARTS_COLOR_CH;
      pP_ptr->Size_x = 0x1000;
      pP_ptr->Size_y = 0x1000;
      pP_ptr->Size_z = 0x1000;
      *(ulong *)&pP_ptr->Free[0] = 0x4000;
      *(ulong *)&pP_ptr->Free[2] = 0x101010;
    }
  } else {
    for (i = 0; i < 3; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Size_y = pEm->Timer0;
    }
    pEm->Timer0 -= 0x200;
    pKage->Half_z += 0x20;
    pKage->Half_x += 0x10;
    if (pEm->Timer0 < 0x100) {
      *(ulong *)&pEm->Routine_0 = Swap32((pEm->Routine_1 << 8) + RT_DEAD);
      pEm->Timer0 = 0x1000;
    }
  }
}

void Em3b_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Em3b_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage;
  PARTS_W *pP_ptr;
  ulong i;

  pKage = pEm->pKage_work;
  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    pEm->Timer0 = die_time_tbl[pEm->Routine_1 - 1];
  case 1:
    if (G.Stop_flg & STOP_PLAYER) {
      break;
    }
    if (--pEm->Timer0 == 0) {
      pEm->Routine_2 = 2;
      pEm->Timer0 = 0x1000;
    }
    break;
  case 2:
    if (G.Stop_flg & STOP_PLAYER) {
      break;
    }
    for (i = 0; i < 3; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Size_x = pP_ptr->Size_z = pEm->Timer0;
    }
    pEm->Timer0 -= 128;
    if (pEm->Timer0 < 0) {
      pEm->Timer0 = 0;
    }
    if (pKage->Half_z) {
      pKage->Half_z -= 4;
      if (pKage->Half_z <= 0) {
        pKage->Half_z = 0;
      }
    }
    if (pKage->Half_x) {
      pKage->Half_x -= 12;
      if (pKage->Half_x <= 0) {
        if (EM3B_FP(pEm)->No_atck) {
          G.Room_enemy_flg &= ~ROOM_EM3B_ATTACK;
        }
        pKage->Use = 0;
        Kill_enemy_work(pEm);
      }
    }
  }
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
  pPl = PL;
  pTg = pEm;
  dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
  pP_ptr = &pTg->pSin_parts_ptr[parts];
  Id = tbl->Id & 0x7f;
  Sv.vx = pP_ptr->Workm.t[0];
  Sv.vy = pP_ptr->Workm.t[1];
  Sv.vz = pP_ptr->Workm.t[2];
  Esp_call(ESP_BIT(Id, tbl->Type + tbl->Dir, tbl->Zoom), dir, &GsIDMATRIX, &Sv);
}

static ENEMY_WORK *Set_child(ENEMY_WORK *pEm, ulong Type, long Px, long Pz) {
  ENEMY_WORK *pWk;
  EM3B_FREE *pFp;

  pFp = EM3B_FP(pEm);
  if (pFp->Set_cnt < pFp->Set_max && (pWk = Set_enemy_work(59)) != 0) {
    if (pEm->Be_flg & BE_SE_ALT) {
      pWk->Be_flg |= BE_SE_ALT;
    }
    pWk->Type = Type;
    pWk->Pos_x = Px;
    pWk->Pos_y = pEm->Pos_y;
    pWk->Pos_z = Pz;
    pFp->Set_cnt++;
    return pWk;
  }
  return 0;
}

void (*Em3b_routine_0[8])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3b_Init, Em3b_Move, Em3b_Damage, Em3b_Die, Em3b_Scenario, 0, 0, Em3b_Dead,
};

static uchar init_routine_tbl[12] = {
  EM3B_MV_CRAWL, EM3B_MV_FALL, EM3B_MV_SPAWNER, EM3B_MV_WALL, EM3B_MV_WALL, EM3B_MV_WALL,
  EM3B_MV_WALL, EM3B_MV_SCENE_SPAWNER, EM3B_MV_CIRCLE, EM3B_MV_CRAWL, EM3B_MV_CRAWL, EM3B_MV_CRAWL,
};

static uchar set_max_tbl[4] = {24, 20, 13, 0};

void (*em3b_move_tbl[6])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3b_Move_move, Em3b_Move_fall, Em3b_Move_oya, Em3b_Move_wall, Em3b_Move_oya2, Em3b_Move_loop,
};

static void (*move_oya_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3b_mv_oya00, Em3b_mv_oya10, Em3b_mv_oya20,
};

static uchar set_int_tbl[8] = {0, 2, 0, 0, 0, 1, 2, 0};

static void (*move_oya2_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3b_mv_oya200, Em3b_mv_oya10, Em3b_mv_oya220,
};

static uchar dieblood_type_tbl[20] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 3, 4, 0, 0, 0, 0, 3, 0, 0, 0, 0};

static uchar die_time_tbl[20] = {1, 1, 1, 1, 1, 1, 1, 1, 5, 15, 5, 45, 1, 15, 1, 15, 1, 1, 1, 5};

static EM_BLOOD_TBL blood_id_tbl[5] = {
  {0x00, 0x01, 0x0008, 0x1800},
  {0x00, 0x01, 0x0000, 0x1000},
  {0x00, 0x01, 0x0008, 0x2000},
  {0x05, 0x04, 0x0000, 0x1000},
  {0x04, 0x0F, 0x0000, 0x0C00},
};
