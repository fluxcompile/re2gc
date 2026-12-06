#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_sub.h"
#include "gc_misc.h"
#include "gxt.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "prim.h"
#include "sce.h"
#include "screens.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

/* Extra-mode character select: four models on a turntable, a cursor, and a typed profile. */

typedef struct SEL_WORK {
  uchar Routine;            /* 0x000 */
  uchar unk1;               /* 0x001 */
  uchar Text_rtn;           /* 0x002 */
  uchar unk3;               /* 0x003 */
  SPRT Spr[30][2];       /* 0x004 */
  char Cursor;              /* 0x4B4 */
  uchar Blink;              /* 0x4B5 */
  uchar Blink_dir;          /* 0x4B6 */
  uchar Lock;               /* 0x4B7 */
  uchar *pFree;             /* 0x4B8 */
} SEL_WORK;

/* One character of the profile text. */
typedef struct SEL_CHR {
  ushort x;                 /* 0x0 */
  ushort y;                 /* 0x2 */
  ulong Wh;                 /* 0x4 */
  uchar u;                  /* 0x8 */
  uchar v;                  /* 0x9 */
  ushort clut;              /* 0xA */
  uchar c0;                 /* 0xC */
  uchar c1;                 /* 0xD */
  uchar c2;                 /* 0xE */
  uchar On;                 /* 0xF */
} SEL_CHR;

typedef struct SEL_TEXT {
  uchar Col;                /* 0x000 */
  uchar Line;               /* 0x001 */
  uchar pad2;               /* 0x002 */
  uchar Blink;              /* 0x003 */
  uchar Chr[7][20];         /* 0x004 */
  uchar Attr[7][20];        /* 0x090 */
  uchar Wait;               /* 0x11C */
  uchar Color;              /* 0x11D */
  uchar pad11E[2];          /* 0x11E */
  uchar *pSrc;              /* 0x120 */
  uchar *pCur;              /* 0x124 */
  SEL_CHR Chr_spr[0x8D];    /* 0x128 */
  SPRT Spr[2][0x8D];     /* 0x9F8 */
} SEL_TEXT;

typedef struct SEL_LIGHT {
  ulong Rtn;                /* 0x0 */
  uchar On;                 /* 0x4 */
  uchar r;                  /* 0x5 */
  uchar g;                  /* 0x6 */
  uchar b;                  /* 0x7 */
  short x;                  /* 0x8 */
  short y;                  /* 0xA */
  short z;                  /* 0xC */
  ushort Dist;              /* 0xE */
} SEL_LIGHT;

typedef struct SEL_CAMERA {
  long unk0;                /* 0x00 */
  long Vp[4];               /* 0x04 */
  long Vr[4];               /* 0x14 */
} SEL_CAMERA;

typedef struct SEL_SPR_TBL {
  short x;                  /* 0x0 */
  short y;                  /* 0x2 */
  short w;                  /* 0x4 */
  short h;                  /* 0x6 */
  uchar u;                  /* 0x8 */
  uchar v;                  /* 0x9 */
  uchar code;               /* 0xA */
  uchar Attr;               /* 0xB */
} SEL_SPR_TBL;

typedef struct SEL_MODEL_TBL {
  long x;                   /* 0x00 */
  long y;                   /* 0x04 */
  long z;                   /* 0x08 */
  short Rx;                 /* 0x0C */
  short Ry;                 /* 0x0E */
  short Rz;                 /* 0x10 */
  uchar Id;                 /* 0x12 */
  uchar pad;                /* 0x13 */
} SEL_MODEL_TBL;

typedef struct SEL_POS {
  short x;                  /* 0x0 */
  short y;                  /* 0x2 */
} SEL_POS;

typedef struct SEL_ITEM_TBL {
  short w;                  /* 0x0 */
  short h;                  /* 0x2 */
  uchar u;                  /* 0x4 */
  uchar v;                  /* 0x5 */
} SEL_ITEM_TBL;

typedef struct SEL_COL {
  uchar r, g, b, cd;
} SEL_COL;

extern ushort *pRoom_bgm;

ulong Spr_sprt_put(SPRT *sp, long w, long h, long attr);
void Tera_fill_set(long a, long b, float c, float d, float e, long f, long g, long h, float i, long j, long k, long l);
static void Sel_init(void);
static void Sel_kill_parts(ENEMY_WORK *pEm);
static void Sel_camera_init(void);
static void Sel_spr_init(void);
static uchar *Sel_model_load(ENEMY_WORK *pEm, uchar *Mem, uchar Tpage, uchar Clut);
static void Sel_bg_load(void);
static void Sel_leon_init(ENEMY_WORK *pEm);
static void Sel_model_init(ENEMY_WORK *pEm, long No);
static void Sel_select(void);
static void Sel_decide(void);
static void Sel_draw(void);
static void Sel_draw_item(SEL_WORK *pS);
static void Sel_exit(void);
static void Sel_light0(ENEMY_WORK *pEm, SEL_LIGHT *pL);
static void Sel_light1(ENEMY_WORK *pEm, SEL_LIGHT *pL);
static void Sel_light2(ENEMY_WORK *pEm, SEL_LIGHT *pL);
static void Sel_light3(ENEMY_WORK *pEm, SEL_LIGHT *pL);
static void Sel_light_init(ENEMY_WORK *pEm);
static void Sel_move(void);
static void Sel_anim(void);
static void Sel_fade_in(void);
static void Sel_fade_out(void);
static void Sel_turn_set(void);
static void Sel_turn(void);
static long Sel_text_put(ulong One, uchar *pStr, ulong *pDone);
static void Sel_text(void);
static void Sel_text_clr(void);
static void Sel_text_spr(ulong Flg);
static void Sel_text_draw(long n);

extern SEL_SPR_TBL Sel_spr_tbl[12];
extern SEL_MODEL_TBL Sel_model_tbl[4];
extern SEL_CHR Sel_chr_tbl[0xA1];
extern char Sel_mes_tbl[4][7][0x1E];
extern MATRIX Sel_light_mtx[4];
extern MATRIX Sel_color_mtx[4];
extern ulong Sel_turn_tbl[4][4];
extern short Sel_dir_tbl[4][4];
extern SEL_ITEM_TBL Sel_item_tbl[16];
extern SEL_POS Sel_item_pos_tbl[6];
extern short Sel_cursor_x_tbl[4][2];
extern uchar Sel_item_no_tbl[4][6];
extern uchar Sel_pld_name[0x28];
extern char Sel_plw_name[4][0x28];
extern void (*Sel_rtn_tbl[6])(void);
extern char Sel_src_name[];
extern char Sel_bg_name[];
extern char Sel_item_name[];
extern char Sel_win_name[];
extern void (*Sel_light_tbl[4])(ENEMY_WORK *pEm, SEL_LIGHT *pL);

extern SEL_WORK Sel_work;
extern SEL_TEXT *pSel_text;
extern SEL_CAMERA Sel_camera;
extern SEL_LIGHT Sel_light[4];
extern ulong Sel_text_done;

