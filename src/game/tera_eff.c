#include "re2.h"
#include "d_put.h"
#include "debug_print.h"
#include "gc_misc.h"
#include "gx_func.h"
#include "gx_model.h"
#include "gx_types.h"
#include "gxt.h"
#include "moji.h"
#include "prim.h"
#include "shi_han.h"
#include "sub.h"
#include "tera.h"

/* GX effect / sprite drawing. */

static inline void GXPosition3f32(const f32 x, const f32 y, const f32 z) {
  GXWGFifo.f32 = x;
  GXWGFifo.f32 = y;
  GXWGFifo.f32 = z;
}

static inline void GXColor4u8(const u8 r, const u8 g, const u8 b, const u8 a) {
  GXWGFifo.u8 = r;
  GXWGFifo.u8 = g;
  GXWGFifo.u8 = b;
  GXWGFifo.u8 = a;
}

static inline void GXPosition2s16(const s16 x, const s16 y) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
}

static inline void GXTexCoord2u16(const u16 s, const u16 t) {
  GXWGFifo.u16 = s;
  GXWGFifo.u16 = t;
}

static inline void GXPosition2f32(const f32 x, const f32 y) {
  GXWGFifo.f32 = x;
  GXWGFifo.f32 = y;
}

static inline void GXTexCoord2f32(const f32 s, const f32 t) {
  GXWGFifo.f32 = s;
  GXWGFifo.f32 = t;
}

void PSMTXConcat(Mtx a, Mtx b, Mtx ab);

typedef struct TE_TEX {
  long Id;        /* 0x00, -1 free */
  long Flg;       /* 0x04, -1 free, 0 used */
  void *pTex;     /* 0x08 */
} TE_TEX;

typedef struct TE_WORK {
  long pad0;              /* 0x000 */
  TE_TEX Tex[256];        /* 0x004 */
  void *pFunc[15];        /* 0xC04, draw callbacks (Tera_eff_init) */
} TE_WORK;                  /* 0xC40 */

#ifdef DOL
#define TE_DOL_INLINE inline
#else
#define TE_DOL_INLINE
#endif

#define TE_RODATA __declspec(section ".rodata") extern const
TE_RODATA f32 TE_zero[1];       /* 0.0f */
TE_RODATA f32 TE_one[1];       /* 1.0f */

long Gxt_tex_free(void *p);

long Tera_sprt_draw(void *);
long Tera_sprt_abr_draw(void *);
long Tera_ft4_draw(void *);
long Tera_gt4_draw(void *);
long Tera_ft4_persp_draw(void *);
long Tera_ft4_z_draw(void *);
long Tera_ft4_ortho_draw(void *);
long Tera_quad_draw(void *);
long Tera_fill_draw(void *);
long Tera_bg_draw(void *);
long Tera_box_draw(void *);
long Tera_line_draw(void *);

void Tera_tex_init(void);
ulong Tera_tex_set(long i, long flg, long id, void *pTex);

/* Effect object allocated by Tera_mem_alloc(0x94). */
typedef struct TE_POLY {
  POLY_FT4 ft4;   /* 0x00 */
  POLY_GT4 gt4;   /* 0x28 */
  long z;       /* 0x5C */
  u16 tex_no;   /* 0x60 */
  u8 id;        /* 0x62 */
  u8 pad63;     /* 0x63 */
  Mtx mtx;      /* 0x64 */
} TE_POLY;         /* 0x94 */

/* Sprite made by Tera_bg_set and drawn by Tera_bg_draw. */
typedef struct TE_SPR9 {
  POLY_FT4 ft4;   /* 0x00 */
  f32 z;        /* 0x28 */
  u16 tex_no;   /* 0x2C */
  u8 id;        /* 0x2E */
} TE_SPR9;

/* Sprite made by Tera_ft4_z_set and drawn by Tera_ft4_z_draw. */
typedef struct TE_SPR6 {
  POLY_FT4 ft4;   /* 0x00 */
  f32 z;        /* 0x28 */
  u16 tex_no;   /* 0x2C */
  u16 type;     /* 0x2E */
  u8 id;        /* 0x30 */
} TE_SPR6;

/* Sprite drawn by Tera_ft4_persp_draw (0x60 bytes). */
typedef struct TE_SPR3 {
  POLY_FT4 ft4;   /* 0x00 */
  long z;       /* 0x28 */
  u16 tex_no;   /* 0x2C */
  u8 id;        /* 0x2E */
  u8 pad2F;     /* 0x2F */
  Mtx mtx;      /* 0x30 */
} TE_SPR3;

/* Sprite (lists 0/1), 0x60 bytes. */
typedef struct TE_SPRF {
  float x, y, z;              /* 0x00 */
  GXColor col;                /* 0x0C */
  float w, h;                 /* 0x10 */
  float rot;                  /* 0x18, degrees */
  float scale;                /* 0x1C */
  short u0, v0;               /* 0x20 */
  short u1, v1;               /* 0x24 */
  ushort tex_no;              /* 0x28 */
  uchar tex;                  /* 0x2A */
  uchar pad2B;
  ushort mode;                /* 0x2C */
  uchar pad2E[2];
  Mtx mtx;                    /* 0x30 */
} TE_SPRF;

/* List 2, 0x58 bytes. */
typedef struct TE_EFF2 {
  float x, y, z;              /* 0x00 */
  uchar r, g, b, a;           /* 0x0C */
  float w, h;                 /* 0x10 */
  float rot;                  /* 0x18, degrees */
  float scale;                /* 0x1C */
  uchar pad20[4];
  uchar tex;                  /* 0x24 */
  uchar pad25[0x58 - 0x25];
} TE_EFF2;

/* List 8, 0x54 bytes. */
typedef struct TE_EFF8 {
  float x, y, z;              /* 0x00 */
  uchar r, g, b, a;           /* 0x0C */
  float w, h;                 /* 0x10 */
  float rot;                  /* 0x18, degrees */
  float scale;                /* 0x1C */
  ushort blend;               /* 0x20 */
  uchar pad22[0x54 - 0x22];
} TE_EFF8;

/* List 14, 0x54 bytes: a line. */
typedef struct TE_LINE {
  float x0, y0, z0;           /* 0x00 */
  uchar r0, g0, b0, a0;       /* 0x0C */
  float x1, y1, z1;           /* 0x10 */
  uchar r1, g1, b1, a1;       /* 0x1C */
  Mtx mtx;                    /* 0x20 */
  long width;                 /* 0x50 */
} TE_LINE;

/* List 13: a rectangle outline. */
typedef struct TE_BOX {
  float x, y, z;              /* 0x00 */
  uchar r, g, b, a;           /* 0x0C */
  float w, h;                 /* 0x10 */
} TE_BOX;

/* Lists 10/11, 0x10 bytes. */
typedef struct TE_CALL {
  long No;                    /* 0x00 */
  long Cam_no;                /* 0x04 */
  long Mirror;                /* 0x08 */
  long z;                     /* 0x0C */
} TE_CALL;

/* One effect entry (TE_ent holds 32). */
typedef struct TE_ENT {
  uchar unk0;                 /* 0x00 */
  uchar unk1;                 /* 0x01 */
  uchar unk2;                 /* 0x02 */
  uchar unk3;                 /* 0x03 */
  void *unk4;                 /* 0x04 */
  uchar unk8[0x38];
} TE_ENT;

#pragma cplusplus on
extern "C" {
TE_WORK TE_work;
Vec TE_eye;
Vec TE_at;
TERA_CAMERA TE_cam;
uchar D_tera_eff_D7770[0x20]; /* not used */
#ifndef DOL
TE_ENT TE_ent[32];
#endif
}
#pragma cplusplus off

void Tera_eff_init(void) {
  Tera_tex_init();
  TE_work.pFunc[0] = Tera_sprt_draw;
  TE_work.pFunc[1] = Tera_sprt_abr_draw;
  TE_work.pFunc[3] = Tera_ft4_draw;
  TE_work.pFunc[4] = Tera_gt4_draw;
  TE_work.pFunc[5] = Tera_ft4_persp_draw;
  TE_work.pFunc[6] = Tera_ft4_z_draw;
  TE_work.pFunc[7] = Tera_ft4_ortho_draw;
  TE_work.pFunc[2] = Tera_quad_draw;
  TE_work.pFunc[8] = Tera_fill_draw;
  TE_work.pFunc[9] = Tera_bg_draw;
  TE_work.pFunc[10] = Gxm_char_draw_call;
  TE_work.pFunc[11] = Gxm_om_draw_call;
  TE_work.pFunc[12] = Efb_copy_move;
  TE_work.pFunc[13] = Tera_box_draw;
  TE_work.pFunc[14] = Tera_line_draw;
}

void Tera_tex_init(void) {
  long i;

  for (i = 0; i < 0x100; i++) {
    Tera_tex_set(i, -1, -1, 0);
  }
}

inline ulong te_valid(long i) {
  ulong ok = 0;

  if (i < 0) {
    return ok;
  }
  if (i >= 0x100) {
    return ok;
  }
  ok = 1;
  return ok;
}

