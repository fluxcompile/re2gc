#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "gc_misc.h"
#include "heap.h"
#include "libgte.h"
#include "main.h"
#include "mem_card.h"
#include "movie.h"
#include "msl_func.h"
#include "screens.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

/* Opening movie. */

extern ushort *pRoom_bgm;

void Movie_item_update(void);
void Movie_setup(void);
void Movie_exit(void);
void Movie_fade_in(void);
void Movie_fade_out(void);
void Movie_fade_none(void);
void Movie_script0(void);
void Movie_script1(void);
void Movie_script2(void);
void Movie_draw(void);
void Movie_item_set(uchar a, uchar Clear);
void Fade_adjust2(long n, long Kido, ulong Rgb, ulong *pRect);

void (*Movie_fade_tbl[4])(void) = {
  Movie_fade_in, Movie_fade_none, Movie_fade_out, Movie_exit,
};
void (*Movie_script_tbl[5])(void) = {
  Movie_script0, Movie_script0, Movie_script1, Movie_script2, Movie_item_update,
};
MOVIE_TEX Movie_spr_tbl[14] = {
  {0x12, 0, 0, 0, 0, 160, 0, 160},
  {0x13, 0, 0, 0, 64, 160, 64, 160},
  {0x14, 0, 0, 0, 0, 160, 0, 160},
  {0x15, 0, 0, 0, 64, 160, 64, 160},
  {0x1a, 0, 0, 0, 189, 188, 200, 200},
  {0x16, 0, 0, 0, 0, 240, 0, 240},
  {0x16, 0, 0, 0, 0, 240, 0, 240},
  {0x17, 0, 0, 0, 64, 240, 64, 240},
  {0x17, 0, 0, 0, 64, 240, 64, 240},
  {0x1b, 0, 0, 0, 189, 188, 20, 20},
  {0x18, 0, 0, 0, 0, 240, 0, 240},
  {0x18, 0, 0, 0, 0, 240, 0, 240},
  {0x19, 0, 0, 0, 64, 240, 64, 240},
  {0x19, 0, 0, 0, 64, 240, 64, 240},
};
MOVIE_TEX Movie_caption_tbl[22] = {
  {0x1e, 0, 0, 0, 255, 32, 255, 32},
  {0x1e, 0, 0, 32, 255, 32, 255, 32},
  {0x1e, 0, 0, 64, 255, 32, 255, 32},
  {0x1e, 0, 0, 96, 255, 32, 255, 32},
  {0x1e, 0, 0, 128, 255, 32, 255, 32},
  {0x1e, 0, 0, 160, 255, 32, 255, 32},
  {0x1e, 0, 0, 192, 255, 32, 255, 32},
  {0x1f, 0, 0, 0, 255, 32, 255, 32},
  {0x1f, 0, 0, 32, 255, 32, 255, 32},
  {0x1f, 0, 0, 64, 255, 32, 255, 32},
  {0x1f, 0, 0, 96, 255, 32, 255, 32},
  {0x1f, 0, 0, 128, 255, 32, 255, 32},
  {0x1f, 0, 0, 160, 255, 32, 255, 32},
  {0x1f, 0, 0, 0, 255, 32, 255, 32},
  {0x1f, 0, 0, 32, 255, 32, 255, 32},
  {0x1f, 0, 0, 64, 255, 16, 255, 16},
  {0x1f, 0, 0, 80, 255, 32, 255, 32},
  {0x1f, 0, 0, 112, 255, 16, 255, 16},
  {0x1f, 0, 0, 128, 255, 32, 255, 32},
  {0x1f, 0, 0, 160, 255, 32, 255, 32},
  {0x1f, 0, 0, 192, 255, 16, 255, 16},
  {0x1f, 0, 0, 208, 255, 16, 255, 16},
};
MOVIE_ITEM Movie_item0[28] = {
  {6, 16, 4, 0, 32, 180, 0},
  {6, 16, 4, 0, 32, 180, 0},
  {0, 0, 11, 0, 0, 10, 0},
  {0, 0, 11, 1, 256, 10, 0},
  {0, 0, 11, 2, 0, 170, 0},
  {0, 0, 11, 3, 256, 170, 0},
  {6, 17, 4, 1, 32, 180, 0},
  {6, 17, 4, 1, 32, 180, 0},
  {6, 18, 4, 2, 32, 180, 0},
  {6, 18, 4, 2, 32, 180, 0},
  {0, 32, 10, 4, 160, 120, 0},
  {0, 1, 11, 5, 0, 0, 0},
  {0, 1, 11, 6, 0, 0, 0},
  {0, 1, 11, 7, 256, 0, 0},
  {0, 1, 11, 8, 256, 0, 0},
  {6, 19, 4, 3, 32, 180, 0},
  {6, 19, 4, 3, 32, 180, 0},
  {6, 20, 4, 4, 32, 180, 0},
  {6, 20, 4, 4, 32, 180, 0},
  {0, 32, 10, 9, 160, 120, 0},
  {0, 2, 11, 10, 0, 0, 0},
  {0, 2, 11, 11, 0, 0, 0},
  {0, 2, 11, 12, 256, 0, 0},
  {0, 2, 11, 13, 256, 0, 0},
  {6, 21, 4, 5, 32, 180, 0},
  {6, 21, 4, 5, 32, 180, 0},
  {6, 22, 4, 6, 32, 180, 0},
  {6, 22, 4, 6, 32, 180, 0},
};
MOVIE_ITEM Movie_item1[12] = {
  {6, 16, 4, 7, 32, 180, 0},
  {6, 16, 4, 7, 32, 180, 0},
  {6, 17, 4, 8, 32, 180, 0},
  {6, 17, 4, 8, 32, 180, 0},
  {6, 18, 4, 9, 32, 180, 0},
  {6, 18, 4, 9, 32, 180, 0},
  {6, 19, 4, 10, 32, 180, 0},
  {6, 19, 4, 10, 32, 180, 0},
  {6, 20, 4, 11, 32, 180, 0},
  {6, 20, 4, 11, 32, 180, 0},
  {6, 21, 4, 12, 32, 180, 0},
  {6, 21, 4, 12, 32, 180, 0},
};
MOVIE_ITEM Movie_item2[18] = {
  {6, 16, 4, 13, 32, 180, 0},
  {6, 16, 4, 13, 32, 180, 0},
  {6, 17, 4, 14, 32, 180, 0},
  {6, 17, 4, 14, 32, 180, 0},
  {6, 18, 4, 15, 32, 196, 0},
  {6, 18, 4, 15, 32, 196, 0},
  {6, 19, 4, 16, 32, 180, 0},
  {6, 19, 4, 16, 32, 180, 0},
  {6, 20, 4, 17, 32, 196, 0},
  {6, 20, 4, 17, 32, 196, 0},
  {6, 21, 4, 18, 32, 180, 0},
  {6, 21, 4, 18, 32, 180, 0},
  {6, 22, 4, 19, 32, 180, 0},
  {6, 22, 4, 19, 32, 180, 0},
  {6, 23, 4, 20, 32, 196, 0},
  {6, 23, 4, 20, 32, 196, 0},
  {6, 24, 4, 21, 32, 196, 0},
  {6, 24, 4, 21, 32, 196, 0},
};
uchar D_movie_1013C[5] = { 0x00, 0x00, 0x00, 0x00, 0x00 };
uchar D_movie_10141[5] = { 0x05, 0x0a, 0x15, 0x18, 0x18 };
char Opening_src_name[] = "opening.c";
extern uchar Movie_tim_head[0x14];

