#include "re2.h"
#include "byteorder.h"
#include "em_sub.h"
#include "esp.h"
#include "gc_misc.h"
#include "gx_model.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "sca.h"
#include "sub.h"
#include "system.h"

void ScaleMatrix(MATRIX *m, VECTOR *v);
ulong Rgb_conv(ulong Rgb);
uchar J_seq(ulong Kan_t_ptr, ulong Seq_t_ptr, ulong *pSeq_ptr, ulong Late_flg);
ulong J_seq2(ulong Kan_t_ptr, ulong Seq_t_ptr, ulong *pSeq_ptr, ulong Late_flg);
void ko_joint_trans3(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong be_flg, MATRIX *wm);
void Parts_down(PARTS_W *pP_ptr, MATRIX *wm);
void Parts_bomb(PARTS_W *pP_ptr);
void Parts_ryu(PARTS_W *pP_ptr);
void Model_color_plus(ulong *pAttr, long a, long b);

void Joint_trans2(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong Be_flg, long *pPos) {
  MATRIX M;
  VECTOR v;
  uchar i;
  long j;
  ENEMY_WORK **ppEm;

  Sys_work.Draw_flg |= 2;
  j = 0;
  for (ppEm = G.pEnemy; ppEm != G.ppEnemy_end; ppEm++) {
    if (pEm == *ppEm) {
      if (Mirror_draw_flg) {
        Gxm_char_draw_req(pEm, j, 1, 1);
      } else {
        Gxm_char_draw_req(pEm, j, 0, 0);
      }
      break;
    }
    j++;
  }
  if (Be_flg & BE_SUPER) {
    RotMatrix((SVECTOR *)&pEm->Cdir_x, &M);
    if (Be_flg & BE_SUPER_POS) {
      M.t[0] = pEm->Pos_x;
      M.t[1] = pEm->Pos_y;
      M.t[2] = pEm->Pos_z;
      CompM(pEm->pSuper, &M, (MATRIX *)pEm->M);
    } else {
      MulMatrix0(pEm->pSuper, &M, (MATRIX *)pEm->M);
    }
  } else {
    RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  }
  if (Be_flg & BE_SCALE) {
    v.vx = pEm->Size;
    v.vy = pEm->Size;
    v.vz = pEm->Size;
    ScaleMatrix((MATRIX *)pEm->M, &v);
  }
  Set_light(pP_ptr->Workm.t);
  SetColorMatrix(&COLORMATRIX);
  Light_mtx_save(pEm->Work_no);
  i = pEm->Parts_num;
  if (Hit_ck_point4((VECTOR *)pPos, G.Cccut) && !(Be_flg & BE_NO_DRAW)) {
  loop1:
    if (pP_ptr->Be_flg & PARTS_ON) {
      ko_joint_trans2(pEm, pP_ptr, pP_ptr->Be_flg, &pP_ptr->Workm);
    }
    pP_ptr++;
    if (--i) goto loop1;
  } else {
    do {
      if (pP_ptr->Be_flg & (PARTS_CULL | PARTS_NO_CULL)) {
        if (pP_ptr->Be_flg & PARTS_ON) {
          ko_joint_trans2(pEm, pP_ptr, pP_ptr->Be_flg, &pP_ptr->Workm);
        }
      } else if (pP_ptr->Be_flg & PARTS_ON) {
        ko_joint_trans3(pEm, pP_ptr, pP_ptr->Be_flg, &pP_ptr->Workm);
      }
      pP_ptr++;
    } while (--i);
  }
}

void ko_joint_trans2(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong be_flg, MATRIX *wm) {
  MATRIX m;
  MATRIX mt;
  VECTOR v;
  ulong Rgb;
  ulong Attr;
  ulong Tmd;
  ulong Tmd2;
  MATRIX *m0;
  MATRIX *m1;
  ulong *pOya;

  m0 = pP_ptr->pSuper;
  m1 = (MATRIX *)pP_ptr->M;
  pOya = pP_ptr->pOya_parts;
  if (pOya) {
    if (!(*pOya & PARTS_ON)) {
      if (*pOya & PARTS_FALL) {
        pP_ptr->Be_flg = 0;
        pP_ptr->Be_flg |= PARTS_FALL;
        return;
      }
    }
  }
  if (!(be_flg & 0x40)) {
    CompM(m0, m1, wm);
  }
  if (be_flg & 0x800) {
    *(long *)&m.m[0][0] = *(long *)&pP_ptr->M[0][0];
    *(long *)&m.m[0][2] = *(long *)&pP_ptr->M[0][2];
    *(long *)&m.m[1][1] = *(long *)&pP_ptr->M[1][1];
    *(long *)&m.m[2][0] = *(long *)&pP_ptr->M[2][0];
    *(long *)&m.m[2][2] = *(long *)&pP_ptr->M[2][2];
    m.t[0] = pP_ptr->Pos_x * ((PARTS_W *)pP_ptr->pOya_parts)->Size_x >> 12;
    m.t[1] = pP_ptr->Pos_y * ((PARTS_W *)pP_ptr->pOya_parts)->Size_y >> 12;
    m.t[2] = pP_ptr->Pos_z * ((PARTS_W *)pP_ptr->pOya_parts)->Size_z >> 12;
    CompM(m0, &m, wm);
  }
  if (be_flg & 0x20) {
    Parts_down(pP_ptr, wm);
  }
  MulMatrix0(&LIGHTMATRIX, wm, &m);
  SetLightMatrix(&m);
  if (be_flg & 0x1000) {
    Set_light(wm->t);
    MulMatrix0(&LIGHTMATRIX, wm, &m);
    SetLightMatrix(&m);
    Set_light(pEm->pSin_parts_ptr->Workm.t);
  }
  Tmd = pP_ptr->pTmd;
  Tmd2 = pP_ptr->pTmd2;
  Rgb = Rgb_conv(pP_ptr->Poly_rgb);
  Attr = pP_ptr->Attribute;
  CompMatrix(&GsWSMATRIX, wm, &m);
  if (be_flg & 0x400) {
    v.vx = pP_ptr->Size_x;
    v.vy = pP_ptr->Size_y;
    v.vz = pP_ptr->Size_z;
    ScaleMatrix(&m, &v);
  }
  if (be_flg & 0x2000) {
    v.vx = pP_ptr->Size_x;
    v.vy = pP_ptr->Size_y;
    v.vz = pP_ptr->Size_z;
    *(ulong *)&m.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&m.m[0][2] = 0;
    *(ulong *)&m.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&m.m[2][0] = 0;
    *(ulong *)&m.m[2][2] = Swap_half32(0x1000);
    ScaleMatrix(&m, &v);
    MulMatrix0(&m, wm, &m);
    m.t[0] = wm->t[0];
    m.t[1] = wm->t[1];
    m.t[2] = wm->t[2];
    CompM(&GsWSMATRIX, &m, &m);
  }
  if (be_flg & 0x8000) {
    if (!Hit_ck_point4((VECTOR *)pP_ptr->Workm.t, G.Cccut)) {
      be_flg |= 0x4000;
    }
  }
  SetRotMatrix(&m);
  SetTransMatrix(&m);
  if (pEm->Id == 0xd) {
    switch (pP_ptr->Parts_no) {
    case 0:
      break;
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 8:
    case 9:
    case 10:
      return;
    case 11:
      break;
    case 12:
    case 13:
      return;
    case 14:
      break;
    }
  }
  if (!(be_flg & 0x4000)) {
    if (!(be_flg & 0x18)) {
      if (be_flg & 0x80) {
        Model_color_plus(&pP_ptr->Attribute, *(long *)&pP_ptr->Free[0], *(long *)&pP_ptr->Free[2]);
      }
      return;
    }
    if (be_flg & 8) {
    }
    if (be_flg & 0x10) {
      ApplyMatrixLV(&GsWSMATRIX, (VECTOR *)pP_ptr->Workm.t, (VECTOR *)mt.t);
      mt.t[0] += GsWSMATRIX.t[0];
      mt.t[1] += GsWSMATRIX.t[1];
      mt.t[2] += GsWSMATRIX.t[2];
      SetRotMatrix(&GsWSMATRIX);
      SetTransMatrix(&mt);
    }
  }
  if (be_flg & 8) {
    Parts_bomb(pP_ptr);
    return;
  }
  if (be_flg & 0x10) {
    Parts_ryu(pP_ptr);
    return;
  }
}

