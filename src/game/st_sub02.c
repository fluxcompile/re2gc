#include "sce.h"
#include "byteorder.h"
#include "debug_print.h"
#include "esp.h"
#include "gxt.h"
#include "main.h"
#include "pad.h"
#include "sound.h"
#include "spr.h"
#include "status.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

/* The scenario's key item, taken straight to the special slot (G-virus sample / vaccine). */
#ifndef CLAIRE
#define ITEM_KEY 0x52
#else
#define ITEM_KEY 0x4e
#endif

long Mess_set(ulong Pos_xy, ushort Attr, ulong Mess_no, ulong Stop_data);
void St_get_check(void);
void St_get_item(void);
void St_get_file(void);
void St_disp_file2(void);
ulong Spr_sprt_put(SPRT *sp, long w, long h, long attr);

char file_name[0x28] = "common/file/file??u.bin";
void (*St_getitem_proc_tbl[5])(void) = {St_fade_out_set, St_fade_out_wait, St_get_check, St_get_item, St_get_file};

void St_init02(void) {
  static STATUS *pSt;
  static long n;
  GXT_TEX *pInfo0;
  GXT_TEX *pInfo1;
  uchar *p;
  ulong ofs;
  long c;

  if (Sce_skip_flg != 0) {
    Sce_skip_flg &= 0x10;
  }
  switch (pCtcb->Sub_rtn) {
    case 0:
      Pad_mode_select(1);
      pSt = &St;
      if (G.Get_item_id >= 0x68) {
        goto file;
      }
      pSt->Main_rtn = 1;
      pSt->Sub_rtn0 = 2;
      pSt->File_flg = 0;
      if (!St_item_tim_load(G.Get_item_id, BG_ADR + 0x8000)) {
        return;
      }
      St_init_disp_itp(1);
      St_init_disp_frame(0);
      Fade_set(0x200, -0x1800, 7, 1);
      Task_sleep(1);
      pCtcb->Sub_rtn = 1;
      break;
    case 1:
      St_disp_itp(1);
      St_disp_itemlist();
      St_disp_num();
      St_disp_equip();
      Check_pl_life();
      St_disp_ECG();
      St_disp_face();
      St_disp_message();
      St_disp_frame(0);
      St_disp_menu0();
      if (!Fade_status(0)) {
        Task_sleep(1);
        return;
      }
      pCtcb->Sub_rtn = 0;
      break;
    file:
      n = St_file_add(G.Get_item_id - 0x68);
      pSt->F_sel_book = (uchar)(n / 8);
      pSt->F_sel_file = (uchar)(n % 8);
      pSt->F_page_no = 0;
      pSt->File_flg = 1;
      file_name[16] = (G.Get_item_id - 0x68) / 16 + '0';
      if ((G.Get_item_id - 0x68) % 16 < 10) {
        c = (G.Get_item_id - 0x68) % 16 + '0';
      } else {
        c = (G.Get_item_id - 0x68) % 16 + 'a' - 10;
      }
      file_name[17] = (char)c;
      DEBUG_PRINT("file item %x", G.Get_item_id);
      if (!Snd_file_load(file_name, BG_ADR + 0x8000, 4)) {
        DEBUG_NOP();
        return;
      }
      p = Spr_tmp_buf(0x8100, 1);
      Adt_unpack_mem(BG_ADR + 0x8080, p);
      if (!Tera_tex_load(0x1e, p, 1, 0x590)) {
        DEBUG_NOP();
        return;
      }
      pInfo0 = Tera_tex_get(0x1e);
      if (pInfo0->clut_x != 0x200 || pInfo0->clut_y != 0x1f6) {
        Gxt_tlut_move(pInfo0->clut_x, pInfo0->clut_y, 0x200, 0x1f6);
      }
      ofs = Swap32(*(ulong *)(BG_ADR + 0x8004));
      Adt_unpack_mem((uchar *)(BG_ADR + 0x8080) + ofs, p);
      if (!Tera_tex_load(0x1f, p, 1, 0x5d0)) {
        DEBUG_NOP();
        return;
      }
      pInfo1 = Tera_tex_get(0x1f);
      if (pInfo1->clut_x != 0x200 || pInfo1->clut_y != 0x1f7) {
        Gxt_tlut_move(pInfo1->clut_x, pInfo1->clut_y, 0x200, 0x1f7);
      }
      ofs = Swap32(*(ulong *)(BG_ADR + 0x8008));
      Adt_unpack_mem((uchar *)(BG_ADR + 0x8080) + ofs, p);
      if (!Tera_tex_load(0x1d, p, 1, 0x610)) {
        DEBUG_NOP();
        return;
      }
      Spr_tmp_buf(0, 0);
      Bg_set_mode(2, 0);
      St_init_disp_file();
      pSt->File_pos_x = 0x138;
      Fade_set(0x200, -0x1800, 7, 1);
      pCtcb->Sub_rtn = 3;
      Task_sleep(1);
      break;
    case 2:
      break;
    case 3:
      St_disp_file2();
      if (!Fade_status(0)) {
        Task_sleep(1);
        return;
      }
      Snd_se_stad(0x4080000, 0);
      pSt->Main_rtn = 1;
      pSt->Sub_rtn0 = 4;
      pSt->Sub_rtn1 = 3;
      pCtcb->Sub_rtn = 0;
      break;
  }
}