#pragma cplusplus on
extern "C" {
uchar Movie_skip_ok;
uchar Movie_skip_st;
uchar Movie_fade_flg;
uchar Movie_fade_no;
ushort Movie_state_bak;
ushort Movie_state;
ushort Movie_frame;
ushort Movie_step;
uchar Movie_fade_st;
ulong Movie_skip_cnt;
MOVIE_ITEM *pMovie_item;
short Movie_item_num;
ulong Movie_item_mask;
ushort Movie_blink_cnt;
ushort Movie_zoom_cnt;
ushort Movie_bgm;
uchar *Movie_free_bak;
ushort Movie_bgm_none;
short Movie_blink;
short Movie_zoom_step;
POLY_FT4 Movie_ft4[2][32];
ulong D_movie_1D6CC;
}
#pragma cplusplus off

/* Load buffers: the sprite textures, and the two background pictures (the file goes after the TIM header). */
#define MOVIE_BUF (Free_work_buf + 0x70000 - 0x6000)
#define MOVIE_BUF2 (Free_work_buf + 0x20000 - 0x6000)
#define MOVIE_BUF3 (Free_work_buf + 0x40000 + 0x2000)
#define BUF_OFS(buf, o) ((uchar *)((ulong)(buf) + (o)))

#define MOVIE_BG_SET(buf, n)                                    \
  memcpy(buf, Movie_tim_head, n);                                \
  if (!Tera_tex_load(0xbb, buf, 1, 0)) {                          \
    DEBUG_MES("Texture load error\n");                        \
  }                                                             \
  Bg_tex_mode = 0

#define MOVIE_FREE_ALL()                                        \
  Spr_tex_free(0x12);                                             \
  Spr_tex_free(0x13);                                             \
  Spr_tex_free(0x14);                                             \
  Spr_tex_free(0x15);                                             \
  Spr_tex_free(0x16);                                             \
  Spr_tex_free(0x17);                                             \
  Spr_tex_free(0x18);                                             \
  Spr_tex_free(0x19);                                             \
  Spr_tex_free(0x1a);                                             \
  Spr_tex_free(0x1b);                                             \
  Spr_tex_free(0x1e);                                             \
  Spr_tex_free(0x1f);                                             \
  Spr_tex_free(0xbb)

void Opening_task(void) {
  if (Game_req_flg & 4) {
    Game_reset();
    return;
  }
  switch (pCtcb->Routine) {
    case 0:
      Movie_setup();
      if (pCtcb->Stop) {
        break;
      }
      pCtcb->Routine = 1;
    case 1:
      if (Movie_skip_ok && (G.Padd1_trg & PADD_START)) {
        if (!Movie_skip_st) {
          Movie_skip_st = 1;
          if (G.Status_flg & STAT_XA_PLAY) {
            Xa_stop();
          }
          Fade_rtn = 0;
          Movie_fade_flg = 8;
          Movie_fade_no = 0;
          Movie_fade_out();
          Movie_state_bak = Movie_state;
          Movie_frame = 0;
          switch (Movie_state) {
            case 0:
            case 1:
              Movie_step = 6;
              break;
            case 2:
              Movie_step = 7;
              break;
            case 3:
              Movie_step = 10;
              break;
          }
          Movie_state = 4;
        }
        if (Movie_skip_st == 2) {
          Movie_skip_st = 3;
          Movie_state = Movie_state_bak = 4;
          Movie_fade_st = 3;
        }
      }
      Movie_fade_tbl[Movie_fade_st]();
      if (pCtcb->Stop) {
        break;
      }
      Movie_script_tbl[Movie_state]();
      if (pCtcb->Stop) {
        break;
      }
      Movie_draw();
      Movie_skip_cnt++;
      if (Movie_skip_cnt == -1) {
        Movie_skip_cnt = 401;
      }
      Task_sleep(1);
      return;
  }
}