void ko_joint_trans3(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong be_flg, MATRIX *wm) {
  MATRIX M;
  MATRIX *m0;
  MATRIX *m1;
  ulong *pOya;

  m0 = pP_ptr->pSuper;
  m1 = (MATRIX *)pP_ptr->M;
  pOya = pP_ptr->pOya_parts;
  if (pOya) {
    if (!(*pOya & PARTS_ON)) {
      if (*pOya & PARTS_FALL) {
        pP_ptr->Be_flg = PARTS_FALL;
        return;
      }
    }
  }
  if (!(be_flg & 0x40)) {
    CompM(m0, m1, wm);
  }
  if (be_flg & 0x20) {
    Parts_down(pP_ptr, wm);
  }
  CompMatrix(&GsWSMATRIX, wm, &M);
  if (be_flg & 8) {
    Parts_bomb(pP_ptr);
    return;
  }
  if (be_flg & 0x10) {
    Parts_ryu(pP_ptr);
    return;
  }
}

ulong PartsWork_set(ENEMY_WORK *pEm, ulong work_top) {
  pEm->Parts_num = ((ulong *)pEm->pTmd)[-1] >> 1;
  pEm->pSin_parts_ptr = (PARTS_W *)work_top;
  return work_top + pEm->Parts_num * sizeof(PARTS_W);
}

