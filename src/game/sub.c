#include "re2.h"
#include "byteorder.h"
#include "gc_misc.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "os_func.h"
#include "sub.h"
#include "tmd.h"

/* Small shared helpers: memory copies, TIM/TMD setup, the view and light matrices, flag bits, vector rotation,
   the enemy front position. */

void MulMatrix(MATRIX *m0, MATRIX *m1);
void Set_Light_data(long No, VECTOR *pDir, uchar *pCol);

/* A TMD as Mapping_tmd sees it: objects of 0x1C bytes whose primitives alternate between 16 and 12 bytes. */
typedef struct SUB_TMD_PRIM4 {
  ushort pad0;
  ushort Tpage;
  ushort pad4;
  ushort Clut;
  ulong pad8[2];
} SUB_TMD_PRIM4;

typedef struct SUB_TMD_PRIM3 {
  ushort pad0;
  ushort Tpage;
  ushort pad4;
  ushort Clut;
  ulong pad8;
} SUB_TMD_PRIM3;

#ifndef DOL
void Vram_clr(long a, long b, long c, long d) {
}

void Memcpy(void *pDst, void *pSrc, ulong Size) {
  memcpy(pDst, pSrc, Size);
}

void Mem_copy(void *pDst, void *pSrc, ulong Size) {
  memcpy(pDst, pSrc, Size);
}

void Memclr(ulong *p, long n) {
  do {
    *p = 0;
    p++;
    n--;
  } while (n > 0);
}

void Mapping_tim(void *pTim) {
  uchar *p;
  ulong Flag;
  ulong h;

  p = pTim;
  Flag = Load_le32(p + 4);
  p += 8;
  if (Flag & 8) {
    G.Cclut += Load_le16(p + 10);
    p += Load_le32(p);
  }
  h = Load_le16(p + 8);
  G.Ctpage += (h + 0x3f) >> 6;
}

ulong Mapping_tmd(long Mode, ulong pTmd, ulong Tpage, ulong Clut) {
  TMD *pT;
  TMD_OBJ *pO;
  ulong n;
  SUB_TMD_PRIM4 *pA;
  SUB_TMD_PRIM3 *pB;
  ulong Size;
  ulong i;

  pT = (TMD *)pTmd;
  Tmd_swap(pTmd);
  pO = pT->Obj;
  Clut <<= 6;
  Size = i = 0;
  for (; i < pT->Head.nObj; pO++, i++) {
    n = pO->nPrim;
    if (i & 1) {
      for (pA = pO->pPrim2; n != 0; n--) {
        pA->Clut += Tpage;
        pA->Tpage += Clut;
        pA++;
        Size += 16;
      }
    } else {
      for (pB = pO->pPrim2; n != 0; n--) {
        pB->Clut += Tpage;
        pB->Tpage += Clut;
        pB++;
        Size += 12;
      }
    }
  }
  DCStoreRange(pT, pT->Head.Size + Size);
  return pT->Head.Size;
}

void Set_view(long *pVp, long *pVr) {
  MATRIX Mat;
  VECTOR V;
  short Sx;
  short Cx;
  long F1;
  long F2;
  long Dx;
  long Dy;
  long Dz;

  GsWSMATRIX = GsIDMATRIX;
  Dx = pVr[0] - pVp[0];
  Dy = pVr[1] - pVp[1];
  Dz = pVr[2] - pVp[2];
  F1 = SquareRoot0(Dx * Dx + Dy * Dy + Dz * Dz);
  Sx = (Dy << 12) / F1;
  F2 = SquareRoot0(Dx * Dx + Dz * Dz);
  Cx = (F2 << 12) / F1;
  Mat = GsIDMATRIX;
  Mat.m[1][1] = Cx;
  Mat.m[2][2] = Cx;
  Mat.m[1][2] = -Sx;
  Mat.m[2][1] = Sx;
  MulMatrix(&GsWSMATRIX, &Mat);
  if (F2) {
    Sx = (Dx << 12) / F2;
    Cx = (Dz << 12) / F2;
    Mat = GsIDMATRIX;
    Mat.m[0][0] = Cx;
    Mat.m[2][2] = Cx;
    Mat.m[0][2] = -Sx;
    Mat.m[2][0] = Sx;
    MulMatrix(&GsWSMATRIX, &Mat);
  }
  V.vx = -pVp[0];
  V.vy = -pVp[1];
  V.vz = -pVp[2];
  ApplyMatrixLV(&GsWSMATRIX, &V, (VECTOR *)GsWSMATRIX.t);
}
#endif

void Set_Light_data(long No, VECTOR *pDir, uchar *pCol);

