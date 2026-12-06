#include "em23.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "gx_model.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "oba.h"
#include "om.h"
#include "pad.h"
#include "sca.h"
#include "sound.h"
#include "sub.h"

#pragma pool_data off

/* Alligator (Em23). */

static void Em23_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em23_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em23_Bite(ENEMY_WORK *pEm);
static void Em23_mouse_move(ENEMY_WORK *pEm);
static long Pl_bite_dm(ENEMY_WORK *pEm);
static long Player_stumble_ck(ENEMY_WORK *pEm);
static long Gas_get(ENEMY_WORK *pEm);
static long Em23_get_spd(long Rtime, long Ntime, long Dir);
static long Em23_get_spd_r(long Rtime, long Ntime, long Dir);
static void Earthquake_move(ENEMY_WORK *pEm);
static void Em23_damage_ck(ENEMY_WORK *pEm);
static void Em123_Pldm(ENEMY_WORK *pEm, ulong *pKan, ulong *pSeq);
static void Gas_explosion();
static void Pl_stumble_blood(ulong No);
static void Em23_add_dm(ulong Att);
static long Dm_eff(ENEMY_WORK *pEm);
static long Dm_eff_blood(ENEMY_WORK *pEm, ulong No, ulong Id, ulong Type, ulong Zoom, ulong Flg);
static void Dm_eff_3handgun(ENEMY_WORK *pEm);
static void Bite_blood(ENEMY_WORK *pEm);
static void Explosion_blood(ENEMY_WORK *pEm);
static void Dm_eff_Frame(ENEMY_WORK *pEm, ulong Id, ulong Type);
static void Dm_eff_shotgun(ENEMY_WORK *pEm, ulong Num);
static void Em_explosion_set(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Dm_eff_spark(ENEMY_WORK *pEm);
static void Color_chg(ENEMY_WORK *pEm, ulong Num, ulong r, ulong g, ulong b);
static void Set_esp_w(ENEMY_WORK *pEm, ulong Id, ulong Type, ulong Zoom, ulong Cdir_y, ulong Parts_no, SVECTOR *pSvec);

static void (*Em23_routine_0[8])();
static void (*Em23_mv_br[8])();
static void (*Em23_mv[8])();
static void (*Em23_damage[5])();
static void (*Em23_die[1])();
static void (*Em23_pldm_tbl[4])();
static DM_ESP Blood_tbl[24];
static DM_ESP2 Spark_tbl[21];

static ushort Em23_life_jp = 300;
static ushort Em23_life_easy_jp = 300;
static ushort Em23_life = 240;
static ushort Em23_life_easy = 240;

static DM_ESP2 *pEsp2;
static char Spark_cnt;
static ulong Limit;
static ulong Tbl_no;
static short Spd_add;
static long Dir_80166350;

void Em123(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  ENEMY_WORK *pEm2;
  ENEMY_WORK **ppEm;
  VECTOR Vec;
  SVECTOR Dir_bak;

  pParts = pEm->pSin_parts_ptr;
  if (!(G.Stop_flg & STOP_ENEMY)) {
    pEm->Neck_no = 5;
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    (*Em23_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    Mot_play_init(pEm, EM23_FP(pEm)->Rno_bak);
    EM23_FP(pEm)->Rno_bak = *(ulong *)&pEm->Routine_0;
    pEm->pEnemy_ptr = PL;
    Vec.vx = pParts[7].Workm.t[0];
    Vec.vy = pParts[7].Workm.t[1];
    Vec.vz = pParts[7].Workm.t[2];
    pEm->Be_flg |= BE_SUPER;
    pEm->pSuper = &pParts[7].Workm;
    Dir_bak.vx = pEm->Cdir_x;
    Dir_bak.vy = pEm->Cdir_y;
    Dir_bak.vz = pEm->Cdir_z;
    pEm->Cdir_x = 0;
    pEm->Cdir_y = 0;
    pEm->Cdir_z = 0;
    Oba_set_ofs(pEm, &Vec);
    pEm->Cdir_x = Dir_bak.vx;
    pEm->Cdir_y = Dir_bak.vy;
    pEm->Cdir_z = Dir_bak.vz;
    pEm->Be_flg &= ~BE_SUPER;
    pEm->pSuper = &GsIDMATRIX;
    pEm->At_em_no = 255;
    for (ppEm = G.pEnemy; ppEm != G.ppEnemy_end; ppEm++) {
      pEm2 = *ppEm;
      if (pEm != pEm2 && (pEm2->Be_flg & BE_ACTIVE)) {
        Oba_ck_hit(pEm2, pEm);
      }
    }
    Gas_get(pEm);
    Em23_mouse_move(pEm);
    if (EM23_FP(pEm)->Attribute & EM23_ATTR_NECK_ON) {
      if (pEm->Neck_flg & NECK_LOOK_POINT) {
        Rot_neck(pEm, pEm->Cdir_y);
      } else {
        Rot_neck_em(pEm, pEm->Cdir_y);
      }
    }
    pParts[6].Cdir_z += EM23_FP(pEm)->Neck_ctr;
    RotMatrix((SVECTOR *)&pParts[6].Cdir_x, (MATRIX *)pParts[6].M);
    pParts[6].Cdir_z -= EM23_FP(pEm)->Neck_ctr;
    pParts[7].Cdir_z += EM23_FP(pEm)->Mouse_ctr;
    RotMatrix((SVECTOR *)&pParts[7].Cdir_x, (MATRIX *)pParts[7].M);
    pParts[7].Cdir_z -= EM23_FP(pEm)->Mouse_ctr;
    if (!(EM23_FP(pEm)->Attribute & EM23_ATTR_NO_STUMBLE)) {
      Player_stumble_ck(pEm);
    }
    if ((Get_le32(pEm->pNow_seq) & 0xf8000000) == 0x28000000) {
      EM23_FP(pEm)->Earthquake_ctr = 1;
    }
    Earthquake_move(pEm);
    if ((Get_le32(pEm->pNow_seq) & 0xf8000000) == 0x48000000) {
      EM23_FP(pEm)->Roar_cnt = 55;
    }
    Em_seq_sound(pEm);
    if (EM23_FP(pEm)->Roar_cnt) {
      EM23_FP(pEm)->Roar_cnt--;
    }
    if (EM23_FP(pEm)->Stumble_cnt) {
      EM23_FP(pEm)->Stumble_cnt--;
    }
    if (EM23_FP(pEm)->Dm_eff_func) {
      (*EM23_FP(pEm)->Dm_eff_func)(pEm);
    }
    if (EM23_FP(pEm)->Rensha_cnt) {
      EM23_FP(pEm)->Rensha_cnt--;
    }
    if (EM23_FP(pEm)->Dm_timer) {
      EM23_FP(pEm)->Dm_timer--;
    }
    if (EM23_FP(pEm)->Act_wait) {
      EM23_FP(pEm)->Act_wait--;
    }
    pEm->Neck_no = 6;
  }
}

static void Em23_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;
  PARTS_W *pParts;
  PARTS_W *pL;

  pL = pEm->pSin_parts_ptr;
  G.pPldamage_Em[19] = Em123_Pldm;
  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  if (G.System_flg & SYS_US) {
    if (G.System_flg & SYS_EASY) {
      pEm->Life = Em23_life + 25000;
    } else {
      pEm->Life = Em23_life_easy + 25000;
    }
  } else {
    if (G.System_flg & SYS_EASY) {
      pEm->Life = Em23_life_jp + 25000;
    } else {
      pEm->Life = Em23_life_easy_jp + 25000;
    }
  }
  pParts = &pEm->pSin_parts_ptr[5];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 5;
  pEm->pEnemy_neck = (ulong *)PL;
  NECK_FP(pParts)->N_rot_y = 0;
  NECK_FP(pParts)->N_rot_z = 0;
  NECK_FP(pParts)->Add_dir_y = 20;
  NECK_FP(pParts)->Add_dir_z = 20;
  NECK_FP(pParts)->L_rot_y = 560;
  NECK_FP(pParts)->L_rot_z = 312;
  for (i = 0; i < 22; i++) {
    pL[i].Be_flg |= PARTS_CULL | PARTS_NO_CULL;
  }
  PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
  PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
  SET_MOTION(pEm, 1, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  EM23_FP(pEm)->Attribute = 0;
  EM23_FP(pEm)->Turn_cnt = 0;
  EM23_FP(pEm)->Def_x = EM23_FP(pEm)->Def_z = 0;
  EM23_FP(pEm)->Rno_bak = 0;
  EM23_FP(pEm)->Mouse_rtn = 0;
  EM23_FP(pEm)->Turn_flg = 0;
  EM23_FP(pEm)->Gget_rtn = 0;
  EM23_FP(pEm)->Earthquake_ctr = 0;
  EM23_FP(pEm)->Mouse_ctr = 0;
  EM23_FP(pEm)->Neck_ctr = 0;
  EM23_FP(pEm)->Stumble_cnt = 0;
  EM23_FP(pEm)->Head_rtn = 0;
  EM23_FP(pEm)->Dm_timer = 0;
  EM23_FP(pEm)->Dm_flg = 0;
  EM23_FP(pEm)->Dm_rtn_type = 0;
  EM23_FP(pEm)->Dm_eff_rtn = 0;
  EM23_FP(pEm)->Dm_eff_func = 0;
  EM23_FP(pEm)->Rensha_cnt = 0;
  EM23_FP(pEm)->Act_wait = 0;
  pEm->Sce_free0 = 0;
  pEm->Be_flg |= BE_NO_OMA | BE_NO_SCA | BE_NO_PUSH;
  pEm->nOba = 3;
  pEm->Atd[1].Ofs_x = 450;
  pEm->Atd[1].Ofs_y = 0;
  pEm->Atd[1].Ofs_z = 0;
  pEm->Atd[1].At_w = pEm->Atd[1].W = 1450;
  pEm->Atd[1].At_h = 2000;
  pEm->Atd[1].At_d = pEm->Atd[1].D = 1450;
  pEm->Atd[3].Ofs_x = -2200;
  pEm->Atd[3].Ofs_y = 0;
  pEm->Atd[3].Ofs_z = 0;
  pEm->Atd[3].At_w = pEm->Atd[3].W = 2800;
  pEm->Atd[3].At_h = 2000;
  pEm->Atd[3].At_d = pEm->Atd[3].D = 2800;
  pEm->Atd[2].Ofs_x = 1900;
  pEm->Atd[2].Ofs_y = 0;
  pEm->Atd[2].Ofs_z = 0;
  pEm->Atd[2].At_w = pEm->Atd[2].W = 950;
  pEm->Atd[2].At_h = 2000;
  pEm->Atd[2].At_d = pEm->Atd[2].D = 950;
  pEm->Atd[0].Ofs_x = 3000;
  pEm->Atd[0].Ofs_y = 0;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = pEm->Atd[0].W = 600;
  pEm->Atd[0].At_h = 2000;
  pEm->Atd[0].At_d = pEm->Atd[0].D = 600;
  pEm->Eff_at_r = 1100;
  pEm->Be_flg |= BE_JTG_MASK;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0, 0, (VECTOR *)&pEm->Pos_x);
}

static void Em23_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em23_mv_br[pEm->Routine_1])(pEm);
  Mot_play_init(pEm, EM23_FP(pEm)->Rno_bak);
  EM23_FP(pEm)->Rno_bak = *(ulong *)&pEm->Routine_0;
  (*Em23_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em23_ent_br(ENEMY_WORK *pEm) {
}

static void Em23_ent(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      if (pEm->Sce_free0) {
        pEm->Routine_2++;
      }
      break;
    case 1:
      G.Status_flg |= STAT_EVENT;
      G.Status_flg |= STAT_CUT_LOCK;
      EM23_FP(pEm)->Attribute |= EM23_ATTR_NO_STUMBLE;
      if (pEm->Move_cnt == 70) {
        Cut_change(0);
      }
      if (Mot_play_sp(pEm, 6, 0, 0)) {
        Cut_change(1);
        pEm->Pos_z = -21212;
        pEm->Routine_2++;
      }
      break;
    case 2:
      if (Mot_play_sp(pEm, 3, 0, 0)) {
        G.Status_flg &= ~STAT_EVENT;
        G.Status_flg &= ~STAT_CUT_LOCK;
        EM23_FP(pEm)->Attribute &= ~EM23_ATTR_NO_STUMBLE;
        pEm->Cdir_y += 0x400;
        EM23_FP(pEm)->Attribute |= EM23_ATTR_NECK_ON;
        EM23_FP(pEm)->Act_wait = 110;
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      break;
  }
}

static void Em23_walk_br(ENEMY_WORK *pEm) {
  OBJ_MODEL_WORK *pOm = &G.Ob_model[1];

  Em23_Bite(pEm);
  if (EM23_FP(pEm)->Turn_cnt == 0 && pEm->Pos_x < -17877) {
    EM23_FP(pEm)->Turn_cnt = 1;
    EM23_FP(pEm)->Def_x = -17877 - pEm->Pos_x;
    EM23_FP(pEm)->Def_z = 0;
    SET_ROUTINE(pEm, 1, 3, 0, 0);
    return;
  }
  if (EM23_FP(pEm)->Turn_cnt == 1) {
    if (pEm->Pos_z > -7323) {
      EM23_FP(pEm)->Turn_cnt = 2;
      EM23_FP(pEm)->Def_x = 0;
      EM23_FP(pEm)->Def_z = pEm->Pos_z + 7323;
      SET_ROUTINE(pEm, 1, 3, 0, 0);
      return;
    }
    if (EM23_FP(pEm)->Stumble_cnt) {
      return;
    }
    if (Flg_ck(G.Room_flg, 1) && EM23_FP(pEm)->Gget_rtn < 2) {
      pEm->Neck_flg |= NECK_LOOK_POINT;
      pEm->Neck_point_x = pEm->Pos_x;
      pEm->Neck_point_y = pEm->Pos_y - 800;
      pEm->Neck_point_z = OM_POS_Z(pOm);
    }
    if (OM_POS_Z(&G.Ob_model[1]) - pEm->Pos_z - 9000 < -120 && EM23_FP(pEm)->Gget_rtn == 0) {
      pEm->Neck_flg &= ~NECK_LOOK_POINT;
    }
    if (Flg_ck(G.Room_flg, 0)) {
      if (OM_POS_Z(&G.Ob_model[1]) - pEm->Pos_z < 9000 && OM_POS_Z(&G.Ob_model[1]) - pEm->Pos_z > 8600 &&
          EM23_FP(pEm)->Gget_rtn == 0) {
        EM23_FP(pEm)->Gget_rtn = 1;
        if (pEm->Routine_1 == 2) {
          SET_ROUTINE(pEm, 1, 1, 0, 0);
        }
      }
      return;
    }
  }
  if (EM23_FP(pEm)->Gget_rtn != 0 && EM23_FP(pEm)->Gget_rtn != 7) {
    return;
  }
  if (pEm->Routine_1 == 1) {
    if (EM23_FP(pEm)->Stumble_cnt) {
      SET_ROUTINE(pEm, 1, 2, 0, 0);
    }
    if (!EM23_FP(pEm)->Act_wait) {
      if (EM23_FP(pEm)->Attribute & EM23_ATTR_WOUNDED) {
        if (pEm->L_pl > 100) {
          SET_ROUTINE(pEm, 1, 2, 0, 0);
        }
      } else if (pEm->L_pl > 100) {
        SET_ROUTINE(pEm, 1, 2, 0, 0);
      }
    }
  } else {
    if (EM23_FP(pEm)->Stumble_cnt) {
      return;
    }
    if (EM23_FP(pEm)->Gget_rtn != 0 && EM23_FP(pEm)->Gget_rtn != 7) {
      SET_ROUTINE(pEm, 1, 1, 0, 0);
    }
    if (EM23_FP(pEm)->Attribute & EM23_ATTR_WOUNDED) {
      if (pEm->L_pl < 90) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
    } else if (pEm->L_pl < 90) {
      SET_ROUTINE(pEm, 1, 1, 0, 0);
    }
    if (EM23_FP(pEm)->Act_wait) {
      SET_ROUTINE(pEm, 1, 1, 0, 0);
    }
  }
}

static void Em23_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      Mot_play_sp(pEm, 0, 0x20, 0);
      break;
  }
}

