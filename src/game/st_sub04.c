#include "status.h"
#include "d_put.h"
#include "debug_print.h"
#include "em_sub.h"
#include "gc_misc.h"
#include "libgte.h"
#include "main.h"
#include "spr.h"
#include "sub.h"
#include "system.h"

typedef struct ECG_POINT {
  uchar Y;
  uchar H;
} ECG_POINT;

ulong Spr_sprt_put(SPRT *sp, long w, long h, long attr);
void Spr_line_put(LINE_F2 *p, long ot, long abr, float w);

extern short N_pos[18][2];
extern uchar Cursol0_char_tbl[3][4];
extern short Cursol0_pos_tbl[9][2];
extern uchar Cursol1_char_tbl[3][4];
extern short Cursol1_pos_tbl[9][2];
extern uchar Face_char_tbl[13][4];
extern uchar Face_subchar_tbl[10][4];
extern short Face_pos_tbl[13][2];
extern short Face_subpos_tbl[10][2];
extern uchar Message_char_tbl[17][4];
extern short Message_pos_tbl[17][2];
extern uchar Frame_char_tbl[17][4];
extern short Frame_pos_tbl[17][2];
extern uchar Menu0_char_tbl[8][4];
extern short Menu0_pos_tbl[8][2];
extern uchar Menu1_char_tbl[9][4];
extern short Menu1_pos_tbl[9][2];
extern uchar Itemlist_char_tbl[7][4];
extern short Itemlist_pos_tbl[7][2];
extern uchar Equip_char_tbl[7][4];
extern short Equip_pos_tbl[7][2];
extern uchar Ecg_col_tbl[5][6];
extern ECG_POINT *Ecg_line_tbl[5];
extern uchar ECG_char_tbl[2][4];
extern uchar Itemget_char[8][4];

extern long v_p[3];
extern long v_r[3];
extern long St_om_ofs[5];

void model_disp(MD_WORK *pOm, ulong type, ulong no);

SPRT *print_num(SPRT *sp, ulong in, ulong pos, ulong mode);

static uchar Print_num_buf[4];
static ulong St_light_no;

void St_init_disp_num(void) {
  SPRT *sp;
  ulong i;

  sp = (SPRT *)(BG_ADR + 0x1600);
  i = 160;
  do {
    i--;
    sp->code = 0;
    sp->r0 = 128;
    sp->g0 = 128;
    sp->b0 = 128;
    sp->w = 8;
    sp->h = 9;
    sp++;
  } while (i != 0);
}

void St_disp_num(void) {
  ulong i;
  SPRT *sp;
  STATUS *pSt;
  ITEM_WORK *i_work;
  ITEM_DATA *i_data;
  ulong pps;
  ulong per;
  long add;

  sp = (SPRT *)(BG_ADR + 0x1600);
  pSt = &St;
  i_data = Item_data_tbl;
  i = 13;
  pps = 0;
  if (G.Cbuf_id != 0) {
    sp++;
  }
  sp = sp;
  i_data = i_data;
  do {
    i--;
    i_work = &G.Item_work[i];
    if (i_data[i_work->Id].Item_num_col & 0x80) {
      per = 10;
    } else {
      per = 0;
    }
    if (i_work->Size == 2 || i >= G.Max_item_num) {
      sp += 8;
    } else {
      sp = print_num(sp, i_work->Num, ((N_pos[i][0] + pSt->Itemlist_pos_x) << 16) + N_pos[i][1] + pSt->Itemlist_pos_y,
                     (per << 16) + i_data[i_work->Id].Item_num_col);
    }
  } while (i != 0);
  i_work = &G.Item_work[pSt->Equip_item_no];
  if (pSt->Equip_item_no != 0x80) {
    if (i_data[i_work->Id].Item_num_col & 0x80) {
      per = 10;
    } else {
      per = 0;
    }
    if (i_work->Size == 0) {
      pps = 20;
    }
    if (pSt->St_type == 1) {
      pps += 54;
    }
    sp = print_num(sp, i_work->Num,
                   ((N_pos[11][0] + pSt->Itemlist_pos_x + pps) << 16) + (N_pos[11][1] + pSt->Itemlist_pos_y),
                   (per << 16) + i_data[i_work->Id].Item_num_col);
  } else {
    sp += 8;
  }
  if (pSt->St_type == 1) {
    if (pSt->Sub_rtn1 == 3) {
      i_work = &G.Item_boxwork[(pSt->Ibox_sel + 5) & 0x3f];
      add = 82;
    }
    if (pSt->Sub_rtn1 == 2) {
      i_work = &G.Item_boxwork[(pSt->Ibox_sel - 1) & 0x3f];
      add = -38;
    }
    if (i_data[i_work->Id].Item_num_col & 0x80) {
      per = 10;
    } else {
      per = 0;
    }
    if (pSt->Sub_rtn1 == 2 || pSt->Sub_rtn1 == 3) {
      sp = print_num(sp, i_work->Num,
                     ((N_pos[i + 12][0] + pSt->Itemlist_pos_x) << 16) + (pSt->Itemlist_pos_y + pSt->Ibox_moxe + add),
                     (per << 16) + i_data[i_work->Id].Item_num_col);
    }
    i = 5;
    do {
      i--;
      i_work = &G.Item_boxwork[(pSt->Ibox_sel + i) & 0x3f];
      if (i_data[i_work->Id].Item_num_col & 0x80) {
      per = 10;
    } else {
      per = 0;
    }
      sp = print_num(sp, i_work->Num,
                     ((N_pos[i + 13][0] + pSt->Itemlist_pos_x) << 16) + N_pos[i + 13][1] + pSt->Itemlist_pos_y +
                         pSt->Ibox_moxe,
                     (per << 16) + i_data[i_work->Id].Item_num_col);
    } while (i != 0);
  }
}

SPRT *print_num(SPRT *sp, ulong in, ulong pos, ulong mode) {
  uchar *pOt;
  ulong j;
  ulong offset_x;

  pOt = &G.Ot0[G.Cbuf_id][0xc];
  offset_x = 0;
  if ((mode & 0x7f) == 4) {
    sp += 8;
    return sp;
  }
  if (in == 255) {
    goto blank;
  }
  Print_num_buf[3] = in / 100;
  Print_num_buf[2] = in % 100 / 10;
  Print_num_buf[1] = in % 100 % 10;
  Print_num_buf[0] = mode >> 16;
  if ((mode & 0x10) == 0x10) {
  blank:
    j = 2;
    do {
      j--;
      sp->x0 = (short)((pos >> 16) + offset_x);
      sp->y0 = (short)(pos & 0xffff);
      sp->u0 = (uchar)(32 - j * 8);
      sp->v0 = 0x2f;
      sp->clut = (short)(mode & 0xf);
      if (sp->clut < 4) {
        Spr_sprt_put(sp, 0x14, 7, ((sp->clut + 0x140) << 6) | 1);
      } else {
        Spr_sprt_put(sp, 0x14, 7, 0x7920);
      }
      offset_x += 7;
      sp += 2;
    } while (j != 0);
    sp += 4;
  } else {
    j = 4;
    do {
      j--;
      if ((Print_num_buf[3] || j != 3) && (Print_num_buf[3] || Print_num_buf[2] || j != 2) &&
          (Print_num_buf[0] || j != 0)) {
        sp->x0 = (short)((pos >> 16) + offset_x);
        sp->y0 = (short)(pos & 0xffff);
        if (Print_num_buf[j] < 8) {
          sp->u0 = (uchar)(Print_num_buf[j] << 3);
          sp->v0 = 0x26;
        } else {
          Print_num_buf[j] -= 8;
          sp->u0 = (uchar)(Print_num_buf[j] << 3);
          sp->v0 = 0x2f;
        }
        sp->clut = (short)(mode & 0xf);
        if (sp->clut < 4) {
          Spr_sprt_put(sp, 0x14, 7, ((sp->clut + 0x140) << 6) | 1);
        }
        offset_x += 7;
      }
      sp += 2;
    } while (j != 0);
  }
  return sp;
}

void St_init_disp_cursol0(void) {
  SPRT *sp;
  STATUS *pSt;
  ulong clut;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x3c00);
  pSt = &St;
  clut = GetClut(0x100, 0x1eb);
  i = 3;
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Cursol0_char_tbl[i][0];
      sp->v0 = Cursol0_char_tbl[i][1];
      sp->w = Cursol0_char_tbl[i][2];
      sp->h = Cursol0_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  pSt->Mcursol0 = 0;
  pSt->blink_sw0 = 0;
  pSt->blink_timer0 = 50;
  pSt->X0 = pSt->Y0 = pSt->Add_cp_x0 = pSt->Add_cp_y0 = 0;
}

void St_disp_cursol0(ulong type) {
  SPRT *sp;
  uchar *pOt;
  STATUS *pSt;
  ulong x;
  ulong y;
  ulong i;

  sp = (SPRT *)(BG_ADR + 0x3c00);
  pOt = &G.Ot0[G.Cbuf_id][0x8];
  pSt = &St;
  x = pSt->Itemlist_pos_x + pSt->X0;
  y = pSt->Itemlist_pos_y + pSt->Y0;
  i = 3;
  type *= 3;
  if (pSt->Sub_rtn1) {
    pSt->blink_timer0 = 60;
  } else if (pSt->blink_sw0) {
    if (pSt->blink_timer0 < 50) {
      pSt->blink_sw0 = 0;
    }
    pSt->blink_timer0 -= 3;
  } else {
    if (pSt->blink_timer0 > 120) {
      pSt->blink_sw0 = 1;
    }
    pSt->blink_timer0 += 3;
  }
  if (pSt->Icursol_main == 10) {
    x += 40;
    y -= 38;
  } else {
    x += (pSt->Icursol_main % 2) * 40;
    y += (pSt->Icursol_main / 2) * 30;
  }
  if (G.Cbuf_id != 0) {
    sp++;
  }
  do {
    i--;
    sp->x0 = (short)(Cursol0_pos_tbl[i + type][0] + x);
    sp->y0 = (short)(Cursol0_pos_tbl[i + type][1] + y);
    sp->r0 = pSt->blink_timer0;
    sp->g0 = pSt->blink_timer0;
    sp->b0 = pSt->blink_timer0;
    Spr_sprt_put(sp, 9, 6, 0x7ad0);
    sp += 2;
  } while (i != 0);
}

void St_init_disp_cursol1(void) {
  SPRT *sp;
  STATUS *pSt;
  ulong clut;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x3d00);
  clut = GetClut(0x100, 0x1eb);
  pSt = &St;
  i = 2;
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Cursol1_char_tbl[i][0];
      sp->v0 = Cursol1_char_tbl[i][1];
      sp->w = Cursol1_char_tbl[i][2];
      sp->h = Cursol1_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  pSt->Mcursol1 = pSt->Mcursol0;
  pSt->blink_sw1 = 0;
  pSt->blink_timer1 = 80;
  pSt->X1 = pSt->Y1 = pSt->Add_cp_x1 = pSt->Add_cp_y1 = 0;
}