void Movie_item_update(void) {
  MOVIE_ITEM *p = pMovie_item;
  ulong i = 0;

  do {
    if (p->Attr & 0x10) {
      p->Flg = 0;
    }
    i++;
    p++;
  } while (i < Movie_item_num);
  if (Movie_skip_st == 1) {
    Movie_skip_cnt = 0;
    if (!Fade_rtn && Fade_status(0)) {
      Movie_item_mask = 0;
      Movie_item_set(0, 1);
      Movie_skip_st = 2;
      Movie_state = Movie_state_bak;
      Movie_frame = 0x5a;
    }
  }
}

static inline void Movie_end(void) {
  Movie_fade_st = 3;
  Movie_state = 4;
}

void Movie_setup(void) {
  char Name[] = "common/datu/open00.adt";

  D_movie_1013C[0] = 0;
  D_movie_1013C[1] = 0;
  D_movie_1013C[2] = 0;
  D_movie_1013C[3] = 0;
  D_movie_1013C[4] = 0;
  D_movie_10141[0] = 5;
  D_movie_10141[1] = 10;
  D_movie_10141[2] = 21;
  D_movie_10141[3] = 24;
  D_movie_10141[4] = 24;
  Movie_item0[2].y = 10;
  Movie_item0[3].y = 10;
  Movie_item0[4].y = 170;
  Movie_item0[5].y = 170;
  Movie_spr_tbl[4].W = 200;
  Movie_spr_tbl[4].H = 200;
  Movie_spr_tbl[9].W = 20;
  Movie_spr_tbl[9].H = 20;
  Task_suspend(0);
  Bg_set_mode(2, 0);
  G.Status_flg |= STAT_EVENT;
  SetGeomScreen(0xd0);
  Camera_fov_set(0, 0x3c);
  Main.Vloop = 0;
  Movie_skip_ok = 1;
  Movie_fade_no = 0;
  Movie_fade_st = 1;
  Movie_step = 0;
  Movie_frame = 0;
  Movie_item_mask = 0;
  Movie_blink_cnt = 0;
  Movie_zoom_cnt = 0;
  Movie_skip_st = 0;
  Movie_skip_cnt = 0;
  Movie_fade_flg = 0;
  if (G.System_flg & SYS_NEW_GAME) {
    if (G.System_flg & SYS_SURVIVOR) {
      Movie_end();
    } else if (G.Status_flg & STAT_CLAIRE) {
      if (G.Status_flg & STAT_SCENARIO_B) {
        Movie_state = 3;
      } else {
        Movie_state = 1;
      }
    } else {
      if (G.Status_flg & STAT_SCENARIO_B) {
        Movie_state = 2;
      } else {
        Movie_state = 0;
      }
    }
  } else if (G.System_flg & SYS_SURVIVOR) {
    Movie_end();
  } else {
    Movie_bgm = G.Save_area - 15;
    switch (Movie_bgm) {
      case 0:
        if (G.Status_flg & STAT_CLAIRE) {
          Movie_state = 1;
        } else {
          Movie_state = 0;
        }
        break;
      case 1:
        if (G.Status_flg & STAT_CLAIRE) {
          Movie_state = 3;
        } else {
          Movie_state = 2;
        }
        break;
      default:
        Movie_exit();
        return;
    }
  }
  Name[17] = '0';
  if (!Adt_load(Name, MOVIE_BUF, 4)) {
    Load_error(Opening_src_name, 523);
    return;
  }
  if (!Tera_tex_load(0x12, MOVIE_BUF, 1, 0x500)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Tera_tex_load(0x13, BUF_OFS(MOVIE_BUF, 0xa220), 1, 0x540)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Tera_tex_load(0x14, BUF_OFS(MOVIE_BUF, 0xcc40), 1, 0x580)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Tera_tex_load(0x15, BUF_OFS(MOVIE_BUF, 0x16e60), 1, 0x5c0)) {
    DEBUG_MES("Texture load error\n");
  }
  Name[17] = '1';
  if (!Adt_load(Name, MOVIE_BUF, 4)) {
    Load_error(Opening_src_name, 554);
    return;
  }
  if (!Tera_tex_load(0x16, MOVIE_BUF, 1, 0x600)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Tera_tex_load(0x17, BUF_OFS(MOVIE_BUF, 0xf220), 1, 0x640)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Tera_tex_load(0x18, BUF_OFS(MOVIE_BUF, 0x13040), 1, 0x680)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Tera_tex_load(0x19, BUF_OFS(MOVIE_BUF, 0x22260), 1, 0x6c0)) {
    DEBUG_MES("Texture load error\n");
  }
  Name[17] = '2';
  if (!Adt_load(Name, MOVIE_BUF, 4)) {
    Load_error(Opening_src_name, 585);
    return;
  }
  if (!Tera_tex_load(0x1a, MOVIE_BUF, 1, 0x700)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Tera_tex_load(0x1b, BUF_OFS(MOVIE_BUF, 0x90a0), 1, 0x740)) {
    DEBUG_MES("Texture load error\n");
  }
  Name[17] = '3';
  if (!Adt_load(Name, MOVIE_BUF, 4)) {
    Load_error(Opening_src_name, 607);
    return;
  }
  if (!Tera_tex_load(0x1e, MOVIE_BUF, 1, 0x780)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Tera_tex_load(0x1f, BUF_OFS(MOVIE_BUF, 0x8040), 1, 0x7c0)) {
    DEBUG_MES("Texture load error\n");
  }
  switch (Movie_state) {
    case 0:
    case 1:
      Movie_free_bak = G.pFree_work;
      G.pFree_work = MOVIE_BUF2;
      Movie_bgm = Swap16(0xff2b);
      pRoom_bgm = &Movie_bgm;
      Seq_ctr[0].Stop = 0;
      Seq_ctr[0].L = 100;
      Seq_ctr[0].R = 100;
      Snd_bgm_main();
      G.pFree_work = Movie_free_bak;
      Movie_item_num = 0x1c;
      pMovie_item = Movie_item0;
      Name[16] = '1';
      Name[17] = '0';
      if (!Adt_load(Name, BUF_OFS(MOVIE_BUF2, 0x14), 4)) {
        Load_error(Opening_src_name, 643);
        return;
      }
      Name[17] = '1';
      if (!Adt_load(Name, BUF_OFS(MOVIE_BUF3, 0x14), 4)) {
        Load_error(Opening_src_name, 648);
        return;
      }
      break;
    case 2:
      Movie_free_bak = G.pFree_work;
      G.pFree_work = MOVIE_BUF2;
      Movie_bgm = Swap16(0xff2c);
      pRoom_bgm = &Movie_bgm;
      Seq_ctr[0].Stop = 0;
      Seq_ctr[0].L = 100;
      Seq_ctr[0].R = 100;
      Snd_bgm_main();
      G.pFree_work = Movie_free_bak;
      Movie_item_num = 0xc;
      pMovie_item = Movie_item1;
      Name[16] = '1';
      Name[17] = '3';
      if (!Adt_load(Name, BUF_OFS(MOVIE_BUF2, 0x14), 4)) {
        Load_error(Opening_src_name, 668);
        return;
      }
      Name[17] = '4';
      if (!Adt_load(Name, BUF_OFS(MOVIE_BUF3, 0x14), 4)) {
        Load_error(Opening_src_name, 673);
        return;
      }
      break;
    case 3:
      Name[17] = '4';
      if (!Adt_load(Name, MOVIE_BUF, 4)) {
        Load_error(Opening_src_name, 680);
        return;
      }
      if (!Tera_tex_load(0x1e, MOVIE_BUF, 1, 0x780)) {
        DEBUG_MES("Texture load error\n");
      }
      if (!Tera_tex_load(0x1f, BUF_OFS(MOVIE_BUF, 0x8040), 1, 0x7c0)) {
        DEBUG_MES("Texture load error\n");
      }
      Movie_free_bak = G.pFree_work;
      G.pFree_work = MOVIE_BUF2;
      Movie_bgm = Swap16(0xff2c);
      pRoom_bgm = &Movie_bgm;
      Seq_ctr[0].Stop = 0;
      Seq_ctr[0].L = 100;
      Seq_ctr[0].R = 100;
      Snd_bgm_main();
      G.pFree_work = Movie_free_bak;
      Movie_item_num = 0x12;
      pMovie_item = Movie_item2;
      Name[16] = '1';
      Name[17] = '2';
      if (!Adt_load(Name, BUF_OFS(MOVIE_BUF2, 0x14), 4)) {
        Load_error(Opening_src_name, 714);
        return;
      }
      Name[17] = '4';
      if (!Adt_load(Name, BUF_OFS(MOVIE_BUF3, 0x14), 4)) {
        Load_error(Opening_src_name, 719);
        return;
      }
      break;
  }
  Movie_item_set(0, 1);
}

