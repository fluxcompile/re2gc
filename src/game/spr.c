#include "re2.h"
#include "d_put.h"
#include "debug_print.h"
#include "gxt.h"
#include "heap.h"
#include "main.h"
#include "msl_func.h"
#include "spr.h"
#include "system.h"
#include "tera.h"

long Tera_sprt_abr_set(short a, short b, SPRT *pSp, float z, uchar tex, ushort n, ushort f);
void Tera_fill_set(short Type, short Abr, float x, float y, float z, short w, short h, short c, float s, uchar r, uchar g,
                 uchar b, uchar a);

long Spr_page_tex_no(long n) {
  long tp = n;
  switch (n) {
  case 10:
    tp = 0x60;
    break;
  case 11:
    tp = 0x61;
    break;
  case 12:
    tp = 0x62;
    break;
  case 13:
    tp = 0x63;
    break;
  case 14:
    tp = 0x64;
    break;
  case 15:
    tp = 0x65;
    break;
  case 0:
    tp = 0x66;
    break;
  case 1:
    tp = 0x67;
    break;
  case 2:
    tp = 0x68;
    break;
  case 3:
    tp = 0x69;
    break;
  case 4:
    tp = 0x6a;
    break;
  case 5:
    tp = 0x6b;
    break;
  case 6:
    tp = 0x6c;
    break;
  case 7:
    tp = 0x6d;
    break;
  case 16:
    tp = 0x6e;
    break;
  }
  return tp;
}

void func_B4814(long No) {
  DEBUG_PRINT("tim %d\n", No);
}

void Spr_tex_free(long No) {
  Tera_tex_clr(No);
}

void Spr_page_free(long No) {
  No = Spr_page_tex_no(No);
  Tera_tex_clr(No);
}

long Spr_bg_load(void *p) {
  return 1;
}

void Spr_bg_tex_free(void) {
  Tera_tex_clr(0xbd);
  Tera_tex_clr(0xbe);
}

void Spr_bg_req(void) {
  Sys_work.Draw_flg |= 0x200;
}

void Spr_bg_scrl_req(void) {
  Sys_work.Draw_flg |= 0x400;
}

void Spr_page_clut_pos(long n, long *pU, long *pV) {
  switch (n) {
  case 10:
    *pU = 0;
    *pV = 0;
    break;
  case 11:
    *pU = 0;
    *pV = 8;
    break;
  case 0:
    *pU = 0;
    *pV = 0x15;
    break;
  case 1:
    *pU = 0;
    *pV = 0x25;
    break;
  case 2:
    *pU = 0;
    *pV = 0x35;
    break;
  case 3:
    *pU = 0;
    *pV = 0x45;
    break;
  case 4:
    *pU = 0;
    *pV = 0x55;
    break;
  case 5:
    *pU = 0;
    *pV = 0x65;
    break;
  case 6:
    *pU = 0;
    *pV = 0x75;
    break;
  case 7:
    *pU = 0;
    *pV = 0x85;
    break;
  case 16:
    *pU = 0;
    *pV = 0x95;
    break;
  }
}

#define TP_CASES \
  case 0:        \
  case 1:        \
  case 2:        \
  case 3:        \
  case 4:        \
  case 5:        \
  case 6:        \
  case 7:        \
  case 10:       \
  case 11:       \
  case 16

void Spr_page_clut_set(long n) {
  long a[16];
  long b[16];
  long c[16];
  long d[16];
  long u;
  long v;
  long x;
  long y;
  long cnt;
  long i;

  switch (n) {
  TP_CASES:
    x = 0x300;
    y = 0x1e0;
  }
  Spr_page_clut_pos(n, &u, &v);
  switch (n) {
  case 10:
    cnt = 8;
    for (i = 0; i < cnt; i++) {
      a[i] = x;
      b[i] = y + i;
      c[i] = u;
      d[i] = v + i;
    }
    break;
  case 11:
    cnt = 11;
    for (i = 0; i < cnt; i++) {
      a[i] = x;
      b[i] = y + i;
      c[i] = u;
      d[i] = v + i;
    }
    break;
  case 0:
  case 1:
  case 2:
  case 3:
  case 4:
  case 5:
  case 6:
  case 7:
    cnt = 8;
    for (i = 0; i < cnt; i++) {
      a[i] = x;
      b[i] = y + i;
      c[i] = u;
      d[i] = v + i;
    }
    break;
  case 16:
    cnt = 16;
    for (i = 0; i < cnt; i++) {
      a[i] = x + i * 16;
      b[i] = y;
      c[i] = u + i * 16;
      d[i] = v;
    }
    break;
  }
  switch (n) {
  TP_CASES:
    for (i = 0; i < cnt; i++) {
      Gxt_tlut_move(a[i], b[i], c[i], d[i]);
    }
  }
}

