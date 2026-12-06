#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"
#include "main.h"
#include "spl.h"
#include "status.h"
#include "sub.h"

/* Sub player special moves (Spl_Sp_Move and its per-character routines) and the game-start item setup. */

extern char D_main_7E8D;

void Spl_sp40_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_sp44_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

static void (*Spl_sp[24][8])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  {Spl_sp40_00, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0},
  {Spl_sp44_00, 0, 0, 0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0, 0, 0, 0},
  {Spl_sp44_00, 0, 0, 0, 0, 0, 0, 0},
};

static inline void Tex_tbl_set(ENEMY_WORK *pEm, PARTS_W *pP, long n) {
  Texture_Move(&pP->Attribute, pEm->Tpage + n, 0, pEm->Clut + 0x1e0 + n);
}

static inline void Tex_tbl_set_a(ENEMY_WORK *pEm, PARTS_W *pP, long n, long a, uchar *pTbl) {
  Texture_Move_GT3(&pP->Attribute, pEm->Tpage + n, a, pEm->Clut + 0x1e0 + n, (long)pTbl);
}

static inline void Tex_tbl_set_b(ENEMY_WORK *pEm, PARTS_W *pP, long n, long a, uchar *pTbl) {
  Texture_Move_GT4(&pP->Attribute, pEm->Tpage + n, a, pEm->Clut + 0x1e0 + n, (long)pTbl);
}

void Spl_Sp_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Spl_sp[pEm->Id - 0x40][pEm->Routine_1](pEm, Kan, Seq);
}

