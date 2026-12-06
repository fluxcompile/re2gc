#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "gx_model.h"
#include "joint.h"
#include "libgte.h"
#include "msl_func.h"
#include "oba.h"
#include "pad.h"
#include "sca.h"
#include "sound.h"

/* Em27: the G embryo (crawls, leaps onto the player and bites). */

typedef struct EM27_FREE {
  short Drf_0;             /* 0x00 */
  short Drf_1;             /* 0x02 */
  short Drf_2;             /* 0x04 */
  short Drf_3;             /* 0x06 */
  short Drf_4;             /* 0x08 */
  short Drf_5;             /* 0x0A */
  short Drf_6;             /* 0x0C */
  short Drf_7;             /* 0x0E */
  short Dir_h;             /* 0x10 */
  short Hajiki;            /* 0x12 */
  ushort Etc_flg;          /* 0x14 */
} EM27_FREE;

typedef struct EM27_KAM_T {
  uchar v[4];
} EM27_KAM_T;

#define EM27_FP(pEm) ((EM27_FREE *)&(pEm)->Free)

/* EM27_FREE.Etc_flg */
#define EM27_ETC_DIE_ON_LANDING 0x1

typedef void (*EM27_FUNC)(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

void Em27_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_mv00_br(ENEMY_WORK *pEm);
void Em27_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_mv01_br(ENEMY_WORK *pEm);
void Em27_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_mv02_br(ENEMY_WORK *pEm);
void Em27_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_mv03_br(ENEMY_WORK *pEm);
void Em27_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_mv04_br(ENEMY_WORK *pEm);
void Em27_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
ulong Em27_gacha_ch(void);
void Em27_mv05_br(ENEMY_WORK *pEm);
void Em27_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_mv06_br(ENEMY_WORK *pEm);
void Em27_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_mv07_br(ENEMY_WORK *pEm);
void Em27_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_pl_on(ENEMY_WORK *pEm, ulong L, short Dir);
void Em27_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldamege_Em127(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em27_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pldie_Em127(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

EM27_FUNC Em27_routine_0[8] = {Em27_Init, Em27_Move, Em27_Damage, Em27_Die, Em27_Scenario, 0, 0, Em27_Dead};

void Em127(ENEMY_WORK *pEm) {
  Root_ck(pEm, (VECTOR *)&PL->Pos_x, 0, 0);
  if (!(G.Stop_flg & STOP_ENEMY)) {
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    Em27_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
    EM27_FP(pEm)->Drf_0 = EM27_FP(pEm)->Drf_1;
    EM27_FP(pEm)->Drf_1 = EM27_FP(pEm)->Drf_2;
    EM27_FP(pEm)->Drf_2 = EM27_FP(pEm)->Drf_3;
    EM27_FP(pEm)->Drf_3 = EM27_FP(pEm)->Drf_4;
    EM27_FP(pEm)->Drf_4 = EM27_FP(pEm)->Drf_3;
    EM27_FP(pEm)->Drf_3 = EM27_FP(pEm)->Drf_6;
    EM27_FP(pEm)->Drf_6 = EM27_FP(pEm)->Drf_7;
    EM27_FP(pEm)->Drf_7 = pEm->Cdir_y;
    Em_seq_sound(pEm);
    Oba_set_ofs(pEm, (VECTOR *)&pEm->Pos_x);
    Sca_ck_em(pEm, 0x400);
  }
}

void Em27_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  ulong i;

  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  pEm->Spd_x = 150;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  pEm->Life = (Rnd() & 1) + 1;
  pP_ptr = pEm->pSin_parts_ptr;
  pEm->Neck_flg = 0;
  pEm->Neck_no = 0;
  pEm->Spd_x = 80;
  pEm->Be_flg |= BE_BLOOD(1);
  EM27_FP(pEm)->Etc_flg = 0;
  pEm->Type |= TYPE_NO_TARGET;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -200;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 200;
  pEm->Atd[0].At_h = 200;
  pEm->Atd[0].At_d = 200;
  pEm->Atd[0].W = 200;
  pEm->Atd[0].D = 200;
  pEm->nOba = 1;
  pEm->Be_flg |= BE_NO_OBA;
  pEm->Eff_at_r = 300;
  pEm->Be_flg |= BE_JTG_LOW;
  SET_MOTION(pEm, 0, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x12c0190, 0, (VECTOR *)pEm->pSin_parts_ptr->Workm.t);
  if ((pEm->Type & 0xfff) == 0) {
    pEm->Be_flg &= ~BE_JTG_LOW;
    pEm->Type |= TYPE_SCE;
    pEm->nOba = 0;
    pEm->pKage_work->Use |= 8;
    i = 10;
    pP_ptr = pEm->pSin_parts_ptr;
    do {
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr++;
    } while (--i != 0);
  }
  if ((pEm->Type & 0xfff) == 1) {
    pEm->Routine_1 = 3;
    pEm->Routine_2 = 0;
    G.pEnemy[2]->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
    G.pEnemy[2]->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
    pEm->Be_flg &= ~BE_JTG_LOW;
    pEm->Type |= TYPE_SCE;
    pEm->nOba = 0;
    pEm->pKage_work->Use |= 8;
    pP_ptr = pEm->pSin_parts_ptr;
    i = 10;
    do {
      Texture_Move(&pP_ptr->Attribute, pEm->Tpage, 0x800000, pEm->Clut + 0x1e0);
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr++;
    } while (--i != 0);
  }
  if ((pEm->Type & 0xfff) == 2) {
    pEm->Routine_1 = 6;
    pEm->Be_flg &= ~BE_JTG_LOW;
    pP_ptr = &pEm->pSin_parts_ptr[4];
    pP_ptr->Be_flg |= PARTS_HIDE;
    pP_ptr = &pEm->pSin_parts_ptr[5];
    pP_ptr->Be_flg |= PARTS_HIDE;
    pP_ptr = &pEm->pSin_parts_ptr[6];
    pP_ptr->Be_flg |= PARTS_HIDE;
    pP_ptr = &pEm->pSin_parts_ptr[7];
    pP_ptr->Be_flg |= PARTS_HIDE;
    pP_ptr = &pEm->pSin_parts_ptr[8];
    pP_ptr->Be_flg |= PARTS_HIDE;
    pP_ptr = &pEm->pSin_parts_ptr[9];
    pP_ptr->Be_flg |= PARTS_HIDE;
    pP_ptr = &pEm->pSin_parts_ptr[1];
    pP_ptr->Be_flg |= PARTS_HIDE;
    pP_ptr = &G.pEnemy[2]->pSin_parts_ptr[4];
    Sv.vx = 0;
    Sv.vy = 50;
    Sv.vz = 0;
    ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Sv);
    pEm->Pos_x = Sv.vx + pP_ptr->Workm.t[0];
    pEm->Pos_y = Sv.vy + pP_ptr->Workm.t[1];
    pEm->Pos_z = Sv.vz + pP_ptr->Workm.t[2];
    pEm->Be_flg |= BE_SCALE;
    pEm->Size = 0x800;
    pEm->Damage_cnt = DAMAGE_LOCK;
  }
  if ((pEm->Type & 0xfff) == 3) {
    pEm->Routine_1 = 1;
    pEm->Life = (Rnd() & 1) + 2;
  }
  G.pPldamage_Em[pEm->Id - 16] = (void *)Pldamege_Em127;
  G.pPldie_Em[pEm->Id - 16] = (void *)Pldie_Em127;
}

void Em27_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em27_Move_type00(pEm, Kan, Seq);
}

