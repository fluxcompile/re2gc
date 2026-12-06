#include "re2.h"
#include "boot.h"
#include "byteorder.h"
#include "d_put.h"
#include "debug_print.h"
#include "hsd_func.h"
#include "movie.h"
#include "msl_func.h"
#include "pad.h"
#include "prim.h"
#include "screens.h"
#include "sound.h"
#include "sub.h"
#include "sys.h"
#include "system.h"
#include "tera.h"

/* The sequence between the debug menu and loading the game: warning and license screens, the title movie, then
   the title screen with the scenario choice. Boot_title runs once per frame. */

#pragma pool_data off

/* TIM image header without a CLUT, little-endian. */
typedef struct TIM_HEAD {
  ulong id;       /* 0x00 */
  ulong flag;     /* 0x04 */
  ulong size;     /* 0x08 */
  ulong pos;      /* 0x0C */
  ulong wh;       /* 0x10: width, height */
} TIM_HEAD;

long Tera_sprt_abr_set(short a, short b, SPRT *pSp, float z, uchar tex, ushort n, ushort f);
long Tera_fill_set(short a, short b, float x, float y, float z, short d, short e, short f, float g, uchar r,
                 uchar gr, uchar bl, uchar al);

long Boot_title_in(void);
long Boot_title_sel(void);
long Boot_movie(void);
long Boot_warning(void);
long Boot_tex_load(void);
void Boot_menu_trans(void);
void Boot_logo_trans(void);
void Boot_bg_trans(void);

void Boot_title(void) {
  long Ret;

  switch (Boot_work.title_step) {
  case 0:
    if (Boot_warning() == 1) {
      Boot_work.bg = 0;
      Boot_tex_load();
      Boot_work.title_step++;
    }
    break;
  case 1:
    if (Boot_movie() == 1) {
      Boot_work.title_step++;
    }
    break;
  case 2:
    if (Boot_title_in() == 1) {
      Boot_work.title_step++;
    }
    break;
  case 3:
    Ret = Boot_title_sel();
    if (Ret == 0) {
      Boot_work.title_step++;
      Boot_work.sub = 0;
    } else if (Ret == 1) {
      Boot_work.title_step++;
      Boot_work.sub = 1;
    }
    break;
  case 4:
    if (Scr_fade_status(0) <= 0) {
      Boot_work.r = Boot_work.g = Boot_work.b = 0;
      if (Boot_work.sub == 0) {
        Boot_work.disp = 0;
        Boot_work.bg = 0;
        Boot_work.title_step = 1;
      } else {
        Boot_work.title_step = 5;
        Boot_work.bg = 0;
        Boot_work.disp = 0;
      }
    }
    break;
  case 5:
    if (Scr_fade_status(0) <= 0) {
      Boot_work.cur = 2;
    }
    break;
  }
  Boot_bg_trans();
  Boot_logo_trans();
  Boot_menu_trans();
}

/* Fades the title screen in and moves the logo into place. */
long Boot_title_in(void) {
  switch (Boot_work.sub) {
  case 0:
    Boot_work.sub++;
    Boot_work.bg = 2;
    Boot_work.time = 22;
    Boot_work.blink_add = 2;
    Boot_work.blink = 0;
    Boot_work.disp = 1;
    Scr_fade_set(1, -0x1000, 1, 1, 1, 0);
    break;
  case 1:
    if (Boot_work.time >= 0) {
      Boot_work.time--;
      Boot_work.logo_y = Boot_work.time * (Boot_work.time * 46) / (46 * 46) - 46;
    } else {
      Boot_work.sub++;
    }
    break;
  case 2:
    Boot_work.sub++;
    break;
  case 3:
    Boot_work.wait = 600;
    Boot_work.sub = 0;
    Boot_work.title_step++;
    break;
  }
  return 0;
}