char move_tbl[11][4] = {
  {16, 8, -1, 13},
  {14, 9, -1, 15},
  {16, 11, 1, 13},
  {14, 11, 1, 15},
  {17, 15, 3, 13},
  {14, 10, 3, 15},
  {18, 8, 6, 13},
  {14, 10, 5, 15},
  {17, 11, 8, 13},
  {14, 10, 7, 15},
  {14, 2, -3, 15}
};
short f_x;
short f_y;
long add_y;
short xx;
short yy;
uchar timer;
ulong item_ofs_tbl[0x80];

void St_main02(void) {
  (*St_getitem_proc_tbl[St.Sub_rtn0])();
  if (!pCtcb->Stop && St.File_flg == 0) {
    St_disp_itp(1);
    St_disp_itemlist();
    St_disp_num();
    St_disp_equip();
    Check_pl_life();
    St_disp_ECG();
    St_disp_face();
    St_disp_message();
    St_disp_frame(0);
    St_disp_menu0();
  }
}

void St_get_check(void) {
  long num;
  SCE_AOT *pAot;
  ushort *pData;
  ulong i;

  num = Search_item(1);
  pAot = G.pAot_data;
  i = 0;
  if (pAot->Type & 0x80) {
    pData = &pAot->Data[4];
  } else {
    pData = pAot->Data;
  }
  if (G.Get_item_id == ITEM_KEY) {
    St.Sub_rtn0 = 3;
    St.Sub_rtn1 = 0x13;
    St.Sub_rtn2 = 0;
    return;
  }
  if (G.Get_item_id >= 0x14 && G.Get_item_id < 0x20) {
    do {
      if (G.Get_item_id == G.Item_work[i].Id &&
          G.Item_work[i].Num <= Item_data_tbl[G.Item_work[i].Id].Item_max - Swap16(pData[1])) {
        St.Same_id_work_no = i;
        St.Sub_rtn2 = 1;
        goto full;
      }
    } while (++i < G.Max_item_num);
  }
  if (num > 0) {
    if (num == 1 && Check_item_space(G.Get_item_id)) {
      Mess_set(0xaf0010, 0xe400, 4, 0);
    } else {
    full:
      Mess_set(0xaf0010, 0xe400, 0, 0);
      St.Sub_rtn1 = 1;
    }
  } else {
    Mess_set(0xaf0010, 0xe400, 1, 0);
  }
  St.Sub_rtn0 = 3;
}

