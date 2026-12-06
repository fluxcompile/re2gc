#include "re2.h"
#include "gc_misc.h"
#include "gx_model.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "os_func.h"
#include "sca.h"
#include "sub.h"
#include "system.h"

/* Model helpers: local matrices, part work copies and the mirror pass. */

/* Mirror weapon parts. */
typedef struct MIRROR_WEP {
  PARTS_W *pParts;        /* 0x00 */
  ulong unk4;             /* 0x04 */
  ulong unk8;             /* 0x08 */
  ulong pTmd;             /* 0x0C */
  ulong pPacket;          /* 0x10 */
  ulong pTmd2;            /* 0x14 */
  ulong pPacket2;         /* 0x18 */
  ulong pad1C;            /* 0x1C */
} MIRROR_WEP;

void Mirror_parts_hide(ENEMY_WORK *pEm);

short Bomb_tbl[2][30] = {
  {
    30, 59, 87, 114, 140, 165, 189, 212, 234, 255, 275, 294, 312, 329, 345,
    360, 374, 387, 399, 410, 420, 429, 437, 444, 450, 455, 459, 462, 464, 465,
  },
  {
    180, 354, 522, 684, 840, 990, 1134, 1272, 1404, 1530, 1650, 1764, 1872, 1974, 2070,
    2160, 2244, 2322, 2394, 2460, 2520, 2574, 2622, 2664, 2700, 2730, 2754, 2772, 2784, 2790,
  },
};
extern MIRROR_WEP Mirror_wep;

#ifndef DOL
void MulLMatrix(MATRIX *lwm, MATRIX *klwm, MATRIX *nlm) {
  MATRIX tmp;
  VECTOR vec;

  TransposeMatrix(lwm, &tmp);
  MulMatrix0(&tmp, klwm, nlm);
  vec.vx = klwm->t[0] - lwm->t[0];
  vec.vy = klwm->t[1] - lwm->t[1];
  vec.vz = klwm->t[2] - lwm->t[2];
  ApplyMatrixLV(&tmp, &vec, &vec);
  nlm->t[0] = vec.vx;
  nlm->t[1] = vec.vy;
  nlm->t[2] = vec.vz;
}

void Bomb_Parts_Sort(PARTS_W *pP) {
  long D2;
  ulong cnt0;
  ulong Tb_no;

  cnt0 = ((ushort *)pP->Free)[4] & 0x7fff;
  Tb_no = ((ushort *)pP->Free)[4] >> 15;
  D2 = Bomb_tbl[Tb_no][cnt0];
}

PARTS_W *Mirror_parts_set(ENEMY_WORK *pEm, PARTS_W *pP) {
  PARTS_W *pD;
  PARTS_W *pS;
  long n;
  ulong Size;
  long Num;

  pEm->pM_char_ptr = pP;
  pD = pP;
  pD = pD;
  pS = pEm->pSin_parts_ptr;
  n = pEm->Parts_num;
  Num = n;
  pP += n;
  Size = n * sizeof(PARTS_W);
  if (pEm->Id < 0x10) {
    Mirror_wep.pParts = pP;
    pP += 20;
    Size += 20 * sizeof(PARTS_W);
  }
  Memcpy(pD, pS, Size);
  DCStoreRange(pD, Size);
  do {
    pS++;
    pD++;
  } while (--n);
  return pP;
}

ulong Mirror_weapon_set(ENEMY_WORK *pEm, ulong Mem) {
  PARTS_W *pP;
  MIRROR_WEP *pW;

  pW = &Mirror_wep;
  pP = &pEm->pM_char_ptr[11];
  pP = pP;
  pP = pP;
  pW->unk4 = 0;
  pW->unk8 = 0;
  pW->pTmd = pP->pTmd;
  pW->pPacket = pP->pPacket;
  pW->pTmd2 = pP->pTmd2;
  pW->pPacket2 = pP->pPacket2;
  return Mem;
}

