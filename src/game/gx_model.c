/* GX model drawing: material/TEV setup, vertex descriptor presets, textured strip drawers. */

#include "gx_types.h"
#include "byteorder.h"
#include "d_put.h"
#include "gc_misc.h"
#include "gx_func.h"
#include "gx_model.h"
#include "gxt.h"
#include "hsd_func.h"
#include "libgte.h"
#include "main.h"
#include "os_func.h"
#include "sca.h"
#include "shi_han.h"
#include "status.h"
#include "sub.h"
#include "system.h"
#include "tera.h"
#include "tmd.h"

typedef float (*MtxP)[4];

/* Points at a TMD_OBJ pair; passed to the vertex-descriptor presets. */
typedef struct GXM_OBJ {
  unsigned long Attribute;
  TMD_OBJ *pStrip;
  void *pVtx0;
  TMD_OBJ *pStrip1;
  void *pVtx1;
} GXM_OBJ;

typedef struct GXM_VTX12 {
  unsigned char u0, v0;
  unsigned short clut;
  unsigned char u1, v1;
  unsigned short tpage;
  unsigned char u2, v2;
  unsigned short Hide;
} GXM_VTX12;
typedef struct GXM_VTX16 {
  unsigned char u0, v0;
  unsigned short clut;
  unsigned char u1, v1;
  unsigned short tpage;
  unsigned char u2, v2;
  unsigned short Hide;
  unsigned char u3, v3;
  unsigned short padE;
} GXM_VTX16;
typedef struct GXM_SET {
  long pad0;
  long pad4;
  long pad8;
  long padC;
  long Attribute;
  TMD_OBJ *pS0;
  GXM_VTX12 *pV0;
  TMD_OBJ *pS1;
  GXM_VTX16 *pV1;
} GXM_SET;

/* The strip/vertex pointer pairs of GXM_SET, as passed to Gxm_texture_move_tri and Gxm_texture_move_quad. */
typedef struct GXM_PAIR {
  long Attribute;
  TMD_OBJ *pS0;
  GXM_VTX12 *pV0;
  TMD_OBJ *pS1;
  GXM_VTX16 *pV1;
} GXM_PAIR;

typedef struct GXM_DRAW {
  long No;
  long Cam_no;
  long Mirror;
} GXM_DRAW;

void PSMTXConcat();
void PSMTXMultVec();
void Matrix_to_mtx();
void Pos_to_screen();
void Light_gx_load();
void Gxt_model_gx_set();
ulong Rgb_conv();
void *ScaleMatrix();
void gte_ldv3();

static inline void GXPosition1x16(unsigned short x) {
  GXWGFifo.u16 = x;
}

static inline void GXNormal1x16(unsigned short x) {
  GXWGFifo.u16 = x;
}

static inline void GXPosition3s16(short x, short y, short z) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
  GXWGFifo.s16 = z;
}

static inline void GXNormal3s16(short x, short y, short z) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
  GXWGFifo.s16 = z;
}

#define CLAMP_S16(x) \
  ((x) < -32768.0f ? -32768.0f : (x) > 32767.0f ? 32767.0f : (x))

static inline void Vec_set(Vec *v, float x, float y, float z) {
  v->x = x;
  v->y = y;
  v->z = z;
}

static inline void Vec_copy(Vec *d, Vec *s) {
  d->x = s->x;
  d->y = s->y;
  d->z = s->z;
}

static inline void GXColor1u32(unsigned long c) {
  GXWGFifo.u32 = c;
}

static inline void GXTexCoord2u16(unsigned short s, unsigned short t) {
  GXWGFifo.u16 = s;
  GXWGFifo.u16 = t;
}

unsigned char Gxm_alpha_tbl[8] = {0xA0, 0xC0, 0x80, 0x60, 0xFF, 0xE0, 0xD0, 0x40};

long Gxm_parts_draw();
long Gxm_char_draw_all();
long Gxm_char_draw();
long Gxm_om_draw_all();
long Gxm_om_draw();
long Gxm_door_draw();
long Gxm_door_strip_draw();
long Gxm_door_strip_draw_zscale();
long Gxm_mtx_set();
long Gxm_view_mtx_set();
long Gxm_strip_draw();
long Gxm_strip_draw_bomb();
long Gxm_obj_draw_bomb();
long Gxm_strip_draw_ryu();
long Gxm_obj_draw_ryu();
long Gxm_strip_draw_color();
long Gxm_obj_draw_color();
long Gxm_strip_draw_hide();
long Gxm_obj_draw_hide();
long Gxm_strip_draw_zscale();
long Gxm_tri_draw();
long Gxm_quad_draw();
long Gxm_tri_draw_color();
long Gxm_quad_draw_color();
long Gxm_tri_draw_bomb();
long Gxm_quad_draw_bomb();
long Gxm_tri_draw_ryu();
long Gxm_quad_draw_ryu();
long Gxm_tri_draw_hide();
long Gxm_quad_draw_hide();
long Gxm_tri_draw_zscale();
long Gxm_quad_draw_zscale();
long Gxm_obj_z_get();

GXColor Gxm_vtx_col[4];
long Gxm_bomb_ofs;
long Gxm_ryu_gt3_y;
long Gxm_ryu_gt4_y;
#ifdef DOL
long Gxm_ryu_pos_y[3];
#else
long Gxm_ryu_pos_y[7];
#endif

/* Brightens a packed color by half. */
static void Col_scale(GXColor *pCol, ulong c) {
  float f;
  c = Rgb_conv(c);
  f = 1.5f * (c & 0xFF);
  if (f > 255.0f) {
    f = 255.0f;
  }
  pCol->r = f;
  f = 1.5f * ((c >> 8) & 0xFF);
  if (f > 255.0f) {
    f = 255.0f;
  }
  pCol->g = f;
  f = 1.5f * ((c >> 16) & 0xFF);
  if (f > 255.0f) {
    f = 255.0f;
  }
  pCol->b = f;
}

/* Same, with half of the brightened second color added to the first. */
static void Col_blend(GXColor *pCol, ulong c0, ulong c1) {
  float f;
  c0 = Rgb_conv(c0);
  c1 = Rgb_conv(c1);
  f = 1.5f * (c1 & 0xFF) / 2.0f + (c0 & 0xFF);
  if (f > 255.0f) {
    f = 255.0f;
  }
  pCol->r = f;
  f = 1.5f * ((c1 >> 8) & 0xFF) / 2.0f + ((c0 >> 8) & 0xFF);
  if (f > 255.0f) {
    f = 255.0f;
  }
  pCol->g = f;
  f = 1.5f * ((c1 >> 16) & 0xFF) / 2.0f + ((c0 >> 16) & 0xFF);
  if (f > 255.0f) {
    f = 255.0f;
  }
  pCol->b = f;
}

long Gxm_parts_draw(register ENEMY_WORK *e, register PARTS_W *p, register long a, register long b, MtxP mtx,
                 register long No) {
  Mtx m;
  Mtx sc;
  MATRIX M;
  MATRIX L;
  long v[4];
  register ulong flg;
  register long ret;
  register TMD_OBJ *s0;
  register TMD_OBJ *s1;
  ulong trans;
  GXColor col;
  ulong type;
  GXM_OBJ *o;
  flg = p->Be_flg;
  ret = 0;
  if (flg & PARTS_NO_CULL) {
    Set_light(p->Workm.t);
    Light_mtx_save(e->Work_no);
    Light_data_set(e->Work_no, 0);
    Light_gx_load(mtx, 0, 0, 0);
    ret = 1;
  }
  Matrix_copy(&p->Workm, &M);
  if (flg & PARTS_SCALE) {
    v[0] = p->Size_x;
    v[1] = p->Size_y;
    v[2] = p->Size_z;
    ScaleMatrix(&M, v);
  }
  if (flg & PARTS_WSCALE) {
    v[0] = p->Size_x;
    v[1] = p->Size_y;
    v[2] = p->Size_z;
    *(ulong *)&M.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&M.m[0][2] = 0;
    *(ulong *)&M.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&M.m[2][0] = 0;
    *(ulong *)&M.m[2][2] = Swap_half32(0x1000);
    ScaleMatrix(&M, v);
    MulMatrix0(&M, &p->Workm, &M);
    M.t[0] = p->Workm.t[0];
    M.t[1] = p->Workm.t[1];
    M.t[2] = p->Workm.t[2];
  }
  if (flg & PARTS_CULL && !Hit_ck_point4((VECTOR *)p->Workm.t, G.Cccut)) {
    flg |= PARTS_HIDE;
  }
  if (e->Id == 0xD) {
    switch (p->Parts_no) {
      case 0:
      break;
      case 1:
      case 2:
      case 3:
      case 4:
      case 5:
      case 6:
      case 7:
      case 8:
      case 9:
      case 10:
      return ret;
      case 11:
      break;
      case 12:
      case 13:
      return ret;
      case 14:
      break;
    }
  }
  trans = p->Attribute & 2;
  Col_scale(&col, p->Poly_rgb);
  if (trans) {
    if (Sys_conf.Flg & 0x4000) {
      GXSetAlphaCompare(4, 0, 0, 4, 0);
    } else {
      GXSetNumTevStages(1);
    }
    type = (p->Attribute & 0xC) >> 2;
    if (p->Attribute & 0x20) {
      col.a = (p->Poly_rgb >> 24) & 0xFF;
    } else {
      col.a = Gxm_alpha_tbl[type];
    }
    switch (type) {
      case 1:
      case 3:
      GXSetBlendMode(1, 4, 1, 15);
      break;
      case 2:
      GXSetBlendMode(3, 1, 1, 15);
      break;
    }
  } else {
    col.a = 0xFF;
  }
  GXSetChanMatColor(4, col);
  if (!(flg & PARTS_HIDE)) {
    Matrix_to_mtx(&M, m);
    if (!(flg & (PARTS_RYU | PARTS_BOMB))) {
      if (trans) {
        PSMTXScale(sc, 1.0075f, 1.0075f, 1.0075f);
        PSMTXConcat(m, sc, m);
      }
      Gxm_mtx_set(m, mtx);
      if (flg & PARTS_COLOR_CH) {
        Gxm_vtx_col[0] = col;
        *(ulong *)&Gxm_vtx_col[1] = 0xFF0000FF;
        Col_blend(&Gxm_vtx_col[2], p->Poly_rgb, COLOR_CH_FP(p)->Color1);
        Gxm_vtx_col[2].a = col.a;
        Col_blend(&Gxm_vtx_col[3], p->Poly_rgb, COLOR_CH_FP(p)->Color2);
        Gxm_vtx_col[3].a = col.a;
        if (p->pPacket && p->pPacket2) {
          if ((e->Id == 0x33 && No == 3) || (e->Id == 0x34 && No == 0x1A)) {
            Gxm_obj_draw_color(&p->Attribute, a, b, 0x1000);
          } else {
            Gxm_obj_draw_color(&p->Attribute, a, b, 0);
          }
        } else {
          if ((e->Id == 0x33 && No == 3) || (e->Id == 0x34 && No == 0x1A)) {
            Gxm_strip_draw_color(p->pTmd, a, b, 0x1000);
          } else {
            Gxm_strip_draw_color(p->pTmd, a, b, 0);
          }
        }
      } else {
        if (p->pPacket && p->pPacket2) {
          if ((e->Id == 0x33 && No == 3) || (e->Id == 0x34 && No == 0x1A)) {
            Gxm_obj_draw(&p->Attribute, a, b, 0x1000);
          } else {
            Gxm_obj_draw(&p->Attribute, a, b, 0);
          }
        } else {
          if ((e->Id == 0x33 && No == 3) || (e->Id == 0x34 && No == 0x1A)) {
            Gxm_strip_draw(p->pTmd, a, b, 0x1000);
          } else {
            Gxm_strip_draw(p->pTmd, a, b, 0);
          }
        }
      }
      return ret;
    }
    if (flg & PARTS_BOMB) {
      Gxm_bomb_ofs = Bomb_tbl[BOMB_FP(p)->Cnt0 >> 15][BOMB_FP(p)->Cnt0 & 0x7FFF];
      Gxm_view_mtx_set(mtx);
      if (p->pPacket && p->pPacket2) {
        Gxm_obj_draw_bomb(&p->Attribute, a, b, m);
      } else {
        Gxm_strip_draw_bomb(p->pTmd, a, b, m);
      }
    }
    if (flg & PARTS_RYU) {
      Gxm_ryu_gt3_y = RYU_FP(p)->Gt3_y;
      Gxm_ryu_gt4_y = RYU_FP(p)->Gt4_y;
      Gxm_ryu_pos_y[0] = p->Workm.t[1];
      CompM(&GsWSMATRIX, &p->Workm, &L);
      gte_SetRotMatrix(&L);
      gte_SetTransMatrix(&L);
      Gxm_view_mtx_set(mtx);
      if (p->pPacket && p->pPacket2) {
        Gxm_obj_draw_ryu(&p->Attribute, a, b, m);
      } else {
        Gxm_strip_draw_ryu(p->pTmd, a, b, m);
      }
    }
  }
  if (flg & PARTS_BOMB) {
    return ret;
  }
  if (flg & PARTS_RYU) {
    return ret;
  }
  if (flg & 4) {
    Matrix_to_mtx(&M, m);
    Gxm_mtx_set(m, mtx);
    if (p->pPacket && p->pPacket2) {
      o = (GXM_OBJ *)&p->Attribute;
      s0 = o->pStrip;
      DCStoreRange(s0->pVert, s0->nVert * 8);
      DCStoreRange(s0->pNormal, s0->nNormal * 8);
      s0 = o->pStrip1;
      DCStoreRange(s0->pVert, s0->nVert * 8);
      DCStoreRange(s0->pNormal, s0->nNormal * 8);
      if ((e->Id == 0x33 && No == 3) || (e->Id == 0x34 && No == 0x1A)) {
        Gxm_obj_draw(&p->Attribute, a, b, 0x1000);
      } else {
        Gxm_obj_draw(&p->Attribute, a, b, 0);
      }
    } else {
      s1 = (TMD_OBJ *)p->pTmd;
      DCStoreRange(s1->pVert, s1->nVert * 8);
      DCStoreRange(s1->pNormal, s1->nNormal * 8);
      s1 = (TMD_OBJ *)p->pTmd2;
      DCStoreRange(s1->pVert, s1->nVert * 8);
      DCStoreRange(s1->pNormal, s1->nNormal * 8);
      if ((e->Id == 0x33 && No == 3) || (e->Id == 0x34 && No == 0x1A)) {
        Gxm_strip_draw(p->pTmd, a, b, 0x1000);
      } else {
        Gxm_strip_draw(p->pTmd, a, b, 0);
      }
    }
  }
  if (trans) {
    if (Sys_conf.Flg & 0x4000) {
      GXSetAlphaCompare(6, 0xFF, 0, 6, 0xFF);
    } else {
      GXSetNumTevStages(2);
    }
    switch ((p->Attribute >> 2) & 3) {
      case 1:
      case 2:
      case 3:
      GXSetBlendMode(1, 4, 5, 15);
      break;
    }
  }
  return ret;
}