void (*Em27_mv_br_type00[8])(ENEMY_WORK *pEm) = {Em27_mv00_br, Em27_mv01_br, Em27_mv02_br, Em27_mv03_br,
                                                Em27_mv04_br, Em27_mv05_br, Em27_mv06_br, Em27_mv07_br};
EM27_FUNC Em27_mv_type00[8] = {Em27_mv00, Em27_mv01, Em27_mv02, Em27_mv03,
                               Em27_mv04, Em27_mv05, Em27_mv06, Em27_mv07};

void Em27_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em27_mv_br_type00[pEm->Routine_1](pEm);
  Em27_mv_type00[pEm->Routine_1](pEm, Kan, Seq);
}

void Em27_mv00_br(ENEMY_WORK *pEm) {
}

void Em27_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Em27_mv01_br(ENEMY_WORK *pEm) {
  short Ck;
  ulong LL;

  LL = pEm->L_pl;
  Ck = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 128);
  if (LL < 3000 && Ck == 0) {
    SET_ROUTINE(pEm, 1, 2, 0, 0);
  }
}

void Em27_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Add;
  SVECTOR Sv;
  SVECTOR Sv1;
  MATRIX M;

  if (pEm->L_pl < 400 && (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK))) {
    SET_ROUTINE(pEm, 3, 1, 1, 0);
    pEm->Damage_no = 0;
    pEm->Spd_x = 0;
    Esp_call(ESP_BIT(0, 0x8, 0x1fa0), Rnd() << 4, (MATRIX *)pEm->M, 0);
    Esp_call(ESP_BIT(0, 0x8, 0x17d0), Rnd() << 4, (MATRIX *)pEm->M, 0);
    Esp_call(ESP_BIT(0, 0x8, 0x17d0), Rnd() << 4, (MATRIX *)pEm->M, 0);
    *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 7) << 8) + 9);
    pEm->Timer0 = 0;
    Rumble_pulse(1, 0);
    Rumble_set(5, 80, 0);
    return;
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      pEm->Timer0 = (Rnd() & 0x1f) + 20;
    case 1:
      pEm->Spd_x -= 10;
      if (pEm->Spd_x < 30) {
        pEm->Spd_x = 30;
      }
      if (pEm->Spd_x > 120) {
        pEm->Spd_x -= 30;
      }
      if (pEm->Timer2-- == 0) {
        pEm->Timer2 = (Rnd() & 0xf) + 10;
        pEm->Timer3 = pEm->Timer2 / 2;
      }
      if (pEm->Timer2 > pEm->Timer3) {
        pEm->Spd_x += pEm->Timer2 * 3;
      } else {
        pEm->Spd_x -= 20;
      }
      Add = Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      if (!(Rnd() & 3)) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, (Rnd() & 1) * -32);
      }
      if (Add > 0) {
        pEm->Timer1 += 4;
        if (pEm->Timer1 < -64) {
          pEm->Timer1 += 8;
        }
        if (pEm->Timer1 < -128) {
          pEm->Timer1 += 16;
        }
        if (pEm->Timer1 < -256) {
          pEm->Timer1 += 16;
        }
      }
      if (Add < 0) {
        pEm->Timer1 -= 4;
        if (pEm->Timer1 > -64) {
          pEm->Timer1 -= 8;
        }
        if (pEm->Timer1 > 128) {
          pEm->Timer1 -= 16;
        }
        if (pEm->Timer1 > 256) {
          pEm->Timer1 -= 16;
        }
      }
      pEm->Cdir_y += pEm->Timer1;
      Sv.vx = 0;
      Sv.vy = (short)EM27_FP(pEm)->Drf_0;
      Sv.vz = 0;
      RotMatrix(&Sv, &M);
      Sv.vx = pEm->Spd_x;
      Sv.vy = 0;
      Sv.vz = 0;
      ApplyMatrixSV(&M, &Sv, &Sv1);
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Pos_x += Sv1.vx;
      pEm->Pos_z += Sv1.vz;
      if (pEm->Timer0) {
        pEm->Timer0--;
      }
      if (!pEm->Timer0) {
        if (Rnd() & 1) {
          SET_ROUTINE(pEm, 1, 5, 0, 0);
          if (Rnd() & 1) {
            SET_ROUTINE(pEm, 1, 7, 0, 0);
          }
        }
        pEm->Timer0 = (Rnd() & 0x1f) + 20;
      }
      break;
  }
}

void Em27_mv02_br(ENEMY_WORK *pEm) {
}

void Em27_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 3, 0);
      pEm->Routine_2 = 1;
      pEm->Spd_y = -180;
      pEm->Spd_x += 200;
      if (pEm->Spd_x > 300) {
        pEm->Spd_x = 300;
      }
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 40);
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      Add_speedXYZ(pEm, 0, 0);
      pEm->Spd_y += pEm->Timer0 * 15;
      if (pEm->Spd_y > 0 && pEm->Timer1 == 0) {
        pEm->Timer1 = 1;
        SET_MOTION(pEm, 3, 0, 7, 0);
      }
      pEm->Timer0++;
      if (pEm->Pos_y > pEm->Ground) {
        pEm->Pos_y = pEm->Ground;
        pEm->Spd_x -= 150;
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        if (Rnd() & 1) {
          SET_ROUTINE(pEm, 1, 7, 0, 0);
        }
      }
      if (pEm->L_pl < 700 && PL->Damage_cnt == 0) {
        SET_ROUTINE(pEm, 1, 4, 0, 0);
      }
  }
}