static void Em23_run(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      if (Mot_play_sp(pEm, 1, 4, 0)) {
        SET_ROUTINE(pEm, 1, 2, 0, 0);
      }
      break;
  }
}

static void Em23_turn_br(ENEMY_WORK *pEm) {
}

static void Em23_turn(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Tmp;

  Em23_Bite(pEm);
  switch (pEm->Routine_2) {
    case 0:
      Snd_se_enem(4, pEm);
      pEm->Routine_2++;
    case 1:
      if (EM23_FP(pEm)->Stumble_cnt) {
        Tmp = Mot_play_sp(pEm, 2, 16, 0) + Mot_play_sp(pEm, 2, 16, 0);
      } else {
        Tmp = Mot_play_sp(pEm, 2, 16, 0);
      }
      pEm->Routine_2 += Tmp != 0;
      EM23_FP(pEm)->Turn_flg = 1;
      break;
    case 2:
      if (EM23_FP(pEm)->Stumble_cnt) {
        Tmp = Mot_play_sp(pEm, 3, 0, 0) + Mot_play_sp(pEm, 3, 0, 0);
      } else {
        Tmp = Mot_play_sp(pEm, 3, 0, 0);
      }
      if (EM23_FP(pEm)->Turn_cnt == 2 && pEm->Move_no == 3 && pEm->Move_cnt > 113) {
        EM23_FP(pEm)->Attribute |= EM23_ATTR_HIT_ENDS_FIGHT;
      }
      if (Tmp) {
        pEm->Cdir_y += 0x400;
        EM23_FP(pEm)->Turn_flg = 0;
        if (EM23_FP(pEm)->Turn_cnt == 2) {
          SET_ROUTINE(pEm, 1, 7, 0, 0);
          EM23_FP(pEm)->Dm_timer = 0xff;
        } else {
          SET_ROUTINE(pEm, 1, 1, 0, 0);
        }
      }
      break;
  }
  if (EM23_FP(pEm)->Def_x > 0) {
    pEm->Pos_x += 6;
    EM23_FP(pEm)->Def_x -= 6;
  }
  if (EM23_FP(pEm)->Def_z > 0) {
    pEm->Pos_z -= 6;
    EM23_FP(pEm)->Def_z -= 6;
  }
}

