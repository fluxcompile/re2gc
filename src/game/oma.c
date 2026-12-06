#include "enemy.h"
#include "libgte.h"
#include "msl_func.h"
#include "oba.h"
#include "om.h"
#include "sca.h"
#include "sub.h"

#define AIDA_MV_UPDOWN 8

OBJ_MODEL_WORK *Oma_on_check(ENEMY_WORK *pEm);
ulong Oma_obj_ck_all(VECTOR *pPos, ENEMY_WORK *pEm);

/* An object's hit data (Atd_x...) has the ATD layout. */
#define OM_ATD(pOm) ((ATD *)&(pOm)->Atd_x)

OBJ_MODEL_WORK *Oma_get_on_om(ENEMY_WORK *pEm, ATD *pEat);
void Oma_pull_hosei_x(ENEMY_WORK *pEm, ATD *pOat, long X2, long W);
void Oma_pull_hosei_z(ENEMY_WORK *pEm, ATD *pOat, long Z2, long D);

/* Step lengths for the stair/box up and down checks, by player (and sub player) id. */
ushort Up_add_tbl[20] = {
  0x374, 0x4E3, 0x245, 0x3CB, 0x320, 0x320, 0x320, 0x320, 0x320, 0x320,
  0x320, 0x320, 0x320, 0x320, 0x320, 0x320, 0x320, 0x320, 0x320, 0x258
};
ushort Down_add_tbl[20] = {
  0x374, 0x28D, 0x356, 0x245, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8,
  0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x258
};
ushort Up_add_Spl_tbl[32] = {
  0x320, 0x320, 0x320, 0x320, 0x320, 0x258, 0x320, 0x320, 0x320, 0x320,
  0x320, 0x320, 0x320, 0x320, 0x320, 0x258, 0x320, 0x320, 0x320, 0x320,
  0x320, 0x320, 0x320, 0x320, 0x320, 0x320, 0x320, 0x320, 0x320, 0x320,
  0x320, 0x258
};
ushort Down_add_Spl_tbl[32] = {
  0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x258, 0x3E8, 0x3E8, 0x3E8, 0x3E8,
  0x3E8, 0x3E8, 0x3E8, 0x0, 0x0, 0x258, 0x3E8, 0x3E8, 0x3E8, 0x3E8,
  0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8, 0x3E8,
  0x3E8, 0x258
};

ulong Oba_y_flg_old;

