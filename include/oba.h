#ifndef OBA_H
#define OBA_H

#include "re2.h"

ulong Oba_ck_hit(ENEMY_WORK *pEm1, ENEMY_WORK *pEm2);
ulong Em_hit_ck_cylinder(SVECTOR *pV, ulong R, ulong H);
ulong Oba_ck_only(VECTOR *pV, ENEMY_WORK *pEm1, ENEMY_WORK *pEm2);
void Oba_ck_em(ENEMY_WORK *pEm);
void Oba_ck_em2(ENEMY_WORK *pEm);
void Sca_ck_em(ENEMY_WORK *pEm, ulong Sc_id);

void Oba_set_ofs(ENEMY_WORK *pEm, VECTOR *pPos);

#endif
