#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_move.h"
#include "em_sub.h"
#include "gc_misc.h"
#include "gxt.h"
#include "joint.h"
#include "main.h"
#include "sound.h"
#include "sub.h"
#include "system.h"

/* File names patched in place: the player id picks pl0/pl1 and emd0/emd1, the enemy id the hex digits. */
char Em_set_emd_name[0x32] = "pl0/emd0/em000.emd";
char Em_set_tim_name[0x32] = "pl0/emd0/em000.tim";
GLOBAL *pEm_set_G = &G;
char Em_set_file_name[] = "em_set.c";

ulong Emd_load(ulong Id, ENEMY_WORK *pEm, ulong Mem_top, long Async) {
  static ulong Chg_id;
  static ulong Hex;
  static ulong Work_no;
  static ulong Em_id;
  static ulong Size;
  static ulong pHead;
  static ulong Size2;
  static long nShift;
  static ulong Size3[6]; /* only [0] is used */
  ulong pTim;
  long H;
  long W;

  switch (pCtcb->Em_rtn) {
  case 0:
  case 2:
    Chg_id = pEm->Id;
    if (Chg_id >= 0x50 && Chg_id <= 0x5a) {
      if (Chg_id & 1) {
        if (Flg_ck(G.Zapping_flg, 6)) {
          Chg_id = 0x59;
        }
      } else {
        if (Flg_ck(G.Zapping_flg, 5)) {
          Chg_id = 0x58;
        }
        if (Flg_ck(G.Zapping_flg, 0xf)) {
          Chg_id = 0x5a;
        }
      }
    }
    Em_set_tim_name[2] = '0';
    Em_set_tim_name[7] = '0';
    Em_set_tim_name[11] = '0';
    Em_set_tim_name[12] = '0';
    Em_set_tim_name[13] = '0';
    if (pEm_set_G->Player_Id == 1 || pEm_set_G->Player_Id == 3 || pEm_set_G->Player_Id == 5 ||
        pEm_set_G->Player_Id == 7 || pEm_set_G->Player_Id == 9 || pEm_set_G->Player_Id == 14) {
      Em_set_tim_name[2] = '1';
      Em_set_tim_name[7] = '1';
      Em_set_tim_name[11] = '1';
    }
    Em_set_tim_name[12] += (char)(Id >> 4);
    Hex = Chg_id & 0xf;
    if (Hex > 9) {
      Hex += 0x57;
    } else {
      Hex += 0x30;
    }
    Em_set_tim_name[13] = (char)Hex;
    if (Id == 0x27 || Id == 0x3a || Id == 0x26 || Id == 0x45 || Id == 0x4f || Id == 0x51 || Id == 0x29 ||
        Id == 0x41 || Id == 0x43 || Id == 0x30 || Id == 0x31 || Id == 0x16 || Id == 0x21 || Id == 0x4b) {
    }
    Work_no = pEm->Work_no;
    Em_id = pEm->Id;
    pTim = Mem_top;
    Snd_file_load(Em_set_tim_name, (void *)pTim, LOAD_MODE);
    DEBUG_PRINT("enemy %d load %x\n", pEm_set_G->Enemy_num, Mem_top);
    pEm->Clut = pEm_set_G->Cclut;
    pEm->Tpage = pEm_set_G->Ctpage;
    Mapping_tim((void *)Mem_top);
    Gxt_tpage_pos_get(pEm->Tpage, &H, &W);
    Gxt_vram_load_ofs((long)Mem_top, 0, 0, H, W, 1, 1, pEm->Clut << 6);
    Em_set_emd_name[2] = '0';
    Em_set_emd_name[7] = '0';
    Em_set_emd_name[11] = '0';
    Em_set_emd_name[12] = '0';
    Em_set_emd_name[13] = '0';
    if (pEm_set_G->Player_Id == 1 || pEm_set_G->Player_Id == 3 || pEm_set_G->Player_Id == 5 ||
        pEm_set_G->Player_Id == 7 || pEm_set_G->Player_Id == 9 || pEm_set_G->Player_Id == 14) {
      Em_set_emd_name[2] = '1';
      Em_set_emd_name[7] = '1';
      Em_set_emd_name[11] = '1';
    }
    Em_set_emd_name[12] = '0';
    Em_set_emd_name[12] += (char)(Id >> 4);
    Hex = Chg_id & 0xf;
    if (Hex > 9) {
      Hex += 0x57;
    } else {
      Hex += 0x30;
    }
    Em_set_emd_name[13] = (char)Hex;
    if (!(Size = (ulong)Snd_file_load(Em_set_emd_name, (void *)Mem_top, LOAD_MODE))) {
      Load_error(Em_set_file_name, 0x1e2);
      return 0;
    }
    pHead = Mem_top + Get_le32((void *)Mem_top);
    pEm->pSa_dat = (ulong *)(Mem_top + Get_le32((void *)pHead));
    pEm->pSeq_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 4)));
    pEm->pKan_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 8)));
    pEm->pSub0_seq_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0xc)));
    pEm->pSub0_kan_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x10)));
    pEm->pSub1_seq_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x14)));
    pEm->pSub1_kan_t_ptr = (ulong *)(Mem_top + Get_le32((void *)(pHead + 0x18)));
    Get_le32((void *)(pHead + 0x1c));
    pEm->pTmd = Mem_top + Get_le32((void *)(pHead + 0x1c));
    pEm->Poly_rgb = 0x808080;
    Size2 = Size - Get_le32((void *)(pHead + 0x1c));
    if (pEm->Model_type & 0x80) {
      Mem_copy((void *)(Mem_top + Get_le32((void *)(pHead + 0xc))),
                 (void *)(Mem_top + Get_le32((void *)(pHead + 0x1c))), Size2);
      pEm->pTmd = Mem_top + Get_le32((void *)(pHead + 0xc));
    }
    if (pEm->Model_type & 0x40) {
      Mem_copy((void *)(Mem_top + Get_le32((void *)(pHead + 4))),
                 (void *)(Mem_top + Get_le32((void *)(pHead + 0xc))),
                 Size - Get_le32((void *)(pHead + 0xc)));
      nShift = Get_le32((void *)(pHead + 0xc)) - Get_le32((void *)(pHead + 4));
      nShift >>= 2;
      pEm->pTmd -= nShift << 2;
      pEm->pSub0_seq_t_ptr -= nShift;
      pEm->pSub0_kan_t_ptr -= nShift;
      pEm->pSub1_seq_t_ptr -= nShift;
      pEm->pSub1_kan_t_ptr -= nShift;
      pEm->pSeq_t_ptr = pEm_set_G->Player_pSeq_t_ptr;
      pEm->pKan_t_ptr = pEm_set_G->Player_pKan_t_ptr;
    }
    Mapping_tmd(0x10, pEm->pTmd, pEm->Tpage, pEm->Clut);
    Size3[0] = Size2;
    pEm->pTmd += 0xc;
    pEm->pTmd2 = pEm->pTmd + 0x1c;
    pCtcb->Em_rtn = 0;
    return (ulong)((ulong *)pEm->pTmd + (Size3[0] >> 2) - 3);
  case 1:
    break;
  }
  return 0;
}

