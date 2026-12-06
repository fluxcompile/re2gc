#ifndef GXT_H
#define GXT_H

#include "types.h"
#include "tmd.h"

/* The textures of gx_tex.c: loaded TIM files and the VRAM pages. */

typedef struct GXT_TEX {
  ulong a;                /* 0x00, used */
  ulong flags;            /* 0x04, TIM flags: the low 3 bits are the pixel mode */
  ulong size;             /* 0x08 */
  ushort x, y;            /* 0x0C */
  ushort w, h;            /* 0x10 */
  ushort clut_x, clut_y;  /* 0x14 */
  ulong *buf;             /* 0x18 */
  void *obj;              /* 0x1C, TexObj */
  ulong TexObj[8];        /* 0x20 */
} GXT_TEX;

extern GXT_TEX *Gxt_page_tbl[32];

extern float Ambient_scale[3];

long Gxt_init(long Tlut);
long Gxt_exit(void);
void Gxt_tlut_cache_clear(void);
long Gxt_tex_load(long a, long b, long c, short d);
long Gxt_tex_load_pos(char *name, long b, unsigned short x, unsigned short y, long e, long f, short g);
long Gxt_page_get(long i);
long Gxt_vram_load(long a, long b, long c, long d, short e);
void Gxt_vram_load_ofs(long a, long b, long c, unsigned short x, unsigned short y, long e, long f, short g);
long Gxt_vram_load_pos(long a, long b, long c, unsigned short x, unsigned short y, long e, long f, short g);
long Gxt_tex_set(GXT_TEX *p, u16 a, long b);
long Gxt_tlut_move(long a, long b, long c, long d);
void Gxt_tlut_copy(void *pRect, ulong x, ulong y);
void Gxt_vram_copy(void *pRect, long x, long y);
void Gxt_tpage_pos_get(long n, long *a, long *b);
void *Gxt_tmd_load(ulong *pTmd, long Size, unsigned short Attr);
long Gxt_tmd_draw(TMD *pModel, long a, long b, void *pEm, float (*pView)[4]);

long Gxt_tim_clut_load(long *p, short s);

#endif
