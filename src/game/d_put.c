#include "re2.h"
#include "camera.h"
#include "d_put.h"
#include "debug_print.h"
#include "gc_misc.h"
#include "gx_func.h"
#include "gx_types.h"
#include "gxt.h"
#include "heap.h"
#include "hsd_func.h"
#include "main.h"
#include "msl_func.h"
#include "os_func.h"
#include "pad.h"
#include "prim.h"
#include "shi_han.h"
#include "sys.h"
#include "system.h"
#include "tera.h"
#include "trig.h"

/* GX drawing helpers: TEV/blend presets, vertex formats and texture setup. */

static inline void GXPosition3s16(s16 x, s16 y, s16 z) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
  GXWGFifo.s16 = z;
}

static inline void GXPosition2s16(s16 x, s16 y) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
}

static inline void GXColor1u32(u32 c) {
  GXWGFifo.u32 = c;
}

static inline void GXTexCoord2u8(u8 s, u8 t) {
  GXWGFifo.u8 = s;
  GXWGFifo.u8 = t;
}

u32 D_put_text_attr_def[5] = {
  0x00001000, 0x10100010, 0xFFFFFFFF, 0x00008000, 0x80800080,
};
u32 D_put_font_code_tbl[48] = {
  0x00000D01, 0x04020003, 0x02040005, 0x00060A07, 0x0B080B09, 0x000A000B, 0x0A0C000D, 0x0A0E000F,
  0x00100511, 0x00120013, 0x00140015, 0x00160017, 0x00180019, 0x0A1A0A1B, 0x091C001D, 0x091E001F,
  0x00200021, 0x00220023, 0x00240025, 0x00260027, 0x00280D29, 0x012A002B, 0x002C002D, 0x002E002F,
  0x00300031, 0x00320033, 0x00340035, 0x00360037, 0x00380039, 0x003A073B, 0x003C073D, 0x003E003F,
  0x0B400241, 0x02420243, 0x02440245, 0x07460247, 0x02480C49, 0x064A024B, 0x0C4C034D, 0x024E024F,
  0x02500251, 0x08520253, 0x02540255, 0x02560357, 0x02580259, 0x025A045B, 0x0C5C045D, 0x005E0C5F,
};
VTX_DESC D_put_prim_vtx_desc[] = {
  {9, 1, 1, 4, 0, 0, 0},
  {11, 1, 1, 5, 0, 0, 0},
  {13, 1, 1, 4, 0, 0, 0},
  {0xff, 2, 0, 4, 0, 0, 0},
};
VTX_DESC D_put_spr_vtx_desc[] = {
  {9, 1, 0, 3, 5, 0, 0},
  {11, 1, 1, 5, 0, 0, 0},
  {13, 1, 1, 4, 0, 0, 0},
  {0xff, 2, 0, 4, 0, 0, 0},
};
VTX_DESC D_put_text_vtx_desc[] = {
  {9, 1, 0, 1, 0, 0, 0},
  {11, 1, 1, 5, 0, 0, 0},
  {13, 1, 1, 0, 7, 0, 0},
  {0xff, 2, 0, 4, 0, 0, 0},
};

/* Texture with frames and palettes; images then palettes follow the header. */
typedef struct D_TEX {
  u32 Num;       /* 0x00 frames */
  u32 Fmt;       /* 0x04 */
  long Tlut_fmt; /* 0x08 */
  u32 W;         /* 0x0C */
  u32 H;         /* 0x10 */
  u16 Npal;      /* 0x14 */
  u16 pad16;     /* 0x16 */
  void *Img[1];  /* 0x18 */
} D_TEX;

typedef struct D_TEX_LIST {
  u32 Num;
  D_TEX *Tex[1];
} D_TEX_LIST;

typedef struct D_HEAP_BUF {
  u16 Num;   /* 0x00 */
  u16 Cnt;   /* 0x02 */
  void *Buf; /* 0x04 */
  void *Idx; /* 0x08 */
} D_HEAP_BUF;

typedef struct D_PUT_COL {
  struct D_TEX_LIST *Tex[2];  /* 0x00 */
  struct {
    u8 a, b, c, d;
  } Cell[2];           /* 0x08 */
  struct D_UV *Kern[2];  /* 0x10 */
} D_PUT_COL;

/* Bump allocator over one block taken from the game heap. */
typedef struct D_PUT_HEAP {
  uchar *Base; /* 0x00 */
  uchar *Cur;  /* 0x04 */
  long Size;   /* 0x08 */
  long Cnt;    /* 0x0C */
} D_PUT_HEAP;

typedef struct D_PUT_NODE {
  long Id;                  /* 0x00 */
  struct D_PUT_NODE *Next;  /* 0x04 */
  long unk8;                /* 0x08 */
  SHI_CAMERA *Obj;           /* 0x0C */
  struct D_PRIM *Head;      /* 0x10 */
  struct D_PRIM *Tail;      /* 0x14 */
} D_PUT_NODE;

/* Primitive queued for drawing; the type selects the rest of the layout. */
typedef struct D_PRIM {
  struct D_PRIM *Next; /* 0x00 */
  u16 Flag;            /* 0x04 */
  u8 Type;             /* 0x06 */
  u8 Mode;             /* 0x07 */
} D_PRIM;

typedef struct D_PRIM1 {
  D_PRIM H;      /* 0x00 */
  f32 Pos[3];    /* 0x08 */
  f32 Pos2[3];   /* 0x14 */
  long Rgba0;    /* 0x20 */
  long Rgba1;    /* 0x24 */
} D_PRIM1;

typedef struct D_PRIM6 {
  D_PRIM H;      /* 0x00 */
  f32 Pos[3];    /* 0x08 */
  long Rgba;     /* 0x14 */
  f32 R;         /* 0x18 */
  u8 Num;        /* 0x1C */
  u8 unk1D;      /* 0x1D */
  u16 unk1E;     /* 0x1E */
} D_PRIM6;

/* Sprite primitive (0x30 bytes). */
typedef struct D_SPR {
  D_PRIM H;       /* 0x00 */
  u32 Rgba;       /* 0x08 */
  short X;        /* 0x0C */
  short Y;        /* 0x0E */
  short Z;        /* 0x10 */
  u16 Tex;        /* 0x12 */
  union {
    u8 b[4];
    u16 s;
    long l;
  } Attr;         /* 0x14 */
  void *Uv;       /* 0x18 */
  short Wid;      /* 0x1C */
  short Hgt;      /* 0x1E */
  f32 Scale;      /* 0x20 */
  f32 Rot_x;      /* 0x24 */
  f32 Rot_y;      /* 0x28 */
  f32 Rot_z;      /* 0x2C */
} D_SPR;

typedef struct D_PUT_SPR_NODE {
  long Id;                   /* 0x00 */
  struct D_PUT_SPR_NODE *Next;  /* 0x04 */
  long unk8;                 /* 0x08 */
  SHI_CAMERA *Obj;            /* 0x0C */
  short Efb_layer;           /* 0x10 */
  short pad12;               /* 0x12 */
  D_SPR *Head[16];           /* 0x14 */
  D_SPR *Tail[16];           /* 0x54 */
  long Text_id[16];          /* 0x94 */
} D_PUT_SPR_NODE;

typedef struct D_PUT_ATTR {
  u8 X0;       /* 0x00 */
  u8 Y0;       /* 0x01 */
  s8 X1;       /* 0x02 */
  s8 Y1;       /* 0x03 */
  s8 X2;       /* 0x04 */
  s8 Y2;       /* 0x05 */
  s8 X3;       /* 0x06 */
  s8 Y3;       /* 0x07 */
  u32 Rgba;    /* 0x08 */
  u8 Uv[4][2]; /* 0x0C */
} D_PUT_ATTR;

/* Command buffer (0x44 bytes). */
typedef struct D_PUT_TEXT_NODE {
  long Id;                   /* 0x00 */
  struct D_PUT_TEXT_NODE *Next;  /* 0x04 */
  u8 *Buf;                   /* 0x08 */
  ulong Size;                /* 0x0C */
  u8 *pTop;                  /* 0x10 */
  u8 *pCur;                  /* 0x14 */
  VTX_DESC *Desc;            /* 0x18 */
  D_PUT_ATTR *Attr;          /* 0x1C */
  ulong Flag;                /* 0x20 */
  u16 W;                     /* 0x24 */
  u16 H;                     /* 0x26 */
  s8 Cw;                     /* 0x28 */
  s8 Ch;                     /* 0x29 */
  s8 Cz;                     /* 0x2A */
  u8 Font;                   /* 0x2B */
  u8 pad2C;                  /* 0x2C */
  u8 No;                     /* 0x2D */
  u8 Frame;                  /* 0x2E */
  u8 Pal;                    /* 0x2F */
  f32 X;                     /* 0x30 */
  f32 Y;                     /* 0x34 */
  f32 Home_x;                /* 0x38 */
  f32 Home_y;                /* 0x3C */
  u8 *pSave;                 /* 0x40 */
} D_PUT_TEXT_NODE;

typedef struct D_PUT_LIST3 {
  long Num;          /* 0x00 */
  D_PUT_TEXT_NODE *Top;  /* 0x04 */
} D_PUT_LIST3;

typedef struct D_PUT_LIST2 {
  long Num;          /* 0x00 */
  D_PUT_SPR_NODE *Top;  /* 0x04 */
} D_PUT_LIST2;

typedef struct D_UV {
  f32 u, v;
} D_UV;

typedef struct D_QUAD {
  u32 w[5];
} D_QUAD;

typedef struct D_RECT {
  u16 X0, Y0, X1, Y1;
} D_RECT;

/* Task work of the node tasks (D_put_prim_task). */
typedef struct D_PUT_TASK {
  long Routine;     /* 0x00 */
  long unk4;        /* 0x04 */
  uchar pad8[8];    /* 0x08 */
  long Cam_no;      /* 0x10 */
  uchar pad14[0x14];
  D_PUT_NODE Node;  /* 0x28 */
} D_PUT_TASK;

typedef struct OSFontHeader {
  u16 fontType;
  u16 firstChar;
  u16 lastChar;
  u16 invalChar;
  u16 ascent;
  u16 descent;
  u16 width;        /* 0x0C */
  u16 leading;      /* 0x0E */
  u16 cellWidth;    /* 0x10 */
  u16 cellHeight;   /* 0x12 */
  u32 sheetSize;    /* 0x14 */
  u16 sheetFormat;  /* 0x18 */
  u16 sheetColumn;  /* 0x1A */
  u16 sheetRow;     /* 0x1C */
  u16 sheetWidth;   /* 0x1E */
  u16 sheetHeight;  /* 0x20 */
  u16 widthTable;   /* 0x22 */
  u32 sheetImage;   /* 0x24 */
  u32 sheetFullSize; /* 0x28 */
  u8 c0;            /* 0x2C */
  u8 c1;            /* 0x2D */
  u8 c2;            /* 0x2E */
  u8 c3;            /* 0x2F */
} OSFontHeader;

/* D_PUT_FONT.Flag. The low 4 bits are the load mode. */
#define FONTF_INIT 0x10
#define FONTF_LOAD 0x20
#define FONTF_KEEP 0x100

/* System font state. */
typedef struct D_PUT_FONT {
  u32 Flag;         /* 0x00 */
  OSFontHeader *Font; /* 0x04 */
  void *Tex;        /* 0x08 */
  ulong Tex_size;   /* 0x0C */
  long Sheet_size;  /* 0x10 */
  void *pSheet;     /* 0x14 */
} D_PUT_FONT;

/* Task work of the sprite tasks (D_put_spr_task). */
typedef struct D_PUT_TASK2 {
  long Routine;      /* 0x00 */
  long unk4;         /* 0x04 */
  uchar pad8[8];     /* 0x08 */
  long Cam_no;       /* 0x10 */
  uchar pad14[0x14];
  D_PUT_SPR_NODE Node;  /* 0x28 */
} D_PUT_TASK2;

/* Text attributes passed to the text functions. */
typedef struct D_PUT_TATTR {
  long Flag;  /* 0x00 */
  short W;    /* 0x04 */
  short pad6; /* 0x06 */
  s8 Cw;      /* 0x08 */
  s8 Ch;      /* 0x09 */
  u8 Cz;      /* 0x0A */
  u8 Font;    /* 0x0B */
} D_PUT_TATTR;

typedef struct D_PUT_LIST {
  long Num;          /* 0x00 */
  D_PUT_NODE *Top;   /* 0x04 */
} D_PUT_LIST;

void D_put_cam_init(void);
void *D_put_heap_init(long size);
void D_put_prim_init(void);
void D_put_spr_init(void);
void D_put_text_init(void);
void D_put_sysfont_init(D_PUT_FONT *p);
void D_put_spr_task_set(long id, long b);
void D_put_prim_task_set(long id, long obj, long c);
D_PUT_TEXT_NODE *D_put_text_new(ulong size);
void D_put_text_layer_set(long id, long n, D_PUT_TEXT_NODE *p);
void D_put_sysfont_load(long mode);
void D_put_heap_reset(void);
void D_put_prim_reset(void);
void D_put_spr_reset(void);
void D_put_text_reset(void);
void D_put_heap_exit(void);
void D_put_text_exit(void);
long D_put_sysfont_free(void);

void PSMTXConcat();
void Mtx_trans_set(f32 x, f32 y, f32 z, Mtx m);
f32 (*Camera_view_mtx_get(SHI_CAMERA *obj))[4];
D_PRIM *D_put_prim_new(uchar type);
D_PRIM1 *D_put_prim_line(long id, f32 *a, f32 *b, long c, long d, u8 e, u16 flag);
D_PRIM6 *D_put_prim_circle(long id, f32 *pos, long c, f32 f, u8 a, u8 b, u16 flag);
typedef struct D_PRIM3 D_PRIM3;
void D_put_quad_draw(D_PRIM3 *p, Mtx mtx, u8 prev);
typedef struct D_PRIM4 D_PRIM4;
void D_put_strip_draw(D_PRIM4 *p, Mtx mtx, u8 prev);
void D_put_fan_draw(D_PRIM4 *p, Mtx mtx, u8 prev);
typedef struct D_PRIM7 D_PRIM7;
void D_put_disc_draw(D_PRIM7 *p, Mtx mtx, u8 prev);
void D_put_prim_draw(D_PUT_NODE *node);
long D_put_prim_task(D_PUT_TASK *t, ulong mode);
void D_put_spr_uv_set(D_UV *uv);
short D_put_clip_ck(short *a, short *b, short *c, short *d, long w, long h);
void D_put_spr_draw(D_SPR *s, SHI_CAMERA *obj);
void D_put_text_end(void);
u8 *D_put_text_cmd(D_PUT_TEXT_NODE *c, u8 *cmd, u8 a, SHI_CAMERA *obj);
void D_put_text_draw(D_PUT_TEXT_NODE *c, u8 *str, SHI_CAMERA *obj);
f32 D_put_text_center(char *str, D_PUT_TATTR *src, f32 *out);
void D_put_layer_draw(D_PUT_SPR_NODE *n);
long D_put_spr_task(D_PUT_TASK2 *t, ulong mode);
void D_put_cam_flg_set(SHI_CAMERA *p, long v);
void D_put_cam_flg_on(SHI_CAMERA *p, long v);
void D_put_cam_flg_and(SHI_CAMERA *p, long v);
void D_put_cam_ofs_set(SHI_CAMERA *p, short x, short y);
void D_put_cam_view_set(SHI_CAMERA *v, short x0, short x1, short y0, short y1);
void D_put_viewport_set(short x0, short x1, short y0, short y1);
void D_put_scissor_set(short x0, short w, short y0, short h);
void func_163C54(void);
void D_put_sysfont_draw(D_PUT_TEXT_NODE *c, u8 *str, SHI_CAMERA *obj);
f32 D_put_sysfont_center(char *str, D_PUT_TATTR *src, f32 *out);

void D_put_tex_tbl_init(D_HEAP_BUF *p, u16 n);
void D_put_tex_tbl_exit(D_HEAP_BUF *p);
void D_put_font_init(D_PUT_COL *p);

#pragma cplusplus on
extern "C" {
ulong D_put_flg;
D_SPR *pD_put_spr;
D_PUT_TEXT_NODE *pD_put_text;
D_HEAP_BUF D_put_tex_tbl;
D_PUT_COL D_put_font;
D_PUT_FONT D_put_sysfont;
void *pEfb_buf;
void *pEfb_buf2;
void *pEfb_ext_buf;
void *pEfb_ext_buf2;
ulong Efb_buf_size;
ulong D_d_put_448EC;
SHI_CAMERA *D_put_cam_tbl[2][4];
D_PUT_HEAP D_put_heap;
D_PUT_LIST D_put_prim_list;
D_PUT_LIST2 D_put_spr_list;
D_PUT_LIST3 D_put_text_list;
u32 D_put_scissor_x;
u32 D_put_scissor_y;
u32 D_put_scissor_w;
u32 D_put_scissor_h;
ulong D_put_sysfont_no[2];
}
#pragma cplusplus off

void D_put_init(u16 n, long mode) {
  long *p;

  D_put_flg = 0;
  D_put_cam_init();
  D_put_heap_init(0x20000);
  D_put_tex_tbl_init(&D_put_tex_tbl, n);
  D_put_font_init(&D_put_font);
  D_put_prim_init();
  D_put_spr_init();
  D_put_text_init();
  D_put_sysfont_init(&D_put_sysfont);
  D_put_spr_task_set(0x14, 0);
  D_put_spr_task_set(0x15, 0);
  D_put_spr_task_set(0x1d, 0);
  D_put_prim_task_set(0x19, 0, 0);
  D_put_text_layer_set(2, 0xc, D_put_text_new(0x1000));
  DEBUG_PRINT("draw mode %d\n", mode & 0xf);
  p = Sys_task_add(0x16, Efb_copy_task, 0x38);
  if (p != 0) {
    *p = 0;
  }
  if (mode & 0x30) {
    if (mode & 0x10) {
      D_put_sysfont_load(0);
    } else {
      D_put_sysfont_load(1);
    }
  }
}