ulong PartsWork_link(ENEMY_WORK *pEm, ulong Packet_top, ulong *pKan_t_ptr, ulong Flg) {
  ulong parts_num;
  ulong joi_num;
  ulong parts_no;
  ulong *link_ptr;
  ulong i;
  ulong *ko_link_ptr;
  PARTS_W *pP_ptr;
  PARTS_W *oya;
  ulong t_head;
  uchar *data_ptr;
  uchar *kodata;

  parts_no = 0;
  parts_num = pEm->Parts_num;
  pP_ptr = pEm->pSin_parts_ptr;
  oya = pP_ptr;
  t_head = pEm->pTmd;
  data_ptr = (uchar *)(pKan_t_ptr + 2);
  ko_link_ptr = (ulong *)((uchar *)pKan_t_ptr + ((ulong)(ushort)Get_le32(pKan_t_ptr) >> 2 << 2));
  link_ptr = ko_link_ptr;
  joi_num = (ushort)Get_le32(pKan_t_ptr + 1);
  pP_ptr->pSuper = (MATRIX *)pEm->M;
  pP_ptr->pOya_parts = (ulong *)pEm;
  *(long *)&pEm->Super_vector.vx = 0;
  pEm->Super_vector.vz = 0;
  pEm->Super_matrix = GsIDMATRIX;
  pEm->pSuper = &pEm->Super_matrix;
  while (parts_num--) {
    *(ulong *)&pP_ptr->Workm.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->Workm.m[0][2] = 0;
    *(ulong *)&pP_ptr->Workm.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->Workm.m[2][0] = 0;
    *(ulong *)&pP_ptr->Workm.m[2][2] = Swap_half32(0x1000);
    pP_ptr->Workm.t[0] = 0;
    pP_ptr->Workm.t[1] = 0;
    pP_ptr->Workm.t[2] = 0;
    *(ulong *)&pP_ptr->M[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->M[0][2] = 0;
    *(ulong *)&pP_ptr->M[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->M[2][0] = 0;
    *(ulong *)&pP_ptr->M[2][2] = Swap_half32(0x1000);
    pP_ptr->Attribute = 0;
    pP_ptr->Poly_rgb = 0x808080;
    *(long *)&pP_ptr->Cdir_x = 0;
    pP_ptr->Cdir_z = 0;
    pP_ptr->Free[0] = 0;
    pP_ptr->Free[1] = 0;
    pP_ptr->Free[2] = 0;
    pP_ptr->Free[3] = 0;
    pP_ptr->Free[4] = 0;
    pP_ptr->Free[5] = 0;
    pP_ptr->Be_flg = PARTS_ON;
    *(short *)&pP_ptr->Workm.t[0] = 0;
    pP_ptr->Parts_no = parts_no;
    pP_ptr->pTmd = t_head;
    pP_ptr->pTmd2 = t_head + 0x1c;
    pP_ptr->pPacket = Packet_top;
    Packet_top = (ulong)Tmd_prim_copy((struct TMD_OBJ *)t_head, (uchar *)Packet_top, 0);
    pP_ptr->pPacket2 = Packet_top;
    Packet_top = (ulong)Tmd_prim_copy((struct TMD_OBJ *)(t_head + 0x1c), (uchar *)Packet_top, 1);
    pP_ptr->Old_x = (short)Get_le16(data_ptr);
    pP_ptr->Pos_x = (short)Get_le16(data_ptr);
    pP_ptr->Old_y = (short)Get_le16(data_ptr + 2);
    pP_ptr->Pos_y = (short)Get_le16(data_ptr + 2);
    pP_ptr->Old_z = (short)Get_le16(data_ptr + 2);
    pP_ptr->Pos_z = (short)Get_le16(data_ptr + 4);
    data_ptr += 6;
    if (joi_num) {
      kodata = (uchar *)ko_link_ptr + (Get_le32(link_ptr) >> 16);
      i = (ushort)Get_le32(link_ptr);
      while (i--) {
        oya[*kodata].pSuper = &pP_ptr->Workm;
        oya[*kodata].pOya_parts = (ulong *)pP_ptr;
        kodata++;
      }
      link_ptr++;
      joi_num--;
    } else {
      pP_ptr->pSuper = &GsIDMATRIX;
      pP_ptr->pOya_parts = 0;
    }
    pP_ptr++;
    parts_no++;
    t_head += 0x38;
  }
  return Packet_top;
}

void Init_Parts_work(ENEMY_WORK *pEm) {
  ulong parts_num;
  PARTS_W *pP_ptr;
  PARTS_W *oya;
  uchar *data_ptr;

  parts_num = pEm->Parts_num;
  pP_ptr = pEm->pSin_parts_ptr;
  oya = pP_ptr;
  data_ptr = (uchar *)(pEm->pKan_t_ptr + 2);
  pP_ptr->pSuper = (MATRIX *)pEm->M;
  pP_ptr->pOya_parts = (ulong *)pEm;
  *(long *)&pEm->Super_vector.vx = 0;
  pEm->Super_vector.vz = 0;
  pEm->Super_matrix = GsIDMATRIX;
  pEm->pSuper = &pEm->Super_matrix;
  while (parts_num--) {
    *(ulong *)&pP_ptr->Workm.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->Workm.m[0][2] = 0;
    *(ulong *)&pP_ptr->Workm.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->Workm.m[2][0] = 0;
    *(ulong *)&pP_ptr->Workm.m[2][2] = Swap_half32(0x1000);
    pP_ptr->Workm.t[0] = 0;
    pP_ptr->Workm.t[1] = 0;
    pP_ptr->Workm.t[2] = 0;
    *(ulong *)&pP_ptr->M[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->M[0][2] = 0;
    *(ulong *)&pP_ptr->M[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->M[2][0] = 0;
    *(ulong *)&pP_ptr->M[2][2] = Swap_half32(0x1000);
    pP_ptr->Attribute = 0;
    pP_ptr->Poly_rgb = 0x808080;
    *(long *)&pP_ptr->Cdir_x = 0;
    pP_ptr->Cdir_z = 0;
    pP_ptr->Be_flg = PARTS_ON;
    *(short *)&pP_ptr->Workm.t[0] = 0;
    pP_ptr->Free[0] = 0;
    pP_ptr->Free[1] = 0;
    pP_ptr->Free[2] = 0;
    pP_ptr->Free[3] = 0;
    pP_ptr->Free[4] = 0;
    pP_ptr->Free[5] = 0;
    pP_ptr->Old_x = (short)Get_le16(data_ptr);
    pP_ptr->Pos_x = (short)Get_le16(data_ptr);
    pP_ptr->Old_y = (short)Get_le16(data_ptr + 2);
    pP_ptr->Pos_y = (short)Get_le16(data_ptr + 2);
    pP_ptr->Old_z = (short)Get_le16(data_ptr + 4);
    pP_ptr->Pos_z = (short)Get_le16(data_ptr + 4);
    data_ptr += 6;
    pP_ptr++;
  }
}

void PartsWork_relink(ENEMY_WORK *pEm, ulong *pKan_t_ptr) {
  ulong parts_num;
  ulong joi_num;
  ulong parts_no;
  ulong *link_ptr;
  ulong i;
  PARTS_W *pP_ptr;
  PARTS_W *oya;
  ulong t_head;
  ulong *ko_link_ptr;
  uchar *data_ptr;
  uchar *kodata;

  parts_no = 0;
  parts_num = pEm->Parts_num;
  pP_ptr = pEm->pSin_parts_ptr;
  oya = pP_ptr;
  t_head = pEm->pTmd;
  data_ptr = (uchar *)(pKan_t_ptr + 2);
  ko_link_ptr = (ulong *)((uchar *)pKan_t_ptr + ((ulong)(ushort)Get_le32(pKan_t_ptr) >> 2 << 2));
  link_ptr = ko_link_ptr;
  joi_num = (ushort)Get_le32(pKan_t_ptr + 1);
  pP_ptr->pSuper = (MATRIX *)pEm->M;
  pP_ptr->pOya_parts = (ulong *)pEm;
  *(long *)&pEm->Super_vector.vx = 0;
  pEm->Super_vector.vz = 0;
  pEm->Super_matrix = GsIDMATRIX;
  pEm->pSuper = &pEm->Super_matrix;
  while (parts_num--) {
    *(ulong *)&pP_ptr->Workm.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->Workm.m[0][2] = 0;
    *(ulong *)&pP_ptr->Workm.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->Workm.m[2][0] = 0;
    *(ulong *)&pP_ptr->Workm.m[2][2] = Swap_half32(0x1000);
    pP_ptr->Workm.t[0] = 0;
    pP_ptr->Workm.t[1] = 0;
    pP_ptr->Workm.t[2] = 0;
    *(ulong *)&pP_ptr->M[0][0] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->M[0][2] = 0;
    *(ulong *)&pP_ptr->M[1][1] = Swap_half32(0x1000);
    *(ulong *)&pP_ptr->M[2][0] = 0;
    *(ulong *)&pP_ptr->M[2][2] = Swap_half32(0x1000);
    pP_ptr->Attribute = 0;
    pP_ptr->Poly_rgb = 0x808080;
    *(long *)&pP_ptr->Cdir_x = 0;
    pP_ptr->Cdir_z = 0;
    pP_ptr->Free[0] = 0;
    pP_ptr->Free[1] = 0;
    pP_ptr->Free[2] = 0;
    pP_ptr->Free[3] = 0;
    pP_ptr->Free[4] = 0;
    pP_ptr->Free[5] = 0;
    pP_ptr->Be_flg = PARTS_ON;
    *(short *)&pP_ptr->Workm.t[0] = 0;
    pP_ptr->Parts_no = parts_no;
    pP_ptr->Old_x = (short)Get_le16(data_ptr);
    pP_ptr->Pos_x = (short)Get_le16(data_ptr);
    pP_ptr->Old_y = (short)Get_le16(data_ptr + 2);
    pP_ptr->Pos_y = (short)Get_le16(data_ptr + 2);
    pP_ptr->Old_z = (short)Get_le16(data_ptr + 4);
    pP_ptr->Pos_z = (short)Get_le16(data_ptr + 4);
    data_ptr += 6;
    if (joi_num) {
      kodata = (uchar *)ko_link_ptr + (Get_le32(link_ptr) >> 16);
      i = (ushort)Get_le32(link_ptr);
      while (i--) {
        oya[*kodata].pSuper = &pP_ptr->Workm;
        oya[*kodata].pOya_parts = (ulong *)pP_ptr;
        kodata++;
      }
      link_ptr++;
      joi_num--;
    } else {
      pP_ptr->pSuper = &GsIDMATRIX;
      pP_ptr->pOya_parts = 0;
    }
    pP_ptr++;
    parts_no++;
    t_head += 0x38;
  }
}

void Parts_down(PARTS_W *pP_ptr, MATRIX *wm) {
  MATRIX M;
  MATRIX M0;
  SVECTOR Sv;
  ENEMY_WORK *pEm;
  long Ground;

  pEm = G.pEm;
  if (pP_ptr->Timer3 == 0) {
    Sv.vy = pP_ptr->Old_x;
    Sv.vx = Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv.vx = pP_ptr->Old_z;
    Sv.vy = pP_ptr->Old_y;
    ApplyMatrixSV(&M, &Sv, (SVECTOR *)&pP_ptr->Old_x);
    pP_ptr->Timer3 = 3;
    pP_ptr->Timer2 = 15;
  }
  if (pP_ptr->Timer3 > 1) {
    Ground = Sca_get_ground((VECTOR *)pP_ptr->Workm.t, 100, 0x2000, 1);
    wm->t[0] += pP_ptr->Old_x;
    wm->t[1] += (pP_ptr->Old_y += pP_ptr->Timer1);
    wm->t[2] += pP_ptr->Old_z;
    if (wm->t[1] > Ground) {
      pP_ptr->Timer3--;
      wm->t[1] = Ground;
      pP_ptr->Old_y *= -1;
      pP_ptr->Old_y >>= 2;
      pP_ptr->Old_x >>= 2;
      pP_ptr->Old_z >>= 2;
      Esp_call(ESP_BIT(ESP_BLOOD, (pEm->Be_flg & BE_BLOOD_MASK) >> 19 | Blood_clut, 0x7d0), Rnd() << 4, &pP_ptr->Workm,
          0);
      if (pP_ptr->Be_flg & PARTS_RYU) {
        pP_ptr->Be_flg |= PARTS_WSCALE;
        pP_ptr->Size_x = 7000;
        pP_ptr->Size_y = 0;
        pP_ptr->Size_z = 7000;
        pP_ptr->Timer3 = 1;
      }
      if (pP_ptr->Timer3 == 1) {
        wm->t[1] = Ground;
        pP_ptr->Be_flg &= ~PARTS_ON;
      }
    }
    if (Sca_ck_hit((VECTOR *)pP_ptr->Workm.t, 100, 1 << pP_ptr->Workm.t[1] / -1800, 0x2000)) {
      pP_ptr->Old_x >>= 2;
      pP_ptr->Old_z >>= 2;
      pP_ptr->Old_x *= -1;
      pP_ptr->Old_z *= -1;
    }
  }
  if (pP_ptr->Timer2 >= 0) {
    Sv.vx = pP_ptr->Old_x2;
    Sv.vy = pP_ptr->Old_y2;
    Sv.vz = pP_ptr->Old_z2;
    RotMatrix(&Sv, &M0);
    HMatrix(&pP_ptr->Workm, &M0, &pP_ptr->Workm, 0x1000 - (pP_ptr->Timer2 << 8));
    pP_ptr->Timer2--;
  }
}

void Parts_bomb(PARTS_W *pP_ptr) {
  MATRIX M;
  SVECTOR Sv;
  SVECTOR Sv1;

  if ((BOMB_FP(pP_ptr)->Cnt0 & 0x7fff) > 28) {
    pP_ptr->Be_flg = 0;
  } else {
    BOMB_FP(pP_ptr)->Cnt0++;
  }
  pP_ptr->Workm.t[1] += (BOMB_FP(pP_ptr)->V0_y += BOMB_FP(pP_ptr)->G);
  Sv.vy = BOMB_FP(pP_ptr)->V0_x;
  Sv.vx = Sv.vz = 0;
  RotMatrix(&Sv, &M);
  BOMB_FP(pP_ptr)->V0_z += BOMB_FP(pP_ptr)->Gxz;
  if (BOMB_FP(pP_ptr)->V0_z < 0) {
    BOMB_FP(pP_ptr)->V0_z = 0;
  }
  Sv.vx = BOMB_FP(pP_ptr)->V0_z;
  Sv.vy = 0;
  ApplyMatrixSV(&M, &Sv, &Sv1);
  pP_ptr->Workm.t[0] += Sv1.vx;
  pP_ptr->Workm.t[2] += Sv1.vz;
}

void Parts_ryu(PARTS_W *pP_ptr) {
  if (RYU_FP(pP_ptr)->R_timer & 0x7fff) {
    RYU_FP(pP_ptr)->R_timer--;
    RYU_FP(pP_ptr)->Gt3_y += RYU_FP(pP_ptr)->Gt3_gy;
    RYU_FP(pP_ptr)->Gt4_y += RYU_FP(pP_ptr)->Gt4_gy;
    if ((ushort)RYU_FP(pP_ptr)->R_timer == 0x8000) {
      pP_ptr->Be_flg |= PARTS_FLY_OFF;
      pP_ptr->Old_x = 0;
      pP_ptr->Timer3 = 0;
      pP_ptr->Old_z = 0;
      pP_ptr->Old_y = 0;
      pP_ptr->Timer1 = 30;
      pP_ptr->Old_x2 = 0;
      pP_ptr->Old_y2 = G.pEm->Cdir_y;
      pP_ptr->Old_z2 = 0x400;
    }
  }
}

void HMatrix(MATRIX *pM0, MATRIX *pM1, MATRIX *pM2, ulong Late) {
  long i;
  ulong a;

  a = 0x1000 - Late;
  for (i = 0; i < 9; i++) {
    pM2->m[0][i] = (a * pM0->m[0][i] >> 12) + (Late * pM1->m[0][i] >> 12);
  }
  MatrixNormal(pM2, pM2);
}

void Model_color_plus(ulong *pAttr, long a, long b) {
}

uchar Joint_move(ENEMY_WORK *pEm, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg) {
  ulong *seq_ptr;
  ulong f_num;

  seq_ptr = (ulong *)Seq_t_ptr + pEm->Move_no;
  pEm = pEm;
  f_num = (ushort)Get_le32(seq_ptr);
  if (Late_flg & 0xffff0000) {
    seq_ptr = (ulong *)(Get_le32(seq_ptr) >> 16) + (f_num - pEm->Move_cnt - 1);
    pEm->pNow_seq = seq_ptr = (ulong *)(Seq_t_ptr + (ulong)seq_ptr);
  } else {
    seq_ptr = (ulong *)(Get_le32(seq_ptr) >> 16) + pEm->Move_cnt;
    pEm->pNow_seq = seq_ptr = (ulong *)(Seq_t_ptr + (ulong)seq_ptr);
  }
  return J_seq(Kan_t_ptr, Seq_t_ptr, seq_ptr, Late_flg);
}

uchar J_seq(ulong Kan_t_ptr, ulong Seq_t_ptr, ulong *pSeq_ptr, ulong Late_flg) {
  VECTOR Old;
  ulong *data_ptr;
  PARTS_W *pP_ptr1;
  PARTS_W *pP_ptr;
  ulong i;
  ulong j;
  ulong hokan;
  ulong ck;
  ulong ck1;
  ulong ck2;
  long Pos_y;
  ulong f_num;
  ENEMY_WORK *pEm;
  SVECTOR *pC;
  SVECTOR *pR;

  pEm = G.pEm;
  f_num = (ushort)Get_le32((void *)(Seq_t_ptr + pEm->Move_no * 4));
  pP_ptr1 = pEm->pSin_parts_ptr;
  pP_ptr = pP_ptr1;
  data_ptr = (ulong *)(Kan_t_ptr + (Get_le32((void *)Kan_t_ptr) >> 16));
  data_ptr += (Get_le32((void *)(Kan_t_ptr + 4)) >> 18) * (Get_le32(pSeq_ptr) & 0xfff);
  Pos_y = (short)(Get_le32(data_ptr) >> 16);
  Pos_y *= pEm->Parts0_pos_y;
  pP_ptr1->Pos_x = (short)(ushort)Get_le32(data_ptr);
  pP_ptr1->Pos_y = Pos_y >> 12;
  pP_ptr1->Pos_z = (short)(ushort)Get_le32(data_ptr + 1);
  i = (ushort)Get_le32((void *)(Kan_t_ptr + 4));
  j = i;
  hokan = pEm->Hokan_flg;
  if (hokan) {
    Old.vx = pP_ptr1->Old_x;
    Old.vy = pP_ptr1->Old_y;
    Old.vz = pP_ptr1->Old_z;
    Pos_y = (Late_flg & 0xffff) * hokan;
    LoadAverage12((VECTOR *)&pP_ptr1->Pos_x, &Old, 0x1000 - Pos_y, Pos_y, (VECTOR *)&pP_ptr1->Pos_x);
  }
  pP_ptr1->Old_x = pP_ptr1->Pos_x;
  pP_ptr1->Old_y = pP_ptr1->Pos_y;
  pP_ptr1->Old_z = pP_ptr1->Pos_z;
  data_ptr += 3;
unpack:
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)(Get_le32(data_ptr) & 0xfff) | (Get_le32(data_ptr) & 0xfff000) << 4);
  pP_ptr1->Rot_z = (short)(Get_le32(data_ptr) >> 24);
  data_ptr++;
  pP_ptr1->Rot_z |= (short)((Get_le32(data_ptr) & 0xf) << 8);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff0) >> 4) | (Get_le32(data_ptr) & 0xfff0000));
  pP_ptr1->Rot_z = (short)(Get_le32(data_ptr) >> 28);
  data_ptr++;
  pP_ptr1->Rot_z |= (short)((Get_le32(data_ptr) & 0xff) << 4);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff00) >> 8) | (Get_le32(data_ptr) & 0xfff00000) >> 4);
  data_ptr++;
  pP_ptr1->Rot_z = (short)(Get_le32(data_ptr) & 0xfff);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff000) >> 12) | (Get_le32(data_ptr) & 0xff000000) >> 8);
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xf) << 24);
  pP_ptr1->Rot_z = (short)((Get_le32(data_ptr) & 0xfff0) >> 4);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff0000) >> 16) | (Get_le32(data_ptr) & 0xf0000000) >> 12);
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xff) << 20);
  pP_ptr1->Rot_z = (short)((Get_le32(data_ptr) & 0xfff00) >> 8);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)(Get_le32(data_ptr) >> 20));
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xfff) << 16);
  pP_ptr1->Rot_z = (short)((Get_le32(data_ptr) & 0xfff000) >> 12);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)(Get_le32(data_ptr) >> 24));
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((short)((Get_le32(data_ptr) & 0xf) << 8));
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xfff0) << 12);
  pP_ptr1->Rot_z = (short)((Get_le32(data_ptr) & 0xfff0000) >> 16);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)(Get_le32(data_ptr) >> 28));
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((short)((Get_le32(data_ptr) & 0xff) << 4));
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xfff00) << 8);
  pP_ptr1->Rot_z = (short)(Get_le32(data_ptr) >> 20);
  data_ptr++;
  pP_ptr1++;
  if (--i) {
    goto unpack;
  }
