#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "gxt.h"
#include "libgte.h"
#include "main.h"
#include "mem_card.h"
#include "screens.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

/* Results screen shown after the ending: clear times and rank. */

/* Results screen work. */
typedef struct RESULT_WORK {
  POLY_FT4 Prim[2][0x80];   /* 0x0000, one set per frame buffer */
  short Timer;              /* 0x2800 */
  uchar Routine;            /* 0x2802 */
  uchar Sub_rtn;            /* 0x2803 */
} RESULT_WORK;

/* One string on the screen. */
typedef struct RESULT_STR {
  uchar Flg;                /* 0x0 */
  uchar unk1;               /* 0x1 */
  uchar unk2;               /* 0x2 */
  uchar No;                 /* 0x3, index into Result_str_ofs */
  short x;                  /* 0x4 */
  short y;                  /* 0x6 */
  long Rgb;                 /* 0x8 */
} RESULT_STR;

/* View of the results block of G. */
typedef struct G_RESULT {
  uchar pad0[0x39AC];       /* 0x0000 */
  RESULT_REC Rec[3];        /* 0x39AC */
  ulong Time[3];            /* 0x39DC */
} G_RESULT;

#define RES_REC(pG) (((G_RESULT *)(pG))->Rec)

extern uchar *pRoom_bgm;
extern ROOM Ending_room;

void Result_init(void);
void Result_fade_in(void);
void Result_move(void);
void Result_exit(void);
void Result_move_init(void);
void Result_move_record(void);
void Result_move_clear(void);
void Result_move_end(void);
void Result_str_set(long x, long y, long No, ulong Attr);
void Result_str_trans(void);
ulong Result_record_disp(void);
void Result_rank_set(void);
void Result_time_set(void);
ulong Result_clear_disp(void);
long Result_time_make(ulong Time, ulong No);
void Result_init_tbl_load(void);

#pragma push

/* Message strings (font codes, 0xFF ends each). The time strings are rewritten by Result_time_make. */
static uchar Result_str_data[0xA4] = {
  0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0xFF, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0x27, 0x1A,
  0x1A, 0xFF, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0xFF, 0x1A, 0x1A, 0x27, 0x1A, 0x1A,
  0x27, 0x1A, 0x1A, 0xFF, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0xFF, 0x1A, 0x1A, 0x27,
  0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0xFF, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0xFF, 0x1A,
  0x1A, 0x27, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0xFF, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0x27, 0x1A, 0x1A,
  0xFF, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0xFF, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0x27,
  0x1A, 0x1A, 0xFF, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0x27, 0x1A, 0x1A, 0xFF, 0x0B, 0x04, 0x0E, 0x0D,
  0xFF, 0x02, 0x0B, 0x00, 0x08, 0x11, 0x04, 0xFF, 0x00, 0x03, 0x00, 0xFF, 0x02, 0x07, 0x11, 0x08,
  0x12, 0xFF, 0x0D, 0x0E, 0x29, 0x03, 0x00, 0x13, 0x00, 0xFF, 0x0B, 0x15, 0x1B, 0xFF, 0x0B, 0x15,
  0x1C, 0xFF, 0x0B, 0x15, 0x1D, 0xFF, 0x2E, 0xFF, 0x2F, 0xFF, 0x30, 0xFF, 0x31, 0xFF, 0x3D, 0xFF,
  0x3E, 0xFF, 0x41, 0xFF,
};

/* Offset of each string in Result_str_data. */
static ushort Result_str_ofs[27] = {
  0x0000, 0x0009, 0x0012, 0x001B, 0x0024, 0x002D, 0x0036, 0x003F,
  0x0048, 0x0051, 0x005A, 0x0063, 0x006C, 0x0071, 0x0078, 0x007C,
  0x0082, 0x008A, 0x008E, 0x0092, 0x0096, 0x0098, 0x009A, 0x009C,
  0x009E, 0x00A0, 0x00A2,
};

/* Y of the record block, per scenario count. */
static ushort Result_y0_tbl[3] = {
  0x0060, 0x003C, 0x0030,
};

