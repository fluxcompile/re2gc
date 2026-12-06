#include "status.h"
#include "byteorder.h"
#include "debug_print.h"
#include "gc_misc.h"
#include "gx_model.h"
#include "gxt.h"
#include "libgte.h"
#include "main.h"
#include "moji.h"
#include "pad.h"
#include "player.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

void St_exit(void);
void pl_tim_load(ENEMY_WORK *pEm);
void St_pltex_operation(ulong Type);

ulong D_status_13528 = 0;
STATUS St;
uchar D_status_14334;
ulong St_exit_req;
ulong St_loop_i;
uchar bk_cut;
LIGHT_CUT_DATA *bk_light;
ulong St_type_bk;
ulong St_rtn_bk;

void Status_init_m(void) {
  if (G.System_flg & SYS_EX) {
    switch (G.Ex_pl_no) {
    case 0:
    case 2:
      if (!Snd_file_load("common/datu/st0_pl.tim", BG_ADR, 4)) {
        Load_error("status.c", 1006);
        return;
      }
      break;
    case 1:
      if (!Snd_file_load("common/datu/st1_pl.tim", BG_ADR, 4)) {
        Load_error("status.c", 1012);
        return;
      }
      break;
    case 3:
      if (!Snd_file_load("common/datu/st2_pl.tim", BG_ADR, 4)) {
        Load_error("status.c", 1018);
        return;
      }
      break;
    }
#ifdef CLAIRE
  } else if (!Snd_file_load("common/datu/st1_pl.tim", BG_ADR, 4)) {
    Load_error("status.c", 1035);
    return;
  }
#else
  } else if (!Snd_file_load("common/datu/st0_pl.tim", BG_ADR, 4)) {
    Load_error("status.c", 1030);
    return;
  }
#endif
  if (!Tera_tex_load(0x12, BG_ADR, 1, 0x110)) {
    DEBUG_MES("status texture error\n");
  }
  if (!Tera_tex_load(0x13, BG_ADR + 0x10220, 1, 0x190)) {
    DEBUG_MES("status texture error\n");
  }
  if (!Tera_tex_load(0x14, BG_ADR + 0x14440, 1, 0x280)) {
    DEBUG_MES("status texture error\n");
  }
  Gxt_tlut_move(0x100, 0x1ea, 0x10, 0x140);
  Gxt_tlut_move(0x100, 0x1eb, 0x10, 0x141);
  Gxt_tlut_move(0x100, 0x1ec, 0x10, 0x142);
  Gxt_tlut_move(0x100, 0x1ed, 0x10, 0x143);
  if (!Tera_tex_load(9, BG_ADR + 0x14ce0, 1, 0x2c0)) {
    DEBUG_MES("status texture error\n");
  }
  if (!Tera_tex_load(10, BG_ADR + 0x15520, 1, 0x2c0)) {
    DEBUG_MES("status texture error\n");
  }
  if (!Tera_tex_load(11, BG_ADR + 0x15d60, 1, 0x280)) {
    DEBUG_MES("status texture error\n");
  }
  if (!Tera_tex_load(12, BG_ADR + 0x165a0, 1, 0x400)) {
    DEBUG_MES("status texture error\n");
  }
  if (!Tera_tex_load(13, BG_ADR + 0x16de0, 1, 0x400)) {
    DEBUG_MES("status texture error\n");
  }
  func_B4814(10);
  func_B4814(11);
  func_B4814(12);
  func_B4814(13);
  func_B4814(14);
  func_B4814(15);
  func_B4814(0);
  func_B4814(1);
  func_B4814(2);
  func_B4814(3);
  func_B4814(4);
  func_B4814(5);
  func_B4814(6);
  func_B4814(7);
  func_B4814(16);
  if (!Snd_file_load("common/datu/itemall.bin", BG_ADR, 4)) {
    Load_error("status.c", 1137);
    return;
  }
  if (!Tera_tex_load(14, BG_ADR, 1, 0x150)) {
    DEBUG_MES("status texture error\n");
  }
  if (!Tera_tex_load(15, BG_ADR + 0x10220, 1, 0x150)) {
    DEBUG_MES("status texture error\n");
  }
  if (!Tera_tex_load(16, BG_ADR + 0x20440, 1, 0x150)) {
    DEBUG_MES("status texture error\n");
  }
}