void D_put_reset(void) {
  D_put_heap_reset();
  D_put_prim_reset();
  D_put_spr_reset();
  D_put_text_reset();
  D_put_flg &= ~(DPUT_BLEND_SET | DPUT_TEV_SET);
}

void D_put_exit(void) {
  D_put_flg = 0;
  D_put_heap_exit();
  D_put_tex_tbl_exit(&D_put_tex_tbl);
  pD_put_spr = 0;
  D_put_text_exit();
  D_put_efb_ctr(0x16);
  D_put_flg &= ~DPUT_EFB_ALL;
  D_put_sysfont_free();
}

ulong D_put_flg_on(ulong mask) {
  D_put_flg |= mask;
  return D_put_flg;
}

ulong D_put_flg_and(ulong mask) {
  D_put_flg &= mask;
  return D_put_flg;
}

#ifndef DOL
ulong D_put_flg_ck(ulong mask) {
  return D_put_flg & mask;
}
#endif

void D_put_vtx_desc_set(long fmt, VTX_DESC *desc) {
  VTX_DESC *p;

  if (desc != 0) {
    GXSetCullMode(0);
    GXClearVtxDesc();
    for (p = desc; p->attr != 0xff; p++) {
      GXSetVtxDesc(p->attr, p->type);
      GXSetVtxAttrFmt(fmt, p->attr, p->cnt, p->comp, p->frac);
      if (p->type != 1) {
        GXSetArray(p->attr, p->array, p->stride);
      }
    }
  }
}