/* Y of the second block. */
static ushort Result_y1_tbl[3] = {
  0x0000, 0x0092, 0x006A,
};

/* Line offsets, four per entry. */
static ushort Result_line_tbl[12] = {
  0x0012, 0x0024, 0x0030, 0x003A, 0x000F, 0x001E, 0x0028, 0x0030,
  0x000C, 0x0018, 0x0020, 0x0026,
};

/* Glyphs: u, v, w, h. */
static uchar Result_glyph_tbl[0x108] = {
  0x00, 0x00, 0x0D, 0x0E, 0x0F, 0x00, 0x0D, 0x0E, 0x1D, 0x00, 0x0D, 0x0E, 0x2B, 0x00, 0x0D, 0x0E,
  0x3A, 0x00, 0x0B, 0x0E, 0x47, 0x00, 0x0B, 0x0E, 0x54, 0x00, 0x0E, 0x0E, 0x71, 0x20, 0x0C, 0x0E,
  0x66, 0x00, 0x06, 0x0E, 0x80, 0x20, 0x0A, 0x0E, 0x70, 0x00, 0x0D, 0x0E, 0x7F, 0x00, 0x0B, 0x0E,
  0x8C, 0x00, 0x0E, 0x0E, 0x9A, 0x00, 0x0D, 0x0E, 0xA8, 0x00, 0x0E, 0x0E, 0xB7, 0x00, 0x0B, 0x0E,
  0x8C, 0x20, 0x0E, 0x0E, 0xC5, 0x00, 0x0D, 0x0E, 0xD4, 0x00, 0x0A, 0x0E, 0xE1, 0x00, 0x0C, 0x0E,
  0xEE, 0x00, 0x0D, 0x0E, 0x00, 0x0E, 0x0E, 0x0E, 0x0E, 0x0E, 0x0E, 0x0E, 0x1C, 0x0E, 0x0E, 0x0E,
  0x2A, 0x0E, 0x0E, 0x0E, 0x9C, 0x20, 0x0A, 0x0E, 0x38, 0x0E, 0x0E, 0x0E, 0x46, 0x0E, 0x0E, 0x0E,
  0x54, 0x0E, 0x0E, 0x0E, 0x62, 0x0E, 0x0E, 0x0E, 0x70, 0x0E, 0x0E, 0x0E, 0x7E, 0x0E, 0x0E, 0x0E,
  0x8C, 0x0E, 0x0E, 0x0E, 0x9A, 0x0E, 0x0E, 0x0E, 0xA8, 0x0E, 0x0E, 0x0E, 0xB6, 0x0E, 0x0E, 0x0E,
  0xC4, 0x0E, 0x0A, 0x0E, 0xD5, 0x0E, 0x08, 0x0E, 0xE0, 0x0E, 0x0E, 0x0E, 0xF0, 0x0E, 0x0A, 0x0E,
  0x98, 0x20, 0x0A, 0x0E, 0xF1, 0x20, 0x08, 0x0E, 0x00, 0x20, 0x29, 0x0E, 0x38, 0x20, 0x29, 0x0E,
  0x00, 0x2E, 0x29, 0x0E, 0x2A, 0x30, 0x29, 0x0E, 0x00, 0x4C, 0x68, 0x24, 0x88, 0x50, 0x68, 0x14,
  0x54, 0x30, 0x8C, 0x08, 0x00, 0x70, 0xFF, 0x18, 0x01, 0x3E, 0x0B, 0x0B, 0x0E, 0x3E, 0x0B, 0x0B,
  0x1D, 0x3E, 0x0B, 0x0B, 0x2C, 0x3E, 0x0B, 0x0B, 0x38, 0x3E, 0x0B, 0x0B, 0x47, 0x3E, 0x0B, 0x0B,
  0x54, 0x3E, 0x0B, 0x0B, 0x62, 0x3E, 0x0B, 0x0B, 0x70, 0x3E, 0x0B, 0x0B, 0x7F, 0x3E, 0x0B, 0x0B,
  0xF0, 0x10, 0x0A, 0x0C, 0x00, 0x88, 0x64, 0x0C, 0x70, 0x88, 0x66, 0x0C, 0xA6, 0x20, 0x0D, 0x0E,
  0x8C, 0x3E, 0x0B, 0x0B, 0x00, 0x98, 0x99, 0x14,
};

