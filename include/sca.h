#ifndef SCA_H
#define SCA_H

#include "re2.h"

typedef struct BOX {
  short X;                /* 0x0 */
  short Z;                /* 0x2 */
  ushort W;               /* 0x4 */
  ushort D;               /* 0x6 */
} BOX;

extern long Ceiling;
extern long Ceiling_in_pos;
extern long Ground_in_flg;
extern long Ground_in_pos;
extern SCA_DATA *pStairs;

/* cut_ck.c */
ulong Cut_check(ulong Flg);
void Cut_change(uchar Fc);
VCUT *Ccut_serach(ulong Fc);
ulong Hit_ck_point4(VECTOR *p, VCUT *cp);
ulong Hit_ck_box(VECTOR *p, BOX *q);

/* root_ck.c */
uchar Root_ck(ENEMY_WORK *pEm, VECTOR *Dest, uchar Dest_area, uchar Mode);
uchar Rnd_area(void);
ushort Guide_check(short target_x, short target_z);

/* sca.c */
ulong Sca_ck_hit_om(OBJ_MODEL_WORK *pOm, ulong Att, ulong Flg);
ulong Sca_hit_stairs(ENEMY_WORK *pEm, long R, SCA_DATA *pT_xz);
long Sca_get_ground(VECTOR *pPos, long R, ulong Att, ulong Flg);
ushort Sca_get_dir(VECTOR *pPos, SCA_DATA *pT_xz);
long Sca_get_dir_super(VECTOR *pPos, SCA_DATA *pSca_dat, MATRIX *pSuper, ulong Flg);
ulong Get_axis(MATRIX *pM);
ulong Get_axis2(MATRIX *pM);
long Sca_get_pos(long Dir, SCA_DATA *pSca_dat);
void Sca_get_pos_super(VECTOR *pPos, SCA_DATA *pSca_dat, MATRIX *pSuper, VECTOR *pVec);
ulong Sca_ck_line(VECTOR *pV1, VECTOR *pV2, ulong Att, ulong Flg);
void Sca_search(ulong Area, long Att, ulong Floor);
ulong Sca_ck_hit(VECTOR *pPos, long R, ulong Floor, ulong Flg);

#endif
