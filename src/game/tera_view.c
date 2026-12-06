#include "re2.h"
#include "gx_func.h"
#include "gx_types.h"
#include "system.h"
#include "tera.h"

/* View setup: viewport, scissor, projection and look-at matrix for 2D (ortho) and room-camera
   (perspective) drawing, plus a few init wrappers. */

/* Room data with the cut table directly after the 0x64-byte header. */
typedef struct TERA_ROOM {
  uchar pad0[0x64];           /* 0x00 */
  RCUT Rcut[1];               /* 0x64 */
} TERA_ROOM;

#define CUT(pG) (((TERA_ROOM *)(pG)->pRoom)->Rcut[(pG)->Cut_no])

void Tera_at_get(float *x, float *y, float *z) {
  *x = 0.0f;
  *y = 0.0f;
  *z = 0.0f;
}

void Tera_eye_get(float *x, float *y, float *z) {
  *x = 0.0f;
  *y = 0.0f;
  *z = 8192.0f;
}

void Tera_view_ortho(Mtx m) {
  Mtx44 proj;
  Vec up = {0.0f, 1.0f, 0.0f};
  Vec pos = {0.0f, 0.0f, 8192.0f};
  Vec at = {0.0f, 0.0f, 0.0f};
  float top = 0.0f;
  float bottom = 480.0f;
  float left = 0.0f;
  float right = 640.0f;
  float width;
  float height;
  float near = 0.1f;
  float far = 16777215.0f;

  width = right - left;
  height = bottom - top;

  GXSetViewport(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, width, height, 0.0f, 1.0f);
  GXSetScissor(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, right + Disp_work.Ofs_x,
               bottom + Disp_work.Ofs_y);
  C_MTXOrtho(proj, top, bottom, left, right, near, far);
  GXSetProjection(proj, 1);
  C_MTXLookAt(m, &pos, &up, &at);
}

void Tera_view_set(long mode, TERA_CAMERA *cam, Vec *pos, Vec *at) {
  Mtx44 proj;
  float top = 0.0f;
  float bottom = 480.0f;
  float left = 0.0f;
  float right = 640.0f;
  float width;
  float height;

  cam->Up.x = 0.0f;
  cam->Up.y = 1.0f;
  cam->Up.z = 0.0f;
  cam->Pos = *pos;
  cam->At = *at;
  width = right - left;
  height = bottom - top;
  if (mode == 0) {
    GXSetViewport(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, width, height, 0.0f, 1.0f);
    GXSetScissor(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, right + Disp_work.Ofs_x,
                 bottom + Disp_work.Ofs_y);
    C_MTXOrtho(proj, top, bottom, left, right, 0.1f, 16777215.0f);
    GXSetProjection(proj, 1);
    C_MTXLookAt(cam->View, &cam->Pos, &cam->Up, &cam->At);
  } else {
    GXSetViewport(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, width, height, 0.0f, 1.0f);
    GXSetScissor(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, right + Disp_work.Ofs_x,
                 bottom + Disp_work.Ofs_y);
    C_MTXPerspective(proj, 60.0f, 1.3333334f, 0.1f, 65536.0f);
    GXSetProjection(proj, 0);
    C_MTXLookAt(cam->View, &cam->Pos, &cam->Up, &cam->At);
  }
}

void Tera_view_cut_persp(Mtx m) {
  Mtx44 proj;
  Vec up = {0.0f, 1.0f, 0.0f};
  Vec pos;
  Vec at;
  float top = 0.0f;
  float bottom = 480.0f;
  float left = 0.0f;
  float right = 640.0f;
  float width;
  float height;
  float near = 0.1f;
  float far = 16777215.0f;
  float fov;
  float unk;
  GLOBAL *pG;

  pG = &G;
  fov = CUT(pG).ViewR >> 7;
  unk = CUT(pG).ViewR & 0x7F;
  pos.x = CUT(pG).View_p[0];
  pos.y = CUT(pG).View_p[1];
  pos.z = CUT(pG).View_p[2];
  at.x = CUT(pG).View_r[0];
  at.y = CUT(pG).View_r[1];
  at.z = CUT(pG).View_r[2];
  width = right - left;
  height = bottom - top;
  GXSetViewport(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, width, height, 0.0f, 1.0f);
  GXSetScissor(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, right + Disp_work.Ofs_x,
               bottom + Disp_work.Ofs_y);
  C_MTXPerspective(proj, 60.0f, 1.3333334f, 0.1f, 65536.0f);
  GXSetProjection(proj, 0);
  C_MTXLookAt(m, &pos, &up, &at);
}

void Tera_cut_at_get(float *x, float *y, float *z) {
  GLOBAL *pG;

  pG = &G;
  *x = CUT(pG).View_r[0];
  *y = CUT(pG).View_r[1];
  *z = CUT(pG).View_r[2];
}

void Tera_view_cut_ortho(Mtx m) {
  Mtx44 proj;
  Vec up = {0.0f, 1.0f, 0.0f};
  Vec pos;
  Vec at;
  float top = 0.0f;
  float bottom = 480.0f;
  float left = 0.0f;
  float right = 640.0f;
  float width;
  float height;
  float near = 0.1f;
  float far = 16777215.0f;
  float fov;
  float unk;
  GLOBAL *pG;

  pG = &G;
  fov = CUT(pG).ViewR >> 7;
  unk = CUT(pG).ViewR & 0x7F;
  pos.x = CUT(pG).View_p[0];
  pos.y = CUT(pG).View_p[1];
  pos.z = CUT(pG).View_p[2];
  at.x = CUT(pG).View_r[0];
  at.y = CUT(pG).View_r[1];
  at.z = CUT(pG).View_r[2];
  width = right - left;
  height = bottom - top;
  GXSetViewport(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, width, height, 0.0f, 1.0f);
  GXSetScissor(left + Disp_work.Ofs_x, top + Disp_work.Ofs_y, right + Disp_work.Ofs_x,
               bottom + Disp_work.Ofs_y);
  C_MTXOrtho(proj, top, bottom, left, right, near, far);
  GXSetProjection(proj, 1);
  C_MTXLookAt(m, &pos, &up, &at);
}

void Tera_init(void) {
  Tera_mem_init();
  Tera_list_top_set(0);
  Tera_eff_init();
}

void Tera_exit(void) {
  Tera_tex_clr_all();
}

void Tera_draw(void) {
  GXInvalidateTexAll();
  Tera_list_draw();
}

#ifndef DOL
void Tera_draw_bg(void) {
  GXInvalidateTexAll();
  Tera_list_draw_bg();
}
#endif