ulong Tera_tex_set(long i, long flg, long id, void *pTex) {
  ulong ok = 0;

  if ((ok = te_valid(i)) == 1) {
    TE_work.Tex[i].Id = id;
    TE_work.Tex[i].Flg = flg;
    TE_work.Tex[i].pTex = pTex;
  }
  return ok;
}

inline long te_find(long id) {
  long idx = -1;
  long i;

  for (i = 0; i < 0x100; i++) {
    if (TE_work.Tex[i].Flg == 0 && id == TE_work.Tex[i].Id) {
      idx = i;
      break;
    }
  }
  return idx;
}

inline void *te_get(long i) {
  void *p = 0;

  if (te_valid(i) == 1) {
    p = TE_work.Tex[i].pTex;
  }
  return p;
}

GXT_TEX *Tera_tex_get(uchar id) {
  if (id < 0xbf) {
    long i = te_find(id);
    return (GXT_TEX *)te_get(i);
  } else {
    return (void *)Gxt_page_get(id - 0xbf);
  }
}

inline void te_clear(long i) {
  if (te_valid(i) == 1) {
    if (TE_work.Tex[i].pTex != 0) {
      Gxt_tex_free(TE_work.Tex[i].pTex);
    }
    TE_work.Tex[i].Id = -1;
    TE_work.Tex[i].Flg = -1;
    TE_work.Tex[i].pTex = 0;
  }
}

void Tera_tex_clr_all(void) {
  long i;

  for (i = 0; i < 0x100; i++) {
    te_clear(i);
  }
}

TE_DOL_INLINE long Tera_tex_clr(uchar id) {
  ulong ret = 1;
  long i;

  DEBUG_PRINT("clear id %d", id);
  i = te_find(id);
  DEBUG_PRINT("clear no %d", i);
  te_clear(i);
  return ret;
}

inline long te_find_free(void) {
  long idx = -1;
  long i;

  for (i = 0; i < 0x100; i++) {
    if (TE_work.Tex[i].Flg == -1 && TE_work.Tex[i].Id == -1) {
      idx = i;
      break;
    }
  }
  return idx;
}

inline ulong te_entry(uchar id, void *pTex) {
  ulong ret = 0;
  long i;

  i = te_find(id);
  if (i >= 0) {
    te_clear(i);
    ret = 1;
  }
  if (pTex != 0) {
    i = te_find_free();
    if (i >= 0) {
      ret = 1;
      Tera_tex_set(i, 0, id, pTex);
    } else {
      ret = 0;
    }
  }
  return ret;
}

ulong Tera_tex_load(uchar id, void *pName, long b, short c) {
  ulong ret = 0;
  void *pTex;
  long i;

  DEBUG_PRINT("entry id %d", id);
  i = te_find(id);
  if (i >= 0) {
    if (b == 0) {
      (void)0;
    } else {
      (void)0;
    }
    Tera_tex_clr(id);
  }
  pTex = (void *)Gxt_tex_load((long)pName, 0, b, c);
  if (pTex != 0) {
    ret = 1;
    ret = te_entry(id, pTex);
  }
  return ret;
}

#ifndef DOL
ulong Tera_tex_load_bg(uchar type, void *pName) {
  ulong ret = 0;
  uchar id = 0xbb;

  switch (type) {
  case 0:
    id = 0xbb;
    break;
  case 1:
    id = 0xbc;
    break;
  }
  if (Tera_tex_load(id, pName, 0, 0) == 1) {
    ret = 1;
  }
  return ret;
}
#endif

const f32 TE_zero[1] = {0.0f};
const f32 TE_one[1] = {1.0f};

#ifndef DOL
long Tera_ft4_z_set(POLY_FT4 *pPrim, uchar id, float pri, ushort a, ushort b) {
  TE_SPR6 *p;

  DEBUG_PRINT("texture id %d", id);
  if (Tera_tex_get(id) == 0) {
    return -1;
  }
  p = Tera_mem_alloc(sizeof(TE_SPR6));
  if (p == 0) {
    return -1;
  }
  p->ft4 = *pPrim;
  p->z = (ushort)pri;
  p->tex_no = a;
  p->type = b;
  p->id = id;
  Tera_list_entry(6, pri, p, TE_work.pFunc[6], 6);
  return Tera_list_flg_get();
}
#endif

static inline void TE_fix_col(POLY_FT4 *p, long tpage) {
  p->r0 = p->r0 == 0 ? 0 : (p->r0 < 0x80 ? p->r0 * 2 : (p->r0 == 0x80 ? 0xFF : p->r0));
  p->g0 = p->g0 == 0 ? 0 : (p->g0 < 0x80 ? p->g0 * 2 : (p->g0 == 0x80 ? 0xFF : p->g0));
  p->b0 = p->b0 == 0 ? 0 : (p->b0 < 0x80 ? p->b0 * 2 : (p->b0 == 0x80 ? 0xFF : p->b0));
  if (p->code != 0xFF) {
    if (p->code & 2) {
      switch ((tpage >> 5) & 3) {
      case 0:
        p->code = 0x80;
        break;
      case 1:
        p->code = 0x80;
        break;
      case 2:
        p->code = 0x80;
        break;
      case 3:
        p->code = 0xC0;
        break;
      }
    } else {
      p->code = 0xFF;
    }
  }
}

/* Opacity of the sprites that stay solid at some cuts. */
static inline u8 TE_cut_alpha(long z, u8 a) {
  u8 ret = a;

  switch (G.Stage_no) {
  case 1:
    switch (G.Room_no) {
    case 6:
      switch (G.Cut_no) {
      case 6:
        switch (z / 4) {
        case 0x77F:
          ret = 0xFF;
          break;
        }
        break;
      case 8:
        switch (z / 4) {
        case 0x227:
          ret = 0xFF;
          break;
        }
        break;
      case 11:
        switch (z / 4) {
        case 0x46D:
          ret = 0xFF;
          break;
        }
        break;
      case 12:
        switch (z / 4) {
        case 0x227:
          ret = 0xFF;
          break;
        }
        break;
      }
      break;
    }
    break;
  }
  return ret;
}