/* The scenario choice. Returns 0 when it timed out, 1 when a scenario was chosen, else 2. */
long Boot_title_sel(void) {
  Boot_work.wait--;
  if (Boot_work.wait == 0) {
    Scr_fade_set(2, 0x200, 1, 1, 1, 0);
    return 0;
  }
  if ((Pad_status[0].Down & PAD_BUTTON_UP) || (Pad_status[0].Down & PAD_STICK_UP)) {
    if (Boot_work.select != 0) {
      Boot_work.select = 0;
      Snd_se_stad(0x4040000, 0);
      Boot_work.blink = 0;
      Boot_work.blink_add = 2;
    }
    Boot_work.wait = 600;
  } else if ((Pad_status[0].Down & PAD_BUTTON_DOWN) || (Pad_status[0].Down & PAD_STICK_DOWN)) {
    if (Boot_work.select == 0) {
      Boot_work.select = 1;
      Snd_se_stad(0x4040000, 0);
      Boot_work.blink = 0;
      Boot_work.blink_add = 2;
    }
    Boot_work.wait = 600;
  }
  if (Pad_status[0].Down & (PAD_BUTTON_START | PAD_BUTTON_A)) {
    Boot_work.disp = 2;
    Boot_work.chara = Boot_work.select;
    Snd_se_stad(0x4060000, 0);
    Scr_fade_set(2, 0x400, 1, 1, 1, 0);
    return 1;
  }
  if (Pad_status[0].Down & PAD_BUTTON_B) {
    /* B is tested but does nothing. */
  }
  return 2;
}

/* Plays one of the two title movies; Start skips it. Returns 1 when done. */
long Boot_movie(void) {
  long n;
  long Play;
  long State;

  switch (Boot_work.sub) {
  case 0:
    Boot_work.sub++;
    Boot_work.bg = 0;
    Boot_work.disp = 0;
    Boot_work.r = Boot_work.g = Boot_work.b = 0;
    Hvqm_init();
    n = (HSD_Rand() & 0xFFFF) * 100 / 0x10000;
    DEBUG_PRINT("title movie %d", n);
    if (n < 50) {
      Hvqm_open("zmovie/titlece.sfd");
    } else {
      Hvqm_open("zmovie/titlele.sfd");
    }
    Hvqm_start();
    break;
  case 1:
    Play = 1;
    State = Hvqm_state_get();
    if (State == 0) {
      Play = 0;
    }
    if (Pad_status[0].Down & PAD_BUTTON_START) {
      Play = 0;
    }
    if (Play == 0) {
      Hvqm_stop();
      Hvqm_close();
      Boot_work.sub++;
      Boot_work.time = 2;
      Boot_work.r = Boot_work.g = Boot_work.b = 0;
    }
    if (State == 2) {
      Boot_work.sub++;
      Boot_work.time = 2;
      Boot_work.r = Boot_work.g = Boot_work.b = 0;
    }
    break;
  case 2:
    Boot_work.time--;
    Boot_work.r += 0x7F;
    Boot_work.g += 0x7F;
    Boot_work.b += 0x7F;
    if (Boot_work.time == 0) {
      Boot_work.sub++;
    }
    break;
  case 3:
    Boot_work.sub = 0;
    return 1;
  }
  return 0;
}

