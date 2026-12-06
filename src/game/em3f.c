#include "enemy.h"
#include "em_move.h"
#include "em_sub.h"
#include "joint.h"

/* Em3f: folding scenery object driven by the scenario (enemy type 0x3F). */

#define EM3F_RT_WAIT 2
#define EM3F_RT_END 3

#define EM3F_MOT_FOLD_IN 0

#define EM3F_CUE_FOLDED 1

void Em3f_init(ENEMY_WORK *pEm);
void Em3f_main(ENEMY_WORK *pEm);
void Em3f_wait(ENEMY_WORK *pEm);
void Em3f_end(ENEMY_WORK *pEm);

extern void (*Em3f_routine_0[4])(ENEMY_WORK *pEm);

void Em13f(ENEMY_WORK *pEm) {
  if (!(G.Stop_flg & STOP_ENEMY)) {
    Em3f_routine_0[pEm->Routine_0](pEm);
    if (pEm->Sce_free0 == EM3F_CUE_FOLDED) {
      SET_ROUTINE(pEm, EM3F_RT_END, 0, 0, 0);
      pEm->Sce_free0 = 0;
    }
  }
}

void Em3f_init(ENEMY_WORK *pEm) {
  SET_ROUTINE(pEm, EM3F_RT_WAIT, 0, 0, 0);
  SET_MOTION(pEm, EM3F_MOT_FOLD_IN, 0, 0, 0);
  (uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
  pEm->Neck_no = 0;
  pEm->nOba = 0;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0, 0, (VECTOR *)&pEm->Pos_x);
  pEm->pKage_work->Use = 0;
  pEm->Be_flg |= (BE_NO_SCA | BE_NO_OBA);
  pEm->Type |= TYPE_SCE;
}

void Em3f_main(ENEMY_WORK *pEm) {
  PARTS_W *pParts;

  switch (pEm->Routine_1) {
  case 0:
    SET_MOTION(pEm, EM3F_MOT_FOLD_IN, 0, 0, 0);
    pEm->Routine_1++;
  case 1:
    pParts = pEm->pSin_parts_ptr;
    if (pEm->Move_cnt <= 9) {
      pParts[1].Pos_y += 11;
    }
    if (pEm->Move_cnt >= 10 && pEm->Move_cnt <= 22) {
      pParts[1].Pos_y += 12;
    }
    if (pEm->Move_cnt >= 23 && pEm->Move_cnt <= 29) {
      pParts[1].Pos_y += 11;
    }
    if (pEm->Move_cnt >= 40 && pEm->Move_cnt <= 40) {
      pParts[2].Pos_y -= 12;
    }
    if (pEm->Move_cnt >= 41 && pEm->Move_cnt <= 47) {
      pParts[2].Pos_y -= 13;
    }
    if (pEm->Move_cnt >= 47 && pEm->Move_cnt <= 53) {
      pParts[4].Pos_y += 12;
      pParts[6].Pos_y += 12;
      pParts[8].Pos_y += 12;
      pParts[10].Pos_y += 12;
    }
    if (pEm->Move_cnt >= 54 && pEm->Move_cnt <= 59) {
      pParts[4].Pos_y += 11;
      pParts[6].Pos_y += 11;
      pParts[8].Pos_y += 11;
      pParts[10].Pos_y += 11;
    }
    if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0)) {
      SET_ROUTINE(pEm, EM3F_RT_WAIT, 0, 0, 0);
    }
    break;
  }
}

void Em3f_wait(ENEMY_WORK *pEm) {
}

void Em3f_end(ENEMY_WORK *pEm) {
  PARTS_W *pParts;

  switch (pEm->Routine_1) {
  case 0:
    SET_MOTION(pEm, EM3F_MOT_FOLD_IN, 59, 0, 0);
    pParts = pEm->pSin_parts_ptr;
    pParts[1].Pos_y = 94;
    pParts[2].Pos_y = -103;
    pParts[4].Pos_y = 112;
    pParts[6].Pos_y = 112;
    pParts[8].Pos_y = 112;
    pParts[10].Pos_y = 112;
    pEm->Routine_1++;
  case 1:
    if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0)) {
      SET_ROUTINE(pEm, EM3F_RT_WAIT, 0, 0, 0);
    }
    break;
  }
}

void (*Em3f_routine_0[4])(ENEMY_WORK *pEm) = {
  Em3f_init, Em3f_main, Em3f_wait, Em3f_end,
};

/* Tables and work used by other files. */
ulong D_spl_sp_19520[4] = {161, 323, 646, 161};
ulong D_spl_sp_19530[4] = {166, 333, 666, 166};

#pragma cplusplus on
extern "C" {
ulong *D_spl_sp_3F210;
SVECTOR Esp_tmp_sv;
VECTOR Esp_tmp_v;
MATRIX Esp_tmp_m;
}
#pragma cplusplus off