void (*Status_proc_tbl[5][3])(void) = {
  {St_init00, St_main00, St_exit},
  {St_init01, St_main01, St_exit},
  {St_init02, St_main02, St_exit},
  {St_init03, St_main03, St_exit},
  {St_init_map_view, St_main_map_view, St_exit}
};
uchar st_light[40] = {
  2, 0, 0, 0, 240, 240, 240, 240, 240, 240, 240, 240, 240, 73, 73, 73, 255, 16, 4, 106, 13, 2, 250, 36, 224, 192, 11,
  184, 250, 36, 224, 192, 11, 184, 18, 192, 11, 184, 0, 0
};
uchar init_item_tbl_8012BE78[22][3] = {
  {3, 13, 0}, {20, 45, 0}, {35, 1, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
  {0, 0, 0}, {0, 0, 0}, {87, 15, 0}, {35, 1, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0},
  {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {49, 1, 0}
};

#ifdef CLAIRE
static inline void St_map_on(long Pos) {
  MAP_DATA *pMd;

  pMd = Map_info[6].pMap_data;
  if (Pos) {
    pMd[8].U = 0x28;
    pMd[8].V = 0x78;
    pMd[8].W = 0x14;
    pMd[8].H = 0x12;
    pMd[8].C_pos_x = 0x7b;
    pMd[8].C_pos_y = 0x66;
  }
  pMd[0].Pl1_flg = 1;
  pMd[1].Pl1_flg = 1;
  pMd[2].Pl1_flg = 1;
  pMd[9].Pl1_flg = 1;
  pMd = Map_info[5].pMap_data;
  pMd[1].Pl1_flg = 1;
  pMd[9].Pl1_flg = 1;
  pMd[10].Pl1_flg = 1;
}
#else
static inline void St_map_on(void) {
  MAP_DATA *pMd;

  pMd = Map_info[6].pMap_data;
  pMd[0].Pl1_flg = 1;
  pMd[1].Pl1_flg = 1;
  pMd[2].Pl1_flg = 1;
  pMd[9].Pl1_flg = 1;
  pMd = Map_info[5].pMap_data;
  pMd[1].Pl1_flg = 1;
  pMd[9].Pl1_flg = 1;
  pMd[10].Pl1_flg = 1;
}
#endif

void St_reset(void) {
  STATUS *pSt;
  ITEM_WORK *pI;
  ulong i;
  MAP_DATA *pMd;
  MAP_DATA *pMd2;
  MAP_DATA *pMd3;

  pSt = &St;
  pI = G.Item_work;
  i = 10;
  pSt->St_type = 0;
  pSt->Machinegun_trg = 0;
  pSt->Pl_chenge_flg = 0;
  pSt->Map_view_no = 0;
  pSt->Equip_set_flg = 0;
  pSt->Main_rtn = 0;
  pSt->Sub_rtn0 = 0;
  pSt->Sub_rtn1 = 0;
  pSt->Sub_rtn2 = 0;
  pSt->Sub_rtn3 = 0;
  pSt->Sub_rtn4 = 0;
  pSt->Sub_rtn5 = 0;
  pSt->Sub_rtn6 = 0;
  if (G.Item_work[pSt->Equip_item_no].Num) {
    G.Player_Status_flg |= 1;
  }
  if (Us_flg) {
    if (!(G.System_flg & SYS_EASY)) {
      Flg_on(&G.Weapon_mugen, 31);
    } else {
      G.System_flg &= ~SYS_US;
    }
  }
  if (G.Status_flg & STAT_SCENARIO_B) {
    pMd2 = Map_info[17].pMap_data;
    pMd2[4].W = 0x2c;
    if (G.System_flg & SYS_EX) {
      pMd2[4].W = 0x5f;
    }
  } else {
    pMd3 = Map_info[17].pMap_data;
    pMd3[4].W = 0x5f;
  }
#ifdef CLAIRE
  if ((G.System_flg & SYS_EX) || (G.Status_flg & STAT_SCENARIO_B) || (G.Status_flg & STAT_SURVIVOR)) {
    pMd = Map_info[6].pMap_data;
    pMd[8].U = 0x30;
    pMd[8].V = 0x48;
    pMd[8].W = 0x28;
    pMd[8].H = 0x21;
    pMd[8].C_pos_x = 0x67;
    pMd[8].C_pos_y = 0x67;
#else
  if ((G.Status_flg & STAT_SURVIVOR) || (G.System_flg & SYS_EX)) {
    pMd = Map_info[6].pMap_data;
#endif
    if (!(G.System_flg & SYS_ENDING)) {
      Flg_on(&G.Map_flg[5], 4);
    }
    pMd[0].Pl1_flg = 0;
    pMd[1].Pl1_flg = 0;
    pMd[2].Pl1_flg = 0;
    pMd[9].Pl1_flg = 0;
    pMd = Map_info[5].pMap_data;
    pMd[1].Pl1_flg = 0;
    pMd[9].Pl1_flg = 0;
    pMd[10].Pl1_flg = 0;
  } else {
#ifdef CLAIRE
    St_map_on(1);
#else
    St_map_on();
#endif
  }
  if ((G.System_flg & SYS_EX) && !(G.System_flg & SYS_ENDING)) {
    Flg_on(&G.Map_flg[5], 1);
  }
  D_status_14334 = 0;
}

void Status(void) {
  STATUS *pSt;
  GLOBAL *pG;

  pSt = &St;
  pG = &G;
  if (Game_req_flg & 4) {
    Game_reset();
    return;
  }
  switch (pCtcb->Routine) {
  case 0:
    Bg_set_mode(2, 0x1010100);
    St_exit_req = 0;
    if (Sce_skip_flg) {
      Sce_skip_flg &= 0x10;
    }
    Task_suspend(0);
    Status_init_m();
    if (pCtcb->Stop) {
      return;
    }
    Pad_rep_set(0xf01c, 0x60a);
    SetGeomScreen(208);
    Camera_fov_set(0, 60);
    Main.Vloop = 0;
    if (pSt->Pl_chenge_flg) {
      pSt->Pl_chenge_flg = 0;
    }
    if (Flg_ck(G.Item_flg, 0x3f)) {
      G.Max_item_num = 10;
    }
#ifndef CLAIRE
    if (Flg_ck(G.Scenario_flg, 0xa2)) {
      G.Item_work[10].Id = 0x2f;
    }
#endif
    for (St_loop_i = 1; St_loop_i < 20; St_loop_i++) {
      if (Flg_ck(&G.Weapon_mugen, St_loop_i)) {
        Item_data_tbl[St_loop_i].Item_num_col |= 0x10;
      } else {
        Item_data_tbl[St_loop_i].Item_num_col &= 0xef;
      }
    }
    bk_cut = G.Cut_no;
    bk_light = G.pRoom->pLight;
    G.Cut_no = 0;
    G.Next_cut_no = 0;
    G.pRoom->pLight = (LIGHT_CUT_DATA *)st_light;
    St_init_disp_itemlist();
    St_init_disp_num();
    St_init_disp_equip();
    St_init_disp_ECG();
    St_init_disp_face();
    St_init_disp_cursol0();
    St_init_disp_cursol1();
    St_init_disp_menu0();
    St_init_disp_wall();
    St_init_disp_message();
    pSt->Main_rtn = 0;
    pSt->Sub_rtn0 = 0;
    pSt->Sub_rtn1 = 0;
    pSt->Sub_rtn2 = 0;
    pSt->Sub_rtn3 = 0;
    pSt->Sub_rtn4 = 0;
    pSt->Sub_rtn5 = 0;
    pSt->Sub_rtn6 = 0;
    pSt->Icursol_main = 0;
    pSt->Icursol_sub = 0;
    if (pSt->Equip_set_flg) {
      pSt->Equip_item_no = pSt->Equip_set_no;
      pSt->Equip_item_id = pSt->Equip_set_id;
      pSt->Equip_item_no_old = 0x80;
      pSt->Equip_item_id_old = 0;
      pSt->Equip_set_flg = 0;
    } else {
      pSt->Equip_item_no_old = pSt->Equip_item_no;
      pSt->Equip_item_id_old = pSt->Equip_item_id;
    }
    pSt->Exit_flg = 1;
    pSt->Sub_pos_x = 0;
    pSt->Sub_pos_y = 0;
    St_pltex_operation(0);
    Sort_item();
    pCtcb->Routine = 1;
  case 1:
    St_type_bk = pSt->St_type;
    St_rtn_bk = pSt->Main_rtn;
    (*Status_proc_tbl[pSt->St_type][pSt->Main_rtn])();
    if ((long)St_rtn_bk == 0 && (long)St_exit_req == 0) {
      St_exit_req = 1;
      switch ((long)St_type_bk) {
      case 0:
      case 1:
      case 3:
      case 4:
        Bg_set_mode(2, 0x8082000);
        break;
      case 2:
        if (G.Get_item_id < 0x68) {
          Bg_set_mode(2, 0x8082000);
        }
        break;
      }
    }
    if (!pCtcb->Stop) {
      Task_sleep(1);
    }
  }
}

void St_exit(void) {
  STATUS *pSt;
  ulong Itembox;

  pSt = &St;
  Itembox = 0;
  Pad_mode_select(2);
  St_pltex_operation(1);
  if (G.Use_id == 0x32 || G.Use_id == 0x4b || G.Use_id == 0x43) {
    pSt->Equip_set_no = pSt->Equip_item_no;
    pSt->Equip_set_id = pSt->Equip_item_id;
    St.Equip_item_no = 0x80;
    St.Equip_item_id = 0;
    pSt->Equip_set_flg = 1;
  }
  if (pSt->St_type == 1) {
    Itembox = 1;
    pl_tim_load((ENEMY_WORK *)&G.Player_Be_flg);
    if (pCtcb->Stop) {
      return;
    }
    Weapon_cls((ENEMY_WORK *)&G.Player_Be_flg);
    Pl_weapon_ch((ENEMY_WORK *)&G.Player_Be_flg);
  }
  if ((uchar)pSt->Equip_item_id_old != pSt->Equip_item_id) {
    G.Player_Type &= ~0xfff;
    if (pSt->Equip_item_id) {
      G.Player_Type |= G.Item_work[pSt->Equip_item_no].Id;
    } else {
      G.Player_Type |= 0;
    }
    Weapon_cls((ENEMY_WORK *)&G.Player_Be_flg);
    Pl_weapon_ch((ENEMY_WORK *)&G.Player_Be_flg);
    if (G.Status_flg & STAT_MIRROR) {
      Mirror_weapon_cp((ENEMY_WORK *)&G.Player_Be_flg);
    }
    Snd_sys_arms_set(G.Player_Type);
  }
  if (pSt->St_type == 2) {
    Main.Bg_chg_flg = 1;
  } else {
    Main.Bg_chg_flg = 2;
  }
  pSt->St_type = 0;
  if (G.Item_work[pSt->Equip_item_no].Num) {
    G.Player_Status_flg |= 1;
  }
  Main.Vloop = 2;
  Bg_set_mode(0, 0);
  SetGeomScreen(G.pRoom->pRcut[G.Cut_no].ViewR >> 7);
  Camera_fov_set(0, G.pRoom->pRcut[G.Cut_no].ViewR & 0x7f);
  G.Cut_no = bk_cut;
  G.Next_cut_no = G.Cut_no;
  G.pRoom->pLight = bk_light;
  Spr_tex_free(0x1f);
  Spr_tex_free(0x1e);
  Spr_tex_free(0x1d);
  Spr_tex_free(0x20);
  Spr_tex_free(0x21);
  Spr_tex_free(0x10);
  Spr_tex_free(0xf);
  Spr_tex_free(0xe);
  Spr_tex_free(0xd);
  Spr_tex_free(0xc);
  Spr_tex_free(0xb);
  Spr_tex_free(0xa);
  Spr_tex_free(9);
  Spr_tex_free(0x14);
  Spr_tex_free(0x12);
  Spr_tex_free(0x13);
  Spr_tex_free(0x11);
  Draw_wait_set(4);
  Task_signal(0);
  D_status_10B30 = 1;
  Task_exit();
}

void St_fade_out_set(void) {
  Fade_set(0x200, 0x1800, 7, 1);
  St.Sub_rtn0 = 1;
}

void St_fade_out_wait(void) {
  if (Fade_status(0)) {
    Fade_set(0x200, 0, 7, 1);
    Fade_adjust(0, 0x7fff, -0x100, 0);
    St.Main_rtn = 2;
    Draw_wait_set(4);
  }
}

void St_chenge_pl(ulong pl_id) {
  GLOBAL *pG;
  STATUS *pSt;
  ulong i;
  ulong offset;

  pG = &G;
  pSt = &St;
  i = 0;
  if (pl_id == 14 || pl_id == 15) {
    pG->Bk_equip_no = pSt->Equip_item_no;
    pG->Bk_item_num = pG->Max_item_num;
    Flg_on(G.Common_flg, 0x7f);
    if (pl_id == 14) {
      pSt->Equip_item_id = 3;
      pSt->Equip_item_no = 0;
      offset = 0;
    } else {
      pSt->Equip_item_id = 0;
      pSt->Equip_item_no = 0x80;
      offset = 11;
    }
    pG->Max_item_num = 8;
    for (; i < 11; i++) {
      pG->Bk_item_work[i].Id = pG->Item_work[i].Id;
      pG->Bk_item_work[i].Num = pG->Item_work[i].Num;
      pG->Bk_item_work[i].Size = pG->Item_work[i].Size;
      pG->Item_work[i].Id = init_item_tbl_8012BE78[offset + i][0];
      pG->Item_work[i].Num = init_item_tbl_8012BE78[offset + i][1];
      pG->Item_work[i].Size = init_item_tbl_8012BE78[offset + i][2];
    }
  } else {
    if (Flg_ck(G.Common_flg, 0x7f)) {
      for (; i < 10; i++) {
        pG->Item_work[i].Id = pG->Bk_item_work[i].Id;
        pG->Item_work[i].Num = pG->Bk_item_work[i].Num;
        pG->Item_work[i].Size = pG->Bk_item_work[i].Size;
      }
      pG->Max_item_num = pG->Bk_item_num;
      pSt->Equip_item_no = pG->Bk_equip_no;
      if (pSt->Equip_item_no != 0x80) {
        pSt->Equip_item_id = pG->Item_work[pG->Bk_equip_no].Id;
      } else {
        pSt->Equip_item_id = 0;
      }
      if (pl_id & 1) {
        pG->Item_work[10].Id = 0x30;
        pG->Item_work[10].Num = 1;
        pG->Item_work[10].Size = 0;
      } else {
        pG->Item_work[10].Id = 0x2f;
        pG->Item_work[10].Num = 1;
        pG->Item_work[10].Size = 0;
      }
    }
    Flg_off(G.Common_flg, 0x7f);
  }
}

void pl_tim_load(ENEMY_WORK *pEm) {
  uchar *pBuf;
  ulong *pHed;

  pBuf = BG_ADR;
  Pl_file_name[11] = '0';
  Pl_file_name[11] += pEm->Id;
  if (pEm->Id > 9) {
    Pl_file_name[11] = pEm->Id + ('a' - 10);
  }
  Pl_file_name[2] = PL_SCENARIO_CHAR;
  if (Snd_file_load(Pl_file_name, pBuf, 4) == 0) {
    Load_error("status.c", 1937);
    return;
  }
  pHed = (ulong *)(pBuf + Get_le32(pBuf));
  pEm->Clut = 1;
  pEm->Tpage = 0x17;
  pEm->pTmd = (ulong)(Pl_data_buf + Get_le32(pHed + 2) + 0x18000);
  pEm->pTmd += 0xc;
  pEm->pTmd2 = pEm->pTmd + 0x1c;
  G.Cclut = 1;
  G.Ctpage = 0x17;
}

ulong St_file_add(ulong Id) {
  ulong i;

  i = 0;
  do {
    if (G.File_tag_bk[i] == 0xff) {
      G.File_tag_bk[i] = Id;
      return i;
    }
  } while (++i < 24);
  return i;
}

void St_room_set(void) {
  ulong flag;

  flag = 0;
  switch (G.Stage_no) {
  case 0:
    break;
  case 1:
    flag = 30;
    break;
  case 2:
    flag = 58;
    break;
  case 3:
    flag = 72;
    break;
  case 4:
    flag = 89;
    break;
  case 5:
    flag = 99;
    break;
  case 6:
    flag = 123;
  }
  flag += G.Room_no;
  Flg_on(G.Map_flg, flag);
  Flg_on(&G.Map_o_flg, Check_map_no(G.Stage_no, G.Room_no));
}

void St_disp_name(long x, long y, ulong at, ulong id) {
  ulong item_at;

  item_at = Item_data_tbl[id].Item_attribute & 0xf;
  at |= 0x4000;
  Name_disp(x, y, at, id);
}

void Set_iwork(ulong no, ulong id, ulong num, ulong size) {
  GLOBAL *pG;

  pG = &G;
  pG->Item_work[no].Id = id;
  pG->Item_work[no].Num = num;
  pG->Item_work[no].Size = size;
}

void Set_iwork_num(ulong no, ulong num) {
  GLOBAL *pG;

  pG = &G;
  if (pG->Item_work[no].Size == 1) {
    pG->Item_work[no + 1].Num = num;
  }
  if (pG->Item_work[no].Size == 2) {
    pG->Item_work[no - 1].Num = num;
  }
  pG->Item_work[no].Num = num;
}

ulong Check_pl_life(void) {
  ulong now_life;
  ulong max_life;

  now_life = G.Player_Life;
  max_life = G.Player_Max_life;
  if (G.Player_Poison_timer) {
    return 4;
  }
  if (now_life > max_life >> 1) {
    return 0;
  }
  if (now_life > 40) {
    return 1;
  }
  if (now_life > 20) {
    return 2;
  }
  return 3;
}

ulong Check_item_space(ulong id) {
  if (id == 19) {
    return 0;
  }
  if (id >= 14 && id < 20) {
    return 1;
  }
  return 0;
}

ulong Check_item_mix(void) {
  STATUS *pSt;
  ITEM_MIX_DATA *im_data;
  ulong id_m;
  ulong id_s;
  ulong mix_max;
  ulong ctr;

  pSt = &St;
  id_m = G.Item_work[pSt->Icursol_main].Id;
  id_s = G.Item_work[pSt->Icursol_sub].Id;
  ctr = 0;
  if ((uchar)pSt->Icursol_sub == pSt->Icursol_main) {
    return 0;
  }
  if (!id_s) {
    return 0;
  }
  mix_max = Item_data_tbl[id_m].Item_mix_num;
  if (!mix_max) {
    return 0;
  }
  im_data = Item_data_tbl[id_m].Item_mix_data;
  do {
    if (im_data->Object_item_id == id_s) {
      pSt->Mixed_id = im_data->Result_item;
      pSt->Mixed_pix_no = (uchar)im_data->Mixed_pix_no;
      return im_data->Mix_type;
    }
    im_data++;
  } while (++ctr < mix_max);
  return 0;
}

long Search_item(ulong type) {
  ulong ctr;
  ulong rt;

  ctr = 0;
  rt = 0;
  do {
    if (G.Item_work[ctr].Id == 0) {
      if (type == 0) {
        return ctr;
      }
      rt++;
    }
  } while (++ctr < G.Max_item_num);
  if (type == 0) {
    return -1;
  }
  return rt;
}

long Search_item_id(ulong id) {
  ulong ctr;

  ctr = 0;
  do {
    if (G.Item_work[ctr].Id == id) {
      return ctr;
    }
  } while (++ctr < G.Max_item_num);
  return -1;
}

void Sort_item(void) {
  GLOBAL *pG;
  STATUS *pSt;
  long no;
  ulong ctr;

  pG = &G;
  pSt = &St;
  no = Search_item(0);
  ctr = no + 1;
  if (no == 9) {
    pG->Item_work[ctr - 1].Id = 0;
    pG->Item_work[ctr - 1].Num = 0;
    pG->Item_work[ctr - 1].Size = 0;
  } else {
    if (no < 0 || ctr >= 10) {
      return;
    }
    do {
      pG->Item_work[ctr - 1].Id = pG->Item_work[ctr].Id;
      pG->Item_work[ctr - 1].Num = pG->Item_work[ctr].Num;
      pG->Item_work[ctr - 1].Size = pG->Item_work[ctr].Size;
      if (pSt->Equip_item_no == ctr) {
        pSt->Equip_item_no--;
      }
      if (pSt->Equip_set_no == ctr) {
        pSt->Equip_set_no--;
      }
      ctr++;
    } while (ctr < pG->Max_item_num);
    pG->Item_work[ctr - 1].Id = 0;
    pG->Item_work[ctr - 1].Num = 0;
    pG->Item_work[ctr - 1].Size = 0;
  }
}

void Shift_item(ulong type) {
  GLOBAL *pG;
  STATUS *pSt;
  ulong i;

  pG = &G;
  pSt = &St;
  if (type == 1) {
    i = pG->Max_item_num - 2;
    do {
      i--;
      pG->Item_work[i + 2].Id = pG->Item_work[i].Id;
      pG->Item_work[i + 2].Num = pG->Item_work[i].Num;
      pG->Item_work[i + 2].Size = pG->Item_work[i].Size;
    } while (i != 0);
    if (pSt->Equip_item_no >= pG->Max_item_num - 2 || pSt->Equip_item_no == 0x80) {
      pSt->Equip_item_no = 0x80;
      pSt->Equip_item_id = 0;
    } else {
      pSt->Equip_item_no += 2;
    }
  } else {
    i = 0;
    do {
      pG->Item_work[i].Id = pG->Item_work[i + 2].Id;
      pG->Item_work[i].Num = pG->Item_work[i + 2].Num;
      pG->Item_work[i].Size = pG->Item_work[i + 2].Size;
    } while (++i < pG->Max_item_num - 2);
    Set_iwork(pG->Max_item_num - 1, 0, 0, 0);
    Set_iwork(pG->Max_item_num - 2, 0, 0, 0);
    if (pSt->Equip_item_no < 2 || pSt->Equip_item_no == 0x80) {
      pSt->Equip_item_no = 0x80;
      pSt->Equip_item_id = 0;
    } else {
      pSt->Equip_item_no -= 2;
    }
  }
}

void Set_item(ulong id, ulong num, ulong *adr) {
  ulong work_no;

  work_no = Search_item(0);
  if (id != 19 && id >= 14 && id < 20) {
    Shift_item(1);
    Set_iwork(0, id, num, 1);
    Set_iwork(1, id, num, 2);
  } else {
    Set_iwork(work_no, id, num, 0);
  }
}

void St_pltex_operation(ulong type) {
}

ulong Tama_ck_i(ulong id) {
  DEBUG_PRINT("equip id %d", G.Item_work[St.Equip_item_no].Id);
  if (id == 18 && Flg_ck(&G.Weapon_mugen, 18)) {
    G.Status_flg |= STAT_MUGEN_USED;
  }
  if (id == 15 && G.Item_work[St.Equip_item_no].Num == 0xff) {
    G.Status_flg |= STAT_MUGEN_USED;
    return 1;
  }
  if (id == 17 && G.Item_work[St.Equip_item_no].Num == 0xff) {
    G.Status_flg |= STAT_MUGEN_USED;
    return 1;
  }
  if (St.Equip_item_no != 0x80 && Flg_ck(&G.Weapon_mugen, id)) {
    return 1;
  }
  if (id == 14) {
    if (St.Equip_item_no != 0x80) {
      if (G.Item_work[St.Equip_item_no].Num >= 3) {
        return 1;
      }
    }
    return 0;
  } else {
    if (St.Equip_item_no != 0x80) {
      if (G.Item_work[St.Equip_item_no].Num != 0) {
        return 1;
      }
    }
    return 0;
  }
}

ulong Tama_decrease_i(ulong id, ulong flag) {
  ulong item_no;
  ulong num;

  item_no = St.Equip_item_no;
  num = G.Item_work[item_no].Num;
  if (Flg_ck(&G.Weapon_mugen, id)) {
    return 1;
  }
  if (num == 0xff) {
    return 1;
  }
  if (id == 15 || id == 18) {
    if (++St.Machinegun_trg < 8) {
      return 1;
    }
    St.Machinegun_trg = 0;
    if (num == 0) {
      return 0;
    }
    Set_iwork_num(item_no, --num);
  }
  if (id == 16) {
    if (++St.Machinegun_trg < 8) {
      return 1;
    }
    St.Machinegun_trg = 0;
    if (num == 0) {
      return 0;
    }
    Set_iwork_num(item_no, --num);
  }
  if (id == 14) {
    if (flag) {
      num -= 2;
    } else {
      num -= 1;
    }
    Set_iwork_num(item_no, num);
  } else {
    if (num == 0) {
      return 0;
    }
    Set_iwork_num(item_no, --num);
  }
  return 1;
}

uchar Tama_reload_ck(void) {
  ITEM_MIX_DATA *tbl_ptr;
  long n;

  tbl_ptr = Item_data_tbl[G.Item_work[St.Equip_item_no].Id].Item_mix_data;
  n = Search_item_id(tbl_ptr->Object_item_id);
  DEBUG_PRINT("bullet item no %d", n);
  if (St.Equip_item_id == 0x11) {
    return 0;
  }
  if (n >= 0) {
    return 1;
  }
  return 0;
}

void Tama_reload(void) {
  ITEM_MIX_DATA *tbl_ptr;
  ulong max;
  long i;

  tbl_ptr = Item_data_tbl[G.Item_work[St.Equip_item_no].Id].Item_mix_data;
  max = Item_data_tbl[G.Item_work[St.Equip_item_no].Id].Item_max;
  i = Search_item_id(tbl_ptr->Object_item_id);
  max = max;
  if (G.Item_work[i].Num > max) {
    G.Item_work[i].Num -= (uchar)max;
  } else {
    max = G.Item_work[i].Num;
    G.Item_work[i].Id = 0;
    Sort_item();
  }
  Set_iwork_num(St.Equip_item_no, G.Item_work[St.Equip_item_no].Num + max);
  DEBUG_PRINT("reload %d", (ulong)G.Item_work[St.Equip_item_no].Num);
}

void Check_cursol_distance(ulong type) {
  STATUS *pSt;
  ulong size;

  pSt = &St;
  if (type) {
    size = G.Item_work[pSt->Icursol_sub].Size;
    if (pSt->Icursol_main % 2) {
      if (size) {
        pSt->Add_cp_x0 = -2;
      } else if (pSt->Icursol_sub % 2) {
        pSt->Add_cp_x0 = 0;
      } else {
        pSt->Add_cp_x0 = -4;
      }
    } else if (size) {
      pSt->Add_cp_x0 = 2;
    } else if (pSt->Icursol_sub % 2) {
      pSt->Add_cp_x0 = 4;
    } else {
      pSt->Add_cp_x0 = 0;
    }
    if ((uchar)pSt->Icursol_main > pSt->Icursol_sub) {
      pSt->Add_cp_y0 = ((pSt->Icursol_sub >> 1) - (pSt->Icursol_main >> 1)) * 3;
    } else {
      pSt->Add_cp_y0 = -((pSt->Icursol_main >> 1) - (pSt->Icursol_sub >> 1)) * 3;
    }
  } else {
    size = G.Item_work[pSt->Icursol_main].Size;
    if (pSt->Icursol_main % 2) {
      if (size) {
        if (pSt->Icursol_sub % 2) {
          pSt->Add_cp_x1 = -2;
        } else {
          pSt->Add_cp_x1 = 2;
        }
      } else if (pSt->Icursol_sub % 2) {
        pSt->Add_cp_x1 = 0;
      } else {
        pSt->Add_cp_x1 = 4;
      }
    } else if (size) {
      if (pSt->Icursol_sub % 2) {
        pSt->Add_cp_x1 = -2;
      } else {
        pSt->Add_cp_x1 = 2;
      }
    } else if (pSt->Icursol_sub % 2) {
      pSt->Add_cp_x1 = -4;
    } else {
      pSt->Add_cp_x1 = 0;
    }
    if ((uchar)pSt->Icursol_main > pSt->Icursol_sub) {
      pSt->Add_cp_y1 = ((pSt->Icursol_main >> 1) - (pSt->Icursol_sub >> 1)) * 3;
    } else {
      pSt->Add_cp_y1 = -((pSt->Icursol_sub >> 1) - (pSt->Icursol_main >> 1)) * 3;
    }
  }
}
