#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"
#include "libgte.h"
#include "msl_func.h"
#include "oba.h"
#include "pad.h"
#include "sound.h"
#include "spl.h"
#include "sub.h"

/* Ivy arms (Em2f): the tentacles of the plant body (Em2e). */

typedef struct EM2F_FREE {
  uchar Hand_no;           /* 0x00 */
  uchar Att;               /* 0x01 */
  short Set_fx;            /* 0x02 */
  short Set_fy;            /* 0x04 */
  short Set_fz;            /* 0x06 */
  short Set_dir;           /* 0x08 */
  uchar No_atck;           /* 0x0A */
  uchar Act_type;          /* 0x0B */
  short Base_dir;          /* 0x0C */
  short Set_dirz;          /* 0x0E */
  uchar On_flg;            /* 0x10 */
  uchar Hit_flg;           /* 0x11 */
  uchar Col_flg;           /* 0x12 */
  uchar Sick_flg;          /* 0x13 */
  uchar Set60A;            /* 0x14 */
  uchar Rno2_stk;          /* 0x15 */
  uchar Rno3_stk;          /* 0x16 */
  uchar Em_keep;           /* 0x17 */
  uchar No_jh;             /* 0x18 */
} EM2F_FREE;

#define EM2F_FP(pEm) ((EM2F_FREE *)&(pEm)->Free)

/* The same with a random motion number: the count and blend are summed first. */
#define SET_MOTION_R(pEm, no, cnt, hokan)   (*(ulong *)&(pEm)->Move_no = Swap32((((cnt) << 8) + ((hokan) << 16)) + (no)))

#define EM2F_MOT_SWAY_WIDE 1
#define EM2F_MOT_SWAY_WIDE_SLOW 2
#define EM2F_MOT_LASH 4
#define EM2F_MOT_THRASH 5

#define EM2F_MV_IDLE 0
#define EM2F_MV_READY 2
#define EM2F_MV_COLOR 6
#define EM2F_MV_GAS 8
#define EM2F_MV_HOLE 9

#define EM2F_DM_LIE 2
#define EM2F_DM_ACID 4

#define EM2F_REQ_DAMAGE 0x40
#define EM2F_REQ_ONE_ARM 0x80

#define EM2F_SEQ_HIT 0x20000
#define EM2F_SEQ_SWING_BACK 0x10000
#define EM2F_SEQ_NEXT 0x10000