static void Em23_Chit_br(ENEMY_WORK *pEm) {
}

static void Em23_Chit(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      G.Status_flg |= STAT_CUT_LOCK;
      if ((G.Status_flg & STAT_SCENARIO_B) && Flg_ck(G.Zapping_flg, 16)) {
        Cut_change(14);
      } else {
        Cut_change(7);
      }
      Main.Bg_chg_flg = 1;
      G.Ob_model[1].Be_flg = 0;
      EM23_FP(pEm)->Attribute |= EM23_ATTR_NO_STUMBLE;
      PL->Routine_0 = 5;
      PL->Routine_1 = 0;
      PL->Life = -1;
      *(ushort *)&PL->Routine_2 = 0;
      pEm->Pos_x = -23078;
      EM23_FP(pEm)->Attribute &= ~EM23_ATTR_NECK_ON;
      EM23_FP(pEm)->Neck_ctr = 0;
      EM23_FP(pEm)->Mouse_ctr = 0;
      EM23_FP(pEm)->Mouse_rtn = 0;
      PL->pEnemy_ptr = pEm;
      PL->Pos_x = pEm->Pos_x + 10643;
      PL->Pos_z = -915;
      PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      pEm->Be_flg |= BE_GRAB | BE_NO_SCA | BE_NO_OBA;
      PL->Be_flg |= BE_GRAB | BE_NO_SCA;
      PL->Damage_cnt |= DAMAGE_LOCK;
      pEm->Routine_2++;
    case 1:
      Mot_play_sp(pEm, 4, 0, 0);
      if (pEm->Move_cnt == 13) {
        G.System_flg |= SYS_PL_DEAD;
        G.System_flg |= SYS_EM_KILL;
        Set_base_pos(PL, Kan, Seq, 0);
        pEm->Routine_2++;
        PL->Timer0 = 1;
        PL->Cdir_y = pEm->Cdir_y;
      }
      break;
    case 2:
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Mot_play_sp(pEm, 5, 0, 0)) {
        PL->Be_flg |= BE_NO_DRAW;
        pEm->Routine_2++;
      }
      break;
    case 3:
      Null_pos_set(pEm, Kan, Seq, 0);
      Mot_play(pEm, 11, 0, 0);
      break;
  }
}

static void Em23_haziki_br(ENEMY_WORK *pEm) {
}

static void Em23_haziki(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Em23_taiki_br(ENEMY_WORK *pEm) {
}

static void Em23_taiki(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      break;
  }
}

static void Em23_last_br(ENEMY_WORK *pEm) {
}

static void Em23_last(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      Em23_Bite(pEm);
      EM23_FP(pEm)->Dm_timer = 0xff;
      Mot_play_sp(pEm, 0, 32, 0);
      EM23_FP(pEm)->Attribute |= EM23_ATTR_HIT_ENDS_FIGHT;
      if (pEm->Move_cnt >= 67) {
        pEm->Routine_2++;
      }
      break;
    case 1:
      EM23_FP(pEm)->Attribute |= EM23_ATTR_NO_STUMBLE;
      EM23_FP(pEm)->Attribute &= ~EM23_ATTR_HIT_ENDS_FIGHT;
      if (PL->Life < 0) {
        SET_ROUTINE(pEm, 1, 6, 0, 0);
      } else {
        EM23_FP(pEm)->Attribute |= EM23_ATTR_NECK_ON;
        SET_ROUTINE(pEm, 1, 4, 0, 0);
      }
      break;
  }
}

static void Em23_Bite(ENEMY_WORK *pEm) {
  if (PL->At_em_flg && !(G.Status_flg & STAT_EVENT) && PL->Damage_cnt == 0 && EM23_FP(pEm)->Mouse_rtn == 0 &&
      !(pEm->Neck_flg & NECK_LOOK_POINT) && (EM23_FP(pEm)->Gget_rtn == 0 || EM23_FP(pEm)->Gget_rtn == 7)) {
    EM23_FP(pEm)->Mouse_rtn = 1;
  }
}

static void Em23_mouse_move(ENEMY_WORK *pEm) {
  PARTS_W *pParts = pEm->pSin_parts_ptr;

  switch (EM23_FP(pEm)->Mouse_rtn) {
    case 0:
      break;
    case 1:
      pEm->Timer0 = 0;
      EM23_FP(pEm)->Mouse_rtn++;
    case 2:
      pEm->Timer0++;
      EM23_FP(pEm)->Neck_ctr += Em23_get_spd(4, pEm->Timer0, 20);
      EM23_FP(pEm)->Mouse_ctr += Em23_get_spd(4, pEm->Timer0, -100);
      if (pEm->Timer0 == 4) {
        pEm->Timer0 = 0;
        EM23_FP(pEm)->Mouse_rtn++;
      }
      break;
    case 3:
      pEm->Timer0++;
      EM23_FP(pEm)->Neck_ctr += Em23_get_spd_r(4, pEm->Timer0, 20);
      EM23_FP(pEm)->Mouse_ctr += Em23_get_spd_r(4, pEm->Timer0, -100);
      if (pEm->Timer0 == 4) {
        pEm->Timer0 = 0;
        EM23_FP(pEm)->Mouse_rtn++;
      }
      break;
    case 4:
      pEm->Timer0++;
      EM23_FP(pEm)->Neck_ctr += Em23_get_spd(3, pEm->Timer0, -20);
      EM23_FP(pEm)->Mouse_ctr += Em23_get_spd(3, pEm->Timer0, 100);
      if (pEm->Timer0 == 3) {
        pEm->Timer0 = 0;
        EM23_FP(pEm)->Mouse_rtn++;
      }
      Pl_bite_dm(pEm);
      break;
    case 5:
      pEm->Timer0++;
      EM23_FP(pEm)->Neck_ctr += Em23_get_spd_r(3, pEm->Timer0, -20);
      EM23_FP(pEm)->Mouse_ctr += Em23_get_spd_r(3, pEm->Timer0, 100);
      if (pEm->Timer0 == 3) {
        pEm->Timer0 = 0;
        EM23_FP(pEm)->Mouse_rtn = 0;
      }
      Pl_bite_dm(pEm);
      break;
  }
}

static long Pl_bite_dm(ENEMY_WORK *pEm) {
  if (PL->At_em_flg && !PL->Damage_cnt) {
    PL->pEnemy_ptr = pEm;
    SET_ROUTINE(PL, 5, 2, 0, 0);
    if (Cdir_ck(pEm, PL)) {
      PL->Routine_1++;
    }
    if (pEm->Pos_z > -9000) {
      if (Cdir_ck(pEm, PL)) {
        Goto01(PL, 0, 0x600);
      } else {
        Goto01(PL, 0x800, 0x600);
      }
    } else if (pEm->Pos_x > -15600) {
      if (Cdir_ck(pEm, PL)) {
        Goto01(PL, 0x800, 0x600);
      } else {
        Goto01(PL, 0, 0x600);
      }
    } else if (Cdir_ck(pEm, PL)) {
      Goto01(PL, 0xc00, 0x600);
    } else {
      Goto01(PL, 0x400, 0x600);
    }
    if (EM23_FP(pEm)->Attribute & EM23_ATTR_WOUNDED) {
      if (Hard_flg) {
        Em23_add_dm(40);
      } else if (Us_flg) {
        Em23_add_dm(30);
      } else {
        Em23_add_dm(20);
      }
    } else {
      if (Hard_flg) {
        Em23_add_dm(80);
      } else if (Us_flg) {
        Em23_add_dm(60);
      } else {
        Em23_add_dm(40);
      }
    }
    EM23_FP(pEm)->Act_wait = 70;
    EM23_FP(pEm)->Dm_eff_rtn = 0;
    Bite_blood(pEm);
  }
  return 0;
}