void St_disp_cursol1(ulong type) {
  SPRT *sp;
  uchar *pOt;
  STATUS *pSt;
  ulong x;
  ulong y;
  ulong i;

  sp = (SPRT *)(BG_ADR + 0x3d00);
  pOt = &G.Ot0[G.Cbuf_id][0x8];
  pSt = &St;
  x = pSt->Itemlist_pos_x + pSt->X1;
  y = pSt->Itemlist_pos_y + pSt->Y1;
  i = 2;
  type *= 3;
  if (pSt->blink_sw1) {
    if (pSt->blink_timer1 < 70) {
      pSt->blink_sw1 = 0;
    }
    pSt->blink_timer1 -= 3;
  } else {
    if (pSt->blink_timer1 > 124) {
      pSt->blink_sw1 = 1;
    }
    pSt->blink_timer1 += 3;
  }
  if (pSt->Icursol_sub == 10) {
    x += 40;
    y -= 38;
  } else {
    x += (pSt->Icursol_sub % 2) * 40;
    y += (pSt->Icursol_sub / 2) * 30;
  }
  if (G.Cbuf_id != 0) {
    sp++;
  }
  do {
    i--;
    sp->x0 = (short)(Cursol1_pos_tbl[i + type][0] + x);
    sp->y0 = (short)(Cursol1_pos_tbl[i + type][1] + y);
    sp->r0 = pSt->blink_timer1;
    sp->g0 = pSt->blink_timer1;
    sp->b0 = pSt->blink_timer1;
    Spr_sprt_put(sp, 9, 5, 0x7ad0);
    sp += 2;
  } while (i != 0);
}

void St_init_disp_face(void) {
  SPRT *sp;
  ulong clut;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x700);
  clut = GetClut(0, 0x1e4);
  i = 13;
  if (G.Player_Id == 13) {
    Face_char_tbl[0][0] = 42;
    Face_char_tbl[1][0] = Face_char_tbl[2][0] = 0;
    Face_char_tbl[0][1] = Face_char_tbl[1][1] = Face_char_tbl[2][1] = 52;
  } else {
    if (G.Player_Id >= 14) {
      Face_char_tbl[0][0] = Face_char_tbl[1][0] = Face_char_tbl[2][0] = 44;
    } else if (G.Player_Id == 12) {
      Face_char_tbl[0][0] = Face_char_tbl[1][0] = Face_char_tbl[2][0] = 88;
    } else {
      Face_char_tbl[0][0] = Face_char_tbl[1][0] = Face_char_tbl[2][0] = 0;
    }
    Face_char_tbl[0][1] = 72;
    Face_char_tbl[1][1] = 86;
    Face_char_tbl[2][1] = 107;
  }
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Face_char_tbl[i][0];
      sp->v0 = Face_char_tbl[i][1];
      sp->w = Face_char_tbl[i][2];
      sp->h = Face_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  sp = (SPRT *)(BG_ADR + 0xa00);
  i = 10;
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Face_subchar_tbl[i][0];
      sp->v0 = Face_subchar_tbl[i][1];
      sp->w = Face_subchar_tbl[i][2];
      sp->h = Face_subchar_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
}

void St_disp_face(void) {
  SPRT *sp;
  SPRT *sps;
  uchar *pOt;
  ulong x;
  ulong y;
  ulong x1;
  ulong y1;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x700);
  sps = (SPRT *)(BG_ADR + 0xa00);
  pOt = &G.Ot0[G.Cbuf_id][0x18];
  x = St.Status_pos_x - 51;
  y = St.Status_pos_y - 13;
  x1 = St.Sub_pos_x + x;
  y1 = St.Sub_pos_y + y + 6;
  i = 13;
  j = 10;
  if (G.Cbuf_id != 0) {
    sp++;
  }
  do {
    i--;
    sp->x0 = (short)(Face_pos_tbl[i][0] + x);
    sp->y0 = (short)(Face_pos_tbl[i][1] + y);
    Spr_sprt_put(sp, 0x12, 0xc, 0x7920);
    sp += 2;
  } while (i > 3);
  if (St.St_type == 0 && (G.Status_flg & STAT_SUB_PLAYER)) {
    do {
      j--;
      sps->x0 = (short)(Face_subpos_tbl[j][0] + x1);
      sps->y0 = (short)(Face_subpos_tbl[j][1] + y1);
      Spr_sprt_put(sps, 0x12, 0xc, 0x7920);
      sps += 2;
    } while (j > 2);
  }
  do {
    i--;
    sp->x0 = (short)(Face_pos_tbl[i][0] + x);
    sp->y0 = (short)(Face_pos_tbl[i][1] + y);
    sp->clut = 0;
    Spr_sprt_put(sp, 0x13, 0x1e, 0x7990);
    sp += 2;
  } while (i != 0);
  if (St.St_type == 0 && (G.Status_flg & STAT_SUB_PLAYER)) {
    do {
      j--;
      sps->x0 = (short)(Face_subpos_tbl[j][0] + x1);
      sps->y0 = (short)(Face_subpos_tbl[j][1] + y1);
      sps->clut = GetClut(0, 0x1e6);
      sps->clut = 0;
      Spr_sprt_put(sps, 0x13, 10, 0x7990);
      sps += 2;
    } while (j != 0);
  }
}

void St_init_disp_message(void) {
  POLY_F4 *pf;
  SPRT *sp;
  STATUS *pSt;
  ulong clut;
  ulong i;
  ulong j;

  pf = (POLY_F4 *)(BG_ADR + 0x3200);
  sp = (SPRT *)(BG_ADR + 0x3280);
  pSt = &St;
  clut = GetClut(0, 0x1e4);
  i = 17;
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Message_char_tbl[i][0];
      sp->v0 = Message_char_tbl[i][1];
      sp->w = Message_char_tbl[i][2];
      sp->h = Message_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  i = 2;
  do {
    i--;
    pf->code = 0;
    pf->r0 = 12;
    pf->g0 = 12;
    pf->b0 = 24;
    pf++;
  } while (i != 0);
  pSt->Message_pos_x = 7;
  pSt->Message_pos_y = 170;
}

void St_disp_message(void) {
  POLY_F4 *pf;
  SPRT *sp;
  uchar *pOt;
  ulong x;
  ulong y;
  ulong i;

  pf = (POLY_F4 *)(BG_ADR + 0x3200);
  sp = (SPRT *)(BG_ADR + 0x3280);
  pOt = &G.Ot0[G.Cbuf_id][0x18];
  x = St.Message_pos_x;
  y = St.Message_pos_y;
  i = 17;
  if (G.Cbuf_id != 0) {
    pf++;
    sp++;
  }
  do {
    i--;
    sp->x0 = (short)(Message_pos_tbl[i][0] + x);
    sp->y0 = (short)(Message_pos_tbl[i][1] + y);
    if (i > 7) {
      Spr_sprt_put(sp, 0x12, 0xd, 0x7920);
    } else {
      Spr_sprt_put(sp, 0x12, 0xc, 0x7920);
    }
    sp += 2;
  } while (i != 0);
  pf->x0 = (short)x;
  pf->y0 = (short)y;
  pf->x1 = (short)(x + 0xd3);
  pf->y1 = (short)y;
  pf->x2 = (short)x;
  pf->y2 = (short)(y + 0x35);
  pf->x3 = (short)(x + 0xd3);
  pf->y3 = (short)(y + 0x35);
  Spr_f4_put(pf, 0xd, 0);
}

void St_init_disp_frame(ulong type) {
  POLY_F4 *pf;
  SPRT *sp;
  STATUS *pSt;
  ulong clut;
  ulong i;
  ulong j;

  pf = (POLY_F4 *)(BG_ADR + 0xc00);
  sp = (SPRT *)(BG_ADR + 0xc80);
  pSt = &St;
  clut = GetClut(0, 0x1e4);
  i = 6;
  if (type) {
    i = 17;
  }
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Frame_char_tbl[i][0];
      sp->v0 = Frame_char_tbl[i][1];
      sp->w = Frame_char_tbl[i][2];
      sp->h = Frame_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  i = 2;
  do {
    i--;
    pf->code = 0;
    pf->r0 = 12;
    pf->g0 = 36;
    pf->b0 = 24;
    pf++;
  } while (i != 0);
  pSt->Frame_pos_x = 7;
  pSt->Frame_pos_y = 78;
}

void St_disp_frame(ulong type) {
  POLY_F4 *pf;
  SPRT *sp;
  uchar *pOt;
  ulong x;
  ulong y;
  ulong i;
  ulong h;

  pf = (POLY_F4 *)(BG_ADR + 0xc00);
  sp = (SPRT *)(BG_ADR + 0xc80);
  pOt = &G.Ot0[G.Cbuf_id][0x18];
  x = St.Frame_pos_x;
  y = St.Frame_pos_y;
  i = 6;
  if (type) {
    i = 17;
    Frame_pos_tbl[2][1] = Frame_pos_tbl[3][1] = 145;
    h = 145;
  } else {
    Frame_pos_tbl[2][1] = Frame_pos_tbl[3][1] = 85;
    h = 88;
  }
  if (G.Cbuf_id != 0) {
    pf++;
    sp++;
  }
  do {
    i--;
    sp->x0 = (short)(Frame_pos_tbl[i][0] + x);
    sp->y0 = (short)(Frame_pos_tbl[i][1] + y);
    Spr_sprt_put(sp, 0x12, 0xc, 0x7920);
    sp += 2;
  } while (i != 0);
  pf->x0 = (short)x;
  pf->y0 = (short)y;
  pf->x1 = (short)(x + 0xd1);
  pf->y1 = (short)y;
  pf->x2 = (short)x;
  pf->y2 = (short)(y + h);
  pf->x3 = (short)(x + 0xd1);
  pf->y3 = (short)(y + h);
  if (!type) {
    Spr_f4_put(pf, 0x28, 0);
  }
}

void St_init_disp_menu0(void) {
  SPRT *sp;
  STATUS *pSt;
  ulong clut;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x3800);
  pSt = &St;
  clut = GetClut(0, 0x1e4);
  i = 8;
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Menu0_char_tbl[i][0];
      sp->v0 = Menu0_char_tbl[i][1];
      sp->w = Menu0_char_tbl[i][2];
      sp->h = Menu0_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  pSt->Menu0_pos_x = 59;
  pSt->Menu0_pos_y = 16;
  pSt->Mcursol0 = 2;
}

void St_disp_menu0(void) {
  SPRT *sp;
  uchar *pOt;
  ulong x;
  ulong y;
  ulong i;

  sp = (SPRT *)(BG_ADR + 0x3800);
  pOt = &G.Ot0[G.Cbuf_id][0x8];
  x = St.Menu0_pos_x;
  y = St.Menu0_pos_y;
  i = 8;
  if (G.Cbuf_id != 0) {
    sp++;
  }
  do {
    i--;
    sp->x0 = (short)(Menu0_pos_tbl[i][0] + x);
    sp->y0 = (short)(Menu0_pos_tbl[i][1] + y);
    Spr_sprt_put(sp, 0x12, 0xc, 0x7920);
    sp += 2;
  } while (i > 4);
  do {
    i--;
    if (St.St_type) {
      sp->r0 = 40;
      sp->g0 = 40;
      sp->b0 = 40;
    } else if (St.Mcursol0 == i) {
      if (St.Sub_rtn0 >= 3) {
        sp->r0 = 128;
        sp->g0 = 64;
        sp->b0 = 64;
      } else {
        sp->r0 = 128;
        sp->g0 = 128;
        sp->b0 = 128;
      }
    } else {
      sp->r0 = 40;
      sp->g0 = 40;
      sp->b0 = 40;
    }
    sp->x0 = (short)(Menu0_pos_tbl[i][0] + x);
    sp->y0 = (short)(Menu0_pos_tbl[i][1] + y);
    sp->clut = 0;
    Spr_sprt_put(sp, 0xb, 0x1e, 0x7a90);
    sp += 2;
  } while (i != 0);
}