static long Result_wait;
static RESULT_STR Result_str[32];
static RESULT_WORK Result_work;

static void (*Result_rtn_tbl[])(void) = {
  Result_init, Result_fade_in, Result_move, Result_exit,
};

void Result_main(void) {
  if (Game_req_flg & 4) {
    Game_reset();
    return;
  }
  if (pCtcb->Routine != 1) {
    Result_work.Timer = 0;
    Result_work.Routine = 0;
    Result_work.Sub_rtn = 0;
    Task_suspend(0);
    pCtcb->Routine = 1;
  }
  Result_rtn_tbl[Result_work.Routine]();
  if (pCtcb->Stop == 0) {
    Result_str_trans();
    if (Result_work.Routine < 4) {
      Task_sleep(1);
    } else {
      pCtcb->Routine = 0;
      Task_signal(0);
      Task_exit();
    }
  }
}

void Result_init(void) {
  RESULT_STR *p = &Result_str[31];

  switch (pCtcb->Sub_rtn) {
  default:
    Main.Vloop = 0;
    do {
      p->Flg = 0;
    } while (p-- != Result_str);
    Bg_set_mode(2, 0);
    if (!Adt_load("common/datu/result.adt", BG_ADR + 0x14, 4)) {
      Load_error("result.c", 0x108);
      break;
    }
    *(ulong *)(BG_ADR + 0x0) = 0x10000000;
    *(ulong *)(BG_ADR + 0x4) = 0x2000000;
    *(ulong *)(BG_ADR + 0x8) = Swap32(0x1E00C);
    *(ulong *)(BG_ADR + 0xC) = 0;
    *(ulong *)(BG_ADR + 0x10) = Swap32(0xF00100);
    if (!Tera_tex_load(0xbb, BG_ADR, 1, 0)) {
      DEBUG_MES("Texture load error\n");
    }
    *(ulong *)(BG_ADR + 0x1E000) = 0x10000000;
    *(ulong *)(BG_ADR + 0x1E004) = 0x2000000;
    *(ulong *)(BG_ADR + 0x1E008) = Swap32(0xA00C);
    *(ulong *)(BG_ADR + 0x1E00C) = 0;
    *(ulong *)(BG_ADR + 0x1E010) = Swap32(0xA00080);
    if (!Tera_tex_load(0xbc, BG_ADR + 0x1E000, 1, 0)) {
      DEBUG_MES("Texture load error\n");
    }
    Bg_tex_mode = 1;
    pCtcb->Sub_rtn = 1;
    Task_sleep(1);
    break;
  case 1:
    if (!Snd_file_load("common/datu/res_moji.tim", Free_work_buf + 0x1A000, 4)) {
      Load_error("result.c", 0x128);
      break;
    }
    Spr_tim_load(Free_work_buf + 0x1A000, 0x17, 0);
    Gxt_tlut_move(0, 0x1e0, 0, 0x1d6);
    *(ushort *)&G.Ctpage = Swap16(0x1b15);
    pCtcb->Sub_rtn = 2;
    Task_sleep(1);
    break;
  case 2:
    Fade_set(0x200, -0x200, 7, 1);
    Main.Scrl_type = 1;
    Bg_set_mode(0, 0);
    Result_work.Routine = 1;
    pCtcb->Sub_rtn = 0;
    break;
  }
}

void Result_fade_in(void) {
  if (Fade_status(0)) {
    Result_work.Routine = 2;
  }
}

static void (*Result_move_tbl[])(void) = {
  Result_move_init, Result_move_record, Result_move_clear, Result_move_end,
};

void Result_move(void) {
  Result_move_tbl[Result_work.Sub_rtn]();
}

void Result_move_init(void) {
  GLOBAL *pG = &G;

  if (pG->Ex_work[0] == 0) {
    Result_work.Sub_rtn = 1;
  } else {
    Result_wait = 0x2a30;
    Result_work.Sub_rtn = 2;
  }
}

