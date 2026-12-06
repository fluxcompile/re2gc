#include "debug_print.h"
#include "byteorder.h"
#include "em_sub.h"
#include "gc_misc.h"
#include "gxt.h"
#include "libgte.h"
#include "main.h"
#include "pad.h"
#include "sound.h"
#include "spr.h"
#include "status.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

typedef struct MAP_DOOR {
  uchar Key_no;             /* 0x0 */
  uchar Map_no;             /* 0x1 */
  uchar Uv;                 /* 0x2 */
  uchar Flg;                /* 0x3 */
  short X;                  /* 0x4 */
  short Y;                  /* 0x6 */
} MAP_DOOR;

ulong Check_room_no(ulong map_no, ulong room);
void St_init_disp_map(void);
void St_disp_map(void);
void St_disp_map_view(void);
void St_menu1_map(void);
void St_map_view_exit(void);
void St_menu0_select(void);
void St_menu0_item(void);
void St_menu0_map(void);
void St_menu0_file(void);

#pragma cplusplus on
extern "C" {
uchar St_menu1_type;
long St_map_clut;
RECT St_map_rect;
}
#pragma cplusplus off

extern uchar map_up_floor[24];
extern uchar map_down_floor[24];
extern MAP_DOOR Map_door_tbl[14];
extern uchar Map_char_tbl[2][4];

void move_file_tag(ulong Dir);
void St_com_use_equip(void);
void St_com_mix(void);
void St_com_inspect(void);
long Mess_set(ulong Pos_xy, ushort Attr, ulong Mess_no, ulong Stop_data);

#define FMODEL (St.Fmodel)
#define FILE_TS_BUF (BG_ADR + 0x8000)

void St_init00(void) {
  static STATUS *pSt = &St;

  switch (pCtcb->Sub_rtn) {
    case 0:
      Pad_mode_select(1);
      pSt = &St;
      pSt->Main_rtn = 1;
      pSt->Sub_rtn0 = 3;
      pSt->Mixed_id = 0;
      pSt->Mixed_pix_no = 0;
#ifndef CLAIRE
      if (G.Status_flg & STAT_ROOKIE) {
        File_data[23].Page_max = 2;
        if (Flg_ck(G.Common_flg, 0xf)) {
          File_data[23].Page_max = 3;
        }
        if (Flg_ck(G.Map_flg, 0x40)) {
          File_data[23].Page_max = 5;
        }
        if (Flg_ck(G.Map_flg, 0x3c)) {
          File_data[23].Page_max = 6;
        }
        if (Flg_ck(G.Map_flg, 0x4f)) {
          File_data[23].Page_max = 8;
        }
        if (Flg_ck(G.Map_flg, 0x5a)) {
          File_data[23].Page_max = 9;
        }
        if (Flg_ck(G.Map_flg, 0x69)) {
          File_data[23].Page_max = 11;
        }
        if (Flg_ck(G.Item_flg2, 0x2b)) {
          File_data[23].Page_max = 12;
        }
        if (Flg_ck(G.Scenario_flg, 0x24)) {
          File_data[23].Page_max = 14;
        }
      }
#else
      if (G.Status_flg & STAT_ROOKIE) {
        File_data[24].Page_max = 2;
        if (Flg_ck(G.Common_flg, 0)) {
          File_data[24].Page_max = 4;
        }
        if (Flg_ck(G.Map_flg, 0x40)) {
          File_data[24].Page_max = 6;
        }
        if (Flg_ck(G.Map_flg, 0x4f)) {
          File_data[24].Page_max = 9;
        }
        if (Flg_ck(G.Item_flg2, 0x2b)) {
          File_data[24].Page_max = 10;
        }
        if (Flg_ck(G.Scenario_flg, 0x43)) {
          File_data[24].Page_max = 14;
        }
      }
#endif
      Fade_set(0x200, -0x1800, 7, 1);
      pCtcb->Sub_rtn = 1;
      Task_sleep(1);
      break;
    case 1:
      St_disp_itemlist();
      St_disp_num();
      St_disp_equip();
      Check_pl_life();
      St_disp_ECG();
      St_disp_face();
      St_disp_message();
      St_disp_menu0();
      St_disp_name(16, 175, 2, G.Item_work[pSt->Icursol_main].Id);
      St_disp_cursol0(G.Item_work[pSt->Icursol_main].Size);
      if (!Fade_status(0)) {
        Task_sleep(1);
        return;
      }
      pCtcb->Sub_rtn = 0;
      break;
  }
}

void (*Status_menu0_proc_tbl[6])(void) = {St_fade_out_set, St_fade_out_wait, St_menu0_select, St_menu0_item,
                                          St_menu0_map, St_menu0_file};

void St_main00(void) {
  (*Status_menu0_proc_tbl[St.Sub_rtn0])();
  if (!pCtcb->Stop) {
    St_disp_itemlist();
    St_disp_num();
    St_disp_equip();
    Check_pl_life();
    St_disp_ECG();
    St_disp_face();
    St_disp_message();
    St_disp_menu0();
  }
}

void St_menu0_select(void) {
  STATUS *pSt;
  GLOBAL *pG;
  ulong c_old;

  pSt = &St;
  pG = &G;
  c_old = pSt->Mcursol0;
  pSt->Exit_flg = 1;
  if (G.System_flg & SYS_PAD_REPEAT) {
    if ((pG->Padd1 & PADD_RIGHT) && pSt->Mcursol0 < 3) {
      pSt->Mcursol0++;
    }
    if ((pG->Padd1 & PADD_LEFT) && pSt->Mcursol0) {
      pSt->Mcursol0--;
    }
    if (c_old != pSt->Mcursol0) {
      Snd_se_stad(0x4040000, 0);
    }
  }
  if (pG->Key_trg & KEY_CONFIRM) {
    switch (pSt->Mcursol0) {
      case 0:
      case 1:
      case 2:
        pSt->Sub_rtn0 = 5 - pSt->Mcursol0;
        pSt->Sub_rtn1 = 0;
        pSt->Sub_rtn2 = 0;
        pSt->Sub_rtn3 = 0;
        pSt->Sub_rtn4 = 0;
        pSt->Sub_rtn5 = 0;
        pSt->Sub_rtn6 = 0;
        pSt->Icursol_main = 0;
        Snd_se_stad(0x4060000, 0);
        break;
      case 3:
        pSt->Sub_rtn0 = 0;
        Snd_se_stad(0x4050000, 0);
        break;
    }
  }
  if (pG->Key_trg & KEY_CANCEL) {
    Snd_se_stad(0x4050000, 0);
    pSt->Sub_rtn0 = 0;
  }
  if ((G.Key_trg & KEY_STATUS) && St.Exit_flg == 1) {
    Snd_se_stad(0x4050000, 0);
    St.Sub_rtn0 = 0;
  }
}

void St_menu0_item(void) {
  STATUS *pSt;
  GLOBAL *pG;
  ulong c_old;
  ulong flg;
  ulong tmp;

  pSt = &St;
  pG = &G;
  switch (pSt->Sub_rtn1) {
    case 0:
      c_old = pSt->Icursol_main;
      pSt->Exit_flg = 1;
      if (G.System_flg & SYS_PAD_REPEAT) {
        if ((pG->Padd1 & PADD_RIGHT) && pSt->Icursol_main < pG->Max_item_num - 1) {
          if (pG->Item_work[pSt->Icursol_main].Size == 1 && pSt->Icursol_main < pG->Max_item_num - 2) {
            pSt->Icursol_main++;
          }
          pSt->Icursol_main++;
        }
        if ((pG->Padd1 & PADD_LEFT) && pSt->Icursol_main != 0 && pSt->Icursol_main != 10) {
          if (pG->Item_work[pSt->Icursol_main].Size == 2) {
            if (pSt->Icursol_main == 1) {
              pSt->Icursol_main++;
            } else {
              pSt->Icursol_main--;
            }
          }
          pSt->Icursol_main--;
        }
        if (pG->Padd1 & PADD_DOWN) {
          if (pSt->Icursol_main < pG->Max_item_num - 2) {
            pSt->Icursol_main += 2;
          } else if (pSt->Icursol_main == 10) {
            pSt->Icursol_main = 1;
          }
        }
        if (pG->Padd1 & PADD_UP) {
          if (pSt->Icursol_main == 10) {
            pSt->Sub_rtn0 = 2;
            Snd_se_stad(0x4050000, 0);
            goto name;
          } else if (pSt->Icursol_main > 1) {
            pSt->Icursol_main -= 2;
          } else {
            pSt->Icursol_main = 10;
          }
        }
        if (c_old != pSt->Icursol_main) {
          Snd_se_stad(0x4040000, 0);
        }
      }
      if ((pG->Key_trg & KEY_CONFIRM) && pG->Item_work[pSt->Icursol_main].Id) {
        St_menu1_type = 0;
        if (pG->Item_work[pSt->Icursol_main].Id < 0x14) {
          if (pG->Item_work[pSt->Icursol_main].Id == 4) {
            if (Flg_ck(G.Common_flg, 0x7e)) {
              flg = 2;
            } else {
              flg = 0;
            }
            St_init_disp_menu1(flg + 1, 1);
            St_menu1_type = 1;
          } else {
            St_init_disp_menu1(1, 0);
          }
        } else {
          St_init_disp_menu1(0, 0);
        }
        Snd_se_stad(0x4060000, 0);
        pSt->Sub_rtn1 = 3;
        pSt->Menu1_pos_x += 65;
        pSt->Sub_rtn2 = 0;
      } else if (pG->Key_trg & KEY_CANCEL) {
        Snd_se_stad(0x4050000, 0);
        pSt->Sub_rtn0 = 2;
      } else if ((G.Key_trg & KEY_STATUS) && St.Exit_flg == 1) {
        Snd_se_stad(0x4050000, 0);
        St.Sub_rtn0 = 0;
      }
    name:
      St_disp_name(16, 175, 2, pG->Item_work[pSt->Icursol_main].Id);
      break;
    case 1:
      pSt->Exit_flg = 1;
      if (G.System_flg & SYS_PAD_REPEAT) {
        if (St_menu1_type) {
          if (pG->Padd1 & PADD_DOWN) {
            if (pSt->Mcursol1) {
              pSt->Mcursol1--;
            } else {
              pSt->Mcursol1 = 3;
            }
          }
          if (pG->Padd1 & PADD_UP) {
            if (pSt->Mcursol1 == 3) {
              pSt->Mcursol1 = 0;
            } else {
              pSt->Mcursol1++;
            }
          }
          if (pG->Padd1 & (PADD_DOWN | PADD_UP)) {
            Snd_se_stad(0x4040000, 0);
          }
        } else {
          if (pG->Padd1 & PADD_DOWN) {
            if (pSt->Mcursol1 == 1) {
              pSt->Mcursol1 = 3;
            } else {
              pSt->Mcursol1--;
            }
          }
          if (pG->Padd1 & PADD_UP) {
            if (pSt->Mcursol1 == 3) {
              pSt->Mcursol1 = 1;
            } else {
              pSt->Mcursol1++;
            }
          }
          if (pG->Padd1 & (PADD_DOWN | PADD_UP)) {
            Snd_se_stad(0x4040000, 0);
          }
        }
      }
      if (pG->Key_trg & KEY_CONFIRM) {
        pSt->Sub_rtn1 = 2;
        pSt->Sub_rtn2 = pSt->Mcursol1;
        pSt->Sub_rtn3 = 0;
        pSt->Icursol_sub = pSt->Icursol_main;
        Snd_se_stad(0x4060000, 0);
      } else if (pG->Key_trg & KEY_CANCEL) {
        pSt->Sub_rtn1 = 4;
        pSt->Sub_rtn2 = 0;
        Snd_se_stad(0x4050000, 0);
      }
      St_disp_menu1(St_menu1_type);
      break;
    case 2:
      St_disp_menu1(St_menu1_type);
      switch (pSt->Sub_rtn2) {
        case 0:
          if (Flg_ck(G.Common_flg, 0x7e)) {
            Flg_off(G.Common_flg, 0x7e);
            tmp = 0;
          } else {
            Flg_on(G.Common_flg, 0x7e);
            tmp = 2;
          }
          St_init_disp_menu1(tmp + 1, 1);
          pSt->Mcursol1 = 0;
          pSt->Sub_rtn1 = 1;
          pSt->Sub_rtn2 = 0;
          break;
        case 1:
          St_com_mix();
          break;
        case 2:
          St_com_inspect();
          break;
        case 3:
          St_com_use_equip();
          break;
      }
      break;
    case 3:
      if (pSt->Sub_rtn2++ > 3) {
        pSt->Sub_rtn1 = 1;
        pSt->Sub_rtn2 = 0;
      }
      pSt->Menu1_pos_x -= 13;
      St_disp_menu1(St_menu1_type);
      break;
    case 4:
      if (pSt->Sub_rtn2++ > 3) {
        pSt->Sub_rtn1 = 0;
        pSt->Sub_rtn2 = 0;
      }
      pSt->Menu1_pos_x += 13;
      St_disp_menu1(St_menu1_type);
      break;
  }
  if (!pCtcb->Stop) {
    St_disp_cursol0(pG->Item_work[pSt->Icursol_main].Size);
  }
}

