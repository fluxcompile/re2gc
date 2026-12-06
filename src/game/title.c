#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_sub.h"
#include "esp.h"
#include "gxt.h"
#include "libgte.h"
#include "main.h"
#include "mem_card.h"
#include "msl_func.h"
#include "pad.h"
#include "player.h"
#include "sca.h"
#include "sce.h"
#include "screens.h"
#include "sound.h"
#include "spl.h"
#include "spr.h"
#include "status.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

/* Title screen sprite. */
typedef struct TITLE_SPR {
  long Attr;                /* 0x00 */
  union {
    ulong Rgb;
    struct {
      uchar r0, g0, b0, code;
    } c;
  } u;                      /* 0x04 */
  short x0;                 /* 0x08 */
  short y0;                 /* 0x0A */
  uchar u0;                 /* 0x0C */
  uchar v0;                 /* 0x0D */
  ushort clut;              /* 0x0E */
  short w;                  /* 0x10 */
  short h;                  /* 0x12 */
} TITLE_SPR;

/* Sprite table entry (Moji_work_tbl). */
typedef struct TITLE_SPR_TBL {
  short x;                  /* 0x0 */
  short y;                  /* 0x2 */
  short w;                  /* 0x4 */
  short h;                  /* 0x6 */
  uchar u;                  /* 0x8 */
  uchar v;                  /* 0x9 */
  uchar unkA;               /* 0xA */
  uchar Attr;               /* 0xB */
} TITLE_SPR_TBL;

/* Title screen work. */
typedef struct TITLE_WORK {
  uchar Routine;            /* 0x000 */
  uchar Sub_rtn;            /* 0x001 */
  uchar Sub_rtn2;           /* 0x002 */
  uchar Sub_rtn3;           /* 0x003 */
  uchar Sub_rtn4;           /* 0x004 */
  uchar unk5;               /* 0x005 */
  uchar Sel_mode;           /* 0x006 */
  uchar Cursor;             /* 0x007 */
  uchar Blink;              /* 0x008 */
  uchar Blink_add;          /* 0x009 */
  uchar Slide_cnt;          /* 0x00A */
  uchar Out_rgb;            /* 0x00B */
  uchar In_rgb;             /* 0x00C */
  uchar unkD;               /* 0x00D */
  uchar Rookie_flg;         /* 0x00E */
  uchar padF;               /* 0x00F */
  ushort Timer;             /* 0x010 */
  short Kido;               /* 0x012 */
  short Add;                /* 0x014 */
  short Box_rgb;            /* 0x016 */
  short Logo_y;             /* 0x018 */
  uchar pad1A[2];           /* 0x01A */
  long Logo_cnt;            /* 0x01C */
  TITLE_SPR Spr[62];        /* 0x020 */
  uchar pad4F8[0x14];       /* 0x4F8 */
  short Chara_rgb;             /* 0x50C */
  short Chara_rgb_add;             /* 0x50E */
  short Chara_rgb2;         /* 0x510 */
  uchar Fade_rtn;             /* 0x512 */
  uchar Level;             /* 0x513 */
} TITLE_WORK;

void Moji_License(void);
void Title_box_disp(void);
void Moji_Sel(void);
void Title_sel_menu(void);
void Title_sel_mode(void);
void Moji_SelectMode(ulong a, ulong b, ulong c, ulong d);
long Tera_sprt_abr_set(short a, short b, void *pSp, float z, uchar tex, ushort n, ushort f);
void Moji_Rookie(ulong a);
void Moji_Arrange(ulong a);
void Title_blink_move(void);
void Moji_menu_put(ulong a, long b);
ulong Spr_sprt_put(void *sp, long w, long h, long attr);
void Moji_Survivor_title(ulong a, ulong b, ulong c);
void Moji_Survivor_sel(void);
void Moji_Ex_title(ulong a, ulong b, ulong c, ulong d);
void Ex_title_sel_level(void);
ulong Title_fade_out(ulong a);
void Moji_Ex_level(ulong a, ulong b);
long Mess_set(ulong Pos_xy, ushort Attr, ulong Mess_no, ulong Stop_data);
extern const float Title_spr_z[2];

void Capcom_logo(void);
void Title_bg_load(void);
void Title_bg_reload(void);
void Title_init(void);
void Title_main(void);
void Title_main_game(void);
void Title_main_wait(void);
void Title_main_reset(void);
void Title_main_select(void);
void Title_sel_arrange(void);
void Title_main_load(void);
void Title_main_option(void);
void Survivor_title_init(void);
void Survivor_title_main(void);
void Moji_set_work(void);
void Title_lic_disp(void);
void Ex_title_init(void);
void Ex_title_main(void);
void Ex_title_result(void);
void Survivor_title_fade_in(void);
void Survivor_title_sel(void);
void Ex_title_fade_in(void);
void Ex_title_sel(void);
void Ex_title_sel_menu(void);
void Ex_title_sel_end(void);

long Osp_off_flg = 0;
uchar D_title_280BC = 0;
uchar D_title_280BD = 0;
TITLE_WORK Ti;
long Title_demo_time;
ulong Title_demo_blink;
long Title_arrange_dir;
long Title_level_dir;
uchar D_title_2860C[0x14];
long Title_reset_flg;
uchar D_title_285EC[0x1C];

/* Message data (title screen texts, game font codes). */
uchar Title_mes_data[0x2DC] = {
  0xFA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30, 0x44, 0x41,
  0x55, 0x00, 0x53, 0x41, 0x4E, 0x41, 0x00, 0x4C, 0x3D, 0x4E, 0x50, 0x41,
  0x40, 0x00, 0x3E, 0x55, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x3D, 0x4A, 0x00, 0x51, 0x4A, 0x41, 0x4F, 0x3F, 0x3D, 0x4C, 0x3D, 0x3E,
  0x48, 0x41, 0x00, 0x40, 0x41, 0x4F, 0x50, 0x45, 0x4A, 0x55, 0x01, 0xFA,
  0x01, 0xFD, 0x73, 0xFA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x30,
  0x44, 0x45, 0x4F, 0x00, 0x45, 0x4F, 0x00, 0x46, 0x51, 0x4F, 0x50, 0x00,
  0x50, 0x44, 0x41, 0x00, 0x3E, 0x41, 0x43, 0x45, 0x4A, 0x4A, 0x45, 0x4A,
  0x43, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4B, 0x42, 0x00, 0x50,
  0x44, 0x41, 0x45, 0x4E, 0x00, 0x53, 0x4B, 0x4E, 0x4F, 0x50, 0x00, 0x4A,
  0x45, 0x43, 0x44, 0x50, 0x49, 0x3D, 0x4E, 0x41, 0x01, 0xFA, 0x01, 0xFE,
  0x73, 0xFA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x1D, 0x50, 0x00, 0x50, 0x44, 0x41, 0x00, 0x4F, 0x3D, 0x49, 0x41,
  0x00, 0x50, 0x45, 0x49, 0x41, 0x18, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x3D, 0x50, 0x00, 0x50, 0x44, 0x41, 0x00,
  0x4F, 0x3D, 0x49, 0x41, 0x00, 0x4C, 0x48, 0x3D, 0x3F, 0x41, 0x01, 0xFA,
  0x01, 0xFD, 0x5A, 0xFA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x35, 0x4B, 0x51, 0x00, 0x44, 0x3D, 0x52, 0x41, 0x00, 0x50,
  0x4B, 0x00, 0x4F, 0x51, 0x4E, 0x52, 0x45, 0x52, 0x41, 0xFC, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x50, 0x44, 0x45, 0x4F, 0x00,
  0x4A, 0x45, 0x43, 0x44, 0x50, 0x49, 0x3D, 0x4E, 0x41, 0xFA, 0x01, 0xFD,
  0x5A, 0xFA, 0x00, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x50, 0x4B, 0x00, 0x47, 0x4A, 0x4B, 0x53, 0x00, 0x50, 0x44, 0x41, 0x00,
  0x50, 0x4E, 0x51, 0x41, 0x00, 0x41, 0x4A, 0x40, 0x01, 0xFA, 0x01, 0xFE,
  0x32, 0xFA, 0x00, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x35, 0x4B, 0x51, 0x00,
  0x4B, 0x4A, 0x3F, 0x41, 0x00, 0x3D, 0x43, 0x3D, 0x45, 0x4A, 0x00, 0x4F,
  0x50, 0x41, 0x4C, 0x4C, 0x41, 0x40, 0x00, 0x45, 0x4A, 0x50, 0x4B, 0xFA,
  0x01, 0xFD, 0x3C, 0xFA, 0x00, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x50, 0x44,
  0x41, 0x00, 0x53, 0x4B, 0x4E, 0x48, 0x40, 0x00, 0x4B, 0x42, 0x00, 0x4F,
  0x51, 0x4E, 0x52, 0x45, 0x52, 0x3D, 0x48, 0x00, 0x44, 0x4B, 0x4E, 0x4E,
  0x4B, 0x4E, 0x01, 0xFA, 0x01, 0xFD, 0x3C, 0xFA, 0x00, 0xFC, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x23, 0x4B, 0x4B, 0x40, 0x00, 0x48, 0x51, 0x3F, 0x47, 0x01, 0x01, 0x01,
  0xFA, 0x01, 0xFE, 0x23, 0xFA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x22, 0x45, 0x43, 0x44, 0x50, 0x45, 0x4A,
  0x43, 0x00, 0x42, 0x4B, 0x41, 0x4F, 0x00, 0x45, 0x4F, 0xFC, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x4A, 0x4B, 0x50,
  0x00, 0x50, 0x44, 0x41, 0x00, 0x4B, 0x4A, 0x48, 0x55, 0x00, 0x53, 0x3D,
  0x55, 0xFA, 0x01, 0xFD, 0x73, 0xFA, 0x00, 0xFC, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x50, 0x4B, 0x00, 0x4F, 0x51, 0x4E, 0x52, 0x45,
  0x52, 0x41, 0x00, 0x50, 0x44, 0x45, 0x4F, 0x00, 0x44, 0x4B, 0x4E, 0x4E,
  0x4B, 0x4E, 0x01, 0xFA, 0x01, 0xFE, 0x73, 0xFA, 0x00, 0xFC, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x23, 0x01,
  0x01, 0x01, 0x00, 0x23, 0x3B, 0x32, 0x45, 0x4E, 0x51, 0x4F, 0x01, 0x01,
  0x01, 0xFA, 0x01, 0xFD, 0x73, 0xFA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x25, 0x00, 0x44, 0x3D, 0x52, 0x41,
  0x00, 0x50, 0x4B, 0x00, 0x3E, 0x4E, 0x45, 0x4A, 0x43, 0x00, 0x45, 0x50,
  0xFC, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x50, 0x4B, 0x00, 0x31, 0x49, 0x3E, 0x4E, 0x41, 0x48, 0x48, 0x3D, 0x01,
  0x01, 0x01, 0xFA, 0x01, 0xFE, 0x73, 0xFA, 0x00, 0x00, 0x00, 0x00, 0x00,
  0x30, 0x44, 0x41, 0x00, 0x4B, 0x4A, 0x48, 0x55, 0x00, 0x50, 0x44, 0x45,
  0x4A, 0x43, 0x00, 0x50, 0x44, 0x3D, 0x50, 0x00, 0x49, 0x3D, 0x50, 0x50,
  0x41, 0x4E, 0x4F, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x4A, 0x4B, 0x53, 0x00,
  0x45, 0x4F, 0x00, 0x55, 0x4B, 0x51, 0x4E, 0x00, 0x42, 0x45, 0x43, 0x44,
  0x50, 0x45, 0x4A, 0x43, 0x00, 0x4F, 0x4C, 0x45, 0x4E, 0x45, 0x50, 0x01,
  0xFA, 0x01, 0xFD, 0x73, 0xFA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x35, 0x4B,
  0x51, 0x4E, 0x00, 0x3D, 0x3F, 0x50, 0x45, 0x4B, 0x4A, 0x4F, 0x00, 0x53,
  0x45, 0x48, 0x48, 0x00, 0x40, 0x41, 0x50, 0x41, 0x4E, 0x49, 0x45, 0x4A,
  0x41, 0xFC, 0x00, 0x00, 0x00, 0x00, 0x50, 0x44, 0x41, 0x00, 0x42, 0x3D,
  0x50, 0x41, 0x00, 0x4B, 0x42, 0x00, 0x3D, 0x48, 0x48, 0x00, 0x44, 0x51,
  0x49, 0x3D, 0x4A, 0x47, 0x45, 0x4A, 0x40, 0x01, 0xFA, 0x01, 0xFE, 0x73,
};

