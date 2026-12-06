#include "re2.h"
#include "byteorder.h"
#include "joint.h"
#include "libgte.h"
#include "os_func.h"

/* Vertex-difference ("sabun") morph data: byte-order fix-up and per-frame blending. */

static inline void Sa_swap(ushort *p, ulong n) {
  ulong k;

  for (k = 0; k < n; k++) {
    p[0] = Get_le16(p);
    p[1] = Get_le16(p + 1);
    p += 2;
  }
}

void Sa_dat_set(ENEMY_WORK *pEm, ulong *pSa) {
  ulong i;
  ulong n;
  ulong *pBit;
  ulong j;
  PARTS_W *pP_ptr;
  ulong *pDat;

  pEm->pSa_dat = pBit = pDat = pSa;
  if (Get_le32(pBit)) {
    i = ((ulong *)pEm->pTmd)[-1] >> 1;
    pP_ptr = pEm->pSin_parts_ptr;
    j = 0;
    pDat += 3;
    do {
      pP_ptr->pSa_dat_head = 0;
      if (Get_le32(pBit) & (1 << j)) {
        pP_ptr->pSa_dat_head = pDat;
        n = Get_le32(pDat + 2);
        Sa_swap((ushort *)(pDat + 3), n);
        pDat += n + 3;
      }
      pP_ptr++;
      j++;
    } while (--i);
  }
}

void Sa_parts_allmv(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  long P1;
  PARTS_W *pP;
  ulong *pSa_dat_head;
  long Vnum;
  long j;
  long P0;
  ulong Data_byte;
  ulong *pTmd;
  SVECTOR *pV;
  ulong Sabun_no;
  uchar *kodata;
  ulong Data_byte1;
  PARTS_W *pO;
  short *S_dat2;
  SVECTOR *pV_or;
  short *S_dat0;
  short *S_dat_or;
  short *S_dat3;
  long k;
  ulong *link_ptr;
  ulong *ko_link_ptr;
  SVECTOR Sv;
  ulong Max_parts;
  uchar *pKo;
  long i;
  ulong Sabun_num;
  uchar P_no;
  ulong Data_no;
  ulong *pSa_dat;
  VECTOR Pos;

  Sabun_no = 1;
  pTmd = (ulong *)pP_ptr->pTmd;
  Vnum = i = pTmd[1];
  pV_or = pV = (SVECTOR *)pTmd[0];
  pSa_dat_head = pP_ptr->pSa_dat_head;
  pSa_dat = pEm->pSa_dat;
  S_dat_or = S_dat0 = (short *)((uchar *)pSa_dat + Get_le32(pSa_dat_head));
  do {
    pV->vx = (short)Get_le16(S_dat0);
    S_dat0++;
    pV->vy = (short)Get_le16(S_dat0);
    S_dat0++;
    pV->vz = (short)Get_le16(S_dat0);
    S_dat0++;
    pV++;
    i--;
  } while (i);
  Sabun_num = Get_le32(pSa_dat_head + 2) & 0xffff;
  Data_byte = Get_le32(pSa_dat_head + 1) >> 1;
  pO = pEm->pSin_parts_ptr;
  ko_link_ptr = link_ptr = pEm->pKan_t_ptr + ((Get_le32(pEm->pKan_t_ptr) & 0xffff) >> 2);
  link_ptr += pP_ptr->Parts_no;
  pKo = kodata = (uchar *)ko_link_ptr + ((Get_le32(link_ptr) & 0xffff0000) >> 16);
  S_dat2 = (short *)((uchar *)pSa_dat + Get_le32(pSa_dat + 1));
  Max_parts = Get_le32(pEm->pKan_t_ptr + 1) & 0xffff;
  P_no = pP_ptr->Parts_no;
  if (Max_parts > P_no) {
    j = i = Get_le32(link_ptr) & 0xffff;
    while (i--) {
      k = *kodata;
      pP = &pO[k];
      k *= 3;
      pP->Pos_x = (short)Get_le16(S_dat2 + k);
      pP->Pos_y = (short)Get_le16(S_dat2 + k + 1);
      pP->Pos_z = (short)Get_le16(S_dat2 + k + 2);
      kodata++;
    }
  }
  Data_byte1 = Get_le32(pSa_dat + 2);
  do {
    P1 = *(pSa_dat_head + Sabun_no + 2) >> 16;
    P0 = 0xfff - P1;
    if (P1 == 0) {
      Sabun_no++;
    } else {
      S_dat0 = S_dat_or + Data_byte * Sabun_no;
      pV = pV_or;
      i = Vnum;
      do {
        Sv.vx = (short)Get_le16(S_dat0++);
        Sv.vy = (short)Get_le16(S_dat0++);
        Sv.vz = (short)Get_le16(S_dat0);
        LoadAverageShort12(pV, &Sv, P0, P1, pV);
        i--;
        S_dat0++;
        pV++;
      } while (i);
      if (Max_parts < P_no + 1) {
        Sabun_no++;
      } else {
        kodata = pKo;
        Data_no = *(pSa_dat_head + Sabun_no + 2) & 0xffff;
        S_dat3 = (short *)((uchar *)S_dat2 + Data_byte1 * Data_no);
        i = j;
        k = *kodata;
        while (i--) {
          pP = &pO[k];
          k *= 3;
          Sv.vx = (short)Get_le16(S_dat3 + k);
          Sv.vy = (short)Get_le16(S_dat3 + k + 1);
          Sv.vz = (short)Get_le16(S_dat3 + k + 2);
          kodata++;
          k = *kodata;
          Pos.vx = Sv.vx;
          Pos.vy = Sv.vy;
          Pos.vz = Sv.vz;
          LoadAverage12((VECTOR *)&pP->Pos_x, &Pos, P0, P1, (VECTOR *)&pP->Pos_x);
        }
        Sabun_no++;
      }
    }
  } while (--Sabun_num);
  DCStoreRange(pV_or, Vnum << 3);
}