uchar Movie_tim_head[0x14] = {0x10, 0x00, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x0C, 0x58, 0x02, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x40, 0x01, 0xF0, 0x00};

void Movie_exit(void) {
  switch (pCtcb->Sub_rtn2) {
    case 0:
      if (!Fade_status(Movie_fade_no)) {
        Task_sleep(1);
        break;
      }
      pCtcb->Sub_rtn2 = 1;
    case 1:
      if (G.Status_flg & STAT_XA_PLAY) {
        Xa_stop();
      }
      Movie_bgm_none = 0xffff;
      pRoom_bgm = &Movie_bgm_none;
      Snd_bgm_main();
      Snd_sys_Allvoff();
      G.Status_flg &= ~STAT_EVENT;
      Bg_set_mode(2, 0);
      Fade_off(0);
      Fade_off(3);
      Main.Fade[3].Add = 0;
      Main.Fade[3].Kido = -1;
      Cd_vol = 0x78;
      MOVIE_FREE_ALL();
      Task_signal(0);
      pCtcb->Sub_rtn2 = 0;
      pCtcb->Sub_rtn = 0;
      pCtcb->Routine = 0;
      D_player_25978 = 0;
      D_player_2597C = 0;
      D_player_25980 = 0;
      Player_dead_flg = 0;
      Task_exit();
      break;
  }
}

void Movie_fade_in(void) {
  if (Movie_fade_flg & 1) {
    if (Fade_status(Movie_fade_no)) {
      Movie_fade_flg ^= 1;
      Movie_fade_st = 1;
    }
  } else {
    Fade_set((uchar)Movie_fade_no | 0x200, -256, 7, 1);
    Movie_fade_flg |= 1;
    Movie_fade_st = 0;
    Bg_set_mode(0, 0);
  }
}