void St_com_use_equip(void) {
  STATUS *pSt;
  GLOBAL *pG;
  long sw;

  pSt = &St;
  pG = &G;
  pSt->Exit_flg = 0;
  if (pG->Item_work[pSt->Icursol_main].Id < 0x14) {
    pSt->Sub_rtn1 = 4;
    pSt->Sub_rtn2 = 0;
    if (pSt->Equip_item_no == pSt->Icursol_main) {
      pSt->Equip_item_no = 0x80;
      pSt->Equip_item_id = 0;
      return;
    } else {
      pSt->Equip_item_no = pSt->Icursol_main;
      pSt->Equip_item_id = pG->Item_work[pSt->Icursol_main].Id;
    }
    return;
  }
  switch (pSt->Sub_rtn3) {
    case 0:
      if (pG->Item_work[pSt->Icursol_main].Id < 0x1e) {
        Mess_set(0xaf0010, 0xe400, 5, 0);
        pSt->Sub_rtn3 = 1;
        break;
      }
      sw = pG->Item_work[pSt->Icursol_main].Id - 0x23;
      switch (sw) {
        case 0:
          pG->Cure_cnt++;
          pSt->Add_life = pG->Player_Max_life;
        heal:
          pSt->Recover_type = 1;
          pSt->Sub_rtn3 = 4;
          break;
        case 3:
          pSt->Add_life = pG->Player_Max_life >> 2;
          goto heal;
        case 5:
          pSt->Add_life = 0;
          pG->Player_Poison_timer = 0;
          pSt->Recover_type = 2;
          pSt->Sub_rtn3 = 4;
          break;
        case 6:
          pSt->Add_life = pG->Player_Max_life >> 1;
          goto heal;
        case 7:
          pSt->Add_life = pG->Player_Max_life;
          goto heal;
        case 8:
          pSt->Add_life = pG->Player_Max_life >> 2;
          goto heal_cure;
        case 9:
          pSt->Add_life = pG->Player_Max_life;
          goto heal;
        case 10:
          pSt->Add_life = pG->Player_Max_life >> 1;
          goto heal_cure;
        case 11:
          pSt->Add_life = pG->Player_Max_life;
        heal_cure:
          pG->Player_Poison_timer = 0;
          pSt->Recover_type = 3;
          pSt->Sub_rtn3 = 4;
          break;
        default:
          if (Flg_ck(G.Use_flg, pG->Item_work[pSt->Icursol_main].Id)) {
            pSt->Sub_rtn3 = 3;
            break;
          }
          Mess_set(0xaf0010, 0xe400, 7, 0);
          pSt->Sub_rtn3 = 1;
          break;
      }
      break;
    case 1:
      if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
        pSt->Sub_rtn1 = 4;
        pSt->Sub_rtn2 = 0;
      }
      break;
    case 2:
      Set_iwork(pSt->Icursol_main, 0, 0, 0);
      pSt->Sub_rtn2 = 1;
      pSt->Sub_rtn3 = 2;
      pSt->Sub_rtn4 = pSt->Sub_rtn5 = 0;
      break;
    case 3:
      pG->Use_id = pG->Item_work[pSt->Icursol_main].Id;
      pSt->Sub_rtn0 = 0;
      break;
    case 4:
      if (!pSt->Recover_type) {
        pSt->Sub_rtn3 = 2;
        pG->Player_Status_flg &= ~0x1000;
        pG->Player_Life += pSt->Add_life;
        if (pG->Player_Life >= pG->Player_Max_life) {
          pG->Player_Life = pG->Player_Max_life;
        }
      }
      break;
  }
}

void St_com_mix(void) {
  STATUS *pSt;
  GLOBAL *pG;
  ulong id_m;
  ulong id_s;
  ulong limit;
  long sort_no;
  long tmp;
  ulong c_old;

  pSt = &St;
  pG = &G;
  id_m = pG->Item_work[pSt->Icursol_main].Id;
  id_s = pG->Item_work[pSt->Icursol_sub].Id;
  limit = pG->Item_work[pSt->Icursol_main].Num + pG->Item_work[pSt->Icursol_sub].Num;
  pSt->Exit_flg = 0;
  switch (pSt->Sub_rtn3) {
    case 0:
      c_old = pSt->Icursol_sub;
      if (G.System_flg & SYS_PAD_REPEAT) {
        if ((pG->Padd1 & PADD_RIGHT) && pSt->Icursol_sub < pG->Max_item_num - 1) {
          if (pG->Item_work[pSt->Icursol_sub].Size == 1) {
            pSt->Icursol_sub++;
          }
          pSt->Icursol_sub++;
        }
        if ((pG->Padd1 & PADD_LEFT) && pSt->Icursol_sub != 0 && pSt->Icursol_sub != 10) {
          if (pG->Item_work[pSt->Icursol_sub].Size == 2) {
            if (pSt->Icursol_sub == 1) {
              pSt->Icursol_sub++;
            } else {
              pSt->Icursol_sub--;
            }
          }
          pSt->Icursol_sub--;
        }
        if (pG->Padd1 & PADD_DOWN) {
          if (pSt->Icursol_sub < pG->Max_item_num - 2) {
            pSt->Icursol_sub += 2;
          } else if (pSt->Icursol_sub == 10) {
            pSt->Icursol_sub = 1;
          }
        }
        if ((pG->Padd1 & PADD_UP) && pSt->Icursol_sub != 10) {
          if (pSt->Icursol_sub > 1) {
            pSt->Icursol_sub -= 2;
          } else {
            pSt->Icursol_sub = 10;
          }
        }
        if (c_old != pSt->Icursol_sub) {
          Snd_se_stad(0x4040000, 0);
        }
      }
      if (pG->Key_trg & KEY_CONFIRM) {
        if (pSt->Sub_rtn3 = Check_item_mix()) {
          Snd_se_stad(0x4060000, 0);
        } else {
          Snd_se_stad(0x4070000, 0);
        }
      } else if (pG->Key_trg & KEY_CANCEL) {
        Snd_se_stad(0x4050000, 0);
        pSt->Sub_rtn1 = 1;
        pSt->Sub_rtn2 = 0;
        pSt->Sub_rtn3 = 0;
      }
      St_disp_cursol1(pG->Item_work[pSt->Icursol_sub].Size);
      St_disp_name(16, 175, 2, pG->Item_work[pSt->Icursol_sub].Id);
      break;
    case 1:
      if (pSt->Sub_rtn4++ < 10) {
        pSt->X0 += pSt->Add_cp_x0;
        pSt->Y0 += pSt->Add_cp_y0;
        pSt->X1 += pSt->Add_cp_x1;
        pSt->Y1 += pSt->Add_cp_y1;
        St_disp_cursol1(pG->Item_work[pSt->Icursol_sub].Size);
      } else {
        if (pSt->Sub_rtn5) {
          pSt->Icursol_main = pSt->Icursol_sub;
        }
        pSt->X0 = pSt->Y0 = pSt->X1 = pSt->Y1 = 0;
        pSt->Add_cp_x0 = pSt->Add_cp_y0 = pSt->Add_cp_x1 = pSt->Add_cp_y1 = 0;
        pSt->Sub_rtn3++;
        pSt->Sub_rtn4 = 0;
        pSt->Sub_rtn5 = 0;
      }
      break;
    case 2:
      if (++pSt->Sub_rtn4 >= 4) {
        sort_no = Search_item(0);
        if (sort_no < 0 || sort_no >= 9 || sort_no >= pG->Max_item_num - (tmp = Search_item(1))) {
          goto close;
        }
        pG->Item_work[sort_no].Id = pG->Item_work[sort_no + 1].Id;
        pG->Item_work[sort_no].Num = pG->Item_work[sort_no + 1].Num;
        pG->Item_work[sort_no].Size = pG->Item_work[sort_no + 1].Size;
        pSt->Sub_rtn4 = 0;
        if (pSt->Equip_item_no == sort_no + 1) {
          pSt->Equip_item_no--;
        }
        Set_iwork(sort_no + 1, 0, 0, 0);
      }
      if (pSt->Sub_rtn5) {
      close:
        pSt->Sub_rtn1 = 4;
        pSt->Sub_rtn2 = pSt->Sub_rtn3 = pSt->Sub_rtn4 = pSt->Sub_rtn5 = 0;
      }
      break;
    case 3:
      if (pSt->Sub_rtn4++ == 0) {
        Mess_set(0xaf0010, 0xe400, 2, 0);
      } else if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
        pSt->Sub_rtn1 = pSt->Sub_rtn2 = pSt->Sub_rtn3 = pSt->Sub_rtn4 = 0;
      }
      break;
    case 4:
      pG->Item_work[pSt->Icursol_main].Id = pSt->Mixed_id;
      pG->Item_work[pSt->Icursol_main].Num = Item_data_tbl[pSt->Mixed_id].Item_max;
      if (pSt->Icursol_main == pSt->Equip_item_no) {
        pSt->Equip_item_id = pSt->Mixed_id;
      }
      if (pSt->Icursol_sub == pSt->Equip_item_no) {
        pSt->Equip_item_no = pSt->Icursol_main;
        pSt->Equip_item_id = pSt->Mixed_id;
      }
      Set_iwork(pSt->Icursol_sub, 0, 0, 0);
      pSt->Sub_rtn3 = 1;
      pSt->Sub_rtn4 = pSt->Sub_rtn5 = 0;
      Check_cursol_distance(0);
      break;
    case 5:
      if (pG->Item_work[pSt->Icursol_main].Num == Item_data_tbl[id_m].Item_max &&
          pG->Item_work[pSt->Icursol_main].Id < 20) {
        pSt->Sub_rtn3 = 3;
        pSt->Sub_rtn4 = 0;
        break;
      }
      if (pG->Item_work[pSt->Icursol_main].Id == 15 && pG->Item_work[pSt->Icursol_main].Num == 255) {
        pSt->Sub_rtn3 = 3;
        pSt->Sub_rtn4 = 0;
        break;
      }
      if (Item_data_tbl[id_m].Item_max >= limit) {
        Set_iwork_num(pSt->Icursol_main, limit);
        Set_iwork(pSt->Icursol_sub, 0, 0, 0);
      } else {
        Set_iwork_num(pSt->Icursol_main, Item_data_tbl[id_m].Item_max);
        pG->Item_work[pSt->Icursol_sub].Num = limit - Item_data_tbl[id_m].Item_max;
      }
      pSt->Sub_rtn3 = 1;
      pSt->Sub_rtn4 = pSt->Sub_rtn5 = 0;
      Check_cursol_distance(0);
      break;
    case 6:
      if (pG->Item_work[pSt->Icursol_sub].Num >= Item_data_tbl[id_s].Item_max &&
          pG->Item_work[pSt->Icursol_sub].Id < 20) {
        pSt->Sub_rtn3 = 3;
        pSt->Sub_rtn4 = 0;
        break;
      }
      if (pG->Item_work[pSt->Icursol_sub].Id == 15 && pG->Item_work[pSt->Icursol_sub].Num == 255) {
        pSt->Sub_rtn3 = 3;
        pSt->Sub_rtn4 = 0;
        break;
      }
      if (Item_data_tbl[id_s].Item_max >= limit) {
        Set_iwork_num(pSt->Icursol_sub, limit);
        Set_iwork(pSt->Icursol_main, 0, 0, 0);
      } else {
        Set_iwork_num(pSt->Icursol_sub, Item_data_tbl[id_s].Item_max);
        pG->Item_work[pSt->Icursol_main].Num = limit - Item_data_tbl[id_s].Item_max;
      }
      pSt->Sub_rtn3 = 1;
      pSt->Sub_rtn4 = 0;
      pSt->Sub_rtn5 = 1;
      Check_cursol_distance(1);
      break;
    case 7:
      tmp = pG->Item_work[pSt->Icursol_main].Id;
      pG->Item_work[pSt->Icursol_main].Id = pG->Item_work[pSt->Icursol_sub].Id - 15;
      if (pSt->Equip_item_no == pSt->Icursol_main) {
        pSt->Equip_item_id = pG->Item_work[pSt->Icursol_main].Id;
      }
      pG->Item_work[pSt->Icursol_sub].Id = tmp + 15;
      tmp = pG->Item_work[pSt->Icursol_main].Num;
      pG->Item_work[pSt->Icursol_main].Num = pG->Item_work[pSt->Icursol_sub].Num;
      pG->Item_work[pSt->Icursol_sub].Num = tmp;
      if (!pG->Item_work[pSt->Icursol_sub].Num) {
        Set_iwork(pSt->Icursol_sub, 0, 0, 0);
      }
      pSt->Sub_rtn3 = 1;
      pSt->Sub_rtn4 = pSt->Sub_rtn5 = 0;
      Check_cursol_distance(0);
      break;
    case 8:
      tmp = pG->Item_work[pSt->Icursol_sub].Id;
      pG->Item_work[pSt->Icursol_sub].Id = pG->Item_work[pSt->Icursol_main].Id - 15;
      if (pSt->Equip_item_no == pSt->Icursol_sub) {
        pSt->Equip_item_id = pG->Item_work[pSt->Icursol_sub].Id;
      }
      pG->Item_work[pSt->Icursol_main].Id = tmp + 15;
      tmp = pG->Item_work[pSt->Icursol_main].Num;
      pG->Item_work[pSt->Icursol_main].Num = pG->Item_work[pSt->Icursol_sub].Num;
      pG->Item_work[pSt->Icursol_sub].Num = tmp;
      if (!pG->Item_work[pSt->Icursol_main].Num) {
        Set_iwork(pSt->Icursol_main, 0, 0, 0);
      }
      pSt->Sub_rtn3 = 1;
      pSt->Sub_rtn4 = pSt->Sub_rtn5 = 0;
      Check_cursol_distance(1);
      break;
    case 9:
      if (pG->Item_work[pSt->Icursol_sub].Id == 0x24) {
        tmp = 25;
      }
      if (pG->Item_work[pSt->Icursol_sub].Id == 0x25) {
        tmp = 26;
      }
      if (pG->Item_work[pSt->Icursol_main].Num <= 6) {
        pG->Item_work[pSt->Icursol_main].Id = tmp;
        Set_iwork(pSt->Icursol_sub, 0, 0, 0);
      } else {
        pG->Item_work[pSt->Icursol_main].Num -= 6;
        pG->Item_work[pSt->Icursol_sub].Id = tmp;
        pG->Item_work[pSt->Icursol_sub].Num = 6;
      }
      Check_cursol_distance(0);
      pSt->Sub_rtn3 = 1;
      pSt->Sub_rtn4 = pSt->Sub_rtn5 = 0;
      break;
    case 10:
      if (pG->Item_work[pSt->Icursol_main].Id == 0x24) {
        tmp = 25;
      }
      if (pG->Item_work[pSt->Icursol_main].Id == 0x25) {
        tmp = 26;
      }
      if (pG->Item_work[pSt->Icursol_sub].Num <= 6) {
        pG->Item_work[pSt->Icursol_sub].Id = tmp;
        Set_iwork(pSt->Icursol_main, 0, 0, 0);
      } else {
        pG->Item_work[pSt->Icursol_sub].Num -= 6;
        pG->Item_work[pSt->Icursol_main].Id = tmp;
        pG->Item_work[pSt->Icursol_main].Num = 6;
      }
      Check_cursol_distance(0);
      pSt->Sub_rtn3 = 1;
      pSt->Sub_rtn4 = pSt->Sub_rtn5 = 0;
      break;
    case 11:
      if (pSt->Sub_rtn4 == 0) {
        Mess_set(0xaf0010, 0xe400, 11, 0);
        pSt->Sub_rtn4++;
      } else if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
        if (!(Moji.Mess_flg & MESSF_SEL_NO)) {
          pSt->Sub_rtn3 = 4;
        } else {
          pSt->Sub_rtn3 = pSt->Sub_rtn4 = pSt->Sub_rtn5 = 0;
        }
      }
      St_disp_cursol1(pG->Item_work[pSt->Icursol_sub].Size);
      break;
  }
}