unpacked:
  i = j;
  pP_ptr1 = pP_ptr;
  if (!hokan) {
  copy:
    *(ulong *)&pP_ptr->Cdir_x = *(ulong *)&pP_ptr->Rot_x;
    pP_ptr->Cdir_z = pP_ptr->Rot_z;
    pP_ptr++;
    if (--j) {
      goto copy;
    }
  } else {
    pEm->Hokan_flg--;
  blend:
    *(ulong *)&pP_ptr->Cdir_x &= 0xfff0fff;
    pP_ptr->Cdir_z &= 0xfff;
    ck = pP_ptr->Rot_x - pP_ptr->Cdir_x + 0x800;
    ck1 = pP_ptr->Rot_y - pP_ptr->Cdir_y + 0x800;
    ck2 = pP_ptr->Rot_z - pP_ptr->Cdir_z + 0x800;
    if (ck > 0x1000) {
      pP_ptr->Rot_x = pP_ptr->Rot_x + (0x1000 - (!(ck & 0x8000) << 13));
    }
    if (ck1 > 0x1000) {
      pP_ptr->Rot_y = pP_ptr->Rot_y + (0x1000 - (!(ck1 & 0x8000) << 13));
    }
    if (ck2 > 0x1000) {
      pP_ptr->Rot_z = pP_ptr->Rot_z + (0x1000 - (!(ck2 & 0x8000) << 13));
    }
    pC = (SVECTOR *)&pP_ptr->Cdir_x;
    pR = (SVECTOR *)&pP_ptr->Rot_x;
    LoadAverageShort12(pC, pR, Pos_y, 0x1000 - Pos_y, pC);
    j--;
    pP_ptr++;
    if (j) {
      goto blend;
    }
  }
  do {
    if (!(pP_ptr1->Be_flg & PARTS_NOROT)) {
      RotMatrix((SVECTOR *)&pP_ptr1->Cdir_x, (MATRIX *)pP_ptr1->M);
    }
    pP_ptr1++;
  } while (--i);
  if (++pEm->Move_cnt >= f_num) {
    pEm->Move_cnt = 0;
    return 1;
  }
  return 0;
}

