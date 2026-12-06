#include "sce.h"
#include "byteorder.h"
#include "d_put.h"
#include "debug_print.h"
#include "gc_misc.h"
#include "gxt.h"
#include "hsd_func.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "moji.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

/* Stage clear / "next" sequence: camera fly-around, clear screen, results text. */

/* Clear screen sprite. */
typedef struct NEXT_FT4 {
  POLY_FT4 Prim;          /* 0x00 */
  short Size;             /* 0x28 */
  short Size_y;           /* 0x2A */
} NEXT_FT4;

typedef struct NEXT_RECT {
  short x;                /* 0x00 */
  short y;                /* 0x02 */
  short Pos;              /* 0x04 */
  ushort Len;             /* 0x06 */
} NEXT_RECT;

/* GLOBAL words by offset. */
#define G_LONG(ofs) (*(long *)((uchar *)&G + (ofs)))

NEXT_WORK Next_work;
NEXT_FT4 Next_title_prim;
NEXT_RECT Next_line0;
NEXT_RECT Next_line1;
short Next_text_wait;
short Next_text_i;
uchar Next_buf0[0x15];
uchar Next_buf1[0x1F];
ulong Next_time;
VCUT Next_vcut;

void Next_init(void);
void Next_zoom(void);
void Next_hold(void);
void Next_wait(void);
void Next_text_move(void);

/* Results text (character = ASCII - 0x24, 0xfe ends a line). */
uchar Next_mes_data[] = {
  /* CLEAR TIME 00:00:00 */
  0x1f, 0x28, 0x21, 0x1d, 0x2e, 0x00, 0x30, 0x25, 0x29, 0x21, 0x00, 0x0c, 0x0c, 0x16, 0x0c, 0x0c,
  0x16, 0x0c, 0x0c, 0xfe, 0x00,
  /* PRESS ANY BUTTON */
  0x2c, 0x2e, 0x21, 0x2f, 0x2f, 0x00, 0x1d, 0x2a, 0x35, 0x00, 0x1e, 0x31, 0x30, 0x30, 0x2b, 0x2a,
  0xfe, 0x00,
  /* Fight to the police precinct */
  0x22, 0x45, 0x43, 0x44, 0x50, 0x00, 0x50, 0x4b, 0x00, 0x50, 0x44, 0x41, 0x00, 0x4c, 0x4b, 0x48,
  0x45, 0x3f, 0x41, 0x00, 0x4c, 0x4e, 0x41, 0x3f, 0x45, 0x4a, 0x3f, 0x50, 0x1a, 0xfe, 0x00,
  /* Obtain the 4 special bombs */
  0x2b, 0x3e, 0x50, 0x3d, 0x45, 0x4a, 0x00, 0x50, 0x44, 0x41, 0x00, 0x10, 0x00, 0x4f, 0x4c, 0x41,
  0x3f, 0x45, 0x3d, 0x48, 0x00, 0x3e, 0x4b, 0x49, 0x3e, 0x4f, 0x1a, 0xfe, 0x00,
};
void (*Next_rtn_tbl[])(void) = {
  Next_init, Next_zoom, Next_hold, Next_wait, Next_text_move, 0,
};
char Next_clear1_name[] = "common/datu/clear1.adt";
char Next_src_name[] = "next.c";
char Next_clear2_name[] = "common/datu/clear2.adt";
char Next_stg_name[] = "common/datu/Stg.tim";

void Next_cam_init(void);
void Next_cam_move(void);
void Next_vcut_clr(void);
void Next_light_set(void);
void Next_aot_set(void);
void Next_snd_load(void);
void Next_title_trans(NEXT_FT4 *p);

void Next_main(void) {
  if (Next_bg_flg) {
    D_put_spr_start(2, 0, 0);
    D_put_spr_flg_on(0xa6);
    D_put_spr_pos_set(0, 0);
    D_put_spr_size_set(0x280, 0x1e0);
    D_put_spr_rgba_set(0x80804ff);
    D_put_spr_end();
  }
  Next_rtn_tbl[Next_work.Routine]();
  if (!pCtcb->Stop) {
    Next_work.Routine++;
    if (!Next_rtn_tbl[Next_work.Routine]) {
      HSD_VIData.update_clr = 1;
      Next_bg_flg = 0;
      Spr_tex_free(0x12);
      Draw_wait_set(1);
      Task_exit();
    }
  }
}

