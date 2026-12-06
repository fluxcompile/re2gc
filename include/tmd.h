#ifndef TMD_H
#define TMD_H

#include "types.h"

/* Model data (TMD). The objects come in pairs: triangles, then quads. */

typedef struct TMD_OBJ {
  void *pVert;            /* 0x00 */
  ulong nVert;            /* 0x04 */
  void *pNormal;          /* 0x08 */
  ulong nNormal;          /* 0x0C */
  void *pPrim;            /* 0x10, vertex and normal indices */
  ulong nPrim;            /* 0x14 */
  void *pPrim2;           /* 0x18, texture coordinates, CLUT and page */
} TMD_OBJ;

typedef struct TMD_HEAD {
  ulong Size;             /* 0x00 */
  ulong Flg;              /* 0x04 */
  ulong nObj;             /* 0x08 */
} TMD_HEAD;

typedef struct TMD {
  TMD_HEAD Head;          /* 0x00 */
  TMD_OBJ Obj[1];         /* 0x0C */
} TMD;

#endif