/* Message offsets into Title_mes_data. */
ushort Title_mes_ofs[6] = { 0x0000, 0x0085, 0x0121, 0x0190, 0x01F3, 0x0252 };
char Title_bg_no = 5;
/* Per player id: scenario/character table used by the extra modes. */
uchar Ex_chara_tbl[0x13] = {
  0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x03, 0x00, 0x00, 0x02, 0x00, 0x00, 0x00, 0x00,
};
TILE Title_box_tbl[2][2] = {
  { { 0, 0, 0, 0, 0, 0, 0, 0x140, 0x28 }, { 0, 0, 0, 0, 0, 0, 0, 0x140, 0x28 } },
  { { 0, 0, 0, 0, 0, 0, 0xC8, 0x140, 0x28 }, { 0, 0, 0, 0, 0, 0, 0xC8, 0x140, 0x28 } },
};
TITLE_SPR_TBL Moji_work_tbl[62] = {
  { 0x21, 0x84, 0x100, 0x10, 0x00, 0x20, 0x01, 0x01 },
  { 0x21, 0x85, 0x100, 0x10, 0x00, 0x20, 0x01, 0x02 },
  { 0x20, 0x94, 0x100, 0x10, 0x00, 0x10, 0x01, 0x01 },
  { 0x20, 0x95, 0x100, 0x10, 0x00, 0x10, 0x01, 0x02 },
  { 0x20, 0xA4, 0x100, 0x10, 0x00, 0x70, 0x01, 0x01 },
  { 0x20, 0xA5, 0x100, 0x10, 0x00, 0x70, 0x01, 0x02 },
  { 0x20, 0xB4, 0x100, 0x10, 0x00, 0x30, 0x01, 0x01 },
  { 0x20, 0xB5, 0x100, 0x10, 0x00, 0x30, 0x01, 0x02 },
  { 0x28, 0x98, 0x80, 0x10, 0x00, 0x90, 0x01, 0x01 },
  { 0x28, 0x99, 0x80, 0x10, 0x00, 0x90, 0x01, 0x02 },
  { 0xA8, 0x98, 0x100, 0x10, 0x80, 0x90, 0x01, 0x01 },
  { 0xA8, 0x99, 0x100, 0x10, 0x80, 0x90, 0x01, 0x02 },
  { 0x20, 0xAC, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x01 },
  { 0x20, 0xAD, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x02 },
  { 0x20, 0x98, 0x100, 0x10, 0x00, 0x80, 0x01, 0x01 },
  { 0x20, 0x99, 0x100, 0x10, 0x00, 0x80, 0x01, 0x02 },
  { 0x20, 0xAC, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x01 },
  { 0x20, 0xAD, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x02 },
  { 0x20, 0x98, 0x80, 0x10, 0x00, 0xC0, 0x01, 0x01 },
  { 0x20, 0x99, 0x80, 0x10, 0x00, 0xC0, 0x01, 0x02 },
  { 0xA0, 0x98, 0x100, 0x10, 0x80, 0xC0, 0x01, 0x01 },
  { 0xA0, 0x99, 0x100, 0x10, 0x80, 0xC0, 0x01, 0x02 },
  { 0x20, 0xAC, 0x100, 0x10, 0x00, 0xD0, 0x01, 0x01 },
  { 0x20, 0xAD, 0x100, 0x10, 0x00, 0xD0, 0x01, 0x02 },
  { 0x140, 0x66, 0x80, 0x18, 0x80, 0x70, 0x00, 0x00 },
  { 0x20, 0xAC, 0x100, 0x10, 0x00, 0xC0, 0x01, 0x01 },
  { 0x20, 0xAD, 0x100, 0x10, 0x00, 0xC0, 0x01, 0x02 },
  { 0x20, 0xC0, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x01 },
  { 0x20, 0xC1, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x02 },
  { 0x20, 0xC6, 0x100, 0x18, 0x00, 0x58, 0x00, 0x00 },
  { 0x64, 0x28, 0x4B, 0x28, 0x00, 0x00, 0x01, 0x01 },
  { 0x19, 0x50, 0x80, 0x38, 0x00, 0x28, 0x01, 0x01 },
  { 0x99, 0x50, 0x80, 0x38, 0x00, 0x60, 0x01, 0x01 },
  { 0x119, 0x50, 0xC, 0x38, 0x00, 0x98, 0x01, 0x01 },
  { 0x96, 0x14, 0x80, 0xC8, 0x80, 0x00, 0x01, 0x01 },
  { 0x12, 0x4C, 0x80, 0x50, 0x00, 0x00, 0x01, 0x02 },
  { 0x92, 0x4C, 0x80, 0x50, 0x00, 0x50, 0x01, 0x02 },
  { 0x112, 0x4C, 0x20, 0x50, 0x00, 0xA0, 0x01, 0x02 },
  { 0x90, 0x6C, 0x60, 0xF, 0x20, 0xA0, 0x01, 0x00 },
  { 0xF0, 0x6C, 0x41, 0xF, 0x20, 0xB8, 0x01, 0x00 },
  { 0x90, 0x6C, 0x60, 0xF, 0x20, 0xD0, 0x01, 0x00 },
  { 0xF0, 0x6C, 0x30, 0xF, 0x20, 0xE0, 0x01, 0x00 },
  { 0x22, 0x98, 0x100, 0x10, 0x00, 0x20, 0x01, 0x01 },
  { 0x22, 0x99, 0x100, 0x10, 0x00, 0x20, 0x01, 0x02 },
  { 0x20, 0xA8, 0x100, 0x10, 0x00, 0xC0, 0x01, 0x01 },
  { 0x20, 0xA9, 0x100, 0x10, 0x00, 0xC0, 0x01, 0x02 },
  { 0x20, 0xB8, 0x100, 0x10, 0x00, 0xE0, 0x01, 0x01 },
  { 0x20, 0xB9, 0x100, 0x10, 0x00, 0xE0, 0x01, 0x02 },
  { 0x20, 0xC8, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x01 },
  { 0x20, 0xC9, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x02 },
  { 0x0, 0x8, 0x100, 0x58, 0x00, 0x00, 0x01, 0x01 },
  { 0xB8, 0x8, 0x100, 0x58, 0x00, 0x58, 0x01, 0x01 },
  { 0x0, 0x8, 0x100, 0x58, 0x00, 0x00, 0x01, 0x01 },
  { 0xB8, 0x8, 0x100, 0x58, 0x00, 0x58, 0x01, 0x01 },
  { 0x60, 0xAC, 0x20, 0x10, 0x40, 0xF0, 0x01, 0x01 },
  { 0x60, 0xAD, 0x20, 0x10, 0x40, 0xF0, 0x01, 0x02 },
  { 0x90, 0xAC, 0x20, 0x10, 0x70, 0xF0, 0x01, 0x01 },
  { 0x90, 0xAD, 0x20, 0x10, 0x70, 0xF0, 0x01, 0x02 },
  { 0xC0, 0xAC, 0x20, 0x10, 0xA0, 0xF0, 0x01, 0x01 },
  { 0xC0, 0xAD, 0x20, 0x10, 0xA0, 0xF0, 0x01, 0x02 },
  { 0x20, 0xC0, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x01 },
  { 0x20, 0xC1, 0x100, 0x10, 0x00, 0xB0, 0x01, 0x02 },
};

void (*Title_rtn_tbl[])(void) = {
  Capcom_logo, Title_init, Title_main, Survivor_title_init, Survivor_title_main, Ex_title_init, Ex_title_main, Ex_title_result,
};

void Title(void) {
  if (Game_req_flg & 4) {
    if (!(G.System_flg & 0x8000) && Fade_status(0)) {
      Snd_sys_init2();
      Rumble_clear();
      func_34050();
    } else {
      Game_reset();
      return;
    }
  }
  D_main_7E73 = 1;
  if (Game_req_flg & 0x40 && !(Game_req_flg & 8)) {
    Game_req_flg &= ~0x40;
    D_main_7E7F = 4;
  }
  if (Game_req_flg & 8) {
    Load_err = 0xff;
  }
  switch (pCtcb->Routine) {
  case 0:
    Game.Doordemo_flg = 0;
    Pad_rep_set(0xf000, 0x60a);
    Ti.Routine = 0;
    Moji_set_work();
    if (G.Ex_work[0]) {
      Ti.Routine = 7;
      Snd_sys_core_set(0x11, 0);
      Snd_sys_room_set();
      Title_bg_load();
    }
    pCtcb->Routine = 1;
  case 1:
    Player_dead_flg = 0;
    Title_rtn_tbl[Ti.Routine]();
    if (pCtcb->Stop == 0) {
      if (Ti.Routine == 2 || Ti.Routine == 3) {
        Title_lic_disp();
      }
      Task_sleep(1);
      return;
    }
    break;
  }
}

void Capcom_logo(void) {
  DEBUG_PRINT("Sub_rtn %d\n", pCtcb->Sub_rtn);
  switch (pCtcb->Sub_rtn) {
  case 0:
    Snd_work.idle_off = 1;
    func_B63B4();
    Snd_data_free(0);
    Snd_sys_init2();
    pCtcb->Sub_rtn = 4;
  case 4:
    Snd_sys_core_set(0x11, 0);
    pCtcb->Sub_rtn = 5;
    break;
  case 5:
    Main.Pollhost_flg = 2;
    pCtcb->Sub_rtn = 6;
    Task_sleep(1);
    break;
  case 6:
    if (!(G.System_flg & 2)) {
      pCtcb->Sub_rtn = 9;
      goto load;
    }
    Card_boot_ck();
    Title_bg_load();
    if (pCtcb->Stop) break;
    pCtcb->Sub_rtn = 7;
    goto next;
  case 8:
    if (G.System_flg & SYS_MOVIE) {
      Task_sleep(1);
      break;
    }
  case 7:
  next:
    Title_bg_no++;
    if (Title_bg_no >= 6) Title_bg_no = 0;
    Title_bg_reload();
    if (Main.Pdemo_skip == 2) G.System_flg &= ~2;
    goto done;
  case 9:
  load:
    Title_bg_load();
    Title_bg_reload();
  done:
    Main.Scrl_type = 1;
    Ti.Routine = 1;
    if (G.System_flg & SYS_SURVIVOR) Ti.Routine = 3;
    if (G.System_flg & SYS_EX) Ti.Routine = 5;
    pCtcb->Sub_rtn = 0;
    break;
  }
}

char Title_bg_name[] = "common/datu/tit_bg.adt";
char Title_src_name[] = "title.c";
char Title_moji_pal_name[] = "common/datu/tmojipal.bin";

void Title_bg_load(void) {
  if (!Adt_load(Title_bg_name, Free_work_buf + 0x42640, 4)) {
    Load_error(Title_src_name, 0x439);
    return;
  }
  if (!Snd_file_load(Title_moji_pal_name, Free_work_buf + 0x1A000, 4)) {
    Load_error(Title_src_name, 0x43e);
    return;
  }
  if (!Tera_tex_load(0x12, Free_work_buf + 0x1A000, 1, -0x7be0)) {
    DEBUG_MES("Texture load error\n");
  }
  if (!Tera_tex_load(0x13, (uchar *)((ulong)(Free_work_buf + 0x20000) + 0xA220), 1, -0x7ba0)) {
    DEBUG_MES("Texture load error\n");
  }
}

void Title_demo_disp(void) {
  long t;

  t = Tick_get();
  if (__abs(t - Title_demo_time) > 300) {
    Title_demo_time = t;
    Title_demo_blink = (Title_demo_blink + 1) & 1;
  }
  if (Title_demo_blink) {
    Spr_rect_put(200, 0x10, 0x68, 0x10, 0x18, 0x28, 0, 0x28, 7, 0);
  }
}

char Title_moji2_name[] = "common/datu/tmoji2.bin";

void Title_bg_reload(void) {
  if (!Adt_load(Title_bg_name, Free_work_buf + 0x42640, 4)) {
    Load_error(Title_src_name, 0x486);
    return;
  }
  if (!Tera_tex_load(0xbb, Free_work_buf + 0x42640, 1, 0)) {
    DEBUG_MES("Texture load error\n");
  }
  Bg_tex_mode = 0;
  if (!Adt_load(Title_moji2_name, Free_work_buf + 0x1A000, 4)) {
    Load_error(Title_src_name, 0x494);
    return;
  }
  if (!Tera_tex_load(0x1a, Free_work_buf + 0x1A000, 1, -0x7fd0)) {
    DEBUG_MES("Texture load error\n");
  }
}

