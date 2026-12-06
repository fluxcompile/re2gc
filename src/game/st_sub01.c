#include "status.h"
#include "debug_print.h"
#include "libgte.h"
#include "main.h"
#include "pad.h"
#include "sound.h"
#include "spr.h"
#include "system.h"
#include "tera.h"

void St_select_menu_m(void);
void St_select_item_m(void);
void St_init_itembox(void);
void St_disp_itembox(void);

void Exchange_item(void);

long Mess_set(ulong Pos_xy, ushort Attr, ulong Mess_no, ulong Stop_data);

extern STATUS *pSt_st_sub01;
extern GLOBAL *pG_st_sub01;
extern char Ibox_tim_name[];
extern char St_sub01_src_name[];

short Move_x;
ushort Move_sw;
ulong St_init01_i;

void St_init01(void) {
  switch (pCtcb->Sub_rtn) {
  case 0:
    Pad_mode_select(1);
    pSt_st_sub01 = &St;
    pG_st_sub01 = &G;
    if (!Snd_file_load(Ibox_tim_name, BG_ADR + 0x4000, 4)) {
      Load_error(St_sub01_src_name, 89);
      return;
    }
    if (!Tera_tex_load(0x1d, BG_ADR + 0x4000, 1, 0x1d0)) {
      DEBUG_MES("item box texture error\n");
    }
    pSt_st_sub01->Main_rtn = 1;
    pSt_st_sub01->Sub_rtn0 = 3;
    pSt_st_sub01->Ibox_moxe = 0;
    pSt_st_sub01->Ibox_sel = 0;
    St_init_itembox();
    Move_x = 1;
    Move_sw = 0;
    St_init01_i = 5;
    do {
      St_init01_i--;
    } while (St_init01_i != 0);
    Fade_set(0x200, -0x1800, 7, 1);
    Task_sleep(1);
    pCtcb->Sub_rtn = 1;
    break;
  case 1:
    St_disp_itembox();
    St_disp_itemlist();
    St_disp_num();
    St_disp_equip();
    St_disp_message();
    St_disp_name(16, 175, 2, pG_st_sub01->Item_work[pSt_st_sub01->Icursol_main].Id);
    St_disp_cursol0(pG_st_sub01->Item_work[pSt_st_sub01->Icursol_main].Size);
    if (!Fade_status(0)) {
      Task_sleep(1);
    } else {
      pCtcb->Sub_rtn = 0;
    }
    break;
  }
}

STATUS *pSt_st_sub01 = &St;
GLOBAL *pG_st_sub01 = &G;
char Ibox_tim_name[] = "common/datu/itembox.tim";
char St_sub01_src_name[] = "st_sub01.c";

void (*St_itembox_proc_tbl[4])(void) = {St_fade_out_set, St_fade_out_wait, St_select_menu_m, St_select_item_m};

void St_main01(void) {
  St.Exit_flg = 1;
  (*St_itembox_proc_tbl[St.Sub_rtn0])();
  St_disp_itembox();
  St_disp_itemlist();
  St_disp_num();
  St_disp_equip();
  St_disp_message();
}

void St_select_menu_m(void) {
  if (G.Padd1 & PADD_DOWN) {
    St.Sub_rtn0++;
    St.Icursol_main = 1;
    Snd_se_stad(0x4040000, 0);
  } else if (G.Key_trg & (KEY_CANCEL | KEY_CONFIRM)) {
    Snd_se_stad(0x4060000, 0);
    St.Sub_rtn0 = 0;
    return;
  }
}

