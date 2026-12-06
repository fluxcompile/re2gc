#ifndef DIEDEMO_H
#define DIEDEMO_H

#include "re2.h"
#include "system.h"

/* Death screen (diedemo.c, diespr.c). */

/* Camera path for one killer (radius, spiral speed, look-at part). */
typedef struct CUTINFO {
  long Radius;            /* 0x00 */
  long P_radius;          /* 0x04 */
  short Addpos;           /* 0x08 */
  short Prad;             /* 0x0A */
  short P_theta;          /* 0x0C */
  short Mrad;             /* 0x0E */
  short M_theta;          /* 0x10 */
  short P_viewp;          /* 0x12 */
  ushort Wait_ctr;        /* 0x14 */
  short R_obj;            /* 0x16 */
  short R_ptr;            /* 0x18 */
  short Free;             /* 0x1A */
} CUTINFO;

typedef struct DIEDEMO {
  short Addpos;           /* 0x00 */
  ushort Rno;             /* 0x02 */
  short Ctr;              /* 0x04 */
  short Free;             /* 0x06 */
  RCUT Rcut;              /* 0x08 */
  long Radius;            /* 0x28 */
  short Theta;            /* 0x2C */
  ushort Prad;            /* 0x2E */
  long P_radius;          /* 0x30 */
  uchar Free2;            /* 0x34 */
  uchar S_trans_flg;      /* 0x35 */
  ushort Daddpos;         /* 0x36 */
  short Wait_ctr;         /* 0x38 */
  CUTINFO *pCutinfo;      /* 0x3C */
} DIEDEMO;

/* The "YOU DIED" sheet (a 17x17 grid) and the blood running down it. */
typedef struct DIESPR {
  ushort Rno;                     /* 0x0000 */
  short Ctr;                      /* 0x0002 */
  uchar Addpos;                   /* 0x0004 */
  uchar Addctr;                   /* 0x0005 */
  short Ctr2;                     /* 0x0006 */
  POLY_GT4 Pgt4[2][256];          /* 0x0008, one per frame buffer */
  SVECTOR Pos[17][17];            /* 0x6808 */
  short Dist[17][17];             /* 0x7110 */
  POLY_FT4 Blood[3][2][128];      /* 0x7354 */
  short Move_start;               /* 0xEB54 */
  short Free;                     /* 0xEB56 */
} DIESPR;

extern DIEDEMO Diedemo;
extern DIESPR *pDiespr;

void Die_demo_move(void);
void Die_move_fade_out(void);
void Die_move_delay(void);
void Die_move_wait(void);
void Die_move_set_cut(void);
void Die_move_set_cut_usual(void);
void Die_enemy_set(void);
void Die_light_set(void);
void Die_vcut_set(void);
void Die_move_pause(void);
void Die_move_main(void);
void Die_move_out(void);
void Die_move_end(void);
void Spiral_move(void);

void Die_spr_init(void);
void Die_spr_move(void);
void Die_spr_move_init(void);
void Die_blood_move_init(void);
void Die_spr_move_main(void);
void Die_spr_move_hold(void);
void Die_spr_move_erase(void);
void Die_spr_move_end(void);
void Die_blood_move_main(void);
void Die_spr_load(void);
void Die_snd_trans(ulong Size);

#endif
