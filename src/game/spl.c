#include "enemy.h"
#include "byteorder.h"
#include "em_sub.h"
#include "gx_model.h"
#include "joint.h"
#include "libgte.h"
#include "oba.h"
#include "spl.h"
#include "sub.h"

/* Sub player (the partner character): main routine, per-character move/init hooks and model changes. */

#define SPL_TYPE_SET_UP 0x80
#define SCN_ADA_PENDANT 0x50

#define SPL_ADA 0x41
#define SPL_ADA2 0x43
#define SPL_MAYOR_DAUGHTER 0x4b

#define COM_SHERRY_PENDANT 0xff
#define ZAP_LEON_COSTUME1 5
#define ZAP_LEON_COSTUME2 15

void Spl_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_dead00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_mv40(ENEMY_WORK *pEm);
void Spl_mv41(ENEMY_WORK *pEm);
void Spl_mv42(ENEMY_WORK *pEm);
void Spl_mv44(ENEMY_WORK *pEm);
void Spl_mv45(ENEMY_WORK *pEm);
void Spl_mv47(ENEMY_WORK *pEm);
void Spl_mv48(ENEMY_WORK *pEm);
void Spl_mv49(ENEMY_WORK *pEm);
void Spl_mv4a(ENEMY_WORK *pEm);
void Spl_mv4b(ENEMY_WORK *pEm);
void Spl_mv50(ENEMY_WORK *pEm);
void Spl_mv51(ENEMY_WORK *pEm);
void Spl_mv00(ENEMY_WORK *pEm);
void Spl_in40(ENEMY_WORK *pEm);
void Spl_in41(ENEMY_WORK *pEm);
void Spl_in42(ENEMY_WORK *pEm);
void Spl_in44(ENEMY_WORK *pEm);
void Spl_in45(ENEMY_WORK *pEm);
void Spl_in47(ENEMY_WORK *pEm);
void Spl_in48(ENEMY_WORK *pEm);
void Spl_in4a(ENEMY_WORK *pEm);
void Spl_in4b(ENEMY_WORK *pEm);
void Spl_in50(ENEMY_WORK *pEm);
void Spl_in5a(ENEMY_WORK *pEm);
void Spl_in51(ENEMY_WORK *pEm);
void Spl_in00(ENEMY_WORK *pEm);
void Spl_chenge00(ENEMY_WORK *pEm);
void Spl_kizu00(ENEMY_WORK *pEm);
void Spl_chenge02(ENEMY_WORK *pEm);
void Spl_chenge04(ENEMY_WORK *pEm);
void Spl_chenge05(ENEMY_WORK *pEm);
void Spl_chenge06(ENEMY_WORK *pEm);
void Spl_chenge07(ENEMY_WORK *pEm);
void Spl_chenge08(ENEMY_WORK *pEm);
void Spl_chenge09(ENEMY_WORK *pEm);
void Spl_chenge10(ENEMY_WORK *pEm);

uchar Em4a_zobiparts_tbl[8][2] = {{8, 17}, {12, 18}, {13, 15}, {14, 19}, {9, 20}, {10, 21}, {11, 22}, {0, 0}};
void (*Spl_routine_0[9])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Spl_Init, Spl_Auto, Spl_Damage, Spl_Die,
                                                                   Spl_Scenario, 0, 0, Spl_Dead, Spl_Sp_Move};
void (*Spl_mv[28])(ENEMY_WORK *pEm) = {
  Spl_mv40, Spl_mv41, Spl_mv42, Spl_mv41, Spl_mv44, Spl_mv45, Spl_mv44, Spl_mv47, Spl_mv48, Spl_mv49, Spl_mv4a,
  Spl_mv4b, Spl_mv00, Spl_mv00, Spl_mv00, Spl_mv45, Spl_mv50, Spl_mv51, Spl_mv50, Spl_mv51, Spl_mv50, Spl_mv51,
  Spl_mv50, Spl_mv51, Spl_mv50, Spl_mv51, Spl_mv50, Spl_mv51,
};
void (*Spl_in[28])(ENEMY_WORK *pEm) = {
  Spl_in40, Spl_in41, Spl_in42, Spl_in41, Spl_in44, Spl_in45, Spl_in44, Spl_in47, Spl_in48, Spl_in47, Spl_in4a,
  Spl_in4b, Spl_in00, Spl_in00, Spl_in00, Spl_in45, Spl_in50, Spl_in51, Spl_in50, Spl_in51, Spl_in50, Spl_in51,
  Spl_in50, Spl_in51, Spl_in50, Spl_in51, Spl_in5a, Spl_in51,
};
void (*Spl_dm[4])() = {Spl_dm00, Spl_dm00, Spl_dm01, Spl_dm01};
void (*Spl_die[1])() = {Spl_die00};
void (*Spl_dead[1])() = {Spl_dead00};

static inline void Tex_tbl_set(ENEMY_WORK *pEm, PARTS_W *pP, long n) {
  Texture_Move(&pP->Attribute, pEm->Tpage + n, 0, pEm->Clut + 0x1e0 + n);
}

static inline void Tex_tbl_set_a(ENEMY_WORK *pEm, PARTS_W *pP, long n, long a, uchar *pTbl) {
  Texture_Move_GT3(&pP->Attribute, pEm->Tpage + n, a, pEm->Clut + 0x1e0 + n, (long)pTbl);
}

static inline void Tex_tbl_set_b(ENEMY_WORK *pEm, PARTS_W *pP, long n, long a, uchar *pTbl) {
  Texture_Move_GT4(&pP->Attribute, pEm->Tpage + n, a, pEm->Clut + 0x1e0 + n, (long)pTbl);
}