void St_get_item(void) {
  STATUS *pSt;
  ulong w_no;
  SCE_AOT *pAot;
  ushort *pData;
  ulong D0;
  ulong Om_no;

  pSt = &St;
  switch (pSt->Sub_rtn1) {
    case 0:
      if (Moji.Mess_flg & MESSF_ACTIVE) {
        break;
      }
      Snd_se_stad(0x4050000, 0);
      pSt->Sub_rtn0 = 0;
      break;
    case 1:
      if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
        if (!(Moji.Mess_flg & MESSF_SEL_NO)) {
          if (pSt->Sub_rtn2) {
            w_no = pSt->Same_id_work_no;
          } else {
            w_no = Search_item(0);
          }
          if (G.Get_item_id == ITEM_KEY) {
            Snd_se_stad(0x4060000, 0);
            w_no = 10;
          }
          f_x = move_tbl[w_no][0];
          f_y = move_tbl[w_no][1];
          add_y = move_tbl[w_no][2];
          pSt->Sub_rtn3 = move_tbl[w_no][3];
          pSt->Sub_rtn1 = 2;
        } else {
          pSt->Sub_rtn1 = 4;
        }
      }
      break;
    case 2:
      if (pSt->Sub_rtn3) {
        f_x += pSt->Sub_rtn3 + 8;
        f_y += (short)add_y;
        xx -= 6;
        if (xx <= 45) {
          xx = 45;
        }
        if ((yy -= 4) <= 30) {
          yy = 30;
        }
        pSt->Sub_rtn3--;
      }
      if (++timer == 18) {
        pSt->Sub_rtn1++;
      }
      break;
    case 3:
      pAot = G.pAot_data;
      pAot->Id = 0;
      if (pAot->Type & 0x80) {
        pData = &pAot->Data[4];
      } else {
        pData = pAot->Data;
      }
      if (Hard_flg) {
        if (G.Get_item_id == 0x14) {
          if (Swap16(pData[1]) == 0xf) {
            pData[1] = Swap16(10);
          } else {
            pData[1] = Swap16(0x14);
          }
        }
        if (G.Get_item_id == 0x15) {
          pData[1] = Swap16(5);
        }
        if (G.Get_item_id == 0x16) {
          pData[1] = Swap16(6);
        }
        if (G.Get_item_id == 0x18) {
          pData[1] = Swap16(4);
        }
        if (G.Get_item_id == 0x19) {
          pData[1] = Swap16(4);
        }
        if (G.Get_item_id == 0x1a) {
          pData[1] = Swap16(4);
        }
        if (G.Get_item_id == 0x1d) {
          pData[1] = Swap16(12);
        }
      }
      if (pSt->Sub_rtn2) {
        G.Item_work[pSt->Same_id_work_no].Num += Swap16(pData[1]);
      } else if (G.Get_item_id == ITEM_KEY) {
        Set_iwork(10, ITEM_KEY, 1, 0);
      } else {
        Set_item(G.Get_item_id, Swap16(pData[1]), (ulong *)(BG_ADR + 0xa1a0));
      }
      G.Get_id = Swap16(pData[0]);
      if (G.Stage_no >= 4) {
        Flg_on(G.Item_flg2, Swap16(pData[2]));
        DEBUG_PRINT("item flag %d %d", Swap16(pData[2]) >> 5, Swap16(pData[2]) & 0x1f);
      } else {
        Flg_on(G.Item_flg, Swap16(pData[2]));
        DEBUG_PRINT("item flag %d %d", Swap16(pData[2]) >> 5, Swap16(pData[2]) & 0x1f);
      }
      Om_no = ((uchar *)pData)[6];
      if (Om_no < 32) {
        G.Ob_model[Om_no].Be_flg = 0;
        D0 = ((uchar *)pData)[7];
        if (D0 & 0x80) {
          D0 = (D0 & 0x60) >> 5;
          if (D0 == 0) {
            D0 = 1;
          }
          D0 = (D0 << 3) + 7;
          Esp_kill(5, D0, &G.Ob_model[Om_no].M);
        }
      }
      Mess_set(0xaf0010, 0xe400, 6, 0);
      pSt->Sub_rtn1 = 0;
      break;
    case 4: case 5: case 6: case 7: case 8: case 9: case 10: case 11:
    case 12: case 13: case 14: case 15: case 16: case 17:
      pSt->Sub_rtn1++;
      break;
    case 18:
      Snd_se_stad(0x4050000, 0);
      pSt->Sub_rtn0 = 0;
      break;
    case 19:
      if (St.Sub_rtn2++ > 50) {
        pSt->Sub_rtn1++;
      }
      break;
    case 20:
      pSt->Sub_rtn1 = 2;
      pSt->Sub_rtn2 = 0;
      f_x = move_tbl[10][0];
      f_y = move_tbl[10][1];
      add_y = move_tbl[10][2];
      pSt->Sub_rtn3 = move_tbl[10][3];
      Snd_se_stad(0x4060000, 0);
      break;
  }
}

