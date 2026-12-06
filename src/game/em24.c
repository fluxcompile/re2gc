#include "em24.h"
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
#include "sub.h"

#pragma pool_data off

static long Em22_tongue_move(ENEMY_WORK *pEm);
static void Shadow_move(ENEMY_WORK *pEm);
static void Blood_move(ENEMY_WORK *pEm, WEP_BLOOD *pWb, ulong Front_flg);
static void Dm_eff_spark(ENEMY_WORK *pEm);
static void Color_chg(ENEMY_WORK *pEm, ulong Num, ulong r, ulong g, ulong b);
static void Em22_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv13(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv14(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv17(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Dm_eff_leap_hit(ENEMY_WORK *pEm);
static void Em22_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_damage_ck(ENEMY_WORK *pEm);
static void Em22_dm_no(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_dm_s(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_dm_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_dm_lf(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_dm_lb(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_dm_flame(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_dm_air(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_die_f(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_die_b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em22_die_air(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em124_Pldm(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Set_esp_s(ENEMY_WORK *pEm, ulong Id, ulong Type, ulong No, long Dir_y, ulong Parts, SVECTOR *pSv);
static long Get_dir_pl(ENEMY_WORK *pEm);

static void (*Em22_routine_0[4])();
static void (*Em22_mv[24])();
static void (*Em22_dm[7])();
static void (*Em22_die[6])();
static void (*Em22_pldm_tbl[2])();

static DM_ESP2 *pEsp2;
static char Spark_cnt;
static ulong Tongue_flg;
static SVECTOR Em22_add_dir;

static ushort Em24_life_easy_us[16] = {130, 90, 96, 116, 125, 102, 114, 125, 116, 114, 96, 125, 102, 125, 130, 90};

static ushort Em24_life_us[16] = {80, 80, 85, 85, 90, 84, 77, 105, 95, 90, 97, 112, 104, 116, 105, 115};

static ushort Em24_life_easy[16] = {140, 100, 106, 126, 135, 112, 124, 126, 126, 124, 106, 126, 112, 135, 140, 100};

static ushort Em24_life[16] = {90, 90, 95, 95, 100, 94, 87, 115, 105, 100, 107, 122, 114, 126, 115, 125};

static uchar Normal_type_set[4] = {EM22_MV_IDLE, EM22_MV_CEILING_CUE, EM22_MV_CEILING, EM22_MV_CEILING_CUE};

static long Em22_tongue_move(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[22];
  switch (EM22_FP(pEm)->Tongue_Rno) {
    case 0:
      break;
    case 1:
      EM22_FP(pEm)->Sa_step = 0;
      EM22_FP(pEm)->Tongue_Rno++;
    case 2:
      if (++EM22_FP(pEm)->Sa_step == 17) {
        EM22_FP(pEm)->Tongue_Rno++;
      }
      break;
    case 3:
      pP_ptr->Be_flg = PARTS_ON;
      SA_HEAD_OF(pP_ptr)->Ent[0].Rate += 0x800;
      Sa_parts_allmv(pEm, pP_ptr);
      if (SA_HEAD_OF(pP_ptr)->Ent[0].Rate >= 0x1000) {
        EM22_FP(pEm)->Tongue_Rno++;
      }
      break;
    case 4:
      SA_HEAD_OF(pP_ptr)->Ent[1].Rate += 0x400;
      Sa_parts_allmv(pEm, pP_ptr);
      if (SA_HEAD_OF(pP_ptr)->Ent[1].Rate >= 0x1000) {
        EM22_FP(pEm)->Tongue_Rno++;
        EM22_FP(pEm)->Sa_step = 4;
      }
      break;
    case 5:
      *(short *)&((ulong *)SA_HEAD_OF(pP_ptr))[EM22_FP(pEm)->Sa_step + 1] += 0x1000;
      Sa_parts_allmv(pEm, pP_ptr);
      if (*(short *)((uchar *)SA_HEAD_OF(pP_ptr) + EM22_FP(pEm)->Sa_step * 4 + 4) >= 0x1000 &&
          (EM22_FP(pEm)->Sa_step++, EM22_FP(pEm)->Sa_step == 11)) {
        EM22_FP(pEm)->Tongue_Rno++;
        SA_HEAD_OF(pP_ptr)->Ent[0].Rate = 0;
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate = 0;
        SA_HEAD_OF(pP_ptr)->Ent[2].Rate = 0;
        SA_HEAD_OF(pP_ptr)->Ent[3].Rate = 0;
        SA_HEAD_OF(pP_ptr)->Ent[4].Rate = 0;
        SA_HEAD_OF(pP_ptr)->Ent[5].Rate = 0;
        SA_HEAD_OF(pP_ptr)->Ent[6].Rate = 0;
        SA_HEAD_OF(pP_ptr)->Ent[7].Rate = 0;
      }
      break;
    case 6:
      SA_HEAD_OF(pP_ptr)->Ent[8].Rate -= 0x1000;
      Sa_parts_allmv(pEm, pP_ptr);
      if (SA_HEAD_OF(pP_ptr)->Ent[8].Rate <= 0) {
        EM22_FP(pEm)->Tongue_Rno = 0;
        Tongue_flg = 0;
        pP_ptr->Be_flg = 0;
      }
      break;
  }
  return 0;
}

static void Shadow_move(ENEMY_WORK *pEm) {
  KAGE_WORK *pKage = pEm->pKage_work;
  long H;
  PARTS_W *pP_ptr = pEm->pSin_parts_ptr;
  SVECTOR Sv = {0, 0, 0, 0};

  switch (EM22_FP(pEm)->Kage_Rno) {
    case 0:
      H = 9000 - (pEm->Ground - pP_ptr->Workm.t[1]);
      if (H < 0) {
        H = 0;
      }
      pKage->Half_x = EM22_FP(pEm)->Kage_x * H / 9000;
      pKage->Half_z = EM22_FP(pEm)->Kage_z * H / 9000;
      break;
    case 1:
      pKage->pPos = (VECTOR *)pP_ptr[2].Workm.t;
      pEm->Be_flg |= (BE_NO_SCA | BE_NO_OBA);
      pEm->Timer1 = 0;
      EM22_FP(pEm)->Kage_Rno++;
    case 2:
      if (pEm->Timer1 < 0x70) {
        pEm->Timer1++;
        if (pEm->Timer1 < 16) {
          if (Blood_clut) {
            *(ulong *)&pKage->Prim[0].r0 += Swap32(0x40004);
            *(ulong *)&pKage->Prim[1].r0 += Swap32(0x40004);
            *(ulong *)&pKage->Prim[0].r0 -= Swap32(0x700);
            *(ulong *)&pKage->Prim[1].r0 -= Swap32(0x700);
          } else {
            *(ulong *)&pKage->Prim[0].r0 += Swap32(0x40400);
            *(ulong *)&pKage->Prim[1].r0 += Swap32(0x40400);
            *(ulong *)&pKage->Prim[0].r0 -= Swap32(0x7);
            *(ulong *)&pKage->Prim[1].r0 -= Swap32(0x7);
          }
        }
        pKage->Half_x += 4;
        pKage->Half_z += 4;
      }
      break;
  }
  if (pEm->Life > 0 && !(Rnd() & 0x1f)) {
    Esp_call(ESP_BIT(ESP_BLOOD, 0x15, 0x800), 0, &pP_ptr[9].Workm, &Sv);
  }
}

static BLOOD_DATA Blood_point_tbl[24] = {
  {-300, 0, 0, 7},
  {0, -200, 0, 4},
  {0, 200, 200, 6},
  {0, -300, 0, 8},
  {-300, 0, 0, 10},
  {300, 100, 0, 11},
  {0, 200, 200, 6},
  {0, -300, 0, 13},
  {300, -100, 0, 5},
  {-200, -600, 0, 6},
  {300, 400, 0, 12},
  {0, 0, -100, 13},
  {0, 0, -400, 0},
  {-400, 0, -300, 0},
  {-300, 0, 200, 2},
  {-300, 0, -200, 2},
  {-500, -300, 200, 2},
  {-200, -600, -400, 2},
  {-200, 600, -200, 14},
  {0, 600, 200, 18},
  {0, 0, 0, 16},
  {0, 0, 0, 20},
  {-400, 200, 0, 18},
  {-100, 400, -200, 18},
};

static void Blood_move(ENEMY_WORK *pEm, WEP_BLOOD *pWb, ulong Front_flg) {
  uchar Bp_no;
  PARTS_W *pParts;
  BLOOD_DATA *pBd;
  ulong No;
  ulong Range;
  ulong Ofs;

  pParts = pEm->pSin_parts_ptr;
  No = pWb->Num;
  Range = pWb->Range;
  if (Front_flg) {
    Ofs = pWb->Ofs_b;
  } else {
    Ofs = pWb->Ofs_f;
  }
  while (No) {
    Bp_no = Rnd() & (Range - 1);
    pBd = &Blood_point_tbl[Ofs + Bp_no];
    if (Blood_clut && !pWb->Id) {
      Esp_call(ESP_BIT(pWb->Id, pWb->Type | 0x10, pWb->Zoom), 0, &pParts[pBd->Parts_no].Workm, (SVECTOR *)pBd);
    } else {
      Esp_call(ESP_BIT(pWb->Id, pWb->Type, pWb->Zoom), 0, &pParts[pBd->Parts_no].Workm, (SVECTOR *)pBd);
    }
    No--;
  }
  EM22_FP(pEm)->Dm_eff_rtn = 0;
  switch (EM22_FP(pEm)->Wep_no) {
    case 1:
      break;
    case 10:
      Color_chg(pEm, 22, 72, 72, 72);
      break;
    case 11:
      if ((uchar)pParts->Poly_rgb == 72) {
        break;
      }
      Color_chg(pEm, 22, 88, 88, 88);
      break;
    case 14:
      Dm_eff_spark(pEm);
      Color_chg(pEm, 22, 72, 72, 72);
      break;
    case 16:
      Color_chg(pEm, 22, 72, 72, 72);
      break;
    case 17:
      Color_chg(pEm, 22, 72, 72, 72);
      break;
    case 19:
      Color_chg(pEm, 22, 72, 72, 72);
      break;
  }
}

static DM_ESP2 Spark_tbl[16] = {
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {0, 100, 100, 0, 6, 0},
  {0, 0, 0, 0, 0, 2},
  {-100, 0, -100, 0, 15, 0},
  {0, 0, 0, 0, 0, 2},
  {-200, 0, 200, 0, 1, 0},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {-300, -600, -200, 0, 2, 0},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 0, 2},
  {0, 0, 0, 0, 20, 0},
};

static void Dm_eff_spark(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  MATRIX *pMat;
  ulong Next;

  pParts = pEm->pSin_parts_ptr;
  switch (EM22_FP(pEm)->Dm_eff_rtn) {
  case 0:
    pEsp2 = Spark_tbl;
    Spark_cnt = 0;
    EM22_FP(pEm)->Dm_eff_func = Dm_eff_spark;
    EM22_FP(pEm)->Dm_eff_rtn++;
    break;
  default:
    do {
      if (!(pEsp2->Next_flg & 2)) {
        pMat = &pParts[pEsp2->Parts].Workm;
        Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 2 + 0x1000), 0, pMat, (SVECTOR *)pEsp2);
      }
      if (pEsp2->Next_flg & 1) {
        Next = 1;
      } else {
        Next = 0;
      }
      pEsp2++;
      Spark_cnt++;
      if (Spark_cnt >= 16) {
        pEsp2 = Spark_tbl;
        Spark_cnt = 0;
      }
    } while (Next);
    if (EM22_FP(pEm)->Dm_eff_rtn == 16) {
      EM22_FP(pEm)->Dm_eff_func = 0;
    }
    EM22_FP(pEm)->Dm_eff_rtn++;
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

static inline ENEMY_WORK *Em22_search_lv0(ENEMY_WORK *pEm) {
  if (PL->Life < 0) {
    return 0;
  }
  if (pEm->Routine_0 == RT_DEAD) {
    EM22_FP(pEm)->Sence_lv = 0;
    return 0;
  }
  {
    {
      if (EM22_FP(pEm)->Attribute & EM22_ATTR_JUST_HIT) {
        return PL;
      }
      if (pEm->At_em_no < 2) {
        EM22_FP(pEm)->Sence_lv = 1;
        return G.pEnemy[pEm->At_em_no];
      }
      switch (Branch(pEm->L_pl, 3000, 9000, 9100)) {
        case 0:
          if (G.Room_player_flg & (ROOM_PL_AIM_GUN | ROOM_PL_WALK) ||
              G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_SHOT)) {
            EM22_FP(pEm)->Sence_lv = 1;
            return PL;
          }
          break;
        case 1:
          if (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_SHOT)) {
            EM22_FP(pEm)->Sence_lv = 1;
            return PL;
          }
          break;
        case 2:
        case 3:
          if (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_SHOT)) {
            EM22_FP(pEm)->Sence_lv = 1;
            return PL;
          }
          break;
      }
    }
  }
  return 0;
}

static inline ENEMY_WORK *Em22_search_lv1(ENEMY_WORK *pEm) {
  if (PL->Life < 0) {
    return 0;
  }
  if (pEm->Routine_0 == RT_DEAD) {
    EM22_FP(pEm)->Sence_lv = 0;
    return 0;
  }
  {
    {
      if (EM22_FP(pEm)->Attribute & EM22_ATTR_JUST_HIT) {
        EM22_FP(pEm)->Sence_lv = 1;
        return PL;
      }
      if (pEm->At_em_no < 2) {
        EM22_FP(pEm)->Sence_lv = 2;
        return G.pEnemy[pEm->At_em_no];
      }
      switch (Branch(pEm->L_pl, 3000, 5000, 7000)) {
        case 0:
          if (PL->Routine_1) {
            EM22_FP(pEm)->Sence_lv = 2;
            return PL;
          }
          break;
        case 1:
          if (G.Room_player_flg & (ROOM_PL_AIM_GUN | ROOM_PL_WALK) ||
              G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_SHOT)) {
            EM22_FP(pEm)->Sence_lv = 2;
            return PL;
          }
          break;
        case 2:
        case 3:
          if (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_SHOT)) {
            EM22_FP(pEm)->Sence_lv = 2;
            return PL;
          }
          break;
      }
    }
  }
  return 0;
}

static inline ulong Em22_Wall_escape(ENEMY_WORK *pEm, short Spd, ulong Flg) {
  SVECTOR Ck_pos = {1800, 0, 0, 0};
  VECTOR Vec;
  long Dir;
  long Cdir;

  Rot_vector_super(pEm->Cdir_y, pEm->pSuper, &Ck_pos, &Ck_pos);
  Vec.vx = pEm->Pos_x + Ck_pos.vx;
  Vec.vz = pEm->Pos_z + Ck_pos.vz;
  Sca_ck_hit(&Vec, 400, 1 << pEm->nFloor, 0x400);
  if (G.pSca_hit_data[0]) {
    if (!EM22_FP(pEm)->Wall_at) {
      Dir = Sca_get_dir((VECTOR *)&pEm->Pos_x, G.pSca_hit_data[0]);
      Dir = ((Dir << 10) + 0x800) & 0xfff;
      Cdir = (pEm->Cdir_y & 0xfff) - Dir;
      if (__abs(Cdir) > 0x800) {
        Cdir -= 0x1000;
      }
      if (Cdir) {
        EM22_FP(pEm)->Wall_at = Spd;
      } else {
        EM22_FP(pEm)->Wall_at = -Spd;
      }
      if (Flg) {
        EM22_FP(pEm)->Wall_at = -EM22_FP(pEm)->Wall_at;
      }
    }
    pEm->Cdir_y += (char)EM22_FP(pEm)->Wall_at;
    return 1;
  }
  EM22_FP(pEm)->Wall_at = 0;
  return 0;
}

static void Em22_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM22_FP(pEm)->Gun_area = 4;
  if ((EM_FREE(pEm)[4] = (ulong)Em22_search_lv0(pEm))) {
    switch (EM22_FP(pEm)->Sence_lv) {
      case 1:
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_ALERT, 0, 0);
        break;
      case 2:
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
        break;
    }
    return;
  }
  switch (pEm->Routine_2) {
    case 0:
    case 3:
      EM22_FP(pEm)->Wall_at = 0;
      SET_MOTION(pEm, EM22_MOT_IDLE_CROUCHED, 0, 47, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      pEm->Routine_3++;
      if (pEm->Routine_3 > 1) {
        SET_ROUTINE_2_3(pEm, 4, 0);
        goto Escape;
      }
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(48))) {
        pEm->Routine_2 = 3;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, JOINT_REVERSE | JOINT_BLEND(4));
      break;
    Escape:
      SET_MOTION(pEm, EM22_MOT_CREEP, 0, 31, 0);
    case 4:
      Em22_Wall_escape(pEm, 12, 0);
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(32)) && !(Rnd() & 3)) {
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
      Add_speedXYZsuper(pEm, 0, 0);
  }
}

static void Em22_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM22_MOT_WALK_RAISED, 0, 15, 0);
      EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 3;
      pEm->Routine_2 = 1;
    case 1:
      Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 96);
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x /= 4;
      pEm->Spd_z /= 4;
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(16));
      Add_speedXYZsuper(pEm, 0, 0);
      break;
    case 2:
      SET_MOTION(pEm, EM22_MOT_IDLE_RAISED, 0, 15, 0);
      SET_ROUTINE_2_3(pEm, 3, 0);
    case 3:
      pEm->Routine_3++;
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(16));
      if (pEm->Routine_3 > 4) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
      }
  }
}