void St_select_item_m(void) {
  STATUS *pSt;
  GLOBAL *pG;
  ulong c_old;
  long i;
  uchar *pBuf;

  pBuf = BG_ADR;
  pSt = &St;
  pG = &G;
  switch (pSt->Sub_rtn1) {
  case 0:
    c_old = pSt->Icursol_main;
    if (G.System_flg & SYS_PAD_REPEAT) {
      if ((pG->Padd1 & PADD_RIGHT) && pSt->Icursol_main < pG->Max_item_num - 1) {
        if (pG->Item_work[pSt->Icursol_main].Size == 1) {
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
        if (pSt->Icursol_main > 1 && pSt->Icursol_main != 10) {
          pSt->Icursol_main -= 2;
        } else {
          pSt->Sub_rtn0--;
          c_old = 10;
        }
      }
      if (c_old != pSt->Icursol_main) {
        Snd_se_stad(0x4040000, 0);
      }
    }
    if (pG->Key_trg & KEY_CONFIRM) {
      Snd_se_stad(0x4060000, 0);
      pSt->Sub_rtn1 = 1;
    } else if (pG->Key_trg & KEY_CANCEL) {
      Snd_se_stad(0x4050000, 0);
      pSt->Sub_rtn0 = 0;
    } else if ((G.Key_trg & KEY_STATUS) && St.Exit_flg == 1) {
      Snd_se_stad(0x4050000, 0);
      St.Sub_rtn0 = 1;
    }
    break;
  case 1:
    if (G.System_flg & SYS_PAD_REPEAT) {
      if (pG->Padd1 & PADD_UP) {
        Snd_se_stad(0x2140000, 0);
        pSt->Sub_rtn1 = 2;
        break;
      } else if (pG->Padd1 & PADD_DOWN) {
        Snd_se_stad(0x2140000, 0);
        pSt->Sub_rtn1 = 3;
        break;
      } else if (pG->Padd1 & PADD_L) {
        if (pG->Key_trg & KEY_CANCEL) {
          goto cancel;
        }
        Snd_se_stad(0x4060000, 0);
        pSt->Ibox_sel = (pSt->Ibox_sel - 5) & 0x3f;
        goto reload;
      } else if (pG->Padd1 & PADD_R) {
        Snd_se_stad(0x4060000, 0);
        pSt->Ibox_sel = (pSt->Ibox_sel + 5) & 0x3f;
        goto reload;
      }
    }
    if (pG->Key_trg & KEY_CANCEL) {
    cancel:
      Snd_se_stad(0x4050000, 0);
      pSt->Sub_rtn1 = 0;
    } else if (pG->Key_trg & KEY_CONFIRM) {
      Snd_se_stad(0x4060000, 0);
      pSt->Sub_rtn1 = 4;
    }
    break;
  case 2:
    pSt->Exit_flg = 0;
    if (pSt->Sub_rtn2++ > 5) {
      if (!(pG->Padd1 & PADD_UP)) {
        pSt->Sub_rtn1 = 1;
      } else {
        Snd_se_stad(0x2140000, 0);
      }
      pSt->Sub_rtn2 = pSt->Ibox_moxe = 0;
      pSt->Ibox_sel = --pSt->Ibox_sel & 0x3f;
    reload:
      i = 0;
      do {
        i++;
      } while (i < 5);
    } else {
      pSt->Ibox_moxe += 3;
    }
    if (pG->Item_boxwork[(pSt->Ibox_sel - 1) & 0x3f].Id) {
      St_disp_name(pSt->Ibox_pos_x + 7, pSt->Ibox_pos_y + 9 + St.Ibox_moxe, 6,
                   pG->Item_boxwork[(pSt->Ibox_sel - 1) & 0x3f].Id);
    } else {
      St_disp_name(pSt->Ibox_pos_x + 7, pSt->Ibox_pos_y + 9 + St.Ibox_moxe, 6, 100);
    }
    break;
  case 3:
    pSt->Exit_flg = 0;
    if (pSt->Sub_rtn2++ > 5) {
      if (!(pG->Padd1 & PADD_DOWN)) {
        pSt->Sub_rtn1 = 1;
      } else {
        Snd_se_stad(0x2140000, 0);
      }
      pSt->Sub_rtn2 = pSt->Ibox_moxe = 0;
      pSt->Ibox_sel++;
      pSt->Ibox_sel = pSt->Ibox_sel & 0x3f;
      i = 0;
      do {
        i++;
      } while (i < 5);
    } else {
      pSt->Ibox_moxe -= 3;
    }
    if (pG->Item_boxwork[(pSt->Ibox_sel + 5) & 0x3f].Id) {
      St_disp_name(pSt->Ibox_pos_x + 7, pSt->Ibox_pos_y + 129 + St.Ibox_moxe, 6,
                   pG->Item_boxwork[(pSt->Ibox_sel + 5) & 0x3f].Id);
    } else {
      St_disp_name(pSt->Ibox_pos_x + 7, pSt->Ibox_pos_y + 129 + St.Ibox_moxe, 6, 100);
    }
    break;
  case 4:
    pSt->Exit_flg = 0;
    pSt->Sub_rtn1 = 0;
    Exchange_item();
    break;
  case 5:
    pSt->Exit_flg = 0;
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      pSt->Sub_rtn1 = 1;
    }
    goto cursol;
  }
  St_disp_name(16, 175, 6, pG->Item_work[pSt->Icursol_main].Id);
cursol:
  St_disp_cursol0(pG->Item_work[pSt->Icursol_main].Size);
}