void Result_move_record(void) {
  if (Result_record_disp() && (G.Padd1_trg & (PADD_START | PADD_Y | PADD_B | PADD_A))) {
    Fade_set(0x200, 0x400, 7, 1);
    Result_work.Routine = 3;
  }
}

void Result_move_clear(void) {
  if (Result_clear_disp()) {
    Snd_work.idle_timer = 0xe10;
    Result_wait = Result_wait - 1;
    if ((G.Padd1_trg & (PADD_START | PADD_Y | PADD_B | PADD_A)) || Result_wait <= 0) {
      Snd_bgm_fade_ON(0x5a, 0x18);
      Fade_set(0x200, 0x400, 7, 1);
      Result_work.Sub_rtn = 3;
      Result_work.Timer = 0x5a;
    }
  }
}

void Result_move_end(void) {
  RESULT_STR *p = &Result_str[31];

  if (Fade_status(0)) {
    do {
      p->Flg = 0;
    } while (Result_str != p--);
    Bg_set_mode(2, 0);
  }
  if (Result_work.Timer-- <= 0) {
    pRoom_bgm[0] = 0xff;
    pRoom_bgm[1] = 0xff;
    Seq_ctr[0].Stop = 0;
    Seq_ctr[0].L = 100;
    Seq_ctr[0].R = 100;
    Result_work.Routine = 3;
  }
}

void Result_exit(void) {
  RESULT_STR *p = &Result_str[31];
  uchar *pD;
  long Stage_no;
  long Room_no;
  long n;

  if (Fade_status(0)) {
    if (G.Ex_work[0]) {
      Bg_set_mode(2, 0);
    }
    Fade_set(0x200, 0, 7, 1);
    Fade_adjust(0, 0x7fff, -0x100, 0);
    if (G.Ex_work[0]) {
      Result_init_tbl_load();
      if (pCtcb->Stop) {
        return;
      }
      pD = Free_work_buf + 0x2A8E2;
      *pD = 0x7f;
      Ending_room.Reverb_lv = 0;
      Ending_room.pEdt0 = Free_work_buf + 0x2A000;
      Ending_room.pVh0 = Free_work_buf + 0x2A0C0;
      Ending_room.pVb0 = Free_work_buf + 0x2ACE0;
      G.pRoom = &Ending_room;
      Snd_data_free(0);
      Stage_no = G.Stage_no;
      Room_no = G.Room_no;
      G.Stage_no = 7;
      G.Room_no = 0;
      Snd_sys_room_set();
      Snd_sys_core_set(0x10, 0);
      G.Stage_no = Stage_no;
      G.Room_no = Room_no;
      G.Ex_work[0] = 0;
      G.Ex_open_bak = G.Ex_work[1];
      G.Save_area = G.Ex_open_bak + 0x12;
      G.Save_cnt = 0xffff;
      if (G.Ex_work[2] == 1) {
        n = 2;
      } else {
        n = 3;
      }
      G.Ex_level = n;
      G.Player_Id = 0x10;
      G.System_flg |= SYS_ENDING;
      Main.Scrl_type = 0;
      Clear_save_flg = 1;
      Task_chain(Mem_card_result);
      Task_sleep(1);
      G.System_flg &= ~SYS_ENDING;
      Main.Scrl_type = 1;
    } else {
      do {
        p->Flg = 0;
      } while (Result_str != p--);
    }
    Result_work.Routine = 4;
    Spr_tex_free(0x17);
    return;
  }
}

#pragma push
#pragma auto_inline off
void Result_str_set(x, y, No, Attr)
long x;
long y;
uchar No;
ulong Attr;
{
  RESULT_STR *p = Result_str;
  ulong a;
  ulong b;
  ulong c;

  do {
    if (!p->Flg) {
      break;
    }
    p++;
  } while (p != &Result_str[31]);
  a = Attr & 0xff;
  b = (Attr & 0xff00) >> 8;
  c = (Attr & 0xff0000) >> 16;
  p->Flg |= 1;
  p->x = x;
  p->y = y;
  p->No = No;
  p->unk1 = b;
  p->unk2 = c;
  p->Rgb = 0x808080;
  if (!(a & 0x80)) {
    if (a & 1) {
      p->Flg |= 2;
    }
    if (a & 2) {
      p->Flg |= 4;
      p->Rgb = 0;
    } else if (a & 4) {
      p->Flg |= 8;
    } else if (a & 8) {
      p->Flg |= 0x14;
      p->Rgb = 0;
      return;
    }
  }
}