void Spl_sp40_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv0;
  uchar Tbl0[33] = {0x20, 0x01, 0x08, 0x09, 0x0a, 0x0c, 0x0d, 0x15, 0x16, 0x1a, 0x1b, 0x1c, 0x1d, 0x1e, 0x1f, 0x20, 0x21,
                    0x22, 0x23, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2a, 0x2b, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x43};
  uchar Tbl1[12] = {0x0b, 0x08, 0x0a, 0x0e, 0x10, 0x11, 0x12, 0x13, 0x15, 0x16, 0x1e, 0x25};
  uchar Tbl2[14] = {0x0d, 0x06, 0x0b, 0x0e, 0x0f, 0x10, 0x17, 0x18, 0x24, 0x36, 0x37, 0x3d, 0x3e, 0x42};
  uchar Tbl3[5] = {0x04, 0x03, 0x05, 0x0f, 0x23};
  PARTS_W *pP_ptr;

  Kan = (ulong)pEm->pRoom_kan_t_ptr;
  Seq = (ulong)pEm->pRoom_seq_t_ptr;
  switch (pEm->Routine_2) {
    case 0:
      D_spl_sp_3F210 = D_spl_sp_19530;
      *(ulong *)&pEm->Move_no = Swap32(0xf0000);
      pEm->Routine_2 = 1;
      pP_ptr = &pEm->pSin_parts_ptr[16];
      pP_ptr->Be_flg |= PARTS_ON;
      pP_ptr = pEm->pSin_parts_ptr;
      SA_HEAD_OF(pP_ptr)->Ent[1].Rate = 0x200;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[16];
      SA_HEAD_OF(pP_ptr)->Ent[1].Rate = 0x200;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = pEm->pSin_parts_ptr;
      Sv0.vx = 200;
      Sv0.vy = -400;
      Sv0.vz = -200;
      Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 6000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
      Sv0.vx = 150;
      Sv0.vy = -350;
      Sv0.vz = -200;
      Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 6000), pEm->Cdir_y + 0x800, &pP_ptr->Workm, &Sv0);
      pEm->Timer0 = 0;
      pEm->Timer2 = 5;
      pEm->Timer3 = 0;
      pP_ptr = &pEm->pSin_parts_ptr[9];
      pP_ptr->Be_flg |= PARTS_CULL;
      pP_ptr = &pEm->pSin_parts_ptr[10];
      pP_ptr->Be_flg |= PARTS_CULL;
      pP_ptr = &pEm->pSin_parts_ptr[11];
      pP_ptr->Be_flg |= PARTS_CULL;
    case 1:
      if (pEm->Move_cnt < 42) {
        if (!(pEm->Move_cnt & 3)) {
          pP_ptr = pEm->pSin_parts_ptr;
          Sv0.vx = 200;
          Sv0.vy = pEm->Timer0 * 30 - 400;
          Sv0.vz = pEm->Timer0 * 15 - 200;
          Esp_call(ESP_BIT(ESP_BLOOD, 0x1, 0xbb8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vx = 100;
          Sv0.vy = pEm->Timer0 * 25 - 350;
          Sv0.vz = pEm->Timer0 * 15 - 200;
          Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 5000), pEm->Cdir_y + 0x800, &pP_ptr->Workm, &Sv0);
          pEm->Timer0++;
        }
      }
      if (pEm->Move_cnt < 42) {
        if (pEm->Timer2 > 3) {
          pP_ptr = pEm->pSin_parts_ptr;
          SA_HEAD_OF(pP_ptr)->Ent[1].Rate += 200;
          Sa_parts_allmv(pEm, pP_ptr);
          pP_ptr = &pEm->pSin_parts_ptr[16];
          SA_HEAD_OF(pP_ptr)->Ent[1].Rate += 200;
          Sa_parts_allmv(pEm, pP_ptr);
        } else {
          pP_ptr = pEm->pSin_parts_ptr;
          SA_HEAD_OF(pP_ptr)->Ent[1].Rate -= 80;
          Sa_parts_allmv(pEm, pP_ptr);
          pP_ptr = &pEm->pSin_parts_ptr[16];
          SA_HEAD_OF(pP_ptr)->Ent[1].Rate -= 80;
          Sa_parts_allmv(pEm, pP_ptr);
        }
        if (!pEm->Timer2--) {
          pEm->Timer2 = 5;
        }
      }
      if (pEm->Move_cnt == 40) {
        pP_ptr = pEm->pSin_parts_ptr;
        Tex_tbl_set(pEm, pP_ptr, 2);
      }
      if (pEm->Move_cnt == 50) {
        pP_ptr = &pEm->pSin_parts_ptr[8];
        Tex_tbl_set_a(pEm, pP_ptr, 2, 0xc0fffa, Tbl0);
        Tex_tbl_set_b(pEm, pP_ptr, 2, 0xc0fffa, Tbl1);
        Tex_tbl_set_a(pEm, pP_ptr, 2, 0x2f0000, Tbl2);
        Tex_tbl_set_b(pEm, pP_ptr, 2, 0x2f0000, Tbl3);
        pP_ptr = &pEm->pSin_parts_ptr[9];
        Tex_tbl_set(pEm, pP_ptr, 2);
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Tex_tbl_set(pEm, pP_ptr, 2);
        pP_ptr = &pEm->pSin_parts_ptr[12];
        Tex_tbl_set(pEm, pP_ptr, 2);
        pP_ptr = &pEm->pSin_parts_ptr[13];
        Tex_tbl_set(pEm, pP_ptr, 2);
      }
      if (pEm->Move_cnt > 50 && !pEm->Timer3) {
        pP_ptr = pEm->pSin_parts_ptr;
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate += 200;
        if (SA_HEAD_OF(pP_ptr)->Ent[1].Rate > 0x1000) {
          SA_HEAD_OF(pP_ptr)->Ent[1].Rate = 0x1000;
          pEm->Timer3 = 1;
        }
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[16];
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate += 200;
        if (SA_HEAD_OF(pP_ptr)->Ent[1].Rate > 0x1000) {
          SA_HEAD_OF(pP_ptr)->Ent[1].Rate = 0x1000;
        }
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Move_cnt > 35 && pEm->Move_cnt < 55 && !(pEm->Move_cnt & 3)) {
        pP_ptr = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x2, 0x1770), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      if (pEm->Move_cnt == 70) {
        G.pEnemy[3]->Routine_2 = 5;
      }
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      pEm->Timer0 = 150;
      pEm->Routine_2 = 3;
    case 3:
      if (pEm->Timer0 == 130) {
        G.pEnemy[3]->Routine_2++;
      }
      if (pEm->Timer0 < 130 && pEm->Timer0 > 119) {
        pP_ptr = pEm->pSin_parts_ptr;
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate += 100;
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[16];
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate += 100;
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Timer0 < 119 && pEm->Timer0 > 113) {
        pP_ptr = pEm->pSin_parts_ptr;
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate -= 200;
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[16];
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate -= 200;
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Timer0 > 102 && pEm->Timer0 < 113) {
        pP_ptr = pEm->pSin_parts_ptr;
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate += 80;
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[16];
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate += 80;
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Timer0 < 102 && pEm->Timer0 > 96) {
        pP_ptr = pEm->pSin_parts_ptr;
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate -= 160;
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[16];
        SA_HEAD_OF(pP_ptr)->Ent[1].Rate -= 160;
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Timer0 < 140 && pEm->Timer0 > 115 && !(pEm->Timer0 & 7)) {
        pP_ptr = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x2, 0xfa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 4;
        G.pEnemy[3]->Routine_2++;
        D_spl_sp_3F210 = D_spl_sp_19520;
      }
      break;
    case 4:
      break;
  }
}