#ifndef DOL
long Gxm_char_draw_all(register long a, register long b, register MtxP m, register long mirror) {
  register ENEMY_WORK *e;
  register PARTS_W *q;
  register PARTS_W *q2;
  register long n;
  register ENEMY_WORK **pp;
  register ulong dbg;
  for (pp = G.pEnemy; pp != G.ppEnemy_end; pp++) {
    e = *pp;
    G.pEm = e;
    if (!(e->Be_flg & BE_ACTIVE)) {
      continue;
    }
    dbg = HSD_VIData.update_clr;
    if (dbg == 0 && e != PL) {
      continue;
    }
    q = e->pSin_parts_ptr;
    if (mirror) {
      if (G.Mirror_flg != 2) {
        if (!(unsigned char)Mirror_in_view(&G.pRoom->pRcut[G.Cut_no], G.Mirror_flg, &e->Pos_x)) {
          continue;
        }
      }
      q2 = e->pM_char_ptr;
    }
    if (q == 0) {
      continue;
    }
    Gxm_light_set(q->Workm.t, 0xcc);
    Light_data_set(e->Work_no, 0x33);
    Light_gx_load(m, 0, 0, 0);
    if (mirror) {
      GXSetCullMode(1);
    }
    n = e->Parts_num;
    if (Hit_ck_point4((VECTOR *)&e->Pos_x, G.Cccut) != 0 && !(e->Be_flg & BE_NO_DRAW)) {
      do {
        if (mirror) {
          if (q2->Be_flg & PARTS_ON &&
              Gxm_parts_draw(e, q2, a, b, m, e->Parts_num - n)) {
            Set_light(e->pSin_parts_ptr->Workm.t);
            Light_mtx_save(e->Work_no);
            Light_data_set(e->Work_no, 0);
            Light_gx_load(m, 0, 0, 0);
          }
          q2++;
        } else {
          if (q->Be_flg & PARTS_ON &&
              Gxm_parts_draw(e, q, a, b, m, e->Parts_num - n)) {
            Set_light(e->pSin_parts_ptr->Workm.t);
            Light_mtx_save(e->Work_no);
            Light_data_set(e->Work_no, 0);
            Light_gx_load(m, 0, 0, 0);
          }
        }
        q++;
      } while (--n != 0);
    } else if (mirror) {
      do {
        if (q2->Be_flg & (PARTS_CULL | PARTS_NO_CULL)) {
          if (q2->Be_flg & PARTS_ON &&
              Gxm_parts_draw(e, q2, a, b, m, e->Parts_num - n)) {
            Set_light(e->pSin_parts_ptr->Workm.t);
            Light_mtx_save(e->Work_no);
            Light_data_set(e->Work_no, 0);
            Light_gx_load(m, 0, 0, 0);
          }
        } else if (q2->Be_flg & PARTS_ON && !(q2->Be_flg & PARTS_BOMB) && q2->Be_flg & PARTS_RYU) {
        }
        q2++;
      } while (--n != 0);
    } else {
      do {
        if (q->Be_flg & (PARTS_CULL | PARTS_NO_CULL)) {
          if (q->Be_flg & PARTS_ON &&
              Gxm_parts_draw(e, q, a, b, m, e->Parts_num - n)) {
            Set_light(e->pSin_parts_ptr->Workm.t);
            Light_mtx_save(e->Work_no);
            Light_data_set(e->Work_no, 0);
            Light_gx_load(m, 0, 0, 0);
          }
        } else if (q->Be_flg & PARTS_ON && !(q->Be_flg & PARTS_BOMB) && q->Be_flg & PARTS_RYU) {
        }
        q++;
      } while (--n != 0);
    }
    if (mirror) {
      GXSetCullMode(2);
    }
  }
  return 1;
}
#endif

long Gxm_char_draw(register long a, register long b, register MtxP m, register long mirror, long idx) {
  register ENEMY_WORK *e;
  register PARTS_W *q;
  register PARTS_W *q2;
  register long n;
  register ENEMY_WORK **pp;
  register ulong dbg;
  pp = &G.pEnemy[idx];
  e = *pp;
  G.pEm = e;
  if (e != 0) {
    if (!(e->Be_flg & BE_ACTIVE)) {
      return 0;
    }
    dbg = HSD_VIData.update_clr;
    if (dbg == 0 && e != PL) {
      return 0;
    }
    q = e->pSin_parts_ptr;
    if (mirror) {
      if (G.Mirror_flg != 2) {
        if (!(unsigned char)Mirror_in_view(&G.pRoom->pRcut[G.Cut_no], G.Mirror_flg, &e->Pos_x)) {
          return 0;
        }
      }
      q2 = e->pM_char_ptr;
    }
    if (q == 0) {
      return 0;
    }
    Gxm_light_set(q->Workm.t, 0xcc);
    Light_data_set(e->Work_no, 0x33);
    Light_gx_load(m, 0, 0, 0);
    if (mirror) {
      GXSetCullMode(1);
    }
    n = e->Parts_num;
    if (Hit_ck_point4((VECTOR *)&e->Pos_x, G.Cccut) != 0 && !(e->Be_flg & BE_NO_DRAW)) {
      if (mirror) {
        do {
          if (q2->Be_flg & PARTS_ON &&
              Gxm_parts_draw(e, q2, a, b, m, e->Parts_num - n)) {
            Set_light(e->pSin_parts_ptr->Workm.t);
            Light_mtx_save(e->Work_no);
            Light_data_set(e->Work_no, 0);
            Light_gx_load(m, 0, 0, 0);
          }
          q2++;
        } while (--n != 0);
      } else {
        do {
          if (q->Be_flg & PARTS_ON &&
              Gxm_parts_draw(e, q, a, b, m, e->Parts_num - n)) {
            Set_light(e->pSin_parts_ptr->Workm.t);
            Light_mtx_save(e->Work_no);
            Light_data_set(e->Work_no, 0);
            Light_gx_load(m, 0, 0, 0);
          }
          q++;
        } while (--n != 0);
      }
    } else if (mirror) {
      do {
        if (q2->Be_flg & (PARTS_CULL | PARTS_NO_CULL)) {
          if (q2->Be_flg & PARTS_ON &&
              Gxm_parts_draw(e, q2, a, b, m, e->Parts_num - n)) {
            Set_light(e->pSin_parts_ptr->Workm.t);
            Light_mtx_save(e->Work_no);
            Light_data_set(e->Work_no, 0);
            Light_gx_load(m, 0, 0, 0);
          }
        } else if (q2->Be_flg & PARTS_ON && !(q2->Be_flg & PARTS_BOMB) && q2->Be_flg & PARTS_RYU) {
        }
        q2++;
      } while (--n != 0);
    } else {
      do {
        if (q->Be_flg & (PARTS_CULL | PARTS_NO_CULL)) {
          if (q->Be_flg & PARTS_ON &&
              Gxm_parts_draw(e, q, a, b, m, e->Parts_num - n)) {
            Set_light(e->pSin_parts_ptr->Workm.t);
            Light_mtx_save(e->Work_no);
            Light_data_set(e->Work_no, 0);
            Light_gx_load(m, 0, 0, 0);
          }
        } else if (q->Be_flg & PARTS_ON && !(q->Be_flg & PARTS_BOMB) && q->Be_flg & PARTS_RYU) {
        }
        q++;
      } while (--n != 0);
    }
    if (mirror) {
      GXSetCullMode(2);
    }
  }
  return 1;
}

#ifndef DOL
long Gxm_sel_draw(long a, long b, register MtxP c) {
  register ENEMY_WORK *p;
  register PARTS_W *q;
  register long i;
  register long n;
  p = G.pEnemy[0];
  for (i = 0; i < 4; i++) {
    G.pEm = p;
    Light_data_set(p->Work_no, 0);
    Light_gx_load(c, 0, 0, 0);
    q = p->pSin_parts_ptr;
    G.Player_pSin_parts_ptr = p->pSin_parts_ptr;
    G.Player_M = *(MATRIX *)p->M;
    n = p->Parts_num;
    do {
      if (q->Be_flg & PARTS_ON) {
        Gxm_parts_draw(p, q, a, b, c, p->Parts_num - n);
      }
      q++;
    } while (--n != 0);
    p++;
  }
  return 1;
}
#endif

