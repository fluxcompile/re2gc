#ifndef MOVIE_H
#define MOVIE_H

#include "types.h"

/* The texts and pictures that the opening and ending screens show over a movie or a background. */

/* MOVIE_ITEM.Flg */
#define ITEMF_SHOW 0x1
#define ITEMF_FADE_IN 0x4
#define ITEMF_FADE_OUT 0x8

typedef struct MOVIE_ITEM {
  uchar Flg;              /* 0x00 */
  uchar Attr;             /* 0x01 */
  uchar Abr;              /* 0x02 */
  uchar No;               /* 0x03, sprite or string */
  short x;                /* 0x04 */
  short y;                /* 0x06 */
  long Rgb;               /* 0x08 */
} MOVIE_ITEM;

typedef struct MOVIE_TEX {
  ushort Tpage;           /* 0x00 */
  ushort Clut;            /* 0x02 */
  uchar U;                /* 0x04 */
  uchar V;                /* 0x05 */
  uchar Du;               /* 0x06, size in the texture */
  uchar Dv;               /* 0x07 */
  uchar W;                /* 0x08, size on the screen */
  uchar H;                /* 0x09 */
} MOVIE_TEX;

/* Staff roll. */
typedef struct STAFF_ITEM {
  uchar Flg;              /* 0x00 */
  uchar Attr;             /* 0x01 */
  uchar Abr;              /* 0x02 */
  uchar Spr_no;           /* 0x03 */
  short x;                /* 0x04 */
  short y;                /* 0x06 */
} STAFF_ITEM;

typedef struct STAFF_TEX {
  uchar Tp;               /* 0x00 */
  uchar Cx;               /* 0x01 */
  ushort Cy;              /* 0x02 */
  uchar U;                /* 0x04 */
  uchar V;                /* 0x05 */
  uchar Du;               /* 0x06, size in the texture */
  uchar Dv;               /* 0x07 */
  uchar W;                /* 0x08, size on the screen */
  uchar H;                /* 0x09 */
} STAFF_TEX;

extern char Movie_skip_flg;

/* movie_sfd.c */
void Movie_start();
long Movie_task(void);

/* movie_sub_HVQM.c */
long Hvqm_init(void);
long Hvqm_close(void);
long Hvqm_open(char *name);
long Hvqm_stop(void);
long Hvqm_start(void);
long Hvqm_frame_get(void);
long Hvqm_state_get(void);
void Thread_sleep(long ms);

#endif