void Spl(ENEMY_WORK *pEm) {
  Spl_Root_ck_sys(pEm);
  if (pEm == G.pEnemy[1]) {
    if (G.Stop_flg & STOP_PARTNER) {
      return;
    }
  } else if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  (*Spl_routine_0[pEm->Routine_0])(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  Rot_neck(pEm, pEm->Cdir_y);
  (*Spl_mv[pEm->Id - 64])(pEm);
  Oba_ck_em(pEm);
  if (pEm->Id == SPL_SHERRY || pEm->Id == SPL_SHERRY2) {
    Sca_ck_em(pEm, 0x800);
  } else {
    Sca_ck_em(pEm, 0x1000);
  }
}

void Spl_mv40(ENEMY_WORK *pEm) {
  PARTS_W *pD;
  PARTS_W *pO;

  pO = pEm->pSin_parts_ptr;
  pD = &pEm->pSin_parts_ptr[16];
  *(MATRIX *)pD->M = *(MATRIX *)pO->M;
}

void Spl_mv42(ENEMY_WORK *pEm) {
  Spl_chenge04(pEm);
}

void Spl_mv41(ENEMY_WORK *pEm) {
  PARTS_W *pD;
  PARTS_W *pS;
  ulong Tmp;

  if (pEm->Type & 0x800) {
    pEm->Type &= ~0x800;
    pD = &pEm->pSin_parts_ptr[11];
    pS = &pEm->pSin_parts_ptr[15];
    Tmp = pD->pTmd;
    pD->pTmd = pS->pTmd;
    pS->pTmd = Tmp;
    Tmp = pD->pTmd2;
    pD->pTmd2 = pS->pTmd2;
    pS->pTmd2 = Tmp;
    Tmp = pD->pPacket;
    pD->pPacket = pS->pPacket;
    pS->pPacket = Tmp;
    Tmp = pD->pPacket2;
    pD->pPacket2 = pS->pPacket2;
    pS->pPacket2 = Tmp;
    pD->Be_flg = PARTS_ON;
    pS->Be_flg = 0;
  }
  Spl_chenge09(pEm);
  Spl_chenge10(pEm);
}

void Spl_mv44(ENEMY_WORK *pEm) {
  PARTS_W *pD;
  PARTS_W *pO;

  pO = pEm->pSin_parts_ptr;
  pD = &pEm->pSin_parts_ptr[15];
  *(MATRIX *)pD->M = *(MATRIX *)pO->M;
  Spl_chenge05(pEm);
}

void Spl_mv45(ENEMY_WORK *pEm) {
  if (Flg_ck(G.Common_flg, COM_SHERRY_PENDANT)) {
    Op_PartsSort06(pEm);
  }
}

void Spl_mv47(ENEMY_WORK *pEm) {
  Spl_chenge06(pEm);
}

void Spl_mv49(ENEMY_WORK *pEm) {
  Spl_chenge07(pEm);
}

void Spl_mv48(ENEMY_WORK *pEm) {
  Spl_chenge02(pEm);
}

void Spl_mv4a(ENEMY_WORK *pEm) {
  Spl_chenge00(pEm);
  Spl_kizu00(pEm);
}

void Spl_mv4b(ENEMY_WORK *pEm) {
}

void Spl_mv50(ENEMY_WORK *pEm) {
  if (!Flg_ck(G.Zapping_flg, ZAP_LEON_COSTUME1) && !Flg_ck(G.Zapping_flg, ZAP_LEON_COSTUME2) && (pEm->Type & 0x100)) {
    pEm->Type &= ~0x100;
    Tex_tbl_set(pEm, pEm->pSin_parts_ptr, 2);
  }
}

void Spl_mv51(ENEMY_WORK *pEm) {
  Op_PartsSort05(pEm);
}

void Spl_mv00(ENEMY_WORK *pEm) {
}

void Spl_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort Sub_waist_pos[] = {4219, 4178, 4219, 4178, 4506, 4096, 4506, 4096, 4342, 4096, 3927, 4096,
                            0, 0, 0, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096, 4096,
                            4096, 4096, 4096};
  ushort Sub_at_size[2][28] = {
      {85, 75, 85, 75, 86, 45, 86, 75, 85, 75, 85, 75, 0, 75,
       0, 45, 85, 75, 85, 75, 85, 75, 85, 75, 85, 75, 85, 85},
      {500, 350, 500, 350, 86, 250, 86, 350, 450, 350, 450, 350, 0, 0,
       0, 250, 450, 350, 450, 350, 450, 350, 450, 350, 450, 350, 450, 450}};
  ushort Sub_kage_size[2][28] = {
      {500, 420, 500, 420, 500, 370, 500, 420, 500, 420, 500, 420, 500, 500,
       500, 370, 500, 420, 500, 420, 500, 420, 500, 420, 500, 420, 500, 420},
      {600, 520, 600, 520, 600, 460, 600, 520, 600, 520, 600, 520, 600, 600,
       600, 460, 600, 520, 600, 520, 600, 520, 600, 520, 600, 520, 600, 520}};
  PARTS_W *pP;
  short Kage_x;
  short Kage_z;

  *(ulong *)&pEm->Routine_0 = Swap32(1);
  pEm->Parts0_pos_y = Sub_waist_pos[pEm->Id - 0x40];
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Spl_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  pEm->pEnemy_ptr = pEm;
  pEm->pEnemy_neck = &pEm->Be_flg;
  *(ulong *)&pEm->Move_no = Swap32(0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  if (pEm->Id != SPL_MAYOR_DAUGHTER) {
    pP = &pEm->pSin_parts_ptr[8];
    pEm->Neck_flg = 0;
    pEm->Neck_no = 8;
    NECK_FP(pP)->N_rot_y = 0;
    NECK_FP(pP)->N_rot_z = 0;
    NECK_FP(pP)->Add_dir_y = 96;
    NECK_FP(pP)->Add_dir_z = 96;
    NECK_FP(pP)->L_rot_y = 512;
    NECK_FP(pP)->L_rot_z = 312;
    pEm->Neck_flg |= NECK_SCE;
    pEm->Neck_flg |= NECK_FORWARD;
  }
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -Sub_at_size[0][pEm->Id - 0x40] * 18;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = Sub_at_size[1][pEm->Id - 0x40];
  pEm->Atd[0].At_h = Sub_at_size[0][pEm->Id - 0x40] * 18;
  pEm->Atd[0].At_d = Sub_at_size[1][pEm->Id - 0x40];
  pEm->Atd[0].W = Sub_at_size[1][pEm->Id - 0x40];
  pEm->Atd[0].D = Sub_at_size[1][pEm->Id - 0x40];
  Kage_x = Sub_kage_size[0][pEm->Id - 0x40];
  Kage_z = Sub_kage_size[1][pEm->Id - 0x40];
  Kage_work_set((ulong *)&pEm->pKage_work, 0, Kage_x | Kage_z << 16, 0, (VECTOR *)&pEm->pSin_parts_ptr->Workm.t);
  pEm->Type |= TYPE_DIRECT;
  if (pEm->Type & TYPE_PARTNER) {
    G.Status_flg |= STAT_SUB_PLAYER;
    pEm->Type &= ~TYPE_DIRECT;
  } else {
    pEm->Type |= TYPE_SCE;
    pEm->Life = -1;
    pEm->Max_life = -1;
    if (pEm->Id == SPL_ADA || pEm->Id == SPL_ADA2 || pEm->Id == SPL_SHERRY || pEm->Id == SPL_SHERRY2) {
      G.Status_flg &= ~STAT_SUB_PLAYER;
    }
  }
  if (pEm->Type & TYPE_SCE) {
    pEm->Routine_0 = RT_SCE;
    pEm->Routine_1 = SPL_SCE_IDLE;
  }
  (*Spl_in[pEm->Id - 0x40])(pEm);
}

void Spl_in40(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  PARTS_W *pS;
  PARTS_W *pP;

  pP_ptr = pP_ptr;
  pP_ptr = pP_ptr;
  pP_ptr = pP_ptr;
  pEm->pSin_parts_ptr[15].Be_flg = 0;
  if (pEm->Type & 0x800) {
    pP_ptr = &pEm->pSin_parts_ptr[11];
    pS = &pEm->pSin_parts_ptr[15];
    pP_ptr->pTmd = pS->pTmd;
    pP_ptr->pTmd2 = pS->pTmd2;
    pP_ptr->pPacket = pS->pPacket;
    pP_ptr->pPacket2 = pS->pPacket2;
    pS->Be_flg = 0;
    pP_ptr->Be_flg = PARTS_ON;
  }
  pP_ptr = &pEm->pSin_parts_ptr[16];
  pP = pEm->pSin_parts_ptr;
  pP_ptr->Be_flg = 0;
  pP_ptr->pSuper = pP->pSuper;
  pP_ptr->pOya_parts = pP->pOya_parts;
  pP_ptr->Pos_x = pP->Pos_x;
  pP_ptr->Pos_y = pP->Pos_y;
  pP_ptr->Pos_z = pP->Pos_z;
  pP_ptr->Cdir_x = 0;
  pP_ptr->Cdir_y = 0;
  pP_ptr->Cdir_z = 0;
  RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
  pP_ptr = pEm->pSin_parts_ptr;
  Tex_tbl_set(pEm, pP_ptr, 0);
  pP_ptr = &pEm->pSin_parts_ptr[9];
  Tex_tbl_set(pEm, pP_ptr, 0);
  pP_ptr = &pEm->pSin_parts_ptr[10];
  Tex_tbl_set(pEm, pP_ptr, 0);
  pP_ptr = &pEm->pSin_parts_ptr[12];
  Tex_tbl_set(pEm, pP_ptr, 0);
  pP_ptr = &pEm->pSin_parts_ptr[13];
  Tex_tbl_set(pEm, pP_ptr, 0);
  pP_ptr = pEm->pSin_parts_ptr;
  SA_HEAD_OF(pP_ptr)->Ent[1].Rate = 0;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[16];
  SA_HEAD_OF(pP_ptr)->Ent[1].Rate = 0;
  Sa_parts_allmv(pEm, pP_ptr);
  if (pEm->Type & 0x200) {
    pP_ptr = pEm->pSin_parts_ptr;
    SA_HEAD_OF(pP_ptr)->Ent[1].Rate = 0x1000;
    Sa_parts_allmv(pEm, pP_ptr);
    pP_ptr = &pEm->pSin_parts_ptr[16];
    pP_ptr->Be_flg |= PARTS_ON;
    SA_HEAD_OF(pP_ptr)->Ent[1].Rate = 0x1000;
    Sa_parts_allmv(pEm, pP_ptr);
    Spl_chenge08(pEm);
  }
}

void Spl_in42(ENEMY_WORK *pEm) {
  PARTS_W *pD;
  PARTS_W *pS;

  pEm->pSin_parts_ptr[15].Be_flg = 0;
  if (pEm->Type & 0x800) {
    pD = &pEm->pSin_parts_ptr[11];
    pS = &pEm->pSin_parts_ptr[15];
    pD->pTmd = pS->pTmd;
    pD->pTmd2 = pS->pTmd2;
    pD->pPacket = pS->pPacket;
    pD->pPacket2 = pS->pPacket2;
    pS->Be_flg = 0;
    pD->Be_flg = PARTS_ON;
  }
}

void Spl_in41(ENEMY_WORK *pEm) {
  PARTS_W *pS;
  PARTS_W *pD;
  ulong Tmp;

  if (pEm->Type & TYPE_PARTNER) {
    pEm->Type |= 0x800;
  }
  pEm->pSin_parts_ptr[15].Be_flg = 0;
  if (pEm->Type & 0x800) {
    pEm->Type &= ~0x800;
    pD = &pEm->pSin_parts_ptr[11];
    pS = &pEm->pSin_parts_ptr[15];
    Tmp = pD->pTmd;
    pD->pTmd = pS->pTmd;
    pS->pTmd = Tmp;
    Tmp = pD->pTmd2;
    pD->pTmd2 = pS->pTmd2;
    pS->pTmd2 = Tmp;
    Tmp = pD->pPacket;
    pD->pPacket = pS->pPacket;
    pS->pPacket = Tmp;
    Tmp = pD->pPacket2;
    pD->pPacket2 = pS->pPacket2;
    pS->pPacket2 = Tmp;
    pD->Be_flg = PARTS_ON;
    pS->Be_flg = 0;
  }
  pD = &pEm->pSin_parts_ptr[16];
  pS = pEm->pSin_parts_ptr;
  pD->Be_flg = 0;
  pD->pSuper = &pS->Workm;
  pD->pOya_parts = &pS->Be_flg;
  pD->Pos_x = 0x42;
  pD->Pos_y = -0x28e;
  pD->Pos_z = 0;
  pD->Cdir_x = 0;
  pD->Cdir_y = 0;
  pD->Cdir_z = 0;
  KAMI_FP(pD)->Swing_z = 0;
  KAMI_FP(pD)->Swing_x = 0;
  if (Flg_ck(G.Scenario_flg, SCN_ADA_PENDANT)) {
    pD->Be_flg = PARTS_ON;
  }
  pEm->pSin_parts_ptr->Be_flg |= PARTS_HIDE;
  pEm->pTbefore_func = Aida_before;
  pEm->pTafter_func = Aida_after;
  if (!(pEm->Type & SPL_TYPE_SET_UP)) {
    G.pFree_work = (uchar *)Aida_Jh_init(pEm, (ulong)G.pFree_work);
  }
  pEm->Type |= SPL_TYPE_SET_UP;
  if (G.Status_flg & STAT_SUB_PLAYER) {
    pEm->pEnemy_neck = &G.Player_Be_flg;
    pEm->Neck_flg = 0;
    pEm->Neck_flg &= ~NECK_SCE;
    pEm->Routine_0 = RT_MOVE;
    pEm->Routine_1 = 0;
    pEm->Life = G.Partner_life;
    pEm->Max_life = 200;
  }
  SPL_FP(pEm)->Move_flg = 0;
  SPL_FP(pEm)->Sake_timer = 0;
  SPL_FP(pEm)->Sake_dir = 0;
  SPL_FP(pEm)->Em_pos_flg = 0;
  SPL_FP(pEm)->Wait_timer = 0;
  pEm->D_life_u = 0;
}

void Spl_in44(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  PARTS_W *pP;

  pP_ptr = &pEm->pSin_parts_ptr[15];
  pP = pEm->pSin_parts_ptr;
  pP_ptr->Be_flg = 0;
  pP_ptr->pSuper = pP->pSuper;
  pP_ptr->pOya_parts = pP->pOya_parts;
  pP_ptr->Pos_x = pP->Pos_x;
  pP_ptr->Pos_y = pP->Pos_y;
  pP_ptr->Pos_z = pP->Pos_z;
  pP_ptr->Cdir_x = 0;
  pP_ptr->Cdir_y = 0;
  pP_ptr->Cdir_z = 0;
  RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
  pP_ptr = pEm->pSin_parts_ptr;
  Tex_tbl_set(pEm, pP_ptr, 1);
  pP_ptr = &pEm->pSin_parts_ptr[9];
  Tex_tbl_set(pEm, pP_ptr, 1);
  pP_ptr = &pEm->pSin_parts_ptr[12];
  Tex_tbl_set(pEm, pP_ptr, 1);
  pP_ptr = pEm->pSin_parts_ptr;
  SA_HEAD_OF(pP_ptr)->Ent[0].Rate = 0;
  Sa_parts_allmv(pEm, pP_ptr);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  SA_HEAD_OF(pP_ptr)->Ent[0].Rate = 0;
  Sa_parts_allmv(pEm, pP_ptr);
  if (pEm->Type & 0x200) {
    pP_ptr = pEm->pSin_parts_ptr;
    SA_HEAD_OF(pP_ptr)->Ent[0].Rate = 0x1000;
    Sa_parts_allmv(pEm, pP_ptr);
    pP_ptr = &pEm->pSin_parts_ptr[15];
    pP_ptr->Be_flg |= PARTS_ON;
    SA_HEAD_OF(pP_ptr)->Ent[0].Rate = 0x1000;
    Sa_parts_allmv(pEm, pP_ptr);
    pEm->Type |= 0x100;
  }
}

void Spl_in45(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  PARTS_W *p15;

  if (G.Status_flg & STAT_SUB_PLAYER) {
    pEm->pEnemy_neck = &G.Player_Be_flg;
    pEm->Neck_flg = 0;
    pEm->Neck_flg &= ~NECK_SCE;
    pEm->Routine_0 = RT_MOVE;
    pEm->Routine_1 = 0;
    pEm->Life = G.Partner_life;
    pEm->Max_life = 200;
  }
  SPL_FP(pEm)->Move_flg = 0;
  SPL_FP(pEm)->Sake_timer = 0;
  SPL_FP(pEm)->Sake_dir = 0;
  SPL_FP(pEm)->Em_pos_flg = 0;
  SPL_FP(pEm)->Wait_timer = 0;
  pEm->D_life_u = 0;
  p15 = &pEm->pSin_parts_ptr[15];
  pP = pEm->pSin_parts_ptr;
  p15->Be_flg = 0;
  p15->pSuper = &pP->Workm;
  p15->pOya_parts = &pP->Be_flg;
  p15->Pos_x = 8;
  p15->Pos_y = -429;
  p15->Pos_z = 0;
  p15->Cdir_x = 0;
  p15->Cdir_y = 0;
  p15->Cdir_z = 0;
  RotMatrix((SVECTOR *)&p15->Cdir_x, (MATRIX *)p15->M);
  KAMI_FP(p15)->Swing_z = 0;
  KAMI_FP(p15)->Swing_x = 0;
  p15->Be_flg |= PARTS_DETACH;
  if (Flg_ck(G.Common_flg, COM_SHERRY_PENDANT)) {
    p15->Be_flg |= PARTS_ON;
  }
}

void Spl_in47(ENEMY_WORK *pEm) {
  PARTS_W *pD;
  PARTS_W *pS;

  pEm->pSin_parts_ptr[15].Be_flg = 0;
  if (pEm->Type & 0x800) {
    pD = &pEm->pSin_parts_ptr[11];
    pS = &pEm->pSin_parts_ptr[15];
    pD->pTmd = pS->pTmd;
    pD->pTmd2 = pS->pTmd2;
    pD->pPacket = pS->pPacket;
    pD->pPacket2 = pS->pPacket2;
    pS->Be_flg = 0;
    pD->Be_flg = PARTS_ON;
  }
}

void Spl_in48(ENEMY_WORK *pEm) {
}

void Spl_in4a(ENEMY_WORK *pEm) {
  PARTS_W *pD;
  PARTS_W *pS;
  ulong i;

  pEm->pKage_work->Use = 0;
  pEm->pSin_parts_ptr[23].Be_flg = 0;
  if (pEm->Type & 0x800) {
    pD = &pEm->pSin_parts_ptr[11];
    pS = &pEm->pSin_parts_ptr[23];
    pD->pTmd = pS->pTmd;
    pD->pTmd2 = pS->pTmd2;
    pD->pPacket = pS->pPacket;
    pD->pPacket2 = pS->pPacket2;
    pS->Be_flg = 0;
    pD->Be_flg = PARTS_ON;
  }
  if ((pEm->Type & 0x200) || (pEm->Type & 0x100)) {
    i = 7;
    do {
      pD = &pEm->pSin_parts_ptr[Em4a_zobiparts_tbl[i - 1][0]];
      pS = &pEm->pSin_parts_ptr[Em4a_zobiparts_tbl[i - 1][1]];
      pD->pTmd = pS->pTmd;
      pD->pTmd2 = pS->pTmd2;
      pD->pPacket = pS->pPacket;
      pD->pPacket2 = pS->pPacket2;
      pS->Be_flg = 0;
    } while (--i != 0);
    pEm->Type &= ~0x100;
    pEm->Type &= ~0x200;
  } else {
    i = 7;
    do {
      pD = &pEm->pSin_parts_ptr[Em4a_zobiparts_tbl[i - 1][0]];
      pS = &pEm->pSin_parts_ptr[Em4a_zobiparts_tbl[i - 1][1]];
      Late_set(&pD->Attribute, 1);
      Late_set(&pS->Attribute, 1);
      pS->pSuper = pD->pSuper;
      pS->pOya_parts = pD->pOya_parts;
      *(MATRIX *)pS->M = *(MATRIX *)pD->M;
      pD->Timer0 = 0;
      pS->Attribute |= 0x22;
      pS->Poly_rgb &= 0xffffff;
    } while (--i != 0);
  }
}

void Spl_in4b(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr;
  pP_ptr->Pos_y = 0;
  pEm->Be_flg |= (BE_NO_SCA | BE_NO_OBA);
  pEm->Neck_flg = NECK_OFF;
  pEm->Neck_no = 0;
  pEm->Routine_0 = RT_SCE;
  pEm->Routine_1 = SPL_SCE_NOP;
}

void Spl_in50(ENEMY_WORK *pEm) {
}

void Spl_in5a(ENEMY_WORK *pEm) {
  pEm->pSin_parts_ptr->Be_flg |= PARTS_HIDE;
  pEm->pTbefore_func = Mirror_draw;
  pEm->pTafter_func = Aida_after;
  if (!(pEm->Type & SPL_TYPE_SET_UP)) {
    G.pFree_work = (uchar *)Mirror_Jh_init(pEm, (ulong)G.pFree_work);
  }
  pEm->Type |= SPL_TYPE_SET_UP;
  SPL_FP(pEm)->Move_flg = 0;
  SPL_FP(pEm)->Sake_timer = 0;
  SPL_FP(pEm)->Sake_dir = 0;
  SPL_FP(pEm)->Em_pos_flg = 0;
  pEm->D_life_u = 0;
}

void Spl_in51(ENEMY_WORK *pEm) {
  PARTS_W *p;

  p = &pEm->pSin_parts_ptr[15];
  p[0].Pos_x = -40;
  p[0].Pos_y = -368;
  p[0].Pos_z = 0;
  KAMI_FP(&p[0])->Swing_z = 0;
  KAMI_FP(&p[0])->Swing_x = 0;
  p[0].Cdir_y = 0;
  p[0].Be_flg |= (PARTS_DETACH | PARTS_ON);
  p[1].Pos_x = -48;
  p[1].Pos_y = -32;
  p[1].Pos_z = 0;
  KAMI_FP(&p[1])->Swing_z = 0;
  KAMI_FP(&p[1])->Swing_x = 0;
  p[1].Cdir_y = 0;
  p[1].Be_flg |= (PARTS_DETACH | PARTS_ON);
  p[2].Pos_x = -91;
  p[2].Pos_y = 97;
  p[2].Pos_z = 0;
  KAMI_FP(&p[2])->Swing_z = 0;
  KAMI_FP(&p[2])->Swing_x = 0;
  p[2].Cdir_y = 0;
  p[2].Be_flg |= (PARTS_DETACH | PARTS_ON);
  p[3].Pos_x = -1;
  p[3].Pos_y = 127;
  p[3].Pos_z = 0;
  KAMI_FP(&p[3])->Swing_z = 0;
  KAMI_FP(&p[3])->Swing_x = 0;
  p[3].Cdir_y = 0;
  p[3].Be_flg |= (PARTS_DETACH | PARTS_ON);
}

void Spl_in00(ENEMY_WORK *pEm) {
}

void Spl_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Spl_dm[pEm->Routine_1])(pEm, Kan, Seq);
}

