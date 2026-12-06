#include "re2.h"
#include "byteorder.h"
#include "gc_misc.h"
#include "gxt.h"
#include "libgte.h"
#include "main.h"
#include "moji.h"
#include "movie.h"
#include "sce.h"
#include "screens.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "system.h"

/* Second-scenario opening: scrolling story text over animated sprites. */

static void Bop_init(void);
static void Bop_script(void);
static void Bop_main(void);
static void Bop_draw(void);
static void Bop_item_set(uchar Flg, uchar Clear);

extern uchar *Bop_mes_tbl[20];
extern uchar Bop_wait_tbl[0x14C];
extern STAFF_TEX Bop_tex_tbl[14];
extern STAFF_ITEM Bop_item_tbl[20];
extern char Bop_tim_a_name[0x21];
extern char Bop_tim_b_name[0x21];
extern char Bop_src_name[11];

static LIGHT_CUT_DATA *Bop_light_bak;
static uchar Bop_cut_bak;
static uchar Bop_5;
static ushort Bop_6;
static uchar Bop_anim;
static uchar Bop_anim2;
static ushort Bop_mode;
static uchar Bop_C;
static uchar Bop_fade_no;
static ushort Bop_frame;
static ulong Bop_mask;
static uchar Bop_14;
static ulong Bop_timer;
static uchar Bop_end;
static uchar Bop_page;
static short Bop_item_num;
static long Bop_step;
static ulong Bop_line;
static ulong Bop_ch;
static ulong Bop_cnt;
static ulong Bop_idx;
static short Bop_kido;
static short Bop_add;
static ushort Bop_wait;
static STAFF_ITEM *pBop_item;
static char Bop_skip;
static uchar Bop_buf[0x23];
static ulong Bop_i;
static POLY_FT4 Bop_ft4[2][32];
static uchar Bop_A68[0x30];             /* 0xA68, unused */

void Bop_task(void) {
  if (pCtcb->Routine != 1) {
    Bop_init();
    if (pCtcb->Stop) {
      return;
    }
    pCtcb->Routine = 1;
  }
  Bop_main();
  if (pCtcb->Stop == 0) {
    pCtcb->Routine = 0;
    Task_exit();
  }
}

static void Bop_init(void) {
  long i;
  ushort Bak;

  Draw_wait_set(4);
  if (pCtcb->Sub_rtn != 1) {
    Task_suspend(0);
    G.Stop_flg |= STOP_SCE;
    Bg_set_mode(2, 0);
    SetGeomScreen(200);
    Camera_fov_set(0, 0x3e);
    for (i = 0; i < 20; i++) {
      Bop_item_tbl[i].Flg = 0;
    }
    Main.Vloop = 0;
    Bop_light_bak = G.pRoom->pLight;
    Bop_cut_bak = G.Cut_no;
    Bop_5 = 1;
    Bop_6 = 0;
    Bop_anim = 0;
    Bop_anim2 = 1;
    Bop_mode = 0;
    Bop_C = 1;
    Bop_fade_no = 0;
    Bop_frame = 0;
    Bop_mask = 0;
    Bop_14 = 0;
    Bop_timer = 0;
    Bop_end = 0;
    Bop_page = 0;
    Bop_item_num = 20;
    Bop_step = 0;
    Bop_line = 0;
    Bop_ch = 0;
    Bop_cnt = 0;
    Bop_idx = 0;
    Bop_kido = 0;
    Bop_add = 0;
    Bop_wait = 0;
    if (!Snd_file_load(Bop_tim_a_name, BG_ADR, 4)) {
      Load_error(Bop_src_name, 782);
      return;
    }
    Spr_tim_load(BG_ADR, 0x13, 0);
    Gxt_tlut_move(0, 0x1e0, 0x300, 0x1e0);
    if (!Snd_file_load(Bop_tim_b_name, BG_ADR, 4)) {
      Load_error(Bop_src_name, 788);
      return;
    }
    Spr_tim_load(BG_ADR, 0x14, 0);
    Gxt_tlut_move(0, 0x1e0, 0x300, 0x1e1);
    Bak = G.Stage_no;
    G.Stage_no = 7;
    Xa_play(0, 2);
    G.Stage_no = Bak;
    pBop_item = Bop_item_tbl;
    Bak = G.Cbuf_id;
    G.Cbuf_id = 0;
    Fade_adjust(0, -1, 0xffffff, 0);
    Fade_adjust(1, -1, 0xffffff, 0);
    Fade_adjust(2, -1, 0xffffff, 0);
    Fade_adjust(3, -1, 0xffffff, 0);
    G.Cbuf_id = 1;
    Fade_adjust(0, -1, 0xffffff, 0);
    Fade_adjust(1, -1, 0xffffff, 0);
    Fade_adjust(2, -1, 0xffffff, 0);
    Fade_adjust(3, -1, 0xffffff, 0);
    G.Cbuf_id = Bak;
    Bop_skip = 0;
    pCtcb->Sub_rtn = 1;
    Bop_wait = 90;
  }
  if (Bop_wait) {
    Bop_wait--;
    Task_sleep(1);
    return;
  }
  Fade_set(0x200, 0, 7, 0);
  pCtcb->Sub_rtn = 0;
}