#ifndef DOL
long Gxm_om_draw_all(register long a, register long b, register MtxP mtx) {
  Mtx m;
  Mtx rot;
  GXColor col;
  register OBJ_MODEL_WORK *p;
  register ulong i;
  register ulong room;
  register ulong flg;
  register ulong last;
  register GXColor *amb;
  register ulong type;
  register ulong mode;
  register PARTS_W *part;
  register ulong trans;
  GXInvalidateTexAll();
  room = Room_id_get(1);
  last = i = 0;
  while (i < G.pRoom->nOmodel) {
    p = &G.Ob_model[i];
    i++;
    if (p->Be_flg & BE_ACTIVE) {
      if (p->Be_flg & BE_NO_DRAW) {
        continue;
      }
      Matrix_to_mtx(&p->Workm, m);
      Gxm_light_set(p->Workm.t, 0xCC);
      Light_data_set(i + 0xBF, 0x33);
      if ((room & 0xFFFF) == 0x702 && i == 1) {
        amb = (GXColor *)Light_col_get(1);
        amb->r = amb->g = amb->b = 0x60;
      }
      Light_gx_load(mtx, 0, 0, 0);
      if (G.System_flg & SYS_EX) {
        if (room == 0xA0112 && G.System_flg & SYS_EX) {
          continue;
        }
      } else {
        if (!(G.Status_flg & STAT_SCENARIO_B) && room == 0x90615 && i == 4) {
          continue;
        }
        if (room == 0x30307 && i == 3 && p->Workm.t[1] != 0) {
          continue;
        }
        if (room == 0x2040B && i == 2) {
          continue;
        }
        if ((room == 0x20617 || room == 0x60617 || room == 0xD0617 || room == 0xE0617) && i == 8) {
          continue;
        }
      }
      flg = 0;
      if (!(G.System_flg & SYS_EX)) {
        if (G.Status_flg & STAT_SCENARIO_B) {
          if (room == 0x90615 && i == 9) {
            flg |= 0x8000;
            MTXRotRad(rot, 'x', 1.2217305f);
            PSMTXConcat(m, rot, m);
          }
        } else if ((room & 0xFFFF) == 0x615 && i == 3 && last == 0) {
          last = 0x10003;
          continue;
        }
        if ((room & 0xFFFF) == 0x60D && (i == 5 || i == 6 || i == 7)) {
          continue;
        }
        if ((room & 0xFFFF) == 0x40B && (i == 1 || i == 2)) {
          flg |= 0x100;
        }
        if (room == 0xB0612 && i == 16) {
          flg |= 0x1000;
        }
        if (room == 0x2060A && i <= 4) {
          continue;
        }
      }
      if ((room & 0xFFFF) == 0x20E && i == 1) {
        if (last == 0) {
          last = 0x10001;
          continue;
        }
        flg |= 0x1000;
      }
      switch (flg & 0xF000) {
      case 0x9000:
        GXSetCullMode(0);
      case 0x1000:
        GXSetZMode(1, 3, 0);
        break;
      case 0xA000:
        GXSetCullMode(0);
      case 0x2000:
        GXSetZMode(1, 7, 1);
        break;
      case 0x8000:
        GXSetCullMode(0);
        break;
      }
      Col_scale(&col, p->Poly_rgb);
      trans = p->Attribute & 2;
      if (trans) {
        if (Sys_conf.Flg & 0x4000) {
          GXSetAlphaCompare(4, 0, 0, 4, 0);
        } else {
          GXSetNumTevStages(1);
        }
        if (flg & 0x100) {
          type = (flg >> 4) & 3;
          col.a = Gxm_alpha_tbl[flg & 7];
        } else {
          type = (p->Attribute & 0xC) >> 2;
          col.a = Gxm_alpha_tbl[type];
        }
        switch (type) {
        case 1:
        case 3:
          GXSetBlendMode(1, 4, 1, 15);
          break;
        case 2:
          GXSetBlendMode(3, 1, 1, 15);
          break;
        }
      } else {
        col.a = 0xFF;
      }
      GXSetChanMatColor(4, col);
      if (room != 0x30616 || p->Work_no != 1) {
        if (p->Free0 == 1) {
          Gxm_mtx_set(m, mtx);
          GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
          if (p->pPacket && p->pPacket2) {
            Gxm_obj_draw_hide(&p->Attribute, a, b);
          } else {
            Gxm_strip_draw_hide(p->pTmd, a, b);
          }
          GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
        } else if (Hit_ck_point4((VECTOR *)p->Workm.t, G.Cccut) || p->Be_flg & BE_ALWAYS_DRAW) {
          part = &p->Parts;
          if (part->Be_flg & PARTS_BOMB) {
            Gxm_view_mtx_set(mtx);
            Gxm_bomb_ofs =
                Bomb_tbl[BOMB_FP(part)->Cnt0 >> 15][BOMB_FP(part)->Cnt0 & 0x7FFF];
            if (p->pPacket && p->pPacket2) {
              Gxm_obj_draw_bomb(&p->Attribute, a, b, m);
            } else {
              Gxm_strip_draw_bomb(p->pTmd, a, b, m);
            }
          } else {
            Gxm_mtx_set(m, mtx);
            if (p->Attribute & 0x10) {
              if ((room & 0xFFFF) == 0x702 && i == 1) {
                GXSetChanCtrl(0, 1, 0, 0, 3, 2, 1);
              } else if (trans) {
                GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
              } else {
                D_put_tev_set(0, 0xE);
                D_put_tev_set(1, 0xE);
              }
            }
            mode = 0;
            if (!(G.System_flg & SYS_EX) && (room & 0xFFFF) == 0x40B && (i == 1 || i == 2)) {
              mode = 2;
            }
            if ((room & 0xFFFF) == 0x216 && i == 1) {
              mode = 1;
            }
            if (room == 0x60202 && i == 1) {
              mode = 0x1000;
            }
            if (p->pPacket && p->pPacket2) {
              Gxm_obj_draw(&p->Attribute, a, b, mode);
            } else {
              Gxm_strip_draw(p->pTmd, a, b, mode);
            }
            if (p->Attribute & 0x10) {
              if (trans) {
                GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
              } else {
                D_put_tev_set(0, 0);
                D_put_tev_set(1, 0xC);
              }
            }
          }
        }
      }
      if (trans) {
        if (Sys_conf.Flg & 0x4000) {
          GXSetAlphaCompare(6, 0xFF, 0, 6, 0xFF);
        } else {
          GXSetNumTevStages(2);
        }
        switch (type) {
        case 1:
        case 2:
        case 3:
          GXSetBlendMode(1, 4, 5, 15);
          break;
        }
      }
      p->Old_x = (short)p->M.t[0];
      p->Old_y = (short)p->M.t[1];
      p->Old_z = (short)p->M.t[2];
      p->Atd_old_x = (short)p->Atd_x;
      p->Atd_old_y = (short)p->Atd_y;
      p->Atd_old_z = (short)p->Atd_z;
      if (flg & 0xF000) {
        GXSetCullMode(2);
        GXSetZMode(1, 3, 1);
      }
    }
    if (last & 0x10000 && i == G.pRoom->nOmodel) {
      i = (last & 0xFFFF) - 1;
      last |= 0x20000;
      continue;
    }
    if (last & 0x20000) {
      break;
    }
  }
  return 1;
}
#endif

long Gxm_om_draw(register long a, register long b, register MtxP mtx, long No) {
  Mtx m;
  Mtx rot;
  GXColor col;
  register OBJ_MODEL_WORK *p;
  register ulong i;
  register ulong room;
  register ulong flg;
  register ulong trans;
  register GXColor *amb;
  register ulong type;
  register ulong mode;
  register PARTS_W *part;
  GXInvalidateTexAll();
  room = Room_id_get(1);
  i = No;
  if (i < G.pRoom->nOmodel) {
    p = &G.Ob_model[i];
    i++;
    if (p->Be_flg & BE_ACTIVE) {
      if (p->Be_flg & BE_NO_DRAW) {
        return 0;
      }
      Matrix_to_mtx(&p->Workm, m);
      Gxm_light_set(p->Workm.t, 0xCC);
      Light_data_set(i + 0xBF, 0x33);
      if ((room & 0xFFFF) == 0x702 && i == 1) {
        amb = (GXColor *)Light_col_get(1);
        amb->r = amb->g = amb->b = 0x60;
      }
      Light_gx_load(mtx, 0, 0, 0);
      switch (p->Free0) {
      case 3:
        flg = 0x2000;
        break;
      default:
        flg = 0;
        break;
      }
      if (!(G.System_flg & SYS_EX)) {
        if ((G.System_flg & SYS_TOFU || G.System_flg & SYS_SURVIVOR) && room == 0xC011C && i <= 3) {
          flg |= 0x2000;
        }
        if (G.Status_flg & STAT_SCENARIO_B) {
          if (room == 0x90615 && i == 9) {
            flg |= 0x8000;
            MTXRotRad(rot, 'x', 1.2217305f);
            PSMTXConcat(m, rot, m);
          }
        } else {
          if ((room & 0xFFFF) == 0x10C && i == 1) {
            return 0;
          }
          if ((room & 0xFFFF) == 0x206 && i == 1) {
            return 0;
          }
        }
        if ((room & 0xFFFF) == 0x60D && (i == 5 || i == 6 || i == 7)) {
          flg |= 0x1000;
        }
        if ((room & 0xFFFF) == 0x40B && (i == 1 || i == 2)) {
          return 0;
        }
        if (room == 0xB0612 && i == 16) {
          return 0;
        }
        if ((room & 0xFFFF) == 0x20E && i == 1) {
          return 0;
        }
        if (room == 0x2060A && i <= 4) {
          flg |= 0x2000;
        }
      }
      switch (flg & 0xF000) {
      case 0x9000:
        GXSetCullMode(0);
      case 0x1000:
        GXSetZMode(1, 1, 0);
        break;
      case 0xA000:
        GXSetCullMode(0);
      case 0x2000:
        GXSetZMode(1, 7, 1);
        break;
      case 0x8000:
        GXSetCullMode(0);
        break;
      }
      Col_scale(&col, p->Poly_rgb);
      trans = p->Attribute & 2 || flg & 0x200;
      if (trans) {
        if (Sys_conf.Flg & 0x4000) {
          GXSetAlphaCompare(4, 0, 0, 4, 0);
        } else {
          GXSetNumTevStages(1);
        }
        if (flg & 0x100) {
          type = (flg >> 4) & 3;
          col.a = Gxm_alpha_tbl[flg & 7];
        } else {
          type = (p->Attribute & 0xC) >> 2;
          col.a = Gxm_alpha_tbl[type];
        }
        switch (type) {
        case 1:
        case 3:
          GXSetBlendMode(1, 4, 1, 15);
          break;
        case 2:
          GXSetBlendMode(3, 1, 1, 15);
          break;
        }
      } else {
        col.a = 0xFF;
      }
      GXSetChanMatColor(4, col);
      if (room != 0x30616 || p->Work_no != 1) {
        if (p->Free0 == 1) {
          Gxm_mtx_set(m, mtx);
          GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
          if (p->pPacket && p->pPacket2) {
            Gxm_obj_draw_hide(&p->Attribute, a, b);
          } else {
            Gxm_strip_draw_hide(p->pTmd, a, b);
          }
          GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
        } else if (Hit_ck_point4((VECTOR *)p->Workm.t, G.Cccut) || p->Be_flg & BE_ALWAYS_DRAW) {
          part = &p->Parts;
          if (part->Be_flg & PARTS_BOMB) {
            Gxm_view_mtx_set(mtx);
            Gxm_bomb_ofs =
                Bomb_tbl[BOMB_FP(part)->Cnt0 >> 15][BOMB_FP(part)->Cnt0 & 0x7FFF];
            if (p->pPacket && p->pPacket2) {
              Gxm_obj_draw_bomb(&p->Attribute, a, b, m);
            } else {
              Gxm_strip_draw_bomb(p->pTmd, a, b, m);
            }
          } else {
            Gxm_mtx_set(m, mtx);
            if (p->Attribute & 0x10) {
              if ((room & 0xFFFF) == 0x702 && i == 1) {
                GXSetChanCtrl(0, 1, 0, 0, 3, 2, 1);
              } else if (trans) {
                GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
              } else {
                D_put_tev_set(0, 0xE);
                D_put_tev_set(1, 0xE);
              }
            }
            mode = 0;
            if (!(G.System_flg & SYS_EX) && (room & 0xFFFF) == 0x40B && (i == 1 || i == 2)) {
              mode = 2;
            }
            if ((room & 0xFFFF) == 0x216 && i == 1) {
              mode = 1;
            }
            if (room == 0x60202 && i == 1) {
              mode = 0x1000;
            }
            if (p->pPacket && p->pPacket2) {
              Gxm_obj_draw(&p->Attribute, a, b, mode);
              if (!trans) {
                switch (flg & 0xF000) {
                case 0x2000:
                case 0xA000:
                  GXSetZMode(1, 1, 1);
                  Gxm_obj_draw(&p->Attribute, a, b, mode);
                  break;
                }
              }
            } else {
              Gxm_strip_draw(p->pTmd, a, b, mode);
              if (!trans) {
                switch (flg & 0xF000) {
                case 0x2000:
                case 0xA000:
                  GXSetZMode(1, 1, 1);
                  Gxm_strip_draw(p->pTmd, a, b, mode);
                  break;
                }
              }
            }
            if (p->Attribute & 0x10) {
              if (trans || (room == 0xF0702 && i == 1)) {
                GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
              } else {
                D_put_tev_set(0, 0);
                D_put_tev_set(1, 0xC);
              }
            }
          }
        }
      }
      if (trans) {
        if (Sys_conf.Flg & 0x4000) {
          GXSetAlphaCompare(6, 0xFF, 0, 6, 0xFF);
        } else {
          GXSetNumTevStages(2);
        }
        switch (type) {
        case 1:
        case 2:
        case 3:
          GXSetBlendMode(1, 4, 5, 15);
          break;
        }
      }
      if (flg & 0xF000) {
        GXSetCullMode(2);
        GXSetZMode(1, 1, 1);
      }
      p->Old_x = (short)p->M.t[0];
      p->Old_y = (short)p->M.t[1];
      p->Old_z = (short)p->M.t[2];
      p->Atd_old_x = (short)p->Atd_x;
      p->Atd_old_y = (short)p->Atd_y;
      p->Atd_old_z = (short)p->Atd_z;
    }
  }
  return 1;
}