ENEMY_WORK *Set_enemy_work(uchar Id) {
  ulong Flg;
  ulong Unused;
  ENEMY_WORK **ppOld_end;
  ENEMY_WORK *pMoto;
  GLOBAL *pG;
  long i;
  ENEMY_WORK **ppEm;
  ENEMY_WORK *pEm;
  ulong Mem_top;

  Flg = 0;
  Unused = 0;
  pMoto = 0;
  pG = &G;
  i = 0;
  ppEm = pG->pEnemy;
  do {
    pEm = *ppEm;
    if (pEm->Id == Id) {
      pMoto = pEm;
      if (!(pEm->Be_flg & BE_ACTIVE)) {
        *(ulong *)&pEm->Routine_0 = Swap32(0);
        Init_Parts_work(pEm);
        pEm->Be_flg |= BE_ACTIVE;
        pG->Enemy_num++;
        return pEm;
      }
    }
    i++;
    ppEm++;
  } while (ppEm != pG->ppEnemy_end);
  if (!pMoto) {
    return 0;
  }
  i = 32;
  pEm = 0;
  ppEm = &pG->pEnemy[2];
  do {
    if (!((*ppEm)->Be_flg & BE_ACTIVE)) {
      pEm = *ppEm;
      break;
    }
    ppEm++;
  } while (--i != 0);
  if (!pEm) {
    return 0;
  }
  if (ppEm >= pG->ppEnemy_end) {
    ppOld_end = pG->ppEnemy_end;
    pG->ppEnemy_end = ppEm + 1;
    Flg = 1;
  }
  Mem_top = (ulong)pG->pFree_work;
  *ppEm = (ENEMY_WORK *)Mem_top;
  pEm = *ppEm;
  Mem_top += 0x248;
  pG->Enemy_num++;
  pEm->pSa_dat = pMoto->pSa_dat;
  pEm->pSeq_t_ptr = pMoto->pSeq_t_ptr;
  pEm->pKan_t_ptr = pMoto->pKan_t_ptr;
  pEm->pSub0_seq_t_ptr = pMoto->pSub0_seq_t_ptr;
  pEm->pSub0_kan_t_ptr = pMoto->pSub0_kan_t_ptr;
  pEm->pSub1_seq_t_ptr = pMoto->pSub1_seq_t_ptr;
  pEm->pSub1_kan_t_ptr = pMoto->pSub1_kan_t_ptr;
  pEm->pRoom_seq_t_ptr = pMoto->pRoom_seq_t_ptr;
  pEm->pRoom_kan_t_ptr = pMoto->pRoom_kan_t_ptr;
  switch (Id) {
  case 0x2a:
  case 0x2f:
  case 0x37:
    pEm->pTmd = Mem_top + 0xc;
    Mem_top = Tmd_copy(pMoto->pTmd, Mem_top);
    break;
  default:
    pEm->pTmd = pMoto->pTmd;
    break;
  }
  pEm->Poly_rgb = 0x808080;
  pEm->Model_type = pMoto->Model_type;
  pEm->Clut = pMoto->Clut;
  pEm->Tpage = pMoto->Tpage;
  pEm->pTmd2 = pEm->pTmd + 0x1c;
  pEm->Id = pMoto->Id;
  pEm->Type = pMoto->Type;
  pEm->nFloor = pMoto->nFloor;
  pEm->Ground = pMoto->Ground;
  pEm->pTbefore_func = pMoto->pTbefore_func;
  pEm->pTafter_func = pMoto->pTafter_func;
  pEm->Sc_id = pMoto->Sc_id;
  pEm->Atd[0] = pMoto->Atd[0];
  pEm->Atd[1] = pMoto->Atd[1];
  pEm->Atd[2] = pMoto->Atd[2];
  pEm->Super_matrix = pMoto->Super_matrix;
  pEm->Super_vector = pMoto->Super_vector;
  pEm->pSuper = pMoto->pSuper;
  pEm->Old_x = pMoto->Old_x;
  pEm->Old_y = pMoto->Old_y;
  pEm->Old_z = pMoto->Old_z;
  pEm->Size = pMoto->Size;
  pEm->Em_set_flg = pMoto->Em_set_flg;
  pEm->nOba = pMoto->nOba;
  pEm->Pos_x = pMoto->Pos_x;
  pEm->Pos_y = pMoto->Pos_y;
  pEm->Pos_z = pMoto->Pos_z;
  pEm->Cdir_x = 0;
  pEm->Cdir_y = 0;
  pEm->Cdir_z = 0;
  *(ulong *)&pEm->M[0][0] = Swap_half32(0x1000);
  *(ulong *)&pEm->M[0][2] = 0;
  *(ulong *)&pEm->M[1][1] = Swap_half32(0x1000);
  *(ulong *)&pEm->M[2][0] = 0;
  *(ulong *)&pEm->M[2][2] = Swap_half32(0x1000);
  pEm->Be_flg = BE_ACTIVE;
  pEm->Work_no = 34 - i;
  *(ulong *)&pEm->Routine_0 = 0;
  pEm->Damage_flg = 0;
  pEm->Damage_cnt = 0;
  pEm->Status_flg = 0;
  pEm->In_screen = 0;
  pEm->Sce_flg = 0;
  pEm->Spl_flg = 0;
  pEm->Parts0_pos_y = 0x1000;
  pEm->Sce_free0 = 0;
  pEm->Sce_free1 = 0;
  pEm->Sce_free2 = 0;
  pEm->Sce_free3 = 0;
  pEm->Timer0 = 0;
  pEm->Timer1 = 0;
  pEm->Root_ck_cnt = pG->Enemy_num & 7;
  pEm->pTbefore_func = 0;
  pEm->pTafter_func = 0;
  pEm->pOn_om = 0;
  Mem_top = PartsWork_set(pEm, Mem_top);
  Mem_top = PartsWork_link(pEm, Mem_top, pEm->pKan_t_ptr, 0);
  pG->pFree_work = (uchar *)Mem_top;
  return pEm;
}