/* Warning picture, then (outside country 0) the license text. Returns 1 when done. */
long Boot_warning(void) {
  switch (Boot_work.sub) {
  case 0:
    if (Adt_load("common/datu/gwarning.adt", Boot_work.buf44, 4) == 0) {
      DEBUG_NOP();
    }
    if (Tera_tex_load(0xBB, Boot_work.buf44, 1, 0) == 0) {
      DEBUG_NOP();
    }
    Boot_work.bg = 1;
    Boot_work.time = 120;
    Boot_work.sub++;
    Scr_fade_set(2, -0x400, 1, 1, 1, 0);
    if (Boot_work.snd == 0) {
      Snd_common_load();
      Boot_work.snd = 1;
    }
    break;
  case 1:
    Boot_work.time--;
    if (Boot_work.time <= 0) {
      Scr_fade_set(2, 0x400, 1, 1, 1, 0);
      Boot_work.sub++;
      Boot_work.time = 0;
    }
    break;
  case 2:
    if (Scr_fade_status(0) <= 0) {
      Boot_work.bg = 0;
      Boot_work.sub++;
    }
    break;
  case 3:
    if (Boot_work.snd == 1) {
      if (Snd_load_ck(1) == 0) {
        break;
      }
      Snd_sys_core_set(0x10, 0);
    }
    Boot_work.snd = 2;
    if (Sys_work.Country == 0) {
      Boot_work.sub = 0;
      return 1;
    }
    Boot_work.sub++;
    break;
  case 4:
    Boot_work.time = 120;
    Boot_work.sub++;
    Scr_fade_set(2, -0x400, 1, 1, 1, 0);
    break;
  case 5:
  case 6:
    if (Boot_work.sub == 5) {
      Boot_work.time--;
      if (Boot_work.time <= 0) {
        Scr_fade_set(2, 0x400, 1, 1, 1, 0);
        Boot_work.sub++;
        Boot_work.time = 0;
      }
    } else if (Scr_fade_status(0) <= 0) {
      Boot_work.sub++;
      break;
    }
    Sys_work.Frame_rest = 0;
    D_put_text_select(0);
    D_put_text_rgba_set(0xFFFFFFFF);
    D_put_text_pos_set(0x10, 0xE0);
    D_put_text_flg_on(0x13);
    D_put_text_size_set(0x20, 0x20);
    D_put_text_print("Licensed by Nintendo");
    D_put_text_flg_and(-20);
    break;
  case 7:
    Boot_work.sub = 0;
    return 1;
  }
  return 0;
}

/* Loads the title screen's textures. */
long Boot_tex_load(void) {
  if (Adt_load("common/datu/title_bg.adt", Boot_work.buf44 + sizeof(TIM_HEAD), 4) == 0) {
    DEBUG_NOP();
  }
  ((TIM_HEAD *)Boot_work.buf44)->id = 0x10000000;
  ((TIM_HEAD *)Boot_work.buf44)->flag = 0x02000000;
  ((TIM_HEAD *)Boot_work.buf44)->size = Swap32(0x1E00C);
  ((TIM_HEAD *)Boot_work.buf44)->pos = 0;
  ((TIM_HEAD *)Boot_work.buf44)->wh = Swap32(0xF00100);
  if (Tera_tex_load(0xBB, Boot_work.buf44, 1, 0) == 0) {
    DEBUG_NOP();
  }
  /* The second header overwrites the end of the first image. */
  ((TIM_HEAD *)(Boot_work.buf44 + 0x1E000))->id = 0x10000000;
  ((TIM_HEAD *)(Boot_work.buf44 + 0x1E000))->flag = 0x02000000;
  ((TIM_HEAD *)(Boot_work.buf44 + 0x1E000))->size = Swap32(0xA00C);
  ((TIM_HEAD *)(Boot_work.buf44 + 0x1E000))->pos = 0;
  ((TIM_HEAD *)(Boot_work.buf44 + 0x1E000))->wh = Swap32(0xA00080);
  if (Tera_tex_load(0xBC, Boot_work.buf44 + 0x1E000, 1, 0) == 0) {
    DEBUG_NOP();
  }
  if (Dvd_part_read("common/datu/tmojipal.bin", Boot_work.buf44, 0x10220, 0x8220, 4) < 0) {
    return 0;
  }
  if (Tera_tex_load(0, Boot_work.buf44, 1, 0x8030) == 0) {
    return 0;
  }
  if (Adt_load("common/datu/tmoji2.bin", Boot_work.buf44, 4) == 0) {
    DEBUG_NOP();
  }
  if (Tera_tex_load(1, Boot_work.buf44, 1, 0x8070) == 0) {
    DEBUG_NOP();
  }
  if (Adt_load("common/datu/select.adt", Boot_work.buf48, 4) == 0) {
    DEBUG_NOP();
  }
  if (Tera_tex_load(2, Boot_work.buf48, 1, 0x80B0) == 0) {
    DEBUG_NOP();
  }
  return 1;
}

