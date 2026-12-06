#include "re2.h"
#include "byteorder.h"
#include "em_sub.h"
#include "gc_misc.h"
#include "gx_model.h"
#include "libgte.h"
#include "main.h"
#include "sca.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"

typedef union RND_W {
  ushort w;
  struct {
    uchar h;
    uchar l;
  } b;
} RND_W;

void get_null_pos(SVECTOR *pSv, ulong R_flg, ulong Kan, ulong Seq);
void Neck_Dir_ZY(VECTOR *pSv0, VECTOR *pSv1, SVECTOR *pRot, short Front_dir_y);
void Kami_rot05(PARTS_W *pP_ptr, MATRIX *opw, short jyu, short mg, short ow, short air_u, short z_under,
                short jyu_x, short mg_x, short ow_x, short air_u_x, short x_under, short now_y);
void ScaleMatrix(MATRIX *m, VECTOR *v);
extern JH_TBL Aida_jh0_tbl[73];
extern JH_TBL Aida_jh1_tbl[23];
extern JH_TBL Aida_jh2_tbl[23];
extern JH_TBL Aida_jh4_tbl[18];
extern JH_TBL Aida_jh5_tbl[18];
extern JH_TBL Kg_jh0_tbl[52];
extern JH_HEAD Kg_jh0_head[1];
extern JH_TBL Mirror_jh_tbl[73];
extern JH_HEAD Mirror_jh_head[1];
short W_rot(short rxz, short ry);
short W_rot_x(short rxz, short ry);

ulong Hani_ck(VECTOR *pV, short *pPxzhw) {
  if ((ulong)(pV->vx - pPxzhw[0]) > (ulong)pPxzhw[2] ||
      (ulong)(pV->vz - pPxzhw[1]) > (ulong)pPxzhw[3]) {
    return 0;
  }
  return 1;
}

void Add_speedXZ(ENEMY_WORK *pEm, long muki) {
  SVECTOR Sv;
  MATRIX M;

  Sv.vx = 0;
  Sv.vy = pEm->Cdir_y + muki;
  Sv.vz = 0;
  RotMatrix(&Sv, &M);
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv);
  pEm->Pos_x += Sv.vx;
  pEm->Pos_z += Sv.vz;
}

void Add_speedXYZ(ENEMY_WORK *pEm, long muki_y, long muki_z) {
  SVECTOR Sv;
  MATRIX M;

  Sv.vx = 0;
  Sv.vy = pEm->Cdir_y + muki_y;
  Sv.vz = pEm->Cdir_z + muki_z;
  RotMatrix(&Sv, &M);
  ApplyMatrixSV(&M, (SVECTOR *)&pEm->Spd_x, &Sv);
  pEm->Pos_x += Sv.vx;
  pEm->Pos_y += Sv.vy;
  pEm->Pos_z += Sv.vz;
}

void Add_speedXYZsuper(ENEMY_WORK *pEm, long muki_y, long muki_z) {
  SVECTOR Sv;
  MATRIX M;
  MATRIX Tm;

  Sv.vx = 0;
  Sv.vy = pEm->Cdir_y + muki_y;
  Sv.vz = pEm->Cdir_z + muki_z;
  RotMatrix(&Sv, &M);
  CompM(pEm->pSuper, &M, &Tm);
  ApplyMatrixSV(&Tm, (SVECTOR *)&pEm->Spd_x, &Sv);
  pEm->Pos_x += Sv.vx;
  pEm->Pos_y += Sv.vy;
  pEm->Pos_z += Sv.vz;
}

short Direction_ck(short Hontai_x, short Hontai_z, short Target_x, short Target_z) {
  short Kakudo;
  long XX;
  long ZZ;

  XX = Target_x - Hontai_x;
  ZZ = Target_z - Hontai_z;
  Kakudo = ((ZZ > 0) << 11) + 0x400;
  if (XX) {
    Kakudo = catan((ZZ * 4096) / XX);
    return (0x1000 - (((ulong)XX >> 31) << 11) - Kakudo) & 0xfff;
  }
  return Kakudo;
}

void Goto00(ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir) {
  short Dir;
  ushort Sa;

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, Vec_x, Vec_z);
  if (Add_dir & 0x8000) {
    Add_dir *= -1;
    Dir = (Dir + 0x800) & 0xfff;
  }
  Sa = (Add_dir + (Dir - pEm->Cdir_y)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    pEm->Cdir_y = Dir;
  } else {
    pEm->Cdir_y -= Add_dir;
    if (Sa <= 0x800) {
      pEm->Cdir_y += Add_dir + Add_dir;
    }
  }
}

long Goto00_ck(ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir) {
  short Dir;
  ushort Sa;

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, Vec_x, Vec_z);
  Sa = (Add_dir + (Dir - pEm->Cdir_y)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    return 0;
  }
  if (Sa <= 0x800) {
    return Add_dir;
  }
  return Add_dir * -1;
}

void Goto01(ENEMY_WORK *pEm, short Dir, short Add_dir) {
  ushort Sa;

  if (Add_dir & 0x8000) {
    Add_dir *= -1;
    Dir = (Dir + 0x800) & 0xfff;
  }
  Sa = (Add_dir + (Dir - pEm->Cdir_y)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    pEm->Cdir_y = Dir;
  } else {
    pEm->Cdir_y -= Add_dir;
    if (Sa <= 0x800) {
      pEm->Cdir_y += Add_dir + Add_dir;
    }
  }
}

long Goto01_ck(ENEMY_WORK *pEm, short Dir, short Add_dir) {
  ushort Sa;

  Sa = (Add_dir + (Dir - pEm->Cdir_y)) & 0xfff;
  if (Sa < Add_dir + Add_dir) {
    return 0;
  }
  if (Sa <= 0x800) {
    return Add_dir;
  }
  return Add_dir * -1;
}

long Dir_pos_ck(VECTOR *pV, VECTOR *pP, short Hed_dir, short Hani_dir) {
  ulong Rot;
  long Dir;

  Dir = Direction_ck(pV->vx, pV->vz, pP->vx, pP->vz);
  Rot = Dir - Hed_dir + Hani_dir & 0xfff;
  if (Rot < Hani_dir + Hani_dir) {
    return 0;
  }
  return 1;
}

long L_pos_ckXZ(VECTOR *pV, VECTOR *pP, ulong Ll) {
  ulong x;
  ulong z;
  ulong L;

  x = pV->vx - pP->vx;
  z = pV->vz - pP->vz;
  L = SquareRoot0(x * x + z * z);
  if (L < Ll) {
    return 1;
  }
  return 0;
}

long L_pos_ckXZM(MATRIX *pM, VECTOR *pP, ulong Ll, SVECTOR *pSv) {
  ulong x;
  ulong z;
  ulong L;
  SVECTOR Sv;
  VECTOR V;

  if (!pSv) {
    *(ulong *)&Sv.vx = 0;
    Sv.vz = 0;
  } else {
    *(ulong *)&Sv.vx = *(ulong *)&pSv->vx;
    Sv.vz = pSv->vz;
  }
  ApplyMatrix(pM, &Sv, &V);
  V.vx += pM->t[0];
  V.vy += pM->t[1];
  V.vz += pM->t[2];
  x = V.vx - pP->vx;
  z = V.vz - pP->vz;
  L = SquareRoot0(x * x + z * z);
  if (L < Ll) {
    return 1;
  }
  return 0;
}

uchar Cdir_ck(ENEMY_WORK *pEm, ENEMY_WORK *pT) {
  if (((pT->Cdir_y - pEm->Cdir_y) + 0x400 & 0xfff) < 0x800) {
    return 1;
  }
  return 0;
}

uchar Cdir_ck2(ENEMY_WORK *pEm, ENEMY_WORK *pT) {
  long Dir;

  Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pT->Pos_x, pT->Pos_z);
  if ((pT->Cdir_y - Dir + 0x400 & 0xfff) < 0x800) {
    return 1;
  }
  return 0;
}

ulong Gacha_ch(void) {
  if (G.Key_trg & KEY_MASH) {
    return 1;
  }
  return 0;
}

void Set_base_pos(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg) {
  ENEMY_WORK *pE;
  MATRIX Tm;
  SVECTOR Sv;

  pE = G.pEm;
  get_null_pos(&Sv, R_flg, Kan, Seq);
  Tm = GsIDMATRIX;
  RotMatrixY(pE->Cdir_y, &Tm);
  ApplyMatrixSV(&Tm, &Sv, &Sv);
  pE->Base_pos_x = pE->Pos_x - Sv.vx;
  pE->Base_pos_y = pE->Pos_y - Sv.vy;
  pE->Base_pos_z = pE->Pos_z - Sv.vz;
  pEm->Base_pos_x = pE->Base_pos_x;
  pEm->Base_pos_y = pE->Base_pos_y;
  pEm->Base_pos_z = pE->Base_pos_z;
}

void Null_pos_set(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg) {
  MATRIX Tm;
  SVECTOR Sv;

  get_null_pos(&Sv, R_flg, Kan, Seq);
  Tm = GsIDMATRIX;
  RotMatrixY(pEm->Cdir_y, &Tm);
  ApplyMatrixSV(&Tm, &Sv, &Sv);
  pEm->Pos_x = pEm->Base_pos_x + Sv.vx;
  pEm->Pos_y = pEm->Base_pos_y + Sv.vy;
  pEm->Pos_z = pEm->Base_pos_z + Sv.vz;
}

void get_null_pos(SVECTOR *pSv, ulong R_flg, ulong Kan, ulong Seq) {
  ulong *pData_ptr;
  ulong *pSeq_ptr;
  ulong no;
  ulong f_num;
  ENEMY_WORK *pEm;
  uchar *pS;
  ulong pK;

  pEm = G.pEm;
  pS = (uchar *)Seq;
  pSeq_ptr = (ulong *)(pS + pEm->Move_no * 4);
  f_num = (ushort)Get_le32((pS + pEm->Move_no * 4));
  if (R_flg) {
    pSeq_ptr = (ulong *)(Get_le32(pSeq_ptr) >> 16) + (f_num - pEm->Move_cnt - 1);
    pSeq_ptr = (ulong *)(pS + (ulong)pSeq_ptr);
  } else {
    pSeq_ptr = (ulong *)(Get_le32(pSeq_ptr) >> 16) + pEm->Move_cnt;
    pSeq_ptr = (ulong *)(pS + (ulong)pSeq_ptr);
  }
  pK = Kan;
  pData_ptr = (ulong *)(pK + (Get_le32((void *)pK) >> 16));
  no = Get_le32((void *)(pK + 4)) >> 16;
  if (Get_le32(pSeq_ptr) & 0x8000) {
    do {
      pSeq_ptr++;
    } while (Get_le32(pSeq_ptr) & 0x8000);
  }
  pData_ptr = (ulong *)((uchar *)pData_ptr + (no >> 2) * (Get_le32(pSeq_ptr) & 0xfff) * 4);
  pSv->vx = Get_le32(pData_ptr + 1) >> 16;
  pSv->vy = (ushort)Get_le32(pData_ptr + 2);
  pSv->vz = Get_le32(pData_ptr + 2) >> 16;
}