void Title_init(void) {
  Pad_mode_select(1);
  Hard_flg = 0;
  Clear_save_flg = 0;
  Us_flg = 1;
  G.System_flg |= SYS_US;
  Bow_gas_flg = 0;
  G.Ex_open_bak = 2;
  G.Ex_work[1] = 2;
  G.System_flg &= ~SYS_ARRANGE;
  SetGeomOffset(0xa0, 0x78);
  Main.Scrl_type = 1;
  Main.Vloop = 0;
  Config_game_flg = 0;
  Ti.Sel_mode = 0;
  if (func_342E4()) {
    Ti.Cursor = 1;
  } else {
    Ti.Cursor = 0;
  }
  Ti.Blink = 0;
  Ti.Blink_add = 1;
  Ti.Sub_rtn = 0;
  Ti.Sub_rtn2 = 0;
  Ti.Sub_rtn3 = 0;
  Ti.unk5 = 0;
  Ti.Timer = 0;
  Ti.unkD = 0;
  Ti.Rookie_flg = 0;
  Ti.Logo_y = -0x2e;
  Ti.Box_rgb = 0;
  Ti.Logo_cnt = -1;
  Ti.Chara_rgb = 0;
  Ti.Chara_rgb_add = 0x20;
  Ti.Chara_rgb2 = 0;
  if (G.System_flg & 2) {
    G.System_flg &= ~2;
    Bg_set_mode(2, 0);
    Ti.Sub_rtn = 6;
    Title_bg_reload();
    Fade_set(0x100, 0, 7, 1);
    Fade_adjust(0, 0x7f80, 0, 0);
    Ti.Add = 0;
    Ti.Kido = -1;
    Ti.Logo_y = 0xf0;
  } else {
    Bg_set_mode(0, 0);
    Title_bg_reload();
    Fade_set(0x200, 0, 7, 1);
    Fade_adjust(0, 0x7c00, 0, 0);
    Ti.Add = -0x400;
    Ti.Kido = 0x7c00;
    Ti.Sub_rtn = 1;
  }
  Moji_set_work();
  Ti.Routine++;
  DEBUG_PRINT("Sub_rtn %d\n", Ti.Sub_rtn);
}

void (*Title_main_tbl[])(void) = {
  Title_main_wait, Title_main_select, Title_main_load, Title_main_game, Title_sel_arrange, Title_main_option, Title_main_reset,
};

void Title_main(void) {
  Title_main_tbl[Ti.Sub_rtn]();
  Title_lic_disp();
}

void Title_main_game(void) {
  Clear_save_flg = 0;
  Spr_tex_free(0xbb);
  Spr_tex_free(0xbc);
  Spr_tex_free(0x12);
  Spr_tex_free(0x13);
  Spr_tex_free(0x14);
  Spr_tex_free(0x15);
  Spr_tex_free(0x16);
  Spr_tex_free(0x1a);
  Task_chain(Game_loop);
}

void Title_main_wait(void) {
  TITLE_WORK *p = &Ti;

  p->Kido += p->Add;
  Fade_set(0x200, 0, 7, 1);
  Fade_adjust(0, p->Kido, 0, 0);
  if (Fade_status(0)) {
    p->Add = 0;
    p->Kido = -1;
  }
  if (G.Padd1_trg & PADD_BUTTONS || Fade_status(0)) {
    if (G.Padd1_trg & PADD_BUTTONS) {
      p->Chara_rgb = p->Chara_rgb2 = 0x80;
      p->Chara_rgb_add = 0;
    }
    if (G.Padd1_trg & PADD_BUTTONS) {
      Snd_se_stad(0x4060000, 0);
    }
    p->Add = -0x1000;
    p->Timer = 0;
    p->Sub_rtn = 1;
    p->Sub_rtn2 = 0;
    p->Sub_rtn3 = 0;
  }
  Moji_License();
}

void Title_main_reset(void) {
  DEBUG_PRINT("Sub_rtn2 %d\n", Ti.Sub_rtn2);
  switch (Ti.Sub_rtn2) {
  case 0:
    Bg_set_mode(0, 0);
    Ti.Box_rgb = 0x36;
    Ti.Logo_cnt = 0x16;
    Ti.Logo_y = 0;
    Ti.Sub_rtn2 = 1;
  case 1:
    Ti.Sub_rtn = 1;
    Ti.Sub_rtn2 = 0;
    break;
  case 2:
    Ti.Sub_rtn = 1;
    Ti.Sub_rtn2 = 0;
    break;
  }
  Title_box_disp();
}

void Title_main_select(void) {
  uchar name[21] = "pl0/pld/pdemo00p.dat";

  switch (pCtcb->Sub_rtn) {
  default:
    Ti.Kido += Ti.Add;
    Fade_set(0x200, 0, 7, 1);
    Fade_adjust(0, Ti.Kido, 0, 0);
    if (Fade_status(0)) {
      Ti.Add = 0;
      Ti.Kido = -1;
    }
    Ti.Timer++;
    if (Ti.Timer >= 0x708) {
      if (Ti.Timer == 0x708) {
        Ti.Add = 0x100;
        Ti.Kido = 0;
      } else if (Fade_status(0)) {
        Fade_set(0x200, 0, 7, 1);
        Fade_adjust(0, 0x7fff, 0, 0);
        G.System_flg |= SYS_DEMO;
        Snd_data_free(0);
        if (G.Status_flg & STAT_CLAIRE) {
          name[2] = name[13] = '1';
        } else {
          name[2] = name[13] = '0';
        }
        name[14] = G.Pdemo_no + '0';
        if (!Snd_file_load((char *)name, (uchar *)&Game + 0x48, 4)) {
          Load_error(Title_src_name, 0x5e6);
          return;
        }
        G.Pdemo_no++;
        if (G.Pdemo_no >= 3) G.Pdemo_no = 0;
        Ti.Sub_rtn = 3;
      }
      if (G.Padd1_trg & PADD_BUTTONS) {
        Snd_se_stad(0x4050000, 0);
        Ti.Timer = 0;
        Ti.Add = -0x1000;
        Ti.Sub_rtn3 = 0;
      }
      break;
    }
    if (G.Padd1_trg) {
      Ti.Timer = 0;
      Ti.Chara_rgb = Ti.Chara_rgb2 = 0x80;
      Ti.Chara_rgb_add = 0;
    }
    ((short *)&Main.Fade[3].Xy)[0] = ((short *)&Main.Fade[3].Xy)[1] =
      ((short *)&Main.Fade[3].Xy)[2] = ((short *)&Main.Fade[3].Xy)[3] = 0;
    switch (Ti.Sub_rtn2) {
    case 0:
      Title_sel_menu();
      goto end;
    case 1:
      Title_sel_mode();
      goto end;
    case 2:
      goto end;
    case 4:
      Title_sel_arrange();
      goto end;
    }
    if (Ti.Cursor == 3) goto ex;
    Snd_se_stad(0x4000000, 0);
    Fade_set(0x100, -0x800, 7, 1);
    pCtcb->Sub_rtn = 1;
  case 1:
    if (!Fade_status(0)) {
      Moji_Sel();
      Title_lic_disp();
      Task_sleep(1);
      return;
    }
    Fade_set(0x200, 0x80, 7, 1);
    Fade_adjust(0, 0x200, 0x10101000, 0);
    pCtcb->Sub_rtn = 2;
  case 2:
    if (!Fade_status(0)) {
      Moji_Sel();
      Title_lic_disp();
      Task_sleep(1);
      return;
    }
    Fade_set(0x200, 0, 7, 1);
    Fade_adjust(0, 0x7fff, -0x100, 0);
    pCtcb->Sub_rtn = 3;
    Task_sleep(1);
    return;
  case 3:
    Ti.Sub_rtn = Ti.Sel_mode + 2;
    break;
  case 4:
  ex:
    Snd_se_stad(0x4060000, 0);
    Fade_set(0x200, 0x1800, 7, 1);
    Fade_adjust(0, 0x200, 0x10101000, 0);
    pCtcb->Sub_rtn = 5;
  case 5:
    if (!Fade_status(0)) {
      Title_lic_disp();
      Moji_Sel();
      Task_sleep(1);
      return;
    }
    Fade_set(0x200, 0, 7, 1);
    Fade_adjust(0, 0x7fff, -0x100, 0);
    pCtcb->Sub_rtn = 6;
    Task_sleep(1);
    return;
  case 6:
    Ti.Sub_rtn = Ti.Sel_mode + 2;
  case 10:
    break;
  }
end:
  Moji_License();
  pCtcb->Sub_rtn = 0;
}

void Moji_Sel(void) {
  Moji_License();
  if (G.System_flg & SYS_ARRANGE || (G.System_flg & 0x800 && G.System_flg & SYS_US)) {
    Moji_Arrange(Ti.Cursor);
    Moji_SelectMode(2, 2, 0x21, 0);
  } else if (Ti.Sel_mode == 1) {
    Moji_Rookie(Ti.Cursor);
    Moji_SelectMode(1, 1, 0x14, 0);
  } else {
    Moji_SelectMode(Ti.Cursor, Ti.Cursor, 0, 0);
  }
}

void Title_sel_menu(void) {
  TITLE_WORK *p = &Ti;

  switch (Ti.Sub_rtn3) {
  case 0:
    Ti.Slide_cnt = 0;
    Ti.Blink_add = 2;
    Ti.Blink = 0;
    Ti.Sub_rtn3 = 1;
  case 1:
    if (G.System_flg & SYS_PAD_REPEAT) {
      if (G.Padd1 & PADD_DOWN && Ti.Cursor < 3) {
        Ti.Cursor++;
        Snd_se_stad(0x4040000, 0);
      }
      if (G.Padd1 & PADD_UP && Ti.Cursor != 0) {
        Ti.Cursor--;
        Snd_se_stad(0x4040000, 0);
      }
    }
    Title_blink_move();
    Moji_SelectMode(Ti.Cursor, 0, 0, 0);
    if (G.Key_trg & KEY_CONFIRM || G.Padd_trg & PADD_START) {
      switch (Ti.Cursor) {
      case 0:
        p->Sel_mode = 0;
        p->Sub_rtn2 = 3;
        p->Sub_rtn3 = 0;
        Rumble_pulse(7, 0);
        Rumble_set(9, 0xff, 0);
        Rumble_ramp(4, 0xff, 0x3c, 0xa);
        break;
      case 1:
        Snd_se_stad(0x4060000, 0);
        p->Cursor = 0;
        p->Sub_rtn2 = 1;
        p->Sub_rtn3 = 0;
        p->unkD = 0;
        break;
      case 2:
        Snd_se_stad(0x4060000, 0);
        p->Cursor = 0;
        p->Sel_mode = 2;
        p->Sub_rtn2 = 4;
        p->Sub_rtn3 = 0;
        p->unkD = 0;
        break;
      case 3:
        p->Sel_mode = 3;
        p->Sub_rtn2 = 3;
        p->Sub_rtn3 = 0;
        p->Sub_rtn3 = 0;
        break;
      }
    }
    break;
  }
}

void Title_sel_mode(void) {
  static long Title_mode_dir;
  static long Rookie_flg_bak;
  TITLE_WORK *p = &Ti;

  switch (Ti.Sub_rtn3) {
  case 0:
    Ti.Slide_cnt = 0;
    Ti.Out_rgb = 0x80;
    Ti.In_rgb = 0;
    Ti.Blink = 0;
    Ti.Blink_add = 2;
    Title_mode_dir = 0;
    Rookie_flg_bak = Ti.Rookie_flg;
    Ti.Sub_rtn3 = 1;
  case 1:
    Ti.Out_rgb -= 0x10;
    Ti.In_rgb += 0x10;
    if (++Ti.Slide_cnt == 8) {
      Ti.Out_rgb = 0;
      Ti.In_rgb = 0x80;
      Ti.Sub_rtn3++;
    }
    break;
  case 2:
    if (G.System_flg & SYS_PAD_REPEAT) {
      if (G.Padd1 & PADD_DOWN && p->Cursor < 1) {
        p->Cursor++;
        Snd_se_stad(0x4040000, 0);
      }
      if (G.Padd1 & PADD_UP && p->Cursor != 0) {
        p->Cursor--;
        Snd_se_stad(0x4040000, 0);
      }
    }
    if (p->Cursor == 0) {
      if (G.Padd1_trg & PADD_LEFT && p->Rookie_flg == 1) {
        p->Rookie_flg = 0;
        Snd_se_stad(0x4040000, 0);
      }
      if (G.Padd1_trg & PADD_RIGHT && p->Rookie_flg == 0) {
        p->Rookie_flg = 1;
        Snd_se_stad(0x4040000, 0);
      }
    }
    Title_blink_move();
    if (G.Key_trg & KEY_CANCEL) {
      Snd_se_stad(0x4050000, 0);
      p->Sub_rtn3 = 3;
      p->Rookie_flg = Rookie_flg_bak;
    }
    if (G.Key_trg & KEY_CONFIRM || G.Padd_trg & PADD_START) {
      switch (p->Cursor) {
      case 0:
        G.System_flg |= SYS_NEW_GAME;
        if (p->Rookie_flg == 1) G.System_flg |= SYS_EASY;
        p->Sel_mode = 1;
        p->Sub_rtn2 = 3;
        Rumble_pulse(7, 0);
        Rumble_set(9, 0xff, 0);
        Rumble_ramp(4, 0xff, 0x3c, 0xa);
        break;
      case 1:
        Snd_se_stad(0x4050000, 0);
        p->Sub_rtn3 = 3;
        p->Rookie_flg = 0;
        break;
      }
    }
    break;
  case 3:
    Title_mode_dir = 1;
    Ti.Blink = 0;
    Ti.Out_rgb += 0x10;
    Ti.In_rgb -= 0x10;
    if (--Ti.Slide_cnt == 0) {
      Ti.Out_rgb = 0x80;
      Ti.In_rgb = 0;
      Ti.Cursor = 1;
      Ti.Sub_rtn2 = 0;
      Ti.Sub_rtn3 = 0;
      Ti.Sub_rtn4 = 0;
    }
    break;
  }
  Moji_Rookie(Ti.Cursor);
  Moji_SelectMode(1, 1, 0x14, Title_mode_dir);
}