void Sel_main(void) {
  D_main_7E73 = 1;
  switch (pCtcb->Routine) {
    default:
      Sel_work.Routine = 0;
      Sel_work.unk1 = 0;
      Sel_work.Text_rtn = 0;
      Sel_work.unk3 = 0;
      pCtcb->Routine = 1;
    case 1:
      Sel_rtn_tbl[Sel_work.Routine]();
      if (pCtcb->Stop == 0) {
        Sel_anim();
        Sel_move();
        Sel_text();
        Task_sleep(1);
      }
  }
}

static void Sel_init(void) {
  SEL_WORK *pS;
  GLOBAL *pG;
  ulong Bak;
  uchar *p;
  long Size;
  ulong i;
  ushort Bgm;

  pS = &Sel_work;
  pG = &G;
  Game.Doordemo_flg = 0;
  Task_suspend(0);
  Snd_data_free(0);
  Main.Vloop = 2;
  pS->pFree = Free_work_buf;
  Bg_set_mode(2, 0);
  Snd_sys_init2();
  Bak = (ulong)G.pFree_work;
  G.pFree_work = pS->pFree;
  Bgm = Swap16(0xff39);
  pRoom_bgm = &Bgm;
  Seq_ctr[0].Stop = 0;
  Seq_ctr[0].L = 100;
  Seq_ctr[0].R = 100;
  Snd_bgm_main();
  G.pFree_work = (uchar *)Bak;
  Config_game_flg = 1;
  Snd_bgm_ctr(0x1000000);
  Config_game_flg = 0;
  Snd_sys_core_set(0x15, 4);
  Sel_bg_load();
  Main.Scrl_type = 1;
  Sel_spr_init();
  p = pS->pFree;
  Size = 0x248;
  pS->pFree += Size * 4;
  i = -1;
  for (i = 0; i < 4; i++) {
    pG->pEnemy[i] = (ENEMY_WORK *)p;
    pG->pEnemy[i]->Be_flg = BE_ACTIVE;
    pG->pEnemy[i]->Id = Sel_model_tbl[i].Id;
    pG->pEnemy[i]->Work_no = i;
    p += Size;
  }
  for (i = 0; i < 4; i++) {
    pS->Cursor = i;
    pS->pFree = Sel_model_load(pG->pEnemy[i], pS->pFree, i * 2 + 0x15, i * 2);
    if (pCtcb->Stop) {
      return;
    }
  }
  pSel_text = (SEL_TEXT *)Sel_work.pFree;
  Sel_work.pFree += 0x2000;
  for (i = 0; i < 4; i++) {
    Sel_model_init(pG->pEnemy[i], i);
    Sel_light_init(pG->pEnemy[i]);
  }
  Sel_camera_init();
  pS->Cursor = 1;
  pS->Blink_dir = pS->Blink = 0;
  pS->Lock = 0;
  switch (G.Ex_open_bak) {
    case 0:
      pS->Lock = 6;
      Sel_kill_parts(G.pEnemy[0]);
      Sel_kill_parts(G.pEnemy[3]);
      break;
    case 1:
      pS->Lock = 4;
      Sel_kill_parts(G.pEnemy[3]);
      break;
  }
  Fade_set(0x200, -0xc00, 7, 1);
  Bg_set_mode(0, 0);
  pS->Routine = 1;
}

static void Sel_kill_parts(ENEMY_WORK *pEm) {
  PARTS_W *p;
  ulong n;

  n = pEm->Parts_num;
  p = pEm->pSin_parts_ptr;
  do {
    p->Poly_rgb = 0;
    p++;
  } while (--n != 0);
}

static void Sel_camera_init(void) {
  SEL_CAMERA *pC;

  pC = &Sel_camera;
  pC->unk0 = 0;
  pC->Vp[0] = 0x1446;
  pC->Vp[1] = -0x960;
  pC->Vp[2] = 0x30c;
  pC->Vr[0] = 0;
  pC->Vr[1] = -0x7d0;
  pC->Vr[2] = 0x82;
}

static void Sel_spr_init(void) {
  SPRT *p;
  ulong i;
  ulong j;
  SEL_WORK *pS;

  pS = &Sel_work;
  for (j = 0; j < 2; j++) {
    for (i = 0; i < 8; i++) {
      p = &pS->Spr[i][j];
      *(ulong *)&p->r0 = Swap32(0x808080);
      p->x0 = Sel_spr_tbl[i].x;
      p->y0 = Sel_spr_tbl[i].y;
      p->w = Sel_spr_tbl[i].w;
      p->h = Sel_spr_tbl[i].h;
      p->u0 = Sel_spr_tbl[i].u;
      p->v0 = Sel_spr_tbl[i].v;
      p->clut = 0x7bc0;
    }
    for (i = 8; i < 10; i++) {
      p = &pS->Spr[i][j];
      *(ulong *)&p->r0 = 0;
      p->x0 = Sel_spr_tbl[i].x;
      p->y0 = Sel_spr_tbl[i].y;
      p->w = Sel_spr_tbl[i].w;
      p->h = Sel_spr_tbl[i].h;
      p->u0 = Sel_spr_tbl[i].u;
      p->v0 = Sel_spr_tbl[i].v;
      p->code = Sel_spr_tbl[i].code;
      p->tag = Sel_spr_tbl[i].Attr;
      p->clut = 0x7bc0;
    }
    for (i = 12; i < 18; i++) {
      p = &pS->Spr[i][j];
      *(ulong *)&p->r0 = Swap32(0x808080);
      p->x0 = Sel_item_pos_tbl[i - 12].x;
      p->y0 = Sel_item_pos_tbl[i - 12].y;
      p->clut = 0x7c00;
    }
  }
}