ulong Oma_ck_oba(ENEMY_WORK *pEm, OBJ_MODEL_WORK *pOm, ulong Flg) {
  long Dx;
  long Dy;
  long Dz;
  long Wz;
  long Wy;
  long Wx;
  long Y_flg;
  long Y_flg_old;
  long Dold;
  long Bak;

  if (pEm->Be_flg & BE_NO_OMA) {
    return 0;
  }
  if (pOm->Be_flg & BE_NO_OBA) {
    return 0;
  }
  Dx = pOm->Atd_x - pEm->Atd[0].X;
  Dz = pOm->Atd_z - pEm->Atd[0].Z;
  Wz = pEm->Atd[0].At_w;
  Wx = Wz;
  Wx += pOm->Atd_W;
  Wz += pOm->Atd_D;
  if ((ulong)(Dx + Wx) > (ulong)(Wx * 2)) {
    return 0;
  }
  if ((ulong)(Dz + Wz) > (ulong)(Wz * 2)) {
    return 0;
  }
  Dy = pOm->Atd_y - pEm->Atd[0].Y;
  Wy = pEm->Atd[0].At_h + pOm->Atd_h;
  Y_flg = (ulong)(Dy + Wy) < (ulong)(Wy * 2);
  if (!Y_flg) {
    return 0;
  }
  if (Flg == 2) {
    return 1;
  }
  if (0) {
    Wx++;
  }
  pEm->At_obj_no = pOm - G.Ob_model;
  pOm->At_em_no = pEm->Work_no;
  Y_flg_old = pOm->Atd_old_y - pEm->Old_y2;
  Oba_y_flg_old = (ulong)(Y_flg_old + Wy) < (ulong)(Wy * 2);
  if ((Oba_y_flg_old ^ Y_flg) & Y_flg) {
    if (Flg) {
      pOm->M.t[1] = pEm->Atd[0].Y - pOm->Atd_ofs_y + (Dy < 0 ? -Wy : Wy);
      pOm->Atd_y = pOm->M.t[1] + pOm->Atd_ofs_y;
    } else {
      pEm->Pos_y = pOm->Atd_y - pEm->Atd[0].Ofs_y + (Dy < 0 ? Wy + 1 : -Wy);
      pEm->Atd[0].Y = pEm->Pos_y + pEm->Atd[0].Ofs_y;
    }
    goto Ret;
  }
  if ((ulong)(Wx + (pOm->Atd_x - pEm->Old_x2)) > (ulong)(Wx * 2)) {
    Wx++;
    Dold = pEm->Atd[0].X - pEm->Old_x2;
    if (Flg) {
      Bak = pEm->Atd[0].X + (Dold < 0 ? -Wx : Wx) - pOm->Atd_x;
      pOm->Atd_x += Bak;
      pOm->M.t[0] += Bak;
    } else {
      Bak = pOm->Atd_x + (Dold < 0 ? Wx : -Wx) - pEm->Atd[0].X;
      pEm->Atd[0].X += Bak;
      pEm->Pos_x += Bak;
    }
    return 1;
  }
  if ((ulong)(Wz + (pOm->Atd_z - pEm->Old_z2)) > (ulong)(Wz * 2)) {
    Wz++;
    Dold = pEm->Atd[0].Z - pEm->Old_z2;
    if (Flg) {
      Bak = pEm->Atd[0].Z + (Dold < 0 ? -Wz : Wz) - pOm->Atd_z;
      pOm->Atd_z += Bak;
      pOm->M.t[2] += Bak;
    } else {
      Bak = pOm->Atd_z + (Dold < 0 ? Wz : -Wz) - pEm->Atd[0].Z;
      pEm->Atd[0].Z += Bak;
      pEm->Pos_z += Bak;
    }
    return 1;
  }
  if (__abs(Dx * Wz) > __abs(Dz * Wx)) {
    Wx++;
    if (Flg) {
      Bak = pEm->Atd[0].X + (Dx < 0 ? -Wx : Wx) - pOm->Atd_x;
      pOm->Atd_x += Bak;
      pOm->M.t[0] += Bak;
    } else {
      Bak = pOm->Atd_x + (Dx < 0 ? Wx : -Wx) - pEm->Atd[0].X;
      pEm->Atd[0].X += Bak;
      pEm->Pos_x += Bak;
    }
  } else {
    Wz++;
    if (Flg) {
      Bak = pEm->Atd[0].Z + (Dz < 0 ? -Wz : Wz) - pOm->Atd_z;
      pOm->Atd_z += Bak;
      pOm->M.t[2] += Bak;
    } else {
      Bak = pOm->Atd_z + (Dz < 0 ? Wz : -Wz) - pEm->Atd[0].Z;
      pEm->Atd[0].Z += Bak;
      pEm->Pos_z += Bak;
    }
  }
Ret:
  return 1;
}

ulong Oma_ck_om(OBJ_MODEL_WORK *pOm, OBJ_MODEL_WORK *pOm2) {
  long a;
  long b;
  long c;
  long d;
  long e;
  long f;
  long e2;
  long Flg;
  long Flg_old;
  long Bak;

  if ((pOm->Be_flg | pOm2->Be_flg) & BE_NO_OMA) {
    return 0;
  }
  if (pOm->Be_flg & pOm2->Be_flg & BE_OM_GROUP) {
    return 0;
  }
  a = pOm2->Atd_x - pOm->Atd_x;
  b = pOm2->Atd_z - pOm->Atd_z;
  c = pOm->Atd_W + pOm2->Atd_W;
  d = pOm->Atd_D + pOm2->Atd_D;
  if ((ulong)(a + c) > (ulong)(c * 2)) {
    return 0;
  }
  if ((ulong)(b + d) > (ulong)(d * 2)) {
    return 0;
  }
  e = pOm2->Atd_y - pOm->Atd_y;
  f = pOm->Atd_h + pOm2->Atd_h;
  Flg = (ulong)(e + f) <= (ulong)(f * 2);
  if (!Flg) {
    return 0;
  }
  e2 = pOm2->Old_y + pOm2->Atd_ofs_y - (pOm->Old_y + pOm->Atd_ofs_y);
  Flg_old = (ulong)(e2 + f) <= (ulong)(f * 2);
  Flg_old = (Flg_old ^ Flg) & Flg;
  if (Flg_old) {
    pOm2->M.t[1] = pOm->M.t[1] + pOm->Atd_ofs_y - pOm2->Atd_ofs_y + (e < 0 ? -(f + 1) : f + 1);
  } else if (__abs(a * d) > __abs(b * c)) {
    Bak = pOm2->M.t[0];
    pOm2->M.t[0] = pOm->M.t[0] + pOm->Atd_atw_x - pOm->Atd_atw_x + (a < 0 ? -(c + 1) : c + 1);
    pOm2->Atd_x += pOm2->M.t[0] - Bak;
  } else {
    Bak = pOm2->M.t[2];
    pOm2->M.t[2] = pOm->M.t[2] + pOm->Atd_atw_z - pOm->Atd_atw_z + (b < 0 ? -(d + 1) : d + 1);
    pOm2->Atd_z += pOm2->M.t[2] - Bak;
  }
  return 1;
}