void Title_sel_arrange(void) {
  TITLE_WORK *p = &Ti;

  switch (p->Sub_rtn3) {
  case 0:
    p->Slide_cnt = 0;
    p->Out_rgb = 0x80;
    p->In_rgb = 0;
    p->Blink = 0;
    p->Blink_add = 2;
    Title_arrange_dir = 0;
    p->Sub_rtn3 = 1;
  case 1:
    p->Out_rgb -= 0x10;
    p->In_rgb += 0x10;
    if (++p->Slide_cnt == 8) {
      p->Out_rgb = 0;
      p->In_rgb = 0x80;
      p->Sub_rtn3++;
    }
    break;
  case 2:
    if (G.System_flg & SYS_PAD_REPEAT) {
      if (G.Padd1 & PADD_DOWN && p->Cursor < 1) {
        p->Cursor++;
        Snd_se_stad(0x4040000, 0);
      }
      if (G.Padd1 & PADD_UP && p->Cursor != 0) {
        p->Cursor--;
        Snd_se_stad(0x4040000, 0);
      }
    }
    Title_blink_move();
    if (G.Key_trg & KEY_CANCEL) {
      Snd_se_stad(0x4050000, 0);
      p->Sub_rtn3 = 3;
    }
    if (G.Key_trg & KEY_CONFIRM || G.Padd_trg & PADD_START) {
      switch (p->Cursor) {
      case 0:
        G.System_flg |= SYS_ARRANGE;
        G.System_flg |= SYS_EASY;
        G.System_flg |= SYS_NEW_GAME;
        p->Sel_mode = 1;
        p->Sub_rtn2 = 3;
        Rumble_pulse(7, 0);
        Rumble_set(9, 0xff, 0);
        Rumble_ramp(4, 0xff, 0x3c, 0xa);
        break;
      default:
        Snd_se_stad(0x4050000, 0);
        p->Sub_rtn3 = 3;
        break;
      }
    }
    break;
  case 3:
    Title_arrange_dir = 1;
    p->Blink = 0;
    p->Out_rgb += 0x10;
    p->In_rgb -= 0x10;
    if (--p->Slide_cnt == 0) {
      p->Out_rgb = 0x80;
      p->In_rgb = 0;
      p->Cursor = 2;
      p->Sub_rtn2 = 0;
      p->Sub_rtn3 = 0;
      p->Sub_rtn4 = 0;
    }
    break;
  }
  Moji_Arrange(p->Cursor);
  Moji_SelectMode(2, 2, 0x21, Title_arrange_dir);
}

void Title_main_load(void) {
  switch (pCtcb->Sub_rtn) {
  case 0:
    G.System_flg |= SYS_CARD_LOAD;
    Main.Scrl_type = 0;
    Task_execute(1, Mem_card);
    pCtcb->Sub_rtn = 1;
    Task_sleep(1);
    break;
  case 1:
    Main.Scrl_type = 1;
    if (G.System_flg & SYS_CARD_LOAD) {
      G.System_flg &= ~SYS_CARD_LOAD;
      if (G.System_flg & SYS_SURVIVOR) {
        Draw_wait_set(2);
        Ti.Routine = 3;
      } else if (G.System_flg & SYS_EX) {
        Draw_wait_set(2);
        Ti.Routine = 5;
      } else {
        Title_bg_reload();
        Draw_wait_set(2);
        Ti.Routine = 1;
      }
    } else {
      G.System_flg &= ~SYS_NEW_GAME;
      Ti.Sub_rtn = 3;
      Config_game_flg = 1;
      Snd_work.idle_off = 0;
    }
    pCtcb->Sub_rtn = 0;
    break;
  }
}

void Title_main_option(void) {
  G.System_flg |= SYS_CONFIG;
  Config_game_flg = 0;
  Task_execute(1, Config_title);
  Task_sleep(1);
  G.System_flg &= ~SYS_CONFIG;
  Main.Scrl_type = 1;
  Title_bg_reload();
  Draw_wait_set(2);
  Ti.Routine = 1;
  Ti.Sub_rtn = 1;
}

void Survivor_title_init(void) {
  Main.Vloop = 0;
loop:
  switch (pCtcb->Sub_rtn) {
  case 0:
    Clear_save_flg = 0;
    Snd_work.idle_off = 1;
    if (!(G.System_flg & SYS_TOFU)) {
      pCtcb->Sub_rtn = 2;
      goto loop;
    }
    pCtcb->Sub_rtn = 1;
  case 1:
    if (!Snd_file_load("common/datu/tofulogo.tim", Free_work_buf + 0x1A000, 4)) {
      Load_error(Title_src_name, 0xc78);
      return;
    }
    Spr_tim_load(Free_work_buf + 0x1A000, 0x15, 0);
    Gxt_tlut_move(0, 0x1e0, 0, 0x1d6);
    pCtcb->Sub_rtn = 3;
    goto loop;
  case 2:
    if (!Snd_file_load("common/datu/spy_logo.tim", Free_work_buf + 0x1A000, 4)) {
      Load_error(Title_src_name, 0xc81);
      return;
    }
    Spr_tim_load(Free_work_buf + 0x1A000, 0x15, 0);
    Gxt_tlut_move(0, 0x1e0, 0, 0x1d6);
    pCtcb->Sub_rtn = 3;
  case 3:
    if (Snd_play_ck(7, 0) & 1) {
      if (!(G.System_flg & SYS_TOFU)) {
        Moji_menu_put(0, 4);
      } else {
        Moji_menu_put(1, 4);
      }
      Moji_SelectMode(3, 3, 0x25, 0);
      Moji_License();
      return;
    }
    *(ushort *)&G.Ctpage = Swap16(0x1c0b);
    Main.Scrl_type = 1;
    Fade_set(0x203, 0, 7, 0);
    Fade_adjust(3, 0x7c00, 0, 0);
    ((ulong *)BG_ADR)[0] = 0x10000000;
    ((ulong *)BG_ADR)[1] = 0x2000000;
    ((ulong *)BG_ADR)[2] = Swap32(0x1E00C);
    ((ulong *)BG_ADR)[3] = 0;
    ((ulong *)BG_ADR)[4] = Swap32(0xF00100);
    if (G.System_flg & SYS_TOFU) {
      if (!Adt_load("common/datu/title_o2.adt", BG_ADR + 0x14, 4)) {
        Load_error(Title_src_name, 0xca3);
        return;
      }
    } else {
      if (!Adt_load("common/datu/title_o.adt", BG_ADR + 0x14, 4)) {
        Load_error(Title_src_name, 0xcaa);
        return;
      }
    }
    if (!Tera_tex_load(0xbb, BG_ADR, 1, 0)) {
      DEBUG_MES("Texture load error\n");
    }
    ((ulong *)(BG_ADR + 0x1E000))[0] = 0x10000000;
    ((ulong *)(BG_ADR + 0x1E000))[1] = 0x2000000;
    ((ulong *)(BG_ADR + 0x1E000))[2] = Swap32(0xA00C);
    ((ulong *)(BG_ADR + 0x1E000))[3] = 0;
    ((ulong *)(BG_ADR + 0x1E000))[4] = Swap32(0xA00080);
    if (!Tera_tex_load(0xbc, BG_ADR + 0x1E000, 1, 0)) {
      DEBUG_MES("Texture load error\n");
    }
    Bg_tex_mode = 1;
    Moji_set_work();
    Ti.Cursor = 0;
    Ti.Add = 0;
    Ti.Kido = 0;
    Ti.Blink = 0;
    Ti.Blink_add = 2;
    Ti.Sub_rtn = 0;
    Ti.Sub_rtn2 = 0;
    Ti.Sub_rtn3 = 0;
    Ti.Out_rgb = 0;
    Ti.In_rgb = 0;
    Ti.Logo_y = 0xf0;
    Ti.Box_rgb = 0;
    Ti.Logo_cnt = -1;
    Ti.Routine++;
    Bg_set_mode(0, 0);
    Fade_off(0);
    Snd_data_free(0);
    if (!(G.System_flg & SYS_TOFU)) {
      Snd_sys_core_set(0x12, 0);
    } else {
      Snd_sys_core_set(0x13, 0);
    }
  }
  pCtcb->Sub_rtn = 0;
}

void (*Survivor_title_tbl[])(void) = { Survivor_title_fade_in, Survivor_title_sel };

void Survivor_title_main(void) {
  Survivor_title_tbl[Ti.Sub_rtn]();
}

void Survivor_title_fade_in(void) {
  Fade_adjust(3, 0x7c00, 0, 0);
  switch (Ti.Sub_rtn2) {
  case 0:
    Ti.Out_rgb += 2;
    Moji_Survivor_title(0, Ti.Out_rgb, 0);
    if (Ti.Out_rgb >= 0x80) {
      Ti.Out_rgb = 0x80;
      Ti.Sub_rtn2++;
    }
    break;
  case 1:
    Ti.In_rgb++;
    Moji_Survivor_title(Ti.In_rgb, 0x80, 0);
    if (Ti.In_rgb >= 0x80) {
      Ti.Sub_rtn2++;
      Ti.In_rgb = 0x80;
      Ti.Add = -0x100;
      Ti.Kido = 0x5a00;
    }
    break;
  case 2:
    Moji_Survivor_title(0x80, 0x80, 0);
    Ti.Kido += Ti.Add;
    Fade_adjust(3, Ti.Kido, 0, 0);
    if (Fade_status(3)) {
      Snd_se_stad(0x4060000, 0);
      Ti.Add = 0;
      Ti.Kido = -1;
      Ti.Sub_rtn = 1;
    }
    break;
  }
  if (Ti.Sub_rtn == 0 && G.Padd1_trg & PADD_BUTTONS) {
    Snd_se_stad(0x4060000, 0);
    Ti.Sub_rtn++;
    Ti.Add = -0x1000;
    if (Ti.Kido == 0) Ti.Kido = 0x5a00;
  }
}

void Survivor_title_sel(void) {
  switch (pCtcb->Sub_rtn2) {
  default:
    Ti.Kido += Ti.Add;
    Fade_adjust(3, Ti.Kido, 0, 0);
    if (Fade_status(3)) {
      Ti.Add = 0;
      Ti.Kido = -1;
    }
    if (!(G.Key_trg & KEY_CONFIRM || G.Padd_trg & PADD_START)) goto sel;
    if (!Fade_status(3)) {
      Ti.Add = -0x1000;
      goto sel;
    }
    if (Ti.Cursor == 0) {
      G.System_flg |= SYS_NEW_GAME;
      if (G.System_flg & SYS_TOFU) {
        Rumble_pulse(7, 0);
        Rumble_set(9, 0xff, 0);
        Rumble_ramp(4, 0xff, 0x3c, 0xa);
        Rumble_set(0x14, 0x78, 0x1e);
        Rumble_ramp(0x10, 0x78, 0x32, 0x32);
      } else {
        Rumble_pulse(7, 0);
        Rumble_set(9, 0xff, 0);
        Rumble_ramp(4, 0xff, 0x3c, 0xa);
      }
      Snd_se_stad(0x4000000, 0);
      Fade_set(0x100, -0x800, 7, 1);
      pCtcb->Sub_rtn2 = 1;
  case 1:
      if (!Fade_status(0)) {
        Moji_Survivor_title(0x80, 0x80, 1);
        Moji_Survivor_sel();
        Task_sleep(1);
        return;
      }
      Fade_set(0x200, 0x80, 7, 1);
      Fade_adjust(0, 0x200, 0x10101000, 0);
    } else {
      Snd_se_stad(0x4050000, 0);
      G.System_flg &= ~SYS_SURVIVOR;
      G.System_flg &= ~SYS_TOFU;
      Game_state_clr(1);
      Fade_set(0x200, 0x1800, 7, 1);
      Fade_adjust(0, 0x200, 0x10101000, 0);
    }
    pCtcb->Sub_rtn2 = 2;
  case 2:
    if (!Fade_status(0)) {
      Moji_Survivor_title(0x80, 0x80, 1);
      Moji_Survivor_sel();
      Task_sleep(1);
      return;
    }
    Fade_set(0x200, 0, 7, 1);
    Fade_adjust(0, 0x7fff, -0x100, 0);
    pCtcb->Sub_rtn2 = 3;
    Task_sleep(1);
    return;
  case 3:
    Title_bg_reload();
    if (Ti.Cursor) {
      Snd_data_free(0);
      pCtcb->Sub_rtn2 = 4;
      Snd_sys_core_set(0x11, 0);
    }
  case 4:
    if (Ti.Cursor == 0) {
      Ti.Routine = 2;
      Ti.Sub_rtn = 3;
      Snd_work.idle_off = 0;
    } else {
      Ti.Routine = 1;
    }
    pCtcb->Sub_rtn2 = 0;
    break;
  case 5:
  sel:
    Title_blink_move();
    if (G.Padd1_trg & PADD_UP && Ti.Cursor == 1) {
      Snd_se_stad(0x4040000, 0);
      Ti.Cursor = 0;
    }
    if (G.Padd1_trg & PADD_DOWN && Ti.Cursor == 0) {
      Snd_se_stad(0x4040000, 0);
      Ti.Cursor = 1;
    }
    Ti.Out_rgb += 0x10;
    if (Ti.Out_rgb >= 0x80) Ti.Out_rgb = 0x80;
    Ti.In_rgb += 0x10;
    if (Ti.In_rgb >= 0x80) Ti.In_rgb = 0x80;
    Moji_Survivor_title(Ti.In_rgb, Ti.Out_rgb, 0);
    Moji_Survivor_sel();
    pCtcb->Sub_rtn2 = 0;
    break;
  }
}

