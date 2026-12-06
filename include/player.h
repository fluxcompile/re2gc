#ifndef PLAYER_H
#define PLAYER_H

#include "re2.h"

/* Types and macros of the player and the weapons. */

/* Player ids. */
#define PL_HUNK 12
#define PL_TOFU 13
#define PL_SHERRY 15

/* The player's Routine_1 in RT_MOVE, and in RT_DAMAGE. */
#define PL_MV_IDLE 0
#define PL_MV_WALK 1
#define PL_MV_RUN 2
#define PL_MV_PICKUP 6
#define PL_MV_STAIRS 7
#define PL_MV_UPDOWN 8
#define PL_MV_PUSH 10

#define PL_DM_STAGGER 2
#define PL_DM_KNOCKDOWN 4

/* Pl_life_down and Spl_life_down modes, and their result when nothing is left. */
#define LIFE_DOWN_CAN_KILL 0
#define LIFE_DOWN_NO_KILL 1
#define LIFE_DOWN_STAGGER 2
#define LIFE_DEAD 2

/* Routine_2 while the weapon is up. */
#define PL_WEP_AIM 1
#define PL_WEP_FIRE 2
#define PL_WEP_LOWER 3
#define PL_WEP_RELOAD 4
#define PL_WEP_RETARGET 5
#define PL_WEP_KNIFE_RECOIL 6

/* Aim direction in the player's Be_flg. */
#define PL_AIM_DOWN 0x20000000
#define PL_AIM_LEVEL 0x40000000
#define PL_AIM_UP 0x80000000

/* ENEMY_WORK.Status_flg */
#define ACT_MAG_LOADED 0x1
#define ACT_DAMAGE_SKIP 0x2
#define ACT_SEE_PL 0x800
#define ACT_AIM_DOWN 0x2000
#define ACT_AIM_LEVEL 0x4000
#define ACT_AIM_UP 0x8000
#define ACT_AIM_MASK 0xe000

/* Routine_2 and Routine_3 as one halfword. */
#define SET_ROUTINE_2_3_W(pEm, v) (*(ushort *)&(pEm)->Routine_2 = Swap16(v))

/* Weapon hit areas and the sequences that switch them on. */
typedef struct ATTACK_WORK {
  short Off_x;
  short Off_z;
  short R_x;
  short Half_R_z;
} ATTACK_WORK;

typedef struct ATTACK_WORK3 {
  uchar Status;
  uchar Ck_kin;
  uchar Ck_tyu;
  uchar Ck_en;
  short Off0_x;
  short Off0_z;
  short R0_x;
  short Half0_R_z;
  short Off1_x;
  short Off1_z;
  short R1_x;
  short Half1_R_z;
  short Off2_x;
  short Off2_z;
  short R2_x;
  short Half2_R_z;
} ATTACK_WORK3;

typedef struct TEX_MOVE_SEQ {
  uchar No;
  uchar Timer;
} TEX_MOVE_SEQ;

typedef struct ATTACK_WEAPON_TBL {
  ATTACK_WORK3 *At_work_top;
  TEX_MOVE_SEQ *At_seq_top;
} ATTACK_WEAPON_TBL;

/* ATTACK_WEAPON_EM.Damage: life taken at each range, 10 bits each. */
#define AW_DAMAGE(near, mid, far) ((near) | (mid) << 10 | (far) << 20)

/* ATTACK_WEAPON_EM.SubDamage: damage to the hit body part (3 bits) and the Damage_cnt time (7 bits) at each range. */
#define AW_SUB(zone_near, zone_mid, zone_far, cnt_near, cnt_mid, cnt_far) \
  ((zone_near) | (zone_mid) << 3 | (zone_far) << 6 | (cnt_near) << 9 | (cnt_mid) << 16 | (cnt_far) << 23)

/* Damage and hit heights of a weapon. */
typedef struct ATTACK_WEAPON_EM {
  ulong Damage;
  ulong SubDamage;
  short Jyo_ue;
  short Jyo_ge;
  short Tyu_ue;
  short Tyu_ge;
  short Ge_ue;
  short Ge_ge;
} ATTACK_WEAPON_EM;

/* A weapon's five aim motions (unused, down, level, unused, up). */
typedef struct PL_MOT5 {
  short v[5];
} PL_MOT5;

/* A character's walk motions per condition. */
typedef struct {
  short v[3];
} PL_WALK_MOT_T;

