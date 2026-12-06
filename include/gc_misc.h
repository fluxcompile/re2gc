#ifndef GC_MISC_H
#define GC_MISC_H

#include "re2.h"
#include "gx_types.h"

struct GC_MISC_CARD;
struct GC_MISC_TASK;
struct SHIBA_TASK;
struct TMD_OBJ;

struct GC_MISC_TASK;
struct SHIBA_TASK;
struct TMD_OBJ;

/* emd_test.c */
long Emd_spline_get();

/* gc_misc.c */
struct GC_MISC_TASK *Camera_ortho_task_set(void);
struct GC_MISC_TASK *Camera_persp_task_set(long arg);
void Camera_pos_set(long a, long *pV0, long *pV1);
void Camera_fov_set(long a, ushort b);
void Tim_test_task_set(void);
void *Em_name_get(ulong i);
ulong Dbg_menu_get(void);
uchar *Light_col_get(long i);
void Light_amb_set(uchar r, uchar g, uchar b, uchar a);
GXColor *Light_amb_get(void);
float *Light_vec_get(long i);
void Light_mtx_save(ulong No);
void Light_mtx_set(ulong No, MATRIX *a, MATRIX *b);
void Light_data_set(ulong No, long Flg);
void Light_data_set_raw(ulong No, long Flg);
long Test_em_trans(ENEMY_WORK *pArg);
void Test_em_add(ENEMY_WORK *pEm);
void Test_em_del(ENEMY_WORK *pEm);
void Loading_mess_disp();
ulong Tmd_swap(ulong pTmd);
ulong Tmd_copy(ulong pTmd, ulong Mem_top);
long Floor_draw_task(long *p, ulong flag);
long Dbg_menu_init_task(long *p, ulong flag);
long Dbg_menu_task(long *p, ulong flag);
long Model_draw_task(long *p, ulong flag);
long Model_draw_late_task(long *p, ulong flag);
long Mirror_draw_task(long *p, ulong flag);
long Bg_draw_task(long *p, ulong flag);
long Efb_draw_task(long *p, ulong flag);
long Test_em_set(ENEMY_WORK *pArg, uchar Id);
long Card_test_task(struct GC_MISC_CARD *p, ulong flag);
uchar *Tmd_prim_copy(struct TMD_OBJ *pTmd, uchar *pDst, long Wide);

/* shiba01.c */
void Efb_copy_move();
struct SHIBA_TASK *Shiba_pl_task_set(long a, struct SHIBA_TASK *pLink, long Start);
struct SHIBA_TASK *Shiba_em_task_set(long a, struct SHIBA_TASK *pLink, long Start);
long Efb_copy_task(struct SHIBA_TASK *pT, ulong Flg);

#endif
