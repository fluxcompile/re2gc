#include "enemy.h"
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

/* Em29: the cockroach swarm (enemy 0x29). They run on the curved wall around the ceiling, fly at the player
   and cling to body parts. */

typedef struct EM29_FREE {
  short R;                 /* 0x00, angle on the wall circle */
  short Spd_r;             /* 0x02 */
  short Dest_dir;          /* 0x04 */
  ushort Attribute;        /* 0x06 */
  short Dest_x;            /* 0x08 */
  short Dest_y;            /* 0x0A */
  short Dest_z;            /* 0x0C */
  uchar Target_no;         /* 0x0E */
  uchar Foot_die_flg;      /* 0x0F */
  uchar Spark_timer;       /* 0x10 */
} EM29_FREE;

#define EM29_FP(pEm) ((EM29_FREE *)&(pEm)->Free)

typedef struct EM29_HOLD_POS {
  ushort Parts_no;
  short X;
  short Y;
  short Z;
  short Cdir_x;
  short Cdir_y;
  short Cdir_z;
} EM29_HOLD_POS;

#define EM29_MV_IDLE 0
#define EM29_MV_RUN 1
#define EM29_MV_FLY 2
#define EM29_MV_HOLD 3
#define EM29_MV_FALL 4

#define EM29_ATTR_SLOT_TAKEN 0x1
#define EM29_ATTR_WAS_LATCHED 0x2
#define EM29_ATTR_STOMPED 0x4
#define EM29_ATTR_OFF_PLAYER 0x8

#define EM29_MOT_HEAD_TWITCH 0
#define EM29_MOT_LOOK_AROUND 1
#define EM29_MOT_SPREAD_WINGS 2
#define EM29_MOT_FLY 3
#define EM29_MOT_DIE_ON_BACK 4

#define EM29_SE_RUN 0
#define EM29_SE_LAND 1
#define EM29_SE_DIE 2
#define EM29_SE_WING_FLAP 3

static ulong Hold_num;
static ulong Hold_dead_time;
static ulong Hold_time;
static ulong Critical_flg;
static ulong Hold_info;
static ulong D_em29_3F14C;