void St_com_inspect(void) {
  STATUS *pSt;
  ulong id;
  ulong mess_no;

  pSt = &St;
  id = G.Item_work[pSt->Icursol_main].Id;
  mess_no = id + 0x10;
  pSt->Exit_flg = 0;
  switch (pSt->Sub_rtn3) {
    case 0:
      if (!St_item_tim_load(G.Item_work[pSt->Icursol_main].Id, BG_ADR + 0x8000)) {
        return;
      }
      St_init_disp_frame(0);
      St_init_disp_itp(0);
      pSt->Frame_pos_y = 258;
      pSt->Sub_rtn3++;
      pSt->Sub_rtn4 = 0;
    case 1:
      pSt->Message_pos_x -= 12;
    case 2:
      if (++pSt->Sub_rtn4 > 4) {
        pSt->Sub_rtn3++;
        pSt->Sub_rtn4 = 0;
      }
      pSt->Message_pos_x += 6;
      pSt->Message_pos_y += 8;
      pSt->Menu1_pos_x += 8;
      pSt->Sub_pos_x -= 6;
      break;
    case 3:
      if (++pSt->Sub_rtn4 > 6) {
        pSt->Sub_rtn3++;
        pSt->Sub_rtn4 = 0;
      }
      pSt->Frame_pos_y -= 15;
      break;
    case 4:
      pSt->Frame_pos_y -= 15;
      pSt->Message_pos_x -= 12;
    case 5:
      if (++pSt->Sub_rtn4 > 4) {
        pSt->Sub_rtn3++;
        pSt->Sub_rtn4 = 0;
      }
      pSt->Message_pos_x += 6;
      pSt->Message_pos_y -= 8;
      break;
    case 6:
      if (++pSt->Sub_rtn4 > 8) {
        Mess_set(0xaf0010, 0xe400, mess_no, 0);
        pSt->Sub_rtn3++;
      }
      break;
    case 7:
      if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
        Snd_se_stad(0x4050000, 0);
        Flg_on(G.Item_c_flg, Item_data_tbl[id].Item_attribute);
        pSt->Sub_rtn3 = 8;
        pSt->Sub_rtn4 = 0;
      }
      break;
    case 8:
      pSt->Message_pos_x -= 12;
    case 9:
      if (++pSt->Sub_rtn4 > 4) {
        pSt->Sub_rtn3++;
        pSt->Sub_rtn4 = 0;
      }
      pSt->Message_pos_x += 6;
      pSt->Message_pos_y += 8;
      break;
    case 10:
      if (++pSt->Sub_rtn4 > 6) {
        pSt->Sub_rtn3++;
        pSt->Sub_rtn4 = 0;
      }
      pSt->Frame_pos_y += 15;
      break;
    case 11:
      pSt->Frame_pos_y += 15;
      pSt->Message_pos_x -= 12;
    case 12:
      if (++pSt->Sub_rtn4 > 4) {
        pSt->Sub_rtn3++;
        pSt->Sub_rtn4 = 0;
      }
      pSt->Message_pos_x += 6;
      pSt->Message_pos_y -= 8;
      pSt->Sub_pos_x += 6;
      break;
    case 13:
      pSt->Sub_rtn1 = pSt->Sub_rtn2 = pSt->Sub_rtn3 = 0;
      pSt->Sub_rtn4 = 0;
      break;
  }
  St_disp_itp(0);
  St_disp_frame(0);
}

char St_file_name[0x40] = "common/file/file??u.bin";
uchar File_slide_tbl[12] = {1, 2, 4, 6, 8, 10, 16, 32, 48, 64, 96, 112};

char St_file_ts_name[] = "common/datu/st_file.ts";
char St_sub00_src_name[] = "st_sub00.c";