void Em27_mv03_br(ENEMY_WORK *pEm) {
}

void Em27_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;
  SVECTOR Sv;
  SVECTOR Sv1;
  uchar Em27_mv03_tbl[8] = {4, 4, 5, 4, 5, 5, 4, 5};
  long Ck;
  PARTS_W *pP_ptr;
  ulong i;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 5;
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Sce_free0 & 1) {
        G.pEnemy[2]->Routine_0 = 8;
        G.pEnemy[2]->Routine_1 = 0;
        G.pEnemy[2]->Routine_2 = 0;
        pEm->Routine_2 = 2;
        pP_ptr = &pEm->pSin_parts_ptr[5];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[6];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[7];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[8];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr = &pEm->pSin_parts_ptr[9];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
      }
      break;
    case 2:
      if (pEm->Timer0-- == 0) {
        pEm->Move_no = Em27_mv03_tbl[Rnd() & 7];
        pEm->Hokan_flg = 7;
        pEm->Timer0 = (Rnd() & 7) + 8;
        pP_ptr = &pEm->pSin_parts_ptr[4];
        Esp_call(ESP_BIT(0, 0x1, 0x7d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      Sv0.vx = 0;
      Sv0.vy = -400;
      Sv0.vz = -200;
      ApplyMatrixSV(&G.pEnemy[2]->pSin_parts_ptr->Workm, &Sv0, &Sv0);
      pEm->Pos_x = Sv0.vx + G.pEnemy[2]->pSin_parts_ptr->Workm.t[0];
      pEm->Pos_y = Sv0.vy + G.pEnemy[2]->pSin_parts_ptr->Workm.t[1];
      pEm->Pos_z = Sv0.vz + G.pEnemy[2]->pSin_parts_ptr->Workm.t[2];
      pEm->Cdir_y = G.pEnemy[2]->Cdir_y;
      break;
    case 3:
      pP_ptr = &pEm->pSin_parts_ptr[5];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[6];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[7];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[8];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[9];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pEm->Routine_2 = 4;
      SET_MOTION(pEm, 0, 0, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 4:
      break;
    case 5:
      pEm->Routine_2 = 6;
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      pP_ptr = pEm->pSin_parts_ptr;
      i = 10;
      do {
        pP_ptr->Be_flg &= ~PARTS_HIDE;
        pP_ptr++;
      } while (--i != 0);
      pP_ptr = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT(0, 0x2, 0xfa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
    case 6:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_MOTION(pEm, 14, 0, 7, 0);
        pEm->Routine_2 = 8;
      }
      pEm->Timer0 += pEm->Spd_x;
      pEm->Timer1 += pEm->Spd_y;
      Sv0.vx = pEm->Timer0 + 100;
      Sv0.vy = pEm->Timer1;
      Sv0.vz = -100;
      ApplyMatrixSV(&G.pEnemy[2]->pSin_parts_ptr->Workm, &Sv0, &Sv0);
      pEm->Pos_x = Sv0.vx + G.pEnemy[2]->pSin_parts_ptr->Workm.t[0];
      pEm->Pos_y = Sv0.vy + G.pEnemy[2]->pSin_parts_ptr->Workm.t[1];
      pEm->Pos_z = Sv0.vz + G.pEnemy[2]->pSin_parts_ptr->Workm.t[2];
      pEm->Cdir_y = G.pEnemy[2]->Cdir_y;
      break;
    case 7:
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      Sv0.vx = pEm->Timer0 + 100;
      Sv0.vy = pEm->Timer1;
      Sv0.vz = -100;
      ApplyMatrixSV(&G.pEnemy[2]->pSin_parts_ptr->Workm, &Sv0, &Sv0);
      pEm->Pos_x = Sv0.vx + G.pEnemy[2]->pSin_parts_ptr->Workm.t[0];
      pEm->Pos_y = Sv0.vy + G.pEnemy[2]->pSin_parts_ptr->Workm.t[1];
      pEm->Pos_z = Sv0.vz + G.pEnemy[2]->pSin_parts_ptr->Workm.t[2];
      pEm->Cdir_y = G.pEnemy[2]->Cdir_y;
      break;
    case 8:
      pEm->Spd_y = 100;
      pEm->Spd_x = 300;
      pEm->Spd_z = 0;
      pEm->Timer0 = 0;
      pEm->Routine_2 = 9;
      SET_MOTION(pEm, 3, 0, 7, 0);
      pP_ptr = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT(0, 0x1, 0xfa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      Esp_call(ESP_BIT(0, 0x0, 5000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
    case 9:
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      Add_speedXYZ(pEm, 0, 0);
      pEm->Spd_y += pEm->Timer0 * 15;
      pEm->Timer0++;
      if (pEm->Pos_y > pEm->Ground) {
        pEm->Pos_y = pEm->Ground;
        pEm->Routine_2 = 10;
      }
      break;
    case 10:
      SET_MOTION(pEm, 0, 0, 15, 0);
      pEm->Routine_2 = 11;
      pEm->Spd_x = 80;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      pEm->Timer1 = 0;
      pEm->Timer2 = 0;
      pEm->Timer0 = (Rnd() & 0x1f) + 20;
    case 11:
      Goto00(pEm, pEm->Sce_free0, pEm->Sce_free1, 16);
      if (pEm->Spd_x < 60) {
        pEm->Spd_x = 60;
      }
      if (pEm->Spd_x > 150) {
        pEm->Spd_x -= 30;
      }
      if (pEm->Timer2-- == 0) {
        pEm->Timer2 = 10;
        pEm->Timer3 = pEm->Timer2 / 2;
      }
      if (pEm->Timer2 > pEm->Timer3) {
        pEm->Spd_x += pEm->Timer2 * 4;
      } else {
        pEm->Spd_x -= 40;
      }
      Ck = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 16);
      Sv.vx = 0;
      Sv.vy = (short)EM27_FP(pEm)->Drf_0;
      Sv.vz = 0;
      RotMatrix(&Sv, &M);
      Sv.vx = pEm->Spd_x;
      Sv.vy = 0;
      Sv.vz = 0;
      ApplyMatrixSV(&M, &Sv, &Sv1);
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Pos_x += Sv1.vx;
      pEm->Pos_z += Sv1.vz;
      break;
  }
}

void Em27_mv04_br(ENEMY_WORK *pEm) {
}

void Em27_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv0;
  ushort Rot;
  long x;
  long z;
  long i;
  PARTS_W *pP_ptr;
  EM27_KAM_T Em27_kam = {{0, 8, 10, 11}};

  if (pEm->Routine_2 < 9 && (G.Room_enemy_flg & ROOM_EM27_ATTACK)) {
    pEm->Routine_2 = 9;
  }
  if (pEm->Routine_2 < 9 && (PL->Damage_cnt & DAMAGE_LOCK)) {
    pEm->Routine_2 = 9;
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 7, 0, 3, 0);
      pEm->Routine_2 = 1;
      EM27_FP(pEm)->Dir_h = Direction_ck(PL->Pos_x, PL->Pos_z, pEm->Pos_x, pEm->Pos_z);
      EM27_FP(pEm)->Dir_h = (EM27_FP(pEm)->Dir_h - PL->Cdir_y) & 0xfff;
      pEm->Timer0 = 64 - ((Rnd() & 1) << 7);
      EM27_FP(pEm)->Hajiki = (Rnd() & 0x3f) + 390;
      EM27_FP(pEm)->Etc_flg &= ~EM27_ETC_DIE_ON_LANDING;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Rumble_set(8, 80, 0);
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      Em27_pl_on(pEm, 300, EM27_FP(pEm)->Dir_h + PL->Cdir_y);
      EM27_FP(pEm)->Dir_h += pEm->Timer0;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x400);
      pEm->Pos_y -= 150;
      Rot = __abs(PL->pSin_parts_ptr->Workm.t[1] + 300 - pEm->Pos_y);
      if (Rot < 300) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      pEm->Routine_2 = 3;
      pEm->Timer0 = (Rnd() & 0x1f) + 60;
      pEm->Timer1 = 4;
      pEm->Timer2 = 7;
      pEm->Timer3 = 8;
    case 3:
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      Em27_pl_on(pEm, 300, EM27_FP(pEm)->Dir_h + PL->Cdir_y);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x400);
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 4;
      }
      pEm->Pos_y -= 3;
      EM27_FP(pEm)->Dir_h += pEm->Timer1;
      pEm->Timer1 += pEm->Timer3;
      if (pEm->Timer2-- == 0) {
        pEm->Timer2 = 15;
        pEm->Timer3 *= -1;
      }
      EM27_FP(pEm)->Hajiki -= Em27_gacha_ch() * 16;
      if (EM27_FP(pEm)->Hajiki < 0) {
        pEm->Routine_2 = 9;
        pEm->Cdir_y += 0x800;
      }
      break;
    case 4:
      pEm->Timer0 = (Rnd() & 0xf) + 15;
      pEm->Routine_2 = 5;
      if (Rnd() & 1) {
        Snd_se_enem(1, pEm);
      }
      pEm->Timer3 = 0;
      Rumble_set(8, 100, 0);
    case 5:
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Timer0-- == 0) {
        if (PL->Routine_0 != 5) {
          PL->Routine_0 = 5;
          PL->Routine_1 = 0;
          PL->Routine_2 = 0;
        }
        PL->pEnemy_ptr = pEm;
        PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
        pEm->Timer3 = 0x84;
      }
      if (pEm->Timer3 & 0x80) {
        pEm->Timer3--;
        if (!(pEm->Timer3 & 0x7f)) {
          pEm->Routine_2 = 6;
        }
      }
      Em27_pl_on(pEm, 300, EM27_FP(pEm)->Dir_h + PL->Cdir_y);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x400);
      EM27_FP(pEm)->Hajiki -= Em27_gacha_ch() * 16;
      if (EM27_FP(pEm)->Hajiki < 0) {
        pEm->Routine_2 = 9;
        pEm->Cdir_y += 0x800;
      }
      break;
    case 6:
      Rot = (0x340 - EM27_FP(pEm)->Dir_h) & 0xfff;
      pEm->Timer1 = 320;
      if (Rot < 0x280) {
        pEm->Timer1 = 0;
        EM27_FP(pEm)->Dir_h = 0x200;
      }
      EM27_FP(pEm)->Dir_h -= pEm->Timer1;
      if (Rot <= 0x800) {
        EM27_FP(pEm)->Dir_h += pEm->Timer1 << 1;
      }
      pEm->Pos_y -= 200;
      Rot = __abs(PL->pSin_parts_ptr[8].Workm.t[1] - pEm->Pos_y);
      if (Rot < 200) {
        pEm->Routine_2 = 7;
      }
      Em27_pl_on(pEm, 300, EM27_FP(pEm)->Dir_h + PL->Cdir_y);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x400);
      EM27_FP(pEm)->Hajiki -= Em27_gacha_ch() * 16;
      if (EM27_FP(pEm)->Hajiki < 0) {
        pEm->Routine_2 = 9;
        pEm->Cdir_y += 0x800;
      }
      break;
    case 7:
      SET_MOTION(pEm, 8, 0, 7, 0);
      pEm->Routine_2 = 8;
      pEm->Timer0 = (Rnd() & 0xf) + 45;
      if (--pEm->Life < 0) {
        EM27_FP(pEm)->Etc_flg |= EM27_ETC_DIE_ON_LANDING;
      }
      if ((ulong)Pl_life_down(10, 0) == 2) {
        pEm->Routine_2 = 11;
        G.System_flg |= SYS_EM_KILL;
        PL->Damage_cnt |= DAMAGE_LOCK;
        break;
      }
    case 8:
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      x = PL->Pos_x;
      z = PL->Pos_z;
      PL->Pos_x = PL->pSin_parts_ptr[8].Workm.t[0];
      PL->Pos_z = PL->pSin_parts_ptr[8].Workm.t[2];
      Em27_pl_on(pEm, 350, EM27_FP(pEm)->Dir_h + PL->Cdir_y);
      PL->Pos_x = x;
      PL->Pos_z = z;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x400);
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 9;
        pEm->Cdir_y += 0x800;
      }
      if (!(pEm->Timer0 & 3) && pEm->Timer0 > 10) {
        pP_ptr = &pEm->pSin_parts_ptr[3];
        Sv0.vx = 100;
        Sv0.vy = 200;
        Sv0.vz = 0;
        Esp_call(ESP_BIT(0, 0x1, Rnd() * 2 + 1524), pEm->Cdir_y + 2560 - Rnd() * 4, &pP_ptr->Workm, &Sv0);
      }
      if (!(pEm->Timer0 & 7)) {
        Snd_se_enem(Em27_kam.v[Rnd() % 4], pEm);
        Rumble_pulse((Rnd() & 1) + 1, Rnd() & 3);
        Rumble_set((Rnd() & 3) + 2, 150, Rnd() & 3);
      }
      break;
    case 9:
      pEm->Spd_y = 100;
      pEm->Spd_x = 120;
      pEm->Spd_z = 0;
      pEm->Timer0 = 0;
      pEm->Routine_2 = 10;
      SET_MOTION(pEm, 3, 0, 0, 0);
      pEm->Cdir_y += 0x900 - Rnd() * 2;
      if (EM27_FP(pEm)->Etc_flg & EM27_ETC_DIE_ON_LANDING) {
        pEm->Cdir_y = PL->Cdir_y - 0x200 + (long)(0x100 - Rnd() * 2);
        pEm->Spd_y = 300;
        pEm->Spd_x = 200;
      }
      if (!(PL->Damage_cnt & DAMAGE_LOCK) && PL->Routine_0 == 5) {
        PL->Routine_2 = 2;
      }
      if (!(PL->Damage_cnt & DAMAGE_LOCK) && PL->Routine_0 != 5) {
        PL->Routine_0 = 5;
        PL->Routine_1 = 0;
        PL->Routine_2 = 2;
        PL->pEnemy_ptr = pEm;
        PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
        PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      }
      G.Room_enemy_flg |= ROOM_EM27_ATTACK;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    case 10:
      if (pEm->Move_cnt == 1) {
        G.Room_enemy_flg &= ~ROOM_EM27_ATTACK;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      Add_speedXYZ(pEm, 0, 0);
      pEm->Spd_y += pEm->Timer0 * 15;
      pEm->Timer0++;
      if (pEm->Pos_y > pEm->Ground) {
        pEm->Pos_y = pEm->Ground;
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        if (EM27_FP(pEm)->Etc_flg & EM27_ETC_DIE_ON_LANDING) {
          SET_ROUTINE(pEm, 3, 1, 0, 0);
          pEm->Damage_no = 0;
        }
      }
      break;
    case 11:
      SET_MOTION(pEm, 15, 0, 15, 0);
      pEm->Routine_2 = 12;
      pEm->Timer0 = 120;
      pEm->Timer1 = 250;
      PL->Damage_cnt |= DAMAGE_LOCK;
      PL->Life = -1;
      PL->Routine_2 = 4;
      pEm->Pos_y -= 100;
      pP_ptr = &pEm->pSin_parts_ptr[2];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[3];
      pP_ptr->Be_flg |= PARTS_HIDE;
      pEm->Be_flg |= BE_SCALE;
      pEm->Size = 0x1000;
      Rumble_pulse(2, 0);
      Rumble_set(3, 150, 0);
      Rumble_pulse(1, 3);
      Rumble_set(2, 150, 5);
      Rumble_pulse(2, 7);
      Rumble_set(4, 150, 9);
      Rumble_pulse(3, 12);
      Rumble_set(2, 150, 16);
      Rumble_pulse(2, 18);
      Rumble_set(4, 150, 20);
      Rumble_pulse(1, 22);
      Rumble_set(3, 150, 26);
      Rumble_pulse(3, 22);
      Rumble_set(3, 150, 31);
      Rumble_pulse(3, 29);
      Rumble_ramp(20, 200, 100, 37);
      Rumble_pulse(2, 37);
      Rumble_pulse(3, 41);
      Rumble_pulse(3, 48);
      Rumble_pulse(2, 55);
      Rumble_set(80, 140, 55);
      Rumble_pulse(5, 70);
      Rumble_set(15, 250, 75);
      Rumble_pulse(3, 90);
      Rumble_set(10, 250, 95);
      Rumble_ramp(90, 200, 0, 135);
    case 12:
      pEm->Size -= 15;
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      x = PL->Pos_x;
      z = PL->Pos_z;
      PL->Pos_x = PL->pSin_parts_ptr[8].Workm.t[0];
      PL->Pos_z = PL->pSin_parts_ptr[8].Workm.t[2];
      Em27_pl_on(pEm, pEm->Timer1, EM27_FP(pEm)->Dir_h + PL->Cdir_y);
      PL->Pos_x = x;
      PL->Pos_z = z;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x400);
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 13;
      }
      if (!(pEm->Timer0 & 3)) {
        pP_ptr = &pEm->pSin_parts_ptr[3];
        Sv0.vx = 100;
        Sv0.vy = 200;
        Sv0.vz = 0;
        Esp_call(ESP_BIT(0, 0x1, Rnd() * 2 + 3524), pEm->Cdir_y + 2560 - Rnd() * 4, &pP_ptr->Workm, &Sv0);
        Esp_call(ESP_BIT(0, 0x1, Rnd() * 2 + 1524), pEm->Cdir_y + 2560 - Rnd() * 4, &pP_ptr->Workm, &Sv0);
        Esp_call(ESP_BIT(0, 0x1, Rnd() * 2 + 1524), pEm->Cdir_y + 2560 - Rnd() * 4, &pP_ptr->Workm, &Sv0);
        if (pEm->Timer0 < 30) {
          Esp_call(ESP_BIT(0, 0x3, Rnd() * 2 + 2524), pEm->Cdir_y + 2560 - Rnd() * 4, &pP_ptr->Workm, &Sv0);
        }
      }
      if (!(pEm->Timer0 & 7)) {
        Snd_se_enem(Em27_kam.v[Rnd() % 4], pEm);
      }
      if (pEm->Timer0 == 60) {
        PL->Routine_2 = 6;
        pP_ptr = &pEm->pSin_parts_ptr[1];
        pP_ptr->Be_flg |= PARTS_HIDE;
        Snd_se_enem(4, pEm);
      }
      if (pEm->Timer0 < 60) {
        pEm->Timer1 -= 2;
        pEm->Pos_y += 5;
      }
      if (pEm->Timer0 == 5) {
        pP_ptr = &pEm->pSin_parts_ptr[3];
        Sv0.vx = 100;
        Sv0.vy = 200;
        Sv0.vz = 0;
        Esp_call(ESP_BIT(0, 0x1, 0x1f40), pEm->Cdir_y + 0x800, &pP_ptr->Workm, &Sv0);
        i = 10;
        pP_ptr = pEm->pSin_parts_ptr;
        do {
          pP_ptr->Be_flg |= PARTS_HIDE;
          pP_ptr++;
        } while (--i != 0);
        Snd_se_enem(4, pEm);
      }
      break;
    case 13:
      pEm->Routine_2 = 14;
      SET_ROUTINE(PL, 5, 0, 8, 0);
      break;
    case 14:
      break;
  }
}