void St_init_disp_menu1(ulong ctype, ulong wtype) {
  SPRT *sp;
  ulong clut;
  STATUS *pSt;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x3a00);
  pSt = &St;
  clut = GetClut(0, 0x1e4);
  if (wtype) {
    i = 9;
  } else {
    i = 8;
  }
  if (ctype & 1) {
    Menu1_char_tbl[3][1] = 0;
  } else {
    Menu1_char_tbl[3][1] = 16;
  }
  if (ctype & 2) {
    Menu1_char_tbl[0][0] = 0;
    Menu1_char_tbl[0][1] = 0;
  } else {
    Menu1_char_tbl[0][0] = 0;
    Menu1_char_tbl[0][1] = 16;
  }
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Menu1_char_tbl[i][0];
      sp->v0 = Menu1_char_tbl[i][1];
      sp->w = Menu1_char_tbl[i][2];
      sp->h = Menu1_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i > 4);
  clut = GetClut(0x100, 0x1ea);
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      if (i == pSt->Mcursol1) {
        sp->r0 = 64;
        sp->g0 = 64;
        sp->b0 = 128;
      } else {
        sp->r0 = 128;
        sp->g0 = 128;
        sp->b0 = 128;
      }
      sp->u0 = Menu1_char_tbl[i][0];
      sp->v0 = Menu1_char_tbl[i][1];
      sp->w = Menu1_char_tbl[i][2];
      sp->h = Menu1_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  pSt->Menu1_pos_x = 162;
  pSt->Menu1_pos_y = 70;
  pSt->Mcursol1 = 3;
}

void St_disp_menu1(ulong wtype) {
  SPRT *sp;
  uchar *pOt;
  ulong x;
  ulong y;
  ulong cursol;
  ulong i;
  ulong k;

  sp = (SPRT *)(BG_ADR + 0x3a00);
  pOt = &G.Ot0[G.Cbuf_id][0x18];
  x = St.Menu1_pos_x;
  y = St.Menu1_pos_y;
  cursol = St.Mcursol1;
  if (wtype) {
    Menu1_pos_tbl[0][1] = 77;
    i = 9;
  } else {
    Menu1_pos_tbl[0][1] = 56;
    i = 8;
  }
  if (G.Cbuf_id != 0) {
    sp++;
  }
  do {
    i--;
    sp->x0 = (short)(Menu1_pos_tbl[i][0] + x);
    sp->y0 = (short)(Menu1_pos_tbl[i][1] + y);
    Spr_sprt_put(sp, 0x12, i + 0xe, 0x7920);
    sp += 2;
  } while (i > 4);
  k = 0;
  do {
    i--;
    if (i == cursol) {
      sp->r0 = 64;
      sp->g0 = 64;
      sp->b0 = 128;
    } else {
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
    }
    sp->x0 = (short)(Menu1_pos_tbl[i][0] + x);
    sp->y0 = (short)(Menu1_pos_tbl[i][1] + y);
    sp->clut = 0;
    if (i == 0) {
      if (wtype) {
        Spr_sprt_put(sp, 0xd, k + 0xd, 0x7c10);
      } else {
        Spr_sprt_put(sp, 0xc, k + 0xd, 0x7c10);
      }
    } else {
      Spr_sprt_put(sp, 0xc, k + 0xd, 0x7c10);
    }
    sp += 2;
    k++;
  } while (i != 0);
}

void St_init_disp_itemlist(void) {
  SPRT *sp;
  STATUS *pSt;
  ulong clut;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x2c00);
  pSt = &St;
  clut = GetClut(0, 0x1e4);
  i = 7;
  if (G.Player_Id >= 14) {
    Itemlist_char_tbl[0][1] = 60;
  } else {
    Itemlist_char_tbl[0][1] = 30;
  }
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Itemlist_char_tbl[i][0];
      sp->v0 = Itemlist_char_tbl[i][1];
      sp->w = Itemlist_char_tbl[i][2];
      sp->h = Itemlist_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  pSt->Itemlist_pos_x = 220;
  pSt->Itemlist_pos_y = 70;
}

void St_disp_itemlist(void) {
  ulong tex[3] = {14, 15, 16};
  uchar *pOt;
  SPRT *sp;
  ulong x;
  ulong y;
  ulong max;
  ulong i;
  long k;
  long sx;
  long sy;
  long page;
  long n;
  long page2;
  long n2;

  sp = (SPRT *)(BG_ADR + 0x2c00);
  pOt = &G.Ot0[G.Cbuf_id][0x14];
  x = St.Itemlist_pos_x;
  y = St.Itemlist_pos_y;
  max = G.Max_item_num;
  i = 7;
  Itemlist_pos_tbl[4][1] = (short)((max - 6) * 15 + 93);
  if (G.Cbuf_id != 0) {
    sp++;
  }
  do {
    i--;
    sp->w = 5;
    sp->h = (short)((max >> 1) * 30);
    sp->x0 = (short)(Itemlist_pos_tbl[i][0] + x);
    sp->y0 = (short)(Itemlist_pos_tbl[i][1] + y);
    Spr_sprt_put(sp, 0x12, 0xc, 0x7920);
    sp += 2;
  } while (i > 5);
  do {
    i--;
    sp->x0 = (short)(Itemlist_pos_tbl[i][0] + x);
    sp->y0 = (short)(Itemlist_pos_tbl[i][1] + y);
    if (St.St_type != 1 || i != 2) {
      Spr_sprt_put(sp, 0x12, 0xc, 0x7920);
    }
    sp += 2;
  } while (i > 2);
  do {
    i--;
    sp->x0 = (short)(Itemlist_pos_tbl[i][0] + x);
    sp->y0 = (short)(Itemlist_pos_tbl[i][1] + y);
    if (i) {
      sp->w = 80;
      sp->h = (short)((max >> 1) * 30);
    } else {
      if (G.Item_work[10].Id == 0x4e) {
        sp->u0 = 80;
        sp->v0 = 90;
      }
      if (G.Item_work[10].Id == 0x52) {
        sp->u0 = 80;
        sp->v0 = 120;
      }
    }
    sp->clut = 0;
    sp->w = 40;
    sp->h = 30;
    if (i) {
      sx = sp->x0;
      sy = sp->y0;
      for (k = 0; k < max; k++) {
        page = G.Item_work[k].Id / 48;
        n = G.Item_work[k].Id % 48;
        if (page == 2) {
          sp->u0 = (uchar)(n % 3 * 40);
          sp->v0 = (uchar)(n / 3 * 30);
        } else {
          sp->u0 = (uchar)(n % 6 * 40);
          sp->v0 = (uchar)(n / 6 * 30);
        }
        sp->x0 = (short)(sx + (k % 2) * 40);
        sp->y0 = (short)(sy + (k / 2) * 30);
        if (n >= 14 && n <= 18 && (k & 1) && page == 0) {
          n -= 10;
          sp->u0 = (uchar)(n % 3 * 40);
          sp->v0 = (uchar)(n / 3 * 30);
          Spr_sprt_put(sp, 0x10, 10, 0x7950);
        } else if (page < 108) {
          Spr_sprt_put(sp, tex[page], 10, 0x7950);
        }
      }
    } else {
      page2 = G.Item_work[10].Id / 48;
      n2 = G.Item_work[10].Id % 48;
      if (page2 == 2) {
        sp->u0 = (uchar)(n2 % 3 * 40);
        sp->v0 = (uchar)(n2 / 3 * 30);
      } else {
        sp->u0 = (uchar)(n2 % 6 * 40);
        sp->v0 = (uchar)(n2 / 6 * 30);
      }
      if (page2 >= 14 && page2 <= 18) {
        n2 = page2 - 10;
        sp->u0 = (uchar)(n2 % 3 * 40);
        sp->v0 = (uchar)(n2 / 3 * 30);
        Spr_sprt_put(sp, 0x10, 10, 0x7950);
      } else if (page2 < 108) {
        Spr_sprt_put(sp, tex[page2], 10, 0x7950);
      }
    }
    sp += 2;
  } while (i != 0);
}

void St_init_disp_equip(void) {
  SPRT *sp;
  ulong clut;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x2600);
  clut = GetClut(0, 0x1e4);
  i = 7;
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = Equip_char_tbl[i][0];
      sp->v0 = Equip_char_tbl[i][1];
      sp->w = Equip_char_tbl[i][2];
      sp->h = Equip_char_tbl[i][3];
      sp->clut = 0;
      Spr_sprt_put(sp, 0xe, 8, 0x7950);
      sp++;
    } while (--j != 0);
  } while (i != 0);
}

void St_disp_equip(void) {
  SPRT *sp = (SPRT *)(BG_ADR + 0x2600);
  uchar *pOt = &G.Ot0[G.Cbuf_id][0x10];
  STATUS *pSt = &St;
  ulong x = pSt->Itemlist_pos_x - 52;
  ulong y = pSt->Itemlist_pos_y - 41;
  ulong equip_no = pSt->Equip_item_no;
  ulong size = G.Item_work[equip_no].Size;
  ulong i = 7;
  ulong tex[3] = {14, 15, 16};
  ulong w;
  long page;
  long n;

  if (G.Cbuf_id != 0) {
    sp++;
  }
  if (pSt->St_type == 1) {
    i = 6;
    x = pSt->Itemlist_pos_x;
    sp += 2;
  }
  do {
    i--;
    sp->x0 = (short)(Equip_pos_tbl[i][0] + x);
    sp->y0 = (short)(Equip_pos_tbl[i][1] + y);
    if (i == 6) {
      w = 0;
    } else {
      w = i;
    }
    Spr_sprt_put(sp, 0x12, w + 0x16, 0x7920);
    sp += 2;
  } while (i > 2);
  if (size) {
    sp->x0 = (short)(Equip_pos_tbl[0][0] + x);
    sp->y0 = (short)(Equip_pos_tbl[0][1] + y);
    sp->w = 80;
    sp->h = 30;
    if (size == 2) {
      equip_no--;
    }
  } else {
    sp->x0 = (short)(Equip_pos_tbl[0][0] + x + 20);
    sp->y0 = (short)(Equip_pos_tbl[0][1] + y);
    sp->w = 40;
    sp->h = 30;
  }
  sp->u0 = (uchar)((equip_no & 1) * 40);
  sp->v0 = (uchar)((equip_no >> 1) * 30);
  sp->clut = 0;
  if (pSt->Equip_item_no != 0x80) {
    page = G.Item_work[pSt->Equip_item_no].Id / 48;
    n = G.Item_work[pSt->Equip_item_no].Id % 48;
    sp->w = 40;
    if (page == 2) {
      sp->u0 = (uchar)(n % 3 * 40);
      sp->v0 = (uchar)(n / 3 * 30);
    } else {
      sp->u0 = (uchar)(n % 6 * 40);
      sp->v0 = (uchar)(n / 6 * 30);
    }
    Spr_sprt_put(sp, tex[page], 8, 0x7950);
    if (size) {
      n -= 10;
      sp->x0 += 40;
      sp->u0 = (uchar)(n % 3 * 40);
      sp->v0 = (uchar)(n / 3 * 30);
      Spr_sprt_put(sp, 0x10, 8, 0x7950);
    }
  }
  sp += 2;
  sp->x0 = (short)(Equip_pos_tbl[1][0] + x);
  sp->y0 = (short)(Equip_pos_tbl[1][1] + y);
  sp->clut = 0;
  Spr_sprt_put(sp, 0x10, 9, 0x7950);
}