static void Bop_script(void) {
  long Bak;

  switch (Bop_mode) {
    case 0:
      if (Bop_frame == 6) {
        Bop_mask = 3;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x1aa) {
        Bop_mask = 3;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x1c3) {
        Bop_mask = 0xc;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x341) {
        Bop_mask = 0xc;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x357) {
        Bop_mask = 0x30;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x532) {
        Bop_mask = 0x30;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x567) {
        Bop_mask = 0xc0;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x741) {
        Bop_mask = 0xc0;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x757) {
        Bop_mask = 0x300;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x953) {
        Bop_mask = 0x300;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x97c) {
        Bop_mask = 0xc00;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x9dd) {
        Bop_mask = 0xc00;
        Bop_item_set(0, 0);
        Bop_frame = 0;
        Bop_mode = 1;
      }
      break;
    case 1:
      Bop_anim++;
      Bop_anim &= 3;
      Bop_anim2 = Bop_anim;
      if (Bop_frame == 1) {
        Bak = G.Stage_no;
        G.Stage_no = 7;
        Snd_work.se7_no = 1;
        Xa_play(0, 100);
        Snd_work.se7_no = 0;
        G.Stage_no = Bak;
        Bop_mask = 0xf000;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 2) {
        Bop_mask = 0xf000;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x14) {
        Bop_mask = 0xf0000;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x15) {
        Bop_mask = 0xf0000;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x23) {
        Bop_mask = 0xff000;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x24) {
        Bop_mask = 0xff000;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x2d) {
        Bop_mask = 0xf0000;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x2e) {
        Bop_mask = 0xf0000;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x32) {
        Bop_mask = 0xf000;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x33) {
        Bop_mask = 0xf000;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x37) {
        Bop_mask = 0xf0000;
        Bop_item_set(1, 0);
      }
      if (Bop_frame == 0x39) {
        Bop_mask = 0xf0000;
        Bop_item_set(0, 0);
      }
      if (Bop_frame == 0x3c) {
        Bop_mask = 0xff000;
        Bop_item_set(1, 0);
      }
      break;
  }
  Bop_frame++;
}