static uchar *Sel_model_load(ENEMY_WORK *pEm, uchar *Mem, uchar Tpage, uchar Clut) {
  uchar *pBuf;
  uchar *pHed;
  uchar *pW;
  uchar *Aida;
  long W;
  long H;
  uchar Old_clut;
  uchar Old_tpage;
  long b;
  long a;
  long Y;
  long X;
  short c;

  pBuf = Mem;
  Sel_pld_name[11] = pEm->Id + '0';
  if (pEm->Id > 9) {
    Sel_pld_name[11] = pEm->Id + 'W';
  }
#ifdef CLAIRE
  Sel_pld_name[2] = '1';
  if (!Snd_file_load((char *)Sel_pld_name, pBuf, 0x20)) {
#else
  Sel_pld_name[2] = '0';
  if (!Snd_file_load((char *)Sel_pld_name, pBuf, 8)) {
#endif
    Load_error(Sel_src_name, 949);
    return 0;
  }
  pHed = pBuf + Get_le32(pBuf);
  pEm->pSeq_t_ptr = (ulong *)(Mem + Get_le32(pHed));
  pEm->pKan_t_ptr = (ulong *)(Mem + Get_le32(pHed + 4));
  pEm->Clut = Clut;
  pEm->Tpage = Tpage;
  pEm->pTmd = (ulong)(Mem + Get_le32(pHed + 8));
  Old_clut = G.Cclut;
  Old_tpage = G.Ctpage;
  G.Cclut = Clut;
  G.Ctpage = Tpage;
  Mapping_tim(Mem + Get_le32(pHed + 0xc));
  Gxt_tpage_pos_get(pEm->Tpage, &W, &H);
  Gxt_vram_load_ofs((long)(Mem + Get_le32(pHed + 0xc)), 0, 0, (ushort)W, (ushort)H, 1, 1, (short)(pEm->Clut << 6));
  Mapping_tmd(1, (ulong)pEm->pTmd, (uchar)Tpage, (uchar)Clut);
  pEm->pTmd += 0xc;
  pEm->pTmd2 = pEm->pTmd + 0x1c;
  pBuf = Mem + Get_le32(pHed + 0xc);
  if (pEm->Id == 14) {
    Aida = pBuf;
    pBuf += 0x2800;
  }
  Mem = pBuf;
  pBuf = (uchar *)PartsWork_set(pEm, (ulong)pBuf);
  G.pPl_emd_top = (PARTS_W *)pBuf;
  pBuf = (uchar *)PartsWork_link(pEm, (ulong)pBuf, pEm->pKan_t_ptr, 1);
  if (pEm->Id == 14) {
    Aida_Jh_init(pEm, (ulong)Aida);
    pEm->pSin_parts_ptr->Be_flg |= PARTS_HIDE;
  }
  pEm->Parts0_pos_y = 0x1000;
#ifdef CLAIRE
  Sel_plw_name[Sel_work.Cursor][2] = '1';
  if (!Snd_file_load(Sel_plw_name[Sel_work.Cursor], pBuf, 0x20)) {
#else
  Sel_plw_name[Sel_work.Cursor][2] = '0';
  if (!Snd_file_load(Sel_plw_name[Sel_work.Cursor], pBuf, 8)) {
#endif
    Load_error(Sel_src_name, 869);
  } else {
    pW = pBuf + Get_le32(pBuf);
    X = ((pEm->Tpage - 0x10) << 6) + 100;
    Y = 0x1e0;
    a = 0xf0;
    b = pEm->Clut + 0x1e1;
    c = GetClut(a, b);
    Gxt_vram_load_pos((long)(pBuf + Get_le32(pW + 0xc)), 0, 0, (ushort)X, (ushort)Y, 1, 1, c);
    Mapping_tmd(0x10, (ulong)(pBuf + Get_le32(pW + 8)), pEm->Tpage, pEm->Clut);
  }
  if (pCtcb->Stop) {
    return 0;
  }
  return pBuf;
}

static void Sel_bg_load(void) {
  if (!Adt_load(Sel_bg_name, BG_ADR, 4)) {
    Load_error(Sel_src_name, 1070);
    return;
  }
  ((ulong *)BG_ADR)[0] = 0x10000000;
  ((ulong *)BG_ADR)[1] = 0x2000000;
  ((ulong *)BG_ADR)[2] = Swap32(0x2580c);
  ((ulong *)BG_ADR)[3] = 0;
  ((ulong *)BG_ADR)[4] = Swap32(0xf00140);
  if (!Tera_tex_load(0xbb, BG_ADR, 1, 0)) {
    DEBUG_MES("Texture load error\n");
  }
  Bg_tex_mode = 0;
  if (!Snd_file_load(Sel_item_name, BG_ADR, 4)) {
    Load_error(Sel_src_name, 1091);
    return;
  }
  if (!Tera_tex_load(0x19, BG_ADR, 1, -0x7a0)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Snd_file_load(Sel_win_name, BG_ADR, 4)) {
    Load_error(Sel_src_name, 1105);
    return;
  }
  if (!Tera_tex_load(0x18, BG_ADR, 1, -0x7e0)) {
    DEBUG_MES("Texture load error\n");
  }
}

static void Sel_leon_init(ENEMY_WORK *pEm) {
  PARTS_W *p;

  pEm->Atd[0].Ofs_y = -0x546;
  pEm->Atd[0].At_w = 0x15e;
  pEm->Atd[0].At_h = 0x546;
  pEm->Atd[0].At_d = 0x15e;
  pEm->Atd[0].W = 0x15e;
  pEm->Atd[0].D = 0x15e;
  p = &pEm->pSin_parts_ptr[15];
  p[0].Pos_x = -0x28;
  p[0].Pos_y = -0x170;
  p[0].Pos_z = 0;
  p[0].Free[0] = 0;
  p[0].Free[1] = 0;
  p[0].Cdir_y = 0;
  p[0].Be_flg |= PARTS_DETACH | PARTS_ON;
  p[1].Pos_x = -0x30;
  p[1].Pos_y = -0x20;
  p[1].Pos_z = 0;
  p[1].Free[0] = 0;
  p[1].Free[1] = 0;
  p[1].Cdir_y = 0;
  p[1].Be_flg |= PARTS_DETACH | PARTS_ON;
  p[2].Pos_x = -0x5b;
  p[2].Pos_y = 0x61;
  p[2].Pos_z = 0;
  p[2].Free[0] = 0;
  p[2].Free[1] = 0;
  p[2].Cdir_y = 0;
  p[2].Be_flg |= PARTS_DETACH | PARTS_ON;
  p[3].Pos_x = -1;
  p[3].Pos_y = 0x7f;
  p[3].Pos_z = 0;
  p[3].Free[0] = 0;
  p[3].Free[1] = 0;
  p[3].Cdir_y = 0;
  p[3].Be_flg |= PARTS_DETACH | PARTS_ON;
  p += 4;
  p->Be_flg = PARTS_ON;
  p->pSuper = &pEm->pSin_parts_ptr[11].Workm;
  p->pOya_parts = (ulong *)&pEm->pSin_parts_ptr->Pos_x;
  p->Pos_x = 0x40;
  p->Pos_y = 0x3c0;
  p->Pos_z = 0;
  p->Timer3 = 0xff;
}

static void Sel_model_init(ENEMY_WORK *pEm, long No) {
  PARTS_W *p;
  PARTS_W *pS;
  PARTS_W *pP;

  No = No;
  No = No;
  No = No;
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  pEm->pEnemy_ptr = pEm;
  pEm->pEnemy_neck = (ulong *)pEm;
  pP = &pEm->pSin_parts_ptr[8];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 8;
  pP->Free[0] = 0;
  pP->Free[1] = 0;
  pP->Free[2] = 0x60;
  pP->Free[3] = 0x60;
  pP->Free[4] = 0x200;
  pP->Free[5] = 0x138;
  if (pEm->Id == 1) {
    Sel_leon_init(pEm);
  }
  if (pEm->Id == 14) {
    pEm->Atd[0].Ofs_y = -0x546;
    pEm->Atd[0].At_w = 0x15e;
    pEm->Atd[0].At_h = 0x546;
    pEm->Atd[0].At_d = 0x15e;
    pEm->Atd[0].W = 0x15e;
    pEm->Atd[0].D = 0x15e;
    p = &pEm->pSin_parts_ptr[15];
    pS = pEm->pSin_parts_ptr;
    p->Be_flg = 0;
    p->pSuper = &pS->Workm;
    p->pOya_parts = (ulong *)pS;
    p->Pos_x = 0x42;
    p->Pos_y = -0x28e;
    p->Pos_z = 0;
    p->Cdir_x = 0;
    p->Cdir_y = 0;
    p->Cdir_z = 0;
    p->Free[0] = 0;
    p->Free[1] = 0;
  }
  pEm->Pos_x = Sel_model_tbl[No].x;
  pEm->Pos_y = Sel_model_tbl[No].y;
  pEm->Pos_z = Sel_model_tbl[No].z;
  pEm->Cdir_x = Sel_model_tbl[No].Rx;
  pEm->Cdir_y = Sel_model_tbl[No].Ry;
  pEm->Cdir_z = Sel_model_tbl[No].Rz;
  pEm->Routine_0 = No;
  pEm->Routine_1 = 0;
  pEm->Routine_2 = 0;
  switch (No) {
    case 0:
      pEm->L_pl = 0x800;
      pEm->L_spl = 0x800;
      break;
    case 1:
      pEm->L_pl = 0x400;
      pEm->L_spl = 0x400;
      break;
    case 2:
      pEm->L_pl = 0;
      pEm->L_spl = 0;
      break;
    case 3:
      pEm->L_pl = 0xc00;
      pEm->L_spl = 0xc00;
      break;
  }
  pEm->Spd_y = 0;
  pEm->Fpos_y = Sel_dir_tbl[1][No];
  *(ulong *)&pEm->Move_no = Swap32(0);
}

static void Sel_select(void) {
  SEL_WORK *pS;

  pS = &Sel_work;
  if (!(pS->Lock & 1)) {
    if ((G.Key_trg & KEY_CONFIRM) || (G.Padd_trg & PADD_START)) {
      pS->Routine = 3;
      Snd_se_stad(0x4060000, 0);
      return;
    }
    if ((G.Padd1 & (PADD_LEFT | PADD_RIGHT)) != (PADD_LEFT | PADD_RIGHT)) {
      if (G.Padd1 & PADD_LEFT) {
        if (!(pS->Cursor == 1 && (pS->Lock & 2)) && !(pS->Cursor == 0 && (pS->Lock & 4))) {
          if (--pS->Cursor < 0) {
            pS->Cursor = 3;
          }
          Sel_turn_set();
          Snd_se_stad(0x4040000, 0);
        }
      } else if (G.Padd1 & PADD_RIGHT) {
        if (!(pS->Cursor == 2 && (pS->Lock & 4))) {
          if (++pS->Cursor > 3) {
            pS->Cursor = 0;
          }
          Sel_turn_set();
          Snd_se_stad(0x4040000, 0);
        }
      }
    }
  }
  Sel_turn();
}

static void Sel_decide(void) {
  SEL_WORK *pS;
  ENEMY_WORK *pEm;

  pS = &Sel_work;
  switch (pCtcb->Sub_rtn) {
    default:
      pEm = G.pEnemy[pS->Cursor];
      if (pS->Cursor) {
        *(ulong *)&pEm->Move_no = Swap32(2);
        pEm->Routine_2 = 3;
      } else {
        *(ulong *)&pEm->Move_no = Swap32(1);
        pEm->Routine_2 = 1;
      }
      Fade_set(0x100, -0x400, 7, 1);
      pCtcb->Sub_rtn = 1;
    case 1:
      if (!Fade_status(0)) {
        Sel_anim();
        Sel_move();
        Sel_text();
        Task_sleep(1);
        return;
      }
      Fade_set(0x200, 0xc00, 7, 1);
      pS->Routine = 4;
      pCtcb->Sub_rtn = 0;
  }
}

static void Sel_draw(void) {
  SEL_WORK *pS;
  ulong i;
  SPRT *p;
  long Col;

  pS = &Sel_work;
  Col = 0xff;
  Tera_fill_set(4, 1, 320.0f, 480.0f, 11.0f, 0x280, 0x18, 0, 1.0f, 1, 1, 1);
  for (i = 0; i < 8; i++) {
    p = &pS->Spr[i][G.Cbuf_id];
    p->r0 = p->g0 = p->b0 = 0x80;
    p->code = 0;
    p->clut = 0;
    Spr_sprt_put(p, 0x18, 0xc, 0x7820);
  }
  if (Sel_work.Routine < 3) {
    if (pS->Lock & 1) {
      pS->Blink_dir = pS->Blink = 0;
    } else {
      if (pS->Blink_dir == 0) {
        pS->Blink += 8;
        if (pS->Blink == 0x80) {
          pS->Blink_dir = 1 - pS->Blink_dir;
        }
      } else {
        pS->Blink -= 8;
        if (pS->Blink == 0) {
          pS->Blink_dir = 1 - pS->Blink_dir;
        }
      }
      for (i = 8; i < 10; i++) {
        if (i == 8) {
          if (Sel_work.Cursor == 1 && (pS->Lock & 2)) {
            continue;
          }
          if (Sel_work.Cursor == 0 && (pS->Lock & 4)) {
            continue;
          }
        } else {
          if (Sel_work.Cursor == 2 && (pS->Lock & 4)) {
            continue;
          }
        }
        p = &pS->Spr[i][G.Cbuf_id];
        p->r0 = p->g0 = p->b0 = pS->Blink;
        p->x0 = Sel_cursor_x_tbl[pS->Cursor][i - 8];
        p->code = 2;
        p->clut = 0;
        p->tag = 1;
        Spr_sprt_put(p, 0x18, 0xc, 0x7820);
      }
    }
  }
  Sel_draw_item(pS);
}

static void Sel_draw_item(SEL_WORK *pS) {
  SPRT *p;
  uchar *pT;
  uchar i;

  pT = Sel_item_no_tbl[pS->Cursor];
  for (i = 12; i < 18; i++) {
    if (pT[i - 12] != 0xff) {
      p = &pS->Spr[i][G.Cbuf_id];
      p->r0 = p->g0 = p->b0 = 0x80;
      p->w = Sel_item_tbl[pT[i - 12]].w;
      p->h = Sel_item_tbl[pT[i - 12]].h;
      p->u0 = Sel_item_tbl[pT[i - 12]].u;
      p->v0 = Sel_item_tbl[pT[i - 12]].v;
      p->code = 0;
      p->clut = 0;
      Spr_sprt_put(p, 0x19, 0xa, 0x7860);
    }
  }
}

static void Sel_exit(void) {
  Snd_bgm_fade_ON(0x1e, 0x18);
  Snd_sys_init2();
  G.Player_Id = Sel_model_tbl[Sel_work.Cursor].Id;
  Bg_set_mode(2, 0);
  Bg_set_mode(1, 0);
  Main.Scrl_type = 0;
  Spr_tex_free(0x18);
  Spr_tex_free(0x19);
  Task_signal(0);
  Task_exit();
}

static void Sel_light0(ENEMY_WORK *pEm, SEL_LIGHT *pL) {
  if (pEm->Routine_0 == Sel_work.Cursor) {
    pL->Rtn = 1;
  }
}

static void Sel_light1(ENEMY_WORK *pEm, SEL_LIGHT *pL) {
  if (pEm->Routine_0 != Sel_work.Cursor) {
    pL->Rtn = 3;
  } else if (pL->r <= 0xdc) {
    pL->r += 0x14;
    pL->g += 0x14;
    pL->b += 0x14;
  } else {
    pL->Rtn = 2;
  }
}

static void Sel_light2(ENEMY_WORK *pEm, SEL_LIGHT *pL) {
  if (pEm->Routine_0 != Sel_work.Cursor) {
    pL->Rtn = 3;
  } else {
    (void)0;
  }
}

static void Sel_light3(ENEMY_WORK *pEm, SEL_LIGHT *pL) {
  if (pEm->Routine_0 == Sel_work.Cursor) {
    pL->Rtn = 1;
  } else if (pL->r != 0) {
    pL->r -= 0x14;
    pL->g -= 0x14;
    pL->b -= 0x14;
  } else {
    pL->Rtn = 0;
  }
}

static void Sel_light_init(ENEMY_WORK *pEm) {
  SEL_LIGHT *pL;

  pL = &Sel_light[pEm->Routine_0];
  pL->Rtn = 0;
  pL->On = 1;
  pL->Dist = 0x1f40;
  pL->r = 0;
  pL->g = 0;
  pL->b = 0;
  pL->x = Sel_model_tbl[pEm->Routine_0].x + 0x4b0;
  pL->y = Sel_model_tbl[pEm->Routine_0].y - 0x3e8;
  pL->z = Sel_model_tbl[pEm->Routine_0].z;
}

static void Sel_move(void) {
  MATRIX M2;
  MATRIX M1;
  VECTOR V;
  VECTOR N;
  SEL_COL Col;
  ulong Attr;
  ulong Rgb;
  ulong Tmd2;
  ulong Tmd;
  ENEMY_WORK *pEm;
  ulong i;
  SEL_LIGHT *pL;
  long *pT;
  SEL_LIGHT *pL2;
  long d;
  ulong No;
  MATRIX *pM2;
  MATRIX *pM1;
  SEL_LIGHT *pL3;
  PARTS_W *pP;
  PARTS_W *pP2;
  PARTS_W *pP3;
  SEL_CAMERA *pC;
  uchar n;

  pEm = G.pEnemy[0];
  for (i = 0; i < 4; i++) {
    G.pEm = pEm;
    pL = &Sel_light[pEm->Routine_0];
    Sel_light_tbl[pL->Rtn](pEm, pL);
    pL->x = pEm->Pos_x + 0x4b0;
    pL->y = pEm->Pos_y - 0x3e8;
    pL->z = pEm->Pos_z;
    pT = pEm->pSin_parts_ptr->Workm.t;
    pL2 = &Sel_light[pEm->Routine_0];
    V.vx = (pT[0] - pL2->x) >> 4;
    V.vy = (pT[1] - pL2->y) >> 4;
    V.vz = (pT[2] - pL2->z) >> 4;
    d = (pL2->Dist >> 4) - SquareRoot0(V.vx * V.vx + V.vz * V.vz);
    if (d < 0) {
      d = 0;
    }
    if (pL2->Dist) {
      Col.r = pL2->r * d / (pL2->Dist >> 4);
      Col.g = pL2->g * d / (pL2->Dist >> 4);
      Col.b = pL2->b * d / (pL2->Dist >> 4);
    } else {
      *(ulong *)&Col = 0;
    }
    No = pEm->Routine_0;
    pL3 = &Sel_light[No];
    pM1 = &Sel_light_mtx[No];
    pM2 = &Sel_color_mtx[No];
    VectorNormal(&V, &N);
    pM1->m[0][0] = pL3->On * (N.vx * -1);
    pM1->m[0][1] = pL3->On * (N.vy * -1);
    pM1->m[0][2] = pL3->On * (N.vz * -1);
    pM2->m[0][0] = Col.r << 4;
    pM2->m[1][0] = Col.g << 4;
    pM2->m[2][0] = Col.b << 4;
    Ambient_scale_set(0x40, 0x40, 0x40);
    SetColorMatrix(&Sel_color_mtx[pEm->Routine_0]);
    LIGHTMATRIX = Sel_light_mtx[pEm->Routine_0];
    COLORMATRIX = Sel_color_mtx[pEm->Routine_0];
    COLORMATRIX.t[0] = COLORMATRIX.t[1] = COLORMATRIX.t[2] = 0;
    Light_mtx_save(pEm->Work_no);
    G.Player_pSin_parts_ptr = pEm->pSin_parts_ptr;
    G.Player_M = *(MATRIX *)pEm->M;
    if (pEm->Id == 1) {
      Op_PartsSort05(pEm);
    } else if (pEm->Id == 14) {
      pP = pEm->pSin_parts_ptr;
      RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
      CompM((MATRIX *)pEm->M, (MATRIX *)pP[0].M, &pP[0].Workm);
      CompM(&pP[0].Workm, (MATRIX *)pP[1].M, &pP[1].Workm);
      CompM(&pP[1].Workm, (MATRIX *)pP[2].M, &pP[2].Workm);
      CompM(&pP[1].Workm, (MATRIX *)pP[5].M, &pP[5].Workm);
      CompM(&pP[0].Workm, (MATRIX *)pP[9].M, &pP[9].Workm);
      CompM(&pP[0].Workm, (MATRIX *)pP[12].M, &pP[12].Workm);
      MulJh(pEm, pP, Aida_jh0_head);
      MulJh(pEm, pP, Aida_jh1_head);
      MulJh(pEm, pP, Aida_jh2_head);
      MulJh(pEm, pP, Aida_jh4_head);
      MulJh(pEm, pP, Aida_jh5_head);
      pP2 = pEm->pSin_parts_ptr;
      SetColorMatrix(&COLORMATRIX);
      CompM(&GsWSMATRIX, &pP2->Workm, &M1);
      CompM(&LIGHTMATRIX, &pP2->Workm, &M2);
      SetRotMatrix(&M1);
      SetTransMatrix(&M1);
      SetLightMatrix(&M2);
      pP2 = pEm->pSin_parts_ptr;
      Tmd = pP2->pTmd;
      Tmd2 = pP2->pTmd2;
      Attr = pP2->Attribute;
      Rgb = pP2->Poly_rgb;
      pP2->Be_flg |= 4;
    }
    pP3 = pEm->pSin_parts_ptr;
    pC = &Sel_camera;
    Sys_work.Draw_flg |= 0x10;
    RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
    Set_view(pC->Vp, pC->Vr);
    Camera_pos_set(0, pC->Vp, pC->Vr);
    SetGeomScreen(300);
    Camera_fov_set(0, 0x2b);
    n = pEm->Parts_num;
    do {
      if (pP3->Be_flg & PARTS_ON) {
        ko_joint_trans2(pEm, pP3, pP3->Be_flg, &pP3->Workm);
      }
      pP3++;
    } while (--n != 0);
    pEm++;
  }
  Sel_draw();
}

static void Sel_anim(void) {
  ENEMY_WORK *pEm;
  ulong i;

  pEm = G.pEnemy[0];
  for (i = 0; i < 4; i++) {
    G.pEm = pEm;
    switch (pEm->Id) {
      case 0:
        switch (pEm->Routine_2) {
          case 0:
            *(ulong *)&pEm->Move_no = Swap32(0);
            pEm->Timer0 = 0;
            pEm->Routine_2 = 1;
          case 1:
            if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              *(ulong *)&pEm->Move_no = Swap32(1);
              pEm->Routine_2 = 2;
            }
            break;
          case 2:
            (ulong)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
            break;
          case 3:
            if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              pEm->Routine_2 = 4;
            }
            break;
          case 4:
            break;
        }
        break;
      case 1:
        switch (pEm->Routine_2) {
          case 0:
            *(ulong *)&pEm->Move_no = Swap32(0);
            pEm->Timer0 = 0;
            pEm->Routine_2 = 1;
          case 1:
            if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              *(ulong *)&pEm->Move_no = Swap32(1);
              pEm->Routine_2 = 2;
            }
            break;
          case 2:
            (ulong)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
            break;
          case 3:
            if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              pEm->Routine_2 = 4;
            }
            break;
          case 4:
            break;
        }
        break;
      case 14:
        switch (pEm->Routine_2) {
          case 0:
            (ulong)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
            break;
          case 1:
            if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              pEm->Routine_2 = 2;
            }
            break;
          case 2:
            break;
        }
        break;
      case 11:
        switch (pEm->Routine_2) {
          case 0:
            *(ulong *)&pEm->Move_no = Swap32(0);
            pEm->Timer0 = 0;
            pEm->Routine_2 = 1;
          case 1:
            if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              *(ulong *)&pEm->Move_no = Swap32(1);
              pEm->Routine_2 = 2;
            }
            break;
          case 2:
            (ulong)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200);
            break;
          case 3:
            if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x200)) {
              pEm->Routine_2 = 4;
            }
            break;
          case 4:
            break;
        }
        break;
    }
    pEm++;
  }
}