ulong Em27_gacha_ch(void) {
  ulong R;
  GLOBAL *pG;

  R = 0;
  pG = &G;
  if (pG->Key_trg & KEY_MASH) {
    R++;
  }
  if (pG->Room_player_flg & ROOM_PL_WALK) {
    R++;
  }
  if (pG->Room_player_flg & ROOM_PL_WALK) {
    R += 2;
  }
  return R;
}

void Em27_mv05_br(ENEMY_WORK *pEm) {
}

void Em27_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->L_pl < 400 && (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK))) {
    SET_ROUTINE(pEm, 3, 1, 1, 0);
    pEm->Damage_no = 0;
    pEm->Spd_x = 0;
    Esp_call(ESP_BIT(0, 0x8, 0x1fa0), Rnd() << 4, (MATRIX *)pEm->M, 0);
    Esp_call(ESP_BIT(0, 0x8, 0x17d0), Rnd() << 4, (MATRIX *)pEm->M, 0);
    Esp_call(ESP_BIT(0, 0x8, 0x17d0), Rnd() << 4, (MATRIX *)pEm->M, 0);
    *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 7) << 8) + 9);
    pEm->Timer0 = 0;
    Rumble_pulse(1, 0);
    Rumble_set(5, 80, 0);
  } else {
    switch (pEm->Routine_2) {
      case 0:
        SET_MOTION(pEm, 1, 0, 15, 0);
        pEm->Routine_2 = 1;
        pEm->Timer0 = 0;
      case 1:
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x100);
        (uchar)Joint_move(pEm, Kan, Seq, 0x100);
        Add_speedXZ(pEm, 0);
        pEm->Spd_x -= pEm->Timer0 * 2;
        pEm->Timer0++;
        if (pEm->Spd_x < 0) {
          pEm->Routine_2 = 2;
          pEm->Timer0 = (Rnd() & 0x1f) + 30;
          pEm->Timer2 = 0;
        }
        break;
      case 2:
        pEm->Timer2 = 0;
        if (Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x200)) {
          pEm->Timer2 = 1;
        }
        if (!Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x20)) {
          pEm->Timer2 = 0;
        }
        if (pEm->Timer2) {
          Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x80);
        }
        (uchar)Joint_move(pEm, Kan, Seq, 0x100);
        if (pEm->Timer0-- == 0) {
          pEm->Routine_2 = 3;
          if (Rnd() & 1) {
            pEm->Routine_1 = 1;
            pEm->Routine_2 = 0;
          }
        }
        break;
      case 3:
        SET_MOTION(pEm, 0, 0, 15, 0);
        pEm->Routine_2 = 4;
        pEm->Timer1 = Rnd() + 30;
      case 4:
        (uchar)Joint_move(pEm, Kan, Seq, 0x100);
        Add_speedXZ(pEm, 0);
        Goto00(pEm, PL->Pos_x, PL->Pos_z, -8);
        pEm->Spd_x += 10;
        if (pEm->Spd_x > 100) {
          pEm->Spd_x = 100;
          SET_ROUTINE(pEm, 1, 1, 0, 0);
        }
    }
  }
}