void Title_init_tbl_load(void) {
  GLOBAL *pG;
  uchar *pData;
  INIT_TBL *p;
  long i;
  INIT_TBL bak;
  ushort *q;

  pG = &G;
  pG->pFree_work = Free_work_buf + 0x1A000;
  if (!Snd_file_load("common/datu/init_tbl.dat", BG_ADR, 4)) {
    Load_error(Title_src_name, 0xdc5);
    return;
  }
  pData = BG_ADR;
  p = INIT_TBL_ADR;
  bak = *p;
  Mem_copy(pG->Card_head, pData + G.Scenario_id * 0x798, 0x798);
  p->Game_play_time = Swap32(p->Game_play_time);
  p->Front_play_time = Swap32(p->Front_play_time);
  p->Pl_poison_timer = Swap16(p->Pl_poison_timer);
  p->Ex_level_bak = Swap16(p->Ex_level_bak);
  p->Status_bak = Swap32(p->Status_bak);
  p->Pl_life = Get_le16(&p->Pl_life);
  p->Zonbi_cnt = Swap16(p->Zonbi_cnt);
  p->Cure_cnt = Swap16(p->Cure_cnt);
  p->Save_cnt = Swap16(p->Save_cnt);
  p->Pl_pos_x = Get_le16(&p->Pl_pos_x);
  p->Pl_pos_y = Get_le16(&p->Pl_pos_y);
  p->Pl_pos_z = Get_le16(&p->Pl_pos_z);
  p->Weapon_mugen = Swap32(p->Weapon_mugen);
  for (i = 0; i < 0x8e; i++) {
    q = &p->Bgm_tbl[i];
  }
  p->Stereo = bak.Stereo;
  p->Vol_Se = bak.Vol_Se;
  p->Vol_Bgm = bak.Vol_Bgm;
  p->Key_idx = bak.Key_idx;
  p->Option_flg = bak.Option_flg;
}

void Moji_set_work(void) {
  TITLE_SPR *p;
  ulong i;

  for (i = 0; i < 62; i++) {
    p = &Ti.Spr[i];
    p->u.Rgb = Swap32(0x808080);
    p->x0 = Moji_work_tbl[i].x;
    p->y0 = Moji_work_tbl[i].y;
    p->w = Moji_work_tbl[i].w;
    p->h = Moji_work_tbl[i].h;
    p->u0 = Moji_work_tbl[i].u;
    p->v0 = Moji_work_tbl[i].v;
    p->clut = 0;
    p->u.c.code = 2;
    p->Attr = Moji_work_tbl[i].Attr;
  }
  if (G.System_flg & SYS_TOFU) {
    Ti.Spr[34].x0 += 0x10;
    Ti.Spr[34].y0 -= 4;
  }
}

void Moji_SelectMode(ulong a, ulong b, ulong c, ulong d) {
  TITLE_SPR *p;
  ulong k;
  long i;
  long j;
  ulong x;

  if (d) {
    k = Ti.Slide_cnt;
  } else {
    k = 8 - Ti.Slide_cnt;
  }
  for (i = 0; i < 4; i++) {
    for (j = 1; j >= 0; j--) {
      p = &Ti.Spr[j + i * 2];
      p->y0 = Moji_work_tbl[j + i * 2].y;
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = 0x80;
      if (Ti.Slide_cnt && i == b) {
        if (d) {
          p->y0 -= (short)((c * k * k * k * k) >> 12);
        } else {
          p->y0 -= (short)(c - ((c * k * k * k * k) >> 12));
        }
      } else if (Ti.Slide_cnt) {
        p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.Out_rgb;
      }
      if (i == a) {
        if (Ti.Slide_cnt != 8) {
          p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.Blink + 0x4d;
        }
        x = 0;
      } else {
        x = 0xc0;
      }
      if (p->u.c.r0) {
        if (j == 0) {
          Tera_sprt_abr_set(5, 0x32, p, Title_spr_z[0], 0x12, 1, (ushort)(((x + 0x200) >> 4) | 0x400));
        } else {
          Tera_sprt_abr_set(5, 0x32, p, Title_spr_z[0], 0x12, 2, (ushort)(((x + 0x200) >> 4) | 0x400));
        }
      }
    }
  }
}

void Moji_Rookie(ulong a) {
  TITLE_SPR *p;
  ulong i;
  ulong j;
  ulong n;
  ulong cnt;

  for (i = 0; i < 3; i++) {
    for (j = 0; j < 2; j++) {
      p = &Ti.Spr[i * 2 + 8 + j];
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.In_rgb;
    }
  }
  cnt = 3;
  if (a == 0) {
    if (Ti.Rookie_flg == 1) {
      Ti.Spr[8].clut = 0xc0;
      Ti.Spr[9].clut = 0xc0;
      Ti.Spr[10].clut = 0;
      Ti.Spr[11].clut = 0;
      n = 1;
    } else {
      Ti.Spr[8].clut = 0;
      Ti.Spr[9].clut = 0;
      Ti.Spr[10].clut = 0xc0;
      Ti.Spr[11].clut = 0xc0;
      n = 0;
    }
    Ti.Spr[12].clut = 0xc0;
    Ti.Spr[13].clut = 0xc0;
  } else {
    Ti.Spr[8].clut = 0xc0;
    Ti.Spr[9].clut = 0xc0;
    Ti.Spr[10].clut = 0xc0;
    Ti.Spr[11].clut = 0xc0;
    Ti.Spr[12].clut = 0;
    Ti.Spr[13].clut = 0;
    n = 2;
  }
  p = &Ti.Spr[n * 2 + 8];
  if (Ti.In_rgb + Ti.Blink - 0x33 >= 0) {
    p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.In_rgb + Ti.Blink - 0x33;
  }
  for (i = 0; i < cnt; i++) {
    if (p->u.c.r0 && Ti.Slide_cnt == 8) {
      Tera_sprt_abr_set(5, 0x32, &Ti.Spr[i * 2 + 9], Title_spr_z[0], 0x12, 2,
                  (ushort)(((Ti.Spr[i * 2 + 8].clut + 0x200) >> 4) | 0x400));
      Tera_sprt_abr_set(5, 0x32, &Ti.Spr[i * 2 + 8], Title_spr_z[0], 0x12, 1,
                  (ushort)(((Ti.Spr[i * 2 + 8].clut + 0x200) >> 4) | 0x400));
    }
  }
}

void Moji_Arrange(ulong a) {
  ulong j;
  TITLE_SPR *p;
  ulong i;
  ulong n;

  for (i = 0; i < 2; i++) {
    for (j = 0; j < 2; j++) {
      p = &Ti.Spr[i * 2 + 14 + j];
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.In_rgb;
    }
  }
  for (j = 0; j < 2; j++) {
    switch (a) {
    case 0:
      if (j == 0) {
        Ti.Spr[j + 14].clut = 0;
      } else {
        Ti.Spr[j + 14].clut = 0;
      }
      Ti.Spr[j + 16].clut = 0xc0;
      n = 0;
      break;
    case 1:
      Ti.Spr[j + 14].clut = 0xc0;
      if (j == 0) {
        Ti.Spr[j + 16].clut = 0;
      } else {
        Ti.Spr[j + 14].clut = 0;
      }
      n = 1;
      break;
    }
  }
  p = &Ti.Spr[n * 2 + 14];
  if (Ti.In_rgb + Ti.Blink - 0x33 >= 0) {
    p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.In_rgb + Ti.Blink - 0x33;
  }
  for (i = 0; i < 2; i++) {
    if (Ti.Slide_cnt == 8) {
      Tera_sprt_abr_set(5, 0x31, &Ti.Spr[i * 2 + 14], Title_spr_z[0], 0x12, 1,
                  (ushort)(((Ti.Spr[i * 2 + 14].clut + 0x200) >> 4) | 0x400));
      Tera_sprt_abr_set(5, 0x32, &Ti.Spr[i * 2 + 15], Title_spr_z[0], 0x12, 2,
                  (ushort)(((Ti.Spr[i * 2 + 15].clut + 0x200) >> 4) | 0x400));
    }
  }
}

void Moji_menu_put(ulong a, long b) {
  TITLE_SPR *p;
  ulong i;
  TITLE_SPR s;

  switch (b) {
  case 0:
    p = &Ti.Spr[0];
    p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.Blink + 0x20;
    p->clut = 0;
    p->x0 = 0x78;
    p->y0 = 0xa0;
    Spr_sprt_put(p, 0x12, 0xa, 0x420);
    s = *p;
    s.Attr = 0;
    s.y0++;
    Spr_sprt_put(&s, 0x12, 0xa, 0x420);
    break;
  case 1:
    p = &Ti.Spr[0];
    if (a == 3) {
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = 0x20;
    } else {
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.Blink + 0x20;
    }
    p->clut = 0;
    p->x0 = 0x7e;
    p->y0 = 0x9c;
    Spr_sprt_put(p, 0x12, 0xa, 0x420);
    s = *p;
    s.Attr = 0;
    s.y0++;
    Spr_sprt_put(&s, 0x12, 0xa, 0x420);
    p = &Ti.Spr[0];
    if (a == 3) {
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.Blink + 0x20;
    } else {
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = 0x20;
    }
    p->clut = 0;
    p->x0 = 0x78;
    p->y0 = 0xb3;
    Spr_sprt_put(p, 0x12, 0xa, 0x420);
    s = *p;
    s.Attr = 0;
    s.y0++;
    Spr_sprt_put(&s, 0x12, 0xa, 0x420);
    break;
  case 2:
    for (i = 2; i < 5; i++) {
      p = &Ti.Spr[i];
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = 0x20;
      switch (i) {
      case 2:
        p->x0 = 8;
        p->y0 = 0x9c;
        break;
      case 3:
        p->x0 = 0x78;
        p->y0 = 0xb3;
        break;
      case 4:
        p->x0 = 0xb8;
        p->y0 = 0x9c;
        break;
      }
    }
    p = &Ti.Spr[a];
    p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.Blink + 0x20;
    for (i = 2; i < 5; i++) {
      Ti.Spr[i].clut = 0;
      Spr_sprt_put(&Ti.Spr[i], 0x12, 0xa, 0x420);
      s = Ti.Spr[i];
      s.Attr = 0;
      s.y0++;
      Spr_sprt_put(&s, 0x12, 0xa, 0x420);
    }
    break;
  case 3:
    for (i = 0; i < 5; i++) {
      p = &Ti.Spr[i];
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = 0x20;
      switch (i) {
      case 0:
        p->x0 = 0x20;
        p->y0 = 0x93;
        break;
      case 2:
        p->x0 = 0x80;
        p->y0 = 0x98;
        break;
      case 3:
        p->x0 = 0x78;
        p->y0 = 0xbe;
        break;
      case 4:
        p->x0 = 0x7e;
        p->y0 = 0xad;
        break;
      }
    }
    p = &Ti.Spr[a];
    p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.Blink + 0x20;
    for (i = 0; i < 5; i++) {
      if (i != 1) {
        Ti.Spr[i].clut = 0;
        Spr_sprt_put(&Ti.Spr[i], 0x12, 0xa, 0x420);
        s = Ti.Spr[i];
        s.Attr = 0;
        s.y0++;
        Spr_sprt_put(&s, 0x12, 0xa, 0x420);
      }
    }
    break;
  case 4:
    for (i = 0; i < 5; i++) {
      p = &Ti.Spr[i];
      p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = 0x20;
      switch (i) {
      case 0:
        p->x0 = 0x28;
        p->y0 = 0x93;
        break;
      case 1:
        p->x0 = 0xa8;
        p->y0 = 0x93;
        break;
      case 2:
        p->x0 = 8;
        p->y0 = 0xad;
        break;
      case 3:
        p->x0 = 0x78;
        p->y0 = 0xbe;
        break;
      case 4:
        p->x0 = 0xb8;
        p->y0 = 0xad;
        break;
      }
    }
    p = &Ti.Spr[a];
    p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.Blink + 0x20;
    for (i = 0; i < 5; i++) {
      Ti.Spr[i].clut = 0;
      Spr_sprt_put(&Ti.Spr[i], 0x12, 0xa, 0x420);
      s = Ti.Spr[i];
      s.Attr = 0;
      s.y0++;
      Spr_sprt_put(&s, 0x12, 0xa, 0x420);
    }
    break;
  }
}

