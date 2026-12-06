#include "re2.h"
#include "byteorder.h"
#include "d_put.h"
#include "debug_print.h"
#include "gx_func.h"
#include "gx_types.h"
#include "gxt.h"
#include "heap.h"
#include "main.h"
#include "os_func.h"
#include "sound.h"
#include "system.h"
#include "tmd.h"
/* GX texture upload and immediate-mode drawing helpers. */

void PSMTXConcat();
void Matrix_to_mtx();

typedef struct GXT_TLUT {
  unsigned short a; /* 0x00: used, 1-based index in the pool */
  unsigned short id;
  unsigned short fmt, sz; /* 0x04: VRAM position */
  unsigned short w, h;
  unsigned short *buf; /* 0x0C */
  void *tlut;          /* 0x10 */
  struct GXT_LIST *node;
  ulong TlutObj[3];
} GXT_TLUT;
typedef struct GXT_LIST {
  struct GXT_LIST *a;
  struct GXT_LIST *prev;
  struct GXT_LIST *next;
  GXT_TLUT *c;
} GXT_LIST;
typedef struct { ulong Size; unsigned short x, y, w, h; uchar Data[1]; } GXT_CLUT; /* TIM CLUT block, little endian */
typedef struct { ulong x0, x1, y0, y1; } GXT_AREA;

extern GXT_TEX *pGxt_page_buf;
extern GXT_LIST *pGxt_list;
extern GXT_TEX *pGxt_tex;
extern GXT_TLUT *pGxt_tlut;
extern GXT_LIST Gxt_list_buf[0x910];
long Gxt_tim_load(long Tim, long Tlut, long Flg, short Attr);
void Gxt_vram_put();
void Gxt_page_put();
long Gxt_tex_free();
void Gxt_clut_load(unsigned long a, char *b, short s);
GXT_TLUT *Gxt_tlut_set(uchar *p, unsigned short No, short Attr, long Small);
long Gxt_tlut_free();
long Gxt_tlut_free_all();
void Gxt_page_copy();
long Gxt_obj_draw();
long Gxt_prim_draw();
long Gxt_model_gx_set();
void Gxt_list_init();
long Gxt_list_clear();
GXT_LIST *Gxt_list_add(GXT_LIST *p);
GXT_LIST *Gxt_list_del(GXT_LIST *p);
void Gxt_list_free(GXT_LIST *p);

/* Color correction of the 5-bit red, green and blue values. */
uchar Gxt_r_tbl[32] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
};
uchar Gxt_g_tbl[32] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  15, 16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30,
};
uchar Gxt_b_tbl[32] = {
  0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15,
  16, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31,
};
#ifndef DOL
float Ambient_scale[3] = {0.88f, 0.88f, 0.6f};
uchar Gxt_prim_mode = 0xFF;
uchar Gxt_prim_flag = 0xFF;
#endif

/* TLUT cache: next slot to replace, loaded TLUTs and their keys. */
static unsigned long Gxt_tlut_next;
static GXT_TLUT *Gxt_tlut_cache[8];
static unsigned short Gxt_tlut_x[8];
static unsigned short Gxt_tlut_y[6]; /* the loops index it up to 7 */

/* Finds n free TLUT entries in a row and marks them used with their 1-based pool index. */
static inline GXT_TLUT *Tlut_alloc(long n) {
  GXT_TLUT *p, *q;
  long i, j;
  for (p = pGxt_tlut, i = 0; i < 0x800; p++, i++) {
    if (p->a == 0) {
      for (q = p + 1, j = 1; j < n; q++, j++) {
        if (q->a) break;
      }
      if (j == n) {
        for (q = p, j = 0; j < n; q++, j++) *(unsigned short *)q = i + j + 1;
        return p;
      }
    }
  }
  return 0;
}

static inline unsigned short *Tlut_buf(GXT_TLUT *p) {
  long No = p->a;
  No--;
  if (No < 0 || No >= 0x800) No = 0;
  return (unsigned short *)(pGxt_tlut_buf + No * 0x20);
}

static inline unsigned short Col_conv(unsigned short c) {
  uchar r, g, b;
  if (c == 0) return 0x222;
  r = c & 0x1F;
  g = (c & 0x3E0) >> 5;
  b = (c & 0x7C00) >> 10;
  r = Gxt_r_tbl[r];
  g = Gxt_g_tbl[g];
  b = Gxt_b_tbl[b];
  return b | (r << 10 | 0x8000 | g << 5);
}

/* Allocates the texture, TLUT and work texture pools. */
long Gxt_init(long Tlut) {
  long i;
  uchar *p;
  long Size;
  GXT_TEX *pTex;
  GXT_TLUT *pTlut;
  Gxt_list_init();
  pGxt_tex = Sys_heap_alloc(&Sys_heap, 0x4000);
  if (!pGxt_tex) return 0;
  for (pTex = pGxt_tex, i = 0; i < 0x100; pTex++, i++) pTex->a = 0;
  DCStoreRange(pGxt_tex, 0x4000);
  pGxt_tlut = Sys_heap_alloc(&Sys_heap, 0x12000);
  pGxt_tlut_buf = Sys_heap_alloc(&Sys_heap, 0x10000);
  if (!pGxt_tlut || !pGxt_tlut_buf) {
    if (pGxt_tlut) {
      Sys_heap_free(&Sys_heap, pGxt_tlut);
      pGxt_tlut = 0;
    }
    if (pGxt_tlut_buf) {
      Sys_heap_free(&Sys_heap, pGxt_tlut_buf);
      pGxt_tlut_buf = 0;
    }
    return 0;
  }
  for (pTlut = pGxt_tlut, i = 0; i < 0x800; pTlut++, i++) pTlut->a = 0;
  DCStoreRange(pGxt_tlut, 0x12000);
  Size = (0x100 >> Gxt_pix_shift_tbl[1]) * 0x100 * 2;
  DEBUG_PRINT("texture buffers %d bytes (%d KB), %d each\n", (Size + 0x40) * 0x20,
              (ulong)((Size + 0x40) * 0x20) / 1024, (ulong)Size);
  pGxt_page_buf = Sys_heap_alloc(&Sys_heap, 0x800);
  if (!pGxt_page_buf) {
    Sys_heap_free(&Sys_heap, pGxt_tex);
    pGxt_tex = 0;
    Sys_heap_free(&Sys_heap, pGxt_tlut);
    pGxt_tlut = 0;
    Sys_heap_free(&Sys_heap, pGxt_tlut_buf);
    pGxt_tlut_buf = 0;
    return 0;
  }
  for (p = (uchar *)pGxt_page_buf, i = 0; i < 32; i++) {
    Gxt_page_tbl[i] = (GXT_TEX *)p;
    p += 0x20;
    Gxt_page_tbl[i]->a = 0x10;
    Gxt_page_tbl[i]->flags = 9;
    Gxt_page_tbl[i]->size = Size;
    Gxt_page_tbl[i]->x = 0;
    Gxt_page_tbl[i]->y = 0;
    Gxt_page_tbl[i]->w = 0x100;
    Gxt_page_tbl[i]->h = 0x100;
    Gxt_page_tbl[i]->buf = Sys_heap_alloc(&Sys_heap, Gxt_page_tbl[i]->size);
    Gxt_page_tbl[i]->obj = p;
    p += 0x20;
    GXInitTexObjCI(Gxt_page_tbl[i]->obj, Gxt_page_tbl[i]->buf, Gxt_page_tbl[i]->w, Gxt_page_tbl[i]->h, 9, 0, 0, 0,
        Tlut);
  }
  pGxt_list = Gxt_list_add(0);
  Gxt_tex_id = 0;
  return 1;
}

long Gxt_exit(void) {
  long i;
  for (i = 0; i < 32; i++) {
    if (Gxt_page_tbl[i]->buf) {
      Sys_heap_free(&Sys_heap, Gxt_page_tbl[i]->buf);
      Gxt_page_tbl[i]->buf = 0;
    }
  }
  if (pGxt_page_buf) {
    Sys_heap_free(&Sys_heap, pGxt_page_buf);
    pGxt_page_buf = 0;
  }
  Gxt_tlut_free_all();
  if (pGxt_tex) {
    Sys_heap_free(&Sys_heap, pGxt_tex);
    pGxt_tex = 0;
  }
  if (pGxt_tlut) {
    Sys_heap_free(&Sys_heap, pGxt_tlut);
    pGxt_tlut = 0;
  }
  if (pGxt_tlut_buf) {
    Sys_heap_free(&Sys_heap, pGxt_tlut_buf);
    pGxt_tlut_buf = 0;
  }
  return 1;
}

void Gxt_tlut_cache_clear(void) {
  long i;
  Gxt_tlut_next = 0;
  for (i = 0; i < 8; i++) {
    Gxt_tlut_cache[i] = 0;
    Gxt_tlut_x[i] = 0xFFFF;
    Gxt_tlut_y[i] = 0xFFFF;
  }
}

long Gxt_tex_load(long a, long b, long c, short d) {
  long r;
  r = Gxt_tim_load(a, b, c, d);
  return r;
}

#ifndef DOL
long Gxt_tex_load_pos(char *name, long b, unsigned short x, unsigned short y, long e, long f, short g) {
  GXT_TEX *r;
  r = (GXT_TEX *)Gxt_tim_load((long)name, b, f, g);
  if (r) {
    r->x = x;
    r->y = y;
  }
  return (long)r;
}
#endif

