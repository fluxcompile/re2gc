#ifndef ESP_H
#define ESP_H

#include "re2.h"

/* Effect sprites. */

/* ESP_WORK.Be_flg */
#define ESPF_ANIM 0x1
#define ESPF_MOVE 0x2
#define ESPF_IMPACT 0x80
#define ESPF_3D 0x200
#define ESPF_LOCAL 0x400
#define ESPF_FOLLOW 0x800
#define ESPF_SEMI 0x1000
#define ESPF_DISP 0x2000
#define ESPF_NEW 0x4000
#define ESPF_ON 0x8000

typedef struct SSEQUENCE {
  uchar pGp;
  uchar nSpr;
  uchar Time;
  uchar Twh;
  short Hotx;
  short Hoty;
} SSEQUENCE;

typedef struct SPRITEGp {
  uchar U;
  uchar V;
  char Ofsx;
  char Ofsy;
} SPRITEGp;

typedef struct MSEQUENCE {
  uchar Routine0;
  uchar Routine1;
  uchar Free0;
  uchar Free1;
  ushort Transx;
  ushort Transy;
  char Add_x;
  char Add_y;
  char Add_z;
  uchar Free2;
  short Speed_x;
  short Speed_y;
  short Speed_z;
  ushort Free3;
  ushort Free4;
  ushort Free5;
} MSEQUENCE;

typedef struct ESP_WORK {
  uchar Routine0;        /* 0x00 */
  uchar Routine1;        /* 0x01 */
  uchar Free0;           /* 0x02 */
  uchar Free1;           /* 0x03 */
  ushort Transx;         /* 0x04 */
  ushort Transy;         /* 0x06 */
  char Add_x;            /* 0x08 */
  char Add_y;            /* 0x09 */
  char Add_z;            /* 0x0A */
  uchar Free2;           /* 0x0B */
  short Speed_x;         /* 0x0C */
  short Speed_y;         /* 0x0E */
  short Speed_z;         /* 0x10 */
  ushort Free3;          /* 0x12 */
  ushort Free4;          /* 0x14 */
  ushort Free5;          /* 0x16 */
  ushort Be_flg;         /* 0x18 */
  uchar Wk_no;           /* 0x1A */
  char Padd0;            /* 0x1B */
  uchar Id;              /* 0x1C */
  uchar Id2;             /* 0x1D */
  uchar Type;            /* 0x1E */
  uchar Mov_cnt;         /* 0x1F */
  uchar Anm_time;        /* 0x20 */
  uchar Anm_cnt;         /* 0x21 */
  short DirY;            /* 0x22 */
  short Mov_x;           /* 0x24 */
  short Mov_y;           /* 0x26 */
  short Mov_z;           /* 0x28 */
  ushort Tpage;          /* 0x2A */
  short Hot_x;           /* 0x2C */
  short Hot_y;           /* 0x2E */
  short Hot_z;           /* 0x30 */
  ushort Clut;           /* 0x32 */
  short Pos_x;           /* 0x34 */
  short Pos_y;           /* 0x36 */
  short Pos_z;           /* 0x38 */
  ushort Mag;            /* 0x3A */
  short Old_x;           /* 0x3C */
  short Old_y;           /* 0x3E */
  short Old_z;           /* 0x40 */
  short Padd1;           /* 0x42 */
  short Cdir_x;          /* 0x44 */
  short Cdir_y;          /* 0x46 */
  short Cdir_z;          /* 0x48 */
  short Padd2;           /* 0x4A */
  MATRIX m;              /* 0x4C */
  MATRIX *pMat;          /* 0x6C */
  SSEQUENCE *pAnmseq;    /* 0x70 */
  SPRITEGp *pSprg;       /* 0x74 */
  MSEQUENCE *pMoveseq;   /* 0x78 */
} ESP_WORK;

extern ESP_WORK Esp[96];

extern void (*Esp_tblj[96])();
extern ESP_WORK *pESP;

extern uchar Esp_dat_buf[0x3B04];

/* esp.c */
void Esp_init_C(void);
void Esp_init_R(void);
uchar Esp_call(ulong bit, short dir_y, MATRIX *pmat, SVECTOR *svec);
uchar Esp_call3D(ulong bit, short dir_y, MATRIX *pmat, SVECTOR *svec, SVECTOR *dsv);
uchar Esp_call3D2(ulong bit, ulong dir_y_id2, MATRIX *pmat, SVECTOR *svec, SVECTOR *dsv);
uchar Esp_call2(ulong bit, ulong dir_y_id2, MATRIX *pmat, SVECTOR *svec);
uchar Esp_call3(ulong bit, short dir_y, MATRIX *pmat, SVECTOR *svec);
uchar Esp_kill(uchar id, uchar tp, MATRIX *pmat);
uchar Esp_kill2(ulong id2);
void Esp_die(void);
void Esp_all_clr(void);
void Esp_ctrl(uchar id, uchar tp, ushort rtn, MATRIX *pmat);
void Esp_move(void);
void Esp_pos(ulong Flg);
void Esp_pos_calc(void);

/* esp_r.c */
void dummy(void);

/* osp.c */
void Psp_init0(void);
void Psp_init1(void);
void Psp_set(void);
void Psp_data_load(void);
void Psp_trans(void);

#endif
