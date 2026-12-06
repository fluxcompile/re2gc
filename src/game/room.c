#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_sub.h"
#include "esp.h"
#include "main.h"
#include "msl_func.h"
#include "player.h"
#include "sca.h"
#include "sce.h"
#include "sound.h"
#include "spr.h"
#include "status.h"
#include "sub.h"
#include "system.h"

/* Enemies removed when a room is entered with enough enemies:
   room id ((stage + 1) << 8 | room), minimum enemy count, then up to six enemy slots. */
short Room_em_tbl[2][8] = {
  {0x100, 4, 2, 3},
  {0x101, 4, 3},
};

typedef struct POS3 {
  short v[3];
} POS3;

void Em_init_move(void);

char Room_stage_char[] = "123456789abcdefg";
char Room_src_name[] = "room.c";
char Room_rdt_name[] = "Pl0/Rdu/room1000.adt";

uchar Rdt_read_flg;
static uchar Rdt_name[0x20];
long Set_room_st;
char Sce_load_st;

static void Rdt_read(void) {
  GLOBAL *pG;

  pG = &G;
  Psp_data_load();
  Rdt_read_flg = 1;
  if (!Adt_load((char *)Rdt_name, pG->pRoom, LOAD_MODE)) {
    Load_error(Room_src_name, 162);
  }
}

static void Set_room_state(long State) {
  Set_room_st = State;
}