static void Sel_fade_in(void) {
  if (Fade_status(0)) {
    Fade_set(0x200, 0, 7, 1);
    Sel_work.Routine = 2;
    Fade_off(0);
  }
}

static void Sel_fade_out(void) {
  if (Fade_status(0)) {
    Fade_set(0x200, 0, 7, 1);
    Fade_adjust(0, 0x7fff, -0x100, 0);
    Sel_work.Routine = 5;
  }
}

static void Sel_turn_set(void) {
  ENEMY_WORK *pEm;
  ulong i;

  pEm = G.pEnemy[0];
  for (i = 0; i < 4; i++) {
    pEm->L_spl = Sel_turn_tbl[Sel_work.Cursor][i];
    pEm->Fpos_y = Sel_dir_tbl[Sel_work.Cursor][i];
    pEm->Spd_y = 0;
    pEm++;
  }
  Sel_work.Lock |= 1;
  Sel_work.Text_rtn = 0;
}

static void Sel_turn(void) {
  ENEMY_WORK *pEm;
  ulong i;

  pEm = G.pEnemy[0];
  for (i = 0; i < 4; i++) {
    if (pEm->L_pl == pEm->L_spl) {
      if (pEm->L_pl == 0x1000) {
        pEm->L_pl = 0;
        pEm->L_spl = 0;
      }
      Sel_work.Lock &= ~1;
    } else {
      if (pEm->L_pl >= 0xc00 && pEm->L_spl == 0) {
        pEm->L_spl = 0x1000;
      }
      if (pEm->L_pl == 0 && pEm->L_spl >= 0xc00) {
        pEm->L_pl = 0x1000;
      }
      if (pEm->L_pl < pEm->L_spl) {
        pEm->L_pl += 0x40;
      } else {
        pEm->L_pl -= 0x40;
      }
      pEm->Pos_x = rsin(pEm->L_pl) * 0x8ca >> 12;
      pEm->Pos_z = rcos(pEm->L_pl) * 0x8ca >> 12;
    }
    if ((short)pEm->Cdir_y == pEm->Fpos_y) {
      if (pEm->Cdir_y == 0x1000) {
        pEm->Cdir_y = 0;
        pEm->Fpos_y = 0;
      }
      pEm->Spd_y = 0;
      pEm++;
      continue;
    }
    if (pEm->Fpos_y == 0 && pEm->Cdir_y > 0xbb8) {
      pEm->Fpos_y = 0x1000;
    }
    if (pEm->Cdir_y == 0 && pEm->Fpos_y > 0xbb8) {
      pEm->Cdir_y = 0x1000;
    }
    if (pEm->Spd_y == 0) {
      pEm->Spd_y = (pEm->Fpos_y - pEm->Cdir_y) / 16;
    }
    pEm->Cdir_y += pEm->Spd_y;
    pEm++;
  }
}