static void Bop_main(void) {
  if (pCtcb->Sub_rtn != 1) {
  loop:
    if ((G.Padd1_trg & PADD_START) && Bop_mode == 0) {
      Bop_add = 0x400;
      Bop_end = 1;
      Bop_skip = 1;
    }
    Bop_kido += Bop_add;
    Fade_adjust(0, Bop_kido, 0, 0);
    if (Fade_status(0)) {
      Bop_add = 0;
      Bop_kido = -1;
      goto end;
    }
    switch (Bop_step) {
      case 0:
        Bop_ch = 0;
        Bop_step = 1;
      case 1:
        if (Bop_mes_tbl[Bop_line + Bop_page][Bop_ch] == 0xfe) {
          Bop_line++;
          if (Bop_line > 9) {
            Bop_step = 3;
            break;
          }
          Snd_se_stad(0x2230000, 0);
          Bop_step = 2;
          break;
        }
        Memcpy(Bop_buf, Bop_mes_tbl[Bop_line + Bop_page], Bop_ch + 1);
        Bop_buf[Bop_ch + 1] = 0xfe;
        Mess_print(0x3c, Bop_line * 14 + 0x20, Bop_buf, 0x4004);
        if (Bop_cnt == 0) {
          if (Bop_buf[Bop_ch]) {
            Snd_se_stad(0x2220000, 0);
          } else {
            Snd_se_stad(0x2240000, 0);
          }
        }
        if (Bop_cnt < 1) {
          Bop_buf[Bop_ch] = 0xfe;
        }
        Mess_print(0x3c, Bop_line * 14 + 0x20, Bop_buf, 0x4002);
        if (++Bop_cnt > Bop_wait_tbl[Bop_idx]) {
          Bop_idx++;
          Bop_ch++;
          Bop_cnt = 0;
        }
        break;
      case 2:
        if (++Bop_cnt > 20) {
          Bop_cnt = 0;
          Bop_step = 0;
        }
        break;
      case 3:
        Bop_cnt = 60;
        Bop_step = 4;
      case 4:
        if (--Bop_cnt == 0) {
          if (Bop_add == 0) {
            if (Bop_end == 0) {
              Bop_add = 0x400;
            } else {
              Bop_add = 0x80;
            }
          }
          Bop_step = 5;
        }
        break;
      case 5:
        if (Fade_status(0)) {
          (void)0;
          goto end;
        }
        break;
    }
    for (Bop_i = 0; Bop_i < Bop_line; Bop_i++) {
      if (Bop_mes_tbl[Bop_i + Bop_page]) {
        Mess_print(0x3c, Bop_i * 14 + 0x20, Bop_mes_tbl[Bop_i + Bop_page], 0x4002);
      }
    }
    Bop_script();
    Bop_draw();
    Bop_timer++;
    if (Bop_timer == 0xffffffff) {
      Bop_timer = -2;
    }
    Task_sleep(1);
    return;
  end:
    if (Bop_end == 0) {
      Fade_set(0x200, 0, 7, 0);
      Bop_step = 0;
      Bop_line = 0;
      Bop_ch = 0;
      Bop_cnt = 0;
      Bop_idx = 0;
      Bop_kido = 0;
      Bop_add = 0;
      Bop_end = 1;
      Bop_page = 10;
      goto loop;
    }
    pCtcb->Sub_rtn = 1;
  }
  if (!Fade_status(Bop_fade_no)) {
    Task_sleep(1);
    return;
  }
  if (Bop_skip == 1 && (G.Status_flg & STAT_XA_PLAY)) {
    Xa_stop();
  }
  G.pRoom->pLight = Bop_light_bak;
  G.Next_cut_no = G.Cut_no = Bop_cut_bak;
  G.Stop_flg = 0;
  Game.Doordemo_flg = 0;
  Main.Vloop = 2;
  SetGeomScreen(G.pRoom->pRcut[G.Cut_no].ViewR >> 7);
  Camera_fov_set(0, G.pRoom->pRcut[G.Cut_no].ViewR & 0x7f);
  Main.Bg_chg_flg = 2;
  Bg_set_mode(0, 0);
  Snd_bgm_ctr(0x1000000);
  Snd_bgm_tbl_set(0x61237ff);
  Spr_tex_free(0x13);
  Spr_tex_free(0x14);
  {
    long i;
    for (i = 0; i < 20; i++) {
      Bop_item_tbl[i].Flg = 0;
    }
  }
  Task_signal(0);
  Task_exit();
}