static void Em29_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_taiki_br(void);
static void Em29_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_run_br(void);
static void Em29_run(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_fly_br(void);
static void Em29_fly(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_hold_br(void);
static void Em29_hold(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_fall_br(void);
static void Em29_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_die_ck(ENEMY_WORK *pEm);
static void Em29_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_Scenario(void);
static void Em29_Dead(void);
static void Em29_die0(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_die1(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em129_Pldm(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_Pl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_Pl0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em29_Dir_set(ENEMY_WORK *pEm);
static ulong Em29_sel_hold(void);
static long Dm_eff(ENEMY_WORK *pEm, ulong Wep_no);
static long Dm_eff_disp(ENEMY_WORK *pEm, ulong Id, ulong Type, ulong Z);

extern ulong Hold_rumble_tbl[33];
extern void (*Em29_pldm_tbl[2])();
extern void (*Em29_routine_0[8])();
extern void (*Em29_mv_br[5])();
extern void (*Em29_mv[5])();
extern void (*Em29_die[2])();
extern EM29_HOLD_POS Hold_tbl[32];

void Em129(ENEMY_WORK *pEm) {
  EM29_HOLD_POS *pHp;

  pHp = &Hold_tbl[EM29_FP(pEm)->Target_no];
  if (pEm == G.pEnemy[2] && Hold_num) {
    if (PL->Life > 0 && !(G.System_flg & SYS_PL_DEAD)) {
      Rumble_set(1, Hold_rumble_tbl[Hold_num], 0);
      Hold_rumble_tbl[32] = 190;
    } else {
      Rumble_set(1, Hold_rumble_tbl[32], 0);
      if (G.Cbuf_id && Hold_rumble_tbl[31]) {
        Hold_rumble_tbl[32]--;
      }
      Hold_dead_time++;
    }
  }
  if (pEm->Routine_0 == 1 && pEm->Routine_1 == 3 && pEm->Routine_2 == 1) {
    pEm->Pos_x = pHp->X;
    pEm->Pos_y = pHp->Y;
    pEm->Pos_z = pHp->Z;
  }
  if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  (*Em29_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
  Em_seq_sound(pEm);
  if (EM29_FP(pEm)->Attribute & EM29_ATTR_OFF_PLAYER) {
    if (pEm->Pos_x > -7300) {
      pEm->Pos_x = -7300;
    }
    if (pEm->Pos_x < -27000) {
      pEm->Pos_x = -27000;
    }
    if (pEm->L_pl < 550 && pEm->Pos_y > PL->Pos_y - 32 && !EM29_FP(pEm)->Foot_die_flg && PL->Routine_1 &&
        PL->Routine_1 < 5) {
      EM29_FP(pEm)->Foot_die_flg = 1;
      pEm->Life = -1;
      EM29_FP(pEm)->Attribute |= EM29_ATTR_STOMPED;
      pEm->Be_flg |= (BE_NO_SCA | BE_NO_OBA);
      if (Hold_dead_time < 160) {
        Rumble_pulse(2, 0);
      }
      SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
    }
  }
  if (Hold_num < 3) {
    Hold_time = 0;
  }
  if (Critical_flg && !(EM29_FP(pEm)->Attribute & EM29_ATTR_SLOT_TAKEN)) {
    SET_ROUTINE(pEm, RT_MOVE, EM29_MV_FLY, 0, 0);
  }
  if (EM29_FP(pEm)->Spark_timer) {
    if (EM29_FP(pEm)->Spark_timer == 1) {
      Dm_eff_disp(pEm, 6, 0, 0xc00);
    }
    EM29_FP(pEm)->Spark_timer--;
  }
  Oba_set_ofs(pEm, (VECTOR *)&G.pEm->Pos_x);
}

static void Em29_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pL;

  pL = pEm->pSin_parts_ptr;
  G.pPldamage_Em[25] = (void (*)(ENEMY_WORK *, ulong *, ulong *))Em129_Pldm;
  SET_ROUTINE(pEm, RT_MOVE, EM29_MV_IDLE, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Type |= TYPE_NO_TARGET;
  pEm->Life = 10;
  pEm->Be_flg |= BE_BLOOD(2);
  pEm->Neck_no = 0;
  Hold_info = 0;
  Hold_num = 0;
  Hold_time = 0;
  Critical_flg = 0;
  EM29_FP(pEm)->R = 0;
  EM29_FP(pEm)->Spd_r = 0;
  EM29_FP(pEm)->Dest_dir = 0;
  EM29_FP(pEm)->Attribute = 0;
  EM29_FP(pEm)->Target_no = 0;
  EM29_FP(pEm)->Dest_x = EM29_FP(pEm)->Dest_y = EM29_FP(pEm)->Dest_z = 0;
  EM29_FP(pEm)->Foot_die_flg = 0;
  EM29_FP(pEm)->Spark_timer = 0;
  SET_MOTION(pEm, EM29_MOT_LOOK_AROUND, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  pL[2].Be_flg = 0;
  pL[3].Be_flg = 0;
  pEm->Be_flg |= BE_SUPER;
  pEm->Super_vector.vx = 0;
  pEm->Super_vector.vy = 0xc00;
  pEm->Super_vector.vz = 0;
  pEm->Super_matrix = GsIDMATRIX;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = 0;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = pEm->Atd[0].W = 1;
  pEm->Atd[0].At_h = 100;
  pEm->Atd[0].At_d = pEm->Atd[0].D = 1;
  pEm->Eff_at_r = 800;
  Em_init_super(pEm);
  pEm->Cdir_y = Rnd() << 4;
  pEm->Cdir_z = 0;
  Em29_Dir_set(pEm);
  pEm->Be_flg |= BE_JTG_MASK;
  pEm->Be_flg |= BE_NO_OBA;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0, 0, (VECTOR *)&pEm->Pos_x);
  Hold_dead_time = 0;
}

static void Em29_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em29_mv_br[pEm->Routine_1])(pEm);
  (*Em29_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em29_taiki_br(void) {
}

static void Em29_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM29_FP(pEm)->Attribute |= EM29_ATTR_OFF_PLAYER;
  switch (pEm->Routine_2) {
    case 0:
      if (Mot_play(pEm, EM29_MOT_LOOK_AROUND, 0, 0)) {
        if (!(Rnd() & 2)) {
          SET_ROUTINE(pEm, RT_MOVE, EM29_MV_RUN, 0, 0);
        } else {
          pEm->Routine_2++;
        }
      }
      break;
    case 1:
      if (pEm->Routine_2 -= Mot_play(pEm, EM29_MOT_HEAD_TWITCH, 0, 0)) {
        if (!(Rnd() & 2)) {
          SET_ROUTINE(pEm, RT_MOVE, EM29_MV_RUN, 0, 0);
        } else {
          pEm->Routine_2--;
        }
      }
      break;
  }
}

static void Em29_run_br(void) {
}

static void Em29_run(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Spd;
  short Dir;

  EM29_FP(pEm)->Attribute |= EM29_ATTR_OFF_PLAYER;
  switch (pEm->Routine_2) {
    case 0:
      EM29_FP(pEm)->R = Direction_ck(-25200, -1800, pEm->Pos_z, pEm->Pos_y);
      pEm->Spd_x = 0;
      pEm->Routine_2++;
    case 1:
      if (!(Rnd() & 3)) {
        if (pEm->Pos_y < -1800 && !(Rnd() & 3)) {
          SET_ROUTINE(pEm, RT_MOVE, EM29_MV_FLY, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, EM29_MV_IDLE, 0, 0);
        }
        break;
      }
      if ((Rnd() & 3) == 2) {
        Snd_se_enem(EM29_SE_RUN, pEm);
      }
      EM29_FP(pEm)->Dest_dir = (Rnd() << 3) - 0x400 + pEm->Cdir_y;
      pEm->Routine_2++;
    case 2:
      if (pEm->Spd_x < 140) {
        pEm->Spd_x += 20;
      }
      Spd.vz = pEm->Spd_x;
      Spd.vy = Spd.vx = 0;
      Dir = Goto01_ck(pEm, EM29_FP(pEm)->Dest_dir, 32);
      if (!Dir) {
        pEm->Routine_2 = 1;
      }
      pEm->Cdir_y += Dir;
      Rot_vector(pEm->Cdir_y, &Spd, &Spd);
      EM29_FP(pEm)->Spd_r = Spd.vz * (4096 * 100) / (2 * 314 * 1800);
      EM29_FP(pEm)->R = (EM29_FP(pEm)->R + EM29_FP(pEm)->Spd_r) & 0xfff;
      pEm->Pos_x += Spd.vx;
      pEm->Pos_z = rcos(EM29_FP(pEm)->R) * 1800 / 4096 - 25200;
      pEm->Pos_y = rsin(EM29_FP(pEm)->R) * -1800 / 4096 - 1800;
      pEm->Super_vector.vy = 0xc00;
      pEm->Super_vector.vz = 0xc00 - EM29_FP(pEm)->R;
      RotMatrix(&pEm->Super_vector, pEm->pSuper);
      break;
  }
}

static void Em29_fly_br(void) {
}

static void Em29_fly(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts = pEm->pSin_parts_ptr;
  long z;
  long y;
  long r;
  MATRIX Tmp_m2;
  MATRIX Tmp_m;
  EM29_HOLD_POS *pH;
  PARTS_W *pPl_Parts;

  EM29_FP(pEm)->Attribute |= EM29_ATTR_OFF_PLAYER;
  switch (pEm->Routine_2) {
    case 0:
      Snd_se_enem(EM29_SE_WING_FLAP, pEm);
      pParts[2].Be_flg = PARTS_ON;
      pParts[3].Be_flg = PARTS_ON;
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      pEm->Spd_x = 0;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      EM29_FP(pEm)->Target_no = Em29_sel_hold();
      EM29_FP(pEm)->Attribute |= EM29_ATTR_SLOT_TAKEN;
      pEm->Routine_2++;
    case 1:
      if (Mot_play(pEm, EM29_MOT_SPREAD_WINGS, 0, 0)) {
        Em_init_super(pEm);
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x800);
        pEm->Be_flg |= BE_SE_ALT;
        pEm->Timer0 = 0;
        pEm->Routine_2++;
      }
      break;
    case 2:
      Mot_play(pEm, EM29_MOT_FLY, 0, 0);
      z = -25200 - pEm->Pos_z;
      y = -1800 - pEm->Pos_y;
      r = SquareRoot0(z * z + y * y);
      pEm->Timer2++;
      if (pEm->Timer2 == 16) {
        pEm->Timer2 = 0;
        Snd_se_enem(EM29_SE_WING_FLAP, pEm);
      }
      if (r > 1800) {
        if ((EM29_FP(pEm)->Attribute & EM29_ATTR_WAS_LATCHED) || pEm->Timer0 >= 90) {
          EM29_FP(pEm)->Attribute &= ~EM29_ATTR_WAS_LATCHED;
          Em29_Dir_set(pEm);
          pParts[2].Be_flg = 0;
          pParts[3].Be_flg = 0;
          EM29_FP(pEm)->Attribute &= ~EM29_ATTR_SLOT_TAKEN;
          Hold_info &= ~(1 << EM29_FP(pEm)->Target_no);
          pEm->Be_flg &= ~BE_SE_ALT;
          SET_ROUTINE(pEm, RT_MOVE, EM29_MV_IDLE, 0, 0);
          break;
        }
        pEm->Pos_z = -25200 - z * 1800 / r;
        pEm->Pos_y = -1800 - y * 1800 / r;
        pEm->Spd_y = 0;
      }
      if (pEm->Timer0 < 90) {
        pEm->Timer0++;
      }
      pH = &Hold_tbl[EM29_FP(pEm)->Target_no];
      pPl_Parts = PL->pSin_parts_ptr;
      RotMatrix((SVECTOR *)&pH->Cdir_x, &Tmp_m);
      Tmp_m.t[0] = pH->X;
      Tmp_m.t[1] = pH->Y;
      Tmp_m.t[2] = pH->Z;
      CompM(&pPl_Parts[pH->Parts_no].Workm, &Tmp_m, &Tmp_m2);
      EM29_FP(pEm)->Dest_x = Tmp_m2.t[0];
      EM29_FP(pEm)->Dest_y = Tmp_m2.t[1];
      EM29_FP(pEm)->Dest_z = Tmp_m2.t[2];
      if (SquareRoot0((pEm->Pos_x - Tmp_m2.t[0]) * (pEm->Pos_x - Tmp_m2.t[0]) +
                      (pEm->Pos_z - Tmp_m2.t[2]) * (pEm->Pos_z - Tmp_m2.t[2])) < 200 &&
          __abs(pEm->Pos_y - EM29_FP(pEm)->Dest_y) < 200) {
        EM29_FP(pEm)->Attribute |= EM29_ATTR_WAS_LATCHED;
        EM29_FP(pEm)->Attribute &= ~EM29_ATTR_OFF_PLAYER;
        Hold_num++;
        if (!PL->Damage_cnt) {
          PL->Routine_0 = RT_EM_DAMAGE;
          PL->Routine_1 = 0;
          *(ushort *)&PL->Routine_2 = 0;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          if (Hold_time > 225) {
            G.System_flg |= SYS_PL_DEAD;
            SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
            PL->Life = -1;
            PL->Damage_cnt = DAMAGE_LOCK;
            Critical_flg = 1;
          }
        }
        pEm->Be_flg &= ~BE_SE_ALT;
        SET_ROUTINE(pEm, RT_MOVE, EM29_MV_HOLD, 0, 0);
        if (Hold_dead_time < 160) {
          Rumble_pulse(4, 0);
          Rumble_ramp(12, 140, 50, 1);
        }
        break;
      }
      if (!(EM29_FP(pEm)->Attribute & EM29_ATTR_WAS_LATCHED) && pEm->Timer0 < 90) {
        Goto00(pEm, EM29_FP(pEm)->Dest_x, EM29_FP(pEm)->Dest_z, 64);
        y = EM29_FP(pEm)->Dest_y - (pEm->Pos_y + pEm->Spd_y);
        if (y > 100) {
          y = 100;
        }
        if (y < -100) {
          y = -100;
        }
        pEm->Spd_y = y;
      } else {
        pEm->Spd_y++;
      }
      pEm->Pos_y += pEm->Spd_y;
      if (pEm->Spd_x < 200) {
        pEm->Spd_x += pEm->Timer1++;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em29_hold_br(void) {
}

static void Em29_hold(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM29_HOLD_POS *pHp;
  PARTS_W *pP_ptr;

  pP_ptr = PL->pSin_parts_ptr;
  pHp = &Hold_tbl[EM29_FP(pEm)->Target_no];
  switch (pEm->Routine_2) {
    case 0:
      Snd_se_enem(EM29_SE_WING_FLAP, pEm);
      pEm->Be_flg |= (BE_SUPER | BE_SUPER_POS);
      pEm->Cdir_x = pHp->Cdir_x;
      pEm->Cdir_y = pHp->Cdir_y;
      pEm->Cdir_z = pHp->Cdir_z;
      pEm->pSuper = &pP_ptr[pHp->Parts_no].Workm;
      pEm->Timer0 = Rnd() / 16 + 90;
      pEm->Routine_2++;
    case 1:
      pEm->Pos_x = pHp->X;
      pEm->Pos_y = pHp->Y;
      pEm->Pos_z = pHp->Z;
      Mot_play(pEm, EM29_MOT_SPREAD_WINGS, 0, 0);
      if (G.Padd1_trg) {
        pEm->Timer0 -= 8;
      } else {
        pEm->Timer0--;
      }
      if (pEm->Timer0 < 0) {
        if (Critical_flg) {
          pEm->Timer0 = 90;
        } else {
          SET_ROUTINE(pEm, RT_MOVE, EM29_MV_FALL, 0, 0);
          Hold_num--;
          if (Hold_num == 0) {
            PL->Routine_0 = RT_MOVE;
            PL->Routine_1 = 0;
            *(ushort *)&PL->Routine_2 = 0;
          }
        }
      }
  }
  if (Hold_num >= 3) {
    Hold_time++;
  }
}

static void Em29_fall_br(void) {
}

static void Em29_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Y;
  PARTS_W *pL = pEm->pSin_parts_ptr;
  SVECTOR Sv = {20, 0, 0};
  MATRIX M0;
  MATRIX M1;
  EM29_HOLD_POS *pHp;
  short Dir;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Be_flg &= ~BE_SUPER_POS;
      pHp = &Hold_tbl[EM29_FP(pEm)->Target_no];
      pP_ptr = PL->pSin_parts_ptr;
      RotMatrix((SVECTOR *)&pHp->Cdir_x, &M0);
      M0.t[0] = pHp->X;
      M0.t[1] = pHp->Y;
      M0.t[2] = pHp->Z;
      CompM(&pP_ptr[pHp->Parts_no].Workm, &M0, &M1);
      pEm->Pos_x = M1.t[0];
      pEm->Pos_y = M1.t[1];
      pEm->Pos_z = M1.t[2];
      Dir = Direction_ck(PL->Pos_x, PL->Pos_z, pEm->Pos_x, pEm->Pos_z);
      pEm->Spd_x = 50;
      pEm->Spd_z = 0;
      Rot_vector(Dir, (SVECTOR *)&pEm->Spd_x, (SVECTOR *)&pEm->Spd_x);
      pEm->Cdir_x = 0;
      pEm->Cdir_y = 0;
      pEm->Cdir_z = 0;
      pEm->pSuper = &pEm->Super_matrix;
      Em_init_super(pEm);
      pEm->Timer0 = 0;
      pEm->Spd_y = 20;
      pEm->Routine_2++;
    case 1:
      Add_speedXZ(pEm, 0);
      pEm->Spd_y += pEm->Timer0 += 2;
      pEm->Pos_y += pEm->Spd_y;
      if (__abs(pEm->Super_vector.vz - 0xc00) > 16) {
        if (pEm->Super_vector.vz < 0xc00) {
          pEm->Super_vector.vz -= 16;
        } else {
          pEm->Super_vector.vz += 16;
        }
        RotMatrix(&pEm->Super_vector, pEm->pSuper);
      }
      Y = Sca_get_ground((VECTOR *)&pEm->Pos_x, 1, 0x400, 0);
      if (Ground_in_pos < Y) {
        Y = Ground_in_pos;
      }
      if (pEm->Pos_y >= Y) {
        Snd_se_enem(EM29_SE_LAND, pEm);
        pEm->Pos_y = Y;
        Em29_Dir_set(pEm);
        pL[2].Be_flg = 0;
        pL[3].Be_flg = 0;
        EM29_FP(pEm)->Attribute &= ~EM29_ATTR_SLOT_TAKEN;
        Hold_info &= ~(1 << EM29_FP(pEm)->Target_no);
        SET_ROUTINE(pEm, RT_MOVE, EM29_MV_IDLE, 0, 0);
      }
      break;
  }
}

static void Em29_die_ck(ENEMY_WORK *pEm) {
  if (EM29_FP(pEm)->Attribute & EM29_ATTR_STOMPED) {
    pEm->Damage_no = 1;
  } else {
    pEm->Damage_no = 0;
  }
}

static void Em29_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 != DMG_HANDLED) {
    Dm_eff(pEm, pEm->Routine_1);
    pEm->Routine_1 = DMG_HANDLED;
    Em29_die_ck(pEm);
  }
  (*Em29_die[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em29_Scenario(void) {
}

static void Em29_Dead(void) {
}

static void Em29_die0(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;
  short Gy;

  pParts = pEm->pSin_parts_ptr;
  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer0 = 0;
      pEm->Spd_y = 50;
      pEm->Routine_2++;
    case 1:
      pEm->Spd_y += pEm->Timer0 += 2;
      pEm->Pos_y += pEm->Spd_y;
      if (__abs(pEm->Super_vector.vz - 0xc00) > 16) {
        if (pEm->Super_vector.vz < 0xc00) {
          pEm->Super_vector.vz -= 16;
        } else {
          pEm->Super_vector.vz += 16;
        }
        RotMatrix(&pEm->Super_vector, pEm->pSuper);
      }
      Gy = Sca_get_ground((VECTOR *)&pEm->Pos_x, 1, 0x400, 0);
      if (Ground_in_pos < Gy) {
        Gy = Ground_in_pos;
      }
      if (Gy > -7200 && pEm->Pos_y >= Gy) {
        pEm->Pos_y = Gy;
        pParts[2].Be_flg = PARTS_ON;
        pParts[3].Be_flg = PARTS_ON;
        pEm->Spd_y = 20;
        pEm->Routine_2++;
      }
      break;
    case 2:
      pEm->Routine_2 += Mot_play(pEm, EM29_MOT_DIE_ON_BACK, 0, 0);
    case 3:
      pEm->Pos_y += pEm->Spd_y;
      Em29_Dir_set(pEm);
      if (pEm->Pos_z == pEm->Old_z) {
        pEm->Routine_2++;
      }
      break;
    case 4:
      break;
  }
}

static void Em29_die1(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Svec;
  PARTS_W *pParts = pEm->pSin_parts_ptr;

  switch (pEm->Routine_2) {
    case 0:
      Snd_se_enem(EM29_SE_DIE, pEm);
      Svec.vx = pEm->Pos_x;
      Svec.vy = pEm->Pos_y;
      Svec.vz = pEm->Pos_z;
      pParts[2].Be_flg = PARTS_ON;
      pParts[3].Be_flg = PARTS_ON;
      Esp_call(ESP_BIT(0, 0x10, 0xc00), 0, &GsIDMATRIX, &Svec);
      pEm->Routine_2++;
    case 1:
      pEm->Move_cnt = 0;
      Mot_play(pEm, EM29_MOT_DIE_ON_BACK, 0, 0);
      break;
  }
}

static void Em129_Pldm(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong No;

  No = 0;
  if (G.Player_Id == PL_SHERRY) {
    No = 1;
  }
  (*Em29_pldm_tbl[No])(pEm, Kan, Seq);
}

static void Em29_Pl00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 0, 0);
      Snd_se_stad(0x4000001, &pEm->Pos_x);
      pEm->Routine_2++;
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_MOTION(pEm, 1, 0, 0, 0);
        pEm->Routine_2++;
      }
      break;
    case 2:
      (uchar)Joint_move(pEm, Kan, Seq, 0x400);
      break;
  }
}

static void Em29_Pl0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 15, 0, 0, 0);
      Snd_se_stad(0x4000001, &pEm->Pos_x);
      pEm->Routine_2++;
    case 1:
      (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400);
      break;
  }
}