void D_put_tev_set(long stage, ulong mode) {
  static ulong Tev_mode = 0xff;

  if ((D_put_flg & DPUT_TEV_SET) && (mode & 0x10000) && Tev_mode == (mode & 0xf)) {
    return;
  }
  D_put_flg |= DPUT_TEV_SET;
  Tev_mode = mode & 0xf;
  switch (Tev_mode) {
  default:
    GXSetTevColorIn(stage, 0xf, 8, 0xa, 0xf);
    GXSetTevColorOp(stage, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(stage, 7, 4, 5, 7);
    GXSetTevAlphaOp(stage, 0, 0, 0, 1, 0);
    break;
  case 1:
    GXSetTevColorIn(stage, 0xf, 8, 0xa, 0xf);
    GXSetTevColorOp(stage, 1, 0, 0, 0, 0);
    GXSetTevAlphaIn(stage, 7, 4, 5, 7);
    GXSetTevAlphaOp(stage, 0, 0, 0, 1, 0);
    break;
  case 4:
    GXSetTevColorIn(stage, 8, 0xf, 0xf, 0xa);
    GXSetTevColorOp(stage, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(stage, 7, 4, 5, 7);
    GXSetTevAlphaOp(stage, 0, 0, 0, 1, 0);
    break;
  case 5:
    GXSetTevColorIn(stage, 0xa, 0xf, 0xf, 8);
    GXSetTevColorOp(stage, 1, 0, 0, 1, 0);
    GXSetTevAlphaIn(stage, 7, 4, 5, 7);
    GXSetTevAlphaOp(stage, 0, 0, 0, 1, 0);
    break;
  case 8:
    GXSetTevColorIn(stage, 0xf, 0xd, 8, 0xf);
    GXSetTevColorOp(stage, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(stage, 7, 4, 5, 7);
    GXSetTevAlphaOp(stage, 0, 0, 0, 1, 0);
    break;
  case 12: {
    GXColor c = {0, 0, 0, 0};

    GXSetTevColor(1, c);
    GXSetTevColorIn(stage, 0xf, 0xf, 0xf, 0);
    GXSetTevColorOp(stage, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(stage, 0, 1, 6, 7);
    GXSetTevAlphaOp(stage, 0xe, 0, 0, 1, 0);
    break;
  }
  case 13: {
    GXColor c = {0xff, 0xff, 0xff, 0xff};

    GXSetTevColor(2, c);
    GXSetTevColorIn(stage, 0xf, 4, 0, 0xf);
    GXSetTevColorOp(stage, 0, 0, 0, 1, 0);
    GXSetTevAlphaIn(stage, 7, 7, 7, 0);
    GXSetTevAlphaOp(stage, 0, 0, 0, 1, 0);
    break;
  }
  case 14:
    GXSetTevOp(stage, 3);
    break;
  case 15:
    GXSetTevOp(stage, 4);
    break;
  }
}

void D_put_blend_set(uchar mode, long check) {
  static ulong Blend_mode = 0x100;

  if ((D_put_flg & DPUT_BLEND_SET) && check != 0 && Blend_mode == mode) {
    return;
  }
  D_put_flg |= DPUT_BLEND_SET;
  Blend_mode = mode;
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  switch (mode >> 5) {
  default:
    GXSetBlendMode(0, 1, 1, 0xf);
    break;
  case 1:
    GXSetBlendMode(1, 4, 5, 0xf);
    break;
  case 2:
    GXSetBlendMode(1, 4, 1, 0xf);
    break;
  case 3:
    GXSetBlendMode(1, 4, 3, 0xf);
    break;
  case 4:
    GXSetBlendMode(2, 1, 1, 0xb);
    break;
  case 5:
    GXSetBlendMode(3, 1, 1, 0xf);
    break;
  }
  if (mode & 2) {
    if (mode & 1) {
      GXSetZMode(1, 7, 0);
    } else {
      GXSetZMode(1, 3, 0);
    }
  } else {
    if (mode & 1) {
      GXSetZMode(1, 7, 1);
    } else {
      GXSetZMode(1, 3, 1);
    }
  }
  if ((mode & 0x10) || (!(mode & 2) && ((mode & 0x20) || (mode & 0x40) || (mode & 0x60)))) {
    GXSetZCompLoc(0);
    GXSetAlphaCompare(4, 0, 0, 4, 0);
  } else {
    GXSetZCompLoc(1);
    GXSetAlphaCompare(7, 0, 0, 7, 0);
  }
  GXSetNumChans(1);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat = {0xff, 0xff, 0xff, 0xff};

    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
    if (mode & 4) {
      GXSetChanCtrl(4, 0, 0, 1, 0, 2, 2);
    } else if (mode & 8) {
      GXSetChanCtrl(4, 1, 0, 0, 1, 2, 2);
    } else {
      GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
    }
  }
}

void D_put_project(f32 x, f32 y, f32 z, Mtx mtx, f32 *sx, f32 *sy, f32 *sz) {
  f32 pm[16];
  f32 vp[16];

  GXGetProjectionv(pm);
  GXGetViewportv(vp);
  GXProject(x, y, z, mtx, pm, vp, sx, sy, sz);
}

#ifndef DOL
void D_put_project_vec(f32 x, f32 y, f32 z, Mtx mtx, f32 *out) {
  f32 pm[16];
  f32 vp[16];

  GXGetProjectionv(pm);
  GXGetViewportv(vp);
  GXProject(x, y, z, mtx, pm, vp, &out[0], &out[1], &out[2]);
}
#endif

void D_put_gx_init(void) {
  GXColor amb = {0x80, 0x80, 0x80, 0x40};
  GXColor mat = {0xff, 0xff, 0xff, 0xff};

  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  GXSetBlendMode(1, 4, 5, 0xf);
  GXSetChanAmbColor(4, amb);
  GXSetChanMatColor(4, mat);
  GXSetZCompLoc(1);
  GXSetTevOp(0, 0);
}

#ifndef DOL
void D_put_grid(Mtx mtx) {
  static VTX_DESC Desc[] = {
    {9, 1, 1, 3, 0, 0, 0},
    {11, 1, 1, 5, 0, 0, 0},
    {0xff, 2, 0, 4, 0, 0, 0},
  };
  static u32 Col[4] = {0xff0000ff, 0x00ff00ff, 0x0000ffff, 0xffffffff};
  long i;
  long j;

  GXSetCullMode(0);
  D_put_vtx_desc_set(0, Desc);
  D_put_blend_set(4, 0);
  GXSetNumTexGens(0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0xff, 0xff, 4);
  D_put_tev_set(0, 0xf);
  GXSetCurrentMtx(0);
  GXLoadPosMtxImm(mtx, 0);
  GXSetLineWidth(0x12, 0);
  for (i = -80; i < 80; i++) {
    GXBegin(0xb0, 0, 0x10);
    for (j = 0; j < 16; j++) {
      GXPosition3s16(-i * 300, 0, j * 2000);
      GXColor1u32(Col[j & 3]);
    }
  }
  for (j = 0; j < 16; j++) {
    GXBegin(0xb0, 0, 0xa0);
    for (i = -80; i < 80; i++) {
      GXPosition3s16(-i * 300, 0, j * 2000);
      GXColor1u32(Col[j & 3]);
    }
  }
  for (i = -80; i < 80; i++) {
    GXBegin(0xb0, 0, 0x10);
    for (j = 0; j < 16; j++) {
      GXPosition3s16(-i * 300, 0, -j * 2000);
      GXColor1u32(Col[j & 3]);
    }
  }
  for (j = 1; j < 16; j++) {
    GXBegin(0xb0, 0, 0xa0);
    for (i = -80; i < 80; i++) {
      GXPosition3s16(-i * 300, 0, -j * 2000);
      GXColor1u32(Col[j & 3]);
    }
  }
  D_put_flg &= ~(DPUT_BLEND_SET | DPUT_TEV_SET);
}

void D_put_tex_disp(GXT_TEX *p, Mtx mtx, u16 n, long full) {
  static VTX_DESC Desc[] = {
    {9, 1, 0, 3, 0, 0, 0},
    {13, 1, 1, 0, 7, 0, 0},
    {0xff, 2, 0, 4, 0, 0, 0},
  };

  if (p != 0) {
    GXColor mat = {0xff, 0xff, 0xff, 0xff};
    GXColor amb = {0xff, 0xff, 0xff, 0xff};
    GXColor blk = {0, 0, 0, 0xff};

    GXSetCullMode(0);
    D_put_vtx_desc_set(0, Desc);
    D_put_blend_set(0, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
    GXInitTexObjLOD(p->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    Gxt_tex_set(p, n, 0);
    GXInvalidateTexAll();
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 4);
    D_put_tev_set(0, 0xe);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(mtx, 0);
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
    GXBegin(0x80, 0, 4);
    if (!(Pad_status_all.Button & PAD_TRIGGER_R) && full != 0) {
      GXPosition2s16(0xa0, 0x78);
      GXTexCoord2u8(0, 0);
      GXPosition2s16(0x1e0, 0x78);
      GXTexCoord2u8(0x80, 0);
      GXPosition2s16(0x1e0, 0x168);
      GXTexCoord2u8(0x80, 0x80);
      GXPosition2s16(0xa0, 0x168);
      GXTexCoord2u8(0, 0x80);
    } else {
      GXPosition2s16(8, 0);
      GXTexCoord2u8(0, 0);
      GXPosition2s16(0x288, 0);
      GXTexCoord2u8(0x80, 0);
      GXPosition2s16(0x288, 0x1e0);
      GXTexCoord2u8(0x80, 0x80);
      GXPosition2s16(8, 0x1e0);
      GXTexCoord2u8(0, 0x80);
    }
    GXSetChanMatColor(4, blk);
    D_put_tev_set(0, 0xf);
    if (full == 0) {
      GXBegin(0x80, 0, 4);
      GXPosition2s16(0, 0xf0);
      GXTexCoord2u8(0, 0);
      GXPosition2s16(0x280, 0xf0);
      GXTexCoord2u8(0x80, 0);
      GXPosition2s16(0x280, 0x1e0);
      GXTexCoord2u8(0x80, 0x80);
      GXPosition2s16(0, 0x1e0);
      GXTexCoord2u8(0, 0x80);
    }
    D_put_flg &= ~(DPUT_BLEND_SET | DPUT_TEV_SET);
  }
}
#endif

void D_put_tex_tbl_init(D_HEAP_BUF *p, u16 n) {
  p->Num = n;
  p->Cnt = 0;
  p->Buf = Sys_heap_alloc(&Sys_heap, n * 4);
  p->Idx = Sys_heap_alloc(&Sys_heap, n * 2);
}

void D_put_tex_tbl_exit(D_HEAP_BUF *p) {
  D_HEAP_BUF *w = p;

  Sys_heap_free(&Sys_heap, w->Buf);
  Sys_heap_free(&Sys_heap, w->Idx);
  w->Num = 0;
  w->Cnt = 0;
  w->Buf = 0;
  w->Idx = 0;
}

void D_put_font_init(D_PUT_COL *p) {
  long i;

  for (i = 0; i < 2; i++) {
    p->Tex[i] = 0;
    p->Cell[i].a = p->Cell[i].b = 0x80;
    p->Kern[i] = 0;
  }
}

static short D_put_tex_size_tbl[8] = {8, 16, 32, 64, 128, 256, 512, 1024};
static char D_put_file_name[] = "d_put.c";
static char D_put_assert_str[] = "0";

/* Loads a texture (list entry no, frame, palette) and sets up the first TEV stage. */
void D_put_tex_set(void *list, ulong mode, ulong no, ulong frame, ulong pal) {
  GXTexObj obj;
  GXTlutObj tlut;
  D_TEX *tex;
  long i;
  void **pals;
  long ntlut;
  long wrap_s;
  long wrap_t;

  if (D_put_flg & DPUT_SWAP) {
    GXSetTevSwapModeTable(0, 0, 1, 2, 3);
    GXSetTevSwapMode(0, 0, 0);
    D_put_flg &= ~DPUT_SWAP;
  }
  if (D_put_flg & DPUT_INDIRECT) {
    GXSetTevDirect(0);
    D_put_flg &= ~DPUT_INDIRECT;
  }
  if (list != 0) {
    if (((D_TEX_LIST *)list)->Num <= no) {
      no = 0;
    }
    tex = ((D_TEX_LIST *)list)->Tex[no];
    if (tex->Num <= frame) {
      frame %= tex->Num;
    }
    if (tex->Npal != 0) {
      if (tex->Npal <= pal) {
        pal %= tex->Npal;
      }
    } else if (mode & 0x20) {
      pal = 0;
    }
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 0, 4, 0x3c, 0, 0x7d);
    wrap_s = wrap_t = 0;
    if (!(mode & 0x10)) {
      for (i = 0; i < 8; i++) {
        if (tex->W == D_put_tex_size_tbl[i]) {
          wrap_s = 1;
          break;
        }
      }
      for (i = 0; i < 8; i++) {
        if (tex->H == D_put_tex_size_tbl[i]) {
          wrap_t = 1;
          break;
        }
      }
    }
    switch ((long)tex->Fmt) {
    case 8:
    case 9:
      pals = &tex->Img[tex->Num];
      ntlut = tex->Fmt == 8 ? 0x10 : 0x100;
      if (mode & 0x20) {
        GXInitTlutObj(&tlut, pals[pal + frame * (tex->Npal + 1)], tex->Tlut_fmt, ntlut);
      } else {
        GXInitTlutObj(&tlut, pals[pal], tex->Tlut_fmt, ntlut);
      }
      GXLoadTlut(&tlut, 0);
      GXInitTexObjCI(&obj, tex->Img[frame], tex->W, tex->H, tex->Fmt, wrap_s, wrap_t, 0, 0);
      break;
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 14:
      GXInitTexObj(&obj, tex->Img[frame], tex->W, tex->H, tex->Fmt, wrap_s, wrap_t, 0);
      break;
    default:
      __assert(D_put_file_name, 957, D_put_assert_str);
      break;
    }
    if (mode & 0x40) {
      GXInitTexObjLOD(&obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    } else {
      GXInitTexObjLOD(&obj, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    }
    GXLoadTexObj(&obj, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 4);
    D_put_tev_set(0, mode | 0x10000);
  } else if ((mode & 0xf0) && (D_put_flg & DPUT_EFB_READY)) {
    switch (mode & 0xf0) {
    case 0x10:
      GXSetTexCoordGen2(0, 0, 4, 0x3c, 0, 0x7d);
      GXSetNumTexGens(1);
      GXInvalidateTexAll();
      GXSetNumTevStages(1);
      GXSetTevOrder(0, 0, 0, 4);
      D_put_tev_set(0, mode | 0x10000);
      GXInitTexObj(&obj, D_put_efb_ctr(0xb), 0x280, 0x1e0, 4, 0, 0, 0);
      GXInitTexObjLOD(&obj, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
      GXLoadTexObj(&obj, 0);
      break;
    case 0x20:
      break;
    case 0x30:
      break;
    case 0x40:
      break;
    }
  } else {
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xff, 0xff, 4);
    D_put_tev_set(0, 0x1000f);
  }
}

void *D_put_efb_ctr(long mode) {
  void *p = 0;

  switch (mode) {
  case 0:
  case 4:
    Efb_buf_size = GXGetTexBufferSize(0x280, 0x1e0, 4, 0, 0);
    if (D_put_flg & DPUT_EFB_EXT) {
      if (pEfb_ext_buf == 0) {
        pEfb_ext_buf = (void *)(((u32)&Free_work_buf[0xf0594] + 0x1f) & ~0x1f);
      }
    } else if (pEfb_buf == 0) {
      pEfb_buf = Sys_heap_alloc_end(&Sys_heap, Efb_buf_size);
    }
    DEBUG_PRINT("external buffer %x\n", D_put_flg & DPUT_EFB_EXT);
    break;
  case 6:
  case 7:
    GXSetTexCopySrc(0, 0, 0x280, 0x1e0);
    GXSetTexCopyDst(0x280, 0x1e0, 4, 0);
    if (D_put_flg & DPUT_EFB_EXT) {
      if (pEfb_ext_buf != 0) {
        GXCopyTex(pEfb_ext_buf, 0);
        D_put_flg |= DPUT_EFB_COPIED;
      }
      p = pEfb_ext_buf;
    } else {
      if (pEfb_buf != 0) {
        GXCopyTex(pEfb_buf, 0);
        D_put_flg |= DPUT_EFB_COPIED;
      }
      p = pEfb_buf;
    }
    break;
  case 8:
    if (D_put_flg & DPUT_EFB_EXT) {
      p = pEfb_ext_buf2;
    } else {
      p = pEfb_buf2;
    }
    break;
  case 9:
    GXPixModeSync();
    break;
  case 10:
  case 11:
    if (D_put_flg & DPUT_EFB_EXT) {
      p = pEfb_ext_buf;
    } else {
      p = pEfb_buf;
    }
    break;
  case 12:
    if (D_put_flg & DPUT_EFB_EXT) {
      p = pEfb_ext_buf2;
    } else {
      p = pEfb_buf2;
    }
    break;
  case 18:
  case 19:
    if (D_put_flg & DPUT_EFB_EXT) {
      p = pEfb_ext_buf;
    } else {
      p = pEfb_buf;
    }
    if (p != 0) {
      memset(p, 0, Efb_buf_size);
      DCStoreRange(p, Efb_buf_size);
      D_put_flg &= ~DPUT_EFB_COPIED;
    }
    break;
  case 20:
    if (D_put_flg & DPUT_EFB_EXT) {
      p = pEfb_ext_buf2;
    } else {
      p = pEfb_buf2;
    }
    DEBUG_PRINT("buffer %x\n", (ulong)p);
    break;
  case 22:
  case 23:
    pEfb_ext_buf = 0;
    pEfb_ext_buf2 = 0;
    if (pEfb_buf != 0) {
      Sys_heap_free(&Sys_heap, pEfb_buf);
      pEfb_buf = 0;
    }
    if (pEfb_buf2 != 0) {
      pEfb_buf2 = 0;
    }
    break;
  }
  return p;
}

void D_put_cam_init(void) {
  long i;

  for (i = 0; i < 4; i++) {
    D_put_cam_tbl[0][i] = 0;
    D_put_cam_tbl[1][i] = 0;
  }
}

void D_put_cam2d_set(SHI_CAMERA *p, long i) {
  if (i >= 4) {
    i = 0;
  }
  D_put_cam_tbl[0][i] = p;
}

#ifdef DOL
static inline
#endif
SHI_CAMERA *D_put_cam2d_get(long i) {
  if (i >= 4) {
    i = 0;
  }
  return D_put_cam_tbl[0][i];
}

#ifndef DOL
void D_put_cam3d_set(SHI_CAMERA *p, long i) {
  if (i >= 4) {
    i = 0;
  }
  D_put_cam_tbl[1][i] = p;
}
#endif

SHI_CAMERA *D_put_cam3d_get(long i) {
  if (i >= 4) {
    i = 0;
  }
  return D_put_cam_tbl[1][i];
}

#ifndef DOL
void D_put_cam_ofs_all(short x, short y) {
  long i;
  SHI_CAMERA *p;
  SHI_CAMERA *q;

  for (i = 0; i < 4; i++) {
    p = D_put_cam2d_get(i);
    if (p != 0) {
      p->Ofs_x = x;
      p->Ofs_y = y;
    }
    q = D_put_cam3d_get(i);
    if (q != 0) {
      q->Ofs_x = x;
      q->Ofs_y = y;
    }
  }
}
#endif

void *D_put_heap_init(long size) {
  D_put_heap.Base = D_put_heap.Cur = Sys_heap_alloc(&Sys_heap, size);
  D_put_heap.Size = 0;
  D_put_heap.Cnt = 0;
  return D_put_heap.Base;
}

void D_put_heap_reset(void) {
  D_put_heap.Cur = D_put_heap.Base;
  D_put_heap.Size = 0;
  D_put_heap.Cnt = 0;
}

void D_put_heap_exit(void) {
  if (D_put_heap.Base != 0) {
    Sys_heap_free(&Sys_heap, D_put_heap.Base);
  }
  D_put_heap.Base = D_put_heap.Cur = 0;
  D_put_heap.Size = 0;
  D_put_heap.Cnt = 0;
}

void D_put_prim_init(void) {
  D_put_prim_list.Num = 0;
  D_put_prim_list.Top = 0;
}

static inline D_PUT_NODE *Node_find(long id) {
  D_PUT_NODE *p;

  for (p = D_put_prim_list.Top; p != 0; p = p->Next) {
    if (p->Id == id) {
      return p;
    }
  }
  return 0;
}

void D_put_prim_reset(void) {
  long i;
  D_PUT_NODE *p;

  for (i = 0; i < D_put_prim_list.Num; i++) {
    p = Node_find(i);
    if (p != 0) {
      p->Head = p->Tail = 0;
    }
  }
}

static inline void *Heap_get(ulong size) {
  void *p;

  if ((ulong)(D_put_heap.Cur + size - D_put_heap.Base) > 0x20000) {
    p = 0;
  } else {
    p = D_put_heap.Cur;
    D_put_heap.Cur += size;
    D_put_heap.Size = D_put_heap.Cur - D_put_heap.Base;
    D_put_heap.Cnt++;
  }
  return p;
}

#ifndef DOL
D_PRIM *D_put_prim_new(uchar type) {
  D_PRIM *p = 0;

  if (Sys_work.Frame_rest != 0) {
    return p;
  }
  switch (type) {
  case 1:
    p = Heap_get(0x28);
    break;
  case 2:
    p = Heap_get(0x14);
    break;
  case 3:
    p = Heap_get(0x30);
    break;
  case 4:
    p = Heap_get(0x24);
    break;
  case 5:
    p = Heap_get(0x24);
    break;
  case 6:
    p = Heap_get(0x20);
    break;
  case 7:
    p = Heap_get(0x2c);
    break;
  }
  if (p != 0) {
    p->Next = 0;
    p->Flag = 0;
    p->Type = type;
    p->Mode = 0;
  }
  return p;
}
#endif

static inline void Prim_link(long id, D_PRIM *p) {
  D_PUT_NODE *node;

  if (p != 0) {
    node = Node_find(id);
    if (node != 0) {
      if (node->Head != 0) {
        node->Tail->Next = p;
        node->Tail = p;
      } else {
        node->Head = node->Tail = p;
      }
    }
  }
}

#ifndef DOL
D_PRIM1 *D_put_prim_line(long id, f32 *a, f32 *b, long c, long d, u8 e, u16 flag) {
  D_PRIM1 *p;

  p = (D_PRIM1 *)D_put_prim_new(1);
  if (p != 0) {
    p->Pos[0] = a[0];
    p->Pos[1] = a[1];
    p->Pos[2] = a[2];
    p->Pos2[0] = b[0];
    p->Pos2[1] = b[1];
    p->Pos2[2] = b[2];
    p->Rgba0 = c;
    p->Rgba1 = d;
    p->H.Mode = e;
    p->H.Flag = flag & ~0x300;
    Prim_link(id, &p->H);
  }
  return p;
}
#endif

#ifndef DOL
D_PRIM6 *D_put_prim_circle(long id, f32 *pos, long c, f32 f, u8 a, u8 b, u16 flag) {
  D_PRIM6 *p;

  p = (D_PRIM6 *)D_put_prim_new(6);
  if (p != 0) {
    p->Pos[0] = pos[0];
    p->Pos[1] = pos[1];
    p->Pos[2] = pos[2];
    p->Rgba = c;
    p->R = f;
    p->Num = a;
    p->H.Mode = b;
    p->H.Flag = flag;
    p->unk1D = 0;
    p->unk1E = 0;
    Prim_link(id, &p->H);
  }
  return p;
}
#endif

static inline void GXPosition3f32(f32 x, f32 y, f32 z) {
  GXWGFifo.f32 = x;
  GXWGFifo.f32 = y;
  GXWGFifo.f32 = z;
}

static inline void GXTexCoord2f32(f32 s, f32 t) {
  GXWGFifo.f32 = s;
  GXWGFifo.f32 = t;
}

/* Textured quad primitive (type 3). */
struct D_PRIM3 {
  D_PRIM H;   /* 0x00 */
  f32 Pos[3]; /* 0x08 */
  f32 Wid;    /* 0x14 */
  f32 Hgt;    /* 0x18 */
  u32 Rgba;   /* 0x1C */
  f32 *Uv;    /* 0x20 */
  u16 Flag;   /* 0x24 */
  u16 Tex;    /* 0x26 */
  u8 pad28;   /* 0x28 */
  u8 No;      /* 0x29 */
  u8 Frame;   /* 0x2A */
  u8 Pal;     /* 0x2B */
  f32 Rot;    /* 0x2C */
};

static inline D_TEX_LIST *Tex_find(u16 id) {
  D_TEX_LIST *p = 0;
  ulong i;

  if (id != 0) {
    for (i = 0; i < D_put_tex_tbl.Cnt; i++) {
      if (id == ((u16 *)D_put_tex_tbl.Idx)[i]) {
        p = ((D_TEX_LIST **)D_put_tex_tbl.Buf)[i];
        break;
      }
    }
  }
  return p;
}

void D_put_quad_draw(D_PRIM3 *p, Mtx mtx, u8 prev) {
  Mtx rot;
  Mtx bb;
  Mtx m;
  Mtx t;
  f32 x1;
  f32 y1;
  f32 x0;
  f32 y0;
  f32 u0;
  f32 v0;
  f32 u1;
  f32 v1;
  f32 u2;
  f32 v2;
  f32 u3;
  f32 v3;
  f32 z;
  D_put_tex_set(Tex_find(p->Tex), p->H.Mode, p->No, p->Frame, p->Pal);
  PSMTXIdentity(t);
  Mtx_trans_set(p->Pos[0], p->Pos[1], p->Pos[2], t);
  PSMTXConcat(mtx, t, t);
  PSMTXIdentity(bb);
  PSMTXIdentity(rot);
  PSMTXIdentity(m);
  if (p->Flag & 0xe0) {
    if (p->Flag & 0x20) {
      bb[0][1] = mtx[0][1];
      bb[0][2] = mtx[0][2];
      bb[1][1] = mtx[1][1];
      bb[1][2] = mtx[1][2];
      bb[2][1] = mtx[2][1];
      bb[2][2] = mtx[2][2];
    }
    if (p->Flag & 0x40) {
      bb[0][0] = mtx[0][0];
      bb[0][2] = mtx[0][2];
      bb[1][0] = mtx[1][0];
      bb[1][2] = mtx[1][2];
      bb[2][0] = mtx[2][0];
      bb[2][2] = mtx[2][2];
    } else if (p->Flag & 0x80) {
      bb[0][0] = mtx[0][0];
      bb[0][1] = mtx[0][1];
      bb[1][0] = mtx[1][0];
      bb[1][1] = mtx[1][1];
      bb[2][0] = mtx[2][0];
      bb[2][1] = mtx[2][1];
    }
  }
  if (p->Rot && (p->Flag & 0xe)) {
    if (p->Flag & 2) {
      MTXRotRad(rot, 'x', 0.017453292f * -p->Rot);
      PSMTXConcat(m, rot, m);
    }
    if (p->Flag & 4) {
      MTXRotRad(rot, 'y', 0.017453292f * -p->Rot);
      PSMTXConcat(m, rot, m);
    }
    if (p->Flag & 8) {
      MTXRotRad(rot, 'z', 0.017453292f * -p->Rot);
      PSMTXConcat(m, rot, m);
    }
  }
  PSMTXConcat(bb, m, m);
  m[0][3] = t[0][3];
  m[1][3] = t[1][3];
  m[2][3] = t[2][3];
  GXLoadPosMtxImm(m, 0);
  x1 = p->Wid;
  y1 = -p->Hgt;
  if (p->Flag & 1) {
    x0 = -(x1 / 2.0f);
    y0 = y1 / -2.0f;
    x1 = x0 + x1;
    y1 = y0 + y1;
  } else {
    x0 = y0 = 0.0f;
  }
  if (p->H.Flag & 0x400) {
    D_put_project(x0, y0, 0.0f, m, &u0, &v0, &z);
    D_put_project(x1, y0, 0.0f, m, &u1, &v1, &z);
    D_put_project(x1, y1, 0.0f, m, &u2, &v2, &z);
    D_put_project(x0, y1, 0.0f, m, &u3, &v3, &z);
    u0 = u0 / 640.0f;
    v0 = v0 / 480.0f;
    u1 = u1 / 640.0f;
    v1 = v1 / 480.0f;
    u2 = u2 / 640.0f;
    v2 = v2 / 480.0f;
    u3 = u3 / 640.0f;
    v3 = v3 / 480.0f;
    if (p->Uv != 0) {
      u0 = u0 * p->Uv[0];
      v0 = v0 * p->Uv[1];
      u1 = u1 * p->Uv[0];
      v1 = v1 * p->Uv[1];
      u2 = u2 * p->Uv[0];
      v2 = v2 * p->Uv[1];
      u3 = u3 * p->Uv[0];
      v3 = v3 * p->Uv[1];
    }
  } else if ((p->Flag & 0x10) && p->Uv != 0) {
    u0 = p->Uv[0];
    v0 = p->Uv[1];
    u1 = p->Uv[2];
    v1 = p->Uv[3];
    u2 = p->Uv[4];
    v2 = p->Uv[5];
    u3 = p->Uv[6];
    v3 = p->Uv[7];
  } else {
    u0 = 0.0f;
    v0 = 0.0f;
    u1 = 1.0f;
    v1 = 0.0f;
    u2 = 1.0f;
    v2 = 1.0f;
    u3 = 0.0f;
    v3 = 1.0f;
  }
  GXBegin(0x80, 0, 4);
  GXPosition3f32(x0, y0, 0.0f);
  GXColor1u32(p->Rgba);
  GXTexCoord2f32(u0, v0);
  GXPosition3f32(x1, y0, 0.0f);
  GXColor1u32(p->Rgba);
  GXTexCoord2f32(u1, v1);
  GXPosition3f32(x1, y1, 0.0f);
  GXColor1u32(p->Rgba);
  GXTexCoord2f32(u2, v2);
  GXPosition3f32(x0, y1, 0.0f);
  GXColor1u32(p->Rgba);
  GXTexCoord2f32(u3, v3);
}

/* Vertex list primitive (types 4 and 5). */
struct D_PRIM4 {
  D_PRIM H;   /* 0x00 */
  f32 *Pos;   /* 0x08 xyz per vertex */
  u32 *Col;   /* 0x0C */
  f32 *Uv;    /* 0x10 */
  u16 Num;    /* 0x14 */
  u16 Tex;    /* 0x16 */
  u8 pad18;   /* 0x18 */
  u8 No;      /* 0x19 */
  u8 Frame;   /* 0x1A */
  u8 Pal;     /* 0x1B */
  f32 *Rot;   /* 0x1C */
  f32 *Trans; /* 0x20 */
};

void D_put_strip_draw(D_PRIM4 *p, Mtx mtx, u8 prev) {
  Mtx m;
  Mtx s;
  f32 q[4];
  f32 sx;
  f32 sy;
  f32 sz;
  f32 *pos;
  u32 *col;
  f32 *uv;
  ulong i;

  pos = p->Pos;
  col = p->Col;
  uv = p->Uv;
  D_put_tex_set(Tex_find(p->Tex), p->H.Mode, p->No, p->Frame, p->Pal);
  if (p->Rot != 0 || p->Trans != 0) {
    PSMTXIdentity(m);
    if (p->Rot != 0) {
      Rot_to_axis(q, p->Rot);
      Axis_to_mtx(q, m);
    }
    if (p->Trans != 0) {
      Mtx_trans_vec_set((Vec *)p->Trans, m);
    }
    PSMTXConcat(mtx, m, m);
  } else {
    PSMTXCopy(mtx, m);
  }
  GXLoadPosMtxImm(m, 0);
  if ((p->H.Flag & 0x400) && uv != 0) {
    PSMTXScale(s, 1.0f, uv[1], uv[0]);
    PSMTXConcat(m, s, m);
  }
  GXBegin(0x98, 0, p->Num);
  for (i = 0; i < p->Num; i++) {
    GXPosition3f32(pos[0], pos[1], pos[2]);
    if (!(p->H.Flag & 0x100)) {
      GXColor1u32(*col);
      col++;
    } else {
      GXColor1u32((u32)col);
    }
    if (p->H.Flag & 0x400) {
      D_put_project(pos[0], pos[1], pos[2], m, &sx, &sy, &sz);
      GXTexCoord2f32(sx / 640.0f, sy / 480.0f);
    } else if (uv != 0) {
      GXTexCoord2f32(uv[0], uv[1]);
      uv += 2;
    } else {
      GXTexCoord2f32(0.0f, 0.0f);
    }
    pos += 3;
  }
}

void D_put_fan_draw(D_PRIM4 *p, Mtx mtx, u8 prev) {
  Mtx m;
  Mtx s;
  f32 q[4];
  f32 sx;
  f32 sy;
  f32 sz;
  f32 *pos;
  u32 *col;
  f32 *uv;
  ulong i;

  pos = p->Pos;
  col = p->Col;
  uv = p->Uv;
  D_put_tex_set(Tex_find(p->Tex), p->H.Mode, p->No, p->Frame, p->Pal);
  if (p->Rot != 0 || p->Trans != 0) {
    PSMTXIdentity(m);
    if (p->Rot != 0) {
      Rot_to_axis(q, p->Rot);
      Axis_to_mtx(q, m);
    }
    if (p->Trans != 0) {
      Mtx_trans_vec_set((Vec *)p->Trans, m);
    }
    PSMTXConcat(mtx, m, m);
  } else {
    PSMTXCopy(mtx, m);
  }
  GXLoadPosMtxImm(m, 0);
  if ((p->H.Flag & 0x400) && uv != 0) {
    PSMTXScale(s, 1.0f, uv[1], uv[0]);
    PSMTXConcat(m, s, m);
  }
  GXBegin(0xa0, 0, p->Num);
  for (i = 0; i < p->Num; i++) {
    GXPosition3f32(pos[0], pos[1], pos[2]);
    if (!(p->H.Flag & 0x100)) {
      GXColor1u32(*col);
      col++;
    } else {
      GXColor1u32((u32)col);
    }
    if (p->H.Flag & 0x400) {
      D_put_project(pos[0], pos[1], pos[2], m, &sx, &sy, &sz);
      GXTexCoord2f32(sx / 640.0f, sy / 480.0f);
    } else if (uv != 0) {
      GXTexCoord2f32(uv[0], uv[1]);
      uv += 2;
    } else {
      GXTexCoord2f32(0.0f, 0.0f);
    }
    pos += 3;
  }
}

/* Sine table lookups, angle in degrees. */

/* Disc primitive (type 7): a fan of Num segments around Pos. */
struct D_PRIM7 {
  D_PRIM H;   /* 0x00 */
  f32 Pos[3]; /* 0x08 */
  u32 *Col;   /* 0x14 */
  f32 *Uv;    /* 0x18 */
  f32 R;      /* 0x1C */
  f32 Angle;  /* 0x20 */
  u8 Num;     /* 0x24 */
  u8 pad25;   /* 0x25 */
  u16 Tex;    /* 0x26 */
  u8 pad28;   /* 0x28 */
  u8 No;      /* 0x29 */
  u8 Frame;   /* 0x2A */
  u8 Pal;     /* 0x2B */
};

void D_put_disc_draw(D_PRIM7 *p, Mtx mtx, u8 prev) {
  Mtx m;
  Mtx t;
  f32 sx;
  f32 sy;
  f32 sz;
  long i;
  u32 *col;
  f32 *uv;
  f32 a;
  f32 b;
  f32 ru;
  f32 rv;
  f32 step;
  f32 u;
  f32 v;

  col = p->Col;
  uv = p->Uv;
  ru = 0.0f;
  rv = 0.0f;
  D_put_tex_set(Tex_find(p->Tex), p->H.Mode, p->No, p->Frame, p->Pal);
  PSMTXIdentity(t);
  Mtx_trans_set(p->Pos[0], p->Pos[1], p->Pos[2], t);
  PSMTXConcat(mtx, t, t);
  PSMTXIdentity(m);
  m[0][3] = t[0][3];
  m[1][3] = t[1][3];
  m[2][3] = t[2][3];
  GXLoadPosMtxImm(m, 0);
  a = p->Angle;
  step = 360.0f / p->Num;
  if (p->H.Flag & 0x400) {
    b = 0.0f;
    if (uv != 0) {
      ru = p->R * uv[0];
      rv = p->R * uv[1];
    } else {
      ru = p->R;
      rv = p->R;
    }
  }
  GXBegin(0xa0, 0, p->Num + 2);
  for (i = 0; i < p->Num + 2; i++) {
    if (i != 0) {
      GXPosition3f32(p->R * Sin_deg((int)a), p->R * Cos_deg((int)a), 0.0f);
      a += step;
      if (a >= 360.0f) {
        a -= 360.0f;
      }
    } else {
      GXPosition3f32(0.0f, 0.0f, 0.0f);
    }
    if (!(p->H.Flag & 0x100)) {
      GXColor1u32(*col);
      col++;
    } else {
      GXColor1u32((u32)col);
    }
    if (p->H.Flag & 0x400) {
      if (i != 0) {
        u = ru * Sin_deg((int)b);
        v = rv * Cos_deg((int)b);
        b += step;
        if (b >= 360.0f) {
          b -= 360.0f;
        }
      } else {
        u = v = 0.0f;
      }
      D_put_project(u, v, 0.0f, m, &sx, &sy, &sz);
      GXTexCoord2f32(sx / 640.0f, sy / 480.0f);
    } else if (uv != 0) {
      GXTexCoord2f32(uv[0], uv[1]);
      uv += 2;
    } else {
      GXTexCoord2f32(0.0f, 0.0f);
    }
  }
}

/* Line strip primitive (type 2). */
typedef struct D_PRIM2 {
  D_PRIM H;  /* 0x00 */
  f32 *Pos;  /* 0x08 xyz per vertex */
  u32 *Col;  /* 0x0C */
  u16 Num;   /* 0x10 */
} D_PRIM2;

void D_put_prim_draw(D_PUT_NODE *node) {
  Mtx t;
  Mtx m2;
  SHI_CAMERA *obj;
  f32 (*m)[4];
  D_PRIM *p;
  u8 prev;
  f32 *pos;
  u32 *col;
  ulong i;
  ulong j;
  f32 a;
  f32 step;

  D_put_vtx_desc_set(0, D_put_prim_vtx_desc);
  GXSetCurrentMtx(0);
  obj = pCam_now;
  if (node->Obj != 0) {
    obj = node->Obj;
  }
  if (obj != 0) {
    Camera_persp_set(obj);
    if (!(obj->Flg & 1)) {
      m = Camera_view_mtx_get(obj);
      for (p = node->Head, prev = 0; p != 0; prev = p->Type, p = p->Next) {
        if (p->Type == 0) {
          continue;
        }
        if (p->Flag & 0xff) {
          D_put_blend_set(p->Flag & 0xff, 1);
        } else {
          D_put_blend_set(0x24, 1);
        }
        switch (p->Type) {
        case 1:
          if (prev != 1 && prev != 2 && prev != 6) {
            D_put_tex_set(0, 0, 0, 0, 0);
          }
          GXLoadPosMtxImm(m, 0);
          GXSetLineWidth(p->Mode, 5);
          GXBegin(0xa8, 0, 2);
          GXPosition3f32(((D_PRIM1 *)p)->Pos[0], ((D_PRIM1 *)p)->Pos[1], ((D_PRIM1 *)p)->Pos[2]);
          GXColor1u32(((D_PRIM1 *)p)->Rgba0);
          GXTexCoord2f32(0.0f, 0.0f);
          GXPosition3f32(((D_PRIM1 *)p)->Pos2[0], ((D_PRIM1 *)p)->Pos2[1], ((D_PRIM1 *)p)->Pos2[2]);
          GXColor1u32(((D_PRIM1 *)p)->Rgba1);
          GXTexCoord2f32(0.0f, 0.0f);
          break;
        case 2:
          pos = ((D_PRIM2 *)p)->Pos;
          col = ((D_PRIM2 *)p)->Col;
          if (prev != 1 && prev != 2 && prev != 6) {
            D_put_tex_set(0, 0, 0, 0, 0);
          }
          GXLoadPosMtxImm(m, 0);
          GXSetLineWidth(p->Mode, 5);
          GXBegin(0xb0, 0, ((D_PRIM2 *)p)->Num);
          for (i = 0; i < ((D_PRIM2 *)p)->Num; i++) {
            GXPosition3f32(pos[0], pos[1], pos[2]);
            pos += 3;
            if (!(p->Flag & 0x100)) {
              GXColor1u32(*col);
              col++;
            } else {
              GXColor1u32((u32)(col = col));
            }
            GXTexCoord2f32(0.0f, 0.0f);
          }
          break;
        case 3:
          D_put_quad_draw((D_PRIM3 *)p, m, prev);
          break;
        case 4:
          D_put_strip_draw((D_PRIM4 *)p, m, prev);
          break;
        case 5:
          D_put_fan_draw((D_PRIM4 *)p, m, prev);
          break;
        case 6:
          if (prev != 1 && prev != 2 && prev != 6) {
            D_put_tex_set(0, 0, 0, 0, 0);
          }
          PSMTXIdentity(t);
          Mtx_trans_set(((D_PRIM6 *)p)->Pos[0], ((D_PRIM6 *)p)->Pos[1], ((D_PRIM6 *)p)->Pos[2], t);
          PSMTXConcat(m, t, t);
          PSMTXIdentity(m2);
          m2[0][3] = t[0][3];
          m2[1][3] = t[1][3];
          m2[2][3] = t[2][3];
          GXLoadPosMtxImm(m2, 0);
          GXSetLineWidth(p->Mode, 5);
          step = 360.0f / ((D_PRIM6 *)p)->Num;
          GXBegin(0xb0, 0, ((D_PRIM6 *)p)->Num + 1);
          for (j = 0, a = 0.0f; j < ((D_PRIM6 *)p)->Num + 1; j++, a += step) {
            GXPosition3f32(((D_PRIM6 *)p)->R * Sin_deg((int)a),
                           ((D_PRIM6 *)p)->R * Cos_deg((int)a), 0.0f);
            GXColor1u32(((D_PRIM6 *)p)->Rgba);
            GXTexCoord2f32(0.0f, 0.0f);
            if (a >= 360.0f) {
              a -= 360.0f;
            }
          }
          break;
        case 7:
          D_put_disc_draw((D_PRIM7 *)p, m, prev);
          break;
        }
      }
      D_put_flg &= ~(DPUT_BLEND_SET | DPUT_TEV_SET);
      if (D_put_flg & DPUT_SWAP) {
        GXSetTevSwapModeTable(0, 0, 1, 2, 3);
        GXSetTevSwapMode(0, 0, 0);
        D_put_flg &= ~DPUT_SWAP;
      }
      if (D_put_flg & DPUT_INDIRECT) {
        GXSetTevDirect(0);
        D_put_flg &= ~DPUT_INDIRECT;
      }
    }
  }
  Camera_persp_set(pCam_now);
}

static inline void Node_add(D_PUT_NODE *n) {
  D_PUT_NODE *p;

  if (n != 0) {
    if (D_put_prim_list.Top == 0) {
      D_put_prim_list.Top = n;
    } else {
      for (p = D_put_prim_list.Top; p->Next != 0; p = p->Next) {
      }
      p->Next = n;
    }
    n->Id = D_put_prim_list.Num;
    n->Next = 0;
    D_put_prim_list.Num++;
  }
}

static inline void Node_remove(D_PUT_NODE *n) {
  D_PUT_NODE *p = D_put_prim_list.Top;

  if (n != 0) {
    if (p == n) {
      D_put_prim_list.Top = p->Next;
    } else {
      while (p->Next != n) {
        p = p->Next;
      }
      p->Next = n->Next;
    }
  }
}

long D_put_prim_task(D_PUT_TASK *t, ulong mode) {
  if (mode != 0) {
    if (mode & 1) {
      t->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (t->Routine) {
  case 0:
    Node_add(&t->Node);
    t->Routine++;
    break;
  case 1:
    if (D_put_flg & DPUT_PRIM) {
      if (t->Cam_no >= 0) {
        t->Node.Obj = D_put_cam3d_get(t->Cam_no);
        if (t->Node.Obj != 0) {
          t->Cam_no = -1;
        }
      }
      D_put_prim_draw(&t->Node);
    }
    break;
  case 0xf0:
    t->Routine = 0xf1;
  case 0xf1:
    Node_remove(&t->Node);
    Sys_task_del(t);
    break;
  }
  return 0;
}

void D_put_prim_task_set(long id, long obj, long c) {
  D_PUT_TASK *t;

  t = Sys_task_add_top(id, D_put_prim_task, 0x40);
  if (t != 0) {
    t->Routine = 0;
    t->unk4 = c;
    t->Cam_no = obj;
    t->Node.unk8 = 0;
    t->Node.Obj = 0;
    t->Node.Head = 0;
    t->Node.Tail = 0;
    Sys_task_call(t);
  }
}

#ifndef DOL
void D_put_axis(u32 flag, Mtx m, f32 scale) {
  f32 pos[3];
  f32 x[3];
  f32 y[3];
  f32 z[3];

  pos[0] = m[0][3];
  pos[1] = m[1][3];
  pos[2] = m[2][3];
  Mtx_axis_get(m, 'x', (Vec *)x);
  Mtx_axis_get(m, 'y', (Vec *)y);
  Mtx_axis_get(m, 'z', (Vec *)z);
  PSVECScale(x, x, scale);
  PSVECScale(y, y, scale);
  PSVECScale(z, z, scale);
  PSVECAdd(x, pos, x);
  PSVECAdd(y, pos, y);
  PSVECAdd(z, pos, z);
  if ((u16)flag != 0) {
    D_put_prim_line((flag >> 16) & 0xf, pos, x, 0xff0000ff, 0xff000000, 9, flag);
    D_put_prim_line((flag >> 16) & 0xf, pos, y, 0x00ff00ff, 0x00ff0000, 9, flag);
    D_put_prim_line((flag >> 16) & 0xf, pos, z, 0x0000ffff, 0x0000ff00, 9, flag);
  } else {
    D_put_prim_line((flag >> 16) & 0xf, pos, x, 0xff0000ff, 0xff000000, 9, 0x27);
    D_put_prim_line((flag >> 16) & 0xf, pos, y, 0x00ff00ff, 0x00ff0000, 9, 0x27);
    D_put_prim_line((flag >> 16) & 0xf, pos, z, 0x0000ffff, 0x0000ff00, 9, 0x27);
  }
}
#endif

#ifndef DOL
void D_put_circle(u32 flag, f32 *pos, f32 r, long c) {
  if ((u16)flag != 0) {
    D_put_prim_circle((flag >> 16) & 0xf, pos, c, r, 0x20, 9, flag);
  } else {
    D_put_prim_circle((flag >> 16) & 0xf, pos, c, r, 0x20, 9, 0x27);
  }
}
#endif

void D_put_spr_init(void) {
  pD_put_spr = 0;
  D_put_spr_list.Num = 0;
  D_put_spr_list.Top = 0;
}

static inline D_PUT_SPR_NODE *Node2_find(long id) {
  D_PUT_SPR_NODE *p;

  for (p = D_put_spr_list.Top; p != 0; p = p->Next) {
    if (p->Id == id) {
      p = p;
      return p;
    }
  }
  return 0;
}

static inline void Spr_clear(long id, ulong n) {
  D_PUT_SPR_NODE *node;

  node = Node2_find(id);
  if (node != 0) {
    if (n > 15) {
      n = 15;
    }
    node->Head[n] = node->Tail[n] = 0;
  }
}

void D_put_spr_reset(void) {
  long i;
  long j;

  pD_put_spr = 0;
  for (i = 0; i < D_put_spr_list.Num; i++) {
    for (j = 0; j < 16; j++) {
      Spr_clear(i, j);
    }
  }
}

static inline D_SPR *Spr_new(long id, ulong n) {
  D_SPR *p = 0;
  D_PUT_SPR_NODE *node;

  node = Node2_find(id);
  if (node == 0) {
    return p;
  }
  if (Sys_work.Frame_rest != 0) {
    return p;
  }
  if (n > 15) {
    n = 15;
  }
  n = n;
  if (node->Tail[n] != 0) {
    p = Heap_get(0x30);
    node->Tail[n]->H.Next = &p->H;
  } else {
    p = Heap_get(0x30);
    node->Head[n] = p;
  }
  if (p != 0) {
    node->Tail[n] = p;
    p->H.Next = 0;
    p->H.Flag = 0;
    p->H.Type = 0;
    p->H.Mode = 0;
    p->X = p->Y = p->Z = 0;
    p->Tex = 0;
    p->Wid = p->Hgt = 0;
    p->Rgba = -1;
    p->Uv = 0;
    p->Attr.b[0] = p->Attr.b[1] = p->Attr.b[2] = p->Attr.b[3] = 0;
    p->Scale = 1.0f;
    p->Rot_x = 0.0f;
    p->Rot_y = 0.0f;
    p->Rot_z = 0.0f;
  }
  return p;
}

static inline void Spr_set12(u16 v) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->Tex = v;
  }
}

static inline void Spr_set_flag(u16 v) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->H.Flag = v;
  }
}

#ifndef DOL
void D_put_spr_start(long id, u16 v, ulong n) {
  pD_put_spr = Spr_new(id, n);
  Spr_set12(v);
  Spr_set_flag(0);
}
#endif

#ifndef DOL
void D_put_spr_flg_set(long flag) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->H.Flag = (u16)flag;
  }
}
#endif

#ifndef DOL
void D_put_spr_flg_on(long flag) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->H.Flag = (u16)(p->H.Flag | flag);
  }
}
#endif

