#include "re2.h"
#include "d_put.h"
#include "debug_print.h"
#include "gx_types.h"
#include "libgte.h"
#include "main.h"
#include "mem_card.h"
#include "movie.h"
#include "msl_func.h"
#include "prim.h"
#include "spr.h"
#include "sys.h"
#include "tera.h"

/* Movie (SFD) playback task. */

typedef struct MOVIE_ENTRY {
  char *pName;            /* 0x00 */
  ushort Skip_key;        /* 0x04 */
  uchar unk6;             /* 0x06 */
  uchar unk7;             /* 0x07 */
  uchar unk8[4];          /* 0x08 */
} MOVIE_ENTRY;

long Movie_end(void);
long Sfd_init(void);
long Sfd_close(void);
long Sfd_open(char *pName);
long Sfd_stop(void);
long Sfd_start(void);
long Sfd_state(void);
long Sfd_frame(void);

#pragma cplusplus on
extern "C" {
char Movie_ctl;     /* skip request */
char Movie_skip_on; /* skip allowed */
char Movie_skip_flg;
long Movie_frame_no;
long Movie_skip_tex;
long Movie_frame_no2;
}
#pragma cplusplus off

char Movie_id_tbl[16] = {
#ifdef CLAIRE
  0x00, 0x03, 0x0F, 0x10, 0x0A, 0x05, 0x04, 0x0B, 0x06, 0x07, 0x08, 0x09, 0x0C, 0x11, 0x0D, 0x0E,
#else
  0x00, 0x03, 0x0F, 0x10, 0x0A, 0x05, 0x04, 0x06, 0x07, 0x0B, 0x08, 0x09, 0x0C, 0x11, 0x0D, 0x0E,
#endif
};