long Spr_tim_load(void *p, long n, long Mode) {
  long x = 0;
  long y = 0;
  char *pName;
  short Tpage;
  long t;

  if (Mode == 1) {
    pName = p;
  } else {
    pName = "non";
  }
  DEBUG_PRINT("tim %s to page %d\n", (const char *)pName, n);
  t = n;
  switch (t) {
  TP_CASES:
    x = 0x300;
    y = 0x1e0;
  }
  Tpage = (x >> 4) | (y << 6);
  if (n >= 0x60) {
    Tpage |= 0x8000;
  }
  Tera_tex_load(n, p, 1, Tpage);
  return 1;
}

long Spr_page_load(void *p, long n, long Mode) {
  long x = 0;
  long y = 0;
  long tp = n;
  char *pName;
  long t;

  if (Mode == 1) {
    pName = p;
  } else {
    pName = "non";
  }
  DEBUG_PRINT("tim %s to page %d\n", (const char *)pName, n);
  t = n;
  switch (t) {
  TP_CASES:
    x = 0x300;
    y = 0x1e0;
  }
  tp = Spr_page_tex_no(n);
  Tera_tex_load(tp, p, 1, (x >> 4) | (y << 6) | 0x8000);
  Spr_page_clut_set(n);
  return 1;
}

long Psp_page_load(void *tim_ptr, long n, long a, uchar r, uchar g, uchar b) {
  long x = 0;
  long y = 0;
  long tp = n;
  long t;

  DEBUG_PRINT("tim %x to page %d (%d, %d), color %d %d %d\n", tim_ptr, n, x, y, r, g, b);
  t = n;
  switch (t) {
  TP_CASES:
    x = 0x300;
    y = 0x1e0;
  }
  tp = Spr_page_tex_no(n);
  ((unsigned char *)tim_ptr == (&BG_ADR[163840 + 20])) ? (void)0 : __assert("spr.c", 525, "(unsigned char*)tim_ptr == (&BG_ADR[163840+20])");
  Tera_tex_load(tp, tim_ptr, 1, (x >> 4) | (y << 6) | 0x8000);
  Spr_page_clut_set(n);
  return 1;
}

long Spr_sprt_put(SPRT *pS, long Tp, long Abr, long Clut) {
  SPRT s;

  memcpy(&s, pS, sizeof(SPRT));
  if (pS->code != 2) {
    s.code = 0xff;
    Tera_sprt_set(5, Abr, &s, 10.0f, 0, 1.0f, Tp, Clut);
  } else {
    Tera_sprt_abr_set(5, Abr, &s, 10.0f, Tp, s.tag, Clut);
  }
  return 1;
}

long Spr_sprt_alpha_put(SPRT *pS, long Tp, long Abr, long Clut) {
  SPRT s;

  memcpy(&s, pS, sizeof(SPRT));
  if (s.code & 2) {
    switch (s.tag) {
    case 0:
      s.code = 0xc0;
      break;
    case 1:
      s.code = 0xff;
      break;
    case 2:
      s.code = 0xff;
      break;
    case 3:
      s.code = 0xff;
      break;
    }
  } else {
    s.code = 0xff;
  }
  Tera_sprt_set(5, Abr, &s, 10.0f, 0, 1.0f, Tp, Clut);
  return 1;
}