/* Item box tables (UVs and layout), used by St_init_itembox and St_disp_itembox. */
/* Texture rectangle (u, v, w, h) of each status sprite. */
typedef struct ST_UV {
  uchar u, v, w, h;
} ST_UV;

ST_UV Ibox_char_tbl[25] = {
  {0, 248, 128, 4},
  {0, 252, 128, 4},
  {0, 240, 77, 4},
  {0, 244, 77, 4},
  {12, 60, 3, 153},
  {15, 60, 3, 153},
  {0, 228, 39, 12},
  {0, 0, 128, 20},
  {0, 20, 128, 20},
  {0, 40, 62, 20},
  {62, 40, 62, 20},
  {8, 60, 2, 142},
  {10, 60, 2, 142},
  {0, 60, 8, 130},
  {0, 202, 8, 6},
  {0, 214, 8, 6},
  {0, 190, 6, 2},
  {0, 190, 6, 2},
  {0, 190, 6, 2},
  {0, 190, 6, 2},
  {0, 190, 6, 2},
  {20, 78, 20, 20},
  {20, 116, 20, 20},
  {0, 164, 55, 12},
  {0, 30, 47, 10},
};
uchar f4_tbl[4][4] = {{26, 48, 48, 48}, {46, 48, 48, 48}, {87, 48, 48, 48}, {107, 48, 48, 48}};
short Ibox_pos_tbl[26][2] = {
  {3, 0}, {3, 149}, {131, 0}, {131, 149}, {0, 0}, {208, 0}, {211, 0}, {6, 6}, {6, 127}, {134, 6},
  {134, 127}, {4, 6}, {196, 6}, {199, 11}, {199, 4}, {199, 142}, {200, 12}, {200, 12}, {200, 12}, {200, 12},
  {200, 12}, {94, 5}, {94, 127}, {248, 0}, {252, 1}, {0, 0},
};

long Spr_sprt_put(SPRT *pS, long Tp, long Abr, long Clut);
long Spr_line_put(void *p, long Ot, long Abr, float z);