typedef void (*B26_FUNC)(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

static void Em2f_after(ENEMY_WORK *pEm);
static void Em2f_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_Mv_dummy(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_Mv_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_move_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_move_atck(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void move_atck00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void move_atck10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void move_atck20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void move_atck20_0(ENEMY_WORK *pEm);
static void Em2f_move_neck(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_move_dmg(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_move_color(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_move_ivyfall(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_move_gas(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_move_hole(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_move_hole00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_move_hole10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_dmg_down(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_dmg_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_dmg_omake(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_dmg_omake00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_dmg_omake10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_dmg_oki(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_dmg_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_dmg_bom(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_Die_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2f_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void On_Ivyparts(ENEMY_WORK *pEm, ulong mode);
static long Atck_hit_ck(ENEMY_WORK *pEm, short dmg);
static void Em2f_Pl_to_dmg(ENEMY_WORK *pPl, uchar dir);
static void Em2f_Pl_to_die(ENEMY_WORK *pPl);
static void Set_req(ENEMY_WORK *pEm, uchar req);
static void Pcolor_dec(ENEMY_WORK *pEm);
static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type);
static ulong Iv_Jh_init(ENEMY_WORK *pEm, ulong Mem_top);
static void Iv_Jh_move(ENEMY_WORK *pEm);

static ulong Em2f_die_cnt;
static B26_FUNC Em2f_routine_0[8] = {Em2f_Init, Em2f_Move, Em2f_Damage, Em2f_Die, Em2f_Scenario, 0, 0, Em2f_Dead};
static B26_FUNC Mv_move_tbl[10] = {Em2f_move_taiki, Em2f_move_taiki, Em2f_move_taiki,   Em2f_move_atck, Em2f_move_neck,
                                   Em2f_move_dmg,   Em2f_move_color, Em2f_move_ivyfall, Em2f_move_gas,  Em2f_move_hole};
static B26_FUNC move_atck_tbl[3] = {move_atck00, move_atck10, move_atck20};
static B26_FUNC Em2f_dmg_tbl[6] = {Em2f_dmg_down, Em2f_dmg_fall,  Em2f_dmg_omake,
                                   Em2f_dmg_oki,  Em2f_dmg_H2SO4, Em2f_dmg_bom};
static B26_FUNC dmg_omake_tbl[2] = {Em2f_dmg_omake00, Em2f_dmg_omake10};
static B26_FUNC em2f_die_tbl[19] = {Em2f_Die_nml, Em2f_Die_nml, Em2f_Die_nml,  Em2f_Die_nml, Em2f_Die_nml,
                                    Em2f_Die_nml, Em2f_Die_nml, Em2f_Die_nml,  Em2f_Die_nml, Em2f_Die_fire,
                                    Em2f_Die_nml, Em2f_Die_nml, Em2f_Die_nml,  Em2f_Die_nml, Em2f_Die_nml,
                                    Em2f_Die_fire, Em2f_Die_nml, Em2f_Die_nml, Em2f_Die_nml};
static EM_BLOOD_TBL blood_id_tbl[6] = {{0x00, 0x11, 0x0000, 0x1000}, {0x00, 0x11, 0x0000, 0x0800},
                                         {0x04, 0x0F, 0x0008, 0x0C00}, {0x06, 0x00, 0x0000, 0x1000},
                                         {0x05, 0x06, 0x0000, 0x1000}, {0x05, 0x06, 0x0000, 0x0800}};
static JH_TBL Iv_jh0_tbl[10] = {{0, 0x1000}, {1, 0x1000}, {3, 0x1000},  {5, 0x1000},  {2, 0x834},
                                {4, 0x834},  {6, 0x834},  {18, 0x2BC}, {14, 0x2BC}, {10, 0x2BC}};
static JH_HEAD Iv_jh0_head[1] = {{0, 1, 10, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {0, -883, 0, 0}, Iv_jh0_tbl}};
static JH_TBL Iv_jh1_tbl[13] = {{17, 0xE00}, {13, 0xE00}, {9, 0xE00},  {19, 0xA00}, {15, 0xA00},
                                {11, 0xA00}, {16, 0x800}, {12, 0x800}, {8, 0x800},  {21, 0x200},
                                {20, 0x200}, {22, 0x200}, {7, 0}};
static JH_HEAD Iv_jh1_head[1] = {{1, 2, 13, 0, 0, 0, 0, {0, -883, 0, 0}, 0, 0, 0, 0, {0, -1766, 0, 0}, Iv_jh1_tbl}};

void Em12f(ENEMY_WORK *pEm) {
  EM2E_FREE *pIfp;

  if (!(G.Stop_flg & STOP_ENEMY)) {
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    if (EM2F_FP(pEm)->No_atck) {
      EM2F_FP(pEm)->No_atck--;
    }
    Em2f_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
    if (!EM2F_FP(pEm)->Set60A) {
      pIfp = EM2E_FP(pEm->pEnemy_ptr);
      if (EM2F_FP(pEm)->Col_flg && pIfp->Die_cnt) {
        Pcolor_dec(pEm);
      }
    }
    Oba_ck_em(pEm);
    Sca_ck_em(pEm, 0x400);
  }
}

static void Em2f_after(ENEMY_WORK *pEm) {
  Iv_Jh_move(pEm);
}

static void Em2f_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Be_flg |= BE_NO_SHADOW | BE_NO_OMA | BE_NO_SCA | BE_NO_OBA;
  pEm->Life = -1;
  pEm->Neck_flg = NECK_OFF;
  pEm->Neck_no = 0;
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  EM2F_FP(pEm)->No_atck = 0;
  EM2F_FP(pEm)->Set_dirz = 0;
  EM2F_FP(pEm)->On_flg = 0;
  EM2F_FP(pEm)->Hit_flg = 0;
  EM2F_FP(pEm)->Col_flg = 0;
  EM2F_FP(pEm)->Sick_flg = 0;
  for (i = 1; i < 3; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[i];
    pP_ptr->Be_flg |= PARTS_CULL;
  }
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -500;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 500;
  pEm->Atd[0].At_d = 500;
  pEm->Atd[0].At_h = 500;
  pEm->Atd[0].W = 500;
  pEm->Atd[0].D = 500;
  pEm->Eff_at_r = 1200;
  SET_MOTION(pEm, 0, Rnd() & 0xf, 7, 0);
  pEm->Type |= TYPE_NO_TARGET;
  if (!(pEm->Type & 0xff)) {
    Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x320190, 0, (VECTOR *)pP_ptr->Workm.t);
    G.pFree_work = (uchar *)Iv_Jh_init(pEm, (ulong)G.pFree_work);
    pEm->Be_flg |= BE_NO_DRAW | BE_NO_SHADOW;
    Em2f_die_cnt = 0;
    pEm->Type |= TYPE_SCE;
  } else {
    pP_ptr = pEm->pSin_parts_ptr;
    pP_ptr->Be_flg |= PARTS_HIDE;
    pEm->pTafter_func = Em2f_after;
    EM2F_FP(pEm)->Set60A = 0;
    EM2F_FP(pEm)->No_jh = 0;
    if ((pEm->Type & 0xff) < 0x20) {
      pEm->Type |= TYPE_SCE;
      EM2F_FP(pEm)->Base_dir = pEm->Cdir_y = Rnd() << 1;
      On_Ivyparts(pEm, 0);
    } else {
      pEm->Cdir_x = 0x400;
      pEm->Routine_1 = EM2F_MV_HOLE;
      EM2F_FP(pEm)->Set60A = 1;
      pEm->Be_flg |= BE_JTG_HIGH | BE_JTG_MID | BE_NO_BLOOD;
      Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x320190, 0, (VECTOR *)pP_ptr->Workm.t);
      if (pEm->Type == 0x2021) {
        pEm->Life = -1;
      } else {
        pEm->Life = 1;
        pEm->Cdir_y = 0x800;
      }
    }
  }
}

static void Em2f_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!(pEm->Type & 0xff)) {
    Em2f_Mv_dummy(pEm, Kan, Seq);
  } else {
    Em2f_Mv_move(pEm, Kan, Seq);
  }
}

static void Em2f_Mv_dummy(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Em2f_Mv_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar req;
  EM2E_FREE *pIfp;

  Mv_move_tbl[pEm->Routine_1](pEm, Kan, Seq);
  if (!EM2F_FP(pEm)->Set60A) {
    pIfp = EM2E_FP(pEm->pEnemy_ptr);
    if (pIfp->Hand_req) {
      req = (pIfp->Hand_req & 0x7f) - 1;
      if (pEm->Routine_1 != req) {
        if (pIfp->Hand_req & EM2F_REQ_ONE_ARM) {
          if (pIfp->Req_att == EM2F_FP(pEm)->Hand_no) {
            Set_req(pEm, req);
          }
        } else if (EM2F_FP(pEm)->Att & pIfp->Req_att) {
          Set_req(pEm, req);
        }
      }
    }
  }
}

static void Em2f_move_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    EM2F_FP(pEm)->Set_dir = EM2F_FP(pEm)->Base_dir;
    EM2F_FP(pEm)->Set_dirz = 0;
    *(ulong *)&pEm->Move_no =
        Swap32(pEm->Routine_1 + (((EM2F_FP(pEm)->Hand_no << (pEm->Routine_1 + 2)) << 8) + 0x70000));
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x200);
  On_Ivyparts(pEm, 0);
}

static void Em2f_move_atck(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pIv;
  EM2E_FREE *pIfp;
  ENEMY_WORK *pTg;

  move_atck_tbl[pEm->Routine_2](pEm, Kan, Seq);
  pIv = pEm->pEnemy_ptr;
  pIfp = EM2E_FP(pIv);
  pTg = pIfp->Target_pl ? G.pEnemy[1] : PL;
  if (pTg->Damage_cnt & DAMAGE_LOCK) {
    EM2F_FP(pEm)->Hit_flg = 1;
  }
  On_Ivyparts(pEm, 0);
}

static void move_atck00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Routine_2++;
  pEm->Timer0 = 1 + EM2F_FP(pEm)->Hand_no * 2 + (Rnd() & 3);
  (uchar)Joint_move(pEm, Kan, Seq, 0x200);
}

static void move_atck10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pIv;
  EM2E_FREE *pIfp;
  ENEMY_WORK *pTg;

  if (!--pEm->Timer0) {
    pEm->Routine_2++;
    pIv = pEm->pEnemy_ptr;
    pIfp = EM2E_FP(pIv);
    EM2F_FP(pEm)->Hit_flg = 0;
    SET_MOTION(pEm, EM2F_MOT_LASH, 0, 7, 0);
    pTg = pIfp->Target_pl ? G.pEnemy[1] : PL;
    pEm->Timer1 = pIv->Cdir_y;
    if (EM2F_FP(pEm)->Att == 3) {
      pEm->Timer1 += 0x400 + (Rnd() & 1) * 0x800;
    } else {
      pEm->Timer1 += (EM2F_FP(pEm)->Att & 2 ? 0x400 : -0x400);
    }
    pEm->Timer1 += Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_z, 0x100);
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x200);
}

static void move_atck20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pIv;
  ulong chr_type;
  ulong eos;
  EM2E_FREE *pIfp;

  pIv = pEm->pEnemy_ptr;
  pIfp = EM2E_FP(pIv);
  EM2F_FP(pEm)->Set_dir = pEm->Timer1 - pIv->Cdir_y;
  eos = Joint_move(pEm, Kan, Seq, 0x200);
  Em_seq_sound(pEm);
  chr_type = Get_le32(pEm->pNow_seq);
  if (chr_type & EM2F_SEQ_HIT && !EM2F_FP(pEm)->Hit_flg) {
    EM2F_FP(pEm)->Hit_flg = Atck_hit_ck(pEm, 5);
  }
  if (!(chr_type & EM2F_SEQ_SWING_BACK)) {
    EM2F_FP(pEm)->Set_dirz += EM2F_FP(pEm)->Att & 1 ? -20 : 20;
  } else {
    EM2F_FP(pEm)->Set_dirz += EM2F_FP(pEm)->Att & 1 ? 20 : -20;
  }
  if (eos) {
    move_atck20_0(pEm);
  }
}

static void move_atck20_0(ENEMY_WORK *pEm) {
  if (pEm->Routine_0 == 1) {
    pEm->Routine_1 = EM2F_MV_READY;
    SET_ROUTINE_2_3(pEm, 0, 0);
    EM2F_FP(pEm)->Act_type &= ~0x80;
  }
}

static void Em2f_move_neck(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pIv;
  EM2E_FREE *pIvf;
  ENEMY_WORK *pTg;

  pIv = pEm->pEnemy_ptr;
  pIvf = EM2E_FP(pIv);
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      SET_MOTION_R(pEm, (Rnd() & 1) + EM2F_MOT_THRASH, Rnd() & 7, 7);
      pTg = pIvf->Target_pl ? G.pEnemy[1] : PL;
      pEm->Timer0 = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)pTg->Pos_x, (short)pTg->Pos_z);
    case 1:
      EM2F_FP(pEm)->Set_dir = pEm->Timer0 - pIv->Cdir_y;
      EM2F_FP(pEm)->Set_dirz -= (Rnd() & 0x1f) + 0x100;
      if (EM2F_FP(pEm)->Set_dirz <= -0x400) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      if (pIvf->Req_att) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, EM2F_MOT_SWAY_WIDE, EM2F_FP(pEm)->Hand_no * 8, 7, 0);
      }
      break;
    case 3:
      EM2F_FP(pEm)->Set_dir = pEm->Timer0 - pIv->Cdir_y;
      EM2F_FP(pEm)->Set_dirz += (Rnd() & 0x1f) + 0x100;
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      if (EM2F_FP(pEm)->Set_dirz >= 0) {
        pEm->Routine_2 = 4;
      }
      break;
    case 4:
      break;
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x200);
  On_Ivyparts(pEm, 0);
}