static long Player_stumble_ck(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  long x;
  long z;

  pParts = pEm->pSin_parts_ptr;
  if (PL->Damage_cnt) {
    return 0;
  }
  x = PL->Pos_x - pParts->Workm.t[0];
  z = PL->Pos_z - pParts->Workm.t[2];
  if (SquareRoot0(x * x + z * z) < 5200) {
    EM23_FP(pEm)->Attribute |= EM23_ATTR_NO_STUMBLE;
    EM23_FP(pEm)->Stumble_cnt = 8;
    PL->pEnemy_ptr = pEm;
    SET_ROUTINE(PL, 5, 1, 0, 0);
    pEm->Be_flg |= BE_GRAB | BE_NO_SCA | BE_NO_OBA;
    PL->Be_flg |= BE_GRAB | BE_NO_SCA;
    PL->Damage_cnt |= DAMAGE_LOCK;
    PL->Life = -1;
  }
  return 0;
}

static long Gas_get(ENEMY_WORK *pEm) {
  PARTS_W *pParts = pEm->pSin_parts_ptr;
  OBJ_MODEL_WORK *pOm = &G.Ob_model[1];
  MATRIX Mat;
  SVECTOR Add_dir = {0, 0, 0};

  switch (EM23_FP(pEm)->Gget_rtn) {
    case 0:
      break;
    case 1:
      pEm->Timer1 = 0;
      Flg_on(G.Room_flg, 29);
      EM23_FP(pEm)->Gget_rtn++;
    case 2:
      EM23_FP(pEm)->Neck_ctr += Em23_get_spd(13, pEm->Timer1, 240);
      EM23_FP(pEm)->Mouse_ctr += Em23_get_spd(13, pEm->Timer1, -320);
      pEm->Timer1++;
      if (OM_POS_Z(pOm) - pEm->Pos_z < 8100) {
        OM_POS_Z(pOm) = pEm->Pos_z + 8100;
      }
      if (pEm->Timer1 == 13) {
        pEm->Timer1 = 0;
        pOm->pSuper = &pParts[6].Workm;
        pEm->Neck_flg &= ~NECK_LOOK_POINT;
        MulLMatrix(&pParts[6].Workm, &pOm->Workm, &Mat);
        OM_POS_X(pOm) = Mat.t[0];
        OM_POS_Y(pOm) = Mat.t[1];
        OM_POS_Z(pOm) = Mat.t[2];
        pOm->Workm = Mat;
        Rot_add_matrix(&OM_POS_X(pOm), &pOm->Cdir_x, &pOm->Workm, &Add_dir);
        EM23_FP(pEm)->Gget_rtn++;
      }
      break;
    case 3:
      EM23_FP(pEm)->Neck_ctr += Em23_get_spd(6, pEm->Timer1, -140);
      EM23_FP(pEm)->Mouse_ctr += Em23_get_spd(6, pEm->Timer1, -60);
      pEm->Timer1++;
      if (OM_POS_X(pOm) != 1750) {
        Approach_one(&OM_POS_X(pOm), 1750, 70);
      }
      if (pEm->Timer1 == 6) {
        pEm->Timer1 = 0;
        EM23_FP(pEm)->Gget_rtn++;
      }
      break;
    case 4:
      EM23_FP(pEm)->Neck_ctr += Em23_get_spd_r(6, pEm->Timer1, -140);
      EM23_FP(pEm)->Mouse_ctr += Em23_get_spd_r(6, pEm->Timer1, -60);
      pEm->Timer1++;
      if (OM_POS_X(pOm) != 1750) {
        Approach_one(&OM_POS_X(pOm), 1750, 145);
      }
      if (OM_POS_Y(pOm) != -210) {
        Approach_one(&OM_POS_Y(pOm), -210, 25);
      }
      if (pEm->Timer1 == 6) {
        pEm->Timer1 = 0;
        EM23_FP(pEm)->Gget_rtn++;
      }
      break;
    case 5:
      EM23_FP(pEm)->Neck_ctr += Em23_get_spd(7, pEm->Timer1, 75);
      EM23_FP(pEm)->Mouse_ctr += Em23_get_spd(7, pEm->Timer1, 100);
      pEm->Timer1++;
      if (OM_POS_X(pOm) != 1750) {
        Approach_one(&OM_POS_X(pOm), 1750, 100);
      }
      if (OM_POS_Y(pOm) != -210) {
        Approach_one(&OM_POS_Y(pOm), -210, 55);
      }
      if (pEm->Timer1 == 7) {
        pEm->Timer1 = 0;
        EM23_FP(pEm)->Gget_rtn++;
      }
      break;
    case 6:
      EM23_FP(pEm)->Neck_ctr += Em23_get_spd_r(7, pEm->Timer1, 75);
      EM23_FP(pEm)->Mouse_ctr += Em23_get_spd_r(7, pEm->Timer1, 100);
      pEm->Timer1++;
      if (pEm->Timer1 == 7) {
        pEm->Timer1 = 0;
        EM23_FP(pEm)->Gget_rtn++;
      }
      break;
    case 7:
      if (OM_POS_X(pOm) != 1750) {
        Approach_one(&OM_POS_X(pOm), 1750, 100);
      }
      if (OM_POS_Y(pOm) != -210) {
        Approach_one(&OM_POS_Y(pOm), -210, 30);
      }
      break;
  }
  return 0;
}

static long Em23_get_spd(long Rtime, long Ntime, long Dir) {
  long Otime;

  if (Ntime == 0) {
    return 0;
  }
  Otime = Ntime - 1;
  return Dir * Ntime * Ntime / (Rtime * Rtime) - Dir * Otime * Otime / (Rtime * Rtime);
}

static long Em23_get_spd_r(long Rtime, long Ntime, long Dir) {
  long Otime;

  if (Ntime == 0) {
    return Dir;
  }
  Ntime = Rtime - Ntime + 1;
  Otime = Ntime - 1;
  return Dir * Ntime * Ntime / (Rtime * Rtime) - Dir * Otime * Otime / (Rtime * Rtime);
}

static void Earthquake_move(ENEMY_WORK *pEm) {
  switch (EM23_FP(pEm)->Earthquake_ctr) {
    case 0:
      break;
    case 1:
      Rumble_ramp(10, 120, 50, 0);
      pEm->Timer2 = 2;
      EM23_FP(pEm)->Earthquake_ctr++;
    case 2:
      if (!--pEm->Timer2) {
        EM23_FP(pEm)->Earthquake_ctr++;
      }
      break;
    case 3:
      pEm->Timer2 = 5;
      G.Status_flg |= STAT_QUAKE2;
      EM23_FP(pEm)->Earthquake_ctr++;
    case 4:
      if (--pEm->Timer2) {
        break;
      }
      pEm->Timer2 = 10;
      Rumble_ramp(8, 85, 40, 0);
      G.Status_flg &= ~STAT_QUAKE2;
      G.Status_flg |= STAT_QUAKE1;
      EM23_FP(pEm)->Earthquake_ctr++;
      break;
    case 5:
      if (--pEm->Timer2) {
        break;
      }
      G.Status_flg &= ~STAT_QUAKE1;
      EM23_FP(pEm)->Earthquake_ctr = 0;
      break;
  }
}

static void Em23_damage_ck(ENEMY_WORK *pEm) {
  if (pEm->Life < 25000) {
    EM23_FP(pEm)->Attribute |= EM23_ATTR_WOUNDED;
  }
  if (PL->Life < 0) {
    pEm->Damage_no = 0;
    return;
  }
  if (EM23_FP(pEm)->Gget_rtn == 7) {
    if (EM23_FP(pEm)->Dm_rtn_type != 1) {
      pEm->Damage_no = 1;
    } else {
      pEm->Damage_no = 0;
    }
    return;
  }
  if ((EM23_FP(pEm)->Attribute & EM23_ATTR_HIT_ENDS_FIGHT) && G.Cut_no == 8 && pEm->Life < 25000) {
    if (G.Status_flg & STAT_SCENARIO_B) {
      EM23_FP(pEm)->Neck_ctr = EM23_FP(pEm)->Mouse_ctr = 0;
      EM23_FP(pEm)->Mouse_rtn = 0;
      pEm->Damage_no = 3;
    } else {
      EM23_FP(pEm)->Neck_ctr = EM23_FP(pEm)->Mouse_ctr = 0;
      EM23_FP(pEm)->Mouse_rtn = 0;
      pEm->Damage_no = 2;
    }
    return;
  }
  if (EM23_FP(pEm)->Turn_flg == 0 && EM23_FP(pEm)->Dm_timer == 0 && (Rnd() & 3) == 0) {
    pEm->Damage_no = 4;
    EM23_FP(pEm)->Dm_timer = (Rnd() & 0x3f) + 120;
    return;
  }
  pEm->Damage_no = 0;
}