static void Em22_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM22_MOT_CROUCH, 0, 15, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 4;
      pEm->Routine_2++;
    case 1:
      if (EM_FREE(pEm)[4]) {
        Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 32);
      }
      if (Joint_move2(pEm, Kan, Seq, JOINT_REVERSE | JOINT_BLEND(16))) {
        EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
        EM22_FP(pEm)->Gun_area = 3;
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_SEARCH, 0, 0);
      }
  }
}

static void Em22_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM22_MOT_CROUCH_SLOW, 0, 15, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 4;
      pEm->Routine_2++;
    case 1:
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(16))) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_IDLE, 0, 0);
      }
  }
}

static void Em22_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Add_dir_y;

  switch (pEm->Routine_2) {
    case 0:
      if (!EM22_FP(pEm)->pTarget) {
        SET_MOTION(pEm, EM22_MOT_IDLE_RAISED, 0, 15, 0);
        EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
        EM22_FP(pEm)->Gun_area = 3;
        pEm->Routine_2 = 1;
      } else {
        SET_MOTION(pEm, EM22_MOT_WALK_RAISED, 0, 15, 0);
        EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
        EM22_FP(pEm)->Gun_area = 3;
        pEm->Routine_2 = 2;
        goto Chase;
      }
    case 1:
      EM22_FP(pEm)->pTarget = Em22_search_lv0(pEm);
      pEm->Routine_3++;
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(16));
      if (EM22_FP(pEm)->pTarget) {
        SET_MOTION(pEm, EM22_MOT_WALK_RAISED, 0, 15, 0);
        pEm->Routine_2 = 2;
      } else {
        if (pEm->Routine_3 > 120) {
          SET_ROUTINE(pEm, RT_MOVE, EM22_MV_CALM, 0, 0);
          SET_MOTION(pEm, EM22_MOT_WALK_RAISED, 0, 15, 0);
        }
        break;
      }
    case 2:
    Chase:
      if (!Goto00_ck(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 0x200)) {
        if (SquareRoot0((EM22_FP(pEm)->pTarget->Pos_x - pEm->Pos_x) * (EM22_FP(pEm)->pTarget->Pos_x - pEm->Pos_x) +
                        (EM22_FP(pEm)->pTarget->Pos_z - pEm->Pos_z) * (EM22_FP(pEm)->pTarget->Pos_z - pEm->Pos_z)) <
            4000) {
          Add_dir_y = Goto00_ck(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 64);
        } else {
          Add_dir_y = Goto00_ck(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 16);
          pEm->Routine_3++;
        }
        pEm->Cdir_y += Add_dir_y;
        pEm->Spd_x = -40;
        pEm->Spd_z = 0;
        Add_speedXZ(pEm, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_APPROACH, 0, 0);
      }
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(16));
      if (!Add_dir_y) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_TURN, 0, 0);
      }
      if (pEm->Routine_3 > 32) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_SEARCH, 0, 0);
      }
  }
}