void Em27_mv06_br(ENEMY_WORK *pEm) {
}

void Em27_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;
  ulong i;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 12, 0, 0, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 30;
      pEm->Timer2 = 90;
      i = 10;
      pP_ptr = pEm->pSin_parts_ptr;
      do {
        pP_ptr->Poly_rgb = 0xc0c0c0;
        pP_ptr++;
      } while (--i != 0);
      Snd_se_enem(7, pEm);
    case 1:
      if (pEm->Timer2 == 60) {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        pP_ptr->Be_flg &= ~PARTS_HIDE;
      }
      pP_ptr = &G.pEnemy[2]->pSin_parts_ptr[4];
      Sv.vx = pEm->Timer0;
      Sv.vy = pEm->Timer0 / 5 + 60;
      Sv.vz = 64 - (Rnd() & 0x7f);
      ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Sv);
      pEm->Pos_x = Sv.vx + pP_ptr->Workm.t[0];
      pEm->Pos_y = Sv.vy + pP_ptr->Workm.t[1];
      pEm->Pos_z = Sv.vz + pP_ptr->Workm.t[2];
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Timer0 += 5;
      if (pEm->Timer2-- == 0) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      pEm->Timer0 = 0;
      pEm->Routine_2 = 3;
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[5];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[6];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[7];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[8];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[9];
      pP_ptr->Be_flg &= ~PARTS_HIDE;
      Snd_se_enem(7, pEm);
    case 3:
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Pos_y += pEm->Timer0;
      pEm->Timer0 += 30;
      if (pEm->Pos_y > pEm->Ground) {
        pEm->Routine_2 = 4;
        pEm->Pos_y = pEm->Ground;
        pEm->nFloor = 3;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
      }
      break;
    case 4:
      SET_MOTION(pEm, 11, 0, 3, 0);
      pEm->Timer0 = (Rnd() & 0x1f) + 120;
      pEm->Routine_2 = 5;
      pEm->Be_flg |= BE_JTG_LOW;
      pEm->Timer1 = 1;
      Snd_se_enem(5, pEm);
    case 5:
      pEm->Size += 18 + pEm->Timer1 * 30;
      pEm->Timer1 *= -1;
      if (pEm->Size > 0x1000) {
        pEm->Size = 0x1000;
      }
      if (pEm->Timer0 == 60) {
        SET_MOTION(pEm, 9, 0, 3, 0);
      }
      if ((pEm->Timer0 & 0x3f) && !(Rnd() & 0x1f)) {
        Snd_se_enem(5, pEm);
      }
      pEm->Spd_x = 16 - (Rnd() & 0x1f);
      pEm->Spd_z = 16 - (Rnd() & 0x1f);
      pEm->Pos_x += pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      pEm->Cdir_y += 128 - Rnd();
      if (pEm->Timer0 < 90) {
        i = 10;
        pP_ptr = pEm->pSin_parts_ptr;
        do {
          pP_ptr->Poly_rgb -= 0x10101;
          if ((pP_ptr->Poly_rgb & 0xffffff) == 0x808080) {
            pP_ptr->Poly_rgb = 0x818181;
          }
          pP_ptr++;
        } while (--i != 0);
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x400);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Spd_x = 80;
        pEm->Be_flg &= ~BE_SCALE;
      }
      if (pEm->L_pl < 400 && (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK))) {
        SET_ROUTINE(pEm, 3, 1, 1, 0);
        pEm->Damage_no = 0;
        pEm->Spd_x = 0;
        Esp_call(ESP_BIT(0, 0x8, 0x1fa0), Rnd() << 4, (MATRIX *)pEm->M, 0);
        Esp_call(ESP_BIT(0, 0x8, 0x17d0), Rnd() << 4, (MATRIX *)pEm->M, 0);
        Esp_call(ESP_BIT(0, 0x8, 0x17d0), Rnd() << 4, (MATRIX *)pEm->M, 0);
        *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 7) << 8) + 9);
        pEm->Timer0 = 0;
        Rumble_pulse(1, 0);
        Rumble_set(5, 0x50, 0);
      }
      break;
  }
}