void Set_room(void) {
  GLOBAL *pG;
  ENEMY_WORK **ppEm;
  static ENEMY_WORK *pPl;
  static ulong Ctr;
  static ulong Old_id;
  static long Rdt_size;

  pG = &G;
loop:
  switch (pCtcb->Room_rtn) {
  case 0:
    strcpy((char *)Rdt_name, Room_rdt_name);
    pPl = (ENEMY_WORK *)&pG->Player_Be_flg;
#ifdef CLAIRE
    Rdt_name[2]++; /* Pl1 */
#endif
    Rdt_name[12] = Room_stage_char[pG->Stage_no + pG->Stage_ofs];
    Rdt_name[13] += pG->Room_no / 16;
    Rdt_name[14] = pG->Room_no % 16 < 10 ? pG->Room_no % 16 + '0' : pG->Room_no % 16 + 'a' - 10;
#ifdef CLAIRE
    Rdt_name[15]++;
#endif
    Tbl_set_init_flg = 1;
    pG->Status_flg &= 0xfff04000;
    pG->Scrl_y = 0;
    pG->Rbj_set_flg = 0;
    pPl->pOn_om = 0;
    *(ushort *)&pPl->Status_flg &= ~0x600;
    pG->pFree_work = pG->pFree_work_head;
    pG->pRoom = (ROOM *)pG->pFree_work;
    pG->ppEnemy_end = &pG->pEnemy[2];
    pG->Enemy_num = 0;
    ppEm = &pG->pEnemy[1];
    Ctr = 33;
    do {
      *ppEm++ = &pG->Em_default;
    } while (--Ctr != 0);
    pG->Em_bin_info[0].Use = 0;
    pG->Em_bin_info[1].Use = 0;
    pG->pObj_work_end = pG->Ob_model;
    for (Ctr = 0; Ctr < 32; Ctr++) {
      pG->Ob_model->Be_flg = 0; /* only clears entry 0 */
    }
    if (pPl->Id == pG->Change_player) {
      pCtcb->Room_rtn = 2;
      goto loop;
    }
    if (pG->Change_player < 12) {
      if (pG->Change_player & 1) {
        if (Flg_ck(pG->Zapping_flg, 6)) {
          pG->Change_player = 9;
        }
      } else {
        if (Flg_ck(pG->Zapping_flg, 5)) {
          pG->Change_player = 8;
        }
        if (Flg_ck(pG->Zapping_flg, 15)) {
          pG->Change_player = 10;
        }
      }
    }
    Old_id = pPl->Id;
    pPl->Id = pG->Change_player;
    St_chenge_pl(pG->Change_player);
    Player_set(pPl);
    *(ulong *)&pPl->Routine_0 = 0;
    if (pG->Change_player == 14 || pG->Change_player == 15) {
      pG->Pl_life = pG->Player_Life;
      pG->Pl_poison_down = pG->Player_Poison_down;
      pG->Pl_poison_timer = pG->Player_Poison_timer;
      pG->Player_Life = pG->Player_Max_life;
      pG->Player_Poison_down = 0;
      pG->Player_Poison_timer = 0;
    } else if (Old_id >= 12) {
      pG->Player_Life = pG->Pl_life;
      pG->Player_Poison_down = pG->Pl_poison_down;
      pG->Player_Poison_timer = pG->Pl_poison_timer;
    }
    St.Pl_chenge_flg = 1;
  case 2:
    Game.Set_room_wait = 0;
    pCtcb->Room_rtn = 3;
    Task_sleep(1);
    break;
  case 3:
    if (pG->Stage_no == pG->Last_stage_no) {
      pCtcb->Room_rtn = 5;
      goto loop;
    }
    pG->Last_stage_no = pG->Stage_no;
    pCtcb->Room_rtn = 5;
    Task_sleep(1);
    break;
  case 5:
    if (G.System_flg & SYS_NEW_GAME) {
      *(ushort *)&G.Ctpage = Swap16(0xd05);
    } else {
      *(ushort *)&G.Ctpage = Swap16(0xd05);
    }
    Rdt_read();
    Rdt_reloc(pG->pRoom);
    pG->pFree_work += Rdt_size;
    Cut_change(pG->Cut_no);
    Esp_init_R();
    Spr_tex_free(0x30);
    Sce_model_init();
    if (pG->pRoom->pVb0) {
      pG->pFree_work = pG->pRoom->pVb0;
    }
    pG->pEm = (ENEMY_WORK *)&pG->Player_Be_flg;
    *(ulong *)&((ENEMY_WORK *)&pG->Player_Be_flg)->Routine_0 = 0;
    Player_move((ENEMY_WORK *)&pG->Player_Be_flg);
    if (G.Stage_no == 2 && G.Room_no == 0) {
      Set_room_st = 2;
      pCtcb->Room_rtn = 15;
  case 15:
      if (G.System_flg & SYS_DOOR) {
        Task_sleep(1);
        break;
      }
    }
    Snd_req_queue_start();
    pCtcb->Room_rtn = 14;
    Room_init_flg = 1;
    Sce_load_st = 0;
    Sce_scheduler_set();
    Rbj_set();
    Psp_init0();
    pCtcb->Room_rtn = 8;
  case 8:
    func_1BC48();
    if (pCtcb->Stop) {
      break;
    }
    Em_init_move();
    Psp_init1();
    Set_room_state(2);
    pCtcb->Room_rtn = 10;
    Snd_work.sub_no = -1;
    Snd_work.sub_num = 0;
  case 10:
    Snd_bgm_set();
    if (pCtcb->Stop) {
      (void)0;
      break;
    }
    pCtcb->Room_rtn = 20;
  case 20:
    if (!Snd_load_ck(0)) {
      Task_sleep(1);
      break;
    }
    pCtcb->Room_rtn = 21;
    Snd_load(6, Snd_work.sub_no, 0, 0);
  case 21:
    if (!Snd_load_ck(0)) {
      Task_sleep(1);
      break;
    }
    pCtcb->Room_rtn = 1;
    Snd_data_free(2);
    Snd_sys_core_set_pl(pG->Change_player);
  case 1:
    pCtcb->Room_rtn = 6;
    Snd_sys_room_set();
  case 6:
    Room_init_flg = 0;
    pCtcb->Room_rtn = 7;
    Snd_sys_enem_set();
    Task_sleep(10);
    break;
  case 7:
    pCtcb->Room_rtn = 9;
    Snd_bgm_play_ck();
  case 9:
    if (Game.Set_room_wait) {
      Task_sleep(1);
      break;
    }
    St_room_set();
    func_B6510();
    pCtcb->Room_rtn = 0;
  }
}