void St_init_disp_wall(void) {
  SPRT *sp;
  ulong clut;
  ulong i;

  sp = (SPRT *)(BG_ADR + 0x1200);
  clut = GetClut(0, 0x1e5);
  i = 70;
  do {
    i--;
    sp->code = 0;
    sp->r0 = 128;
    sp->g0 = 128;
    sp->b0 = 128;
    sp->u0 = 0x50;
    sp->v0 = 0x16;
    sp->w = 0x30;
    sp->h = 0x30;
    sp->clut = 0;
    sp++;
  } while (i != 0);
}

void St_disp_wall(void) {
  SPRT *sp;
  uchar *pOt;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x1200);
  pOt = &G.Ot0[G.Cbuf_id][0x1c];
  i = 5;
  if (G.Cbuf_id != 0) {
    sp++;
  }
  do {
    i--;
    j = 7;
    do {
      j--;
      sp->x0 = (short)(j * 48);
      sp->y0 = (short)(i * 48);
      Spr_sprt_put(sp, 0x13, 0xf, 0x7990);
      sp += 2;
    } while (j != 0);
  } while (i != 0);
}

void St_init_disp_ECG(void) {
  SPRT *sp;
  LINE_F2 *lf2;
  STATUS *pSt;
  ulong clut;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x100);
  lf2 = (LINE_F2 *)(BG_ADR + 0x180);
  pSt = &St;
  clut = GetClut(0, 0x1e4);
  i = 2;
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->tag = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = ECG_char_tbl[i][0];
      sp->v0 = ECG_char_tbl[i][1];
      sp->w = ECG_char_tbl[i][2];
      sp->h = ECG_char_tbl[i][3];
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  i = 64;
  do {
    lf2->code = 2;
    lf2->tag = 1;
    lf2->r0 = 128;
    lf2->g0 = 128;
    lf2->b0 = 128;
    lf2++;
  } while (--i != 0);
  pSt->Recover_type = 0;
  pSt->Ecg_rtn = 0;
  pSt->Ecg_x = 0;
  pSt->Heal_x = 10;
  pSt->Cure_y = 70;
  pSt->Status_pos_x = 58;
  pSt->Status_pos_y = 29;
}

void St_disp_ECG(ulong type) {
  SPRT *sp;
  ECG_POINT *pTbl;
  LINE_F2 *lf2;
  STATUS *pSt;
  uchar *pOt;
  ulong i;
  long tbl;

  sp = (SPRT *)(BG_ADR + 0x100);
  pTbl = Ecg_line_tbl[type];
  lf2 = (LINE_F2 *)(BG_ADR + 0x180);
  pSt = &St;
  pOt = &G.Ot0[G.Cbuf_id][0x8];
  i = 32;
  if (G.Cbuf_id != 0) {
    lf2++;
    sp++;
  }
  pSt->Ecg_x = ++pSt->Ecg_x & 0x7f;
  switch (pSt->Recover_type) {
    case 0:
      do {
        i--;
        tbl = pSt->Ecg_x - i;
        if (tbl >= 0 && tbl <= 79) {
          lf2->r0 = (uchar)(Ecg_col_tbl[type][0] - Ecg_col_tbl[type][3] * i);
          lf2->g0 = (uchar)(Ecg_col_tbl[type][1] - Ecg_col_tbl[type][4] * i);
          lf2->b0 = (uchar)(Ecg_col_tbl[type][2] - Ecg_col_tbl[type][5] * i);
          lf2->x1 = lf2->x0 = (short)(pSt->Status_pos_x + 12 + tbl);
          lf2->y0 = (short)(pSt->Status_pos_y + 2 + pTbl[tbl].Y);
          lf2->y1 = (short)(lf2->y0 + pTbl[tbl].H);
          Spr_line_put(lf2, 9, 0, 10.0f);
        }
        lf2 += 2;
      } while (i != 0);
      break;
    case 1:
      if (pSt->Ecg_rtn) {
        pSt->Heal_x = 10;
        pSt->Ecg_x = pSt->Ecg_rtn = pSt->Recover_type = 0;
        break;
      }
      pSt->Heal_x += 3;
      do {
        i--;
        tbl = pSt->Heal_x - i;
        if (tbl >= 11 && tbl <= 92) {
          lf2->r0 = 16;
          lf2->g0 = (uchar)(255 - (i << 3));
          lf2->b0 = 16;
          lf2->x0 = lf2->x1 = (short)(pSt->Status_pos_x + tbl);
          lf2->y0 = (short)(pSt->Status_pos_y + 4);
          lf2->y1 = (short)(pSt->Status_pos_y + 35);
          Spr_line_put(lf2, 9, 0, 10.0f);
        }
        lf2 += 2;
      } while (i != 0);
      if (pSt->Heal_x > 128) {
        pSt->Ecg_rtn = 1;
      }
      break;
    case 2:
      if (pSt->Ecg_rtn) {
        pSt->Cure_y = 70;
        pSt->Ecg_x = pSt->Ecg_rtn = pSt->Recover_type = 0;
        break;
      }
      pSt->Cure_y -= 3;
      do {
        i--;
        tbl = pSt->Cure_y - i;
        if (tbl >= 3 && tbl <= 35) {
          lf2->r0 = lf2->g0 = 16;
          lf2->b0 = (uchar)(i << 3);
          lf2->x0 = (short)(pSt->Status_pos_x + 11);
          lf2->x1 = (short)(pSt->Status_pos_x + 92);
          lf2->y0 = lf2->y1 = (short)(pSt->Status_pos_y + tbl);
          Spr_line_put(lf2, 9, 0, 10.0f);
        }
        lf2 += 2;
      } while (i != 0);
      if (pSt->Cure_y < -20) {
        pSt->Ecg_rtn = 1;
      }
      break;
    case 3:
      if (pSt->Ecg_rtn) {
        pSt->Heal_x = 10;
        pSt->Ecg_x = pSt->Ecg_rtn = pSt->Recover_type = 0;
        break;
      }
      pSt->Heal_x += 3;
      do {
        i--;
        tbl = pSt->Heal_x - i;
        if (tbl >= 11 && tbl <= 92) {
          lf2->r0 = (uchar)(255 - (i << 3));
          lf2->g0 = (uchar)(255 - (i << 3));
          lf2->b0 = 16;
          lf2->x0 = lf2->x1 = (short)(pSt->Status_pos_x + tbl);
          lf2->y0 = (short)(pSt->Status_pos_y + 4);
          lf2->y1 = (short)(pSt->Status_pos_y + 35);
          Spr_line_put(lf2, 9, 0, 10.0f);
        }
        lf2 += 2;
      } while (i != 0);
      if (pSt->Heal_x > 128) {
        pSt->Ecg_rtn = 1;
      }
      break;
  }
  sp->u0 = 0;
  sp->v0 = (uchar)(type * 11);
  sp->x0 = (short)(pSt->Status_pos_x + 47);
  sp->y0 = (short)(pSt->Status_pos_y + 25);
  sp->clut = 0;
  Spr_sprt_put(sp, 10, 10, 0x7ad0);
  sp += 2;
  sp->x0 = (short)(pSt->Status_pos_x + 2);
  sp->y0 = pSt->Status_pos_y;
  Spr_sprt_put(sp, 0x12, 0xc, 0x7920);
}

void St_init_disp_itp(ulong type) {
  SPRT *sp;
  POLY_FT4 *pft4;
  long i;
  long j;

  sp = (SPRT *)(BG_ADR + 0x4200);
  pft4 = (POLY_FT4 *)(BG_ADR + 0x4000);
  i = 2;
  j = 2;
  do {
    j--;
    sp->code = 0;
    sp->tag = 0;
    sp->r0 = 128;
    sp->g0 = 128;
    sp->b0 = 128;
    sp->u0 = 0;
    sp->v0 = 0;
    sp->w = 112;
    sp->h = 72;
    sp->clut = 0;
    sp++;
  } while (j != 0);
  if (type) {
    do {
      pft4->code = 0;
      pft4->tag = 0;
      pft4->u0 = 0;
      pft4->v0 = 0;
      pft4->u1 = 112;
      pft4->v1 = 0;
      pft4->u2 = 0;
      pft4->v2 = 72;
      pft4->u3 = 112;
      pft4->v3 = 72;
      pft4->r0 = 128;
      pft4->g0 = 128;
      pft4->b0 = 128;
      pft4->clut = 0;
      pft4->tpage = GetTPage(1, 0, 0x1c0, 0x100);
      pft4++;
      i--;
    } while (i != 0);
    i = 8;
    do {
      i--;
      j = 2;
      do {
        sp->code = 0;
        sp->r0 = 128;
        sp->g0 = 128;
        sp->b0 = 128;
        sp->u0 = Itemget_char[i][0];
        sp->v0 = Itemget_char[i][1];
        sp->w = Itemget_char[i][2];
        sp->h = Itemget_char[i][3];
        sp->clut = GetClut(0, 0x1e4);
        sp++;
      } while (--j != 0);
    } while (i != 0);
    f_x = 16;
    f_y = 10;
    xx = 112;
    yy = 72;
    timer = 0;
  }
}

void St_disp_itp(ulong type) {
  uchar *pOt;
  long w;
  long h;
  SPRT *sp;
  POLY_FT4 *pft4;
  ulong x;
  ulong y;

  pOt = &G.Ot0[G.Cbuf_id][0xc];
  sp = (SPRT *)(BG_ADR + 0x4200);
  pft4 = (POLY_FT4 *)(BG_ADR + 0x4000);
  x = St.Frame_pos_x + f_x;
  y = St.Frame_pos_y + f_y;
  if (G.Cbuf_id != 0) {
    sp++;
  }
  if (type) {
    sp->x0 = (short)(St.Frame_pos_x + 16);
    sp->y0 = (short)(St.Frame_pos_y + 10);
  } else {
    sp->x0 = (short)(St.Frame_pos_x + 50);
    sp->y0 = (short)(St.Frame_pos_y + 10);
  }
  Spr_sprt_put(sp, 0x11, 5, 0x7d10);
  if (type) {
    sp += 2;
    if (G.Cbuf_id != 0) {
      pft4++;
    }
    pft4->x0 = (short)x;
    pft4->y0 = (short)y;
    pft4->x1 = (short)(x + xx);
    pft4->y1 = (short)y;
    pft4->x2 = (short)x;
    pft4->y2 = (short)(y + yy);
    pft4->x3 = (short)(x + xx);
    pft4->y3 = (short)(y + yy);
    if (St.Sub_rtn1 == 2) {
      w = pft4->x1 - pft4->x0;
      h = pft4->y2 - pft4->y0;
      Spr_ft4_put(pft4, 0x11, 6, 0x7d10);
    }
  }
}