void Moji_Survivor_sel(void) {
  TITLE_SPR *p;
  ulong i;
  ulong j;

  for (i = 0; i < 2; i++) {
    for (j = 0; j < 2; j++) {
      p = &Ti.Spr[i * 2 + 25 + j];
      if (i == Ti.Cursor) {
        p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = Ti.Blink + 0x4d;
        Ti.Spr[i * 2 + 25 + j].clut = 0;
      } else {
        p->u.c.r0 = p->u.c.g0 = p->u.c.b0 = 0x80;
        Ti.Spr[i * 2 + 25 + j].clut = 0xc0;
      }
    }
    Tera_sprt_abr_set(5, 0x31, &Ti.Spr[i * 2 + 25], Title_spr_z[0], 0x12, 1,
                (ushort)(((Ti.Spr[i * 2 + 25].clut + 0x200) >> 4) | 0x400));
    Tera_sprt_abr_set(5, 0x32, &Ti.Spr[i * 2 + 26], Title_spr_z[0], 0x12, 2,
                (ushort)(((Ti.Spr[i * 2 + 26].clut + 0x200) >> 4) | 0x400));
  }
}

void Moji_Survivor_title(ulong a, ulong b, ulong c) {
  ulong i;

  for (i = 0; i < 4; i++) {
    Ti.Spr[i + 30].u.c.r0 = Ti.Spr[i + 30].u.c.g0 = Ti.Spr[i + 30].u.c.b0 = a;
    Ti.Spr[i + 30].clut = 0;
    if (a) {
      if (c) {
        Ti.Spr[i + 30].u.c.code = 2;
        Ti.Spr[i + 30].Attr = 1;
        Spr_sprt_put(&Ti.Spr[i + 30], 0x15, 0x32, 0x7580);
      } else {
        Ti.Spr[i + 30].u.c.code = 2;
        Ti.Spr[i + 30].Attr = 1;
        Spr_sprt_put(&Ti.Spr[i + 30], 0x15, 0x32, 0x7580);
        Spr_sprt_put(&Ti.Spr[i + 30], 0x15, 0x32, 0x7580);
      }
    }
  }
  Ti.Spr[34].u.c.r0 = Ti.Spr[34].u.c.g0 = Ti.Spr[34].u.c.b0 = b;
  Ti.Spr[34].clut = 0;
  Ti.Spr[34].u.c.code = 0;
  Spr_sprt_put(&Ti.Spr[34], 0x15, 0x33, 0x7580);
}

void Moji_License(void) {
  Ti.Spr[29].clut = 0;
  Ti.Spr[29].u.c.code = 0;
  Ti.Spr[29].u.c.r0 = 0x60;
  Ti.Spr[29].u.c.g0 = 0x60;
  Ti.Spr[29].u.c.b0 = 0x60;
  Spr_sprt_put(&Ti.Spr[29], 0x12, 0xa, 0x420);
}

void Title_lic_disp(void) {
  TITLE_SPR *p;
  TITLE_SPR s;

  if (!(G.System_flg & SYS_CARD_LOAD)) {
    if (Ti.Box_rgb) Ti.Box_rgb -= 2;
    if (Ti.Logo_cnt >= 0) {
      Ti.Logo_cnt--;
      Ti.Logo_y = Ti.Logo_cnt * (Ti.Logo_cnt * 0x2e) / 484 - 0x2e;
    }
    Ti.Spr[35].y0 = Ti.Logo_y + 0x4c;
    Ti.Spr[36].y0 = Ti.Logo_y + 0x4c;
    Ti.Spr[37].y0 = Ti.Logo_y + 0x4c;
    Spr_sprt_put(&Ti.Spr[35], 0x13, 6, 0x460);
    Spr_sprt_put(&Ti.Spr[36], 0x13, 6, 0x460);
    Spr_sprt_put(&Ti.Spr[37], 0x13, 6, 0x460);
    memcpy(&s, &Ti.Spr[35], sizeof(TITLE_SPR));
    s.u.c.code = 0;
    Spr_sprt_put(&s, 0x1a, 6, 0x30);
    memcpy(&s, &Ti.Spr[36], sizeof(TITLE_SPR));
    s.u.c.code = 0;
    Spr_sprt_put(&s, 0x1a, 6, 0x30);
    memcpy(&s, &Ti.Spr[37], sizeof(TITLE_SPR));
    s.u.c.code = 0;
    Spr_sprt_put(&s, 0x1a, 6, 0x30);
    if (Ti.Logo_cnt < 0 && Main.Fade[0].Kido <= 0) {
      if (Ti.Chara_rgb < 0x80) {
        Ti.Chara_rgb += Ti.Chara_rgb_add;
        if (Ti.Chara_rgb2 < 0x80) Ti.Chara_rgb2 += Ti.Chara_rgb_add;
        if (Ti.Chara_rgb == 0x100) {
          Ti.Chara_rgb = 0xff;
          Ti.Chara_rgb_add = -4;
        }
      }
      if (Ti.Chara_rgb_add < 0 && Ti.Chara_rgb == 0x7f) {
        Ti.Chara_rgb_add = 0;
        Ti.Chara_rgb = 0x80;
        Ti.Chara_rgb2 = 0x80;
      }
    }
    if (G.System_flg & SYS_SURVIVOR || G.System_flg & SYS_TOFU || G.System_flg & SYS_EX) {
      return;
    }
#ifdef CLAIRE
    p = &Ti.Spr[38];
#else
    p = &Ti.Spr[40];
#endif
    if (Ti.Chara_rgb > 0) {
      p[0].u.c.r0 = p[0].u.c.g0 = p[0].u.c.b0 = Ti.Chara_rgb;
      p[1].u.c.r0 = p[1].u.c.g0 = p[1].u.c.b0 = Ti.Chara_rgb;
      Spr_sprt_put(p, 0x1a, 6, 0x460);
      Spr_sprt_put(p + 1, 0x1a, 6, 0x460);
    }
  }
}

void Title_box_disp(void) {
  GLOBAL *pG = &G;

  Title_box_tbl[0][pG->Cbuf_id].b0 = Title_box_tbl[0][pG->Cbuf_id].g0 = Title_box_tbl[0][pG->Cbuf_id].r0 =
    Title_box_tbl[1][pG->Cbuf_id].b0 = Title_box_tbl[1][pG->Cbuf_id].g0 = Title_box_tbl[1][pG->Cbuf_id].r0 =
    Ti.Box_rgb;
  if (Ti.Box_rgb > 0) {
    Title_box_tbl[0][pG->Cbuf_id].code = 2;
    Title_box_tbl[0][pG->Cbuf_id].tag = 2;
    Title_box_tbl[1][pG->Cbuf_id].code = 2;
    Title_box_tbl[1][pG->Cbuf_id].tag = 2;
    Spr_tile_put(&Title_box_tbl[0][pG->Cbuf_id], 0, 0);
    Spr_tile_put(&Title_box_tbl[1][pG->Cbuf_id], 0, 0);
  }
}

/* Float constants. */
__declspec(section ".rodata") const float Title_spr_z[2] = { 10.0f, 0.0f };

char Ex_title1_name[] = "common/datu/extitle1.adt";
char Ex_title_name[] = "common/datu/extitle.adt";

void (*Ex_title_tbl[])(void) = { Ex_title_fade_in, Ex_title_sel };
void (*Ex_title_sel_tbl[])(void) = { Ex_title_sel_menu, Ex_title_sel_end, 0 };

#define GW(p, o) (*(short *)((uchar *)(p) + (o)))