ulong Oma_ck_front(ENEMY_WORK *pEm, OBJ_MODEL_WORK *pOm) {
  SVECTOR Svec;
  long X;
  long Z;
  long W;
  long D;
  long Ofs;

  Ofs = -128;
  Svec.vx = pEm->Atd[0].At_w * 120 / 100 - Ofs;
  Svec.vz = 0;
  Rot_vector(pEm->Cdir_y, &Svec, &Svec);
  Svec.vx += (short)pEm->Pos_x;
  Svec.vz += (short)pEm->Pos_z;
  D = Ofs;
  W = D;
  W += pOm->Atd_W;
  D += pOm->Atd_D;
  if (0) {
    W++;
    W++;
  }
  X = pOm->M.t[0] - pEm->Pos_x;
  Z = pOm->M.t[2] - pEm->Pos_z;
  if ((ulong)(X + W) > (ulong)(W * 2) && (ulong)(Z + D) > (ulong)(D * 2)) {
    return 0;
  }
  if (__abs(X) > __abs(Z)) {
    X = Svec.vx - pOm->Atd_x;
    Z = pEm->Pos_z - pOm->Atd_z;
    D += pEm->Atd[0].W;
  } else {
    X = pEm->Pos_x - pOm->Atd_x;
    Z = Svec.vz - pOm->Atd_z;
    W += pEm->Atd[0].W;
  }
  if ((ulong)(X + W) > (ulong)(W * 2)) {
    return 0;
  }
  if ((ulong)(Z + D) > (ulong)(D * 2)) {
    return 0;
  }
  return 1;
}

ulong Oma_pl_updown_ck(ulong Id) {
  SVECTOR Sv;
  VECTOR Add_pos;
  short Cdir_y;
  OBJ_MODEL_WORK *pOm;
  ushort Hit;
  OBJ_MODEL_WORK *pOn_om;
  ENEMY_WORK *pEm;
  short Y;

  pEm = PLAYER(&G);
  Cdir_y = (pEm->Cdir_y + 0x200) & 0xfc00;
  if (pEm->nFloor < 31) {
    Sv.vx = Up_add_tbl[Id];
    Sv.vz = 0;
    Rot_vector(Cdir_y, &Sv, &Sv);
    Add_pos.vx = Sv.vx + pEm->Pos_x;
    Add_pos.vy = pEm->Pos_y - 1800;
    Add_pos.vz = Sv.vz + pEm->Pos_z;
    Hit = Sca_ck_hit(&Add_pos, 0, 1 << pEm->nFloor, 0x8000);
    pOn_om = Oma_on_check(pEm);
    if ((Hit & 2) || pOn_om) {
      Y = Sca_get_ground(&Add_pos, pEm->Atd[0].At_w, 0x8000, 0);
      if (Y <= Add_pos.vy && !(Ground_in_flg & 1) && !Oma_obj_ck_all(&Add_pos, pEm)) {
        if (pOn_om) {
          pEm->pOn_om = pOn_om;
        } else {
          pEm->pOn_om = 0;
        }
        pEm->Routine_1 = PL_MV_UPDOWN;
        pEm->Routine_2 = pEm->Routine_3 = 0;
        return 1;
      }
    }
  }
  Sv.vx = Down_add_tbl[Id];
  Sv.vz = 0;
  Rot_vector(Cdir_y, &Sv, &Sv);
  Add_pos.vx = Sv.vx + pEm->Pos_x;
  Add_pos.vz = Sv.vz + pEm->Pos_z;
  Add_pos.vy = pEm->Pos_y;
  Add_pos.vy = Sca_get_ground(&Add_pos, pEm->Atd[0].At_w, pEm->Sc_id << 8, 0);
  if (Ground_in_pos < Add_pos.vy) {
    Add_pos.vy = Ground_in_pos;
  }
  Hit = Sca_ck_hit(&Add_pos, 0, 1 << pEm->nFloor, pEm->Sc_id << 8);
  if (Add_pos.vy <= pEm->Pos_y) {
    return 0;
  }
  if ((Hit & 4) || pEm->pOn_om) {
    for (pOm = G.Ob_model; pOm < G.pObj_work_end; pOm++) {
      if ((pOm->Be_flg & BE_ACTIVE) && !(pOm->Be_flg & BE_NO_OBA) && pOm != pEm->pOn_om) {
        if (Omd_in_check(&Add_pos, pOm, pEm->Atd[0].At_w, 1)) {
          return 0;
        }
        Y = Add_pos.vy;
        Add_pos.vy = pEm->Pos_y;
        if (Omd_in_check(&Add_pos, pOm, pEm->Atd[0].At_w, 1)) {
          return 0;
        }
        Add_pos.vy = Y;
      }
    }
    if (Oma_obj_ck_all(&Add_pos, pEm)) {
      return 0;
    }
    if (pEm->pOn_om) {
      pEm->pOn_om = 0;
    }
    pEm->Routine_1 = PL_MV_UPDOWN;
    pEm->Routine_2 = 2;
    pEm->Routine_3 = 0;
    return 1;
  }
  return 0;
}