void Set_light(long *pPos) {
  LIGHT_CUT_DATA *pD;
  long i;
  long a;
  VECTOR v;
  uchar c[4];

  pD = G.pRoom->pLight + G.Cut_no;
  for (i = 0; i < 3; i++) {
    if (pD->Mode[i] == 0) {
      v.vx = (pPos[0] - pD->Pos[i][0]) >> 4;
      v.vy = (pPos[1] - pD->Pos[i][1]) >> 4;
      v.vz = (pPos[2] - pD->Pos[i][2]) >> 4;
      a = (pD->L[i] >> 4) - SquareRoot0(v.vx * v.vx + v.vz * v.vz);
      if (a < 0) {
        a = 0;
      }
      if (pD->L[i]) {
        c[0] = pD->Col[i][0] * a / (pD->L[i] >> 4);
        c[1] = pD->Col[i][1] * a / (pD->L[i] >> 4);
        c[2] = pD->Col[i][2] * a / (pD->L[i] >> 4);
      } else {
        *(long *)c = 0;
      }
      Set_Light_data(i, &v, c);
      COLORMATRIX.t[i] = 0;
    } else {
      v.vx = pD->Pos[i][0];
      v.vy = pD->Pos[i][1];
      v.vz = pD->Pos[i][2];
      Set_Light_data(i, &v, pD->Col[i]);
      COLORMATRIX.t[i] = 1;
    }
  }
}

void Set_Light_data(long No, VECTOR *pDir, uchar *pCol) {
  LIGHT_CUT_DATA *pD;
  short *pL;
  short *pC;
  VECTOR v;

  pD = G.pRoom->pLight + G.Cut_no;
  pL = LIGHTMATRIX.m[No];
  pC = &COLORMATRIX.m[0][No];
  VectorNormal(pDir, &v);
  pL[0] = pD->Mag * (v.vx * -1);
  pL[1] = pD->Mag * (v.vy * -1);
  pL[2] = pD->Mag * (v.vz * -1);
  pC[0] = pCol[0] << 4;
  pC[3] = pCol[1] << 4;
  pC[6] = pCol[2] << 4;
}

#ifndef DOL
void Flg_on(ulong *p, ulong x) {
  p[x >> 5] |= 0x80000000U >> (x & 0x1f);
}

void Flg_off(ulong *p, ulong x) {
  p[x >> 5] &= ~(ulong)(0x80000000U >> (x & 0x1f));
}

ulong Flg_ck(ulong *p, ulong x) {
  return p[x >> 5] & 0x80000000U >> (x & 0x1f);
}

void Rot_vector(short dir, SVECTOR *p, SVECTOR *q) {
  static SVECTOR Rot = {0, 0, 0, 0};
  static MATRIX Mat;

  Rot.vy = dir;
  RotMatrix(&Rot, &Mat);
  ApplyMatrixSV(&Mat, p, q);
}

void Rot_vector_super(short dir, MATRIX *pM, SVECTOR *p, SVECTOR *q) {
  static SVECTOR Rot = {0, 0, 0, 0};
  static MATRIX Mat;

  Rot.vy = dir;
  RotMatrix(&Rot, &Mat);
  MulMatrix2(pM, &Mat);
  ApplyMatrixSV(&Mat, p, q);
}

void Rot_add_matrix(long *pPos, short *pDir, MATRIX *pM, SVECTOR *Add_dir) {
  MATRIX Mat;
  MATRIX Mat2;
  SVECTOR Svec;
  VECTOR Vec;
  long sv_y;

  Mat.t[0] = pPos[0];
  Mat.t[1] = pPos[1];
  Mat.t[2] = pPos[2];
  RotMatrix(Add_dir, &Mat);
  MulMatrix2(&Mat, pM);
  MatrixNormal(pM, pM);
  sv_y = pM->m[0][2] * pM->m[0][2];
  sv_y += pM->m[1][2] * pM->m[1][2];
  sv_y += pM->m[2][2] * pM->m[2][2];
  sv_y = (pM->m[0][2] << 12) / (sv_y / 4096);
  pDir[0] = ratan2(-pM->m[1][2], pM->m[2][2]);
  pDir[1] = ratan2(sv_y, SquareRoot12(4096 - sv_y * sv_y / 4096));
  pDir[2] = 0;
  Mat.t[0] = 0;
  Mat.t[1] = 0;
  Mat.t[2] = 0;
  RotMatrix((SVECTOR *)pDir, &Mat);
  TransposeMatrix(&Mat, &Mat2);
  Svec.vx = pM->m[0][0];
  Svec.vy = pM->m[1][0];
  Svec.vz = pM->m[2][0];
  ApplyMatrix(&Mat2, &Svec, &Vec);
  pDir[2] = ratan2(Vec.vy, Vec.vx);
}

void Set_front_pos(ENEMY_WORK *pEm) {
  static SVECTOR Sv;

  Sv.vx = (pEm->Atd[0].W * 179) >> 7;
  Sv.vz = 0;
  Rot_vector(pEm->Cdir_y, &Sv, &Sv);
  pEm->Fpos_x = pEm->Pos_x + Sv.vx;
  pEm->Fpos_z = pEm->Pos_z + Sv.vz;
}
#endif

/* The current room as a number: stage (from 1) and room, with the cut in bits 16.. when Cut_flg is set. */
ulong Room_id_get(ulong Cut_flg) {
  ulong Id;

  Id = (G.Stage_no + 1) << 8;
  Id |= G.Room_no;
  if (Cut_flg) {
    Id |= G.Cut_no << 16;
  }
  return Id;
}

void Rgb_conv(void) {
}