void Spl_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Spl_die[pEm->Routine_1])(pEm, Kan, Seq);
}

void Spl_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Spl_dead[pEm->Routine_1])(pEm, Kan, Seq);
}

void Spl_dead00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Spl_set(void) {
  GLOBAL *pG = &G;

  pG->Em_move_tbl[0x30] = Spl;
  pG->Em_move_tbl[0x31] = Spl;
  pG->Em_move_tbl[0x32] = Spl;
  pG->Em_move_tbl[0x33] = Spl;
  pG->Em_move_tbl[0x34] = Spl;
  pG->Em_move_tbl[0x35] = Spl;
  pG->Em_move_tbl[0x36] = Spl;
  pG->Em_move_tbl[0x37] = Spl;
  pG->Em_move_tbl[0x38] = Spl;
  pG->Em_move_tbl[0x39] = Spl;
  pG->Em_move_tbl[0x3a] = Spl;
  pG->Em_move_tbl[0x3b] = Spl;
  pG->Em_move_tbl[0x3c] = Spl;
  pG->Em_move_tbl[0x3d] = Spl;
  pG->Em_move_tbl[0x3e] = Spl;
  pG->Em_move_tbl[0x3f] = Spl;
  pG->Em_move_tbl[0x40] = Spl;
  pG->Em_move_tbl[0x41] = Spl;
  pG->Em_move_tbl[0x42] = Spl;
  pG->Em_move_tbl[0x43] = Spl;
  pG->Em_move_tbl[0x44] = Spl;
  pG->Em_move_tbl[0x45] = Spl;
  pG->Em_move_tbl[0x46] = Spl;
  pG->Em_move_tbl[0x47] = Spl;
  pG->Em_move_tbl[0x48] = Spl;
  pG->Em_move_tbl[0x49] = Spl;
  pG->Em_move_tbl[0x4a] = Spl;
  pG->Em_move_tbl[0x4b] = Spl;
}