void Movie_fade_out(void) {
  if (Movie_fade_flg & 2) {
    if (Fade_status(Movie_fade_no)) {
      Movie_fade_flg &= 0xfd;
      if (Movie_fade_flg & 4) {
        Movie_fade_st = 3;
        Movie_item_mask = 0;
        Movie_item_set(0, 1);
      } else {
        if (Movie_fade_flg & 8) {
          Movie_fade_st = 1;
        } else {
          Movie_fade_st = 0;
        }
        Movie_fade_flg &= 0xf7;
      }
      Bg_set_mode(2, 0);
    }
  } else {
    Fade_set((uchar)Movie_fade_no | 0x200, 0x100, 7, 1);
    Movie_fade_flg |= 2;
    Movie_fade_st = 2;
  }
}

void Movie_fade_none(void) {
}

void Movie_script0(void) {
  switch (Movie_step) {
    case 0:
      Fade_adjust2(3, 0, -256, 0);
      Snd_bgm_ctr(0x1000000);
      Cd_vol = 0x6b;
      Movie_frame = 0;
      Movie_step = 1;
      Movie_fade_no = 3;
      Xa_load(1, 1);
      break;
    case 1:
      if (Movie_frame == 0xf0) {
        MOVIE_BG_SET(MOVIE_BUF2, 0x14);
        Movie_fade_in();
      }
      if (Movie_frame == 0x1a4) {
        Xa_start();
      }
      if (Movie_frame == 0x1ae) {
        Movie_item_mask = 3;
        Movie_item_set(7, 1);
      }
      if (Movie_frame == 0x319) {
        Movie_item_mask = 3;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x337) {
        Movie_fade_out();
        Movie_fade_flg = 8;
        Movie_item_mask = 0x3c;
        Movie_item_set(0x17, 0);
        Movie_step = 2;
        Movie_frame = 0;
        Xa_load(1, 2);
      }
      break;
    case 2:
      if (Movie_frame == 0x40) {
        Xa_start();
      }
      if (Movie_frame == 0x4a) {
        Movie_item_mask = 0xc0;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x15d) {
        Movie_item_mask = 0xc0;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x167) {
        Movie_item_mask = 0x300;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x36b) {
        Movie_item_mask = 0x300;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x389) {
        Movie_item_mask = 0x3c;
        Movie_item_set(0x1b, 0);
        Movie_item_mask = 0x400;
        Movie_item_set(0x47, 0);
        Movie_step = 3;
        Movie_frame = 0;
        Xa_load(1, 3);
      }
      break;
    case 3:
      if (Movie_frame == 0x5e) {
        Movie_item_mask = 0x2800;
        Movie_item_set(7, 0);
        Xa_start();
      }
      if (Movie_frame == 0x68) {
        Movie_item_mask = 0x18000;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0xcc) {
        Movie_item_mask = 0x400;
        Movie_item_set(0x4b, 0);
      }
      if (Movie_frame == 0x141) {
        Movie_item_mask = 0x18000;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x15f) {
        MOVIE_BG_SET(MOVIE_BUF3, 0x20);
        Movie_fade_in();
        Movie_item_mask = 0x2800;
        Movie_item_set(11, 0);
        Movie_step = 4;
        Movie_frame = 0;
      }
      break;
    case 4:
      if (Movie_frame == 0x5e) {
        Movie_item_mask = 0;
        Movie_item_set(0, 1);
        Xa_play(1, 4);
      }
      if (Movie_frame == 0x68) {
        Movie_item_mask = 0x60000;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x226) {
        Movie_item_mask = 0x60000;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x244) {
        Movie_fade_out();
        Movie_fade_flg = 8;
        Movie_item_mask = 0x80000;
        Movie_item_set(0x27, 0);
        Movie_step = 5;
        Movie_frame = 0;
        Xa_load(1, 5);
      }
      break;
    case 5:
      if (Movie_frame == 0x60) {
        Movie_item_mask = 0x500000;
        Movie_item_set(7, 0);
        Xa_start();
      }
      if (Movie_frame == 0x6a) {
        Movie_item_mask = 0x3000000;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x105) {
        Movie_item_mask = 0x3000000;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x10f) {
        Movie_item_mask = 0xc000000;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x105) {
        Movie_item_mask = 0x80000;
        Movie_item_set(0x2b, 0);
      }
      if (Movie_frame == 0x1bd) {
        Movie_item_mask = 0xc000000;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x1bd) {
        Snd_bgm_fade_ON(0x78, 0x18);
        Fade_rtn = 0;
        Movie_fade_flg = 8;
        Movie_fade_no = 0;
        Movie_skip_ok = 0;
        Movie_skip_st = 2;
        Movie_fade_out();
      }
      if (Movie_frame > 0x1bd && Fade_status(Movie_fade_no)) {
        Movie_skip_ok = 1;
        Movie_item_mask = 0;
        Movie_item_set(0, 1);
        Movie_step = 6;
        Movie_frame = 0;
      }
      break;
    case 6:
      if (Movie_frame == 100 && !Fade_rtn) {
        Snd_stop(5, 0);
        G.Status_flg &= ~STAT_EVENT;
        MOVIE_FREE_ALL();
        Movie_start(3, 0);
        Movie_step = 7;
        Movie_frame = 0;
      }
      break;
    case 7:
      if (!(G.System_flg & SYS_MOVIE)) {
        Movie_step = 9;
        Movie_frame = 0;
        if (Movie_skip_flg == 1) {
          Movie_fade_st = 3;
          Movie_state = 4;
        } else {
          Movie_start(0xf, 0);
        }
      }
      break;
    case 8:
    case 9:
      if (!(G.System_flg & SYS_MOVIE)) {
        Movie_fade_st = 3;
        Movie_state = 4;
      }
      break;
    case 10:
      break;
  }
  Movie_frame++;
}

