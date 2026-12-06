#ifndef TERA_H
#define TERA_H

/* The effect callback list and the cameras of the effect code. */

#include "gx_types.h"
#include "gxt.h"
#include "prim.h"

typedef struct TERA_NODE {
  struct TERA_NODE *pNext; /* 0x00, next node at the same level */
  struct TERA_NODE *pChild; /* 0x04, first child */
  ushort Key;             /* 0x08 */
  ushort Type;            /* 0x0A */
  void *pData;            /* 0x0C */
  void (*pFunc)(void *);  /* 0x10 */
} TERA_NODE;

typedef struct TERA_LIST {
  ulong Flg;              /* 0x00, error bits */
  TERA_NODE *pTop;        /* 0x04 */
  ulong Key;              /* 0x08 */
  ushort Type;            /* 0x0C */
} TERA_LIST;

typedef struct TERA_CAMERA {
  long pad0;              /* 0x00 */
  Mtx View;               /* 0x04 */
  Vec Up;                 /* 0x34 */
  Vec Pos;                /* 0x40 */
  Vec At;                 /* 0x4C */
} TERA_CAMERA;

extern TERA_LIST Tera_list;

/* tera_eff.c */
void Tera_eff_init(void);
GXT_TEX *Tera_tex_get(uchar id);
void Tera_tex_clr_all(void);
long Tera_tex_clr(uchar id);
ulong Tera_tex_load(uchar id, void *pName, long b, short c);
ulong Tera_tex_load_bg(uchar type, void *pName);
long Tera_ft4_z_set(POLY_FT4 *pPrim, uchar id, float pri, ushort a, ushort b);
long Tera_bg_set(ushort a, ushort b, POLY_FT4 *pPrim, uchar id, float f, ushort c);
long Tera_gt4_set(POLY_GT4 *prim, uchar id, f32 time, u16 tex_no);
long Tera_ft4_set(POLY_FT4 *prim, uchar id, f32 time, u16 tex_no);
long Tera_sprt_set(short a, short b, SPRT *pSp, float z, short d, float e, uchar tex, ushort f);
long Tera_quad_set(short a, short b, float x, float y, float z, short d, short e, short f, float g, uchar r,
                   uchar gr, uchar bl, uchar al, uchar tex);
long Tera_line_set(LINE_G2 *pLine, ushort b, float z);
long Tera_model_set(long b, long x, long y, long z);
long Tera_om_set(long b, long x, long y);
void Tera_ent_init(void);

/* tera_list.c */
void Tera_list_top_set(TERA_NODE *pTop);
ulong Tera_list_flg_get(void);
void Tera_list_clr(void);
long Tera_list_entry(ushort Key, ushort Sub, void *pData, void *pFunc, ushort Type);
void Tera_list_draw_bg(void);
void Tera_list_draw(void);

/* tera_mem.c */
long Tera_mem_link_num(void);
long Tera_mem_rest_size(void);
void Tera_mem_init(void);
void *Tera_mem_alloc(ulong size);
ulong Tera_mem_free(void *ptr);

/* tera_view.c */
void Tera_at_get(float *x, float *y, float *z);
void Tera_eye_get(float *x, float *y, float *z);
void Tera_view_ortho(Mtx m);
void Tera_view_set(long mode, TERA_CAMERA *cam, Vec *pos, Vec *at);
void Tera_view_cut_persp(Mtx m);
void Tera_cut_at_get(float *x, float *y, float *z);
void Tera_view_cut_ortho(Mtx m);
void Tera_init(void);
void Tera_exit(void);
void Tera_draw(void);
void Tera_draw_bg(void);

#endif