void St_menu0_file(void) {
  STATUS *pSt;
  MD_WORK *pOm;
  GLOBAL *pG;
  GXT_TEX *pTex0;
  GXT_TEX *pTex1;
  ulong i;
  void *pBuf;
  ulong j;
  ulong tag;
  ulong size;
  void *pBuf2;
  void *pBuf3;
  ulong c;
  ulong page_max;
  ulong old_file;
  uchar *p;
  long old_book;
  ulong W;
  ulong H;
  ulong size2;
  ulong size3;

  pOm = 0;
  pG = &G;
  pSt = &St;
  p = BG_ADR + 0x49d8;
  i = 0;
  j = 0;
  pSt->Exit_flg = 0;
  switch (pSt->Sub_rtn1) {
    case 0:
      if (!Snd_file_load(St_file_ts_name, FILE_TS_BUF, 4)) {
        Load_error(St_sub00_src_name, 0x585);
        return;
      }
      *(ushort *)&G.Ctpage = Swap16(0x917);
      Gxt_tpage_pos_get(0, (long *)&W, (long *)&H);
      Gxt_vram_load_ofs((long)FILE_TS_BUF, 0, 0, (ushort)W, (ushort)H, 1, 1, 0x240);
      Memcpy(BG_ADR + 0x4300, BG_ADR + 0xce20, 0x64c);
      Mapping_tmd(1, (ulong)(BG_ADR + 0x4300), 0, 9);
      Memcpy(BG_ADR + 0x494c, BG_ADR + 0xd46c, 0x8c);
      Mapping_tmd(1, (ulong)(BG_ADR + 0x494c), 0, 9);
      i = 3;
      do {
        i--;
        pOm = &FMODEL[i * 10];
        pOm->pTmd = (ulong)(BG_ADR + 0x4300);
        pOm->pTmd += 0xc;
        pOm->pTmd2 = pOm->pTmd + 0x1c;
        pOm->Poly_rgb = 0x808080;
        pOm->pPacket = (ulong)G.pFree_work;
        G.pFree_work = Tmd_prim_copy((struct TMD_OBJ *)pOm->pTmd, G.pFree_work, 0);
        pOm->pPacket2 = (ulong)G.pFree_work;
        G.pFree_work = Tmd_prim_copy((struct TMD_OBJ *)(pOm->pTmd + 0x1c), G.pFree_work, 1);
        Texture_Move(pOm, 0, 0, i + 0x1e9);
        pOm->Old_x = 0;
        pOm->M.t[0] = 0;
        pOm->Old_y = 0;
        pOm->M.t[1] = 0;
        pOm->Old_z = 0;
        pOm->M.t[2] = 0;
        pOm->Cdir.vx = 0;
        pOm->Cdir.vy = 0xc00;
        pOm->Cdir.vz = 0;
        pOm->pSuper = &GsIDMATRIX;
        pOm->M = GsIDMATRIX;
        j = 8;
        do {
          pOm = &FMODEL[--j + i * 10 + 1];
          pOm->pTmd = (ulong)(BG_ADR + 0x494c);
          pOm->pTmd += 0xc;
          pOm->pTmd2 = pOm->pTmd + 0x1c;
          pOm->Poly_rgb = 0x808080;
          pOm->pPacket = (ulong)G.pFree_work;
          G.pFree_work = Tmd_prim_copy((struct TMD_OBJ *)pOm->pTmd, G.pFree_work, 0);
          pOm->pPacket2 = (ulong)G.pFree_work;
          G.pFree_work = Tmd_prim_copy((struct TMD_OBJ *)(pOm->pTmd + 0x1c), G.pFree_work, 1);
          pOm->Cdir.vx = 0;
          pOm->Old_x = 0;
          pOm->M.t[0] = 0;
          pOm->Cdir.vy = 0;
          pOm->Old_y = 0;
          pOm->M.t[1] = 0;
          pOm->Cdir.vz = 0;
          pOm->Old_z = 0;
          pOm->M.t[2] = 0;
          pOm->pSuper = &FMODEL[i * 10].M;
          pOm->M = GsIDMATRIX;
        } while (j != 0);
      } while (i != 0);
      St_init_disp_frame(1);
      St_init_disp_filesel();
      pSt->Frame_pos_y = 286;
      pSt->F_move_x = 1024;
      pSt->F_sel_book = 0;
      pSt->F_sel_file = 0;
      pSt->Goffset_add = 0;
      if (G.File_tag_bk[pSt->F_sel_book * 8] != 0xff) {
        pSt->F_sel_file = 0;
      } else {
        move_file_tag(0);
      }
      pSt->Sub_rtn1 = 1;
      pSt->Sub_rtn2 = 0;
    case 1:
      if (pSt->Sub_rtn2++ > 11) {
        pSt->Sub_rtn1 = 3;
        pSt->Sub_rtn2 = 0;
      }
      pSt->Message_pos_y += (pSt->Sub_rtn2 + 1) * 2;
      pSt->Frame_pos_y -= (pSt->Sub_rtn2 + 2) * 2;
      pSt->Sub_pos_x -= 6;
      St_disp_filesel();
      ST_Om_trans();
      break;
    case 2:
      if (pSt->Sub_rtn2++ > 11) {
        pSt->Sub_rtn0 = 2;
        pSt->Sub_rtn1 = 0;
        pSt->Sub_rtn2 = 0;
      }
      pSt->Message_pos_y -= 14;
      pSt->Frame_pos_y += 13;
      pSt->Sub_pos_x += 6;
      St_disp_filesel();
      ST_Om_trans();
      break;
    case 3:
      old_book = pSt->F_sel_book;
      if (G.System_flg & SYS_PAD_REPEAT) {
        if (pG->Padd1 & PADD_LEFT) {
          pSt->Sub_rtn1 = 4;
          Snd_se_stad(0x40a0000, 0);
        } else if (pG->Padd1 & PADD_RIGHT) {
          pSt->Sub_rtn1 = 5;
          Snd_se_stad(0x40a0000, 0);
        }
      }
      if ((pG->Key_trg & KEY_CONFIRM) && G.File_tag_bk[pSt->F_sel_book * 8] != 0xff) {
        pSt->F_page_no = 0;
        pSt->Sub_rtn1 = 6;
        Snd_se_stad(0x4060000, 0);
      } else if (pG->Key_trg & KEY_CANCEL) {
        pSt->Sub_rtn1 = 2;
        Snd_se_stad(0x4050000, 0);
      }
      St_disp_filesel();
      ST_Om_trans();
      break;
    case 4:
    case 5:
      if (pSt->Sub_rtn2++ > 11) {
        if (pSt->Sub_rtn1 == 4) {
          if (--pSt->F_sel_book < 0) {
            pSt->F_sel_book = 2;
          }
        } else if (++pSt->F_sel_book > 2) {
          pSt->F_sel_book = 0;
        }
        if (G.File_tag_bk[pSt->F_sel_book * 8] != 0xff) {
          pSt->F_sel_file = 0;
        } else {
          move_file_tag(0);
        }
        pSt->F_move_x = 1024;
        pSt->F_move_y = 0;
        pSt->Sub_rtn1 = 3;
        pSt->Sub_rtn2 = 0;
        pSt->Sub_rtn3 = 0;
        if (pG->Padd1 & PADD_LEFT) {
          pSt->Sub_rtn1 = 4;
          Snd_se_stad(0x40a0000, 0);
        } else if (pG->Padd1 & PADD_RIGHT) {
          pSt->Sub_rtn1 = 5;
          Snd_se_stad(0x40a0000, 0);
        }
      } else if (pSt->Sub_rtn1 == 4) {
        pSt->F_move_x -= pSt->Sub_rtn2 * 2 * 8;
      } else {
        pSt->F_move_x += pSt->Sub_rtn2 * 2 * 8;
      }
      St_disp_filesel();
      ST_Om_trans();
      break;
    case 6:
      if (pSt->Sub_rtn2++ > 10) {
        pSt->Sub_rtn1 = 8;
        pSt->Sub_rtn2 = 0;
      } else {
        pSt->Goffset_add += (pSt->Sub_rtn2 * 2 + 10) * 2;
      }
      ST_Om_trans();
      break;
    case 7:
      if (pSt->Sub_rtn2++ > 10) {
        pSt->Sub_rtn1 = 3;
        pSt->Sub_rtn2 = 0;
      } else {
        pSt->Goffset_add -= (pSt->Sub_rtn2 * 2 + 10) * 2;
      }
      ST_Om_trans();
      break;
    case 8:
    case 9:
      if (pSt->Sub_rtn2++ > 10) {
        if (pSt->Sub_rtn1 == 8) {
          pSt->Sub_rtn1 = 10;
        } else {
          pSt->Sub_rtn1 = 7;
        }
        pSt->Sub_rtn2 = 0;
      }
      ST_Om_trans();
      break;
    case 10:
      old_file = pSt->F_sel_file;
      if (G.System_flg & SYS_PAD_REPEAT) {
        if (pG->Padd1 & PADD_UP) {
          move_file_tag(1);
        }
        if (pG->Padd1 & PADD_DOWN) {
          move_file_tag(0);
        }
        if (old_file != pSt->F_sel_file) {
          Snd_se_stad(0x4040000, 0);
        }
      }
      if ((pG->Key_trg & KEY_CONFIRM) && G.File_tag_bk[pSt->F_sel_file + pSt->F_sel_book * 8] != 0xff) {
        pSt->F_page_no = 0;
        pSt->Sub_rtn1 = 11;
        St_init_disp_file();
        Snd_se_stad(0x4060000, 0);
      } else if (pG->Key_trg & KEY_CANCEL) {
        pSt->Sub_rtn1 = 9;
        Snd_se_stad(0x4050000, 0);
      }
      St_disp_name(16, 203, 2, G.File_tag_bk[pSt->F_sel_file + pSt->F_sel_book * 8] + 104);
      ST_Om_trans();
      break;
    case 11:
      if (pSt->Sub_rtn2++ > 13) {
        tag = G.File_tag_bk[pSt->F_sel_file + pSt->F_sel_book * 8];
        St_file_name[16] = (uchar)((tag >> 4) + '0');
        if ((tag & 0xf) < 10) {
          c = (tag & 0xf) + '0';
        } else {
          c = (tag & 0xf) + 'a' - 10;
        }
        St_file_name[17] = (uchar)c;
        if (!Snd_file_load(St_file_name, FILE_TS_BUF, 4)) {
          Load_error(St_sub00_src_name, 0x6c3);
          return;
        }
        pBuf = Spr_tmp_buf(0x8100, 1);
        Adt_unpack_mem((uchar *)FILE_TS_BUF + 0x80, pBuf);
        if (!Tera_tex_load(0x1e, pBuf, 1, 0x590)) {
          DEBUG_NOP();
          return;
        }
        pTex0 = Tera_tex_get(0x1e);
        if (pTex0->clut_x != 0x200 || pTex0->clut_y != 0x1f6) {
          Gxt_tlut_move(pTex0->clut_x, pTex0->clut_y, 0x200, 0x1f6);
        }
        size = Swap32(((ulong *)FILE_TS_BUF)[1]);
        Adt_unpack_mem((uchar *)FILE_TS_BUF + size + 0x80, pBuf);
        if (!Tera_tex_load(0x1f, pBuf, 1, 0x5d0)) {
          DEBUG_NOP();
          return;
        }
        pTex1 = Tera_tex_get(0x1f);
        if (pTex1->clut_x != 0x200 || pTex1->clut_y != 0x1f7) {
          Gxt_tlut_move(pTex1->clut_x, pTex1->clut_y, 0x200, 0x1f7);
        }
        size = Swap32(((ulong *)FILE_TS_BUF)[2]);
        Adt_unpack_mem((uchar *)FILE_TS_BUF + size + 0x80, pBuf);
        if (!Tera_tex_load(0x1d, pBuf, 1, 0x610)) {
          DEBUG_NOP();
          return;
        }
        Spr_tmp_buf(0, 0);
        pSt->Sub_rtn1 = 16;
        pSt->Sub_rtn2 = 0;
        pSt->File_pos_x = 312;
        Snd_se_stad(0x4080000, 0);
        Bg_set_mode(2, 0);
        break;
      }
      pSt->Frame_pos_y += 22;
      pSt->Status_pos_x -= 22;
      pSt->Menu0_pos_y -= 19;
      pSt->Itemlist_pos_x += 21;
      pSt->Message_pos_y += 21;
      ST_Om_trans();
      break;
    case 12:
    RTN_12:
      if (pSt->Sub_rtn2++ > 12) {
        Spr_tex_free(0x1d);
        Spr_tex_free(0x1e);
        Spr_tex_free(0x1f);
        Bg_set_mode(2, 0x8082000);
        pSt->Frame_pos_y -= 22;
        pSt->Status_pos_x += 22;
        pSt->Menu0_pos_y += 19;
        pSt->Itemlist_pos_x -= 21;
        pSt->Message_pos_y -= 21;
        pSt->Sub_rtn1 = 10;
        pSt->Sub_rtn2 = 0;
      } else {
        pSt->Frame_pos_y -= 22;
        pSt->Status_pos_x += 22;
        pSt->Menu0_pos_y += 19;
        pSt->Itemlist_pos_x -= 21;
        pSt->Message_pos_y -= 21;
      }
      ST_Om_trans();
      break;
    case 13:
      page_max = File_data[G.File_tag_bk[St.F_sel_file + St.F_sel_book * 8]].Page_max;
      if (pSt->blink_sw0) {
        if (pSt->blink_timer0 < 10) {
          pSt->blink_sw0 = 0;
        }
        pSt->blink_timer0 -= 2;
      } else {
        if (pSt->blink_timer0 > 50) {
          pSt->blink_sw0 = 1;
        }
        pSt->blink_timer0 += 2;
      }
      if (pG->Key_trg & KEY_CANCEL) {
        if (!Snd_file_load(St_file_ts_name, FILE_TS_BUF, 4)) {
          Load_error(St_sub00_src_name, 0x747);
          return;
        }
        *(ushort *)&G.Ctpage = Swap16(0x917);
        pSt->Sub_rtn1 = 12;
        Snd_se_stad(0x4050000, 0);
        goto RTN_12;
      }
      if ((G.System_flg & SYS_PAD_REPEAT) && (pG->Padd1 & (PADD_LEFT | PADD_RIGHT))) {
        if (pG->Padd1 & PADD_RIGHT) {
          if (page_max > pSt->F_page_no) {
            pSt->F_page_no++;
            pSt->Sub_rtn1 = 15;
            goto page;
          }
          pSt->Sub_rtn1 = 14;
          Snd_se_stad(0x4040000, 0);
        }
        if ((pG->Padd1 & PADD_LEFT) && pSt->F_page_no) {
          pSt->F_page_no--;
          pSt->Sub_rtn1 = 17;
        page:
          Snd_se_stad(0x4080000, 0);
        }
      }
      St_disp_file();
      break;
    case 14:
      if (pG->Key_trg & (KEY_CANCEL | KEY_CONFIRM)) {
        if (!Snd_file_load(St_file_ts_name, FILE_TS_BUF, 4)) {
          Load_error(St_sub00_src_name, 0x787);
          return;
        }
        *(ushort *)&G.Ctpage = Swap16(0x917);
        pSt->Sub_rtn1 = 12;
        Snd_se_stad(0x4060000, 0);
        goto RTN_12;
      }
      if ((G.System_flg & SYS_PAD_REPEAT) && (pG->Padd1 & PADD_LEFT)) {
        pSt->Sub_rtn1 = 13;
        pSt->blink_sw0 = 0;
        pSt->blink_timer0 = 2;
      }
      St_disp_file();
      break;
    case 15:
    case 16:
      if (pSt->Sub_rtn2++ > 10) {
        if (pSt->Sub_rtn1 == 15) {
          *(ushort *)&G.Ctpage = Swap16(0xa17);
          pBuf2 = Spr_tmp_buf(0x8100, 1);
          size2 = Swap32(((ulong *)FILE_TS_BUF)[pSt->F_page_no + 2]);
          Adt_unpack_mem((uchar *)FILE_TS_BUF + size2 + 0x80, pBuf2);
          if (!Tera_tex_load(0x1d, pBuf2, 1, 0x610)) {
            DEBUG_NOP();
            return;
          }
          Spr_tmp_buf(0, 0);
          pSt->File_pos_x = 312;
          pSt->Sub_rtn1 = 16;
        } else {
          pSt->Sub_rtn1 = 13;
        }
        pSt->Sub_rtn2 = 0;
        pSt->blink_sw0 = 0;
        pSt->blink_timer0 = 2;
      } else if (pSt->Sub_rtn1 == 15) {
        pSt->File_pos_x -= File_slide_tbl[pSt->Sub_rtn2];
      } else {
        pSt->File_pos_x -= File_slide_tbl[11 - pSt->Sub_rtn2];
      }
      St_disp_file();
      break;
    case 17:
    case 18:
      if (pSt->Sub_rtn2++ > 10) {
        if (pSt->Sub_rtn1 == 17) {
          *(ushort *)&G.Ctpage = Swap16(0xa17);
          pBuf3 = Spr_tmp_buf(0x8100, 1);
          size3 = Swap32(((ulong *)FILE_TS_BUF)[pSt->F_page_no + 2]);
          Adt_unpack_mem((uchar *)FILE_TS_BUF + size3 + 0x80, pBuf3);
          if (!Tera_tex_load(0x1d, pBuf3, 1, 0x610)) {
            DEBUG_NOP();
            return;
          }
          Spr_tmp_buf(0, 0);
          pSt->File_pos_x = -262;
          pSt->Sub_rtn1 = 18;
        } else {
          pSt->Sub_rtn1 = 13;
        }
        pSt->Sub_rtn2 = 0;
        pSt->blink_sw0 = 0;
        pSt->blink_timer0 = 2;
      } else if (pSt->Sub_rtn1 == 17) {
        pSt->File_pos_x += File_slide_tbl[pSt->Sub_rtn2];
      } else {
        pSt->File_pos_x += File_slide_tbl[11 - pSt->Sub_rtn2];
      }
      St_disp_file();
      break;
  }
  St_disp_frame(1);
}

