#include "re2.h"
#include "libgte.h"
#include "msl_func.h"
#include "oba.h"
#include "sca.h"

/* Enemy-to-enemy push-out (each enemy's hit cylinders in Atd[]). */

ulong Hit_flg;
long nOb1;
long nOb2;
extern long nOb;
long D_oba_10890;
long D_oba_10894;

ulong Oba_ck_hit(ENEMY_WORK *pEm1, ENEMY_WORK *pEm2) {
  ATD *pAtd2;
  ATD *pAtd1;
  long hosei_z;
  long hosei_x;
  long r;
  long r2;
  long y;
  long At1_r;
  long x;
  long z;
  long h;
  long At2_r;

  if ((pEm1->Be_flg | pEm2->Be_flg) & BE_NO_OBA) {
    return 0;
  }
  if (pEm1->Be_flg & pEm2->Be_flg & BE_GRAB) {
    return 0;
  }
  if (pEm2->Be_flg & BE_NO_PUSH) {
    return 0;
  }
  Hit_flg = 0;
  nOb1 = pEm1->nOba;
  pAtd1 = pEm1->Atd;
loop1:
  if (--nOb1 >= 0) {
    At1_r = pAtd1->At_w;
    nOb2 = pEm2->nOba;
    pAtd2 = pEm2->Atd;
  loop2:
    if (--nOb2 >= 0) {
      At2_r = pAtd2->At_w;
      r = At1_r + At2_r;
      x = pAtd2->X - pAtd1->X;
      if ((ulong)(r + x) <= (ulong)(r * 2)) {
        z = pAtd2->Z - pAtd1->Z;
        if ((ulong)(r + z) <= (ulong)(r * 2)) {
          r2 = SquareRoot0(x * x + z * z);
          r -= r2;
          if (r > 0) {
            h = pAtd2->At_h + pAtd1->At_h;
            y = pAtd2->Y - pAtd1->Y;
            if (y > -h && y < h) {
              r2++;
              hosei_x = x * r / r2;
              hosei_z = z * r / r2;
              y = pEm2->Old_y + pAtd2->Ofs_y - pAtd1->Y;
              if (y <= -h || y >= h) {
                if ((pEm2->Old_x < pEm1->Pos_x && pEm1->Pos_x < pEm2->Pos_x) ||
                    (pEm2->Old_x > pEm1->Pos_x && pEm1->Pos_x > pEm2->Pos_x)) {
                  hosei_x = -(x * r) / r2;
                  if (hosei_x > 0) {
                    hosei_x = At1_r * 2 - hosei_x;
                  } else {
                    hosei_x = -(At1_r * 2) - hosei_x;
                  }
                }
                if ((pEm2->Old_z < pEm1->Pos_z && pEm1->Pos_z < pEm2->Pos_z) ||
                    (pEm2->Old_z > pEm1->Pos_z && pEm1->Pos_z > pEm2->Pos_z)) {
                  hosei_z = -(z * r) / r2;
                  if (hosei_z > 0) {
                    hosei_z = At1_r * 2 - hosei_z;
                  } else {
                    hosei_z = -(At1_r * 2) - hosei_z;
                  }
                }
              }
              if (pEm1->Be_flg & BE_OBA_SOFT) {
                if (__abs(hosei_x) > 100) {
                  if (hosei_x < 0) {
                    hosei_x = -100;
                  } else {
                    hosei_z = 100;
                  }
                }
                if (__abs(hosei_z) > 100) {
                  if (hosei_z < 0) {
                    hosei_z = -100;
                  } else {
                    hosei_z = 100;
                  }
                }
              }
              pEm2->Pos_x += hosei_x;
              pEm2->Pos_z += hosei_z;
              pAtd2->X += hosei_x;
              pAtd2->Z += hosei_z;
              Hit_flg = 1;
              pEm2->At_em_no = pEm1->Work_no;
            }
          }
        }
      }
      pAtd2++;
      goto loop2;
    }
    pAtd1++;
    goto loop1;
  }
  return Hit_flg;
}

ulong Em_hit_ck_cylinder(SVECTOR *pV, ulong R, ulong H) {
  ENEMY_WORK **ppEm;
  ENEMY_WORK *pEm;
  ATD *pAtd;
  long r;
  GLOBAL *pG;
  long x;
  long z;
  long h;
  long y;
  long r2;

  pG = &G;
  for (ppEm = pG->pEnemy; ppEm != pG->ppEnemy_end; ppEm++) {
    pEm = *ppEm;
    if (!(pEm->Be_flg & BE_ACTIVE)) {
      continue;
    }
    if (pEm->Be_flg & BE_NO_OBA) {
      continue;
    }
    nOb = pEm->nOba;
    pAtd = pEm->Atd;
  loop:
    if (--nOb >= 0) {
      r = R + pAtd->At_w;
      x = pAtd->X - pV->vx;
      if ((ulong)(r + x) <= (ulong)(r * 2)) {
        z = pAtd->Z - pV->vz;
        if ((ulong)(r + z) <= (ulong)(r * 2)) {
          r2 = SquareRoot0(x * x + z * z);
          r -= r2;
          if (r > 0) {
            h = pAtd->At_h + H;
            y = pAtd->Y - pV->vy;
            if (y > -h && y < h) {
              if (pEm == (ENEMY_WORK *)&G.Player_Be_flg) {
                return 2;
              }
              return 1;
            }
          }
        }
      }
      pAtd++;
      goto loop;
    }
  }
  return 0;
}

