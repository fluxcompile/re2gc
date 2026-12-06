#ifndef JOINT_H
#define JOINT_H

#include "re2.h"

/* joint.c */
void Joint_trans2(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong Be_flg, long *pPos);
void ko_joint_trans2(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong be_flg, MATRIX *wm);
ulong PartsWork_set(ENEMY_WORK *pEm, ulong work_top);
ulong PartsWork_link(ENEMY_WORK *pEm, ulong Packet_top, ulong *pKan_t_ptr, ulong Flg);
void Init_Parts_work(ENEMY_WORK *pEm);
void PartsWork_relink(ENEMY_WORK *pEm, ulong *pKan_t_ptr);
void HMatrix(MATRIX *pM0, MATRIX *pM1, MATRIX *pM2, ulong Late);
uchar Joint_move(ENEMY_WORK *pEm, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg);
ulong Joint_move_p(JOINT_P *pJp, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg);
ulong Joint_move2(ENEMY_WORK *pEm, ulong Kan_t_ptr, ulong Seq_t_ptr, ulong Late_flg);
long Joint_seq_step(ENEMY_WORK *pEm, ulong *pTbl);

/* sabun.c */
void Sa_dat_set(ENEMY_WORK *pEm, ulong *pSa);
void Sa_parts_allmv(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
void Sa_parts_offset_allmv(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
void Sa_parts_vtx_morph(ENEMY_WORK *pEm, PARTS_W *pP_ptr, ulong *pTmd, ulong *pSa);

#endif