void Next_init(void) {
  NEXT_WORK *pW;
  ENEMY_WORK *pEm;
  NEXT_FT4 *p;
  uchar Stage;
  long Flg;

  pW = &Next_work;
  pW->Flg = 0;
  HSD_VIData.update_clr = 0;
  Next_bg_flg = 1;
  Spr_bg_req();
  func_3424C();
  pW->Time = G_LONG(0x84B4) = Play_time_ctr(1);
  pEm = G.pEnemy[0];
  G.pEm = pEm;
  if ((uchar)G_LONG(0x86E8) == 0xff) {
    pW->Flg |= 0x40;
    *(ulong *)&pEm->Move_no = Swap32(0x70001);
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    pW->Timer = pW->Timer_max = 0x78;
    G_LONG(0x8A40) = pW->Time / 60;
    G_LONG(0x8A40) *= 60;
    G_LONG(0x39E4) = G_LONG(0x8A40);
  } else {
    Snd_bgm_fade_ON(0x5a, 0x10);
    if (G.Stage_no == 5) {
      Flg = 0;
    } else {
      Flg = 1;
    }
    pW->Flg = Flg;
    if (pW->Flg) {
      G_LONG(0x8A3C) = pW->Time / 60;
      G_LONG(0x8A3C) *= 60;
      G_LONG(0x39E0) = G_LONG(0x8A3C);
      if (!Adt_load(Next_clear1_name, BG_ADR, 4)) {
        Load_error(Next_src_name, 0xa2);
        return;
      }
      Spr_bg_load(BG_ADR);
    } else {
      G_LONG(0x8A38) = pW->Time / 60;
      G_LONG(0x8A38) *= 60;
      G_LONG(0x39DC) = G_LONG(0x8A38);
      if (!Adt_load(Next_clear2_name, BG_ADR, 4)) {
        Load_error(Next_src_name, 0xad);
        return;
      }
      Spr_bg_load(BG_ADR);
    }
    *(ulong *)&pEm->Move_no = Swap32(2);
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x100);
    if (!Snd_file_load(Next_stg_name, BG_ADR, 4)) {
      Load_error(Next_src_name, 0xb7);
      return;
    }
    Spr_tim_load(BG_ADR, 0x12, 0);
    Gxt_tlut_move(0, 0x1e0, 0x300, 0x1ff);
    Next_snd_load();
    Stage = G.Stage_no;
    G.Stage_no = 7;
    Xa_play(0, 0);
    G.Stage_no = Stage;
    p = &Next_title_prim;
    p->Prim.u0 = 0;
    p->Prim.v0 = 0;
    p->Prim.u1 = 0xd4;
    p->Prim.v1 = 0;
    p->Prim.u2 = 0;
    p->Prim.v2 = 0x28;
    p->Prim.u3 = 0xd4;
    p->Prim.v3 = 0x28;
    p->Prim.tpage = 0x95;
    p->Prim.clut = 0;
    *(ulong *)&p->Prim.r0 = Swap32(0x2e808080);
    Next_title_prim.Size = 0x36;
    pW->Timer = pW->Timer_max = 0x3c;
  }
  Next_cam_init();
  Next_vcut_clr();
  Next_cam_move();
  Next_light_set();
  Bg_set_mode(1, 0);
}