long Gxm_file_draw(long a, long b, MtxP c) {
  Mtx M;
  SHI_CAMERA *pCam;
  ulong n, m;
  long No;
  MD_WORK *p;
  n = 3;
  pCam = D_put_cam3d_get(0);
  pCam->View[0] = -92.0f;
  pCam->View[2] = -((0x78 - (St.Frame_pos_y + 0x46)) * 2);
  pCam->Scissor[0] = -92.0f;
  pCam->Scissor[2] = -((0x78 - (St.Frame_pos_y + 0x46)) * 2);
  Camera_persp_set(pCam);
  GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
  No = 0;
  do {
    n--;
    p = &St.Fmodel[n * 10];
    Matrix_to_mtx(&p->Workm, M);
    Light_data_set(No + 0xC0, 0);
    Light_gx_load(c, 0, 0, 0);
    No++;
    Gxm_mtx_set(M, c);
    Gxm_obj_draw(p, a, b, 0);
    m = 8;
    do {
      m--;
      p = &St.Fmodel[n * 10 + m + 1];
      if (G.File_tag_bk[m + n * 8] != 0xFF) {
        Matrix_to_mtx(&p->Workm, M);
        Light_data_set(No + 0xC0, 0);
        Light_gx_load(c, 0, 0, 0);
        No++;
        Gxm_mtx_set(M, c);
        Gxm_obj_draw(p, a, b, 0);
      }
    } while (m != 0);
  } while (n != 0);
  GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
  pCam->View[0] = 0.0f;
  pCam->View[2] = 0.0f;
  pCam->Scissor[0] = 0.0f;
  pCam->Scissor[2] = 0.0f;
  Camera_persp_set(pCam);
  return 1;
}

#ifndef DOL
long Gxm_door_draw(char *x, TMD_OBJ *s, MtxP mtx, long n, ulong flags) {
  register char *p = x;
  Mtx m;
  GXColor col;
  if (*(unsigned short *)(p + 0x144) & 0x100) {
    GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
  }
  col.r = *(ulong *)(p + 0x7c) & 0xFF;
  col.g = (*(ulong *)(p + 0x7c) >> 8) & 0xFF;
  col.b = (*(ulong *)(p + 0x7c) >> 16) & 0xFF;
  if (*(unsigned short *)(p + 0x144) & 0x4000) {
    GXSetNumTevStages(1);
    col.a = 0xA0;
  } else {
    col.a = 0xFF;
  }
  GXSetChanMatColor(4, col);
  Light_data_set_raw(0xFF - n, 0);
  Light_gx_load(mtx, 0, 0, 0);
  Matrix_to_mtx(p + 0x54, m);
  Gxm_mtx_set(m, mtx);
  if ((flags >> (n + 0x10)) & 1) {
    GXSetZMode(1, 7, 1);
  }
  if (*(unsigned short *)(p + 0x144) & 0x2000) {
    Gxm_door_strip_draw_zscale(s, *(unsigned short *)(p + 0x146), 0, 0);
  } else {
    Gxm_door_strip_draw(s, *(unsigned short *)(p + 0x146), 0, 0);
  }
  if (*(unsigned short *)(p + 0x144) & 0x100) {
    GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
  }
  if ((flags >> (n + 0x10)) & 1) {
    GXSetZMode(1, 3, 1);
  }
  if (*(unsigned short *)(p + 0x144) & 0x4000) {
    GXSetNumTevStages(2);
  }
}
#endif

#ifndef DOL
long Gxm_door_strip_draw(TMD_OBJ *s, long no, long a, long b) {
  register TMD_OBJ *p;
  p = s;
  p += no * 2;
  Gxm_strip_draw(p, a, b, 0);
  return 1;
}
#endif

#ifndef DOL
long Gxm_door_strip_draw_zscale(TMD_OBJ *s, long no, long a, long b) {
  register TMD_OBJ *p;
  p = s;
  p += no * 2;
  Gxm_strip_draw_zscale(p, a, b, 0);
  return 1;
}
#endif

long Gxm_mtx_set(MtxP a, MtxP b) {
  Mtx m;
  Mtx inv;
  PSMTXConcat(b, a, m);
  GXLoadPosMtxImm(m, 0);
  Mtx_trans_clr(m);
  PSMTXInverse(m, inv);
  PSMTXTranspose(inv, m);
  GXLoadNrmMtxImm(m, 0);
  return 1;
}

long Gxm_view_mtx_set(register MtxP a) {
  Mtx m;
  Mtx inv;
  GXLoadPosMtxImm(a, 0);
  Mtx_copy(a, m);
  Mtx_trans_clr(m);
  PSMTXInverse(m, inv);
  PSMTXTranspose(inv, m);
  GXLoadNrmMtxImm(m, 0);
  return 1;
}