static void Em22_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM22_MOT_CREEP, 0, 15, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 4;
      pEm->Routine_2++;
    case 1:
      if (EM22_FP(pEm)->At_cnt == 0 && pEm->L_pl < 2000) {
        if (Goto00_ck(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 0x300)) {
          SET_ROUTINE(pEm, RT_MOVE, EM22_MV_TURN, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, EM22_MV_SLASH, 0, 0);
        }
      } else {
        Spd_get(pEm, Kan, Seq, 1);
        Add_speedXZ(pEm, 0);
        Joint_move2(pEm, Kan, Seq, JOINT_REVERSE | JOINT_BLEND(16));
        if (pEm->Move_cnt == 46) {
          SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
        }
      }
  }
}

static ushort Tongue_hit_l[10] = {2500, 3500, 4600, 4500, 4200, 3500, 3000, 2500, 2000, 0};

static void Em22_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Ofs = {200, 0, 0, 0};
  PARTS_W *pParts;
  short Ld;
  short Dir;

  pParts = &pEm->pSin_parts_ptr[9];
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_3 = 0;
      if (!(EM22_FP(pEm)->Attribute & EM22_ATTR_CROUCH)) {
        pEm->Routine_2++;
      } else {
        Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 16);
        pEm->Routine_2 += Mot_play2(pEm, EM22_MOT_CROUCH, 15, 1);
        break;
      }
    case 1:
      if (!Tongue_flg) {
        Tongue_flg = pEm->Work_no;
        EM22_FP(pEm)->Tongue_Rno = 1;
        SET_MOTION(pEm, EM22_MOT_TONGUE, 0, 3, 0);
        EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
        EM22_FP(pEm)->Gun_area = 3;
        pEm->Timer0 = 0;
        SET_ROUTINE_2_3(pEm, 2, 0);
      } else {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
        break;
      }
    case 2:
      Spd_get(pEm, Kan, Seq, 0);
      Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 8);
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4))) {
        pEm->Routine_2++;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt == 17) {
        Esp_call(ESP_BIT(ESP_BLOOD, 0x14, 0x1800), 0, &pParts->Workm, &Ofs);
        Snd_se_enem(EM22_SE_TONGUE, pEm);
      }
      break;
    case 3:
      if (!EM22_FP(pEm)->Tongue_Rno) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
      }
      break;
  }
  pEm->Routine_3++;
  if (pEm->Routine_3 > 17 && pEm->Routine_3 <= 25 && !pEm->Timer0 && !EM22_FP(pEm)->pTarget->Damage_cnt &&
      !(Dir = Goto00_ck(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 0x100)) &&
      pEm->L_pl < Tongue_hit_l[pEm->Routine_3 - 17]) {
    Dir = Dir;
    EM22_FP(pEm)->pTarget->pEnemy_ptr = pEm;
    SET_ROUTINE(EM22_FP(pEm)->pTarget, RT_DAMAGE, 0, 0, 0);
    EM22_FP(pEm)->pTarget->Routine_1 += Cdir_ck(pEm, PL);
    Rumble_pulse(3, 0);
    Rumble_ramp(4, 255, 50, 2);
    Rumble_ramp(10, 140, 50, 2);
    if (Hard_flg) {
      Ld = Pl_life_down(35, 0);
    } else {
      Ld = Pl_life_down(25, 0);
    }
    if (Ld & 2) {
      SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
    }
    EM22_FP(pEm)->At_cnt = 40;
    pEm->Timer0 = 1;
  }
}

static void Em22_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pParts;
  SVECTOR Bpos;
  short Ld;
  short Dir;

  pParts = &pEm->pSin_parts_ptr[13];
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_3 = 0;
      if (EM22_FP(pEm)->Attribute & EM22_ATTR_CROUCH) {
        pEm->Routine_2++;
      } else {
        pEm->Routine_2 += Mot_play2(pEm, EM22_MOT_CROUCH, 15, 0);
        break;
      }
    case 1:
      SET_MOTION(pEm, EM24_MOT_SLASH, 0, 3, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 4;
      pEm->Routine_2++;
      pEm->Timer0 = 0;
    case 2:
      Spd_get(pEm, Kan, Seq, 0);
      Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 8);
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4))) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
      }
      Add_speedXZ(pEm, 0);
      pEm->Routine_3++;
      if (!EM22_FP(pEm)->pTarget->Damage_cnt && !pEm->Timer0 && pEm->Routine_3 > 1 && pEm->Routine_3 < 7 &&
          !(Dir = Goto00_ck(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 340)) &&
          pEm->L_pl < 2800 && EM22_FP(pEm)->pTarget->Life >= 0) {
        Dir = Dir;
        EM22_FP(pEm)->pTarget->pEnemy_ptr = pEm;
        SET_ROUTINE(EM22_FP(pEm)->pTarget, RT_DAMAGE, 0, 0, 0);
        EM22_FP(pEm)->pTarget->Routine_1 += Cdir_ck(pEm, PL);
        Bpos.vx = pParts->Workm.t[0];
        Bpos.vy = pParts->Workm.t[1] + 200;
        Bpos.vz = pParts->Workm.t[2];
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x2400), 0, &GsIDMATRIX, &Bpos);
        Rumble_pulse(5, 0);
        Rumble_ramp(11, 200, 40, 3);
        if (Hard_flg) {
          Ld = Pl_life_down(25, 0);
        } else {
          Ld = Pl_life_down(15, 0);
        }
        if (Ld & 2) {
          SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
        }
        EM22_FP(pEm)->At_cnt = 40;
        pEm->Timer0 = 1;
      }
  }
}

static void Em22_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM22_MOT_CROUCH, 5, 3, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 4;
      SET_ROUTINE_2_3(pEm, 1, 0);
    case 1:
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4))) {
        SET_MOTION(pEm, EM22_MOT_CRAWL, 0, 0, 0);
        SET_ROUTINE_2_3(pEm, 2, 0);
      }
      Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 0x40);
      break;
    case 2:
      if (pEm->L_pl < 2500) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
      }
      Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 0x40);
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1))) {
        if (pEm->L_pl > 8000) {
          EM22_FP(pEm)->Sence_lv = 1;
          SET_ROUTINE(pEm, RT_MOVE, EM22_MV_IDLE, 0, 0);
          break;
        }
        if (pEm->L_pl < 2000) {
          SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
        } else {
          if (!(Rnd() & 3)) {
            SET_MOTION(pEm, EM22_MOT_CRAWL, 0, 0, 0);
            SET_ROUTINE_2_3(pEm, 2, 0);
          } else {
            SET_ROUTINE_2_3(pEm, 2, 0);
          }
        }
      }
      Add_speedXYZsuper(pEm, 0, 0);
      break;
    case 3:
      pEm->Routine_3++;
      if (pEm->Routine_3 > 5) {
        SET_MOTION(pEm, EM22_MOT_CRAWL, 0, 0, 0);
        SET_ROUTINE_2_3(pEm, 2, 0);
      }
      break;
  }
}

static void Em22_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, EM22_MOT_IDLE_RAISED, 0, 15, 0);
      EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 3;
      SET_ROUTINE_2_3(pEm, 1, 0);
      pEm->Timer0 = 0;
    case 1:
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(16))) {
        SET_MOTION(pEm, EM22_MOT_IDLE_RAISED, 0, 3, 0);
        pEm->Routine_2++;
      }
      break;
    case 2:
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4))) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_CALM, 0, 0);
      }
      break;
  }
  pEm->Routine_3++;
  if (pEm->Routine_3 > 10) {
    if ((EM_FREE(pEm)[4] = (ulong)Em22_search_lv1(pEm))) {
      SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
    }
  }
}

static void Em22_mv13(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 4;
      SET_MOTION(pEm, EM22_MOT_CREEP, 0, 15, 0);
      pEm->Routine_2++;
    case 1:
      Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 16);
      Spd_get(pEm, Kan, Seq, 0);
      Add_speedXZ(pEm, 0);
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(16))) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
      }
      if (pEm->L_pl > 4000) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_RUN, 0, 0);
      } else if (EM22_FP(pEm)->At_cnt == 0 && pEm->L_pl < 2000) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_SLASH, 0, 0);
      }
  }
}

static void Em22_mv14(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 4;
      SET_MOTION(pEm, EM24_MOT_RUN, 0, 15, 0);
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      EM22_FP(pEm)->Wall_at = 0;
      pEm->Routine_2++;
    case 1:
      if (pEm->Sca_info & 1) {
        pEm->Timer1++;
      } else {
        pEm->Timer1 = 0;
      }
      if (pEm->Timer1 > 5) {
        pEm->Timer0++;
        if (pEm->Timer1 > 20) {
          if (pEm->Timer1 == 21) {
            EM22_FP(pEm)->Wall_at = 0;
          }
          Em22_Wall_escape(pEm, 50, 0);
        } else {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 50);
        }
      } else if (Rnd() & 2) {
        Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 50);
      } else {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 50);
      }
      Spd_get(pEm, Kan, Seq, 0);
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(16));
      Add_speedXZ(pEm, 0);
      if (++pEm->Timer0 >= 180) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_IDLE, 0, 0);
      } else if (pEm->L_pl < 2200) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
      }
  }
}