long Tera_ft4_z_draw(void *arg) {
  Mtx m;
  Mtx m_trans;
  long ret;
  long dx;
  long dy;
  ulong sc;
  s16 x0, y0, x1, y1, x2, y2, x3, y3;
  u16 tex_no;
  f32 k;
  f32 z;
  f32 scale;
  u16 w;
  u16 u0, u1, v0, v1, u2, u3, v2, v3;
  u16 h;
  GXT_TEX *tex;
  u16 first;
  TE_SPR6 *obj;

  ret = 0;
  first = 1;
  obj = arg;
  if (obj == 0) {
    return ret;
  }
  tex = Tera_tex_get(obj->id);
  if (tex == 0) {
    return ret;
  }
  if (Tera_list.Type == 6) {
    first = 0;
  } else {
    first = 1;
  }
  first = 1;
  x0 = obj->ft4.x0 * 2;
  y0 = obj->ft4.y0 * 2;
  x1 = obj->ft4.x1 * 2;
  y1 = obj->ft4.y1 * 2;
  x2 = obj->ft4.x2 * 2;
  y2 = obj->ft4.y2 * 2;
  x3 = obj->ft4.x3 * 2;
  y3 = obj->ft4.y3 * 2;
  scale = Camera_depth_get(obj->z, 0);
  switch (obj->type) {
  case 3:
    k = 3.0f;
    switch (G.Stage_no) {
    case 0:
      switch (G.Room_no) {
      case 10:
        switch (G.Cut_no) {
        case 5:
          k = TE_zero[0];
          break;
        }
        break;
      case 28:
        switch (G.Cut_no) {
        case 8:
          k = TE_zero[0];
          break;
        }
        break;
      }
      break;
    case 1:
      switch (G.Room_no) {
      case 3:
        switch (G.Cut_no) {
        case 2:
        case 3:
        case 4:
          k = 15.0f;
          break;
        }
        break;
      }
      break;
    case 4:
      switch (G.Room_no) {
      case 6:
        switch (G.Cut_no) {
        case 1:
          k = 15.0f;
          break;
        }
        break;
      }
      break;
    case 5:
      switch (G.Room_no) {
      case 3:
        switch (G.Cut_no) {
        case 1:
          if (G.Player_M.t[1] > -7210 && G.Player_M.t[1] < -7190) {
            k = 20.0f;
          }
          break;
        }
        break;
      }
      break;
    }
    z = -1.0 * (16777214.0f * scale) + 1.6f * k;
    dx = x0 - x3;
    dy = y0 - y3;
    dx = dx >= 0 ? dx : dx * -1;
    dy = dy >= 0 ? dy : dy * -1;
    if (dx > 1000) {
      return ret;
    }
    if (dy > 1000) {
      return ret;
    }
    break;
  default:
    z = -1.0 * (16777214.0f * scale) + 1.600000023841858;
    break;
  }
  TE_eye.x = TE_zero[0];
  TE_eye.y = TE_zero[0];
  TE_eye.z = TE_zero[0];
  TE_at.x = TE_zero[0];
  TE_at.y = TE_zero[0];
  TE_at.z = -8192.0f;
  Tera_view_set(0, &TE_cam, &TE_eye, &TE_at);
  if (first == 1) {
    GXClearVtxDesc();
    GXSetVtxDesc(9, 1);
    GXSetVtxDesc(0xD, 1);
    GXSetVtxAttrFmt(1, 9, 0, 4, 0);
    GXSetVtxAttrFmt(1, 0xD, 1, 2, 8);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetNumTevStages(1);
  }
  tex_no = obj->tex_no;
  if (Gxt_tex_set(tex, tex_no, 0) == 0) {
    DEBUG_MES("texture error\n");
  }
  GXInitTexObjLOD(tex->obj, 0, 0, TE_zero[0], TE_zero[0], TE_zero[0], 0, 0, 0);
  if (first == 1) {
    sc = Room_id_get(1);
    GXSetTevOrder(0, 0, 0, 4);
    GXSetTevOp(0, 0);
    if (((G.Status_flg & STAT_SCENARIO_B) && sc == 0x30300) || (sc & 0xFFFF) == 0x400 || (sc & 0xFFFF) == 0x402 ||
        (sc & 0xFFFF) == 0x405 || (sc & 0xFFFF) == 0x407) {
      GXSetZMode(1, 7, 1);
    } else {
      GXSetZMode(1, 3, 1);
    }
    GXSetCullMode(0);
    GXSetZCompLoc(0);
    GXSetAlphaCompare(4, 0, 0, 4, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
    GXSetNumTevStages(1);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
  }
  TE_fix_col(&obj->ft4, obj->ft4.tpage);
  if (obj->ft4.code != 0xFF) {
    switch ((obj->ft4.tpage >> 5) & 3) {
    case 0:
      obj->ft4.code = 0x66;
      switch (obj->type) {
      case 3:
        obj->ft4.code = 0x70;
        break;
      case 2:
        obj->ft4.code = TE_cut_alpha(obj->z, obj->ft4.code & 0xFF);
        break;
      }
      GXSetBlendMode(1, 4, 5, 0xF);
      break;
    case 1:
      obj->ft4.code = 0xC0;
      GXSetBlendMode(1, 4, 1, 0xF);
      break;
    case 2:
      obj->ft4.code = 0xC0;
      GXSetBlendMode(3, 4, 5, 0xF);
      break;
    case 3:
      obj->ft4.code = 0x40;
      GXSetBlendMode(1, 4, 1, 0xF);
      break;
    }
  } else {
    obj->ft4.code = 0xFF;
    GXSetBlendMode(0, 1, 1, 0xF);
  }
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat = {0xFF, 0xFF, 0xFF, 0xFF};

    mat.r = obj->ft4.r0;
    mat.g = obj->ft4.g0;
    mat.b = obj->ft4.b0;
    mat.a = obj->ft4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  w = tex->w;
  h = tex->h;
  switch (tex->flags & 7) {
  case 0:
    w *= 4;
    u0 = obj->ft4.u0;
    u1 = obj->ft4.u1;
    u2 = obj->ft4.u2;
    u3 = obj->ft4.u3;
    v0 = obj->ft4.v0;
    v1 = obj->ft4.v1;
    v2 = obj->ft4.v2;
    v3 = obj->ft4.v3;
    if (w < 0x100) {
      u0 = (u0 << 8) / w;
      u1 = (u1 << 8) / w;
      u2 = (u2 << 8) / w;
      u3 = (u3 << 8) / w;
    }
    if (h < 0x100) {
      v0 = (v0 << 8) / h;
      v1 = (v1 << 8) / h;
      v2 = (v2 << 8) / h;
      v3 = (v3 << 8) / h;
    }
    u0 = u0 > 0xFF ? 0x100 : u0;
    u1 = u1 > 0xFF ? 0x100 : u1;
    u2 = u2 > 0xFF ? 0x100 : u2;
    u3 = u3 > 0xFF ? 0x100 : u3;
    v0 = v0 > 0xFF ? 0x100 : v0;
    v1 = v1 > 0xFF ? 0x100 : v1;
    v2 = v2 > 0xFF ? 0x100 : v2;
    v3 = v3 > 0xFF ? 0x100 : v3;
    break;
  case 1:
    if (obj->id < 0xBF) {
      w *= 2;
      u0 = obj->ft4.u0;
      u1 = obj->ft4.u1 + 1;
      u2 = obj->ft4.u2;
      u3 = obj->ft4.u3 + 1;
      v0 = obj->ft4.v0;
      v1 = obj->ft4.v1;
      v2 = obj->ft4.v2 + 1;
      v3 = obj->ft4.v3 + 1;
      if (w < 0x100) {
        u0 = (u0 << 8) / w;
        u1 = (u1 << 8) / w;
        u2 = (u2 << 8) / w;
        u3 = (u3 << 8) / w;
      }
      if (h < 0x100) {
        v0 = (v0 << 8) / h;
        v1 = (v1 << 8) / h;
        v2 = (v2 << 8) / h;
        v3 = (v3 << 8) / h;
      }
      u0 = u0 > 0xFF ? 0x100 : u0;
      u1 = u1 > 0xFF ? 0x100 : u1;
      u2 = u2 > 0xFF ? 0x100 : u2;
      u3 = u3 > 0xFF ? 0x100 : u3;
      v0 = v0 > 0xFF ? 0x100 : v0;
      v1 = v1 > 0xFF ? 0x100 : v1;
      v2 = v2 > 0xFF ? 0x100 : v2;
      v3 = v3 > 0xFF ? 0x100 : v3;
    } else {
      u0 = obj->ft4.u0 + 1;
      u1 = obj->ft4.u1;
      u2 = obj->ft4.u2 + 1;
      u3 = obj->ft4.u3;
      v0 = obj->ft4.v0;
      v1 = obj->ft4.v1;
      v2 = obj->ft4.v2;
      v3 = obj->ft4.v3;
    }
    break;
  case 2:
  default:
    u0 = obj->ft4.u0;
    u1 = obj->ft4.u1;
    u2 = obj->ft4.u2;
    u3 = obj->ft4.u3;
    v0 = obj->ft4.v0;
    v1 = obj->ft4.v1;
    v2 = obj->ft4.v2;
    v3 = obj->ft4.v3;
    break;
  }
  PSMTXIdentity(m);
  PSMTXIdentity(m_trans);
  PSMTXTrans(m_trans, TE_zero[0], TE_zero[0], z);
  PSMTXConcat(m, m_trans, m);
  PSMTXConcat(TE_cam.View, m, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2f32(x0, y0);
  GXTexCoord2u16(u0, v0);
  GXPosition2f32(x1, y1);
  GXTexCoord2u16(u1, v1);
  GXPosition2f32(x3, y3);
  GXTexCoord2u16(u3, v3);
  GXPosition2f32(x2, y2);
  GXTexCoord2u16(u2, v2);
  if (first == 1) {
    GXSetZMode(1, 3, 1);
  }
  return ret;
}

#ifndef DOL
long Tera_bg_set(ushort a, ushort b, POLY_FT4 *pPrim, uchar id, float f, ushort c) {
  TE_SPR9 *p;

  if (Tera_tex_get(id) == 0) {
    return -1;
  }
  p = Tera_mem_alloc(sizeof(TE_SPR9));
  if (p == 0) {
    return -1;
  }
  p->ft4 = *pPrim;
  p->z = f;
  p->tex_no = c;
  p->id = id;
  Tera_list_entry(a, b, p, TE_work.pFunc[9], 9);
  return Tera_list_flg_get();
}
#endif

long Tera_bg_draw(void *arg) {
  TERA_CAMERA cam;
  Mtx m;
  Mtx m_rot;
  Mtx m_trans;
  Mtx m_scale;
  Mtx m_unused;
  Vec eye;
  Vec at;
  long ret;
  f32 fz2;
  s16 x0, y0, x1, y1, x2, y2, x3, y3;
  u16 tex_no;
  long w;
  u16 u0, u1, v0, v1, u2, u3, v2, v3;
  long h;
  f32 fz;
  GXT_TEX *tex;
  TE_SPR9 *obj;

  ret = 0;
  obj = arg;
  if (obj == 0) {
    return ret;
  }
  fz2 = fz = obj->z;
  x0 = obj->ft4.x0;
  y0 = obj->ft4.y0;
  x1 = obj->ft4.x1;
  y1 = obj->ft4.y1;
  x2 = obj->ft4.x2;
  y2 = obj->ft4.y2;
  x3 = obj->ft4.x3;
  y3 = obj->ft4.y3;
  eye.x = TE_zero[0];
  eye.y = TE_zero[0];
  eye.z = 8192.0f;
  at.x = TE_zero[0];
  at.y = TE_zero[0];
  at.z = TE_zero[0];
  Tera_view_set(0, &cam, &eye, &at);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(0xD, 1);
  GXSetVtxAttrFmt(1, 9, 0, 4, 0);
  GXSetVtxAttrFmt(1, 0xD, 1, 2, 8);
  GXSetNumTexGens(1);
  GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
  GXSetNumTevStages(1);
  if (Tera_tex_get(obj->id) == 0) {
    return ret;
  }
  tex_no = 0;
  tex = Tera_tex_get(obj->id);
  tex_no = obj->tex_no;
  if (Gxt_tex_set(Tera_tex_get(obj->id), tex_no, 0) == 0) {
    obj = obj;
  }
  GXInitTexObjLOD(tex->obj, 0, 0, TE_zero[0], TE_zero[0], TE_zero[0], 0, 0, 0);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOp(0, 0);
  GXSetBlendMode(1, 4, 5, 0);
  GXSetZMode(1, 7, 1);
  GXSetZCompLoc(0);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  TE_fix_col(&obj->ft4, obj->ft4.tpage);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  GXSetNumTevStages(1);
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  if (obj->ft4.code != 0xFF) {
    switch ((obj->ft4.tpage >> 5) & 3) {
    case 0:
      obj->ft4.code = 0x66;
      GXSetBlendMode(1, 4, 5, 0xF);
      break;
    case 1:
      obj->ft4.code = 0xC0;
      GXSetBlendMode(1, 4, 1, 0xF);
      break;
    case 2:
      obj->ft4.code = 0xC0;
      GXSetBlendMode(3, 4, 5, 0xF);
      break;
    case 3:
      obj->ft4.code = 0x40;
      GXSetBlendMode(1, 4, 1, 0xF);
      break;
    }
  } else {
    obj->ft4.code = 0xFF;
    GXSetBlendMode(0, 1, 1, 0xF);
  }
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat = {0xFF, 0xFF, 0xFF, 0xFF};

    mat.r = obj->ft4.r0;
    mat.g = obj->ft4.g0;
    mat.b = obj->ft4.b0;
    mat.a = obj->ft4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  w = tex->w;
  h = tex->h;
  switch (tex->flags & 7) {
  case 0:
    w <<= 2;
    u0 = obj->ft4.u0;
    u1 = obj->ft4.u1;
    u2 = obj->ft4.u2;
    u3 = obj->ft4.u3;
    v0 = obj->ft4.v0;
    v1 = obj->ft4.v1;
    v2 = obj->ft4.v2;
    v3 = obj->ft4.v3;
    if (w < 0x100) {
      u0 = (u0 << 8) / w;
      u1 = (u1 << 8) / w;
      u2 = (u2 << 8) / w;
      u3 = (u3 << 8) / w;
    }
    if (h < 0x100) {
      v0 = (v0 << 8) / h;
      v1 = (v1 << 8) / h;
      v2 = (v2 << 8) / h;
      v3 = (v3 << 8) / h;
    }
    u0 = u0 > 0xFF ? 0xFF : u0;
    u1 = u1 > 0xFF ? 0xFF : u1;
    u2 = u2 > 0xFF ? 0xFF : u2;
    u3 = u3 > 0xFF ? 0xFF : u3;
    v0 = v0 > 0xFF ? 0xFF : v0;
    v1 = v1 > 0xFF ? 0xFF : v1;
    v2 = v2 > 0xFF ? 0xFF : v2;
    v3 = v3 > 0xFF ? 0xFF : v3;
    break;
  case 1:
    if (obj->id < 0xBF) {
      w <<= 1;
      u0 = obj->ft4.u0;
      u1 = obj->ft4.u1;
      u2 = obj->ft4.u2;
      u3 = obj->ft4.u3;
      v0 = obj->ft4.v0;
      v1 = obj->ft4.v1;
      v2 = obj->ft4.v2;
      v3 = obj->ft4.v3;
      if (w < 0x100) {
        u0 = (u0 << 8) / w;
        u1 = (u1 << 8) / w;
        u2 = (u2 << 8) / w;
        u3 = (u3 << 8) / w;
      }
      if (h < 0x100) {
        v0 = (v0 << 8) / h;
        v1 = (v1 << 8) / h;
        v2 = (v2 << 8) / h;
        v3 = (v3 << 8) / h;
      }
      u0 = u0 > 0xFF ? 0xFF : u0;
      u1 = u1 > 0xFF ? 0xFF : u1;
      u2 = u2 > 0xFF ? 0xFF : u2;
      u3 = u3 > 0xFF ? 0xFF : u3;
      v0 = v0 > 0xFF ? 0xFF : v0;
      v1 = v1 > 0xFF ? 0xFF : v1;
      v2 = v2 > 0xFF ? 0xFF : v2;
      v3 = v3 > 0xFF ? 0xFF : v3;
    } else {
      u0 = obj->ft4.u0 + 1;
      u1 = obj->ft4.u1;
      u2 = obj->ft4.u2 + 1;
      u3 = obj->ft4.u3;
      v0 = obj->ft4.v0;
      v1 = obj->ft4.v1;
      v2 = obj->ft4.v2;
      v3 = obj->ft4.v3;
    }
    break;
  case 2:
  default:
    u0 = obj->ft4.u0;
    u1 = obj->ft4.u1 + 1;
    u2 = obj->ft4.u2;
    u3 = obj->ft4.u3 + 1;
    v0 = obj->ft4.v0;
    v1 = obj->ft4.v1;
    v2 = obj->ft4.v2 + 1;
    v3 = obj->ft4.v3 + 1;
    if (w < 0x100) {
      u0 = (u0 << 8) / w;
      u1 = (u1 << 8) / w;
      u2 = (u2 << 8) / w;
      u3 = (u3 << 8) / w;
    }
    if (h < 0x100) {
      v0 = (v0 << 8) / h;
      v1 = (v1 << 8) / h;
      v2 = (v2 << 8) / h;
      v3 = (v3 << 8) / h;
    }
    u0 = u0 > 0xFF ? 0x100 : u0;
    u1 = u1 > 0xFF ? 0x100 : u1;
    u2 = u2 > 0xFF ? 0x100 : u2;
    u3 = u3 > 0xFF ? 0x100 : u3;
    v0 = v0 > 0xFF ? 0x100 : v0;
    v1 = v1 > 0xFF ? 0x100 : v1;
    v2 = v2 > 0xFF ? 0x100 : v2;
    v3 = v3 > 0xFF ? 0x100 : v3;
    break;
  }
  PSMTXIdentity(m);
  PSMTXIdentity(m_trans);
  PSMTXIdentity(m_unused);
  PSMTXIdentity(m_scale);
  PSMTXIdentity(m_rot);
  MTXRotRad(m_rot, 'z', TE_zero[0]);
  PSMTXTrans(m_trans, TE_zero[0], TE_zero[0], fz);
  PSMTXScale(m_scale, TE_one[0], TE_one[0], TE_one[0]);
  PSMTXConcat(m, m_rot, m);
  PSMTXConcat(m, m_trans, m);
  PSMTXConcat(m, m_scale, m);
  PSMTXConcat(cam.View, m, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2f32(x0, y0);
  GXTexCoord2u16(u0, v0);
  GXPosition2f32(x1, y1);
  GXTexCoord2u16(u1, v1);
  GXPosition2f32(x3, y3);
  GXTexCoord2u16(u3, v3);
  GXPosition2f32(x2, y2);
  GXTexCoord2u16(u2, v2);
  return ret;
}

long Tera_ft4_persp_draw(void *arg) {
  Mtx m;
  Mtx m2;
  Mtx m_rot;
  Mtx m_trans;
  Mtx m_scale;
  long h;
  f32 fy1, fx2, fx3, fy3;
  u16 u0, u1, v0, v1;
  long ret;
  f32 fx0, fy0, fx1, fy2, fz;
  f32 hw, hh, cx, cy;
  long w;
  u16 tex_no;
  GXT_TEX *tex;
  TE_SPR3 *obj;

  ret = 0;
  obj = arg;
  if (obj == 0) {
    return ret;
  }
  Tera_view_cut_persp(obj->mtx);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(0xD, 1);
  GXSetVtxAttrFmt(1, 9, 0, 4, 0);
  GXSetVtxAttrFmt(1, 0xD, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
  GXSetNumTexGens(1);
  if (Tera_tex_get(obj->id) == 0) {
    return ret;
  }
  tex_no = 0;
  tex = Tera_tex_get(obj->id);
  tex_no |= ((tex->x >> 4) & 0x3F) + (obj->tex_no & 0x3F);
  tex_no |= ((tex->y << 6) & 0x7FC0) + (obj->tex_no & 0x7FC0);
  Gxt_tex_set(Tera_tex_get(obj->id), tex_no, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, TE_zero[0], TE_zero[0], TE_zero[0], 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat;

    mat.r = obj->ft4.r0;
    mat.g = obj->ft4.g0;
    mat.b = obj->ft4.b0;
    mat.a = obj->ft4.code;
    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetNumTevStages(1);
  GXSetBlendMode(1, 4, 5, 0xF);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOp(0, 0);
  fx0 = -1.0 * obj->ft4.x0;
  fy0 = -1.0 * obj->ft4.y0;
  fx1 = -1.0 * obj->ft4.x1;
  fy1 = -1.0 * obj->ft4.y1;
  fx2 = -1.0 * obj->ft4.x2;
  fy2 = -1.0 * obj->ft4.y2;
  fx3 = -1.0 * obj->ft4.x3;
  fy3 = -1.0 * obj->ft4.y3;
  fz = (double)obj->z;
  hw = (fx1 - fx0) / 2.0;
  hh = (fy2 - fy0) / 2.0;
  if (TE_zero[0] > hw) {
    hw *= -1.0;
    cx = fx0 - hw;
  } else {
    cx = fx0 + hw;
  }
  if (TE_zero[0] > hh) {
    hh *= -1.0;
    cy = fy0 - hh;
  } else {
    cy = fy0 + hh;
  }
  w = tex->w << 1;
  h = tex->h;
  if ((tex->flags & 7) == 0) {
    w <<= 1;
  }
  u0 = (obj->ft4.u0 << 8) / w;
  u1 = (obj->ft4.u3 << 8) / w;
  v0 = (obj->ft4.v0 << 8) / h;
  v1 = (obj->ft4.v3 << 8) / h;
  if (Esp_cut_no == 3 && obj->id == 110) {
  }
  PSMTXIdentity(m_trans);
  MTXRotRad(m_rot, 'z', TE_zero[0]);
  PSMTXScale(m_scale, TE_one[0], TE_one[0], TE_one[0]);
  PSMTXTrans(m_trans, cx, cy, fz);
  PSMTXConcat(m_trans, m_rot, m);
  PSMTXConcat(m, m_scale, m);
  PSMTXConcat(obj->mtx, m, m);
  PSMTXIdentity(m2);
  m2[0][3] = m[0][3];
  m2[1][3] = m[1][3];
  m2[2][3] = m[2][3];
  GXLoadPosMtxImm(m2, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2f32(-hw, hh);
  GXTexCoord2u16(u0, v0);
  GXPosition2f32(hw, hh);
  GXTexCoord2u16(u1, v0);
  GXPosition2f32(hw, -hh);
  GXTexCoord2u16(u1, v1);
  GXPosition2f32(-hw, -hh);
  GXTexCoord2u16(u0, v1);
  return ret;
}

#ifndef DOL
long Tera_gt4_set(POLY_GT4 *prim, uchar id, f32 time, u16 tex_no) {
  TE_POLY *obj;

  DEBUG_PRINT("texture id %d", id);
  if (Tera_tex_get(id) == 0) {
    return -1;
  }
  obj = Tera_mem_alloc(0x94);
  if (obj == 0) {
    return -1;
  }
  obj->gt4 = *prim;
  obj->z = 10;
  obj->tex_no = tex_no;
  obj->id = id;
  Tera_list_entry(5, time, obj, TE_work.pFunc[4], 4);
  return Tera_list_flg_get();
}
#endif

long Tera_gt4_draw(void *arg) {
  Mtx m;
  Mtx m_rot;
  Mtx m_trans;
  Mtx m_scale;
  long ret;
  long h;
  s16 x0, y0, x1, y1, x2, y2, x3, y3;
  s16 cx, cy;
  s16 dummy;
  u16 u0, u3, v0, v3;
  u8 a0, a1, a2, a3;
  s16 ox, oy;
  long w;
  GXT_TEX *tex;
  TE_POLY *obj;

  ret = 0;
  obj = arg;
  if (obj == 0) {
    return ret;
  }
  Tera_view_ortho(obj->mtx);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(0xB, 1);
  GXSetVtxDesc(0xD, 1);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 0xB, 1, 5, 0);
  GXSetVtxAttrFmt(1, 0xD, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
  GXSetNumTexGens(1);
  if (Tera_tex_get(obj->id) == 0) {
    return ret;
  }
  dummy = 0;
  tex = Tera_tex_get(obj->id);
  Gxt_tex_set(Tera_tex_get(obj->id), obj->tex_no, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, TE_zero[0], TE_zero[0], TE_zero[0], 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 1, 0, 2, 2);
  a0 = obj->gt4.code;
  a1 = obj->gt4.p1;
  a2 = obj->gt4.p2;
  a3 = obj->gt4.p3;
  switch ((obj->gt4.tpage >> 5) & 3) {
  case 0:
    GXSetBlendMode(1, 4, 5, 0xF);
    break;
  case 1:
    GXSetBlendMode(1, 4, 1, 0xF);
    break;
  case 2:
    GXSetBlendMode(3, 1, 1, 0xF);
    break;
  case 3:
    GXSetBlendMode(1, 4, 1, 0xF);
    a0 >>= 1;
    a1 >>= 1;
    a2 >>= 1;
    a3 >>= 1;
    break;
  }
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat = {0xFF, 0xFF, 0xFF, 0xFF};

    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetColorUpdate(1);
  GXSetAlphaUpdate(0);
  GXSetNumTevStages(1);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOp(0, 0);
  x0 = obj->gt4.x0;
  y0 = obj->gt4.y0;
  x1 = obj->gt4.x1;
  y1 = obj->gt4.y1;
  x2 = obj->gt4.x2;
  y2 = obj->gt4.y2;
  x3 = obj->gt4.x3;
  y3 = obj->gt4.y3;
  cx = (x1 * 2 - x0 * 2) / 2;
  cy = (y2 * 2 - y0 * 2) / 2;
  ox = cx + x0 * 2;
  oy = cy + y0 * 2;
  x0 = x0 * 2 - ox;
  y0 = y0 * 2 - oy;
  x1 = x1 * 2 - ox;
  y1 = y1 * 2 - oy;
  x2 = x2 * 2 - ox;
  y2 = y2 * 2 - oy;
  x3 = x3 * 2 - ox;
  y3 = y3 * 2 - oy;
  w = tex->w;
  switch (tex->flags & 7) {
  case 0:
    w <<= 2;
    break;
  case 1:
    w <<= 1;
    break;
  case 2:
    break;
  }
  h = tex->h;
  u0 = (obj->gt4.u0 << 8) / (w - 1);
  u3 = (obj->gt4.u3 << 8) / (w - 1);
  v0 = (obj->gt4.v0 << 8) / (h - 1);
  v3 = (obj->gt4.v3 << 8) / (h - 1);
  MTXRotRad(m_rot, 'z', TE_zero[0]);
  PSMTXTrans(m_trans, ox, oy, obj->z);
  PSMTXScale(m_scale, TE_one[0], TE_one[0], TE_one[0]);
  PSMTXConcat(m_trans, m_rot, m);
  PSMTXConcat(m, m_scale, m);
  PSMTXConcat(m, obj->mtx, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2s16(x0, y0);
  GXColor4u8(obj->gt4.r0, obj->gt4.g0, obj->gt4.b0, a0);
  GXTexCoord2u16(u0, v0);
  GXPosition2s16(x1, y1);
  GXColor4u8(obj->gt4.r1, obj->gt4.g1, obj->gt4.b1, a1);
  GXTexCoord2u16(u3, v0);
  GXPosition2s16(x3, y3);
  GXColor4u8(obj->gt4.r3, obj->gt4.g3, obj->gt4.b3, a2);
  GXTexCoord2u16(u3, v3);
  GXPosition2s16(x2, y2);
  GXColor4u8(obj->gt4.r2, obj->gt4.g2, obj->gt4.b2, a3);
  GXTexCoord2u16(u0, v3);
  return ret;
}

#ifndef DOL
long Tera_ft4_set(POLY_FT4 *prim, uchar id, f32 time, u16 tex_no) {
  TE_POLY *obj;
  long t;

  DEBUG_PRINT("texture id %d", id);
  if (Tera_tex_get(id) == 0) {
    return -1;
  }
  obj = Tera_mem_alloc(0x94);
  if (obj == 0) {
    return -1;
  }
  obj->ft4 = *prim;
  obj->z = 10;
  obj->tex_no = tex_no;
  obj->id = id;
  t = time;
  Tera_list_entry(5, t, obj, TE_work.pFunc[3], 3);
  return Tera_list_flg_get();
}
#endif

long Tera_ft4_draw(void *arg) {
  Mtx m;
  Mtx m_trans;
  long ret;
  s16 x0, y0, x1, y1, x2, y2, x3, y3;
  u16 tex_no;
  long alpha;
  long w, h;
  u16 u0, u1, v0, v1;
  GXT_TEX *tex;
  TE_POLY *obj;

  ret = 0;
  obj = arg;
  if (obj == 0) {
    return ret;
  }
  Tera_view_ortho(obj->mtx);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(0xD, 1);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 0xD, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
  GXSetNumTexGens(1);
  if (Tera_tex_get(obj->id) == 0) {
    return ret;
  }
  tex_no = 0;
  tex = Tera_tex_get(obj->id);
  tex_no = obj->tex_no;
  Gxt_tex_set(Tera_tex_get(obj->id), tex_no, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, TE_zero[0], TE_zero[0], TE_zero[0], 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  alpha = 0xFF;
  if (obj->ft4.code & 2) {
    switch ((obj->ft4.tpage >> 5) & 3) {
    case 0:
      GXSetBlendMode(1, 4, 5, 0xF);
      alpha = 0x80;
      break;
    case 1:
      GXSetBlendMode(1, 4, 1, 0xF);
      break;
    case 2:
      GXSetBlendMode(3, 1, 1, 0xF);
      break;
    case 3:
      GXSetBlendMode(1, 4, 1, 0xF);
      alpha = 0x40;
      break;
    }
    if ((obj->ft4.tpage >> 12) & 1) {
      alpha = obj->ft4.pad1;
    }
  } else {
    GXSetBlendMode(1, 4, 5, 0xF);
  }
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat;

    mat.r = obj->ft4.r0;
    mat.g = obj->ft4.g0;
    mat.b = obj->ft4.b0;
    mat.a = alpha;

    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetNumTevStages(1);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOp(0, 0);
  x0 = obj->ft4.x0 * 2;
  y0 = obj->ft4.y0 * 2;
  x1 = obj->ft4.x1 * 2;
  y1 = obj->ft4.y1 * 2;
  x2 = obj->ft4.x2 * 2;
  y2 = obj->ft4.y2 * 2;
  x3 = obj->ft4.x3 * 2;
  y3 = obj->ft4.y3 * 2;
  w = tex->w;
  h = tex->h;
  switch (tex->flags & 7) {
  case 0:
    w <<= 2;
    u0 = obj->ft4.u0;
    u1 = obj->ft4.u3;
    v0 = obj->ft4.v0;
    v1 = obj->ft4.v3;
    if (w < 0x100) {
      u0 = (u0 << 8) / w;
      u1 = (u1 << 8) / w;
    }
    if (h < 0x100) {
      v0 = (v0 << 8) / h;
      v1 = (v1 << 8) / h;
    }
    u0 = u0 > 0xFF ? 0xFF : u0;
    u1 = u1 > 0xFF ? 0xFF : u1;
    v0 = v0 > 0xFF ? 0xFF : v0;
    v1 = v1 > 0xFF ? 0xFF : v1;
    break;
  case 1:
    w <<= 1;
    u0 = obj->ft4.u0;
    u1 = obj->ft4.u3;
    v0 = obj->ft4.v0;
    v1 = obj->ft4.v3;
    if (w < 0x100) {
      u0 = (u0 << 8) / w;
      u1 = (u1 << 8) / w;
    }
    if (h < 0x100) {
      v0 = (v0 << 8) / h;
      v1 = (v1 << 8) / h;
    }
    u0 = u0 > 0xFF ? 0xFF : u0;
    u1 = u1 > 0xFF ? 0xFF : u1;
    v0 = v0 > 0xFF ? 0xFF : v0;
    v1 = v1 > 0xFF ? 0xFF : v1;
    break;
  case 2:
    u0 = (obj->ft4.u0 << 8) / w;
    u1 = (obj->ft4.u3 << 8) / w;
    v0 = (obj->ft4.v0 << 8) / h;
    v1 = (obj->ft4.v3 << 8) / h;
    break;
  }
  PSMTXIdentity(m);
  PSMTXTrans(m_trans, TE_zero[0], TE_zero[0], obj->z);
  PSMTXConcat(m, m_trans, m);
  PSMTXConcat(obj->mtx, m, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2s16(x0, y0);
  GXTexCoord2u16(u0, v0);
  GXPosition2s16(x1, y1);
  GXTexCoord2u16(u1, v0);
  GXPosition2s16(x3, y3);
  GXTexCoord2u16(u1, v1);
  GXPosition2s16(x2, y2);
  GXTexCoord2u16(u0, v1);
  return ret;
}

long Tera_ft4_ortho_draw(void *pData) {
  long ret = 0;
  TE_POLY *p = pData;
  GXT_TEX *tex;
  Mtx m2;
  Mtx m;
  Mtx rot;
  Mtx scale;
  long th;
  f32 ex, ey, ez;
  float x0, y0, x1, y1, x2, y2, x3, y3;
  long tw;
  s16 sw, sh;
  u16 tno;
  u16 s0, s1, t0, t1;

  if (p == 0) {
    return ret;
  }
  Tera_view_cut_ortho(p->mtx);
  Tera_cut_at_get(&ex, &ey, &ez);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 1, 4, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  if (Tera_tex_get(p->id) == 0) {
    return ret;
  }
  tno = 0;
  tex = Tera_tex_get(p->id);
  tno = p->tex_no * 100;
  Gxt_tex_set(Tera_tex_get(p->id), tno, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, TE_zero[0], TE_zero[0], TE_zero[0], 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};
    GXColor mat = *(GXColor *)&p->ft4.r0;

    GXSetChanAmbColor(4, amb);
    GXSetChanMatColor(4, mat);
  }
  GXSetNumTevStages(1);
  GXSetBlendMode(1, 4, 5, 15);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOp(0, 0);
  x0 = p->ft4.x0 * 2 - 1;
  y0 = p->ft4.y0 * 2 - 1;
  x1 = p->ft4.x1 * 2 - 1;
  y1 = p->ft4.y1 * 2 - 1;
  x2 = p->ft4.x2 * 2 - 1;
  y2 = p->ft4.y2 * 2 - 1;
  x3 = p->ft4.x3 * 2 - 1;
  y3 = p->ft4.y3 * 2 - 1;
  sw = (long)((x1 - x0) / 2.0f) * 10;
  sh = (long)((y2 - y0) / 2.0f) * 10;
  ex *= -1.0;
  ey *= -1.0;
  tw = tex->w;
  switch (tex->flags & 7) {
  case 0:
    tw <<= 2;
    break;
  case 1:
    tw <<= 1;
    break;
  case 2:
    break;
  }
  th = tex->h;
  s0 = (p->ft4.u0 << 8) / tw;
  s1 = (p->ft4.u3 << 8) / tw;
  t0 = (p->ft4.v0 << 8) / th;
  t1 = (p->ft4.v3 << 8) / th;
  PSMTXIdentity(m);
  MTXRotRad(rot, 'z', TE_zero[0]);
  PSMTXScale(scale, TE_one[0], TE_one[0], TE_one[0]);
  PSMTXIdentity(m2);
  m2[0][3] = m[0][3];
  m2[1][3] = m[1][3];
  m2[2][3] = m[2][3];
  GXLoadPosMtxImm(m2, 0);
  GXBegin(0x80, 1, 4);
  GXPosition3f32(x0, y0, TE_zero[0]);
  GXTexCoord2u16(s0, t0);
  GXPosition3f32(x1, y1, TE_zero[0]);
  GXTexCoord2u16(s1, t0);
  GXPosition3f32(x3, y3, TE_zero[0]);
  GXTexCoord2u16(s1, t1);
  GXPosition3f32(x2, y2, TE_zero[0]);
  GXTexCoord2u16(s0, t1);
  return ret;
}

long Tera_sprt_set(short a, short b, SPRT *pSp, float z, short d, float e, uchar tex, ushort f) {
  TE_SPRF *p;

  if (Tera_tex_get(tex) == 0) {
    return -1;
  }
  p = Tera_mem_alloc(0x60);
  if (p == 0) {
    return -1;
  }
  p->x = pSp->x0 * 2;
  p->y = pSp->y0 * 2;
  p->z = z;
  p->col.r = 0;
  p->col.g = 0;
  p->col.b = 0;
  if (pSp->r0) {
    p->col.r = (uchar)(pSp->r0 * 2 - 1);
  }
  if (pSp->g0) {
    p->col.g = (uchar)(pSp->g0 * 2 - 1);
  }
  if (pSp->b0) {
    p->col.b = (uchar)(pSp->b0 * 2 - 1);
  }
  p->col.a = pSp->code;
  p->w = pSp->w * 2;
  p->h = pSp->h * 2;
  p->rot = d;
  p->scale = e;
  p->tex = tex;
  p->u0 = pSp->u0;
  p->v0 = pSp->v0;
  p->u1 = (short)(pSp->u0 + pSp->w);
  p->v1 = (short)(pSp->v0 + pSp->h);
  p->tex_no = f;
  Tera_list_entry(a, b, p, TE_work.pFunc[0], 0);
  return Tera_list_flg_get();
}

long Tera_sprt_draw(void *pData) {
  long ret = 0;
  TE_SPRF *p = pData;
  GXT_TEX *tex;
  Mtx m;
  Mtx rot;
  Mtx trans;
  Mtx scale;
  ulong th;
  float hw, hh;
  ulong tw;
  u16 s0, s1, t0, t1;

  if (p == 0) {
    return ret;
  }
  Tera_view_ortho(p->mtx);
  tex = Tera_tex_get(p->tex);
  GXInvalidateVtxCache();
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  if (Tera_tex_get(p->tex) == 0) {
    return ret;
  }
  Gxt_tex_set(Tera_tex_get(p->tex), p->tex_no, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, TE_zero[0], TE_zero[0], TE_zero[0], 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};

    GXSetChanAmbColor(4, amb);
  }
  GXSetChanMatColor(4, p->col);
  GXSetNumTevStages(1);
  GXSetBlendMode(1, 4, 5, 15);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOp(0, 0);
  hw = p->w / 2.0f;
  hh = p->h / 2.0f;
  tw = tex->w;
  th = tex->h;
  switch (tex->flags & 7) {
  case 0:
    tw <<= 2;
    break;
  case 1:
    tw <<= 1;
    break;
  case 2:
    break;
  }
  s0 = ((u16)p->u0 << 8) / (u16)tw;
  s1 = ((u16)p->u1 << 8) / (u16)tw;
  t0 = ((u16)p->v0 << 8) / (u16)th;
  t1 = ((u16)p->v1 << 8) / (u16)th;
  MTXRotRad(rot, 'z', p->rot * 0.017453292f);
  PSMTXTrans(trans, p->x, p->y, p->z);
  PSMTXScale(scale, p->scale, p->scale, p->scale);
  PSMTXConcat(trans, rot, m);
  PSMTXConcat(m, scale, m);
  PSMTXConcat(m, p->mtx, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2s16(0, 0);
  GXTexCoord2u16(s0, t0);
  GXPosition2s16(p->w, 0);
  GXTexCoord2u16(s1, t0);
  GXPosition2s16(p->w, p->h);
  GXTexCoord2u16(s1, t1);
  GXPosition2s16(0, p->h);
  GXTexCoord2u16(s0, t1);
  return ret;
}

long Tera_sprt_abr_set(short a, short b, SPRT *pSp, float z, uchar tex, ushort n, ushort f) {
  TE_SPRF *p;

  if (Tera_tex_get(tex) == 0) {
    return -1;
  }
  p = Tera_mem_alloc(0x60);
  if (p == 0) {
    return -1;
  }
  p->x = pSp->w + pSp->x0 * 2;
  p->y = pSp->h + pSp->y0 * 2;
  p->z = z;
  p->col.r = 0;
  p->col.g = 0;
  p->col.b = 0;
  p->col.a = 0xff;
  if (pSp->r0) {
    p->col.r = (uchar)(pSp->r0 * 2 - 1);
  }
  if (pSp->g0) {
    p->col.g = (uchar)(pSp->g0 * 2 - 1);
  }
  if (pSp->b0) {
    p->col.b = (uchar)(pSp->b0 * 2 - 1);
  }
  p->mode = (ushort)(n + 1);
  if (pSp->code & 2) {
    switch ((uchar)p->mode) {
    case 0:
      break;
    case 1:
      p->col.a = 0xa0;
      break;
    case 2:
      p->col.a = 0xff;
      break;
    case 3:
      break;
    case 4:
      break;
    }
  }
  p->w = pSp->w * 2;
  p->h = pSp->h * 2;
  p->rot = TE_zero[0];
  p->scale = TE_one[0];
  p->tex = tex;
  p->u0 = pSp->u0;
  p->v0 = pSp->v0;
  p->u1 = (short)(pSp->u0 + pSp->w);
  p->v1 = (short)(pSp->v0 + pSp->h);
  p->tex_no = f;
  Tera_list_entry(a, b, p, TE_work.pFunc[1], 1);
  return Tera_list_flg_get();
}

long Tera_sprt_abr_draw(void *pData) {
  long ret = 0;
  TE_SPRF *p = pData;
  GXT_TEX *tex;
  Mtx m;
  Mtx rot;
  Mtx trans;
  Mtx scale;
  long th;
  float hw, hh;
  long tw;
  u16 s0, s1, t0, t1;

  if (p == 0) {
    return ret;
  }
  Tera_view_ortho(p->mtx);
  tex = Tera_tex_get(p->tex);
  GXInvalidateVtxCache();
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  if (Tera_tex_get(p->tex) == 0) {
    return ret;
  }
  Gxt_tex_set(Tera_tex_get(p->tex), p->tex_no, 0);
  GXInitTexObjLOD(tex->obj, 0, 0, TE_zero[0], TE_zero[0], TE_zero[0], 0, 0, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  GXSetNumTevStages(1);
  switch ((uchar)p->mode) {
  case 1:
    GXSetBlendMode(1, 4, 5, 15);
    break;
  case 2:
    GXSetBlendMode(1, 4, 1, 15);
    break;
  case 3:
    GXSetBlendMode(3, 4, 5, 15);
    break;
  case 4:
    GXSetBlendMode(1, 4, 1, 15);
    p->col.a = (uchar)(p->col.a >> 1);
    break;
  default:
    GXSetBlendMode(1, 4, 5, 15);
    break;
  }
  {
    GXColor amb = {0x80, 0x80, 0x80, 0x40};

    GXSetChanAmbColor(4, amb);
  }
  GXSetChanMatColor(4, p->col);
  GXSetAlphaCompare(4, 0, 0, 4, 0);
  GXSetZCompLoc(0);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOp(0, 0);
  hw = p->w / 2.0f;
  hh = p->h / 2.0f;
  tw = tex->w;
  th = tex->h;
  switch (tex->flags & 7) {
  case 0:
    tw <<= 2;
    break;
  case 1:
    tw <<= 1;
    break;
  case 2:
    break;
  }
  s0 = (p->u0 << 8) / tw;
  s1 = (p->u1 << 8) / tw;
  t0 = (p->v0 << 8) / th;
  t1 = (p->v1 << 8) / th;
  MTXRotRad(rot, 'z', p->rot * 0.017453292f);
  PSMTXTrans(trans, p->x, p->y, p->z);
  PSMTXScale(scale, p->scale, p->scale, p->scale);
  PSMTXConcat(trans, rot, m);
  PSMTXConcat(m, scale, m);
  PSMTXConcat(m, p->mtx, m);
  GXLoadPosMtxImm(m, 0);
  GXBegin(0x80, 1, 4);
  GXPosition2s16(-hw, -hh);
  GXTexCoord2u16(s0, t0);
  GXPosition2s16(hw, -hh);
  GXTexCoord2u16(s1, t0);
  GXPosition2s16(hw, hh);
  GXTexCoord2u16(s1, t1);
  GXPosition2s16(-hw, hh);
  GXTexCoord2u16(s0, t1);
  return ret;
}

long Tera_quad_set(short a, short b, float x, float y, float z, short d, short e, short f, float g, uchar r,
                 uchar gr, uchar bl, uchar al, uchar tex) {
  TE_EFF2 *p;

  if (Tera_tex_get(tex) == 0) {
    return -1;
  }
  p = Tera_mem_alloc(0x58);
  if (p == 0) {
    return -1;
  }
  p->x = x;
  p->y = y;
  p->z = z;
  p->r = r;
  p->g = gr;
  p->b = bl;
  p->a = al;
  p->w = d;
  p->h = e;
  p->rot = f;
  p->scale = g;
  p->tex = tex;
  Tera_list_entry(a, b, p, TE_work.pFunc[2], 2);
  return Tera_list_flg_get();
}

long Tera_quad_draw(void *pData) {
  long ret = 0;
  TE_EFF2 *p = pData;
  float hw, hh;
  u16 s, t;
  Vec eye;
  Vec at;
  TERA_CAMERA cam;
  Mtx m;
  Mtx rot;
  Mtx trans;
  Mtx scale;

  if (p == 0) {
    return ret;
  }
  Tera_eye_get(&eye.x, &eye.y, &eye.z);
  Tera_at_get(&at.x, &at.y, &at.z);
  Tera_view_set(0, &cam, &eye, &at);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetVtxAttrFmt(1, 9, 0, 3, 0);
  GXSetVtxAttrFmt(1, 13, 1, 2, 8);
  GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
  GXSetNumTexGens(1);
  if (Tera_tex_get(p->tex) == 0) {
    return ret;
  }
  Gxt_tex_set(Tera_tex_get(p->tex), 4, 0);
  GXSetNumChans(1);
  GXSetChanCtrl(4, 0, 0, 0, 0, 2, 2);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0, 0, 4);
  GXSetTevOp(0, 3);
  hw = p->w / 2.0f;
  hh = p->h / 2.0f;
  PSMTXIdentity(m);
  PSMTXIdentity(trans);
  MTXRotRad(rot, 'z', p->rot * 0.017453292f);
  PSMTXTrans(trans, p->x, p->y, p->z);
  PSMTXScale(scale, p->scale, p->scale, p->scale);
  PSMTXConcat(trans, rot, m);
  PSMTXConcat(m, scale, m);
  PSMTXConcat(m, cam.View, m);
  GXLoadPosMtxImm(m, 0);
  s = 0x100;
  t = 0x100;
  GXBegin(0x80, 1, 4);
  GXPosition2s16(-hw, -hh);
  GXTexCoord2u16(0, 0);
  GXPosition2s16(hw, -hh);
  GXTexCoord2u16(s, 0);
  GXPosition2s16(hw, hh);
  GXTexCoord2u16(s, t);
  GXPosition2s16(-hw, hh);
  GXTexCoord2u16(0, t);
  return ret;
}

long Tera_fill_set(short a, short b, float x, float y, float z, short d, short e, short f, float g, uchar r,
                 uchar gr, uchar bl, uchar al) {
  TE_EFF8 *p;

  p = Tera_mem_alloc(0x54);
  if (p == 0) {
    return -1;
  }
  p->x = x;
  p->y = y;
  p->z = z;
  p->r = r;
  p->g = gr;
  p->b = bl;
  p->a = al;
  p->w = d;
  p->h = e;
  p->rot = TE_zero[0];
  p->blend = (ushort)f;
  p->scale = g;
  Tera_list_entry(a, b, p, TE_work.pFunc[8], 8);
  return Tera_list_flg_get();
}

long Tera_fill_draw(void *pData) {
  long ret = 0;
  TE_EFF8 *p = pData;
  float hw, hh;
  Mtx cam;
  Mtx m;
  Mtx rot;
  Mtx trans;
  Mtx scale;

  if (p == 0) {
    return ret;
  }
  Tera_view_ortho(cam);
  GXSetVtxAttrFmt(0, 9, 1, 4, 0);
  GXSetVtxAttrFmt(0, 11, 1, 5, 0);
  GXSetNumChans(1);
  GXSetNumTexGens(0);
  GXSetNumTevStages(1);
  GXSetTevOrder(0, 0xff, 0xff, 4);
  D_put_blend_set(4, 0);
  if (p->blend == 1) {
    GXSetBlendMode(1, 4, 1, 15);
  } else {
    GXSetBlendMode(1, 4, 5, 15);
  }
  GXSetTevOp(0, 4);
  hw = p->w / 2.0f;
  hh = p->h / 2.0f;
  MTXRotRad(rot, 'z', p->rot * 0.017453292f);
  PSMTXTrans(trans, p->x, p->y, p->z);
  PSMTXScale(scale, p->scale, p->scale, p->scale);
  PSMTXConcat(trans, rot, m);
  PSMTXConcat(m, scale, m);
  PSMTXConcat(cam, m, m);
  GXLoadPosMtxImm(m, 0);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXBegin(0x80, 0, 4);
  GXPosition3f32(-hw, -hh, TE_zero[0]);
  GXColor4u8(p->r, p->g, p->b, p->a);
  GXPosition3f32(hw, -hh, TE_zero[0]);
  GXColor4u8(p->r, p->g, p->b, p->a);
  GXPosition3f32(hw, hh, TE_zero[0]);
  GXColor4u8(p->r, p->g, p->b, p->a);
  GXPosition3f32(-hw, hh, TE_zero[0]);
  GXColor4u8(p->r, p->g, p->b, p->a);
  return ret;
}

long Tera_box_draw(void *pData) {
  long ret = 0;
  TE_BOX *p = pData;
  float hw, hh;
  float x0, y0, x1, y1, x2, y2, x3, y3;
  uchar r, g, b, a;
  Mtx cam;
  Mtx m2;
  Mtx m1;

  if (p == 0) {
    return ret;
  }
  hw = p->w / 2.0f;
  hh = p->h / 2.0f;
  x0 = p->x - hw;
  y0 = p->y - hh;
  x1 = p->x + hw;
  y1 = p->y - hh;
  x2 = p->x - hw;
  y2 = p->y + hh;
  x3 = p->x + hw;
  y3 = p->y + hh;
  r = p->r;
  g = p->g;
  b = p->b;
  a = p->a;
  Tera_view_ortho(cam);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXSetVtxAttrFmt(0, 9, 0, 4, 0);
  GXSetVtxAttrFmt(0, 11, 1, 5, 0);
  D_put_blend_set(4, 0);
  GXSetNumChans(1);
  GXSetNumTexGens(0);
  GXSetTevOrder(0, 0xff, 0xff, 4);
  GXSetTevOp(0, 4);
  GXSetNumTevStages(1);
  GXSetLineWidth(10, 5);
  GXSetPointSize(10, 5);
  PSMTXTrans(m1, TE_zero[0], TE_zero[0], p->z);
  PSMTXConcat(cam, m1, m2);
  GXLoadPosMtxImm(m2, 0);
  GXSetBlendMode(1, 4, 5, 15);
  GXBegin(0xb0, 0, 2);
  GXPosition2f32(x0, y0);
  GXColor4u8(r, g, b, a);
  GXPosition2f32(x1, y1);
  GXColor4u8(r, g, b, a);
  GXBegin(0xb0, 0, 2);
  GXPosition2f32(x0, y0);
  GXColor4u8(r, g, b, a);
  GXPosition2f32(x2, y2);
  GXColor4u8(r, g, b, a);
  GXBegin(0xb0, 0, 2);
  GXPosition2f32(x3, y3);
  GXColor4u8(r, g, b, a);
  GXPosition2f32(x1, y1);
  GXColor4u8(r, g, b, a);
  GXBegin(0xb0, 0, 2);
  GXPosition2f32(x3, y3);
  GXColor4u8(r, g, b, a);
  GXPosition2f32(x2, y2);
  GXColor4u8(r, g, b, a);
  return ret;
}

#ifndef DOL
long Tera_line_set(LINE_G2 *pLine, ushort b, float z) {
  LINE_G2 *pL = pLine;
  TE_LINE *p;

  p = Tera_mem_alloc(0x54);
  if (p == 0) {
    return -1;
  }
  Tera_view_ortho(p->mtx);
  p->x0 = pL->x0;
  p->y0 = pL->y0;
  p->z0 = z;
  p->r0 = pL->r0;
  p->g0 = pL->g0;
  p->b0 = pL->b0;
  p->a0 = pL->code;
  p->x1 = pL->x1;
  p->y1 = pL->y1;
  p->z1 = z;
  p->r1 = pL->r1;
  p->g1 = pL->g1;
  p->b1 = pL->b1;
  p->a1 = pL->p1;
  p->width = 0xc;
  Tera_list_entry(5, b, p, TE_work.pFunc[14], 14);
  return Tera_list_flg_get();
}
#endif

long Tera_line_draw(void *pData) {
  long ret = 0;
  TE_LINE *p = pData;
  Mtx m2;
  Mtx m1;

  if (p == 0) {
    return ret;
  }
  Tera_view_ortho(p->mtx);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  GXSetVtxAttrFmt(0, 9, 1, 4, 0);
  GXSetVtxAttrFmt(0, 11, 1, 5, 0);
  D_put_blend_set(4, 0);
  GXSetNumChans(1);
  GXSetNumTexGens(0);
  GXSetTevOrder(0, 0xff, 0xff, 4);
  GXSetTevOp(0, 4);
  GXSetNumTevStages(1);
  GXSetLineWidth(p->width, 5);
  GXSetPointSize(p->width, 5);
  PSMTXTrans(m1, TE_zero[0], TE_zero[0], TE_zero[0]);
  PSMTXConcat(p->mtx, m1, m2);
  GXLoadPosMtxImm(m2, 0);
  GXSetBlendMode(1, 4, 5, 15);
  if (p->x0 == p->x1 && p->y0 == p->y1) {
    GXBegin(0xb8, 0, 1);
    GXPosition3f32(p->x0, p->y0, p->z0);
    GXColor4u8(p->r0, p->g0, p->b0, p->a0);
  } else {
    GXBegin(0xb0, 0, 2);
    GXPosition3f32(p->x0, p->y0, p->z0);
    GXColor4u8(p->r0, p->g0, p->b0, p->a0);
    GXPosition3f32(p->x1, p->y1, p->z1);
    GXColor4u8(p->r1, p->g1, p->b1, p->a1);
  }
  return ret;
}

#ifndef DOL
long Tera_model_set(long b, long x, long y, long z) {
  TE_CALL *p;

  p = Tera_mem_alloc(0x10);
  p->No = x;
  p->Cam_no = y;
  p->Mirror = z;
  p->z = b;
  Tera_list_entry(6, b, p, TE_work.pFunc[10], 10);
  return 0;
}
#endif

#ifndef DOL
long Tera_om_set(long b, long x, long y) {
  TE_CALL *p;

  p = Tera_mem_alloc(0x10);
  p->No = x;
  p->Cam_no = y;
  p->z = b;
  Tera_list_entry(6, b, p, TE_work.pFunc[11], 11);
  return 0;
}
#endif

#ifndef DOL
void Tera_ent_init(void) {
  TE_ENT *p = TE_ent;
  long i;

  for (i = 0; i < 0x20; i++) {
    p->unk0 = 0;
    p->unk4 = NULL;
    p->unk2 = 0;
    p->unk3 = 0;
    p->unk1 = 0;
    p++;
  }
}
#endif