void Movie_script1(void) {
  switch (Movie_step) {
    case 0:
      Fade_adjust2(3, 0, -256, 0);
      Snd_bgm_ctr(0x1000000);
      Cd_vol = 0x6b;
      Movie_frame = 0;
      Movie_step = 1;
      Movie_fade_no = 3;
      Xa_load(1, 6);
      break;
    case 1:
      if (Movie_frame == 0xf0) {
        Xa_start();
      }
      if (Movie_frame == 0xfa) {
        Movie_item_mask = 3;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x20b) {
        Movie_item_mask = 3;
        Movie_item_set(11, 0);
        Movie_frame = 0;
        Movie_step = 2;
      }
      break;
    case 2:
      if (Movie_frame == 1) {
        Xa_play(1, 7);
      }
      if (Movie_frame == 11) {
        Movie_item_mask = 0xc;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0xbe) {
        Xa_play(1, 8);
      }
      if (Movie_frame == 0x184) {
        Movie_item_mask = 0xc;
        Movie_item_set(11, 0);
        MOVIE_BG_SET(MOVIE_BUF2, 0x14);
        Movie_fade_in();
        Movie_frame = 0;
        Movie_step = 3;
      }
      break;
    case 3:
      if (Movie_frame == 0x80) {
        Xa_play(1, 9);
      }
      if (Movie_frame == 0x8a) {
        Movie_item_mask = 0x30;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x150) {
        Movie_item_mask = 0x30;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x18c) {
        Movie_fade_out();
        Movie_fade_flg = 8;
        Movie_frame = 0;
        Movie_step = 4;
      }
      break;
    case 4:
      if (Movie_frame == 0x3c) {
        Xa_play(1, 10);
      }
      if (Movie_frame == 0x46) {
        Movie_item_mask = 0xc0;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x112) {
        Movie_item_mask = 0xc0;
        Movie_item_set(11, 0);
        Movie_frame = 0;
        Movie_step = 5;
      }
      break;
    case 5:
      if (Movie_frame == 1) {
        Xa_play(1, 11);
      }
      if (Movie_frame == 11) {
        Movie_item_mask = 0x300;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0xfd) {
        Movie_item_mask = 0x300;
        Movie_item_set(11, 0);
        MOVIE_BG_SET(MOVIE_BUF3, 0x20);
        Movie_fade_in();
        Movie_frame = 0;
        Movie_step = 6;
      }
      break;
    case 6:
      if (Movie_frame == 0x80) {
        Xa_play(1, 12);
      }
      if (Movie_frame == 0x8a) {
        Movie_item_mask = 0xc00;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x133) {
        Movie_item_mask = 0xc00;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x205) {
        Snd_bgm_fade_ON(0x78, 0x18);
        Fade_rtn = 0;
        Movie_fade_flg = 8;
        Movie_fade_no = 0;
        Movie_fade_out();
        Movie_skip_ok = 0;
        Movie_skip_st = 2;
      }
      if (Movie_frame > 0x205 && Fade_status(Movie_fade_no)) {
        Movie_item_mask = 0;
        Movie_item_set(0, 1);
        Movie_skip_ok = 1;
        Movie_step = 7;
        Movie_frame = 0;
      }
      break;
    case 7:
      if (Movie_frame == 100 && !Fade_rtn) {
        G.Status_flg &= ~STAT_EVENT;
        Snd_stop(5, 0);
        MOVIE_FREE_ALL();
        Movie_start(3, 0);
        Movie_step = 8;
        Movie_frame = 0;
      }
      break;
    case 8:
      if (!(G.System_flg & SYS_MOVIE)) {
        Movie_step = 10;
        Movie_frame = 0;
        if (Movie_skip_flg == 1) {
          Movie_fade_st = 3;
          Movie_state = 4;
        } else {
          Sys_heap_report(&Sys_heap);
          Movie_start(0x10, 0);
        }
      }
      break;
    case 9:
    case 10:
      if (!(G.System_flg & SYS_MOVIE)) {
        Movie_fade_st = 3;
        Movie_state = 4;
      }
      break;
    case 11:
      break;
  }
  Movie_frame++;
}