void Kill_enemy_work(ENEMY_WORK *pEm) {
  pEm->Be_flg = 0;
  *(ulong *)&pEm->Routine_0 = 0;
  G.Enemy_num--;
}

void Em_move_tbl_set(void) {
  GLOBAL *pG = &G;

  pG->Em_bin_info[0].Id = 0xff;
  pG->Em_bin_info[1].Id = 0xff;
  pG->Em_ov_mtbl[0][0] = Em110;
  pG->Em_ov_mtbl[0][1] = Em110;
  pG->Em_ov_mtbl[0][2] = Em110;
  pG->Em_ov_mtbl[0][3] = Em110;
  pG->Em_ov_mtbl[0][4] = Em110;
  pG->Em_ov_mtbl[0][5] = Em110;
  pG->Em_ov_mtbl[0][6] = Em110;
  pG->Em_ov_mtbl[0][7] = Em110;
  pG->Em_ov_mtbl[0][8] = Em110;
  pG->Em_ov_mtbl[0][9] = Em110;
  pG->Em_ov_mtbl[0][10] = Em110;
  pG->Em_ov_mtbl[0][11] = Em110;
  pG->Em_ov_mtbl[0][12] = Em110;
  pG->Em_ov_mtbl[0][13] = Em110;
  pG->Em_ov_mtbl[0][14] = Em110;
  pG->Em_ov_mtbl[0][15] = Em110;
  pG->Em_ov_mtbl[0][16] = Em120;
  pG->Em_ov_mtbl[0][17] = Em121;
  pG->Em_ov_mtbl[0][18] = Em122;
  pG->Em_ov_mtbl[0][19] = Em123;
  pG->Em_ov_mtbl[0][20] = Em124;
  pG->Em_ov_mtbl[0][21] = Em125;
  pG->Em_ov_mtbl[0][22] = Em126;
  pG->Em_ov_mtbl[0][23] = Em127;
  pG->Em_ov_mtbl[0][24] = Em128;
  pG->Em_ov_mtbl[0][25] = Em129;
  pG->Em_ov_mtbl[0][26] = Em12a;
  pG->Em_ov_mtbl[0][27] = Em12b;
  pG->Em_ov_mtbl[0][28] = Em12c;
  pG->Em_ov_mtbl[0][29] = Em12d;
  pG->Em_ov_mtbl[0][30] = Em12e;
  pG->Em_ov_mtbl[0][31] = Em12f;
  pG->Em_ov_mtbl[0][32] = Em130;
  pG->Em_ov_mtbl[0][33] = Em131;
  pG->Em_ov_mtbl[0][35] = Em133;
  pG->Em_ov_mtbl[0][36] = Em134;
  pG->Em_ov_mtbl[0][38] = Em136;
  pG->Em_ov_mtbl[0][39] = Em137;
  pG->Em_ov_mtbl[0][40] = Em138;
  pG->Em_ov_mtbl[0][41] = Em12e;
  pG->Em_ov_mtbl[0][42] = Em13a;
  pG->Em_ov_mtbl[0][43] = Em13b;
  pG->Em_ov_mtbl[0][46] = Em13e;
  pG->Em_ov_mtbl[0][47] = Em13f;
  pG->Em_ov_mtbl[1][0] = Em110;
  pG->Em_ov_mtbl[1][1] = Em110;
  pG->Em_ov_mtbl[1][2] = Em110;
  pG->Em_ov_mtbl[1][3] = Em110;
  pG->Em_ov_mtbl[1][4] = Em110;
  pG->Em_ov_mtbl[1][5] = Em110;
  pG->Em_ov_mtbl[1][6] = Em110;
  pG->Em_ov_mtbl[1][7] = Em110;
  pG->Em_ov_mtbl[1][8] = Em110;
  pG->Em_ov_mtbl[1][9] = Em110;
  pG->Em_ov_mtbl[1][10] = Em110;
  pG->Em_ov_mtbl[1][11] = Em110;
  pG->Em_ov_mtbl[1][12] = Em110;
  pG->Em_ov_mtbl[1][13] = Em110;
  pG->Em_ov_mtbl[1][14] = Em110;
  pG->Em_ov_mtbl[1][15] = Em110;
  pG->Em_ov_mtbl[1][16] = Em120;
  pG->Em_ov_mtbl[1][17] = Em121;
  pG->Em_ov_mtbl[1][18] = Em122;
  pG->Em_ov_mtbl[1][19] = Em123;
  pG->Em_ov_mtbl[1][20] = Em124;
  pG->Em_ov_mtbl[1][21] = Em125;
  pG->Em_ov_mtbl[1][22] = Em126;
  pG->Em_ov_mtbl[1][23] = Em127;
  pG->Em_ov_mtbl[1][24] = Em128;
  pG->Em_ov_mtbl[1][25] = Em129;
  pG->Em_ov_mtbl[1][26] = Em12a;
  pG->Em_ov_mtbl[1][27] = Em12b;
  pG->Em_ov_mtbl[1][28] = Em12c;
  pG->Em_ov_mtbl[1][29] = Em12d;
  pG->Em_ov_mtbl[1][30] = Em12e;
  pG->Em_ov_mtbl[1][31] = Em12f;
  pG->Em_ov_mtbl[1][32] = Em130;
  pG->Em_ov_mtbl[1][33] = Em131;
  pG->Em_ov_mtbl[1][35] = Em133;
  pG->Em_ov_mtbl[1][36] = Em134;
  pG->Em_ov_mtbl[1][38] = Em136;
  pG->Em_ov_mtbl[1][39] = Em137;
  pG->Em_ov_mtbl[1][40] = Em138;
  pG->Em_ov_mtbl[1][41] = Em12e;
  pG->Em_ov_mtbl[1][42] = Em13a;
  pG->Em_ov_mtbl[1][43] = Em13b;
  pG->Em_ov_mtbl[1][46] = Em13e;
  pG->Em_ov_mtbl[1][47] = Em13f;
}