static void Em29_Dir_set(ENEMY_WORK *pEm) {
  EM29_FP(pEm)->R = Direction_ck(-25200, -1800, pEm->Pos_z, pEm->Pos_y);
  pEm->Pos_z = rcos(EM29_FP(pEm)->R) * 1800 / 4096 - 25200;
  pEm->Pos_y = rsin(EM29_FP(pEm)->R) * -1800 / 4096 - 1800;
  pEm->Super_vector.vy = 0xc00;
  pEm->Super_vector.vz = 0xc00 - EM29_FP(pEm)->R;
  RotMatrix(&pEm->Super_vector, pEm->pSuper);
}

static ulong Em29_sel_hold(void) {
  ulong Randam;
  ulong Flg;
  ulong i;

  for (i = 0; i < 32; i++) {
    Randam = Rnd() >> 3;
    Flg = 1 << Randam;
    if (!(Hold_info & Flg)) {
      Hold_info |= Flg;
      return Randam;
    }
  }
  Flg = 1;
  for (Randam = 0; Randam < 32; Randam++) {
    if (!(Hold_info & Flg)) {
      Hold_info |= Randam;
      return Randam;
    }
    Flg <<= 1;
  }
  return 0;
}

static ulong Hold_rumble_tbl[33] = {
  0, 60, 90, 120, 150, 170, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190, 190,
  190, 190, 190, 190, 190, 190, 190, 190, 190
};