void Movie_script2(void) {
  switch (Movie_step) {
    case 0:
      Fade_adjust2(3, 0, -256, 0);
      Snd_bgm_ctr(0x1000000);
      Cd_vol = 0x6b;
      Movie_frame = 0;
      Movie_step = 1;
      Movie_fade_no = 3;
      Xa_load(1, 6);
      break;
    case 1:
      if (Movie_frame == 0xf0) {
        Xa_start();
      }
      if (Movie_frame == 0xfa) {
        Movie_item_mask = 3;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x20b) {
        Movie_item_mask = 3;
        Movie_item_set(11, 0);
        Movie_frame = 0;
        Movie_step = 2;
      }
      break;
    case 2:
      if (Movie_frame == 1) {
        Xa_play(1, 7);
      }
      if (Movie_frame == 11) {
        Movie_item_mask = 0xc;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x1b6) {
        Movie_item_mask = 0xc;
        Movie_item_set(11, 0);
        Movie_frame = 0;
        Movie_step = 3;
      }
      break;
    case 3:
      if (Movie_frame == 10) {
        Xa_play(1, 8);
      }
      if (Movie_frame == 20) {
        Movie_item_mask = 0x30;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x8c) {
        Movie_item_mask = 0x30;
        Movie_item_set(11, 0);
        Movie_frame = 0;
        Movie_step = 4;
      }
      break;
    case 4:
      if (Movie_frame == 1) {
        Xa_play(1, 9);
      }
      if (Movie_frame == 11) {
        Movie_item_mask = 0xc0;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x142) {
        Movie_item_mask = 0xc0;
        Movie_item_set(11, 0);
        MOVIE_BG_SET(MOVIE_BUF2, 0x14);
        Movie_fade_in();
        Movie_frame = 0;
        Movie_step = 5;
      }
      break;
    case 5:
      if (Movie_frame == 0x80) {
        Xa_play(1, 14);
      }
      if (Movie_frame == 0x151) {
        Movie_fade_out();
        Movie_fade_flg = 8;
        Movie_frame = 0;
        Movie_step = 6;
      }
      break;
    case 6:
      if (Movie_frame == 0x5a) {
        Xa_play(1, 10);
      }
      if (Movie_frame == 100) {
        Movie_item_mask = 0x300;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x150) {
        Movie_item_mask = 0x300;
        Movie_item_set(11, 0);
        Movie_frame = 0;
        Movie_step = 7;
      }
      break;
    case 7:
      if (Movie_frame == 1) {
        Xa_play(1, 11);
      }
      if (Movie_frame == 11) {
        Movie_item_mask = 0xc00;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x10a) {
        Movie_item_mask = 0xc00;
        Movie_item_set(11, 0);
        Movie_frame = 0;
        Movie_step = 8;
      }
      break;
    case 8:
      if (Movie_frame == 1) {
        Xa_play(1, 12);
      }
      if (Movie_frame == 11) {
        Movie_item_mask = 0x3000;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x1b9) {
        Movie_item_mask = 0x3000;
        Movie_item_set(11, 0);
        MOVIE_BG_SET(MOVIE_BUF3, 0x20);
        Movie_fade_in();
      }
      if (Movie_frame == 0x1c3) {
        Movie_item_mask = 0xc000;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x2e2) {
        Movie_item_mask = 0xc000;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x300) {
        Movie_frame = 0;
        Movie_step = 9;
      }
      break;
    case 9:
      if (Movie_frame == 1) {
        Xa_play(1, 13);
      }
      if (Movie_frame == 11) {
        Movie_item_mask = 0x30000;
        Movie_item_set(7, 0);
      }
      if (Movie_frame == 0x181) {
        Movie_item_mask = 0x30000;
        Movie_item_set(11, 0);
      }
      if (Movie_frame == 0x253) {
        Snd_bgm_fade_ON(0x78, 0x18);
        Fade_rtn = 0;
        Movie_fade_flg = 8;
        Movie_fade_no = 0;
        Movie_fade_out();
        Movie_skip_ok = 0;
        Movie_skip_st = 2;
      }
      if (Movie_frame > 0x253 && Fade_status(Movie_fade_no)) {
        Movie_item_mask = 0;
        Movie_item_set(0, 1);
        Movie_skip_ok = 1;
        Movie_step = 10;
        Movie_frame = 0;
      }
      break;
    case 10:
      if (Movie_frame == 100 && !Fade_rtn) {
        G.Status_flg &= ~STAT_EVENT;
        Snd_stop(5, 0);
        MOVIE_FREE_ALL();
        Movie_start(3, 0);
        Movie_step = 11;
        Movie_frame = 0;
      }
      break;
    case 11:
      if (!(G.System_flg & SYS_MOVIE)) {
        Movie_step = 13;
        Movie_frame = 0;
        if (Movie_skip_flg == 1) {
          Movie_fade_st = 3;
          Movie_state = 4;
        } else {
          Movie_start(0x10, 0);
        }
      }
      break;
    case 12:
    case 13:
      if (!(G.System_flg & SYS_MOVIE)) {
        Movie_fade_st = 3;
        Movie_state = 4;
      }
      break;
    case 14:
      break;
  }
  Movie_frame++;
}