void Spl_chenge00(ENEMY_WORK *pEm) {
  PARTS_W *pD;
  PARTS_W *pS;
  ulong Tmp;
  ulong i;

  if (!(pEm->Type & 0x200)) {
    return;
  }
  i = 7;
  do {
    pD = &pEm->pSin_parts_ptr[Em4a_zobiparts_tbl[i - 1][0]];
    pS = &pEm->pSin_parts_ptr[Em4a_zobiparts_tbl[i - 1][1]];
    if (pD->Timer0 == 0) {
      pS->Poly_rgb += 0x2000000;
      if ((pS->Poly_rgb & 0xff000000) == 0x80000000) {
        pD->Timer0 = 1;
      }
    }
    if (pD->Timer0 == 1) {
      pS->Poly_rgb += 0x4000000;
      if (!(pS->Poly_rgb & 0xff000000)) {
        pD->Timer0 = 2;
        pEm->Type &= ~0x200;
        Tmp = pD->pTmd;
        pD->pTmd = pS->pTmd;
        pS->pTmd = Tmp;
        Tmp = pD->pTmd2;
        pD->pTmd2 = pS->pTmd2;
        pS->pTmd2 = Tmp;
        Tmp = pD->pPacket;
        pD->pPacket = pS->pPacket;
        pS->pPacket = Tmp;
        Tmp = pD->pPacket2;
        pD->pPacket2 = pS->pPacket2;
        pS->pPacket2 = Tmp;
        pS->Attribute &= ~0x22;
        pS->Be_flg = 0;
      }
    }
  } while (--i != 0);
}

