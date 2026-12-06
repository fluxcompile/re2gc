#include "player.h"
#include "em_sub.h"
#include "libgte.h"
#include "msl_func.h"
#include "sca.h"

/* Route checks: enemies find a path to their target through the room's guide blocks. */

#define PL_NECK_T ((VECTOR *)G.Player_pSin_parts_ptr[G.Player_Neck_no].Workm.t)

void kara_rootck2(uchar hontai_area, uchar target_area, short target_x, short target_z);

uchar Root_ck(ENEMY_WORK *pEm, VECTOR *Dest, uchar Dest_area, uchar Mode) {
  ulong P_area_no;
  ulong T_area_no;
  long T_x;
  long T_z;
  short *block;

  if (!(pEm->Root_ck_cnt & 0x7f)) {
    pEm->Root_ck_cnt |= 7;
  }
  pEm->Root_ck_cnt--;
  if (!(pEm->Root_ck_cnt & 0x80)) {
    pEm->Status_flg &= ~ACT_SEE_PL;
    if (!Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t, PL_NECK_T, 0x2000, 1)) {
      pEm->Status_flg |= ACT_SEE_PL;
    }
  }
  if (pEm->Type & TYPE_DIRECT) {
    pEm->Dest_x = Dest->vx;
    pEm->Dest_z = Dest->vz;
    return 2;
  }
  if (pEm->Type & TYPE_SCE) {
    return 2;
  }
  if (pEm->Root_ck_cnt & 0x80) {
    return 2;
  }
  P_area_no = (uchar)Guide_check(pEm->Pos_x, pEm->Pos_z);
  if (Dest) {
    T_x = Dest->vx;
    T_z = Dest->vz;
    T_area_no = (uchar)Guide_check(T_x, T_z);
  }
  if ((P_area_no == 0xff || T_area_no == 0xff) && !Mode) {
    return 0;
  }
  if (Mode) {
    T_area_no = Dest_area;
    block = (short *)G.pRoom->pBlock + T_area_no * 6 + 2;
    T_x = (block[0] + block[2]) >> 1;
    T_z = (block[1] + block[3]) >> 1;
  }
  if (P_area_no == T_area_no) {
    pEm->Dest_x = T_x;
    pEm->Dest_z = T_z;
    return 1;
  }
  if (!G.pEm->Root_ck_cnt) {
    kara_rootck2(P_area_no, T_area_no, (short)T_x, (short)T_z);
    return 1;
  }
  return 2;
}

uchar Rnd_area(void) {
  ulong atari_ctr;

  atari_ctr = (ushort)*(short *)G.pRoom->pBlock;
  if (atari_ctr == 0) {
    return 0xff;
  }
  atari_ctr = Rnd() % atari_ctr;
  return atari_ctr;
}

ushort Guide_check(short target_x, short target_z) {
  ushort atari_ctr;
  ushort atari_size;
  ushort *atari_ptr;

  atari_ctr = *(short *)G.pRoom->pBlock;
  atari_ptr = G.pRoom->pBlock + atari_ctr * 6 + 2;
  do {
    atari_ptr -= 6;
    atari_ctr--;
    atari_size = atari_ptr[2] - atari_ptr[0];
    if ((ushort)(target_x - atari_ptr[0]) < atari_size) {
      atari_size = atari_ptr[3] - atari_ptr[1];
      if ((ushort)(target_z - atari_ptr[1]) < atari_size) {
        return (uchar)atari_ctr;
      }
    }
  } while (atari_ctr);
  return 0xff;
}