void Exchange_item(void) {
  STATUS *pSt = &St;
  GLOBAL *pG = &G;
  ITEM_WORK bk_work;
  long space_num;
  ulong sel;
  ulong main;
  ulong type;
  ulong sel_id;
  ulong sel_num;
  ulong i;

  sel = (pSt->Ibox_sel + 2) & 0x3f;
  main = pSt->Icursol_main;
  bk_work.Id = pG->Item_work[main].Id;
  bk_work.Num = pG->Item_work[main].Num;
  bk_work.Size = pG->Item_work[main].Size;
  if (pG->Item_work[main].Size) {
    type = 2;
  } else {
    type = 0;
  }
  if (pG->Item_boxwork[sel].Size) {
    type++;
  }
  sel_id = pG->Item_boxwork[sel].Id;
  sel_num = pG->Item_boxwork[sel].Num;
  if (sel_id >= 20 && sel_id < 32) {
    if (sel_id == pG->Item_work[main].Id) {
      if ((uchar)pG->Item_work[main].Num == Item_data_tbl[sel_id].Item_max) {
        i = pG->Item_work[main].Num;
        pG->Item_work[main].Num = pG->Item_boxwork[sel].Num;
        pG->Item_boxwork[sel].Num = i;
        return;
      }
      i = pG->Item_work[main].Num + sel_num;
      if (i > Item_data_tbl[sel_id].Item_max) {
        pG->Item_work[main].Num = Item_data_tbl[sel_id].Item_max;
        pG->Item_boxwork[sel].Num = i - Item_data_tbl[sel_id].Item_max;
        return;
      }
      goto add;
    }
    if (pG->Item_work[main].Id == 0) {
      i = 0;
      do {
        if (sel_id == pG->Item_work[i].Id &&
            pG->Item_work[i].Num <= Item_data_tbl[pG->Item_work[i].Id].Item_max - sel_num) {
          main = i;
        add:
          pG->Item_work[main].Num += (uchar)sel_num;
          pG->Item_boxwork[sel].Id = 0;
          pG->Item_boxwork[sel].Num = 0;
          pG->Item_boxwork[sel].Size = 0;
          return;
        }
      } while (++i < pG->Max_item_num);
    }
  }
  switch (type) {
  case 0:
    if (pSt->Equip_item_no == main) {
      pSt->Equip_item_no = 0x80;
      pSt->Equip_item_id = 0;
    }
    space_num = Search_item(0);
    if (space_num < main) {
      main = space_num;
    }
    pG->Item_work[main].Id = pG->Item_boxwork[sel].Id;
    pG->Item_work[main].Num = pG->Item_boxwork[sel].Num;
    pG->Item_work[main].Size = pG->Item_boxwork[sel].Size;
    pG->Item_boxwork[sel].Id = bk_work.Id;
    pG->Item_boxwork[sel].Num = bk_work.Num;
    pG->Item_boxwork[sel].Size = bk_work.Size;
    Sort_item();
    break;
  case 1:
    space_num = Search_item(1);
    if (space_num == 1 && pG->Item_work[main].Id == 0) {
    full:
      Mess_set(0xaf0010, 0xe400, 8, 0);
      pSt->Sub_rtn1 = 5;
      break;
    }
    if (space_num == 0) {
      goto full;
    }
    if (pSt->Equip_item_no == main) {
      pSt->Equip_item_no = 0x80;
      pSt->Equip_item_id = 0;
    }
    pG->Item_work[main].Id = 0;
    Sort_item();
    Shift_item(1);
    pG->Item_work[0].Id = pG->Item_work[1].Id = pG->Item_boxwork[sel].Id;
    pG->Item_work[0].Num = pG->Item_work[1].Num = pG->Item_boxwork[sel].Num;
    pG->Item_work[0].Size = 1;
    pG->Item_work[1].Size = 2;
    pG->Item_boxwork[sel].Id = bk_work.Id;
    pG->Item_boxwork[sel].Num = bk_work.Num;
    pG->Item_boxwork[sel].Size = bk_work.Size;
    break;
  case 2:
    if (pG->Item_work[main].Size == 2) {
      if (pSt->Equip_item_no == main || pSt->Equip_item_no == main - 1) {
        pSt->Equip_item_no = 0x80;
        pSt->Equip_item_id = 0;
      }
      pG->Item_work[main].Id = 0;
      Sort_item();
      pG->Item_work[main - 1].Id = 0;
      Sort_item();
    } else if (pG->Item_work[main].Size == 1) {
      if (pSt->Equip_item_no == main || pSt->Equip_item_no == main + 1) {
        pSt->Equip_item_no = 0x80;
        pSt->Equip_item_id = 0;
      }
      pG->Item_work[main].Id = 0;
      Sort_item();
      pG->Item_work[main].Id = 0;
      Sort_item();
    }
    space_num = Search_item(0);
    pG->Item_work[space_num].Id = pG->Item_boxwork[sel].Id;
    pG->Item_work[space_num].Num = pG->Item_boxwork[sel].Num;
    pG->Item_work[space_num].Size = pG->Item_boxwork[sel].Size;
    pG->Item_boxwork[sel].Id = bk_work.Id;
    pG->Item_boxwork[sel].Num = bk_work.Num;
    pG->Item_boxwork[sel].Size = 3;
    break;
  case 3:
    if (pG->Item_work[main].Size == 1) {
      if (pSt->Equip_item_no == main || pSt->Equip_item_no == main + 1) {
        pSt->Equip_item_no = 0x80;
        pSt->Equip_item_id = 0;
      }
      pG->Item_work[main].Id = pG->Item_work[main + 1].Id = pG->Item_boxwork[sel].Id;
      pG->Item_work[main].Num = pG->Item_work[main + 1].Num = pG->Item_boxwork[sel].Num;
      pG->Item_work[main].Size = 1;
      pG->Item_work[main + 1].Size = 2;
      pG->Item_boxwork[sel].Id = bk_work.Id;
      pG->Item_boxwork[sel].Num = bk_work.Num;
      pG->Item_boxwork[sel].Size = 3;
    } else {
      if (pSt->Equip_item_no == main || pSt->Equip_item_no == main - 1) {
        pSt->Equip_item_no = 0x80;
        pSt->Equip_item_id = 0;
      }
      pG->Item_work[main].Id = pG->Item_work[main - 1].Id = pG->Item_boxwork[sel].Id;
      pG->Item_work[main].Num = pG->Item_work[main - 1].Num = pG->Item_boxwork[sel].Num;
      pG->Item_work[main].Size = 2;
      pG->Item_work[main - 1].Size = 1;
      pG->Item_boxwork[sel].Id = bk_work.Id;
      pG->Item_boxwork[sel].Num = bk_work.Num;
      pG->Item_boxwork[sel].Size = 3;
    }
    break;
  }
}