static void (*Em29_pldm_tbl[2])() = {
  Em29_Pl00, Em29_Pl0f,
};

static void (*Em29_routine_0[8])() = {
  Em29_Init, Em29_Move, Em29_Die, Em29_Die, Em29_Scenario, 0, 0, Em29_Dead,
};

static void (*Em29_mv_br[5])() = {
  Em29_taiki_br, Em29_run_br, Em29_fly_br, Em29_hold_br, Em29_fall_br,
};

static void (*Em29_mv[5])() = {
  Em29_taiki, Em29_run, Em29_fly, Em29_hold, Em29_fall,
};

static void (*Em29_die[2])() = {
  Em29_die0, Em29_die1,
};

static EM29_HOLD_POS Hold_tbl[32] = {
  {8, 245, -306, 10, 0, 2048, -1024},
  {8, 97, -316, -106, 9017, -546, -4165},
  {8, -43, -253, 50, 7998, -41, -4835},
  {1, 150, -569, -102, 460, 2000, 3426},
  {1, 207, -169, 90, 3906, 2160, 2976},
  {1, 134, -168, -194, 3546, 2160, 2846},
  {1, 182, 0, -40, 284, 2286, 3036},
  {2, 125, 353, 90, 143, 1460, 3046},
  {3, 60, 279, -30, 29, 2100, 3044},
  {5, 120, 256, 80, 269, 1580, 2882},
  {6, 47, 136, -100, 69, 2522, 3052},
  {9, -23, 230, -116, 3515, 3416, 2876},
  {10, 80, -30, -50, 285, 3356, 3486},
  {11, -30, -30, -50, 133, 3576, 3197},
  {12, -14, -20, -70, 0, 2866, 190},
  {13, 19, -4, 40, 1280, 1126, 1876},
  {13, 82, 206, 37, 1849, 36, 960},
  {0, -208, -674, 65, 2319, 1842, 1139},
  {0, -202, -314, -74, 1769, 1842, 999},
  {1, -177, -14, 162, 2689, 1842, 959},
  {2, 163, -14, -58, 3992, 3468, 3095},
  {3, -180, -194, -8, 4, 162, 2945},
  {4, -1, -354, -23, 64, 3678, 3088},
  {6, -213, -354, 47, 3851, 4058, 3049},
  {7, -23, -354, 47, 226, 4058, 3039},
  {10, 33, -354, 47, 4031, 4058, 3379},
  {13, -34, -214, 35, 55, 4058, 3119},
  {1, -153, -214, -237, 405, 3378, 3409},
  {1, 8, -214, 226, 545, 798, 2529},
  {8, 245, -306, 10, 0, 2048, -1024},
  {8, 97, -316, -106, 9017, -546, -4165},
  {8, -43, -253, 50, 7998, -41, -4835},
};