void Em_bin_load(ulong Id) {
  GLOBAL *pG = &G;
  long n;
  ulong k;

  if (!pG->Em_ov_mtbl[0][Id - 16]) {
    return;
  }
  k = Id;
  if (k >= 16 && k < 32) {
    k = 16;
  }
  if (k == 16) {
    for (n = 1; n >= 0; n--) {
      if (pG->Em_bin_info[n].Id == k) {
        pG->Em_bin_info[n].Use = 1;
        pG->Em_move_tbl[Id - 16] = pG->Em_ov_mtbl[n][Id - 16];
        return;
      }
    }
    if (!pG->Em_bin_info[1].Use) {
      n = 1;
    } else if (!pG->Em_bin_info[0].Use) {
      n = 0;
    }
  } else {
    for (n = 0; n < 2; n++) {
      if (pG->Em_bin_info[n].Id == k) {
        pG->Em_bin_info[n].Use = 1;
        return;
      }
    }
    if (!pG->Em_bin_info[0].Use) {
      n = 0;
    } else if (!pG->Em_bin_info[1].Use) {
      n = 1;
    }
  }
  pG->Em_bin_info[n].Use = 1;
  pG->Em_bin_info[n].Id = k;
  pG->Em_move_tbl[Id - 16] = pG->Em_ov_mtbl[n][Id - 16];
}