/* Draws the menu: a caption and the three lines with their shadows. */
void Boot_menu_trans(void) {
  SPRT Sp;
  SPRT Shadow;
  long Col;

  if (Boot_work.disp == 0) {
    return;
  }
  memset(&Sp, 0, sizeof(SPRT));
  Sp.x0 = 32;
  Sp.y0 = 198;
  Sp.w = 255;
  Sp.h = 24;
  Sp.u0 = 0;
  Sp.v0 = 66;
  if (Sys_work.Country == 1) {
    Sp.v0 = 90;
  }
  Sp.r0 = Sp.g0 = Sp.b0 = 0x80;
  Sp.code = 0xFF;
  Tera_sprt_set(5, 5, &Sp, 10.0f, 0, 1.0f, 2, 0xB0);

  memset(&Sp, 0, sizeof(SPRT));
  memset(&Shadow, 0, sizeof(SPRT));
  Shadow.x0 = 33;
  Shadow.y0 = 133;
  Shadow.w = 255;
  Shadow.h = 22;
  Shadow.u0 = 0;
  Shadow.v0 = 0;
  Shadow.r0 = Shadow.g0 = Shadow.b0 = 0x80;
  Shadow.code |= 2;
  Tera_sprt_abr_set(5, 6, &Shadow, 10.0f, 2, 2, 0xB0);
  Sp.x0 = 33;
  Sp.y0 = 132;
  Sp.w = 255;
  Sp.h = 22;
  Sp.u0 = 0;
  Sp.v0 = 0;
  Sp.r0 = Sp.g0 = Sp.b0 = 0x80;
  Sp.code |= 2;
  Tera_sprt_abr_set(5, 5, &Sp, 10.0f, 2, 1, 0xB0);

  Col = Boot_work.blink + 60;
  if (Boot_work.disp == 1) {
    Boot_work.blink += Boot_work.blink_add;
    if (Boot_work.blink == 0 || Boot_work.blink > 60) {
      Boot_work.blink_add *= -1;
    }
  }

  memset(&Sp, 0, sizeof(SPRT));
  memset(&Shadow, 0, sizeof(SPRT));
  Shadow.x0 = 33;
  Shadow.y0 = 151;
  Shadow.w = 255;
  Shadow.h = 22;
  Shadow.u0 = 0;
  Shadow.v0 = 22;
  Shadow.r0 = Shadow.g0 = Shadow.b0 = 0x50;
  Shadow.code |= 2;
  Tera_sprt_abr_set(5, 6, &Shadow, 10.0f, 2, 2, 0xB0);
  Sp.x0 = 33;
  Sp.y0 = 150;
  Sp.w = 255;
  Sp.h = 22;
  Sp.u0 = 0;
  Sp.v0 = 22;
  if (Boot_work.select == 0) {
    Sp.r0 = Sp.g0 = Sp.b0 = Col;
  } else {
    Sp.r0 = Sp.g0 = Sp.b0 = 60;
  }
  Sp.code |= 2;
  Tera_sprt_abr_set(5, 5, &Sp, 10.0f, 2, 1, 0xB0);

  memset(&Sp, 0, sizeof(SPRT));
  memset(&Shadow, 0, sizeof(SPRT));
  Shadow.x0 = 33;
  Shadow.y0 = 170;
  Shadow.w = 255;
  Shadow.h = 22;
  Shadow.u0 = 0;
  Shadow.v0 = 44;
  Shadow.r0 = Shadow.g0 = Shadow.b0 = 0x50;
  Shadow.code |= 2;
  Tera_sprt_abr_set(5, 6, &Shadow, 10.0f, 2, 2, 0xB0);
  Sp.x0 = 33;
  Sp.y0 = 169;
  Sp.w = 255;
  Sp.h = 22;
  Sp.u0 = 0;
  Sp.v0 = 44;
  if (Boot_work.select == 1) {
    Sp.r0 = Sp.g0 = Sp.b0 = Col;
  } else {
    Sp.r0 = Sp.g0 = Sp.b0 = 60;
  }
  Sp.code |= 2;
  Tera_sprt_abr_set(5, 5, &Sp, 10.0f, 2, 1, 0xB0);
}