static void Em2f_move_dmg(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM2F_MOT_THRASH, Rnd() & 7, 7, 0);
    EM2F_FP(pEm)->Set_dir = EM2F_FP(pEm)->Base_dir;
    EM2F_FP(pEm)->Set_dirz = 0;
  }
  if (Joint_move(pEm, Kan, Seq, 0x200)) {
    pEm->Routine_1 = EM2F_MV_READY;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  On_Ivyparts(pEm, 0);
}

static void Em2f_move_color(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2F_FP(pEm)->Col_flg = 1;
  (uchar)Joint_move(pEm, Kan, Seq, 0x200);
  EM2F_FP(pEm)->Act_type &= ~0x80;
  if (!EM2F_FP(pEm)->Sick_flg) {
    pEm->Routine_1 = EM2F_MV_READY;
  } else {
    pEm->Routine_1 = EM2F_MV_GAS;
  }
  SET_ROUTINE_2_3(pEm, 0, 0);
}

static void Em2f_move_ivyfall(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2F_FREE *pFp = EM2F_FP(pEm);

  (uchar)Joint_move(pEm, Kan, Seq, 0x200);
  pFp->Set_dirz = 0x400;
  On_Ivyparts(pEm, 0);
}

static void Em2f_move_gas(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    EM2F_FP(pEm)->Sick_flg = 1;
    EM2F_FP(pEm)->Set_dirz = 0x400;
    SET_MOTION(pEm, 0, Rnd() & 7, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, 0x200);
    if (EM2F_FP(pEm)->Act_type == 1 && !EM2F_FP(pEm)->Col_flg) {
      SET_ROUTINE(pEm, 2, 2, 0, 0);
      EM2F_FP(pEm)->No_atck = 0;
      pEm->Timer2 = 1;
    }
  }
  On_Ivyparts(pEm, 0);
}