void move_file_tag(ulong Dir) {
  STATUS *pSt = &St;
  long base;
  ulong i;
  ulong n;

  i = 8;
  n = 0;
  base = pSt->F_sel_book * 8;

  do {
    i--;
    if (G.File_tag_bk[base + i] != 0xff) {
      n++;
    }
  } while (i != 0);
  if (n == 0) {
    return;
  }
  if (Dir) {
    do {
      if (--pSt->F_sel_file < 0) {
        pSt->F_sel_file = 7;
      }
    } while (G.File_tag_bk[base + pSt->F_sel_file] == 0xff);
  } else {
    do {
      if (++pSt->F_sel_file > 7) {
        pSt->F_sel_file = 0;
      }
    } while (G.File_tag_bk[base + pSt->F_sel_file] == 0xff);
  }
}

uchar map_up_floor[24] = {0, 0, 3, 4, 0, 2, 0, 0, 7, 0, 0, 0, 0, 0, 13, 14, 15, 16, 0, 0, 0, 0, 0, 0};
uchar map_down_floor[24] = {0, 0, 5, 2, 3, 0, 0, 8, 0, 0, 0, 0, 0, 14, 15, 16, 17, 0, 0, 0, 0, 0, 0, 0};

void St_menu0_map(void) {
  static uchar map_name[] = "common/file/map??.adt";
  RECT rect;
  STATUS *pSt;
  GLOBAL *pG;
  ulong old_map_no;
  uchar *p;
  uchar *p2;

  pSt = &St;
  pG = &G;
  pSt->Exit_flg = 0;
  switch (pSt->Sub_rtn1) {
    case 0:
      pSt->Map_no = Check_map_no(G.Stage_no, G.Room_no);
      map_name[15] = Map_info[pSt->Map_no].File_no / 10 + '0';
      map_name[16] = Map_info[pSt->Map_no].File_no % 10 + '0';
      p = Spr_tmp_buf(0x199E0, 1);
      if (Adt_load((char *)map_name, p, 4) == 0) {
        Spr_tmp_buf(0, 0);
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x1d, p, 1, 0x10)) {
        DEBUG_NOP();
        return;
      }
      if ((map_name[15] == '6' && map_name[16] == '0' && map_name[17] == '.') ||
          (map_name[15] == '6' && map_name[16] == '1' && map_name[17] == '.')) {
        if (!Tera_tex_load(0x20, p + 0x8060, 1, 0)) {
          DEBUG_NOP();
          return;
        }
        if (!Tera_tex_load(0x1e, p + 0x10100, 1, 0x60)) {
          DEBUG_NOP();
          return;
        }
        if (!Tera_tex_load(0x1f, p + 0x11140, 1, 0xa0)) {
          DEBUG_NOP();
          return;
        }
      } else {
        if (!Tera_tex_load(0x21, p + 0x8040, 1, 0)) {
          DEBUG_NOP();
          return;
        }
        Gxt_tlut_move(0x100, 0x1e0, 0, 0x1e0);
        if (!Tera_tex_load(0x20, p + 0x10080, 1, 0)) {
          DEBUG_NOP();
          return;
        }
        if (!Tera_tex_load(0x1e, p + 0x18120, 1, 0x60)) {
          DEBUG_NOP();
          return;
        }
        if (!Tera_tex_load(0x1f, p + 0x19160, 1, 0xa0)) {
          DEBUG_NOP();
          return;
        }
      }
      Spr_tmp_buf(0, 0);
      rect.x = 448;
      rect.y = 256;
      rect.w = 64;
      rect.h = 256;
      pSt->Sub_rtn1 = 1;
      pSt->Sub_rtn2 = 0;
      pSt->Map_offset_x = 0;
      pSt->Map_offset_y = 0;
      St_init_disp_map();
      break;
    case 1:
      if (pSt->Sub_rtn2++ > 12) {
        pSt->Sub_rtn1 = 3;
        pSt->Sub_rtn2 = 0;
        Snd_se_stad(0x4090000, 0);
      }
      pSt->Status_pos_x -= 22;
      pSt->Menu0_pos_y -= 19;
      pSt->Itemlist_pos_x += 21;
      pSt->Message_pos_y += 21;
      break;
    case 2:
      if (pSt->Sub_rtn2++ > 12) {
        pSt->Sub_rtn0 = 2;
        pSt->Sub_rtn1 = 0;
        pSt->Sub_rtn2 = 0;
      }
      pSt->Status_pos_x += 22;
      pSt->Menu0_pos_y += 19;
      pSt->Itemlist_pos_x -= 21;
      pSt->Message_pos_y -= 21;
      break;
    case 3:
      old_map_no = pSt->Map_no;
      if (pSt->blink_sw0) {
        if (pSt->blink_timer0 < 10) {
          pSt->blink_sw0 = 0;
        }
        pSt->blink_timer0 -= 2;
      } else {
        if (pSt->blink_timer0 > 80) {
          pSt->blink_sw0 = 1;
        }
        pSt->blink_timer0 += 2;
      }
      if ((G.System_flg & SYS_PAD_REPEAT) && pSt->Map_no > 1) {
        if ((pG->Padd1 & PADD_UP) && map_up_floor[pSt->Map_no] > 1 && Flg_ck(&G.Map_o_flg, map_up_floor[pSt->Map_no])) {
          pSt->Map_no = map_up_floor[pSt->Map_no];
        }
        if ((pG->Padd1 & PADD_DOWN) && map_down_floor[pSt->Map_no] > 1 &&
            Flg_ck(&G.Map_o_flg, map_down_floor[pSt->Map_no])) {
          pSt->Map_no = map_down_floor[pSt->Map_no];
        }
        if (old_map_no != pSt->Map_no) {
          pSt->Sub_rtn1 = 4;
          Snd_se_stad(0x4040000, 0);
        }
      }
      if (pG->Key_trg & KEY_CANCEL) {
        pSt->Sub_rtn1 = 2;
        Snd_se_stad(0x4050000, 0);
      }
      if (pSt->Sub_rtn1 == 3) {
        St_disp_map();
      }
      break;
    case 4:
      map_name[15] = Map_info[pSt->Map_no].File_no / 10 + '0';
      map_name[16] = Map_info[pSt->Map_no].File_no % 10 + '0';
      p2 = Spr_tmp_buf(0x199E0, 1);
      if (Adt_load((char *)map_name, p2, 4) == 0) {
        Spr_tmp_buf(0, 0);
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x1d, p2, 1, 0x10)) {
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x21, p2 + 0x8040, 1, 0)) {
        DEBUG_NOP();
        return;
      }
      Gxt_tlut_move(0x100, 0x1e0, 0, 0x1e0);
      if (!Tera_tex_load(0x20, p2 + 0x10080, 1, 0)) {
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x1e, p2 + 0x18120, 1, 0x60)) {
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x1f, p2 + 0x19160, 1, 0xa0)) {
        DEBUG_NOP();
        return;
      }
      Spr_tmp_buf(0, 0);
      rect.x = 448;
      rect.y = 256;
      rect.w = 64;
      rect.h = 256;
      St_init_disp_map();
      pSt->blink_sw0 = 0;
      pSt->blink_timer0 = 2;
      pSt->Sub_rtn1 = 3;
      break;
  }
  St_disp_wall();
}