ulong Oma_Spl_updown_ck(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  VECTOR Add_pos;
  short Cdir_y;
  short Keep;
  ushort Type;
  OBJ_MODEL_WORK *pOm;

  Cdir_y = (pEm->Cdir_y + 512) & 0xfc00;
  if (pEm->Id < 16) {
    Sv.vx = Up_add_Spl_tbl[pEm->Id + 16];
  } else {
    Sv.vx = Up_add_Spl_tbl[pEm->Id - 64];
  }
  Sv.vz = 0;
  Rot_vector(Cdir_y, &Sv, &Sv);
  Add_pos.vx = Sv.vx + pEm->Pos_x;
  Add_pos.vy = pEm->Pos_y - 1800;
  Add_pos.vz = Sv.vz + pEm->Pos_z;
  if (pEm->Id == PL_SHERRY || pEm->Id == SPL_SHERRY || pEm->Id == SPL_SHERRY2) {
    Type = Sca_ck_hit(&Add_pos, 0, 1 << pEm->nFloor, 2048);
  } else {
    Type = Sca_ck_hit(&Add_pos, 0, 1 << pEm->nFloor, 4096);
  }
  if ((Type & 2) && pEm->nFloor < 31 &&
      (Keep = Sca_get_ground(&Add_pos, pEm->Atd[0].At_w, pEm->Sc_id << 8, 0)) <= Add_pos.vy &&
      !(Ground_in_flg & 1) && !Oma_obj_ck_all(&Add_pos, pEm)) {
    if (!(G.Status_flg & STAT_SUB_PLAYER) || pEm != G.pEnemy[1]) {
      if (pEm->Routine_1 == SPL_SCE_WALK_TO) {
        pEm->Routine_1 = SPL_SCE_WALK_UPDOWN;
      } else {
        pEm->Routine_1 = SPL_SCE_RUN_UPDOWN;
      }
      pEm->Routine_2 = 0;
      pEm->Routine_3 = 0;
    } else {
      pEm->Routine_1 = AIDA_MV_UPDOWN;
      pEm->Routine_2 = 0;
      pEm->Routine_3 = 0;
    }
    pEm->Cdir_y_keep = pEm->Cdir_y;
    return 1;
  }
  if (pEm->Id < 16) {
    Sv.vx = Down_add_Spl_tbl[pEm->Id + 16];
  } else {
    Sv.vx = Down_add_Spl_tbl[pEm->Id - 64];
  }
  Sv.vz = 0;
  Rot_vector(Cdir_y, &Sv, &Sv);
  Add_pos.vx = Sv.vx + pEm->Pos_x;
  Add_pos.vz = Sv.vz + pEm->Pos_z;
  Add_pos.vy = pEm->Pos_y;
  Add_pos.vy = Sca_get_ground(&Add_pos, pEm->Atd[0].At_w, pEm->Sc_id << 8, 0);
  if (Ground_in_pos < Add_pos.vy) {
    Keep = Ground_in_pos;
  }
  if (pEm->Id == PL_SHERRY || pEm->Id == SPL_SHERRY || pEm->Id == SPL_SHERRY2) {
    Type = Sca_ck_hit(&Add_pos, 0, 1 << pEm->nFloor, 2048);
  } else {
    Type = Sca_ck_hit(&Add_pos, 0, 1 << pEm->nFloor, 4096);
  }
  if (Add_pos.vy <= pEm->Pos_y) {
    return 0;
  }
  if (Type & 4) {
    for (pOm = G.Ob_model; pOm < G.pObj_work_end; pOm++) {
      if ((pOm->Be_flg & BE_ACTIVE) && !(pOm->Be_flg & BE_NO_OBA) && pOm != pEm->pOn_om) {
        if (Omd_in_check(&Add_pos, pOm, pEm->Atd[0].At_w, 1)) {
          return 0;
        }
        Keep = Add_pos.vy;
        Add_pos.vy = pEm->Pos_y;
        if (Omd_in_check(&Add_pos, pOm, pEm->Atd[0].At_w, 1)) {
          return 0;
        }
        Add_pos.vy = Keep;
      }
    }
    if (Oma_obj_ck_all(&Add_pos, pEm)) {
      return 0;
    }
    if (!(G.Status_flg & STAT_SUB_PLAYER) || pEm != G.pEnemy[1]) {
      if (pEm->Routine_1 == SPL_SCE_WALK_TO) {
        pEm->Routine_1 = SPL_SCE_WALK_JUMP_DOWN;
      } else {
        pEm->Routine_1 = SPL_SCE_RUN_JUMP_DOWN;
      }
      pEm->Routine_2 = 2;
      pEm->Routine_3 = 0;
    } else {
      pEm->Routine_1 = AIDA_MV_UPDOWN;
      pEm->Routine_2 = 2;
      pEm->Routine_3 = 0;
    }
    pEm->Cdir_y_keep = pEm->Cdir_y;
    return 1;
  }
  return 0;
}