/* Takes the first free texture entry and marks it used with its 1-based pool index. */
static inline GXT_TEX *Tex_alloc(void) {
  GXT_TEX *p;
  long i;
  for (p = pGxt_tex, i = 0; i < 0x100; p++, i++) {
    if (*(ulong *)p == 0) {
      *(ulong *)p = i + 1;
      return p;
    }
  }
  return 0;
}

static inline unsigned short Col_conv_opaque(unsigned short c) {
  return Col_conv(c | 0x8000);
}

/* Four 4-bit pixels: little-endian TIM order to GX CI4 order. */
#define Ci4_conv(c) (((c) & 0xF000) >> 12 | (((c) & 0xF00) >> 4 | (((c) & 0xF) << 12 | ((c) & 0xF0) << 4)))

/* Compiled-out debug print: data size computed from the dimensions, size in the header. */
static inline void Tex_size_print(ulong Size, ulong Head_size) {
}

/* Loads a TIM: allocates a texture entry, converts the pixels to GX order and sets up the texture object. */
long Gxt_tim_load(long Tim, long Tlut, register long Flg, short Attr) {
  ulong Size;
  uchar *pBuf;
  ulong h0;
  ulong h1;
  ulong h2;
  ulong h3;
  register GXT_TEX *pTex;
  register unsigned short c;
  register uchar *s;
  register uchar *pb;
  register unsigned short *d;
  register ulong w3;
  register ulong j;
  register uchar *p;
  register ulong w0;
  register ulong i;
  register ulong w1;
  register ulong w2;
  if (Flg & 1) {
    pBuf = (uchar *)Tim;
  } else {
    Size = Dvd_load_alloc((char *)Tim, (void **)&pBuf);
    if (!Size) return 0;
  }
  p = pBuf;
  pTex = Tex_alloc();
  pTex->a = Load_le32(p);
  pTex->flags = Load_le32(p + 4);
  p += 8;
  if (pTex->flags & 8) {
    if (!(pTex->flags & 0x100)) {
      Gxt_clut_load(pTex->flags, (char *)p, Attr);
      pTex->clut_x = Gxt_clut_x;
      pTex->clut_y = Gxt_clut_y;
    }
    p += Load_le32(p);
  }
  pTex->size = Load_le32(p) - 12;
  pTex->x = Load_le16(p + 4);
  pTex->y = Load_le16(p + 6);
  pTex->w = Load_le16(p + 8);
  pTex->h = Load_le16(p + 10);
  p += 12;
  switch (pTex->flags & 7) {
  case 0:
    j = (pTex->w << 2) * pTex->h >> 1;
    if (j != pTex->size) {
      Tex_size_print(j, pTex->size);
      if (j > pTex->size) pTex->size = j;
    }
    break;
  case 1:
    j = (pTex->w << 1) * pTex->h;
    if (j != pTex->size) {
      Tex_size_print(j, pTex->size);
      if (j > pTex->size) pTex->size = j;
    }
    break;
  case 2:
    j = pTex->w * pTex->h * 2;
    if (j != pTex->size) {
      Tex_size_print(j, pTex->size);
      if (j > pTex->size) pTex->size = j;
    }
    break;
  }
  if ((pTex->flags & 7) == 3) pTex->size = pTex->size * 4 / 3;
  if (Flg & 0x20) {
    pTex->buf = (ulong *)(((ulong)(Free_work_buf + 0xF0594) + 0x1F) & ~0x1F);
    pTex->flags = pTex->flags | 0x20;
  } else if (!(Flg & 0x10)) {
    pTex->buf = Sys_heap_alloc(&Sys_heap, pTex->size);
  } else if (pTex->size < 0x20000) {
    pTex->buf = Sys_heap_alloc_end(&Sys_heap, 0x20000);
  } else {
    pTex->buf = Sys_heap_alloc_end(&Sys_heap, pTex->size);
  }
  pTex->obj = pTex->TexObj;
  if (!pTex->buf) {
    if (!(Flg & 1)) {
      Sys_heap_free(&Sys_heap, pBuf);
      pBuf = 0;
    }
    pTex->a = 0;
    return 0;
  }
  d = (unsigned short *)pTex->buf;
  switch (pTex->flags & 7) {
  case 0:
    w0 = pTex->w << Gxt_pix_shift_tbl[pTex->flags & 7];
    h0 = pTex->h;
    for (j = 0; j < h0 / 8; j++) {
      s = p;
      for (i = 0; i < w0 / 8; i++) {
        c = Load_le16(s);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)s + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 2]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 2] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 3]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 3] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 4]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 4] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 5]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 5] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 6]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 6] + 1));
        *d++ = Ci4_conv(c);
        c = Load_le16(&s[w0 / 2 * 7]);
        *d++ = Ci4_conv(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w0 / 2 * 7] + 1));
        *d++ = Ci4_conv(c);
        s += 4;
      }
      p += w0 / 2 * 8;
    }
    break;
  case 1:
    w1 = pTex->w << Gxt_pix_shift_tbl[pTex->flags & 7];
    h1 = pTex->h;
    for (j = 0; j < h1 / 4; j++) {
      s = p;
      for (i = 0; i < w1 / 8; i++) {
        *d++ = *(unsigned short *)s;
        *d++ = ((unsigned short *)s)[1];
        *d++ = ((unsigned short *)s)[2];
        *d++ = ((unsigned short *)s)[3];
        *d++ = *(unsigned short *)&s[w1];
        *d++ = ((unsigned short *)&s[w1])[1];
        *d++ = ((unsigned short *)&s[w1])[2];
        *d++ = ((unsigned short *)&s[w1])[3];
        *d++ = *(unsigned short *)&s[w1 * 2];
        *d++ = ((unsigned short *)&s[w1 * 2])[1];
        *d++ = ((unsigned short *)&s[w1 * 2])[2];
        *d++ = ((unsigned short *)&s[w1 * 2])[3];
        *d++ = *(unsigned short *)&s[w1 * 3];
        *d++ = ((unsigned short *)&s[w1 * 3])[1];
        *d++ = ((unsigned short *)&s[w1 * 3])[2];
        *d++ = ((unsigned short *)&s[w1 * 3])[3];
        s += 8;
      }
      p += w1 * 4;
    }
    break;
  case 2:
    w2 = pTex->w;
    h2 = pTex->h;
    for (j = 0; j < h2 / 4; j++) {
      s = p;
      for (i = 0; i < w2 / 4; i++) {
        c = Load_le16(s);
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)s + 1));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)s + 2));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)s + 3));
        *d++ = Col_conv_opaque(c);
        c = Load_le16(&s[w2 * 2]);
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 2] + 1));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 2] + 2));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 2] + 3));
        *d++ = Col_conv_opaque(c);
        c = Load_le16(&s[w2 * 4]);
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 4] + 1));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 4] + 2));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 4] + 3));
        *d++ = Col_conv_opaque(c);
        c = Load_le16(&s[w2 * 6]);
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 6] + 1));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 6] + 2));
        *d++ = Col_conv_opaque(c);
        c = Load_le16((uchar *)((unsigned short *)&s[w2 * 6] + 3));
        *d++ = Col_conv_opaque(c);
        s += 8;
      }
      p += w2 * 8;
    }
    break;
  case 3:
    w3 = pTex->w;
    h3 = pTex->h;
    pb = (uchar *)d;
    for (j = 0; j < h3 / 4; j++) {
      s = p;
      for (i = 0; i < w3 / 4; i++) {
        *pb++ = 0;
        *pb++ = s[0];
        *pb++ = 0;
        *pb++ = s[3];
        *pb++ = 0;
        *pb++ = s[6];
        *pb++ = 0;
        *pb++ = s[9];
        *pb++ = 0;
        *pb++ = (&s[w3 * 3])[0];
        *pb++ = 0;
        *pb++ = (&s[w3 * 3])[3];
        *pb++ = 0;
        *pb++ = (&s[w3 * 3])[6];
        *pb++ = 0;
        *pb++ = (&s[w3 * 3])[9];
        *pb++ = 0;
        *pb++ = (&s[w3 * 6])[0];
        *pb++ = 0;
        *pb++ = (&s[w3 * 6])[3];
        *pb++ = 0;
        *pb++ = (&s[w3 * 6])[6];
        *pb++ = 0;
        *pb++ = (&s[w3 * 6])[9];
        *pb++ = 0;
        *pb++ = (&s[w3 * 9])[0];
        *pb++ = 0;
        *pb++ = (&s[w3 * 9])[3];
        *pb++ = 0;
        *pb++ = (&s[w3 * 9])[6];
        *pb++ = 0;
        *pb++ = (&s[w3 * 9])[9];
        *pb++ = s[1];
        *pb++ = s[2];
        *pb++ = s[4];
        *pb++ = s[5];
        *pb++ = s[7];
        *pb++ = s[8];
        *pb++ = s[10];
        *pb++ = s[11];
        *pb++ = (&s[w3 * 3])[1];
        *pb++ = (&s[w3 * 3])[2];
        *pb++ = (&s[w3 * 3])[4];
        *pb++ = (&s[w3 * 3])[5];
        *pb++ = (&s[w3 * 3])[7];
        *pb++ = (&s[w3 * 3])[8];
        *pb++ = (&s[w3 * 3])[10];
        *pb++ = (&s[w3 * 3])[11];
        *pb++ = (&s[w3 * 6])[1];
        *pb++ = (&s[w3 * 6])[2];
        *pb++ = (&s[w3 * 6])[4];
        *pb++ = (&s[w3 * 6])[5];
        *pb++ = (&s[w3 * 6])[7];
        *pb++ = (&s[w3 * 6])[8];
        *pb++ = (&s[w3 * 6])[10];
        *pb++ = (&s[w3 * 6])[11];
        *pb++ = (&s[w3 * 9])[1];
        *pb++ = (&s[w3 * 9])[2];
        *pb++ = (&s[w3 * 9])[4];
        *pb++ = (&s[w3 * 9])[5];
        *pb++ = (&s[w3 * 9])[7];
        *pb++ = (&s[w3 * 9])[8];
        *pb++ = (&s[w3 * 9])[10];
        *pb++ = (&s[w3 * 9])[11];
        s += 12;
      }
      p += w3 * 12;
    }
    break;
  default:
    pTex->a = 0;
    if (!(Flg & 1)) {
      Sys_heap_free(&Sys_heap, pBuf);
      pBuf = 0;
    }
    return 0;
  }
  if (!(Flg & 1)) {
    Sys_heap_free(&Sys_heap, pBuf);
    pBuf = 0;
  }
  DCStoreRange(pTex->buf, pTex->size);
  if (!(Flg & 0x10)) {
    switch (pTex->flags & 7) {
    case 0:
      GXInitTexObjCI(pTex->obj, pTex->buf, pTex->w << Gxt_pix_shift_tbl[pTex->flags & 7], pTex->h, 8, 0, 0,
                     0, Tlut);
      break;
    case 1:
      GXInitTexObjCI(pTex->obj, pTex->buf, pTex->w << Gxt_pix_shift_tbl[pTex->flags & 7], pTex->h, 9, 0, 0,
                     0, Tlut);
      break;
    case 2:
      GXInitTexObj(pTex->obj, pTex->buf, pTex->w, pTex->h, 5, 0, 0, 0);
      break;
    case 3:
      GXInitTexObj(pTex->obj, pTex->buf, pTex->w, pTex->h, 6, 0, 0, 0);
      break;
    }
  }
  return (long)pTex;
}