ulong Oba_ck_only(VECTOR *pV, ENEMY_WORK *pEm1, ENEMY_WORK *pEm2) {
  long x;
  long z;
  long r;
  long h;
  long y;
  long r2;
  ATD *pA1;
  ATD *pA2;

  if ((pEm1->Be_flg | pEm2->Be_flg) & BE_NO_OBA) {
    return 0;
  }
  if (pEm1->Be_flg & pEm2->Be_flg & BE_GRAB) {
    return 0;
  }
  pA1 = &pEm1->Atd[0];
  pA2 = &pEm2->Atd[0];
  r = pA1->At_w + pA2->At_w;
  x = pA2->X - (pV->vx + pA1->Atw_x);
  z = pA2->Z - (pV->vz + pA1->Atw_z);
  if ((ulong)(x + r) > (ulong)(r * 2)) {
    return 0;
  }
  if ((ulong)(z + r) > (ulong)(r * 2)) {
    return 0;
  }
  r2 = SquareRoot0(x * x + z * z);
  if (r - r2 <= 0) {
    return 0;
  }
  h = pA2->At_h + pA1->At_h;
  y = pA2->Y - (pV->vy + pA1->Ofs_y);
  if (y <= -h || y >= h) {
    return 0;
  }
  return 1;
}

void Oba_set_ofs(ENEMY_WORK *pEm, VECTOR *pPos) {
  ulong nOba;
  ATD *pAtd;
  SVECTOR ATsvec;
  VECTOR ATvec;
  MATRIX ATmp_m;

  pAtd = pEm->Atd;
  nOba = pEm->nOba;
  while (nOba) {
    ATsvec.vy = pEm->Cdir_y;
    ATsvec.vx = ATsvec.vz = 0;
    RotMatrix(&ATsvec, &ATmp_m);
    if (pEm->Be_flg & BE_SUPER) {
      MulMatrix2(pEm->pSuper, &ATmp_m);
    }
    ATsvec.vx = pAtd->Ofs_x;
    ATsvec.vy = pAtd->Ofs_y;
    ATsvec.vz = pAtd->Ofs_z;
    ApplyMatrix(&ATmp_m, &ATsvec, &ATvec);
    pAtd->Atw_x = ATvec.vx;
    pAtd->Atw_z = ATvec.vz;
    pAtd->X = pPos->vx + ATvec.vx;
    pAtd->Y = pPos->vy + ATvec.vy;
    pAtd->Z = pPos->vz + ATvec.vz;
    pAtd++;
    nOba--;
  }
}

void Oba_ck_em(ENEMY_WORK *pEm) {
  ENEMY_WORK *pEm2;
  ENEMY_WORK **ppEm;

  Oba_set_ofs(pEm, (VECTOR *)&pEm->Pos_x);
  pEm->At_em_no = 0xff;
  for (ppEm = G.pEnemy; ppEm != G.ppEnemy_end; ppEm++) {
    pEm2 = *ppEm;
    if (pEm != pEm2 && pEm2->Be_flg & BE_ACTIVE) {
      Oba_ck_hit(pEm2, pEm);
    }
  }
}

void Oba_ck_em2(ENEMY_WORK *pEm) {
  ENEMY_WORK *pEm2;
  ENEMY_WORK **ppEm;
  ulong Set_bit;
  ulong Ck_bit;

  Oba_set_ofs(pEm, (VECTOR *)&pEm->Pos_x);
  pEm->At_em_no = 0xff;
  Set_bit = 0x8000;
  Ck_bit = 0;
  for (ppEm = G.pEnemy; ppEm != G.ppEnemy_end; ppEm++) {
    pEm2 = *ppEm;
    if (pEm != pEm2 && pEm2->Be_flg & BE_ACTIVE && Oba_ck_hit(pEm2, pEm)) {
      Ck_bit |= Set_bit;
    }
    Set_bit >>= 1;
  }
  pEm->At_em_flg = Ck_bit;
}

void Sca_ck_em(ENEMY_WORK *pEm, ulong Sc_id) {
  pEm->Sca_info = 0;
  if (!(pEm->Be_flg & BE_NO_SCA) && pEm->pOn_om == 0) {
    pEm->Be_flg &= ~BE_SCA_PUSHED;
    pEm->Sca_info = Sca_ck_hit((VECTOR *)pEm->Atd, pEm->Atd[0].W, 1 << pEm->nFloor, Sc_id | 0x1000000);
    *(SCA_DATA **)pEm->pSca_hit_data = G.pSca_hit_data[0];
  }
  pEm->Sca_old_x = pEm->Atd[0].X;
  pEm->Sca_old_z = pEm->Atd[0].Z;
}

long nOb;