void Spd_get(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg) {
  ulong *pSeq_ptr;
  ulong *pData_ptr;
  ulong f_num;
  ulong Size;
  short Spd_x;
  short Spd_y;
  short Spd_z;
  uchar *pS;

  pS = (uchar *)Seq;
  pSeq_ptr = (ulong *)(pS + pEm->Move_no * 4);
  f_num = (ushort)Get_le32((pS + pEm->Move_no * 4));
  if (R_flg) {
    pSeq_ptr = (ulong *)(Get_le32(pSeq_ptr) >> 16) + (f_num - pEm->Move_cnt - 1);
    pSeq_ptr = (ulong *)(pS + (ulong)pSeq_ptr);
  } else {
    pSeq_ptr = (ulong *)(Get_le32(pSeq_ptr) >> 16) + pEm->Move_cnt;
    pSeq_ptr = (ulong *)(pS + (ulong)pSeq_ptr);
  }
  pData_ptr = (ulong *)(Kan + (Get_le32((void *)Kan) >> 16));
  Size = Get_le32((void *)(Kan + 4)) >> 16;
  pData_ptr = (ulong *)((uchar *)pData_ptr + (Size >> 2) * (Get_le32(pSeq_ptr) & 0xfff) * 4);
  Spd_x = Get_le32(pData_ptr + 1) >> 16;
  Spd_y = (ushort)Get_le32(pData_ptr + 2);
  Spd_z = Get_le32(pData_ptr + 2) >> 16;
  pData_ptr = pData_ptr;
  pData_ptr = pData_ptr;
  if (!pEm->Move_cnt) {
    *(ulong *)&pEm->Spd_base_x = 0;
    pEm->Spd_base_z = 0;
    if (R_flg) {
      pEm->Spd_base_x = Spd_x;
      pEm->Spd_base_y = Spd_y;
      pEm->Spd_base_z = Spd_z;
      pSeq_ptr = (ulong *)(pS + pEm->Move_no * 4);
      pSeq_ptr = (ulong *)(pS + (Get_le32(pSeq_ptr) >> 16));
      pData_ptr = (ulong *)(Kan + (Get_le32((void *)Kan) >> 16));
      pData_ptr = (ulong *)((uchar *)pData_ptr + (Size >> 2) * (Get_le32(pSeq_ptr) & 0xfff) * 4);
      pEm->Spd_base_x += (short)(Get_le32(pData_ptr + 1) >> 16);
      pEm->Spd_base_y += (short)(ushort)Get_le32(pData_ptr + 2);
      pEm->Spd_base_z += (short)(Get_le32(pData_ptr + 2) >> 16);
    }
  }
  pEm->Spd_x = Spd_x - pEm->Spd_base_x;
  pEm->Spd_y = Spd_y - pEm->Spd_base_y;
  pEm->Spd_z = Spd_z - pEm->Spd_base_z;
  *(ulong *)&pEm->Spd_base_x = Swap_half32(Spd_x | Spd_y << 16);
  pEm->Spd_base_z = Spd_z;
}

uchar Rnd(void) {
  RND_W R;
  RND_W T;

  R.w = G.Random;
  T.w = R.w << 1;
  R.b.l += T.b.h;
  R.b.h = T.b.h;
  G.Random = R.w;
  return R.b.l;
}

void Em_seq_sound(ENEMY_WORK *pEm) {
  ulong Seq;
  ushort No;

  Seq = Get_le32(pEm->pNow_seq);
  if (Seq & 0x08000000) {
    No = Seq >> 28;
    Snd_se_enem(No, pEm);
  }
}

void Foot_set_pl(ENEMY_WORK *pEm, ulong Mode, ulong Foot_no) {
  PARTS_W *pP_ptr;
  MATRIX M;
  long x;
  long z;

  pP_ptr = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &M);
  CompM(&M, (MATRIX *)pP_ptr[1].M, &M);
  pP_ptr += Foot_no * 3 + 4;
  CompM(&M, (MATRIX *)pP_ptr[-2].M, &M);
  CompM(&M, (MATRIX *)pP_ptr[-1].M, &M);
  CompM(&M, (MATRIX *)pP_ptr->M, &M);
  if (!Mode) {
    pEm->Pos_x -= M.t[0] - pP_ptr->Workm.t[0];
    pEm->Pos_z -= M.t[2] - pP_ptr->Workm.t[2];
  } else {
    x = M.t[0] - pP_ptr->Workm.t[0];
    z = M.t[2] - pP_ptr->Workm.t[2];
    pEm->Spd_x = SquareRoot0(x * x + z * z);
  }
}

void Kage_work_init(void) {
  ulong Tpage;
  ulong Clut;
  KAGE_WORK *pK;
  ulong i;

  pK = G.Kage_work;
  i = 50;
  Tpage = G.Player_Tpage;
  Clut = G.Player_Clut;
  do {
    pK->Use = 0;
    *(ulong *)&pK->Prim[0].r0 = Swap32(0x80808080);
    pK->Prim[0].tpage = GetTPage(1, 2, (G.Player_Tpage - 0xe) << 6, 0x100);
    pK->Prim[0].clut = GetClut(0, G.Player_Clut + 0x1e2);
    pK->Prim[0].u0 = 0x62;
    pK->Prim[0].v0 = 0xe1;
    pK->Prim[0].u1 = 0x7e;
    pK->Prim[0].v1 = 0xe1;
    pK->Prim[0].u2 = 0x62;
    pK->Prim[0].v2 = 0xff;
    pK->Prim[0].u3 = 0x7e;
    pK->Prim[0].v3 = 0xff;
    pK->Prim[0].tag = 50 - i;
    Memcpy(&pK->Prim[1], &pK->Prim[0], sizeof(POLY_FT4));
    pK++;
  } while (--i != 0);
}

void Kage_work9_init(void) {
  KAGE_SUB *pK;
  ulong i;

  pK = G.Kage_sub;
  i = 5;
  do {
    pK->Use = 0;
    pK++;
  } while (--i != 0);
}

void Kage_work_set(ulong *pK, ulong Off, ulong Half, ulong Color, VECTOR *pPos) {
  KAGE_WORK *pKw;
  ulong i;
  ulong n;

  i = 50;
  pKw = G.Kage_work;
  n = 0;
  do {
    if (!pKw->Use) {
      break;
    }
    pKw++;
    n++;
  } while (--i != 0);
  if (i == 0) {
    *pK = 0;
    return;
  }
  *pK = (ulong)pKw;
  pKw->Use = 5;
  pKw->pPos = pPos;
  if (Color) {
    *(ulong *)&pKw->Prim[0].r0 &= Swap32(0xff000000);
    *(ulong *)&pKw->Prim[0].r0 |= Swap32(Color);
    *(ulong *)&pKw->Prim[1].r0 &= Swap32(0xff000000);
    *(ulong *)&pKw->Prim[1].r0 |= Swap32(Color);
  } else {
    *(ulong *)&pKw->Prim[0].r0 &= Swap32(0xff000000);
    *(ulong *)&pKw->Prim[0].r0 |= Swap32(0x808080);
    *(ulong *)&pKw->Prim[1].r0 &= Swap32(0xff000000);
    *(ulong *)&pKw->Prim[1].r0 |= Swap32(0x808080);
  }
  *(ulong *)&pKw->Off_x = Swap_half32(Off);
  *(ulong *)&pKw->Half_x = Swap_half32(Half);
  pKw->Prim[0].tag = n;
}