void Em27_mv07_br(ENEMY_WORK *pEm) {
}

void Em27_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->L_pl < 400 && (G.Room_player_flg & (ROOM_PL_RUN | ROOM_PL_WALK))) {
    SET_ROUTINE(pEm, 3, 1, 1, 0);
    pEm->Damage_no = 0;
    pEm->Spd_x = 0;
    Esp_call(ESP_BIT(0, 0x8, 0x1fa0), Rnd() << 4, (MATRIX *)pEm->M, 0);
    Esp_call(ESP_BIT(0, 0x8, 0x17d0), Rnd() << 4, (MATRIX *)pEm->M, 0);
    Esp_call(ESP_BIT(0, 0x8, 0x17d0), Rnd() << 4, (MATRIX *)pEm->M, 0);
    *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 7) << 8) + 9);
    pEm->Timer0 = 0;
    Rumble_pulse(1, 0);
    Rumble_set(5, 80, 0);
    return;
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x40);
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      pEm->Spd_x -= pEm->Timer0 * 5;
      pEm->Timer0++;
      if (pEm->Spd_x < 0) {
        pEm->Routine_2 = 2;
        pEm->Timer0 = (Rnd() & 0x1f) + 60;
        pEm->Timer2 = 0;
      }
      break;
    case 2:
      if (pEm->L_pl < 2500) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 13, 0, 7, 0);
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x100);
        break;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Spd_x = 80;
      }
      break;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Spd_x = 100;
        pEm->Spd_z = 0;
        break;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