static void Em23_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 != 0xff) {
    EM23_FP(pEm)->Dm_rtn_type = pEm->Routine_1;
    pEm->Routine_1 = 0xff;
    Em23_damage_ck(pEm);
    if (pEm->Move_cnt > 1) {
      pEm->Move_cnt -= 2;
    }
  }
  (*Em23_damage[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em23_dm_no(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!EM23_FP(pEm)->Roar_cnt && !EM23_FP(pEm)->Rensha_cnt) {
    Snd_se_enem(5, pEm);
  }
  Dm_eff(pEm);
  *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
  if (pEm->Routine_0 == 1) {
    (*Em23_mv_br[pEm->Routine_1])(pEm);
    (*Em23_mv[pEm->Routine_1])(pEm, Kan, Seq);
  } else if (pEm->Routine_0 == 2) {
  }
}

static void Em23_explosion(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts = pEm->pSin_parts_ptr;
  OBJ_MODEL_WORK *pOm = &G.Ob_model[1];
  SVECTOR Svec = {0, 0, 0};

  switch (pEm->Routine_2) {
    case 0:
      Snd_se_enem(4, pEm);
      Em_dead_flg_on(pEm);
      G.Status_flg |= STAT_CUT_LOCK;
      if ((G.Cut_no == 6 || G.Cut_no == 13) && pEm->Pos_z < -13300) {
        EM23_FP(pEm)->Attribute |= EM23_ATTR_BLAST_CUT;
        PL->Be_flg |= BE_NO_DRAW | BE_NO_SHADOW;
        Cut_change(5);
        Main.Bg_chg_flg = 1;
      } else {
        EM23_FP(pEm)->Attribute &= ~EM23_ATTR_BLAST_CUT;
      }
      G.Status_flg |= STAT_QUAKE2;
      EM23_FP(pEm)->Earthquake_ctr = 1;
      EM23_FP(pEm)->Gget_rtn = 13;
      EM23_FP(pEm)->Attribute |= EM23_ATTR_NO_STUMBLE;
      EM23_FP(pEm)->Neck_ctr = 0;
      EM23_FP(pEm)->Mouse_ctr = 0;
      EM23_FP(pEm)->Mouse_rtn = 0;
      pEm->Be_flg |= BE_SCALE | BE_NO_SCA | BE_NO_OBA;
      pEm->Size = 3678;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pOm->pSuper = &GsIDMATRIX;
      OM_POS_X(pOm) = pOm->Workm.t[0];
      OM_POS_Y(pOm) = pOm->Workm.t[1];
      OM_POS_Z(pOm) = pOm->Workm.t[2];
      Rot_add_matrix(&OM_POS_X(pOm), &pOm->Cdir_x, &pOm->Workm, &Svec);
      Rumble_pulse(8, 3);
      Rumble_ramp(50, 255, 0, 0);
      Om_explosion_set(pOm);
      Em_explosion_set(pEm, &pParts[7]);
      Main.Vloop = 4;
      Explosion_blood(pEm);
      Gas_explosion(pEm, 0);
      Snd_se_stad(0x20f0001, &pEm->Pos_x);
      pEm->Timer3 = 9;
      EM23_FP(pEm)->Head_rtn = 1;
      Dir_80166350 = pEm->Cdir_y + 160;
      if (pEm->Cdir_y == 0xc00) {
        if (pEm->Pos_z > -3000) {
          pEm->Pos_z = -3000;
        }
        if (pEm->Move_no == 2) {
          pEm->Cdir_y += (pEm->Move_cnt << 9) / 150;
        }
        if (pEm->Move_no == 3) {
          pEm->Cdir_y += (pEm->Move_cnt << 9) / 150 + 512;
        }
      }
      if (pEm->Pos_x > -23295) {
        pEm->Pos_z -= 1000;
      }
      pEm->Routine_2++;
      Spd_add = 40;
      pEm->Spd_x = -500;
    case 1:
      if (Mot_play_sp(pEm, 9, 0, 0)) {
        if (EM23_FP(pEm)->Attribute & EM23_ATTR_BLAST_CUT) {
          EM23_FP(pEm)->Attribute &= ~EM23_ATTR_BLAST_CUT;
          if ((G.Status_flg & STAT_SCENARIO_B) && Flg_ck(G.Zapping_flg, 16)) {
            Cut_change(13);
          } else {
            Cut_change(6);
          }
          Main.Bg_chg_flg = 1;
          PL->Be_flg &= ~(BE_NO_DRAW | BE_NO_SHADOW);
        }
        pEm->Routine_2++;
      }
      if (pEm->Move_cnt == 31) {
        G.Status_flg |= STAT_QUAKE2;
        EM23_FP(pEm)->Earthquake_ctr = 1;
      }
      if (pEm->Timer3 > 0) {
        pEm->Timer3--;
      } else {
        pOm->Be_flg = 0;
      }
      pEm->Spd_x += Spd_add;
      if (Spd_add) {
        Spd_add -= 2;
      }
      Add_speedXZ(pEm, 0x800);
      if (Dir_80166350 == 3232) {
        if (pEm->Pos_x != -25800) {
          Approach_one(&pEm->Pos_x, -25800, 200);
        }
      } else {
        if (pEm->Pos_z != 600) {
          Approach_one(&pEm->Pos_z, 600, 200);
        }
      }
      Goto01(pEm, Dir_80166350, 75);
      if (pEm->Size > 3478) {
        pEm->Size -= 20;
      } else {
        pEm->Size = 3478;
      }
      break;
    case 2:
      EM23_FP(pEm)->Attribute &= ~EM23_ATTR_NECK_ON;
      pEm->Routine_2++;
      break;
    case 3:
      pEm->Type |= TYPE_SCE;
      Flg_on(G.Room_flg, 30);
      EM23_FP(pEm)->Neck_ctr = 0;
      EM23_FP(pEm)->Mouse_ctr = 0;
      EM23_FP(pEm)->Mouse_rtn = 0;
      Main.Vloop = 2;
      G.Status_flg &= ~STAT_CUT_LOCK;
      break;
  }
}

static void Em23_dm_escape(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      G.Status_flg |= STAT_EVENT;
      G.Stop_flg |= STOP_PAD;
      G.Status_flg |= STAT_CUT_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      EM23_FP(pEm)->Attribute |= EM23_ATTR_NO_STUMBLE;
      pEm->Routine_2++;
      break;
    case 1:
      if (G.Status_flg & STAT_PL_BUSY) {
        break;
      }
      PL->Be_flg |= BE_NO_DRAW | BE_NO_SHADOW;
      Cut_change(9);
      Main.Bg_chg_flg = 1;
      if (EM23_FP(pEm)->Turn_flg) {
        pEm->Pos_x = -20125;
        pEm->Pos_z = -904;
        pEm->Cdir_y = 0xc00;
      } else {
        pEm->Cdir_y -= 0x400;
      }
      pEm->Routine_2++;
    case 2:
      if (Mot_play_sp(pEm, 7, 0, 0)) {
        pEm->Routine_2++;
        pEm->Timer3 = 0;
        Snd_se_stad(0x20e0001, &pEm->Pos_x);
      }
      break;
    case 3:
      pEm->Timer3 += Mot_play_sp(pEm, 1, 7, 0);
      if (pEm->Timer3 == 4) {
        EM23_FP(pEm)->Attribute |= EM23_ATTR_ESCAPED;
      }
      if (pEm->Timer3 == 5) {
        pEm->Routine_2++;
        Cut_change(8);
        Main.Bg_chg_flg = 1;
        G.Status_flg &= ~STAT_CUT_LOCK;
        G.Status_flg &= ~STAT_EVENT;
        G.Stop_flg &= ~STOP_PAD;
        pEm->Type |= TYPE_SCE;
        PL->Be_flg &= ~(BE_NO_DRAW | BE_NO_SHADOW);
        Mot_play_sp(pEm, 8, 0, 0);
      }
      break;
    case 4:
      break;
  }
}