#ifndef DOL
void D_put_spr_mode_set(u8 v) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->H.Mode = v;
  }
}
#endif

#ifndef DOL
void D_put_spr_pos_set(short x, short y) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->X = x;
    p->Y = y;
  }
}
#endif

#ifndef DOL
void D_put_spr_size_set(short w, short h) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->Wid = w;
    p->Hgt = h;
  }
}
#endif

#ifndef DOL
void D_put_spr_rgba_set(u32 rgba) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->Rgba = rgba;
  }
}
#endif

#ifndef DOL
void D_put_spr_rgb_set(u8 r, u8 g, u8 b) {
  D_SPR *p = pD_put_spr;
  u32 a;

  if (p != 0) {
    a = (u8)p->Rgba;
    p->Rgba = (r << 24) | (g << 16) | (b << 8) | a;
  }
}
#endif

#ifndef DOL
void D_put_spr_alpha_set(u8 a) {
  D_SPR *p = pD_put_spr;
  u32 c;

  if (p != 0) {
    c = p->Rgba & ~0xff;
    p->Rgba = c | a;
  }
}
#endif

#ifndef DOL
void D_put_spr_scale_set(f32 scale) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->Scale = scale;
  }
}
#endif

static inline void *Heap_get2(ulong size) {
  void *p;

  if ((ulong)(D_put_heap.Cur + size - D_put_heap.Base) > 0x20000) {
    p = 0;
  } else {
    p = D_put_heap.Cur;
    D_put_heap.Cur += size;
    D_put_heap.Size = D_put_heap.Cur - D_put_heap.Base;
  }
  return p;
}