static void Em2f_move_hole(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Em2f_move_hole00(pEm, Kan, Seq);
  } else {
    Em2f_move_hole10(pEm, Kan, Seq);
  }
  EM2F_FP(pEm)->Rno2_stk = pEm->Routine_2;
  EM2F_FP(pEm)->Rno3_stk = pEm->Routine_3;
  if (pEm->Sce_free0 == 1 || (G.Room_enemy_flg & ROOM_EM2F_DEAD)) {
    pEm->Life = -1;
    SET_ROUTINE(pEm, 3, 10, 0, 0);
  }
}

static void Em2f_move_hole00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    SET_MOTION_R(pEm, (Rnd() & 1) + EM2F_MOT_SWAY_WIDE, Rnd() & 0xf, 7);
  }
  if (Joint_move(pEm, Kan, Seq, 0x200)) {
    SET_MOTION(pEm, (Rnd() & 1) + EM2F_MOT_SWAY_WIDE, 0, 7, 0);
  }
  if (pEm->Type != 0x2021 && !EM2F_FP(pEm)->No_atck && pEm->L_pl < 2000) {
    SET_ROUTINE_2_3(pEm, 1, 0);
  }
}

static void Em2f_move_hole10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, EM2F_MOT_LASH, 0, 7, 0);
    pEm->Cdir_y = 0x400;
    EM2F_FP(pEm)->Hit_flg = 0;
  }
  if (Joint_move(pEm, Kan, Seq, 0x200)) {
    SET_ROUTINE_2_3(pEm, 0, 0);
    EM2F_FP(pEm)->No_atck = (Rnd() & 0xf) + 30;
    pEm->Cdir_y = 0x800;
  }
  Em_seq_sound(pEm);
  if (Get_le32(pEm->pNow_seq) & EM2F_SEQ_HIT && !EM2F_FP(pEm)->Hit_flg) {
    EM2F_FP(pEm)->Hit_flg = Atck_hit_ck(pEm, 1);
  }
}