MAP_DOOR Map_door_tbl[14] = {
  {4, 2, 3, 1, 244, 135},
  {19, 2, 2, 1, 244, 91},
  {12, 2, 2, 0, 211, 122},
  {13, 2, 1, 0, 201, 82},
  {8, 2, 1, 0, 101, 108},
  {5, 2, 0, 0, 55, 140},
  {9, 3, 128, 0, 64, 159},
  {14, 5, 2, 1, 247, 137},
  {14, 5, 2, 1, 249, 137},
  {22, 13, 1, 0, 176, 123},
  {22, 13, 1, 0, 176, 125},
  {24, 16, 66, 0, 148, 53},
  {21, 16, 0, 1, 203, 172},
  {23, 17, 0, 0, 71, 60}
};
uchar Map_char_tbl[2][4] = {{0, 0, 96, 32}, {96, 0, 32, 48}};

static inline void St_init_map_door(void) {
  SPRT *sp;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x4000);
  j = 14;
  do {
    j--;
    i = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      if (Map_door_tbl[j].Flg) {
        sp->u0 = (Map_door_tbl[j].Uv & 3) << 3;
        sp->v0 = 0x38;
      } else {
        sp->u0 = ((Map_door_tbl[j].Uv & 3) << 3) + 0x20;
        sp->v0 = 0x38;
      }
      sp->x0 = Map_door_tbl[j].X;
      sp->y0 = Map_door_tbl[j].Y;
      sp->w = 8;
      sp->h = 8;
      sp->clut = 0;
      sp++;
    } while (--i != 0);
  } while (j != 0);
}

void St_init_disp_map(void) {
  SPRT *sp;
  ulong i;
  ulong j;
  MAP_DATA *pMap_data;
  ulong no;

  sp = (SPRT *)(BG_ADR + 0x5000);
  j = 2;
  i = 2;
  no = St.Map_no;
  do {
    sp->code = 2;
    sp->tag = 0;
    sp->r0 = 128;
    sp->g0 = 128;
    sp->b0 = 128;
    sp->u0 = 0;
    sp->v0 = 0;
    sp->w = 12;
    sp->h = 12;
    sp->clut = GetClut(0x100, 0x1ec);
    sp++;
  } while (--i != 0);
  j = 2;
  do {
    j--;
    i = 2;
    do {
      sp->code = 0;
      sp->tag = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = j * 14;
      sp->v0 = 0x18;
      sp->w = 14;
      sp->h = 12;
      sp->clut = GetClut(0x100, 0x1ec);
      sp++;
    } while (--i != 0);
  } while (j != 0);
  j = 2;
  do {
    j--;
    i = 2;
    do {
      sp->code = 0;
      sp->tag = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Map_char_tbl[j][0];
      sp->v0 = Map_char_tbl[j][1];
      sp->w = Map_char_tbl[j][2];
      sp->h = Map_char_tbl[j][3];
      sp->clut = 0;
      sp++;
    } while (--i != 0);
  } while (j != 0);
  pMap_data = Map_info[no].pMap_data;
  j = Map_info[no].Room_num;
  do {
    j--;
    i = 2;
    do {
      sp->code = 2;
      sp->tag = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = pMap_data[j].U;
      sp->v0 = pMap_data[j].V;
      sp->w = pMap_data[j].W;
      sp->h = pMap_data[j].H;
      sp->clut = 1;
      sp++;
    } while (--i != 0);
  } while (j != 0);
  St_init_map_door();
}

ulong Spr_sprt_put(SPRT *sp, long w, long h, long attr);

static inline void St_map_door_disp(void) {
  SPRT *sp;
  uchar *pOt;
  ulong i;

  sp = (SPRT *)(BG_ADR + 0x4000);
  pOt = &G.Ot0[G.Cbuf_id][0x10];
  i = 14;
  if (G.Cbuf_id != 0) {
    sp++;
  }
  do {
    i--;
    if (St.blink_sw0) {
      sp->r0 = 0x80;
      sp->g0 = 0x80;
      sp->b0 = 0x80;
    } else {
      sp->r0 = 0x50;
      sp->g0 = 0x50;
      sp->b0 = 0x50;
    }
    if (Flg_ck(&G.Map_flg[6], St.Map_no)) {
      if (St.Map_no == Map_door_tbl[i].Map_no && !Flg_ck(G.Key_flg, Map_door_tbl[i].Key_no)) {
        if (!(G.Status_flg & STAT_SCENARIO_B)) {
          if (!(Map_door_tbl[i].Uv & 0x40)) {
            Spr_sprt_put(sp, 0x1f, 6, ((sp->clut + 0x1e2) << 6) | 0x30);
          }
        } else {
          if ((G.Status_flg & STAT_CLAIRE) && (Map_door_tbl[i].Uv & 0x40)) {
            goto next;
          }
          if (!(Map_door_tbl[i].Uv & 0x80)) {
            Spr_sprt_put(sp, 0x1f, 6, ((sp->clut + 0x1e2) << 6) | 0x30);
          }
        }
      }
    }
  next:
    sp += 2;
  } while (i != 0);
}

void St_disp_map(void) {
  SPRT *sp;
  uchar *pOt;
  STATUS *pSt;
  ulong i;
  ulong now_map;
  ulong now_room;
  MAP_DATA *pMap_data;
  ulong col;
  long w;
  ulong tmp;

  sp = (SPRT *)(BG_ADR + 0x5000);
  pOt = &G.Ot0[G.Cbuf_id][0x14];
  pSt = &St;
  i = 2;
  now_map = Check_map_no(G.Stage_no, G.Room_no);
  if (G.Cbuf_id != 0) {
    sp++;
  }
  now_room = Check_room_no(pSt->Map_no, G.Room_no);
  pMap_data = Map_info[pSt->Map_no].pMap_data;
  if (pSt->Map_no == now_map) {
    pSt->Map_pos_x = (G.Player_M.t[0] + 28000) / 450;
    pSt->Map_pos_y = -((G.Player_M.t[2] + 28000) / 450);
    pSt->Map_pos_x += pSt->Map_offset_x;
    pSt->Map_pos_y += pSt->Map_offset_y;
    i = ((G.Player_Cdir_y + 256) >> 9) & 7;
    if (i < 4) {
      sp->u0 = i * 12;
      sp->v0 = 0;
    } else {
      sp->u0 = (i - 4) * 12;
      sp->v0 = 12;
    }
    i = pSt->blink_timer0 + 40;
    sp->r0 = i;
    sp->g0 = i;
    sp->b0 = i;
    sp->x0 = St.Map_pos_x + pMap_data[now_room].B_pos_x;
    sp->y0 = St.Map_pos_y + pMap_data[now_room].B_pos_y;
    sp->clut = 0;
    Spr_sprt_put(sp, 0x14, 3, 0x5001);
  }
  sp += 2;
  if (pSt->Map_no > 1) {
    i = 2;
    do {
      i--;
      sp->x0 = 152;
      sp->y0 = i * 194 + 20;
      if (pSt->blink_sw0) {
        sp->r0 = 64;
        sp->g0 = 64;
        sp->b0 = 64;
      } else {
        sp->r0 = 128;
        sp->g0 = 128;
        sp->b0 = 128;
      }
      if (i) {
        if (map_down_floor[pSt->Map_no] > 1 && Flg_ck(&G.Map_o_flg, map_down_floor[pSt->Map_no])) {
          sp->clut = 0;
          Spr_sprt_put(sp, 0x14, 10, 0x5001);
        }
      } else {
        if (map_up_floor[pSt->Map_no] > 1 && Flg_ck(&G.Map_o_flg, map_up_floor[pSt->Map_no])) {
          sp->clut = 0;
          Spr_sprt_put(sp, 0x14, 10, 0x5001);
        }
      }
      sp += 2;
    } while (i != 0);
  } else {
    sp += 4;
  }
  i = 2;
  do {
    i--;
    sp->x0 = i * 240 + 10;
    sp->y0 = i * 5 + 16;
    sp->clut = 0;
    Spr_sprt_put(sp, 0x1e, 10, ((sp->clut + 0x1e1) << 6) | 0x30);
    sp += 2;
  } while (i != 0);
  i = Map_info[pSt->Map_no].Room_num;
  do {
    w = 0x1d;
    i--;
    sp->x0 = pSt->Map_offset_x + pMap_data[i].C_pos_x;
    sp->y0 = pSt->Map_offset_y + pMap_data[i].C_pos_y;
    if (pSt->Map_no == 2 && i == 14) {
      if (G.Room_no == 14 && G.Stage_no != 0) {
        if (Flg_ck(&G.Map_flg[5], 8)) {
          if (Flg_ck(&G.Map_flg[5], 12)) {
            sp->u0 = pMap_data[i].U;
            sp->v0 = 0x50;
            col = 2;
            w = 0x20;
          } else {
            sp->u0 = 0x20;
            sp->v0 = 0;
            col = 2;
            w = 0x1f;
          }
        }
        if (Flg_ck(&G.Map_flg[5], 9)) {
          if (Flg_ck(&G.Map_flg[5], 11)) {
            sp->u0 = pMap_data[i].U;
            sp->v0 = 0x98;
            col = 2;
            w = 0x20;
          } else {
            sp->u0 = 0;
            sp->v0 = 0;
            col = 2;
            w = 0x1f;
          }
        }
      } else {
        if (!Flg_ck(G.Map_flg, 0x2c)) {
          if (!Flg_ck(&G.Map_flg[6], Map_info[pSt->Map_no].Map)) {
            goto next;
          }
          col = 0;
          w = 0x20;
        }
        if (Flg_ck(&G.Map_flg[5], 11)) {
          if (Flg_ck(&G.Map_flg[5], 12)) {
            sp->u0 = pMap_data[i].U;
            sp->v0 = 0x98;
            col = 0;
            w = 0x20;
          } else {
            sp->u0 = 0x20;
            sp->v0 = 0;
            col = 1;
            w = 0x1f;
          }
        } else if (Flg_ck(&G.Map_flg[5], 12)) {
          sp->u0 = 0;
          sp->v0 = 0;
          col = 1;
          w = 0x1f;
        } else {
          sp->u0 = pMap_data[i].U;
          sp->v0 = 0x50;
          col = 0;
          w = 0x1d;
        }
      }
      sp->code = 2;
      sp->tag = 1;
      sp->clut = col;
      if (w == 0x1f) {
        Spr_sprt_put(sp, w, 10, ((sp->clut + 0x1e2) << 6) | 0x30);
      } else {
        Spr_sprt_put(sp, w, 10, ((sp->clut + 0x1e0) << 6) | 0x10);
      }
      sp->u0 = pMap_data[i].U;
      sp->v0 = 0x50;
      sp->clut = 0;
      sp->code = 0;
      Spr_sprt_put(sp, 0x1d, 9, ((sp->clut + 0x1e0) << 6) | 0x20);
      goto next;
    } else {
      if (Flg_ck(&G.Map_flg[5], pMap_data[i].Change_flag)) {
        col = 2;
      } else {
        col = 0;
      }
      if (pSt->Map_no == now_map && i == now_room) {
        col++;
      }
      if (Flg_ck(&G.Map_flg[6], Map_info[pSt->Map_no].Map)) {
        if (!Flg_ck(G.Map_flg, pMap_data[i].Map_flg)) {
          sp->code = 0;
          if (G.Player_Id & 1) {
            tmp = pMap_data[i].Pl1_flg;
          } else {
            tmp = pMap_data[i].Pl0_flg;
          }
          if ((tmp & 1) && !(G.Status_flg & STAT_SCENARIO_B)) {
            goto next;
          }
          if ((tmp & 2) && (G.Status_flg & STAT_SCENARIO_B)) {
            goto next;
          }
          if (Flg_ck(&G.Map_flg[5], pMap_data[i].Change_flag)) {
            col = 0;
            sp->clut = col;
            St_map_clut = 0x100;
            if (sp->clut == 0) {
              St_map_clut = 0;
            }
            Spr_sprt_put(sp, 0x21, 9, (St_map_clut >> 4) | ((sp->clut + 0x1e0) << 6));
          } else {
            col = 0;
            sp->clut = col;
            Spr_sprt_put(sp, 0x1d, 9, ((sp->clut + 0x1e0) << 6) | 0x20);
          }
          goto next;
        } else {
          sp->code = 0;
          if (Flg_ck(&G.Map_flg[5], pMap_data[i].Change_flag)) {
            sp->clut = 0;
            St_map_clut = 0x100;
            if (sp->clut == 0) {
              St_map_clut = 0;
            }
            Spr_sprt_put(sp, 0x21, 9, (St_map_clut >> 4) | ((sp->clut + 0x1e0) << 6));
          } else {
            sp->clut = 0;
            Spr_sprt_put(sp, 0x1d, 9, ((sp->clut + 0x1e0) << 6) | 0x20);
          }
          sp->code = 2;
          sp->tag = 1;
          sp->clut = col;
          Spr_sprt_put(sp, 0x20, 10, ((sp->clut + 0x1e0) << 6) | 0x10);
          goto next;
        }
      } else {
        if (!Flg_ck(G.Map_flg, pMap_data[i].Map_flg)) {
          goto next;
        }
        sp->code = 0;
        if (Flg_ck(&G.Map_flg[5], pMap_data[i].Change_flag)) {
          sp->clut = 0;
          St_map_clut = 0x100;
          if (sp->clut == 0) {
            St_map_clut = 0;
          }
          Spr_sprt_put(sp, 0x21, 9, (St_map_clut >> 4) | ((sp->clut + 0x1e0) << 6));
        } else {
          sp->clut = 0;
          Spr_sprt_put(sp, 0x1d, 9, ((sp->clut + 0x1e0) << 6) | 0x20);
        }
        sp->code = 2;
        sp->tag = 1;
        sp->clut = col;
        Spr_sprt_put(sp, 0x20, 10, ((sp->clut + 0x1e0) << 6) | 0x10);
      }
    }
  next:
    sp += 2;
  } while (i != 0);
  if (!(G.Status_flg & STAT_SURVIVOR)) {
    St_map_door_disp();
  }
}