void St_disp_file2(void) {
  SPRT *sp;
  uchar *pOt;
  STATUS *pSt;
  ulong page_max;
  ulong i;
  ulong ofs;
  long h;

  sp = (SPRT *)(BG_ADR + 0x4100);
  pOt = &G.Ot0[G.Cbuf_id][0x14];
  pSt = &St;
  page_max = File_data[G.File_tag_bk[St.F_sel_book * 8 + St.F_sel_file]].Page_max;
  i = 2;
  if (pSt->St_type == 2) {
    ofs = 8;
  } else {
    ofs = 0;
  }
  if (G.Cbuf_id) {
    sp++;
  }
  sp->x0 = pSt->File_pos_x;
  sp->y0 = pSt->File_pos_y;
  sp->clut = 0;
  Spr_sprt_put(sp, 0x1d, 10, 0x7e20);
  sp += 2;
  h = sp->h;
  sp->clut = 0;
  sp->x0 = 100;
  sp->y0 = 60;
  if (h >= 0x80) {
    sp->v0 = h;
    sp->h = 0x80 - h;
    Spr_sprt_put(sp, 0x1e, 0xf, 0x7da0);
    sp->v0 = 0;
    sp->h = 0x80;
    Spr_sprt_put(sp, 0x1f, 0xf, 0x7de0);
  } else {
    sp->v0 = 0x80 - h;
    sp->h = h;
    Spr_sprt_put(sp, 0x1f, 0xf, 0x7de0);
  }
  sp += 2;
  if (pSt->F_page_no == page_max) {
    sp->w = 42;
    sp->h = 14;
    sp->u0 = 0;
    sp->v0 = 32;
    sp->x0 = 280;
    sp->y0 = 110;
    sp->clut = 0;
    if (pSt->Sub_rtn1 == 1) {
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
    } else {
      sp->r0 = 48;
      sp->g0 = 48;
      sp->b0 = 48;
    }
  } else {
    sp->w = 12;
    sp->h = 13;
    sp->u0 = 42;
    sp->v0 = 24;
    sp->x0 = pSt->blink_sw0 * 3 + 282;
    sp->y0 = 110;
    sp->clut = 0;
    sp->r0 = 128;
    sp->g0 = 128;
    sp->b0 = 128;
  }
  if (pSt->Sub_rtn1 <= 1) {
    if (pSt->F_page_no == page_max) {
      Spr_sprt_put(sp, 0xd, 6, 0x7c10);
    } else {
      Spr_sprt_put(sp, 0x14, 6, 0x5001);
    }
  }
  sp += 2;
  sp->r0 = 128;
  sp->g0 = 128;
  sp->b0 = 128;
  sp->x0 = 12 - pSt->blink_sw0 * 3;
  sp->y0 = 110;
  if (pSt->Sub_rtn1 == 0 && pSt->F_page_no) {
    Spr_sprt_put(sp, 0x14, 6, 0x5001);
  }
}

uchar add_tbl[12] = {1, 2, 4, 6, 8, 10, 16, 32, 48, 64, 96, 112};