void Spl_kizu00(ENEMY_WORK *pEm) {
  *(MATRIX *)pEm->pSin_parts_ptr[17].M = *(MATRIX *)pEm->pSin_parts_ptr[8].M;
  *(MATRIX *)pEm->pSin_parts_ptr[18].M = *(MATRIX *)pEm->pSin_parts_ptr[12].M;
  *(MATRIX *)pEm->pSin_parts_ptr[15].M = *(MATRIX *)pEm->pSin_parts_ptr[13].M;
  *(MATRIX *)pEm->pSin_parts_ptr[19].M = *(MATRIX *)pEm->pSin_parts_ptr[14].M;
  *(MATRIX *)pEm->pSin_parts_ptr[20].M = *(MATRIX *)pEm->pSin_parts_ptr[9].M;
  *(MATRIX *)pEm->pSin_parts_ptr[21].M = *(MATRIX *)pEm->pSin_parts_ptr[10].M;
  *(MATRIX *)pEm->pSin_parts_ptr[22].M = *(MATRIX *)pEm->pSin_parts_ptr[11].M;
}

void Spl_chenge02(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  if (pEm->Type & 0x100) {
    pEm->Type &= ~0x100;
    pP = pEm->pSin_parts_ptr;
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[1];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[2];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[3];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[5];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[6];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[9];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[10];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[12];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[13];
    Tex_tbl_set(pEm, pP, 2);
  }
}