void St_init_itembox(void) {
  POLY_FT4 *pFt4 = (POLY_FT4 *)BG_ADR;
  POLY_F4 *pLine = (POLY_F4 *)(BG_ADR + 0x800);
  TILE *pTile = (TILE *)(BG_ADR + 0x1000);
  SPRT *pSprt = (SPRT *)(BG_ADR + 0x1200);
  ulong Clut = GetClut(0, 487);
  ulong i;
  ulong j;

  i = 25;
  do {
    i--;
    j = 2;
    do {
      pSprt->code = 0;
      pSprt->r0 = 0x80;
      pSprt->g0 = 0x80;
      pSprt->b0 = 0x80;
      pSprt->u0 = Ibox_char_tbl[i].u;
      pSprt->v0 = Ibox_char_tbl[i].v;
      pSprt->w = Ibox_char_tbl[i].w;
      pSprt->h = Ibox_char_tbl[i].h;
      pSprt->clut = 0;
      pSprt++;
    } while (--j);
  } while (i);
  i = 6;
  do {
    i--;
    j = 2;
    do {
      pFt4->u0 = 40;
      pFt4->v0 = (uchar)(i * 30 + 90);
      pFt4->u1 = 80;
      pFt4->v1 = (uchar)(i * 30 + 90);
      pFt4->u2 = 40;
      pFt4->v2 = (uchar)((uchar)(i * 30 + 90) + 30);
      pFt4->u3 = 80;
      pFt4->v3 = (uchar)((uchar)(i * 30 + 90) + 30);
      pFt4->tpage = GetTPage(1, 0, 448, 256);
      pSprt->clut = 0;
      pFt4->code = 0;
      pFt4->r0 = 0x80;
      pFt4->g0 = 0x80;
      pFt4->b0 = 0x80;
      pFt4++;
    } while (--j);
  } while (i);
  i = 4;
  do {
    i--;
    j = 2;
    do {
      pLine->code = 2;
      pLine->tag = 0;
      pLine->r0 = 0x20;
      pLine->g0 = 0x20;
      pLine->b0 = 0x40;
      pLine++;
    } while (--j);
  } while (i);
  i = 6;
  do {
    i--;
    pTile->r0 = 0x80;
    pTile->g0 = 0x20;
    pTile->b0 = 0x20;
    pTile->code = 0;
    pTile++;
  } while (i);
  St.Ibox_pos_x = 7;
  St.Ibox_pos_y = 14;
}