ulong Joint_move_p(JOINT_P *pJp, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg) {
  ulong *data_ptr;
  PARTS_W *pP_ptr1;
  ulong i;
  ulong j;
  ulong hokan;
  long Pos_y;
  ulong ck;
  ulong ck1;
  ulong ck2;
  ulong f_num;
  ENEMY_WORK *pEm;
  ulong *pSeq_ptr;
  ulong k;
  ulong Jp_flg;
  PARTS_W *pP_ptr;

  pSeq_ptr = (ulong *)Seq_t_ptr + pJp->Move_no;
  f_num = Get_le32(pSeq_ptr) & 0xffff;
  if (Late_flg & 0xffff0000) {
    pSeq_ptr = (ulong *)(Get_le32(pSeq_ptr) >> 16) + (f_num - pJp->Move_cnt - 1);
    pSeq_ptr = (ulong *)(Seq_t_ptr + (ulong)pSeq_ptr);
  } else {
    pSeq_ptr = (ulong *)(Get_le32(pSeq_ptr) >> 16) + pJp->Move_cnt;
    pSeq_ptr = (ulong *)(Seq_t_ptr + (ulong)pSeq_ptr);
  }
  pEm = G.pEm;
  f_num = (ushort)Get_le32((void *)(Seq_t_ptr + pJp->Move_no * 4));
  pP_ptr = pEm->pSin_parts_ptr;
  pP_ptr1 = pP_ptr;
  data_ptr = (ulong *)(Kan_t_ptr + (Get_le32((void *)Kan_t_ptr) >> 16));
  data_ptr += (Get_le32((void *)(Kan_t_ptr + 4)) >> 18) * (Get_le32(pSeq_ptr) & 0xfff);
  Pos_y = (short)(Get_le32(data_ptr) >> 16);
  Pos_y *= pEm->Parts0_pos_y;
  pJp->P0_m.t[1] = Pos_y >> 12;
  i = (ushort)Get_le32((void *)(Kan_t_ptr + 4));
  j = i;
  hokan = pJp->Hokan_flg;
  data_ptr += 3;
  k = pJp->P0_parts_no;
  Jp_flg = pJp->On_parts_flg;
  Pos_y = Late_flg & 0xffff;
  Pos_y = Pos_y;
  Pos_y = Pos_y;
  do {
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr->Rot_x = Swap_half32((short)(Get_le32(data_ptr) & 0xfff) | (Get_le32(data_ptr) & 0xfff000) << 4);
      pP_ptr->Rot_z = (short)(Get_le32(data_ptr) >> 24 | (Get_le32(data_ptr + 1) & 0xf) << 8);
    }
    if (k == 0) {
      k--;
      *(ulong *)&pJp->P0_sv.vx = Swap_half32((short)(Get_le32(data_ptr) & 0xfff) | (Get_le32(data_ptr) & 0xfff000) << 4);
      pJp->P0_sv.vz = (short)(Get_le32(data_ptr) >> 24 | (Get_le32(data_ptr + 1) & 0xf) << 8);
      RotMatrix(&pJp->P0_sv, &pJp->P0_m);
    }
    Jp_flg >>= 1;
    pP_ptr++;
    data_ptr++;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff0) >> 4) | (Get_le32(data_ptr) & 0xfff0000));
      pP_ptr->Rot_z = (short)(Get_le32(data_ptr) >> 28 | (Get_le32(data_ptr + 1) & 0xff) << 4);
    }
    Jp_flg >>= 1;
    data_ptr++;
    pP_ptr++;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff00) >> 8) | (Get_le32(data_ptr) & 0xfff00000) >> 4);
      pP_ptr->Rot_z = (short)(Get_le32(data_ptr + 1) & 0xfff);
    }
    Jp_flg >>= 1;
    data_ptr++;
    pP_ptr++;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff000) >> 12) | ((Get_le32(data_ptr) & 0xff000000) >> 8 | (Get_le32(data_ptr + 1) & 0xf) << 24));
      pP_ptr->Rot_z = (short)((Get_le32(data_ptr + 1) & 0xfff0) >> 4);
    }
    Jp_flg >>= 1;
    data_ptr++;
    pP_ptr++;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff0000) >> 16) | ((Get_le32(data_ptr) & 0xf0000000) >> 12 | (Get_le32(data_ptr + 1) & 0xff) << 20));
      pP_ptr->Rot_z = (short)((Get_le32(data_ptr + 1) & 0xfff00) >> 8);
    }
    Jp_flg >>= 1;
    data_ptr++;
    pP_ptr++;
    if (--i == 0) {
      break;
    }
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr->Rot_x = Swap_half32((short)(Get_le32(data_ptr) >> 20) | (Get_le32(data_ptr + 1) & 0xfff) << 16);
      pP_ptr->Rot_z = (short)((Get_le32(data_ptr + 1) & 0xfff000) >> 12);
    }
    Jp_flg >>= 1;
    data_ptr++;
    pP_ptr++;
    if (--i == 0) {
      break;
    }
    data_ptr++;
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr->Rot_x = Swap_half32((Get_le32(data_ptr) & 0xfff0) << 12 | (short)(Get_le32(data_ptr - 1) >> 24 | (Get_le32(data_ptr) & 0xf) << 8));
      pP_ptr->Rot_z = (short)((Get_le32(data_ptr) & 0xfff0000) >> 16);
    }
    Jp_flg >>= 1;
    pP_ptr++;
    if (--i == 0) {
      break;
    }
    data_ptr++;
    if (Jp_flg & 1) {
      *(ulong *)&pP_ptr->Rot_x = Swap_half32((Get_le32(data_ptr) & 0xfff00) << 8 | (short)(Get_le32(data_ptr - 1) >> 28 | (Get_le32(data_ptr) & 0xff) << 4));
      pP_ptr->Rot_z = (short)(Get_le32(data_ptr) >> 20);
    }
    Jp_flg >>= 1;
    data_ptr++;
    pP_ptr++;
  } while (--i);
  Jp_flg = pJp->On_parts_flg;
  if (!hokan) {
    do {
      if (Jp_flg & 1) {
        *(ulong *)&pP_ptr1->Cdir_x = *(ulong *)&pP_ptr1->Rot_x;
        pP_ptr1->Cdir_z = pP_ptr1->Rot_z;
        RotMatrix((SVECTOR *)&pP_ptr1->Rot_x, (MATRIX *)pP_ptr1->M);
      }
      Jp_flg >>= 1;
      pP_ptr1++;
    } while (--j);
  } else {
    do {
      if (Jp_flg & 1) {
        *(ulong *)&pP_ptr1->Cdir_x &= 0xfff0fff;
        pP_ptr1->Cdir_z &= 0xfff;
        ck = pP_ptr1->Rot_x - pP_ptr1->Cdir_x + 0x800;
        ck1 = pP_ptr1->Rot_y - pP_ptr1->Cdir_y + 0x800;
        ck2 = pP_ptr1->Rot_z - pP_ptr1->Cdir_z + 0x800;
        if (ck > 0x1000) {
          pP_ptr1->Rot_x += (0x1000 - (!(ck & 0x8000) << 13));
        }
        if (ck1 > 0x1000) {
          pP_ptr1->Rot_y += (0x1000 - (!(ck1 & 0x8000) << 13));
        }
        if (ck2 > 0x1000) {
          pP_ptr1->Rot_z += (0x1000 - (!(ck2 & 0x8000) << 13));
        }
        LoadAverageShort12((SVECTOR *)&pP_ptr1->Cdir_x, (SVECTOR *)&pP_ptr1->Rot_x, Pos_y, 0x1000 - Pos_y,
                  (SVECTOR *)&pP_ptr1->Cdir_x);
        RotMatrix((SVECTOR *)&pP_ptr1->Cdir_x, (MATRIX *)pP_ptr1->M);
      }
      Jp_flg >>= 1;
      pP_ptr1++;
      pJp->Hokan_flg--;
    } while (--j);
  }
  if (++pJp->Move_cnt >= f_num) {
    pJp->Move_cnt = 0;
    return 1;
  }
  return 0;
}