void Mirror_weapon_cp(ENEMY_WORK *pEm) {
  PARTS_W *pD;
  PARTS_W *pS;
  long n;
  MIRROR_WEP *pW;
  long Num;
  long Top;
  ulong Dummy;

  pEm = pEm;
  pEm = pEm;
  pEm = pEm;
  pEm = pEm;
  pEm = pEm;
  pW = &Mirror_wep;
  pD = pW->pParts;
  pS = &pEm->pSin_parts_ptr[11];
  Dummy = pW->unk4;
  Num = ((ulong *)pS->pTmd)[-1] >> 1;
  n = Num;
  n = n;
  n = n;
  n = n;
  n = n;
  Top = pEm->Parts_num - n;
  pD = pW->pParts;
  pS = &pEm->pSin_parts_ptr[Top];
  do {
    pD->pSuper = pS->pSuper;
    pD->pOya_parts = pS->pOya_parts;
    pS++;
    pD++;
  } while (--n);
  pD = pW->pParts;
  pS = &pEm->pSin_parts_ptr[Top];
  Dummy = pW->unk8;
  n = Num;
  do {
    pD->pTmd = pS->pTmd;
    pD->pTmd2 = pS->pTmd2;
    pD->pPacket = pS->pPacket;
    pD->pPacket2 = pS->pPacket2;
    pD->Poly_rgb = 0xf0a0a0;
    pS++;
    pD++;
  } while (--n);
  pD = pW->pParts;
  DCStoreRange(pD, Num * sizeof(PARTS_W));
  pD = &pEm->pM_char_ptr[11];
  pS = pW->pParts;
  pD->pTmd = pS->pTmd;
  pD->pTmd2 = pS->pTmd2;
  pD->pPacket = pS->pPacket;
  pD->pPacket2 = pS->pPacket2;
  DCStoreRange(pD, sizeof(PARTS_W));
}

void Parts_work_copy(ENEMY_WORK *pEm) {
  PARTS_W *pS;
  PARTS_W *pD;
  ulong n;

  pS = pEm->pSin_parts_ptr;
  pD = pEm->pM_char_ptr;
  n = pEm->Parts_num;
  do {
    pD->Be_flg = pS->Be_flg;
    *(MATRIX *)pD->M = *(MATRIX *)pS->M;
    pD->Workm = pS->Workm;
    pD->pSuper = pS->pSuper;
    pD->pOya_parts = pS->pOya_parts;
    pD->Timer0 = pS->Timer0;
    pD->Timer1 = pS->Timer1;
    pD->Timer2 = pS->Timer2;
    pD->Timer3 = pS->Timer3;
    *(SVECTOR *)&pD->Size_x = *(SVECTOR *)&pS->Size_x;
    *(SVECTOR *)&pD->Rot_x = *(SVECTOR *)&pS->Rot_x;
    *(SVECTOR *)&pD->Cdir_x = *(SVECTOR *)&pS->Cdir_x;
    *(SVECTOR *)&pD->Old_x = *(SVECTOR *)&pS->Old_x;
    ((long *)pD->Free)[0] = ((long *)pS->Free)[0];
    ((long *)pD->Free)[1] = ((long *)pS->Free)[1];
    ((long *)pD->Free)[2] = ((long *)pS->Free)[2];
    ((long *)pD->Free)[3] = ((long *)pS->Free)[3];
    ((long *)pD->Free)[4] = ((long *)pS->Free)[4];
    pD->Poly_rgb = pS->Poly_rgb;
    pS++;
    pD++;
  } while (--n);
}
#endif

uchar Mirror_in_view(RCUT *pCut, uchar Mirror_flg, long *pPos) {
  GLOBAL *pG = &G;
  long d1;
  long d0;

  Mirror_flg = Mirror_flg << 1;
  if (((*(pPos + 2 - Mirror_flg) - pG->Mirror_pos) ^ (*(pCut->View_p + 2 - Mirror_flg) - pG->Mirror_pos)) &
      0x80000000) {
    return 0;
  }
  d0 = Mirror_flg[pCut->View_p] + (pPos[Mirror_flg] - Mirror_flg[pCut->View_p]) *
                                      (*(pCut->View_p + 2 - Mirror_flg) - pG->Mirror_pos) /
                                      ((*(pPos + 2 - Mirror_flg) - pG->Mirror_pos) +
                                       (*(pCut->View_p + 2 - Mirror_flg) - pG->Mirror_pos));
  d1 = d0 - pG->Mirror_min;
  if ((ulong)d1 < (ulong)(pG->Mirror_max - pG->Mirror_min)) {
    return 1;
  } else {
    return 0;
  }
}