void St_init_disp_filesel(void) {
  SPRT *sp;
  ulong i;
  ulong j;

  sp = (SPRT *)(BG_ADR + 0x4000);
  i = 2;
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->tag = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = (uchar)(i * 8 + 48);
      sp->v0 = 0x80;
      sp->w = 8;
      sp->h = 8;
      sp->clut = GetClut(0, 0x1e9);
      sp++;
    } while (--j != 0);
  } while (i != 0);
}

void St_disp_filesel(void) {
  SPRT *sp;
  uchar *pOt;
  ulong i;

  sp = (SPRT *)(BG_ADR + 0x4000);
  pOt = &G.Ot0[G.Cbuf_id][0x14];
  i = 2;
  if (G.Cbuf_id != 0) {
    sp++;
  }
  do {
    i--;
    if (St.Sub_rtn1 == i + 4) {
      sp->u0 = (uchar)(i * 16 + 16);
      sp->v0 = 0x88;
    } else {
      sp->u0 = (uchar)(i * 16 + 24);
      sp->v0 = 0x88;
    }
    sp->x0 = (short)(St.Frame_pos_x + 19 + i * 186 - 10);
    sp->y0 = (short)(St.Frame_pos_y + 54);
    *(long *)&sp->r0 = -1;
    D_put_spr_start(2, 0, 0);
    D_put_spr_flg_on(0x2024);
    D_put_spr_mode_set(0x40);
    D_put_spr_sprt_set((struct D_QUAD *)sp);
    D_put_spr_depth_set(0, 0);
    D_put_spr_end();
    sp += 2;
  } while (i != 0);
}

void St_init_disp_file(void) {
  SPRT *sp;
  ulong h;
  ulong j;
  ulong i;

  sp = (SPRT *)(BG_ADR + 0x4100);
  i = 2;
  j = G.File_tag_bk[St.F_sel_book * 8 + St.F_sel_file];
  h = File_data[j].Back_h;
  DEBUG_PRINT("file tag %d height %d", j, h);
  do {
    sp->code = 0;
    sp->tag = 0;
    sp->r0 = 128;
    sp->g0 = 128;
    sp->b0 = 128;
    sp->u0 = 0;
    sp->v0 = 0;
    sp->w = 256;
    sp->h = (short)(256 - h);
    sp->clut = 0;
    sp++;
  } while (--i != 0);
  i = 2;
  do {
    sp->code = 0;
    sp->tag = 0;
    sp->r0 = 128;
    sp->g0 = 128;
    sp->b0 = 128;
    sp->u0 = 0;
    sp->v0 = (uchar)(256 - h);
    sp->w = 128;
    sp->h = (short)h;
    sp->clut = 0;
    sp++;
  } while (--i != 0);
  i = 2;
  do {
    i--;
    j = 2;
    do {
      sp->code = 0;
      sp->tag = 0;
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
      sp->u0 = (uchar)(i * 14 + 28);
      sp->v0 = 0x18;
      sp->w = 12;
      sp->h = 13;
      sp->clut = 0;
      sp++;
    } while (--j != 0);
  } while (i != 0);
  St.File_pos_x = 25;
  St.File_pos_y = 30;
}

void St_disp_file(void) {
  SPRT *sp;
  uchar *pOt;
  STATUS *pSt;
  ulong page_max;
  ulong j;
  long h;
  ulong ofs;

  sp = (SPRT *)(BG_ADR + 0x4100);
  pOt = &G.Ot0[G.Cbuf_id][0x14];
  pSt = &St;
  j = G.File_tag_bk[St.F_sel_book * 8 + St.F_sel_file];
  page_max = File_data[j].Page_max;
  if (pSt->St_type == 2) {
    ofs = 8;
  } else {
    ofs = 0;
  }
  if (G.Cbuf_id != 0) {
    sp++;
  }
  sp->x0 = pSt->File_pos_x;
  sp->y0 = pSt->File_pos_y;
  Spr_sprt_put(sp, 0x1d, 10, 0x7e20);
  sp += 2;
  h = File_data[j].Back_h;
  sp->clut = 0;
  sp->x0 = 100;
  sp->y0 = 60;
  if (h >= 128) {
    sp->h = (short)(h - 128);
    sp->v0 = (uchar)(128 - sp->h);
    Spr_sprt_put(sp, 0x1e, 0xf, 0x7da0);
    sp->v0 = 0;
    sp->h = 128;
    sp->x0 = 100;
    sp->y0 = (short)(h - 0x44);
    Spr_sprt_put(sp, 0x1f, 0xf, 0x7de0);
  } else {
    sp->v0 = (uchar)(128 - h);
    sp->h = (short)h;
    Spr_sprt_put(sp, 0x1f, 0xf, 0x7de0);
  }
  sp += 2;
  if (pSt->F_page_no == page_max) {
    sp->w = 0x2a;
    sp->h = 0xe;
    sp->u0 = 0;
    sp->v0 = 0x20;
    sp->x0 = 0x118;
    sp->y0 = 0x6e;
    sp->clut = 0;
    if (pSt->Sub_rtn1 == 0xe) {
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
    } else {
      sp->r0 = 0x30;
      sp->g0 = 0x30;
      sp->b0 = 0x30;
    }
  } else {
    sp->w = 0xc;
    sp->h = 0xd;
    sp->u0 = 0x2a;
    sp->v0 = 0x18;
    sp->x0 = (short)(pSt->blink_sw0 * 3 + 0x11a);
    sp->y0 = 0x6e;
    sp->clut = 0;
    if (pSt->Sub_rtn1 == 0xd || pSt->blink_sw0) {
      sp->r0 = 128;
      sp->g0 = 128;
      sp->b0 = 128;
    } else {
      sp->r0 = 0x40;
      sp->g0 = 0x40;
      sp->b0 = 0x40;
    }
  }
  if (pSt->Sub_rtn1 == 0xd || pSt->Sub_rtn1 == 0xe) {
    if (pSt->F_page_no == page_max) {
      Spr_sprt_put(sp, 0xd, 6, 0x7c10);
    } else {
      Spr_sprt_put(sp, 0x14, 6, 0x5001);
    }
  }
  sp += 2;
  if (pSt->Sub_rtn1 == 0xd || pSt->blink_sw0) {
    sp->r0 = 128;
    sp->g0 = 128;
    sp->b0 = 128;
  } else {
    sp->r0 = 0x40;
    sp->g0 = 0x40;
    sp->b0 = 0x40;
  }
  sp->x0 = (short)(12 - pSt->blink_sw0 * 3);
  sp->y0 = 0x6e;
  if (pSt->Sub_rtn1 == 0xd && pSt->F_page_no) {
    Spr_sprt_put(sp, 0x14, 6, 0x5001);
  }
}

void ST_Om_trans(void) {
  ulong i;
  ulong j;

  i = 3;
  Set_view(v_p, v_r);
  Camera_pos_set(0, v_p, v_r);
  v_p[1] = 550 - St.Goffset_add;
  St_light_no = 0;
  Sys_work.Draw_flg |= 8;
  do {
    i--;
    model_disp(&St.Fmodel[i * 10], 0, i);
    j = 8;
    do {
      j--;
      if (i == St.F_sel_book && j == St.F_sel_file) {
        Texture_Move(&St.Fmodel[i * 10 + j + 1], 0, 0, 0x1e9);
      } else {
        Texture_Move(&St.Fmodel[i * 10 + j + 1], 0, 0, 0x1ea);
      }
      if (G.File_tag_bk[i * 8 + j] != 0xff) {
        model_disp(&St.Fmodel[i * 10 + j + 1], 1, j);
      }
    } while (j != 0);
  } while (i != 0);
}

void model_disp(MD_WORK *pOm, ulong type, ulong no) {
  MATRIX Mx;
  MATRIX M2;
  SVECTOR sv;
  SVECTOR rot;

  if (type) {
    rot.vx = sv.vx = 0;
    rot.vy = sv.vy = 0;
    rot.vz = sv.vz = 0;
    RotMatrix(&rot, &Mx);
    ApplyMatrixSV(&Mx, &sv, &sv);
    pOm->M.t[0] = sv.vx + St_om_ofs[0] - no - 23;
    pOm->M.t[1] = sv.vy + St_om_ofs[1] + no * 62 - 222;
    pOm->M.t[2] = sv.vz + St_om_ofs[2] + 233;
  } else {
    rot.vx = 0;
    rot.vy = 0;
    rot.vz = (short)(St.F_sel_book * 0x555 + no * -0x555 + St.F_move_x);
    RotMatrix(&rot, &Mx);
    sv.vx = 430;
    sv.vy = 0;
    sv.vz = 0;
    ApplyMatrixSV(&Mx, &sv, &sv);
    pOm->M.t[0] = sv.vx + St_om_ofs[0];
    pOm->M.t[1] = sv.vz + St_om_ofs[1];
    pOm->M.t[2] = sv.vy + St_om_ofs[2];
    if (St.Sub_rtn1 == 8) {
      pOm->Cdir.vy += 38;
    }
    if (St.Sub_rtn1 == 9) {
      pOm->Cdir.vy -= 38;
    }
    if (St.Sub_rtn1 == 11) {
      pOm->M.t[1] += 38;
    }
    if (St.Sub_rtn1 == 12) {
      pOm->M.t[1] -= 38;
    }
    if (St.Sub_rtn1 <= 8) {
      if (pOm->M.t[0] >= 0) {
        pOm->M.t[0] -= (St.Goffset_add + 2) * 2;
        if (pOm->M.t[0] <= 0) {
          pOm->M.t[0] = 0;
        }
      }
      if (pOm->M.t[0] <= 0) {
        pOm->M.t[0] += (St.Goffset_add + 2) * 2;
        if (pOm->M.t[0] >= 0) {
          pOm->M.t[0] = 0;
        }
      }
    } else {
      pOm->M.t[0] = 0;
    }
  }
  RotMatrix(&pOm->Cdir, &pOm->M);
  CompM(pOm->pSuper, &pOm->M, &pOm->Workm);
  Set_light(pOm->Workm.t);
  Light_mtx_save(St_light_no + 0xc0);
  St_light_no++;
  SetColorMatrix(&COLORMATRIX);
  MulMatrix0(&LIGHTMATRIX, &pOm->Workm, &M2);
  SetLightMatrix(&M2);
  CompM(&GsWSMATRIX, &pOm->Workm, &M2);
  SetRotMatrix(&M2);
  SetTransMatrix(&M2);
}