ulong Joint_move2(ENEMY_WORK *pEm, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg) {
  ulong *seq_ptr;
  ulong f_num;

  seq_ptr = (ulong *)Seq_t_ptr + pEm->Move_no;
  pEm = pEm;
  f_num = (ushort)Get_le32(seq_ptr);
  if (Late_flg & 0xffff0000) {
    seq_ptr = (ulong *)(Get_le32(seq_ptr) >> 16) + (f_num - pEm->Move_cnt - 1);
    pEm->pNow_seq = seq_ptr = (ulong *)(Seq_t_ptr + (ulong)seq_ptr);
  } else {
    seq_ptr = (ulong *)(Get_le32(seq_ptr) >> 16) + pEm->Move_cnt;
    pEm->pNow_seq = seq_ptr = (ulong *)(Seq_t_ptr + (ulong)seq_ptr);
  }
  return J_seq2(Kan_t_ptr, Seq_t_ptr, seq_ptr, Late_flg);
}

ulong J_seq2(ulong Kan_t_ptr, ulong Seq_t_ptr, ulong *pSeq_ptr, ulong Late_flg) {
  MATRIX M0;
  MATRIX M1;
  VECTOR Old;
  ulong *data_ptr;
  PARTS_W *pP_ptr1;
  PARTS_W *pP_ptr;
  ulong i;
  ulong j;
  ulong hokan;
  long Pos_y;
  ulong f_num;
  ENEMY_WORK *pEm;
  ulong k;
  ulong a;
  long n;

  pEm = G.pEm;
  f_num = (ushort)Get_le32((void *)(Seq_t_ptr + pEm->Move_no * 4));
  pP_ptr1 = pEm->pSin_parts_ptr;
  pP_ptr = pP_ptr1;
  pP_ptr = pP_ptr;
  data_ptr = (ulong *)(Kan_t_ptr + (Get_le32((void *)Kan_t_ptr) >> 16));
  data_ptr += (Get_le32((void *)(Kan_t_ptr + 4)) >> 18) * (Get_le32(pSeq_ptr) & 0xfff);
  Pos_y = (short)(Get_le32(data_ptr) >> 16);
  Pos_y *= pEm->Parts0_pos_y;
  pP_ptr1->Pos_x = (short)(ushort)Get_le32(data_ptr);
  pP_ptr1->Pos_y = Pos_y >> 12;
  pP_ptr1->Pos_z = (short)(ushort)Get_le32(data_ptr + 1);
  i = (ushort)Get_le32((void *)(Kan_t_ptr + 4));
  j = i;
  hokan = pEm->Hokan_flg;
  if (hokan) {
    Old.vx = pP_ptr1->Old_x;
    Old.vy = pP_ptr1->Old_y;
    Old.vz = pP_ptr1->Old_z;
    Pos_y = (Late_flg & 0xffff) * hokan;
    LoadAverage12((VECTOR *)&pP_ptr1->Pos_x, &Old, 0x1000 - Pos_y, Pos_y, (VECTOR *)&pP_ptr1->Pos_x);
  }
  pP_ptr1->Old_x = pP_ptr1->Pos_x;
  pP_ptr1->Old_y = pP_ptr1->Pos_y;
  pP_ptr1->Old_z = pP_ptr1->Pos_z;
  data_ptr += 3;
unpack:
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)(Get_le32(data_ptr) & 0xfff) | (Get_le32(data_ptr) & 0xfff000) << 4);
  pP_ptr1->Rot_z = (short)(Get_le32(data_ptr) >> 24);
  data_ptr++;
  pP_ptr1->Rot_z |= (Get_le32(data_ptr) & 0xf) << 8;
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff0) >> 4) | (Get_le32(data_ptr) & 0xfff0000));
  pP_ptr1->Rot_z = (short)(Get_le32(data_ptr) >> 28);
  data_ptr++;
  pP_ptr1->Rot_z |= (Get_le32(data_ptr) & 0xff) << 4;
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff00) >> 8) | (Get_le32(data_ptr) & 0xfff00000) >> 4);
  data_ptr++;
  pP_ptr1->Rot_z = (short)(Get_le32(data_ptr) & 0xfff);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff000) >> 12) | (Get_le32(data_ptr) & 0xff000000) >> 8);
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xf) << 24);
  pP_ptr1->Rot_z = (short)((Get_le32(data_ptr) & 0xfff0) >> 4);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)((Get_le32(data_ptr) & 0xfff0000) >> 16) | (Get_le32(data_ptr) & 0xf0000000) >> 12);
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xff) << 20);
  pP_ptr1->Rot_z = (short)((Get_le32(data_ptr) & 0xfff00) >> 8);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)(Get_le32(data_ptr) >> 20));
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xfff) << 16);
  pP_ptr1->Rot_z = (short)((Get_le32(data_ptr) & 0xfff000) >> 12);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)(Get_le32(data_ptr) >> 24));
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xf) << 8);
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xfff0) << 12);
  pP_ptr1->Rot_z = (short)((Get_le32(data_ptr) & 0xfff0000) >> 16);
  pP_ptr1++;
  if (--i == 0) {
    goto unpacked;
  }
  *(ulong *)&pP_ptr1->Rot_x = Swap_half32((short)(Get_le32(data_ptr) >> 28));
  data_ptr++;
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xff) << 4);
  *(ulong *)&pP_ptr1->Rot_x |= Swap_half32((Get_le32(data_ptr) & 0xfff00) << 8);
  pP_ptr1->Rot_z = (short)(Get_le32(data_ptr) >> 20);
  data_ptr++;
  pP_ptr1++;
  if (--i) {
    goto unpack;
  }