#ifndef DOL
void D_put_spr_uv_set(D_UV *uv) {
  D_SPR *p = pD_put_spr;
  long i;

  if (p != 0) {
    if (p->H.Flag & 0x2000) {
      p->Uv = Heap_get2(0x20);
      if (p->Uv != 0) {
        for (i = 0; i < 4; i++) {
          ((D_UV *)p->Uv)[i].u = uv[i].u;
          ((D_UV *)p->Uv)[i].v = uv[i].v;
        }
      }
    } else {
      p->Uv = uv;
    }
  }
}
#endif

#ifndef DOL
void D_put_spr_sprt_set(D_QUAD *q) {
  D_QUAD **pq;
  D_SPR *p = pD_put_spr;
  D_QUAD *d;

  if (p != 0) {
    pq = (D_QUAD **)&p->Wid;
    p->H.Type = 6;
    if (p->H.Flag & 0x2000) {
      *pq = Heap_get2(0x14);
      d = *pq;
      *d = *q;
    } else {
      *pq = q;
    }
  }
}
#endif

#ifndef DOL
void D_put_spr_line_set(D_RECT *r) {
  D_RECT **pr;
  D_SPR *p = pD_put_spr;
  D_RECT *d;

  if (p != 0) {
    pr = (D_RECT **)&p->X;
    pr = pr;
    p = p;
    p->H.Type = 5;
    if (p->H.Flag & 0x2000) {
      *pr = Heap_get2(8);
      d = *pr;
      d->X0 = r->X0;
      d->Y0 = r->Y0;
      d->X1 = r->X1;
      d->Y1 = r->Y1;
    } else {
      *pr = r;
    }
  }
}
#endif

#ifndef DOL
void D_put_spr_depth_set(long a, long b) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->Scale = Camera_depth_get(a, b);
  }
}
#endif

#ifndef DOL
void D_put_spr_clut_set(u16 v) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->Attr.s = v;
  }
}
#endif

#ifndef DOL
void D_put_spr_texobj_set(void *v) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->H.Type = 1;
    p->Attr.l = (long)v;
  }
}
#endif

#ifndef DOL
void D_put_spr_type_set(u8 type) {
  D_SPR *p = pD_put_spr;

  if (p != 0) {
    p->H.Type = type;
  }
}
#endif

#ifndef DOL
void D_put_spr_end(void) {
  pD_put_spr = 0;
}
#endif

short D_put_clip_ck(short *a, short *b, short *c, short *d, long w, long h) {
  short xmax;
  short ymax;
  short xmin;
  short ymin;

  xmax = xmin = a[0];
  if (xmax < b[0]) {
    xmax = b[0];
  } else {
    xmin = b[0];
  }
  if (xmax < c[0]) {
    xmax = c[0];
  }
  if (xmin > c[0]) {
    xmin = c[0];
  }
  if (d != 0) {
    if (xmax < d[0]) {
      xmax = d[0];
    }
    if (xmin > d[0]) {
      xmin = d[0];
    }
  }
  if (xmax > w && xmin > w) {
    return 1;
  }
  if (xmax < 0 && xmin < 0) {
    return 1;
  }
  if (__abs(xmax - xmin) > w + 0x280) {
    return 1;
  }
  ymax = ymin = a[1];
  if (ymax < b[1]) {
    ymax = b[1];
  } else {
    ymin = b[1];
  }
  if (ymax < c[1]) {
    ymax = c[1];
  }
  if (ymin > c[1]) {
    ymin = c[1];
  }
  if (d != 0) {
    if (ymax < d[1]) {
      ymax = d[1];
    }
    if (ymin > d[1]) {
      ymin = d[1];
    }
  }
  if (ymax > h && ymin > h) {
    return 1;
  }
  if (ymax < 0 && ymin < 0) {
    return 1;
  }
  if (__abs(ymax - ymin) > h + 0x280) {
    return 1;
  }
  return 0;
}

static inline s16 Pos_clamp(s16 v) {
  if (v > 0x3ff) {
    v = 0x3ff;
  } else if (v < -0x3ff) {
    v = -0x3ff;
  }
  return v;
}

/* Texture info table entry. */

/* Draws one sprite. */
void D_put_spr_draw(D_SPR *s, SHI_CAMERA *obj) {
  Mtx m2;
  Mtx m;
  long flag;
  GXTexObj *tobj;
  u32 col4;
  u32 col6;
  short ox;
  short oy;
  u16 w4;
  u16 h4;
  u16 w6;
  u16 h6;
  short *pos;
  POLY_FT4 *q;
  SPRT *t;
  D_TEX_LIST *list;
  short x0;
  short x1;
  short y1;
  short *line;
  short y0;
  D_TEX *tex;
  GXT_TEX *info;
  u16 no4;
  u16 no6;
  f32 u0;
  f32 v0;
  f32 u1;
  f32 v1;
  f32 u2;
  f32 v2;
  f32 u3;
  f32 v3;
  f32 z0;
  f32 z2;
  f32 z3;
  f32 z5;

  if (s == 0) {
    return;
  }
  switch (s->H.Type) {
  case 0:
  case 1:
  case 7:
    if (s->H.Type == 7 && !(D_put_flg & DPUT_EFB_COPIED)) {
      break;
    }
    flag = 0;
    if (s->H.Flag & 0x8000) {
      GXSetNumTexGens(1);
      GXSetTexCoordGen2(0, 0, 4, 0x3c, 0, 0x7d);
      GXSetNumTevStages(1);
      if (s->H.Type == 1) {
        tobj = (GXTexObj *)s->Attr.l;
        if (s->H.Mode & 0x40) {
          GXInitTexObjLOD(tobj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        } else {
          GXInitTexObjLOD(tobj, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        }
        GXLoadTexObj(tobj, 0);
      } else {
        info = Tera_tex_get((u8)s->Tex);
        if (s->H.Mode & 0x40) {
          GXInitTexObjLOD(info->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        } else {
          GXInitTexObjLOD(info->obj, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        }
        Gxt_tex_set(info, s->Attr.s, 0);
      }
      GXSetTevOrder(0, 0, 0, 4);
      D_put_tev_set(0, s->H.Mode | 0x10000);
      x1 = s->Wid << 5;
      y1 = s->Hgt << 5;
    } else {
      list = Tex_find(s->Tex);
      if (list != 0) {
        if (list->Num <= s->Attr.b[1]) {
          x0 = 0;
        } else {
          x0 = s->Attr.b[1];
        }
        tex = list->Tex[x0];
      }
      if (s->Wid == 0 && list != 0) {
        x1 = (short)tex->W << 5;
      } else {
        x1 = s->Wid << 5;
      }
      if (s->Hgt == 0 && list != 0) {
        y1 = (short)tex->H << 5;
      } else {
        y1 = s->Hgt << 5;
      }
      if (list == 0 && ((s->H.Mode & 0xf0) == 0x10 || (s->H.Mode & 0xf0) == 0x20)) {
        flag = 1;
        ox = obj->Ofs_x;
        oy = obj->Ofs_y;
        obj->Ofs_x = 0;
        obj->Ofs_y = 0;
        Camera_ortho_set(obj);
      }
    }
    if (!s->Scale || x1 == 0 || y1 == 0) {
      break;
    }
    if (!(s->H.Flag & 0x8000)) {
      D_put_tex_set(list, s->H.Mode, x0, s->Attr.b[2], s->Attr.b[3]);
    }
    if (s->H.Flag & 0xff) {
      D_put_blend_set(s->H.Flag & 0xff, 1);
    } else {
      D_put_blend_set(0x26, 1);
    }
    PSMTXIdentity(m);
    PSMTXIdentity(m2);
    if (s->H.Flag & 0xe00) {
      if ((s->H.Flag & 0x200) && s->Rot_x) {
        MTXRotRad(m, 'x', 0.017453292f * s->Rot_x);
        PSMTXConcat(m2, m, m2);
      }
      if ((s->H.Flag & 0x400) && s->Rot_y) {
        MTXRotRad(m, 'y', 0.017453292f * s->Rot_y);
        PSMTXConcat(m2, m, m2);
      }
      if ((s->H.Flag & 0x800) && s->Rot_z) {
        MTXRotRad(m, 'z', 0.017453292f * s->Rot_z);
        PSMTXConcat(m2, m, m2);
      }
    }
    if (1.0f != s->Scale) {
      PSMTXScale(m, s->Scale, s->Scale, s->Scale);
      PSMTXConcat(m2, m, m2);
    }
    if (s->H.Flag & 0x4000) {
      z0 = -(obj->Far - 1.0f) + obj->Dist;
      Mtx_trans_set(s->X, s->Y, -z0 + s->Z, m2);
    } else {
      Mtx_trans_set(s->X, s->Y, s->Z, m2);
    }
    PSMTXConcat(obj->mV, m2, m);
    Mtx_trans_copy(m, m2);
    GXLoadPosMtxImm(m2, 0);
    if (s->H.Flag & 0x100) {
      x0 = -(x1 / 2);
      y0 = -(y1 / 2);
      x1 = x0 + x1;
      y1 = y0 + y1;
    } else {
      x0 = y0 = 0;
    }
    if ((s->H.Flag & 0x1000) && s->Uv != 0) {
      u0 = ((D_UV *)s->Uv)[0].u;
      v0 = ((D_UV *)s->Uv)[0].v;
      u1 = ((D_UV *)s->Uv)[1].u;
      v1 = ((D_UV *)s->Uv)[1].v;
      u2 = ((D_UV *)s->Uv)[2].u;
      v2 = ((D_UV *)s->Uv)[2].v;
      u3 = ((D_UV *)s->Uv)[3].u;
      v3 = ((D_UV *)s->Uv)[3].v;
    } else {
      u0 = 0.0f;
      v0 = 0.0f;
      u1 = 1.0f;
      v1 = 0.0f;
      u2 = 1.0f;
      v2 = 1.0f;
      u3 = 0.0f;
      v3 = 1.0f;
    }
    GXBegin(0x80, 0, 4);
    GXPosition2s16(x0, y0);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u0, v0);
    GXPosition2s16(x1, y0);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u1, v1);
    GXPosition2s16(x1, y1);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u2, v2);
    GXPosition2s16(x0, y1);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u3, v3);
    if (flag != 0) {
      obj->Ofs_x = ox;
      obj->Ofs_y = oy;
      Camera_ortho_set(obj);
    }
    break;
  case 2:
    pos = &s->Wid;
    pos[0] = Pos_clamp(pos[0]);
    pos[1] = Pos_clamp(pos[1]);
    pos[2] = Pos_clamp(pos[2]);
    pos[3] = Pos_clamp(pos[3]);
    pos[4] = Pos_clamp(pos[4]);
    pos[5] = Pos_clamp(pos[5]);
    if (D_put_clip_ck(&pos[0], &pos[2], &pos[4], 0, 0x280, 0x1e0)) {
      break;
    }
    list = Tex_find(s->Tex);
    if (list != 0) {
      if (list->Num <= s->Attr.b[1]) {
        x0 = 0;
      } else {
        x0 = s->Attr.b[1];
      }
      tex = list->Tex[x0];
    }
    D_put_tex_set(list, s->H.Mode, x0, s->Attr.b[2], s->Attr.b[3]);
    if (s->H.Flag & 0xff) {
      D_put_blend_set(s->H.Flag & 0xff, 1);
    } else {
      D_put_blend_set(0x26, 1);
    }
    PSMTXIdentity(m);
    PSMTXIdentity(m2);
    if (s->H.Flag & 0x4000) {
      z2 = -(obj->Far - 1.0f) + obj->Dist;
      Mtx_trans_set(0.0f, 0.0f, -z2 + s->Z, m2);
    } else {
      Mtx_trans_set(0.0f, 0.0f, s->Z, m2);
    }
    PSMTXConcat(obj->mV, m2, m);
    Mtx_trans_copy(m, m2);
    GXLoadPosMtxImm(m2, 0);
    if ((s->H.Flag & 0x1000) && s->Uv != 0) {
      u0 = ((D_UV *)s->Uv)[0].u;
      v0 = ((D_UV *)s->Uv)[0].v;
      u1 = ((D_UV *)s->Uv)[1].u;
      v1 = ((D_UV *)s->Uv)[1].v;
      u2 = ((D_UV *)s->Uv)[2].u;
      v2 = ((D_UV *)s->Uv)[2].v;
      u3 = ((D_UV *)s->Uv)[3].u;
      v3 = ((D_UV *)s->Uv)[3].v;
    } else {
      u0 = 0.0f;
      v0 = 0.0f;
      u1 = 1.0f;
      v1 = 0.0f;
      u2 = 1.0f;
      v2 = 1.0f;
      u3 = 0.0f;
      v3 = 1.0f;
    }
    GXBegin(0x90, 0, 3);
    GXPosition2s16(pos[0] << 5, pos[1] << 5);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u0, v0);
    GXPosition2s16(pos[2] << 5, pos[3] << 5);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u1, v1);
    GXPosition2s16(pos[4] << 5, pos[5] << 5);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u2, v2);
    break;
  case 3:
    pos = &s->Wid;
    pos[0] = Pos_clamp(pos[0]);
    pos[1] = Pos_clamp(pos[1]);
    pos[2] = Pos_clamp(pos[2]);
    pos[3] = Pos_clamp(pos[3]);
    pos[4] = Pos_clamp(pos[4]);
    pos[5] = Pos_clamp(pos[5]);
    pos[6] = Pos_clamp(pos[6]);
    pos[7] = Pos_clamp(pos[7]);
    if (D_put_clip_ck(&pos[0], &pos[2], &pos[4], 0, 0x280, 0x1e0)) {
      break;
    }
    list = Tex_find(s->Tex);
    if (list != 0) {
      if (list->Num <= s->Attr.b[1]) {
        x0 = 0;
      } else {
        x0 = s->Attr.b[1];
      }
      tex = list->Tex[x0];
    }
    D_put_tex_set(list, s->H.Mode, x0, s->Attr.b[2], s->Attr.b[3]);
    if (s->H.Flag & 0xff) {
      D_put_blend_set(s->H.Flag & 0xff, 1);
    } else {
      D_put_blend_set(0x26, 1);
    }
    PSMTXIdentity(m);
    PSMTXIdentity(m2);
    if (s->H.Flag & 0x4000) {
      z3 = -(obj->Far - 1.0f) + obj->Dist;
      Mtx_trans_set(0.0f, 0.0f, -z3 + s->Z, m2);
    } else {
      Mtx_trans_set(0.0f, 0.0f, s->Z, m2);
    }
    PSMTXConcat(obj->mV, m2, m);
    Mtx_trans_copy(m, m2);
    GXLoadPosMtxImm(m2, 0);
    if ((s->H.Flag & 0x1000) && s->Uv != 0) {
      u0 = ((D_UV *)s->Uv)[0].u;
      v0 = ((D_UV *)s->Uv)[0].v;
      u1 = ((D_UV *)s->Uv)[1].u;
      v1 = ((D_UV *)s->Uv)[1].v;
      u2 = ((D_UV *)s->Uv)[2].u;
      v2 = ((D_UV *)s->Uv)[2].v;
      u3 = ((D_UV *)s->Uv)[3].u;
      v3 = ((D_UV *)s->Uv)[3].v;
    } else {
      u0 = 0.0f;
      v0 = 0.0f;
      u1 = 1.0f;
      v1 = 0.0f;
      u2 = 1.0f;
      v2 = 1.0f;
      u3 = 0.0f;
      v3 = 1.0f;
    }
    GXBegin(0x80, 0, 4);
    GXPosition2s16(pos[0] << 5, pos[1] << 5);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u0, v0);
    GXPosition2s16(pos[2] << 5, pos[3] << 5);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u1, v1);
    GXPosition2s16(pos[4] << 5, pos[5] << 5);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u2, v2);
    GXPosition2s16(pos[6] << 5, pos[7] << 5);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(u3, v3);
    break;
  case 4:
    q = *(POLY_FT4 **)&s->Wid;
    q->x0 = Pos_clamp(q->x0 << 1);
    q->y0 = Pos_clamp(q->y0 << 1);
    q->x1 = Pos_clamp(q->x1 << 1);
    q->y1 = Pos_clamp(q->y1 << 1);
    q->x2 = Pos_clamp(q->x2 << 1);
    q->y2 = Pos_clamp(q->y2 << 1);
    q->x3 = Pos_clamp(q->x3 << 1);
    q->y3 = Pos_clamp(q->y3 << 1);
    if (D_put_clip_ck(&q->x0, &q->x1, &q->x2, &q->x3, 0x1e0, 0x280)) {
      break;
    }
    no4 = q->tpage & 0x1f;
    w4 = Gxt_page_tbl[no4]->w;
    h4 = Gxt_page_tbl[no4]->h;
    u0 = (f32)q->u0 / (f32)(w4 - 1);
    v0 = (f32)q->v0 / (f32)(h4 - 1);
    u1 = (f32)q->u1 / (f32)(w4 - 1);
    v1 = (f32)q->v1 / (f32)(h4 - 1);
    u2 = (f32)q->u2 / (f32)(w4 - 1);
    v2 = (f32)q->v2 / (f32)(h4 - 1);
    u3 = (f32)q->u3 / (f32)(w4 - 1);
    v3 = (f32)q->v3 / (f32)(h4 - 1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 0, 4, 0x3c, 0, 0x7d);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 4);
    D_put_tev_set(0, s->H.Mode | 0x10000);
    if (s->H.Mode & 0x40) {
      GXInitTexObjLOD(Gxt_page_tbl[no4]->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    } else {
      GXInitTexObjLOD(Gxt_page_tbl[no4]->obj, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    }
    Gxt_tex_set(Gxt_page_tbl[no4], q->clut, 0);
    if (s->H.Flag & 0xff) {
      D_put_blend_set(s->H.Flag & 0xff, -1);
    } else if (!(D_put_flg & DPUT_BLEND_SET)) {
      D_put_blend_set(0x26, 1);
    }
    PSMTXIdentity(m);
    PSMTXIdentity(m2);
    Mtx_trans_set(0.0f, 0.0f, (obj->Far - 1.0f) * -s->Scale + obj->Dist, m2);
    PSMTXConcat(obj->mV, m2, m);
    Mtx_trans_copy(m, m2);
    GXLoadPosMtxImm(m2, 0);
    GXSetCullMode(2);
    col4 = *(u32 *)&q->r0;
    GXBegin(0x80, 0, 4);
    GXPosition2s16(q->y0 << 5, q->x0 << 5);
    GXWGFifo.u32 = col4;
    GXTexCoord2f32(u0, v0);
    GXPosition2s16(q->y1 << 5, q->x1 << 5);
    GXWGFifo.u32 = col4;
    GXTexCoord2f32(u1, v1);
    GXPosition2s16(q->y3 << 5, q->x3 << 5);
    GXWGFifo.u32 = col4;
    GXTexCoord2f32(u3, v3);
    GXPosition2s16(q->y2 << 5, q->x2 << 5);
    GXWGFifo.u32 = col4;
    GXTexCoord2f32(u2, v2);
    GXSetCullMode(0);
    break;
  case 5:
    line = *(short **)&s->X;
    GXSetLineWidth(s->Scale, 5);
    D_put_tev_set(0, 0x1000f);
    if (s->H.Flag & 0xff) {
      D_put_blend_set(s->H.Flag & 0xff, -1);
    } else if (!(D_put_flg & DPUT_BLEND_SET)) {
      D_put_blend_set(0x26, 1);
    }
    PSMTXIdentity(m);
    PSMTXIdentity(m2);
    if (s->H.Flag & 0x4000) {
      z5 = -(obj->Far - 1.0f) + obj->Dist;
      Mtx_trans_set(0.0f, 0.0f, -z5, m2);
    } else {
      Mtx_trans_set(0.0f, 0.0f, 0.0f, m2);
    }
    PSMTXConcat(obj->mV, m2, m);
    Mtx_trans_copy(m, m2);
    GXLoadPosMtxImm(m2, 0);
    GXBegin(0xa8, 0, 2);
    GXPosition2s16(line[0] << 5, line[1] << 5);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition2s16(line[2] << 5, line[3] << 5);
    GXColor1u32(s->Rgba);
    GXTexCoord2f32(0.0f, 0.0f);
    break;
  case 6:
    t = *(SPRT **)&s->Wid;
    no6 = s->Tex & 0x1f;
    w6 = Gxt_page_tbl[no6]->w;
    h6 = Gxt_page_tbl[no6]->h;
    u0 = (f32)t->u0 / (f32)w6;
    v0 = (f32)t->v0 / (f32)h6;
    u1 = ((f32)t->u0 + (f32)t->w) / (f32)w6;
    v1 = (f32)t->v0 / (f32)h6;
    u2 = (f32)t->u0 / (f32)w6;
    v2 = ((f32)t->v0 + (f32)t->h) / (f32)h6;
    u3 = ((f32)t->u0 + (f32)t->w) / (f32)w6;
    v3 = ((f32)t->v0 + (f32)t->h) / (f32)h6;
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 0, 4, 0x3c, 0, 0x7d);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 4);
    D_put_tev_set(0, s->H.Mode | 0x10000);
    if (s->H.Mode & 0x40) {
      GXInitTexObjLOD(Gxt_page_tbl[no6]->obj, 0, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    } else {
      GXInitTexObjLOD(Gxt_page_tbl[no6]->obj, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    }
    Gxt_tex_set(Gxt_page_tbl[no6], t->clut | 0x8000, 0);
    if (s->H.Flag & 0xff) {
      D_put_blend_set(s->H.Flag & 0xff, -1);
    } else if (!(D_put_flg & DPUT_BLEND_SET)) {
      D_put_blend_set(0x26, 1);
    }
    PSMTXIdentity(m);
    PSMTXIdentity(m2);
    Mtx_trans_set(0.0f, 0.0f, (obj->Far - 1.0f) * -s->Scale + obj->Dist, m2);
    PSMTXConcat(obj->mV, m2, m);
    Mtx_trans_copy(m, m2);
    GXLoadPosMtxImm(m2, 0);
    col6 = *(u32 *)&t->r0;
    x0 = t->x0 << 6;
    y0 = t->y0 << 6;
    x1 = ((t->x0 + t->w) << 1) << 5;
    y1 = ((t->y0 + t->h) << 1) << 5;
    GXBegin(0x80, 0, 4);
    GXPosition2s16(x0, y0);
    GXWGFifo.u32 = col6;
    GXTexCoord2f32(u0, v0);
    GXPosition2s16(x1, y0);
    GXWGFifo.u32 = col6;
    GXTexCoord2f32(u1, v1);
    GXPosition2s16(x1, y1);
    GXWGFifo.u32 = col6;
    GXTexCoord2f32(u3, v3);
    GXPosition2s16(x0, y1);
    GXWGFifo.u32 = col6;
    GXTexCoord2f32(u2, v2);
    break;
  default:
    switch (s->H.Type) {
    default:
      break;
    }
    break;
  }
}