void Spl_sp44_00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv0;
  uchar Tbl0[26] = {0x19, 0x04, 0x05, 0x06, 0x07, 0x08, 0x09, 0x0a, 0x0b, 0x10, 0x12, 0x13, 0x16,
                    0x21, 0x22, 0x23, 0x25, 0x28, 0x29, 0x2c, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39};
  uchar Tbl1[6] = {0x05, 0x12, 0x13, 0x14, 0x15, 0x2d};
  uchar Tbl2[4] = {0x03, 0x0d, 0x0e, 0x17};
  uchar Tbl3[5] = {0x04, 0x08, 0x19, 0x24, 0x32};
  uchar Tbl4[9] = {0x08, 0x11, 0x14, 0x1c, 0x27, 0x2a, 0x31, 0x32, 0x33};
  uchar Tbl5[14] = {0x0d, 0x05, 0x0c, 0x0d, 0x0e, 0x18, 0x28, 0x29, 0x2f, 0x30, 0x33, 0x34, 0x36, 0x37};
  PARTS_W *pP_ptr;

  Kan = (ulong)pEm->pRoom_kan_t_ptr;
  Seq = (ulong)pEm->pRoom_seq_t_ptr;
  switch (pEm->Routine_2) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(0xf0000);
      pEm->Routine_2 = 1;
      pP_ptr = &pEm->pSin_parts_ptr[15];
      pP_ptr->Be_flg |= PARTS_ON;
      pP_ptr = pEm->pSin_parts_ptr;
      SA_HEAD_OF(pP_ptr)->Ent[0].Rate = 0x200;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[15];
      SA_HEAD_OF(pP_ptr)->Ent[0].Rate = 0x200;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = pEm->pSin_parts_ptr;
      Sv0.vx = 200;
      Sv0.vy = -400;
      Sv0.vz = -200;
      Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 6000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
      Sv0.vx = 150;
      Sv0.vy = -350;
      Sv0.vz = -200;
      Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 6000), pEm->Cdir_y + 0x800, &pP_ptr->Workm, &Sv0);
      pEm->Timer0 = 0;
      pEm->Timer2 = 5;
      pEm->Timer3 = 0;
    case 1:
      if (pEm->Move_cnt < 42) {
        if (!(pEm->Move_cnt & 3)) {
          pP_ptr = pEm->pSin_parts_ptr;
          Sv0.vx = 200;
          Sv0.vy = pEm->Timer0 * 30 - 400;
          Sv0.vz = pEm->Timer0 * 15 - 200;
          Esp_call(ESP_BIT(ESP_BLOOD, 0x1, 0xbb8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vx = 100;
          Sv0.vy = pEm->Timer0 * 25 - 350;
          Sv0.vz = pEm->Timer0 * 15 - 200;
          Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 5000), pEm->Cdir_y + 0x800, &pP_ptr->Workm, &Sv0);
          pEm->Timer0++;
        }
      }
      if (pEm->Move_cnt < 42) {
        if (pEm->Timer2 > 3) {
          pP_ptr = pEm->pSin_parts_ptr;
          SA_HEAD_OF(pP_ptr)->Ent[0].Rate += 200;
          Sa_parts_allmv(pEm, pP_ptr);
          pP_ptr = &pEm->pSin_parts_ptr[15];
          SA_HEAD_OF(pP_ptr)->Ent[0].Rate += 200;
          Sa_parts_allmv(pEm, pP_ptr);
        } else {
          pP_ptr = pEm->pSin_parts_ptr;
          SA_HEAD_OF(pP_ptr)->Ent[0].Rate -= 80;
          Sa_parts_allmv(pEm, pP_ptr);
          pP_ptr = &pEm->pSin_parts_ptr[15];
          SA_HEAD_OF(pP_ptr)->Ent[0].Rate -= 80;
          Sa_parts_allmv(pEm, pP_ptr);
        }
        if (!pEm->Timer2--) {
          pEm->Timer2 = 5;
        }
      }
      if (pEm->Move_cnt == 40) {
        pP_ptr = &pEm->pSin_parts_ptr[9];
        Tex_tbl_set(pEm, pP_ptr, 2);
        pP_ptr = pEm->pSin_parts_ptr;
        Tex_tbl_set(pEm, pP_ptr, 2);
      }
      if (pEm->Move_cnt == 50) {
        pP_ptr = &pEm->pSin_parts_ptr[8];
        Tex_tbl_set_a(pEm, pP_ptr, 2, 0x850000, Tbl0);
        Tex_tbl_set_b(pEm, pP_ptr, 2, 0x850000, Tbl1);
        Tex_tbl_set_a(pEm, pP_ptr, 2, 0x50, Tbl2);
        Tex_tbl_set_b(pEm, pP_ptr, 2, 0x50, Tbl3);
        Tex_tbl_set_a(pEm, pP_ptr, 2, 0x380044, Tbl4);
        Tex_tbl_set_b(pEm, pP_ptr, 2, 0x380044, Tbl5);
        pP_ptr = &pEm->pSin_parts_ptr[12];
        Tex_tbl_set(pEm, pP_ptr, 2);
      }
      if (pEm->Move_cnt > 50 && !pEm->Timer3) {
        pP_ptr = pEm->pSin_parts_ptr;
        SA_HEAD_OF(pP_ptr)->Ent[0].Rate += 200;
        if (SA_HEAD_OF(pP_ptr)->Ent[0].Rate > 0x1000) {
          SA_HEAD_OF(pP_ptr)->Ent[0].Rate = 0x1000;
          pEm->Timer3 = 1;
        }
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[15];
        SA_HEAD_OF(pP_ptr)->Ent[0].Rate += 200;
        if (SA_HEAD_OF(pP_ptr)->Ent[0].Rate > 0x1000) {
          SA_HEAD_OF(pP_ptr)->Ent[0].Rate = 0x1000;
        }
        Sa_parts_allmv(pEm, pP_ptr);
      }
      if (pEm->Move_cnt > 35 && pEm->Move_cnt < 55 && !(pEm->Move_cnt & 3)) {
        pP_ptr = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x2, 0x1770), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      if (pEm->Move_cnt == 70) {
        G.pEnemy[3]->Routine_2 = 5;
      }
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      break;
    case 2:
      pEm->Timer0 = 150;
      pEm->Routine_2 = 3;
    case 3:
      (void)0;
      break;
    case 4:
      (void)0;
      break;
  }
}