void Spl_chenge04(ENEMY_WORK *pEm) {
  uchar Tbl0[33] = {0x20, 0x01, 0x08, 0x09, 0x0a, 0x0c, 0x0d, 0x15, 0x16, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x43};
  uchar Tbl1[12] = {0x0b, 0x08, 0x0a, 0x0e, 0x10, 0x11, 0x12, 0x13, 0x15, 0x16, 0x1e, 0x25};
  uchar Tbl2[12] = {0x0b, 0x0b, 0x0e, 0x0f, 0x10, 0x17, 0x18, 0x24, 0x36, 0x37, 0x3d, 0x3e};
  uchar Tbl3[5] = {0x04, 0x03, 0x05, 0x0f, 0x23};
  PARTS_W *pP;
  PARTS_W *pS;

  if (pEm->Type & 0x100) {
    pEm->Type &= ~0x100;
    pP = &pEm->pSin_parts_ptr[1];
    pS = &pEm->pSin_parts_ptr[16];
    pP->pTmd = pS->pTmd;
    pP->pTmd2 = pS->pTmd2;
    pP->pPacket = pS->pPacket;
    pP->pPacket2 = pS->pPacket2;
    pS->Be_flg = 0;
    pP = &pEm->pSin_parts_ptr[2];
    pP->Be_flg = 0;
    pP = &pEm->pSin_parts_ptr[3];
    pP->Be_flg = 0;
    pP = &pEm->pSin_parts_ptr[4];
    pP->Be_flg = 0;
    pP = &pEm->pSin_parts_ptr[5];
    pP->Be_flg = 0;
    pP = &pEm->pSin_parts_ptr[6];
    pP->Be_flg = 0;
    pP = &pEm->pSin_parts_ptr[7];
    pP->Be_flg = 0;
    pP = &pEm->pSin_parts_ptr[8];
    Tex_tbl_set_a(pEm, pP, 2, 0xc0fffa, Tbl0);
    Tex_tbl_set_b(pEm, pP, 2, 0xc0fffa, Tbl1);
    Tex_tbl_set_a(pEm, pP, 2, 0xad0034, Tbl2);
    Tex_tbl_set_b(pEm, pP, 2, 0xad0034, Tbl3);
    pP = pEm->pSin_parts_ptr;
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[9];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[10];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[12];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[13];
    Tex_tbl_set(pEm, pP, 2);
  }
}