static inline ulong Oma_front_ck(ENEMY_WORK *pEm, OBJ_MODEL_WORK *pOm) {
  SVECTOR Svec;
  long X;
  long Z;
  long W;
  long D;
  long Ofs;

  Ofs = -128;
  Svec.vx = pEm->Atd[0].At_w * 135 / 100 - Ofs;
  Svec.vz = 0;
  Rot_vector(pEm->Cdir_y, &Svec, &Svec);
  Svec.vx += (short)pEm->Pos_x;
  Svec.vz += (short)pEm->Pos_z;
  D = Ofs;
  W = D;
  W += pOm->Atd_W;
  D += pOm->Atd_D;
  X = pOm->M.t[0] - pEm->Pos_x;
  Z = pOm->M.t[2] - pEm->Pos_z;
  if ((ulong)(X + W) > (ulong)(W * 2) && (ulong)(Z + D) > (ulong)(D * 2)) {
    return 0;
  }
  if (__abs(X) > __abs(Z)) {
    X = Svec.vx - pOm->Atd_x;
    Z = pEm->Pos_z - pOm->Atd_z;
  } else {
    X = pEm->Pos_x - pOm->Atd_x;
    Z = Svec.vz - pOm->Atd_z;
  }
  if ((ulong)(X + W) > (ulong)(W * 2)) {
    return 0;
  }
  if ((ulong)(Z + D) > (ulong)(D * 2)) {
    return 0;
  }
  return 1;
}

OBJ_MODEL_WORK *Oma_on_check(ENEMY_WORK *pEm) {
  OBJ_MODEL_WORK *pOm;

  for (pOm = G.Ob_model; pOm < G.pObj_work_end; pOm++) {
    if ((pOm->Be_flg & (BE_CLIMBABLE | BE_ACTIVE)) == (BE_CLIMBABLE | BE_ACTIVE) && pEm->nFloor == pOm->nFloor &&
        pEm->pOn_om != pOm && Oma_front_ck(pEm, pOm)) {
      return pOm;
    }
  }
  return 0;
}