void D_put_text_layer_set(long id, long n, D_PUT_TEXT_NODE *p) {
  D_PUT_SPR_NODE *node;

  node = Node2_find(id);
  if (node == 0 || p == 0) {
    return;
  }
  if (n > 15) {
    n = 15;
  }
  node->Text_id[n] = p->Id;
}

void D_put_text_init(void) {
  pD_put_text = 0;
  D_put_text_list.Num = 0;
  D_put_text_list.Top = 0;
}

static inline D_PUT_TEXT_NODE *Node3_find(long id) {
  D_PUT_TEXT_NODE *p;

  for (p = D_put_text_list.Top; p != 0; p = p->Next) {
    if (p->Id == id) {
      return p;
    }
  }
  return 0;
}

void D_put_text_clear(long id) {
  pD_put_text = Node3_find(id);
  if (pD_put_text != 0) {
    pD_put_text->pCur = pD_put_text->pTop;
    pD_put_text->X = pD_put_text->Home_x;
    pD_put_text->Y = pD_put_text->Home_y;
    pD_put_text->pSave = 0;
    D_put_text_end();
  }
}

void D_put_text_reset(void) {
  long i;

  for (i = 0; i < D_put_text_list.Num; i++) {
    pD_put_text = Node3_find(i);
    if (pD_put_text != 0) {
      pD_put_text->pCur = pD_put_text->pTop;
      pD_put_text->X = pD_put_text->Home_x;
      pD_put_text->Y = pD_put_text->Home_y;
      pD_put_text->pSave = 0;
      D_put_text_end();
    }
  }
}

void D_put_text_select(long id) {
  D_PUT_TEXT_NODE *p;

  p = Node3_find(id);
  pD_put_text = p;
}

void D_put_text_end(void) {
  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    *pD_put_text->pCur = 0;
  }
}

static inline u8 *Put_be(u32 val, u8 n, u8 *dst) {
  long i;

  if (n > 4) {
    n = 4;
  }
  for (i = n - 1; i >= 0; i--) {
    dst[i] = val;
    val >>= 8;
  }
  return dst + n;
}

void D_put_text_str_set(u32 v) {
  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    *pD_put_text->pCur++ = 0x81;
    pD_put_text->pCur = Put_be(v, 4, pD_put_text->pCur);
    D_put_text_end();
  }
}

void D_put_text_print(char *str) {
  u8 *p;
  long len;

  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    len = strlen(str);
    *pD_put_text->pCur++ = 0x9d;
    p = pD_put_text->pCur;
    strcpy((char *)pD_put_text->pCur, str);
    pD_put_text->pCur += len + 1;
    str = (char *)p;
    *pD_put_text->pCur++ = 0x81;
    pD_put_text->pCur = Put_be((u32)str, 4, pD_put_text->pCur);
    D_put_text_end();
  }
}

void D_put_text_size_set(u8 a, u8 b) {
  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    *pD_put_text->pCur++ = 0x84;
    *pD_put_text->pCur++ = a;
    *pD_put_text->pCur++ = b;
    D_put_text_end();
  }
}

void D_put_text_rgba_set(u32 v) {
  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    *pD_put_text->pCur++ = 0x87;
    pD_put_text->pCur = Put_be(v, 4, pD_put_text->pCur);
    D_put_text_end();
  }
}

#ifndef DOL
void D_put_text_rgb_set(u8 a, u8 b, u8 c) {
  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    *pD_put_text->pCur++ = 0x88;
    *pD_put_text->pCur++ = a;
    *pD_put_text->pCur++ = b;
    *pD_put_text->pCur++ = c;
    D_put_text_end();
  }
}
#endif

void D_put_text_pos_set(short x, short y) {
  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    *pD_put_text->pCur++ = 0x8b;
    pD_put_text->pCur = Put_be(x, 2, pD_put_text->pCur);
    pD_put_text->pCur = Put_be(y, 2, pD_put_text->pCur);
    D_put_text_end();
  }
}

#ifndef DOL
void D_put_text_blend_set(u8 a) {
  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    *pD_put_text->pCur++ = 0x8e;
    *pD_put_text->pCur++ = a;
    D_put_text_end();
  }
}
#endif

void D_put_text_flg_and(u32 v) {
  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    *pD_put_text->pCur++ = 0x90;
    pD_put_text->pCur = Put_be(v, 4, pD_put_text->pCur);
    D_put_text_end();
  }
}

void D_put_text_flg_on(u32 v) {
  if (Sys_work.Frame_rest == 0 && pD_put_text != 0 && pD_put_text->pCur != 0) {
    *pD_put_text->pCur++ = 0x91;
    pD_put_text->pCur = Put_be(v, 4, pD_put_text->pCur);
    D_put_text_end();
  }
}

static inline u32 Get_be(u8 *src, u8 n) {
  long i;
  u32 v = 0;

  if (n > 4) {
    n = 4;
  }
  for (i = 0; i < n; i++) {
    if (i != 0) {
      v <<= 8;
    }
    v |= src[i];
  }
  return v;
}

static inline void Txt_size(s8 w, s8 h, s8 sp) {
  if (pD_put_text != 0) {
    if (pD_put_text->Attr != 0) {
      pD_put_text->Attr->X1 = pD_put_text->Attr->X2 = w;
      pD_put_text->Attr->Y2 = pD_put_text->Attr->Y3 = h;
    }
    pD_put_text->Cw = w;
    pD_put_text->Ch = h;
    pD_put_text->Cz = sp;
  }
}

static inline void Txt_size2(s8 w, s8 h) {
  if (pD_put_text != 0) {
    if (pD_put_text->Attr != 0) {
      pD_put_text->Attr->X1 = pD_put_text->Attr->X2 = w;
      pD_put_text->Attr->Y2 = pD_put_text->Attr->Y3 = h;
    }
    pD_put_text->Cw = w;
    pD_put_text->Ch = h;
  }
}

static inline void Txt_space(s8 sp) {
  if (pD_put_text != 0) {
    pD_put_text->Cz = sp;
  }
}

static inline void Txt_font_set(u8 n, D_TEX_LIST *list, u32 rgb, D_UV *uv) {
  u8 r;
  u8 g;
  u8 b;

  if (n >= 2) {
    n = 0;
  }
  r = (rgb >> 16) & 0xff;
  g = (rgb >> 8) & 0xff;
  b = rgb;
  D_put_font.Tex[n] = list;
  D_put_font.Cell[n].a = 0x80 / r;
  D_put_font.Cell[n].b = 0x80 / g;
  D_put_font.Cell[n].c = r;
  D_put_font.Cell[n].d = b;
  D_put_font.Kern[n] = uv;
}

static inline void Txt_color(u32 c) {
  if (pD_put_text != 0 && pD_put_text->Attr != 0) {
    pD_put_text->Attr->Rgba = c;
  }
}

static inline void Txt_rgb(u8 r, u8 g, u8 b) {
  u32 c;

  if (pD_put_text != 0 && pD_put_text->Attr != 0) {
    c = pD_put_text->Attr->Rgba;
    pD_put_text->Attr->Rgba = (c & 0xff) | ((b << 8) | ((r << 24) | (g << 16)));
  }
}

static inline void Txt_alpha(u8 a) {
  u32 c;

  if (pD_put_text != 0 && pD_put_text->Attr != 0) {
    c = pD_put_text->Attr->Rgba;
    pD_put_text->Attr->Rgba = (c & ~0xff) | a;
  }
}

static inline void Txt_font(u8 n) {
  if (pD_put_text != 0) {
    if (n >= 2) {
      n = 0;
    }
    pD_put_text->Font = n;
    D_put_tex_set(D_put_font.Tex[n], 0x10, pD_put_text->No, pD_put_text->Frame, pD_put_text->Pal);
    D_put_sysfont.pSheet = 0;
  }
}

static inline void Txt_blend(u8 mode) {
  D_put_blend_set(mode, 1);
}

static inline void Txt_flag_set(u32 flag) {
  if (pD_put_text != 0) {
    if (pD_put_text->Flag & 0x30) {
      pD_put_text->Flag = flag;
      if (!(pD_put_text->Flag & 0x30)) {
        Txt_font(pD_put_text->Font);
      }
    } else {
      pD_put_text->Flag = flag;
    }
  }
}

static inline void Txt_flag_and(u32 flag) {
  if (pD_put_text != 0) {
    if (pD_put_text->Flag & 0x30) {
      pD_put_text->Flag &= flag;
      if (!(pD_put_text->Flag & 0x30)) {
        Txt_font(pD_put_text->Font);
      }
    } else {
      pD_put_text->Flag &= flag;
    }
  }
}

static inline void Txt_flag_or(u32 flag) {
  if (pD_put_text != 0) {
    pD_put_text->Flag |= flag;
  }
}

static inline void Txt_frame(u8 no, u8 frame, u8 pal) {
  if (pD_put_text != 0) {
    pD_put_text->No = no;
    pD_put_text->Frame = frame;
    pD_put_text->Pal = pal;
  }
}

static inline void Spr_set12p(D_SPR *p, u16 v) {
  if (p != 0) {
    p->Tex = v;
  }
}

static inline void Spr_set_flagp(D_SPR *p, u16 v) {
  if (p != 0) {
    p->H.Flag = v;
  }
}

static inline void Spr_posp(D_SPR *p, short x, short y) {
  if (p != 0) {
    p->X = x;
    p->Y = y;
  }
}

static inline void Spr_rgbap(D_SPR *p, u32 rgba) {
  if (p != 0) {
    p->Rgba = rgba;
  }
}

static inline void Spr_sizep(D_SPR *p, short w, short h) {
  if (p != 0) {
    p->Wid = w;
    p->Hgt = h;
  }
}

static inline void Spr_attrp(D_SPR *p, u8 a, u8 b, u8 c) {
  if (p != 0) {
    p->Attr.b[1] = a;
    p->Attr.b[2] = b;
    p->Attr.b[3] = c;
  }
}