#ifndef DOL
void Mirror_trans(ENEMY_WORK *pEm) {
  MATRIX Mt;
  GLOBAL *pG = &G;

  if (pG->Mirror_flg == 2 || Mirror_in_view(&pG->pRoom->pRcut[G.Cut_no], pG->Mirror_flg, &pEm->Pos_x)) {
    Parts_work_copy(pEm);
    Mt = GsWSMATRIX;
    GsWSMATRIX = GsMWSMATRIX;
    Mirror_parts_hide(pEm);
    Mirror_draw_flg = 1;
    Sys_work.Draw_flg |= 0x4000;
    Joint_trans2(pEm, pEm->pSin_parts_ptr, pEm->Be_flg, &pEm->Pos_x);
    Mirror_draw_flg = 0;
    GsWSMATRIX = Mt;
  }
}

void Mirror_parts_hide(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong n;
  uchar Mirror_flg;
  RCUT *pCut;

  pP = pEm->pM_char_ptr;
  n = pEm->Parts_num;
  Mirror_flg = G.Mirror_flg;
  pCut = &G.pRoom->pRcut[G.Cut_no];
  do {
    if (pP->Be_flg & PARTS_CULL) {
      pP->Be_flg &= ~PARTS_HIDE;
      if (!Mirror_in_view(pCut, Mirror_flg, pP->Workm.t)) {
        pP->Be_flg |= PARTS_HIDE;
      }
    }
    pP++;
  } while (--n);
}

static void Mirror_view(RCUT *pCut, RCUT *pView, uchar Flg, short Pos) {
  *pView = *pCut;
  if (Flg == 1) {
    pView->View_p[0] = pCut->View_p[0] + (Pos - pCut->View_p[0]) * 2;
    pView->View_r[0] = pCut->View_r[0] + (Pos - pCut->View_r[0]) * 2;
  } else if (Flg == 0) {
    pView->View_p[2] = pCut->View_p[2] + (Pos - pCut->View_p[2]) * 2;
    pView->View_r[2] = pCut->View_r[2] + (Pos - pCut->View_r[2]) * 2;
  } else {
    pView->View_p[1] = pCut->View_p[1] + (Pos - pCut->View_p[1]) * 2;
    pView->View_r[1] = pCut->View_r[1] + (Pos - pCut->View_r[1]) * 2;
  }
}

void Mirror_matrix_set(void) {
  MATRIX M;
  MATRIX Mt;
  RCUT View;
  GLOBAL *pG = &G;

  Mirror_view(&pG->pRoom->pRcut[pG->Cut_no], &View, pG->Mirror_flg, pG->Mirror_pos);
  Mt = GsWSMATRIX;
  Set_view(View.View_p, View.View_r);
  Camera_pos_set(1, View.View_p, View.View_r);
  M = GsIDMATRIX;
  if (pG->Mirror_flg != 2) {
    M.m[0][0] = M.m[0][0] * -1;
  } else {
    M.m[1][1] = M.m[1][1] * -1;
  }
  CompMatrix(&M, &GsWSMATRIX, &GsMWSMATRIX);
  GsWSMATRIX = Mt;
}

void Late_set(void) {
}
#endif

typedef struct MD_SIZE {
  uchar W;                /* 0x0 */
  uchar H;                /* 0x1 */
} MD_SIZE;