void Oma_pull(ENEMY_WORK *pEm, OBJ_MODEL_WORK *pOm) {
  long X;
  long Z;
  long W;
  long D;
  long X2;
  long Z2;
  long Now_at;
  long Old_at;
  ATD *pOat;
  ATD *pOat2;
  ATD *pEat;
  OBJ_MODEL_WORK *pOm2;
  long Bak;
  long Flg1;
  long Flg2;
  SVECTOR Sv = {200, 0, 0, 0};

  Sv.vx += pEm->Atd[0].At_w;
  if (pEm->Be_flg & BE_NO_OMA) {
    return;
  }
  if (pOm->Be_flg & BE_NO_OBA) {
    return;
  }
  pEat = pEm->Atd;
  pEm->pOn_om = Oma_get_on_om(pEm, pEat);
  if (pEm->pOn_om != pOm) {
    return;
  }
  pOat = OM_ATD(pOm);
  X2 = pOat->X - pEat->X;
  Z2 = pOat->Z - pEat->Z;
  W = D = -(pEat->W >> 1);
  W += pOat->W;
  D += pOat->D;
  Now_at = (ulong)(X2 + W) > (ulong)(W * 2);
  Now_at |= ((ulong)(Z2 + D) > (ulong)(D * 2)) << 1;
  pOat = OM_ATD(pOm);
  X = pOat->X - (pEm->Old_x2 + pEat->Ofs_x);
  Z = pOat->Z - (pEm->Old_z2 + pEat->Ofs_z);
  Old_at = (ulong)(X + W) > (ulong)(W * 2);
  Old_at |= ((ulong)(Z + D) > (ulong)(D * 2)) << 1;
  Flg1 = 0;
  if (Now_at & 1) {
    for (pOm2 = G.Ob_model; pOm2 < G.pObj_work_end; pOm2++) {
      long WW;
      long DD1;
      long DD2;

      if (pOm2 == pOm) {
        continue;
      }
      if ((pOm2->Be_flg & (BE_CLIMBABLE | BE_ACTIVE)) != (BE_CLIMBABLE | BE_ACTIVE)) {
        continue;
      }
      if (pOm2->Be_flg & BE_NO_OBA) {
        continue;
      }
      pOat2 = OM_ATD(pOm2);
      if (pOat->Y - pOat->At_h != pOat2->Y - pOat2->At_h) {
        continue;
      }
      DD1 = pOat->D + pOat2->D - pEat->W;
      if ((ulong)(DD1 + (pOat2->Z - pOat->Z)) >= (ulong)(DD1 * 2)) {
        continue;
      }
      DD1 = pOat2->D;
      if ((ulong)(DD1 + (pOat2->Z - pEat->Z)) > (ulong)(DD1 * 2)) {
        continue;
      }
      Flg1 = X2 ^ (pOat->X - pOat2->X);
      WW = pOat->W + pOat2->W + 200;
      if ((ulong)(WW + (pOat2->X - pOat->X)) > (ulong)(WW * 2)) {
        continue;
      }
      if (Flg1 <= 0) {
        continue;
      }
      DD1 = DD2 = -(pEat->D >> 1);
      DD1 += pOat->D;
      DD2 += pOat2->D;
      Flg1 = (ulong)(DD1 + (pOat->Z - pEat->Z)) < (ulong)(DD1 * 2);
      Flg1 |= ((ulong)(DD2 + (pOat2->Z - pEat->Z)) < (ulong)(DD2 * 2)) << 1;
      if (Flg1 == 3) {
        Z = pEm->Old_z2 + pEat->Ofs_z;
        Flg1 = (ulong)(DD1 + (pOat->Z - Z)) > (ulong)(DD1 * 2);
        Flg1 |= ((ulong)(DD2 + (pOat2->Z - Z)) > (ulong)(DD2 * 2)) << 1;
        if (Flg1 != 0) {
          Oma_pull_hosei_x(pEm, pOat, X2, W);
          return;
        }
        return;
      }
      if (Old_at == 0 && (Flg1 & 1)) {
        Oma_pull_hosei_x(pEm, pOat, X2, W);
        return;
      }
      Now_at = 2;
      if (Flg1 == 1) {
        pOat = pOat2;
        Z2 = pOat->Z - pEat->Z;
        Oma_pull_hosei_z(pEm, pOat2, pOat2->Z - pEat->Z, D);
        return;
      }
      Z = pEm->Old_z2 + pEat->Ofs_z;
      if ((ulong)(DD1 + (pOat->Z - Z)) < (ulong)(DD1 * 2) && (ulong)(DD2 + (pOat2->Z - Z)) < (ulong)(DD2 * 2)) {
        Oma_pull_hosei_z(pEm, pOat, Z2, D);
        return;
      }
      if ((Z2 ^ (pOat->Z - pOat2->Z)) < 0) {
        Oma_pull_hosei_x(pEm, pOat, X2, W);
      }
    }
  }
  Flg2 = 0;
  if (Now_at & 2) {
    if (pOat->Z < pEat->Z) {
      Flg2 = 1;
    }
    for (pOm2 = G.Ob_model; pOm2 < G.pObj_work_end; pOm2++) {
      long DD;
      long WW1;
      long WW2;

      if (pOm2 == pOm) {
        continue;
      }
      if ((pOm2->Be_flg & (BE_CLIMBABLE | BE_ACTIVE)) != (BE_CLIMBABLE | BE_ACTIVE)) {
        continue;
      }
      if (pOm2->Be_flg & BE_NO_OBA) {
        continue;
      }
      pOat2 = OM_ATD(pOm2);
      if (pOat->Y - pOat->At_h != pOat2->Y - pOat2->At_h) {
        continue;
      }
      WW1 = pOat->W + pOat2->W - pEat->W;
      if ((ulong)(WW1 + (pOat2->X - pOat->X)) >= (ulong)(WW1 * 2)) {
        continue;
      }
      WW1 = pOat2->W;
      if ((ulong)(WW1 + (pOat2->X - pEat->X)) > (ulong)(WW1 * 2)) {
        continue;
      }
      Flg2 = Z2 ^ (pOat->Z - pOat2->Z);
      DD = pOat->D + pOat2->D + 200;
      if ((ulong)(DD + (pOat2->Z - pOat->Z)) > (ulong)(DD * 2)) {
        continue;
      }
      if (Flg2 <= 0) {
        continue;
      }
      WW2 = WW1 = -(pEat->W >> 1);
      WW1 += pOat->W;
      WW2 += pOat2->W;
      Flg2 = (ulong)(WW1 + (pOat->X - pEat->X)) < (ulong)(WW1 * 2);
      Flg2 |= ((ulong)(WW2 + (pOat2->X - pEat->X)) < (ulong)(WW2 * 2)) << 1;
      if (Flg2 == 3) {
        X = pEm->Old_x2 + pEat->Ofs_x;
        Flg2 = (ulong)(WW1 + (pOat->X - X)) < (ulong)(WW1 * 2);
        Flg2 |= ((ulong)(WW2 + (pOat2->X - X)) < (ulong)(WW2 * 2)) << 1;
        if (Flg2 != 3) {
          Oma_pull_hosei_z(pEm, pOat, Z2, D);
          return;
        }
        return;
      }
      if (Old_at == 0 && (Flg2 & 1)) {
        Oma_pull_hosei_z(pEm, pOat, Z2, D);
        return;
      }
      Now_at = 1;
      if (Flg2 == 1) {
        Oma_pull_hosei_x(pEm, pOat2, pOat2->X - pEat->X, W);
        return;
      }
      X = pEm->Old_x2 + pEat->Ofs_x;
      if ((ulong)(WW1 + (pOat->X - X)) < (ulong)(WW1 * 2) && (ulong)(WW2 + (pOat2->X - X)) < (ulong)(WW2 * 2)) {
        Oma_pull_hosei_x(pEm, pOat, X2, W);
        return;
      }
      if ((X2 ^ (pOat->X - pOat2->X)) < 0) {
        Oma_pull_hosei_z(pEm, pOat, Z2, D);
      }
    }
  }
  Now_at &= Old_at ^ Now_at;
  if (Now_at & 1) {
    Bak = pEm->Pos_x;
    pEm->Pos_x = pOat->X - pEat->Ofs_x + (X2 < 0 ? W : -W);
    pEat->X += pEm->Pos_x - Bak;
  }
  if (Now_at & 2) {
    Bak = pEm->Pos_z;
    pEm->Pos_z = pOat->Z - pEat->Ofs_z + (Z2 < 0 ? D : -D);
    pEat->Z += pEm->Pos_z - Bak;
  }
  pEm->pOn_om = Oma_get_on_om(pEm, pEat);
}