void Rdt_reloc(ROOM *pRdt) {
  long i;
  long j;
  long k;
  ulong *p;
  SCA_HEAD *pHed;
  SCA_DATA *pSca;
  SCA_DATA *pSca_end;
  LIGHT_CUT_DATA *pL;
  VCUT *pV;
  ushort *pF;
  long Id;
  long Id2;
  float f0;
  float f1;
  float f2;
  float f3;
  float f4;
  float f5;

  for (i = 0; i < 32; i++) {
    G.Ob_model[i].Free0 = 0;
  }
  p = (ulong *)&pRdt->pEdt0;
  do {
    if (*p) {
      *p = (ulong)pRdt + Swap32(*p);
    }
    p++;
  } while (p < (ulong *)((ulong)pRdt + 0x64));
  DEBUG_PRINT("room %x scdx %x scd %x", pRdt, (ulong)pRdt + ((ulong)pRdt->pScdx - (ulong)pRdt),
              (ulong)pRdt + ((ulong)pRdt->pScd - (ulong)pRdt));
  pV = pRdt->pVcut;
  for (i = 0; i < pRdt->nCut; i++) {
    pRdt->pRcut[i].pSp = (ulong *)((ulong)pRdt + Swap32((ulong)pRdt->pRcut[i].pSp));
    pRdt->pRcut[i].end_flg = Swap16(pRdt->pRcut[i].end_flg);
    pRdt->pRcut[i].ViewR = Swap16(pRdt->pRcut[i].ViewR);
    for (j = 0; j < 3; j++) {
      pRdt->pRcut[i].View_p[j] = Get_le32(&pRdt->pRcut[i].View_p[j]);
    }
    for (j = 0; j < 3; j++) {
      pRdt->pRcut[i].View_r[j] = Get_le32(&pRdt->pRcut[i].View_r[j]);
    }
  }
  pHed = (SCA_HEAD *)pRdt->pSca;
  pHed->Cx = Get_le16(&pHed->Cx);
  pHed->Cz = Get_le16(&pHed->Cz);
  pHed->Num = Swap32(pHed->Num);
  pHed->Ceiling = Get_le32(&pHed->Ceiling);
  pSca = pRdt->pSca;
  pSca_end = pSca + pHed->Num;
  while (++pSca != pSca_end) {
    pSca->X = Get_le16(&pSca->X);
    pSca->Z = Get_le16(&pSca->Z);
    pSca->W = Swap16(pSca->W);
    pSca->D = Swap16(pSca->D);
    pSca->Id = Swap16(pSca->Id);
    pSca->Type = Swap16(pSca->Type);
    pSca->Floor = Swap32(pSca->Floor);
  }
  i = 0;
  pL = pRdt->pLight;
  while (*(ulong *)pL != 0xffffffff) {
    for (j = 0; j < 3; j++) {
      for (k = 0; k < 3; k++) {
        Id = Room_id_get(0);
        pL->Pos[j][k] = Get_le16(&pL->Pos[j][k]);
        switch (Id) {
        case 0x113:
          if (i == 5 && j == 0) {
            POS3 Pos = {-24000, -4000, -1670};

            pL->Pos[j][k] = Pos.v[k];
          }
          break;
        case 0x109:
          if (i == 6 && pL->Mode[j] == 0) {
            f1 = pL->Col[j][k];
            pL->Col[j][k] = 0.75f * f1;
          }
          break;
        case 0x20e:
          if (i == 2 && pL->Mode[j] == 0) {
            f2 = pL->Col[j][k];
            pL->Col[j][k] = 0.5f * f2;
          }
          break;
        case 0x300:
          if (i == 9 && pL->Mode[j] == 0) {
            f3 = pL->Col[j][k];
            pL->Col[j][k] = 0.25f * f3;
          }
          break;
        case 0x308:
          if (i == 5 && pL->Mode[j] == 0) {
            f4 = pL->Col[j][k];
            pL->Col[j][k] = 0.75f * f4;
          }
          break;
        case 0x400:
          f0 = pL->Col[j][k];
          f0 *= 1.5f;
          if (f0 > 255.0f) {
            f0 = 255.0f;
          }
          pL->Col[j][k] = f0;
          break;
        case 0x509:
          if (pL->Mode[j] == 0) {
            f5 = pL->Col[j][k];
            pL->Col[j][k] = 0.5f * f5;
          }
          break;
        }
      }
    }
    for (j = 0; j < 3; j++) {
      pL->L[j] = Swap16(pL->L[j]);
    }
    pL++;
    i++;
    if (i >= pRdt->nCut) {
      break;
    }
  }
  for (i = 0; i < pRdt->nOmodel; i++) {
    Id2 = Room_id_get(0);
    pRdt->pOmodel[i].pModel = (void *)Swap32((ulong)pRdt->pOmodel[i].pModel);
    pRdt->pOmodel[i].pTmd = Swap32(pRdt->pOmodel[i].pTmd);
    *(ulong *)&pRdt->pOmodel[i].pModel += (ulong)pRdt;
    pRdt->pOmodel[i].pTmd += (ulong)pRdt;
  }
  while (pV->Be_flg != 0xff) {
    for (i = 0; i < 4; i++) {
      for (j = 0; j < 2; j++) {
        pV->Xz[i][j] = Get_le16(&pV->Xz[i][j]);
      }
    }
    pV++;
  }
  pF = pRdt->pFloor;
  if (pF) {
    j = Get_le16(pF);
    *pF = j;
    pF++;
    for (i = 0; i < j; i++) {
      if (pF < pRdt->pScdx) {
        pF[0] = Get_le16(&pF[0]);
      }
      if (&pF[1] < pRdt->pScdx) {
        pF[1] = Get_le16(&pF[1]);
      }
      if (&pF[2] < pRdt->pScdx) {
        pF[2] = Get_le16(&pF[2]);
      }
      if (&pF[3] < pRdt->pScdx) {
        pF[3] = Get_le16(&pF[3]);
      }
      if (&pF[4] < pRdt->pScdx) {
        pF[4] = Get_le16(&pF[4]);
      }
      if (&pF[5] < pRdt->pScdx) {
        pF[5] = Get_le16(&pF[5]);
      }
      pF += 6;
    }
  }
  pF = pRdt->pBlock;
  if (pF) {
    j = Get_le16(pF);
    *pF = j;
    pF++;
    *pF = Get_le16(pF);
    pF++;
    for (i = 0; i < j; i++) {
      if (pF < pRdt->pFloor) {
        pF[0] = Get_le16(&pF[0]);
      }
      if (&pF[1] < pRdt->pFloor) {
        pF[1] = Get_le16(&pF[1]);
      }
      if (&pF[2] < pRdt->pFloor) {
        pF[2] = Get_le16(&pF[2]);
      }
      if (&pF[3] < pRdt->pFloor) {
        pF[3] = Get_le16(&pF[3]);
      }
      if (&pF[4] < pRdt->pFloor) {
        pF[4] = Get_le16(&pF[4]);
      }
      if (&pF[5] < pRdt->pFloor) {
        pF[5] = Get_le16(&pF[5]);
      }
      pF += 6;
    }
  }
}