void Next_zoom(void) {
  NEXT_WORK *pW;
  ENEMY_WORK *pEm;

  pW = &Next_work;
  pEm = G.pEnemy[0];
  G.pEm = pEm;
  if (pCtcb->Sub_rtn) {
    Next_work.Timer--;
  }
  pCtcb->Sub_rtn = 1;
  if (pW->Timer) {
    if (pW->Flg & 0x40) {
      (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    } else {
      if (pW->Timer == 10) {
        *(ulong *)&pEm->Move_no = Swap32(0x70001);
        (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
      }
      if (pW->Timer < 10) {
        (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
      } else {
        (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x100);
      }
    }
    Next_cam_move();
    if (pEm->pTbefore_func) {
      ((void (*)(ENEMY_WORK *))pEm->pTbefore_func)(pEm);
    }
    Joint_trans2(pEm, pEm->pSin_parts_ptr, pEm->Be_flg, &pEm->Pos_x);
    if (pEm->pTafter_func) {
      ((void (*)(ENEMY_WORK *))pEm->pTafter_func)(pEm);
    }
    Task_sleep(1);
  } else {
    pCtcb->Sub_rtn = 0;
    pW->Timer = 0x3c;
  }
}

void Next_hold(void) {
  NEXT_WORK *pW;
  ENEMY_WORK *pEm;

  pW = &Next_work;
  pEm = G.pEnemy[0];
  G.pEm = pEm;
  switch (pCtcb->Sub_rtn) {
  case 1:
  default:
    pW->Timer--;
    break;
  case 0:
    break;
  }
  pCtcb->Sub_rtn = 1;
  if (pW->Timer) {
    if (pW->Timer == 15) {
      Next_bg_flg = 2;
    }
    if (pEm->pTbefore_func) {
      ((void (*)(ENEMY_WORK *))pEm->pTbefore_func)(pEm);
    }
    Joint_trans2(pEm, pEm->pSin_parts_ptr, pEm->Be_flg, &pEm->Pos_x);
    if (pEm->pTafter_func) {
      ((void (*)(ENEMY_WORK *))pEm->pTafter_func)(pEm);
    }
    Task_sleep(1);
    return;
  }
  if (pW->Flg & 0x40) {
    Next_aot_set();
    G.System_flg &= ~SYS_DOOR;
    Flg_off(G.Zapping_flg, 0x3f);
    G_LONG(0x86E8) ^= 0xff;
    pW->Routine = 4;
    Bg_set_mode(2, 0);
  } else {
    Next_line0.x = 0x36;
    (&Next_line0)->y = 0x5f;
    (&Next_line0)->Pos = 0;
    (&Next_line0)->Len = 0x15;
    Next_line1.x = 0x26;
    (&Next_line1)->y = 0x7b;
    (&Next_line1)->Pos = 0;
    (&Next_line1)->Len = 0x1d;
    Bg_set_mode(1, 0);
  }
  Fade_off(3);
  pCtcb->Sub_rtn = 0;
}

void Next_wait(void) {
  switch (pCtcb->Sub_rtn) {
  case 1:
    break;
  default:
    pCtcb->Sub_rtn = 1;
    break;
  }
  if (Next_wait_ck()) {
    Next_title_trans(&Next_title_prim);
    Task_sleep(1);
  } else {
    pCtcb->Sub_rtn = 0;
  }
}

void Next_text_move(void) {
  switch (pCtcb->Sub_rtn) {
  case 1:
    break;
  default:
    Next_text_wait = 0x4c;
    for (Next_text_i = 0; Next_text_i < (&Next_line0)->Len - 1; Next_text_i++) {
      Next_buf0[Next_text_i] = 0;
    }
    for (Next_text_i = 0; Next_text_i < (&Next_line1)->Len - 1; Next_text_i++) {
      Next_buf1[Next_text_i] = 0;
    }
    Next_buf0[0] = Next_buf1[0] = 0xfe;
    Next_time = (&Next_work)->Time;
    if (Next_time > 21599940) {
      Next_time = 21599940;
    }
    Next_mes_data[0xb] = Next_mes_data[0xc] = Next_mes_data[0xe] = Next_mes_data[0xf] = Next_mes_data[0x11] = Next_mes_data[0x12] = 0xc;
    Next_mes_data[0xb] += Next_time / 2160000;
    Next_mes_data[0xc] += Next_time / 216000 - Next_time / 2160000 * 10;
    Next_mes_data[0xe] += Next_time % 216000 / 36000;
    Next_mes_data[0xf] += Next_time % 216000 / 3600 - Next_time % 216000 / 36000 * 10;
    Next_mes_data[0x11] += Next_time % 3600 / 600;
    Next_mes_data[0x12] += Next_time % 3600 / 60 - Next_time % 3600 / 600 * 10;
    pCtcb->Sub_rtn = 1;
    Set_room_st = 0;
    break;
  }
  if (!Set_room_st) {
    Task_sleep(1);
    return;
  }
  Next_title_trans(&Next_title_prim);
  if ((&Next_line0)->Len) {
    if (!Next_text_wait) {
      if ((&Next_line0)->Len < 15 && Next_bg_flg && Next_bg_flg) {
        Next_bg_flg = 0;
        if (G.Stage_no == 2) {
          if (!Adt_load(Next_clear1_name, BG_ADR + 0x14, 4)) {
            Load_error(Next_src_name, 0x250);
            return;
          }
        } else if (!Adt_load(Next_clear2_name, BG_ADR + 0x14, 4)) {
          Load_error(Next_src_name, 0x255);
          return;
        }
        Bg_set_mode(2, 0);
        *(ulong *)&BG_ADR[0] = 0x10000000;
        *(ulong *)&BG_ADR[4] = 0x2000000;
        *(ulong *)&BG_ADR[8] = Swap32(0x1e00c);
        *(ulong *)&BG_ADR[0xc] = 0;
        *(ulong *)&BG_ADR[0x10] = Swap32(0xf00100);
        if (Tera_tex_load(0xbb, BG_ADR, 1, 0) == 0) {
          DEBUG_MES("Texture load error\n");
        }
        *(ulong *)&BG_ADR[0x1e000] = 0x10000000;
        *(ulong *)&BG_ADR[0x1e004] = 0x2000000;
        *(ulong *)&BG_ADR[0x1e008] = Swap32(0xa00c);
        *(ulong *)&BG_ADR[0x1e00c] = 0;
        *(ulong *)&BG_ADR[0x1e010] = Swap32(0xa00080);
        if (Tera_tex_load(0xbc, BG_ADR + 0x1e000, 1, 0) == 0) {
          DEBUG_MES("Texture load error\n");
        }
        Bg_tex_mode = 2;
      }
      Next_buf0[(&Next_line0)->Pos] = Next_mes_data[(&Next_line0)->Pos];
      if (Next_buf0[(&Next_line0)->Pos] == 0xfe) {
        Snd_se_stad(0x10000, 0);
        Next_text_wait = 6;
      } else {
        Next_buf0[(&Next_line0)->Pos + 1] = 0xfe;
        if (!Next_buf0[(&Next_line0)->Pos]) {
          Snd_se_stad(0x20000, 0);
          Next_text_wait = 5;
        } else {
          Snd_se_stad(0, 0);
          Next_text_wait = 4;
        }
      }
      (&Next_line0)->Pos++;
      (&Next_line0)->Len--;
    } else {
      Next_text_wait--;
    }
  } else {
    if (!((&Next_work)->Flg & 0x80)) {
      Bg_set_mode(0, 0);
      Fade_set(0x203, -0x100, 7, 3);
      (&Next_work)->Flg |= 0x80;
    }
    if ((&Next_line1)->Len) {
      if (!Next_text_wait) {
        if ((&Next_work)->Flg & 0x1f) {
          Next_buf1[(&Next_line1)->Pos] = Next_mes_data[(&Next_line1)->Pos + 0x46];
        } else {
          Next_buf1[(&Next_line1)->Pos] = Next_mes_data[(&Next_line1)->Pos + 0x27];
        }
        if (Next_buf1[(&Next_line1)->Pos] == 0xfe) {
          Snd_se_stad(0x10000, 0);
          Next_text_wait = 6;
          (&Next_line1)->Len = 1;
        } else {
          Next_buf1[(&Next_line1)->Pos + 1] = 0xfe;
          if (!Next_buf1[(&Next_line1)->Pos]) {
            Snd_se_stad(0x20000, 0);
            Next_text_wait = 5;
          } else {
            Snd_se_stad(0, 0);
            Next_text_wait = 4;
          }
        }
        (&Next_line1)->Pos++;
        (&Next_line1)->Len--;
      } else {
        Next_text_wait--;
      }
    }
  }
  Mess_print(Next_line0.x, (&Next_line0)->y, Next_buf0, 0x4000);
  Mess_print(Next_line1.x, (&Next_line1)->y, Next_buf1, 0x4000);
  if (!(&Next_line0)->Len && !(&Next_line1)->Len) {
    Door_pass_flg = 0;
    if (!(++Next_text_wait & 0x10)) {
      Mess_print(0x3e, 0xb9, Next_mes_data + 0x15, 0x4000);
    }
    if (G.Padd1_trg) {
      G_LONG(0x84B8) = G_LONG(0x84B4);
      Play_time_ctr(0);
      goto done;
    }
  }
  Task_sleep(1);
  return;
done:
  G.System_flg &= ~SYS_DOOR;
  Flg_off(G.Zapping_flg, 0x3f);
  pCtcb->Sub_rtn = 0;
}

void Next_cam_init(void) {
  NEXT_WORK *pW;
  RCUT *pC;
  MATRIX *pM;
  long Py;
  long Ry;

  pW = &Next_work;
  pM = &G.pEnemy[0]->pSin_parts_ptr[0].Workm;
  pW->Cut = G.pRoom->pRcut[G.Cut_no];
  pC = &pW->Cut;
  pW->Ang = ratan2(pC->View_p[2] - pC->View_r[2], pC->View_p[0] - pC->View_r[0]);
  pW->Ang &= 0xfff;
  pW->Ang_add = G.pEnemy[0]->Cdir_y - 300 + pW->Ang;
  pW->Ang_add &= 0xfff;
  if (pW->Flg & 0x40) {
    pW->Ang_add += 0x1000;
  }
  pW->Ofs_x = pC->View_r[0];
  pW->Ofs_z = pC->View_r[2];
  Py = pC->View_p[1];
  Ry = pC->View_r[1];
  pC->View_r[1] = pC->View_p[1] = 0;
  pW->Dist = SquareRoot0((pC->View_p[0] - pC->View_r[0]) * (pC->View_p[0] - pC->View_r[0]) +
                         (pC->View_p[2] - pC->View_r[2]) * (pC->View_p[2] - pC->View_r[2]));
  pC->View_p[1] = Py;
  pC->View_r[1] = Ry;
  if (pW->Flg & 0x40) {
    pW->Dist_add = pW->Dist - 2500;
    pW->Dist_add >>= 1;
  } else {
    pW->Dist_add = (pW->Dist - 2500) / pW->Timer_max;
  }
  pW->Pos_py = pC->View_p[1];
  pW->Pos_ry = pC->View_r[1];
  pW->Ofs_py = pM->t[1] + 400;
  pW->Ofs_py -= pC->View_p[1];
  pW->Ofs_ry = pM->t[1] - 200;
  pW->Ofs_ry -= pC->View_r[1];
}

void Next_cam_move(void) {
  NEXT_WORK *pW;
  RCUT *pC;
  MATRIX *pM;
  long a;
  long c;
  long Ang;

  pW = &Next_work;
  pC = &pW->Cut;
  pM = &G.pEnemy[0]->pSin_parts_ptr[0].Workm;
  a = ((pW->Timer_max - pW->Timer) << 11) / pW->Timer_max - 0x400;
  c = rsin(a) + 0x1000;
  Ang = pW->Ang - ((pW->Ang_add * c >> 12) >> 1);
  Ang &= 0xfff;
  if (pW->Flg & 0x40) {
    if (pW->Timer == 0x50) {
      pW->Dist_add /= 2;
    }
    pW->Dist = (pW->Dist_add * (rcos(a * 3 + 0xc00) + 0x1000) >> 12) + 2500;
  } else {
    pW->Dist -= pW->Dist_add;
  }
  pC->View_p[0] = pW->Ofs_x + (pW->Dist * rcos(Ang) >> 12);
  pC->View_p[2] = pW->Ofs_z + (pW->Dist * rsin(Ang) >> 12);
  pC->View_p[1] = pW->Pos_py + ((pW->Ofs_py * c >> 12) >> 1);
  pW->Ofs_x += (pM->t[0] - pW->Ofs_x) / 30;
  pW->Ofs_z += (pM->t[2] - pW->Ofs_z) / 30;
  pC->View_r[0] += (pM->t[0] - pC->View_r[0]) / 30;
  pC->View_r[2] += (pM->t[2] - pC->View_r[2]) / 30;
  pC->View_r[1] = pW->Pos_ry + ((pW->Ofs_ry * c >> 12) >> 1);
  Set_view(pC->View_p, pC->View_r);
  Camera_pos_set(0, pC->View_p, pC->View_r);
  if ((pC->ViewR >> 7) > 0xd0) {
    pC->ViewR -= 0x80;
  }
  SetGeomScreen(pC->ViewR >> 7);
  Camera_fov_set(0, pC->ViewR & 0x7f);
  SetRotMatrix(&GsWSMATRIX);
  SetTransMatrix(&GsWSMATRIX);
}

void Next_vcut_clr(void) {
  VCUT *p;
  short i;

  p = &Next_vcut;
  for (i = 0; i <= 3; i++) {
    p->Xz[i][0] = 0;
    p->Xz[i][1] = 0;
  }
  G.Cccut = p;
}

void Next_light_set(void) {
  MATRIX *pM;
  LIGHT_CUT_DATA *pL;
  short i;
  short j;

  pM = &G.pEnemy[0]->pSin_parts_ptr[8].Workm;
  pL = &G.pRoom->pLight[G.Cut_no];
  pL->Ambient[0] = pL->Ambient[1] = pL->Ambient[2] = 0x80;
  for (i = 1; i < 3; i++) {
    for (j = 0; j < 3; j++) {
      pL->Col[i][j] = 0;
    }
  }
  pL->Col[0][0] = 0xf0;
  pL->Col[0][1] = 0xf0;
  pL->Col[0][2] = 0xf0;
  pL->L[0] = 0xfa0;
  pL->Mode[0] = 0;
  pL->Pos[0][0] = pM->t[0];
  pL->Pos[0][1] = pM->t[1] - 400;
  pL->Pos[0][2] = pM->t[0];
  Ambient_scale_set(pL->Ambient[0], pL->Ambient[1], pL->Ambient[2]);
}

void Next_aot_set(void) {
  G.pSce_aot_on->Next_pos_x = 0x17f4;
  G.pSce_aot_on->Next_pos_y = 0;
  G.pSce_aot_on->Next_pos_z = 0x6db5;
  G.pSce_aot_on->Next_cdir_y = 0x400;
  G.pSce_aot_on->Next_nfloor = 0;
  G.pSce_aot_on->Next_cut = 0;
  G.pSce_aot_on->Next_stage = 6;
  G.pSce_aot_on->Next_room = 0;
}

void Next_snd_load(void) {
  if (Vab_id[0]) {
    Snd_bank_close(0);
    Vab_id[0] = 0;
  }
  Vab_id[0] = (char)Snd_load(0, 0x63, 0, 0);
}

void Next_title_trans(NEXT_FT4 *p) {
  if (Next_title_prim.Size >= 0) {
    Next_title_prim.Size -= 2;
    Next_title_prim.Size_y = Next_title_prim.Size >> 2;
    p->Prim.x0 = 0x36 - Next_title_prim.Size;
    p->Prim.y0 = 0x30 - Next_title_prim.Size_y;
    p->Prim.x1 = Next_title_prim.Size + 0x109;
    p->Prim.y1 = 0x30 - Next_title_prim.Size_y;
    p->Prim.x2 = 0x36 - Next_title_prim.Size;
    p->Prim.y2 = Next_title_prim.Size_y + 0x57;
    p->Prim.x3 = Next_title_prim.Size + 0x109;
    p->Prim.y3 = Next_title_prim.Size_y + 0x57;
  } else {
    *(ulong *)&p->Prim.r0 = Swap32(0x2c808080);
  }
  p->Prim.code = 0;
  p->Prim.clut = 0;
  Spr_ft4_put(&p->Prim, 0x12, 1, 0x7ff0);
}