/* Combinations of an item: partner item, kind, result and picture number. */
ITEM_MIX_DATA Mix_nodata[1] = {{0, 0, 0, 0}};
ITEM_MIX_DATA Mix_beretta[2] = {{20, 5, 2, 255}, {32, 4, 4, 0}};
ITEM_MIX_DATA Mix_magnam[2] = {{22, 5, 5, 255}, {33, 4, 6, 1}};
ITEM_MIX_DATA Mix_shotgun[2] = {{21, 5, 7, 255}, {34, 4, 8, 2}};
ITEM_MIX_DATA Mix_machinegun[1] = {{27, 5, 15, 255}};
ITEM_MIX_DATA Mix_fire[1] = {{23, 5, 16, 255}};
ITEM_MIX_DATA Mix_bowgun[1] = {{29, 5, 12, 255}};
ITEM_MIX_DATA Mix_g_n[3] = {{24, 5, 9, 255}, {25, 7, 9, 3}, {26, 7, 9, 3}};
ITEM_MIX_DATA Mix_g_f[3] = {{25, 5, 10, 255}, {24, 7, 10, 4}, {26, 7, 10, 4}};
ITEM_MIX_DATA Mix_g_a[3] = {{26, 5, 11, 255}, {24, 7, 11, 5}, {25, 7, 11, 5}};
ITEM_MIX_DATA Mix_spark[1] = {{28, 5, 14, 255}};
ITEM_MIX_DATA Mix_bullet[6] = {
  {2, 6, 2, 255}, {3, 6, 3, 255}, {4, 6, 4, 255}, {13, 6, 13, 255}, {19, 6, 19, 255}, {20, 5, 20, 255},
};
ITEM_MIX_DATA Mix_dot380[2] = {{15, 6, 15, 255}, {27, 5, 27, 255}};
ITEM_MIX_DATA Mix_shot_dan[3] = {{7, 6, 7, 255}, {8, 6, 8, 255}, {21, 5, 21, 255}};
ITEM_MIX_DATA Mix_arrow[2] = {{12, 6, 12, 255}, {29, 5, 29, 255}};
ITEM_MIX_DATA Mix_mag_dan[3] = {{5, 6, 5, 255}, {6, 6, 6, 255}, {22, 5, 22, 255}};
ITEM_MIX_DATA Mix_nen[2] = {{16, 6, 16, 255}, {23, 5, 23, 255}};
ITEM_MIX_DATA Mix_battley[2] = {{14, 6, 14, 255}, {28, 5, 28, 255}};
ITEM_MIX_DATA Mix_g_normal[4] = {{9, 6, 9, 255}, {10, 8, 9, 4}, {11, 8, 9, 5}, {24, 5, 24, 255}};
ITEM_MIX_DATA Mix_g_fire[4] = {{10, 6, 10, 255}, {9, 8, 10, 3}, {11, 8, 10, 5}, {25, 5, 25, 255}};
ITEM_MIX_DATA Mix_g_acid[4] = {{11, 6, 11, 255}, {9, 8, 11, 3}, {10, 8, 11, 4}, {26, 5, 26, 255}};
ITEM_MIX_DATA Mix_ink_ribbon[1] = {{30, 5, 30, 255}};
ITEM_MIX_DATA Mix_parts_c[1] = {{2, 4, 4, 0}};
ITEM_MIX_DATA Mix_parts_b[1] = {{5, 4, 6, 1}};
ITEM_MIX_DATA Mix_parts_a[1] = {{7, 4, 8, 2}};
ITEM_MIX_DATA Mix_g[5] = {{39, 11, 42, 8}, {38, 11, 41, 9}, {40, 11, 43, 10}, {41, 11, 44, 11}, {43, 11, 45, 12}};
ITEM_MIX_DATA Mix_r[2] = {{38, 11, 42, 8}, {43, 11, 46, 13}};
ITEM_MIX_DATA Mix_b[3] = {{38, 11, 43, 10}, {42, 11, 46, 13}, {41, 11, 45, 12}};
ITEM_MIX_DATA Mix_gr[1] = {{40, 11, 46, 13}};
ITEM_MIX_DATA Mix_gg[2] = {{40, 11, 45, 12}, {38, 11, 44, 11}};
ITEM_MIX_DATA Mix_gb[2] = {{39, 11, 46, 13}, {38, 11, 45, 12}};
ITEM_MIX_DATA Mix_p_bomb[1] = {{64, 4, 66, 6}};
ITEM_MIX_DATA Mix_fuse[1] = {{65, 4, 66, 6}};
ITEM_MIX_DATA Mix_Jaguar_a[1] = {{57, 4, 55, 7}};
ITEM_MIX_DATA Mix_Jaguar_b[1] = {{56, 4, 55, 7}};

ITEM_DATA Item_data_tbl[129] = {
  {0, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {18, 0, 0, 2, Mix_beretta}, {13, 0, 0, 1, Mix_beretta},
  {18, 0, 0, 1, Mix_beretta}, {8, 0, 0, 2, Mix_magnam}, {8, 0, 0, 1, Mix_magnam}, {5, 0, 0, 2, Mix_shotgun},
  {7, 0, 0, 1, Mix_shotgun}, {250, 0, 3, 3, Mix_g_n}, {250, 0, 1, 3, Mix_g_f}, {250, 0, 2, 3, Mix_g_a},
  {18, 0, 0, 1, Mix_bowgun}, {6, 0, 0, 1, Mix_beretta}, {100, 0, 128, 1, Mix_spark},
  {100, 0, 128, 1, Mix_machinegun}, {100, 0, 129, 1, Mix_fire}, {4, 0, 0, 0, Mix_nodata},
  {100, 0, 128, 0, Mix_nodata}, {15, 0, 0, 1, Mix_beretta}, {250, 0, 3, 6, Mix_bullet},
  {250, 0, 3, 3, Mix_shot_dan}, {250, 0, 3, 3, Mix_mag_dan}, {100, 0, 129, 2, Mix_nen},
  {250, 0, 3, 4, Mix_g_normal}, {250, 0, 1, 4, Mix_g_fire}, {250, 0, 2, 4, Mix_g_acid},
  {100, 0, 131, 2, Mix_dot380}, {100, 0, 131, 2, Mix_battley}, {240, 0, 3, 2, Mix_arrow},
  {250, 0, 0, 1, Mix_ink_ribbon}, {250, 0, 0, 0, Mix_nodata}, {1, 0, 4, 1, Mix_parts_c}, {1, 0, 4, 1, Mix_parts_b},
  {1, 0, 4, 1, Mix_parts_a}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 5, Mix_g}, {1, 0, 4, 2, Mix_r}, {1, 0, 4, 3, Mix_b}, {1, 0, 4, 2, Mix_gg}, {1, 0, 4, 1, Mix_gr},
  {1, 0, 4, 2, Mix_gb}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 6, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 1, Mix_Jaguar_a}, {1, 0, 4, 1, Mix_Jaguar_b}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 1, Mix_fuse}, {1, 0, 4, 1, Mix_p_bomb}, {1, 0, 4, 0, Mix_nodata},
  {1, 7, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 10, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 1, 4, 0, Mix_nodata}, {1, 2, 4, 0, Mix_nodata},
  {1, 4, 4, 0, Mix_nodata}, {1, 5, 4, 0, Mix_nodata}, {1, 8, 4, 0, Mix_nodata}, {1, 9, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
  {1, 0, 4, 0, Mix_nodata}, {1, 0, 4, 0, Mix_nodata},
};

FILE_DATA File_data[25] = {
  {5, 112}, {5, 80}, {1, 80}, {2, 80}, {9, 80}, {9, 80}, {9, 80}, {6, 112}, {3, 112}, {4, 80}, {1, 128}, {2, 144},
  {3, 144}, {2, 144}, {3, 112}, {8, 80}, {6, 80}, {9, 80}, {5, 80}, {1, 144}, {6, 80}, {5, 80}, {4, 80}, {2, 80},
  {2, 80},
};