#ifdef DOL
extern MD_SIZE Om_cell_size_tbl[];
extern uchar Om_cell_ofs_tbl[];
extern ushort Om_cell_bit_tbl[];
#else
MD_SIZE Om_cell_size_tbl[15] = {
  {8, 7},
  {2, 4},
  {2, 11},
  {2, 5},
  {11, 10},
  {2, 12},
  {3, 11},
  {2, 12},
  {3, 13},
  {3, 5},
  {1, 2},
  {1, 1},
  {3, 14},
  {4, 10},
  {4, 8},
};
uchar Om_cell_ofs_tbl[16] = {
  0x00, 0x07, 0x0b, 0x16, 0x1b, 0x25, 0x31, 0x3c, 0x48, 0x55, 0x5a, 0x5c, 0x5d, 0x6b, 0x75, 0x00,
};
ushort Om_cell_bit_tbl[125] = {
  0x3f00, 0x3e00, 0x3c00, 0x7c00, 0x7c00, 0x7c00, 0xfc00, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
  0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
  0xc000, 0xc000, 0xc000, 0x0600, 0x3fe0, 0x3fe0, 0x1f80, 0x1f80, 0x1f80, 0xff80, 0xff80, 0xf000,
  0xf000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
  0xc000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000,
  0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000, 0xc000,
  0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000,
  0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0x8000, 0x8000, 0x8000, 0xe000, 0xe000, 0xe000,
  0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xe000, 0xf000,
  0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000, 0xf000,
  0xf000, 0xf000, 0xf000, 0xf000, 0xf000,
};
#endif

typedef struct MD_HIT {
  uchar pad0[0xA];        /* 0x0 */
  short Hide;             /* 0xA */
  uchar padC[4];          /* 0xC */
} MD_HIT;

#ifndef DOL
void Om_cell_hide(OBJ_MODEL_WORK *pOm, ulong Flg) {
  VECTOR Pos;
  ulong H;
  ulong Cnt;
  ulong Dir;
  ulong W;
  long Dx;
  long Dz;
  ulong i;
  ushort *pTbl;
  ulong j;
  MD_HIT *pHit;

  Dir = pOm->Cdir_y;
  Dir = (Dir & 0xfff) >> 10;
  switch (Dir) {
  case 0:
    Dx = 0x708;
    Dz = 0x708;
    Pos.vx = pOm->M.t[0] + 0x384;
    Pos.vz = pOm->M.t[2] + 0x384;
    break;
  case 1:
    Dx = 0x708;
    Dz = -0x708;
    Pos.vx = pOm->M.t[0] + 0x384;
    Pos.vz = pOm->M.t[2] - 0x384;
    break;
  case 2:
    Dx = -0x708;
    Dz = -0x708;
    Pos.vx = pOm->M.t[0] - 0x384;
    Pos.vz = pOm->M.t[2] - 0x384;
    break;
  case 3:
    Dx = -0x708;
    Dz = 0x708;
    Pos.vx = pOm->M.t[0] - 0x384;
    Pos.vz = pOm->M.t[2] + 0x384;
    break;
  }
  if (pOm->pPacket2) {
    pHit = (MD_HIT *)pOm->pPacket2;
  } else {
    pHit = *(MD_HIT **)(pOm->pTmd2 + 0x18);
  }
  Cnt = 0;
  W = Om_cell_size_tbl[pOm->Type].W;
  H = Om_cell_size_tbl[pOm->Type].H;
  pTbl = &Om_cell_bit_tbl[Om_cell_ofs_tbl[pOm->Type]];
  switch (Dir) {
  case 0:
  case 2:
    for (i = 0; i < H; i++) {
      for (j = 0; j < W; j++) {
        if (*pTbl & (0x8000 >> j)) {
          if (Hit_ck_point4(&Pos, G.Cccut)) {
            pHit->Hide = 0;
          } else {
            pHit->Hide = 1;
          }
          Cnt++;
          pHit++;
        }
        Pos.vx += Dx;
      }
      Pos.vx -= W * Dx;
      Pos.vz += Dz;
      pTbl++;
    }
    break;
  case 1:
  case 3:
    for (i = 0; i < H; i++) {
      for (j = 0; j < W; j++) {
        if (*pTbl & (0x8000 >> j)) {
          if (Hit_ck_point4(&Pos, G.Cccut)) {
            pHit->Hide = 0;
          } else {
            pHit->Hide = 1;
          }
          Cnt++;
          pHit++;
        }
        Pos.vz += Dz;
      }
      Pos.vz -= W * Dz;
      Pos.vx += Dx;
      pTbl++;
    }
    break;
  }
  switch (Room_id_get(1)) {
  case 0x20408:
  case 0x30408:
  case 0x40408:
  case 0xa0408:
  case 0xa040a:
    break;
  }
}
#endif