void Kage_work_set9(ulong *pK, ulong Off, ulong Half, ulong Color, VECTOR *pPos) {
  KAGE_SUB *pS;
  KAGE_WORK *pKw;
  POLY_FT4 *pP;
  ulong i;
  ulong n;

  i = 5;
  n = 0;
  pS = G.Kage_sub;
  do {
    if (!pS->Use) {
      break;
    }
    pS++;
    n++;
  } while (--i != 0);
  if (i == 0) {
    return;
  }
  pS->Use = 7;
  i = 41;
  pKw = G.Kage_work;
  do {
    if (!pKw->Use) {
      break;
    }
    pKw++;
    n++;
  } while (--i != 0);
  if (i == 0) {
    pS->Use = 0;
    *pK = 0;
    return;
  }
  *pK = (ulong)pS;
  pS->pKw = pKw;
  *(ulong *)&pS->Off_x = Swap_half32(Off);
  *(ulong *)&pS->Half_x = Swap_half32(Half);
  pS->pPos = pPos;
  i = 9;
  do {
    pKw->Use = 2;
    if (Color) {
      *(ulong *)&pKw->Prim[0].r0 &= Swap32(0xff000000);
      *(ulong *)&pKw->Prim[0].r0 |= Swap32(Color);
      *(ulong *)&pKw->Prim[1].r0 &= Swap32(0xff000000);
      *(ulong *)&pKw->Prim[1].r0 |= Swap32(Color);
    } else {
      *(ulong *)&pKw->Prim[0].r0 = Swap32(0x80808080);
      *(ulong *)&pKw->Prim[1].r0 = Swap32(0x80808080);
    }
    i--;
    pKw->Prim[0].tag = n;
    pKw++;
  } while (i != 0);
  pKw -= 9;
  pP = &pKw->Prim[0];
  pP->u0 = 0x62;
  pP->v0 = 0xe1;
  pP->u1 = 0x6b;
  pP->v1 = 0xe1;
  pP->u2 = 0x62;
  pP->v2 = 0xeb;
  pP->u3 = 0x6b;
  pP->v3 = 0xeb;
  pP = &pKw->Prim[1];
  pP->u0 = 0x62;
  pP->v0 = 0xe1;
  pP->u1 = 0x6b;
  pP->v1 = 0xe1;
  pP->u2 = 0x62;
  pP->v2 = 0xeb;
  pP->u3 = 0x6b;
  pP->v3 = 0xeb;
  pKw++;
  pP = &pKw->Prim[0];
  pP->u0 = 0x6b;
  pP->v0 = 0xe1;
  pP->u1 = 0x74;
  pP->v1 = 0xe1;
  pP->u2 = 0x6b;
  pP->v2 = 0xeb;
  pP->u3 = 0x74;
  pP->v3 = 0xeb;
  pP = &pKw->Prim[1];
  pP->u0 = 0x6b;
  pP->v0 = 0xe1;
  pP->u1 = 0x74;
  pP->v1 = 0xe1;
  pP->u2 = 0x6b;
  pP->v2 = 0xeb;
  pP->u3 = 0x74;
  pP->v3 = 0xeb;
  pKw++;
  pP = &pKw->Prim[0];
  pP->u0 = 0x74;
  pP->v0 = 0xe1;
  pP->u1 = 0x7e;
  pP->v1 = 0xe1;
  pP->u2 = 0x74;
  pP->v2 = 0xeb;
  pP->u3 = 0x7e;
  pP->v3 = 0xeb;
  pP = &pKw->Prim[1];
  pP->u0 = 0x74;
  pP->v0 = 0xe1;
  pP->u1 = 0x7e;
  pP->v1 = 0xe1;
  pP->u2 = 0x74;
  pP->v2 = 0xeb;
  pP->u3 = 0x7e;
  pP->v3 = 0xeb;
  pKw++;
  pP = &pKw->Prim[0];
  pP->u0 = 0x62;
  pP->v0 = 0xeb;
  pP->u1 = 0x6b;
  pP->v1 = 0xeb;
  pP->u2 = 0x62;
  pP->v2 = 0xf5;
  pP->u3 = 0x6b;
  pP->v3 = 0xf5;
  pP = &pKw->Prim[1];
  pP->u0 = 0x62;
  pP->v0 = 0xeb;
  pP->u1 = 0x6b;
  pP->v1 = 0xeb;
  pP->u2 = 0x62;
  pP->v2 = 0xf5;
  pP->u3 = 0x6b;
  pP->v3 = 0xf5;
  pKw++;
  pP = &pKw->Prim[0];
  pP->u0 = 0x6b;
  pP->v0 = 0xeb;
  pP->u1 = 0x74;
  pP->v1 = 0xeb;
  pP->u2 = 0x6b;
  pP->v2 = 0xf5;
  pP->u3 = 0x74;
  pP->v3 = 0xf5;
  pP = &pKw->Prim[1];
  pP->u0 = 0x6b;
  pP->v0 = 0xeb;
  pP->u1 = 0x74;
  pP->v1 = 0xeb;
  pP->u2 = 0x6b;
  pP->v2 = 0xf5;
  pP->u3 = 0x74;
  pP->v3 = 0xf5;
  pKw++;
  pP = &pKw->Prim[0];
  pP->u0 = 0x74;
  pP->v0 = 0xeb;
  pP->u1 = 0x7e;
  pP->v1 = 0xeb;
  pP->u2 = 0x74;
  pP->v2 = 0xf5;
  pP->u3 = 0x7e;
  pP->v3 = 0xf5;
  pP = &pKw->Prim[1];
  pP->u0 = 0x74;
  pP->v0 = 0xeb;
  pP->u1 = 0x7e;
  pP->v1 = 0xeb;
  pP->u2 = 0x74;
  pP->v2 = 0xf5;
  pP->u3 = 0x7e;
  pP->v3 = 0xf5;
  pKw++;
  pP = &pKw->Prim[0];
  pP->u0 = 0x62;
  pP->v0 = 0xf5;
  pP->u1 = 0x6b;
  pP->v1 = 0xf5;
  pP->u2 = 0x62;
  pP->v2 = 0xff;
  pP->u3 = 0x6b;
  pP->v3 = 0xff;
  pP = &pKw->Prim[1];
  pP->u0 = 0x62;
  pP->v0 = 0xf5;
  pP->u1 = 0x6b;
  pP->v1 = 0xf5;
  pP->u2 = 0x62;
  pP->v2 = 0xff;
  pP->u3 = 0x6b;
  pP->v3 = 0xff;
  pKw++;
  pP = &pKw->Prim[0];
  pP->u0 = 0x6b;
  pP->v0 = 0xf5;
  pP->u1 = 0x74;
  pP->v1 = 0xf5;
  pP->u2 = 0x6b;
  pP->v2 = 0xff;
  pP->u3 = 0x74;
  pP->v3 = 0xff;
  pP = &pKw->Prim[1];
  pP->u0 = 0x6b;
  pP->v0 = 0xf5;
  pP->u1 = 0x74;
  pP->v1 = 0xf5;
  pP->u2 = 0x6b;
  pP->v2 = 0xff;
  pP->u3 = 0x74;
  pP->v3 = 0xff;
  pKw++;
  pP = &pKw->Prim[0];
  pP->u0 = 0x74;
  pP->v0 = 0xf5;
  pP->u1 = 0x7e;
  pP->v1 = 0xf5;
  pP->u2 = 0x74;
  pP->v2 = 0xff;
  pP->u3 = 0x7e;
  pP->v3 = 0xff;
  pP = &pKw->Prim[1];
  pP->u0 = 0x74;
  pP->v0 = 0xf5;
  pP->u1 = 0x7e;
  pP->v1 = 0xf5;
  pP->u2 = 0x74;
  pP->v2 = 0xff;
  pP->u3 = 0x7e;
  pP->v3 = 0xff;
}

void MulKage(KAGE_WORK *pKw, short Grand, short Dir_y, ulong Flg) {
  MATRIX Tm;
  SVECTOR P0;
  SVECTOR P1;

  if (pKw && pKw->Use) {
    *(ulong *)&Tm.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&Tm.m[0][2] = 0;
    *(ulong *)&Tm.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&Tm.m[2][0] = 0;
    *(ulong *)&Tm.m[2][2] = Swap_half32(0x1000);
    RotMatrixY(Dir_y, &Tm);
    *(ulong *)&P0.vx = Swap_half32(pKw->Off_x);
    P0.vz = pKw->Off_z;
    ApplyMatrixSV(&Tm, &P0, &P1);
    pKw->Dir_y = Dir_y;
    pKw->Pos_x = P1.vx + pKw->pPos->vx;
    pKw->Pos_y = Grand;
    pKw->Pos_z = P1.vz + pKw->pPos->vz;
    pKw->Use |= 4;
    if (Flg) {
      pKw->Use &= ~4;
    }
  }
}

void Kage_work_sort(void) {
  KAGE_WORK *p;
  MATRIX M;
  MATRIX M2;
  VECTOR V;
  VECTOR V2;
  SVECTOR Sv0;
  SVECTOR Sv1;
  SVECTOR Sv2;
  SVECTOR Sv3;
  POLY_FT4 *pP;
  POLY_FT4 Pr;
  VCUT *pCut;
  ulong i;
  short x;
  ulong z0;
  ulong z1;
  ulong z2;
  ulong z3;
  ulong z;
  long Dmy;
  long Abr;
  short *p0;
  short *p1;
  short *p2;
  short *p3;

  i = 50;
  p = G.Kage_work;
  pCut = G.Cccut;
#ifdef CLAIRE
  if (G.Status_flg & STAT_SCENARIO_B) {
    if (Room_id_get(0) == 0x404) {
      return;
    }
  }
  if (Room_id_get(1) == 0x30410) {
    return;
  }
#endif
  do {
    if (!(p->Use & 4)) {
      p++;
      continue;
    }
    if (p->Use & 8) {
      p++;
      continue;
    }
    *(ulong *)&M.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&M.m[0][2] = 0;
    *(ulong *)&M.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&M.m[2][0] = 0;
    *(ulong *)&M.m[2][2] = Swap_half32(0x1000);
    RotMatrixY(p->Dir_y, &M);
    M.t[0] = p->Pos_x;
    M.t[1] = p->Pos_y;
    M.t[2] = p->Pos_z;
    CompM(&GsWSMATRIX, &M, &M2);
    SetRotMatrix(&M2);
    SetTransMatrix(&M2);
    x = p->Half_x;
    *(ulong *)&Sv0.vx = Swap_half32(~x - 1);
    Sv0.vz = p->Half_z;
    *(ulong *)&Sv1.vx = Swap_half32(x);
    Sv1.vz = p->Half_z;
    *(ulong *)&Sv2.vx = Swap_half32(~x - 1);
    Sv2.vz = ~p->Half_z - 1;
    *(ulong *)&Sv3.vx = Swap_half32(x);
    Sv3.vz = Sv2.vz;
    V2 = *(VECTOR *)M.t;
    pP = &p->Prim[0];
    if (Hit_ck_point4(&V2, pCut)) {
      p0 = &pP->x0;
      p1 = &pP->x1;
      p2 = &pP->x2;
      p3 = &pP->x3;
      RotTransPers4(&Sv0, &Sv1, &Sv2, &Sv3, (long *)p0, (long *)p1, (long *)p2, (long *)p3, &Dmy, &Dmy);
      gte_stsz4((long *)&z0, (long *)&z1, (long *)&z2, (long *)&z3);
      z = z0;
      if (z < z1) {
        z = z1;
      }
      if (z < z2) {
        z = z2;
      }
      if (z < z3) {
        z = z3;
      }
      Pr = *pP;
      *(ulong *)&Pr.x0 = Swap_half32(*(ulong *)&Pr.x0);
      *(ulong *)&Pr.x1 = Swap_half32(*(ulong *)&Pr.x1);
      *(ulong *)&Pr.x2 = Swap_half32(*(ulong *)&Pr.x2);
      *(ulong *)&Pr.x3 = Swap_half32(*(ulong *)&Pr.x3);
      Pr.code = 2;
      Pr.r0 = Pr.r0 >> 1;
      Pr.g0 = Pr.g0 >> 1;
      Pr.b0 = Pr.b0 >> 1;
      if (((Pr.tpage >> 7) & 3) == 1) {
        Abr = 0;
      } else {
        Abr = 0;
      }
      Spr_esp_put(&Pr, (Pr.tpage & 0x1f) + (Abr + 0xbf), z, 3);
    }
    p++;
  } while (--i != 0);
}