ulong Check_map_no(ulong stage, ulong room) {
  ulong floor;

  floor = G.Player_nFloor;
  switch (stage) {
    case 0:
      if (room == 17 || room == 23) {
        return 4;
      }
      if (room == 18 && floor == 3) {
        return 4;
      }
      if (room <= 3) {
        return 0;
      }
      if (room <= 7) {
        return 1;
      }
      if (room <= 21) {
        return 3;
      }
      if (room == 22) {
        if (floor == 4) {
          return 3;
        }
        return 2;
      }
      return 0;
    case 1:
      if (room == 27) {
        return 3;
      }
      if (room >= 17) {
        return 5;
      }
      return 2;
    case 2:
      if (room <= 1 || room == 8) {
        return 5;
      }
      return 6;
    case 3:
      if (room == 0 && floor >= 4) {
        return 7;
      }
      if (room == 1 && floor >= 4) {
        return 7;
      }
      if (room == 3 && floor >= 4) {
        return 7;
      }
      if (room == 11 || room == 2 || room == 9) {
        return 7;
      }
      return 8;
    case 4:
      if (room <= 2 || room == 8) {
        return 9;
      }
      if ((G.Status_flg & STAT_SCENARIO_B) && room == 3) {
        if (Flg_ck(G.Common_flg, 0x62)) {
          return 10;
        }
        return 11;
      }
      if (room == 5) {
        if (G.Status_flg & STAT_SCENARIO_B) {
          if (Flg_ck(G.Common_flg, 0xbe)) {
            return 13;
          }
        } else if (Flg_ck(G.Common_flg, 0xbe)) {
          return 16;
        }
        if (Flg_ck(G.Common_flg, 0x63)) {
          return 12;
        }
      }
      if (room <= 5) {
        return 10;
      }
      if (room == 9) {
        return 12;
      }
      return 11;
    case 5:
      if (room == 1) {
        if (G.Room_no_old == 0x602) {
          return 13;
        }
        return 16;
      }
      if (room == 3 && floor < 3) {
        return 14;
      }
      if (room == 14 && bk_cut == 1) {
        return 17;
      }
      if (room <= 4) {
        return 13;
      }
      if (room == 5) {
        return 15;
      }
      if (room <= 17) {
        return 16;
      }
      return 17;
    case 6:
      if (Flg_ck(G.Common_flg, 0x89)) {
        return 19;
      }
      return 18;
  }
  return 0;
}

ulong Check_room_no(ulong map_no, ulong room) {
  switch (map_no) {
    case 0:
      if (room >= 24) {
        return room - 20;
      }
      return room;
    case 1:
      return room - 4;
    case 2:
      if (room == 22) {
        return 17;
      }
      return room;
    case 3:
      if (room == 27) {
        return 14;
      }
      if (room >= 18) {
        room--;
      }
      return room - 8;
    case 4:
      if (room == 23) {
        room = 16;
      }
      return room - 16;
    case 5:
      if (room == 8) {
        return 2;
      }
      if (room >= 25) {
        return room - 16;
      }
      if (room >= 17) {
        return room - 14;
      }
      return room;
    case 6:
      if (room >= 9) {
        return room - 3;
      }
      return room - 2;
    case 7:
      if (room == 9) {
        return 4;
      }
      if (room == 11) {
        return 5;
      }
      return room;
    case 8:
      if (room <= 1) {
        return room;
      }
      if (room <= 5) {
        return room - 1;
      }
      if (room <= 8) {
        return room - 2;
      }
      if (room <= 10) {
        return room - 3;
      }
      if (room <= 16) {
        return room - 4;
      }
      return room;
    case 9:
      if (room == 8) {
        return 3;
      }
      return room;
    case 10:
      return room - 3;
    case 11:
      if (room == 3) {
        return 0;
      }
      return room - 5;
    case 12:
      if (room == 9) {
        return 0;
      }
      return 1;
    case 13:
      return room;
    case 14:
      return 0;
    case 15:
      return 0;
    case 16:
      if (room == 5) {
        return 12;
      }
      if (room == 1) {
        return 11;
      }
      if (room == 17) {
        return 2;
      }
      return room - 6;
    case 17:
      if (room == 14) {
        return 6;
      }
      return room - 18;
    case 18:
      return room;
    case 19:
      if (room == 3) {
        return 0;
      }
      return 1;
  }
  return 0;
}

void St_menu1_map(void) {
  static uchar map_name[] = "common/file/map??.adt";
  RECT rect;
  STATUS *pSt;
  GLOBAL *pG;
  ulong old_map_no;
  uchar *p;

  pSt = &St;
  pG = &G;
  switch (pSt->Sub_rtn1) {
    case 0:
      old_map_no = pSt->Map_no;
      if (pSt->blink_sw0) {
        if (pSt->blink_timer0 < 10) {
          pSt->blink_sw0 = 0;
        }
        pSt->blink_timer0 -= 2;
      } else {
        if (pSt->blink_timer0 > 80) {
          pSt->blink_sw0 = 1;
        }
        pSt->blink_timer0 += 2;
      }
      if ((G.System_flg & SYS_PAD_REPEAT) && pSt->Map_no > 1) {
        if ((pG->Padd1 & PADD_UP) && map_up_floor[pSt->Map_no] > 1 && Flg_ck(&G.Map_o_flg, map_up_floor[pSt->Map_no])) {
          pSt->Map_no = map_up_floor[pSt->Map_no];
        }
        if ((pG->Padd1 & PADD_DOWN) && map_down_floor[pSt->Map_no] > 1 &&
            Flg_ck(&G.Map_o_flg, map_down_floor[pSt->Map_no])) {
          pSt->Map_no = map_down_floor[pSt->Map_no];
        }
        if (old_map_no != pSt->Map_no) {
          pSt->Sub_rtn1 = 1;
          Snd_se_stad(0x4040000, 0);
          break;
        }
      }
      if ((G.Key_trg & KEY_STATUS) || (pG->Key_trg & (KEY_MAP | KEY_CANCEL))) {
        Snd_se_stad(0x4050000, 0);
        pSt->Sub_rtn0 = 0;
      }
      break;
    case 1:
      map_name[15] = Map_info[pSt->Map_no].File_no / 10 + '0';
      map_name[16] = Map_info[pSt->Map_no].File_no % 10 + '0';
      p = Spr_tmp_buf(0x199E0, 1);
      if (Adt_load((char *)map_name, p, 4) == 0) {
        Spr_tmp_buf(0, 0);
        Load_error(St_sub00_src_name, 3091);
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x1d, p, 1, 0x10)) {
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x21, p + 0x8040, 1, 0)) {
        DEBUG_NOP();
        return;
      }
      Gxt_tlut_move(0x100, 0x1e0, 0, 0x1e0);
      if (!Tera_tex_load(0x20, p + 0x10080, 1, 0)) {
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x1e, p + 0x18120, 1, 0x60)) {
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x1f, p + 0x19160, 1, 0xa0)) {
        DEBUG_NOP();
        return;
      }
      Spr_tmp_buf(0, 0);
      rect.x = 448;
      rect.y = 256;
      rect.w = 64;
      rect.h = 256;
      St_init_disp_map();
      pSt->blink_sw0 = 0;
      pSt->blink_timer0 = 2;
      pSt->Sub_rtn1 = 0;
      break;
  }
}