long Gxt_page_get(long i) {
  return (long)Gxt_page_tbl[i];
}

#ifndef DOL
long Gxt_vram_load(long a, long b, long c, long d, short e) {
  char *r;
  r = (char *)Gxt_tim_load(a, c, d | 0x20, e);
  if (r) {
    Gxt_vram_put(Gxt_page_tbl, r, b);
    Gxt_tex_free(r);
  }
}

void Gxt_vram_load_ofs(long a, long b, long c, unsigned short x, unsigned short y, long e, long f, short g) {
  GXT_TEX *r;
  r = (GXT_TEX *)Gxt_tim_load(a, c, f | 0x20, g);
  if (r) {
    r->x += x;
    r->y += y;
    Gxt_vram_put(Gxt_page_tbl, r, b);
    Gxt_tex_free(r);
  }
}

long Gxt_vram_load_pos(long a, long b, long c, unsigned short x, unsigned short y, long e, long f, short g) {
  GXT_TEX *r;
  r = (GXT_TEX *)Gxt_tim_load(a, c, f | 0x20, (short)(g | 0x8000));
  if (r) {
    r->x = x;
    r->y = y;
    Gxt_vram_put(Gxt_page_tbl, r, b);
    Gxt_tex_free(r);
  }
}

void Gxt_vram_put(GXT_TEX **ppTex, GXT_TEX *p, unsigned short *pOut) {
  GXT_AREA Area;
  long j, i, k;
  Area.y0 = p->y;
  Area.y1 = p->y + (p->h - 1);
  Area.x0 = p->x;
  Area.x1 = p->x + (p->w - 1);
  for (j = Area.y0 >> 8; j <= Area.y1 >> 8; j++) {
    if (j > 1) break;
    for (i = Area.x0 >> 6, k = 0; i <= Area.x1 >> 6; i++, k++) {
      if (k == 0 && i != 0) Gxt_page_put(ppTex[i - 1 + j * 16], p, &Area, -1);
      Gxt_page_put(ppTex[i + j * 16], p, &Area, k);
    }
  }
  if (pOut) {
    pOut[0] = (Area.y0 >> 4 & 0x10) | (Area.x0 >> 6 & 0xF);
    pOut[1] = p->x;
    pOut[2] = p->y;
    pOut[3] = p->w;
    pOut[4] = p->h;
  }
}

void Gxt_page_put(GXT_TEX *pDst, GXT_TEX *pSrc, GXT_AREA *pArea, long No) {
  ulong *s, *d;
  long Shift, n, Sx, Dx, j, Block, Dpitch, Dy, Spitch, i;
  ulong *sbuf, *dbuf;
  long h, Sy;
  Shift = Gxt_pix_shift_tbl[pDst->flags & 7];
  sbuf = pSrc->buf;
  dbuf = pDst->buf;
  if (No > 0) {
    Dx = 0;
    Sx = (0x40 - (pArea->x0 & 0x3F) + ((No - 1) << 6)) << Shift;
    n = (pSrc->w << Shift) - Sx;
    if (n > 0x100) n = 0x100;
  } else if (No < 0) {
    Dx = ((pArea->x0 & 0x3F) + 0x40) << Shift;
    Sx = 0;
    n = pSrc->w << Shift;
    if (n > 0x80) n = 0x80;
  } else {
    Dx = (pArea->x0 & 0x3F) << Shift;
    Sx = 0;
    n = pSrc->w << Shift;
    if (n > 0x100) n = 0x100;
  }
  Dy = pArea->y0 & 0xFF;
  Sy = 0;
  if (pSrc->h > 0x100) {
    h = 0x100;
  } else {
    h = pSrc->h;
  }
  Spitch = pSrc->w << Shift;
  Dpitch = 0x100;
  Block = 0x20;
  Spitch = (Spitch >> 3) * Block;
  Dpitch = (Dpitch >> 3) * Block;
  Sx = (Sx >> 3) * Block;
  Dx = (Dx >> 3) * Block;
  Dy = (Dy >> 2) * Dpitch;
  Sy = 0;
  for (j = 0; j < h / 4; j++) {
    s = sbuf + (Sy + j * Spitch + Sx) / 4;
    d = dbuf + (Dy + j * Dpitch + Dx) / 4;
    for (i = 0; i < n / 8; i++) {
      *d++ = *s++;
      *d++ = *s++;
      *d++ = *s++;
      *d++ = *s++;
      *d++ = *s++;
      *d++ = *s++;
      *d++ = *s++;
      *d++ = *s++;
    }
  }
  DCStoreRange(pDst->buf, pDst->size);
}
#endif

long Gxt_tex_set(GXT_TEX *p, u16 a, long b) {
  unsigned short Key[2];
  GXT_TLUT *t;
  GXT_LIST *n;
  long i;
  n = pGxt_list;
  if (!p->buf) return 0;
  if (!p->obj) return 0;
  GXLoadTexObj(p->obj, 0);
  if (p->flags & 8) {
    Key[1] = ((unsigned short)a & 0x3f) << 4;
    Key[0] = ((unsigned short)a & 0x7fc0) >> 6;
    for (i = 0; i < 8; i++) {
      if (Gxt_tlut_cache[i] && Key[1] == Gxt_tlut_x[i] && Key[0] == Gxt_tlut_y[i]) {
        GXLoadTlut(Gxt_tlut_cache[i]->tlut, b);
        return 1;
      }
    }
    while ((n = n->next) != 0) {
      t = n->c;
      if (t->fmt == Key[1] && t->sz == Key[0]) {
        Gxt_tlut_x[Gxt_tlut_next] = Key[1];
        Gxt_tlut_y[Gxt_tlut_next] = Key[0];
        Gxt_tlut_cache[Gxt_tlut_next] = t;
        Gxt_tlut_next++;
        if (Gxt_tlut_next >= 8) Gxt_tlut_next = 0;
        GXLoadTlut(t->tlut, b);
        return 1;
      }
    }
  } else {
    return 1;
  }
  return 0;
}

long Gxt_tex_free(GXT_TEX *p) {
  if (!p) return 0;
  DEBUG_PRINT("free texture %x, flags %x, buffer %x\n", p, p->flags, p->buf);
  if (p->flags & 0x20) {
    p->buf = 0;
  } else if (p->buf) {
    Sys_heap_free(&Sys_heap, p->buf);
    p->buf = 0;
  }
  p->a = 0;
  return 1;
}

#ifndef DOL
long Gxt_tim_clut_load(register long *p, short s) {
  register long t;
  t = Load_le32((uchar *)(p + 1));
  p[1] = Swap32(t | 0x100);
  Gxt_tlut_set((uchar *)(p + 2), 0, s, 1);
}
#endif

void Gxt_clut_load(unsigned long a, register char *b, short s) {
  register unsigned long i, step, flag, n;
  if ((a & 7) == 0) {
    step = 0x20;
    flag = 1;
  } else {
    step = 0x200;
    flag = 0;
  }
  n = (Load_le32((uchar *)b) - 12) / step;
  for (i = 0; i < n; i++) {
    Gxt_tlut_set((uchar *)b, (unsigned short)i, s, flag);
  }
}