static void Em22_mv17(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  static const SVECTOR Ck_pos_init = {2200, 0, 0, 0};
  SVECTOR Ck_pos;

  switch (pEm->Routine_2) {
    case 0:
      EM22_FP(pEm)->pSca_dat = 0;
      pEm->Sce_free0 = 0;
      SET_MOTION(pEm, EM22_MOT_IDLE_CROUCHED, 0, 0, 0);
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 0;
      pEm->Type |= TYPE_SCE;
      pEm->Spd_y = 0;
      pEm->Routine_2++;
    case 1:
      if (!pEm->Sce_free0) {
        break;
      }
      pEm->Type &= ~TYPE_SCE;
      EM22_FP(pEm)->Gun_area = 5;
      SET_MOTION(pEm, EM24_MOT_DROP_OFF_CEILING, 0, 0, 0);
      pEm->Timer0 = -1;
      pEm->Routine_2++;
      break;
    case 2:
      pEm->Spd_y += 72;
      pEm->Pos_y += pEm->Spd_y;
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1))) {
        SET_MOTION(pEm, EM24_MOT_FALL_LAND, 0, 0, 0);
        pEm->Routine_2++;
      }
      break;
    case 3:
      Ck_pos = Ck_pos_init;
      pEm->Pos_y += 2700;
      Rot_vector_super(pEm->Cdir_y, pEm->pSuper, &Ck_pos, &Ck_pos);
      G.pEm->Cdir_y = (Direction_ck(0, 0, Ck_pos.vx, Ck_pos.vz) + 256) & 0xc00;
      Em_init_super(pEm);
      pEm->Routine_2++;
    case 4:
      pEm->Spd_y += 72;
      pEm->Pos_y += pEm->Spd_y;
      SET_MOTION(pEm, EM24_MOT_FALL_LAND, 0, 0, 0);
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      if (pEm->Pos_y + pEm->Spd_y + 72 >= 0) {
        SET_MOTION(pEm, EM24_MOT_FALL_LAND, 0, 0, 0);
        pEm->Routine_2++;
      }
      break;
    case 5:
      EM22_FP(pEm)->Gun_area = 4;
      pEm->Pos_y = 0;
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1))) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_IDLE, 0, 0);
      }
      break;
  }
  pEm->Timer0++;
}

static inline void Gunarea_chg(ENEMY_WORK *pEm, long Id) {
  switch (Id) {
    case 0:
      pEm->Be_flg &= ~BE_JTG_MASK;
      pEm->Be_flg |= BE_JTG_HIGH;
      break;
    case 1:
      pEm->Be_flg &= ~BE_JTG_MASK;
      pEm->Be_flg |= BE_JTG_HIGH | BE_JTG_MID;
      break;
    case 2:
      pEm->Be_flg &= ~BE_JTG_MASK;
      pEm->Be_flg |= BE_JTG_MID;
      break;
    case 3:
      pEm->Be_flg &= ~BE_JTG_MASK;
      pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
      break;
    case 4:
      if (PL->Type == 7 || PL->Type == 8) {
        pEm->Be_flg &= ~BE_JTG_MASK;
        pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
      } else {
        pEm->Be_flg &= ~BE_JTG_MASK;
        pEm->Be_flg |= BE_JTG_LOW;
      }
      break;
    case 5:
      pEm->Be_flg &= ~BE_JTG_MASK;
      break;
  }
}

void Em124(ENEMY_WORK *pEm) {
  VECTOR V0;
  VECTOR V1;
  SVECTOR Ofs;
  PARTS_W *pP = pEm->pSin_parts_ptr;
  ENEMY_WORK **ppEm;
  ENEMY_WORK *pE;

  Root_ck(pEm, (VECTOR *)&PL->Pos_x, 0, 0);
  if (!(G.Stop_flg & STOP_ENEMY)) {
    *(ulong *)&Em22_add_dir.vx = Swap32(0);
    Em22_add_dir.vz = 0;
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    if (EM22_FP(pEm)->At_cnt) {
      EM22_FP(pEm)->At_cnt--;
    }
    (*Em22_routine_0[pEm->Routine_0])(pEm, pEm->pKan_t_ptr, pEm->pSeq_t_ptr);
    Gunarea_chg(pEm, EM22_FP(pEm)->Gun_area);
    if (Em22_add_dir.vx || Em22_add_dir.vy || Em22_add_dir.vz) {
      Rot_add_matrix(&pEm->Pos_x, (short *)&pEm->Super_vector, &pEm->Super_matrix, &Em22_add_dir);
      pEm->Super_vector.vx = (pEm->Super_vector.vx + 0x40) & ~0x7f;
      pEm->Super_vector.vy = (pEm->Super_vector.vy + 0x40) & ~0x7f;
      pEm->Super_vector.vz = (pEm->Super_vector.vz + 0x40) & ~0x7f;
      RotMatrix(&pEm->Super_vector, pEm->pSuper);
    }
    Em22_tongue_move(pEm);
    if (!(EM22_FP(pEm)->Attribute & EM22_ATTR_MUTE)) {
      Em_seq_sound(pEm);
    }
    if (EM22_FP(pEm)->Dm_eff_func) {
      EM22_FP(pEm)->Dm_eff_func(pEm);
    }
    V0.vx = pP->Workm.t[0];
    V0.vy = pP->Workm.t[1];
    V0.vz = pP->Workm.t[2];
    Oba_set_ofs(pEm, &V0);
    pEm->At_em_no = 0xff;
    for (ppEm = G.pEnemy; ppEm != G.ppEnemy_end; ppEm++) {
      pE = *ppEm;
      if (pEm != pE && pE->Be_flg & BE_ACTIVE) {
        Oba_ck_hit(pE, pEm);
      }
    }
    Ofs.vx = EM22_FP(pEm)->Sca_ofs;
    Ofs.vy = 0;
    Ofs.vz = 0;
    Rot_vector(pEm->Cdir_y, &Ofs, &Ofs);
    V1.vx = pP[1].Workm.t[0] + Ofs.vx;
    V1.vy = pP[1].Workm.t[1] + Ofs.vy;
    V1.vz = pP[1].Workm.t[2] + Ofs.vz;
    Oba_set_ofs(pEm, &V1);
    if (EM22_FP(pEm)->Attribute & EM22_ATTR_SCA_SKIP) {
      EM22_FP(pEm)->Attribute &= ~EM22_ATTR_SCA_SKIP;
      pEm->Sca_old_x = pEm->Atd[0].X;
      pEm->Sca_old_z = pEm->Atd[0].Z;
    } else {
      Sca_ck_em(pEm, 0x400);
    }
    Oba_set_ofs(pEm, &V0);
  }
}

static inline void Em22_Atd_set_1(ENEMY_WORK *pEm) {
  pEm->nOba = 2;
  pEm->Atd[0].Ofs_x = 672;
  pEm->Atd[0].Ofs_y = 0;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Eff_at_r = 700;
  pEm->Atd[0].At_w = 592;
  pEm->Atd[0].At_h = 600;
  pEm->Atd[0].At_d = 592;
  pEm->Atd[0].D = 1000;
  pEm->Atd[0].W = 1000;
  pEm->Atd[1].Ofs_x = -96;
  pEm->Atd[1].Ofs_y = -384;
  pEm->Atd[1].Ofs_z = 0;
  pEm->Atd[1].At_w = pEm->Atd[1].W = 384;
  pEm->Atd[1].At_h = 384;
  pEm->Atd[1].At_d = pEm->Atd[1].D = 384;
}

static inline void Em22_Atd_set_2(ENEMY_WORK *pEm) {
  pEm->nOba = 3;
  pEm->Atd[0].Ofs_x = 672;
  pEm->Atd[0].Ofs_y = -200;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Eff_at_r = 484;
  pEm->Atd[0].At_w = pEm->Atd[0].W = 384;
  pEm->Atd[0].At_h = 600;
  pEm->Atd[0].At_d = pEm->Atd[0].D = 384;
  pEm->Atd[1].Ofs_x = -96;
  pEm->Atd[1].Ofs_y = -384;
  pEm->Atd[1].Ofs_z = 0;
  pEm->Atd[1].At_w = pEm->Atd[1].W = 384;
  pEm->Atd[1].At_h = 384;
  pEm->Atd[1].At_d = pEm->Atd[1].D = 384;
  pEm->Atd[2].Ofs_x = 1024;
  pEm->Atd[2].Ofs_y = 112;
  pEm->Atd[2].Ofs_z = 0;
  pEm->Atd[2].At_w = pEm->Atd[2].W = 896;
  pEm->Atd[2].At_h = 384;
  pEm->Atd[2].At_d = pEm->Atd[2].D = 896;
}