long Spr_sprt_alpha_put2(SPRT *pS, long Tp, long Abr, long Clut) {
  SPRT s;

  memcpy(&s, pS, sizeof(SPRT));
  if (s.code & 2) {
    switch (s.tag) {
    case 0:
      s.code = 0xc0;
      break;
    case 1:
      s.code = 0xff;
      break;
    case 2:
      s.code = 0xff;
      break;
    case 3:
      s.code = 0xff;
      break;
    }
  } else {
    s.code = 0xff;
  }
  Tera_sprt_set(5, Abr, &s, 12.0f, 0, 1.0f, Tp, Clut);
  return 1;
}

long Spr_sprt_opaque_put(SPRT *pS, long Tp, long Abr, long Clut) {
  pS->code = 0xff;
  Tera_sprt_set(5, Abr, pS, 10.0f, 0, 1.0f, Tp, Clut);
  return 1;
}

long Spr_rect_put(long x, long y, long w, long h, long u, long v, long Clt, long Tp, long Abr, long Clut) {
  SPRT s;

  memset(&s, 0, sizeof(SPRT));
  s.x0 = x;
  s.y0 = y;
  s.w = w;
  s.h = h;
  s.u0 = u;
  s.v0 = v;
  s.clut = Clt;
  s.r0 = s.g0 = s.b0 = 0x80;
  Tera_sprt_abr_set(5, Abr, &s, 10.0f, Tp, 0, Clut);
  return 1;
}

long Spr_ft4_put(POLY_FT4 *p, long Tp, long z, long Clut) {
  POLY_FT4 s;

  memset(&s, 0, sizeof(POLY_FT4));
  memcpy(&s, p, sizeof(POLY_FT4));
  if (s.r0) {
    s.r0 = s.r0 * 2 - 1;
  }
  if (s.g0) {
    s.g0 = s.g0 * 2 - 1;
  }
  if (s.b0) {
    s.b0 = s.b0 * 2 - 1;
  }
  Tera_ft4_set(&s, Tp, z, Clut);
  return 1;
}

long Psp_sprt_put(SPRT *pS, long n, long z) {
  long tx;
  long u = 0;
  long v = 0;
  long tp = n;
  POLY_FT4 s;
  uchar c;

  memset(&s, 0, sizeof(POLY_FT4));
  s.r0 = pS->r0;
  s.g0 = pS->g0;
  s.b0 = pS->b0;
  s.code = pS->code;
  s.x0 = pS->x0;
  s.y0 = pS->y0;
  s.x1 = pS->x0 + pS->w;
  s.y1 = pS->y0;
  s.x2 = pS->x0;
  s.y2 = pS->y0 + pS->h;
  s.x3 = pS->x0 + pS->w;
  s.y3 = pS->y0 + pS->h;
  s.u0 = pS->u0;
  s.v0 = pS->v0;
  s.u1 = pS->u0 + pS->w - 1;
  s.v1 = pS->v0;
  s.u2 = pS->u0;
  s.v2 = pS->v0 + pS->h - 1;
  s.u3 = pS->u0 + pS->w - 1;
  s.v3 = pS->v0 + pS->h - 1;
  s.clut = pS->clut;
  if (0xdfU <= s.u0) {
  }
  c = s.v0;
  tx = (s.tpage >> 16) & 0x1f;
  {
    ulong clut = s.clut;
    u = clut & 0x3f;
    v = (clut >> 6) & 0x1ff;
  }
  tp = n;
  Spr_page_clut_pos(tp, &u, &v);
  tp = Spr_page_tex_no(n);
  Tera_ft4_z_set(&s, tp, z, (u >> 4) | (v << 6), 0);
  return 1;
}

long Psp_sprt_z_put(void) {
  return 1;
}

long Spr_esp_put(POLY_FT4 *pP, long n, float z, ushort Clut) {
  long tx;
  long u = 0;
  long v = 0;
  ulong clut;
  long tp = n;
  POLY_FT4 s;
  uchar c;

  memset(&s, 0, sizeof(POLY_FT4));
  memcpy(&s, pP, sizeof(POLY_FT4));
  if (n == 0) {
  }
  c = s.v0;
  tx = (s.tpage >> 16) & 0x1f;
  clut = s.clut;
  if (tx < 16) {
    u = tx << 6;
  } else {
    u = (tx - 16) << 6;
  }
  tp = Spr_page_tex_no(n);
  Spr_page_clut_pos(n, &u, &v);
  u += clut & 0x3f;
  v += (clut >> 6) & 0x1ff;
  Tera_ft4_z_set(&s, tp, z, (u >> 4) | (v << 6), Clut);
  return 1;
}