GXT_TLUT *Gxt_tlut_set(uchar *p, unsigned short No, short Attr, long Small) {
  ulong i, Num;
  GXT_TLUT *pNew;
  char *pObj;
  GXT_LIST *n;
  GXT_TLUT *pOld, *t;
  unsigned short Cnt;
  unsigned short c, x, y, Col;
  ulong k, Max;
  unsigned short *pDst;
  uchar *pSrc;
  if (Small) {
    Max = 0x10;
    Num = 1;
    pSrc = &((GXT_CLUT *)p)->Data[No * 0x20];
  } else {
    Max = 0x100;
    Num = 0x10;
    pSrc = &((GXT_CLUT *)p)->Data[No * 0x200];
  }
  Cnt = 0;
  for (i = 0; i < Num; i++) {
    if (Attr & 0x8000) {
      x = ((Attr & 0x3F) << 4) + (i << 4);
      y = ((Attr & 0x7FC0) >> 6) + No;
    } else {
      x = ((Attr & 0x3F) << 4) + Load_le16(p + 4) + (i << 4);
      y = ((Attr & 0x7FC0) >> 6) + Load_le16(p + 6) + No;
    }
    pOld = 0;
    n = pGxt_list;
    while ((n = n->next) != 0) {
      if ((t = n->c) != 0 && (unsigned short)t->fmt == x && (unsigned short)t->sz == y) {
        pOld = t;
        break;
      }
    }
    if (Cnt == 0) {
      if (pOld) {
        if (Num == 1) {
          pObj = (char *)pOld;
        } else if (x % 256) {
          pObj = (char *)pOld;
        } else {
          Gxt_tlut_free(pOld);
          pOld = 0;
          pObj = (char *)Tlut_alloc(Num - i);
          Cnt++;
        }
      } else {
        pObj = (char *)Tlut_alloc(Num - i);
        Cnt++;
      }
    } else {
      if (pOld) {
        Gxt_tlut_free(pOld);
        pOld = 0;
      }
      pObj += 12;
    }
    pNew = (GXT_TLUT *)pObj;
    pObj += 0x18;
    if (!pNew) return 0;
    pNew->fmt = x;
    pNew->sz = y;
    if (No == 0 && i == 0) {
      Gxt_clut_x = pNew->fmt;
      Gxt_clut_y = pNew->sz;
    }
    if (i) {
      pNew->w = 0x10;
    } else {
      pNew->w = Load_le16(p + 8);
    }
    pNew->h = 1;
    pDst = pNew->buf = Tlut_buf(pNew);
    for (k = 0; k < 16; k++) {
      c = Load_le16(pSrc);
      Col = Col_conv(c);
      *pDst++ = Col;
      pSrc += 2;
    }
    DCStoreRange(pNew->buf, 0x20);
    if (!pOld) {
      n = Gxt_list_add(pGxt_list);
      n->c = pNew;
      pNew->node = n;
    } else {
      n->c = pNew;
    }
    pNew->tlut = pObj;
    GXInitTlutObj(pNew->tlut, pNew->buf, 2, 0x100);
    pNew->id = Gxt_tex_id;
    Gxt_tex_id++;
    DCStoreRange(pNew, 0x24);
  }
  return pNew;
}

#ifndef DOL
long Gxt_tlut_move(long a, long b, long c, long d) {
  GXT_TLUT *t;
  GXT_LIST *n;
  GXT_LIST *m;
  GXT_TLUT *u;
  DEBUG_PRINT("tlut to %d %d\n", c, d);
  n = pGxt_list;
  m = pGxt_list;
  while ((n = n->next) != 0) {
    if ((t = n->c) != 0 && t->fmt == a && t->sz == b) {
      while ((m = m->next) != 0) {
        if ((u = m->c) != 0 && u->fmt == c && u->sz == d) {
          Gxt_tlut_free(u);
          break;
        }
      }
      t->fmt = c;
      t->sz = d;
      break;
    }
  }
  return 1;
}
#endif

long Gxt_tlut_free(register GXT_TLUT *p) {
  if (!p->buf) return 0;
  if (!p->tlut) return 0;
  Gxt_list_del(p->node);
  p->a = 0;
  return 1;
}

long Gxt_tlut_free_all(void) {
  register GXT_TLUT *t;
  register GXT_LIST *n = pGxt_list;
  while ((n = n->next) != 0) {
    if ((t = n->c) != 0) Gxt_tlut_free(t);
  }
  Gxt_list_free(pGxt_list);
  pGxt_list = 0;
  Gxt_tex_id = 0;
  return 1;
}

#ifndef DOL
void Gxt_tlut_copy(void *pRect, ulong x, ulong y) {
  GXT_TLUT *pNew;
  GXT_LIST *n;
  GXT_TLUT *t;
  RECT *r = pRect;
  GXT_TLUT *pSrc, *pDst;
  char *pObj;
  long i;
  unsigned short *s, *d;
  pDst = 0;
  n = pGxt_list;
  while ((n = n->next) != 0) {
    if ((t = n->c) != 0 && t->fmt == x && t->sz == y) {
      pDst = t;
      break;
    }
  }
  pSrc = 0;
  n = pGxt_list;
  while ((n = n->next) != 0) {
    if ((t = n->c) != 0 && t->fmt == r->x && t->sz == r->y) {
      pSrc = t;
      break;
    }
  }
  if (pSrc) {
    if (pDst) {
      pNew = pDst;
    } else {
      pObj = (char *)Tlut_alloc(1);
      pNew = (GXT_TLUT *)pObj;
      pObj += 0x18;
      if (!pNew) return;
      pNew->buf = Tlut_buf(pNew);
      n = Gxt_list_add(pGxt_list);
      n->c = pNew;
      pNew->node = n;
      pNew->tlut = pObj;
      GXInitTlutObj(pNew->tlut, pNew->buf, 2, 0x100);
      pNew->id = Gxt_tex_id;
      Gxt_tex_id++;
    }
    pNew->fmt = x;
    pNew->sz = y;
    pNew->w = 0x10;
    pNew->h = 1;
    s = pSrc->buf;
    d = pNew->buf;
    for (i = 0; i < 0x10; i++) *d++ = *s++;
    DCStoreRange(pNew, 0x24);
    DCStoreRange(pNew->buf, 0x20);
  }
}

void Gxt_page_copy(GXT_TEX *pSrc, GXT_TEX *pDst, long w, long h, GXT_AREA *pSarea, GXT_AREA *pDarea, long No) {
  ulong *s, *d;
  long Shift, n, Sx, Dx, j, Spitch, Dpitch, Block, Sy, Dy;
  ulong *sbuf, *dbuf;
  long H, i;
  Shift = Gxt_pix_shift_tbl[pSrc->flags & 7];
  if (Shift == 1) {
    sbuf = pSrc->buf;
    dbuf = pDst->buf;
    if (No > 0) {
      Dx = (0x40 - (pDarea->x0 & 0x3F) + ((No - 1) << 6)) << Shift;
      Sx = (0x40 - (pSarea->x0 & 0x3F) + ((No - 1) << 6)) << Shift;
      n = (w << Shift) - Sx;
      if (n > 0x100) n = 0x100;
    } else if (No < 0) {
      Dx = ((pDarea->x0 & 0x3F) + 0x40) << Shift;
      Sx = ((pSarea->x0 & 0x3F) + 0x40) << Shift;
      n = w << Shift;
      if (n > 0x80) n = 0x80;
    } else {
      Dx = (pDarea->x0 & 0x3F) << Shift;
      Sx = (pSarea->x0 & 0x3F) << Shift;
      n = w << Shift;
      if (n > 0x100) n = 0x100;
    }
    Dy = pDarea->y0 & 0xFF;
    Sy = pSarea->y0 & 0xFF;
    if (h > 0x100) {
      H = 0x100;
    } else {
      H = h;
    }
    Spitch = 0x100;
    Dpitch = 0x100;
    Block = 0x20;
    Spitch = (Spitch >> 3) * Block;
    Dpitch = (Dpitch >> 3) * Block;
    Sx = (Sx >> 3) * Block;
    Dx = (Dx >> 3) * Block;
    Dy = (Dy >> 2) * Dpitch;
    Sy = (Sy >> 2) * Spitch;
    for (j = 0; j < H / 4; j++) {
      s = sbuf + (Sy + j * Spitch + Sx) / 4;
      d = dbuf + (Dy + j * Dpitch + Dx) / 4;
      for (i = 0; i < n / 8; i++) {
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
        *d++ = *s++;
      }
    }
    DCStoreRange(pDst->buf, pDst->size);
  }
}

void Gxt_vram_copy(void *pRect, long x, long y) {
  RECT *r = pRect;
  GXT_AREA Dst;
  GXT_AREA Src;
  long j, i, i2, k, j2;
  Src.y0 = r->y;
  Src.y1 = r->y + (r->h - 1);
  Src.x0 = r->x;
  Src.x1 = r->x + (r->w - 1);
  Dst.y0 = y;
  Dst.y1 = y + (r->h - 1);
  Dst.x0 = x;
  Dst.x1 = x + (r->w - 1);
  for (j = Src.y0 >> 8, j2 = Dst.y0 >> 8; j <= Src.y1 >> 8; j++, j2++) {
    if (j > 1) break;
    for (i = Src.x0 >> 6, i2 = Dst.x0 >> 6, k = 0; i <= Src.x1 >> 6; i++, k++, i2++) {
      if (k == 0 && i != 0 && i2 != 0) {
        Gxt_page_copy(Gxt_page_tbl[i - 1 + j * 16], Gxt_page_tbl[i2 - 1 + j2 * 16], r->w, r->h, &Src, &Dst, -1);
      }
      Gxt_page_copy(Gxt_page_tbl[i + j * 16], Gxt_page_tbl[i2 + j2 * 16], r->w, r->h, &Src, &Dst, k);
    }
  }
}

