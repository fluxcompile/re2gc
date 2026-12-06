#ifndef SHI_HAN_H
#define SHI_HAN_H

#include "camera.h"
#include "re2.h"
#include "sys_dvd.h"

typedef struct Vec2 {
  float x;
  float y;
} Vec2;

/* Curve through evenly spaced points; c receives the slopes. */
typedef struct SHI_SPLINE {
  Vec2 *pts;
  float h;
  ulong n;
  Vec2 *c;
} SHI_SPLINE;

struct SHI_WORK;

extern SHI_CAMERA *pCam_now;

void Mtx_print();
void Mtx_copy(void *a, void *b);
void Matrix_copy(MATRIX *src, MATRIX *dst);
void Mtx_trans_clr(Mtx m);
void Mtx_trans_vec_set(Vec *v, Mtx m);
void Mtx_trans_copy(Mtx src, Mtx dst);
long Vec_normalize(Vec *dst, Vec *v, uchar axis);
void *Dbg_work_get(char type, ulong idx);
long Shi_menu_ud_sel(long *p, long step, long max);
long Shi_menu_lr_clamp(long *p, long step, long max);
long Shi_menu_lr_sel(long *p, long step, long max);
long Shi_menu_ud_sel_dpad(long *p, long step, long max);
long Shi_menu_lr_sel_dpad(long *p, long step, long max);
long Shi_menu_trg_flg_on(ulong *p, ulong mask, ulong bits);
long Shi_menu_trg_flg_off(ulong *p, ulong mask, ulong bits);
long Shi_menu_print(struct SHI_WORK *p);
void Video_bright_set(long level);
void Video_bright_reset(void);
GXRenderModeObj *Video_rmode_get(long which);
long Shi_frame_wait(long wait);
long Dir_select(char *out, char *ext, long flags);
void func_153248(void);
void func_15324C(void);
long Usb_load();
long Usb_save();
void Dir_exit(void);
void Camera_init(SHI_CAMERA *cam, ushort a);
void Camera_rot_move(SHI_CAMERA *cam);
void Camera_pos_move(SHI_CAMERA *cam);
void Camera_persp_view_set();
void Camera_persp_set(SHI_CAMERA *cam);
void Camera_ortho_view_set();
void Camera_ortho_set(SHI_CAMERA *cam);
Mtx *Camera_mtx_get(char axis);
void Rot_to_axis(float *dst, float *src);
void Axis_to_mtx(float *q, Mtx m);
long Spline_init(SHI_SPLINE *sp, Vec2 *buf);
void Spline_point_get(SHI_SPLINE *sp, ulong i, float t, Vec2 *out);
float Camera_depth_get(long z, long id);
void Shi_init(void);
void Shi_exit(void);
void *Light_mtx_get(ulong i);
void *Light_col_mtx_get(ulong i);
void Read_cb_init(SHI_READ_CB *p);
void Read_cb_pre_set(SHI_READ_CB *p, void (*fn)(void *arg), void *arg);
void Read_cb_prog_set(SHI_READ_CB *p, void (*fn)(long done, long len));
void Read_cb_post_set(SHI_READ_CB *p, void (*fn)(void *arg), void *arg);
void Dvd_log_add(DVDFileInfo *fi, char *file, long line);
long Dvd_read(DVDFileInfo *fi, void *addr, long len, long offset, void *cb);
long Dvd_read_cb(DVDFileInfo *fi, void *addr, long len, long offset, void *cb, SHI_READ_CB *rcb);
long Dvd_status_ck(void);
long Dvd_err_loop(void);

void Mtx_axis_get(Mtx m, uchar axis, Vec *v);

#endif