void kara_rootck2(uchar hontai_area, uchar target_area, short target_x, short target_z) {
  short poxz_st[34];
  short MinMax[64];
  ushort tnari_st[16];
  ushort tuuka_st[16];
  ushort ll_st[16];
  uchar root[16];
  VECTOR Tv;
  VECTOR Tv0;
  VECTOR Tv1;
  uchar Sflg[16];
  ushort *tnari_pt;
  ushort *tuuka_pt;
  ushort target_bit;
  ushort *ll_pt;
  short *poxz_pt;
  uchar area_no;
  long D6;
  long D7;
  short D0;
  short D1;
  uchar deep;
  short *pBlock;
  long Min_x;
  long Min_z;
  long Max_x;
  long Max_z;
  uchar flg;
  uchar *pSf;
  uchar CkSf;
  short *pMM;
  long dest_x;
  long dest_z;
  long next_x;
  long next_z;
  ENEMY_WORK *pEm;
  long Ck;
  long Em_r_x;
  long Em_r_z;
  long Ofs;
  short *pA;
  short *pB;

  target_bit = 0;
  Ofs = 800;
  pBlock = (short *)G.pRoom->pBlock;
  pEm = G.pEm;
  target_bit |= 1 << target_area;
  tnari_pt = tnari_st;
  tuuka_pt = tuuka_st;
  ll_pt = ll_st;
  poxz_pt = poxz_st;
  pMM = MinMax;
  pSf = Sflg;
  *tuuka_pt = 1 << hontai_area;
  *tnari_pt = *(pBlock + hontai_area * 6 + 7);
  poxz_pt[0] = pEm->Pos_x;
  poxz_pt[1] = pEm->Pos_z;
  area_no = hontai_area;
  *ll_pt = 0;
  D6 = 0x7fffffff;
  root[0] = hontai_area;
  deep = 0;
  while (tnari_st[0] || tnari_pt != tnari_st) {
    if (!*tnari_pt) {
      tuuka_pt--;
      tnari_pt--;
      ll_pt--;
      poxz_pt -= 2;
      deep--;
      pMM -= 4;
      pSf--;
      area_no = root[deep];
    } else if (target_bit & *tnari_pt) {
      *tnari_pt &= ~target_bit;
      pA = pBlock + area_no * 6 + 2;
      pB = pBlock + target_area * 6 + 2;
      Max_x = pA[3] - pB[1];
      if (pA[1] - pB[3] == 0 || !Max_x) {
        D1 = pA[1];
        if (!Max_x) {
          D1 = pA[3];
        }
        Min_z = Max_z = D1;
        Min_x = pA[0];
        if (pA[0] < pB[0]) {
          Min_x = pB[0];
        }
        Max_x = pA[2];
        if (pA[2] > pB[2]) {
          Max_x = pB[2];
        }
        D0 = (Min_x + Max_x) >> 1;
        flg = 0;
      } else {
        D0 = pA[0];
        if (pA[2] - pB[0] == 0) {
          D0 = pB[0];
        }
        Min_x = Max_x = D0;
        Min_z = pA[1];
        if (pA[1] < pB[1]) {
          Min_z = pB[1];
        }
        Max_z = pA[3];
        if (pA[3] > pB[3]) {
          Max_z = pB[3];
        }
        D1 = (Min_z + Max_z) >> 1;
        flg = 1;
      }
      pMM[4] = Min_x;
      pMM[5] = Min_z;
      pMM[6] = Max_x;
      pMM[7] = Max_z;
      pSf[1] = flg;
      poxz_pt[2] = D0;
      poxz_pt[3] = D1;
      poxz_pt[4] = target_x;
      poxz_pt[5] = target_z;
      D7 = *ll_pt + SquareRoot0(((poxz_pt[0] - D0) >> 3) * ((poxz_pt[0] - D0) >> 3) +
                                ((poxz_pt[1] - D1) >> 3) * ((poxz_pt[1] - D1) >> 3)) +
           SquareRoot0(((target_x - D0) >> 3) * ((target_x - D0) >> 3) +
                       ((target_z - D1) >> 3) * ((target_z - D1) >> 3));
      root[deep + 1] = target_area;
      if (D7 < D6) {
        D6 = D7;
        area_no = root[1];
        dest_x = poxz_st[2];
        dest_z = poxz_st[3];
        Tv0.vx = MinMax[4];
        Tv0.vz = MinMax[5];
        Tv1.vx = MinMax[6];
        Tv1.vz = MinMax[7];
        CkSf = Sflg[1];
        next_x = poxz_st[4];
        next_z = poxz_st[5];
      }
    } else {
      D7 = area_no;
      for (area_no = 0; !(*tnari_pt & (1 << area_no)); area_no++) {
      }
      *tnari_pt &= ~(1 << area_no);
      ll_pt++;
      poxz_pt += 2;
      pMM += 4;
      pSf++;
      pA = pBlock + D7 * 6 + 2;
      pB = pBlock + area_no * 6 + 2;
      Max_x = pA[3] - pB[1];
      if (pA[1] - pB[3] == 0 || !Max_x) {
        D1 = pA[1];
        if (!Max_x) {
          D1 = pA[3];
        }
        Min_z = Max_z = D1;
        Min_x = pA[0];
        if (pA[0] < pB[0]) {
          Min_x = pB[0];
        }
        Max_x = pA[2];
        if (pA[2] > pB[2]) {
          Max_x = pB[2];
        }
        D0 = (Min_x + Max_x) >> 1;
        flg = 0;
      } else {
        D0 = pA[0];
        if (pA[2] - pB[0] == 0) {
          D0 = pB[0];
        }
        Min_x = Max_x = D0;
        Min_z = pA[1];
        if (pA[1] < pB[1]) {
          Min_z = pB[1];
        }
        Max_z = pA[3];
        if (pA[3] > pB[3]) {
          Max_z = pB[3];
        }
        D1 = (Min_z + Max_z) >> 1;
        flg = 1;
      }
      pMM[0] = Min_x;
      pMM[1] = Min_z;
      pMM[2] = Max_x;
      pMM[3] = Max_z;
      *pSf = flg;
      *ll_pt = ll_pt[-1] + __abs(poxz_pt[-2] - D0) + __abs(poxz_pt[-1] - D1);
      poxz_pt[0] = D0;
      poxz_pt[1] = D1;
      deep++;
      root[deep] = area_no;
      tnari_pt++;
      tuuka_pt++;
      *tuuka_pt = tuuka_pt[-1] | (1 << area_no);
      *tnari_pt = *(pBlock + area_no * 6 + 7) & ~*tuuka_pt;
    }
  }
  if (!CkSf) {
    Em_r_x = dest_z - pEm->Pos_z;
    if (Em_r_x) {
      Ck = ((dest_x - pEm->Pos_x) << 12) / Em_r_x;
    } else {
      Ck = 0x7fffffff;
    }
    if (Ck < 0) {
      Ck *= -1;
    }
    if (Ck > 10000) {
      dest_z -= Ofs;
      if (Em_r_x < 0) {
        dest_z += Ofs + Ofs;
      }
    }
    Em_r_x = Ofs;
    Em_r_z = 0;
  } else {
    Em_r_x = dest_x - pEm->Pos_x;
    if (Em_r_x) {
      Ck = ((dest_z - pEm->Pos_z) << 12) / Em_r_x;
    } else {
      Ck = 0x7fffffff;
    }
    if (Ck < 0) {
      Ck *= -1;
    }
    if (Ck > 10000) {
      dest_x -= Ofs;
      if (Em_r_x < 0) {
        dest_x += Ofs + Ofs;
      }
    }
    Em_r_x = 0;
    Em_r_z = Ofs;
  }
  Tv.vx = next_x - pEm->Pos_x;
  Tv.vy = 0;
  Tv.vz = next_z - pEm->Pos_z;
  Tv0.vx = Tv0.vx - (pEm->Pos_x - Em_r_x);
  Tv0.vy = 0;
  Tv0.vz = Tv0.vz - (pEm->Pos_z - Em_r_z);
  Tv1.vx = Tv1.vx - (pEm->Pos_x + Em_r_x);
  Tv1.vy = 0;
  Tv1.vz = Tv1.vz - (pEm->Pos_z + Em_r_z);
  OuterProduct0(&Tv0, &Tv, &Tv0);
  OuterProduct0(&Tv1, &Tv, &Tv1);
  if ((Tv0.vy & 0x80000000) != (Tv1.vy & 0x80000000)) {
    dest_x = next_x;
    dest_z = next_z;
  }
  pEm->Dest_x = dest_x;
  pEm->Dest_z = dest_z;
}
