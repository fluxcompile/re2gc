#include "re2.h"
#include "debug_print.h"
#include "msl_func.h"
#include "sys.h"

/* A full-screen color fade (one channel), drawn with Tera_fill_set. */

long Tera_fill_set(short a, short b, float x, float y, float z, short d, short e, short f, float g, uchar r,
                 uchar gg, uchar bb, uchar aa);

typedef struct SCR_FADE_DRAW {
  long pad0;     /* 0x00 */
  uchar r;       /* 0x04 */
  uchar g;       /* 0x05 */
  uchar b;       /* 0x06 */
  uchar pad7;    /* 0x07 */
  short x;       /* 0x08 */
  short y;       /* 0x0A */
  long padC;     /* 0x0C */
  short w;       /* 0x10 */
  short h;       /* 0x12 */
} SCR_FADE_DRAW;

typedef struct SCR_FADE {
  long r;        /* 0x00 */
  long g;        /* 0x04 */
  long b;        /* 0x08 */
  long speed;    /* 0x0C */
  short level;   /* 0x10 */
  short pad12;   /* 0x12 */
  long pad14;    /* 0x14 */
  long kind;     /* 0x18 */
  SCR_FADE_DRAW d;   /* 0x1C */
} SCR_FADE;

SCR_FADE Scr_fade[1];

long Scr_fade_init(void) {
  memset(Scr_fade, 0, sizeof(SCR_FADE));
  return 1;
}

long Scr_fade_set(long kind, long speed, long r, long g, long b, long unused) {
  DEBUG_PRINT("fade %d %d %d %d %d %d", kind, speed, r, g, b, unused);
  Scr_fade[0].kind = kind;
  Scr_fade[0].speed = speed;
  Scr_fade[0].r = r > 0 ? 0xff : 0;
  Scr_fade[0].g = g > 0 ? 0xff : 0;
  Scr_fade[0].b = b > 0 ? 0xff : 0;
  Scr_fade[0].level = speed >= 0 ? 0 : speed + 0x8000;
  return 1;
}

long Scr_fade_status(long no) {
  DEBUG_PRINT("fade level %d", Scr_fade[no].level);
  return Scr_fade[no].level;
}

long Scr_fade_draw(void) {
  long i;
  ulong alpha;
  long lv;

  for (i = 0; i < 1; i++) {
    if (Scr_fade[i].level >= 0) {
      memset(&Scr_fade[i].d, 0, sizeof(SCR_FADE_DRAW));
      lv = Scr_fade[i].level >> 7;
      Scr_fade[i].d.r = lv & Scr_fade[i].r;
      Scr_fade[i].d.g = lv & Scr_fade[i].g;
      Scr_fade[i].d.b = lv & Scr_fade[i].b;
      Scr_fade[i].level += Scr_fade[i].speed;
      Scr_fade[i].d.x = 0;
      Scr_fade[i].d.y = 0;
      Scr_fade[i].d.w = 640;
      Scr_fade[i].d.h = 480;
      switch (Scr_fade[i].kind) {
      case 0:
        alpha = 0x80;
        break;
      case 1:
        alpha = 0xff;
        break;
      case 2:
        if (Scr_fade[i].d.r == 0xff) {
          alpha = 0xff;
          Scr_fade[i].d.r = Scr_fade[i].d.g = Scr_fade[i].d.b = 0;
        } else {
          alpha = Scr_fade[i].d.r;
          Scr_fade[i].d.r = Scr_fade[i].d.g = Scr_fade[i].d.b = 0;
        }
        break;
      }
      Tera_fill_set(0, 0, Scr_fade[i].d.x + Scr_fade[i].d.w / 2,
                  Scr_fade[i].d.y + Scr_fade[i].d.h / 2, 100.0f, Scr_fade[i].d.w,
                  Scr_fade[i].d.h, Scr_fade[i].kind, 1.0f, Scr_fade[i].d.r,
                  Scr_fade[i].d.g, Scr_fade[i].d.b, alpha);
    }
  }
  return 1;
}