long Gxm_strip_draw(register TMD_OBJ *s, register long a, register long b, register long c) {
  GXInvalidateVtxCache();
  GXSetArray(9, s[0].pVert, 8);
  GXSetArray(10, s[0].pNormal, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(13, 1);
  Gxm_tri_draw(&s[0], s[0].pPrim2, a, b, c);
  Gxm_quad_draw(&s[1], s[1].pPrim2, a, b, c);
  return 1;
}

long Gxm_obj_draw(void *o, register long a, register long b, register long c) {
  register GXM_OBJ *p = o;
  register TMD_OBJ *s = p->pStrip;
  GXInvalidateVtxCache();
  GXSetArray(9, s->pVert, 8);
  GXSetArray(10, s->pNormal, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(13, 1);
  Gxm_tri_draw(s, p->pVtx0, a, b, c);
  Gxm_quad_draw(s + 1, p->pVtx1, a, b, c);
  return 1;
}

long Gxm_strip_draw_bomb(register TMD_OBJ *s, register long a, register long b, register long c) {
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
  Gxm_tri_draw_bomb(&s[0], s[0].pPrim2, a, b, c, 0);
  Gxm_quad_draw_bomb(&s[1], s[1].pPrim2, a, b, c, 0);
  GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
  return 1;
}

long Gxm_obj_draw_bomb(GXM_OBJ *o, register long a, register long b, register long c) {
  register GXM_OBJ *p = o;
  register TMD_OBJ *s = p->pStrip;
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(13, 1);
  GXSetChanCtrl(0, 0, 0, 0, 0, 2, 2);
  Gxm_tri_draw_bomb(s, p->pVtx0, a, b, c, 0);
  Gxm_quad_draw_bomb(s + 1, p->pVtx1, a, b, c, 0);
  GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
  return 1;
}

long Gxm_strip_draw_ryu(register TMD_OBJ *s, register long a, register long b, register long c) {
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(10, 1);
  GXSetVtxDesc(13, 1);
  GXSetCullMode(0);
  Gxm_tri_draw_ryu(&s[0], s[0].pPrim2, a, b, c, 0);
  Gxm_quad_draw_ryu(&s[1], s[1].pPrim2, a, b, c, 0);
  GXSetCullMode(2);
  return 1;
}

long Gxm_obj_draw_ryu(GXM_OBJ *o, register long a, register long b, register long c) {
  register GXM_OBJ *p = o;
  register TMD_OBJ *s = p->pStrip;
  GXClearVtxDesc();
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(10, 1);
  GXSetVtxDesc(13, 1);
  GXSetCullMode(0);
  Gxm_tri_draw_ryu(s, p->pVtx0, a, b, c, 0);
  Gxm_quad_draw_ryu(s + 1, p->pVtx1, a, b, c, 0);
  GXSetCullMode(2);
  return 1;
}

long Gxm_strip_draw_color(register TMD_OBJ *s, register long a, register long b, register long c) {
  GXSetChanCtrl(0, 1, 0, 1, 7, 2, 1);
  GXInvalidateVtxCache();
  GXSetArray(9, s[0].pVert, 8);
  GXSetArray(10, s[0].pNormal, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(11, 1);
  GXSetVtxDesc(13, 1);
  Gxm_tri_draw_color(&s[0], s[0].pPrim2, a, b, c);
  Gxm_quad_draw_color(&s[1], s[1].pPrim2, a, b, c);
  GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
  return 1;
}

long Gxm_obj_draw_color(GXM_OBJ *o, register long a, register long b, register long c) {
  register GXM_OBJ *p = o;
  register TMD_OBJ *s = p->pStrip;
  GXSetChanCtrl(0, 1, 0, 1, 7, 2, 1);
  GXInvalidateVtxCache();
  GXSetArray(9, s->pVert, 8);
  GXSetArray(10, s->pNormal, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(11, 1);
  GXSetVtxDesc(13, 1);
  Gxm_tri_draw_color(s, p->pVtx0, a, b, c);
  Gxm_quad_draw_color(s + 1, p->pVtx1, a, b, c);
  GXSetChanCtrl(0, 1, 0, 0, 7, 2, 1);
  return 1;
}

long Gxm_strip_draw_hide(register TMD_OBJ *s, register long a, register long b) {
  GXInvalidateVtxCache();
  GXSetArray(9, s[0].pVert, 8);
  GXSetArray(10, s[0].pNormal, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(13, 1);
  Gxm_tri_draw_hide(&s[0], s[0].pPrim2, a, b, 0);
  Gxm_quad_draw_hide(&s[1], s[1].pPrim2, a, b, 0);
  return 1;
}

long Gxm_obj_draw_hide(GXM_OBJ *o, register long a, register long b) {
  register GXM_OBJ *p = o;
  register TMD_OBJ *s = p->pStrip;
  GXInvalidateVtxCache();
  GXSetArray(9, s->pVert, 8);
  GXSetArray(10, s->pNormal, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(13, 1);
  Gxm_tri_draw_hide(s, p->pVtx0, a, b, 0);
  Gxm_quad_draw_hide(s + 1, p->pVtx1, a, b, 0);
  return 1;
}

#ifndef DOL
long Gxm_strip_draw_zscale(register TMD_OBJ *s, register long a, register long b) {
  GXInvalidateVtxCache();
  GXSetArray(9, s[0].pVert, 8);
  GXSetArray(10, s[0].pNormal, 8);
  GXClearVtxDesc();
  GXSetVtxDesc(9, 3);
  GXSetVtxDesc(10, 3);
  GXSetVtxDesc(13, 1);
  Gxm_tri_draw_zscale(&s[0], s[0].pPrim2, a, b, 0);
  Gxm_quad_draw_zscale(&s[1], s[1].pPrim2, a, b, 0);
  return 1;
}
#endif

long Gxm_tri_draw(register TMD_OBJ *s, register GXM_VTX12 *v, long a, long b, long mode) {
  register char *pos;
  GXColor col;
  GXColor col2;
  register unsigned short *t;
  register long lit;
  register unsigned short w;
  register unsigned short h;
  register unsigned short no;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  register long prev;
  t = (unsigned short *)s->pPrim;
  if (t == 0 || v == 0) {
    return 0;
  }
  lit = prev = -1;
  for (i = 0; i < s->nPrim; i++, t += 6, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    if (mode & 0x1000) {
      s0 = ((v->u0 + 1) << 15) / (unsigned long)w;
      t0 = ((v->v0 + 1) << 15) / (unsigned long)h;
      s1 = ((v->u1 + 1) << 15) / (unsigned long)w;
      t1 = ((v->v1 + 1) << 15) / (unsigned long)h;
      s2 = ((v->u2 + 1) << 15) / (unsigned long)w;
      t2 = ((v->v2 + 1) << 15) / (unsigned long)h;
    } else {
      s0 = (v->u0 << 15) / (w - 1U);
      t0 = (v->v0 << 15) / (h - 1U);
      s1 = (v->u1 << 15) / (w - 1U);
      t1 = (v->v1 << 15) / (h - 1U);
      s2 = (v->u2 << 15) / (w - 1U);
      t2 = (v->v2 << 15) / (h - 1U);
    }
    switch (mode & 0xF) {
    case 1:
      pos = s->pVert;
      if (*(short *)(pos + (t[1] << 3) + 2) != 0) {
        lit = 1;
      } else {
        lit = 0;
      }
      if (lit != prev) {
        prev = lit;
        if (lit) {
          col.a = 0xFF;
        } else {
          col.a = Gxm_alpha_tbl[0];
        }
        GXSetChanMatColor(2, col);
      }
      break;
    case 2:
      if (lit == -1) {
        lit++;
        col2.a = 0xFF;
        GXSetChanMatColor(2, col2);
      }
      break;
    }
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    GXBegin(0x90, a, 3);
    GXPosition1x16((long)t[1]);
    GXNormal1x16((long)t[0]);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)t[3]);
    GXNormal1x16((long)t[2]);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)t[5]);
    GXNormal1x16((long)t[4]);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}

long Gxm_quad_draw(register TMD_OBJ *s, register GXM_VTX16 *v, long a, long b, long mode) {
  register char *pos;
  GXColor col;
  GXColor col2;
  register unsigned short *t;
  register short (*pos2)[4];
  register long lit;
  register unsigned short w;
  register unsigned short h;
  register unsigned short no;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  register unsigned short s3;
  register unsigned short t3;
  register long prev;
  t = (unsigned short *)s->pPrim;
  if (t == 0) {
    return 0;
  }
  lit = prev = -1;
  for (i = 0; i < s->nPrim; i++, t += 8, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    if (mode & 0x1000) {
      s0 = ((v->u0 + 1) << 15) / (unsigned long)w;
      t0 = ((v->v0 + 1) << 15) / (unsigned long)h;
      s1 = ((v->u1 + 1) << 15) / (unsigned long)w;
      t1 = ((v->v1 + 1) << 15) / (unsigned long)h;
      s2 = ((v->u2 + 1) << 15) / (unsigned long)w;
      t2 = ((v->v2 + 1) << 15) / (unsigned long)h;
      s3 = ((v->u3 + 1) << 15) / (unsigned long)w;
      t3 = ((v->v3 + 1) << 15) / (unsigned long)h;
    } else {
      s0 = (v->u0 << 15) / (w - 1U);
      t0 = (v->v0 << 15) / (h - 1U);
      s1 = (v->u1 << 15) / (w - 1U);
      t1 = (v->v1 << 15) / (h - 1U);
      s2 = (v->u2 << 15) / (w - 1U);
      t2 = (v->v2 << 15) / (h - 1U);
      s3 = (v->u3 << 15) / (w - 1U);
      t3 = (v->v3 << 15) / (h - 1U);
    }
    switch (mode & 0xF) {
    case 1:
      pos = s->pVert;
      if (*(short *)(pos + (t[1] << 3) + 2) != 0) {
        lit = 1;
      } else {
        lit = 0;
      }
      if (lit != prev) {
        prev = lit;
        if (lit) {
          col.a = 0xFF;
        } else {
          col.a = Gxm_alpha_tbl[0];
        }
        GXSetChanMatColor(2, col);
      }
      break;
    case 2:
      pos2 = s->pVert;
      if (pos2[t[1]][1] == pos2[t[3]][1] ||
          pos2[t[1]][1] == pos2[t[5]][1] ||
          pos2[t[1]][1] == pos2[t[7]][1]) {
        lit = 0;
      } else {
        lit = 1;
      }
      if (lit != prev) {
        prev = lit;
        if (lit) {
          col2.a = 0xFF;
        } else {
          col2.a = 0x60;
        }
        GXSetChanMatColor(2, col2);
      }
      break;
    }
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    GXBegin(0x80, a, 4);
    GXPosition1x16((long)t[1]);
    GXNormal1x16((long)t[0]);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)t[3]);
    GXNormal1x16((long)t[2]);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)t[7]);
    GXNormal1x16((long)t[6]);
    GXTexCoord2u16(s3, t3);
    GXPosition1x16((long)t[5]);
    GXNormal1x16((long)t[4]);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}

long Gxm_tri_draw_color(register TMD_OBJ *s, register GXM_VTX12 *v, long a, long b, long mode) {
  register unsigned short *t;
  register unsigned short w;
  register unsigned short h;
  register unsigned short no;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  long lit, prev;
  t = (unsigned short *)s->pPrim;
  if (t == 0 || v == 0) {
    return 0;
  }
  lit = prev = -1;
  for (i = 0; i < s->nPrim; i++, t += 6, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    if (mode & 0x1000) {
      s0 = ((v->u0 + 1) << 15) / (unsigned long)w;
      t0 = ((v->v0 + 1) << 15) / (unsigned long)h;
      s1 = ((v->u1 + 1) << 15) / (unsigned long)w;
      t1 = ((v->v1 + 1) << 15) / (unsigned long)h;
      s2 = ((v->u2 + 1) << 15) / (unsigned long)w;
      t2 = ((v->v2 + 1) << 15) / (unsigned long)h;
    } else {
      s0 = (v->u0 << 15) / (w - 1U);
      t0 = (v->v0 << 15) / (h - 1U);
      s1 = (v->u1 << 15) / (w - 1U);
      t1 = (v->v1 << 15) / (h - 1U);
      s2 = (v->u2 << 15) / (w - 1U);
      t2 = (v->v2 << 15) / (h - 1U);
    }
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    GXBegin(0x90, a, 3);
    GXPosition1x16((long)t[1]);
    GXNormal1x16((long)t[0]);
    GXColor1u32(*(ulong *)&Gxm_vtx_col[0]);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)t[3]);
    GXNormal1x16((long)t[2]);
    GXColor1u32(*(ulong *)&Gxm_vtx_col[1]);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)t[5]);
    GXNormal1x16((long)t[4]);
    GXColor1u32(*(ulong *)&Gxm_vtx_col[3]);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}

long Gxm_quad_draw_color(register TMD_OBJ *s, register GXM_VTX16 *v, long a, long b, long mode) {
  register unsigned short *t;
  register unsigned short w;
  register unsigned short h;
  register unsigned short no;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  register unsigned short s3;
  register unsigned short t3;
  long lit, prev;
  t = (unsigned short *)s->pPrim;
  if (t == 0) {
    return 0;
  }
  lit = prev = -1;
  for (i = 0; i < s->nPrim; i++, t += 8, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    if (mode & 0x1000) {
      s0 = ((v->u0 + 1) << 15) / (unsigned long)w;
      t0 = ((v->v0 + 1) << 15) / (unsigned long)h;
      s1 = ((v->u1 + 1) << 15) / (unsigned long)w;
      t1 = ((v->v1 + 1) << 15) / (unsigned long)h;
      s2 = ((v->u2 + 1) << 15) / (unsigned long)w;
      t2 = ((v->v2 + 1) << 15) / (unsigned long)h;
      s3 = ((v->u3 + 1) << 15) / (unsigned long)w;
      t3 = ((v->v3 + 1) << 15) / (unsigned long)h;
    } else {
      s0 = (v->u0 << 15) / (w - 1U);
      t0 = (v->v0 << 15) / (h - 1U);
      s1 = (v->u1 << 15) / (w - 1U);
      t1 = (v->v1 << 15) / (h - 1U);
      s2 = (v->u2 << 15) / (w - 1U);
      t2 = (v->v2 << 15) / (h - 1U);
      s3 = (v->u3 << 15) / (w - 1U);
      t3 = (v->v3 << 15) / (h - 1U);
    }
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    GXBegin(0x80, a, 4);
    GXPosition1x16((long)t[1]);
    GXNormal1x16((long)t[0]);
    GXColor1u32(*(ulong *)&Gxm_vtx_col[0]);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)t[3]);
    GXNormal1x16((long)t[2]);
    GXColor1u32(*(ulong *)&Gxm_vtx_col[2]);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)t[7]);
    GXNormal1x16((long)t[6]);
    GXColor1u32(*(ulong *)&Gxm_vtx_col[1]);
    GXTexCoord2u16(s3, t3);
    GXPosition1x16((long)t[5]);
    GXNormal1x16((long)t[4]);
    GXColor1u32(*(ulong *)&Gxm_vtx_col[3]);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}