#define setXY0(p, X, Y) ((p)->x0 = (short)(ushort)(X), (p)->y0 = (short)(ushort)(Y))
#define setUV0(p, U, V) ((p)->u0 = (U), (p)->v0 = (V))
#define setRGB0(p, R, G_, B) ((p)->r0 = (R), (p)->g0 = (G_), (p)->b0 = (B))
#define setXYWH(p, X, Y, W, H) \
  ((p)->x0 = (short)(X), (p)->y0 = (short)(Y), (p)->w = (short)(W), (p)->h = (short)(H))
#define setXY4(p, X0, Y0, X1, Y1, X2, Y2, X3, Y3)                                                        \
  ((p)->x0 = (short)(X0), (p)->y0 = (short)(Y0), (p)->x1 = (short)(X1), (p)->y1 = (short)(Y1),           \
   (p)->x2 = (short)(X2), (p)->y2 = (short)(Y2), (p)->x3 = (short)(X3), (p)->y3 = (short)(Y3))
/* Item pictures are 40x30, n to a row. */
#define setUV_item(p, No, n)                                                                             \
  ((p)->u0 = (uchar)((No) % (n) * 40), (p)->v0 = (uchar)((No) / (n) * 30),                               \
   (p)->u1 = (uchar)((No) % (n) * 40 + 39), (p)->v1 = (uchar)((No) / (n) * 30),                          \
   (p)->u2 = (uchar)((No) % (n) * 40), (p)->v2 = (uchar)((No) / (n) * 30 + 30),                          \
   (p)->u3 = (uchar)((No) % (n) * 40 + 39), (p)->v3 = (uchar)((No) / (n) * 30 + 30))
#define setUVWH(p, U, V, W, H)                                                                        \
  ((p)->u0 = (U), (p)->v0 = (V), (p)->u1 = (U) + (W), (p)->v1 = (V), (p)->u2 = (U), (p)->v2 = (uchar)((V) + (H)), \
   (p)->u3 = (U) + (W), (p)->v3 = (uchar)((V) + (H)))