void Kage_work9_sort(void) {
  KAGE_SUB *pS;
  long X1;
  long X2;
  long A0;
  POLY_FT4 *pP;
  long A3;
  long z;
  long B0;
  short x;
  long Z1;
  long Z2;
  long B3;
  ulong j;
  KAGE_WORK *pKw;
  ulong i;
  MATRIX M;
  MATRIX M2;
  VECTOR V2;
  SVECTOR Sv0;
  SVECTOR Sv1;
  SVECTOR Sv2;
  SVECTOR Sv3;
  POLY_FT4 Pr;
  VCUT *pCut;
  long z0;
  long z1;
  long z2;
  long z3;
  long Dmy;
  long Abr;

  i = 5;
  pS = G.Kage_sub;
  pCut = G.Cccut;
  do {
    if (!(pS->Use & 4)) {
      pS++;
      continue;
    }
    *(ulong *)&M.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&M.m[0][2] = 0;
    *(ulong *)&M.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&M.m[2][0] = 0;
    *(ulong *)&M.m[2][2] = Swap_half32(0x1000);
    RotMatrixY(pS->Dir_y, &M);
    M.t[0] = pS->Pos_x;
    M.t[1] = pS->Pos_y;
    M.t[2] = pS->Pos_z;
    CompM(&GsWSMATRIX, &M, &M2);
    SetRotMatrix(&M2);
    SetTransMatrix(&M2);
    x = pS->Half_x;
    *(ulong *)&Sv0.vx = Swap_half32((ushort)~x - 1);
    Sv0.vz = pS->Half_z;
    *(ulong *)&Sv1.vx = Swap_half32(x);
    Sv1.vz = pS->Half_z;
    *(ulong *)&Sv2.vx = Swap_half32((ushort)~x - 1);
    Sv2.vz = ~pS->Half_z - 1;
    *(ulong *)&Sv3.vx = Swap_half32(x);
    Sv3.vz = Sv2.vz;
    A0 = Sv0.vx;
    B0 = Sv0.vz;
    A3 = Sv3.vx;
    B3 = Sv3.vz;
    X1 = A0 + (A3 - A0) / 3;
    Z1 = B0 + (B3 - B0) / 3;
    X2 = A0 + (A3 - A0) / 3 * 2;
    Z2 = B0 + (B3 - B0) / 3 * 2;
    V2 = *(VECTOR *)M.t;
    pKw = pS->pKw;
    if (Hit_ck_point4(&V2, G.Cccut)) {
      j = 9;
      do {
        switch (j - 1) {
        case 0:
          Sv0.vx = X2;
          Sv1.vx = A3;
          Sv3.vx = A3;
          Sv2.vx = X2;
          break;
        case 1:
          Sv0.vx = X1;
          Sv1.vx = X2;
          Sv3.vx = X2;
          Sv2.vx = X1;
          break;
        case 2:
          Sv0.vx = A0;
          Sv0.vz = Z2;
          Sv1.vx = X1;
          Sv1.vz = Z2;
          Sv3.vx = X1;
          Sv3.vz = B3;
          Sv2.vx = A0;
          Sv2.vz = B3;
          break;
        case 3:
          Sv0.vx = X2;
          Sv1.vx = A3;
          Sv3.vx = A3;
          Sv2.vx = X2;
          break;
        case 4:
          Sv0.vx = X1;
          Sv1.vx = X2;
          Sv3.vx = X2;
          Sv2.vx = X1;
          break;
        case 5:
          Sv0.vx = A0;
          Sv0.vz = Z1;
          Sv1.vx = X1;
          Sv1.vz = Z1;
          Sv3.vx = X1;
          Sv3.vz = Z2;
          Sv2.vx = A0;
          Sv2.vz = Z2;
          break;
        case 6:
          Sv0.vx = X2;
          Sv1.vx = A3;
          Sv3.vx = A3;
          Sv2.vx = X2;
          break;
        case 7:
          Sv0.vx = X1;
          Sv1.vx = X2;
          Sv3.vx = X2;
          Sv2.vx = X1;
          break;
        case 8:
          Sv0.vx = A0;
          Sv0.vz = B0;
          Sv1.vx = X1;
          Sv1.vz = B0;
          Sv3.vx = X1;
          Sv3.vz = Z1;
          Sv2.vx = A0;
          Sv2.vz = Z1;
          break;
        }
        pP = &pKw->Prim[0];
        z = RotTransPers4(&Sv0, &Sv1, &Sv2, &Sv3, (long *)&pP->x0, (long *)&pP->x1, (long *)&pP->x2,
                          (long *)&pP->x3, &Dmy, &Dmy);
        if (NormalClip(*(long *)&pP->x0, *(long *)&pP->x1, *(long *)&pP->x2) >= 0) {
          gte_stsz4(&z0, &z1, &z2, &z3);
          z = z0;
          if (z < z1) {
            z = z1;
          }
          if (z < z2) {
            z = z2;
          }
          if (z < z3) {
            z = z3;
          }
          Pr = *pP;
          *(ulong *)&Pr.x0 = Swap_half32(*(ulong *)&Pr.x0);
          *(ulong *)&Pr.x1 = Swap_half32(*(ulong *)&Pr.x1);
          *(ulong *)&Pr.x2 = Swap_half32(*(ulong *)&Pr.x2);
          *(ulong *)&Pr.x3 = Swap_half32(*(ulong *)&Pr.x3);
          Pr.code = 2;
          Pr.r0 = Pr.r0 >> 1;
          Pr.g0 = Pr.g0 >> 1;
          Pr.b0 = Pr.b0 >> 1;
          if (((Pr.tpage >> 7) & 3) == 1) {
            Abr = 0;
          } else {
            Abr = 0;
          }
          Spr_esp_put(&Pr, (Pr.tpage & 0x1f) + (Abr + 0xbf), z, 3);
          pKw++;
        }
      } while (--j != 0);
    }
    pS++;
  } while (--i != 0);
}

void Kage_work_color_set(ulong pK, ulong Color) {
  KAGE_WORK *pKw;

  pKw = (KAGE_WORK *)pK;
  *(ulong *)&pKw->Prim[0].r0 &= Swap32(0xff000000);
  *(ulong *)&pKw->Prim[0].r0 |= Swap32(Color);
  *(ulong *)&pKw->Prim[1].r0 &= Swap32(0xff000000);
  *(ulong *)&pKw->Prim[1].r0 |= Swap32(Color);
}

void Kage_work9_color_set(KAGE_WORK *pK, ulong Color) {
  KAGE_SUB *pS;
  KAGE_WORK *pKw;
  uchar i;

  i = 0;
  pS = (KAGE_SUB *)pK;
  pKw = pS->pKw;
  i = 9;
  do {
    *(ulong *)&pKw->Prim[0].r0 &= Swap32(0xff000000);
    *(ulong *)&pKw->Prim[0].r0 |= Swap32(Color);
    *(ulong *)&pKw->Prim[1].r0 &= Swap32(0xff000000);
    *(ulong *)&pKw->Prim[1].r0 |= Swap32(Color);
    i--;
    pKw++;
  } while (i != 0);
}

void Texture_Move(void *p, ushort a, long b, short c) {
  Gxm_texture_move(p, a, b, c);
}

void Texture_Move_GT3(void *p, ushort a, long b, short c, long d) {
  Gxm_texture_move_tri(p, a, b, c, (unsigned char *)d);
}

void Texture_Move_GT4(void *p, ushort a, long b, short c, long d) {
  Gxm_texture_move_quad(p, a, b, c, (unsigned char *)d);
}