static uchar Init_item_tbl[88][3] = {
  {2, 18, 0}, {1, 1, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
  {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {47, 1, 0},
  {3, 13, 0}, {1, 1, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
  {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {48, 1, 0},
  {2, 18, 0}, {7, 5, 0}, {5, 8, 0}, {20, 150, 0}, {21, 15, 0}, {22, 8, 0},
  {43, 1, 0}, {43, 1, 0}, {0, 0, 0}, {0, 0, 0}, {82, 1, 0},
  {1, 1, 0}, {38, 1, 0}, {38, 1, 0}, {40, 1, 0}, {0, 0, 0}, {0, 0, 0},
  {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {82, 1, 0},
  {2, 18, 0}, {7, 5, 0}, {5, 8, 0}, {30, 255, 0}, {35, 1, 0}, {40, 1, 0},
  {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {47, 1, 0},
  {9, 6, 0}, {25, 6, 0}, {26, 6, 0}, {30, 255, 0}, {35, 1, 0}, {40, 1, 0},
  {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {48, 1, 0},
  {15, 100, 1}, {15, 100, 2}, {13, 6, 0}, {30, 255, 0}, {12, 18, 0}, {46, 1, 0},
  {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {87, 1, 0},
  {17, 5, 1}, {17, 5, 2}, {8, 7, 0}, {30, 255, 0}, {19, 15, 0}, {35, 1, 0},
  {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {47, 1, 0},
};

void Init_item_set(void) {
  STATUS *pSt;
  ITEM_WORK *i_work;
  ulong i;
  ulong ofs;

  pSt = &St;
  i_work = G.Item_work;
  i = 11;
  ofs = 0;
  D_status_13528 = 0;
  if (G.System_flg & SYS_EX) {
    switch (G.Ex_pl_no) {
      case 0:
        ofs = 44;
        break;
      case 1:
        ofs = 55;
        break;
      case 2:
        ofs = 66;
        break;
      case 3:
        ofs = 77;
        break;
    }
  } else {
    if (G.Status_flg & STAT_CLAIRE) {
      ofs = 11;
    } else {
      ofs = 0;
    }
    if (G.Player_Id == 12) {
      ofs = 22;
    }
    if (G.Player_Id == 13) {
      ofs = 33;
    }
  }
  do {
    i--;
    i_work[i].Id = Init_item_tbl[i + ofs][0];
    i_work[i].Num = Init_item_tbl[i + ofs][1];
    i_work[i].Size = Init_item_tbl[i + ofs][2];
  } while (i != 0);
  pSt->Equip_item_id = Init_item_tbl[ofs][0];
  pSt->Equip_item_no = 0;
  if (G.System_flg & SYS_EASY) {
  }
#ifdef CLAIRE
  if (!(G.System_flg & SYS_EX) && Start_wep_no >= 0 && Start_wep_no < 10 && D_main_7E8D != 0 && G.Player_Id == 1) {
#else
  if (!(G.System_flg & SYS_EX) && Start_wep_no >= 0 && Start_wep_no < 10 && D_main_7E8D != 0 && G.Player_Id == 0) {
#endif
    i_work[i].Num = 0xff;
    i_work[i].Size = 0;
    pSt->Equip_item_no = i;
    switch (Start_wep_no) {
#ifdef CLAIRE
      case 0:
        pSt->Equip_item_id = i_work[0].Id = 3;
        pSt->Equip_item_no = 0;
        break;
      case 1:
        pSt->Equip_item_id = i_work[i].Id = 9;
        break;
      case 2:
        pSt->Equip_item_id = i_work[i].Id = 10;
        break;
      case 3:
        pSt->Equip_item_id = i_work[i].Id = 11;
        break;
      case 4:
        pSt->Equip_item_id = i_work[i].Id = 12;
        break;
      case 5:
        pSt->Equip_item_id = i_work[i].Id = 13;
        break;
      case 6:
        i_work[0].Id = 14;
        i_work[0].Num = 0xff;
        i_work[0].Size = 1;
        i_work[1].Id = 14;
        i_work[1].Num = 0xff;
        i_work[1].Size = 2;
        pSt->Equip_item_id = 14;
        pSt->Equip_item_no = 0;
        break;
#else
      case 0:
        pSt->Equip_item_id = i_work[0].Id = 2;
        pSt->Equip_item_no = 0;
        break;
      case 1:
        pSt->Equip_item_id = i_work[0].Id = 4;
        pSt->Equip_item_no = 0;
        break;
      case 2:
        pSt->Equip_item_id = i_work[i].Id = 5;
        break;
      case 3:
        pSt->Equip_item_id = i_work[i].Id = 6;
        break;
      case 4:
        pSt->Equip_item_id = i_work[i].Id = 7;
        break;
      case 5:
        pSt->Equip_item_id = i_work[i].Id = 8;
        break;
      case 6:
        i_work[0].Id = 16;
        i_work[0].Num = 0xff;
        i_work[0].Size = 1;
        i_work[1].Id = 16;
        i_work[1].Num = 0xff;
        i_work[1].Size = 2;
        pSt->Equip_item_id = 16;
        pSt->Equip_item_no = 0;
        break;
#endif
      case 7:
        i_work[0].Id = 15;
        i_work[0].Num = 0xff;
        i_work[0].Size = 1;
        i_work[1].Id = 15;
        i_work[1].Num = 0xff;
        i_work[1].Size = 2;
        pSt->Equip_item_id = 15;
        pSt->Equip_item_no = 0;
        break;
      case 8:
        i_work[0].Id = 17;
        i_work[0].Num = 0xff;
        i_work[0].Size = 1;
        i_work[1].Id = 17;
        i_work[1].Num = 0xff;
        i_work[1].Size = 2;
        pSt->Equip_item_id = 17;
        pSt->Equip_item_no = 0;
        break;
      case 9:
        i_work[0].Id = 18;
        i_work[0].Num = 0xff;
        i_work[0].Size = 1;
        i_work[1].Id = 18;
        i_work[1].Num = 0xff;
        i_work[1].Size = 2;
        pSt->Equip_item_id = 18;
        pSt->Equip_item_no = 0;
        break;
    }
  }
  if (G.System_flg & SYS_EX) {
    if (G.Ex_pl_no >= 2) {
      pSt->Equip_item_id = Init_item_tbl[ofs + 2][0];
      pSt->Equip_item_no = 2;
    }
    switch (G.Ex_level) {
      case 0:
      case 1:
      default:
        i_work[3].Num = 5;
        break;
      case 2:
        i_work[3].Num = 3;
        break;
      case 3:
        i_work[3].Num = 1;
        break;
    }
  }
  if (G.System_flg & SYS_ARRANGE) {
    i_work[0].Id = 15;
    i_work[0].Num = 0xff;
    i_work[0].Size = 1;
    i_work[1].Id = 15;
    i_work[1].Num = 0xff;
    i_work[1].Size = 2;
    pSt->Equip_item_id = 15;
    pSt->Equip_item_no = 0;
  }
  i = 64;
  i_work = G.Item_boxwork;
  do {
    i--;
    i_work[i].Id = 0;
    i_work[i].Num = 0;
    i_work[i].Size = 0;
  } while (i != 0);
  G.Max_item_num = 8;
  G.Weapon_mugen = 0;
  Flg_on(&G.Weapon_mugen, 18);
  Flg_off(G.Common_flg, 126);
  i = 24;
  do {
    i--;
    G.File_tag_bk[i] = 0xff;
  } while (i != 0);
  if (G.System_flg & SYS_EX) {
    i_work[2].Id = 1;
    i_work[2].Num = 1;
    i_work[2].Size = 0;
  }
  if (G.Status_flg & STAT_ROOKIE) {
    if (!(G.System_flg & SYS_ENDING) && !(G.Status_flg & STAT_SCENARIO_B)) {
#ifdef CLAIRE
      File_data[24].Page_max = 1;
      G.File_tag_bk[0] = 24;
#else
      File_data[23].Page_max = 1;
      G.File_tag_bk[0] = 23;
#endif
    }
    i_work[1].Id = 35;
    i_work[1].Num = 1;
    i_work[1].Size = 0;
    i_work[2].Id = 35;
    i_work[2].Num = 1;
    i_work[2].Size = 0;
    i_work[3].Id = 35;
    i_work[3].Num = 1;
    i_work[3].Size = 0;
  }
  if (G.System_flg & SYS_EASY) {
    if (G.System_flg & SYS_ARRANGE) {
      G.Item_work[0].Id = 15;
      G.Item_work[0].Num = 0xff;
      G.Item_work[0].Size = 1;
      G.Item_work[1].Id = 15;
      G.Item_work[1].Num = 0xff;
      G.Item_work[1].Size = 2;
      pSt->Equip_item_id = 15;
      pSt->Equip_item_no = 0;
      G.Item_work[3].Id = 0;
      G.Item_work[3].Num = 0;
      G.Item_work[3].Size = 0;
      i_work[0].Id = 18;
      i_work[0].Num = 0xff;
      i_work[0].Size = 3;
      i_work[4].Id = 17;
      i_work[4].Num = 0xff;
      i_work[4].Size = 3;
      i_work[5].Id = 1;
      i_work[5].Num = 1;
      i_work[5].Size = 0;
      if (G.Status_flg & STAT_CLAIRE) {
        i_work[6].Id = 3;
        i_work[6].Num = 13;
        i_work[6].Size = 0;
      } else {
        i_work[6].Id = 2;
        i_work[6].Num = 18;
        i_work[6].Size = 0;
      }
      i_work[7].Id = 20;
      i_work[7].Num = 120;
      i_work[7].Size = 0;
    } else {
      G.Item_work[3].Id = 20;
      G.Item_work[3].Num = 120;
      G.Item_work[3].Size = 0;
    }
  }
  if (All_wep_flg != -1) {
    G.Item_work[3].Id = 0;
    G.Item_work[3].Num = 0;
    G.Item_work[3].Size = 0;
    i_work[0].Id = 18;
    i_work[0].Num = 0xff;
    i_work[0].Size = 3;
    if (!(G.System_flg & SYS_ARRANGE)) {
      i_work[4].Id = 17;
      i_work[4].Num = 2;
      i_work[4].Size = 3;
      i_work[5].Id = 15;
      i_work[5].Num = 100;
      i_work[5].Size = 3;
      i_work[13].Id = 1;
      i_work[13].Num = 1;
      i_work[13].Size = 0;
    }
    if (G.Status_flg & STAT_CLAIRE) {
      i_work[6].Id = 3;
      i_work[6].Num = 13;
      i_work[6].Size = 0;
      i_work[7].Id = 9;
      i_work[7].Num = 6;
      i_work[7].Size = 0;
      i_work[8].Id = 10;
      i_work[8].Num = 6;
      i_work[8].Size = 0;
      i_work[9].Id = 11;
      i_work[9].Num = 6;
      i_work[9].Size = 0;
      i_work[10].Id = 12;
      i_work[10].Num = 18;
      i_work[10].Size = 0;
      i_work[11].Id = 13;
      i_work[11].Num = 6;
      i_work[11].Size = 0;
      i_work[12].Id = 14;
      i_work[12].Num = 100;
      i_work[12].Size = 3;
    } else {
      i_work[6].Id = 2;
      i_work[6].Num = 18;
      i_work[6].Size = 0;
      i_work[7].Id = 4;
      i_work[7].Num = 18;
      i_work[7].Size = 0;
      i_work[8].Id = 5;
      i_work[8].Num = 8;
      i_work[8].Size = 0;
      i_work[9].Id = 6;
      i_work[9].Num = 8;
      i_work[9].Size = 0;
      i_work[10].Id = 7;
      i_work[10].Num = 5;
      i_work[10].Size = 0;
      i_work[11].Id = 8;
      i_work[11].Num = 7;
      i_work[11].Size = 0;
      i_work[12].Id = 16;
      i_work[12].Num = 100;
      i_work[12].Size = 3;
    }
    i_work[7].Id = 20;
    i_work[7].Num = 120;
    i_work[7].Size = 0;
  }
#ifdef CLAIRE
  if (!(G.System_flg & SYS_EX) && Start_wep_no >= 0 && Start_wep_no < 10 && D_main_7E8D != 0 && G.Player_Id == 1) {
#else
  if (!(G.System_flg & SYS_EX) && Start_wep_no >= 0 && Start_wep_no < 10 && D_main_7E8D != 0 && G.Player_Id == 0) {
#endif
    switch (Start_wep_no) {
      case 6:
      case 7:
      case 8:
      case 9:
        i_work[1].Id = 1;
        i_work[1].Num = 1;
        i_work[1].Size = 0;
      case 0:
      case 1:
      case 2:
      case 3:
      case 4:
      case 5:
#ifdef CLAIRE
        i_work[0].Id = 3;
#else
        i_work[0].Id = 2;
#endif
        i_work[0].Num = 13;
        i_work[0].Size = 0;
        break;
    }
  }
}