static long Dm_eff(ENEMY_WORK *pEm, ulong Wep_no) {
  PARTS_W *pParts = pEm->pSin_parts_ptr;

  switch (Wep_no) {
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
      Dm_eff_disp(pEm, 0, 16, 0x1000);
      break;
    case 9:
    case 10:
      Dm_eff_disp(pEm, 5, 4, 0x1300);
      break;
    case 11:
      Dm_eff_disp(pEm, 4, 9, 0x800);
      break;
    case 13:
      Dm_eff_disp(pEm, 0, 16, 0x1000);
      break;
    case 14:
      EM29_FP(pEm)->Spark_timer = 7;
      break;
    case 15:
      Dm_eff_disp(pEm, 0, 16, 0x1000);
      break;
    case 16:
    case 17:
      Dm_eff_disp(pEm, 5, 4, 0x1300);
      break;
    case 18:
      Dm_eff_disp(pEm, 0, 16, 0x1000);
      break;
    case 19:
      Dm_eff_disp(pEm, 5, 4, 0x1300);
      break;
  }
  return 0;
}

static long Dm_eff_disp(ENEMY_WORK *pEm, ulong Id, ulong Type, ulong Z) {
  PARTS_W *pParts = pEm->pSin_parts_ptr;
  SVECTOR Svec = {0, 0, 0};

  Esp_call(ESP_BIT(Id, Type, Z), (char)Rnd() << 4, &pParts->Workm, &Svec);
  return 0;
}