MAP_DATA Map_stage1_0[8] = {
  {0, 48, 109, 86, 105, 27, 86, 99, 0, 0, 0, 0},
  {168, 128, 25, 33, 81, 79, 71, 112, 1, 0, 0, 0},
  {144, 16, 38, 80, 81, 112, 75, 216, 2, 0, 0, 0},
  {0, 144, 125, 41, 169, 164, 165, 201, 3, 0, 0, 0},
  {152, 168, 43, 73, 40, 119, 33, 189, 24, 0, 0, 0},
  {0, 200, 66, 26, 43, 191, -2, 216, 25, 0, 0, 0},
  {200, 128, 48, 12, 91, 191, 45, 252, 26, 0, 0, 0},
  {72, 200, 72, 28, 120, 191, 85, 215, 27, 0, 0, 0},
};
MAP_DATA Map_stage1_1[4] = {
  {0, 72, 126, 30, 61, 67, 54, 91, 4, 0, 0, 0},
  {0, 32, 93, 38, 107, 95, 85, 128, 5, 0, 0, 0},
  {128, 16, 24, 20, 199, 95, 193, 166, 6, 0, 0, 0},
  {160, 16, 49, 74, 223, 95, 192, 164, 7, 0, 0, 0},
};
MAP_DATA Map_stage1_2[15] = {
  {144, 56, 54, 57, 227, 75, 219, 130, 8, 0, 0, 0},
  {128, 120, 61, 61, 216, 108, 209, 165, 9, 0, 0, 0},
  {200, 104, 33, 99, 207, 70, 201, 163, 10, 1, 0, 0},
  {128, 16, 24, 32, 216, 128, 208, 157, 11, 0, 0, 0},
  {0, 88, 80, 45, 41, 73, 34, 135, 12, 0, 0, 0},
  {40, 32, 41, 40, 180, 104, 173, 141, 13, 0, 1, 0},
  {232, 56, 22, 32, 186, 112, 179, 139, 14, 0, 1, 0},
  {208, 16, 29, 26, 179, 143, 173, 164, 15, 0, 0, 0},
  {40, 136, 84, 90, 100, 77, 113, 163, 16, 0, 0, 0},
  {88, 56, 48, 37, 72, 106, 65, 138, 18, 0, 0, 0},
  {160, 192, 33, 61, 64, 106, 59, 162, 19, 0, 0, 0},
  {0, 136, 35, 58, 31, 109, 28, 162, 20, 0, 0, 0},
  {200, 56, 24, 40, 42, 118, 34, 154, 21, 0, 0, 0},
  {128, 192, 31, 18, 248, 151, 242, 165, 129, 0, 0, 0},
  {160, 16, 48, 29, 179, 75, 172, 100, 57, 2, 1, 0},
};
MAP_DATA Map_stage1_3[3] = {
  {0, 32, 7, 90, 168, 75, 161, 161, 23, 0, 0, 0},
  {64, 32, 20, 31, 150, 139, 144, 160, 17, 0, 0, 0},
  {8, 32, 51, 38, 120, 102, 114, 135, 128, 0, 0, 0},
};
MAP_DATA Map_stage2_0[18] = {
  {0, 112, 92, 90, 127, 92, 118, 169, 30, 0, 0, 0},
  {24, 80, 32, 25, 99, 139, 92, 160, 31, 0, 0, 0},
  {128, 16, 52, 38, 79, 115, 72, 152, 32, 0, 0, 0},
  {64, 64, 22, 30, 57, 123, 50, 151, 33, 0, 0, 0},
  {168, 80, 53, 49, 46, 115, 21, 180, 34, 0, 0, 0},
  {96, 112, 57, 45, 46, 70, 40, 111, 35, 0, 0, 0},
  {128, 56, 32, 46, 53, 77, 50, 120, 36, 0, 0, 0},
  {32, 32, 30, 45, 102, 70, 95, 112, 37, 0, 0, 0},
  {64, 32, 21, 28, 111, 87, 94, 112, 38, 0, 0, 0},
  {192, 136, 24, 18, 79, 97, 71, 111, 39, 0, 0, 0},
  {184, 16, 64, 57, 179, 117, 152, 189, 40, 0, 0, 0},
  {96, 160, 61, 38, 191, 136, 184, 169, 41, 0, 0, 0},
  {88, 48, 40, 49, 203, 80, 196, 125, 42, 0, 0, 0},
  {0, 32, 28, 38, 209, 91, 206, 125, 43, 0, 0, 0},
  {224, 80, 25, 37, 178, 80, 172, 113, 44, 8, 0, 0},
  {160, 136, 25, 58, 243, 80, 236, 132, 45, 0, 0, 0},
  {0, 72, 18, 32, 243, 93, 235, 121, 46, 0, 0, 0},
  {192, 160, 19, 18, 251, 156, 232, 170, 130, 0, 0, 0},
};
MAP_DATA Map_stage2_1[11] = {
  {80, 96, 22, 30, 140, 74, 113, 120, 58, 0, 3, 3},
  {0, 144, 30, 30, 33, 147, 27, 169, 59, 0, 0, 1},
  {32, 144, 49, 38, 152, 66, 125, 120, 66, 0, 3, 3},
  {128, 16, 90, 77, 184, 87, 178, 159, 47, 0, 0, 0},
  {152, 96, 42, 43, 232, 78, 226, 117, 48, 0, 0, 0},
  {88, 48, 33, 45, 200, 86, 194, 127, 49, 0, 0, 0},
  {128, 144, 17, 29, 184, 102, 158, 147, 50, 0, 0, 0},
  {112, 96, 30, 39, 240, 139, 234, 174, 51, 0, 0, 0},
  {0, 32, 79, 74, 106, 114, 88, 207, 52, 13, 0, 0},
  {0, 112, 73, 26, 33, 138, 28, 170, 55, 0, 0, 1},
  {88, 144, 31, 37, 75, 118, 47, 172, 56, 0, 0, 1},
};
MAP_DATA Map_stage3_0[11] = {
  {96, 48, 26, 67, 85, 135, 57, 216, 60, 0, 0, 1},
  {48, 32, 47, 32, 95, 71, 96, 99, 61, 0, 0, 1},
  {128, 64, 58, 21, 103, 50, 97, 68, 62, 0, 0, 1},
  {128, 16, 76, 42, 142, 70, 135, 107, 63, 0, 0, 0},
  {0, 88, 32, 21, 158, 50, 152, 68, 64, 0, 0, 0},
#ifdef CLAIRE
  {208, 16, 40, 62, 216, 102, 190, 179, 65, 3, 0, 0},
#else
  {104, 120, 40, 62, 216, 102, 190, 179, 65, 0, 0, 0},
#endif
  {0, 32, 28, 49, 134, 139, 109, 203, 67, 0, 1, 0},
  {128, 88, 58, 18, 134, 122, 108, 155, 68, 0, 1, 0},
#ifdef CLAIRE
  {40, 120, 20, 18, 123, 102, 77, 151, 69, 4, 0, 0},
#else
  {48, 72, 40, 33, 103, 103, 77, 151, 69, 4, 0, 0},
#endif
  {200, 88, 13, 14, 91, 114, 65, 143, 70, 0, 0, 1},
  {224, 88, 13, 13, 236, 135, 209, 163, 71, 0, 0, 0},
};
MAP_DATA Map_stage4_0[6] = {
  {176, 56, 46, 29, 232, 190, 226, 214, 72, 0, 3, 0},
  {176, 16, 38, 34, 220, 166, 213, 196, 131, 0, 3, 0},
  {56, 32, 29, 50, 259, 94, 252, 139, 74, 0, 0, 3},
  {128, 16, 38, 34, 242, 78, 240, 108, 133, 0, 0, 3},
  {0, 32, 50, 50, 109, 122, 69, 209, 81, 0, 0, 0},
  {120, 64, 45, 10, 158, 145, 151, 150, 83, 0, 3, 3},
};
MAP_DATA Map_stage4_1[13] = {
  {176, 56, 40, 22, 238, 190, 226, 216, 72, 0, 3, 0},
  {176, 16, 38, 34, 220, 166, 213, 196, 132, 10, 3, 0},
  {128, 16, 38, 34, 242, 78, 240, 108, 134, 0, 0, 3},
  {208, 88, 37, 64, 217, 107, 210, 167, 76, 0, 0, 0},
  {0, 80, 45, 62, 177, 102, 170, 159, 77, 0, 0, 0},
  {56, 104, 57, 21, 120, 102, 113, 119, 79, 0, 0, 0},
  {0, 32, 49, 36, 109, 122, 68, 209, 80, 0, 0, 0},
  {120, 104, 78, 66, 66, 144, 59, 205, 82, 0, 0, 0},
  {224, 16, 25, 22, 153, 164, 155, 181, 84, 0, 3, 3},
  {56, 136, 45, 31, 76, 82, 71, 108, 85, 0, 0, 0},
  {56, 48, 62, 46, 74, 37, 69, 79, 86, 0, 0, 0},
  {0, 152, 44, 10, 177, 170, 170, 176, 87, 0, 3, 3},
  {128, 56, 34, 36, 120, 162, 60, 205, 88, 0, 0, 0},
};
MAP_DATA Map_stage5_0[4] = {
  {64, 32, 29, 13, 85, 113, 79, 121, 89, 0, 0, 0},
  {64, 56, 42, 26, 85, 100, -3, 122, 90, 0, 0, 0},
  {0, 32, 49, 55, 126, 95, 119, 145, 91, 0, 0, 0},
  {128, 16, 55, 63, 173, 87, 166, 145, 97, 0, 0, 0},
};
MAP_DATA Map_stage5_1[3] = {
  {0, 32, 26, 19, 138, 125, 132, 139, 92, 0, 0, 0},
  {128, 16, 96, 48, 120, 90, 113, 133, 93, 0, 0, 0},
  {40, 32, 28, 10, 182, 109, 167, 114, 94, 0, 0, 0},
};
MAP_DATA Map_stage5_2[3] = {
  {0, 32, 26, 19, 143, 113, 137, 127, 92, 0, 0, 0},
  {128, 16, 69, 36, 125, 90, 118, 121, 95, 0, 0, 0},
  {40, 32, 24, 41, 169, 123, 163, 163, 96, 0, 0, 0},
};
MAP_DATA Map_stage5_3[2] = {
  {176, 16, 48, 48, 120, 90, 66, 133, 98, 0, 0, 0},
  {40, 32, 28, 10, 135, 109, 120, 115, 94, 0, 0, 0},
};
MAP_DATA Map_stage6_0[6] = {
  {120, 80, 63, 48, 130, 49, 90, 92, 99, 0, 0, 0},
  {96, 48, 16, 16, 91, 67, 83, 79, 100, 0, 0, 0},
  {192, 16, 25, 53, 106, 69, 82, 129, 101, 0, 0, 0},
  {128, 16, 58, 58, 121, 121, 113, 174, 135, 0, 0, 0},
  {0, 32, 78, 52, 177, 106, 168, 153, 103, 0, 0, 0},
  {0, 88, 28, 10, 159, 68, 144, 73, 94, 0, 0, 0},
};
MAP_DATA Map_stage6_1[1] = {
  {128, 16, 66, 58, 92, 106, 87, 159, 136, 0, 0, 0},
};
MAP_DATA Map_stage6_4[1] = {
  {0, 32, 78, 52, 128, 90, 124, 137, 104, 0, 0, 0},
};
MAP_DATA Map_stage6_2[13] = {
  {128, 16, 87, 49, 126, 39, 110, 82, 105, 0, 0, 0},
  {96, 48, 22, 27, 135, 35, 126, 60, 106, 0, 0, 0},
  {0, 32, 82, 82, 117, 87, 111, 164, 107, 0, 0, 0},
  {136, 136, 24, 29, 63, 136, 36, 181, 108, 0, 0, 0},
  {104, 120, 30, 24, 69, 113, 42, 152, 109, 0, 0, 0},
  {136, 72, 52, 57, 86, 136, 79, 189, 110, 5, 0, 0},
  {200, 72, 53, 56, 178, 136, 102, 189, 111, 6, 0, 0},
  {96, 80, 30, 34, 205, 115, 199, 144, 112, 0, 0, 0},
  {224, 16, 21, 38, 137, 171, 131, 194, 137, 0, 0, 0},
  {0, 120, 46, 42, 157, 171, 150, 211, 114, 0, 0, 0},
  {56, 120, 40, 34, 203, 171, 198, 199, 115, 0, 0, 0},
  {168, 136, 16, 16, 111, 59, 104, 71, 100, 0, 1, 1},
  {0, 168, 28, 10, 179, 58, 164, 63, 94, 0, 0, 0},
};
MAP_DATA Map_stage6_3[7] = {
  {128, 16, 54, 54, 130, 68, 121, 118, 117, 0, 0, 0},
  {80, 48, 37, 26, 73, 58, 66, 81, 118, 0, 0, 0},
  {0, 88, 69, 66, 62, 58, 56, 119, 119, 0, 0, 0},
  {0, 32, 66, 44, 78, 104, 71, 144, 120, 0, 0, 0},
  {80, 88, 95, 71, 126, 120, 120, 186, 121, 7, 0, 0},
  {192, 16, 46, 58, 191, 97, 177, 150, 122, 0, 2, 2},
  {192, 88, 23, 37, 132, 147, 126, 212, 138, 0, 0, 0},
};
MAP_DATA Map_stage7_0[6] = {
  {120, 80, 57, 90, 188, 33, 133, 154, 123, 0, 0, 0},
  {0, 32, 58, 58, 131, 101, 132, 154, 124, 0, 0, 0},
  {64, 56, 42, 41, 99, 138, 93, 173, 125, 0, 0, 0},
  {192, 88, 63, 17, 174, 122, 166, 134, 126, 0, 0, 0},
  {128, 16, 107, 18, 67, 121, 61, 134, 127, 0, 0, 0},
  {64, 32, 16, 15, 187, 95, 80, 121, 100, 0, 0, 0},
};
MAP_DATA Map_stage7_1[2] = {
  {192, 88, 63, 18, 174, 121, 166, 134, 126, 0, 0, 0},
  {128, 16, 107, 18, 67, 121, 61, 134, 127, 0, 0, 0},
};

MAP_STAGE_INFO Map_info[20] = {
  {Map_stage1_0, 8, 0, 0}, {Map_stage1_1, 4, 1, 1}, {Map_stage2_0, 18, 2, 10}, {Map_stage1_2, 15, 3, 2},
  {Map_stage1_3, 3, 4, 3}, {Map_stage2_1, 11, 5, 11}, {Map_stage3_0, 11, 6, 20}, {Map_stage4_0, 6, 8, 30},
  {Map_stage4_1, 13, 7, 31}, {Map_stage5_0, 4, 9, 40}, {Map_stage5_1, 3, 10, 41}, {Map_stage5_2, 3, 11, 42},
  {Map_stage5_3, 2, 12, 43}, {Map_stage6_0, 6, 13, 50}, {Map_stage6_1, 1, 14, 51}, {Map_stage6_4, 1, 15, 52},
  {Map_stage6_2, 13, 16, 53}, {Map_stage6_3, 7, 17, 54}, {Map_stage7_0, 6, 18, 60}, {Map_stage7_1, 2, 19, 61},
};