void Em27_pl_on(ENEMY_WORK *pEm, ulong L, short Dir) {
  SVECTOR Sv0;
  MATRIX M;

  Sv0.vx = 0;
  Sv0.vy = Dir;
  Sv0.vz = 0;
  RotMatrix(&Sv0, &M);
  Sv0.vx = L;
  Sv0.vy = 0;
  Sv0.vz = 0;
  ApplyMatrixSV(&M, &Sv0, &Sv0);
  pEm->Pos_x = Sv0.vx + PL->Pos_x;
  pEm->Pos_z = Sv0.vz + PL->Pos_z;
}

void Em27_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static EM27_FUNC Em27_die[18] = {Em27_die00, Em27_die00, Em27_die00, Em27_die00, Em27_die00, Em27_die00,
                          Em27_die00, Em27_die00, Em27_die00, Em27_die00, Em27_die00, Em27_die00,
                          Em27_die00, Em27_die00, Em27_die00, Em27_die00, Em27_die00, Em27_die00};

void Em27_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em27_die[pEm->Routine_1 - 1](pEm, Kan, Seq);
}

void Em27_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  KAGE_WORK *pKage;
  SVECTOR Sv;

  pKage = pEm->pKage_work;
  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 7) << 8) + 0xf0009);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      pP_ptr = pEm->pSin_parts_ptr;
      Esp_call(ESP_BIT(0, 0x8, 0x17d0), 0, &pP_ptr->Workm, 0);
      pEm->Life = -1;
      pEm->Timer3 = 0;
      if (pEm->Routine_1 == 9 || pEm->Routine_1 == 10 || pEm->Routine_1 == 16 || pEm->Routine_1 == 17) {
        Esp_call(ESP_BIT(5, 0x4, Rnd() * 4 + 3096), (short)pEm->Cdir_y, (MATRIX *)pEm->M, 0);
        pEm->Timer3 = 1;
      }
      if (pEm->Routine_1 == 11 || pEm->Routine_1 == 14) {
        Esp_call(ESP_BIT(4, 0xf, Rnd() * 4 + 3096), (short)pEm->Cdir_y, (MATRIX *)pEm->M, 0);
        pEm->Timer3 = 1;
      }
      if (pEm->Routine_1 == 12) {
        pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      Snd_se_enem(3, pEm);
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      pEm->Spd_x -= pEm->Timer0 * 20;
      pEm->Timer0++;
      if (pEm->Spd_x < 0) {
        pEm->Routine_2 = 2;
        pEm->Timer0 = Rnd() & 7;
        i = 10;
        pP_ptr = pEm->pSin_parts_ptr;
        do {
          pP_ptr->Be_flg |= PARTS_WSCALE;
          pP_ptr->Size_x = 0x1000;
          pP_ptr->Size_y = 0x1000;
          pP_ptr->Size_z = 0x1000;
          pP_ptr++;
        } while (--i != 0);
      }
      break;
    case 2:
      if (pEm->Timer0 == 30 || pEm->Timer0 == 60) {
        pEm->Move_no++;
        pEm->Hokan_flg = 7;
      }
      pEm->Timer0++;
      if (!(pEm->Timer0 & 0x1f) && !pEm->Timer3) {
        pP_ptr = pEm->pSin_parts_ptr;
        Sv.vx = (Rnd() >> 1) + 64;
        Sv.vy = 200;
        Sv.vz = 64 - (Rnd() >> 1);
        Esp_call(ESP_BIT(0, 0x8, 0x5f4), Rnd() << 4, &pP_ptr->Workm, &Sv);
      }
      i = 10;
      pP_ptr = pEm->pSin_parts_ptr;
      do {
        pP_ptr->Size_x += 10;
        pP_ptr->Size_y -= 40;
        pP_ptr->Size_z += 10;
        pP_ptr++;
      } while (--i != 0);
      i = 10;
      pP_ptr = pEm->pSin_parts_ptr;
      if ((uchar)pP_ptr->Poly_rgb != 32) {
        do {
          pP_ptr->Poly_rgb -= 0x10001;
          pP_ptr++;
        } while (--i != 0);
        pP_ptr--;
      }
      if ((Get_le32((ulong *)&pKage->Prim[0].r0) & 0xff00) != 0x2000) {
        *(ulong *)&pKage->Prim[0].r0 -= Swap32(0x400);
        *(ulong *)&pKage->Prim[1].r0 -= Swap32(0x400);
        *(ulong *)&pKage->Prim[0].r0 += Swap32(0x30003);
        *(ulong *)&pKage->Prim[1].r0 += Swap32(0x30003);
        pKage->Half_x += 10;
        pKage->Half_z += 10;
      }
      if (pP_ptr->Size_y < 0) {
        pEm->Routine_2 = 3;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 3:
      SET_ROUTINE(pEm, 7, 0, 0, 0);
      break;
  }
  if (pEm->Pos_y < pEm->Ground) {
    pEm->Pos_y += 100;
    if (pEm->Pos_y >= pEm->Ground) {
      pEm->Pos_y = pEm->Ground;
    }
  }
}