void Title_game_init(void) {
  GLOBAL *pG = &G;

  Pad_mode_select(2);
  switch (pCtcb->Sub_rtn) {
  default:
    Game.Doordemo_flg = 3;
    Main.Scrl_type = 0;
    Bg_set_mode(2, 0);
    Fade_off(0);
    if (G.System_flg & SYS_NEW_GAME && !(G.System_flg & SYS_SURVIVOR)) {
      pCtcb->Sub_rtn = 1;
  case 1:
      Snd_work.idle_off = 0;
    }
    pG->Stereo = (pG->Stereo & 1) | (pG->Sound_mode & SOUND_STEREO);
    if (G.Status_flg & STAT_CLAIRE) {
      pG->Scenario_id = 2;
    } else {
      pG->Scenario_id = 0;
    }
    if (G.Status_flg & STAT_SCENARIO_B) {
      pG->Scenario_id++;
    }
    if (G.System_flg & SYS_SURVIVOR) {
      G.Status_flg |= STAT_SURVIVOR;
      pG->Scenario_id = 4;
    }
    if (G.System_flg & SYS_EX) {
      pG->Scenario_id = 5;
    }
    if (G.System_flg & SYS_EX && G.System_flg & SYS_NEW_GAME) {
      Task_execute(1, Sel_main);
    }
    pCtcb->Sub_rtn = 2;
    Task_sleep(1);
    return;
  case 2:
    if (!(G.System_flg & SYS_DEMO) && !(G.System_flg & SYS_SURVIVOR) && !(G.System_flg & SYS_EX)) {
      Task_execute(1, Opening_task);
      pCtcb->Sub_rtn = 3;
      Task_sleep(1);
      return;
    }
  case 3:
    if (G.System_flg & SYS_NEW_GAME) {
      if (G.System_flg & SYS_SURVIVOR) {
        Mess_set(0xb40000, 0x4c02, (ulong)(Title_mes_data + Title_mes_ofs[4]), 0);
      } else if (!(G.System_flg & SYS_EX)) {
        Mess_set(0xb40000, 0x4c02, (ulong)(Title_mes_data + Title_mes_ofs[0]), 0);
      }
    } else if (G.System_flg & SYS_EX) {
      Mess_set(0xb40000, 0x4c02, (ulong)(Title_mes_data + Title_mes_ofs[5]), 0);
    } else if (G.System_flg & SYS_DEMO) {
      Mess_set(0xb40000, 0x4c02, (ulong)(Title_mes_data + Title_mes_ofs[3]), 0);
    } else if (pG->Save_area == 0xf || pG->Save_area == 0x10) {
      if (!(G.Status_flg & STAT_SCENARIO_B)) {
        Mess_set(0xb40000, 0x4c02, (ulong)(Title_mes_data + Title_mes_ofs[0]), 0);
      } else {
        Mess_set(0xb40000, 0x4c02, (ulong)(Title_mes_data + Title_mes_ofs[1]), 0);
      }
    } else {
      Mess_set(0xb40000, 0x4c02, (ulong)(Title_mes_data + Title_mes_ofs[2]), 0);
    }
    Config_game_flg = 1;
    if (G.System_flg & SYS_NEW_GAME) {
      DEBUG_PRINT("Save area %d\n", G.Save_area);
      if (G.System_flg & SYS_EASY) {
        G.Status_flg |= STAT_ROOKIE;
        if (Us_flg == 0) G.System_flg |= SYS_ARRANGE;
      }
      Title_init_tbl_load();
      if (pCtcb->Stop) return;
      if (G.System_flg & SYS_SURVIVOR) {
        pG->Stage_no = 2;
        pG->Room_no = 4;
        pG->Cut_no = 3;
        pG->Player_M.t[0] = -0x1cff;
        pG->Player_M.t[1] = 0;
        pG->Player_M.t[2] = -0x5fac;
        pG->Player_Cdir_y = 0x800;
        pG->Player_nFloor = 0;
        if (G.System_flg & SYS_TOFU) {
          pG->Player_Id = 0xd;
          pG->Player_Life = 400;
        } else {
          pG->Player_Id = 0xc;
          pG->Player_Life = 200;
        }
      } else if (G.System_flg & SYS_EX) {
        pG->Ex_pl_no = Ex_chara_tbl[pG->Player_Id];
        pG->Ex_level = Ti.Level + 1;
        pG->Ex_open_bak = pG->Ex_work[1];
        Memcpy(pG->Result_rec_bk, &pG->Ex_work[4], 0x3c);
        pG->Stage_no = 5;
        pG->Stage_ofs = 9;
        pG->Room_no = 0x12;
        pG->Cut_no = 1;
        pG->Player_M.t[0] = -0x450a;
        pG->Player_M.t[1] = 0;
        pG->Player_M.t[2] = -0x1ef3;
        pG->Player_Cdir_y = -0x6ab;
        pG->Player_nFloor = 0;
        pG->Player_Life = 200;
        Sce_rnd_flg_set();
      } else {
        DEBUG_PRINT("Save area %d %x\n", G.Save_area, G.Status_flg & STAT_SCENARIO_B);
        if (!(G.Status_flg & STAT_SCENARIO_B)) {
          pG->Stage_no = 0;
          pG->Room_no = 0;
          pG->Cut_no = 0;
          pG->Player_M.t[0] = 0x4972;
          pG->Player_M.t[1] = 0;
          pG->Player_M.t[2] = -0xc5c;
          pG->Player_Cdir_y = 0x800;
          pG->Player_nFloor = 0;
        } else {
          pG->Stage_no = 0;
          pG->Room_no = 4;
          pG->Cut_no = 0;
          pG->Player_M.t[0] = -0x4600;
          pG->Player_M.t[1] = 0;
          pG->Player_M.t[2] = -0x54da;
          pG->Player_Cdir_y = 0x190;
          pG->Player_nFloor = 0;
        }
        pG->Partner_life = 200;
        pG->Partner_poison = 0;
        pG->Player_Id = 0;
        if (G.Status_flg & STAT_CLAIRE) pG->Player_Id = 1;
        pG->Player_Life = pG->Pl_life = 200;
      }
      GW(pG, 0x3a4c) = GW(pG, 0x3b20) = pG->Player_M.t[0];
      GW(pG, 0x3a50) = GW(pG, 0x3b20) = pG->Player_M.t[2];
      GW(pG, 0x3bca) = pG->Player_M.t[1];
      pG->Player_Poison_timer = 0;
      pG->Player_Poison_down = 0;
      pG->Key_idx = Main.Key_idx;
      Init_item_set();
      G.Mode_flg_bk[0] = (uchar)Hard_flg;
      G.Mode_flg_bk[1] = (uchar)Us_flg;
      pG->Game_play_time = 0;
      goto reset;
    } else if (G.System_flg & SYS_DEMO) {
      G.System_flg &= ~SYS_EASY;
      G.Status_flg &= ~STAT_ROOKIE;
      pG->Stage_no = Game.Pdemo_stage_no;
      pG->Room_no = Game.Pdemo_room_no;
      pG->Cut_no = Game.Pdemo_cut_no;
      St.Equip_item_id = pG->Equip_id = Game.Pdemo_equip_id;
      St.Equip_item_no = pG->Equip_no = Game.Pdemo_equip_no;
      pG->Player_Id = Game.Pdemo_pl_id;
      pG->Player_M.t[0] = (short)Swap16(Game.Pdemo_pos_x);
      pG->Player_M.t[1] = (short)Swap16(Game.Pdemo_pos_y);
      pG->Player_M.t[2] = (short)Swap16(Game.Pdemo_pos_z);
      pG->Player_Cdir_y = (short)Swap16(Game.Pdemo_dir_y);
      pG->Player_nFloor = (short)Swap16(Game.Pdemo_pos_y) / -1800;
      Game.Pdemo_len = Swap16(Game.Pdemo_len);
      pG->Max_item_num = 8;
      Memcpy(pG->Item_work, Game.Pdemo_item, 0x2c);
      Game.Key_idx_save = pG->Key_idx;
      pG->Key_idx = Game.Pdemo_key_idx;
      pG->Player_Life = pG->Pl_life = 200;
      Main.Pdemo_skip = 0;
      Config_game_flg = 0;
      Us_flg = 1;
    } else if (G.System_flg & SYS_CONFIG) {
      pG->Stage_no = 0;
      pG->Room_no = 0x19;
      pG->Player_M.t[0] = GW(pG, 0x3a4c) = GW(pG, 0x3b20) = 0x4972;
      pG->Player_M.t[1] = GW(pG, 0x3bca) = 0;
      pG->Player_M.t[2] = GW(pG, 0x3a50) = GW(pG, 0x3b22) = -0xc5c;
      pG->Player_Cdir_y = 0x800;
      pG->Player_nFloor = 0;
      pG->Cut_no = 0;
      pG->Partner_life = 200;
      pG->Partner_poison = 0;
      pG->Player_Id = 0;
      if (G.Status_flg & STAT_CLAIRE) pG->Player_Id = 1;
      pG->Player_Life = G.Pl_life = 200;
      pG->Player_Poison_timer = 0;
      pG->Player_Poison_down = 0;
      G.Key_idx = Main.Key_idx;
      Init_item_set();
      Osp_off_flg = 1;
      Bg_set_mode(2, 0);
      Config_game_flg = 0;
    } else {
      pG->Player_Id = pG->Pl_id;
      pG->Player_M.t[0] = pG->Pl_pos_x;
      pG->Player_M.t[1] = pG->Pl_pos_y;
      pG->Player_M.t[2] = pG->Pl_pos_z;
      pG->Player_Cdir_y = *(short *)&pG->Pl_dir[0];
      pG->Player_nFloor = pG->Pl_pos_y / -1800;
      pG->Player_Life = pG->Pl_life;
      if (G.System_flg & SYS_EX) pG->Stage_ofs = 9;
      Hard_flg = (char)G.Mode_flg_bk[0];
      Us_flg = (char)G.Mode_flg_bk[1];
      if (Us_flg) {
        G.System_flg |= SYS_US;
      } else {
        G.System_flg &= ~SYS_US;
      }
    }
    pG->Room_no_old = 0xff;
  reset:
    St_reset();
    if (pG->Sound_mode & 0x40) {
      pG->Weapon_mugen &= ~1;
    } else {
      pG->Weapon_mugen |= 1;
    }
    if (pG->Sound_mode & 0x20) {
      pG->Weapon_mugen |= 0xffffdf00;
    } else {
      pG->Weapon_mugen &= 0x2001;
    }
    switch (pG->Scenario_id) {
    case 0:
    case 1:
      Snd_sys_core_set(0, 4);
      break;
    case 2:
    case 3:
      Snd_sys_core_set(1, 4);
      break;
    case 4:
      if (G.System_flg & SYS_TOFU) {
        Snd_sys_core_set(0xd, 4);
      } else {
        Snd_sys_core_set(0xc, 4);
      }
      break;
    case 5:
      switch (Ex_chara_tbl[pG->Player_Id]) {
      case 0:
        Snd_sys_core_set(0, 4);
        break;
      case 1:
        Snd_sys_core_set(1, 4);
        break;
      case 2:
        Snd_sys_core_set(0xe, 4);
        break;
      case 3:
        Snd_sys_core_set(0xb, 4);
        break;
      }
      break;
    }
    Snd_sys_init_sub2();
    Esp_init_C();
    if (pCtcb->Stop) return;
    Em_move_tbl_set();
    Set_stage();
    pCtcb->Sub_rtn = 4;
    return;
  case 4:
    pG->pFree_work = pG->pFree_work_head;
    pG->pEnemy[0] = (ENEMY_WORK *)&pG->Player_Be_flg;
    pG->Player_Be_flg = 1;
    Player_set((ENEMY_WORK *)&pG->Player_Be_flg);
    if (pCtcb->Stop) return;
    Spl_set();
    Kage_work_init();
    Kage_work9_init();
    Sce_test_init();
    pCtcb->Sub_rtn = 5;
  case 5:
    Set_room();
    if (pCtcb->Stop) return;
    pCtcb->Sub_rtn = 6;
  case 6:
    if (Moji.Mess_flg & MESSF_ACTIVE) {
      Task_sleep(1);
      return;
    }
    G.System_flg |= SYS_GAME;
    Play_time_ctr(pG->Game_play_time);
    Main.Vloop = 2;
    Bg_set_mode(0, 0);
    Main.Bg_chg_flg = 1;
    Cut_change(pG->Cut_no);
    Cut_check(1);
    pCtcb->Sub_rtn = 0;
    return;
  }
}

void Ex_title_init(void) {
  TITLE_WORK *p = &Ti;

  Snd_work.idle_off = 1;
  D_title_280BD = 0;
  Clear_save_flg = 0;
  if (Snd_play_ck(7, 0) & 1) {
    Moji_menu_put(2, 4);
    Moji_SelectMode(3, 3, 0x25, 0);
    Moji_License();
    Title_lic_disp();
    return;
  }
  Main.Vloop = 0;
  G.System_flg |= SYS_EX;
  G.Status_flg |= STAT_EX;
  Snd_data_free(0);
  Snd_sys_core_set(0x14, 0);
  Adt_load(Ex_title1_name, Free_work_buf + 0x1A000, 4);
  if (!Tera_tex_load(0x16, Free_work_buf + 0x1A000, 1, 0)) {
    DEBUG_MES("Texture load error\n");
  }
  Gxt_tlut_move(0, 0x1e0, 0x200, 0);
  Main.Scrl_type = 1;
  Fade_set(0x203, 0, 7, 0);
  Fade_adjust(3, 0x7c00, 0, 0);
  ((ulong *)BG_ADR)[0] = 0x10000000;
  ((ulong *)BG_ADR)[1] = 0x2000000;
  ((ulong *)BG_ADR)[2] = Swap32(0x1E00C);
  ((ulong *)BG_ADR)[3] = 0;
  ((ulong *)BG_ADR)[4] = Swap32(0xF00100);
  Adt_load(Ex_title_name, BG_ADR + 0x14, 4);
  if (!Tera_tex_load(0xbb, BG_ADR, 1, 0)) {
    DEBUG_MES("Texture load error\n");
  }
  ((ulong *)(BG_ADR + 0x1E000))[0] = 0x10000000;
  ((ulong *)(BG_ADR + 0x1E000))[1] = 0x2000000;
  ((ulong *)(BG_ADR + 0x1E000))[2] = Swap32(0xA00C);
  ((ulong *)(BG_ADR + 0x1E000))[3] = 0;
  ((ulong *)(BG_ADR + 0x1E000))[4] = Swap32(0xA00080);
  if (!Tera_tex_load(0xbc, BG_ADR + 0x1E000, 1, 0)) {
    DEBUG_MES("Texture load error\n");
  }
  Bg_tex_mode = 1;
  Moji_set_work();
  p->Chara_rgb = 0;
  p->Chara_rgb_add = 0;
  p->Chara_rgb2 = 0;
  p->Cursor = 0;
  p->Add = 0;
  p->Kido = 0xf8;
  p->Blink = 0;
  p->Blink_add = 2;
  p->Sub_rtn = 0;
  p->Sub_rtn2 = 0;
  p->Sub_rtn3 = 0;
  p->Sub_rtn4 = 0;
  p->Out_rgb = 0x80;
  p->In_rgb = 0;
  p->Logo_y = 0xf0;
  p->Box_rgb = 0;
  p->Logo_cnt = -1;
  p->Slide_cnt = 0;
  p->Routine++;
  G.Ex_open_bak = G.Ex_work[1];
  Bg_set_mode(0, 0);
  Fade_off(0);
  Fade_off(1);
  Fade_off(2);
  Fade_set(0x203, 0, 7, 0);
  Fade_adjust(3, 0x7c00, 0, 0);
}

void Ex_title_main(void) {
  Ex_title_tbl[Ti.Sub_rtn]();
}

void Ex_title_fade_in(void) {
  TITLE_WORK *p = &Ti;

  Fade_adjust(3, p->Kido << 7, 0, 0);
  if (G.Padd1_trg & PADD_BUTTONS) {
    p->Timer = 0x20;
    p->Sub_rtn2 = 1;
  }
  if (p->Sub_rtn2 == 0) {
    p->Kido -= 4;
  } else {
    p->Kido -= 0x20;
  }
  if (p->Kido <= 0) {
    if (p->Sub_rtn2 == 0) p->Timer = 0x20;
    p->Kido = 0;
    p->Sub_rtn++;
    p->Sub_rtn2 = 0;
    Fade_off(3);
  }
  Moji_Ex_title(0, p->Sub_rtn2, 0, 0);
}

void Ex_title_sel(void) {
  Ex_title_sel_tbl[Ti.Sub_rtn2]();
}

