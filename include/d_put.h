#include "camera.h"
#include "gx_types.h"
#include "types.h"

struct D_QUAD;
struct D_RECT;

#ifndef D_PUT_H
#define D_PUT_H

/* D_put_flg. DPUT_TEV_SET and DPUT_BLEND_SET: the TEV and blend mode set last are still valid. */
#define DPUT_TEV_SET 0x1
#define DPUT_BLEND_SET 0x2
#define DPUT_SWAP 0x4
#define DPUT_INDIRECT 0x8
#define DPUT_SPR 0x10
#define DPUT_PRIM 0x20

/* D_put_flg: the copy of the frame buffer. */
#define DPUT_EFB_REQ 0x40
#define DPUT_EFB_READY 0x80
#define DPUT_EFB_FREE 0x200
#define DPUT_EFB_EXT 0x400
#define DPUT_EFB_COPIED 0x800
#define DPUT_EFB_ALL 0xfc0

extern ulong D_put_flg;

void D_put_init(u16 n, long mode);
void D_put_reset(void);
void D_put_exit(void);
ulong D_put_flg_on(ulong mask);
ulong D_put_flg_and(ulong mask);
ulong D_put_flg_ck(ulong mask);
void D_put_vtx_desc_set(long fmt, VTX_DESC *desc);
void D_put_tev_set(long stage, ulong mode);
void D_put_blend_set(uchar mode, long check);
void D_put_project(f32 x, f32 y, f32 z, Mtx mtx, f32 *sx, f32 *sy, f32 *sz);
void D_put_gx_init(void);
void D_put_grid();
void *D_put_efb_ctr(long mode);
void D_put_cam2d_set(SHI_CAMERA *p, long i);
void D_put_cam3d_set(SHI_CAMERA *p, long i);
SHI_CAMERA *D_put_cam3d_get(long i);
void D_put_cam_ofs_all(short x, short y);
void D_put_axis(u32 flag, Mtx m, f32 scale);
void D_put_circle(u32 flag, f32 *pos, f32 r, long c);
void D_put_spr_start(long id, u16 v, ulong n);
void D_put_spr_flg_set(long flag);
void D_put_spr_flg_on(long flag);
void D_put_spr_mode_set(u8 v);
void D_put_spr_pos_set(short x, short y);
void D_put_spr_size_set(short w, short h);
void D_put_spr_rgba_set(u32 rgba);
void D_put_spr_rgb_set(u8 r, u8 g, u8 b);
void D_put_spr_alpha_set(u8 a);
void D_put_spr_scale_set(f32 scale);
void D_put_spr_sprt_set(struct D_QUAD *q);
void D_put_spr_line_set(struct D_RECT *r);
void D_put_spr_depth_set(long a, long b);
void D_put_spr_clut_set(u16 v);
void D_put_spr_texobj_set(void *v);
void D_put_spr_type_set(u8 type);
void D_put_spr_end(void);
void D_put_text_clear(long id);
void D_put_text_select(long id);
void D_put_text_str_set(u32 v);
void D_put_text_print(char *str);
void D_put_text_size_set(u8 a, u8 b);
void D_put_text_rgba_set(u32 v);
void D_put_text_rgb_set(u8 a, u8 b, u8 c);
void D_put_text_pos_set(short x, short y);
void D_put_text_blend_set(u8 a);
void D_put_text_flg_and(u32 v);
void D_put_text_flg_on(u32 v);
void D_put_sysfont_flg_on(u32 m);
void D_put_sysfont_flg_and(u32 m);

#endif