/* Draws the item box screen: the frame, the five visible items with their pictures and names, and the cursor. */
void St_disp_itembox(void) {
  POLY_FT4 *pFt4 = (POLY_FT4 *)BG_ADR;
  POLY_F4 *pLine = (POLY_F4 *)(BG_ADR + 0x800);
  TILE *pTile = (TILE *)(BG_ADR + 0x1000);
  SPRT *pSprt = (SPRT *)(BG_ADR + 0x1200);
  STATUS *pSt = &St;
  GLOBAL *pG = &G;
  uchar *pOt0 = &G.Ot0[pG->Cbuf_id][8];
  uchar *pOt1 = &G.Ot0[pG->Cbuf_id][0x18];
  long x = pSt->Ibox_pos_x;
  long y = pSt->Ibox_pos_y;
  ulong i = 2;
  long Tex_tbl[3] = {14, 15, 16};
  long No;
  long Tex;
  long add_x;
  long add_y;
  long sel;

  if (pG->Cbuf_id) {
    pSprt++;
    pFt4++;
    pTile++;
    pLine++;
  }
  if (Move_sw) {
    Move_x -= 2;
  } else {
    Move_x += 2;
  }
  if (Move_x >= 63) {
    Move_x = 63;
    Move_sw = 1;
  }
  if (Move_x <= 0) {
    Move_x = 0;
    Move_sw = 0;
  }
  setXY0(pSprt, Ibox_pos_tbl[24][0] + x, Ibox_pos_tbl[24][1] + y);
  if (pSt->Sub_rtn0 == 2) {
    setRGB0(pSprt, 128, 128, 128);
  } else {
    setRGB0(pSprt, 64, 64, 64);
  }
  pSprt->clut = 0;
  Spr_sprt_put(pSprt, 11, 2, 0x7a90);
  pSprt += 2;
  setXY0(pSprt, Ibox_pos_tbl[23][0] + x, Ibox_pos_tbl[23][1] + y);
  pSprt->clut = 0;
  Spr_sprt_put(pSprt, 18, 2, 0x7920);
  pSprt += 2;
  setXY0(pSprt, Ibox_pos_tbl[22][0] + x, Ibox_pos_tbl[22][1] + y);
  if ((pG->Padd1 & (PADD_DOWN | PADD_R)) && pSt->Sub_rtn1) {
    setUV0(pSprt, 18, 100);
  } else {
    setUV0(pSprt, 18, 120);
  }
  pSprt->clut = 0;
  Spr_sprt_put(pSprt, 29, 2, 0x79d0);
  pSprt += 2;
  setXY0(pSprt, Ibox_pos_tbl[21][0] + x, Ibox_pos_tbl[21][1] + y);
  if ((pG->Padd1 & (PADD_UP | PADD_L)) && pSt->Sub_rtn1) {
    setUV0(pSprt, 18, 60);
  } else {
    setUV0(pSprt, 18, 80);
  }
  pSprt->clut = 0;
  Spr_sprt_put(pSprt, 29, 2, 0x79d0);
  pSprt += 2;
  i = 5;
  do {
    i--;
    setXY0(pSprt, x + Ibox_pos_tbl[20 - i][0], y + Ibox_pos_tbl[20 - i][1] + ((pSt->Ibox_sel + i) & 0x3f) * 2);
    pSprt->clut = 0;
    Spr_sprt_put(pSprt, 29, 3, 0x79d0);
    pSprt += 2;
  } while (i != 0);
  i = 16;
  do {
    i--;
    setXY0(pSprt, x + Ibox_pos_tbl[i][0], y + Ibox_pos_tbl[i][1]);
    pSprt->clut = 0;
    Spr_sprt_put(pSprt, 29, 5, 0x79d0);
    pSprt += 2;
  } while (i != 0);
  if (pSt->Sub_rtn1 == 2 || pSt->Sub_rtn1 == 3) {
    if (pSt->Sub_rtn1 == 2) {
      add_y = -20;
      sel = -1;
    }
    if (pSt->Sub_rtn1 == 3) {
      add_y = 100;
      sel = 5;
    }
    Tex = pG->Item_boxwork[(pSt->Ibox_sel + sel) & 0x3f].Id;
    No = Tex % 48;
    Tex = Tex / 48;
    if (Tex == 2) {
      setUV_item(pFt4, No, 3);
    } else {
      setUV_item(pFt4, No, 6);
    }
    add_x = 24;
    setXY4(pFt4, x + 146, 27 + y + add_y + pSt->Ibox_moxe, x + add_x + 147, 27 + y + add_y + pSt->Ibox_moxe, x + 146,
           46 + y + add_y + pSt->Ibox_moxe, x + add_x + 147, 46 + y + add_y + pSt->Ibox_moxe);
    pFt4->clut = 0;
    Spr_ft4_put(pFt4, Tex_tbl[Tex], 10, 0x7950);
    if (pG->Item_boxwork[(pSt->Ibox_sel + sel) & 0x3f].Size) {
      pFt4->x0 += 24;
      pFt4->x1 += 24;
      pFt4->x2 += 24;
      pFt4->x3 += 24;
      No -= 10;
      setUV_item(pFt4, No, 3);
      Spr_ft4_put(pFt4, 16, 10, 0x7950);
    }
  }
  pFt4 += 2;
  i = 5;
  do {
    i--;
    if (pG->Item_boxwork[(pSt->Ibox_sel + i) & 0x3f].Size) {
      setUVWH(pFt4, 40, (uchar)(i * 30 + 90), 40, 30);
      add_x = 24;
    } else {
      setUVWH(pFt4, 40, (uchar)(i * 30 + 90), 40, 30);
      add_x = 24;
    }
    setXY4(pFt4, x + 146, 27 + y + i * 20 + pSt->Ibox_moxe, x + add_x + 147, 27 + y + i * 20 + pSt->Ibox_moxe, x + 146,
           46 + y + i * 20 + pSt->Ibox_moxe, x + add_x + 147, 46 + y + i * 20 + pSt->Ibox_moxe);
    pFt4->clut = 0;
    Tex = pG->Item_boxwork[(i + pSt->Ibox_sel) & 0x3f].Id;
    No = Tex % 48;
    Tex = Tex / 48;
    if (Tex == 2) {
      setUV_item(pFt4, No, 3);
    } else {
      setUV_item(pFt4, No, 6);
    }
    Spr_ft4_put(pFt4, Tex_tbl[Tex], 10, 0x7950);
    if (pG->Item_boxwork[(pSt->Ibox_sel + i) & 0x3f].Size) {
      pFt4->x0 += 24;
      pFt4->x1 += 24;
      pFt4->x2 += 24;
      pFt4->x3 += 24;
      No -= 10;
      setUV_item(pFt4, No, 3);
      Spr_ft4_put(pFt4, 16, 10, 0x7950);
    }
    pFt4 += 2;
    if (pG->Item_boxwork[(i + pSt->Ibox_sel) & 0x3f].Id) {
      St_disp_name(x + 7, 29 + i * 20 + y + pSt->Ibox_moxe, 6, pG->Item_boxwork[(pSt->Ibox_sel + i) & 0x3f].Id);
    } else {
      St_disp_name(x + 7, 29 + i * 20 + y + pSt->Ibox_moxe, 6, 100);
    }
  } while (i != 0);
  setXYWH(pTile, x + 6, 8 + y + (63 - ((pSt->Ibox_sel - 4) & 0x3f)) * 20 + pSt->Ibox_moxe, x + 196,
          8 + y + (63 - ((pSt->Ibox_sel - 4) & 0x3f)) * 20 + pSt->Ibox_moxe);
  if ((((pSt->Ibox_sel + 2) & 0x3f) <= 4 && ((pSt->Ibox_sel + 2) & 0x3f) >= 0) || ((pSt->Ibox_sel + 2) & 0x3f) == 63) {
    Spr_line_put(pTile, 6, 0, 10.0f);
  }
  pTile += 2;
  i = 4;
  do {
    i--;
    setXY4(pLine, x + 6, y + f4_tbl[i][0], x + 197, y + f4_tbl[i][0], x + 6,
           y + f4_tbl[i][0] + 20, x + 197, y + f4_tbl[i][0] + 20);
    setRGB0(pLine, f4_tbl[i][1], f4_tbl[i][2], f4_tbl[i][3]);
    Spr_f4_put(pLine, 5, 0);
    pLine += 2;
  } while (i != 0);
  i = 2;
  do {
    i--;
    setXYWH(pTile, x + 6, (short)(66 + y + i * 20) + 1, x + 196, (short)(66 + y + i * 20) + 1);
    if (pSt->Sub_rtn1) {
      setRGB0(pTile, (uchar)(Move_x + 80), (uchar)(Move_x + 64), (uchar)(Move_x & 0x1f));
    } else {
      setRGB0(pTile, 48, 32, 8);
    }
    Spr_line_put(pTile, 6, 0, 10.0f);
    pTile += 2;
  } while (i != 0);
}