/* Draws the logo, in three pieces. */
void Boot_logo_trans(void) {
  SPRT Sp;
  long n;

  if (Boot_work.disp == 0) {
    return;
  }
  memset(&Sp, 0, sizeof(SPRT));
  Sp.x0 = 22;
  Sp.y0 = Boot_work.logo_y + 76;
  Sp.u0 = 0;
  Sp.v0 = 0;
  Sp.w = 128;
  Sp.h = 80;
  Sp.r0 = 0x80;
  Sp.g0 = 0x80;
  Sp.b0 = 0x80;
  Sp.code |= 2;
  n = 2;
  Tera_sprt_abr_set(5, 6, &Sp, 10.0f, 0, n, 0x30);
  Sp.code = 0xFF;
  Tera_sprt_set(5, 5, &Sp, 10.0f, 0, 1.0f, 1, 0x70);

  Sp.x0 = 150;
  Sp.y0 = Boot_work.logo_y + 76;
  Sp.u0 = 0;
  Sp.v0 = 80;
  Sp.w = 128;
  Sp.h = 80;
  Sp.r0 = 0x80;
  Sp.g0 = 0x80;
  Sp.b0 = 0x80;
  Sp.code |= 2;
  n = 2;
  Tera_sprt_abr_set(5, 6, &Sp, 10.0f, 0, n, 0x30);
  Sp.code = 0xFF;
  Tera_sprt_set(5, 5, &Sp, 10.0f, 0, 1.0f, 1, 0x70);

  Sp.x0 = 278;
  Sp.y0 = Boot_work.logo_y + 76;
  Sp.u0 = 0;
  Sp.v0 = 160;
  Sp.w = 23;
  Sp.h = 80;
  if (Sys_work.Country != 0) {
    Sp.w = 32;
  }
  Sp.r0 = 0x80;
  Sp.g0 = 0x80;
  Sp.b0 = 0x80;
  Sp.code |= 2;
  n = 2;
  Tera_sprt_abr_set(5, 6, &Sp, 10.0f, 0, n, 0x30);
  Sp.code = 0xFF;
  Tera_sprt_set(5, 5, &Sp, 10.0f, 0, 1.0f, 1, 0x70);
}

/* Draws the background: 0: a plain color, 1: the warning picture, 2: the title picture. */
void Boot_bg_trans(void) {
  SPRT Sp;

  switch (Boot_work.bg) {
  case 0:
    Tera_fill_set(0xFF, 0xFF, 320.0f, 240.0f, -16769022.0f, 640, 480, 0, 1.0f, Boot_work.r, Boot_work.g,
                Boot_work.b, 0xFF);
    break;
  case 1:
    Tera_quad_set(0xFF, 0xFF, 320.0f, 240.0f, -16769022.0f, 640, 480, 0, 1.0f, 0xFF, 0, 0xFF, 0xFF, 0xBB);
    break;
  case 2:
    memset(&Sp, 0, sizeof(SPRT));
    Sp.x0 = 0;
    Sp.y0 = 0;
    Sp.u0 = 0;
    Sp.v0 = 0;
    Sp.r0 = Sp.g0 = Sp.b0 = 0x80;
    Sp.code = 0xFF;
    Sp.w = 255;
    Sp.h = 240;
    Tera_sprt_set(0xFF, 0xFF, &Sp, -16769022.0f, 0, 1.0f, 0xBB, 0);
    Sp.x0 = 255;
    Sp.y0 = G.Scrl_y;
    Sp.u0 = 0;
    Sp.v0 = 32;
    Sp.w = 64;
    Sp.h = 128;
    Tera_sprt_set(0xFF, 0xFF, &Sp, -16769022.0f, 0, 1.0f, 0xBC, 0);
    Sp.x0 = 255;
    Sp.y0 = G.Scrl_y + 128;
    Sp.u0 = 64;
    Sp.v0 = 32;
    Sp.w = 64;
    Sp.h = 112;
    Tera_sprt_set(0xFF, 0xFF, &Sp, -16769022.0f, 0, 1.0f, 0xBC, 0);
    break;
  }
  Tera_list_draw_bg();
}