static long Sel_text_put(ulong One, uchar *pStr, ulong *pDone) {
  SEL_TEXT *pT;
  uchar *pC;
  uchar Put;

  pT = pSel_text;
  if (*pDone) {
    return 0;
  }
  if (pT->pSrc != pStr) {
    pT->pSrc = pStr;
    pT->pCur = pStr;
    pT->Wait = 1;
  }
  if (--pT->Wait) {
    return 0;
  }
  pT->Wait = One;
  Put = 0;
  while (*pT->pCur) {
    switch (*pT->pCur) {
      case ']':
        pT->Col = 0;
        pT->Line++;
        break;
      case '[':
        pT->Wait = (*++pT->pCur - '0') * 100;
        pT->Wait += (*++pT->pCur - '0') * 10;
        pT->Wait += *++pT->pCur - '0';
        pT->pCur++;
        return 0;
      case '|':
        pT->Color = *++pT->pCur - '0';
        break;
      default:
        pC = &pT->Chr[pT->Line][pT->Col];
        *pC = *pT->pCur;
        pC = &pT->Attr[pT->Line][pT->Col];
        *pC = pT->Color;
        pT->Blink = 0x10;
        pT->Col++;
        Put = 1;
        break;
    }
    if (pT->Col >= 20) {
      pT->Col = 0;
      pT->Line++;
    }
    Snd_se_stad(0x4100000, 0);
    pT->pCur++;
    if (One && Put) {
      return 0;
    }
  }
  pT->pSrc = 0;
  *pDone = 1;
  return 1;
}