void Oma_pull_hosei_x(ENEMY_WORK *pEm, ATD *pOat, long X2, long W) {
  long Bak;
  ATD *pEat;

  pEat = pEm->Atd;
  Bak = pEm->Pos_x;
  pEm->Pos_x = pOat->X - pEat->Ofs_x + (X2 < 0 ? W : -W);
  pEat->X += pEm->Pos_x - Bak;
  pEm->pOn_om = Oma_get_on_om(pEm, pEat);
}

void Oma_pull_hosei_z(ENEMY_WORK *pEm, ATD *pOat, long Z2, long D) {
  long Bak;
  ATD *pEat;

  pEat = pEm->Atd;
  Bak = pEm->Pos_z;
  pEm->Pos_z = pOat->Z - pEat->Ofs_z + (Z2 < 0 ? D : -D);
  pEat->Z += pEm->Pos_z - Bak;
  pEm->pOn_om = Oma_get_on_om(pEm, pEat);
}

OBJ_MODEL_WORK *Oma_get_on_om(ENEMY_WORK *pEm, ATD *pEat) {
  OBJ_MODEL_WORK *pOm2;
  ATD *pOat2;
  long W;
  long D;
  long Flg;

  for (pOm2 = G.Ob_model; pOm2 < G.pObj_work_end; pOm2++) {
    if ((pOm2->Be_flg & (BE_CLIMBABLE | BE_ACTIVE)) != (BE_CLIMBABLE | BE_ACTIVE)) {
      continue;
    }
    if (pOm2->Be_flg & BE_NO_OBA) {
      continue;
    }
    pOat2 = OM_ATD(pOm2);
    if (pEm->Pos_y != pOat2->Y - pOat2->At_h) {
      continue;
    }
    W = D = -(pEat->W >> 1);
    W += pOat2->W;
    D += pOat2->D;
    Flg = (ulong)(W + (pOat2->X - pEat->X)) > (ulong)(W * 2);
    Flg |= ((ulong)(D + (pOat2->Z - pEat->Z)) > (ulong)(D * 2)) << 1;
    if (!Flg) {
      return pOm2;
    }
  }
  return pEm->pOn_om;
}

