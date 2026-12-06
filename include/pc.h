#ifndef PC_H
#define PC_H

/* The computer terminal. */

#include "prim.h"

typedef struct SP_WORK {
  ushort Pos_x;           /* 0x0 */
  ushort Pos_y;           /* 0x2 */
  ushort W;               /* 0x4 */
  ushort H;               /* 0x6 */
  uchar U;                /* 0x8 */
  uchar V;                /* 0x9 */
  ushort Clut;            /* 0xA */
  uchar Pri;              /* 0xC */
  uchar Semi;             /* 0xD */
  uchar Col;              /* 0xE */
  uchar Be_flg;           /* 0xF */
} SP_WORK;

typedef struct COM_WORK {
  uchar Cx;               /* 0x000 */
  uchar Cy;               /* 0x001 */
  char Kx;                /* 0x002 */
  char Ky;                /* 0x003 */
  uchar Con_buf[12][30];  /* 0x004 */
  uchar Con_col_buf[12][30]; /* 0x16C */
  uchar Disp_wait;        /* 0x2D4 */
  uchar Cursor_disp;      /* 0x2D5 */
  uchar Wait;             /* 0x2D6 */
  uchar Ccol;             /* 0x2D7 */
  uchar nMoji;            /* 0x2D8 */
  uchar Moji_code;        /* 0x2D9 */
  uchar Kcursor_disp;     /* 0x2DA */
  char Kcursor_add;       /* 0x2DB */
  uchar Key_timer;        /* 0x2DC */
  uchar Cut_no_old;       /* 0x2DD */
  uchar Key_input_flg;    /* 0x2DE */
  uchar Keta;             /* 0x2DF */
  ulong Num;              /* 0x2E0 */
  uchar In_buf[17];       /* 0x2E4 */
  uchar *pMess_start;     /* 0x2F8 */
  uchar *pMess;           /* 0x2FC */
  SP_WORK Sp_work[364];   /* 0x300 */
  SPRT Packet[2][364];    /* 0x19C0 */
  LINE_F2 Line_work[2][4]; /* 0x52A0 */
} COM_WORK;

extern SP_WORK Init_work_tbl[364];
extern COM_WORK *pCom_work;

/* pc_event.c */
void Computer200(void);
void Computer613(void);

/* pc_sys.c */
void Windows(void);
ulong Keyboard_Input(ulong Length, ulong Flg);
ulong Wframe_in_out(void);
ulong Wframe_move(ulong X, ulong Y, ulong W, ulong H);
ulong Cprint(ulong Speed, uchar *pMess, ulong *Mend);
void Console_clr(void);
void Console_trans(ulong Be_flg);
void Sprite_Trans(ulong nPacket);
void Set_sp_work(SP_WORK *pDst, SP_WORK *pSp);

#endif