/* Runs one text command at cmd and returns the next one. */
u8 *D_put_text_cmd(D_PUT_TEXT_NODE *c, u8 *cmd, u8 a, SHI_CAMERA *obj) {
  u32 v0;
  u32 v1;
  u32 v2;
  u32 v3;
  long len;
  u8 *p;
  u8 *s;
  D_SPR *spr;

  if ((c->Flag & 0x30) && !(D_put_sysfont.Flag & (FONTF_LOAD | FONTF_INIT))) {
    if (c->Flag & 0x10) {
      D_put_sysfont_load(0);
    } else {
      D_put_sysfont_load(1);
    }
    func_163C54();
  }
  if ((c->Flag & 0x80) && (D_put_sysfont.Flag & (FONTF_LOAD | FONTF_INIT))) {
    if (D_put_sysfont_free() != 0) {
      c->Flag &= ~0x80;
    } else {
      c->Flag &= ~0xf0;
    }
  }
  switch (*cmd + a) {
  case 0x81:
    if (c->Flag & 0x30) {
      D_put_sysfont_draw(c, (u8 *)Get_be(cmd + 1, 4), obj);
    } else {
      D_put_text_draw(c, (u8 *)Get_be(cmd + 1, 4), obj);
    }
    cmd += 5;
    break;
  case 0x82:
    if (c->Flag & 0x30) {
      D_put_sysfont_draw(c, cmd + 2, obj);
    } else {
      D_put_text_draw(c, cmd + 2, obj);
    }
    cmd += cmd[1] + 3;
    break;
  case 0x83:
    Txt_size(cmd[1], cmd[2], cmd[3]);
    cmd += 4;
    break;
  case 0x84:
    Txt_size2(cmd[1], cmd[2]);
    cmd += 3;
    break;
  case 0x85:
    Txt_space(cmd[1]);
    cmd += 2;
    break;
  case 0x86:
    Txt_font_set(cmd[1], (D_TEX_LIST *)Get_be(cmd + 2, 4), cmd[6], (D_UV *)Get_be(cmd + 10, 4));
    cmd += 14;
    break;
  case 0x87:
    Txt_color(Get_be(cmd + 1, 4));
    cmd += 5;
    break;
  case 0x88:
    Txt_rgb(cmd[1], cmd[2], cmd[3]);
    cmd += 4;
    break;
  case 0x89:
    Txt_alpha(cmd[1]);
    cmd += 2;
    break;
  case 0x8a:
    Txt_font(cmd[1]);
    cmd += 2;
    break;
  case 0x8b:
    c->Home_x = c->X = (short)Get_be(cmd + 1, 2);
    c->Home_y = c->Y = (short)Get_be(cmd + 3, 2);
    cmd += 5;
    break;
  case 0x8c:
    c->X += *(s8 *)(cmd + 1);
    cmd += 2;
    break;
  case 0x8d:
    c->Y += *(s8 *)(cmd + 1);
    cmd += 2;
    break;
  case 0x8e:
    Txt_blend(cmd[1]);
    cmd += 2;
    break;
  case 0x8f:
    Txt_flag_set(Get_be(cmd + 1, 4));
    cmd += 5;
    break;
  case 0x90:
    Txt_flag_and(Get_be(cmd + 1, 4));
    cmd += 5;
    break;
  case 0x91:
    Txt_flag_or(Get_be(cmd + 1, 4));
    cmd += 5;
    break;
  case 0x92:
    Txt_frame(cmd[1], cmd[2], cmd[3]);
    Txt_font(c->Font);
    cmd += 4;
    break;
  case 0x93:
    D_put_cam_view_set(obj, obj->Ofs_x + (short)Get_be(cmd + 1, 2), obj->Ofs_x + (short)Get_be(cmd + 3, 2),
                obj->Ofs_y + (short)Get_be(cmd + 5, 2), obj->Ofs_y + (short)Get_be(cmd + 7, 2));
    cmd += 9;
    break;
  case 0x94:
    D_put_cam_ofs_set(obj, Get_be(cmd + 1, 2), Get_be(cmd + 3, 2));
    cmd += 5;
    break;
  case 0x95:
    D_put_cam_flg_set(obj, Get_be(cmd + 1, 4));
    cmd += 5;
    break;
  case 0x96:
    D_put_cam_flg_on(obj, Get_be(cmd + 1, 4));
    cmd += 5;
    break;
  case 0x97:
    D_put_cam_flg_and(obj, Get_be(cmd + 1, 4));
    cmd += 5;
    break;
  case 0x98:
    D_put_viewport_set(Get_be(cmd + 1, 2), Get_be(cmd + 3, 2), Get_be(cmd + 5, 2), Get_be(cmd + 7, 2));
    cmd += 9;
    break;
  case 0x99:
    D_put_scissor_set(Get_be(cmd + 1, 2), Get_be(cmd + 3, 2), Get_be(cmd + 5, 2), Get_be(cmd + 7, 2));
    cmd += 9;
    break;
  case 0x9a:
    p = cmd + 5;
    Put_be((u32)c->pSave, 4, p + 0x10);
    c->pSave = p;
    p = Put_be(*(u32 *)&c->X, 4, p);
    p = Put_be(*(u32 *)&c->Y, 4, p);
    p = Put_be(*(u32 *)&c->Home_x, 4, p);
    p = Put_be(*(u32 *)&c->Home_y, 4, p);
    c->Home_x = c->X = (short)Get_be(cmd + 1, 2);
    c->Home_y = c->Y = (short)Get_be(cmd + 3, 2);
    cmd += 0x19;
    break;
  case 0x9b:
    if (c->pSave != 0) {
      s = c->pSave;
      v0 = Get_be(s, 4);
      v1 = Get_be(s + 4, 4);
      v2 = Get_be(s + 8, 4);
      v3 = Get_be(s + 12, 4);
      c->X = *(f32 *)&v0;
      c->Y = *(f32 *)&v1;
      c->Home_x = *(f32 *)&v2;
      c->Home_y = *(f32 *)&v3;
      c->pSave = (u8 *)Get_be(s + 0x10, 4);
    }
    cmd += 1;
    break;
  case 0x9c:
    spr = Heap_get(0x30);
    spr->H.Next = 0;
    spr->H.Type = 0;
    spr->H.Mode = 0;
    spr->Z = 0;
    spr->Uv = 0;
    spr->Scale = 1.0f;
    spr->Rot_x = 0.0f;
    spr->Rot_y = 0.0f;
    spr->Rot_z = 0.0f;
    Spr_set12p(spr, Get_be(cmd + 1, 2));
    Spr_set_flagp(spr, 0);
    Spr_posp(spr, Get_be(cmd + 3, 2), Get_be(cmd + 5, 2));
    Spr_rgbap(spr, Get_be(cmd + 7, 4));
    Spr_sizep(spr, Get_be(cmd + 11, 2), Get_be(cmd + 13, 2));
    Spr_attrp(spr, cmd[15], cmd[16], cmd[17]);
    D_put_vtx_desc_set(0, (VTX_DESC *)D_put_spr_vtx_desc);
    D_put_spr_draw(spr, obj);
    D_put_vtx_desc_set(0, c->Desc);
    Txt_font(c->Font);
    cmd += 0x12;
    break;
  case 0x9d:
    len = (long)strlen((char *)(cmd + 1));
    cmd += len + 2;
    break;
  case 0x9e:
    c->X = (short)Get_be(cmd + 1, 2);
    cmd += 3;
    break;
  case 0x9f:
    c->Y = (short)Get_be(cmd + 1, 2);
    cmd += 3;
    break;
  default:
    cmd += 1;
    break;
  case 0:
    break;
  }
  return cmd;
}

/* D_PUT_ATTR as the vertex loop reads it. */
typedef struct D_PUT_VTX {
  struct {
    char x, y;
  } Pos[4];    /* 0x00 */
  u32 Col;     /* 0x08 */
  struct {
    char s, t;
  } Uv[4];     /* 0x0C */
} D_PUT_VTX;

static inline void GXPosition2s8(s8 x, s8 y) {
  GXWGFifo.s8 = x;
  GXWGFifo.s8 = y;
}

void D_put_text_draw(D_PUT_TEXT_NODE *c, u8 *str, SHI_CAMERA *obj) {
  Mtx m;
  f32 out[2];
  u8 ch;
  u16 code;
  u8 first;
  u8 row;
  u8 col;
  short sw;
  D_PUT_VTX *a;
  long i;

  Mtx_copy(obj->mV, m);
  first = 1;
  for (; (ch = *str) != 0; str++) {
    if (ch == 0xa5) {
      ch = 0x7f;
    }
    if (ch >= 0x80) {
      break;
    }
    if ((c->Flag & 2) && first) {
      c->X = D_put_text_center((char *)str, (D_PUT_TATTR *)&c->Flag, out);
      first = 0;
    }
    switch (ch) {
    case 10:
    case 13:
      c->X = c->Home_x;
      c->Y += c->Ch;
      first = 1;
      break;
    default:
      code = ((u16 *)D_put_font_code_tbl)[ch - 0x20];
      if (ch > 0x20) {
        if (pD_put_text != 0 && pD_put_text->Attr != 0) {
          if (D_put_font.Cell[pD_put_text->Font].d != 0) {
            pD_put_text->Attr->Uv[0][1] = pD_put_text->Attr->Uv[1][1] = pD_put_text->Attr->Uv[0][0] =
              pD_put_text->Attr->Uv[3][0] = 0;
            pD_put_text->Attr->Uv[2][1] = pD_put_text->Attr->Uv[3][1] = pD_put_text->Attr->Uv[1][0] =
              pD_put_text->Attr->Uv[2][0] = 0x80;
            D_put_tex_set(D_put_font.Tex[pD_put_text->Font], 0x10, pD_put_text->No, (u8)code,
                        pD_put_text->Pal);
          } else {
            col = (u8)code % D_put_font.Cell[pD_put_text->Font].c;
            row = (u8)code / D_put_font.Cell[pD_put_text->Font].c;
            pD_put_text->Attr->Uv[0][0] = pD_put_text->Attr->Uv[3][0] =
              col * D_put_font.Cell[pD_put_text->Font].a;
            pD_put_text->Attr->Uv[1][0] = pD_put_text->Attr->Uv[2][0] =
              (col + 1) * D_put_font.Cell[pD_put_text->Font].a;
            pD_put_text->Attr->Uv[0][1] = pD_put_text->Attr->Uv[1][1] =
              row * D_put_font.Cell[pD_put_text->Font].b;
            pD_put_text->Attr->Uv[2][1] = pD_put_text->Attr->Uv[3][1] =
              (row + 1) * D_put_font.Cell[pD_put_text->Font].b;
          }
        }
        if ((c->Flag & 1) && D_put_font.Kern[c->Font] != 0) {
          c->X -= c->Cw * D_put_font.Kern[c->Font][(code >> 8) & 0xff].u;
        }
        m[0][3] = c->X;
        m[1][3] = c->Y;
        m[2][3] = c->Cz - obj->Dist;
        GXLoadPosMtxImm(m, 0);
        a = (D_PUT_VTX *)c->Attr;
        GXBegin(0x80, 0, 4);
        for (i = 0; i < 4; i++) {
          GXPosition2s8(a->Pos[i].x, a->Pos[i].y);
          GXColor1u32(a->Col);
          GXTexCoord2u8(a->Uv[i].s, a->Uv[i].t);
        }
      }
      if ((c->Flag & 1) && D_put_font.Kern[c->Font] != 0) {
        c->X += c->Cw * D_put_font.Kern[c->Font][(code >> 8) & 0xff].v;
      } else {
        c->X += c->Cw;
      }
      break;
    case 0x20:
      if (c->Flag & 1) {
        sw = 0.5f * c->Cw;
        c->X += sw;
      } else {
        c->X += c->Cw;
      }
      break;
    }
  }
}

f32 D_put_text_center(char *str, D_PUT_TATTR *src, f32 *out) {
  D_PUT_TEXT_NODE w;
  D_PUT_TEXT_NODE *p = &w;
  u8 c;
  long cont;
  u16 code;
  D_PUT_TEXT_NODE *save;
  short sp;
  f32 maxx;
  f32 maxy;

  p->Buf = 0;
  p->Size = 0;
  p->Flag = src->Flag;
  maxx = maxy = p->X = p->Y = p->Home_x = p->Home_y = 0.0f;
  p->pSave = 0;
  p->Attr = 0;
  p->Desc = 0;
  p->pTop = 0;
  p->pCur = 0;
  p->Cw = src->Cw;
  p->Ch = src->Ch;
  p->Cz = 0;
  p->Font = src->Font;
  cont = 1;
  save = pD_put_text;
  pD_put_text = p;
  for (; (c = *str) != 0 && cont; str++) {
    if (maxx < p->X) {
      maxx = p->X;
    }
    if (c == 0xa5) {
      c = 0x7f;
    }
    if (c >= 0x80) {
      break;
    }
    switch (c) {
    case 10:
    case 13:
      p->X = p->Home_x;
      p->Y += p->Ch;
      if (maxy < p->Y) {
        maxy = p->Y;
      }
      cont = 0;
      break;
    default:
      code = ((u16 *)D_put_font_code_tbl)[c - 0x20];
      if (c > 0x20 && (p->Flag & 1) && D_put_font.Kern[p->Font] != 0) {
        p->X -= p->Cw * D_put_font.Kern[p->Font][(code >> 8) & 0xff].u;
      }
      if ((p->Flag & 1) && D_put_font.Kern[p->Font] != 0) {
        p->X += p->Cw * D_put_font.Kern[p->Font][(code >> 8) & 0xff].v;
      } else {
        p->X += p->Cw;
      }
      break;
    case 0x20:
      if (p->Flag & 1) {
        sp = 0.5f * p->Cw;
        p->X += sp;
      } else {
        p->X += p->Cw;
      }
      break;
    }
  }
  if (maxx < p->X) {
    maxx = p->X;
  }
  pD_put_text = save;
  out[0] = maxx;
  out[1] = maxy;
  return (src->W - maxx) / 2;
}

static inline void Attr_default(void) {
  if (pD_put_text != 0) {
    if (pD_put_text->Attr != 0) {
      pD_put_text->Attr->X1 = pD_put_text->Attr->X2 = 0x10;
      pD_put_text->Attr->Y2 = pD_put_text->Attr->Y3 = 0x10;
    }
    pD_put_text->Cw = 0x10;
    pD_put_text->Ch = 0x10;
    pD_put_text->Cz = 0;
  }
}

static inline void Attr_color(u32 c) {
  if (pD_put_text != 0 && pD_put_text->Attr != 0) {
    pD_put_text->Attr->Rgba = c;
  }
}

static inline void Node3_add(D_PUT_TEXT_NODE *n) {
  D_PUT_TEXT_NODE *p;

  if (n != 0) {
    if (D_put_text_list.Top == 0) {
      D_put_text_list.Top = n;
    } else {
      for (p = D_put_text_list.Top; p->Next != 0; p = p->Next) {
      }
      p->Next = n;
    }
    n->Id = D_put_text_list.Num;
    n->Next = 0;
    D_put_text_list.Num++;
  }
}

D_PUT_TEXT_NODE *D_put_text_new(ulong size) {
  D_PUT_TEXT_NODE *p;

  p = Sys_heap_alloc(&Sys_heap, 0x44);
  if (p != 0) {
    if (size != 0) {
      p->Buf = Sys_heap_alloc(&Sys_heap, size);
      p->Size = size;
      p->pTop = p->Buf;
      p->pCur = p->pTop;
      memset(p->pCur, 0, size);
    } else {
      p->Buf = p->pTop = p->pCur = 0;
      p->Size = 0;
    }
    p->Desc = D_put_text_vtx_desc;
    p->Attr = (D_PUT_ATTR *)D_put_text_attr_def;
    p->Flag = 0;
    p->W = 0x280;
    p->H = 0x1e0;
    p->Font = 0;
    p->No = p->Frame = p->Pal = 0;
    p->X = p->Y = p->Home_x = p->Home_y = 0.0f;
    p->pSave = 0;
    Attr_default();
    Attr_color(-1);
    Node3_add(p);
  }
  return p;
}

static inline void Node3_remove(D_PUT_TEXT_NODE *n) {
  D_PUT_TEXT_NODE *p = D_put_text_list.Top;

  if (n != 0) {
    if (p == n) {
      D_put_text_list.Top = p->Next;
    } else {
      while (p->Next != n) {
        p = p->Next;
      }
      p->Next = n->Next;
    }
  }
}

void D_put_text_exit(void) {
  D_PUT_TEXT_NODE *p;

  pD_put_text = D_put_text_list.Top;
  while (pD_put_text != 0) {
    p = pD_put_text;
    pD_put_text = pD_put_text->Next;
    if (p->Buf != 0) {
      Sys_heap_free(&Sys_heap, p->Buf);
    }
    Node3_remove(p);
    Sys_heap_free(&Sys_heap, p);
  }
}

static inline void Vtx_desc_set(long fmt, VTX_DESC *desc) {
  VTX_DESC *p;

  p = p;

  if (desc != 0) {
    GXSetCullMode(0);
    GXClearVtxDesc();
    for (p = desc; p->attr != 0xff; p++) {
      GXSetVtxDesc(p->attr, p->type);
      GXSetVtxAttrFmt(fmt, p->attr, p->cnt, p->comp, p->frac);
      if (p->type != 1) {
        GXSetArray(p->attr, p->array, p->stride);
      }
    }
  }
}

void D_put_layer_draw(D_PUT_SPR_NODE *n) {
  SHI_CAMERA *obj = pCam_now;
  ulong i;
  D_PUT_TEXT_NODE *c;
  D_SPR *s;
  u8 *cmd;
  u8 font;

  if (n->Obj != 0) {
    obj = n->Obj;
  }
  if (obj != 0 && !(obj->Flg & 1)) {
    Camera_ortho_set(obj);
    Vtx_desc_set(0, D_put_spr_vtx_desc);
    GXSetCurrentMtx(0);
    for (i = 0; i < 16; i++) {
      for (s = n->Head[i]; s != 0; s = (D_SPR *)s->H.Next) {
        D_put_spr_draw(s, obj);
      }
      if (n->Text_id[i] >= 0) {
        c = Node3_find(n->Text_id[i]);
        cmd = c->pTop;
        if (cmd != 0) {
          D_put_vtx_desc_set(0, c->Desc);
          GXSetCurrentMtx(0);
          font = c->Font;
          if (pD_put_text != 0) {
            if (font >= 2) {
              font = 0;
            }
            pD_put_text->Font = font;
            D_put_tex_set(D_put_font.Tex[font], 0x10, pD_put_text->No, pD_put_text->Frame,
                        pD_put_text->Pal);
            D_put_sysfont.pSheet = 0;
          }
          D_put_blend_set(0x26, 1);
          while (*cmd != 0) {
            cmd = D_put_text_cmd(c, cmd, 0, obj);
          }
        }
        Vtx_desc_set(0, D_put_spr_vtx_desc);
      }
      if (n->Efb_layer >= 0 && i == n->Efb_layer) {
        D_put_efb_ctr(7);
        D_put_efb_ctr(9);
      }
      D_put_flg &= ~(DPUT_BLEND_SET | DPUT_TEV_SET);
      if (D_put_flg & DPUT_SWAP) {
        GXSetTevSwapModeTable(0, 0, 1, 2, 3);
        GXSetTevSwapMode(0, 0, 0);
        D_put_flg &= ~DPUT_SWAP;
      }
      if (D_put_flg & DPUT_INDIRECT) {
        GXSetTevDirect(0);
        D_put_flg &= ~DPUT_INDIRECT;
      }
    }
    HSD_StateInvalidate(-1);
    Camera_ortho_set(pCam_now);
  }
}