static void Bop_draw(void) {
  STAFF_ITEM *pI;
  STAFF_TEX *pT;
  POLY_FT4 *p;
  ulong n;
  short x;
  short y;
  short u2;
  short v2;
  short x2;
  short y2;
  long Tp;
  POLY_FT4 *pP;

  pP = Bop_ft4[G.Cbuf_id];
  pI = pBop_item;
  n = Bop_item_num;
  do {
    n--;
    if (pI->Flg & 1) {
      pT = &Bop_tex_tbl[pI->Spr_no];
      x = pI->x;
      y = pI->y;
      p = pP;
      x2 = x + pT->W;
      y2 = y + pT->H;
      u2 = pT->U + pT->Du;
      v2 = pT->V + pT->Dv;
      *(ulong *)&p->r0 = Swap32(0x2c808080);
      p->x0 = x;
      p->y0 = y;
      p->u0 = pT->U;
      p->v0 = pT->V;
      p->x1 = x2;
      p->y1 = y;
      p->u1 = u2;
      p->v1 = pT->V;
      if (pI->Attr & 0x10) {
        p->clut = GetClut((pT->Cx + Bop_anim) << 4, pT->Cy);
        p->tpage = GetTPage(1, 0, pT->Tp << 6, 0);
      } else {
        p->clut = GetClut(pT->Cx << 4, pT->Cy);
        p->tpage = GetTPage(0, 0, pT->Tp << 6, 0);
      }
      p->x2 = x;
      p->y2 = y2;
      p->u2 = pT->U;
      p->v2 = v2;
      p->x3 = x2;
      p->y3 = y2;
      p->u3 = u2;
      p->v3 = v2;
      p->clut = 0;
      p->code = 0;
      if (pI->Attr == 0x10) {
        switch (Bop_anim) {
          case 1:
            p->u0 += 0x80;
            p->u1 += 0x80;
            p->u2 += 0x80;
            p->u3 += 0x80;
          case 0:
            Tp = 0x13;
            break;
          case 2:
            p->u0 += 0x80;
            p->u1 += 0x80;
            p->u2 += 0x80;
            p->u3 += 0x80;
          case 3:
            Tp = 0x14;
            break;
        }
        Spr_ft4_put(p, Tp, 2, 0);
      }
      pP++;
    }
    pI++;
  } while (n != 0);
}

static void Bop_item_set(uchar Flg, uchar Clear) {
  STAFF_ITEM *p;
  ulong i;

  p = pBop_item;
  i = 0;
  do {
    if ((Bop_mask >> i) & 1) {
      p->Flg = Flg;
    } else if (Clear) {
      p->Flg = 0;
    }
    if (p->Attr != 0x10) {
      p->Flg = 0;
    }
    i++;
    p++;
  } while (i < Bop_item_num);
}