void St_get_file(void) {
  STATUS *pSt;
  GLOBAL *pG;
  ushort *pData;
  SCE_AOT *pAot;
  ulong D0;
  ulong Om_no;
  uchar *p;
  uchar *p2;
  ulong page_max;
  ulong ofs;
  ulong ofs2;

  pG = &G;
  pSt = &St;
  switch (pSt->Sub_rtn1) {
    case 0:
      page_max = File_data[G.File_tag_bk[pSt->F_sel_book * 8 + pSt->F_sel_file]].Page_max;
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
      if (pG->Key_trg & KEY_CANCEL) {
        pSt->Sub_rtn1 = 6;
        Mess_set(0xaf0010, 0xe400, 10, 0);
        Snd_se_stad(0x4050000, 0);
      } else if ((G.System_flg & SYS_PAD_REPEAT) && (pG->Padd1 & (PADD_LEFT | PADD_RIGHT))) {
        if (pG->Padd1 & PADD_RIGHT) {
          if (page_max > pSt->F_page_no) {
            pSt->F_page_no++;
            pSt->Sub_rtn1 = 2;
            goto turn;
          }
          pSt->Sub_rtn1 = 1;
          Snd_se_stad(0x4040000, 0);
        }
        if ((pG->Padd1 & PADD_LEFT) && pSt->F_page_no) {
          pSt->F_page_no--;
          pSt->Sub_rtn1 = 4;
        turn:
          Snd_se_stad(0x4080000, 0);
        }
      }
      St_disp_file2();
      break;
    case 1:
      if ((G.System_flg & SYS_PAD_REPEAT) && (pG->Padd1 & PADD_LEFT)) {
        pSt->Sub_rtn1 = 0;
        pSt->blink_sw0 = 0;
        pSt->blink_timer0 = 2;
      }
      if (pG->Key_trg & (KEY_CANCEL | KEY_CONFIRM)) {
        pSt->Sub_rtn1 = 6;
        Mess_set(0xaf0010, 0xe400, 10, 0);
        Snd_se_stad(0x4060000, 0);
      }
      St_disp_file2();
      break;
    case 2:
    case 3:
      if (pSt->Sub_rtn2++ > 10) {
        if (pSt->Sub_rtn1 == 2) {
          *(ushort *)&G.Ctpage = Swap16(0xa17);
          p = Spr_tmp_buf(0x8100, 1);
          ofs = Swap32(((ulong *)(BG_ADR + 0x8000))[pSt->F_page_no + 2]);
          Adt_unpack_mem((uchar *)(BG_ADR + 0x8080) + ofs, p);
          if (!Tera_tex_load(0x1d, p, 1, 0x610)) {
            DEBUG_NOP();
            return;
          }
          Spr_tmp_buf(0, 0);
          pSt->File_pos_x = 0x138;
          pSt->Sub_rtn1 = 3;
        } else {
          pSt->Sub_rtn1 = 0;
        }
        pSt->Sub_rtn2 = 0;
        pSt->blink_sw0 = 0;
        pSt->blink_timer0 = 2;
      } else if (pSt->Sub_rtn1 == 2) {
        pSt->File_pos_x -= add_tbl[pSt->Sub_rtn2];
      } else {
        pSt->File_pos_x -= add_tbl[11 - pSt->Sub_rtn2];
      }
      St_disp_file2();
      break;
    case 4:
    case 5:
      if (pSt->Sub_rtn2++ > 10) {
        if (pSt->Sub_rtn1 == 4) {
          *(ushort *)&G.Ctpage = Swap16(0xa17);
          p2 = Spr_tmp_buf(0x8100, 1);
          ofs2 = Swap32(((ulong *)(BG_ADR + 0x8000))[pSt->F_page_no + 2]);
          Adt_unpack_mem((uchar *)(BG_ADR + 0x8080) + ofs2, p2);
          if (!Tera_tex_load(0x1d, p2, 1, 0x610)) {
            DEBUG_NOP();
            return;
          }
          Spr_tmp_buf(0, 0);
          pSt->File_pos_x = -262;
          pSt->Sub_rtn1 = 5;
        } else {
          pSt->Sub_rtn1 = 0;
        }
        pSt->Sub_rtn2 = 0;
        pSt->blink_sw0 = 0;
        pSt->blink_timer0 = 2;
      } else if (pSt->Sub_rtn1 == 4) {
        pSt->File_pos_x += add_tbl[pSt->Sub_rtn2];
      } else {
        pSt->File_pos_x += add_tbl[11 - pSt->Sub_rtn2];
      }
      St_disp_file2();
      break;
    case 6:
      if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
        pAot = G.pAot_data;
        pAot->Id = 0;
        if (pAot->Type & 0x80) {
          pData = &pAot->Data[4];
        } else {
          pData = pAot->Data;
        }
        pG->Get_id = Swap16(pData[0]);
        if (G.Stage_no >= 4) {
          Flg_on(G.Item_flg2, Swap16(pData[2]));
        } else {
          Flg_on(G.Item_flg, Swap16(pData[2]));
        }
        Om_no = ((uchar *)pData)[6];
        if (Om_no != 0xff) {
          pG->Ob_model[Om_no].Be_flg = 0;
        }
        D0 = ((uchar *)pData)[7];
        if (D0 & 0x80) {
          D0 = (((D0 & 0x60) >> 5) << 3) + 7;
          Esp_kill(5, D0, &G.Ob_model[Om_no].M);
        }
        Snd_se_stad(0x4050000, 0);
        pSt->Sub_rtn0 = 0;
      }
      break;
  }
}

long St_item_tim_load(ulong Id, void *pBuf) {
  Dvd_part_read("common/bin/itemdata.bin", item_ofs_tbl, 0, 0x200, 4);
  if (!Adt_load_ofs("common/bin/itemdata.bin", pBuf, Swap32(item_ofs_tbl[Id]), 4)) {
    Load_error("st_sub02.c", 0x416);
    return 0;
  }
  if (!Tera_tex_load(0x11, pBuf, 1, 0x510)) {
    return 0;
  }
  return 1;
}