void Gxt_tpage_pos_get(long n, long *a, long *b) {
  if (n >= 16) {
    *a = (n - 16) << 6;
    *b = 0x100;
  } else {
    *a = n << 6;
    *b = 0;
  }
}

unsigned short Gxt_clut_id_get(unsigned short a, unsigned short b) {
  return ((b << 6) & 0x7FC0) | ((a >> 4) & 0x3F);
}

/* Offset and count of one vertex, normal or packet block of a TMD object. */
typedef struct {
  ulong Ofs;
  ulong Num;
} GXT_BLOCK;

/* Read or write the next value of a TMD packet. */
#define TMD_U32(p) (*(*(ulong **)&(p))++)
#define TMD_U16(p) (*(*(unsigned short **)&(p))++)
#define TMD_LE16(p) Get_le16((uchar *)(*(unsigned short **)&(p))++)

void *Gxt_tmd_load(ulong *pTmd, long Size, register unsigned short Attr) {
  register ulong Num;
  Vec V0;
  Vec V1;
  ulong *pBuf;
  ulong *Src;
  ulong Vnum;
  ulong Nnum;
  ulong Pnum;
  GXT_LIST *pPrim;
  GXT_LIST *pVert;
  GXT_LIST *pNorm;
  ulong *s;
  ulong *d;
  unsigned short Type;
  register ulong *pw;
  register short *pDv;
  register GXT_LIST *q;
  register ulong i;
  register GXT_LIST *p0;
  register GXT_LIST *p1;
  register GXT_LIST *p2;
  register ulong *ps;
  register uchar *pSv;
  register ulong *pOut;
  register ulong *Dst;
  register ulong Len;
  register uchar *pHead;
  if (Size) {
    pBuf = pTmd;
    Len = Size;
  } else {
    Len = Dvd_load_alloc((char *)pTmd, (void **)&pBuf);
    if (!Len) return 0;
  }
  pOut = Sys_heap_alloc(&Sys_heap, Len);
  if (!pOut) return 0;
  for (pw = pOut, i = 0; i < Len / 4; i++) *pw++ = 0xEEEEEEEE;
  ps = pBuf;
  pw = pOut;
  *pw++ = Swap32(*ps++);
  *pw++ = Swap32(*ps++);
  *pw++ = Swap32(*ps++);
  Src = ps;
  Dst = pw;
  p0 = pPrim = Gxt_list_add(0);
  p1 = pVert = Gxt_list_add(0);
  p2 = pNorm = Gxt_list_add(0);
  Num = pOut[2];
  for (i = 0; i < Num; i++) {
    pw[0] = Get_le32(ps);
    pw[1] = Get_le32(ps + 1);
    pw[2] = Get_le32(ps + 2);
    pw[3] = Get_le32(ps + 3);
    pw[4] = Get_le32(ps + 4);
    pw[5] = Get_le32(ps + 5);
    pw[6] = 0;
    p1 = Gxt_list_add(p1);
    p1->c = (GXT_TLUT *)pw;
    p2 = Gxt_list_add(p2);
    p2->c = (GXT_TLUT *)(pw + 2);
    p0 = Gxt_list_add(p0);
    p0->c = (GXT_TLUT *)(pw + 4);
    ps += 7;
    pw += 7;
  }
  p1 = pVert;
  while ((p1 = p1->next) != 0) {
    q = p1;
    do {
      if (q != p1 && ((GXT_BLOCK *)q->c)->Ofs == ((GXT_BLOCK *)p1->c)->Ofs) {
        q = Gxt_list_del(q);
      }
    } while ((q = q->next) != 0);
  }
  p2 = pNorm;
  while ((p2 = p2->next) != 0) {
    q = p2;
    do {
      if (q != p2 && ((GXT_BLOCK *)q->c)->Ofs == ((GXT_BLOCK *)p2->c)->Ofs) {
        q = Gxt_list_del(q);
      }
    } while ((q = q->next) != 0);
  }
  p0 = pPrim;
  while ((p0 = p0->next) != 0) {
    q = p0;
    do {
      if (q != p0 && ((GXT_BLOCK *)q->c)->Ofs == ((GXT_BLOCK *)p0->c)->Ofs) {
        q = Gxt_list_del(q);
      }
    } while ((q = q->next) != 0);
  }
  p0 = pPrim;
  while ((p0 = p0->next) != 0) {
    Pnum = ((GXT_BLOCK *)p0->c)->Num;
    s = Src + ((GXT_BLOCK *)p0->c)->Ofs / 4;
    d = Dst + ((GXT_BLOCK *)p0->c)->Ofs / 4;
    for (i = 0; i < Pnum; i++) {
      if (*d == 0xEEEEEEEE) {
        pHead = (uchar *)d;
        TMD_U32(d) = Get_le32(s++);
        Type = (pHead[0] & ~2) | ((pHead[1] & ~2) << 8);
        switch (Type) {
        case 0x140:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x150:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x164:
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x16C:
        case 0x174:
        case 0x17C:
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          break;
        case 0x121:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          break;
        case 0x131:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          break;
        case 0x125:
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U32(d) = TMD_U32(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          break;
        case 0x135:
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          break;
        case 0x20:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x30:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x420:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x430:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x24:
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x34:
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x129:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x139:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x12D:
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U32(d) = TMD_U32(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x13D:
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x28:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          break;
        case 0x38:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x428:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          break;
        case 0x438:
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U32(d) = TMD_U32(s) & 0xFFFFFF00;
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        case 0x2C:
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          break;
        case 0x3C:
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = Attr + TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_U16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          TMD_U16(d) = TMD_LE16(s);
          break;
        }
      }
    }
  }
  p1 = pVert;
  while ((p1 = p1->next) != 0) {
    pSv = (uchar *)(Src + ((GXT_BLOCK *)p1->c)->Ofs / 4);
    pDv = (short *)(Dst + ((GXT_BLOCK *)p1->c)->Ofs / 4);
    Vnum = ((GXT_BLOCK *)p1->c)->Num;
    for (i = 0; i < Vnum; i++) {
      ((unsigned short *)pDv)[0] = Get_le16(pSv);
      ((unsigned short *)pDv)[1] = Get_le16(pSv + 2);
      ((unsigned short *)pDv)[2] = Get_le16(pSv + 4);
      V0.x = pDv[0];
      V0.y = pDv[1];
      V0.z = pDv[2];
      pDv[0] = V0.x;
      pDv[1] = V0.y;
      pDv[2] = V0.z;
      pDv[3] = 0;
      pSv += 8;
      pDv += 4;
    }
  }
  p2 = pNorm;
  while ((p2 = p2->next) != 0) {
    pSv = (uchar *)(Src + ((GXT_BLOCK *)p2->c)->Ofs / 4);
    pDv = (short *)(Dst + ((GXT_BLOCK *)p2->c)->Ofs / 4);
    Nnum = ((GXT_BLOCK *)p2->c)->Num;
    for (i = 0; i < Nnum; i++) {
      ((unsigned short *)pDv)[0] = Get_le16(pSv);
      ((unsigned short *)pDv)[1] = Get_le16(pSv + 2);
      ((unsigned short *)pDv)[2] = Get_le16(pSv + 4);
      V1.x = pDv[0];
      V1.y = pDv[1];
      V1.z = pDv[2];
      pDv[0] = V1.x;
      pDv[1] = V1.y;
      pDv[2] = V1.z;
      pDv[3] = 0;
      pSv += 8;
      pDv += 4;
    }
  }
  pw = Dst;
  Num = pOut[2];
  for (i = 0; i < Num; i++) {
    pw[0] = pw[0] + (ulong)Dst;
    pw[2] = pw[2] + (ulong)Dst;
    pw[4] = pw[4] + (ulong)Dst;
    pw += 7;
  }
  DCStoreRange(pOut, Len);
  Gxt_list_free(pPrim);
  Gxt_list_free(pVert);
  Gxt_list_free(pNorm);
  if (!Size) Sys_heap_free(&Sys_heap, pBuf);
  pBuf = 0;
  return pOut;
}

long Gxt_tmd_draw(TMD *pModel, long a, long b, void *pEm, float (*pView)[4]) {
  float Mtx0[3][4];
  float Mtx1[3][4];
  float Mtx2[3][4];
  TMD_OBJ *p;
  ulong i;
  PARTS_W *pParts;
  ENEMY_WORK *pE;
  if (!pModel) return 0;
  GXInvalidateTexAll();
  if (G.System_flg & SYS_DOOR) {
    p = &pModel->Obj[*(long *)pEm * 2];
    Gxt_obj_draw(p, a, b);
    Gxt_obj_draw(p + 1, a, b);
  } else {
    p = pModel->Obj;
    if (pEm) {
      pE = pEm;
      pParts = pE->pSin_parts_ptr;
      for (i = 0; i < pE->Parts_num; i++) {
        if (pParts->Be_flg & PARTS_ON) {
          Matrix_to_mtx(&pParts->Workm, Mtx0);
          PSMTXConcat(pView, Mtx0, Mtx1);
          GXLoadPosMtxImm(Mtx1, 0);
          PSMTXInverse(Mtx1, Mtx2);
          PSMTXTranspose(Mtx2, Mtx1);
          GXLoadNrmMtxImm(Mtx1, 0);
          Gxt_obj_draw(p, a, b);
          Gxt_obj_draw(p + 1, a, b);
          p += 2;
          pParts++;
        }
      }
    } else {
      for (i = 0; i < pModel->Head.nObj; i++) {
        Gxt_obj_draw(p, a, b);
        p++;
      }
    }
  }
  return 1;
}

long Gxt_obj_draw(TMD_OBJ *p, long a, long b) {
  uchar *q;
  ulong i;
  uchar *r;
  GXInvalidateVtxCache();
  GXSetArray(9, p->pVert, 8);
  GXSetArray(10, p->pNormal, 8);
  q = (uchar *)p->pPrim;
  r = q;
  for (i = 0; i < p->nPrim; i++) {
    Gxt_prim_draw(p, q, a, b);
    r += (q[2] + 1) * 4;
    q = r;
  }
  return 1;
}

/* Primitive packets of a converted TMD object: polygon, lit per face (F) or vertex (G), textured (T), without
   lighting (N), or with a color per vertex (G at the end). */
typedef struct {
  uchar Mode, Flag; /* primitive type and options */
  uchar Olen, Ilen;
} GXT_PRIM;
typedef struct {
  GXT_PRIM h;
  GXColor Col;
  unsigned short v0, v1;
} GXT_LF2;
typedef struct {
  GXT_PRIM h;
  ulong c0, c1;
  unsigned short v0, v1;
} GXT_LG2;
typedef struct {
  GXT_PRIM h;
  GXColor Col;
  unsigned short v0, v1, v2;
} GXT_NF3;
typedef struct {
  GXT_PRIM h;
  ulong c0, c1, c2;
  unsigned short v0, v1, v2;
} GXT_NG3;
typedef struct {
  GXT_PRIM h;
  uchar tu0, tv0;
  unsigned short clut;
  uchar tu1, tv1;
  unsigned short tpage;
  uchar tu2, tv2;
  unsigned short p;
  GXColor Col;
  unsigned short v0, v1, v2;
} GXT_TNF3;
typedef struct {
  GXT_PRIM h;
  uchar tu0, tv0;
  unsigned short clut;
  uchar tu1, tv1;
  unsigned short tpage;
  uchar tu2, tv2;
  unsigned short p;
  ulong c0, c1, c2;
  unsigned short v0, v1, v2;
} GXT_TNG3;
typedef struct {
  GXT_PRIM h;
  GXColor Col;
  unsigned short n0, v0, v1, v2;
} GXT_F3;
typedef struct {
  GXT_PRIM h;
  GXColor Col;
  unsigned short n0, v0, n1, v1, n2, v2;
} GXT_G3;
typedef struct {
  GXT_PRIM h;
  ulong c0, c1, c2;
  unsigned short n0, v0, v1, v2;
} GXT_F3G;
typedef struct {
  GXT_PRIM h;
  ulong c0, c1, c2;
  unsigned short n0, v0, n1, v1, n2, v2;
} GXT_G3G;
typedef struct {
  GXT_PRIM h;
  uchar tu0, tv0;
  unsigned short clut;
  uchar tu1, tv1;
  unsigned short tpage;
  uchar tu2, tv2;
  unsigned short p;
  unsigned short n0, v0, v1, v2;
} GXT_TF3;
typedef struct {
  GXT_PRIM h;
  uchar tu0, tv0;
  unsigned short clut;
  uchar tu1, tv1;
  unsigned short tpage;
  uchar tu2, tv2;
  unsigned short p;
  unsigned short n0, v0, n1, v1, n2, v2;
} GXT_TG3;
typedef struct {
  GXT_PRIM h;
  GXColor Col;
  unsigned short v0, v1, v2, v3;
} GXT_NF4;
typedef struct {
  GXT_PRIM h;
  ulong c0, c1, c2, c3;
  unsigned short v0, v1, v2, v3;
} GXT_NG4;
typedef struct {
  GXT_PRIM h;
  uchar tu0, tv0;
  unsigned short clut;
  uchar tu1, tv1;
  unsigned short tpage;
  uchar tu2, tv2;
  unsigned short p;
  uchar tu3, tv3;
  unsigned short p1;
  GXColor Col;
  unsigned short v0, v1, v2, v3;
} GXT_TNF4;
typedef struct {
  GXT_PRIM h;
  uchar tu0, tv0;
  unsigned short clut;
  uchar tu1, tv1;
  unsigned short tpage;
  uchar tu2, tv2;
  unsigned short p;
  uchar tu3, tv3;
  unsigned short p1;
  ulong c0, c1, c2, c3;
  unsigned short v0, v1, v2, v3;
} GXT_TNG4;
typedef struct {
  GXT_PRIM h;
  GXColor Col;
  unsigned short n0, v0, v1, v2, v3;
} GXT_F4;
typedef struct {
  GXT_PRIM h;
  GXColor Col;
  unsigned short n0, v0, n1, v1, n2, v2, n3, v3;
} GXT_G4;
typedef struct {
  GXT_PRIM h;
  ulong c0, c1, c2, c3;
  unsigned short n0, v0, v1, v2, v3;
} GXT_F4G;
typedef struct {
  GXT_PRIM h;
  ulong c0, c1, c2, c3;
  unsigned short n0, v0, n1, v1, n2, v2, n3, v3;
} GXT_G4G;
typedef struct {
  GXT_PRIM h;
  uchar tu0, tv0;
  unsigned short clut;
  uchar tu1, tv1;
  unsigned short tpage;
  uchar tu2, tv2;
  unsigned short p;
  uchar tu3, tv3;
  unsigned short p1;
  unsigned short n0, v0, v1, v2, v3;
} GXT_TF4;
typedef struct {
  GXT_PRIM h;
  uchar tu0, tv0;
  unsigned short clut;
  uchar tu1, tv1;
  unsigned short tpage;
  uchar tu2, tv2;
  unsigned short p;
  uchar tu3, tv3;
  unsigned short p1;
  unsigned short n0, v0, n1, v1, n2, v2, n3, v3;
} GXT_TG4;

static inline void GXPosition1x16(unsigned short x) {
  GXWGFifo.u16 = x;
}

static inline void GXNormal1x16(unsigned short x) {
  GXWGFifo.u16 = x;
}

static inline void GXColor1u32(ulong c) {
  GXWGFifo.u32 = c;
}

static inline void GXTexCoord2u16(unsigned short s, unsigned short t) {
  GXWGFifo.u16 = s;
  GXWGFifo.u16 = t;
}

/* Texture page No of a packet and its size. */
#define PRIM_TEX(p)                  \
  No = (p)->tpage & 0x1F;            \
  w = Gxt_page_tbl[No]->w;           \
  h = Gxt_page_tbl[No]->h

/* Texel position to a 1.15 texture coordinate. */
#define PRIM_UV(n, m) ((n) << 15) / ((m) - 1U)

#define PRIM_TEX_LOAD(p)                                                                            \
  Gxt_tex_set(Gxt_page_tbl[No], (p)->clut, Tlut);                                                   \
  if (Sys_conf.Flg & 0x2000) {                                                                   \
    GXInitTexObjLOD(Gxt_page_tbl[No]->obj, 0, 0, Gxt_lod_zero, Gxt_lod_zero,              \
                    Gxt_lod_zero, 0, 0, 0);                                                    \
  } else {                                                                                          \
    GXInitTexObjLOD(Gxt_page_tbl[No]->obj, 1, 1, Gxt_lod_zero, Gxt_lod_zero,              \
                    Gxt_lod_zero, 0, 0, 0);                                                    \
  }

/* Draws one converted packet. */
long Gxt_prim_draw(TMD_OBJ *pObj, GXT_PRIM *p, long Fmt, long Tlut) {
  GXT_PRIM *pHead;
  GXT_LF2 *pLF2;
  GXT_LG2 *pLG2;
  GXT_NF3 *pNF3;
  GXT_NG3 *pNG3;
  GXT_TNG3 *pTNG3;
  GXT_F3 *pF3;
  GXT_G3 *pG3;
  GXT_F3G *pF3G;
  GXT_G3G *pG3G;
  GXT_TF3 *pTF3;
  GXT_TG3 *pTG3;
  GXT_NF4 *pNF4;
  GXT_NG4 *pNG4;
  GXT_TNF4 *pTNF4;
  GXT_TNG4 *pTNG4;
  GXT_F4 *pF4;
  GXT_G4 *pG4;
  GXT_F4G *pF4G;
  GXT_G4G *pG4G;
  GXT_TF4 *pTF4;
  GXT_TG4 *pTG4;
  GXT_TNF3 *pTNF3;
  unsigned short No;
  unsigned short w;
  unsigned short h;
  unsigned short s0;
  unsigned short t0;
  unsigned short s1;
  unsigned short t1;
  unsigned short s2;
  unsigned short t2;
  unsigned short s3;
  unsigned short t3;
  unsigned short Type;
  if (!p) return 0;
  pHead = p;
  GXClearVtxDesc();
  if (Gxt_prim_mode != p->Mode) {
    if (p->Mode & 4) {
      GXSetNumTexGens(1);
      if (Sys_conf.Flg & 0x4000) {
        if (p->Flag & 1) {
          GXSetTevOp(0, 3);
        } else {
          GXSetTevOp(0, 0);
        }
      } else if (p->Flag & 1) {
        GXSetTevOp(0, 3);
        GXSetTevOp(1, 3);
      } else {
        D_put_tev_set(0, 0);
        D_put_tev_set(1, 12);
      }
    } else {
      GXSetNumTexGens(0);
      if (Sys_conf.Flg & 0x4000) {
        GXSetTevOp(0, 4);
      } else {
        GXSetTevOp(0, 4);
        GXSetTevOp(1, 4);
      }
    }
    if (Sys_conf.Flg & 0x4000) {
      if (p->Mode & 2) {
        GXSetAlphaCompare(4, 0, 0, 4, 0);
      } else {
        GXSetAlphaCompare(6, 0xFF, 0, 6, 0xFF);
      }
    } else {
      GXSetAlphaCompare(4, 0, 0, 4, 0);
    }
    Gxt_prim_mode = p->Mode;
  }
  if (Gxt_prim_flag != p->Flag) {
    if (p->Flag & 2) {
      GXSetCullMode(0);
    } else {
      GXSetCullMode(2);
    }
  }
  Type = (p->Mode & ~2) | ((p->Flag & ~2) << 8);
  switch (Type) {
  case 0x140:
    pLF2 = (GXT_LF2 *)p;
    GXSetChanMatColor(4, pLF2->Col);
    GXSetVtxDesc(9, 3);
    GXBegin(0xA8, Fmt, 2);
    GXPosition1x16((long)pLF2->v0);
    GXPosition1x16((long)pLF2->v1);
    break;
  case 0x150:
    pLG2 = (GXT_LG2 *)p;
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(11, 1);
    GXBegin(0xA8, Fmt, 2);
    GXPosition1x16((long)pLG2->v0);
    GXColor1u32(pLG2->c0);
    GXPosition1x16((long)pLG2->v1);
    GXColor1u32(pLG2->c1);
    break;
  case 0x164:
  case 0x16C:
  case 0x174:
  case 0x17C:
    break;
  case 0x121:
    pNF3 = (GXT_NF3 *)p;
    GXSetChanMatColor(4, pNF3->Col);
    GXSetVtxDesc(9, 3);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pNF3->v0);
    GXPosition1x16((long)pNF3->v1);
    GXPosition1x16((long)pNF3->v2);
    break;
  case 0x131:
    pNG3 = (GXT_NG3 *)p;
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(11, 1);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pNG3->v0);
    GXColor1u32(pNG3->c0);
    GXPosition1x16((long)pNG3->v1);
    GXColor1u32(pNG3->c1);
    GXPosition1x16((long)pNG3->v2);
    GXColor1u32(pNG3->c2);
    break;
  case 0x125:
    pTNF3 = (GXT_TNF3 *)p;
    PRIM_TEX(pTNF3);
    s0 = PRIM_UV(pTNF3->tu0, w);
    t0 = PRIM_UV(pTNF3->tv0, h);
    s1 = PRIM_UV(pTNF3->tu1, w);
    t1 = PRIM_UV(pTNF3->tv1, h);
    s2 = PRIM_UV(pTNF3->tu2, w);
    t2 = PRIM_UV(pTNF3->tv2, h);
    PRIM_TEX_LOAD(pTNF3);
    GXSetChanMatColor(4, pTNF3->Col);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(13, 1);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pTNF3->v0);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)pTNF3->v1);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)pTNF3->v2);
    GXTexCoord2u16(s2, t2);
    break;
  case 0x135:
    pTNG3 = (GXT_TNG3 *)p;
    PRIM_TEX(pTNG3);
    s0 = PRIM_UV(pTNG3->tu0, w);
    t0 = PRIM_UV(pTNG3->tv0, h);
    s1 = PRIM_UV(pTNG3->tu1, w);
    t1 = PRIM_UV(pTNG3->tv1, h);
    s2 = PRIM_UV(pTNG3->tu2, w);
    t2 = PRIM_UV(pTNG3->tv2, h);
    PRIM_TEX_LOAD(pTNG3);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pTNG3->v0);
    GXColor1u32(pTNG3->c0);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)pTNG3->v1);
    GXColor1u32(pTNG3->c1);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)pTNG3->v2);
    GXColor1u32(pTNG3->c2);
    GXTexCoord2u16(s2, t2);
    break;
  case 0x20:
    pF3 = (GXT_F3 *)p;
    GXSetChanMatColor(4, pF3->Col);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pF3->v0);
    GXNormal1x16((long)pF3->n0);
    GXPosition1x16((long)pF3->v1);
    GXNormal1x16((long)pF3->n0);
    GXPosition1x16((long)pF3->v2);
    GXNormal1x16((long)pF3->n0);
    break;
  case 0x30:
    pG3 = (GXT_G3 *)p;
    GXSetChanMatColor(4, pG3->Col);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pG3->v0);
    GXNormal1x16((long)pG3->n0);
    GXPosition1x16((long)pG3->v1);
    GXNormal1x16((long)pG3->n1);
    GXPosition1x16((long)pG3->v2);
    GXNormal1x16((long)pG3->n2);
    break;
  case 0x420:
    pF3G = (GXT_F3G *)p;
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXSetVtxDesc(11, 1);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pF3G->v0);
    GXNormal1x16((long)pF3G->n0);
    GXColor1u32(pF3G->c0);
    GXPosition1x16((long)pF3G->v1);
    GXNormal1x16((long)pF3G->n0);
    GXColor1u32(pF3G->c1);
    GXPosition1x16((long)pF3G->v2);
    GXNormal1x16((long)pF3G->n0);
    GXColor1u32(pF3G->c2);
    break;
  case 0x430:
    pG3G = (GXT_G3G *)p;
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXSetVtxDesc(11, 1);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pG3G->v0);
    GXNormal1x16((long)pG3G->n0);
    GXColor1u32(pG3G->c0);
    GXPosition1x16((long)pG3G->v1);
    GXNormal1x16((long)pG3G->n1);
    GXColor1u32(pG3G->c1);
    GXPosition1x16((long)pG3G->v2);
    GXNormal1x16((long)pG3G->n2);
    GXColor1u32(pG3G->c2);
    break;
  case 0x24:
    pTF3 = (GXT_TF3 *)p;
    PRIM_TEX(pTF3);
    s0 = PRIM_UV(pTF3->tu0, w);
    t0 = PRIM_UV(pTF3->tv0, h);
    s1 = PRIM_UV(pTF3->tu1, w);
    t1 = PRIM_UV(pTF3->tv1, h);
    s2 = PRIM_UV(pTF3->tu2, w);
    t2 = PRIM_UV(pTF3->tv2, h);
    PRIM_TEX_LOAD(pTF3);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXSetVtxDesc(13, 1);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pTF3->v0);
    GXNormal1x16((long)pTF3->n0);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)pTF3->v1);
    GXNormal1x16((long)pTF3->n0);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)pTF3->v2);
    GXNormal1x16((long)pTF3->n0);
    GXTexCoord2u16(s2, t2);
    break;
  case 0x34:
    pTG3 = (GXT_TG3 *)p;
    PRIM_TEX(pTG3);
    s0 = PRIM_UV(pTG3->tu0, w);
    t0 = PRIM_UV(pTG3->tv0, h);
    s1 = PRIM_UV(pTG3->tu1, w);
    t1 = PRIM_UV(pTG3->tv1, h);
    s2 = PRIM_UV(pTG3->tu2, w);
    t2 = PRIM_UV(pTG3->tv2, h);
    PRIM_TEX_LOAD(pTG3);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXSetVtxDesc(13, 1);
    GXBegin(0x90, Fmt, 3);
    GXPosition1x16((long)pTG3->v0);
    GXNormal1x16((long)pTG3->n0);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)pTG3->v1);
    GXNormal1x16((long)pTG3->n1);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)pTG3->v2);
    GXNormal1x16((long)pTG3->n2);
    GXTexCoord2u16(s2, t2);
    break;
  case 0x129:
    pNF4 = (GXT_NF4 *)p;
    GXSetChanMatColor(4, pNF4->Col);
    GXSetVtxDesc(9, 3);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pNF4->v0);
    GXPosition1x16((long)pNF4->v1);
    GXPosition1x16((long)pNF4->v3);
    GXPosition1x16((long)pNF4->v2);
    break;
  case 0x139:
    pNG4 = (GXT_NG4 *)p;
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(11, 1);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pNG4->v0);
    GXColor1u32(pNG4->c0);
    GXPosition1x16((long)pNG4->v1);
    GXColor1u32(pNG4->c1);
    GXPosition1x16((long)pNG4->v3);
    GXColor1u32(pNG4->c3);
    GXPosition1x16((long)pNG4->v2);
    GXColor1u32(pNG4->c2);
    break;
  case 0x12D:
    pTNF4 = (GXT_TNF4 *)p;
    PRIM_TEX(pTNF4);
    s0 = PRIM_UV(pTNF4->tu0, w);
    t0 = PRIM_UV(pTNF4->tv0, h);
    s1 = PRIM_UV(pTNF4->tu1, w);
    t1 = PRIM_UV(pTNF4->tv1, h);
    s2 = PRIM_UV(pTNF4->tu2, w);
    t2 = PRIM_UV(pTNF4->tv2, h);
    s3 = PRIM_UV(pTNF4->tu3, w);
    t3 = PRIM_UV(pTNF4->tv3, h);
    PRIM_TEX_LOAD(pTNF4);
    GXSetChanMatColor(4, pTNF4->Col);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(13, 1);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pTNF4->v0);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)pTNF4->v1);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)pTNF4->v3);
    GXTexCoord2u16(s3, t3);
    GXPosition1x16((long)pTNF4->v2);
    GXTexCoord2u16(s2, t2);
    break;
  case 0x13D:
    pTNG4 = (GXT_TNG4 *)p;
    PRIM_TEX(pTNG4);
    s0 = PRIM_UV(pTNG4->tu0, w);
    t0 = PRIM_UV(pTNG4->tv0, h);
    s1 = PRIM_UV(pTNG4->tu1, w);
    t1 = PRIM_UV(pTNG4->tv1, h);
    s2 = PRIM_UV(pTNG4->tu2, w);
    t2 = PRIM_UV(pTNG4->tv2, h);
    s3 = PRIM_UV(pTNG4->tu3, w);
    t3 = PRIM_UV(pTNG4->tv3, h);
    PRIM_TEX_LOAD(pTNG4);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(11, 1);
    GXSetVtxDesc(13, 1);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pTNG4->v0);
    GXColor1u32(pTNG4->c0);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)pTNG4->v1);
    GXColor1u32(pTNG4->c1);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)pTNG4->v3);
    GXColor1u32(pTNG4->c3);
    GXTexCoord2u16(s3, t3);
    GXPosition1x16((long)pTNG4->v2);
    GXColor1u32(pTNG4->c2);
    GXTexCoord2u16(s2, t2);
    break;
  case 0x28:
    pF4 = (GXT_F4 *)p;
    GXSetChanMatColor(4, pF4->Col);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pF4->v0);
    GXNormal1x16((long)pF4->n0);
    GXPosition1x16((long)pF4->v1);
    GXNormal1x16((long)pF4->n0);
    GXPosition1x16((long)pF4->v3);
    GXNormal1x16((long)pF4->n0);
    GXPosition1x16((long)pF4->v2);
    GXNormal1x16((long)pF4->n0);
    break;
  case 0x38:
    pG4 = (GXT_G4 *)p;
    GXSetChanMatColor(4, pG4->Col);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pG4->v0);
    GXNormal1x16((long)pG4->n0);
    GXPosition1x16((long)pG4->v1);
    GXNormal1x16((long)pG4->n1);
    GXPosition1x16((long)pG4->v3);
    GXNormal1x16((long)pG4->n3);
    GXPosition1x16((long)pG4->v2);
    GXNormal1x16((long)pG4->n2);
    break;
  case 0x428:
    pF4G = (GXT_F4G *)p;
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXSetVtxDesc(11, 1);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pF4G->v0);
    GXNormal1x16((long)pF4G->n0);
    GXColor1u32(pF4G->c0);
    GXPosition1x16((long)pF4G->v1);
    GXNormal1x16((long)pF4G->n0);
    GXColor1u32(pF4G->c1);
    GXPosition1x16((long)pF4G->v3);
    GXNormal1x16((long)pF4G->n0);
    GXColor1u32(pF4G->c3);
    GXPosition1x16((long)pF4G->v2);
    GXNormal1x16((long)pF4G->n0);
    GXColor1u32(pF4G->c2);
    break;
  case 0x438:
    pG4G = (GXT_G4G *)p;
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXSetVtxDesc(11, 1);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pG4G->v0);
    GXNormal1x16((long)pG4G->n0);
    GXColor1u32(pG4G->c0);
    GXPosition1x16((long)pG4G->v1);
    GXNormal1x16((long)pG4G->n1);
    GXColor1u32(pG4G->c1);
    GXPosition1x16((long)pG4G->v3);
    GXNormal1x16((long)pG4G->n3);
    GXColor1u32(pG4G->c3);
    GXPosition1x16((long)pG4G->v2);
    GXNormal1x16((long)pG4G->n2);
    GXColor1u32(pG4G->c2);
    break;
  case 0x2C:
    pTF4 = (GXT_TF4 *)p;
    PRIM_TEX(pTF4);
    s0 = PRIM_UV(pTF4->tu0, w);
    t0 = PRIM_UV(pTF4->tv0, h);
    s1 = PRIM_UV(pTF4->tu1, w);
    t1 = PRIM_UV(pTF4->tv1, h);
    s2 = PRIM_UV(pTF4->tu2, w);
    t2 = PRIM_UV(pTF4->tv2, h);
    s3 = PRIM_UV(pTF4->tu3, w);
    t3 = PRIM_UV(pTF4->tv3, h);
    PRIM_TEX_LOAD(pTF4);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXSetVtxDesc(13, 1);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pTF4->v0);
    GXNormal1x16((long)pTF4->n0);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)pTF4->v1);
    GXNormal1x16((long)pTF4->n0);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)pTF4->v3);
    GXNormal1x16((long)pTF4->n0);
    GXTexCoord2u16(s3, t3);
    GXPosition1x16((long)pTF4->v2);
    GXNormal1x16((long)pTF4->n0);
    GXTexCoord2u16(s2, t2);
    break;
  case 0x3C:
    pTG4 = (GXT_TG4 *)p;
    PRIM_TEX(pTG4);
    s0 = PRIM_UV(pTG4->tu0, w);
    t0 = PRIM_UV(pTG4->tv0, h);
    s1 = PRIM_UV(pTG4->tu1, w);
    t1 = PRIM_UV(pTG4->tv1, h);
    s2 = PRIM_UV(pTG4->tu2, w);
    t2 = PRIM_UV(pTG4->tv2, h);
    s3 = PRIM_UV(pTG4->tu3, w);
    t3 = PRIM_UV(pTG4->tv3, h);
    PRIM_TEX_LOAD(pTG4);
    GXSetVtxDesc(9, 3);
    GXSetVtxDesc(10, 3);
    GXSetVtxDesc(13, 1);
    GXBegin(0x80, Fmt, 4);
    GXPosition1x16((long)pTG4->v0);
    GXNormal1x16((long)pTG4->n0);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)pTG4->v1);
    GXNormal1x16((long)pTG4->n1);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)pTG4->v3);
    GXNormal1x16((long)pTG4->n3);
    GXTexCoord2u16(s3, t3);
    GXPosition1x16((long)pTG4->v2);
    GXNormal1x16((long)pTG4->n2);
    GXTexCoord2u16(s2, t2);
    break;
  }
  return 1;
}
#endif