void Rot_neck(ENEMY_WORK *pPm, short Cdir_y) {
  PARTS_W *pP_ptr;
  PARTS_W *pEm_p_ptr;
  SVECTOR Rot;
  short Add_dir;
  short Hani;
  short Sa;
  short Sin_y;
  short *pNow_rot;
  ENEMY_WORK *pEm;
  VECTOR V_point;

  if (!(pPm->Neck_flg & NECK_OFF)) {
    pEm = (ENEMY_WORK *)pPm->pEnemy_neck;
    pP_ptr = &pPm->pSin_parts_ptr[pPm->Neck_no];
    pEm_p_ptr = &pEm->pSin_parts_ptr[pEm->Neck_no];
    Sin_y = pPm->pSin_parts_ptr->Cdir_y;
    V_point = *(VECTOR *)pEm_p_ptr->Workm.t;
    if (pPm->Neck_flg & NECK_LOOK_POINT) {
      V_point.vy = pPm->Neck_point_y;
      V_point.vx = pPm->Neck_point_x;
      V_point.vz = pPm->Neck_point_z;
      if ((ushort)V_point.vy == 0x8000) {
        pEm_p_ptr = &G.pEnemy[V_point.vx]->pSin_parts_ptr[G.pEnemy[V_point.vx]->Neck_no];
        if (V_point.vx == 21) {
          pEm_p_ptr = &pPm->pSin_parts_ptr[pPm->Neck_no];
        }
        V_point = *(VECTOR *)pEm_p_ptr->Workm.t;
      }
    }
    Neck_Dir_ZY((VECTOR *)pP_ptr->Workm.t, &V_point, &Rot, (short)(Cdir_y + Sin_y));
    if (pPm->Neck_flg & NECK_SET_DIR) {
      Rot.vx = 0;
      Rot.vy = pPm->Neck_point_y + Cdir_y + Sin_y;
      Rot.vz = pPm->Neck_point_z;
    }
    if (pPm->Neck_flg & NECK_SHAKE) {
      if (pPm->Neck_point_z == 0) {
        pPm->Neck_point_z = 1;
        pPm->Neck_point_y = NECK_FP(pP_ptr)->L_rot_y - 0x80 + Cdir_y + Sin_y;
      }
      Rot.vy = pPm->Neck_point_y;
    }
    if (pPm->Neck_flg & NECK_NO_YAW) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
    }
    if (pPm->Neck_flg & NECK_NO_PITCH) {
      Rot.vz = pP_ptr->Cdir_z;
    }
    if (pPm == pEm && !(pPm->Neck_flg & NECK_SCE)) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
      Rot.vz = pP_ptr->Cdir_z;
    }
    Add_dir = NECK_FP(pP_ptr)->Add_dir_y;
    Hani = NECK_FP(pP_ptr)->L_rot_y;
    if (pPm->Neck_flg & NECK_SCE) {
      Add_dir = NECK_FP(pP_ptr)->Sce_add_dir_y;
    }
    if (((Rot.vy - Cdir_y - Sin_y + Hani) & 0xfff) > Hani * 2) {
      if ((Rot.vy - Cdir_y - Sin_y) & 0x800) {
        Rot.vy = Cdir_y + Sin_y - Hani;
      } else {
        Rot.vy = Hani + (Cdir_y + Sin_y);
      }
    }
    pNow_rot = &NECK_FP(pP_ptr)->N_rot_y;
    Sa = (Add_dir + (Rot.vy - (*pNow_rot + (Cdir_y + pP_ptr->Cdir_y + Sin_y)))) & 0xfff;
    NECK_FP(pP_ptr)->N_rot_y -= Add_dir;
    if (!(Sa & 0x800)) {
      *pNow_rot += Add_dir << 1;
    }
    if (Sa < Add_dir * 2) {
      *pNow_rot = Rot.vy - (Cdir_y + pP_ptr->Cdir_y + Sin_y);
      if (pPm->Neck_flg & NECK_SHAKE) {
        if (--pPm->Neck_point_x == 0) {
          pPm->Neck_flg = NECK_FORWARD;
        }
        pPm->Neck_point_y = Sin_y + ((pPm->Neck_point_y - 0x80 - Cdir_y - Sin_y) * -1 + Cdir_y);
      }
    }
    pP_ptr->Cdir_y += *pNow_rot;
    if (pPm->Neck_flg & NECK_NOD) {
      if (pPm->Neck_point_z == 0) {
        pPm->Neck_point_z = 1;
        pPm->Neck_point_y = NECK_FP(pP_ptr)->L_rot_z;
      }
      Rot.vz = pPm->Neck_point_y;
    }
    Add_dir = NECK_FP(pP_ptr)->Add_dir_z;
    Hani = NECK_FP(pP_ptr)->L_rot_z;
    if (pPm->Neck_flg & NECK_SCE) {
      Add_dir = NECK_FP(pP_ptr)->Sce_add_dir_z;
    }
    if (((Rot.vz + Hani) & 0xfff) > Hani * 2) {
      if (Rot.vz & 0x800) {
        Rot.vz = -Hani;
      } else {
        Rot.vz = Hani;
      }
    }
    pNow_rot = &NECK_FP(pP_ptr)->N_rot_z;
    Sa = (Add_dir + (Rot.vz - (pP_ptr->Cdir_z + *pNow_rot))) & 0xfff;
    NECK_FP(pP_ptr)->N_rot_z -= Add_dir;
    if (!(Sa & 0x800)) {
      *pNow_rot += Add_dir << 1;
    }
    if (Sa < Add_dir * 2) {
      *pNow_rot = Rot.vz - pP_ptr->Cdir_z;
      if ((pPm->Neck_flg & NECK_NOD) && Rot.vz != 0) {
        if (--pPm->Neck_point_x == 0) {
          pPm->Neck_flg = NECK_FORWARD;
        }
        pPm->Neck_point_y = 0;
      }
      if ((pPm->Neck_flg & NECK_NOD) && Rot.vz == 0) {
        pPm->Neck_point_y = NECK_FP(pP_ptr)->L_rot_z;
      }
    }
    pP_ptr->Cdir_z += *pNow_rot;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
    pP_ptr->Cdir_y -= NECK_FP(pP_ptr)->N_rot_y;
    pP_ptr->Cdir_z -= *pNow_rot;
  }
}

void Rot_neck_em(ENEMY_WORK *pPm, short Cdir_y) {
  PARTS_W *pP_ptr;
  PARTS_W *pEm_p_ptr;
  SVECTOR Rot;
  short Add_dir;
  short Hani;
  short Sa;
  short *pNow_rot;
  short Sin_y;
  ENEMY_WORK *pEm;
  VECTOR V_point;

  if (!(pPm->Neck_flg & NECK_OFF)) {
    pEm = pPm->pEnemy_ptr;
    pP_ptr = &pPm->pSin_parts_ptr[pPm->Neck_no];
    pEm_p_ptr = &pEm->pSin_parts_ptr[pEm->Neck_no];
    Sin_y = pPm->pSin_parts_ptr->Cdir_y;
    V_point = *(VECTOR *)pEm_p_ptr->Workm.t;
    Neck_Dir_ZY((VECTOR *)pP_ptr->Workm.t, &V_point, &Rot, (short)(Cdir_y + Sin_y));
    if (pPm->Neck_flg & NECK_NO_YAW) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
    }
    if (pPm == pEm) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
      Rot.vz = 0;
    }
    Add_dir = NECK_FP(pP_ptr)->Add_dir_y;
    Hani = NECK_FP(pP_ptr)->L_rot_y;
    if (pPm->Neck_flg & NECK_SCE) {
      Add_dir = NECK_FP(pP_ptr)->Sce_add_dir_y;
    }
    if (((Rot.vy - Cdir_y - Sin_y + Hani) & 0xfff) > Hani * 2) {
      if ((Rot.vy - Cdir_y - Sin_y) & 0x800) {
        Rot.vy = Cdir_y + Sin_y - Hani;
      } else {
        Rot.vy = Hani + (Cdir_y + Sin_y);
      }
    }
    pNow_rot = &NECK_FP(pP_ptr)->N_rot_y;
    Sa = (Add_dir + (Rot.vy - (*pNow_rot + (Cdir_y + pP_ptr->Cdir_y + Sin_y)))) & 0xfff;
    NECK_FP(pP_ptr)->N_rot_y -= Add_dir;
    if (!(Sa & 0x800)) {
      *pNow_rot += Add_dir << 1;
    }
    if (Sa < Add_dir * 2) {
      *pNow_rot = Rot.vy - (Cdir_y + pP_ptr->Cdir_y + Sin_y);
    }
    pP_ptr->Cdir_y += *pNow_rot;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
    pP_ptr->Cdir_y -= NECK_FP(pP_ptr)->N_rot_y;
  }
}

void Rot_neck_em_n(ENEMY_WORK *pPm, short Cdir_y, short *pDir) {
  PARTS_W *pP_ptr;
  PARTS_W *pEm_p_ptr;
  SVECTOR Rot;
  short Add_dir;
  short Hani;
  short Sa;
  short *pNow_rot;
  short Sin_y;
  ENEMY_WORK *pEm;
  VECTOR V_point;

  if (!(pPm->Neck_flg & NECK_OFF)) {
    pEm = pPm->pEnemy_ptr;
    pP_ptr = &pPm->pSin_parts_ptr[pPm->Neck_no];
    pEm_p_ptr = &pEm->pSin_parts_ptr[pEm->Neck_no];
    Sin_y = pPm->pSin_parts_ptr->Cdir_y;
    V_point = *(VECTOR *)pEm_p_ptr->Workm.t;
    Neck_Dir_ZY((VECTOR *)pP_ptr->Workm.t, &V_point, &Rot, (short)(Cdir_y + Sin_y));
    if (pPm->Neck_flg & NECK_NO_YAW) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
    }
    if (pPm == pEm) {
      Rot.vy = Cdir_y + pP_ptr->Cdir_y + Sin_y;
      Rot.vz = 0;
    }
    Add_dir = NECK_FP(pP_ptr)->Add_dir_y;
    Hani = NECK_FP(pP_ptr)->L_rot_y;
    if (pPm->Neck_flg & NECK_SCE) {
      Add_dir = NECK_FP(pP_ptr)->Sce_add_dir_y;
    }
    if (((Rot.vy - Cdir_y - Sin_y + Hani) & 0xfff) > Hani * 2) {
      if ((Rot.vy - Cdir_y - Sin_y) & 0x800) {
        Rot.vy = Cdir_y + Sin_y - Hani;
      } else {
        Rot.vy = Hani + (Cdir_y + Sin_y);
      }
    }
    pNow_rot = &NECK_FP(pP_ptr)->N_rot_y;
    Sa = (Add_dir + (Rot.vy - (*pNow_rot + (Cdir_y + pP_ptr->Cdir_y + Sin_y)))) & 0xfff;
    NECK_FP(pP_ptr)->N_rot_y -= Add_dir;
    if (!(Sa & 0x800)) {
      *pNow_rot += Add_dir << 1;
    }
    if (Sa < Add_dir * 2) {
      *pNow_rot = Rot.vy - (Cdir_y + pP_ptr->Cdir_y + Sin_y);
    }
    *pDir = *pNow_rot;
  }
}

void Neck_Dir_ZY(VECTOR *pSv0, VECTOR *pSv1, SVECTOR *pRot, short Front_dir_y) {
  long F2;
  long x;
  long y;
  long z;
  long L2;
  ulong Flg;
  short *pVy;
  short *pVz;

  Flg = 0;
  pVy = &pRot->vy;
  pVz = &pRot->vz;
  x = pSv1->vx - pSv0->vx;
  y = pSv0->vy - pSv1->vy;
  z = pSv1->vz - pSv0->vz;
  L2 = x * x + z * z;
  F2 = SquareRoot0(L2);
  if (z) {
    *pVy = ((ulong)~(z & 0x80000000) >> 31) * 0x800 + 0x400;
    Flg |= 1;
  }
  if (x) {
    *pVy = catan((z << 12) / x);
    *pVy = (0x1000 - (((ulong)x & 0x80000000) >> 20) - *pVy) & 0xfff;
    Flg |= 1;
  }
  if (y) {
    *pVz = ((ulong)~(y & 0x80000000) >> 31) * 0x800 + 0xc00;
    Flg |= 2;
  }
  if (F2) {
    *pVz = catan((y << 12) / F2);
    *pVz = (0x1000 - *pVz) & 0xfff;
    Flg |= 2;
  }
}