long Spr_esp_put2(POLY_FT4 *pP, long n, float z, ushort Clut) {
  long tx;
  long u = 0;
  long v = 0;
  long tp = n;
  POLY_FT4 s;
  ulong clut;

  memset(&s, 0, sizeof(POLY_FT4));
  memcpy(&s, pP, sizeof(POLY_FT4));
  tx = (s.tpage >> 16) & 0x1f;
  clut = s.clut;
  Spr_page_clut_pos(n, &u, &v);
  u += clut & 0x3f;
  v += (clut >> 6) & 0x1ff;
  tp = n;
  tp = Spr_page_tex_no(n);
  Tera_ft4_z_set(&s, tp, z, (u >> 4) | (v << 6), Clut);
  return 1;
}

long Spr_esp_3d_put(POLY_FT4 *pP, long n, float z, ushort Clut) {
  long tx;
  long u = 0;
  long v = 0;
  long tp = n;
  POLY_FT4 s;
  ulong clut;

  memset(&s, 0, sizeof(POLY_FT4));
  memcpy(&s, pP, sizeof(POLY_FT4));
  tx = (s.tpage >> 16) & 0x1f;
  clut = s.clut;
  Spr_page_clut_pos(n, &u, &v);
  u += clut & 0x3f;
  v += (clut >> 6) & 0x1ff;
  tp = n;
  tp = Spr_page_tex_no(n);
  Tera_ft4_z_set(&s, tp, z, (u >> 4) | (v << 6), Clut);
  return 1;
}

long Spr_gt4_put(POLY_GT4 *p, long Tp, long Clut) {
  POLY_GT4 s;

  memset(&s, 0, sizeof(POLY_GT4));
  s = *p;
  s.x0 = p->x0;
  s.y0 = p->y0;
  s.x1 = p->x1;
  s.y1 = p->y1;
  s.x2 = p->x2;
  s.y2 = p->y2;
  s.x3 = p->x3;
  s.y3 = p->y3;
  s.u0 = p->u0;
  s.v0 = p->v0;
  s.u1 = p->u1;
  s.v1 = p->v1;
  s.u2 = p->u2;
  s.v2 = p->v2;
  s.u3 = p->u3;
  s.v3 = p->v3;
  s.r0 = ~((p->r0 << 1) & 0xff);
  s.g0 = ~((p->g0 << 1) & 0xff);
  s.b0 = ~((p->b0 << 1) & 0xff);
  s.r1 = ~((p->r1 << 1) & 0xff);
  s.g1 = ~((p->g1 << 1) & 0xff);
  s.b1 = ~((p->b1 << 1) & 0xff);
  s.r2 = ~((p->r2 << 1) & 0xff);
  s.g2 = ~((p->g2 << 1) & 0xff);
  s.b2 = ~((p->b2 << 1) & 0xff);
  s.r3 = ~((p->r3 << 1) & 0xff);
  s.g3 = ~((p->g3 << 1) & 0xff);
  s.b3 = ~((p->b3 << 1) & 0xff);
  Tera_gt4_set(&s, Tp, 10.0f, Clut);
  return 1;
}

long Spr_die_ft4_put(POLY_FT4 *p, long Tp, float z) {
  POLY_FT4 s;

  memset(&s, 0, sizeof(POLY_FT4));
  memcpy(&s, p, sizeof(POLY_FT4));
  if (s.r0) {
    s.r0 = s.r0 * 2 - 1;
  }
  if (s.g0) {
    s.g0 = s.g0 * 2 - 1;
  }
  if (s.b0) {
    s.b0 = s.b0 * 2 - 1;
  }
  Tera_ft4_set(&s, Tp, 1.0f, z);
  return 1;
}