#pragma pop

void Result_str_trans(void) {
  uchar c = 0;
  RESULT_STR *pEnd;
  short u1;
  short v2;
  short x1;
  short y2;
  short y;
  short x;
  uchar *pStr;
  ulong Code;
  uchar *pGlyph;
  POLY_FT4 *pP;
  RESULT_STR *p;
  short Rgb;

  pP = Result_work.Prim[G.Cbuf_id];
  p = Result_str;
  pEnd = &Result_str[31];
  do {
    if (p->Flg) {
      if (!(p->Flg & 1)) {
        continue;
      }
      pStr = &Result_str_data[Result_str_ofs[p->No]];
      c = p->unk1;
      Code = 0x2c000000;
      if (p->Flg & 8) {
        Code = 0x2e000000;
        p->Rgb -= 0x80808;
        if (p->Flg & 0x10) {
          p->Rgb -= 0x40404;
          if (p->Rgb < 0x404040) {
            p->Flg &= 0xf7;
            p->Flg |= 4;
          }
        } else {
          p->Rgb -= 0x80808;
          if (p->Rgb < 0x80808) {
            p->Rgb = 0;
            p->Flg = 0;
            goto next;
          }
        }
      }
      if (p->Flg & 4) {
        Code = 0x2e000000;
        if (p->Flg & 0x10) {
          p->Rgb += 0x40404;
        } else {
          p->Rgb += 0x80808;
        }
        if (p->Rgb >= 0x808080) {
          p->Flg |= 0x80;
          p->Flg &= 0xfb;
          if (p->Flg & 0x10) {
            p->Flg |= 8;
          } else {
            p->Rgb = 0x808080;
          }
          Code = 0x2c000000;
        }
      }
      Code += p->Rgb;
      x = p->x;
      y = p->y;
      Rgb = 0x80;
      while (*pStr != 0xff) {
        pGlyph = &Result_glyph_tbl[*pStr * 4];
        x1 = (short)(x + pGlyph[2]);
        y2 = (short)(y + pGlyph[3]);
        u1 = (short)(pGlyph[0] + pGlyph[2]);
        v2 = (short)(pGlyph[1] + pGlyph[3]);
        *(ulong *)&pP->r0 = Swap32(Code);
        pP->x0 = x;
        pP->y0 = y;
        pP->u0 = pGlyph[0];
        pP->v0 = pGlyph[1];
        pP->clut = GetClut(0, 0x1fb);
        pP->x1 = x1;
        pP->y1 = y;
        pP->u1 = u1;
        pP->v1 = pGlyph[1];
        pP->tpage = GetTPage(1, 0, 0x140, 0x100);
        pP->x2 = x;
        pP->y2 = y2;
        pP->u2 = pGlyph[0];
        pP->v2 = v2;
        pP->x3 = x1;
        pP->y3 = y2;
        pP->u3 = u1;
        pP->v3 = v2;
        pP->clut = 0;
        pP->code = 0;
        Spr_ft4_put(pP, 0x17, 10, 0x7580);
        pP++;
        x += pGlyph[2];
        pStr++;
      }
    }
  next:
    p++;
  } while (pEnd != p);
}

ulong Result_record_disp(void) {
  switch (Result_work.Timer) {
  case 0:
    Result_str_set(0x6c, 8, 0x14, 0x100);
    break;
  case 30:
    Result_rank_set();
    break;
  case 60:
    Result_time_set();
    break;
  }
  if (Result_work.Timer > 0x5a) {
    return 1;
  }
  Result_work.Timer++;
  return 0;
}