void Op_PartsSort05(ENEMY_WORK *pEm) {
  MATRIX m_ls;
  MATRIX m_w;
  MATRIX tmp_m;
  PARTS_W *pP_ptr;
  PARTS_W *o_ptr;
  VECTOR s_newpos;
  VECTOR j_newpos;
  short rot_y;
  PARTS_W *pP;

  pP_ptr = pEm->pSin_parts_ptr;
  pEm = pEm;
  o_ptr = pP_ptr;
  pP = o_ptr;
  o_ptr += 8;
  pP_ptr += 15;
  if (!(pEm->Be_flg & 0x40000)) {
    RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  }
  CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &m_w);
  CompM(&m_w, (MATRIX *)o_ptr->M, &o_ptr->Workm);
  rot_y = o_ptr->Cdir_y + (pEm->Cdir_y + pP->Cdir_y);
  pP->Cdir_z &= 0xfff;
  if (!(pEm->Neck_flg & NECK_OFF)) {
    rot_y += NECK_FP(o_ptr)->N_rot_y;
  }
  Kami_rot05(pP_ptr, &o_ptr->Workm, 400, 100, 40, 2, 0, 400, 100, 24, 4, 0, rot_y);
  Kami_rot05(pP_ptr + 1, &pP_ptr->Workm, 350, 0, 48, 4, 150, 150, 0, 24, 6, 0, rot_y);
  Kami_rot05(pP_ptr + 2, &pP_ptr[1].Workm, 300, 0, 48, 4, 0, 150, 0, 24, 6, 0, rot_y);
  Kami_rot05(pP_ptr + 3, &pP_ptr[2].Workm, 250, 0, 48, 4, 0, 100, 0, 24, 6, 0, rot_y);
}

void Op_PartsSort06(ENEMY_WORK *pEm) {
  MATRIX m_ls;
  MATRIX m_w;
  MATRIX tmp_m;
  PARTS_W *pP_ptr;
  VECTOR s_newpos;
  VECTOR j_newpos;
  PARTS_W *pP;
  short rot_y;

  pP_ptr = pEm->pSin_parts_ptr;
  pP = pP_ptr;
  pP_ptr += 15;
  if (!(pEm->Be_flg & 0x40000)) {
    RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  }
  CompM((MATRIX *)pEm->M, (MATRIX *)pP->M, &pP->Workm);
  rot_y = pEm->Cdir_y + pP->Cdir_y;
  pP->Cdir_z &= 0xfff;
  Kami_rot05(pP_ptr, &pP->Workm, 400, 100, 48, 4, 0, 50, 0, 48, 6, 0, rot_y);
}

void Kami_rot05(PARTS_W *pP_ptr, MATRIX *opw, short jyu, short mg, short ow, short air_u, short z_under,
                short jyu_x, short mg_x, short ow_x, short air_u_x, short x_under, short now_y) {
  MATRIX m;
  MATRIX mm;
  MATRIX m2;
  VECTOR v0;
  VECTOR v1;
  VECTOR v2;
  SVECTOR sv;
  char Dmy;
  MATRIX *pW;
  short *pSwz;
  short *pSwx;
  long *pT0;
  long *pT1;
  long *pT2;
  short q;
  PARTS_W *pE;
  short new_z;
  short new_x;

  Dmy = 0;
  pSwz = &KAMI_FP(pP_ptr)->Swing_z;
  pSwx = &KAMI_FP(pP_ptr)->Swing_x;
  *(ulong *)&sv.vx = Swap_half32((ushort)(pP_ptr->Cdir_x + *pSwx) & 0xffff);
  sv.vz = pP_ptr->Cdir_z + *pSwz;
  RotMatrixYXZ(&sv, &m);
  RotMatrixY(pP_ptr->Cdir_y, &m);
  pW = &pP_ptr->Workm;
  *(ulong *)&sv.vx = Swap_half32((ushort)jyu << 16);
  sv.vz = 0;
  ApplyMatrix(&m, &sv, &v0);
  pT0 = &pW->t[0];
  pT1 = &pW->t[1];
  pT2 = &pW->t[2];
  sv.vy = jyu_x;
  ApplyMatrix(&m, &sv, &v1);
  v0.vx += *pT0;
  v0.vy += *pT1 + mg;
  v0.vz += *pT2;
  pE = &G.Player_pSin_parts_ptr[8];
  CompM(&G.Player_M, (MATRIX *)G.Player_pSin_parts_ptr->M, &mm);
  CompM(&mm, (MATRIX *)pE->M, &pE->Workm);
  mm = GsIDMATRIX;
  mm.t[0] = v0.vx;
  mm.t[1] = v0.vy;
  mm.t[2] = v0.vz;
  MulLMatrix(&pE->Workm, &mm, &m2);
  v1.vx += *pT0;
  v1.vy += *pT1 + mg_x;
  v1.vz += *pT2;
  *(ulong *)&sv.vx = Swap_half32((ushort)pP_ptr->Pos_x << 4 | (ushort)pP_ptr->Pos_y << 20);
  sv.vz = pP_ptr->Pos_z << 4;
  ApplyMatrix(opw, &sv, &v2);
  *pT0 = (v2.vx >> 4) + opw->t[0];
  *pT1 = (v2.vy >> 4) + opw->t[1];
  *pT2 = (v2.vz >> 4) + opw->t[2];
  m = GsIDMATRIX;
  RotMatrixY(pP_ptr->Cdir_y * -1, &m);
  *(ulong *)&sv.vx = Swap_half32((ushort)(*pT1 - v0.vy) << 18 | (ushort)(*pT0 - v0.vx) << 2);
  sv.vz = (*pT2 - v0.vz) << 2;
  ApplyMatrix(&m, &sv, &v2);
  new_z = (long)W_rot(v2.vx, v2.vy);
  *(ulong *)&sv.vx = Swap_half32((ushort)(*pT1 - v1.vy) << 18 | (ushort)(*pT0 - v1.vx) << 2);
  sv.vz = (*pT2 - v1.vz) << 2;
  RotMatrixZ((pP_ptr->Cdir_z + *pSwz) * -1, &m);
  ApplyMatrix(&m, &sv, &v2);
  new_x = (long)W_rot_x(v2.vz * -1, v2.vy);
  q = ow * rsin(new_z - z_under) >> 12;
  *pSwz = *pSwz - *pSwz / air_u;
  *pSwz = (*pSwz - q) & 0xfff;
  if (*pSwz & 0x800) {
    *pSwz = *pSwz - 0x1000;
  }
  q = ow_x * rsin(new_x - x_under) >> 12;
  *pSwx = *pSwx - *pSwx / air_u_x;
  *pSwx = (*pSwx - q) & 0xfff;
  if (*pSwx & 0x800) {
    *pSwx = *pSwx - 0x1000;
  }
  pP_ptr->Cdir_z = new_z;
  *(ulong *)&pP_ptr->Cdir_x = Swap_half32((ushort)new_x);
  RotMatrixYXZ((SVECTOR *)&pP_ptr->Cdir_x, pW);
  pP_ptr->Cdir_y = now_y;
  RotMatrixY(now_y, pW);
}

short W_rot(short rxz, short ry) {
  long x;
  long y;
  short rot;

  x = rxz;
  y = -ry;
  rot = ((ulong)~(x & 0x80000000) >> 31) * 0x800 + 0xc00;
  if (y) {
    rot = catan((x << 12) / y);
    if (y < 0) {
      rot += 0x800;
    }
  }
  return rot;
}

short W_rot_x(short rxz, short ry) {
  long x;
  long y;
  short rot;

  x = rxz;
  y = -ry;
  rot = ((ulong)~(x & 0x80000000) >> 31) * 0x800 + 0x400;
  if (y) {
    rot = catan((x << 12) / y);
    if (y < 0) {
      rot *= -1;
    }
  }
  return rot;
}

void Rbj_set(void) {
  uchar i;
  uchar j;
  ulong Top_p;
  ulong *Head;
  ulong *H;
  ulong Bit;

  j = 0;
  Top_p = (ulong)G.pRoom->pRbj;
  if (Top_p) {
    Head = (ulong *)(Top_p + Get_le32(G.pRoom->pRbj));
    i = Get_le32(G.pRoom->pRbj + 1);
    do {
      H = (ulong *)(Top_p + Get_le32(Head));
      Bit = Get_le32(H);
      if (G.System_flg & SYS_EX) {
        switch (G.Ex_pl_no) {
        case 0:
        case 3:
          if (Bit & 1) {
            G.Player_pRoom_kan_t_ptr = H + 1;
            G.Player_pRoom_seq_t_ptr = (ulong *)(Top_p + Get_le32(Head + 1));
          }
          break;
        case 1:
        case 2:
          if (Bit & 2) {
            G.Player_pRoom_kan_t_ptr = H + 1;
            G.Player_pRoom_seq_t_ptr = (ulong *)(Top_p + Get_le32(Head + 1));
          }
          break;
        }
        j++;
        Bit >>= 1;
      } else if (G.Status_flg & STAT_SURVIVOR) {
        if (Bit & 0x80000000) {
          G.Player_pRoom_kan_t_ptr = H + 1;
          G.Player_pRoom_seq_t_ptr = (ulong *)(Top_p + Get_le32(Head + 1));
        }
      } else {
        if (Bit & 1) {
          G.Player_pRoom_kan_t_ptr = H + 1;
          G.Player_pRoom_seq_t_ptr = (ulong *)(Top_p + Get_le32(Head + 1));
        }
      }
      Bit >>= 1;
      while (Bit != 0) {
        if ((Bit & 1) && (G.pEnemy[j + 1]->Be_flg & BE_ACTIVE)) {
          G.pEnemy[j + 1]->pRoom_kan_t_ptr = H + 1;
          G.pEnemy[j + 1]->pRoom_seq_t_ptr = (ulong *)(Top_p + Get_le32(Head + 1));
        }
        Bit >>= 1;
        j++;
      }
      Head += 2;
      j = 0;
    } while (--i);
  }
}

void Em_dead_flg_on(ENEMY_WORK *pEm) {
  if (G.Stage_no >= 3) {
    Flg_on(G.Enemy_flg2, pEm->Em_set_flg);
  } else if (G.Status_flg & STAT_SURVIVOR) {
    Flg_on(G.Enemy_flg2, pEm->Em_set_flg);
  } else {
    Flg_on(G.Enemy_flg, pEm->Em_set_flg);
  }
}

ulong Aida_Jh_init(ENEMY_WORK *pEm, ulong Mem_top) {
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, Aida_jh0_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, Aida_jh1_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, Aida_jh2_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, Aida_jh4_head, Mem_top);
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, Aida_jh5_head, Mem_top);
  return Mem_top;
}