void Set_stage(void) {
  G.pFree_work_head = Free_work_buf + 0x1A000;
  Task_sleep(1);
}

void Replace_rdt(void) {
  ulong Ofs_tbl;
  long nRbj;
  long nRbj_old;
  ulong Now_head;
  ulong Move_ofs;
  ulong Move_size;
  long i;
  ulong Next;
  ulong Size;
  GLOBAL *pG;

  pG = &G;
  if (!pG->pRoom->pRbj) {
    return;
  }
  Now_head = Get_le32((void *)((ulong)pG->pRoom->pRbj + Get_le32(pG->pRoom->pRbj)));
  nRbj_old = Get_le32((void *)((ulong)pG->pRoom->pRbj + 4));
  nRbj = i = 0;
  for (; i < nRbj_old; i++) {
    Ofs_tbl = Get_le32((void *)((ulong)pG->pRoom->pRbj + i * 2 * 4 + Get_le32(pG->pRoom->pRbj)));
    if (!(pG->Rbj_set_flg & 0x80000000)) {
      if (Now_head != Ofs_tbl) {
        if (i != nRbj_old - 1) {
          Move_size = Get_le32((void *)((ulong)pG->pRoom->pRbj + (i + 1) * 2 * 4 + 4 + Get_le32(pG->pRoom->pRbj))) -
                      Get_le32((void *)((ulong)pG->pRoom->pRbj + i * 2 * 4 + Get_le32(pG->pRoom->pRbj)));
        } else {
          Move_size = Get_le32(pG->pRoom->pRbj) -
                      Get_le32((void *)((ulong)pG->pRoom->pRbj + i * 2 * 4 + Get_le32(pG->pRoom->pRbj)));
        }
        Move_ofs = Ofs_tbl - Now_head;
        Memcpy((void *)((ulong)pG->pRoom->pRbj + Now_head), (void *)((ulong)pG->pRoom->pRbj + Ofs_tbl), Move_size);
        *(ulong *)((ulong)pG->pRoom->pRbj + nRbj * 2 * 4 + Get_le32(pG->pRoom->pRbj)) =
            Swap32(Get_le32((void *)((ulong)pG->pRoom->pRbj + i * 2 * 4 + Get_le32(pG->pRoom->pRbj))) - Move_ofs);
        *(ulong *)((ulong)pG->pRoom->pRbj + nRbj * 2 * 4 + 4 + Get_le32(pG->pRoom->pRbj)) =
            Swap32(Get_le32((void *)((ulong)pG->pRoom->pRbj + i * 2 * 4 + 4 + Get_le32(pG->pRoom->pRbj))) - Move_ofs);
      }
      if (i != nRbj_old - 1) {
        Next = Get_le32((void *)((ulong)pG->pRoom->pRbj + (i + 1) * 2 * 4 + Get_le32(pG->pRoom->pRbj)));
        Now_head += Next - Ofs_tbl;
      } else {
        Now_head += Get_le32(pG->pRoom->pRbj) - Ofs_tbl;
      }
      nRbj++;
    }
    pG->Rbj_set_flg <<= 1;
  }
  Memcpy((void *)((ulong)pG->pRoom->pRbj + Now_head), (void *)((ulong)pG->pRoom->pRbj + Get_le32(pG->pRoom->pRbj)), nRbj * 2 * 4);
  pG->pRoom->pRbj[0] = Swap32(Now_head);
  Now_head += nRbj * 2 * 4;
  pG->pRoom->pRbj[1] = Swap32(nRbj);
  Size = pG->pRoom->pEdt0 - ((uchar *)pG->pRoom->pRbj + Now_head);
  Memcpy(pG->pRoom->pRbj + Now_head, pG->pRoom->pEdt0, pG->pRoom->pVb0 - pG->pRoom->pEdt0);
  pG->pRoom->pEdt0 -= Size;
  pG->pRoom->pVh0 -= Size;
  pG->pFree_work = pG->pRoom->pVb0 - Size;
  Snd_sys_pset();
}