extern ATTACK_WEAPON_EM Em34_damage_tbl0[19];
extern ATTACK_WEAPON_EM Em34_damage_tbl1[19];
extern short Ghand_len[19][4];
extern ulong gpPl_pac2_ptr;
extern ulong gpPl_pac_ptr;
extern ulong gpPl_tmd2_ptr;
extern ulong gpPl_tmd_ptr;
extern const PL_MOT5 Gun_at_mot_w0;
extern const PL_MOT5 Gun_at_mot_w1;
extern uchar Gun_jtg_bit[5];
extern const PL_MOT5 Gun_taiki_mot_w1;
extern char Mw_ck[16];
extern ATTACK_WEAPON_EM *pEnemy_damage_tbl_us[48];
extern uchar Pl_bow_hit_parts[48][8];
extern char Pl_file_name[0x28];
extern void (*pl_mv05_t2_init[19])(ENEMY_WORK *pEm);
extern void (*pl_mv05_t2_spr[19])(ENEMY_WORK *pEm);
extern void (*pl_mv05_w0_tbl[7])(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
extern void (*pl_mv05_w1_tbl[6])(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
extern uchar Pl_weapon_kyan[19][3];
extern uchar Pl_weapon_rumble_tbl[18][6];
extern ATTACK_WEAPON_TBL Pl_weapon_tbl[19][3];
extern void (*Pl_wep_proc_tbl[20])(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);

extern ATTACK_WEAPON_EM *pEnemy_damage_tbl[48];

extern const ATTACK_WORK Pl_mv05_w0_aw;

/* pl_wep.c */
void Pl_weapon_ch(ENEMY_WORK *pEm);
void Weapon_cls(ENEMY_WORK *pEm);
void init_Weapon_at(ENEMY_WORK *pEm, ATTACK_WEAPON_TBL *At_tbl_top);
ulong Weapon_at_ck(ENEMY_WORK *pEm, ulong W_no, ATTACK_WEAPON_TBL *At_tbl_top);
ulong Attack_r_ck1(VECTOR *pH, short Cdir_y, VECTOR *pT, ATTACK_WORK *pAt);
void Hand_ck(ENEMY_WORK *pEm, long Ck_pos_y, short Type);
void Mag_set(ENEMY_WORK *pEm);
void Mag_down(ENEMY_WORK *pEm);
void G_rot(ENEMY_WORK *pEm);
void Gat_rot(ENEMY_WORK *pEm);
void Pl_water(ENEMY_WORK *pEm);
void pl_mv05_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv05_w0_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w0_t6(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w1_t0(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w1_t1(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w1_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);

/* pl_wep2.c */
void Pl_weapon_rumble(ENEMY_WORK *pEm);
void pl_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_w01_t2_init(ENEMY_WORK *pEm);
void pl_w02_t2_init(ENEMY_WORK *pEm);
void pl_w03_t2_init(ENEMY_WORK *pEm);
void pl_w04_t2_init(ENEMY_WORK *pEm);
void pl_w05_t2_init(ENEMY_WORK *pEm);
void pl_w06_t2_init(ENEMY_WORK *pEm);
void pl_w07_t2_init(ENEMY_WORK *pEm);
void pl_w08_t2_init(ENEMY_WORK *pEm);
void pl_w09_t2_init(ENEMY_WORK *pEm);
void pl_w0a_t2_init(ENEMY_WORK *pEm);
void pl_w0b_t2_init(ENEMY_WORK *pEm);
void pl_w0c_t2_init(ENEMY_WORK *pEm);
void pl_w0d_t2_init(ENEMY_WORK *pEm);
void pl_w0e_t2_init(ENEMY_WORK *pEm);
void pl_w0f_t2_init(ENEMY_WORK *pEm);
void pl_w10_t2_init(ENEMY_WORK *pEm);
void pl_w11_t2_init(ENEMY_WORK *pEm);
void pl_w12_t2_init(ENEMY_WORK *pEm);
void pl_w01_t2_move(ENEMY_WORK *pEm);
void pl_w02_t2_move(ENEMY_WORK *pEm);
void pl_w03_t2_move(ENEMY_WORK *pEm);
void pl_w04_t2_move(ENEMY_WORK *pEm);
void pl_w05_t2_move(ENEMY_WORK *pEm);
void pl_w06_t2_move(ENEMY_WORK *pEm);
void pl_w07_t2_move(ENEMY_WORK *pEm);
void pl_w08_t2_move(ENEMY_WORK *pEm);
void pl_w0b_t2_move(ENEMY_WORK *pEm);
void pl_w09_t2_move(ENEMY_WORK *pEm);
void pl_w0a_t2_move(ENEMY_WORK *pEm);
void pl_w0c_t2_move(ENEMY_WORK *pEm);
void pl_w0d_t2_move(ENEMY_WORK *pEm);
void pl_w0e_t2_move(ENEMY_WORK *pEm);
void pl_w0f_t2_move(ENEMY_WORK *pEm);
void pl_w10_t2_move(ENEMY_WORK *pEm);
void pl_w11_t2_move(ENEMY_WORK *pEm);
void pl_w12_t2_move(ENEMY_WORK *pEm);
long pl_bow_clr(ENEMY_WORK *pEm);
void pl_bow(ENEMY_WORK *pEm);
void Bow_3D(SVECTOR *pTs, SVECTOR *pRot);
ulong Pos_em_at_ck(VECTOR *pP, short Cdir_y, ATTACK_WORK *pAtw, ulong W_no);
ulong Pos_pl_at_ck(VECTOR *pP, ulong Len, long Down_life);
void pl_mv05_w2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w3(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w4(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w5(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);

/* player.c */
void Player_set(ENEMY_WORK *pEm);
void Player_move(ENEMY_WORK *pEm);
ulong Pl_life_down(long Down_life, ulong Mode);
void Pl_gun_flare(ENEMY_WORK *pEm, PARTS_W *pP);

#endif