static uchar Bop_msg00[] = "\035\000\104\075\126\075\116\100\113\121\117\000\122\105\116\121\117\000\104\075\117\376";
static uchar Bop_msg01[] = "\076\101\101\112\000\100\101\120\101\077\120\101\100\000\105\112\117\105\100\101\376";
static uchar Bop_msg02[] = "\120\104\101\000\120\116\075\112\117\114\113\116\120\000\120\116\075\105\112\001\376";
static uchar Bop_msg03[] = "\056\101\120\121\116\112\000\120\113\000\120\104\101\000\114\113\110\105\077\101\376";
static uchar Bop_msg04[] = "\114\116\101\077\105\112\077\120\030\000\102\105\112\100\376";
static uchar Bop_msg05[] = "\120\104\101\000\011\020\000\117\114\101\077\105\075\110\000\076\113\111\076\117\012\376";
static uchar Bop_msg06[] = "\110\113\077\075\120\101\100\000\123\105\120\104\105\112\000\075\112\100\000\121\117\101\376";
static uchar Bop_msg07[] = "\120\104\101\111\000\120\113\000\105\112\077\105\112\101\116\075\120\101\000\075\110\110\376";
static uchar Bop_msg08[] = "\120\116\075\077\101\117\000\113\102\000\120\104\101\000\122\105\116\121\117\032\032\376";
static uchar Bop_msg09[] = "\035\110\120\104\113\121\103\104\000\121\112\107\112\113\123\112\376";
static uchar Bop_msg10[] = "\120\104\116\101\075\120\117\000\075\112\100\000\120\101\116\116\113\116\117\376";
static uchar Bop_msg11[] = "\123\105\110\110\000\076\101\000\101\112\077\113\121\112\120\101\116\101\100\376";
static uchar Bop_msg12[] = "\120\104\116\113\121\103\104\113\121\120\000\125\113\121\116\376";
static uchar Bop_msg13[] = "\111\105\117\117\105\113\112\030\000\120\104\101\000\102\075\120\101\000\113\102\000\075\110\110\376";
static uchar Bop_msg14[] = "\120\104\101\000\104\121\111\075\112\107\105\112\100\000\100\101\114\101\112\100\117\376";
static uchar Bop_msg15[] = "\121\114\113\112\000\125\113\121\116\000\105\111\111\101\100\105\075\120\101\376";
static uchar Bop_msg16[] = "\075\077\120\105\113\112\001\001\376";
static uchar Bop_msg17[] = "\043\053\053\040\000\050\061\037\047\032\376";
static uchar Bop_msg18[] = "\376";
uchar *Bop_mes_tbl[20] = {
  Bop_msg00,
  Bop_msg01,
  Bop_msg02,
  Bop_msg18,
  Bop_msg03,
  Bop_msg04,
  Bop_msg05,
  Bop_msg06,
  Bop_msg07,
  Bop_msg08,
  Bop_msg09,
  Bop_msg10,
  Bop_msg11,
  Bop_msg12,
  Bop_msg13,
  Bop_msg14,
  Bop_msg15,
  Bop_msg16,
  Bop_msg18,
  Bop_msg17,
};
uchar Bop_wait_tbl[0x14C] = {
  5, 10, 5, 3, 5, 3, 5, 5, 3, 3, 5, 10, 5, 3, 5, 3,
  5, 10, 5, 3, 5, 5, 3, 3, 5, 10, 5, 3, 5, 3, 5, 5,
  3, 5, 10, 3, 5, 5, 3, 5, 3, 5, 5, 3, 10, 5, 5, 3,
  5, 5, 5, 3, 5, 5, 10, 5, 5, 3, 3, 5, 6, 5, 3, 5,
  3, 5, 5, 10, 5, 3, 10, 5, 5, 3, 10, 5, 3, 5, 3, 5,
  3, 5, 5, 3, 5, 3, 5, 5, 5, 10, 5, 3, 5, 5, 5, 5,
  3, 10, 6, 6, 10, 5, 5, 3, 5, 3, 3, 5, 10, 5, 3, 5,
  5, 5, 6, 5, 3, 5, 3, 5, 3, 5, 10, 5, 3, 5, 5, 3,
  5, 10, 3, 5, 5, 10, 3, 5, 3, 5, 5, 3, 5, 10, 5, 3,
  10, 3, 5, 5, 3, 5, 3, 5, 3, 5, 3, 10, 3, 5, 3, 5,
  5, 3, 5, 3, 5, 10, 3, 5, 10, 5, 5, 3, 10, 5, 3, 5,
  3, 5, 6, 6, 3, 5, 5, 5, 3, 3, 5, 5, 10, 3, 5, 5,
  5, 3, 5, 5, 5, 5, 5, 3, 3, 5, 5, 10, 3, 5, 5, 10,
  5, 3, 5, 5, 3, 5, 5, 5, 3, 5, 5, 10, 5, 3, 10, 3,
  5, 5, 3, 3, 5, 5, 3, 5, 3, 5, 5, 5, 5, 3, 3, 5,
  5, 3, 3, 5, 10, 5, 3, 3, 5, 5, 3, 5, 5, 3, 3, 5,
  6, 10, 5, 5, 3, 10, 5, 3, 5, 3, 10, 3, 5, 10, 3, 5,
  4, 5, 5, 3, 10, 5, 3, 5, 3, 5, 5, 3, 5, 5, 10, 5,
  3, 5, 3, 5, 5, 5, 3, 5, 3, 5, 10, 5, 3, 3, 5, 10,
  3, 5, 5, 3, 5, 3, 3, 5, 3, 3, 5, 5, 3, 3, 5, 6,
  6, 5, 3, 3, 5, 10, 5, 3, 5, 5, 5, 0,
};
STAFF_TEX Bop_tex_tbl[14] = {
  { 0x0c, 0, 0x1f1, 0x00, 0x00, 0xff, 0x20, 0xff, 0x20 },
  { 0x0c, 0, 0x1f1, 0x00, 0x20, 0xff, 0x20, 0xff, 0x20 },
  { 0x0c, 0, 0x1f1, 0x00, 0x40, 0xff, 0x20, 0xff, 0x20 },
  { 0x0c, 0, 0x1f1, 0x00, 0x60, 0xff, 0x20, 0xff, 0x20 },
  { 0x0c, 0, 0x1f1, 0x00, 0x80, 0xff, 0x20, 0xff, 0x20 },
  { 0x0c, 0, 0x1f1, 0x00, 0xa0, 0xff, 0x20, 0xff, 0x20 },
  { 0x0e, 0, 0x1f3, 0x00, 0x00, 0x78, 0xb4, 0x50, 0x78 },
  { 0x0e, 0, 0x1f3, 0x03, 0x14, 0x78, 0xb4, 0x50, 0x78 },
  { 0x0e, 0, 0x1f3, 0x05, 0x1e, 0x78, 0xb4, 0x50, 0x78 },
  { 0x0e, 0, 0x1f3, 0x07, 0x00, 0x78, 0xb4, 0x50, 0x78 },
  { 0x0e, 0, 0x1f3, 0x00, 0x4b, 0x78, 0xb4, 0x50, 0x78 },
  { 0x0e, 0, 0x1f3, 0x05, 0x32, 0x78, 0xb4, 0x50, 0x78 },
  { 0x0e, 0, 0x1f3, 0x03, 0x28, 0x78, 0xb4, 0x50, 0x78 },
  { 0x0e, 0, 0x1f3, 0x07, 0x4b, 0x78, 0xb4, 0x50, 0x78 },
};
STAFF_ITEM Bop_item_tbl[20] = {
  { 0, 0x00, 2, 0, 0x20, 0xb4 },
  { 0, 0x01, 2, 0, 0x20, 0xb4 },
  { 0, 0x00, 2, 1, 0x20, 0xb4 },
  { 0, 0x01, 2, 1, 0x20, 0xb4 },
  { 0, 0x00, 2, 2, 0x20, 0xb4 },
  { 0, 0x01, 2, 2, 0x20, 0xb4 },
  { 0, 0x00, 2, 3, 0x20, 0xb4 },
  { 0, 0x01, 2, 3, 0x20, 0xb4 },
  { 0, 0x00, 2, 4, 0x20, 0xb4 },
  { 0, 0x01, 2, 4, 0x20, 0xb4 },
  { 0, 0x00, 2, 5, 0x20, 0xb4 },
  { 0, 0x01, 2, 5, 0x20, 0xb4 },
  { 0, 0x10, 0, 6, 0x5, 0xf },
  { 0, 0x10, 0, 7, 0x50, 0xf },
  { 0, 0x10, 0, 8, 0xa0, 0xf },
  { 0, 0x10, 0, 9, 0xeb, 0xf },
  { 0, 0x10, 0, 10, 0x5, 0x69 },
  { 0, 0x10, 0, 11, 0x50, 0x69 },
  { 0, 0x10, 0, 12, 0xa0, 0x69 },
  { 0, 0x10, 0, 13, 0xeb, 0x69 },
};
char Bop_tim_a_name[0x21] = "common/datu/open07a.tim";
char Bop_tim_b_name[0x21] = "common/datu/open07b.tim";
char Bop_src_name[11] = "bopening.c";
