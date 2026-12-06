#ifndef SPL_H
#define SPL_H

#include "re2.h"

/* spl.c */
void Spl_set(void);

/* spl_auto.c */
void Spl_Root_ck_sys(ENEMY_WORK *pEm);
void Spl_Auto(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Spl_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Aida_before(ENEMY_WORK *pEm);
void Aida_after(ENEMY_WORK *pEm);
ulong Spl_life_down(ENEMY_WORK *pEm, long Down_life, ulong Mode);

/* spl_sce.c */
void Spl_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

/* spl_sp.c */
void Spl_Sp_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Init_item_set(void);

#endif
