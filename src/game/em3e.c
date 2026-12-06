#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "joint.h"

/* Em3e: scenery object animated by the scenario (enemy type 0x3E). */

#define EM3E_RT_WAIT 2

#define EM3E_MV_PAIR 10
#define EM3E_MV_PAIR_BACK 11
#define EM3E_MV_PAIR_FIRST 12
#define EM3E_MV_PLAY 13

#define EM3E_MOT_SLIDE_TO_2 0
#define EM3E_MOT_SLIDE_TO_3 1

void Em3e_init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3e_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3e_wait(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Em3e_sce(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

extern void (*Em3e_routine_0[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

void Em13e(ENEMY_WORK *pEm) {
  if (!(G.Stop_flg & STOP_ENEMY)) {
    Em3e_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  }
}

void Em3e_init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SET_ROUTINE(pEm, EM3E_RT_WAIT, 0, 0, 0);
  SET_MOTION(pEm, EM3E_MOT_SLIDE_TO_2, 0, 0, 0);
  (uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0);
  pEm->Neck_no = 0;
  pEm->nOba = 0;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0, 0, (VECTOR *)&pEm->Pos_x);
  pEm->pKage_work->Use = 0;
  pEm->Be_flg |= (BE_NO_SCA | BE_NO_OBA);
  pEm->Type |= TYPE_SCE;
  EM_FREE(pEm)[0] = 0;
  EM_FREE(pEm)[1] = 0;
  EM_FREE(pEm)[2] = 0;
  EM_FREE(pEm)[3] = 0;
  EM_FREE(pEm)[4] = 0;
  EM_FREE(pEm)[5] = 0;
  EM_FREE(pEm)[6] = 0;
  EM_FREE(pEm)[7] = 0;
  EM_FREE(pEm)[8] = 0;
  EM_FREE(pEm)[9] = 0;
}

void Em3e_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_1) {
  case EM3E_MV_PAIR:
    EM_FREE(pEm)[0] = 0;
    EM_FREE(pEm)[1] = 1;
    SET_MOTION(pEm, EM3E_MOT_SLIDE_TO_2, 0, 7, 0);
    pEm->Routine_1 = EM3E_MV_PAIR_FIRST;
    goto Start;
  case EM3E_MV_PAIR_BACK:
    EM_FREE(pEm)[0] = 1;
    EM_FREE(pEm)[1] = 0;
    SET_MOTION(pEm, EM3E_MOT_SLIDE_TO_3, 0, 7, 0);
    pEm->Routine_1 = EM3E_MV_PAIR_FIRST;
  case EM3E_MV_PAIR_FIRST:
  Start:
    if (!Joint_move(pEm, Kan, Seq, EM_FREE(pEm)[0] << 16 | 0x200)) {
      break;
    }
    *(ulong *)&pEm->Move_no = Swap32(EM_FREE(pEm)[1] + 0x70000);
    pEm->Routine_1 = EM3E_MV_PLAY;
  case EM3E_MV_PLAY:
  Play:
    if (Joint_move(pEm, Kan, Seq, EM_FREE(pEm)[0] << 16 | 0x200)) {
      pEm->Routine_0 = EM3E_RT_WAIT;
    }
    break;
  default:
    EM_FREE(pEm)[0] = pEm->Routine_1 % 2;
    *(ulong *)&pEm->Move_no = Swap32(pEm->Routine_1 / 2 + 0x70000);
    pEm->Routine_1 = EM3E_MV_PLAY;
    goto Play;
  }
}

void Em3e_wait(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void Em3e_sce(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

void (*Em3e_routine_0[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em3e_init, Em3e_move, Em3e_wait, Em3e_sce,
};