void Result_rank_set(void) {
  GLOBAL *pG = &G;
  uchar Rank[3];
  uchar Name[3];
  ulong i;
  ulong y0;
  ulong y1;

  for (i = 0; i < 3; i++) {
    Rank[i] = RES_REC(pG)[i].Rank + 0xc;
    Name[i] = i + 0x11;
  }
  y0 = Result_y0_tbl[pG->Ex_work[1]];
  y1 = Result_y1_tbl[pG->Ex_work[1]];
  switch (pG->Ex_work[1]) {
  case 2:
    if (RES_REC(pG)[2].Flg) {
      Result_str_set(0x20, 0xb0, (uchar)Rank[2], 0x102);
    }
    Result_str_set(0x20, 0xa0, (uchar)Name[2], 0x102);
  case 1:
    if (RES_REC(pG)[1].Flg) {
      Result_str_set(0x20, y1 + 0x10, (uchar)Rank[1], 0x102);
    }
    Result_str_set(0x20, y1, (uchar)Name[1], 0x102);
  case 0:
    if (RES_REC(pG)[0].Flg) {
      Result_str_set(0x20, y0 + 0x10, (uchar)Rank[0], 0x102);
    }
    Result_str_set(0x20, y0, (uchar)Name[0], 0x102);
  }
}

void Result_time_set(void) {
  GLOBAL *pG = &G;
  ulong i;
  ulong j;
  ulong y0;
  ulong y1;
  ulong Ofs[4];
  ulong Total[3];

  for (i = 0; i < 3; i++) {
    Total[i] = 0;
    for (j = 0; j < 3; j++) {
      Total[i] += RES_REC(pG)[i].Time[j];
    }
  }
  y0 = Result_y0_tbl[pG->Ex_work[1]];
  y1 = Result_y1_tbl[pG->Ex_work[1]];
  for (i = 0; i <= 3; i++) {
    Ofs[i] = Result_line_tbl[pG->Ex_work[1] * 4 + i];
  }
  DEBUG_PRINT("time %d %d %d\n", RES_REC(pG)[pG->Ex_work[1]].Time[0], RES_REC(pG)[pG->Ex_work[1]].Time[1],
              RES_REC(pG)[pG->Ex_work[1]].Time[2]);
  switch (pG->Ex_work[1]) {
  case 2:
    Result_str_set(0xac, 0xa2, (uchar)Result_time_make(RES_REC(pG)[2].Time[0], 8), 0x102);
    Result_str_set(0xac, 0xae, (uchar)Result_time_make(RES_REC(pG)[2].Time[1], 9), 0x102);
    Result_str_set(0xac, 0xba, (uchar)Result_time_make(RES_REC(pG)[2].Time[2], 10), 0x102);
    Result_str_set(0x92, 0xc2, 0x16, 0x102);
    Result_str_set(0xa0, 0xc8, (uchar)Result_time_make(Total[2], 11), 0x102);
  case 1:
    Result_str_set(0xac, y1, (uchar)Result_time_make(RES_REC(pG)[1].Time[0], 4), 0x102);
    Result_str_set(0xac, y1 + Ofs[0], (uchar)Result_time_make(RES_REC(pG)[1].Time[1], 5), 0x102);
    Result_str_set(0xac, y1 + Ofs[1], (uchar)Result_time_make(RES_REC(pG)[1].Time[2], 6), 0x102);
    Result_str_set(0x92, y1 + Ofs[2], 0x16, 0x102);
    Result_str_set(0xa0, y1 + Ofs[3], (uchar)Result_time_make(Total[1], 7), 0x102);
  case 0:
    Result_str_set(0xac, y0, (uchar)Result_time_make(RES_REC(pG)[0].Time[0], 0), 0x102);
    Result_str_set(0xac, y0 + Ofs[0], (uchar)Result_time_make(RES_REC(pG)[0].Time[1], 1), 0x102);
    Result_str_set(0xac, y0 + Ofs[1], (uchar)Result_time_make(RES_REC(pG)[0].Time[2], 2), 0x102);
    Result_str_set(0x92, y0 + Ofs[2], 0x16, 0x102);
    Result_str_set(0xa0, y0 + Ofs[3], (uchar)Result_time_make(Total[0], 3), 0x102);
  }
}