static void Em22_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  SET_MOTION(pEm, EM22_MOT_CREEP, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(1));
  G.pPldamage_Em[20] = (void (*)(ENEMY_WORK *, ulong *, ulong *))Em124_Pldm;
  pEm->Be_flg |= BE_JTG_MASK;
  pEm->Damage_flg = 0;
  pEm->Damage_cnt = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  if (G.System_flg & SYS_US) {
    if (G.System_flg & SYS_EASY) {
      pEm->Life = Em24_life_easy_us[Rnd() & 0xf];
      if (Flg_ck(G.Common_flg, 0xa4)) {
        pEm->Life -= 40;
      }
    } else {
      pEm->Life = Em24_life_us[Rnd() & 0xf];
      if (Flg_ck(G.Common_flg, 0xa4)) {
        pEm->Life -= 30;
      }
    }
  } else if (G.System_flg & SYS_EASY) {
    pEm->Life = Em24_life_easy[Rnd() & 0xf];
    if (Flg_ck(G.Common_flg, 0xa4)) {
      pEm->Life -= 40;
    }
  } else {
    pEm->Life = Em24_life[Rnd() & 0xf];
    if (Flg_ck(G.Common_flg, 0xa4)) {
      pEm->Life -= 30;
    }
  }
  if (Hard_flg) {
    pEm->Life += pEm->Life / 2;
  }
  pEm->Be_flg |= BE_SUPER;
  pP_ptr = &pEm->pSin_parts_ptr[8];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 8;
  NECK_FP(pP_ptr)->N_rot_y = 0;
  NECK_FP(pP_ptr)->N_rot_z = 0;
  NECK_FP(pP_ptr)->Add_dir_y = 0x60;
  NECK_FP(pP_ptr)->Add_dir_z = 0x60;
  NECK_FP(pP_ptr)->L_rot_y = 0x200;
  NECK_FP(pP_ptr)->L_rot_z = 0x138;
  pP_ptr = &pEm->pSin_parts_ptr[22];
  pP_ptr->Be_flg = 0;
  pP_ptr->pSuper = &pEm->pSin_parts_ptr[8].Workm;
  pP_ptr->pOya_parts = (ulong *)&pEm->pSin_parts_ptr[8];
  pP_ptr->Pos_x = 0;
  pP_ptr->Pos_y = 0;
  pP_ptr->Pos_z = 0;
  pP_ptr->Cdir_x = 0x400;
  pP_ptr->Cdir_y = 0;
  pP_ptr->Cdir_z = 0x400;
  RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
  Tongue_flg = 0;
  pEm->Super_vector.vx = pEm->Super_vector.vy = pEm->Super_vector.vz = 0;
  pEm->Super_matrix = GsIDMATRIX;
  pEm->Sce_free0 = 0;
  pEm->Sce_free1 = 0;
  pEm->Sce_free2 = 0;
  pEm->Sce_free3 = 0;
  EM22_FP(pEm)->pTarget = PL;
  pEm->Timer0 = pEm->Timer1 = 0;
  EM22_FP(pEm)->pSca_dat = 0;
  EM22_FP(pEm)->Sence_lv = 0;
  EM22_FP(pEm)->Attribute = 0;
  EM22_FP(pEm)->At_cnt = 0;
  EM22_FP(pEm)->Tongue_Rno = 0;
  EM22_FP(pEm)->Kage_Rno = 0;
  EM22_FP(pEm)->Kage_x = 0x44c;
  EM22_FP(pEm)->Kage_z = 0x352;
  EM22_FP(pEm)->Sca_ofs = -500;
  EM22_FP(pEm)->Dm_eff_rtn = 0;
  EM22_FP(pEm)->Dm_eff_func = 0;
  pEm->Be_flg &= ~(BE_NO_SCA | BE_NO_OBA);
  SET_ROUTINE(pEm, RT_MOVE, EM22_MV_IDLE, 0, 0);
  pEm->Routine_1 = Normal_type_set[pEm->Type & 0xf];
  Em22_add_dir.vx = Em22_add_dir.vy = Em22_add_dir.vz = 0;
  switch ((pEm->Type >> 8) & 0xf) {
    case 0:
      Em22_Atd_set_1(pEm);
      break;
    case 1:
      Em22_add_dir.vz = 0x400;
      pEm->Timer3 = 0;
      pEm->Be_flg |= BE_NO_SCA;
      Em22_Atd_set_2(pEm);
      break;
    case 2:
      Em22_add_dir.vz = -0x400;
      pEm->Timer3 = 2;
      Em22_Atd_set_2(pEm);
      pEm->Be_flg |= BE_NO_SCA;
      break;
    case 3:
      Em22_add_dir.vx = -0x400;
      pEm->Timer3 = 3;
      Em22_Atd_set_2(pEm);
      pEm->Be_flg |= BE_NO_SCA;
      break;
    case 4:
      Em22_add_dir.vx = 0x400;
      pEm->Timer3 = 1;
      Em22_Atd_set_2(pEm);
      pEm->Be_flg |= BE_NO_SCA;
      break;
    case 5:
      Em22_add_dir.vx = 0x800;
      Em22_add_dir.vy = 0x800;
      Em22_Atd_set_1(pEm);
      break;
  }
  pEm->Be_flg &= ~BE_JTG_MASK;
  pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, EM22_FP(pEm)->Kage_x | EM22_FP(pEm)->Kage_z << 16, 0,
                (VECTOR *)pEm->pSin_parts_ptr[2].Workm.t);
  pEm->pKage_work->Off_x = 250;
  pP_ptr = pEm->pSin_parts_ptr;
  pP_ptr->Workm.t[0] = pEm->Pos_x;
  pP_ptr->Workm.t[1] = pEm->Pos_y;
  pP_ptr->Workm.t[2] = pEm->Pos_z;
  pP_ptr = &pEm->pSin_parts_ptr[1];
  pP_ptr->Workm.t[0] = pEm->Pos_x;
  pP_ptr->Workm.t[1] = pEm->Pos_y;
  pP_ptr->Workm.t[2] = pEm->Pos_z;
  pEm->pTbefore_func = Shadow_move;
}

static void Em22_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em22_mv[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Em22_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv = {0, 400, 0, 0};
  long Dir;
  short Ld;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Spd_x = 0;
      pEm->Spd_z = 0;
      pEm->Spd_y = 0;
      EM22_FP(pEm)->Leap_dx = 0;
      EM22_FP(pEm)->Leap_dy = 0;
      pEm->Timer0 = 0;
      EM22_FP(pEm)->Leap_y0 = pEm->Pos_y;
      if (!(EM22_FP(pEm)->Attribute & EM22_ATTR_CROUCH)) {
        pEm->Routine_2 = 2;
        goto Jump;
      }
      SET_MOTION(pEm, EM22_MOT_CROUCH, 0, 3, 0);
      pEm->Routine_2++;
    case 1:
      pEm->Routine_2 += Joint_move2(pEm, Kan, Seq, JOINT_REVERSE | JOINT_BLEND(4));
      break;
    case 2:
    Jump:
      EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 3;
      EM22_FP(pEm)->Leap_dx = -10;
      EM22_FP(pEm)->Leap_dy = 0;
      Snd_se_enem(EM22_SE_DIE, pEm);
      pEm->Routine_2++;
    case 3:
      pEm->Routine_2 += Mot_play2(pEm, EM24_MOT_LEAP_START, 0, 0);
      Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 6);
      break;
    case 4:
      pEm->Spd_x = 0x226;
      pEm->Spd_y = -0xf5;
      EM22_FP(pEm)->Leap_dx = -8;
      EM22_FP(pEm)->Leap_dy = 0x23;
      pEm->Pos_y -= 0x72f;
      EM22_FP(pEm)->Attribute |= EM22_ATTR_LEAP_AIR;
      pEm->Routine_2++;
    case 5:
      pEm->Routine_2 += Mot_play2(pEm, EM24_MOT_LEAP_AIR, 0, 0);
      Goto00(pEm, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z, 0x20);
      if (!EM22_FP(pEm)->pTarget->Damage_cnt && pEm->Move_cnt >= 11 && pEm->Move_cnt <= 14 &&
          (Dir = Get_dir_pl(pEm)) > -200 && Dir < 712 && pEm->L_pl < 2200 && !pEm->Timer0) {
        EM22_FP(pEm)->Dm_eff_func = Dm_eff_leap_hit;
        EM22_FP(pEm)->Dm_eff_rtn = 0;
        pEm->Timer0 = 1;
        EM22_FP(pEm)->pTarget->pEnemy_ptr = pEm;
        Rumble_pulse(10, 0);
        Rumble_ramp(22, 255, 50, 3);
        Rumble_ramp(12, 55, 40, 22);
        if (Hard_flg) {
          if (EM22_FP(pEm)->pTarget->Life > 130) {
            Ld = Pl_life_down(120, 0);
          } else {
            Ld = Pl_life_down(100, 0);
          }
        } else if (EM22_FP(pEm)->pTarget->Life > 110) {
          Ld = Pl_life_down(100, 0);
        } else {
          Ld = Pl_life_down(80, 0);
        }
        Snd_se_enem(EM22_SE_LEAP_HIT, pEm);
        if (EM22_FP(pEm)->pTarget->Life < 0) {
          SET_ROUTINE(PL, RT_DIE, 0, 0, 0);
          EM22_FP(pEm)->pTarget->Life = -1;
          G.System_flg |= SYS_PL_DEAD;
          G.System_flg |= SYS_EM_KILL;
          PL->Timer0 = Cdir_ck(pEm, PL);
        } else {
          if (EM22_FP(pEm)->pTarget->Life < 40) {
            EM22_FP(pEm)->pTarget->Life = 40;
          }
          SET_ROUTINE(EM22_FP(pEm)->pTarget, RT_DAMAGE, 2, 0, 0);
          EM22_FP(pEm)->pTarget->Routine_1 += Cdir_ck(pEm, PL);
        }
      }
      break;
    case 6:
      SET_MOTION(pEm, EM24_MOT_LEAP_AIR, 28, 0, 0);
      if (pEm->Pos_y <= EM22_FP(pEm)->Leap_y0 - 0x60f) {
        break;
      }
      EM22_FP(pEm)->Leap_dx = -60;
      pEm->Pos_y = EM22_FP(pEm)->Leap_y0;
      pEm->Spd_y = 0;
      EM22_FP(pEm)->Leap_dy = 0;
      EM22_FP(pEm)->Attribute &= ~EM22_ATTR_LEAP_AIR;
      pEm->Routine_2++;
    case 7:
      if (Mot_play2(pEm, EM24_MOT_LEAP_LAND, 0, 0)) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
      }
      break;
  }
  pEm->Pos_y += pEm->Spd_y;
  Add_speedXZ(pEm, 0);
  pEm->Spd_x += EM22_FP(pEm)->Leap_dx;
  pEm->Spd_y += EM22_FP(pEm)->Leap_dy;
  if (pEm->Spd_x < 0) {
    pEm->Spd_x = EM22_FP(pEm)->Leap_dx = 0;
  }
}

static void Dm_eff_leap_hit(ENEMY_WORK *pEm) {
  SVECTOR Sv[4] = {{350, -400, 400, 0}, {350, -300, 250, 0}, {350, -200, 100, 0}, {350, -100, -50, 0}};

  if (!(EM22_FP(pEm)->Dm_eff_rtn & 1)) {
    Rot_vector(PL->Timer0 << 11, &Sv[EM22_FP(pEm)->Dm_eff_rtn / 2], &Sv[EM22_FP(pEm)->Dm_eff_rtn / 2]);
    Set_esp_s(PL, 0, 2, 0x2400, 0, 0, &Sv[EM22_FP(pEm)->Dm_eff_rtn / 2]);
  }
  EM22_FP(pEm)->Dm_eff_rtn++;
  if (EM22_FP(pEm)->Dm_eff_rtn == 7) {
    EM22_FP(pEm)->Dm_eff_func = 0;
  }
}

