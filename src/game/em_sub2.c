#include "re2.h"
#include "byteorder.h"
#include "em_sub.h"
#include "joint.h"
#include "libgte.h"
#include "sca.h"
#include "sub.h"

ulong Approach(VECTOR *pPos, VECTOR *pDest, short Spd) {
  SVECTOR Add;
  ulong Pos_info;
  short Dir;

  Add.vx = Spd;
  Add.vy = Add.vz = 0;
  Pos_info = (pPos->vx - pDest->vx) & 0x80000000;
  Pos_info |= ((pPos->vz - pDest->vz) & 0x80000000) >> 1;
  Dir = Direction_ck(pPos->vx, pPos->vz, pDest->vx, pDest->vz);
  Rot_vector(Dir, &Add, &Add);
  pPos->vx += Add.vx;
  pPos->vz += Add.vz;
  Pos_info ^= (pPos->vx - pDest->vx) & 0x80000000;
  Pos_info ^= ((pPos->vz - pDest->vz) & 0x80000000) >> 1;
  if (Pos_info) {
    pPos->vx = pDest->vx;
    pPos->vz = pDest->vz;
    return 1;
  }
  return 0;
}

ulong Approach_one(long *pX, long Dx, short Spd) {
  ulong Pos_info;

  Pos_info = (*pX - Dx) & 0x80000000;
  if (Pos_info) {
    *pX += Spd;
  } else {
    *pX -= Spd;
  }
  Pos_info ^= (*pX - Dx) & 0x80000000;
  if (Pos_info) {
    *pX = Dx;
    return 1;
  }
  return 0;
}

ulong Mot_play(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg) {
  if (pEm->Move_no != No) {
    pEm->Move_no = No;
    pEm->Move_cnt = 0;
    pEm->Hokan_flg = Hokan;
  }
  if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr,
                 0x1000 / (Hokan + 1) | Flg << 0x10)) {
    return 1;
  }
  return 0;
}

ulong Mot_play2(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg) {
  if (pEm->Move_no != No) {
    pEm->Move_no = No;
    pEm->Move_cnt = 0;
    pEm->Hokan_flg = Hokan;
  }
  if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr,
                  0x1000 / (Hokan + 1) | Flg << 0x10)) {
    return 1;
  }
  return 0;
}

ulong Mot_play_init(ENEMY_WORK *pEm, ulong Routine_bak) {
  ulong *pR;

  pR = (ulong *)&pEm->Routine_0;
  if ((*pR & Swap32(0xffffff)) != (Routine_bak & Swap32(0xffffff))) {
    pEm->Move_no = 255;
  }
  return 0;
}

ulong Mot_play_sp(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg) {
  if (pEm->Move_no != No) {
    pEm->Move_no = No;
    pEm->Move_cnt = 0;
    pEm->Hokan_flg = Hokan;
  }
  Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
  if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x1000 / (Hokan + 1) | Flg << 0x10)) {
    return 1;
  }
  Add_speedXZ(pEm, 0);
  return 0;
}

ulong Mot_play2_sp(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg) {
  if (pEm->Move_no != No) {
    pEm->Move_no = No;
    pEm->Move_cnt = 0;
    pEm->Hokan_flg = Hokan;
  }
  Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
  if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x1000 / (Hokan + 1) | Flg << 0x10)) {
    return 1;
  }
  Add_speedXYZsuper(pEm, 0, 0);
  return 0;
}

