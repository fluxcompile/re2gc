#include "enemy.h"
#include "libgte.h"
#include "msl_func.h"
#include "om.h"
#include "sca.h"
#include "sub.h"

/* Wall and floor collision against the room's collision blocks (SCA_DATA). */

ulong Sca_hit_box(ENEMY_WORK *pEm, long R, SCA_DATA *pScd);
ulong Sca_hosei_box(ENEMY_WORK *pEm, SVECTOR *pOld, long X, long Z);
ulong Sca_hit_naname_a(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_hit_naname_b(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_hit_naname_c(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_hit_naname_d(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_hit_hishi(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_hit_circle(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_hit_koban_x(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_hit_koban_z(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_hit_slope(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_hit_curve(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
ulong Sca_ck_naname_a(VECTOR *pPos, long R, SCA_DATA *pT_xz);
ulong Sca_ck_naname_b(VECTOR *pPos, long R, SCA_DATA *pT_xz);
ulong Sca_ck_naname_c(VECTOR *pPos, long R, SCA_DATA *pT_xz);
ulong Sca_ck_naname_d(VECTOR *pPos, long R, SCA_DATA *pT_xz);
ulong Sca_ck_hishi(VECTOR *pPos, long R, SCA_DATA *pT_xz);
ulong Sca_ck_circle(VECTOR *pPos, long R, SCA_DATA *pT_xz);
long Sca_get_slope_high(long Pos_x, long Pos_z, long R, SCA_DATA *pT_xz);
ushort Sca_get_dir_super_tmp(long X, long Z, long Sx, long Sz, long Sw, long Sd);
ushort Sca_get_pos_super_tmp(long X, long Z, long Sx, long Sz, long Sw, long Sd, long *pX, long *pZ);
long Sca_get_high(SCA_DATA *pSca_dat);
long Sca_get_low(SCA_DATA *pSca_dat);

#ifndef DOL
ulong (*Sca_rtn_tbl[14])(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) = {
  Sca_hit_box, Sca_hit_naname_a, Sca_hit_naname_b, Sca_hit_naname_c, Sca_hit_naname_d, Sca_hit_hishi, Sca_hit_circle,
  Sca_hit_koban_x, Sca_hit_koban_z, Sca_hit_box, Sca_hit_box, Sca_hit_slope, Sca_hit_box, Sca_hit_curve
};
#endif
uchar Sca_no_ck_tbl[16] = {0, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0};

#ifndef DOL
static SCA_DATA **pSca_data;
static short Hit_flg;
static long Old_x;
static long Old_z;
SCA_DATA *pStairs;
static short Hit_flg_om;
static SCA_DATA Tmp_Scd;
long Ground_in_flg;
static short Gnd_y;
long Ground_in_pos;
long Ceiling_in_pos;
long Ceiling;
#endif
static ulong In_flg;

#ifndef DOL
static inline ulong Sca_get_area(long X, long Z, long Sx, long Sz) {
  ulong Fbit;

  Fbit = 1 << ((ulong)(X - Sx) >> 31);
  Fbit <<= ((Z - Sz) & 0x80000000) >> 30;
  return Fbit;
}

ulong Sca_ck_hit(VECTOR *pPos, long R, ulong Floor, ulong Flg) {
  SCA_DATA *pT_xz;
  SCA_DATA *pT_xz_end;
  ENEMY_WORK *pEm;
  ulong Att;
  ulong Area;
  long Pos_x;
  long Pos_z;
  GLOBAL *pG;
  short sc_dirY;
  long Dif;
  ushort D;
  ushort W;
  long Dx;
  long Dz;

  pG = &G;
  pSca_data = pG->pSca_hit_data;
  *pSca_data = 0;
  pEm = pG->pEm;
  Att = Flg & 0xffff;
  Flg >>= 16;
  pT_xz = pG->pRoom->pSca;
  pT_xz_end = pT_xz + ((SCA_HEAD *)pT_xz)->Num;
  Pos_x = pPos->vx;
  Pos_z = pPos->vz;
  Area = Sca_get_area(Pos_x, Pos_z, pT_xz->X, pT_xz->Z);
  Pos_x += R;
  Pos_z += R;
  Hit_flg = 0;
next:
  if (++pT_xz != pT_xz_end) {
  loop:
    if (!(pT_xz->Type & Area)) {
      goto next;
    }
    if (R & 1) {
      Dx = pT_xz->X + (pT_xz->W >> 1) - Pos_x;
      Dz = pT_xz->Z + (pT_xz->D >> 1) - Pos_z;
      sc_dirY = (ratan2(Dz, Dx) - pEm->Cdir_y) & 0xfff;
      if ((sc_dirY & 0xc00) == 0xc00) {
        sc_dirY = 0x400 - (sc_dirY - 0xc00);
      } else if ((sc_dirY & 0x800) == 0x800) {
        sc_dirY = sc_dirY - 0x800;
      } else if ((sc_dirY & 0x400) == 0x400) {
        sc_dirY = 0x400 - (sc_dirY - 0x400);
      }
      D = pEm->Atd[0].D;
      W = pEm->Atd[0].W;
      if (D < W) {
        R = D + ((W - D) * rcos(sc_dirY) >> 12);
      } else {
        R = W + ((D - W) * rsin(sc_dirY) >> 12);
      }
      Pos_x = pPos->vx + R;
      Pos_z = pPos->vz + R;
    }
    if ((ulong)(Pos_x - pT_xz->X) < pT_xz->W + R * 2 && (ulong)(Pos_z - pT_xz->Z) < pT_xz->D + R * 2) {
      if (!(pT_xz->Id & Att) || (pT_xz->Id & Flg)) {
        goto next;
      }
      if (!(pT_xz->Floor & Floor)) {
        goto next;
      }
      *pSca_data = pT_xz;
      *++pSca_data = 0;
      if (Flg) {
        Old_x = pEm->Atd[0].X;
        Old_z = pEm->Atd[0].Z;
        if ((*Sca_rtn_tbl[pT_xz->Id & 0xf])(pEm, R, pT_xz)) {
          Hit_flg |= 1;
          Dif = pEm->Atd[0].X - Old_x;
          Pos_x += Dif;
          pEm->Pos_x += Dif;
          pEm->Base_pos_x += (short)Dif;
          Dif = pEm->Atd[0].Z - Old_z;
          Pos_z += Dif;
          pEm->Pos_z += Dif;
          pEm->Base_pos_z += (short)Dif;
          if (Dif) {
            pEm->Be_flg |= BE_SCA_PUSHED;
          }
        }
        goto next;
      }
      switch (pT_xz->Id & 0xf) {
        case 0:
          Hit_flg |= 1;
          goto next;
        case 1:
          Hit_flg |= Sca_ck_naname_a((VECTOR *)&pEm->Atd[0].X, R, pT_xz);
          goto next;
        case 2:
          Hit_flg |= Sca_ck_naname_b((VECTOR *)&pEm->Atd[0].X, R, pT_xz);
          goto next;
        case 3:
          Hit_flg |= Sca_ck_naname_c((VECTOR *)&pEm->Atd[0].X, R, pT_xz);
          goto next;
        case 4:
          Hit_flg |= Sca_ck_naname_d((VECTOR *)&pEm->Atd[0].X, R, pT_xz);
          goto next;
        case 5:
          Hit_flg |= Sca_ck_hishi((VECTOR *)&pEm->Atd[0].X, R, pT_xz);
          goto next;
        case 6:
          Hit_flg |= Sca_ck_circle((VECTOR *)&pEm->Atd[0].X, R, pT_xz);
          goto next;
        case 7:
          Hit_flg |= 1;
          goto next;
        case 8:
          Hit_flg |= 1;
          goto next;
        case 9:
          Hit_flg |= 3;
          goto next;
        case 10:
          Hit_flg |= 4;
          goto next;
        case 11:
          Hit_flg |= 8;
          goto next;
        case 12:
          Hit_flg |= 0x10;
          pStairs = pT_xz;
          goto next;
      }
    }
    if (++pT_xz != pT_xz_end) {
      goto loop;
    }
  }
  return Hit_flg;
}

ulong Sca_ck_hit_om(OBJ_MODEL_WORK *pOm, ulong Att, ulong Flg) {
  SCA_DATA *pT_xz;
  SCA_DATA *pT_xz_end;
  long Rx;
  long Rz;
  ulong Floor;
  ushort Area;
  long Pos_x;
  long Pos_z;
  long Old_x;
  long Old_z;

  Att = 0x4000;
  if (pOm->Be_flg & BE_NO_SCA) {
    return 0;
  }
  pT_xz = G.pRoom->pSca;
  pT_xz_end = G.pRoom->pSca + ((SCA_HEAD *)pT_xz)->Num;
  Pos_x = pOm->M.t[0] + pOm->Atd_atw_x;
  Pos_z = pOm->M.t[2] + pOm->Atd_atw_z;
  Area = Sca_get_area(Pos_x, Pos_z, pT_xz->X, pT_xz->Z);
  Rx = pOm->Atd_W;
  Rz = pOm->Atd_D;
  Pos_x += Rx;
  Pos_z += Rz;
  Rx *= 2;
  Rz *= 2;
  Floor = 1 << pOm->nFloor;
  Hit_flg_om = 0;
loop2:
  if (++pT_xz != pT_xz_end) {
  loop:
    if (!(pT_xz->Type & Area)) {
      goto loop2;
    }
    if ((ulong)(Pos_x - pT_xz->X) < pT_xz->W + Rx && (ulong)(Pos_z - pT_xz->Z) < pT_xz->D + Rz) {
      if (!(pT_xz->Id & Att) || (pT_xz->Id & Flg)) {
        goto loop2;
      }
      if (!(pT_xz->Floor & Floor)) {
        goto loop2;
      }
      if ((pT_xz->Id & 0xf) != 10) {
        if (Flg) {
          Old_x = pOm->Atd_x;
          Old_z = pOm->Atd_z;
          Sca_hit_box((ENEMY_WORK *)pOm, Rz >> 1, pT_xz);
          Pos_x = pOm->M.t[0] + pOm->Atd_atw_x + (Rx >> 1);
          Pos_z = pOm->M.t[2] + pOm->Atd_atw_z + (Rz >> 1);
        }
        Hit_flg_om |= 1;
      } else {
        Hit_flg_om |= 4;
      }
    }
    if (++pT_xz != pT_xz_end) {
      goto loop;
    }
  }
  return Hit_flg_om;
}

ulong Sca_hit_box(ENEMY_WORK *pEm, long R, SCA_DATA *pScd) {
  long Dx;
  long Dz;
  long Wx;
  long Wz;
  long Cx;
  long Cz;
  ulong Old_flg;
  long Dold;
  long Tmp_z;
  long Tmp_x;
  long Tmp;
  ATD *pAtd;

  Dx = pEm->Sca_old_x + pEm->Atd[0].W - pScd->X;
  Dz = pEm->Sca_old_z + pEm->Atd[0].D - pScd->Z;
  Wx = pScd->W + pEm->Atd[0].W * 2;
  Wz = pScd->D + pEm->Atd[0].D * 2;
  Old_flg = ((ulong)Dx >= (ulong)(pScd->W + pEm->Atd[0].W * 2)) << 1;
  Old_flg |= (ulong)Dz >= (ulong)(pScd->D + pEm->Atd[0].D * 2);
  if (Dx == -1 || Dx == pScd->W + pEm->Atd[0].W * 2 + 1) {
    Old_flg = 2;
  }
  if (Dz == -1 || Dz == pScd->D + pEm->Atd[0].D * 2 + 1) {
    Old_flg = 1;
  }
  if (!Old_flg) {
    pAtd = pEm->Atd;
    Tmp_x = pScd->W + pScd->X + pAtd->W - pEm->Atd[0].X + 1;
    Tmp = pScd->X - pAtd->W - pEm->Atd[0].X - 1;
    if (Tmp_x > Tmp * -1) {
      Tmp_x = Tmp;
    }
    Tmp_z = pScd->D + pScd->Z + R - pEm->Atd[0].Z + 1;
    Tmp = pScd->Z - R - pEm->Atd[0].Z - 1;
    if (Tmp_z > Tmp * -1) {
      Tmp_z = Tmp;
    }
    return Sca_hosei_box(pEm, (SVECTOR *)&pEm->Sca_old_x, Tmp_x, Tmp_z);
  }
  if (Old_flg & 2) {
    Dold = pEm->Atd[0].X - pEm->Sca_old_x;
    Wx = pEm->Atd[0].W + pScd->W / 2 + 1;
    Cx = pScd->X + pScd->W / 2;
    pEm->Atd[0].X = Cx + (Dold < 0 ? Wx : -Wx);
  }
  if (Old_flg & 1) {
    Dold = pEm->Atd[0].Z - pEm->Sca_old_z;
    Wz = pEm->Atd[0].D + pScd->D / 2 + 1;
    Cz = pScd->Z + pScd->D / 2;
    pEm->Atd[0].Z = Cz + (Dold < 0 ? Wz : -Wz);
  }
  return 1;
}

ulong Sca_hosei_box(ENEMY_WORK *pEm, SVECTOR *pOld, long X, long Z) {
  long Pm;

  Pm = ((X ^ (pEm->Atd[0].X - pEm->Sca_old_x)) & 0x80000000) >> 31;
  Pm |= ((Z ^ (pEm->Atd[0].Z - pEm->Sca_old_z)) & 0x80000000) >> 30;
  switch (Pm) {
    case 1:
      if (__abs(X) <= 400) {
        pEm->Atd[0].X += X;
        return 1;
      }
      goto Both;
    case 2:
      if (__abs(Z) <= 400) {
        pEm->Atd[0].Z += Z;
        return 1;
      }
    case 3:
    Both:
      if (__abs(X) < __abs(Z)) {
        if (__abs(X) > 800) {
          break;
        }
        pEm->Atd[0].X += X;
      } else {
        if (__abs(Z) > 800) {
          break;
        }
        pEm->Atd[0].Z += Z;
      }
      return 1;
    default:
      if (__abs(X) < __abs(Z)) {
        pEm->Atd[0].X += X;
      } else {
        pEm->Atd[0].Z += Z;
      }
      return 1;
  }
  pEm->Atd[0].X = pEm->Sca_old_x;
  pEm->Atd[0].Z = pEm->Sca_old_z;
  return 1;
}

ulong Sca_hit_naname_a(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  long Pos_z;
  long ZZ;
  long Tmp;
  long X0;
  long Y0;
  long Pos_x;
  long X1;
  long Y1;
  long Dx;
  long Dz;
  long Ck;

  Pos_x = pEm->Atd[0].X;
  Pos_z = pEm->Atd[0].Z;
  ZZ = (-(R * 2) - pT_xz->D) * (Pos_x - (pT_xz->X - R));
  ZZ /= pT_xz->W + R * 2;
  if (ZZ < Pos_z - (pT_xz->D + pT_xz->Z)) {
    X0 = pT_xz->X / 18;
    Y0 = (pT_xz->D + pT_xz->Z) / 18;
    X1 = (pT_xz->W + pT_xz->X) / 18;
    Y1 = pT_xz->Z / 18;
    Ck = X1 * Y0 + ((Y1 - Y0) * (pEm->Sca_old_x / 18) - (X1 - X0) * (pEm->Sca_old_z / 18) - X0 * Y1);
    if (Ck < 0) {
      if ((ulong)(Pos_x - pT_xz->X) >= pT_xz->W + R || (ulong)(Pos_z - pT_xz->Z) >= pT_xz->D + R) {
        return 1;
      }
      return Sca_hit_box(pEm, R, pT_xz);
    }
    ZZ = Pos_z - (pT_xz->D + pT_xz->Z) - ZZ;
    Tmp = ZZ * (pT_xz->W + R) / (pT_xz->D + R);
    Dx = ZZ * (Tmp * ZZ) / (Tmp * Tmp + ZZ * ZZ);
    Dz = ZZ * (Tmp * Tmp) / (Tmp * Tmp + ZZ * ZZ);
    if (__abs(Dx) <= 400 && __abs(Dz) <= 400) {
      pEm->Atd[0].X -= Dx;
      pEm->Atd[0].Z -= Dz;
      Ck = (Pos_x / 18 - X0) * (Y1 - Y0) - (Pos_z / 18 - Y0) * (X1 - X0);
      if (Ck >= 0) {
        return 1;
      }
    }
    pEm->Atd[0].X = pEm->Sca_old_x;
    pEm->Atd[0].Z = pEm->Sca_old_z;
    return 1;
    Pos_z = R;
    return Sca_hosei_box(pEm, (SVECTOR *)&pEm->Sca_old_x, Dx, Dz);
  }
  return 0;
}

ulong Sca_ck_naname_a(VECTOR *pPos, long R, SCA_DATA *pT_xz) {
  long ZZ;

  ZZ = (pPos->vx - (pT_xz->X - R)) * (-(long)pT_xz->D - R * 2) / (pT_xz->W + R * 2);
  if (ZZ < pPos->vz - (pT_xz->Z + pT_xz->D + R)) {
    return 1;
  }
  return 0;
}

ulong Sca_hit_naname_b(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  long Pos_z;
  long ZZ;
  long Tmp;
  long X0;
  long Y0;
  short Zd;
  long Pos_x;
  long X1;
  long Y1;
  long Dx;
  long Dz;
  short Xw;
  long Ck;

  Pos_x = pEm->Atd[0].X;
  Pos_z = pEm->Atd[0].Z;
  Xw = pT_xz->W + pT_xz->X;
  Zd = pT_xz->D + pT_xz->Z;
  ZZ = (Zd - (pT_xz->Z - R)) * (Pos_x - pT_xz->X);
  ZZ /= Xw + R - pT_xz->X;
  if (ZZ < Pos_z - (pT_xz->Z - R)) {
    X0 = pT_xz->X / 18;
    Y0 = pT_xz->Z / 18;
    X1 = Xw / 18;
    Y1 = Zd / 18;
    Ck = X1 * Y0 + ((Y1 - Y0) * (pEm->Sca_old_x / 18) - (X1 - X0) * (pEm->Sca_old_z / 18) - X0 * Y1);
    if (Ck < 0) {
      if ((ulong)(Pos_x - (pT_xz->X - R)) >= pT_xz->W + R || (ulong)(Pos_z - pT_xz->Z) >= pT_xz->D + R) {
        return 1;
      }
      return Sca_hit_box(pEm, R, pT_xz);
    }
    ZZ = Pos_z - (pT_xz->Z - R) - ZZ;
    Tmp = ZZ * (Xw + R - pT_xz->X) / (Zd - (pT_xz->Z - R));
    Dx = ZZ * (Tmp * ZZ) / (Tmp * Tmp + ZZ * ZZ);
    Dz = ZZ * (Tmp * Tmp) / (Tmp * Tmp + ZZ * ZZ);
    if (__abs(Dx) <= 400 && __abs(Dz) <= 400) {
      pEm->Atd[0].X += Dx;
      pEm->Atd[0].Z -= Dz;
      Ck = (Pos_x / 18 - X0) * (Y1 - Y0) - (Pos_z / 18 - Y0) * (X1 - X0);
      if (Ck >= 0) {
        return 1;
      }
    }
    pEm->Atd[0].X = pEm->Sca_old_x;
    pEm->Atd[0].Z = pEm->Sca_old_z;
    return 1;
    Pos_z = R;
    return Sca_hosei_box(pEm, (SVECTOR *)&pEm->Sca_old_x, Dx, Dz);
  }
  return 0;
}

ulong Sca_ck_naname_b(VECTOR *pPos, long R, SCA_DATA *pT_xz) {
  long ZZ;

  ZZ = (pPos->vx - (pT_xz->X + pT_xz->W + R)) * -(pT_xz->D + R * 2) / -(pT_xz->W + R * 2);
  if (ZZ < pPos->vz - (pT_xz->Z + pT_xz->D + R)) {
    return 1;
  }
  return 0;
}

ulong Sca_hit_naname_c(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  long Pos_z;
  long ZZ;
  long Tmp;
  long X0;
  long Y0;
  short Xw;
  long Pos_x;
  long Ck;
  long X1;
  long Y1;
  long Dx;
  long Dz;
  short Zd;

  Pos_x = pEm->Atd[0].X;
  Pos_z = pEm->Atd[0].Z;
  Xw = pT_xz->W + pT_xz->X;
  Zd = pT_xz->D + pT_xz->Z;
  ZZ = (Zd + R - pT_xz->Z) * (Pos_x - (pT_xz->X - R));
  ZZ /= Xw - (pT_xz->X - R);
  if (ZZ > Pos_z - pT_xz->Z) {
    X0 = pT_xz->X / 18;
    Y0 = pT_xz->Z / 18;
    X1 = Xw / 18;
    Y1 = Zd / 18;
    Ck = X1 * Y0 + ((Y1 - Y0) * (pEm->Sca_old_x / 18) - (X1 - X0) * (pEm->Sca_old_z / 18) - X0 * Y1);
    if (Ck > 0) {
      if ((ulong)(Pos_x - pT_xz->X) >= pT_xz->W + R || (ulong)(Pos_z - (pT_xz->Z - R)) >= pT_xz->D + R) {
        return 1;
      }
      return Sca_hit_box(pEm, R, pT_xz);
    }
    ZZ = Pos_z - pT_xz->Z - ZZ;
    Tmp = ZZ * (Xw - (pT_xz->X - R)) / (Zd + R - pT_xz->Z);
    Dx = ZZ * (Tmp * ZZ) / (Tmp * Tmp + ZZ * ZZ);
    Dz = ZZ * (Tmp * Tmp) / (Tmp * Tmp + ZZ * ZZ);
    if (__abs(Dx) <= 400 && __abs(Dz) <= 400) {
      pEm->Atd[0].X += Dx;
      pEm->Atd[0].Z -= Dz;
      Ck = (Pos_x / 18 - X0) * (Y1 - Y0) - (Pos_z / 18 - Y0) * (X1 - X0);
      if (Ck <= 0) {
        return 1;
      }
    }
    pEm->Atd[0].X = pEm->Sca_old_x;
    pEm->Atd[0].Z = pEm->Sca_old_z;
    return 1;
    Pos_z = R;
    return Sca_hosei_box(pEm, (SVECTOR *)&pEm->Sca_old_x, Dx, Dz);
  }
  return 0;
}

ulong Sca_ck_naname_c(VECTOR *pPos, long R, SCA_DATA *pT_xz) {
  long ZZ;

  ZZ = (pPos->vx - (pT_xz->X - R)) * (pT_xz->D + R * 2) / (pT_xz->W + R * 2);
  if (ZZ > pPos->vz - (pT_xz->Z - R)) {
    return 1;
  }
  return 0;
}

ulong Sca_hit_naname_d(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  short Zd;
  long Pos_z;
  long ZZ;
  long Tmp;
  long X0;
  long Y0;
  long Pos_x;
  long X1;
  long Y1;
  long Dx;
  long Dz;
  short Xw;
  long Ck;

  Pos_x = pEm->Atd[0].X;
  Pos_z = pEm->Atd[0].Z;
  Xw = pT_xz->W + pT_xz->X;
  Zd = pT_xz->D + pT_xz->Z;
  ZZ = (pT_xz->Z - (Zd + R)) * (Pos_x - pT_xz->X);
  ZZ /= Xw + R - pT_xz->X;
  if (ZZ > Pos_z - (Zd + R)) {
    X0 = pT_xz->X / 18;
    Y0 = Zd / 18;
    X1 = Xw / 18;
    Y1 = pT_xz->Z / 18;
    Ck = X1 * Y0 + ((Y1 - Y0) * (pEm->Sca_old_x / 18) - (X1 - X0) * (pEm->Sca_old_z / 18) - X0 * Y1);
    if (Ck > 0) {
      if ((ulong)(Pos_x - (pT_xz->X - R)) >= pT_xz->W + R || (ulong)(Pos_z - (pT_xz->Z - R)) >= pT_xz->D + R) {
        return 1;
      }
      return Sca_hit_box(pEm, R, pT_xz);
    }
    ZZ = Pos_z - (Zd + R) - ZZ;
    Tmp = ZZ * (Xw + R - pT_xz->X) / (Zd + R - pT_xz->Z);
    Dx = ZZ * (Tmp * ZZ) / (Tmp * Tmp + ZZ * ZZ);
    Dz = ZZ * (Tmp * Tmp) / (Tmp * Tmp + ZZ * ZZ);
    if (__abs(Dx) <= 400 && __abs(Dz) <= 400) {
      pEm->Atd[0].X -= Dx;
      pEm->Atd[0].Z -= Dz;
      Ck = (Pos_x / 18 - X0) * (Y1 - Y0) - (Pos_z / 18 - Y0) * (X1 - X0);
      if (Ck <= 0) {
        return 1;
      }
    }
    pEm->Atd[0].X = pEm->Sca_old_x;
    pEm->Atd[0].Z = pEm->Sca_old_z;
    return 1;
    Pos_z = R;
    return Sca_hosei_box(pEm, (SVECTOR *)&pEm->Sca_old_x, Dx, Dz);
  }
  return 0;
}

ulong Sca_ck_naname_d(VECTOR *pPos, long R, SCA_DATA *pT_xz) {
  long ZZ;

  ZZ = (pPos->vx - (pT_xz->X + pT_xz->W + R)) * (-(long)pT_xz->D - R * 2) / (pT_xz->W + R * 2);
  if (ZZ > pPos->vz - (pT_xz->Z - R)) {
    return 1;
  }
  return 0;
}

ulong Sca_hit_hishi(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  long ZZ;
  long XX;
  long Tmp_x;
  long Tmp_z;
  long Tmp;
  long X1;
  long X0;
  long Y1;
  long Y0;
  short Id;
  short Xw;
  short Zd;
  short Cx;
  short Cz;

  Xw = pT_xz->W + pT_xz->X;
  Zd = pT_xz->D + pT_xz->Z;
  Cx = pT_xz->X + (pT_xz->W >> 1);
  Cz = pT_xz->Z + (pT_xz->D >> 1);
  Id = (pEm->Atd[0].Z - Cz & 0x80000000) >> 30;
  Id |= (ulong)(pEm->Atd[0].X - Cx) >> 31;
  switch (Id) {
    case 0:
      ZZ = (Cz - (Zd + R)) * (pEm->Atd[0].X + pEm->Atd[0].Atw_x - Cx);
      ZZ /= Xw + R - Cx;
      if (ZZ <= pEm->Atd[0].Z + pEm->Atd[0].Atw_z - (Zd + R)) {
        goto Ret0;
      }
      ZZ = pEm->Atd[0].Z + pEm->Atd[0].Atw_z - (Zd + R) - ZZ;
      XX = ZZ * (Xw + R - Cx) / (Zd + R - Cz);
      Tmp_x = ZZ * (XX * ZZ) / (XX * XX + ZZ * ZZ);
      Tmp_z = ZZ * (XX * XX) / (XX * XX + ZZ * ZZ);
      if (__abs(Tmp_x) <= 400 && __abs(Tmp_z) <= 400) {
        pEm->Atd[0].X -= Tmp_x;
        pEm->Atd[0].Z -= Tmp_z;
        X0 = Cx / 18;
        Y0 = Zd / 18;
        X1 = Xw / 18;
        Y1 = Cz / 18;
        Tmp = ((pEm->Atd[0].X + pEm->Atd[0].Atw_x) / 18 - X0) * (Y1 - Y0) -
              ((pEm->Atd[0].Z + pEm->Atd[0].Atw_z) / 18 - Y0) * (X1 - X0);
        if (Tmp <= 0) {
          return 1;
        }
      }
      break;
    case 1:
      ZZ = (Zd + R - Cz) * (pEm->Atd[0].X + pEm->Atd[0].Atw_x - (pT_xz->X - R));
      ZZ /= Cx - (pT_xz->X - R);
      if (ZZ <= pEm->Atd[0].Z + pEm->Atd[0].Atw_z - Cz) {
        goto Ret0;
      }
      ZZ = pEm->Atd[0].Z + pEm->Atd[0].Atw_z - Cz - ZZ;
      XX = ZZ * (Cx - (pT_xz->X - R)) / (Zd + R - Cz);
      Tmp_x = ZZ * (XX * ZZ) / (XX * XX + ZZ * ZZ);
      Tmp_z = ZZ * (XX * XX) / (XX * XX + ZZ * ZZ);
      if (__abs(Tmp_x) <= 400 && __abs(Tmp_z) <= 400) {
        pEm->Atd[0].X += Tmp_x;
        pEm->Atd[0].Z -= Tmp_z;
        X0 = pT_xz->X / 18;
        Y0 = Cz / 18;
        X1 = Cx / 18;
        Y1 = Zd / 18;
        Tmp = ((pEm->Atd[0].X + pEm->Atd[0].Atw_x) / 18 - X0) * (Y1 - Y0) -
              ((pEm->Atd[0].Z + pEm->Atd[0].Atw_z) / 18 - Y0) * (X1 - X0);
        if (Tmp <= 0) {
          return 1;
        }
      }
      break;
    case 2:
      ZZ = (Cz - (pT_xz->Z - R)) * (pEm->Atd[0].X + pEm->Atd[0].Atw_x - Cx);
      ZZ /= Xw + R - Cx;
      if (ZZ >= pEm->Atd[0].Z + pEm->Atd[0].Atw_z - (pT_xz->Z - R)) {
        goto Ret0;
      }
      ZZ = pEm->Atd[0].Z + pEm->Atd[0].Atw_z - (pT_xz->Z - R) - ZZ;
      XX = ZZ * (Xw + R - Cx) / (Cz - (pT_xz->Z - R));
      Tmp_x = ZZ * (XX * ZZ) / (XX * XX + ZZ * ZZ);
      Tmp_z = ZZ * (XX * XX) / (XX * XX + ZZ * ZZ);
      if (__abs(Tmp_x) <= 400 && __abs(Tmp_z) <= 400) {
        pEm->Atd[0].X += Tmp_x;
        pEm->Atd[0].Z -= Tmp_z;
        X0 = Cx / 18;
        Y0 = pT_xz->Z / 18;
        X1 = Xw / 18;
        Y1 = Cz / 18;
        Tmp = ((pEm->Atd[0].X + pEm->Atd[0].Atw_x) / 18 - X0) * (Y1 - Y0) -
              ((pEm->Atd[0].Z + pEm->Atd[0].Atw_z) / 18 - Y0) * (X1 - X0);
        if (Tmp >= 0) {
          return 1;
        }
      }
      break;
    case 3:
      ZZ = (pT_xz->Z - R - Cz) * (pEm->Atd[0].X + pEm->Atd[0].Atw_x - (pT_xz->X - R));
      ZZ /= Cx - (pT_xz->X - R);
      if (ZZ >= pEm->Atd[0].Z + pEm->Atd[0].Atw_z - Cz) {
        goto Ret0;
      }
      ZZ = pEm->Atd[0].Z + pEm->Atd[0].Atw_z - Cz - ZZ;
      XX = ZZ * (Cx - (pT_xz->X - R)) / (Cz - (pT_xz->Z - R));
      Tmp_x = ZZ * (XX * ZZ) / (XX * XX + ZZ * ZZ);
      Tmp_z = ZZ * (XX * XX) / (XX * XX + ZZ * ZZ);
      if (__abs(Tmp_x) <= 400 && __abs(Tmp_z) <= 400) {
        pEm->Atd[0].X -= Tmp_x;
        pEm->Atd[0].Z -= Tmp_z;
        X0 = pT_xz->X / 18;
        Y0 = Cz / 18;
        X1 = Cx / 18;
        Y1 = pT_xz->Z / 18;
        Tmp = ((pEm->Atd[0].X + pEm->Atd[0].Atw_x) / 18 - X0) * (Y1 - Y0) -
              ((pEm->Atd[0].Z + pEm->Atd[0].Atw_z) / 18 - Y0) * (X1 - X0);
        if (Tmp >= 0) {
          return 1;
        }
      }
      break;
  }
  pEm->Atd[0].X = pEm->Sca_old_x;
  pEm->Atd[0].Z = pEm->Sca_old_z;
  return 1;
Ret0:
  return 0;
}

ulong Sca_ck_hishi(VECTOR *pPos, long R, SCA_DATA *pT_xz) {
  long ZZ;
  short Id;
  short Xw;
  short Zd;
  short Cx;
  short Cz;

  Xw = pT_xz->W + pT_xz->X;
  Zd = pT_xz->D + pT_xz->Z;
  Cx = pT_xz->X + (pT_xz->W >> 1);
  Cz = pT_xz->Z + (pT_xz->D >> 1);
  Id = (pPos->vz - Cz & 0x80000000) >> 30;
  Id |= (ulong)(pPos->vx - Cx) >> 31;
  switch (Id) {
    case 0:
      ZZ = (Cz - (Zd + R)) * (pPos->vx - Cx);
      ZZ /= Xw + R - Cx;
      if (ZZ > pPos->vz - (Zd + R)) {
        return 1;
      }
      break;
    case 1:
      ZZ = (Zd + R - Cz) * (pPos->vx - (pT_xz->X - R));
      ZZ /= Cx - (pT_xz->X - R);
      if (ZZ > pPos->vz - Cz) {
        return 1;
      }
      break;
    case 2:
      ZZ = (Cz - (pT_xz->Z - R)) * (pPos->vx - Cx);
      ZZ /= Xw + R - Cx;
      if (ZZ < pPos->vz - (pT_xz->Z - R)) {
        return 1;
      }
      break;
    case 3:
      ZZ = (pT_xz->Z - R - Cz) * (pPos->vx - (pT_xz->X - R));
      ZZ /= Cx - (pT_xz->X - R);
      if (ZZ < pPos->vz - Cz) {
        return 1;
      }
      break;
  }
  return 0;
}

ulong Sca_hit_circle(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  long x;
  long z;
  long r;
  long r2;
  long r1;

  r = R + (r1 = pT_xz->W >> 1);
  x = pEm->Atd[0].X - (pT_xz->X + r1);
  z = pEm->Atd[0].Z - (pT_xz->Z + r1);
  r2 = SquareRoot0(x * x + z * z);
  if ((r -= r2) > 0) {
    if (r == 0) {
      x = z = 0;
    } else {
      x = (x + 8) * r / r2;
      z = (z + 8) * r / r2;
    }
    pEm->Atd[0].X += x;
    pEm->Atd[0].Z += z;
    return 1;
  }
  return 0;
}

ulong Sca_ck_circle(VECTOR *pPos, long R, SCA_DATA *pT_xz) {
  long x;
  long z;
  long r;
  long r1;

  r = R + (r1 = pT_xz->W >> 1);
  x = pPos->vx - (pT_xz->X + r1);
  z = pPos->vz - (pT_xz->Z + r1);
  if (r - SquareRoot0(x * x + z * z) > 0) {
    return 1;
  }
  return 0;
}

ulong Sca_hit_koban_x(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  ulong Id;
  short Xr;
  short Xl;

  Xr = pT_xz->W + pT_xz->X - (pT_xz->D >> 1);
  Xl = pT_xz->X + (pT_xz->D >> 1);
  Id = (pEm->Atd[0].X - Xr & 0x80000000) >> 30;
  Id |= (ulong)(pEm->Atd[0].X - Xl) >> 31;
  switch (Id) {
    case 0:
      Tmp_Scd.W = pT_xz->D;
      Tmp_Scd.X = pT_xz->W + pT_xz->X - pT_xz->D;
      Tmp_Scd.D = pT_xz->D;
      Tmp_Scd.Z = pT_xz->Z;
      return Sca_hit_circle(pEm, R, &Tmp_Scd);
    case 2:
      return Sca_hit_box(pEm, R, pT_xz);
    case 3:
      Tmp_Scd.W = pT_xz->D;
      Tmp_Scd.X = pT_xz->X;
      Tmp_Scd.D = pT_xz->D;
      Tmp_Scd.Z = pT_xz->Z;
      return Sca_hit_circle(pEm, R, &Tmp_Scd);
  }
  return 0;
}

static ulong Sca_ck_koban_x(VECTOR *pPos, long R, SCA_DATA *pT_xz) {
  ulong Id;
  short Xr;
  short Xl;

  Xr = pT_xz->W + pT_xz->X - (pT_xz->D >> 1);
  Xl = pT_xz->X + (pT_xz->D >> 1);
  Id = (pPos->vx - Xr & 0x80000000) >> 30;
  Id |= (ulong)(pPos->vx - Xl) >> 31;
  switch (Id) {
    case 0:
      Tmp_Scd.W = pT_xz->D;
      Tmp_Scd.X = pT_xz->W + pT_xz->X - pT_xz->D;
      Tmp_Scd.D = pT_xz->D;
      Tmp_Scd.Z = pT_xz->Z;
      return Sca_ck_circle(pPos, R, &Tmp_Scd);
    case 2:
      return 1;
    case 3:
      Tmp_Scd.W = pT_xz->D;
      Tmp_Scd.X = pT_xz->X;
      Tmp_Scd.D = pT_xz->D;
      Tmp_Scd.Z = pT_xz->Z;
      return Sca_ck_circle(pPos, R, &Tmp_Scd);
  }
  return 0;
}

ulong Sca_hit_koban_z(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  ulong Id;
  short Zr;
  short Zl;

  Zr = pT_xz->D + pT_xz->Z - (pT_xz->W >> 1);
  Zl = pT_xz->Z + (pT_xz->W >> 1);
  Id = (pEm->Atd[0].Z - Zr & 0x80000000) >> 30;
  Id |= (ulong)(pEm->Atd[0].Z - Zl) >> 31;
  switch (Id) {
    case 0:
      Tmp_Scd.D = pT_xz->W;
      Tmp_Scd.Z = pT_xz->D + pT_xz->Z - pT_xz->W;
      Tmp_Scd.W = pT_xz->W;
      Tmp_Scd.X = pT_xz->X;
      return Sca_hit_circle(pEm, R, &Tmp_Scd);
    case 2:
      return Sca_hit_box(pEm, R, pT_xz);
    case 3:
      Tmp_Scd.D = pT_xz->W;
      Tmp_Scd.Z = pT_xz->Z;
      Tmp_Scd.W = pT_xz->W;
      Tmp_Scd.X = pT_xz->X;
      return Sca_hit_circle(pEm, R, &Tmp_Scd);
  }
  return 0;
}

static ulong Sca_ck_koban_z(VECTOR *pPos, long R, SCA_DATA *pT_xz) {
  ulong Id;
  short Zr;
  short Zl;

  Zr = pT_xz->D + pT_xz->Z - (pT_xz->W >> 1);
  Zl = pT_xz->Z + (pT_xz->W >> 1);
  Id = (pPos->vz - Zr & 0x80000000) >> 30;
  Id |= (ulong)(pPos->vz - Zl) >> 31;
  switch (Id) {
    case 0:
      Tmp_Scd.D = pT_xz->W;
      Tmp_Scd.Z = pT_xz->D + pT_xz->Z - pT_xz->W;
      Tmp_Scd.W = pT_xz->W;
      Tmp_Scd.X = pT_xz->X;
      return Sca_ck_circle(pPos, R, &Tmp_Scd);
    case 2:
      return 1;
    case 3:
      Tmp_Scd.D = pT_xz->W;
      Tmp_Scd.Z = pT_xz->Z;
      Tmp_Scd.W = pT_xz->W;
      Tmp_Scd.X = pT_xz->X;
      return Sca_ck_circle(pPos, R, &Tmp_Scd);
  }
  return 0;
}

ulong Sca_hit_slope(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  long Pos_y;
  long Diff_y;

  Pos_y = Sca_get_slope_high(pEm->Atd[0].X, pEm->Atd[0].Z, R, pT_xz) + ((pT_xz->Type >> 6) & 0x1f) * -1800;
  Diff_y = Pos_y - pEm->Pos_y;
  if (pT_xz->Type & 0x20) {
    if (pEm->Sca_old_x < pT_xz->X - R || pEm->Sca_old_x > pT_xz->X + pT_xz->W + R) {
      return Sca_hit_box(pEm, R, pT_xz);
    }
    if (pEm->Atd[0].Z < pT_xz->Z || pEm->Atd[0].Z > pT_xz->Z + pT_xz->D) {
      pEm->nFloor = (pEm->Pos_y - 900) / -1800;
      pEm->Pos_y = pEm->nFloor * -1800;
      return 1;
    }
  } else {
    if (pEm->Sca_old_z + pEm->Atd[0].Atw_z < pT_xz->Z - R ||
        pEm->Sca_old_z + pEm->Atd[0].Atw_z > pT_xz->Z + pT_xz->D + R) {
      return Sca_hit_box(pEm, R, pT_xz);
    }
    if (pEm->Atd[0].X < pT_xz->X || pEm->Atd[0].X > pT_xz->X + pT_xz->W) {
      pEm->nFloor = (pEm->Pos_y - 900) / -1800;
      pEm->Pos_y = pEm->nFloor * -1800;
      return 1;
    }
  }
  pEm->Pos_y = Sca_get_slope_high(pEm->Atd[0].X, pEm->Atd[0].Z, R, pT_xz) + ((pT_xz->Type >> 6) & 0x1f) * -1800;
  pEm->nFloor = pEm->Pos_y / -1800;
  return 1;
}

ulong Sca_hit_stairs(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  long Diff_floor;
  ulong Stairs;

  Stairs = pT_xz->Type >> 4;
  if (Stairs & 2) {
    if ((ulong)(pEm->Atd[0].X - 250 - pT_xz->X) > pT_xz->W - 500) {
      return 0;
    }
    if ((ulong)(pEm->Atd[0].Z + 650 - pT_xz->Z) > pT_xz->D + 1300) {
      return 0;
    }
  } else {
    if ((ulong)(pEm->Atd[0].Z - 250 - pT_xz->Z) > pT_xz->D - 500) {
      return 0;
    }
    if ((ulong)(pEm->Atd[0].X + 650 - pT_xz->X) > pT_xz->W + 1300) {
      return 0;
    }
  }
  Diff_floor = (Sca_get_high(pT_xz) - Sca_get_low(pT_xz)) / -1800;
  pEm->Routine_1 = PL_MV_STAIRS;
  if (pEm->Routine_0 == RT_SCE) {
    pEm->Routine_1 = SPL_SCE_STAIRS;
  }
  pEm->Routine_2 = 0;
  pEm->Timer1 = Diff_floor - 1;
  pEm->Timer2 = 0;
  if (Stairs & 2) {
    if (pEm->Atd[0].Z - pT_xz->Z < (pT_xz->D >> 1)) {
      pEm->Timer0 = 3072;
      if ((Stairs & 1) == 1) {
        pEm->Timer2 = 1;
      }
      pEm->Atd[0].Z = pT_xz->Z - R;
    } else {
      pEm->Timer0 = 1024;
      if ((Stairs & 1) == 0) {
        pEm->Timer2 = 1;
      }
      pEm->Atd[0].Z = pT_xz->Z + pT_xz->D + R;
    }
  } else {
    if (pEm->Atd[0].X - pT_xz->X < (pT_xz->W >> 1)) {
      pEm->Timer0 = 0;
      if ((Stairs & 1) == 1) {
        pEm->Timer2 = 1;
      }
      pEm->Atd[0].X = pT_xz->X - R;
    } else {
      pEm->Timer0 = 2048;
      if ((Stairs & 1) == 0) {
        pEm->Timer2 = 1;
      }
      pEm->Atd[0].X = pT_xz->X + pT_xz->W + R;
    }
  }
  pEm->Be_flg |= BE_NO_SCA;
  G.Status_flg |= STAT_STATUS_LOCK;
  return 1;
}

ulong Sca_hit_curve(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz) {
  long z;
  long y;
  long r;
  long r2;
  long Z;

  r = pT_xz->D >> 1;
  Z = __abs(pT_xz->Z + r - pEm->Atd[0].Z);
  if (Z > r / 2) {
    pEm->Pos_y += (Z * 2 - r) * 160 / r;
  }
  z = pEm->Atd[0].Z + pEm->Atd[0].Atw_z - (pT_xz->Z + r);
  y = pEm->Pos_y - (Sca_get_low(pT_xz) - r);
  r2 = SquareRoot0(z * z + y * y);
  r -= r2;
  if (__abs(r) > 10) {
    r2++;
    pEm->Atd[0].Z += z * r / r2;
    pEm->Pos_y += y * r / r2;
  }
  return 1;
}

long Sca_get_slope_high(long Pos_x, long Pos_z, long R, SCA_DATA *pT_xz) {
  long Pos_y;

  switch ((pT_xz->Type & 0x30) >> 4) {
    case 0:
      Pos_y = -(pT_xz->X + pT_xz->W - Pos_x) * -1800 / pT_xz->W;
      break;
    case 1:
      Pos_y = -(Pos_x - pT_xz->X) * -1800 / pT_xz->W;
      break;
    case 2:
      Pos_y = -(pT_xz->Z + pT_xz->D - Pos_z) * -1800 / pT_xz->D;
      break;
    case 3:
      Pos_y = -(Pos_z - pT_xz->Z) * -1800 / pT_xz->D;
      break;
  }
  if (Pos_y > 1800) {
    Pos_y = 1800;
  }
  if (Pos_y < 0) {
    Pos_y = 0;
  }
  return Pos_y;
}

static long Sca_get_stairs_high(VECTOR *pPos, long Low_y, long High_y, SCA_DATA *pT_xz) {
  long Pos_y;

  switch ((pT_xz->Type & 0x30) >> 4) {
    case 0:
      Pos_y = (pT_xz->X + pT_xz->W - pPos->vx) / 540 * 450;
      break;
    case 1:
      Pos_y = (pPos->vx - pT_xz->X) / 540 * 450;
      break;
    case 2:
      Pos_y = (pT_xz->Z + pT_xz->D - pPos->vz) / 540 * 450;
      break;
    case 3:
      Pos_y = (pPos->vz - pT_xz->Z) / 540 * 450;
      break;
  }
  if (Pos_y > Low_y - High_y) {
    Pos_y = Low_y - High_y;
  }
  if (Pos_y < 0) {
    Pos_y = 0;
  }
  return Pos_y;
}

static long Sca_get_curve_high(VECTOR *pPos, long Low_y, long High_y, SCA_DATA *pT_xz) {
  long Z;
  long Y;
  ulong R;

  R = pT_xz->D >> 1;
  Z = pT_xz->Z + R - pPos->vz;
  Y = SquareRoot0(R * R - Z * Z);
  return Low_y - R + Y;
}

long Sca_get_ground(VECTOR *pPos, long R, ulong Att, ulong Flg) {
  SCA_DATA *pT_xz;
  SCA_DATA *pT_xz_end;
  ulong Area;
  long Pos_x;
  long Pos_z;
  long High_y;
  long Low_y;
  long Tmp_floor;
  OBJ_MODEL_WORK *pOm;

  pT_xz = G.pRoom->pSca;
  pT_xz_end = pT_xz + ((SCA_HEAD *)pT_xz)->Num;
  Pos_x = pPos->vx;
  Pos_z = pPos->vz;
  Area = Sca_get_area(Pos_x, Pos_z, pT_xz->X, pT_xz->Z);
  Pos_x += R;
  Pos_z += R;
  Ground_in_flg = 0;
  Gnd_y = Ground_in_flg;
  Ground_in_pos = (short)Gnd_y;
  Ceiling_in_pos = Ceiling = ((SCA_HEAD *)pT_xz)->Ceiling;
  if (pPos->vy > 0) {
    Ground_in_flg = 1;
  }
  if (!Flg) {
    for (pOm = G.Ob_model; pOm != G.pObj_work_end; pOm++) {
      if (!(pOm->Be_flg & BE_ACTIVE) || pPos == (VECTOR *)&pOm->M.t[0]) {
        continue;
      }
      Oma_set_ofs(pOm);
      if (!Omd_in_check(pPos, pOm, R, 0)) {
        continue;
      }
      if (pPos->vy <= pOm->Atd_y - pOm->Atd_h) {
        Tmp_floor = pOm->Atd_y - pOm->Atd_h;
      } else {
        if (pOm->Atd_y + pOm->Atd_h < pPos->vy) {
          continue;
        }
        Ground_in_flg |= 1;
        Tmp_floor = pOm->Atd_y - pOm->Atd_h;
        if (Tmp_floor < Ground_in_pos) {
          Ground_in_pos = Tmp_floor;
        }
        Tmp_floor = pPos->vy - 1;
      }
      if (Tmp_floor < Gnd_y) {
        Gnd_y = Tmp_floor;
      }
    }
  }
next:
  if (++pT_xz != pT_xz_end) {
  loop:
    if (!(pT_xz->Type & Area)) {
      goto next;
    }
    if ((ulong)(Pos_x - pT_xz->X) < pT_xz->W + R * 2 && (ulong)(Pos_z - pT_xz->Z) < pT_xz->D + R * 2) {
      if (!(pT_xz->Id & Att) || (pT_xz->Id & 0xf) == 10) {
        goto next;
      }
      Low_y = 0;
      Tmp_floor = pT_xz->Floor;
      while (!(Tmp_floor & 1)) {
        Tmp_floor >>= 1;
        Low_y -= 1800;
      }
      High_y = ((pT_xz->Type >> 6) & 0x1f) * -1800;
      switch (pT_xz->Id & 0xf) {
        case 0:
        case 9:
          break;
        case 1:
          if (Sca_ck_naname_a(pPos, R, pT_xz)) {
            break;
          }
          goto next;
        case 2:
          if (Sca_ck_naname_b(pPos, R, pT_xz)) {
            break;
          }
          goto next;
        case 3:
          if (Sca_ck_naname_c(pPos, R, pT_xz)) {
            break;
          }
          goto next;
        case 4:
          if (Sca_ck_naname_d(pPos, R, pT_xz)) {
            break;
          }
          goto next;
        case 5:
          if (Sca_ck_hishi(pPos, R, pT_xz)) {
            break;
          }
          goto next;
        case 6:
          if (Sca_ck_circle(pPos, R, pT_xz)) {
            break;
          }
          goto next;
        case 7:
          if (Sca_ck_koban_x(pPos, R, pT_xz)) {
            break;
          }
          goto next;
        case 8:
          if (Sca_ck_koban_z(pPos, R, pT_xz)) {
            break;
          }
          goto next;
        case 10:
          goto next;
        case 11:
          High_y += Sca_get_slope_high(pPos->vx, pPos->vz, R, pT_xz);
          goto ck;
        case 12:
          High_y += Sca_get_stairs_high(pPos, Low_y, High_y, pT_xz);
          goto ck;
        case 13:
          High_y = Sca_get_curve_high(pPos, Low_y, High_y, pT_xz);
          goto ck;
      }
      High_y += (pT_xz->Type >> 11) * -100;
    ck:
      if (Low_y >= pPos->vy) {
        if (High_y < pPos->vy) {
          Ground_in_flg |= 1;
          if (High_y < Ground_in_pos) {
            Ground_in_pos = High_y;
          }
        } else {
          if (High_y < Gnd_y) {
            Gnd_y = High_y;
          }
          if (High_y > pPos->vy) {
            goto next;
          }
        }
      }
      if (Low_y > pPos->vy) {
        Ground_in_flg |= 2;
        if (Low_y > Ceiling_in_pos) {
          Ceiling_in_pos = Low_y;
        }
        goto next;
      } else if (Low_y > Ceiling) {
        Ceiling = Low_y;
      }
    }
    if (++pT_xz != pT_xz_end) {
      goto loop;
    }
  }
  return Gnd_y;
}

ushort Sca_get_dir(VECTOR *pPos, SCA_DATA *pT_xz) {
  long Tmp;
  ulong Flg;

  Flg = 0;
  Tmp = pT_xz->D * (pPos->vx - pT_xz->X) / pT_xz->W;
  if (pPos->vz - pT_xz->Z > Tmp) {
    Flg |= 2;
    if (-Tmp < pPos->vz - (pT_xz->Z + pT_xz->D)) {
      Flg |= 1;
    }
  } else {
    if (-Tmp > pPos->vz - (pT_xz->Z + pT_xz->D)) {
      Flg |= 1;
    }
  }
  return Flg;
}

long Sca_get_dir_super(VECTOR *pPos, SCA_DATA *pSca_dat, MATRIX *pSuper, ulong Flg) {
  long X;
  long Y;
  long Z;
  long W;
  long H;
  long D;

  X = pSca_dat->X;
  Y = Sca_get_high(pSca_dat);
  Z = pSca_dat->Z;
  W = pSca_dat->W;
  H = Sca_get_low(pSca_dat) - Y;
  D = pSca_dat->D;
  if (Flg) {
    switch (Get_axis2(pSuper)) {
      case 0:
        return Sca_get_dir_super_tmp(pPos->vx, pPos->vz, X, Z, W, D);
      case 1:
        return -Sca_get_dir_super_tmp(pPos->vx, pPos->vz, X, Z, W, D) & 3;
      case 2:
        return Sca_get_dir_super_tmp(pPos->vz, pPos->vy, Z, Y, D, H);
      case 3:
        return -Sca_get_dir_super_tmp(pPos->vz, pPos->vy, Z, Y, D, H) & 3;
      case 4:
        return Sca_get_dir_super_tmp(pPos->vy, pPos->vx, Y, X, H, W);
      case 5:
        return -Sca_get_dir_super_tmp(pPos->vy, pPos->vx, Y, X, H, W) & 3;
    }
  } else {
    switch (Get_axis(pSuper)) {
      case 0:
        return Sca_get_dir_super_tmp(pPos->vx, pPos->vz, X, Z, W, D);
      case 1:
        return Sca_get_dir_super_tmp(pPos->vz, pPos->vy, Z, Y, D, H);
      case 2:
        return Sca_get_dir_super_tmp(pPos->vy, pPos->vx, Y, X, H, W);
    }
  }  return 0;
}

ushort Sca_get_dir_super_tmp(long X, long Z, long Sx, long Sz, long Sw, long Sd) {
  long Tmp;
  long Dir;

  Dir = 0;
  Tmp = Sd * (X - Sx) / Sw;
  if (Z - Sz > Tmp) {
    Dir |= 2;
    if (-Tmp < Z - (Sz + Sd)) {
      Dir |= 1;
    }
  } else {
    if (-Tmp > Z - (Sz + Sd)) {
      Dir |= 1;
    }
  }
  return Dir;
}

ulong Get_axis(MATRIX *pM) {
  ulong Axis = 0;
  SVECTOR Sv = {0, -32767, 0, 0};

  Rot_vector_super(0, pM, &Sv, &Sv);
  if (__abs(Sv.vx) > 0x4000) {
    Axis = 1;
  }
  if (__abs(Sv.vz) > 0x4000) {
    Axis = 2;
  }
  return Axis;
}

ulong Get_axis2(MATRIX *pM) {
  ulong Axis = 0;
  SVECTOR Sv = {0, 0x7fff, 0, 0};

  Rot_vector_super(0, pM, &Sv, &Sv);
  if (Sv.vy < -0x4000) {
    Axis = 1;
  }
  if (Sv.vx > 0x4000) {
    Axis = 2;
  }
  if (Sv.vx < -0x4000) {
    Axis = 3;
  }
  if (Sv.vz > 0x4000) {
    Axis = 4;
  }
  if (Sv.vz < -0x4000) {
    Axis = 5;
  }
  return Axis;
}

long Sca_get_pos(long Dir, SCA_DATA *pSca_dat) {
  switch (Dir) {
    case 0:
      return pSca_dat->X + pSca_dat->W;
    case 1:
      return pSca_dat->Z;
    case 2:
      return pSca_dat->X;
    case 3:
      return pSca_dat->Z + pSca_dat->D;
  }
  return 0;
}

void Sca_get_pos_super(VECTOR *pPos, SCA_DATA *pSca_dat, MATRIX *pSuper, VECTOR *pVec) {
  long X;
  long Y;
  long Z;
  long W;
  long H;
  long D;
  SVECTOR Sv = {0, -100, 0, 0};
  ulong Axis;

  X = pSca_dat->X;
  Y = Sca_get_high(pSca_dat);
  Z = pSca_dat->Z;
  W = pSca_dat->W;
  H = Sca_get_low(pSca_dat) - Y;
  D = pSca_dat->D;
  Axis = Get_axis(pSuper);
  switch (Axis) {
    case 0:
      Sca_get_pos_super_tmp(pPos->vx, pPos->vz, X, Z, W, D, &pVec->vx, &pVec->vz);
      break;
    case 1:
      Sca_get_pos_super_tmp(pPos->vy, pPos->vz, Y, Z, H, D, &pVec->vy, &pVec->vz);
      break;
    case 2:
      Sca_get_pos_super_tmp(pPos->vx, pPos->vy, X, Y, W, H, &pVec->vx, &pVec->vy);
      break;
  }
}

ushort Sca_get_pos_super_tmp(long X, long Z, long Sx, long Sz, long Sw, long Sd, long *pX, long *pZ) {
  long Tmp;
  long Dir;

  Dir = 0;
  Tmp = Sd * (X - Sx) / Sw;
  if (Z - Sz > Tmp) {
    Dir |= 2;
    if (-Tmp < Z - (Sz + Sd)) {
      Dir |= 1;
    }
  } else {
    if (-Tmp > Z - (Sz + Sd)) {
      Dir |= 1;
    }
  }
  switch (Dir) {
    case 0:
      *pX = Sx + Sw;
      break;
    case 1:
      *pZ = Sz;
      break;
    case 2:
      *pX = Sx;
      break;
    case 3:
      *pZ = Sz + Sd;
      break;
  }  return 0;
}
#endif

ulong Sca_ck_line(VECTOR *pV1, VECTOR *pV2, ulong Att, ulong Flg) {
  SCA_DATA *pSca_dat;
  SCA_DATA *pSca_dat_end;
  long X;
  long Z;
  long X2;
  long Z2;
  long Ck_work;
  long Low_y;
  long Tmp_floor;
  long High_y;

  pSca_dat = G.pRoom->pSca;
  pSca_dat_end = pSca_dat + ((SCA_HEAD *)pSca_dat)->Num;
loop:
  pSca_dat++;
  if (pSca_dat == pSca_dat_end) {
    goto Ret0;
  }
  if (!(pSca_dat->Id & Att)) {
    goto loop;
  }
  if (Sca_no_ck_tbl[pSca_dat->Id & 0xf]) {
    goto loop;
  }
  In_flg = 3;
  if ((ulong)(pV1->vx - pSca_dat->X) < pSca_dat->W && (ulong)(pV1->vz - pSca_dat->Z) < pSca_dat->D) {
    In_flg ^= 1;
    goto xz_hit;
  }
  if ((ulong)(pV2->vx - pSca_dat->X) < pSca_dat->W && (ulong)(pV2->vz - pSca_dat->Z) < pSca_dat->D) {
    In_flg ^= 1;
    goto xz_hit;
  }
  X = pV1->vx - pSca_dat->X;
  Z = pV1->vz - pSca_dat->Z;
  X2 = pV2->vx - pSca_dat->X;
  Z2 = pV2->vz - pSca_dat->Z;
  Ck_work = (pSca_dat->W * Z - pSca_dat->D * X) ^ (pSca_dat->W * Z2 - pSca_dat->D * X2);
  X = pSca_dat->X - pV1->vx;
  Z = pSca_dat->Z - pV1->vz;
  X2 = (pSca_dat->X + pSca_dat->W) - pV1->vx;
  Z2 = (pSca_dat->Z + pSca_dat->D) - pV1->vz;
  Ck_work &= (Z * (pV1->vx - pV2->vx) - X * (pV1->vz - pV2->vz)) ^
             (Z2 * (pV1->vx - pV2->vx) - X2 * (pV1->vz - pV2->vz));
  if (Ck_work < 0) {
    goto xz_hit;
  }
  X = pV1->vx - pSca_dat->X;
  Z = pV1->vz - (pSca_dat->Z + pSca_dat->D);
  X2 = pV2->vx - pSca_dat->X;
  Z2 = pV2->vz - (pSca_dat->Z + pSca_dat->D);
  Ck_work = (pSca_dat->W * -Z - pSca_dat->D * X) ^ (pSca_dat->W * -Z2 - pSca_dat->D * X2);
  X = pSca_dat->X - pV1->vx;
  Z = (pSca_dat->Z + pSca_dat->D) - pV1->vz;
  X2 = (pSca_dat->X + pSca_dat->W) - pV1->vx;
  Z2 = pSca_dat->Z - pV1->vz;
  Ck_work &= (Z * (pV1->vx - pV2->vx) - X * (pV1->vz - pV2->vz)) ^
             (Z2 * (pV1->vx - pV2->vx) - X2 * (pV1->vz - pV2->vz));
  if (Ck_work >= 0) {
    goto loop;
  }
xz_hit:
  if (!Flg) {
    return 1;
  }
  Low_y = 0;
  Tmp_floor = pSca_dat->Floor;
  while (!(Tmp_floor & 1)) {
    Tmp_floor >>= 1;
    Low_y -= 1800;
  }
  High_y = ((pSca_dat->Type >> 6) & 0x1f) * -1800 + (pSca_dat->Type >> 11) * -100;
  if ((ulong)(pV1->vy - High_y) < (ulong)(Low_y - High_y) && (ulong)(pV1->vz - pSca_dat->Z) < pSca_dat->D) {
    In_flg ^= 2;
    goto yz_hit;
  }
  if ((ulong)(pV2->vy - High_y) < (ulong)(Low_y - High_y) && (ulong)(pV2->vz - pSca_dat->Z) < pSca_dat->D) {
    In_flg ^= 2;
    goto yz_hit;
  }
  Z = pV1->vz - pSca_dat->Z;
  X = pV1->vy - High_y;
  Z2 = pV2->vz - pSca_dat->Z;
  X2 = pV2->vy - High_y;
  Ck_work = (pSca_dat->D * X - Z * (Low_y - High_y)) ^ (pSca_dat->D * X2 - Z2 * (Low_y - High_y));
  Z = pSca_dat->Z - pV1->vz;
  X = High_y - pV1->vy;
  Z2 = (pSca_dat->Z + pSca_dat->D) - pV1->vz;
  X2 = Low_y - pV1->vy;
  Ck_work &= (X * (pV1->vz - pV2->vz) - Z * (pV1->vy - pV2->vy)) ^
             (X2 * (pV1->vz - pV2->vz) - Z2 * (pV1->vy - pV2->vy));
  if (Ck_work < 0) {
    goto yz_hit;
  }
  Z = pV1->vz - pSca_dat->Z;
  X = pV1->vy - Low_y;
  Z2 = pV2->vz - pSca_dat->Z;
  X2 = pV2->vy - Low_y;
  Ck_work = (pSca_dat->D * -X - Z * (Low_y - High_y)) ^ (pSca_dat->D * -X2 - Z2 * (Low_y - High_y));
  Z = pSca_dat->Z - pV1->vz;
  X = Low_y - pV1->vy;
  Z2 = (pSca_dat->Z + pSca_dat->D) - pV1->vz;
  X2 = High_y - pV1->vy;
  Ck_work &= (X * (pV1->vz - pV2->vz) - Z * (pV1->vy - pV2->vy)) ^
             (X2 * (pV1->vz - pV2->vz) - Z2 * (pV1->vy - pV2->vy));
  if (Ck_work >= 0) {
    goto loop;
  }
yz_hit:
  if ((ulong)(pV1->vy - High_y) < (ulong)(Low_y - High_y) && (ulong)(pV1->vx - pSca_dat->X) < pSca_dat->W) {
    if (!In_flg) {
      goto loop;
    }
    goto Ret1;
  }
  if ((ulong)(pV2->vy - High_y) < (ulong)(Low_y - High_y) && (ulong)(pV2->vx - pSca_dat->X) < pSca_dat->W) {
    if (!In_flg) {
      goto loop;
    }
    goto Ret1;
  }
  X = pV1->vx - pSca_dat->X;
  Z = pV1->vy - High_y;
  X2 = pV2->vx - pSca_dat->X;
  Z2 = pV2->vy - High_y;
  Ck_work = (pSca_dat->W * Z - X * (Low_y - High_y)) ^ (pSca_dat->W * Z2 - X2 * (Low_y - High_y));
  X = pSca_dat->X - pV1->vx;
  Z = High_y - pV1->vy;
  X2 = (pSca_dat->X + pSca_dat->W) - pV1->vx;
  Z2 = Low_y - pV1->vy;
  Ck_work &= (Z * (pV1->vx - pV2->vx) - X * (pV1->vy - pV2->vy)) ^
             (Z2 * (pV1->vx - pV2->vx) - X2 * (pV1->vy - pV2->vy));
  if (Ck_work < 0) {
    goto Ret1;
  }
  X = pV1->vx - pSca_dat->X;
  Z = pV1->vy - Low_y;
  X2 = pV2->vx - pSca_dat->X;
  Z2 = pV2->vy - Low_y;
  Ck_work = (pSca_dat->W * -Z - X * (Low_y - High_y)) ^ (pSca_dat->W * -Z2 - X2 * (Low_y - High_y));
  X = pSca_dat->X - pV1->vx;
  Z = Low_y - pV1->vy;
  X2 = (pSca_dat->X + pSca_dat->W) - pV1->vx;
  Z2 = High_y - pV1->vy;
  Ck_work &= (Z * (pV1->vx - pV2->vx) - X * (pV1->vy - pV2->vy)) ^
             (Z2 * (pV1->vx - pV2->vx) - X2 * (pV1->vy - pV2->vy));
  if (Ck_work >= 0) {
    goto loop;
  }
Ret1:
  return 1;
Ret0:
  return 0;
}

#ifndef DOL
long Sca_get_high(SCA_DATA *pSca_dat) {
  return ((pSca_dat->Type >> 6) & 0x1f) * -1800 + (pSca_dat->Type >> 11) * -100;
}

long Sca_get_low(SCA_DATA *pSca_dat) {
  long Low;
  long Floor;

  Low = 0;
  Floor = pSca_dat->Floor;
  while (!(Floor & 1)) {
    Floor >>= 1;
    Low -= 1800;
  }
  return Low;
}

void Sca_search(ulong Area, long Att, ulong Floor) {
  SCA_DATA **pSca_data;
  SCA_DATA *pT_xz;
  ulong Hit_num;
  GLOBAL *pG;
  SCA_DATA *pT_xz_end;

  Hit_num = 0;
  pG = &G;
  pSca_data = pG->pSca_hit_data;
  *pSca_data = 0;
  pT_xz = pG->pRoom->pSca;
  pT_xz_end = pT_xz + ((SCA_HEAD *)pT_xz)->Num;
next:
  if (++pT_xz != pT_xz_end) {
  loop:
    if (!(pT_xz->Type & Area)) {
      goto next;
    }
    if (!(pT_xz->Id & Att)) {
      goto next;
    }
    if (!(pT_xz->Floor & Floor)) {
      goto next;
    }
    *pSca_data = pT_xz;
    *++pSca_data = 0;
    Hit_num++;
    if (Hit_num == 32) {
      return;
    }
    if (++pT_xz != pT_xz_end) {
      goto loop;
    }
  }
}
#endif