void Sa_parts_offset_allmv(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  long j;
  long P0;
  ulong *pSa_dat_head;
  PARTS_W *pP;
  short *S_dat2;
  short *S_dat3;
  ulong Max_parts;
  ulong *pSa_dat;
  ulong Sabun_no;
  ulong Data_byte1;
  ulong Data_no;
  long P1;
  PARTS_W *pO;
  ulong Sabun_num;
  long i;
  ulong h_no;
  VECTOR Pos;
  SVECTOR Sv;

  Sabun_no = 1;
  pSa_dat_head = pP_ptr->pSa_dat_head;
  pSa_dat = pEm->pSa_dat;
  pO = pEm->pSin_parts_ptr;
  S_dat2 = (short *)((uchar *)pSa_dat + Get_le32(pSa_dat + 1));
  Max_parts = Get_le32(pEm->pKan_t_ptr + 1) & 0xffff;
  if (Max_parts > pP_ptr->Parts_no + 1) {
    j = i = Max_parts;
    i--;
    h_no = 3;
    pP = pO + 1;
    while (i--) {
      pP->Pos_x = (short)Get_le16(S_dat2 + h_no);
      pP->Pos_y = (short)Get_le16(S_dat2 + h_no + 1);
      pP->Pos_z = (short)Get_le16(S_dat2 + h_no + 2);
      pP++;
      h_no += 3;
    }
  }
  Sabun_num = Get_le32(pSa_dat_head + 2) & 0xffff;
  Data_byte1 = Get_le32(pSa_dat + 2);
  do {
    P1 = *(pSa_dat_head + Sabun_no + 2) >> 16;
    P0 = 0xfff - P1;
    Data_no = *(pSa_dat_head + Sabun_no + 2) & 0xffff;
    S_dat3 = (short *)((uchar *)S_dat2 + Data_byte1 * Data_no);
    i = Max_parts - 1;
    h_no = 3;
    pP = pO + 1;
    while (i--) {
      Sv.vx = (short)Get_le16(S_dat3 + h_no);
      Sv.vy = (short)Get_le16(S_dat3 + h_no + 1);
      Sv.vz = (short)Get_le16(S_dat3 + h_no + 2);
      Pos.vx = Sv.vx;
      Pos.vy = Sv.vy;
      Pos.vz = Sv.vz;
      LoadAverage12((VECTOR *)&pP->Pos_x, &Pos, P0, P1, (VECTOR *)&pP->Pos_x);
      pP++;
      h_no += 3;
    }
    Sabun_no++;
  } while (--Sabun_num);
}

#define SA_VTX_READ                  \
  pV->vx = (short)Get_le16(S_dat0++); \
  pV->vy = (short)Get_le16(S_dat0++); \
  pV->vz = (short)Get_le16(S_dat0++); \
  pV++

void Sa_parts_vtx_morph(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong *pTmd, ulong *pSa) {
  SVECTOR *pV;
  short *S_dat0;
  long i;
  ulong Sabun_no;
  ulong *pSa_dat;
  long P1;
  ulong *link_ptr;
  long Vnum;
  SVECTOR *pV_or;
  ulong Sabun_num;
  long P0;
  ulong Data_byte;
  ulong Data_byte1;
  short *S_dat_or;
  short *S_dat2;
  ulong *ko_link_ptr;
  uchar *pKo;
  uchar *kodata;
  SVECTOR Sv;

  Sabun_no = 1;
  Vnum = i = pTmd[1];
  pV_or = pV = (SVECTOR *)pTmd[0];
  pSa_dat = pEm->pSa_dat;
  S_dat_or = S_dat0 = (short *)((uchar *)pSa_dat + Get_le32(pSa));
  do {
    SA_VTX_READ;
    SA_VTX_READ;
    SA_VTX_READ;
    SA_VTX_READ;
    SA_VTX_READ;
    i -= 5;
  } while (i);
  Sabun_num = Get_le32(pSa + 2) & 0xffff;
  Data_byte = Get_le32(pSa + 1) >> 1;
  ko_link_ptr = link_ptr = pEm->pKan_t_ptr + ((Get_le32(pEm->pKan_t_ptr) & 0xffff) >> 2);
  link_ptr += pP_ptr->Parts_no;
  kodata = pKo = (uchar *)ko_link_ptr + ((Get_le32(link_ptr) & 0xffff0000) >> 16);
  S_dat2 = (short *)((uchar *)pSa_dat + Get_le32(pSa_dat + 1));
  Data_byte1 = Get_le32(pSa_dat + 2);
  do {
    P1 = *(pSa + Sabun_no + 2) >> 16;
    P0 = 0xfff - P1;
    if (P1 == 0) {
      Sabun_no++;
    } else {
      S_dat0 = S_dat_or + Data_byte * Sabun_no;
      pV = pV_or;
      i = Vnum;
      do {
        Sv.vx = (short)Get_le16(S_dat0++);
        Sv.vy = (short)Get_le16(S_dat0++);
        Sv.vz = (short)Get_le16(S_dat0);
        S_dat0++;
        i--;
        LoadAverageShort12(pV, &Sv, P0, P1, pV);
        pV++;
      } while (i);
      Sabun_no++;
    }
  } while (--Sabun_num);
  DCStoreRange(pV_or, Vnum << 3);
}