void Ex_title_sel_menu(void) {
  TITLE_WORK *p = &Ti;

  switch (p->Sub_rtn3) {
  case 0:
    if (p->Timer == 0) p->Sub_rtn3++;
    Moji_Ex_title(p->Cursor, 3, 0, 0);
    break;
  case 1:
    if (G.System_flg & SYS_PAD_REPEAT) {
      if (G.Padd1 & PADD_UP && p->Cursor != 0) {
        Snd_se_stad(0x4040000, 0);
        p->Cursor--;
      }
      if (G.Padd1 & PADD_DOWN && p->Cursor < 3) {
        Snd_se_stad(0x4040000, 0);
        p->Cursor++;
      }
    }
    if (G.Key_trg & KEY_CONFIRM || G.Padd_trg & PADD_START) {
      switch (p->Cursor) {
      case 1:
        if (G.Ex_work[1] < 1) {
          p->Level = 0;
          p->Sub_rtn2 = 1;
          p->Sub_rtn3 = 0;
          Rumble_pulse(7, 0);
          Rumble_set(9, 0xff, 0);
          Rumble_ramp(4, 0xff, 0x3c, 0xa);
        } else {
          Snd_se_stad(0x4060000, 0);
          p->Sub_rtn3 = 2;
        }
        break;
      case 3:
        Snd_se_stad(0x4050000, 0);
        p->Sub_rtn2 = 1;
        p->Sub_rtn3 = 0;
        break;
      case 2:
        Snd_se_stad(0x4060000, 0);
        p->Sub_rtn2 = 1;
        p->Sub_rtn3 = 0;
        break;
      default:
        Rumble_pulse(7, 0);
        Rumble_set(9, 0xff, 0);
        Rumble_ramp(4, 0xff, 0x3c, 0xa);
        p->Sub_rtn2 = 1;
        p->Sub_rtn3 = 0;
        break;
      }
    }
    Title_blink_move();
    Moji_Ex_title(p->Cursor, 3, 0, 0);
    break;
  case 2:
    Ex_title_sel_level();
    break;
  }
}

void Ex_title_sel_level(void) {
  TITLE_WORK *p = &Ti;

  switch (p->Sub_rtn4) {
  case 0:
    p->Fade_rtn = 0;
    p->Slide_cnt = 0;
    p->Out_rgb = 0x80;
    p->In_rgb = 0;
    p->Blink = 0;
    p->Blink_add = 2;
    p->Cursor = 0;
    p->Level = 0;
    Title_level_dir = 0;
    p->Sub_rtn4 = 1;
    if (G.Ex_work[1] > 1) {
      p->Spr[54].x0 = 0x60;
      p->Spr[56].x0 = 0x90;
      p->Spr[58].x0 = 0xc0;
      p->Spr[55].x0 = 0x60;
      p->Spr[57].x0 = 0x90;
      p->Spr[59].x0 = 0xc0;
    } else {
      p->Spr[54].x0 = 0x78;
      p->Spr[56].x0 = 0xa8;
      p->Spr[58].x0 = 0x140;
      p->Spr[55].x0 = 0x78;
      p->Spr[57].x0 = 0xa8;
      p->Spr[59].x0 = 0x140;
    }
  case 1:
    p->Out_rgb -= 0x10;
    p->In_rgb += 0x10;
    if (++p->Slide_cnt == 8) {
      p->Out_rgb = 0;
      p->In_rgb = 0x80;
      p->Sub_rtn4++;
    }
    break;
  case 2:
    if (p->Cursor == 0) {
      if (G.Padd1_trg & PADD_LEFT && p->Level != 0) {
        Snd_se_stad(0x4040000, 0);
        p->Level--;
      }
      if (G.Padd1_trg & PADD_RIGHT && (uchar)p->Level < G.Ex_work[1]) {
        Snd_se_stad(0x4040000, 0);
        p->Level++;
      }
    }
    if (G.Padd1_trg & PADD_UP && p->Cursor != 0) {
      Snd_se_stad(0x4040000, 0);
      p->Cursor--;
    }
    if (G.Padd1_trg & PADD_DOWN && p->Cursor < 1) {
      Snd_se_stad(0x4040000, 0);
      p->Cursor++;
    }
    if (G.Key_trg & KEY_CONFIRM || G.Padd_trg & PADD_START) {
      if (p->Cursor == 0) {
        p->Sub_rtn4 = 4;
        Rumble_pulse(7, 0);
        Rumble_set(9, 0xff, 0);
        Rumble_ramp(4, 0xff, 0x3c, 0xa);
      } else {
        Snd_se_stad(0x4050000, 0);
        p->Sub_rtn4 = 3;
      }
      break;
    }
    if (G.Key_trg & KEY_CANCEL) {
      Snd_se_stad(0x4050000, 0);
      p->Sub_rtn4 = 3;
    }
    Title_blink_move();
    break;
  case 3:
    Title_level_dir = 1;
    p->Blink = 0;
    p->Blink_add = 2;
    p->Out_rgb += 0x10;
    p->In_rgb -= 0x10;
    if (--p->Slide_cnt == 0) {
      p->Out_rgb = 0x80;
      p->In_rgb = 0;
      p->Cursor = 1;
      p->Sub_rtn3 = 1;
      p->Sub_rtn4 = 0;
    }
    break;
  case 4:
    if (Title_fade_out(0)) p->Sub_rtn4++;
    break;
  case 5:
    p->Routine = 2;
    p->Sub_rtn = 3;
    G.System_flg |= SYS_NEW_GAME;
    break;
  }
  Moji_Ex_level(p->Cursor, p->Level);
  Moji_Ex_title(1, 3, 0x18, Title_level_dir);
}

void Ex_title_sel_end(void) {
  TITLE_WORK *p = &Ti;

  switch (p->Sub_rtn3) {
  case 0:
    p->Fade_rtn = 0;
    p->Sub_rtn3++;
  case 1:
    if (p->Cursor == 0 || p->Cursor == 1) {
      if (Title_fade_out(0)) p->Sub_rtn3++;
    } else {
      if (Title_fade_out(1)) p->Sub_rtn3++;
    }
    break;
  case 2:
    switch (p->Cursor) {
    case 1:
      G.System_flg |= SYS_NEW_GAME;
      Snd_work.idle_off = 0;
      p->Routine = 2;
      p->Sub_rtn = 3;
      break;
    case 0:
      Snd_stop(7, -1);
      p->Routine = 2;
      p->Sub_rtn = 2;
      break;
    case 2:
      p->Routine = 7;
      break;
    case 3:
      G.Status_flg = G.Status_bak = 0;
      Game_state_clr(1);
      G.System_flg &= ~SYS_EX;
      G.Status_flg &= ~STAT_EX;
      Title_bg_reload();
      Snd_data_free(0);
      Snd_sys_core_set(0x11, 0);
      Fade_set(0x200, 0, 7, 1);
      Fade_adjust(0, 0x7c00, 0, 0);
      p->Routine = 1;
      break;
    }
    break;
  }
  Moji_Ex_title(p->Cursor, 3, 0, 0);
}

void Moji_Ex_title(ulong a, ulong b, ulong c, ulong d) {
  TITLE_WORK *p;
  TITLE_WORK *q;
  long i;
  TITLE_SPR *s;
  long j;
  ulong k;
  long n;

  p = &Ti;
  q = &Ti;
  if (b & 1) {
    if (p->Timer) {
      p->Timer--;
      n = p->Timer;
      if (p->Timer) {
        p->Spr[50].x0 = -(n * (n << 7) / 1024);
        p->Spr[51].x0 = 0xbc - n * (n << 7) / 1024;
        p->Spr[52].x0 = n * (n << 7) / 1024;
        p->Spr[53].x0 = n * (n << 7) / 1024 + 0xbc;
      }
      for (i = 0; i < 4; i++) {
        p->Spr[i + 50].u.c.r0 = 0x80;
        p->Spr[i + 50].u.c.g0 = 0x80;
        p->Spr[i + 50].u.c.b0 = 0x80;
      }
    } else if (p->Spr[52].u.c.r0) {
      for (i = 0; i < 2; i++) {
        p->Spr[i + 52].u.c.r0 -= 8;
        p->Spr[i + 52].u.c.g0 = p->Spr[i + 52].u.c.b0 = p->Spr[i + 52].u.c.r0;
      }
    }
    for (i = 3; i >= 0; i--) {
      Spr_sprt_put(&p->Spr[i + 50], 0x16, 0xa, 0x20);
    }
  }
  if (p->Timer == 0 && b & 2) {
    if (d) {
      k = p->Slide_cnt;
    } else {
      k = 8 - p->Slide_cnt;
    }
    for (i = 0; i < 4; i++) {
      for (j = 0; j < 2; j++) {
        s = &p->Spr[i * 2 + 42 + j];
        s->y0 = Moji_work_tbl[i * 2 + 42 + j].y;
        s->u.c.r0 = s->u.c.g0 = s->u.c.b0 = 0x80;
        if (p->Slide_cnt && i == a) {
          if (d) {
            s->y0 -= (c * k * k * k * k) >> 12;
          } else {
            s->y0 -= c - ((c * k * k * k * k) >> 12);
          }
        } else if (p->Slide_cnt) {
          s->u.c.r0 = s->u.c.g0 = s->u.c.b0 = 0x20 - (0x80 - Ti.Out_rgb) / 4;
        }
        if (i == a) {
          if (p->Slide_cnt == 8) {
            if (j == 0) {
              Ti.Spr[i * 2 + 42 + j].clut = 0;
            } else {
              Ti.Spr[i * 2 + 42 + j].clut = 0;
            }
          } else {
            if (j == 0) {
              Ti.Spr[i * 2 + 42 + j].clut = 0;
            } else {
              Ti.Spr[i * 2 + 42 + j].clut = 0;
            }
            s->u.c.r0 = s->u.c.g0 = s->u.c.b0 = Ti.Blink + 0x20;
          }
        } else {
          Ti.Spr[i * 2 + 42 + j].clut = 0xc0;
        }
        if (s->u.c.r0) {
          if (j == 0) {
            Tera_sprt_abr_set(5, 0x31, s, Title_spr_z[0], 0x12, 1,
                        (ushort)(((Ti.Spr[i * 2 + 42 + j].clut + 0x200) >> 4) | 0x400));
          } else {
            Tera_sprt_abr_set(5, 0x32, s, Title_spr_z[0], 0x12, 2,
                        (ushort)(((Ti.Spr[i * 2 + 42 + j].clut + 0x200) >> 4) | 0x400));
          }
        }
      }
    }
  }
}

void Moji_Ex_level(ulong a, ulong b) {
  TITLE_SPR *s;
  ulong i;
  ulong j;
  TITLE_WORK *p;

  p = &Ti;
  for (i = 0; i < 4; i++) {
    for (j = 0; j < 2; j++) {
      s = &p->Spr[i * 2 + 54 + j];
      s->u.c.r0 = s->u.c.g0 = s->u.c.b0 = 0x80;
      if ((a == 1 && i == 3) || (a == 0 && i == b)) {
        s->u.c.r0 = s->u.c.g0 = s->u.c.b0 = Ti.Blink + 0x4e;
      }
      Ti.Spr[i * 2 + 54 + j].clut = 0xc0;
      if (a) {
        Ti.Spr[60].clut = 0;
      } else {
        Ti.Spr[b * 2 + 54].clut = 0;
      }
      if ((p->Sub_rtn4 == 0 || p->Sub_rtn4 == 3) && i < 3) continue;
      if (j == 1) {
        Tera_sprt_abr_set(5, 0xb, s, Title_spr_z[0], 0x12, 2,
                    (ushort)(((Ti.Spr[i * 2 + 54 + j].clut + 0x200) >> 4) | 0x400));
      } else {
        Tera_sprt_abr_set(5, 0xa, s, Title_spr_z[0], 0x12, 1,
                    (ushort)(((Ti.Spr[i * 2 + 54 + j].clut + 0x200) >> 4) | 0x400));
      }
    }
  }
}

void Ex_title_result(void) {
  if (pCtcb->Sub_rtn != 1) {
    pCtcb->Sub_rtn = 1;
    Task_execute(2, Result_main);
    Task_sleep(1);
    return;
  }
  pCtcb->Sub_rtn = 0;
  Ti.Routine = 5;
  Ti.Box_rgb = 0;
  Ti.Logo_cnt = 0;
}

ulong Title_fade_out(ulong a) {
  TITLE_WORK *p = &Ti;

  if (a == 0) {
    switch (p->Fade_rtn) {
    case 0:
      Snd_se_stad(0x4000000, 0);
      Fade_set(0x100, -0x800, 7, 1);
      p->Fade_rtn++;
    case 1:
      if (Fade_status(0)) p->Fade_rtn++;
      break;
    case 2:
      Fade_set(0x200, 0x70, 7, 1);
      Fade_adjust(0, 0x1000, 0x10101000, 0);
      p->Fade_rtn++;
    case 3:
      if (Fade_status(0)) {
        Fade_set(0x200, 0, 7, 1);
        Fade_adjust(0, 0x7fff, -0x100, 0);
        return 1;
      }
      break;
    }
  } else {
    switch (p->Fade_rtn) {
    case 0:
      Fade_set(0x200, 0x1800, 7, 1);
      Fade_adjust(0, 0x240, 0x10101000, 0);
      p->Fade_rtn++;
    case 1:
      if (Fade_status(0)) {
        Fade_set(0x200, 0, 7, 1);
        Fade_adjust(0, 0x7fff, -0x100, 0);
        return 1;
      }
      break;
    }
  }
  return 0;
}

void Title_blink_move(void) {
  Ti.Blink = Ti.Blink + Ti.Blink_add;
  if (Ti.Blink == 0 || Ti.Blink > 0x30) {
    Ti.Blink_add *= -1;
  }
}