static inline void Node2_add(D_PUT_SPR_NODE *n) {
  D_PUT_SPR_NODE *p;

  if (n != 0) {
    if (D_put_spr_list.Top == 0) {
      D_put_spr_list.Top = n;
    } else {
      for (p = D_put_spr_list.Top; p->Next != 0; p = p->Next) {
      }
      p->Next = n;
    }
    n->Id = D_put_spr_list.Num;
    n->Next = 0;
    D_put_spr_list.Num++;
  }
}

static inline void Node2_remove(D_PUT_SPR_NODE *n) {
  D_PUT_SPR_NODE *p = D_put_spr_list.Top;

  if (n != 0) {
    if (p == n) {
      D_put_spr_list.Top = p->Next;
    } else {
      while (p->Next != n) {
        p = p->Next;
      }
      p->Next = n->Next;
    }
  }
}

long D_put_spr_task(D_PUT_TASK2 *t, ulong mode) {
  if (mode != 0) {
    if (mode & 1) {
      t->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (t->Routine) {
  case 0:
    Node2_add(&t->Node);
    t->Routine++;
    break;
  case 1:
    if (D_put_flg & DPUT_SPR) {
      if (t->Cam_no >= 0) {
        t->Node.Obj = D_put_cam2d_get(t->Cam_no);
        if (t->Node.Obj != 0) {
          t->Cam_no = -1;
        }
      }
      D_put_layer_draw(&t->Node);
    }
    break;
  case 0xf0:
    t->Routine = 0xf1;
  case 0xf1:
    Node2_remove(&t->Node);
    Sys_task_del(t);
    break;
  }
  return 0;
}

static inline void Node2_init(D_PUT_SPR_NODE *n) {
  long i;

  n->unk8 = 0;
  n->Obj = 0;
  n->Efb_layer = -1;
  for (i = 0; i < 16; i++) {
    n->Head[i] = 0;
    n->Tail[i] = 0;
    n->Text_id[i] = -1;
  }
}

void D_put_spr_task_set(long id, long b) {
  D_PUT_TASK2 *t;

  t = Sys_task_add_top(id, D_put_spr_task, 0xfc);
  if (t != 0) {
    t->Routine = 0;
    t->unk4 = 0;
    t->Cam_no = b;
    Node2_init(&t->Node);
    Sys_task_call(t);
  }
}

void D_put_cam_flg_set(SHI_CAMERA *p, long v) {
  p->Flg = (u16)v;
}

void D_put_cam_flg_on(SHI_CAMERA *p, long v) {
  p->Flg = (u16)(p->Flg | v);
}

void D_put_cam_flg_and(SHI_CAMERA *p, long v) {
  p->Flg = (u16)(p->Flg & v);
}

void D_put_cam_ofs_set(SHI_CAMERA *p, short x, short y) {
  p->Ofs_x = x;
  p->Ofs_y = y;
}

void D_put_cam_view_set(SHI_CAMERA *v, short x0, short x1, short y0, short y1) {
  v->View[2] = y0;
  v->View[3] = y1 - y0;
  v->View[0] = x0;
  v->View[1] = x1 - x0;
  v->Scissor[2] = y0;
  v->Scissor[3] = y1;
  v->Scissor[0] = x0;
  v->Scissor[1] = x1;
}

void D_put_viewport_set(short x0, short x1, short y0, short y1) {
  f32 top;
  f32 left;
  f32 w;
  f32 h;
  f32 sx;
  f32 sy;
  f32 bottom;
  f32 right;
  GXRenderModeObj *rm = (GXRenderModeObj *)&HSD_VIData;

  sx = (f32)rm->fbWidth / (f32)rm->viWidth;
  sy = (f32)rm->efbHeight / (f32)rm->viHeight;
  left = x0 * sx;
  right = x1 * sx;
  top = y0 * sy;
  bottom = y1 * sy;
  w = right - left;
  h = bottom - top;
  if (rm->field_rendering) {
    GXSetViewportJitter(left, top, w, h, 0.0f, 1.0f, VIGetNextField());
  } else {
    GXSetViewport(left, top, w, h, 0.0f, 1.0f);
  }
}

void D_put_scissor_set(short x0, short w, short y0, short h) {
  f32 sx;
  f32 sy;
  f32 top;
  f32 bottom;
  f32 left;
  f32 right;
  GXRenderModeObj *rm;

  if (w == 0) {
    GXSetScissor(D_put_scissor_x, D_put_scissor_y, D_put_scissor_w, D_put_scissor_h);
    return;
  }
  rm = (GXRenderModeObj *)&HSD_VIData;
  sx = (f32)rm->fbWidth / (f32)rm->viWidth;
  sy = (f32)rm->efbHeight / (f32)rm->viHeight;
  left = x0 * sx;
  right = w * sx;
  top = y0 * sy;
  bottom = h * sy;
  GXGetScissor(&D_put_scissor_x, &D_put_scissor_y, &D_put_scissor_w, &D_put_scissor_h);
  GXSetScissor(left, top, right, bottom);
}

void D_put_sysfont_init(D_PUT_FONT *p) {
  p->Flag = 0;
  p->Font = 0;
  p->Tex = 0;
  p->Tex_size = 0;
  p->Sheet_size = 0;
  p->pSheet = 0;
}

void D_put_sysfont_flg_on(u32 m) {
  m &= ~0x3f;
  D_put_sysfont.Flag |= m;
}

void D_put_sysfont_flg_and(u32 m) {
  m |= 0x3f;
  D_put_sysfont.Flag &= m;
}

void D_put_sysfont_load(long mode) {
  long ansi;
  void *tmp;

  D_put_sysfont_free();
  if (!(D_put_sysfont.Flag & (FONTF_LOAD | FONTF_INIT))) {
    D_put_sysfont.Flag &= ~0xf;
    D_put_sysfont.Flag |= mode;
    if (mode != 0) {
      D_put_sysfont.Flag |= FONTF_LOAD;
      if (OSGetFontEncode() == 1) {
        D_put_sysfont.Font = Sys_heap_alloc_end(&Sys_heap, 0x90ee4);
        tmp = Sys_heap_alloc_end(&Sys_heap, 0x4d000);
        ansi = 0;
      } else {
        D_put_sysfont.Font = Sys_heap_alloc_end(&Sys_heap, 0x10120);
        tmp = Sys_heap_alloc_end(&Sys_heap, 0x3000);
        ansi = 1;
      }
      if (D_put_sysfont.Font != 0 && tmp != 0) {
        OSLoadFont(D_put_sysfont.Font, tmp);
        D_put_sysfont.Sheet_size = (D_put_sysfont.Font->cellWidth / 2) * D_put_sysfont.Font->cellHeight;
        D_put_sysfont.Tex_size = D_put_sysfont.Sheet_size << 8;
        D_put_sysfont.Tex = Sys_heap_alloc_end(&Sys_heap, D_put_sysfont.Tex_size);
        if (D_put_sysfont.Tex == 0) {
          Sys_heap_free(&Sys_heap, D_put_sysfont.Font);
          D_put_sysfont.Font = 0;
        } else if (ansi == 0) {
          DCStoreRange(D_put_sysfont.Tex, D_put_sysfont.Tex_size);
        } else {
          DCStoreRange(D_put_sysfont.Tex, D_put_sysfont.Tex_size);
        }
      } else {
        D_put_sysfont.Flag &= ~FONTF_LOAD;
      }
      if (tmp == 0) {
        if (D_put_sysfont.Font != 0) {
          Sys_heap_free(&Sys_heap, D_put_sysfont.Font);
          D_put_sysfont.Font = 0;
        }
        D_put_sysfont.Flag &= ~FONTF_LOAD;
      } else {
        Sys_heap_free(&Sys_heap, tmp);
      }
    } else {
      D_put_sysfont.Tex = 0;
      D_put_sysfont.Flag |= FONTF_INIT;
      if (OSGetFontEncode() == 1) {
        D_put_sysfont.Font = Sys_heap_alloc_end(&Sys_heap, 0x120f00);
        ansi = 0;
      } else {
        D_put_sysfont.Font = Sys_heap_alloc_end(&Sys_heap, 0x20120);
        ansi = 1;
      }
      if (D_put_sysfont.Font != 0) {
        if (OSInitFont(D_put_sysfont.Font) == 0) {
          Sys_heap_free(&Sys_heap, D_put_sysfont.Font);
          D_put_sysfont.Font = 0;
        } else if (ansi == 0) {
          DCStoreRange(D_put_sysfont.Font, 0x120f00);
        } else {
          DCStoreRange(D_put_sysfont.Font, 0x20120);
        }
      } else {
        D_put_sysfont.Flag &= ~FONTF_INIT;
      }
    }
  }
}

void func_163C54(void) {
}

long D_put_sysfont_free(void) {
  if (!(D_put_sysfont.Flag & FONTF_KEEP)) {
    if (D_put_sysfont.Font != 0) {
      Sys_heap_free(&Sys_heap, D_put_sysfont.Font);
      D_put_sysfont.Font = 0;
    }
    if (D_put_sysfont.Tex != 0) {
      Sys_heap_free(&Sys_heap, D_put_sysfont.Tex);
      D_put_sysfont.Tex = 0;
    }
    D_put_sysfont.Flag &= ~(FONTF_LOAD | FONTF_INIT);
    return 0;
  }
  return 1;
}

typedef struct D_UV8 {
  char s, t;
} D_UV8;

D_UV8 D_put_sysfont_uv[4] = {{0, 0}, {0x80, 0}, {0x80, 0x80}, {0, 0x80}};

void D_put_sysfont_draw(D_PUT_TEXT_NODE *c, u8 *str, SHI_CAMERA *obj) {
  Mtx m;
  Mtx tm1;
  Mtx tm2;
  GXTexObj tex1;
  GXTexObj tex2;
  f32 out[2];
  D_UV8 uvbuf[4];
  long width;
  void *image;
  long x;
  long y;
  u8 ch;
  u8 first;
  void *img;
  void *sheet;
  D_UV8 *uv;
  short sw;
  D_PUT_VTX *a;
  long i;
  f32 scale;
  f32 fx;
  f32 fy;
  f32 fw;
  f32 fh;

  if (D_put_sysfont.Font == 0) {
    return;
  }
  GXSetCurrentMtx(0);
  Mtx_copy(obj->mV, m);
  first = 1;
  scale = (f32)c->Cw / (f32)D_put_sysfont.Font->width;
  while ((ch = *str) != 0) {
    if ((c->Flag & 2) && first) {
      c->X = D_put_sysfont_center((char *)str, (D_PUT_TATTR *)&c->Flag, out);
      first = 0;
    }
    switch (ch) {
    case 10:
    case 13:
      c->X = c->Home_x;
      c->Y += c->Ch;
      first = 1;
      str++;
      break;
    default:
      m[0][3] = c->X;
      m[1][3] = c->Y;
      m[2][3] = c->Cz - obj->Dist;
      GXLoadPosMtxImm(m, 0);
      if (D_put_sysfont.Flag & 0xf) {
        if (D_put_sysfont.Tex != 0) {
          memset((u8 *)D_put_sysfont.Tex + D_put_sysfont.Sheet_size * (u8)D_put_sysfont_no[0], 0,
                 D_put_sysfont.Sheet_size);
          str = (u8 *)OSGetFontTexel(
              (char *)str, (u8 *)D_put_sysfont.Tex + D_put_sysfont.Sheet_size * (u8)D_put_sysfont_no[0], 0, 6,
              &width);
          img = (u8 *)D_put_sysfont.Tex + D_put_sysfont.Sheet_size * (u8)D_put_sysfont_no[0];
          if (D_put_sysfont.Font != 0) {
            GXSetNumTexGens(1);
            PSMTXIdentity(tm1);
            GXLoadTexMtxImm(tm1, 0x1e, 1);
            GXSetTexCoordGen2(0, 1, 4, 0x1e, 0, 0x7d);
            GXInitTexObj(&tex1, img, D_put_sysfont.Font->cellWidth, D_put_sysfont.Font->cellHeight,
                         D_put_sysfont.Font->sheetFormat, 0, 0, 0);
            GXInitTexObjLOD(&tex1, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            GXLoadTexObj(&tex1, 0);
            GXSetNumTevStages(1);
            GXSetTevOrder(0, 0, 0, 4);
            D_put_tev_set(0, 0x10000);
          } else {
            GXSetNumTexGens(0);
            GXSetNumTevStages(1);
            GXSetTevOrder(0, 0xff, 0xff, 4);
            D_put_tev_set(0, 0xf);
          }
          DCFlushRange((u8 *)D_put_sysfont.Tex + D_put_sysfont.Sheet_size * (u8)D_put_sysfont_no[0],
                       D_put_sysfont.Sheet_size);
          D_put_sysfont_no[0]++;
          uv = 0;
        }
      } else {
        str = (u8 *)OSGetFontTexture((char *)str, &image, &x, &y, &width);
        fx = 128.0f * (x / (f32)D_put_sysfont.Font->sheetWidth);
        fy = 128.0f * (y / (f32)D_put_sysfont.Font->sheetHeight);
        fw = 128.0f * (D_put_sysfont.Font->cellWidth / (f32)D_put_sysfont.Font->sheetWidth);
        fh = 128.0f * (D_put_sysfont.Font->cellHeight / (f32)D_put_sysfont.Font->sheetHeight);
        uvbuf[0].s = fx;
        uvbuf[0].t = fy;
        uvbuf[1].s = fx + fw;
        uvbuf[1].t = fy;
        uvbuf[2].s = fx + fw;
        uvbuf[2].t = fy + fh;
        uvbuf[3].s = fx;
        uvbuf[3].t = fy + fh;
        sheet = image;
        if (D_put_sysfont.pSheet != sheet) {
          D_put_sysfont.pSheet = sheet;
          if (D_put_sysfont.Font != 0) {
            GXSetNumTexGens(1);
            PSMTXIdentity(tm2);
            GXLoadTexMtxImm(tm2, 0x1e, 1);
            GXSetTexCoordGen2(0, 1, 4, 0x1e, 0, 0x7d);
            GXInitTexObj(&tex2, sheet, D_put_sysfont.Font->sheetWidth, D_put_sysfont.Font->sheetHeight,
                         D_put_sysfont.Font->sheetFormat, 0, 0, 0);
            GXInitTexObjLOD(&tex2, 5, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
            GXLoadTexObj(&tex2, 0);
            GXSetNumTevStages(1);
            GXSetTevOrder(0, 0, 0, 4);
            D_put_tev_set(0, 0x10000);
          } else {
            GXSetNumTexGens(0);
            GXSetNumTevStages(1);
            GXSetTevOrder(0, 0xff, 0xff, 4);
            D_put_tev_set(0, 0xf);
          }
        }
        uv = uvbuf;
      }
      a = (D_PUT_VTX *)c->Attr;
      GXBegin(0x80, 0, 4);
      for (i = 0; i < 4; i++) {
        GXPosition2s8(a->Pos[i].x, a->Pos[i].y);
        GXColor1u32(a->Col);
        if (D_put_sysfont.Flag & 0xf) {
          GXTexCoord2u8(D_put_sysfont_uv[i].s, D_put_sysfont_uv[i].t);
        } else {
          GXTexCoord2u8(uv[i].s, uv[i].t);
        }
      }
      if (c->Flag & 1) {
        sw = width * scale;
      } else {
        sw = c->Cw;
      }
      c->X += sw;
      break;
    case 0x20:
      if (c->Flag & 1) {
        sw = 10.0f * scale;
      } else {
        sw = c->Cw;
      }
      c->X += sw;
      str++;
      break;
    }
  }
}

f32 D_put_sysfont_center(char *str, D_PUT_TATTR *src, f32 *out) {
  D_PUT_TEXT_NODE w;
  D_PUT_TEXT_NODE *p;
  short sw;
  u8 c;
  long cont;
  D_PUT_TEXT_NODE *save;
  long width;
  f32 maxx;
  f32 maxy;
  f32 scale;

  if (D_put_sysfont.Font == 0) {
    return 0.0f;
  }
  p = &w;
  p->Buf = 0;
  p->Size = 0;
  p->Flag = src->Flag;
  maxx = maxy = p->X = p->Y = p->Home_x = p->Home_y = 0.0f;
  p->pSave = 0;
  p->Attr = 0;
  p->Desc = 0;
  p->pTop = 0;
  p->pCur = 0;
  p->Cw = src->Cw;
  p->Ch = src->Ch;
  p->Cz = 0;
  p->Font = 0;
  cont = 1;
  save = pD_put_text;
  pD_put_text = p;
  scale = (f32)p->Cw / (f32)D_put_sysfont.Font->width;
  while ((c = *str) != 0 && cont) {
    if (maxx < p->X) {
      maxx = p->X;
    }
    switch (c) {
    case 10:
    case 13:
      p->X = p->Home_x;
      p->Y += p->Ch;
      if (maxy < p->Y) {
        maxy = p->Y;
      }
      cont = 0;
      str++;
      break;
    default:
      str = OSGetFontWidth(str, &width);
      if (p->Flag & 1) {
        sw = width * scale;
      } else {
        sw = p->Cw;
      }
      p->X += sw;
      break;
    case 0x20:
      if (p->Flag & 1) {
        sw = 10.0f * scale;
      } else {
        sw = p->Cw;
      }
      p->X += sw;
      str++;
      break;
    }
  }
  if (maxx < p->X) {
    maxx = p->X;
  }
  pD_put_text = save;
  out[0] = maxx;
  out[1] = maxy;
  return (src->W - maxx) / 2.0f;
}