long Gxt_model_gx_set(long Fmt, GXColor *pAmb, GXColor *pMat) {
  GXSetVtxAttrFmt(Fmt, 9, 1, 3, 0);
  GXSetVtxAttrFmt(Fmt, 10, 0, 3, 12);
  GXSetVtxAttrFmt(Fmt, 11, 1, 5, 0);
  GXSetVtxAttrFmt(Fmt, 13, 1, 2, 15);
  GXSetNumTexGens(1);
  GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
  GXSetNumChans(1);
  GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
  GXSetChanCtrl(2, 0, 0, 0, 0, 0, 2);
  GXSetChanAmbColor(4, *pAmb);
  GXSetChanMatColor(4, *pMat);
  GXSetCullMode(2);
  GXSetLineWidth(6, 0);
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  GXSetBlendMode(1, 4, 5, 15);
  GXSetZMode(1, 3, 1);
  if (Sys_conf.Flg & 0x4000) {
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 4);
    D_put_tev_set(0, 0);
    GXSetAlphaCompare(6, 0xFF, 0, 6, 0xFF);
  } else {
    GXSetNumTevStages(2);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOrder(1, 0, 0, 4);
    D_put_tev_set(0, 0);
    D_put_tev_set(1, 12);
    GXSetAlphaCompare(4, 0, 0, 4, 0);
  }
  GXSetZCompLoc(0);
  return 1;
}