ECG_POINT Ecg_normal_tbl[80] = {
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {14, 0}, {13, 0}, {12, 0}, {12, 0}, {13, 2}, {15, 3}, {18, 2}, {20, 0}, {16, 4}, {8, 8}, {5, 3}, {4, 0},
  {5, 3}, {8, 7}, {15, 4}, {19, 5}, {24, 3}, {27, 0}, {25, 2}, {21, 4}, {16, 5}, {14, 2}, {13, 0}, {14, 2},
  {16, 3}, {19, 0}, {19, 0}, {18, 0}, {16, 2}, {14, 2}, {13, 0}, {12, 0}, {13, 0}, {14, 1}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
};
ECG_POINT Ecg_caution0_tbl[80] = {
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {14, 0}, {13, 0}, {12, 0}, {12, 0}, {14, 0}, {13, 2}, {15, 3}, {18, 2}, {20, 0}, {16, 4}, {8, 8}, {6, 2}, {5, 0},
  {6, 2}, {8, 5}, {13, 2}, {15, 0}, {16, 4}, {20, 2}, {22, 0}, {21, 0}, {16, 5}, {15, 0}, {14, 0}, {14, 0},
  {13, 0}, {13, 0}, {14, 0}, {15, 0}, {15, 0}, {15, 0}, {14, 0}, {14, 0}, {14, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
};
ECG_POINT Ecg_caution1_tbl[80] = {
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {16, 0}, {16, 0}, {17, 0}, {17, 0}, {17, 0}, {16, 0}, {15, 0}, {14, 0}, {14, 0}, {14, 0}, {15, 0}, {15, 0},
  {15, 0}, {14, 0}, {11, 3}, {10, 0}, {9, 0}, {10, 4}, {13, 3}, {16, 3}, {19, 0}, {20, 0}, {19, 0}, {18, 0},
  {16, 2}, {14, 2}, {13, 0}, {12, 0}, {12, 0}, {12, 0}, {13, 0}, {14, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
};
ECG_POINT Ecg_danger_tbl[80] = {
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {14, 0}, {14, 0}, {13, 0}, {13, 0}, {14, 0},
  {15, 0}, {15, 0}, {15, 0}, {16, 0}, {17, 2}, {17, 0}, {17, 0}, {14, 3}, {10, 4}, {9, 0}, {10, 2}, {12, 3},
  {15, 0}, {16, 0}, {16, 0}, {16, 0}, {16, 0}, {15, 0}, {14, 0}, {13, 0}, {13, 0}, {14, 0}, {14, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
};
ECG_POINT Ecg_poison_tbl[80] = {
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {14, 1}, {13, 1}, {12, 1}, {12, 1}, {13, 2}, {15, 3}, {18, 2}, {20, 1},
  {16, 4}, {8, 8}, {5, 3}, {4, 1}, {5, 3}, {8, 7}, {15, 4}, {19, 5}, {24, 2}, {26, 1}, {25, 1}, {15, 10}, {14, 1},
  {15, 1}, {16, 2}, {18, 1}, {17, 1}, {10, 7}, {9, 1}, {10, 2}, {12, 4}, {16, 1}, {17, 1}, {18, 1}, {18, 1},
  {18, 1}, {17, 1}, {16, 1}, {15, 1}, {15, 1}, {15, 1}, {15, 1}, {15, 1}, {12, 3}, {10, 2}, {9, 1}, {10, 6},
  {16, 3}, {19, 1}, {19, 1}, {17, 2}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
  {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0}, {15, 0},
};

short N_pos[18][2] = {
  {6, 24}, {46, 24}, {6, 54}, {46, 54}, {6, 84}, {46, 84}, {6, 114}, {46, 114}, {6, 144}, {46, 144}, {46, -14},
  {-46, -15}, {-67, -18}, {-67, -18}, {-67, 2}, {-67, 22}, {-67, 42}, {-67, 62},
};
uchar Cursol0_char_tbl[3][4] = {{0, 30, 22, 34}, {2, 30, 40, 34}, {22, 30, 22, 34}};
short Cursol0_pos_tbl[9][2] = {{3, 1}, {3, 1}, {25, 1}, {3, 1}, {25, 1}, {65, 1}, {-37, 1}, {-15, 1}, {25, 1}};
uchar Cursol1_char_tbl[3][4] = {{0, 0, 22, 30}, {20, 0, 22, 30}, {0, 0, 64, 64}};
short Cursol1_pos_tbl[9][2] = {{5, 3}, {25, 3}, {15, 8}, {5, 3}, {65, 3}, {35, 8}, {-35, 3}, {25, 3}, {-5, 8}};
uchar Face_char_tbl[13][4] = {
  {0, 72, 39, 10}, {0, 86, 39, 20}, {0, 107, 39, 20}, {56, 164, 39, 4}, {56, 168, 39, 2}, {56, 171, 39, 4},
  {106, 92, 4, 59}, {106, 152, 4, 59}, {107, 242, 16, 14}, {107, 242, 16, 14}, {107, 242, 16, 14}, {56, 178, 7, 7},
  {56, 178, 7, 7},
};
uchar Face_subchar_tbl[10][4] = {
  {44, 72, 39, 10}, {44, 86, 39, 40}, {56, 164, 39, 4}, {56, 168, 39, 2}, {56, 171, 39, 4}, {106, 92, 4, 59},
  {106, 152, 4, 59}, {107, 242, 16, 14}, {107, 242, 16, 14}, {107, 242, 16, 14},
};
short Face_pos_tbl[13][2] = {
  {4, 4}, {4, 15}, {4, 35}, {4, 0}, {4, 14}, {4, 55}, {0, 0}, {42, 0}, {-16, 0}, {-16, 16}, {-16, 32}, {46, 16},
  {46, 44},
};
short Face_subpos_tbl[10][2] = {
  {4, 101}, {4, 59}, {4, 56}, {4, 99}, {4, 111}, {0, 56}, {42, 56}, {-16, 74}, {-16, 88}, {-16, 102},
};
uchar Message_char_tbl[17][4] = {
  {0, 147, 83, 4}, {0, 88, 128, 4}, {0, 151, 83, 4}, {0, 84, 128, 4}, {123, 92, 5, 26}, {123, 151, 5, 23},
  {123, 174, 5, 26}, {123, 233, 5, 23}, {107, 242, 8, 14}, {80, 155, 16, 9}, {80, 155, 16, 9}, {80, 155, 16, 9},
  {80, 155, 16, 9}, {80, 155, 16, 9}, {80, 155, 16, 9}, {80, 155, 16, 9}, {80, 155, 16, 9},
};
short Message_pos_tbl[17][2] = {
  {0, 0}, {83, 0}, {0, 53}, {83, 53}, {0, 4}, {0, 30}, {206, 4}, {206, 30}, {211, 40}, {219, 42}, {235, 42},
  {251, 42}, {267, 42}, {283, 42}, {299, 42}, {315, 42}, {331, 42},
};
uchar Frame_char_tbl[17][4] = {
  {0, 147, 83, 4}, {0, 72, 128, 12}, {0, 151, 83, 4}, {0, 84, 128, 4}, {123, 92, 5, 82}, {123, 174, 5, 82},
  {123, 92, 5, 59}, {123, 174, 5, 59}, {107, 242, 8, 14}, {80, 155, 16, 9}, {80, 155, 16, 9}, {80, 155, 16, 9},
  {80, 155, 16, 9}, {80, 155, 16, 9}, {80, 155, 16, 9}, {80, 155, 16, 9}, {80, 155, 16, 9},
};
short Frame_pos_tbl[17][2] = {
  {0, 0}, {83, -8}, {0, 85}, {83, 85}, {0, 4}, {206, 4}, {0, 86}, {206, 86}, {211, 132}, {219, 134}, {235, 134},
  {251, 134}, {267, 134}, {283, 134}, {299, 134}, {315, 134}, {331, 134},
};
uchar Menu0_char_tbl[8][4] = {
  {0, 0, 47, 10}, {0, 10, 47, 10}, {0, 20, 47, 10}, {0, 30, 47, 10}, {0, 164, 52, 12}, {3, 164, 49, 12},
  {3, 164, 49, 12}, {3, 164, 52, 12},
};
short Menu0_pos_tbl[8][2] = {{53, 1}, {102, 1}, {151, 1}, {200, 1}, {49, 0}, {101, 0}, {150, 0}, {199, 0}};
uchar Menu1_char_tbl[9][4] = {
  {0, 0, 48, 16}, {0, 48, 48, 16}, {0, 32, 48, 16}, {0, 16, 48, 16}, {0, 176, 56, 13}, {0, 189, 56, 21},
  {0, 189, 56, 21}, {0, 189, 56, 21}, {0, 189, 56, 21},
};
short Menu1_pos_tbl[9][2] = {{4, 77}, {4, 56}, {4, 35}, {4, 14}, {0, 0}, {0, 13}, {0, 34}, {0, 55}, {0, 76}};
uchar Itemlist_char_tbl[7][4] = {
  {80, 30, 40, 30}, {0, 0, 80, 60}, {0, 211, 50, 41}, {0, 140, 90, 3}, {0, 143, 90, 4}, {113, 92, 5, 150},
  {118, 92, 5, 150},
};
short Itemlist_pos_tbl[7][2] = {{45, -35}, {5, 3}, {40, -41}, {0, 0}, {0, 153}, {0, 3}, {85, 3}};
uchar Equip_char_tbl[7][4] = {
  {40, 90, 80, 30}, {0, 0, 40, 30}, {0, 155, 80, 3}, {0, 158, 80, 6}, {91, 164, 5, 39}, {96, 164, 5, 39},
  {50, 211, 11, 39},
};
short Equip_pos_tbl[7][2] = {{5, 6}, {5, 6}, {5, 36}, {5, 0}, {0, 0}, {85, 0}, {-7, 0}};
uchar Ecg_col_tbl[5][6] = {
  {32, 255, 32, 1, 8, 1}, {255, 255, 32, 8, 8, 1}, {255, 128, 32, 8, 4, 1}, {255, 32, 32, 8, 1, 1},
  {255, 32, 255, 8, 1, 8},
};
ECG_POINT *Ecg_line_tbl[5] = {Ecg_normal_tbl, Ecg_caution0_tbl, Ecg_caution1_tbl, Ecg_danger_tbl, Ecg_poison_tbl};
uchar ECG_char_tbl[2][4] = {{0, 92, 99, 46}, {0, 0, 46, 11}};
uchar Itemget_char[8][4] = {
  {62, 201, 27, 20}, {62, 221, 27, 20}, {90, 218, 7, 19}, {90, 218, 7, 19}, {90, 218, 7, 19}, {90, 218, 7, 19},
  {90, 218, 7, 19}, {98, 218, 12, 19},
};
long v_p[3] = {0, 550, 1600};
long v_r[3] = {0, 0, 0};
long St_om_ofs[5] = {0, 0, 0, 0, 0};