void Em27_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Em27_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  KAGE_WORK *pKage;

  pKage = pEm->pKage_work;
  switch (pEm->Routine_1) {
    case 0:
      pEm->Life = -1;
      SET_MOTION(pEm, 9, 0, 0, 0);
      pEm->Routine_1 = 1;
      pEm->Timer0 = 0;
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
    case 1:
      pEm->Timer0++;
      if (pEm->Timer0 == 31) {
        i = 10;
        pP_ptr = pEm->pSin_parts_ptr;
        do {
          Late_set(&pP_ptr->Attribute, 1);
          pP_ptr->Attribute |= 2;
          pP_ptr->Poly_rgb -= 0x103010;
          pP_ptr++;
        } while (--i != 0);
      }
      if (pEm->Timer0 > 30) {
        i = 10;
        pP_ptr = pEm->pSin_parts_ptr;
        if ((uchar)pP_ptr->Poly_rgb) {
          do {
            pP_ptr->Poly_rgb -= 0x10001;
            pP_ptr++;
          } while (--i != 0);
        }
        pP_ptr = pEm->pSin_parts_ptr;
        i = 10;
        if (pP_ptr->Poly_rgb & 0xff00) {
          do {
            pP_ptr->Poly_rgb -= 0x100;
            pP_ptr++;
          } while (--i != 0);
        }
      }
      pP_ptr = pEm->pSin_parts_ptr;
      if (!(pP_ptr->Poly_rgb & 0xffffff)) {
        pEm->Routine_1 = 2;
      }
      break;
    case 2:
      Kill_enemy_work(pEm);
      pKage->Use = 0;
      break;
  }
}

static EM27_FUNC Pldamage_Em27_tbl[1] = {Em27_pldm00};

void Pldamege_Em127(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldamage_Em27_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

void Em27_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 7, 0);
      pEm->Routine_2 = 1;
      Snd_se_stad(0x4000001, &pEm->Pos_x);
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      break;
    case 2:
      SET_MOTION(pEm, 4, 0, 7, 0);
      pEm->Routine_2 = 3;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
    case 3:
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, 1, 0, 0, 0);
      }
      break;
    case 4:
      SET_MOTION(pEm, 1, 0, 15, 0);
      pEm->Routine_2 = 5;
      pEm->Neck_flg = NECK_OFF;
      pP_ptr = pEm->pSin_parts_ptr;
      pP_ptr->Be_flg |= PARTS_COLOR_CH;
      COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
      COLOR_CH_FP(pP_ptr)->Color2 = 0x101010;
    case 5:
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 6:
      SET_MOTION(pEm, 2, 0, 15, 0);
      pEm->Routine_2 = 7;
      pP_ptr = &pEm->pSin_parts_ptr[8];
      pP_ptr->Be_flg |= PARTS_COLOR_CH;
      COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
      COLOR_CH_FP(pP_ptr)->Color2 = 0x101010;
    case 7:
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 8:
      SET_MOTION(pEm, 3, 0, 15, 0);
      pEm->Routine_2 = 9;
      pP_ptr = &pEm->pSin_parts_ptr[8];
      Esp_call(ESP_BIT(0, 0x2, 0x13e8), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      Esp_call(ESP_BIT(0, 0x2, 0x1000), pEm->Cdir_y + 0x800, &pP_ptr->Workm, 0);
    case 9:
      pP_ptr = &pEm->pSin_parts_ptr[8];
      if (pEm->Move_cnt < 15 && !(pEm->Move_cnt & 1)) {
        Esp_call(ESP_BIT(0, 0x0, Rnd() * 8 + 0x400), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      if (pEm->Move_cnt == 45 || pEm->Move_cnt == 48 || pEm->Move_cnt == 5) {
        Esp_call(ESP_BIT(0, 0x2, 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      break;
    case 10:
      SET_ROUTINE(pEm, 7, 0, 0, 0);
      break;
  }
}

static EM27_FUNC Pldie_Em27_tbl[1] = {0};

void Pldie_Em127(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldie_Em27_tbl[pEm->Routine_1](pEm, Kan, Seq);
}