void Gxt_list_init(void) {
  register long i;
  for (i = 0; i < 0x910; i++) {
    Gxt_list_buf[i].a = 0;
    Gxt_list_buf[i].prev = 0;
    Gxt_list_buf[i].next = 0;
    Gxt_list_buf[i].c = 0;
  }
}

long Gxt_list_clear(GXT_LIST *p) {
  if (p) {
    p->a = 0;
    p->prev = 0;
    p->next = 0;
    p->c = 0;
  }
}

static inline GXT_LIST *List_alloc(void) {
  long i;
  for (i = 0; i < 0x910; i++) {
    if (Gxt_list_buf[i].a == 0 && Gxt_list_buf[i].prev == 0 && Gxt_list_buf[i].next == 0 && Gxt_list_buf[i].c == 0) {
      Gxt_list_buf[i].a = (GXT_LIST *)1;
      return &Gxt_list_buf[i];
    }
  }
  return 0;
}

GXT_LIST *Gxt_list_add(GXT_LIST *p) {
  GXT_LIST *n, *t;
  n = List_alloc();
  n->c = 0;
  if (!p) {
    n->a = n;
    n->prev = 0;
    n->next = 0;
    return n;
  }
  t = p->next;
  if (!t) {
    n->a = p->a;
    n->prev = p;
    n->next = 0;
    p->next = n;
  } else {
    n->a = p->a;
    n->prev = p;
    n->next = t;
    t->prev = n;
    p->next = n;
  }
  return n;
}

GXT_LIST *Gxt_list_del(GXT_LIST *p) {
  register GXT_LIST *r = p->prev;
  if (!r) return 0;
  if (p->next) p->next->prev = p->prev;
  if (p->prev) p->prev->next = p->next;
  Gxt_list_clear(p);
  return r;
}

void Gxt_list_free(GXT_LIST *p) {
  if (p->next) Gxt_list_free(p->next);
  Gxt_list_clear(p);
}