MOVIE_ENTRY Movie_tbl[18] = {
#ifdef CLAIRE
  {"zmovie/titlece.sfd", 0x1000, 0xFF, 0x00, {0x40, 0x00, 0x00, 0x00}},
  {0, 0x1000, 0xFF, 0x02, {0x02, 0x00, 0x00, 0x00}},
  {0, 0x1000, 0xFF, 0x00, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/opn1stc.sfd", 0x1000, 0xFF, 0x01, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/r10b.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r200.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r505.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r602.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r108c.sfd", 0x1000, 0xFF, 0x01, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/r109.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r204c.sfd", 0x1000, 0xFF, 0x01, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/r408.sfd", 0x1000, 0xFF, 0x01, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/r700c.sfd", 0x0000, 0xFF, 0x01, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/r703c.sfd", 0x0000, 0xFF, 0x01, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/r704ce.sfd", 0x0000, 0xFF, 0x01, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/opn2ndc.sfd", 0x1000, 0xFF, 0x01, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/opn2ndrc.sfd", 0x1000, 0xFF, 0x01, {0x40, 0x00, 0x00, 0x00}},
  {"zmovie/staffe.sfd", 0x0000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
#else
  {"zmovie/titlele.sfd", 0x1000, 0xFF, 0x00, {0x10, 0x00, 0x00, 0x00}},
  {0, 0x1000, 0xFF, 0x02, {0x10, 0x00, 0x00, 0x00}},
  {0, 0x1000, 0xFF, 0x00, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/opn1stl.sfd", 0x1000, 0xFF, 0x01, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/r10b.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r200.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r505.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r602.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r108l.sfd", 0x1000, 0xFF, 0x01, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/r109.sfd", 0x1000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
  {"zmovie/r204l.sfd", 0x1000, 0xFF, 0x01, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/r409.sfd", 0x1000, 0xFF, 0x01, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/r700l.sfd", 0x0000, 0xFF, 0x01, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/r703l.sfd", 0x0000, 0xFF, 0x01, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/r704le.sfd", 0x0000, 0xFF, 0x01, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/opn2ndl.sfd", 0x1000, 0xFF, 0x01, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/opn2ndrl.sfd", 0x1000, 0xFF, 0x01, {0x10, 0x00, 0x00, 0x00}},
  {"zmovie/staffe.sfd", 0x0000, 0xFF, 0x00, {0x02, 0x00, 0x00, 0x00}},
#endif
};

uchar Movie_scr_tbl[18] = {
  0xC0, 0x40, 0x40, 0x40, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x40, 0x40, 0x40, 0x40,
};

char Movie_time_fmt[] = "time : %d\n";

void Movie_start(long Id) {
  MOVIE_ENTRY *pTbl;
  GXColor Col0 = {0x80, 0x80, 0x80, 0x40};
  GXColor Col1 = {0xFF, 0xFF, 0xFF, 0xFF};
  long i;

  D_put_flg_on(DPUT_EFB_FREE);
  Draw_wait_set(6);
  pTbl = &Movie_tbl[Id];
  DEBUG_PRINT("movie %d %x\n", Id, pTbl);
  G.Movie_id = Id;
  G.System_flg |= SYS_MOVIE;
  Movie_rtn = 1;
  if (Sce_skip_flg) {
    Sce_skip_flg = 0x20;
  }
  Sfd_init();
  for (i = 0; i < 16; i++) {
    if (Movie_id_tbl[i] == (char)Id) {
      break;
    }
  }
  if (i < 16) {
  }
  Movie_skip_flg = 0;
  Movie_frame_no = 0;
  Rumble_clear();
  Main.Vloop = 0;
}

long Movie_task(void) {
  POLY_FT4 Skip;
  POLY_F4 Bar0;
  POLY_F4 Bar1;
  long Is_end;

  if (G.System_flg & SYS_GAME) {
    Play_time++;
  }
  Dbg_printf(Movie_time_fmt, Play_time);
  Pad_set();
  Movie_skip_tex = -1;
  switch (Movie_rtn) {
  case 1:
    DEBUG_PRINT("movie %d\n", G.Movie_id);
    Sys_work.Flg |= SYSF_BUSY;
    Movie_frame_no2 = 0;
    if (D_player_25978 == 0 && D_player_2597C == 0 && D_player_25980 != 0) {
    }
    Movie_rtn++;
    break;
  case 2:
    if (Sfd_open(Movie_tbl[G.Movie_id].pName) == 0) {
      Movie_end();
      return 0;
    }
    Movie_rtn++;
    break;
  case 3:
    if (Sfd_state() == 0) {
      Sfd_start();
      break;
    }
    Movie_rtn++;
    Movie_ctl = 0;
    Sys_work.Flg &= ~SYSF_BUSY;
  case 4:
    if (Movie_ctl == 1) {
      Movie_rtn++;
      Movie_skip_flg = 1;
      Movie_skip_tex = -2;
      break;
    }
    memset(&Bar0, 0, 0x18);
    memset(&Bar1, 0, 0x18);
    Bar0.r0 = Bar0.g0 = Bar0.b0 = Bar1.r0 = Bar1.g0 = Bar1.b0 = 0;
    Bar0.x0 = 0;
    Bar0.y0 = 0;
    Bar0.x1 = 319;
    Bar0.y1 = 0;
    Bar0.x2 = 0;
    Bar0.y2 = 29;
    Bar0.x3 = 319;
    Bar0.y2 = 29;
    Bar1.x0 = 0;
    Bar1.y0 = 190;
    Bar1.x1 = 319;
    Bar1.y1 = 190;
    Bar1.x2 = 0;
    Bar1.y2 = 239;
    Bar1.x3 = 319;
    Bar1.y3 = 239;
    Spr_f4_put(&Bar0, 60, 0);
    Spr_f4_put(&Bar1, 60, 0);
    Movie_frame_no = Sfd_frame();
    Sfd_start();
    if (Sfd_state() == 1) {
      if (Movie_skip_on) {
        if (!(Pad_status[0].Down & PAD_BUTTON_START)) {
          break;
        }
      } else {
        if (!(Pad_status[0].Down & Movie_tbl[G.Movie_id].Skip_key) || Movie_skip_on) {
          if (Movie_skip_tex != -1) {
            Skip.x0 = 32;
            Skip.y0 = 190;
            Skip.x1 = 287;
            Skip.y1 = 190;
            Skip.x2 = 32;
            Skip.y2 = Skip.y0 + 31;
            Skip.x3 = 287;
            Skip.y3 = Skip.y0 + 31;
            Skip.u0 = 0;
            Skip.v0 = 0;
            Skip.u1 = 255;
            Skip.v1 = 0;
            Skip.u2 = 0;
            Skip.v2 = 31;
            Skip.u3 = 255;
            Skip.v3 = 31;
            Skip.r0 = Skip.g0 = Skip.b0 = 0xFF;
            Skip.code = 0;
            Tera_ft4_set(&Skip, Movie_skip_tex + 0x80, 1.0f, GetClut(0x300, 480));
          }
          break;
        }
      }
      Movie_skip_flg = 1;
    }
    Movie_rtn++;
    Movie_skip_tex = -2;
    break;
  case 5:
    Sfd_stop();
    Sfd_close();
    Movie_rtn++;
  case 6:
    Movie_rtn = 0;
    Is_end = 0;
    if (G.Movie_id == 12) {
      Is_end = 1;
    }
    Movie_end();
    Main.Vloop = 2;
    G.System_flg &= ~SYS_MOVIE;
    Draw_wait_set(2);
    return 0;
  }
  return 1;
}

long Movie_end(void) {
  if (Movie_scr_tbl[G.Movie_id] & 0x40) {
    if (Movie_scr_tbl[G.Movie_id] & 0x80) {
      Bg_set_mode(2, -0x100);
    } else {
      Bg_set_mode(2, 0);
    }
  } else {
    Bg_set_mode(0, 0);
  }
  Main.Bg_chg_flg = 0;
  return 1;
}

long Sfd_init(void) {
  long Ret = Hvqm_init();
  return Ret;
}

long Sfd_close(void) {
  long Ret = Hvqm_close();
  return Ret;
}

long Sfd_open(char *pName) {
  long Ret = Hvqm_open(pName);
  return Ret;
}

long Sfd_stop(void) {
  long Ret = Hvqm_stop();
  return Ret;
}

long Sfd_start(void) {
  long Ret = Hvqm_start();
  return Ret;
}

long Sfd_state(void) {
  long Ret = Hvqm_state_get();
  return Ret;
}

long Sfd_frame(void) {
  long Ret = Hvqm_frame_get();
  return Ret;
}