void Oma_ob_pull2(ENEMY_WORK *pEm, OBJ_MODEL_WORK *pOm, ulong Id, ulong Spd) {
  long X;
  long Z;
  long W;
  long D;
  long Flg;
  long Spd_x;

  if (pEm->Be_flg & BE_NO_OMA) {
    return;
  }
  if (pOm->Be_flg & BE_NO_OBA) {
    return;
  }
  X = pOm->Atd_x - pEm->Atd[0].X;
  Z = pOm->Atd_z - pEm->Atd[0].Z;
  W = D = -(pEm->Atd[0].W >> 1);
  W += pOm->Atd_W;
  D += pOm->Atd_D;
  Flg = (ulong)(X + W) > (ulong)(W * 2);
  Flg |= ((ulong)(Z + D) > (ulong)(D * 2)) << 1;
  if (!Flg) {
    return;
  }
  if (Flg & 1) {
    Spd_x = Spd;
    if ((ulong)(__abs(X) - W) < Spd) {
      Spd_x = __abs(X) - W;
    }
    X = X < 0 ? Spd_x : -Spd_x;
    pEm->Pos_x -= X;
    pEm->Atd[0].X -= X;
  }
  if (Flg & 2) {
    if ((ulong)(__abs(Z) - D) < Spd) {
      Spd = __abs(Z) - D;
    }
    Z = Z < 0 ? Spd : -Spd;
    pEm->Pos_z -= Z;
    pEm->Atd[0].Z -= Z;
  }
}

ulong Omd_in_check(VECTOR *pVec, OBJ_MODEL_WORK *pOm, long R, ulong Flg) {
  long a;
  long b;
  long c;
  long d;
  long e;
  long f;

  a = pVec->vx - pOm->Atd_x;
  b = pVec->vz - pOm->Atd_z;
  c = pOm->Atd_W + R;
  d = pOm->Atd_D + R;
  if ((ulong)(a + c) > (ulong)(c * 2)) {
    return 0;
  }
  if ((ulong)(b + d) > (ulong)(d * 2)) {
    return 0;
  }
  if (Flg) {
    e = pVec->vy - pOm->Atd_y;
    f = pOm->Atd_h - 1;
    if (f < 0) {
      return 0;
    }
    if ((ulong)(e + f) > (ulong)(f * 2 + 1)) {
      return 0;
    }
  }
  return 1;
}

ulong Oma_obj_ck_all(VECTOR *pPos, ENEMY_WORK *pEm) {
  ENEMY_WORK *pEm2;
  ENEMY_WORK **ppEm;

  if (pEm->Be_flg & BE_NO_OBA) {
    return 0;
  }
  for (ppEm = G.pEnemy; ppEm != G.ppEnemy_end; ppEm++) {
    pEm2 = *ppEm;
    if (pEm != pEm2 && (pEm2->Be_flg & BE_ACTIVE) && Oba_ck_only(pPos, pEm, pEm2)) {
      return 1;
    }
  }
  return 0;
}

/* Everything after the return is a stand-in: the original code there is not known. */
#define OM_ON(pEm) ((OBJ_MODEL_WORK *)(pEm)->pOn_om)
void Om_Jump_ck(ENEMY_WORK *pEm) {
  SVECTOR Sv = {200, 0, 0, 0};
  VECTOR Jump_pos;
  long a;
  long b;
  long c;
  long d;
  long e;
  long f;

  return;
  ApplyMatrix(&pEm->Workm, &Sv, &Jump_pos);
  Jump_pos.vx += pEm->Pos_x;
  Jump_pos.vy += pEm->Pos_y;
  Jump_pos.vz += pEm->Pos_z;
  a = Jump_pos.vx - OM_ON(pEm)->Atd_x;
  b = Jump_pos.vz - OM_ON(pEm)->Atd_z;
  c = OM_ON(pEm)->Atd_W + pEm->Atd[0].At_w;
  d = OM_ON(pEm)->Atd_D + pEm->Atd[0].At_w;
  if ((ulong)(a + c) > (ulong)(c * 2)) {
    return;
  }
  if ((ulong)(b + d) > (ulong)(d * 2)) {
    return;
  }
  e = Jump_pos.vy - OM_ON(pEm)->Atd_y;
  f = OM_ON(pEm)->Atd_h - 1;
  if (f < 0) {
    return;
  }
  if ((ulong)(e + f) > (ulong)(f * 2 + 1)) {
    return;
  }
  pEm->Pos_x = Jump_pos.vx;
  pEm->Pos_y = Jump_pos.vy;
  pEm->Pos_z = Jump_pos.vz;
  pEm->Atd[0].X = Jump_pos.vx;
  pEm->Atd[0].Y = Jump_pos.vy;
  pEm->Atd[0].Z = Jump_pos.vz;
  pEm->Routine_0 = 0;
  pEm->Routine_1 = 0;
  pEm->Routine_2 = 0;
  pEm->Routine_3 = 0;
}