long Gxm_tri_draw_bomb(register TMD_OBJ *s, register GXM_VTX12 *v, long a, long b, register MtxP mtx, long mode) {
  Vec p0;
  Vec p1;
  Vec p2;
  Vec nrm;
  register unsigned short *t;
  register short (*pos)[4];
  register short (*nor)[4];
  register unsigned short no;
  register unsigned short w;
  register unsigned short h;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  t = (unsigned short *)s->pPrim;
  pos = s->pVert;
  nor = s->pNormal;
  if (t == 0 || v == 0) {
    return 0;
  }
  for (i = 0; i < s->nPrim; i++, t += 6, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    s0 = (v->u0 << 15) / (w - 1U);
    t0 = (v->v0 << 15) / (h - 1U);
    s1 = (v->u1 << 15) / (w - 1U);
    t1 = (v->v1 << 15) / (h - 1U);
    s2 = (v->u2 << 15) / (w - 1U);
    t2 = (v->v2 << 15) / (h - 1U);
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    Vec_set(&nrm, Gxm_bomb_ofs * (nor[t[1]][0] >> 10),
            Gxm_bomb_ofs * (nor[t[1]][1] >> 10),
            Gxm_bomb_ofs * (nor[t[1]][2] >> 10));
    PSMTXMultVecSR(mtx, &nrm, &nrm);
    nrm.y *= 0.25f;
    Vec_set(&p0, pos[t[1]][0], pos[t[1]][1], pos[t[1]][2]);
    Vec_set(&p1, pos[t[3]][0], pos[t[3]][1], pos[t[3]][2]);
    Vec_set(&p2, pos[t[5]][0], pos[t[5]][1], pos[t[5]][2]);
    PSMTXMultVec(mtx, &p0, &p0);
    PSMTXMultVec(mtx, &p1, &p1);
    PSMTXMultVec(mtx, &p2, &p2);
    p0.x += nrm.x;
    p0.y += nrm.y;
    p0.z += nrm.z;
    p1.x += nrm.x;
    p1.y += nrm.y;
    p1.z += nrm.z;
    p2.x += nrm.x;
    p2.y += nrm.y;
    p2.z += nrm.z;
    p0.x = CLAMP_S16(p0.x);
    p0.y = CLAMP_S16(p0.y);
    p0.z = CLAMP_S16(p0.z);
    p1.x = CLAMP_S16(p1.x);
    p1.y = CLAMP_S16(p1.y);
    p1.z = CLAMP_S16(p1.z);
    p2.x = CLAMP_S16(p2.x);
    p2.y = CLAMP_S16(p2.y);
    p2.z = CLAMP_S16(p2.z);
    GXBegin(0x90, a, 3);
    GXPosition3s16(p0.x, p0.y, p0.z);
    GXTexCoord2u16(s0, t0);
    GXPosition3s16(p1.x, p1.y, p1.z);
    GXTexCoord2u16(s1, t1);
    GXPosition3s16(p2.x, p2.y, p2.z);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}

long Gxm_quad_draw_bomb(register TMD_OBJ *s, register GXM_VTX16 *v, long a, long b, register MtxP mtx, long mode) {
  Vec p0;
  Vec p1;
  Vec p2;
  Vec p3;
  Vec nrm;
  register unsigned short *t;
  register short (*pos)[4];
  register short (*nor)[4];
  register unsigned short w;
  register unsigned short h;
  register unsigned short no;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  register unsigned short s3;
  register unsigned short t3;
  t = (unsigned short *)s->pPrim;
  pos = s->pVert;
  nor = s->pNormal;
  if (t == 0) {
    return 0;
  }
  for (i = 0; i < s->nPrim; i++, t += 8, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    s0 = (v->u0 << 15) / (w - 1U);
    t0 = (v->v0 << 15) / (h - 1U);
    s1 = (v->u1 << 15) / (w - 1U);
    t1 = (v->v1 << 15) / (h - 1U);
    s2 = (v->u2 << 15) / (w - 1U);
    t2 = (v->v2 << 15) / (h - 1U);
    s3 = (v->u3 << 15) / (w - 1U);
    t3 = (v->v3 << 15) / (h - 1U);
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    Vec_set(&nrm, Gxm_bomb_ofs * (nor[t[1]][0] >> 10),
            Gxm_bomb_ofs * (nor[t[1]][1] >> 10),
            Gxm_bomb_ofs * (nor[t[1]][2] >> 10));
    PSMTXMultVecSR(mtx, &nrm, &nrm);
    nrm.y *= 0.25f;
    Vec_set(&p0, pos[t[1]][0], pos[t[1]][1], pos[t[1]][2]);
    Vec_set(&p1, pos[t[3]][0], pos[t[3]][1], pos[t[3]][2]);
    Vec_set(&p2, pos[t[5]][0], pos[t[5]][1], pos[t[5]][2]);
    Vec_set(&p3, pos[t[7]][0], pos[t[7]][1], pos[t[7]][2]);
    PSMTXMultVec(mtx, &p0, &p0);
    PSMTXMultVec(mtx, &p1, &p1);
    PSMTXMultVec(mtx, &p2, &p2);
    PSMTXMultVec(mtx, &p3, &p3);
    p0.x += nrm.x;
    p0.y += nrm.y;
    p0.z += nrm.z;
    p1.x += nrm.x;
    p1.y += nrm.y;
    p1.z += nrm.z;
    p2.x += nrm.x;
    p2.y += nrm.y;
    p2.z += nrm.z;
    p3.x += nrm.x;
    p3.y += nrm.y;
    p3.z += nrm.z;
    p0.x = CLAMP_S16(p0.x);
    p0.y = CLAMP_S16(p0.y);
    p0.z = CLAMP_S16(p0.z);
    p1.x = CLAMP_S16(p1.x);
    p1.y = CLAMP_S16(p1.y);
    p1.z = CLAMP_S16(p1.z);
    p2.x = CLAMP_S16(p2.x);
    p2.y = CLAMP_S16(p2.y);
    p2.z = CLAMP_S16(p2.z);
    p3.x = CLAMP_S16(p3.x);
    p3.y = CLAMP_S16(p3.y);
    p3.z = CLAMP_S16(p3.z);
    GXBegin(0x80, a, 4);
    GXPosition3s16(p0.x, p0.y, p0.z);
    GXTexCoord2u16(s0, t0);
    GXPosition3s16(p1.x, p1.y, p1.z);
    GXTexCoord2u16(s1, t1);
    GXPosition3s16(p3.x, p3.y, p3.z);
    GXTexCoord2u16(s3, t3);
    GXPosition3s16(p2.x, p2.y, p2.z);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}

long Gxm_tri_draw_ryu(register TMD_OBJ *s, register GXM_VTX12 *v, long a, long b, register MtxP mtx, long mode) {
  Vec p0;
  Vec p1;
  Vec p2;
  Vec n0;
  Vec n1;
  Vec n2;
  long z;
  register unsigned short *t;
  register short (*pos)[4];
  register short (*nor)[4];
  register unsigned short no;
  register unsigned short w;
  register unsigned short h;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  t = (unsigned short *)s->pPrim;
  pos = s->pVert;
  nor = s->pNormal;
  if (t == 0 || v == 0) {
    return 0;
  }
  for (i = 0; i < s->nPrim; i++, t += 6, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    s0 = (v->u0 << 15) / (w - 1U);
    t0 = (v->v0 << 15) / (h - 1U);
    s1 = (v->u1 << 15) / (w - 1U);
    t1 = (v->v1 << 15) / (h - 1U);
    s2 = (v->u2 << 15) / (w - 1U);
    t2 = (v->v2 << 15) / (h - 1U);
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    Vec_set(&p0, pos[t[1]][0], pos[t[1]][1], pos[t[1]][2]);
    Vec_set(&p1, pos[t[3]][0], pos[t[3]][1], pos[t[3]][2]);
    Vec_set(&p2, pos[t[5]][0], pos[t[5]][1], pos[t[5]][2]);
    PSMTXMultVec(mtx, &p0, &p0);
    PSMTXMultVec(mtx, &p1, &p1);
    PSMTXMultVec(mtx, &p2, &p2);
    gte_ldv3(pos[t[1]], pos[t[3]], pos[t[5]]);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&z);
    if (z >= 0) {
      if (p0.y + Gxm_ryu_gt3_y > G.pEm->Ground) {
        p0.y = G.pEm->Ground;
      } else {
        p0.y += Gxm_ryu_gt3_y;
      }
    }
    p0.x = CLAMP_S16(p0.x);
    p0.y = CLAMP_S16(p0.y);
    p0.z = CLAMP_S16(p0.z);
    p1.x = CLAMP_S16(p1.x);
    p1.y = CLAMP_S16(p1.y);
    p1.z = CLAMP_S16(p1.z);
    p2.x = CLAMP_S16(p2.x);
    p2.y = CLAMP_S16(p2.y);
    p2.z = CLAMP_S16(p2.z);
    Vec_set(&n0, nor[t[1]][0], nor[t[1]][1], nor[t[1]][2]);
    Vec_set(&n1, nor[t[3]][0], nor[t[3]][1], nor[t[3]][2]);
    Vec_set(&n2, nor[t[5]][0], nor[t[5]][1], nor[t[5]][2]);
    PSMTXMultVecSR(mtx, &n0, &n0);
    PSMTXMultVecSR(mtx, &n1, &n1);
    PSMTXMultVecSR(mtx, &n2, &n2);
    GXBegin(0x90, a, 3);
    GXPosition3s16(p0.x, p0.y, p0.z);
    GXNormal3s16(n0.x, n0.y, n0.z);
    GXTexCoord2u16(s0, t0);
    GXPosition3s16(p1.x, p1.y, p1.z);
    GXNormal3s16(n1.x, n1.y, n1.z);
    GXTexCoord2u16(s1, t1);
    GXPosition3s16(p2.x, p2.y, p2.z);
    GXNormal3s16(n2.x, n2.y, n2.z);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}

long Gxm_quad_draw_ryu(register TMD_OBJ *s, register GXM_VTX16 *v, long a, long b, register MtxP mtx, long mode) {
  Vec p0;
  Vec p1;
  Vec p2;
  Vec p3;
  Vec n0;
  Vec n1;
  Vec n2;
  Vec n3;
  long z;
  register unsigned short *t;
  register short (*pos)[4];
  register short (*nor)[4];
  register unsigned short w;
  register unsigned short h;
  register unsigned short no;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  register unsigned short s3;
  register unsigned short t3;
  t = (unsigned short *)s->pPrim;
  pos = s->pVert;
  nor = s->pNormal;
  if (t == 0) {
    return 0;
  }
  for (i = 0; i < s->nPrim; i++, t += 8, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    s0 = (v->u0 << 15) / (w - 1U);
    t0 = (v->v0 << 15) / (h - 1U);
    s1 = (v->u1 << 15) / (w - 1U);
    t1 = (v->v1 << 15) / (h - 1U);
    s2 = (v->u2 << 15) / (w - 1U);
    t2 = (v->v2 << 15) / (h - 1U);
    s3 = (v->u3 << 15) / (w - 1U);
    t3 = (v->v3 << 15) / (h - 1U);
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    Vec_set(&p0, pos[t[1]][0], pos[t[1]][1], pos[t[1]][2]);
    Vec_set(&p1, pos[t[3]][0], pos[t[3]][1], pos[t[3]][2]);
    Vec_set(&p2, pos[t[5]][0], pos[t[5]][1], pos[t[5]][2]);
    Vec_set(&p3, pos[t[7]][0], pos[t[7]][1], pos[t[7]][2]);
    PSMTXMultVec(mtx, &p0, &p0);
    PSMTXMultVec(mtx, &p1, &p1);
    PSMTXMultVec(mtx, &p2, &p2);
    PSMTXMultVec(mtx, &p3, &p3);
    gte_ldv3(pos[t[1]], pos[t[3]], pos[t[5]]);
    gte_rtpt();
    gte_nclip();
    gte_stopz(&z);
    if (z >= 0) {
      if (p0.y + Gxm_ryu_gt4_y > G.pEm->Ground) {
        p0.y = G.pEm->Ground;
      } else {
        p0.y += Gxm_ryu_gt4_y;
      }
    }
    p0.x = CLAMP_S16(p0.x);
    p0.y = CLAMP_S16(p0.y);
    p0.z = CLAMP_S16(p0.z);
    p1.x = CLAMP_S16(p1.x);
    p1.y = CLAMP_S16(p1.y);
    p1.z = CLAMP_S16(p1.z);
    p2.x = CLAMP_S16(p2.x);
    p2.y = CLAMP_S16(p2.y);
    p2.z = CLAMP_S16(p2.z);
    p3.x = CLAMP_S16(p3.x);
    p3.y = CLAMP_S16(p3.y);
    p3.z = CLAMP_S16(p3.z);
    Vec_set(&n0, nor[t[1]][0], nor[t[1]][1], nor[t[1]][2]);
    Vec_set(&n1, nor[t[3]][0], nor[t[3]][1], nor[t[3]][2]);
    Vec_set(&n2, nor[t[5]][0], nor[t[5]][1], nor[t[5]][2]);
    Vec_set(&n3, nor[t[7]][0], nor[t[7]][1], nor[t[7]][2]);
    PSMTXMultVecSR(mtx, &n0, &n0);
    PSMTXMultVecSR(mtx, &n1, &n1);
    PSMTXMultVecSR(mtx, &n2, &n2);
    PSMTXMultVecSR(mtx, &n3, &n3);
    GXBegin(0x80, a, 4);
    GXPosition3s16(p0.x, p0.y, p0.z);
    GXNormal3s16(n0.x, n0.y, n0.z);
    GXTexCoord2u16(s0, t0);
    GXPosition3s16(p1.x, p1.y, p1.z);
    GXNormal3s16(n1.x, n1.y, n1.z);
    GXTexCoord2u16(s1, t1);
    GXPosition3s16(p3.x, p3.y, p3.z);
    GXNormal3s16(n3.x, n3.y, n3.z);
    GXTexCoord2u16(s3, t3);
    GXPosition3s16(p2.x, p2.y, p2.z);
    GXNormal3s16(n2.x, n2.y, n2.z);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}

long Gxm_tri_draw_hide(register TMD_OBJ *s, register GXM_VTX12 *v, long a, long b) {
  register unsigned short *t;
  register unsigned short no;
  register unsigned short w;
  register unsigned short h;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  t = (unsigned short *)s->pPrim;
  if (t == 0 || v == 0) {
    return 0;
  }
  for (i = 0; i < s->nPrim; i++, t += 6, v++) {
    if (v->Hide == 0) {
      no = v->tpage & 0x1F;
      w = Gxt_page_tbl[no]->w;
      h = Gxt_page_tbl[no]->h;
      s0 = (v->u0 << 15) / (w - 1U);
      t0 = (v->v0 << 15) / (h - 1U);
      s1 = (v->u1 << 15) / (w - 1U);
      t1 = (v->v1 << 15) / (h - 1U);
      s2 = (v->u2 << 15) / (w - 1U);
      t2 = (v->v2 << 15) / (h - 1U);
      GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                      0.0f, 0, 0, 0);
      Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
      GXBegin(0x90, a, 3);
      GXPosition1x16((long)t[1]);
      GXNormal1x16((long)t[0]);
      GXTexCoord2u16(s0, t0);
      GXPosition1x16((long)t[3]);
      GXNormal1x16((long)t[2]);
      GXTexCoord2u16(s1, t1);
      GXPosition1x16((long)t[5]);
      GXNormal1x16((long)t[4]);
      GXTexCoord2u16(s2, t2);
    }
  }
  return 1;
}

long Gxm_quad_draw_hide(register TMD_OBJ *s, register GXM_VTX16 *v, long a, long b) {
  register unsigned short *t;
  register unsigned short w;
  register unsigned short h;
  register unsigned short no;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  register unsigned short s3;
  register unsigned short t3;
  t = (unsigned short *)s->pPrim;
  if (t == 0) {
    return 0;
  }
  for (i = 0; i < s->nPrim; i++, t += 8, v++) {
    if (v->Hide == 0) {
      no = v->tpage & 0x1F;
      w = Gxt_page_tbl[no]->w;
      h = Gxt_page_tbl[no]->h;
      s0 = (v->u0 << 15) / (w - 1U);
      t0 = (v->v0 << 15) / (h - 1U);
      s1 = (v->u1 << 15) / (w - 1U);
      t1 = (v->v1 << 15) / (h - 1U);
      s2 = (v->u2 << 15) / (w - 1U);
      t2 = (v->v2 << 15) / (h - 1U);
      s3 = (v->u3 << 15) / (w - 1U);
      t3 = (v->v3 << 15) / (h - 1U);
      GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                      0.0f, 0, 0, 0);
      Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
      GXBegin(0x80, a, 4);
      GXPosition1x16((long)t[1]);
      GXNormal1x16((long)t[0]);
      GXTexCoord2u16(s0, t0);
      GXPosition1x16((long)t[3]);
      GXNormal1x16((long)t[2]);
      GXTexCoord2u16(s1, t1);
      GXPosition1x16((long)t[7]);
      GXNormal1x16((long)t[6]);
      GXTexCoord2u16(s3, t3);
      GXPosition1x16((long)t[5]);
      GXNormal1x16((long)t[4]);
      GXTexCoord2u16(s2, t2);
    }
  }
  return 1;
}

#ifndef DOL
long Gxm_tri_draw_zscale(register TMD_OBJ *s, register GXM_VTX12 *v, long a, long b) {
  register unsigned short *t;
  register ulong y;
  register short *p0;
  register short *p1;
  register short *p2;
  register unsigned short no;
  register unsigned short w;
  register unsigned short h;
  register unsigned long i;
  register char *pos;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  t = (unsigned short *)s->pPrim;
  pos = s->pVert;
  if (t == 0 || v == 0) {
    return 0;
  }
  for (i = 0; i < s->nPrim; i++, t += 6, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    s0 = (v->u0 << 15) / (w - 1U);
    t0 = (v->v0 << 15) / (h - 1U);
    s1 = (v->u1 << 15) / (w - 1U);
    t1 = (v->v1 << 15) / (h - 1U);
    s2 = (v->u2 << 15) / (w - 1U);
    t2 = (v->v2 << 15) / (h - 1U);
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    p0 = (short *)(pos + (t[1] << 3));
    p1 = (short *)(pos + (t[3] << 3));
    p2 = (short *)(pos + (t[5] << 3));
    y = p0[2];
    y *= *(short *)&G.Sce_work[0];
    y >>= 8;
    p0[2] = (short)y;
    y = p1[2];
    y *= *(short *)&G.Sce_work[0];
    y >>= 8;
    p1[2] = (short)y;
    y = p2[2];
    y *= *(short *)&G.Sce_work[0];
    y >>= 8;
    p2[2] = (short)y;
    DCStoreRange(p0, 8);
    DCStoreRange(p1, 8);
    DCStoreRange(p2, 8);
    GXBegin(0x90, a, 3);
    GXPosition1x16((long)t[1]);
    GXNormal1x16((long)t[0]);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)t[3]);
    GXNormal1x16((long)t[2]);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)t[5]);
    GXNormal1x16((long)t[4]);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}
