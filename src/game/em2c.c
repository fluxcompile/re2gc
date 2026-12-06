#include "re2.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"

/* Em2c: the burning Tyrant (three fire effects on its parts, no collision). */

static void Em2c_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2c_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em2c_Esp_set(ENEMY_WORK *pEm);

void Em12c(ENEMY_WORK *pEm) {
  switch (pEm->Routine_0) {
    case 0:
      Em2c_Init(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
      break;
    case 1:
      Em2c_Move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
      break;
  }
}

static void Em2c_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  *(ulong *)&pEm->Routine_0 = Swap32(1);
  (uchar)Joint_move(pEm, Kan, Seq, 0x1000);
  pEm->Damage_cnt = DAMAGE_LOCK;
  pEm->Be_flg |= BE_NO_SHADOW | BE_NO_OMA | BE_NO_SCA | BE_NO_OBA;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0, 0, (VECTOR *)&pEm->Pos_x);
  Em2c_Esp_set(pEm);
}

static void Em2c_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_1) {
    case 0:
      if (!pEm->Sce_free0) {
        break;
      }
      pEm->Routine_1++;
      *(ulong *)&pEm->Move_no = Swap32(0);
    case 1:
      pEm->Routine_1 += (uchar)Joint_move(pEm, Kan, Seq, 0x1000);
      break;
    case 2:
      break;
  }
}

static void Em2c_Esp_set(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pParts;

  pParts = pEm->pSin_parts_ptr;
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = 0;
  Esp_call(ESP_BIT(ESP_FIRE, 0x1, 0x1600), 0, &pParts[0].Workm, &Sv);
  Sv.vx = 0;
  Sv.vy = 500;
  Sv.vz = 0;
  Sv.vx = 0;
  Sv.vy = 200;
  Sv.vz = 0;
  Esp_call(ESP_BIT(ESP_FIRE, 0x1, 0x1600), 0, &pParts[1].Workm, &Sv);
  Sv.vx = 0;
  Sv.vy = 0;
  Sv.vz = -100;
  Esp_call(ESP_BIT(ESP_FIRE, 0x1, 0x1200), 0, &pParts[2].Workm, &Sv);
}