unpacked:
  k = 0;
  if (!hokan) {
    do {
      RotMatrix((SVECTOR *)&pP_ptr->Rot_x, (MATRIX *)pP_ptr->M);
      Matrix_norm_xz((MATRIX *)pP_ptr->M, (MATRIX *)pP_ptr->M);
      pP_ptr++;
    } while (--j);
  } else {
    pEm->Hokan_flg--;
    do {
      if ((pEm->Id == 0x22 || pEm->Id == 0x24) && pEm->Move_cnt == 1 && (k == 4 || k == 5 || k == 6)) {
        RotMatrix((SVECTOR *)&pP_ptr->Rot_x, (MATRIX *)pP_ptr->M);
      } else {
        *(long *)&M0.m[0][0] = *(long *)&pP_ptr->M[0][0];
        *(long *)&M0.m[0][2] = *(long *)&pP_ptr->M[0][2];
        *(long *)&M0.m[1][1] = *(long *)&pP_ptr->M[1][1];
        *(long *)&M0.m[2][0] = *(long *)&pP_ptr->M[2][0];
        *(long *)&M0.m[2][2] = *(long *)&pP_ptr->M[2][2];
        RotMatrix((SVECTOR *)&pP_ptr->Rot_x, &M1);
        a = 0x1000 - (0xfff - Pos_y);
        for (n = 0; n < 9; n++) {
          *(short *)((char *)pP_ptr->M + n * 2) = (a * M0.m[0][n] >> 12) + ((ulong)(0xfff - Pos_y) * M1.m[0][n] >> 12);
        }
        MatrixNormal((MATRIX *)pP_ptr->M, (MATRIX *)pP_ptr->M);
      }
      pP_ptr++;
      k++;
    } while (--j);
  }
  if (++pEm->Move_cnt >= f_num) {
    pEm->Move_cnt = 0;
    return 1;
  }
  return 0;
}

long Joint_seq_step(ENEMY_WORK *pEm, ulong *pTbl) {
  ulong *p;
  ulong e;

  p = pTbl + pEm->Move_no;
  e = (ushort)Get_le32(p);
  p = (ulong *)(Get_le32(p) >> 16) + pEm->Move_cnt;
  p = (ulong *)((ulong)pTbl + (ulong)p);
  pEm->pNow_seq = p;
  if (++pEm->Move_cnt >= e) {
    pEm->Move_cnt = 0;
    return 1;
  }
  return 0;
}
