#ifndef CAMERA_H
#define CAMERA_H

/* The camera of a drawing pass. */

#include "gx_types.h"

typedef struct SHI_CAMERA {
  short Mode;             /* 0x000 */
  short unk2;             /* 0x002 */
  short unk4;             /* 0x004 */
  ushort Flg;             /* 0x006, flags */
  float Up[3];            /* 0x008 */
  float View[4];          /* 0x014, viewport: x, w, y, h */
  float Scissor[4];       /* 0x024, scissor */
  float Fovy;             /* 0x034, field of view */
  float Aspect;           /* 0x038, aspect */
  float Near;             /* 0x03C, near */
  float Far;              /* 0x040, far */
  float Dist;             /* 0x044 */
  Vec Rot;                /* 0x048 */
  Vec At;                 /* 0x054 */
  Vec Eye;                /* 0x060 */
  Mtx mV;                 /* 0x06C */
  Mtx mC;                 /* 0x09C */
  Mtx mX;                 /* 0x0CC */
  Mtx mY;                 /* 0x0FC */
  Mtx mZ;                 /* 0x12C */
  short Ofs_x;            /* 0x15C */
  short Ofs_y;            /* 0x15E */
} SHI_CAMERA;

#endif