static void Em22_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  static const SVECTOR Ck_pos_init = {2200, 0, 0, 0};
  SVECTOR Ck_pos;

  switch (pEm->Routine_2) {
    case 0:
      EM22_FP(pEm)->pSca_dat = 0;
      SET_MOTION(pEm, EM22_MOT_IDLE_CROUCHED, 0, 0, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      EM22_FP(pEm)->Gun_area = 0;
      pEm->Spd_y = 0;
      pEm->Routine_2++;
    case 1:
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      if ((pEm->Type & 0xf) == EM22_TYPE_CEILING_CUE) {
        if (pEm->Sce_free0) {
          EM22_FP(pEm)->Gun_area = 5;
          SET_MOTION(pEm, EM24_MOT_DROP_OFF_CEILING, 0, 0, 0);
          pEm->Timer0 = -1;
          pEm->Routine_2++;
        }
      } else if (EM22_FP(pEm)->Sence_lv == 2 || (EM22_FP(pEm)->pTarget = Em22_search_lv0(pEm))) {
        EM22_FP(pEm)->Gun_area = 5;
        SET_MOTION(pEm, EM24_MOT_DROP_OFF_CEILING, 0, 0, 0);
        pEm->Timer0 = -1;
        pEm->Routine_2++;
      }
      break;
    case 2:
      pEm->Spd_y += 72;
      pEm->Pos_y += pEm->Spd_y;
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1))) {
        SET_MOTION(pEm, EM24_MOT_FALL_LAND, 0, 0, 0);
        pEm->Routine_2++;
      }
      break;
    case 3:
      Ck_pos = Ck_pos_init;
      pEm->Pos_y += 2700;
      Rot_vector_super(pEm->Cdir_y, pEm->pSuper, &Ck_pos, &Ck_pos);
      G.pEm->Cdir_y = (Direction_ck(0, 0, Ck_pos.vx, Ck_pos.vz) + 256) & 0xc00;
      Em_init_super(pEm);
      pEm->Routine_2++;
    case 4:
      pEm->Spd_y += 72;
      pEm->Pos_y += pEm->Spd_y;
      SET_MOTION(pEm, EM24_MOT_FALL_LAND, 0, 0, 0);
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      if (pEm->Pos_y + pEm->Spd_y + 72 >= 0) {
        SET_MOTION(pEm, EM24_MOT_FALL_LAND, 0, 0, 0);
        pEm->Routine_2++;
      }
      break;
    case 5:
      EM22_FP(pEm)->Gun_area = 4;
      pEm->Pos_y = 0;
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1))) {
        SET_ROUTINE(pEm, RT_MOVE, EM22_MV_IDLE, 0, 0);
      }
      break;
  }
  pEm->Timer0++;
}

static void Em22_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;

  if (EM22_FP(pEm)->pTarget->Life < 0 || pEm->Routine_0 == RT_DEAD) {
    SET_ROUTINE(pEm, RT_MOVE, EM22_MV_ALERT, 0, 0);
  } else {
    Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, EM22_FP(pEm)->pTarget->Pos_x, EM22_FP(pEm)->pTarget->Pos_z);
    Dir = (Dir - pEm->Cdir_y) & 0xfff;
    if (Dir > 0x800) {
      Dir = 0x1000 - Dir;
    }
    Dir = Branch(Dir, 256, 512, 1536);
    switch (Branch(pEm->L_pl, 2500, 4500, 6500)) {
      case 0:
        switch (Dir) {
          case 0:
            if (EM22_FP(pEm)->At_cnt) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_BACK_OFF, 0, 0);
            } else if (!(Rnd() & 1)) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_SLASH, 0, 0);
            } else {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_BACK_OFF, 0, 0);
            }
            break;
          case 1:
            if (EM22_FP(pEm)->At_cnt) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_BACK_OFF, 0, 0);
            } else if (!(Rnd() & 3)) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_SLASH, 0, 0);
            } else {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_BACK_OFF, 0, 0);
            }
            break;
          case 2:
          case 3:
            if (EM22_FP(pEm)->At_cnt) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_BACK_OFF, 0, 0);
            } else if (!(Rnd() & 3)) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_SLASH, 0, 0);
            } else {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_TURN, 0, 0);
            }
            break;
        }
        break;
      case 1:
        switch (Dir) {
          case 0:
            if (EM22_FP(pEm)->At_cnt) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_APPROACH, 0, 0);
            } else {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_TONGUE, 0, 0);
            }
            break;
          case 1:
            if (EM22_FP(pEm)->At_cnt) {
              if (!(Rnd() & 1)) {
                SET_ROUTINE(pEm, RT_MOVE, EM22_MV_APPROACH, 0, 0);
              } else {
                SET_ROUTINE(pEm, RT_MOVE, EM22_MV_BACK_OFF, 0, 0);
              }
            } else {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_TONGUE, 0, 0);
            }
            break;
          case 2:
          case 3:
            SET_ROUTINE(pEm, RT_MOVE, EM22_MV_TURN, 0, 0);
            break;
        }
        break;
      case 2:
        switch (Dir) {
          case 0:
            if (EM22_FP(pEm)->Attribute & EM22_ATTR_JUST_HIT) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_APPROACH, 0, 0);
            } else if (Rnd() & 2) {
              if ((Rnd() & 7) <= 5) {
                SET_ROUTINE(pEm, RT_MOVE, EM22_MV_LEAP, 0, 0);
              } else {
                SET_ROUTINE(pEm, RT_MOVE, EM22_MV_TONGUE, 0, 0);
              }
            } else {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_APPROACH, 0, 0);
            }
            break;
          case 1:
            if (!(Rnd() & 3)) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_TURN, 0, 0);
            } else if ((Rnd() & 1) && EM22_FP(pEm)->pTarget->Life <= 100) {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_LEAP, 0, 0);
            } else {
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_APPROACH, 0, 0);
            }
            break;
          case 2:
          case 3:
            SET_ROUTINE(pEm, RT_MOVE, EM22_MV_BACK_OFF, 0, 0);
            break;
        }
        break;
      case 3:
        if (pEm->L_pl < 10000 || EM22_FP(pEm)->Sence_lv != 2) {
          EM22_FP(pEm)->Sence_lv = 2;
          switch (Dir) {
            case 0:
            case 1:
            case 2:
              if ((Rnd() & 7) <= 4) {
                SET_ROUTINE(pEm, RT_MOVE, EM22_MV_LEAP, 0, 0);
              } else {
                SET_ROUTINE(pEm, RT_MOVE, EM22_MV_RUN, 0, 0);
              }
              break;
            case 3:
              SET_ROUTINE(pEm, RT_MOVE, EM22_MV_CRAWL, 0, 0);
              break;
          }
        } else {
          SET_ROUTINE(pEm, RT_MOVE, EM22_MV_CRAWL, 0, 0);
        }
        break;
    }
  }
  if (pEm->Routine_1 != EM22_MV_THINK) {
    (*Em22_mv[pEm->Routine_1])(pEm, Kan, Seq);
  }
  EM22_FP(pEm)->Attribute &= ~EM22_ATTR_JUST_HIT;
}

static void Em22_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 != DMG_HANDLED) {
    EM_FREE(pEm)[4] = (ulong)PL;
    EM22_FP(pEm)->Wep_no = pEm->Routine_1;
    if (Tongue_flg == pEm->Work_no) {
      Tongue_flg = 0;
    }
    pEm->Routine_1 = DMG_HANDLED;
    EM22_FP(pEm)->Sence_lv = 2;
    Em22_damage_ck(pEm);
    if (pEm->Damage_no) {
      pEm->Be_flg &= ~(BE_NO_SCA | BE_NO_PUSH | BE_NO_OBA);
      EM22_FP(pEm)->Attribute &= ~0x2f0;
    }
  }
  (*Em22_dm[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em22_damage_ck(ENEMY_WORK *pEm) {
  ulong Cd;

  if (EM22_FP(pEm)->Attribute & EM22_ATTR_FLOOR_WALL_TURN) {
    pEm->Damage_no = 0;
    return;
  }
  if (EM22_FP(pEm)->pSca_dat || pEm->Pos_y < pEm->Ground) {
    pEm->Damage_no = 5;
    return;
  }
  Cd = (uchar)Cdir_ck(pEm, EM22_FP(pEm)->pTarget);
  switch (EM22_FP(pEm)->Wep_no) {
    case 1:
    case 2:
    case 3:
    case 19:
      pEm->Damage_no = 0;
      break;
    case 4:
      pEm->Damage_no = 1;
      break;
    case 5:
    case 6:
    case 7:
    case 8:
      if (Cd) {
        pEm->Damage_no = 4;
      } else {
        pEm->Damage_no = 3;
      }
      if (Cd) {
      }
      break;
    case 9:
      if (Cd) {
        pEm->Damage_no = 4;
      } else {
        pEm->Damage_no = 3;
      }
      if (Cd) {
      }
      break;
    case 10:
      if (Cd) {
        pEm->Damage_flg |= DMGF_FROM_BEHIND;
      } else {
        pEm->Damage_flg &= ~DMGF_FROM_BEHIND;
      }
      pEm->Damage_no = 6;
      break;
    case 11:
      if (Cd) {
        pEm->Damage_no = 4;
      } else {
        pEm->Damage_no = 3;
      }
      if (Cd) {
      }
      break;
    case 12:
      pEm->Damage_no = 1;
      break;
    case 13:
      pEm->Damage_no = 0;
      break;
    case 14:
    case 15:
      pEm->Damage_no = 1;
      break;
    case 16:
      pEm->Damage_no = 0;
      break;
    case 17:
      if (Cd) {
        pEm->Damage_flg |= DMGF_FROM_BEHIND;
      } else {
        pEm->Damage_flg &= ~DMGF_FROM_BEHIND;
      }
      pEm->Damage_no = 6;
      break;
    case 18:
      pEm->Damage_no = 0;
      break;
  }
}

static ulong Wep_blood_tbl[20][2] = {
  {0x00000000, 0x00062000},
  {0x00000C0C, 0x00062000},
  {0x01000C0C, 0x00062000},
  {0x01000C0C, 0x00062000},
  {0x01000C0C, 0x00062000},
  {0x01000C0C, 0x00062000},
  {0x01000C0C, 0x00062000},
  {0x05000018, 0x00062000},
  {0x08000018, 0x00062000},
  {0x04000C0C, 0x05041400},
  {0x06000018, 0x05041800},
  {0x04000018, 0x04092800},
  {0x00000C0C, 0x00062000},
  {0x01000C0C, 0x00062000},
  {0x00000C0C, 0x06001000},
  {0x01000018, 0x00062000},
  {0x06000018, 0x05041800},
  {0x0100080C, 0x05062000},
  {0x0100080C, 0x00062000},
  {0x01000C0C, 0x00062000},
};

static inline void Em22_damage_after_ck(ENEMY_WORK *pEm) {
  if (pEm->L_pl < 2500) {
    if (!Goto00_ck(EM22_FP(pEm)->pTarget, pEm->Pos_x, pEm->Pos_z, 320)) {
      EM22_FP(pEm)->Attribute |= EM22_ATTR_JUST_HIT;
      SET_ROUTINE(pEm, RT_MOVE, EM22_MV_APPROACH, 0, 0);
      return;
    }
    if (Rnd() & 1) {
      SET_ROUTINE(pEm, RT_MOVE, EM22_MV_CRAWL, 0, 0);
    } else {
      SET_ROUTINE(pEm, RT_MOVE, EM22_MV_THINK, 0, 0);
    }
  } else if (!Goto00_ck(EM22_FP(pEm)->pTarget, pEm->Pos_x, pEm->Pos_z, 480)) {
    SET_ROUTINE(pEm, RT_MOVE, EM22_MV_RUN, 0, 0);
  } else {
    SET_ROUTINE(pEm, RT_MOVE, EM22_MV_CRAWL, 0, 0);
  }
}

static void Em22_dm_no(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Life >= 0) {
    *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
    Snd_se_enem(EM22_SE_HURT, pEm);
    Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 0);
    if (pEm->Routine_1 != DMG_HANDLED) {
      EM22_FP(pEm)->Attribute |= EM22_ATTR_JUST_HIT;
      (*Em22_mv[pEm->Routine_1])(pEm, Kan, Seq);
      EM22_FP(pEm)->Attribute &= ~EM22_ATTR_JUST_HIT;
    }
  } else {
    SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
  }
}