void Em_init_move(void) {
  ENEMY_WORK *pEm;
  ENEMY_WORK **ppEm;
  ulong D0;
  ulong D1;
  ulong D2;
  long n;
  long i;
  long Id;
  ulong j;

  if (G.Stop_flg & STOP_ENEMY) {
    G.Stop_flg &= ~STOP_ENEMY;
    D2 = 1;
  } else {
    D2 = 0;
  }
  for (ppEm = &G.pEnemy[1]; ppEm != G.ppEnemy_end; ppEm++) {
    pEm = *ppEm;
    G.pEm = pEm;
    if (pEm->Be_flg & BE_ACTIVE) {
      D0 = pEm->Type & TYPE_NO_MOVE;
      pEm->Type &= ~TYPE_NO_MOVE;
      D1 = pEm->Timer0;
      G.Em_move_tbl[pEm->Id - 0x10](pEm);
      if (D1) {
        *(ulong *)&pEm->Routine_0 = Swap32(((D1 & 0xff00) - 0x100) | 4);
        pEm->Move_no = D1;
        pEm->Sce_flg = pEm->Timer1;
        G.Em_move_tbl[pEm->Id - 0x10](pEm);
      }
      pEm->Type |= D0;
    }
  }
  if (D_room_7E85 & 2) {
    n = 2;
    Id = ((G.Stage_no + 1) << 8) | G.Room_no;
    for (i = 0; i < n; i++) {
      if (Id == Room_em_tbl[i][0]) {
        break;
      }
    }
    if (i < n) {
      ppEm = &G.pEnemy[2];
      j = 2;
      do {
        if (G.Enemy_num <= Room_em_tbl[i][1]) {
          break;
        }
        if (&ppEm[Room_em_tbl[i][j]] < G.ppEnemy_end) {
          pEm = ppEm[Room_em_tbl[i][j]];
          if (pEm->Be_flg) {
            Kill_enemy_work(pEm);
            if (((uchar *)pEm->pKage_work)[0xe]) {
              ((uchar *)pEm->pKage_work)[0xe] |= 8;
            }
          }
        }
        j++;
        if (j >= 8) {
          break;
        }
      } while (Room_em_tbl[i][j] != 0);
    }
  }
  if (D2) {
    G.Stop_flg |= STOP_ENEMY;
  }
}
