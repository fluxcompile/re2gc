#ifndef GX_MODEL_H
#define GX_MODEL_H

#include "re2.h"

struct GXM_DRAW;
struct GXM_PAIR;
struct GXM_SET;

extern short Bomb_tbl[2][30];

/* gx_model.c */
long Gxm_sel_draw();
long Gxm_file_draw(long a, long b, float c[3][4]);
long Gxm_obj_draw(void *o, long a, long b, long c);
long Gxm_texture_move(struct GXM_PAIR *x, unsigned short a, ulong uv, short b);
long Gxm_texture_move_tri(struct GXM_PAIR *x, unsigned short a, ulong uv, short b, unsigned char *list);
long Gxm_texture_move_quad(struct GXM_PAIR *x, unsigned short a, ulong uv, short b, unsigned char *list);
long Gxm_clut_set(struct GXM_SET *x, long a);
void Gxm_light_set(long *pPos, long Mask);
long Gxm_char_draw_req(ENEMY_WORK *p, long a, long b, long c);
long Gxm_om_draw_req(OBJ_MODEL_WORK *p, long a, long b, long c);
long Gxm_char_draw_call(struct GXM_DRAW *d);
long Gxm_om_draw_call(struct GXM_DRAW *d);

/* md_sub.c */
void MulLMatrix(MATRIX *lwm, MATRIX *klwm, MATRIX *nlm);
void Bomb_Parts_Sort();
PARTS_W *Mirror_parts_set(ENEMY_WORK *pEm, PARTS_W *pP);
ulong Mirror_weapon_set(ENEMY_WORK *pEm, ulong Mem);
void Mirror_weapon_cp(ENEMY_WORK *pEm);
void Parts_work_copy(ENEMY_WORK *pEm);
uchar Mirror_in_view(RCUT *pCut, uchar Mirror_flg, long *pPos);
void Mirror_trans(ENEMY_WORK *pEm);
void Mirror_matrix_set(void);
void Late_set();
void Om_cell_hide(OBJ_MODEL_WORK *pOm, ulong Flg);

#endif