static void Em22_dm_s(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR L_spd;

  if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
    switch (pEm->Routine_3) {
      case 0:
        Snd_se_enem(EM22_SE_HURT, pEm);
        Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 1);
        pEm->Spd_x = 100;
        pEm->Spd_y = pEm->Spd_z = 0;
        Goto01(pEm, EM22_FP(pEm)->pTarget->Cdir_y, 128);
        SET_MOTION(pEm, EM22_MOT_FLINCH, 0, 3, 0);
        EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
        pEm->Routine_3 = 1;
      case 1:
        if (pEm->Spd_x > 0) {
          pEm->Spd_x -= 6;
        }
        Rot_vector(EM22_FP(pEm)->pTarget->Cdir_y, (SVECTOR *)&pEm->Spd_x, &L_spd);
        pEm->Pos_x += L_spd.vx;
        pEm->Pos_z += L_spd.vz;
        pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4));
        break;
      case 2:
        if (pEm->Life >= 0) {
          Em22_damage_after_ck(pEm);
        } else {
          SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
        }
        break;
    }
  } else {
    switch (pEm->Routine_3) {
      case 0:
        Snd_se_enem(EM22_SE_HURT, pEm);
        Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 0);
        pEm->Spd_x = 100;
        pEm->Spd_y = pEm->Spd_z = 0;
        Goto01(pEm, EM22_FP(pEm)->pTarget->Cdir_y + 0x800, 128);
        SET_MOTION(pEm, EM22_MOT_FLINCH, 0, 3, 0);
        EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
        pEm->Routine_3 = 1;
      case 1:
        if (pEm->Spd_x > 0) {
          pEm->Spd_x -= 6;
        }
        Rot_vector(EM22_FP(pEm)->pTarget->Cdir_y, (SVECTOR *)&pEm->Spd_x, &L_spd);
        pEm->Pos_x += L_spd.vx;
        pEm->Pos_z += L_spd.vz;
        pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4));
        break;
      case 2:
        if (pEm->Life >= 0) {
          Em22_damage_after_ck(pEm);
        } else {
          SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
        }
        break;
    }
  }
}

static void Em22_dm_fall(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  long Dir;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Snd_se_enem(EM22_SE_HURT, pEm);
      Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 0);
      pEm->Spd_y = pEm->Spd_x = pEm->Spd_z = 0;
      switch (*(uchar *)&pEm->Timer3) {
        case 0:
          pEm->Spd_x = 150;
          break;
        case 1:
          pEm->Spd_z = -150;
          break;
        case 2:
          pEm->Spd_x = -150;
          break;
        case 3:
          pEm->Spd_z = 150;
          break;
      }
      if (*(uchar *)&pEm->Timer2) {
        Dir = *(uchar *)&pEm->Timer2;
      } else {
        Dir = 4;
      }
      if (*(uchar *)&pEm->Timer3 - Dir < 0) {
        SET_MOTION(pEm, 17, 0, 0, 0);
      } else {
        SET_MOTION(pEm, 18, 0, 0, 0);
      }
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      pEm->Routine_3 = 1;
      pEm->Timer0 = 4;
    case 1:
      pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      break;
    case 2:
      pEm->Pos_y += 0x4f5;
      pEm->Cdir_y = (*(uchar *)&pEm->Timer2 << 10) - 0x800;
      Em_init_super(pEm);
      pEm->Routine_3++;
    case 3:
      SET_MOTION(pEm, EM24_MOT_FALL_ONTO_BACK, 0, 0, 0);
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4));
      if (pEm->Pos_y < EM22_FP(pEm)->Leap_y0) {
        break;
      }
      EM22_FP(pEm)->pSca_dat = 0;
      Em22_Atd_set_1(pEm);
      pEm->Be_flg &= ~BE_NO_SCA;
      pEm->Routine_3++;
      SET_MOTION(pEm, EM24_MOT_FALL_ONTO_BACK, 0, 0, 0);
    case 4:
      pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      break;
    case 5:
      if (pEm->Life < 0) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM22_FP(pEm)->Gun_area = 3;
        pEm->Be_flg &= ~(BE_NO_SCA | BE_NO_PUSH);
        pEm->Routine_2++;
        break;
      }
      SET_MOTION(pEm, EM24_MOT_GET_UP_FROM_BACK, 0, 0, 0);
      pEm->Routine_3++;
    case 6:
      pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      break;
    case 7:
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      EM22_FP(pEm)->Gun_area = 3;
      pEm->Be_flg &= ~(BE_NO_SCA | BE_NO_PUSH);
      Em22_damage_after_ck(pEm);
      break;
  }
  if (pEm->Pos_y + pEm->Spd_y + 0x48 < 0) {
    pEm->Spd_y += 0x30;
    pEm->Pos_y += pEm->Spd_y;
    pEm->Pos_x += pEm->Spd_x;
    pEm->Pos_z += pEm->Spd_z;
  } else {
    pEm->Pos_y = pEm->Ground;
  }
}

static void Em22_dm_lf(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  VECTOR TmpV1;
  VECTOR TmpV2;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Snd_se_enem(EM22_SE_HURT, pEm);
      Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 0);
      pEm->Spd_x = 50;
      pEm->Spd_y = pEm->Spd_z = 0;
      Rot_vector(EM22_FP(pEm)->pTarget->Cdir_y, (SVECTOR *)&pEm->Spd_x, (SVECTOR *)&pEm->Spd_x);
      Goto01(pEm, EM22_FP(pEm)->pTarget->Cdir_y + 0x800, 128);
      pEm->Timer0 = Rnd() & 0x11;
      pEm->Atd[2].Ofs_x = -672;
      pEm->Atd[2].Ofs_z = 0;
      SET_MOTION(pEm, EM22_MOT_BLOWN_BACK, 0, 0, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      pEm->Routine_3 = 1;
    case 1:
      pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      if (EM22_FP(pEm)->Sca_ofs > -800) {
        EM22_FP(pEm)->Sca_ofs -= 40;
      }
      EM22_FP(pEm)->Gun_area = 3;
      pEm->Pos_x += pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      break;
    case 2:
      if (pEm->Life < 0) {
        pEm->Routine_2++;
        pEm->Routine_3 = 0;
        break;
      }
      if (--pEm->Timer0 > 0) {
        break;
      }
      SET_MOTION(pEm, EM24_MOT_GET_UP_FROM_BACK, 0, 3, 0);
      pEm->Timer0 = 0;
      pEm->Routine_3 = 3;
      break;
    case 3:
      pEm->Timer0++;
      if (EM22_FP(pEm)->Sca_ofs < -500) {
        EM22_FP(pEm)->Sca_ofs += 80;
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4))) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM22_FP(pEm)->Sca_ofs = -500;
        EM22_FP(pEm)->Gun_area = 3;
        Em22_damage_after_ck(pEm);
      }
      Add_speedXZ(pEm, 0);
  }
}

static void Em22_dm_lb(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Snd_se_enem(EM22_SE_HURT, pEm);
      Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 1);
      pEm->Spd_x = 100;
      pEm->Spd_y = pEm->Spd_z = 0;
      Rot_vector(EM22_FP(pEm)->pTarget->Cdir_y, (SVECTOR *)&pEm->Spd_x, (SVECTOR *)&pEm->Spd_x);
      Goto01(pEm, EM22_FP(pEm)->pTarget->Cdir_y, 128);
      pEm->Timer0 = 0;
      SET_MOTION(pEm, EM22_MOT_BLOWN_FORWARD, 0, 3, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      pEm->Routine_3 = 1;
    case 1:
      pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4));
      pEm->Timer0++;
      if (pEm->Timer0 == 4) {
        pEm->Spd_x = 50;
        pEm->Spd_y = pEm->Spd_z = 0;
        Rot_vector(EM22_FP(pEm)->pTarget->Cdir_y, (SVECTOR *)&pEm->Spd_x, (SVECTOR *)&pEm->Spd_x);
      }
      pEm->Pos_x += pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      break;
    case 2:
      if (pEm->Life < 0) {
        pEm->Routine_2++;
        pEm->Routine_3 = 0;
        break;
      }
      SET_MOTION(pEm, EM22_MOT_CROUCH_SLOW, 0, 15, 0);
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      pEm->Routine_3 = 3;
    case 3:
      if (Joint_move2(pEm, Kan, Seq, JOINT_REVERSE | JOINT_BLEND(16))) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM22_FP(pEm)->Gun_area = 3;
        Em22_damage_after_ck(pEm);
      }
  }
}