SEL_SPR_TBL Sel_spr_tbl[12] = {
  { 0x0, 0x8, 0x100, 0x18, 0x00, 0x78, 0, 1 },
  { 0x100, 0x8, 0x40, 0x18, 0x00, 0x90, 0, 1 },
  { 0x0, 0x9a, 0x100, 0x50, 0x00, 0xb0, 0, 1 },
  { 0x100, 0x9a, 0x40, 0x18, 0x40, 0x90, 0, 1 },
  { 0x0, 0x97, 0x100, 0x9, 0x00, 0xb0, 0, 1 },
  { 0x100, 0x97, 0x40, 0x9, 0x40, 0x90, 0, 1 },
  { 0x100, 0xb2, 0x40, 0x18, 0x80, 0x90, 0, 1 },
  { 0x100, 0xca, 0x40, 0x20, 0xc0, 0x90, 0, 1 },
  { 0x28, 0x73, 0xa, 0x14, 0xf0, 0x1e, 1, 2 },
  { 0xaa, 0x73, 0xa, 0x14, 0xf0, 0x32, 1, 2 },
  { 0x0, 0xe0, 0xa0, 0x12, 0x00, 0x78, 0, 1 },
  { 0xa0, 0xe0, 0xa0, 0x12, 0x00, 0x78, 0, 1 },
};
SEL_MODEL_TBL Sel_model_tbl[4] = {
  { 0x0, 0x0, -0x8ca, 0x0, 0x0, 0x0, 14, 0 },
  { 0x8ca, 0x0, 0x0, 0x0, 0xe00, 0x0, 0, 0 },
  { 0x0, 0x0, 0x8ca, 0x0, 0xf40, 0x0, 1, 0 },
  { -0x8ca, 0x0, 0x0, 0x0, 0x800, 0x0, 11, 0 },
};
SEL_CHR Sel_chr_tbl[0xA1] = {
  { 0x0, 0xfff8, 0x8000a, 0xe0, 0x0a, 0x0, 0x00, 0x02, 0x80, 0x00 },
  { 0xe, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x16, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x1e, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x26, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x2e, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x36, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x3e, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x46, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x4e, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x56, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x5e, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x66, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x6e, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x76, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x7e, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x86, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x8e, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x96, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x9e, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xa6, 0x96, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xe, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x16, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x1e, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x26, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x2e, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x36, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x3e, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x46, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x4e, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x56, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x5e, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x66, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x6e, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x76, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x7e, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x86, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x8e, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x96, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x9e, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xa6, 0xa2, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xe, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x16, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x1e, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x26, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x2e, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x36, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x3e, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x46, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x4e, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x56, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x5e, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x66, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x6e, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x76, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x7e, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x86, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x8e, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x96, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x9e, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xa6, 0xac, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xe, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x16, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x1e, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x26, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x2e, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x36, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x3e, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x46, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x4e, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x56, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x5e, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x66, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x6e, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x76, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x7e, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x86, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x8e, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x96, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x9e, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xa6, 0xb6, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xe, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x16, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x1e, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x26, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x2e, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x36, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x3e, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x46, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x4e, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x56, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x5e, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x66, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x6e, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x76, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x7e, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x86, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x8e, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x96, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x9e, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xa6, 0xc0, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xe, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x16, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x1e, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x26, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x2e, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x36, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x3e, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x46, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x4e, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x56, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x5e, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x66, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x6e, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x76, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x7e, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x86, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x8e, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x96, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x9e, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xa6, 0xca, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xe, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x16, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x1e, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x26, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x2e, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x36, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x3e, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x46, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x4e, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x56, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x5e, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x66, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x6e, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x76, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x7e, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x86, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x8e, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x96, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x9e, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xa6, 0xd4, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xe, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x16, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x1e, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x26, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x2e, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x36, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x3e, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x46, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x4e, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x56, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x5e, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x66, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x6e, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x76, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x7e, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x86, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x8e, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x96, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0x9e, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
  { 0xa6, 0xde, 0x8000a, 0x00, 0x00, 0x0, 0x01, 0x02, 0x80, 0x00 },
};
char Sel_mes_tbl[4][7][0x1E] = {
  {
    "Ada Wong]",
    "[007Colt.S.A.A.]",
    "[005MAC11]",
    "[005Bow Gun]",
    "[005Ink Ribbon]",
    "[005Mixed Herb",
    " ",
  },
  {
    "Leon S.Kennedy]",
    "[007H&K VP70.]",
    "[005Reminton M1100-P.]",
    "[005Desert Eagle 50A.E.]",
    "[005Ink Ribbon]",
    "[005F.Aid Spray]",
    "[005Blue Herb",
  },
  {
    "Claire Redfield]",
    "[007M79 Grenade Launcher",
    "[005Grenade Flame Rounds",
    "[005Grenade Acid Rounds]",
    "[005Ink Ribbon]",
    "[005F.Aid Spray]",
    "[005Blue Herb",
  },
  {
    "Chris Redfield]",
    "[007Beretta-M92FS.]",
    "[005Remington M1100.]",
    "[005Rocket Launcher]",
    "[005Ink Ribbon]",
    "[005F.Aid Spray",
    " ",
  },
};
MATRIX Sel_light_mtx[4] = {
  { { { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 } }, { 0x0, 0x0, 0x0 } },
  { { { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 } }, { 0x0, 0x0, 0x0 } },
  { { { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 } }, { 0x0, 0x0, 0x0 } },
  { { { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 } }, { 0x0, 0x0, 0x0 } },
};
MATRIX Sel_color_mtx[4] = {
  { { { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 } }, { 0x0, 0x0, 0x0 } },
  { { { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 } }, { 0x0, 0x0, 0x0 } },
  { { { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 } }, { 0x0, 0x0, 0x0 } },
  { { { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 }, { 0x0, 0x0, 0x0 } }, { 0x0, 0x0, 0x0 } },
};
ulong Sel_turn_tbl[4][4] = {
  { 0x400, 0x0, 0xc00, 0x800 },
  { 0x800, 0x400, 0x0, 0xc00 },
  { 0xc00, 0x800, 0x400, 0x0 },
  { 0x0, 0xc00, 0x800, 0x400 },
};
short Sel_dir_tbl[4][4] = {
  { 0xe00, 0xf40, 0x800, 0x0 },
  { 0x0, 0xe00, 0xf40, 0x800 },
  { 0x800, 0x0, 0xe00, 0xf40 },
  { 0xf40, 0x800, 0x0, 0xe00 },
};
SEL_ITEM_TBL Sel_item_tbl[16] = {
  { 0x28, 0x1e, 0x00, 0x1e },
  { 0x50, 0x1e, 0x28, 0x1e },
  { 0x28, 0x1e, 0x78, 0x1e },
  { 0x28, 0x1e, 0xa0, 0x1e },
  { 0x28, 0x1e, 0xc8, 0x1e },
  { 0x28, 0x1e, 0x00, 0x3c },
  { 0x28, 0x1e, 0x28, 0x3c },
  { 0x28, 0x1e, 0x50, 0x3c },
  { 0x28, 0x1e, 0x78, 0x3c },
  { 0x28, 0x1e, 0xa0, 0x3c },
  { 0x28, 0x1e, 0xc8, 0x3c },
  { 0x28, 0x1e, 0x00, 0x5a },
  { 0x28, 0x1e, 0x28, 0x5a },
  { 0x50, 0x1e, 0x50, 0x5a },
  { 0x28, 0x1e, 0xa0, 0x5a },
  { 0x28, 0x1e, 0xc8, 0x5a },
};
SEL_POS Sel_item_pos_tbl[6] = {
  { 0xb8, 0xa8 },
  { 0xe0, 0xa8 },
  { 0x108, 0xa8 },
  { 0xb8, 0xc6 },
  { 0xe0, 0xc6 },
  { 0x108, 0xc6 },
};
short Sel_cursor_x_tbl[4][2] = {
  { 0x41, 0x9b },
  { 0x28, 0xaa },
  { 0x3c, 0xa0 },
  { 0x28, 0xaa },
};
uchar Sel_item_no_tbl[4][6] = {
  { 0x04, 0x0d, 0xff, 0x06, 0x0c, 0x0f },
  { 0x00, 0x05, 0x07, 0x0c, 0x0b, 0x0e },
  { 0x03, 0x09, 0x0a, 0x0c, 0x0b, 0x0e },
  { 0x08, 0x02, 0x0c, 0x01, 0xff, 0x0b },
};
uchar Sel_pld_name[0x28] = "pl0/pld/pl00ch.pld";
char Sel_plw_name[4][0x28] = {
  "pl0/pld/pl0ew0d.plw",
  "pl0/pld/pl00w02.plw",
  "pl0/pld/pl01w09.plw",
  "pl0/pld/pl0bw08.plw",
};
void (*Sel_rtn_tbl[6])(void) = {
  Sel_init,
  Sel_fade_in,
  Sel_select,
  Sel_decide,
  Sel_fade_out,
  Sel_exit,
};
char Sel_src_name[] = "select.c";
char Sel_bg_name[] = "common/datu/select_b.adt";
char Sel_item_name[] = "common/datu/select_i.tim";
char Sel_win_name[] = "common/datu/select_w.tim";
void (*Sel_light_tbl[4])(ENEMY_WORK *pEm, SEL_LIGHT *pL) = {
  Sel_light0,
  Sel_light1,
  Sel_light2,
  Sel_light3,
};

#pragma cplusplus on
extern "C" {
SEL_WORK Sel_work;
SEL_TEXT *pSel_text;
SEL_CAMERA Sel_camera;
SEL_LIGHT Sel_light[4];
ulong Sel_text_done;
}
#pragma cplusplus off

static void Sel_text(void) {
  SEL_WORK *pS;
  SEL_TEXT *pT;
  ulong i;
  SEL_CHR *pSrc;
  SEL_CHR *pD;

  pS = &Sel_work;
  switch (pS->Text_rtn) {
    case 0:
      pT = pSel_text;
      Sel_text_clr();
      for (i = 0; i < 0x8d; i++) {
        pSrc = &Sel_chr_tbl[i];
        pD = &pT->Chr_spr[i];
        *(ulong *)&pD->x = *(ulong *)&pSrc->x;
        pD->y += 8;
        pD->Wh = pSrc->Wh;
        *(ulong *)&pD->u = Swap32(*(ulong *)&pSrc->u + (GetClut(0, 0x1ef) << 16));
        *(ulong *)&pD->c0 = Swap32(pSrc->c0 + (pSrc->c1 << 8) + (pSrc->c2 << 16) + (pSrc->On << 24));
      }
      pT->Blink = 0;
      Sel_text_done = 0;
      pS->Text_rtn = 1;
      break;
    case 1:
      Sel_text_put(1, (uchar *)Sel_mes_tbl[pS->Cursor][0], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 2;
      }
      break;
    case 2:
      Sel_text_put(1, (uchar *)Sel_mes_tbl[pS->Cursor][1], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 3;
      }
      break;
    case 3:
      Sel_text_put(1, (uchar *)Sel_mes_tbl[pS->Cursor][2], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 4;
      }
      break;
    case 4:
      Sel_text_put(1, (uchar *)Sel_mes_tbl[pS->Cursor][3], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 5;
      }
      break;
    case 5:
      Sel_text_put(1, (uchar *)Sel_mes_tbl[pS->Cursor][4], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 6;
      }
      break;
    case 6:
      Sel_text_put(1, (uchar *)Sel_mes_tbl[pS->Cursor][5], &Sel_text_done);
      if (Sel_text_done) {
        if (pS->Cursor == 3 || pS->Cursor == 0) {
          pS->Text_rtn = 8;
        } else {
          pS->Text_rtn = 7;
        }
      }
      break;
    case 7:
      Sel_text_put(1, (uchar *)Sel_mes_tbl[pS->Cursor][6], &Sel_text_done);
      if (Sel_text_done) {
        pS->Text_rtn = 8;
      }
      break;
    case 8:
      break;
  }
  if (Sel_text_done) {
    Sel_text_done = 0;
  }
  Sel_text_spr(1);
  Sel_text_draw(0x8d);
}

static void Sel_text_clr(void) {
  SEL_TEXT *pT;
  uchar *pC;
  uchar *pA;
  ulong i;

  pT = pSel_text;
  pC = pT->Chr[0];
  pA = pT->Attr[0];
  for (i = 0; i < 0x8c; i++) {
    *pC++ = ' ';
    *pA++ = 0;
  }
  pT->Color = 0;
  pT->Col = pT->Line = 0;
}

static void Sel_text_spr(ulong Flg) {
  SEL_TEXT *pT;
  uchar *pC;
  uchar *pA;
  SEL_CHR *p;
  SEL_CHR *pEnd;
  ushort c;

  pT = pSel_text;
  pC = pSel_text->Chr[0];
  pA = pSel_text->Attr[0];
  p = &pT->Chr_spr[1];
  pEnd = p + 0x8c;
  do {
    if (*pC != ' ') {
      c = *pC - ' ';
      c = (c / 32 * 10 << 8) + (c % 32) * 8;
      p->Wh = Swap_half32(0xa0008);
      *(ulong *)&p->u = Swap32(c + (GetClut(0, 0x1ef) << 16));
      p->On = Flg;
    }
    p++;
    pC++;
    pA++;
  } while (p < pEnd);
  pT->Chr_spr[0].x = pT->Col * 8 + 0xe;
  pT->Chr_spr[0].y = pT->Line * 10 + 0xa0;
  pT->Blink = (pT->Blink + 1) & 0x1f;
  pT->Chr_spr[0].clut = 0x7bc0;
  pT->Chr_spr[0].u = 0xe0;
  pT->Chr_spr[0].v = 0xa;
  if (Flg) {
    pT->Chr_spr[0].On = pT->Blink & 0x10;
  } else {
    pT->Chr_spr[0].On = 0;
  }
}

static void Sel_text_draw(long n) {
  SPRT *pS;
  SEL_CHR *p;
  SEL_CHR *pEnd;
  ulong k;
  SEL_TEXT *pT;
  SEL_TEXT *pT2;

  pT = pSel_text;
  pS = pT->Spr[G.Cbuf_id];
  p = pT->Chr_spr;
  pEnd = p + n;
  do {
    if (p->On) {
      pS->tag = Swap32(0x4000000);
      *(ulong *)&pS->r0 = Swap32((p->c1 << 24) + 0x64000000 + p->c2 + (p->c2 << 8) + (p->c2 << 16));
      *(ulong *)&pS->x0 = *(ulong *)&p->x;
      *(ulong *)&pS->w = p->Wh;
      *(ulong *)&pS->u0 = *(ulong *)&p->u;
      pS->code = 0;
      pS->clut = 0;
      Spr_sprt_put(pS, 0x18, 0xa, 0x7820);
      pS++;
    }
    p++;
  } while (p < pEnd);
  pT2 = pSel_text;
  k = 8;
  while (--k != 0) {
  }
}