static void Em2f_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em2f_dmg_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em2f_dmg_down(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ENEMY_WORK *pIv;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Timer0 = Rnd() & 1 ? 24 : -24;
      EM2F_FP(pEm)->Set_dir = EM2F_FP(pEm)->Base_dir;
      SET_MOTION(pEm, EM2F_MOT_SWAY_WIDE, EM2F_FP(pEm)->Hand_no * 8, 0xf, 0);
    case 1:
      EM2F_FP(pEm)->Set_dir += 24;
      EM2F_FP(pEm)->Set_dirz += pEm->Timer0;
      if (__abs(EM2F_FP(pEm)->Set_dirz) >= 0x400) {
        pEm->Routine_2 = 2;
        pEm->Timer0 = pEm->Timer0 > 0 ? 8 : -8;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      EM2F_FP(pEm)->Set_dir -= 8;
      EM2F_FP(pEm)->Set_dirz -= pEm->Timer0;
      pP = &pEm->pSin_parts_ptr[2];
      pIv = pEm->pEnemy_ptr;
      if (pP->Workm.t[1] >= pIv->Ground) {
        pEm->Routine_2 = 3;
        pEm->Timer0 = (Rnd() & 7) + 15;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 3:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 4;
        SET_MOTION(pEm, 3, EM2F_FP(pEm)->Hand_no, 0xf, 0);
      }
      break;
    case 4:
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        if (EM2F_FP(pEm)->Act_type == 1 && !EM2F_FP(pEm)->Col_flg) {
          pEm->Routine_1 = EM2F_DM_LIE;
          SET_ROUTINE_2_3(pEm, 0, 0);
          EM2F_FP(pEm)->No_atck = 0;
          EM2F_FP(pEm)->Em_keep = 2;
        } else {
          pEm->Routine_2 = 5;
        }
      }
      break;
    case 5:
      break;
  }
  On_Ivyparts(pEm, 0);
}

static void Em2f_dmg_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      EM2F_FP(pEm)->Set_dir = EM2F_FP(pEm)->Base_dir + 0x400;
      EM2F_FP(pEm)->Set_dirz = Rnd() & 1 ? 0x400 : -0x400;
      pEm->Spd_y = 40;
      SET_MOTION(pEm, EM2F_MOT_THRASH, Rnd() & 7, 7, 0);
      Set_blood(pEm, 0, 1);
    case 1:
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 40;
      if (pEm->Pos_y >= pEm->Ground) {
        pEm->Routine_2 = 2;
        pEm->Pos_y = pEm->Ground;
        SET_MOTION(pEm, EM2F_MOT_SWAY_WIDE_SLOW, Rnd() & 0x1f, 7, 0);
      }
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x200);
}

