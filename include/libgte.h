#ifndef LIBGTE_H
#define LIBGTE_H

#include "re2.h"

/* libgte.c */
void InitGeom(void);
long rsin(long a);
long rcos(long a);
long catan(long a);
long ratan2(long y, long x);
VECTOR *ApplyMatrix(MATRIX *m, SVECTOR *v0, VECTOR *v1);
VECTOR *ApplyMatrixLV(MATRIX *m, VECTOR *v0, VECTOR *v1);
SVECTOR *ApplyMatrixSV(MATRIX *m, SVECTOR *v0, SVECTOR *v1);
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);
ushort GetClut(long x, long y);
ushort GetTPage(long tp, long abr, long x, long y);
void MatrixNormal(MATRIX *m, MATRIX *n);
void Matrix_norm_xz(MATRIX *m, MATRIX *n);
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *m2);
MATRIX *MulMatrix2(MATRIX *m0, MATRIX *m1);
MATRIX *RotMatrixX(long r, MATRIX *m);
MATRIX *RotMatrixY(long r, MATRIX *m);
MATRIX *RotMatrixZ(long r, MATRIX *m);
MATRIX *RotMatrix(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrixYXZ(SVECTOR *r, MATRIX *m);
void OuterProduct0(VECTOR *v0, VECTOR *v1, VECTOR *v2);
void SetRotMatrix(MATRIX *m);
void SetLightMatrix(MATRIX *m);
void SetColorMatrix(MATRIX *m);
void SetTransMatrix(MATRIX *m);
long NormalClip(long sxy0, long sxy1, long sxy2);
long SquareRoot0(long a);
long SquareRoot12(long a);
MATRIX *TransposeMatrix(MATRIX *m0, MATRIX *m1);
long VectorNormal(VECTOR *pV0, VECTOR *pV1);
void LoadAverage12(VECTOR *v0, VECTOR *v1, long p0, long p1, VECTOR *v2);
void LoadAverageShort12(SVECTOR *v0, SVECTOR *v1, long p0, long p1, SVECTOR *v2);
long VSync(long a);
void gte_ldv0(SVECTOR *v);
void SetGeomOffset(long ofx, long ofy);
void SetGeomScreen(long h);
void gte_SetRotMatrix(MATRIX *m);
void gte_SetTransMatrix(MATRIX *m);
void gte_rtps(void);
void gte_rtpt(void);
void gte_nclip(void);
void gte_stsxy(long *sxy);
void gte_stsxy3(long *sxy0, long *sxy1, long *sxy2);
void gte_stsxy2(long *sxy);
void gte_stsz(long *sz);
void gte_stsz3(long *sz0, long *sz1, long *sz2);
void gte_stsz4(long *sz0, long *sz1, long *sz2, long *sz3);
void gte_stopz(long *opz);
long RotTransPers4(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2, SVECTOR *v3, long *sxy0, long *sxy1, long *sxy2,
                   long *sxy3, long *p, long *flag);

/* sys_atan.c */
long Atan2_ang(float y, float x);

#endif