static void Em23_died(ENEMY_WORK *pEm) {
  switch (pEm->Routine_2) {
    case 0:
      Em_dead_flg_on(pEm);
      G.Status_flg |= STAT_EVENT;
      G.Stop_flg |= STOP_PAD;
      G.Status_flg |= STAT_CUT_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      EM23_FP(pEm)->Attribute |= EM23_ATTR_NO_STUMBLE;
      pEm->Routine_3 = 0;
      pEm->Neck_flg |= NECK_LOOK_POINT;
      pEm->Neck_point_x = -9248;
      pEm->Neck_point_y = -1800;
      pEm->Neck_point_z = 970;
      pEm->Routine_2++;
    case 1:
      if (G.Status_flg & STAT_PL_BUSY) {
        break;
      }
      if (EM23_FP(pEm)->Turn_flg) {
        pEm->Pos_x = -20125;
        pEm->Pos_z = -904;
        pEm->Cdir_y = 0x1000;
      }
      PL->Be_flg |= BE_NO_DRAW | BE_NO_SHADOW;
      if ((G.Status_flg & STAT_SCENARIO_B) && Flg_ck(G.Zapping_flg, 16)) {
        Cut_change(14);
      } else {
        Cut_change(7);
      }
      Main.Bg_chg_flg = 1;
      pEm->Routine_2++;
    case 2:
      if (!pEm->Routine_3) {
        pEm->Routine_3 = Approach_one(&pEm->Pos_z, 0, 20);
      }
      if (Mot_play_sp(pEm, 8, 0, 0)) {
        pEm->Type |= TYPE_SCE;
        Cut_change(8);
        Main.Bg_chg_flg = 1;
        G.Status_flg &= ~STAT_CUT_LOCK;
        G.Status_flg &= ~STAT_EVENT;
        G.Stop_flg &= ~STOP_PAD;
        PL->Be_flg &= ~(BE_NO_DRAW | BE_NO_SHADOW);
        SET_ROUTINE(pEm, 1, 6, 0, 0);
        pEm->Atd[3].Ofs_x = -2000;
        pEm->Atd[3].Ofs_y = 0;
        pEm->Atd[3].Ofs_z = 7000;
        pEm->Atd[3].At_w = pEm->Atd[3].W = 7150;
        pEm->Atd[3].At_h = 2000;
        pEm->Atd[3].At_d = pEm->Atd[3].D = 7150;
        pEm->Atd[1].Ofs_x = -150;
        pEm->Atd[1].Ofs_y = 0;
        pEm->Atd[1].Ofs_z = 4800;
        pEm->Atd[1].At_w = pEm->Atd[1].W = 5500;
        pEm->Atd[1].At_h = 2000;
        pEm->Atd[1].At_d = pEm->Atd[1].D = 5500;
      }
      break;
  }
}

static void Em23_dm(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      if (EM23_FP(pEm)->Roar_cnt == 0) {
        Snd_se_enem(0, pEm);
      }
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Dm_eff(pEm);
      pEm->Routine_2++;
    case 1:
      if (Mot_play_sp(pEm, 10, 3, 0)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      break;
  }
}

static void Em23_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 != 0xff) {
    pEm->Routine_1 = 0xff;
    pEm->Damage_no = 0;
  }
  (*Em23_die[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em23_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Em123_Pldm(ENEMY_WORK *pEm, ulong *pKan, ulong *pSeq) {
  (*Em23_pldm_tbl[pEm->Routine_1])(pEm, pKan, pSeq);
}

static void Em23_Pl_die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      Rumble_ramp(10, 40, 150, 11);
      Rumble_pulse(3, 22);
      Rumble_pulse(3, 26);
      Rumble_ramp(65, 240, 120, 21);
      Rumble_ramp(10, 245, 70, 86);
      Rumble_ramp(5, 70, 140, 106);
      Rumble_pulse(3, 110);
      Rumble_ramp(20, 255, 120, 108);
      Rumble_ramp(20, 190, 100, 128);
      Rumble_ramp(145, 160, 30, 148);
      pEm->Timer0 = 0;
      G.Stop_flg |= STOP_PAD;
      pEm->Routine_2++;
    case 1:
      pEm->Move_cnt = 0;
      SET_MOTION(pEm, 2, 0, 3, 0);
      (uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, JOINT_BLEND(4));
      if (pEm->Timer0) {
        SET_MOTION(pEm, 1, 0, 0, 0);
        pEm->Routine_2++;
      }
      break;
    case 2:
      Null_pos_set(pEm, Kan, Seq, 0);
      if (pEm->Move_cnt == 3) {
        Snd_se_stad(0x4020001, &pEm->Pos_x);
      }
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(1));
      break;
    case 3:
      PL->Damage_cnt = DAMAGE_LOCK;
      break;
  }
}

static void Em23_Pl_stumble(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pWani;
  short Dir;

  pWani = pEm->pEnemy_ptr;
  switch (pEm->Routine_2) {
    case 0:
      Snd_se_stad(0x4030001, &pEm->Pos_x);
      Rumble_ramp(53, 240, 40, 0);
      SET_MOTION(pEm, 0, 3, 0, 0);
      G.System_flg |= SYS_PL_DEAD;
      pEm->Routine_3 = 0;
      pEm->Routine_2++;
    case 1:
      if (pEm->Routine_3 < 3) {
        Pl_stumble_blood(pEm->Routine_3);
        pEm->Routine_3++;
      }
      Dir = Direction_ck(pWani->Pos_x, pWani->Pos_z, pEm->Pos_x, pEm->Pos_z);
      Goto01(pEm, Dir, 128);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 2:
      break;
  }
}

static void Em2a_pl_dm_f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Tmp;

  switch (pEm->Routine_2) {
    case 0:
      Snd_se_stad(0x4010001, &pEm->Pos_x);
      SET_MOTION(pEm, 18, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_x = -800;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
    case 1:
      if (pEm->Hokan_flg == 0) {
        pEm->Routine_2 = 2;
      }
      Add_speedXZ(pEm, 0);
      (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(4));
      pEm->Spd_x += 150;
      break;
    case 2:
      SET_MOTION(pEm, 19, 0, 3, 0);
      pEm->Routine_2 = 3;
    case 3:
      Add_speedXZ(pEm, 0);
      Tmp = Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(4));
      Tmp += Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(4));
      pEm->Routine_2 += Tmp;
      pEm->Spd_x += 15;
      if (pEm->Spd_x > 0) {
        pEm->Spd_x = 0;
      }
      break;
    case 4:
      SET_ROUTINE(pEm, 1, 0, 0, 0);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
      break;
  }
}

static void Em2a_pl_dm_b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong Tmp;

  switch (pEm->Routine_2) {
    case 0:
      Snd_se_stad(0x4020001, &pEm->Pos_x);
      SET_MOTION(pEm, 20, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_x = 800;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_FORWARD;
    case 1:
      Add_speedXZ(pEm, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr,
                                          JOINT_BLEND(4));
      if (pEm->Hokan_flg) {
        pEm->Spd_x -= 120;
      } else {
        pEm->Spd_x -= 120;
      }
      if (pEm->Spd_x < 0) {
        pEm->Spd_x = 0;
      }
      break;
    case 2:
    case 4:
      SET_MOTION(pEm, 17, 0, 3, 0);
      pEm->Routine_2 = 5;
      pEm->Damage_cnt = 0;
    case 5:
      Tmp = Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(4));
      Tmp += Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, JOINT_BLEND(4));
      if (Tmp) {
        pEm->Routine_2 = 6;
        SET_MOTION(pEm, 6, 0, 3, 0);
      }
      break;
    case 3:
      break;
    case 6:
      if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10000 | JOINT_BLEND(4))) {
        SET_ROUTINE(pEm, 1, 0, 0, 0);
        pEm->Damage_cnt = 0;
        pEm->Neck_flg &= ~NECK_FORWARD;
      }
      break;
  }
}

static void (*Em23_routine_0[8])() = {
  Em23_Init, Em23_Move, Em23_Damage, Em23_Die, 0, 0, 0, Em23_Dead,
};
static void (*Em23_mv_br[8])() = {
  Em23_ent_br, Em23_walk_br, Em23_walk_br, Em23_turn_br, Em23_Chit_br, Em23_haziki_br, Em23_taiki_br, Em23_last_br,
};
static void (*Em23_mv[8])() = {
  Em23_ent, Em23_walk, Em23_run, Em23_turn, Em23_Chit, Em23_haziki, Em23_taiki, Em23_last,
};
static void (*Em23_damage[5])() = {
  Em23_dm_no, Em23_explosion, Em23_dm_escape, Em23_died, Em23_dm,
};
static void (*Em23_die[1])() = {
  0,
};
static void (*Em23_pldm_tbl[4])() = {
  Em23_Pl_die, Em23_Pl_stumble, Em2a_pl_dm_f, Em2a_pl_dm_b,
};