void Spl_chenge05(ENEMY_WORK *pEm) {
  uchar Tbl0[26] = {0x19, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x10, 0x12, 0x13, 0x16, 0x21, 0x22, 0x23, 0x25, 0x28, 0x29, 0x2c, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39};
  uchar Tbl1[6] = {0x05, 0x12, 0x13, 0x14, 0x15, 0x2d};
  uchar Tbl2[4] = {0x03, 0x0d, 0x0e, 0x17};
  uchar Tbl3[5] = {0x04, 0x08, 0x19, 0x24, 0x32};
  uchar Tbl4[9] = {0x08, 0x11, 0x14, 0x1c, 0x27, 0x2a, 0x31, 0x32, 0x33};
  uchar Tbl5[14] = {0x0d, 0x05, 0x0c, 0x0d, 0x0e, 0x18, 0x28, 0x29, 0x2f, 0x30, 0x33, 0x34, 0x36, 0x37};
  PARTS_W *pP;

  if (pEm->Type & 0x100) {
    pEm->Type &= ~0x100;
    pP = &pEm->pSin_parts_ptr[9];
    Tex_tbl_set(pEm, pP, 2);
    pP = pEm->pSin_parts_ptr;
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[8];
    Tex_tbl_set_a(pEm, pP, 2, 0x850000, Tbl0);
    Tex_tbl_set_b(pEm, pP, 2, 0x850000, Tbl1);
    Tex_tbl_set_a(pEm, pP, 2, 0x50, Tbl2);
    Tex_tbl_set_b(pEm, pP, 2, 0x50, Tbl3);
    Tex_tbl_set_a(pEm, pP, 2, 0x380044, Tbl4);
    Tex_tbl_set_b(pEm, pP, 2, 0x380044, Tbl5);
    pP = &pEm->pSin_parts_ptr[12];
    Tex_tbl_set(pEm, pP, 2);
  }
}

void Spl_chenge06(ENEMY_WORK *pEm) {
  uchar Tbl0[32] = {0x1f, 0x00, 0x04, 0x08, 0x09, 0x0d, 0x0f, 0x10, 0x15, 0x17, 0x19, 0x1a, 0x1b, 0x24, 0x28, 0x2d, 0x2e, 0x2f, 0x30, 0x33, 0x34, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43};
  uchar Tbl1[14] = {0x0d, 0x00, 0x02, 0x05, 0x0a, 0x0b, 0x0c, 0x0d, 0x11, 0x1e, 0x1f, 0x20, 0x21, 0x22};
  uchar Tbl2[12] = {0x0b, 0x06, 0x08, 0x0b, 0x32, 0x3e, 0x3f, 0x40, 0x41, 0x44, 0x45, 0x46};
  uchar Tbl3[5] = {0x04, 0x1f, 0x20, 0x22, 0x25};
  uchar Tbl4[10] = {0x09, 0x02, 0x03, 0x08, 0x09, 0x0c, 0x12, 0x13, 0x14, 0x1c};
  PARTS_W *pP;

  if (pEm->Type & 0x100) {
    pEm->Type &= ~0x100;
    pP = &pEm->pSin_parts_ptr[12];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[9];
    Tex_tbl_set(pEm, pP, 2);
    pP = pEm->pSin_parts_ptr;
#ifndef CLAIRE
    Tex_tbl_set(pEm, pP, 2);
    Tex_tbl_set(pEm, pP, 2);
#endif
    pP = &pEm->pSin_parts_ptr[8];
    Tex_tbl_set_a(pEm, pP, 2, 0xac0046, Tbl2);
    Tex_tbl_set_b(pEm, pP, 2, 0xac0046, Tbl3);
    Tex_tbl_set_b(pEm, pP, 2, 0xffda0004, Tbl4);
  }
}

void Spl_chenge07(ENEMY_WORK *pEm) {
  uchar Tbl0[67] = {0x42, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x3a, 0x3b, 0x3c, 0x3d, 0x3e, 0x3f, 0x40, 0x41, 0x42, 0x43, 0x44};
  uchar Tbl1[36] = {0x23, 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f, 0x10, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23};
  uchar Tbl2[32] = {0x1f, 0x06, 0x0d, 0x0e, 0x10, 0x11, 0x12, 0x20, 0x21, 0x22, 0x23, 0x28, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x3e, 0x3f, 0x44, 0x45, 0x46, 0x47, 0x4a, 0x4b, 0x4c, 0x4d, 0x4e, 0x4f};
  uchar Tbl3[9] = {0x08, 0x0a, 0x0e, 0x0f, 0x10, 0x22, 0x23, 0x24, 0x25};
  uchar Tbl4[12] = {0x0b, 0x0a, 0x0c, 0x1c, 0x1e, 0x29, 0x2a, 0x2b, 0x31, 0x32, 0x35, 0x36};
  uchar Tbl5[7] = {0x06, 0x08, 0x13, 0x14, 0x18, 0x1b, 0x1c};
  uchar Tbl6[6] = {0x05, 0x00, 0x01, 0x02, 0x03, 0x04};
  uchar Tbl7[6] = {0x05, 0x00, 0x04, 0x06, 0x08, 0x09};
  PARTS_W *pP;

  if (pEm->Type & 0x100) {
    pEm->Type &= ~0x100;
    pP = &pEm->pSin_parts_ptr[12];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[9];
    Tex_tbl_set(pEm, pP, 2);
    pP = pEm->pSin_parts_ptr;
    Tex_tbl_set(pEm, pP, 2);
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[1];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[2];
    Tex_tbl_set_a(pEm, pP, 2, 0, Tbl6);
    Tex_tbl_set_b(pEm, pP, 2, 0, Tbl7);
    pP = &pEm->pSin_parts_ptr[5];
    Tex_tbl_set_a(pEm, pP, 2, 0, Tbl6);
    Tex_tbl_set_b(pEm, pP, 2, 0, Tbl7);
    pP = &pEm->pSin_parts_ptr[10];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[13];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[8];
    Tex_tbl_set_a(pEm, pP, 2, 0xac0046, Tbl2);
    Tex_tbl_set_b(pEm, pP, 2, 0xac0046, Tbl3);
    pP = pEm->pSin_parts_ptr;
    Tex_tbl_set_a(pEm, pP, 2, 0, Tbl4);
    Tex_tbl_set_b(pEm, pP, 2, 0, Tbl5);
  }
}