ulong Result_clear_disp(void) {
  GLOBAL *pG = &G;
  RESULT_REC *pR;
  ulong i;
  long Grade;
  ulong Best;
  ulong Total;
  uchar n;
  uchar Name;
  uchar Rank;

  Best = Total = 0;
  n = pG->Ex_work[2] - 1;
  Name = n + 0x11;
  pR = &((G_RESULT *)pG)->Rec[n];
  Rank = pR->Rank + 0xc;
  for (i = 0; i < 3; i++) {
    Best += pR->Time[i];
    Total += pG->Result_time[i];
  }
  switch (G.Ex_work[3]) {
  case 0:
    Grade = 0xc;
    break;
  case 1:
    Grade = 0xd;
    break;
  case 2:
    Grade = 0xe;
    break;
  case 3:
    Grade = 0xf;
    break;
  }
  switch (Result_work.Timer) {
  case 0:
    Result_str_set(0x6c, 8, 0x14, 0x100);
    break;
  case 30:
    Result_str_set(0x20, 0x30, 0x18, 0x102);
    Result_str_set(0x20, 0x40, (uchar)Name, 0x102);
    if (pR->Flg) {
      Result_str_set(0x20, 0x50, (uchar)Rank, 0x102);
    }
    Result_str_set(0xac, 0x30, (uchar)Result_time_make(pR->Time[0], 0), 0x102);
    Result_str_set(0x20, 0x84, 0x19, 0x102);
    Result_str_set(0x20, 0x94, (uchar)Name, 0x102);
    Result_str_set(0x20, 0xa4, (uchar)Grade, 0x102);
    Result_str_set(0xac, 0x84, (uchar)Result_time_make(pG->Result_time[0], 4), 0x102);
    break;
  case 60:
    Result_str_set(0xac, 0x40, (uchar)Result_time_make(pR->Time[1], 1), 0x102);
    Result_str_set(0xac, 0x94, (uchar)Result_time_make(pG->Result_time[1], 5), 0x102);
    break;
  case 90:
    Result_str_set(0xac, 0x50, (uchar)Result_time_make(pR->Time[2], 2), 0x102);
    Result_str_set(0xac, 0xa4, (uchar)Result_time_make(pG->Result_time[2], 6), 0x102);
    break;
  case 120:
    Result_str_set(0x90, 0x5a, 0x16, 0x102);
    Result_str_set(0x90, 0xae, 0x16, 0x102);
    break;
  case 150:
    Result_str_set(0xa0, 0x62, (uchar)Result_time_make(Best, 3), 0x102);
    Result_str_set(0xa0, 0xb6, (uchar)Result_time_make(Total, 7), 0x10a);
    break;
  case 180:
    if (pG->Ex_work[2] == 3) {
      Result_str_set(0x60, 0xcc, 0x1a, 0x109);
    } else if ((uchar)pG->Ex_work[1] < pG->Ex_work[2]) {
      Result_str_set(0x40, 0xcc, 0x17, 0x109);
      pG->Ex_work[1]++;
    }
    if (Best > Total || pR->Flg == 0) {
      Result_str_set(0x28, 0xb0, 0x15, 0x109);
      pR->Rank = pG->Ex_work[3];
      pR->Flg = 1;
      pR->Time[0] = pG->Result_time[0];
      pR->Time[1] = pG->Result_time[1];
      pR->Time[2] = pG->Result_time[2];
    }
    break;
  }
  if (Result_work.Timer > 200) {
    return 1;
  }
  Result_work.Timer++;
  return 0;
}

#define STR(n, k) Result_str_data[Result_str_ofs[n] + (k)]
#define STR0(n) Result_str_data[Result_str_ofs[n]]