static void Gas_explosion() {
  OBJ_MODEL_WORK *pOm = &G.Ob_model[1];
  SVECTOR Svec[6] = {
    {0, -2800, 0}, {300, -2100, 0}, {0, -700, 0}, {0, 0, 300}, {0, -1400, -200}, {-500, -400, 200},
  };

  Esp_call(ESP_BIT(ESP_SMOKE, 0xf, 0x2000), 0, &pOm->Workm, &Svec[0]);
  Esp_call(ESP_BIT(ESP_SMOKE, 0xf, 0x3000), 0, &pOm->Workm, &Svec[1]);
  Esp_call(ESP_BIT(ESP_SMOKE, 0xf, 0x3000), 0, &pOm->Workm, &Svec[2]);
  Esp_call(ESP_BIT(ESP_SMOKE, 0xf, 0x2000), 0, &pOm->Workm, &Svec[3]);
  Esp_call(ESP_BIT(ESP_SMOKE, 0xf, 0x2000), 0, &pOm->Workm, &Svec[4]);
  Esp_call(ESP_BIT(ESP_SMOKE, 0xf, 0x3000), 0, &pOm->Workm, &Svec[5]);
}

static void Pl_stumble_blood(ulong No) {
  DM_ESP Tbl[9] = {
    {0, 0, 0, 0x850, 4},  {0, 0, 0, 0x780, 7},          {0, 200, 0, 0x536, 9},
    {0, 200, 0, 0x536, 3}, {0, 300, 0, 0x72a, 2},       {0, 200, 0, 0xfc2, 5},
    {-300, -500, 200, 0x9e6, 1}, {0, 0, 200, 0xe32, 9}, {-200, 600, 400, 0x5fe, 2},
  };
  PARTS_W *pParts;

  pParts = PL->pSin_parts_ptr + Tbl[No * 3].Parts;
  Esp_call(ESP_BIT(ESP_BLOOD, 0x1, 0x1800), (short)Tbl[No * 3].Dir_y, &pParts[0].Workm, (SVECTOR *)&Tbl[No * 3]);
  Esp_call(ESP_BIT(ESP_BLOOD, 0x2, 0x1000), (short)Tbl[No * 3].Dir_y, &pParts[1].Workm, (SVECTOR *)&Tbl[No * 3 + 1]);
  Esp_call(ESP_BIT(ESP_BLOOD, 0x1, 0x1800), (short)Tbl[No * 3].Dir_y, &pParts[2].Workm, (SVECTOR *)&Tbl[No * 3 + 2]);
  Esp_call(ESP_BIT(ESP_BLOOD, 0x2, 0x2000), Tbl[No * 3].Dir_y + 0x400, &pParts[0].Workm, (SVECTOR *)&Tbl[No * 3]);
  Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x1800), Tbl[No * 3].Dir_y + 0x400, &pParts[1].Workm, (SVECTOR *)&Tbl[No * 3 + 1]);
  Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x1000), Tbl[No * 3].Dir_y + 0x400, &pParts[2].Workm, (SVECTOR *)&Tbl[No * 3 + 2]);
}

static void Em23_add_dm(ulong Att) {
  long Pl_life;

  Rumble_pulse(3, 0);
  Rumble_ramp(14, 210, 40, 2);
  Pl_life = Pl_life_down(Att, 0);
  if (Pl_life & 1) {
    PL->Routine_2 = 4;
  }
  if (Pl_life & 2) {
    SET_ROUTINE(PL, 3, 0, 0, 0);
  }
}

static long Dm_eff(ENEMY_WORK *pEm) {
  EM23_FP(pEm)->Dm_eff_rtn = 0;
  switch (EM23_FP(pEm)->Dm_rtn_type) {
    case 2:
    case 3:
      Dm_eff_blood(pEm, 1, 0, 6, 0x2800, 0);
      break;
    case 4:
      Dm_eff_3handgun(pEm);
      break;
    case 5:
    case 6:
      Dm_eff_blood(pEm, 1, 0, 6, 0x2800, 0);
      break;
    case 7:
      Dm_eff_shotgun(pEm, 4);
      break;
    case 8:
      Dm_eff_shotgun(pEm, 6);
      break;
    case 9:
    case 10:
      Dm_eff_Frame(pEm, 5, 4);
      Color_chg(pEm, 23, 96, 96, 96);
      break;
    case 11:
      Color_chg(pEm, 23, 96, 96, 96);
      Dm_eff_Frame(pEm, 4, 9);
      break;
    case 13:
      Dm_eff_blood(pEm, 1, 0, 6, 0x2800, 0);
      break;
    case 14:
      Color_chg(pEm, 23, 96, 96, 96);
      Dm_eff_spark(pEm);
      break;
    case 15:
      Dm_eff_blood(pEm, 1, 0, 6, 0x2800, 0);
      break;
    case 16:
      Dm_eff_Frame(pEm, 5, 4);
      Color_chg(pEm, 23, 96, 96, 96);
      break;
    case 17:
      Dm_eff_Frame(pEm, 5, 4);
      Color_chg(pEm, 23, 96, 96, 96);
      break;
    case 18:
      Dm_eff_blood(pEm, 4, 0, 6, 0x2800, 0);
      break;
    case 19:
      Dm_eff_Frame(pEm, 5, 4);
      Color_chg(pEm, 23, 96, 96, 96);
      break;
    case 1:
      break;
  }
  return 0;
}

static DM_ESP Blood_tbl[24] = {
  {2300, -300, 400, -2500, 7}, {1900, -500, 400, -2500, 7}, {1200, -600, 800, -2500, 7},
  {500, -200, 1200, -2500, 7}, {1600, -600, 100, -2500, 7}, {1800, -400, -300, -2500, 7},
  {2600, 0, -300, -2500, 7},   {800, -400, -900, -2500, 7}, {1700, 500, -900, -2500, 6},
  {200, 100, 500, -2500, 4},   {600, 300, 0, -2500, 10},    {700, 0, 1300, -2500, 6},
  {1000, 700, 800, -2500, 6},  {2000, 900, -100, -2500, 6}, {2000, 200, 0, -2500, 6},
  {3800, 500, 0, -2500, 6},    {3200, 300, 500, -2500, 6},  {3300, 300, 200, -2500, 6},
  {3100, 300, -300, -2500, 6}, {900, 500, -1000, -2500, 5}, {600, 1200, 800, -2500, 3},
  {-400, 800, 200, -2500, 8},  {700, -400, 1200, -2500, 5}, {1300, 0, 1300, -2500, 6},
};
static DM_ESP2 Spark_tbl[21] = {
  {3100, -800, 0, 0, 0, 0},     {0, 0, 0, 0, 0, 2}, {2500, -100, -200, 0, 7, 0}, {0, 0, 0, 0, 0, 2},
  {2000, -100, -1400, 0, 0, 0}, {0, 0, 0, 0, 0, 2}, {0, 0, 0, 0, 0, 2},          {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},           {900, 600, 800, 0, 5, 0}, {0, 0, 0, 0, 0, 2},    {-300, 600, 200, 0, 8, 0},
  {0, 0, 0, 0, 0, 2},           {400, 0, 0, 0, 3, 0}, {0, 0, 0, 0, 0, 2},        {1000, -1000, 1000, 0, 0, 0},
  {0, 0, 0, 0, 0, 2},           {0, 0, 0, 0, 0, 2}, {0, 0, 0, 0, 0, 2},          {0, 0, 0, 0, 0, 2},
  {1700, -900, 600, 0, 0, 0},
};

static long Dm_eff_blood(ENEMY_WORK *pEm, ulong No, ulong Id, ulong Type, ulong Zoom, ulong Flg) {
  DM_ESP *pEsp;

  while (No--) {
    if (Flg) {
      pEsp = &Blood_tbl[Rnd() % 24];
    } else {
      pEsp = &Blood_tbl[Rnd() & 7];
    }
    Set_esp_w(pEm, Id, Type, Zoom, pEsp->Dir_y + (char)Rnd() * 16, pEsp->Parts, (SVECTOR *)pEsp);
  }
  return 0;
}

static void Dm_eff_3handgun(ENEMY_WORK *pEm) {
  DM_ESP *pEsp;
  SVECTOR Svec;

  if (EM23_FP(pEm)->Rensha_cnt == 0) {
    Tbl_no = Rnd() & 7;
  }
  EM23_FP(pEm)->Rensha_cnt = 4;
  pEsp = &Blood_tbl[Tbl_no];
  Svec.vx = pEsp->X + ((Rnd() & 0xff) * 2 - 127);
  Svec.vy = pEsp->Y + ((Rnd() & 0xff) * 2 - 127);
  Svec.vz = pEsp->Z + ((Rnd() & 0xff) * 2 - 127);
  Set_esp_w(pEm, 0, 6, 0x2800, pEsp->Dir_y, pEsp->Parts, &Svec);
}

