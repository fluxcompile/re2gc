#ifndef OM_H
#define OM_H

#include "sce.h"

extern CC_WORK Cc_work;
extern ushort Down_add_Spl_tbl[32];
extern ushort Up_add_Spl_tbl[32];

/* om.c */
void Om_init(ulong Om_no, ulong pTmd_adr);
void Col_chg_init(ulong Col_wk_no, CC_PARTS_WORK *pCcp);
void Tex_chg_init(ulong Col_wk_no, CC_PARTS_WORK *pCcp);
void Om_move(void);
void Om_trans(void);
void Oma_set_ofs(OBJ_MODEL_WORK *pOm);
void Om_explosion_set(OBJ_MODEL_WORK *pOm);

/* oma.c */
ulong Oma_ck_oba(ENEMY_WORK *pEm, OBJ_MODEL_WORK *pOm, ulong Flg);
ulong Oma_ck_om(OBJ_MODEL_WORK *pOm, OBJ_MODEL_WORK *pOm2);
ulong Oma_ck_front(ENEMY_WORK *pEm, OBJ_MODEL_WORK *pOm);
ulong Oma_pl_updown_ck(ulong Id);
ulong Oma_Spl_updown_ck(ENEMY_WORK *pEm);
void Oma_pull(ENEMY_WORK *pEm, OBJ_MODEL_WORK *pOm);
void Oma_ob_pull2(ENEMY_WORK *pEm, OBJ_MODEL_WORK *pOm, ulong Id, ulong Spd);
ulong Omd_in_check(VECTOR *pVec, OBJ_MODEL_WORK *pOm, long R, ulong Flg);
void Om_Jump_ck(ENEMY_WORK *pEm);

#endif
