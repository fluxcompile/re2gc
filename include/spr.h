#ifndef SPR_H
#define SPR_H

#include "prim.h"

void func_B4814(long No);
void Spr_tex_free(long No);
void Spr_page_free(long No);
long Spr_bg_load(void *p);
void Spr_bg_tex_free(void);
void Spr_bg_req(void);
void Spr_bg_scrl_req();
long Spr_tim_load(void *p, long n, long Mode);
long Spr_page_load(void *p, long n, long Mode);
long Psp_page_load(void *tim_ptr, long n, long a, uchar r, uchar g, uchar b);
long Spr_sprt_alpha_put(SPRT *pS, long Tp, long Abr, long Clut);
long Spr_sprt_alpha_put2(SPRT *pS, long Tp, long Abr, long Clut);
long Spr_sprt_opaque_put(SPRT *pS, long Tp, long Abr, long Clut);
long Spr_rect_put(long x, long y, long w, long h, long u, long v, long Clt, long Tp, long Abr, long Clut);
long Spr_ft4_put(POLY_FT4 *p, long Tp, long z, long Clut);
long Psp_sprt_put();
long Psp_sprt_z_put();
long Spr_esp_put(POLY_FT4 *pP, long n, float z, ushort Clut);
long Spr_esp_put2(POLY_FT4 *pP, long n, float z, ushort Clut);
long Spr_esp_3d_put(POLY_FT4 *pP, long n, float z, ushort Clut);
long Spr_gt4_put(POLY_GT4 *p, long Tp, long Clut);
long Spr_die_ft4_put(POLY_FT4 *p, long Tp, float z);
long Spr_f4_put();
long Spr_tile_put(TILE *p, long z, long Type);
long Spr_fade_put(TILE *p, long Abr, long Mode);
void func_B63AC(void);
void func_B63B0(long a);
void func_B63B4(void);
void *Spr_tmp_buf(ulong Size, long Flg);
void Spr_shake_ofs_set(long X, long Y);
void func_B6510(void);

#endif
