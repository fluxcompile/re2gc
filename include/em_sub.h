#ifndef EM_SUB_H
#define EM_SUB_H

#include "re2.h"

extern JH_HEAD Aida_jh0_head[1];
extern JH_HEAD Aida_jh1_head[1];
extern JH_HEAD Aida_jh2_head[1];
extern JH_HEAD Aida_jh4_head[1];
extern JH_HEAD Aida_jh5_head[1];

/* em_set.c */
ulong Emd_load(ulong Id, ENEMY_WORK *pEm, ulong Mem_top, long Async);
ENEMY_WORK *Set_enemy_work(uchar Id);
void Kill_enemy_work(ENEMY_WORK *pEm);
void Em_move_tbl_set(void);
void Em_bin_load(ulong Id);

/* em_sub.c */
ulong Hani_ck(VECTOR *pV, short *pPxzhw);
void Add_speedXZ(ENEMY_WORK *pEm, long muki);
void Add_speedXYZ(ENEMY_WORK *pEm, long muki_y, long muki_z);
void Add_speedXYZsuper(ENEMY_WORK *pEm, long muki_y, long muki_z);
long Goto00_ck(ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir);
void Goto01(ENEMY_WORK *pEm, short Dir, short Add_dir);
long Goto01_ck(ENEMY_WORK *pEm, short Dir, short Add_dir);
long Dir_pos_ck(VECTOR *pV, VECTOR *pP, short Hed_dir, short Hani_dir);
long L_pos_ckXZ(VECTOR *pV, VECTOR *pP, ulong Ll);
long L_pos_ckXZM(MATRIX *pM, VECTOR *pP, ulong Ll, SVECTOR *pSv);
uchar Cdir_ck(ENEMY_WORK *pEm, ENEMY_WORK *pT);
uchar Cdir_ck2(ENEMY_WORK *pEm, ENEMY_WORK *pT);
ulong Gacha_ch(void);
void Set_base_pos(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg);
void Null_pos_set(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg);
uchar Rnd(void);
void Em_seq_sound(ENEMY_WORK *pEm);
void Foot_set_pl(ENEMY_WORK *pEm, ulong Mode, ulong Foot_no);
void Kage_work_init(void);
void Kage_work9_init(void);
void Kage_work_set(ulong *pK, ulong Off, ulong Half, ulong Color, VECTOR *pPos);
void Kage_work_set9(ulong *pK, ulong Off, ulong Half, ulong Color, VECTOR *pPos);
void MulKage(KAGE_WORK *pKw, short Grand, short Dir_y, ulong Flg);
void Kage_work_sort(void);
void Kage_work9_sort(void);
void Kage_work_color_set(ulong pK, ulong Color);
void Kage_work9_color_set(KAGE_WORK *pK, ulong Color);
void Texture_Move(void *p, ushort a, long b, short c);
void Texture_Move_GT3(void *p, ushort a, long b, short c, long d);
void Texture_Move_GT4(void *p, ushort a, long b, short c, long d);
void Rot_neck(ENEMY_WORK *pPm, short Cdir_y);
void Rot_neck_em(ENEMY_WORK *pPm, short Cdir_y);
void Rot_neck_em_n(ENEMY_WORK *pPm, short Cdir_y, short *pDir);
void Op_PartsSort05(ENEMY_WORK *pEm);
void Op_PartsSort06(ENEMY_WORK *pEm);
void Rbj_set(void);
void Em_dead_flg_on(ENEMY_WORK *pEm);
ulong Aida_Jh_init(ENEMY_WORK *pEm, ulong Mem_top);
void Aida_Jh_move(ENEMY_WORK *pEm);
ulong Kg_Jh_init(ENEMY_WORK *pEm, ulong Mem_top);
void Kg_Jh_move(ENEMY_WORK *pEm);
ulong Mirror_Jh_init(ENEMY_WORK *pEm, ulong Mem_top);
void Mirror_draw(ENEMY_WORK *pEm);
ulong Jh_set(ENEMY_WORK *pEm, PARTS_W *pH_parts, JH_HEAD *pJhh, ulong Mem_top);
void MulJh(ENEMY_WORK *pEm, PARTS_W *pH_parts, JH_HEAD *pJhh);
void Aida_Jh_sort(ENEMY_WORK *pEm);
void Jh_sort(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
short Direction_ck(short Hontai_x, short Hontai_z, short Target_x, short Target_z);
void Goto00(ENEMY_WORK *pEm, long Vec_x, long Vec_z, short Add_dir);
void Spd_get(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong R_flg);

/* em_sub2.c */
ulong Approach(VECTOR *pPos, VECTOR *pDest, short Spd);
ulong Approach_one(long *pX, long Dx, short Spd);
ulong Mot_play(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg);
ulong Mot_play2(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg);
ulong Mot_play_init(ENEMY_WORK *pEm, ulong Routine_bak);
ulong Mot_play_sp(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg);
ulong Mot_play2_sp(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg);
ulong Mot_play2_spxz(ENEMY_WORK *pEm, ulong No, ulong Hokan, ulong Flg);
void Em_init_super(ENEMY_WORK *pEm);
ulong Branch(ulong N, ulong A, ulong B, ulong C);
ulong Ck_em_id(ENEMY_WORK *pEm, ENEMY_WORK **ppWk, ulong Id, ulong Max);
void Goto00_super(ENEMY_WORK *pEm, VECTOR *pVec, short Add_dir);
void Goto01_super(ENEMY_WORK *pEm, long Dir, short Add_dir);

#endif