void Aida_Jh_move(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  PARTS_W *pTmp;
  MATRIX M;

  pP_ptr = pEm->pSin_parts_ptr;
  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &pP_ptr->Workm);
  CompM(&pP_ptr->Workm, (MATRIX *)pP_ptr[1].M, &pP_ptr[1].Workm);
  CompM(&pP_ptr[1].Workm, (MATRIX *)pP_ptr[2].M, &pP_ptr[2].Workm);
  CompM(&pP_ptr[1].Workm, (MATRIX *)pP_ptr[5].M, &pP_ptr[5].Workm);
  CompM(&pP_ptr->Workm, (MATRIX *)pP_ptr[9].M, &pP_ptr[9].Workm);
  CompM(&pP_ptr->Workm, (MATRIX *)pP_ptr[12].M, &pP_ptr[12].Workm);
  MulJh(pEm, pP_ptr, Aida_jh0_head);
  MulJh(pEm, pP_ptr, Aida_jh1_head);
  MulJh(pEm, pP_ptr, Aida_jh2_head);
  MulJh(pEm, pP_ptr, Aida_jh4_head);
  MulJh(pEm, pP_ptr, Aida_jh5_head);
  Aida_Jh_sort(pEm);
  if (G.Status_flg & STAT_MIRROR) {
    Parts_work_copy(pEm);
    pTmp = pEm->pSin_parts_ptr;
    pEm->pSin_parts_ptr = pEm->pM_char_ptr;
    MulJh(pEm, pP_ptr, Aida_jh0_head);
    MulJh(pEm, pP_ptr, Aida_jh1_head);
    MulJh(pEm, pP_ptr, Aida_jh2_head);
    MulJh(pEm, pP_ptr, Aida_jh4_head);
    MulJh(pEm, pP_ptr, Aida_jh5_head);
    M = GsWSMATRIX;
    GsWSMATRIX = GsMWSMATRIX;
    Aida_Jh_sort(pEm);
    GsWSMATRIX = M;
    pEm->pSin_parts_ptr = pTmp;
  }
}

ulong Kg_Jh_init(ENEMY_WORK *pEm, ulong Mem_top) {
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr + 2, Kg_jh0_head, Mem_top);
  return Mem_top;
}

void Kg_Jh_move(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr + 2;
  MulJh(pEm, pP_ptr, Kg_jh0_head);
  Jh_sort(pEm, pP_ptr);
}

ulong Mirror_Jh_init(ENEMY_WORK *pEm, ulong Mem_top) {
  Mem_top = Jh_set(pEm, pEm->pSin_parts_ptr, Mirror_jh_head, Mem_top);
  return Mem_top;
}

void Mirror_draw(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  PARTS_W *pTmp;
  MATRIX M;

  pP_ptr = pEm->pSin_parts_ptr;
  MulJh(pEm, pP_ptr, Mirror_jh_head);
  Jh_sort(pEm, pP_ptr);
  if (G.Status_flg & STAT_MIRROR) {
    Parts_work_copy(pEm);
    pTmp = pEm->pSin_parts_ptr;
    pEm->pSin_parts_ptr = pEm->pM_char_ptr;
    MulJh(pEm, pP_ptr, Mirror_jh_head);
    M = GsWSMATRIX;
    GsWSMATRIX = GsMWSMATRIX;
    Jh_sort(pEm, pEm->pSin_parts_ptr);
    GsWSMATRIX = M;
    pEm->pSin_parts_ptr = pTmp;
  }
}

ulong Jh_set(ENEMY_WORK *pEm, PARTS_W *pH_parts, JH_HEAD *pJhh, ulong Mem_top) {
  ulong *pMd;
  ulong Num;
  ulong i;
  SVECTOR *pV;
  SVECTOR *pSv1;
  SVECTOR *pOff;
  JH_TBL *pJt;

  pMd = (ulong *)pH_parts->pTmd;
  Num = pJhh->Vn_num;
  pJhh->p0Vec = (SVECTOR *)Mem_top;
  Mem_top += Num * sizeof(SVECTOR);
  pJhh->p0Nor = (SVECTOR *)Mem_top;
  Mem_top += Num * sizeof(SVECTOR);
  pJhh->p1Vec = (SVECTOR *)Mem_top;
  Mem_top += Num * sizeof(SVECTOR);
  pJhh->p1Nor = (SVECTOR *)Mem_top;
  Mem_top += Num * sizeof(SVECTOR);
  pJhh->p0Ovec = (SVECTOR *)Mem_top;
  i = Num;
  pV = (SVECTOR *)pMd[0];
  pSv1 = (SVECTOR *)Mem_top;
  pOff = &pJhh->Parts0_off;
  Mem_top += Num * sizeof(SVECTOR);
  pJt = pJhh->pJh;
  do {
    pSv1->vx = pOff->vx + pV[pJt->Point].vx;
    pSv1->vy = pOff->vy + pV[pJt->Point].vy;
    pSv1->vz = pOff->vz + pV[pJt->Point].vz;
    pSv1++;
    pJt++;
  } while (--i);
  pJhh->p1Ovec = (SVECTOR *)Mem_top;
  i = Num;
  pV = (SVECTOR *)pMd[0];
  pSv1 = (SVECTOR *)Mem_top;
  pOff = &pJhh->Parts1_off;
  Mem_top += Num * sizeof(SVECTOR);
  pJt = pJhh->pJh;
  do {
    pSv1->vx = pOff->vx + pV[pJt->Point].vx;
    pSv1->vy = pOff->vy + pV[pJt->Point].vy;
    pSv1->vz = pOff->vz + pV[pJt->Point].vz;
    pSv1++;
    pJt++;
  } while (--i);
  pJhh->p0Onor = (SVECTOR *)Mem_top;
  i = Num;
  pV = (SVECTOR *)pMd[2];
  pSv1 = (SVECTOR *)Mem_top;
  Mem_top += Num * sizeof(SVECTOR);
  pJt = pJhh->pJh;
  do {
    pSv1->vx = pV[pJt->Point].vx;
    pSv1->vy = pV[pJt->Point].vy;
    pSv1->vz = pV[pJt->Point].vz;
    pSv1++;
    pJt++;
  } while (--i);
  return Mem_top;
}

void MulJh(ENEMY_WORK *pEm, PARTS_W *pH_parts, JH_HEAD *pJhh) {
  MATRIX M;
  ulong Num;
  long Per2;
  long tx;
  long ty;
  long tz;
  ulong *pMd;
  MATRIX *pWm;
  SVECTOR *pOv;
  SVECTOR *pVec;
  SVECTOR *pOn;
  SVECTOR *pNor;
  ulong i;
  ulong k;
  SVECTOR *pN1;
  SVECTOR *pDstN;
  JH_TBL *pJt;
  ulong P;
  SVECTOR *pD;

  pMd = (ulong *)pH_parts->pTmd;
  pWm = &pEm->pSin_parts_ptr[pJhh->Parts0_no].Workm;
  pOv = pJhh->p0Ovec;
  pVec = pJhh->p0Vec;
  pOn = pJhh->p0Onor;
  pNor = pJhh->p0Nor - 1;
  i = Num = pJhh->Vn_num;
  SetRotMatrix(pWm);
  tx = pWm->t[0];
  ty = pWm->t[1];
  tz = pWm->t[2];
  k = 0;
  goto loop;
pass1:
  pWm = &pEm->pSin_parts_ptr[pJhh->Parts1_no].Workm;
  pOv = pJhh->p1Ovec;
  pVec = pJhh->p1Vec;
  pOn = pJhh->p0Onor;
  pNor = pJhh->p1Nor - 1;
  i = Num;
  SetRotMatrix(pWm);
  tx = pWm->t[0];
  ty = pWm->t[1];
  tz = pWm->t[2];
  k = 1;
loop:
  do {
    pNor++;
    ApplyMatrixSV(pWm, pOv, pVec);
    ApplyMatrixSV(pWm, pOn, pNor);
    pVec->vx += (short)tx;
    pVec->vy += (short)ty;
    pVec->vz += (short)tz;
    pOv++;
    pVec++;
    pOn++;
  } while (--i);
  if (!k) {
    goto pass1;
  }
  pOv = pJhh->p0Vec;
  pVec = pJhh->p1Vec;
  pOn = (SVECTOR *)pMd[0];
  pNor = pJhh->p0Nor;
  pN1 = pJhh->p1Nor;
  pDstN = (SVECTOR *)pMd[2];
  i = Num;
  pJt = pJhh->pJh;
  do {
    P = pJt->Point;
    k = pJt->Per;
    if (k == 0x1000) {
      ((ulong *)&pOn[P])[0] = ((ulong *)pOv)[0];
      ((ulong *)&pOn[P])[1] = ((ulong *)pOv)[1];
      ((ulong *)&pDstN[P])[0] = ((ulong *)pNor)[0];
      ((ulong *)&pDstN[P])[1] = ((ulong *)pNor)[1];
    } else if (k == 0) {
      ((ulong *)&pOn[P])[0] = ((ulong *)pVec)[0];
      ((ulong *)&pOn[P])[1] = ((ulong *)pVec)[1];
      ((ulong *)&pDstN[P])[0] = ((ulong *)pN1)[0];
      ((ulong *)&pDstN[P])[1] = ((ulong *)pN1)[1];
    } else {
      goto blend;
    }
    pJt++;
    pOv++;
    pVec++;
    pNor++;
    pN1++;
    i--;
    goto tail;
  blend:
    Per2 = 0x1000 - k;
    pJt++;
    i--;
    pD = &pOn[P];
    LoadAverageShort12(pOv, pVec, k, Per2, pD);
    pOv++;
    pVec++;
    pD = &pDstN[P];
    LoadAverageShort12(pNor, pN1, k, Per2, pD);
    pNor++;
    pN1++;
  tail:
    TransposeMatrix(&pH_parts->Workm, &M);
    pOn[P].vx -= pH_parts->Workm.t[0];
    pOn[P].vy -= pH_parts->Workm.t[1];
    pOn[P].vz -= pH_parts->Workm.t[2];
    ApplyMatrixSV(&M, &pOn[P], &pOn[P]);
    ApplyMatrixSV(&M, &pDstN[P], &pDstN[P]);
  } while (i);
}