long Result_time_make(ulong Time, ulong No) {
  short h;
  short h1;
  short m;
  ulong t = Time;
  short m1;
  short s;
  short s1;

  h = h1 = m = m1 = s = s1 = 0;
  if (Time) {
    h = t / 216000;
    if (h > 99) {
      if (No == 3 || No == 7 || No == 11) {
        STR0(No) = 0x23;
        STR(No, 1) = 0x23;
        STR(No, 3) = 0x1f;
        STR(No, 4) = 0x23;
        STR(No, 6) = 0x1f;
        STR(No, 7) = 0x23;
      } else {
        STR0(No) = 0x3b;
        STR(No, 1) = 0x3b;
        STR(No, 3) = 0x37;
        STR(No, 4) = 0x3b;
        STR(No, 6) = 0x37;
        STR(No, 7) = 0x3b;
      }
      return No;
    }
    t -= h * 216000;
    h1 = h % 10;
    h = h / 10;
    m = t / 3600;
    t -= m * 3600;
    m1 = m % 10;
    m = m / 10;
    s = t / 60;
    s1 = s % 10;
    s = s / 10;
    if (No == 3 || No == 7 || No == 11) {
      STR0(No) = h + 0x1a;
      STR(No, 1) = h1 + 0x1a;
      STR(No, 3) = m + 0x1a;
      STR(No, 4) = m1 + 0x1a;
      STR(No, 6) = s + 0x1a;
      STR(No, 7) = s1 + 0x1a;
    } else {
      STR0(No) = h + 0x32;
      STR(No, 1) = h1 + 0x32;
      STR(No, 2) = 0x3c;
      STR(No, 3) = m + 0x32;
      STR(No, 4) = m1 + 0x32;
      STR(No, 5) = 0x3c;
      STR(No, 6) = s + 0x32;
      STR(No, 7) = s1 + 0x32;
    }
  } else if (No == 3 || No == 7 || No == 11) {
    STR0(No) = 0x3f;
    STR(No, 1) = 0x3f;
    STR(No, 3) = 0x3f;
    STR(No, 4) = 0x3f;
    STR(No, 6) = 0x3f;
    STR(No, 7) = 0x3f;
  } else {
    STR0(No) = 0x40;
    STR(No, 1) = 0x40;
    STR(No, 2) = 0x3c;
    STR(No, 3) = 0x40;
    STR(No, 4) = 0x40;
    STR(No, 5) = 0x3c;
    STR(No, 6) = 0x40;
    STR(No, 7) = 0x40;
  }
  return No;
}

void Result_init_tbl_load(void) {
  GLOBAL *pG;
  uchar *pData;
  INIT_TBL *p;
  long i;
  INIT_TBL bak;
  ushort *q;

  pG = &G;
  pData = Free_work_buf + 0x1A000;
  if (!Snd_file_load("common/datu/init_tbl.dat", pData, 4)) {
    Load_error("result.c", 0x419);
    return;
  }
  p = INIT_TBL_ADR;
  bak = *p;
  Mem_copy(pG->Card_head, pData + 5 * 0x798, 0x798);
  p->Game_play_time = Swap32(p->Game_play_time);
  p->Front_play_time = Swap32(p->Front_play_time);
  p->Pl_poison_timer = Swap16(p->Pl_poison_timer);
  p->Ex_level_bak = Swap16(p->Ex_level_bak);
  p->Status_bak = Swap32(p->Status_bak);
  p->Pl_life = Get_le16(&p->Pl_life);
  p->Zonbi_cnt = Swap16(p->Zonbi_cnt);
  p->Cure_cnt = Swap16(p->Cure_cnt);
  p->Save_cnt = Swap16(p->Save_cnt);
  p->Pl_pos_x = Get_le16(&p->Pl_pos_x);
  p->Pl_pos_y = Get_le16(&p->Pl_pos_y);
  p->Pl_pos_z = Get_le16(&p->Pl_pos_z);
  p->Weapon_mugen = Swap32(p->Weapon_mugen);
  for (i = 0; i < 0x8e; i++) {
    q = &p->Bgm_tbl[i];
  }
  p->Stereo = bak.Stereo;
  p->Vol_Se = bak.Vol_Se;
  p->Vol_Bgm = bak.Vol_Bgm;
  p->Key_idx = bak.Key_idx;
  p->Option_flg = bak.Option_flg;
}

#pragma pop
