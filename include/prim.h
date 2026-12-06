#ifndef PRIM_H
#define PRIM_H

/* Drawing primitives. */

#include "types.h"

typedef struct POLY_F4 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  short x1, y1;           /* 0x0C */
  short x2, y2;           /* 0x10 */
  short x3, y3;           /* 0x14 */
} POLY_F4;

typedef struct POLY_FT4 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar u0, v0;           /* 0x0C */
  ushort clut;            /* 0x0E */
  short x1, y1;           /* 0x10 */
  uchar u1, v1;           /* 0x14 */
  ushort tpage;           /* 0x16 */
  short x2, y2;           /* 0x18 */
  uchar u2, v2;           /* 0x1C */
  ushort pad1;            /* 0x1E */
  short x3, y3;           /* 0x20 */
  uchar u3, v3;           /* 0x24 */
  ushort pad2;            /* 0x26 */
} POLY_FT4;

/* Gouraud textured quad. `code` is the alpha on GC. */
typedef struct POLY_GT4 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar u0, v0;           /* 0x0C */
  ushort clut;            /* 0x0E */
  uchar r1, g1, b1, p1;   /* 0x10 */
  short x1, y1;           /* 0x14 */
  uchar u1, v1;           /* 0x18 */
  ushort tpage;           /* 0x1A */
  uchar r2, g2, b2, p2;   /* 0x1C */
  short x2, y2;           /* 0x20 */
  uchar u2, v2;           /* 0x24 */
  ushort pad2;            /* 0x26 */
  uchar r3, g3, b3, p3;   /* 0x28 */
  short x3, y3;           /* 0x2C */
  uchar u3, v3;           /* 0x30 */
  ushort pad3;            /* 0x32 */
} POLY_GT4;

typedef struct SPRT {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar u0, v0;           /* 0x0C */
  ushort clut;            /* 0x0E */
  short w, h;             /* 0x10 */
} SPRT;

typedef struct SPRT_8 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar u0, v0;           /* 0x0C */
  ushort clut;            /* 0x0E */
} SPRT_8;

typedef struct TILE {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  short w, h;             /* 0x0C */
} TILE;

typedef struct LINE_F2 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  short x1, y1;           /* 0x0C */
} LINE_F2;

typedef struct LINE_G2 {
  ulong tag;              /* 0x00 */
  uchar r0, g0, b0, code; /* 0x04 */
  short x0, y0;           /* 0x08 */
  uchar r1, g1, b1, p1;   /* 0x0C */
  short x1, y1;           /* 0x10 */
} LINE_G2;

#endif