void St_init03(void) {
  static uchar map_name[] = "common/file/map??.adt";
  STATUS *pSt;
  uchar *p;

  pSt = &St;
  switch (pCtcb->Sub_rtn) {
    case 0:
      pSt->Map_no = Check_map_no(G.Stage_no, G.Room_no);
      map_name[15] = Map_info[pSt->Map_no].File_no / 10 + '0';
      map_name[16] = Map_info[pSt->Map_no].File_no % 10 + '0';
      p = Spr_tmp_buf(0x199E0, 1);
      if (Adt_load((char *)map_name, p, 4) == 0) {
        Spr_tmp_buf(0, 0);
        Load_error(St_sub00_src_name, 3173);
        return;
      }
      if (!Tera_tex_load(0x1d, p, 1, 0x10)) {
        DEBUG_NOP();
        return;
      }
      if ((map_name[15] == '6' && map_name[16] == '0' && map_name[17] == '.') ||
          (map_name[15] == '6' && map_name[16] == '1' && map_name[17] == '.')) {
        if (!Tera_tex_load(0x20, p + 0x8060, 1, 0)) {
          DEBUG_NOP();
          return;
        }
        if (!Tera_tex_load(0x1e, p + 0x10100, 1, 0x60)) {
          DEBUG_NOP();
          return;
        }
        if (!Tera_tex_load(0x1f, p + 0x11140, 1, 0xa0)) {
          DEBUG_NOP();
          return;
        }
      } else {
        if (!Tera_tex_load(0x21, p + 0x8040, 1, 0)) {
          DEBUG_NOP();
          return;
        }
        Gxt_tlut_move(0x100, 0x1e0, 0, 0x1e0);
        if (!Tera_tex_load(0x20, p + 0x10080, 1, 0)) {
          DEBUG_NOP();
          return;
        }
        if (!Tera_tex_load(0x1e, p + 0x18120, 1, 0x60)) {
          DEBUG_NOP();
          return;
        }
        if (!Tera_tex_load(0x1f, p + 0x19160, 1, 0xa0)) {
          DEBUG_NOP();
          return;
        }
      }
      Spr_tmp_buf(0, 0);
      St_map_rect.x = 448;
      St_map_rect.y = 256;
      St_map_rect.w = 64;
      St_map_rect.h = 256;
      pSt->Map_offset_x = 0;
      pSt->Map_offset_y = 0;
      St_init_disp_map();
      Fade_set(0x200, -0x1800, 7, 1);
      pCtcb->Sub_rtn = 1;
      Task_sleep(1);
      break;
    case 1:
      St_disp_map();
      St_disp_wall();
      if (!Fade_status(0)) {
        Task_sleep(1);
        return;
      }
      pSt->Main_rtn = 1;
      pSt->Sub_rtn0 = 2;
      Snd_se_stad(0x4090000, 0);
      pCtcb->Sub_rtn = 0;
      break;
  }
}

void (*Status_direct_map_proc_tbl[3])(void) = {St_fade_out_set, St_fade_out_wait, St_menu1_map};

void St_main03(void) {
  (*Status_direct_map_proc_tbl[St.Sub_rtn0])();
  if (St.Sub_rtn1 == 0) {
    St_disp_map();
  }
  St_disp_wall();
}

uchar Map_view_room_tbl[5] = {22, 10, 26, 7, 8};

void St_disp_map_view(void) {
  SPRT *sp;
  uchar *pOt;
  STATUS *pSt;
  ulong i;
  ulong now_room;
  MAP_DATA *pMap_data;
  ulong col;
  long w;
  ulong tmp;

  sp = (SPRT *)(BG_ADR + 0x5000);
  pOt = &G.Ot0[G.Cbuf_id][0x14];
  pSt = &St;
  i = 2;
  if (pSt->blink_sw0) {
    if (pSt->blink_timer0 < 10) {
      Snd_se_stad(0x22b0000, 0);
      pSt->blink_sw0 = 0;
    }
    pSt->blink_timer0 -= 2;
  } else {
    if (pSt->blink_timer0 > 80) {
      pSt->blink_sw0 = 1;
    }
    pSt->blink_timer0 += 2;
  }
  if (G.Cbuf_id != 0) {
    sp++;
  }
  now_room = Check_room_no(pSt->Map_no, Map_view_room_tbl[pSt->Map_view_no]);
  pMap_data = Map_info[pSt->Map_no].pMap_data;
  sp += 6;
  i = 2;
  do {
    i--;
    sp->x0 = i * 240 + 10;
    sp->y0 = i * 5 + 16;
    sp->clut = 0;
    Spr_sprt_put(sp, 0x1e, 10, ((sp->clut + 0x1e1) << 6) | 0x30);
    sp += 2;
  } while (i != 0);
  i = Map_info[pSt->Map_no].Room_num;
  do {
    w = 0x1d;
    i--;
    sp->x0 = pSt->Map_offset_x + pMap_data[i].C_pos_x;
    sp->y0 = pSt->Map_offset_y + pMap_data[i].C_pos_y;
    if (pSt->Map_no == 2 && i == 14) {
      if (G.Room_no == 14) {
        if (Flg_ck(&G.Map_flg[5], 8)) {
          if (Flg_ck(&G.Map_flg[5], 12)) {
            sp->u0 = pMap_data[i].U;
            sp->v0 = 0x50;
            col = 2;
            w = 0x20;
          } else {
            sp->u0 = 0x20;
            sp->v0 = 0;
            col = 2;
            w = 0x1f;
          }
        }
        if (Flg_ck(&G.Map_flg[5], 9)) {
          if (Flg_ck(&G.Map_flg[5], 11)) {
            sp->u0 = pMap_data[i].U;
            sp->v0 = 0x98;
            col = 2;
            w = 0x20;
          } else {
            sp->u0 = 0;
            sp->v0 = 0;
            col = 2;
            w = 0x1f;
          }
        }
      } else {
        if (!Flg_ck(G.Map_flg, 0x2c)) {
          goto next;
        }
        if (Flg_ck(&G.Map_flg[5], 11)) {
          if (Flg_ck(&G.Map_flg[5], 12)) {
            sp->u0 = pMap_data[i].U;
            sp->v0 = 0x98;
            col = 0;
            w = 0x20;
          } else {
            sp->u0 = 0x20;
            sp->v0 = 0;
            col = 1;
            w = 0x1f;
          }
        } else if (Flg_ck(&G.Map_flg[5], 12)) {
          sp->u0 = 0;
          sp->v0 = 0;
          col = 1;
          w = 0x1f;
        } else {
          sp->u0 = pMap_data[i].U;
          sp->v0 = 0x50;
          col = 0;
          w = 0x1d;
        }
      }
      sp->code = 2;
      sp->tag = 1;
      sp->clut = col;
      if (w == 0x1f) {
        Spr_sprt_put(sp, w, 10, ((sp->clut + 0x1e2) << 6) | 0x30);
      } else {
        Spr_sprt_put(sp, w, 10, ((sp->clut + 0x1e0) << 6) | 0x10);
      }
      sp->u0 = pMap_data[i].U;
      sp->v0 = 0x50;
      sp->clut = 0;
      sp->code = 0;
      Spr_sprt_put(sp, 0x1d, 11, ((sp->clut + 0x1e0) << 6) | 0x20);
      goto next;
    } else {
      w = 0x20;
      if (Flg_ck(&G.Map_flg[5], pMap_data[i].Change_flag)) {
        col = 2;
      } else {
        col = 0;
      }
      if (i == now_room) {
        if (pSt->blink_sw0) {
          if (Flg_ck(&G.Map_flg[5], pMap_data[i].Change_flag)) {
            col = 0;
            w = 0x21;
          } else {
            col = 0;
            w = 0x1d;
          }
        } else {
          col++;
        }
      } else if (Flg_ck(&G.Map_flg[6], Map_info[pSt->Map_no].Map)) {
        if (!Flg_ck(G.Map_flg, pMap_data[i].Map_flg)) {
          if (G.Player_Id & 1) {
            tmp = pMap_data[i].Pl1_flg;
          } else {
            tmp = pMap_data[i].Pl0_flg;
          }
          if ((tmp & 1) && !(G.Status_flg & STAT_SCENARIO_B)) {
            goto next;
          }
          if ((tmp & 2) && (G.Status_flg & STAT_SCENARIO_B)) {
            goto next;
          }
          if (Flg_ck(&G.Map_flg[5], pMap_data[i].Change_flag)) {
            col = 0;
            w = 0x21;
          } else {
            col = 0;
            w = 0x1d;
          }
        }
      } else if (!Flg_ck(G.Map_flg, pMap_data[i].Map_flg)) {
        goto next;
      }
      sp->code = 2;
      sp->tag = 1;
      sp->clut = col;
      St_map_clut = 0x100;
      if (w == 0x21 && sp->clut == 0) {
        St_map_clut = 0;
      }
      Spr_sprt_put(sp, w, 10, (St_map_clut >> 4) | ((sp->clut + 0x1e0) << 6));
      sp->code = 0;
      if (Flg_ck(&G.Map_flg[5], pMap_data[i].Change_flag)) {
        sp->clut = 0;
        St_map_clut = 0x100;
        if (sp->clut == 0) {
          St_map_clut = 0;
        }
        Spr_sprt_put(sp, 0x21, 11, (St_map_clut >> 4) | ((sp->clut + 0x1e0) << 6));
      } else {
        sp->clut = 0;
        Spr_sprt_put(sp, 0x1d, 11, ((sp->clut + 0x1e0) << 6) | 0x20);
      }
    }
  next:
    sp += 2;
  } while (i != 0);
  if (!(G.Status_flg & STAT_SURVIVOR)) {
    St_map_door_disp();
  }
}

void St_init_map_view(void) {
  static uchar map_name[] = "common/file/map??.adt";
  STATUS *pSt;
  uchar *p;

  pSt = &St;
  if (Sce_skip_flg != 0) {
    Sce_skip_flg &= 0x10;
  }
  switch (pCtcb->Sub_rtn) {
    default:
      pSt->Map_offset_x = 0;
      pSt->Map_offset_y = 0;
      pSt->blink_sw0 = 1;
      pSt->blink_timer0 = 10;
      switch (pSt->Map_view_no) {
        case 0:
          pSt->Map_no = 5;
          break;
        case 1:
          pSt->Map_no = 3;
          break;
        case 2:
          pSt->Map_no = 5;
          break;
        case 3:
          pSt->Map_no = 16;
          break;
        case 4:
          pSt->Map_no = 3;
          break;
      }
      map_name[15] = Map_info[pSt->Map_no].File_no / 10 + '0';
      map_name[16] = Map_info[pSt->Map_no].File_no % 10 + '0';
      p = Spr_tmp_buf(0x199E0, 1);
      if (Adt_load((char *)map_name, p, 4) == 0) {
        Spr_tmp_buf(0, 0);
        Load_error(St_sub00_src_name, 3569);
        return;
      }
      if (!Tera_tex_load(0x1d, p, 1, 0x10)) {
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x21, p + 0x8040, 1, 0)) {
        DEBUG_NOP();
        return;
      }
      Gxt_tlut_move(0x100, 0x1e0, 0, 0x1e0);
      if (!Tera_tex_load(0x20, p + 0x10080, 1, 0)) {
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x1e, p + 0x18120, 1, 0x60)) {
        DEBUG_NOP();
        return;
      }
      if (!Tera_tex_load(0x1f, p + 0x19160, 1, 0xa0)) {
        DEBUG_NOP();
        return;
      }
      Spr_tmp_buf(0, 0);
      St_init_disp_map();
      Fade_set(0x200, -0x1800, 7, 1);
      St_disp_map_view();
      St_disp_wall();
      Task_sleep(1);
      pCtcb->Sub_rtn = 1;
      break;
    case 1:
      St_disp_map_view();
      St_disp_wall();
      if (!Fade_status(0)) {
        Task_sleep(1);
        return;
      }
      pSt->Main_rtn = 1;
      pSt->Sub_rtn0 = 2;
      Snd_se_stad(0x4090000, 0);
      pCtcb->Sub_rtn = 0;
      break;
  }
}

void St_map_view_exit(void) {
  if ((G.Key_trg & KEY_STATUS) || (G.Key_trg & (KEY_MAP | KEY_CANCEL))) {
    Snd_se_stad(0x4050000, 0);
    St.Sub_rtn0 = 0;
    if (G.System_flg & SYS_SURVIVOR) {
      G.Status_flg |= STAT_TIMER;
    }
  }
}

void (*Status_map_view_proc_tbl[3])(void) = {St_fade_out_set, St_fade_out_wait, St_map_view_exit};

void St_main_map_view(void) {
  (*Status_map_view_proc_tbl[St.Sub_rtn0])();
  St_disp_map_view();
  St_disp_wall();
}