void Movie_draw(void) {
  MOVIE_ITEM *pI;
  MOVIE_TEX *pT;
  POLY_FT4 *p;
  short u2;
  short x;
  short y;
  short v2;
  short x2;
  ulong n;
  long Tp;
  long Col;
  POLY_FT4 *pP;
  short y2;

  if (Movie_blink_cnt) {
    Movie_blink_cnt--;
    Movie_blink = 0;
  } else {
    Movie_blink_cnt = 10;
    Movie_blink = -1;
  }
  if (Movie_zoom_cnt) {
    Movie_zoom_cnt--;
    Movie_zoom_step = 0;
  } else {
    Movie_zoom_cnt = 3;
    Movie_zoom_step = -1;
  }
  pP = Movie_ft4[G.Cbuf_id];
  pI = pMovie_item;
  n = Movie_item_num;
  do {
    n--;
    if (pI->Attr & 0x10) {
      pI->Flg = 0;
    }
    p = pP;
    if (pI->Flg & ITEMF_SHOW) {
      switch (pI->Attr >> 4) {
        case 0:
          pT = &Movie_spr_tbl[pI->No];
          if (pI->Flg & ITEMF_FADE_IN) {
            pI->Rgb += 0x20202;
            if (pI->Rgb >= 0x606060) {
              pI->Rgb = 0x606060;
              pI->Flg &= 0xfb;
              pI->Flg &= 0xfd;
            }
          }
          if (pI->Flg & ITEMF_FADE_OUT) {
            pI->Rgb -= 0x20202;
            if (pI->Rgb <= 0) {
              pI->Rgb = 0;
              pI->Flg &= 0xf7;
            }
          }
          Col = pI->Rgb + 0x2000000;
          p->tag = 4;
          Tp = 0xa0;
          if (pI->Flg & 0x10) {
            pI->y += Movie_blink;
            if (pI->No == 3 && pI->y < 0x50) {
              Movie_item0[2].Flg = 0;
              Movie_item0[3].Flg = 0;
              Movie_item0[4].Flg = 0;
              Movie_item0[5].Flg = 0;
            }
          }
          x = pI->x;
          y = pI->y;
          break;
        case 1:
          pT = &Movie_caption_tbl[pI->No];
          pI->Rgb = 0x808080;
          if (pI->Flg & ITEMF_FADE_OUT) {
            pI->Flg = 0;
          }
          Col = pI->Rgb + 0x2000000;
          p->tag = 0;
          Tp = 0x20;
          x = pI->x;
          y = pI->y;
          break;
        case 2:
          pT = &Movie_spr_tbl[pI->No];
          if (pI->Flg & ITEMF_FADE_IN) {
            pI->Rgb += 0x20202;
            if (pI->Rgb >= 0x606060) {
              pI->Rgb = 0x606060;
              pI->Flg &= 0xfb;
              pI->Flg &= 0xfd;
            }
          }
          if (pI->Flg & ITEMF_FADE_OUT) {
            pI->Rgb -= 0x10101;
            if (pI->Rgb <= 0) {
              pI->Rgb = 0;
              pI->Flg &= 0xf7;
            }
          }
          Col = pI->Rgb + 0x2000000;
          p->tag = 4;
          Tp = 0xa0;
          if (pI->Flg & 0x20) {
            pT->W -= Movie_zoom_step * 2;
            pT->H -= Movie_zoom_step * 2;
            if (pT->W > 0xe6) {
              pI->Flg = 0;
            }
          }
          if (pI->Flg & 0x40) {
            pT->W += Movie_zoom_step * 2;
            pT->H += Movie_zoom_step * 2;
            if (pT->W < 10) {
              pI->Flg = 0;
            }
          }
          x = (320 - pT->W) / 2;
          y = (240 - pT->H) / 2;
          break;
      }
      x2 = x + pT->W;
      if (pT->W == 0) {
        x2 += 0x100;
      }
      y2 = y + pT->H;
      u2 = pT->U + pT->Du;
      if (pT->U == 0) {
        u2 += 0x100;
      }
      v2 = pT->V + pT->Dv;
      *(ulong *)&p->r0 = Swap32(Col);
      p->x0 = x;
      p->y0 = y;
      p->u0 = pT->U;
      p->v0 = pT->V;
      p->clut = pT->Clut;
      p->x1 = x2;
      p->y1 = y;
      p->u1 = u2 > 0xff ? 0xff : u2;
      p->v1 = pT->V;
      p->tpage = Tp + pT->Tpage;
      p->x2 = x;
      p->y2 = y2;
      p->u2 = pT->U;
      p->v2 = v2 > 0xff ? 0xff : v2;
      p->x3 = x2;
      p->y3 = y2;
      p->u3 = u2 > 0xff ? 0xff : u2;
      p->v3 = v2 > 0xff ? 0xff : v2;
      p->clut = 0;
      if (pT->Tpage == 0x1e || pT->Tpage == 0x1f) {
        p->code = 0;
      } else if (pI->No == 4 || pI->No == 9) {
        p->code = 2;
        p->tag = 1;
      }
      if (pT->Tpage == 0x1e || pT->Tpage == 0x1f) {
        Spr_ft4_put(p, pT->Tpage, pI->Abr, ((pT->Tpage + 0x1e0) << 6) | 0x10);
      } else {
        Spr_ft4_put(p, pT->Tpage, pI->Abr, ((pT->Tpage + 0x1e2) << 6) | 0x10);
      }
      pP++;
    }
    pI++;
  } while (n);
}

void Movie_item_set(uchar a, uchar Clear) {
  MOVIE_ITEM *p = pMovie_item;
  ulong i = 0;

  do {
    if ((Movie_item_mask >> i) & 1) {
      p->Flg = a;
    } else if (Clear) {
      p->Flg = 0;
    }
    if (p->Attr & 0x10) {
      p->Flg = 0;
    }
    i++;
    p++;
  } while (i < Movie_item_num);
}

void Fade_adjust2(long n, long Kido, ulong Rgb, ulong *pRect) {
  FADE *p;
  GLOBAL *pG;

  p = &Main.Fade[n];
  pG = &G;
  Rgb |= p->T[0].code << 24;
  p->Kido = (short)Kido;
  *(ulong *)&p->T[0].r0 = Swap32(Rgb);
  *(ulong *)&p->T[1].r0 = Swap32(Rgb);
  if (pRect) {
    *(ulong *)&p->T[0].x0 = pRect[0];
    *(ulong *)&p->T[0].w = pRect[1];
    *(ulong *)&p->T[1].x0 = pRect[0];
    *(ulong *)&p->T[1].w = pRect[1];
  } else {
    *(ulong *)&p->T[0].x0 = 0;
    *(ulong *)&p->T[0].w = Swap_half32(0xf00140);
    *(ulong *)&p->T[1].x0 = 0;
    *(ulong *)&p->T[1].w = Swap_half32(0xf00140);
  }
}