static void Em2f_dmg_omake(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pIfp;

  pIfp = EM2E_FP(pEm->pEnemy_ptr);
  if (pEm->Routine_2 < 2) {
    dmg_omake_tbl[pEm->Routine_2](pEm, Kan, Seq);
  }
  if (EM2F_FP(pEm)->Sick_flg) {
    if (pIfp->Hand_req == EM2F_MV_COLOR + 1) {
      Em2f_move_color(pEm, Kan, Seq);
      pEm->Routine_0 = 1;
      return;
    }
    if (pIfp->Hand_req == (EM2F_REQ_DAMAGE | (EM2F_DM_ACID + 1))) {
      Em2f_move_color(pEm, Kan, Seq);
      pEm->Routine_1 = EM2F_DM_ACID;
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
  }
  On_Ivyparts(pEm, 0);
}

static void Em2f_dmg_omake00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2E_FREE *pIvf;

  pIvf = EM2E_FP(pEm->pEnemy_ptr);
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Timer0 = (Rnd() & 0x1f) + 30;
    case 1:
      if (--pEm->Timer0 == 0) {
        pEm->Routine_3 = 2;
        SET_MOTION(pEm, 3, 60, 7, 0);
      }
      break;
    case 2:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_3 = 0;
      }
      break;
  }
  if ((pIvf->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl) < 1000) {
    if (!EM2F_FP(pEm)->No_atck) {
      SET_ROUTINE_2_3(pEm, 1, 0);
    }
  }
}

static void Em2f_dmg_omake10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong chr_type;
  short dir;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION(pEm, EM2F_MOT_LASH, 0, 7, 0);
      pEm->Timer0 = EM2F_FP(pEm)->Set_dir;
      pEm->Timer1 = EM2F_FP(pEm)->Set_dirz;
      pEm->Timer2 = 0;
      pEm->Timer3 = 0;
      EM2F_FP(pEm)->Set_dirz &= 0xfff;
      EM2F_FP(pEm)->Hit_flg = 0;
    case 1:
      dir = 0x800 - EM2F_FP(pEm)->Set_dirz;
      if (__abs(dir) > 0x100) {
        EM2F_FP(pEm)->Set_dirz += dir > 0 ? 0x100 : -0x100;
        pEm->Timer2++;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      Em_seq_sound(pEm);
      chr_type = Get_le32(pEm->pNow_seq);
      if (chr_type & EM2F_SEQ_HIT && !EM2F_FP(pEm)->Hit_flg) {
        EM2F_FP(pEm)->Hit_flg = Atck_hit_ck(pEm, 5);
      }
      if (chr_type & EM2F_SEQ_NEXT) {
        pEm->Routine_3 = 2;
      }
      break;
    case 2:
      if (!pEm->Timer3 && Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Timer3 = 1;
      }
      if (pEm->Timer2) {
        EM2F_FP(pEm)->Set_dirz += pEm->Timer1 > 0 ? -0x100 : 0x100;
        pEm->Timer2--;
      } else {
        pEm->Routine_3 = 3;
        EM2F_FP(pEm)->Set_dirz = pEm->Timer1;
        SET_MOTION(pEm, 3, 60, 7, 0);
      }
      break;
    case 3:
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      if (!pEm->Hokan_flg) {
        EM2F_FP(pEm)->Em_keep = EM2F_FP(pEm)->Hit_flg ? 0 : EM2F_FP(pEm)->Em_keep - 1;
        if (EM2F_FP(pEm)->Em_keep) {
          SET_ROUTINE_2_3(pEm, 0, 0);
          EM2F_FP(pEm)->No_atck = 60;
        } else {
          SET_ROUTINE_2_3(pEm, 2, 0);
        }
      }
      break;
  }
}

static void Em2f_dmg_oki(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM2F_FREE *pFp;

  pFp = EM2F_FP(pEm);
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pFp->Set_dirz = 0x400;
      SET_MOTION(pEm, 0, EM2F_FP(pEm)->Hand_no * 8, 0xf, 0);
    case 1:
      pFp->Set_dirz -= 0x20;
      if (pFp->Set_dirz < 0) {
        pFp->Set_dirz = 0;
        SET_ROUTINE(pEm, 1, EM2F_MV_IDLE, 0, 0);
      }
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  On_Ivyparts(pEm, 0);
}

static void Em2f_dmg_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Be_flg |= BE_SCALE;
      pEm->Size = 0x1000;
      for (i = 0; i < 3; i++) {
        pP_ptr = &pEm->pSin_parts_ptr[i];
        pP_ptr->Poly_rgb = 0x3f2f5f;
      }
      Set_blood(pEm, 0, 2);
      if (!EM2F_FP(pEm)->Sick_flg) {
        SET_MOTION(pEm, EM2F_MOT_THRASH, Rnd() & 7, 7, 0);
      }
    case 1:
      pEm->Size -= 0x20;
      if (pEm->Size < 0xa00) {
        pEm->Routine_2 = 2;
        pEm->Size = 0xa00;
        for (i = 0; i < 3; i++) {
          pP_ptr = &pEm->pSin_parts_ptr[i];
          pP_ptr->Be_flg |= PARTS_RYU;
          RYU_FP(pP_ptr)->Gt3_y = 0;
          RYU_FP(pP_ptr)->Gt4_y = 0;
          RYU_FP(pP_ptr)->R_timer = 30;
          RYU_FP(pP_ptr)->Gt3_gy = 20;
          RYU_FP(pP_ptr)->Gt4_gy = 20;
        }
      }
      if (!EM2F_FP(pEm)->Sick_flg) {
        (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      }
      break;
    case 2:
      break;
  }
  On_Ivyparts(pEm, 0);
}

