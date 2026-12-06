#ifndef BOOT_H
#define BOOT_H

/* The boot menu. */

#include "types.h"

typedef struct DBG_MENU {
  long menu;              /* 0x00 */
  long step;              /* 0x04 */
  long chara;             /* 0x08: scenario to load (0: leon, 1: claire) */
  long cur;               /* 0x0C */
  long movie;             /* 0x10 */
  long boot;              /* 0x14 */
  long title_step;        /* 0x18: step of the title sequence */
  long sub;               /* 0x1C: step inside the current function */
  long bg;                /* 0x20: background kind (Boot_bg_trans) */
  long disp;              /* 0x24: 0: no menu, 1: choosing (blinks), 2: chosen */
  long wait;              /* 0x28: frames until the movie plays again */
  long time;              /* 0x2C */
  long logo_y;            /* 0x30 */
  long blink_add;         /* 0x34 */
  long blink;             /* 0x38 */
  long snd;               /* 0x3C */
  long select;            /* 0x40 */
  uchar *buf44;           /* 0x44 */
  uchar *buf48;           /* 0x48 */
  uchar r;                /* 0x4C: backdrop color */
  uchar g;                /* 0x4D */
  uchar b;                /* 0x4E */
  uchar pad4F;            /* 0x4F */
} DBG_MENU;

extern DBG_MENU Boot_work;

#endif