static void Bite_blood(ENEMY_WORK *pEm) {
  ENEMY_WORK *pPl = PL;
  SVECTOR Svec;
  PARTS_W *pParts = pEm->pSin_parts_ptr;
  short Dir;

  switch (EM23_FP(pEm)->Dm_eff_rtn) {
    case 0:
      EM23_FP(pEm)->Dm_eff_func = Bite_blood;
      EM23_FP(pEm)->Dm_eff_rtn++;
      break;
    case 1:
    case 2:
    case 3:
      Dir = Direction_ck(pPl->Pos_x, pPl->Pos_z, pEm->Pos_x, pEm->Pos_z);
      Svec.vx = PL->Pos_x + (char)Rnd();
      Svec.vy = PL->Pos_y - 800 + (char)Rnd();
      Svec.vz = PL->Pos_z + (char)Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, 0x1, 0x2000), Dir + (char)Rnd() * 16, &GsIDMATRIX, &Svec);
      if (EM23_FP(pEm)->Dm_eff_rtn == 3) {
        EM23_FP(pEm)->Dm_eff_func = 0;
      }
      EM23_FP(pEm)->Dm_eff_rtn++;
      break;
    default:
      break;
  }
}

static void Explosion_blood(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  SVECTOR Svec;

  pParts = pEm->pSin_parts_ptr;
  switch (EM23_FP(pEm)->Dm_eff_rtn) {
    case 0:
      EM23_FP(pEm)->Dm_eff_func = Explosion_blood;
      EM23_FP(pEm)->Dm_eff_rtn++;
      break;
    case 1:
      Svec.vx = (char)Rnd() * 2 + 300;
      Svec.vy = (char)Rnd() * 2;
      Svec.vz = (char)Rnd() * 4 + 200;
      Esp_call(ESP_BIT(ESP_BLOOD2, 0x3, 0x2000), 0, &pParts[6].Workm, &Svec);
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
      Svec.vx = (char)Rnd() * 4 + 300;
      Svec.vy = (char)Rnd() * 2;
      Svec.vz = (char)Rnd() * 2 + 200;
      if (Blood_clut) {
        Esp_call(ESP_BIT(ESP_BLOOD, 0x10, 0x4000), (char)Rnd() * 16, &pParts[7].Workm, &Svec);
        Svec.vx = (char)Rnd() * 4 + 300;
        Svec.vy = (char)Rnd() * 2;
        Svec.vz = (char)Rnd() * 2 + 200;
        Esp_call(ESP_BIT(ESP_BLOOD, 0xd, 0x4000), (char)Rnd() * 16, &pParts[7].Workm, &Svec);
      } else {
        Esp_call(ESP_BIT(ESP_BLOOD, 0x6, 0x4000), (char)Rnd() * 16, &pParts[7].Workm, &Svec);
        Svec.vx = (char)Rnd() * 4 + 300;
        Svec.vy = (char)Rnd() * 2;
        Svec.vz = (char)Rnd() * 2 + 200;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x3, 0x4000), (char)Rnd() * 16, &pParts[7].Workm, &Svec);
      }
      Svec.vx = (char)Rnd() * 2 + 300;
      Svec.vy = (char)Rnd() * 2;
      Svec.vz = (char)Rnd() * 4 + 200;
      Esp_call(ESP_BIT(ESP_GORE, 0x2, 0x4000), (char)Rnd() * 16, &pParts[6].Workm, &Svec);
      Esp_call(ESP_BIT(ESP_GORE, 0x2, 0x4000), (char)Rnd() * 16, &pParts[6].Workm, &Svec);
    default:
      if (EM23_FP(pEm)->Dm_eff_rtn == 64) {
        EM23_FP(pEm)->Dm_eff_func = 0;
      }
      EM23_FP(pEm)->Dm_eff_rtn++;
  }
}

static void Dm_eff_Frame(ENEMY_WORK *pEm, ulong Id, ulong Type) {
  PARTS_W *pParts;
  SVECTOR Svec;

  pParts = pEm->pSin_parts_ptr;
  Svec.vx = (char)Rnd() * 2;
  Svec.vy = -400;
  Svec.vz = 0;
  Esp_call(ESP_BIT(Id, Type, 0x2000), (char)Rnd() * 16, &pParts[7].Workm, &Svec);
  Svec.vx = (char)Rnd() * 2 + 300;
  Svec.vy = -300;
  Svec.vz = 900;
  Esp_call(ESP_BIT(Id, Type, 0x2000), (char)Rnd() * 16, &pParts[7].Workm, &Svec);
  Svec.vx = (char)Rnd() * 2 - 600;
  Svec.vy = -200;
  Svec.vz = -1000;
  Esp_call(ESP_BIT(Id, Type, 0x2000), (char)Rnd() * 16, &pParts[7].Workm, &Svec);
  Svec.vx = (char)Rnd() * 2 - 400;
  Svec.vy = -400;
  Svec.vz = 200;
  Esp_call(ESP_BIT(Id, Type, 0x2800), (char)Rnd() * 16, &pParts[7].Workm, &Svec);
}

static void Dm_eff_shotgun(ENEMY_WORK *pEm, ulong Num) {
  switch (EM23_FP(pEm)->Dm_eff_rtn) {
    case 0:
      EM23_FP(pEm)->Dm_eff_func = Dm_eff_shotgun;
      EM23_FP(pEm)->Dm_eff_rtn++;
      Limit = Num;
      break;
    default:
      Dm_eff_blood(pEm, 1, 0, 6, 0x3000, 1);
      Dm_eff_blood(pEm, 1, 0, 6, 0x3000, 1);
      if (EM23_FP(pEm)->Dm_eff_rtn == Limit) {
        EM23_FP(pEm)->Dm_eff_func = 0;
      }
      EM23_FP(pEm)->Dm_eff_rtn++;
      break;
  }
}

static void Em_explosion_set(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  pP_ptr->Be_flg |= PARTS_BURST;
  BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y + 0x800;
  BOMB_FP(pP_ptr)->Cnt0 = 0x8000;
  BOMB_FP(pP_ptr)->V0_z = 0;
  BOMB_FP(pP_ptr)->V0_y = -10;
  BOMB_FP(pP_ptr)->G = 0;
  BOMB_FP(pP_ptr)->Gxz = 0;
  pP_ptr->Poly_rgb = 0x202038;
}

static void Dm_eff_spark(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  MATRIX *pMat;
  ulong Next;

  pParts = pEm->pSin_parts_ptr;
  switch (EM23_FP(pEm)->Dm_eff_rtn) {
    case 0:
      pEsp2 = Spark_tbl;
      Spark_cnt = 0;
      EM23_FP(pEm)->Dm_eff_func = Dm_eff_spark;
      EM23_FP(pEm)->Dm_eff_rtn++;
      break;
    default:
      do {
        if (!(pEsp2->Next_flg & 2)) {
          pMat = &pParts[pEsp2->Parts].Workm;
          Esp_call(ESP_BIT(ESP_SPARK, 0x0, (Rnd() << 1) + 0x1800), 0, pMat, (SVECTOR *)pEsp2);
        }
        if (pEsp2->Next_flg & 1) {
          Next = 1;
        } else {
          Next = 0;
        }
        pEsp2++;
        Spark_cnt++;
        if (Spark_cnt >= 21) {
          pEsp2 = Spark_tbl;
          Spark_cnt = 0;
        }
      } while (Next);
      if (EM23_FP(pEm)->Dm_eff_rtn == 24) {
        EM23_FP(pEm)->Dm_eff_func = 0;
      }
      EM23_FP(pEm)->Dm_eff_rtn++;
      break;
  }
}

static void Color_chg(ENEMY_WORK *pEm, ulong Num, ulong r, ulong g, ulong b) {
  PARTS_W *pParts;
  ulong i;

  pParts = pEm->pSin_parts_ptr;
  for (i = 0; i < Num; i++) {
    pParts[i].Poly_rgb = (pParts[i].Poly_rgb & 0xff000000) | (b << 16 | g << 8 | r);
  }
}

static void Set_esp_w(ENEMY_WORK *pEm, ulong Id, ulong Type, ulong Zoom, ulong Cdir_y, ulong Parts_no, SVECTOR *pSvec) {
  PARTS_W *pParts;
  SVECTOR Svec;

  pParts = pEm->pSin_parts_ptr;
  ApplyMatrixSV(&pParts[Parts_no].Workm, pSvec, &Svec);
  Svec.vx += pParts[Parts_no].Workm.t[0];
  Svec.vy += pParts[Parts_no].Workm.t[1];
  Svec.vz += pParts[Parts_no].Workm.t[2];
  if (Blood_clut && !Id) {
    Esp_call(ESP_BIT(Id, Type | 0x10, Zoom), Cdir_y, &GsIDMATRIX, &Svec);
  } else {
    Esp_call(ESP_BIT(Id, Type, Zoom), Cdir_y, &GsIDMATRIX, &Svec);
  }
}