static void Em22_dm_flame(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR L_spd;

  if (pEm->Damage_flg & DMGF_FROM_BEHIND) {
    switch (pEm->Routine_3) {
      case 0:
        Snd_se_enem(EM22_SE_HURT, pEm);
        Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 1);
        pEm->Spd_x = 100;
        pEm->Spd_y = pEm->Spd_z = 0;
        Goto01(pEm, EM22_FP(pEm)->pTarget->Cdir_y, 128);
        SET_MOTION(pEm, EM22_MOT_FLINCH, 0, 3, 0);
        EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
        pEm->Routine_3 = 1;
      case 1:
        if (pEm->Spd_x > 0) {
          pEm->Spd_x -= 6;
        }
        Rot_vector(EM22_FP(pEm)->pTarget->Cdir_y, (SVECTOR *)&pEm->Spd_x, &L_spd);
        pEm->Pos_x += L_spd.vx;
        pEm->Pos_z += L_spd.vz;
        pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4));
        break;
      case 2:
        if (pEm->Life >= 0) {
          Em22_damage_after_ck(pEm);
        } else {
          SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
        }
        break;
    }
  } else {
    switch (pEm->Routine_3) {
      case 0:
        Snd_se_enem(EM22_SE_HURT, pEm);
        Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 0);
        pEm->Spd_x = 100;
        pEm->Spd_y = pEm->Spd_z = 0;
        Goto01(pEm, EM22_FP(pEm)->pTarget->Cdir_y + 0x800, 128);
        SET_MOTION(pEm, EM22_MOT_FLINCH, 0, 3, 0);
        EM22_FP(pEm)->Attribute &= ~EM22_ATTR_CROUCH;
        pEm->Routine_3 = 1;
      case 1:
        if (pEm->Spd_x > 0) {
          pEm->Spd_x -= 6;
        }
        Rot_vector(EM22_FP(pEm)->pTarget->Cdir_y, (SVECTOR *)&pEm->Spd_x, &L_spd);
        pEm->Pos_x += L_spd.vx;
        pEm->Pos_z += L_spd.vz;
        pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4));
        break;
      case 2:
        if (pEm->Life >= 0) {
          Em22_damage_after_ck(pEm);
        } else {
          SET_ROUTINE(pEm, RT_DIE, 0, 0, 0);
        }
        break;
    }
  }
}

static void Em22_dm_air(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Snd_se_enem(EM22_SE_HURT, pEm);
      Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 0);
      pEm->Spd_y = pEm->Spd_x = pEm->Spd_z = 0;
      EM22_FP(pEm)->Attribute |= EM22_ATTR_CROUCH;
      SET_MOTION(pEm, EM24_MOT_FALL_ONTO_BACK, 0, 0, 0);
      pEm->Pos_y += 0x546;
      pEm->Routine_3++;
    case 1:
      Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      pEm->Move_cnt = 0;
      if (pEm->Pos_y < EM22_FP(pEm)->Leap_y0) {
        break;
      }
      EM22_FP(pEm)->pSca_dat = 0;
      Em22_Atd_set_1(pEm);
      pEm->Be_flg &= ~BE_NO_SCA;
      pEm->Routine_3++;
      SET_MOTION(pEm, EM24_MOT_FALL_ONTO_BACK, 0, 0, 0);
    case 2:
      pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(4));
      break;
    case 3:
      if (pEm->Life < 0) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM22_FP(pEm)->Gun_area = 3;
        pEm->Be_flg &= ~(BE_NO_SCA | BE_NO_PUSH);
        pEm->Routine_2++;
        break;
      }
      SET_MOTION(pEm, EM24_MOT_GET_UP_FROM_BACK, 0, 0, 0);
      pEm->Routine_3++;
    case 4:
      pEm->Routine_3 += Joint_move2(pEm, Kan, Seq, JOINT_BLEND(1));
      break;
    case 5:
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      EM22_FP(pEm)->Gun_area = 3;
      pEm->Be_flg &= ~(BE_NO_SCA | BE_NO_PUSH);
      Em22_damage_after_ck(pEm);
      break;
  }
  if (pEm->Pos_y + pEm->Spd_y + 0x48 < EM22_FP(pEm)->Leap_y0) {
    pEm->Spd_y += 0x30;
    pEm->Pos_y += pEm->Spd_y;
    pEm->Pos_x += pEm->Spd_x;
    pEm->Pos_z += pEm->Spd_z;
  } else {
    pEm->Pos_y = EM22_FP(pEm)->Leap_y0;
  }
}

static inline void Em22_die_ck(ENEMY_WORK *pEm) {
  if (EM_FREE(pEm)[2] != 0 || pEm->Pos_y < pEm->Ground) {
    pEm->Damage_no = 5;
  } else if (Cdir_ck(pEm, PL)) {
    pEm->Damage_no = 1;
  } else {
    pEm->Damage_no = 0;
  }
}

static inline void Em22_die_parts_set(ENEMY_WORK *pEm) {
  PARTS_W *pParts;
  ulong i;

  pParts = pEm->pSin_parts_ptr;
  for (i = 0; i < 22; i++) {
    pParts[i].Be_flg |= PARTS_CULL;
  }
}

static void Em22_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_1 != DMG_HANDLED) {
    EM22_FP(pEm)->Wep_no = pEm->Routine_1;
    pEm->Routine_1 = DMG_HANDLED;
    EM_FREE(pEm)[4] = (ulong)PL;
    Em_dead_flg_on(pEm);
    Em22_die_parts_set(pEm);
    Em22_die_ck(pEm);
  }
  (*Em22_die[pEm->Damage_no])(pEm, Kan, Seq);
}

static void Em22_die_f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      Tongue_flg = 0;
      Snd_se_enem(8, pEm);
      Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 0);
      pEm->Be_flg |= BE_NO_OBA;
      pEm->Routine_2++;
    case 1:
      pEm->Routine_2 += Mot_play2_sp(pEm, EM24_MOT_FALL_BACK, 0, 0);
      if (EM22_FP(pEm)->Sca_ofs > -1000) {
        EM22_FP(pEm)->Sca_ofs -= 50;
      }
      break;
    case 2:
      pEm->Routine_2++;
    case 3:
      if (Mot_play2(pEm, EM22_MOT_DYING_ON_BACK, 15, 0)) {
        EM22_FP(pEm)->Kage_Rno = 1;
        pEm->Routine_2++;
      }
      break;
    case 5:
      break;
  }
}

static void Em22_die_b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      Snd_se_enem(8, pEm);
      Blood_move(pEm, (WEP_BLOOD *)Wep_blood_tbl[EM22_FP(pEm)->Wep_no], 1);
      pEm->Be_flg |= BE_NO_OBA;
      pEm->Routine_2++;
    case 1:
      pEm->Routine_2 += Mot_play2_sp(pEm, EM24_MOT_FALL_FORWARD, 15, 0);
      if (EM22_FP(pEm)->Sca_ofs < -100) {
        EM22_FP(pEm)->Sca_ofs += 25;
      }
      break;
    case 2:
      EM22_FP(pEm)->Kage_Rno = 1;
      pEm->Routine_2++;
      break;
    case 3:
      break;
  }
}

static void Em22_die_air(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      Em22_dm_air(pEm, Kan, Seq);
      break;
    case 1:
      Snd_se_enem(8, pEm);
      pEm->Routine_2++;
      break;
    case 2:
      if (Mot_play2(pEm, EM22_MOT_DYING_ON_BACK, 15, 0)) {
        EM22_FP(pEm)->Kage_Rno = 1;
        pEm->Routine_2++;
      }
      break;
    case 3:
      break;
  }
}

static void Em124_Pldm(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Em22_pldm_tbl[pEm->Routine_1])(pEm, Kan, Seq);
}

static void Set_esp_s(ENEMY_WORK *pEm, ulong Id, ulong Type, ulong No, long Dir_y, ulong Parts, SVECTOR *pSv) {
  PARTS_W *pP = pEm->pSin_parts_ptr;

  Esp_call(ESP_BIT(Id, Type, No), Dir_y, &pP[Parts].Workm, pSv);
}

static long Get_dir_pl(ENEMY_WORK *pEm) {
  short Dir;
  ENEMY_WORK *pPl = PL;

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pPl->Pos_x, pPl->Pos_z);
  Dir = (Dir - pEm->Cdir_y) & 0xfff;
  if (Dir > 0x800) {
    Dir = Dir - 0x1000;
  }
  return Dir;
}

static void (*Em22_routine_0[4])() = {
  Em22_Init, Em22_Move, Em22_Damage, Em22_Die,
};

static void (*Em22_mv[24])() = {
  Em22_mv00, 0, Em22_mv02, Em22_mv03, Em22_mv04, Em22_mv05, Em22_mv06, 0, Em22_mv08, Em22_mv09,
  Em22_mv0a, Em22_mv0b, Em22_mv0c, 0, Em22_mv0e, Em22_mv0f, 0, 0, 0, Em22_mv13,
  Em22_mv14, 0, 0, Em22_mv17,
};

static void (*Em22_dm[7])() = {
  Em22_dm_no, Em22_dm_s, Em22_dm_fall, Em22_dm_lf, Em22_dm_lb, Em22_dm_air, Em22_dm_flame,
};

static void (*Em22_die[6])() = {
  Em22_die_f, Em22_die_b, 0, 0, 0, Em22_die_air,
};

static void (*Em22_pldm_tbl[2])() = {0, 0};