void Spl_chenge08(ENEMY_WORK *pEm) {
  uchar Tbl0[33] = {0x20, 0x01, 0x08, 0x09, 0x0a, 0x0c, 0x0d, 0x15, 0x16, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21, 0x22, 0x23, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x43};
  uchar Tbl1[12] = {0x0b, 0x08, 0x0a, 0x0e, 0x10, 0x11, 0x12, 0x13, 0x15, 0x16, 0x1e, 0x25};
  uchar Tbl2[14] = {0x0d, 0x06, 0x0b, 0x0e, 0x0f, 0x10, 0x17, 0x18, 0x24, 0x36, 0x37, 0x3d, 0x3e, 0x42};
  uchar Tbl3[5] = {0x04, 0x03, 0x05, 0x0f, 0x23};
  PARTS_W *pP;

  {
    pP = pEm->pSin_parts_ptr;
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[8];
    Tex_tbl_set_a(pEm, pP, 2, 0xc0fffa, Tbl0);
    Tex_tbl_set_b(pEm, pP, 2, 0xc0fffa, Tbl1);
    Tex_tbl_set_a(pEm, pP, 2, 0x2f0000, Tbl2);
    Tex_tbl_set_b(pEm, pP, 2, 0x2f0000, Tbl3);
    pP = &pEm->pSin_parts_ptr[9];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[10];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[12];
    Tex_tbl_set(pEm, pP, 2);
    pP = &pEm->pSin_parts_ptr[13];
    Tex_tbl_set(pEm, pP, 2);
  }
}

void Spl_chenge09(ENEMY_WORK *pEm) {
  uchar Tbl0[19] = {0x12, 0x01, 0x02, 0x03, 0x06, 0x08, 0x09, 0x0f, 0x10, 0x14, 0x16, 0x17, 0x18, 0x1a, 0x31, 0x42, 0x4f, 0x51, 0x54};
  uchar Tbl1[7] = {0x06, 0x09, 0x0e, 0x12, 0x1a, 0x45, 0x4b};
  uchar Tbl2[25] = {0x18, 0x00, 0x04, 0x06, 0x07, 0x09, 0x0a, 0x0e, 0x0f, 0x10, 0x11, 0x16, 0x17, 0x20, 0x21, 0x22, 0x23, 0x26, 0x27, 0x28, 0x2c, 0x30, 0x35, 0x3a, 0x3c};
  uchar Tbl3[10] = {0x09, 0x04, 0x05, 0x08, 0x09, 0x0a, 0x0e, 0x17, 0x2a, 0x2b};
  PARTS_W *pP;

  if (pEm->Type & 0x100) {
    pEm->Type &= ~0x100;
    pP = pEm->pSin_parts_ptr;
    Tex_tbl_set_a(pEm, pP, 2, 0, Tbl0);
    Tex_tbl_set_b(pEm, pP, 2, 0, Tbl1);
    pP = &pEm->pSin_parts_ptr[8];
    Tex_tbl_set_a(pEm, pP, 2, 0x34004e, Tbl2);
    Tex_tbl_set_b(pEm, pP, 2, 0x34004e, Tbl3);
  }
}

void Spl_chenge10(ENEMY_WORK *pEm) {
  uchar Tbl0[34] = {0x21, 0x01, 0x02, 0x03, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0d, 0x0f, 0x10, 0x12, 0x14, 0x15, 0x16, 0x17, 0x18, 0x1a, 0x21, 0x22, 0x2d, 0x2e, 0x2f, 0x31, 0x42, 0x43, 0x4f, 0x51, 0x61, 0x62, 0x6e, 0x70};
  uchar Tbl1[17] = {0x10, 0x07, 0x08, 0x09, 0x0a, 0x0e, 0x10, 0x12, 0x13, 0x18, 0x1a, 0x1e, 0x1f, 0x23, 0x45, 0x48, 0x4b};
  uchar Tbl2[25] = {0x18, 0x00, 0x04, 0x06, 0x07, 0x09, 0x0a, 0x0e, 0x0f, 0x10, 0x11, 0x16, 0x17, 0x20, 0x21, 0x22, 0x23, 0x26, 0x27, 0x28, 0x2c, 0x30, 0x35, 0x3a, 0x3c};
  uchar Tbl3[10] = {0x09, 0x04, 0x05, 0x08, 0x09, 0x0a, 0x0e, 0x17, 0x2a, 0x2b};
  PARTS_W *pP;

  if (pEm->Type & 0x200) {
    pEm->Type &= ~0x200;
    pP = pEm->pSin_parts_ptr;
    Tex_tbl_set_a(pEm, pP, 2, 0x800000, Tbl0);
    Tex_tbl_set_b(pEm, pP, 2, 0x800000, Tbl1);
    pP = &pEm->pSin_parts_ptr[8];
    Tex_tbl_set_a(pEm, pP, 2, 0x34004e, Tbl2);
    Tex_tbl_set_b(pEm, pP, 2, 0x34004e, Tbl3);
  }
}