static void Em2f_dmg_bom(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;
  ulong i;

  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    EM2F_FP(pEm)->No_jh = 1;
    for (i = 0; i < 3; i++) {
      pP = &pEm->pSin_parts_ptr[i];
      pP->Be_flg |= PARTS_BURST;
      pP->Be_flg &= ~PARTS_CULL;
      BOMB_FP(pP)->V0_x = pEm->Cdir_y;
      BOMB_FP(pP)->Cnt0 = 0;
      BOMB_FP(pP)->V0_z = 100;
      BOMB_FP(pP)->V0_y = -200;
      BOMB_FP(pP)->G = 5;
      BOMB_FP(pP)->Gxz = -30;
      pP->Poly_rgb = 0x104010;
      Set_blood(pEm, i, 0);
    }
  }
}

static void Em2f_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (EM2F_FP(pEm)->Set60A) {
    em2f_die_tbl[pEm->Routine_1 - 1](pEm, Kan, Seq);
  }
}

static void Em2f_Die_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (Em2f_die_cnt < 4) {
    Em2f_die_cnt++;
  } else {
    Flg_on(G.Room_flg, 20);
  }
  pEm->Life = 1;
  *(ulong *)&pEm->Routine_0 = Swap32((EM2F_FP(pEm)->Rno3_stk << 24) + ((EM2F_FP(pEm)->Rno2_stk << 16) + 0x901));
  Em2f_move_hole(pEm, Kan, Seq);
}

static void Em2f_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;

  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    pEm->Be_flg |= BE_SCALE;
    pEm->Size = 0x1000;
    SET_MOTION_R(pEm, (Rnd() & 1) + EM2F_MOT_THRASH, Rnd() & 7, 7);
    pEm->Timer0 = 1;
    pEm->Cdir_y = 0x800;
    Em_dead_flg_on(pEm);
    if (!(G.Room_enemy_flg & ROOM_EM2F_DEAD)) {
      Snd_se_enem(8, pEm);
    }
    G.Room_enemy_flg |= ROOM_EM2F_DEAD;
  }
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  if (--pEm->Timer0 == 0) {
    pEm->Be_flg &= ~BE_SCALE;
    for (i = 0; i < 3; i++) {
      Set_blood(pEm, i, pEm->Size > 0x800 ? 4 : 5);
    }
    pEm->Timer0 = 12;
    pEm->Be_flg |= BE_SCALE;
  }
  Pcolor_dec(pEm);
  pEm->Size -= 0x20;
  if (pEm->Size < 0) {
    pEm->Size = 0;
    SET_ROUTINE(pEm, 7, 0, 0, 0);
    pEm->Type |= TYPE_SCE;
  }
}

static void Em2f_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Em2f_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  pEm->Type |= TYPE_SCE | TYPE_PARTNER;
}

static PARTS_W *Get_parts_pos(ENEMY_WORK *pTg, SVECTOR *pSv, ulong no) {
  PARTS_W *pP_ptr;

  pP_ptr = &pTg->pSin_parts_ptr[no];
  pSv->vx = pP_ptr->Workm.t[0];
  pSv->vy = pP_ptr->Workm.t[1];
  pSv->vz = pP_ptr->Workm.t[2];
  return pP_ptr;
}

static void On_Ivyparts(ENEMY_WORK *pEm, ulong mode) {
  PARTS_W *pP_ptr;
  ENEMY_WORK *pTg;
  SVECTOR sv;
  SVECTOR sv2;
  MATRIX M;

  pTg = pEm->pEnemy_ptr;
  pP_ptr = Get_parts_pos(pTg, &sv, (pEm->Type & 0xff) - 1);
  pEm->Pos_x = sv.vx;
  pEm->Pos_y = sv.vy;
  pEm->Pos_z = sv.vz;
  sv.vx = pTg->Cdir_x + pP_ptr->Cdir_x;
  sv.vy = pTg->Cdir_y + pP_ptr->Cdir_y;
  sv.vz = pTg->Cdir_z + pP_ptr->Cdir_z;
  RotMatrix(&sv, &M);
  sv2.vx = EM2F_FP(pEm)->Set_fx;
  sv2.vy = EM2F_FP(pEm)->Set_fy;
  sv2.vz = EM2F_FP(pEm)->Set_fz;
  ApplyMatrixSV(&M, &sv2, &sv);
  pEm->Cdir_x = pTg->Cdir_x;
  pEm->Cdir_y = pTg->Cdir_y + EM2F_FP(pEm)->Set_dir;
  pEm->Cdir_z = pTg->Cdir_z + EM2F_FP(pEm)->Set_dirz;
  if (mode) {
    pEm->Cdir_x += pP_ptr->Cdir_x;
    pEm->Cdir_y += pP_ptr->Cdir_y;
    pEm->Cdir_z += pP_ptr->Cdir_z;
  }
}