void Aida_Jh_sort(ENEMY_WORK *pEm) {
  MATRIX M;
  MATRIX M2;
  ulong Tmd;
  ulong Tmd2;
  ulong Rgb;
  ulong Attr;
  PARTS_W *pP;

  pP = pEm->pSin_parts_ptr;
  pP->Be_flg &= ~4;
  Set_light(pP->Workm.t);
  SetColorMatrix(&COLORMATRIX);
  Light_mtx_save(pEm->Work_no);
  CompM(&GsWSMATRIX, &pP->Workm, &M);
  CompM(&LIGHTMATRIX, &pP->Workm, &M2);
  if (!Hit_ck_point4((VECTOR *)&pEm->Pos_x, G.Cccut) || (pEm->Be_flg & BE_NO_DRAW)) {
    return;
  }
  SetRotMatrix(&M);
  SetTransMatrix(&M);
  SetLightMatrix(&M2);
  pP = pEm->pSin_parts_ptr;
  Tmd = pP->pTmd;
  Tmd2 = pP->pTmd2;
  Attr = pP->Attribute;
  Rgb = pP->Poly_rgb;
  pP->Be_flg |= 4;
}

void Jh_sort(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  MATRIX M;
  MATRIX M1;
  MATRIX M2;
  VECTOR V;
  ulong Tmd;
  ulong Tmd2;
  ulong Rgb;
  ulong Attr;

  pP_ptr->Be_flg &= ~4;
  if (pP_ptr->Be_flg & PARTS_ON) {
    Set_light(pEm->pSin_parts_ptr->Workm.t);
    SetColorMatrix(&COLORMATRIX);
    Light_mtx_save(pEm->Work_no);
    CompM(&GsWSMATRIX, &pP_ptr->Workm, &M);
    CompM(&LIGHTMATRIX, &pP_ptr->Workm, &M1);
    if (pP_ptr->Be_flg & PARTS_SCALE) {
      M2 = pP_ptr->Workm;
      V.vx = pP_ptr->Size_x;
      V.vy = pP_ptr->Size_y;
      V.vz = pP_ptr->Size_z;
      ScaleMatrix(&M, &V);
    }
    if (pP_ptr->Be_flg & PARTS_WSCALE) {
      M2 = GsIDMATRIX;
      M2.t[0] = pP_ptr->Workm.t[0];
      M2.t[1] = pP_ptr->Workm.t[1];
      M2.t[2] = pP_ptr->Workm.t[2];
      V.vx = pP_ptr->Size_x;
      V.vy = pP_ptr->Size_y;
      V.vz = pP_ptr->Size_z;
      ScaleMatrix(&M2, &V);
      MulMatrix0(&M2, &pP_ptr->Workm, &M2);
      CompM(&GsWSMATRIX, &M2, &M);
    }
    if (!Hit_ck_point4((VECTOR *)&pEm->Pos_x, G.Cccut) || (pEm->Be_flg & BE_NO_DRAW)) {
      return;
    }
    SetRotMatrix(&M);
    SetTransMatrix(&M);
    SetLightMatrix(&M1);
    Tmd = pP_ptr->pTmd;
    Tmd2 = pP_ptr->pTmd2;
    Attr = pP_ptr->Attribute;
    Rgb = pP_ptr->Poly_rgb;
    pP_ptr->Be_flg |= 4;
  }
}

JH_TBL Aida_jh0_tbl[73] = {
  {25, 0x1000}, {26, 0x1000}, {17, 0x1000}, {28, 0x1000}, {37, 0x1000}, {36, 0x1000},
  {38, 0x1000}, {3, 0x1000}, {8, 0x1000}, {9, 0x1000}, {6, 0x1000}, {7, 0x1000},
  {22, 0x1000}, {10, 0x1000}, {34, 0x1000}, {103, 0x1000}, {35, 0x1000}, {13, 0x1000},
  {4, 0x1000}, {29, 0x1000}, {33, 0x1000}, {18, 0x1000}, {31, 0x1000}, {0, 0x1000},
  {14, 0x1000}, {5, 0x1000}, {1, 0x1000}, {27, 0x1000}, {12, 0x1000}, {30, 0x1000},
  {24, 0x1000}, {20, 0x1000}, {23, 0x1000}, {104, 0x1000}, {40, 0x1000}, {41, 0x1000},
  {11, 0x1000}, {19, 0x1000}, {39, 0x1000}, {15, 0x1000}, {47, 0xC00}, {54, 0xC00},
  {49, 0xC00}, {105, 0xC00}, {55, 0xC00}, {53, 0xC00}, {48, 0xC00}, {65, 0x800},
  {68, 0x800}, {69, 0x800}, {106, 0x800}, {70, 0x800}, {66, 0x800}, {67, 0x800},
  {77, 0x400}, {79, 0x400}, {64, 0x400}, {59, 0x400}, {75, 0x400}, {76, 0x400},
  {78, 0x400}, {74, 0x400}, {63, 0x400}, {58, 0}, {83, 0}, {82, 0},
  {62, 0}, {110, 0}, {117, 0}, {87, 0}, {61, 0}, {85, 0},
  {86, 0}
};
JH_HEAD Aida_jh0_head[1] = {{0, 1, 73, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {0, 0, 0, 0}, Aida_jh0_tbl}};
JH_TBL Aida_jh1_tbl[23] = {
  {97, 0}, {100, 0}, {73, 0}, {99, 0}, {120, 0}, {109, 0},
  {118, 0}, {122, 0}, {108, 0}, {112, 0}, {91, 0}, {90, 0},
  {88, 0}, {92, 0}, {94, 0}, {84, 0}, {98, 0}, {96, 0},
  {93, 0}, {95, 0}, {81, 0}, {102, 0}, {101, 0}
};
JH_HEAD Aida_jh1_head[1] = {{1, 2, 23, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {25, -199, 140, 0}, Aida_jh1_tbl}};
JH_TBL Aida_jh2_tbl[23] = {
  {52, 0}, {50, 0}, {32, 0}, {16, 0}, {121, 0}, {115, 0},
  {119, 0}, {123, 0}, {107, 0}, {111, 0}, {72, 0}, {80, 0},
  {71, 0}, {89, 0}, {42, 0}, {2, 0}, {57, 0}, {44, 0},
  {21, 0}, {46, 0}, {43, 0}, {51, 0}, {45, 0}
};
JH_HEAD Aida_jh2_head[1] = {{1, 5, 23, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {25, -199, -139, 0}, Aida_jh2_tbl}};
JH_TBL Aida_jh4_tbl[18] = {
  {9, 0xDF4}, {8, 0xDF4}, {140, 0x800}, {134, 0x800}, {125, 0x800}, {124, 0x800},
  {139, 0}, {133, 0}, {148, 0}, {147, 0}, {132, 0}, {141, 0},
  {135, 0}, {138, 0}, {129, 0}, {128, 0}, {130, 0}, {131, 0}
};
JH_HEAD Aida_jh4_head[1] = {{0, 9, 18, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {40, 571, 285, 0}, Aida_jh4_tbl}};
JH_TBL Aida_jh5_tbl[18] = {
  {6, 0xDF4}, {7, 0xDF4}, {56, 0x800}, {146, 0x800}, {126, 0x800}, {127, 0x800},
  {136, 0}, {116, 0}, {149, 0}, {150, 0}, {113, 0}, {114, 0},
  {137, 0}, {60, 0}, {144, 0}, {145, 0}, {143, 0}, {142, 0}
};
JH_HEAD Aida_jh5_head[1] = {{0, 12, 18, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {40, 571, -285, 0}, Aida_jh5_tbl}};
JH_TBL Kg_jh0_tbl[52] = {
  {2, 0x1000}, {4, 0x1000}, {5, 0x1000}, {12, 0x1000}, {15, 0x1000}, {0, 0xC00},
  {1, 0xC00}, {3, 0xC00}, {6, 0xC00}, {7, 0xC00}, {13, 0xC00}, {26, 0xC00},
  {22, 0x800}, {31, 0x800}, {23, 0x800}, {8, 0x800}, {24, 0x800}, {27, 0x800},
  {25, 0x800}, {32, 0x400}, {33, 0x400}, {30, 0x400}, {9, 0x400}, {28, 0x400},
  {29, 0x400}, {11, 0x400}, {19, 0}, {21, 0}, {18, 0}, {14, 0},
  {16, 0}, {17, 0}, {10, 0}, {20, 0}, {43, 0xE00}, {46, 0xE00},
  {40, 0xE00}, {49, 0xE00}, {37, 0xE00}, {34, 0xE00}, {44, 0x800}, {47, 0x800},
  {41, 0x800}, {50, 0x800}, {38, 0x800}, {35, 0x800}, {45, 0}, {48, 0},
  {42, 0}, {51, 0}, {39, 0}, {36, 0}
};
JH_HEAD Kg_jh0_head[1] = {{2, 3, 52, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {-504, 0, 0, 0}, Kg_jh0_tbl}};
JH_TBL Mirror_jh_tbl[73] = {
  {5, 0x1000}, {7, 0x1000}, {9, 0x1000}, {6, 0x1000}, {4, 0x1000}, {8, 0x1000},
  {11, 0x1000}, {14, 0x1000}, {13, 0x1000}, {28, 0x1000}, {21, 0x1000}, {22, 0x1000},
  {23, 0x1000}, {20, 0x1000}, {39, 0x1000}, {38, 0x1000}, {34, 0x1000}, {43, 0x1000},
  {44, 0x1000}, {46, 0x1000}, {42, 0x1000}, {41, 0x1000}, {45, 0x1000}, {40, 0x1000},
  {65, 0x1000}, {69, 0x1000}, {66, 0x1000}, {67, 0x1000}, {68, 0x1000}, {70, 0x1000},
  {71, 0x1000}, {72, 0x1000}, {16, 0xE00}, {10, 0xE00}, {17, 0xE00}, {3, 0xC00},
  {36, 0xC00}, {33, 0xC00}, {24, 0xC00}, {26, 0xC00}, {32, 0xC00}, {35, 0xC00},
  {31, 0x800}, {12, 0x800}, {30, 0x800}, {18, 0x800}, {37, 0x800}, {15, 0x800},
  {19, 0x800}, {0, 0x400}, {1, 0x400}, {25, 0x400}, {2, 0x400}, {27, 0x400},
  {29, 0x400}, {56, 0x400}, {49, 0x400}, {48, 0x400}, {50, 0x400}, {57, 0x400},
  {47, 0x400}, {51, 0x200}, {58, 0x200}, {53, 0}, {61, 0}, {62, 0},
  {54, 0}, {55, 0}, {60, 0}, {59, 0}, {52, 0}, {64, 0},
  {63, 0}
};
JH_HEAD Mirror_jh_head[1] = {{0, 1, 73, 0, 0, 0, 0, {0, 0, 0, 0}, 0, 0, 0, 0, {29, 19, 0, 0}, Mirror_jh_tbl}};