long Spr_f4_put(POLY_F4 *p, long Abr) {
  long a;
  long w;
  long h;

  w = p->x1 - p->x0;
  h = p->y2 - p->y0;
  a = 0xff;
  if (p->code & 2) {
    switch (p->tag & 0xf) {
    case 1:
      break;
    case 0:
      a = 0x80;
      break;
    case 2:
      a = 0x80;
      if (p->r0 == 0xff) {
        a = 0;
        p->r0 = p->g0 = p->b0 = 0;
      } else {
        a = p->r0;
        p->r0 = p->g0 = p->b0 = 0;
      }
      break;
    }
  }
  Tera_fill_set(5, Abr, w + p->x0 * 2, h + p->y0 * 2, 10.0f, w * 2, h * 2, 0, 1.0f, p->r0, p->g0, p->b0, a);
  return 1;
}

long Spr_tile_put(TILE *p, long z, long Type) {
  long a;

  a = 0xff;
  if (p->code & 2) {
    a = 0x80;
    if (((ulong)p->tag & 0xf) == 2) {
      if (p->r0 == 0xff) {
        a = 0xff;
        p->r0 = p->g0 = p->b0 = 0;
      } else {
        a = p->r0;
        p->r0 = p->g0 = p->b0 = 0;
      }
    }
  }
  Tera_fill_set(Type, 0, p->w + p->x0 * 2, p->h + p->y0 * 2, z, p->w * 2, p->h * 2, 0, 1.0f, p->r0, p->g0, p->b0, a);
  return 1;
}

long Spr_fade_put(TILE *p, long Abr, long Mode) {
  long a;
  long b;

  if (p->code & 2) {
    switch (p->tag & 3) {
    case 0:
      a = 0x80;
      b = 0;
      break;
    case 1:
      a = p->r0;
      p->r0 = p->g0 = p->b0 = 0xff;
      break;
    case 2:
      if (p->r0 == 0xff) {
        a = 0xff;
        p->r0 = p->g0 = p->b0 = 0;
      } else {
        a = p->r0;
        p->r0 = p->g0 = p->b0 = 0;
      }
      b = 0;
      break;
    case 3:
      a = p->r0;
      p->r0 = p->g0 = p->b0 = 0x40;
      break;
    }
  } else {
    a = 0xff;
  }
  if (Mode == 0) {
    Tera_fill_set(5, Abr, p->w + p->x0 * 2, p->h + p->y0 * 2, 10.0f, p->w * 2, p->h * 2, b, 1.0f, p->r0, p->g0, p->b0, a);
  } else {
    Tera_fill_set(9, 9, p->w + p->x0 * 2, p->h + p->y0 * 2, 10.0f, p->w * 2, p->h * 2, b, 1.0f, p->r0, p->g0, p->b0, a);
  }
  return 1;
}

long Spr_line_put(LINE_F2 *p, long Abr, float z) {
  LINE_G2 s;

  memset(&s, 0, sizeof(LINE_G2));
  s.x0 = p->x0 * 2;
  s.y0 = p->y0 * 2;
  s.x1 = p->x1 * 2;
  s.y1 = p->y1 * 2;
  s.r0 = s.r1 = p->r0;
  s.g0 = s.g1 = p->g0;
  s.b0 = s.b1 = p->b0;
  if (p->code & 2) {
    s.code = 0x80;
    s.p1 = 0x80;
  } else {
    s.code = 0xff;
    s.p1 = 0xff;
  }
  Tera_line_set(&s, Abr, z);
  return 1;
}

void func_B63AC(void) {
}

void func_B63B0(long a) {
}

void func_B63B4(void) {
}

static void *pSpr_tmp;

void *Spr_tmp_buf(ulong Size, long Flg) {
  if (Flg == 0) {
    if (pSpr_tmp) {
      Sys_heap_free(&Sys_heap, pSpr_tmp);
    }
  } else {
    pSpr_tmp = Sys_heap_alloc(&Sys_heap, Size);
    return pSpr_tmp;
  }
  return 0;
}

void Spr_shake_ofs_set(long X, long Y) {
  if (!(Moji.Mess_flg & MESSF_ACTIVE) && !(G.System_flg & SYS_PL_DEAD) && !(G.Status_flg & STAT_STATUS_SCREEN)) {
    Disp_work.Ofs_x = X + 7;
    Disp_work.Ofs_y = Y - 2;
    D_put_cam_ofs_all(Disp_work.Ofs_x, Disp_work.Ofs_y);
    Sys_work.Shake_flg = 1;
  }
}

void func_B6510(void) {
}