ulong Mot_play2_spxz(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg) {
  if (pEm->Move_no != No) {
    pEm->Move_no = No;
    pEm->Move_cnt = 0;
    pEm->Hokan_flg = Hokan;
  }
  Spd_get(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
  if (Joint_move2(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x1000 / (Hokan + 1) | Flg << 0x10)) {
    return 1;
  }
  Add_speedXZ(pEm, 0);
  return 0;
}

void Em_init_super(ENEMY_WORK *pEm) {
  pEm->Super_vector.vx = 0;
  pEm->Super_vector.vy = 0;
  pEm->Super_vector.vz = 0;
  RotMatrix(&pEm->Super_vector, &pEm->Super_matrix);
}

ulong Branch(ulong N, ulong A, ulong B, ulong C) {
  if (N < A) {
    return 0;
  }
  if (N < B) {
    return 1;
  }
  if (N < C) {
    return 2;
  }
  return 3;
}

ulong Ck_em_id(ENEMY_WORK *pEm, ENEMY_WORK **ppWk, ulong Id, ulong Max) {
  ulong total;
  ENEMY_WORK *pWk;
  ENEMY_WORK **ppEm;

  total = 0;
  for (ppEm = G.pEnemy; ppEm != G.ppEnemy_end; ppEm++) {
    pWk = *ppEm;
    if (!(pWk->Be_flg & BE_ACTIVE) || pWk->Id != Id || pWk == pEm) {
      continue;
    }
    total++;
    if (ppWk && Max) {
      *ppWk++ = pWk;
      Max--;
    }
  }
  return total;
}

void Goto00_super(ENEMY_WORK *pEm, VECTOR *pVec, short Add_dir) {
  long Dir;
  long Rot;
  SVECTOR Svec = {0x7fff, 0, 0, 0};

  Rot_vector_super(pEm->Cdir_y, pEm->pSuper, &Svec, &Svec);
  switch (Get_axis2(pEm->pSuper)) {
    case 0:
      Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, pVec->vx, pVec->vz);
      Dir -= Direction_ck(0, 0, Svec.vx, Svec.vz);
      break;
    case 1:
      Dir = -Direction_ck(pEm->Pos_x, pEm->Pos_z, pVec->vx, pVec->vz);
      Dir += Direction_ck(0, 0, Svec.vx, Svec.vz);
      break;
    case 2:
      Dir = Direction_ck(pEm->Pos_z, pEm->Pos_y, pVec->vz, pVec->vy);
      Dir -= Direction_ck(0, 0, Svec.vz, Svec.vy);
      break;
    case 3:
      Dir = -Direction_ck(pEm->Pos_z, pEm->Pos_y, pVec->vz, pVec->vy);
      Dir += Direction_ck(0, 0, Svec.vz, Svec.vy);
      break;
    case 4:
      Dir = Direction_ck(pEm->Pos_y, pEm->Pos_x, pVec->vy, pVec->vx);
      Dir -= Direction_ck(0, 0, Svec.vy, Svec.vx);
      break;
    case 5:
      Dir = -Direction_ck(pEm->Pos_y, pEm->Pos_x, pVec->vy, pVec->vx);
      Dir += Direction_ck(0, 0, Svec.vy, Svec.vx);
      break;
  }
  Rot = (Dir + Add_dir) & 0xfff;
  if (Rot >= Add_dir + Add_dir) {
    if (Rot <= 0x800) {
      pEm->Cdir_y += Add_dir;
    } else {
      pEm->Cdir_y -= Add_dir;
    }
  }
}

void Goto01_super(ENEMY_WORK *pEm, long Dir, short Add_dir) {
  long Rot;
  SVECTOR Svec = {0x7fff, 0, 0, 0};

  Rot_vector_super(pEm->Cdir_y, pEm->pSuper, &Svec, &Svec);
  switch (Get_axis2(pEm->pSuper)) {
    case 0:
      Dir -= Direction_ck(0, 0, Svec.vx, Svec.vz);
      break;
    case 1:
      Dir = Direction_ck(0, 0, Svec.vx, Svec.vz) - Dir;
      break;
    case 2:
      Dir -= Direction_ck(0, 0, Svec.vz, Svec.vy);
      break;
    case 3:
      Dir = Direction_ck(0, 0, Svec.vz, Svec.vy) - Dir;
      break;
    case 4:
      Dir -= Direction_ck(0, 0, Svec.vy, Svec.vx);
      break;
    case 5:
      Dir = Direction_ck(0, 0, Svec.vy, Svec.vx) - Dir;
      break;
  }
  Rot = (Dir + Add_dir) & 0xfff;
  if (Rot >= Add_dir + Add_dir) {
    if (Rot <= 0x800) {
      pEm->Cdir_y += Add_dir;
    } else {
      pEm->Cdir_y -= Add_dir;
    }
  }
}