#endif

#ifndef DOL
long Gxm_quad_draw_zscale(register TMD_OBJ *s, register GXM_VTX16 *v, long a, long b) {
  register unsigned short *t;
  register ulong y;
  register short *p0;
  register short *p1;
  register short *p2;
  register short *p3;
  register unsigned short w;
  register unsigned short h;
  register unsigned short no;
  register char *pos;
  register unsigned long i;
  register unsigned short s0;
  register unsigned short t0;
  register unsigned short s1;
  register unsigned short t1;
  register unsigned short s2;
  register unsigned short t2;
  register unsigned short s3;
  register unsigned short t3;
  t = (unsigned short *)s->pPrim;
  pos = s->pVert;
  if (t == 0) {
    return 0;
  }
  for (i = 0; i < s->nPrim; i++, t += 8, v++) {
    no = v->tpage & 0x1F;
    w = Gxt_page_tbl[no]->w;
    h = Gxt_page_tbl[no]->h;
    s0 = (v->u0 << 15) / (w - 1U);
    t0 = (v->v0 << 15) / (h - 1U);
    s1 = (v->u1 << 15) / (w - 1U);
    t1 = (v->v1 << 15) / (h - 1U);
    s2 = (v->u2 << 15) / (w - 1U);
    t2 = (v->v2 << 15) / (h - 1U);
    s3 = (v->u3 << 15) / (w - 1U);
    t3 = (v->v3 << 15) / (h - 1U);
    GXInitTexObjLOD(Gxt_page_tbl[no]->obj, 0, 0, 0.0f, 0.0f,
                    0.0f, 0, 0, 0);
    Gxt_tex_set(Gxt_page_tbl[no], v->clut, b);
    p0 = (short *)(pos + (t[1] << 3));
    p1 = (short *)(pos + (t[3] << 3));
    p2 = (short *)(pos + (t[5] << 3));
    p3 = (short *)(pos + (t[7] << 3));
    y = p0[2];
    y *= *(short *)&G.Sce_work[0];
    y >>= 8;
    p0[2] = (short)y;
    y = p1[2];
    y *= *(short *)&G.Sce_work[0];
    y >>= 8;
    p1[2] = (short)y;
    y = p2[2];
    y *= *(short *)&G.Sce_work[0];
    y >>= 8;
    p2[2] = (short)y;
    y = p3[2];
    y *= *(short *)&G.Sce_work[0];
    y >>= 8;
    p3[2] = (short)y;
    DCStoreRange(p0, 8);
    DCStoreRange(p1, 8);
    DCStoreRange(p2, 8);
    DCStoreRange(p3, 8);
    GXBegin(0x80, a, 4);
    GXPosition1x16((long)t[1]);
    GXNormal1x16((long)t[0]);
    GXTexCoord2u16(s0, t0);
    GXPosition1x16((long)t[3]);
    GXNormal1x16((long)t[2]);
    GXTexCoord2u16(s1, t1);
    GXPosition1x16((long)t[7]);
    GXNormal1x16((long)t[6]);
    GXTexCoord2u16(s3, t3);
    GXPosition1x16((long)t[5]);
    GXNormal1x16((long)t[4]);
    GXTexCoord2u16(s2, t2);
  }
  return 1;
}
#endif

#ifndef DOL
long Gxm_texture_move(GXM_PAIR *x, register unsigned short a, register ulong uv, register short b) {
  register GXM_PAIR *p = x;
  register TMD_OBJ *s;
  register long size;
  register unsigned long i;
  register GXM_VTX12 *v0;
  register GXM_VTX16 *v1;
  s = p->pS0;
  if ((unsigned long)s->nPrim != 0 && p->pV0 != 0) {
    v0 = p->pV0;
    size = 0;
    for (i = 0; i < s->nPrim; i++) {
      v0->tpage &= 0xFFE0;
      v0->tpage |= a & 0x1F;
      v0->u0 += (short)(uv & 0xFFFF);
      v0->v0 += (short)(uv >> 16);
      v0->u1 += (short)(uv & 0xFFFF);
      v0->v1 += (short)(uv >> 16);
      v0->u2 += (short)(uv & 0xFFFF);
      v0->v2 += (short)(uv >> 16);
      v0->clut &= ~0x7FC0;
      v0->clut |= b << 6;
      v0++;
      size += sizeof(GXM_VTX12);
    }
    DCStoreRange(p->pV0, size);
  }
  s = p->pS1;
  if ((unsigned long)s->nPrim != 0 && p->pV1 != 0) {
    v1 = p->pV1;
    size = 0;
    for (i = 0; i < s->nPrim; i++) {
      v1->tpage &= 0xFFE0;
      v1->tpage |= a & 0x1F;
      v1->u0 += (short)(uv & 0xFFFF);
      v1->v0 += (short)(uv >> 16);
      v1->u1 += (short)(uv & 0xFFFF);
      v1->v1 += (short)(uv >> 16);
      v1->u2 += (short)(uv & 0xFFFF);
      v1->v2 += (short)(uv >> 16);
      v1->u3 += (short)(uv & 0xFFFF);
      v1->v3 += (short)(uv >> 16);
      v1->clut &= ~0x7FC0;
      v1->clut |= b << 6;
      v1++;
      size += sizeof(GXM_VTX16);
    }
    DCStoreRange(p->pV1, size);
  }
}
#endif