static long hit_ck_main(ENEMY_WORK *pEm, long pl, short dmg) {
  PARTS_W *pPt;
  ENEMY_WORK *pTg;
  long ck;
  long i;

  if (pl) {
    pTg = G.pEnemy[1];
  } else {
    pTg = PL;
  }
  for (i = 1; i <= 2; i++) {
    pPt = &pEm->pSin_parts_ptr[i];
    if (pTg->Life >= 0 && L_pos_ckXZ((VECTOR *)&pTg->Pos_x, (VECTOR *)pPt->Workm.t, 700) &&
        pEm->nFloor == pTg->nFloor) {
      if (pTg->Damage_cnt & DAMAGE_LOCK) {
        return -1;
      }
      if (!pl) {
        ck = Pl_life_down(dmg, 1);
      } else {
        ck = Spl_life_down(pEm, dmg, 1);
      }
      switch (ck) {
        case 1:
          G.Room_enemy_flg |= ROOM_EM2E_PL_LAST;
        case 0:
          Em2f_Pl_to_dmg(pTg, Cdir_ck(pEm, pTg));
          break;
        case 2:
          Em2f_Pl_to_die(pTg);
          break;
      }
      Snd_se_enem(0, pEm);
      return 1;
    }
  }
  return 0;
}

static long Atck_hit_ck(ENEMY_WORK *pEm, short dmg) {
  long rep;

  if ((rep = hit_ck_main(pEm, 0, dmg))) {
    return rep;
  }
  if ((G.Status_flg & STAT_SUB_PLAYER) && (rep = hit_ck_main(pEm, 1, dmg))) {
    return rep;
  }
  return 0;
}

static void Em2f_Pl_to_dmg(ENEMY_WORK *pPl, uchar dir) {
  pPl->Routine_0 = 2;
  pPl->Routine_1 = dir;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
  pPl->Damage_cnt |= DAMAGE_LOCK;
  Rumble_pulse(3, 0);
  Rumble_set(4, 200, 3);
}

static void Em2f_Pl_to_die(ENEMY_WORK *pPl) {
  pPl->Routine_0 = 3;
  pPl->Routine_1 = 0;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
}

static void Set_req(ENEMY_WORK *pEm, uchar req) {
  if (!(req & EM2F_REQ_DAMAGE)) {
    pEm->Routine_1 = req;
    SET_ROUTINE_2_3(pEm, 0, 0);
  } else {
    SET_ROUTINE(pEm, 2, req & 0xf, 0, 0);
  }
}

static void Pcolor_dec(ENEMY_WORK *pEm) {
  ulong p0;
  ulong p1;
  ulong p2;
  ulong i;
  PARTS_W *pP_ptr;

  for (i = 0; i < 3; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[i];
    p0 = pP_ptr->Poly_rgb & 0xff;
    if (p0) {
      p0--;
    }
    p1 = pP_ptr->Poly_rgb & 0xff00;
    if (p1 & 0xff00) {
      p1 -= 0x100;
    }
    p2 = pP_ptr->Poly_rgb & 0xff0000;
    if (p2 & 0xff0000) {
      p2 -= 0x10000;
    }
    pP_ptr->Poly_rgb = p2 | p1 | p0;
  }
}

static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  long dir;
  EM_BLOOD_TBL *tbl;

  tbl = &blood_id_tbl[type];
  dir = pEm->Cdir_y;
  pP_ptr = &pEm->pSin_parts_ptr[parts];
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Esp_call(ESP_BIT(tbl->Id, tbl->Type, tbl->Zoom), dir, &pP_ptr->Workm, &Sv);
}

static ulong Iv_Jh_init(ENEMY_WORK *pEm, ulong Mem_top) {
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, Iv_jh0_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, Iv_jh1_head, Mem_top);
  return Mem_top;
}

static void Iv_Jh_move(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  if (!EM2F_FP(pEm)->No_jh) {
    pP_ptr = pEm->pSin_parts_ptr;
    MulJh(pEm, pP_ptr, Iv_jh0_head);
    MulJh(pEm, pP_ptr, Iv_jh1_head);
    Aida_Jh_sort(pEm);
  }
}