#ifndef DOL
long Gxm_texture_move_tri(GXM_PAIR *x, unsigned short a, ulong uv, short b, unsigned char *list) {
  register GXM_PAIR *p = x;
  register TMD_OBJ *s;
  register GXM_VTX12 *base;
  register long n;
  register GXM_VTX12 *v;
  s = p->pS0;
  if ((unsigned long)s->nPrim != 0 && p->pV0 != 0) {
    base = p->pV0;
    n = *list;
    if (n != 0) {
      list++;
      while (n--) {
        v = &base[*list];
        list++;
        v->tpage &= 0xFFE0;
        v->tpage |= a & 0x1F;
        v->u0 += (short)(uv & 0xFFFF);
        v->v0 += (short)(uv >> 16);
        v->u1 += (short)(uv & 0xFFFF);
        v->v1 += (short)(uv >> 16);
        v->u2 += (short)(uv & 0xFFFF);
        v->v2 += (short)(uv >> 16);
        v->clut &= ~0x7FC0;
        v->clut |= b << 6;
        DCStoreRange(v, sizeof(GXM_VTX12));
      }
    }
  }
}
#endif

#ifndef DOL
long Gxm_texture_move_quad(GXM_PAIR *x, unsigned short a, ulong uv, short b, unsigned char *list) {
  register GXM_PAIR *p = x;
  register TMD_OBJ *s;
  register GXM_VTX16 *base;
  register long n;
  register GXM_VTX16 *v;
  s = p->pS1;
  if ((unsigned long)s->nPrim != 0 && p->pV1 != 0) {
    base = p->pV1;
    n = *list;
    if (n != 0) {
      list++;
      while (n--) {
        v = &base[*list];
        list++;
        v->tpage &= 0xFFE0;
        v->tpage |= a & 0x1F;
        v->u0 += (short)(uv & 0xFFFF);
        v->v0 += (short)(uv >> 16);
        v->u1 += (short)(uv & 0xFFFF);
        v->v1 += (short)(uv >> 16);
        v->u2 += (short)(uv & 0xFFFF);
        v->v2 += (short)(uv >> 16);
        v->u3 += (short)(uv & 0xFFFF);
        v->v3 += (short)(uv >> 16);
        v->clut &= ~0x7FC0;
        v->clut |= b << 6;
        DCStoreRange(v, sizeof(GXM_VTX16));
      }
    }
  }
}
#endif

#ifndef DOL
long Gxm_clut_set(GXM_SET *x, register long a) {
  register GXM_SET *p = x;
  register TMD_OBJ *s;
  register long size;
  register unsigned long i;
  register GXM_VTX12 *v0;
  register GXM_VTX16 *v1;
  register long old;
  if (p == 0) {
    return 0;
  }
  s = p->pS0;
  if ((unsigned long)s->nPrim != 0 && p->pV0 != 0) {
    v0 = p->pV0;
    size = 0;
    for (i = 0; i < s->nPrim; i++) {
      old = v0->clut;
      v0->clut = a;
      v0++;
      size += sizeof(GXM_VTX12);
    }
    DCStoreRange(p->pV0, size);
  }
  s = p->pS1;
  if ((unsigned long)s->nPrim != 0 && p->pV1 != 0) {
    v1 = p->pV1;
    size = 0;
    for (i = 0; i < s->nPrim; i++) {
      old = v1->clut;
      v1->clut = a;
      v1++;
      size += sizeof(GXM_VTX16);
    }
    DCStoreRange(p->pV1, size);
  }
  return old;
}
#endif

void Gxm_light_set(long *pPos, long Mask) {
  long i;
  LIGHT_CUT_DATA *pL;
  GXColor *pAmb;
  long Pos[3];
  Vec V;
  GXColor Col;
  long L;
  void *pDir;
  pL = &G.pRoom->pLight[G.Cut_no];
  if (pL) {
    for (i = 0; i < 3; i++) {
      pAmb = (GXColor *)Light_col_get(i);
      if (pL->Mode[i] == 0) {
        Pos[0] = (pPos[0] - pL->Pos[i][0]) >> 4;
        Pos[1] = (pPos[1] - pL->Pos[i][1]) >> 4;
        Pos[2] = (pPos[2] - pL->Pos[i][2]) >> 4;
        L = (pL->L[i] >> 4) - SquareRoot0(Pos[0] * Pos[0] + Pos[2] * Pos[2]);
        if (L < 0) L = 0;
        if (pL->L[i]) {
          Col.r = pL->Col[i][0] * L / (pL->L[i] >> 4);
          Col.g = pL->Col[i][1] * L / (pL->L[i] >> 4);
          Col.b = pL->Col[i][2] * L / (pL->L[i] >> 4);
        } else {
          *(ulong *)&Col = 0;
        }
      } else {
        Pos[0] = pL->Pos[i][0];
        Pos[1] = pL->Pos[i][1];
        Pos[2] = pL->Pos[i][2];
        Col.r = pL->Col[i][0];
        Col.g = pL->Col[i][1];
        Col.b = pL->Col[i][2];
      }
      Vec_set(&V, pL->Mag * (Pos[0] * -1), pL->Mag * (Pos[1] * -1), pL->Mag * (Pos[2] * -1));
      if ((Mask & (1 << (i + 4))) == 0) {
        if (pL->Mode[i] == 0) {
          pAmb->r = Col.r;
          pAmb->g = Col.g;
          pAmb->b = Col.b;
        } else {
          pAmb->r = Col.r;
          pAmb->g = Col.g;
          pAmb->b = Col.b;
        }
      }
      if ((Mask & (1 << i)) == 0) {
        Vec_normalize(&V, &V, 0x79);
        V.x *= 65536.0f;
        V.y *= 65536.0f;
        V.z *= 65536.0f;
        pDir = Light_vec_get(i);
        Vec_copy(pDir, &V);
      }
    }
  }
}

#ifndef DOL
long Gxm_obj_z_get(register char *p, void *m, register long far) {
  MATRIX mat;
  long z0;
  long z1;
  long z2;
  long z3;
  register long z;
  register unsigned short *q;
  register unsigned short *t;
  register char *v;
  register unsigned long i;
  p = p;
  p = p;
  p = p;
  t = *(unsigned short **)(p + 0x10);
  q = *(unsigned short **)(p + 0x2c);
  CompMatrix(&GsWSMATRIX, m, &mat);
  SetRotMatrix(&mat);
  SetTransMatrix(&mat);
  SetGeomOffset(0xa0, 0x78);
  if (far) {
    z = 0;
  } else {
    z = 0x7FFFFFFF;
  }
  if (t) {
    v = *(char **)(p + 0x0);
    for (i = 0; i < *(unsigned long *)(p + 0x14); i++, t += 6) {
      gte_ldv3(v + (t[1] << 3), v + (t[3] << 3), v + (t[5] << 3));
      gte_rtpt();
      gte_stsz3(&z0, &z1, &z2);
      if (far) {
        if (z < z0) z = z0;
        if (z < z1) z = z1;
        if (z < z2) z = z2;
      } else {
        if (z > z0) z = z0;
        if (z > z1) z = z1;
        if (z > z2) z = z2;
      }
    }
  }
  if (q) {
    v = *(char **)(p + 0x1c);
    for (i = 0; i < *(unsigned long *)(p + 0x30); i++, q += 8) {
      gte_ldv3(v + (q[1] << 3), v + (q[3] << 3), v + (q[5] << 3));
      gte_rtpt();
      gte_ldv0((SVECTOR *)(v + (q[7] << 3)));
      gte_rtps();
      gte_stsz4(&z0, &z1, &z2, &z3);
      if (far) {
        if (z < z0) z = z0;
        if (z < z1) z = z1;
        if (z < z2) z = z2;
        if (z < z3) z = z3;
      } else {
        if (z > z0) z = z0;
        if (z > z1) z = z1;
        if (z > z2) z = z2;
        if (z > z3) z = z3;
      }
    }
  }
  return z;
}
#endif

#ifndef DOL
long Gxm_char_draw_req(register ENEMY_WORK *p, register long a, register long b, register long c) {
  long w;
  long z2;
  long z;
  register PARTS_W *e;
  register long i;
  register long n;
  p = p;
  p = p;
  if (p->Id < 0x10 || p->Id >= 0x40) {
    Pos_to_screen(&p->Pos_x, &w, &z);
    e = p->pSin_parts_ptr;
    Pos_to_screen(e->Workm.t, &w, &z2);
    if (z > z2) {
      z = z2;
    }
    e = p->pSin_parts_ptr + 8;
    Pos_to_screen(e->Workm.t, &w, &z2);
    if (z > z2) {
      z = z2;
    }
    if (p->Id >= 0x40 && (G.Status_flg & STAT_SCENARIO_B) &&
        (G.Status_flg & STAT_EVENT) && G.Stage_no == 2 && G.Room_no == 0 &&
        G.Cut_no == 3) {
      z += 0x200;
    } else {
      z -= 0x100;
    }
    if (z < 0) {
      z = 0;
    }
    Tera_model_set(z, a, b, c);
  } else {
    switch (p->Id) {
    default:
      Pos_to_screen(&p->Pos_x, &w, &z);
      e = p->pSin_parts_ptr;
      n = 1;
      for (i = 0; i < p->Parts_num; i++) {
        if (e->Be_flg & PARTS_ON) {
          Pos_to_screen(e->Workm.t, &w, &z2);
          z += z2;
          n++;
        }
        e++;
      }
      z /= n;
      z -= 0x100;
      if (z < 0) {
        z = 0;
      }
      Tera_model_set(z, a, b, c);
      break;
    case 0x23:
    case 0x37:
      z = 0x7FFFFFFF;
      e = p->pSin_parts_ptr;
      n = 0;
      for (i = 0; i < p->Parts_num; i++) {
        if (e->Be_flg & PARTS_ON) {
          Pos_to_screen(e->Workm.t, &w, &z2);
          if (z > z2) {
            z = z2;
          }
          n++;
        }
        e++;
      }
      Tera_model_set(z, a, b, c);
      break;
    }
  }
}
#endif

#ifndef DOL
long Gxm_om_draw_req(register OBJ_MODEL_WORK *p, register long a, register long b, long c) {
  long v;
  long w;
  p = p;
  switch (c) {
  case -1:
    Tera_om_set(1, a, b);
    break;
  case 1:
    Tera_om_set(0x7FFFFFFF, a, b);
    break;
  default:
    switch (p->Free0) {
    case 3:
      v = Gxm_obj_z_get((char *)p->pTmd, &p->Workm, 0);
      Tera_om_set(v, a, b);
      break;
    case 1:
      Tera_om_set(1, a, b);
      break;
    default:
      Pos_to_screen(p->Workm.t, &w, &v);
      Tera_om_set(v, a, b);
      break;
    }
    break;
  }
}
#endif

long Gxm_char_draw_call(GXM_DRAW *d) {
  register GXM_DRAW *p = d;
  register SHI_CAMERA *e;
  GXColor col = {0xFF, 0xFF, 0xFF, 0xFF};
  e = D_put_cam3d_get(p->Cam_no);
  Camera_persp_set(e);
  Gxt_model_gx_set(0, *Light_amb_get(), col);
  GXSetZMode(1, 1, 1);
  Gxm_char_draw(0, 0, e->mV, p->Mirror, p->No);
  GXSetZMode(1, 3, 1);
}

long Gxm_om_draw_call(GXM_DRAW *d) {
  register GXM_DRAW *p = d;
  register SHI_CAMERA *e;
  GXColor col = {0xFF, 0xFF, 0xFF, 0xFF};
  e = D_put_cam3d_get(p->Cam_no);
  Camera_persp_set(e);
  Gxt_model_gx_set(0, *Light_amb_get(), col);
  GXSetZMode(1, 1, 1);
  Gxm_om_draw(0, 0, e->mV, p->No);
  GXSetZMode(1, 3, 1);
}
