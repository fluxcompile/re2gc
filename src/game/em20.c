#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "oba.h"
#include "pad.h"
#include "sca.h"
#include "sound.h"
#include "spl.h"

/* Enemy 0x20: zombie dog. */

#define EM20_MV_WALK 0
#define EM20_MV_APPROACH 1
#define EM20_MV_RUN 2
#define EM20_MV_ATTACK 3
#define EM20_MV_SLEEP 4
#define EM20_MV_THREATEN 5
#define EM20_MV_BACK_OFF 6
#define EM20_MV_KILL 7
#define EM20_MV_ESCAPE 8
#define EM20_MV_FLOOR_OUT 9
#define EM20_MV_WALK2 10
#define EM20_MV_PL_DIED 11
#define EM20_MV_EAT 12
#define EM20_MV_HOUSE 13
#define EM20_MV_RUSH 14
#define EM20_MV_BODY_ATTACK 15

#define EM20_TYPE_WALK 0
#define EM20_TYPE_APPROACH 1
#define EM20_TYPE_RUN 2
#define EM20_TYPE_SLEEP 3
#define EM20_TYPE_WALK2 4
#define EM20_TYPE_EAT 5
#define EM20_TYPE_RUSH 6
#define EM20_TYPE_HOUSE 7
#define EM20_TYPE_BODY_ATTACK 8
#define EM20_TYPE_OUTSIDE 9

#define EM20_MOT_STAND 0
#define EM20_MOT_WALK 1
#define EM20_MOT_RUN 2
#define EM20_MOT_CROUCH 3
#define EM20_MOT_CROUCH_GROWL 4
#define EM20_MOT_SLEEP 6
#define EM20_MOT_GET_UP 7
#define EM20_MOT_WAKE_UP 8
#define EM20_MOT_BACK_OFF 9
#define EM20_MOT_BARK 11
#define EM20_MOT_RUN_TURN_R 12
#define EM20_MOT_RUN_TURN_L 13
#define EM20_MOT_EAT 14
#define EM20_MOT_KNOCKED_DOWN 17
#define EM20_MOT_KNOCKDOWN_SLIDE 18
#define EM20_MOT_JUMP 20
#define EM20_MOT_JUMP_LAND 21
#define EM20_MOT_BOUNCE_OFF 22
#define EM20_MOT_MAUL 23
#define EM20_MOT_REAR_UP 26

#define EM20_PLMOT_MAULED 0

#define EM20_SE_HURT 1
#define EM20_SE_JUMP 3
#define EM20_SE_GROWL 4
#define EM20_SE_DIE 7
#define EM20_SE_STEP 8
#define EM20_SE_LAND 10
#define EM20_SE_FALL 11

#define EM20_SCE_BOUNCED_OFF 1

#define EM20_SEQ_STEP 0x40000
#define EM20_SEQ_BLOOD_HEAVY 0x20000
#define EM20_SEQ_BLOOD (0x10000 | EM20_SEQ_BLOOD_HEAVY)

#define EM20_COMBO_STEP 0x3f
#define EM20_COMBO_SLIDE 0x40
#define EM20_COMBO_HIT 0x80

/* ENEMY_WORK.Free as used by the dog. */
typedef struct EM20_FREE {
  uchar Area_keep;       /* 0x00 */
  uchar Jump_flg;        /* 0x01 */
  short Stress;          /* 0x02 */
  uchar Spin_flg;        /* 0x04 */
  uchar Fix_cnt;         /* 0x05 */
  uchar Hit_type;        /* 0x06 */
  uchar Blood;           /* 0x07 */
  uchar Em_next;         /* 0x08 */
  uchar Kage_routine;    /* 0x09 */
  uchar Bang_ok;         /* 0x0A */
  uchar Combo_flg;       /* 0x0B */
  short Dash_turn;       /* 0x0C */
  uchar Kill_ok;         /* 0x0E */
  uchar Target_pl;       /* 0x0F */
  short Yori_fx;         /* 0x10 */
  short Yori_fz;         /* 0x12 */
  uchar No_hit;          /* 0x14 */
  uchar House_flg;       /* 0x15 */
  uchar Outside;         /* 0x16 */
  uchar No_atck;         /* 0x17 */
  uchar Stay;            /* 0x18 */
  uchar No_voice;        /* 0x19 */
  uchar No_fire;         /* 0x1A */
} EM20_FREE;

#define EM20_FP(pEm) ((EM20_FREE *)&(pEm)->Free)

static char Em20_pl_blood;

static void Em20_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static ulong Em20_rndwalk(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_yori(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_run(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_run00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_run10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_run20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_run30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_atck(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_atck00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Jump_set(ENEMY_WORK *pEm, long spd_x, long spd_y);
static void Em20_Mv_atck10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static long Em20_Mv_jump10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_atck20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static long Em20_Mv_jump20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_atck30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_sleep(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_sleep00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_sleep10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_sleep20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_sleep30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_ikaku(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_back(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_critical(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_critical00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_critical10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_escape(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_floorout(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_walk2(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_died(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_eat(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_mv_eat00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_house(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_mv_house00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_mv_house10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_rush(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_rush00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_rush10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_rush20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_bodyatck(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_bodyatck10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_bodyatck20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_bodyatck30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Move_jumpin(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_jumpin00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Mv_jumpin20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_nml30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_nml40(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_combo(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_combo00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_combo10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_combo20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_combo30(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_jump(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dmg_jump00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Set_dmghit(ENEMY_WORK *pEm, ulong Type);
static void Em20_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_bang(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_bang00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Set_head_bomb(ENEMY_WORK *pEm);
static void Em20_Die_bang10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_gnml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Die_spark00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em20_Blood_move(ENEMY_WORK *pEm);
static void Pldie_Em120(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Dog_rot_neck(ENEMY_WORK *pEm);
static void Rate_speed_up(ENEMY_WORK *pEm, long g, long limit);
static void Rate_speed_down(ENEMY_WORK *pEm, long g, long limit);
static void Set_run_motion(ENEMY_WORK *pEm, short d_tmp);
static long Atck_range_ck(ENEMY_WORK *pEm);
static ulong hit_ck_main(ENEMY_WORK *pEm, long pl);
static ulong Atck_hit_ck(ENEMY_WORK *pEm);
static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type);
static void Em20_Pl_to_dmg(ulong pl, uchar dir);
static void Em20_Pl_to_die(ulong pl);
static void Ck_Floor(ENEMY_WORK *pEm);
static void Ck_Died(ENEMY_WORK *pEm);
static ENEMY_WORK *Get_target_pl(ENEMY_WORK *pEm);

static ushort Em20_life_jp[16] = {119, 85, 85, 85, 119, 70, 85, 85, 70, 85, 59, 70, 59, 85, 59, 70};
static ushort Em20_life_easy_jp[16] = {57, 57, 82, 65, 82, 65, 57, 59, 65, 57, 30, 57, 30, 57, 30, 69};
static ushort Em20_life[16] = {129, 95, 95, 95, 129, 80, 95, 95, 80, 95, 69, 80, 69, 95, 69, 80};
static ushort Em20_life_easy[16] = {67, 67, 92, 75, 92, 75, 67, 69, 75, 67, 40, 67, 40, 67, 40, 79};
static uchar em20_time_tbl00[8] = {7, 31, 15, 15, 15, 15, 7, 31};
static uchar em20_time_tbl01[8] = {10, 20, 30, 20, 30, 20, 10, 20};
static uchar em20_time_tbl02[8] = {15, 30, 45, 60, 60, 45, 30, 15};
static void (*Em20_routine_0[8])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Init, Em20_Move, Em20_Damage, Em20_Die,
                                                                    Em20_Scenario, 0, 0, Em20_Dead};
static uchar em20_routine_tbl[9] = {
  EM20_MV_WALK, EM20_MV_APPROACH, EM20_MV_RUN, EM20_MV_SLEEP, EM20_MV_WALK2, EM20_MV_EAT, EM20_MV_RUSH, EM20_MV_HOUSE,
  EM20_MV_BODY_ATTACK,
};
static void (*em20_move_tbl[17])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em20_Move_walk,     Em20_Move_yori,     Em20_Move_run,     Em20_Move_atck,      Em20_Move_sleep,  Em20_Move_ikaku,
  Em20_Move_back,     Em20_Move_critical, Em20_Move_escape,  Em20_Move_floorout,  Em20_Move_walk2,  Em20_Move_died,
  Em20_Move_eat,      Em20_Move_house,    Em20_Move_rush,    Em20_Move_bodyatck,  Em20_Move_jumpin};
static long yori_ofs[8] = {1024, 0, -512, 0, -1024, 0, 512, 0};
static void (*move_run_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Mv_run00, Em20_Mv_run10, Em20_Mv_run20,
                                                                  Em20_Mv_run30};
static ushort dash_turn_rnd[8] = {32, 64, 48, 64, 32, 64, 48, 64};
static void (*move_atck_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Mv_atck00, Em20_Mv_atck10, Em20_Mv_atck20,
                                                                   Em20_Mv_atck30};
static void (*move_sleep_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Mv_sleep00, Em20_Mv_sleep10, Em20_Mv_sleep20,
                                                                    Em20_Mv_sleep30};
static uchar pl_chi_parts[4] = {8, 0, 9, 12};
static uchar house_mot_rnd[8] = {EM20_MOT_BARK, EM20_MOT_REAR_UP, EM20_MOT_BARK, EM20_MOT_REAR_UP, EM20_MOT_REAR_UP,
                          EM20_MOT_REAR_UP, EM20_MOT_BARK, EM20_MOT_REAR_UP};
static void (*move_rush_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Mv_rush00, Em20_Mv_rush10, Em20_Mv_rush20};
static void (*move_bodyatck_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Mv_rush00, Em20_Mv_bodyatck10,
                                                                       Em20_Mv_bodyatck20, Em20_Mv_bodyatck30};
static void (*move_jumpin_tbl[3])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Mv_jumpin00, Em20_Mv_rush10,
                                                                     Em20_Mv_jumpin20};
static void (*em20_dmg_tbl[19])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em20_Dmg_nml,  Em20_Dmg_nml,   Em20_Dmg_nml,  Em20_Dmg_jump, Em20_Dmg_nml,   Em20_Dmg_nml,  Em20_Dmg_nml,
  Em20_Dmg_nml,  Em20_Dmg_gnml,  Em20_Dmg_fire, Em20_Dmg_H2SO4, Em20_Dmg_nml,  Em20_Dmg_nml,  Em20_Dmg_spark,
  Em20_Dmg_jump, Em20_Dmg_fire,  Em20_Dmg_gnml, Em20_Dmg_jump,  Em20_Dmg_gnml};
static void (*dmg_nml_tbl[5])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Dmg_nml00, Em20_Dmg_nml10, Em20_Dmg_nml20,
                                                                 Em20_Dmg_nml30, Em20_Dmg_nml40};
static short dir_hosei[8] = {128, -192, -128, 192, -256, 256, 256, -256};
static void (*dmg_combo_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Dmg_combo00, Em20_Dmg_combo10,
                                                                   Em20_Dmg_combo20, Em20_Dmg_combo30};
static void (*dmg_jump_tbl[5])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Dmg_jump00, Em20_Dmg_nml10, Em20_Dmg_nml20,
                                                                Em20_Dmg_nml30, Em20_Dmg_nml40};
static void (*em20_die_tbl[19])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em20_Die_nml,  Em20_Die_nml, Em20_Die_nml, Em20_Die_nml, Em20_Die_gnml,  Em20_Die_gnml, Em20_Die_bang,
  Em20_Die_bang, Em20_Die_gnml, Em20_Die_nml, Em20_Die_nml, Em20_Die_nml,  Em20_Die_nml,  Em20_Die_spark,
  Em20_Die_nml,  Em20_Die_nml, Em20_Die_gnml, Em20_Die_nml, Em20_Die_gnml};
static void (*die_nml_init[19])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Em20_Die_nml00, Em20_Die_nml00, Em20_Die_nml00, Em20_Die_nml00, Em20_Die_gnml,  Em20_Die_gnml,  Em20_Die_bang,
  Em20_Die_bang,  Em20_Die_gnml,  Em20_Die_fire,  Em20_Die_H2SO4, Em20_Die_nml00, Em20_Die_nml00, Em20_Die_nml00,
  Em20_Die_nml00, Em20_Die_fire,  Em20_Die_gnml,  Em20_Die_nml00, Em20_Die_gnml};
static void (*die_nml_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Die_nml00, Em20_Dmg_nml10, Em20_Die_nml20,
                                                                 Em20_Dmg_nml40};
static void (*die_bang_tbl[2])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Die_bang00, Em20_Die_bang10};
static uchar bang_parts_no[7] = {2, 3, 4, 7, 8, 9, 10};
static void (*die_gnml_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Die_gnml00, Em20_Dmg_nml10, Em20_Die_nml20,
                                                                  Em20_Dmg_nml40};
static void (*die_spark_tbl[4])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {Em20_Die_spark00, Em20_Dmg_nml10, Em20_Die_nml20,
                                                                   Em20_Dmg_nml40};
static uchar mot_tbl[4] = {EM20_MOT_RUN_TURN_L, EM20_MOT_RUN, EM20_MOT_RUN_TURN_R, 0};
static EM_BLOOD_TBL blood_id_tbl[13] = {
  {0x00, 0x01, 0x000, 0x1000}, {0x09, 0x00, 0x200, 0x0800}, {0x09, 0x01, 0x200, 0x0800}, {0x09, 0x02, 0x200, 0x0800},
  {0x00, 0x01, 0x400, 0x1000}, {0x00, 0x01, 0x200, 0x1000}, {0x00, 0x15, 0x000, 0x0400}, {0x85, 0x03, 0x000, 0x1000},
  {0x85, 0x04, 0x000, 0x1000}, {0x84, 0x0F, 0x000, 0x1400}, {0x84, 0x0F, 0x000, 0x0C00}, {0x86, 0x00, 0x000, 0x1000},
  {0x84, 0x0C, 0x000, 0x1000}};

void Em120(ENEMY_WORK *pEm) {
  if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (EM20_FP(pEm)->No_fire) {
    EM20_FP(pEm)->No_fire--;
  }
  Em20_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  Oba_ck_em(pEm);
  Sca_ck_em(pEm, 0x400);
  if ((pEm->Pos_x == pEm->Old_x && pEm->Pos_z == pEm->Old_z) || pEm->At_em_no != 0xff) {
    EM20_FP(pEm)->Stay++;
  } else {
    EM20_FP(pEm)->Stay = 0;
  }
}

static void Em20_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  EM20_FREE *pFp;
  ulong i;

  SET_ROUTINE(pEm, RT_MOVE, EM20_MV_WALK, 0, 0);
  pFp = EM20_FP(pEm);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  for (i = 0; i < 12; i++) {
    (&pEm->Free)[i] = 0;
  }
  if (G.System_flg & SYS_US) {
    pEm->Life = ((G.System_flg & SYS_EASY) ? Em20_life_easy[Rnd() & 0xf] : Em20_life[Rnd() & 0xf]) + (Rnd() & 3);
  } else {
    pEm->Life = ((G.System_flg & SYS_EASY) ? Em20_life_easy_jp[Rnd() & 0xf] : Em20_life_jp[Rnd() & 0xf]) + (Rnd() & 3);
  }
  pEm->D_life_u = pEm->D_life_c = pEm->D_life_d = 13;
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x25804b0, 0, (VECTOR *)&pEm->Pos_x);
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 500;
  pEm->Atd[0].Ofs_y = -1000;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[1].At_w = 600;
  pEm->Atd[0].At_d = 600;
  pEm->Atd[0].At_h = 1000;
  pEm->Atd[0].W = 600;
  pEm->Atd[0].D = 600;
  pEm->Eff_at_r = 600;
  pEm->pEnemy_ptr = PL;
  pEm->Neck_flg = 0;
  pEm->Neck_no = 2;
  for (i = 2; i < 4; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[i];
    NECK_FP(pP_ptr)->N_rot_y = 0;
    NECK_FP(pP_ptr)->N_rot_z = 0;
    NECK_FP(pP_ptr)->Add_dir_y = 32;
    NECK_FP(pP_ptr)->Add_dir_z = 0;
    NECK_FP(pP_ptr)->L_rot_y = 384;
    NECK_FP(pP_ptr)->L_rot_z = 128;
  }
  pEm->Spd_x = 0;
  pEm->Spd_y = 0;
  pEm->Spd_z = 0;
  if (Hard_flg) {
    pEm->Life <<= 1;
  }
  pEm->Routine_1 = em20_routine_tbl[pEm->Type & 0x7f];
  switch (pEm->Type) {
    case EM20_TYPE_WALK:
    case EM20_TYPE_APPROACH:
    case EM20_TYPE_WALK2:
      *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 0x3f) << 8) + ((15 << 16) + EM20_MOT_WALK));
      pEm->Be_flg |= (BE_JTG_MID | BE_JTG_LOW);
      break;
    case EM20_TYPE_RUN:
    case EM20_TYPE_RUSH:
      *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 0xf) << 8) + ((15 << 16) + EM20_MOT_RUN));
      pEm->Be_flg |= (BE_JTG_MID | BE_JTG_LOW);
      break;
    case TYPE_NO_TARGET | EM20_TYPE_SLEEP:
      SET_MOTION(pEm, EM20_MOT_SLEEP, 0, 15, 0);
      pEm->Be_flg |= BE_JTG_LOW;
      break;
    case EM20_TYPE_HOUSE:
      *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 0x1f) << 8) + ((15 << 16) + EM20_MOT_BARK));
      pEm->Timer2 = (Rnd() & 3) + 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      pFp->House_flg = 1;
      pEm->Routine_3 = 1;
    case EM20_TYPE_BODY_ATTACK:
      SET_MOTION(pEm, EM20_MOT_STAND, 0, 15, 0);
      pFp->House_flg = 1;
      pEm->Be_flg |= BE_JTG_MID;
      break;
    case EM20_TYPE_OUTSIDE:
      *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 0x3f) << 8) + ((15 << 16) + EM20_MOT_WALK));
      pFp->Outside = 1;
    default:
      pEm->Be_flg |= (BE_JTG_MID | BE_JTG_LOW);
      break;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  G.pPldie_Em[16] = (void (*)(ENEMY_WORK *, ulong *, ulong *))Pldie_Em120;
}

static void Em20_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  em20_move_tbl[pEm->Routine_1](pEm, Kan, Seq);
  if (Get_le32(pEm->pNow_seq) & EM20_SEQ_STEP) {
    Snd_se_enem(EM20_SE_STEP, pEm);
  }
}

static ulong Em20_rndwalk(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;
  ulong ck;

  ck = 0;
  pFp = EM20_FP(pEm);
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Spd_x = 30;
      pEm->Spd_z = 0;
      pEm->Neck_flg |= NECK_NO_YAW;
      pEm->Be_flg &= ~BE_JTG_HIGH;
      pEm->Be_flg |= BE_JTG_LOW;
      pFp->Jump_flg = 0;
      pFp->House_flg = 0;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      break;
    case 1:
      Add_speedXZ(pEm, 0);
      if (pEm->Sca_info & 1) {
        pEm->Routine_2 = (Rnd() & 0x1f) == 0 ? 2 : 3;
        pFp->Area_keep = Rnd_area();
        if (pEm->Routine_2 == 2) {
          pEm->Timer1 = 90;
          SET_MOTION(pEm, EM20_MOT_STAND, 0, 15, 0);
        }
      }
      break;
    case 2:
      if (--pEm->Timer1 == 0) {
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, EM20_MOT_WALK, 0, 15, 0);
      }
      break;
    case 3:
      ck = (uchar)Root_ck(pEm, 0, pFp->Area_keep, 1);
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Add_speedXZ(pEm, 0);
      if (!(pEm->Sca_info & 1)) {
        pEm->Routine_2 = 1;
      }
      break;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Dog_rot_neck(pEm);
  if (!pFp->Blood && !(Rnd() & 0x3f)) {
    pFp->Blood = em20_time_tbl00[Rnd() & 7];
  }
  Set_blood(pEm, 4, 6);
  return ck;
}

static void Em20_Move_walk(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong ck;

  ck = Em20_rndwalk(pEm, Kan, Seq);
  if (PL->nFloor == pEm->nFloor) {
    if (pEm->L_pl < 4000 || ck == 1 || (G.Room_enemy_flg & ROOM_EM20_ATTACK)) {
      pEm->Routine_1 = EM20_MV_APPROACH;
      SET_ROUTINE_2_3(pEm, 0, 0);
    } else if (G.Room_player_flg & ROOM_PL_SHOT) {
      pEm->Routine_1 = EM20_MV_RUN;
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
  }
  Ck_Died(pEm);
}

static void Em20_Move_yori(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;
  VECTOR targ;
  short dir;

  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pEm->Spd_x = 30;
    pEm->Spd_z = 0;
    pEm->Neck_flg &= ~NECK_NO_YAW;
    pEm->Timer2 = 0;
    EM20_FP(pEm)->Jump_flg = 0;
    EM20_FP(pEm)->House_flg = 0;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    pEm->Be_flg &= ~BE_JTG_HIGH;
    pEm->Be_flg |= BE_JTG_LOW;
    EM20_FP(pEm)->Yori_fx = yori_ofs[Rnd() & 7];
    EM20_FP(pEm)->Yori_fz = yori_ofs[Rnd() & 7];
  }
  pTg = Get_target_pl(pEm);
  targ.vx = pTg->Pos_x + EM20_FP(pEm)->Yori_fx;
  targ.vy = pTg->Pos_y;
  targ.vz = pTg->Pos_z + EM20_FP(pEm)->Yori_fz;
  Root_ck(pEm, &targ, 0, 0);
  dir = Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 16);
  pEm->Cdir_y += dir;
  Add_speedXZ(pEm, 0);
  if (pEm->L_pl < 3000) {
    pEm->Timer2++;
    if (G.Room_player_flg & ROOM_PL_RUN) {
      pEm->Timer2 += 20;
    }
    if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pTg->Pos_x, pEm->Cdir_y, 128) && pEm->L_pl > 600) {
      pEm->Routine_1 = EM20_MV_ATTACK;
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
  } else {
    if (pEm->Timer2) {
      pEm->Timer2--;
    }
    if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pTg->Pos_x, pEm->Cdir_y, 128) &&
        (G.Room_player_flg & ROOM_PL_RUN)) {
      pEm->Timer2 += 20;
    }
  }
  if (pEm->Timer2 > 64 || (G.Room_player_flg & ROOM_PL_SHOT) || (G.Room_enemy_flg & ROOM_EM20_ATTACK)) {
    pEm->Routine_1 = EM20_MV_RUN;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pEm->Timer2 = 0;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Dog_rot_neck(pEm);
  if (!EM20_FP(pEm)->Blood && !(Rnd() & 0x3f)) {
    EM20_FP(pEm)->Blood = em20_time_tbl00[Rnd() & 7];
  }
  Set_blood(pEm, 4, 6);
  Ck_Floor(pEm);
  Ck_Died(pEm);
}

static void Em20_Move_run(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_run_tbl[pEm->Routine_2](pEm, Kan, Seq);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Dog_rot_neck(pEm);
  Ck_Floor(pEm);
  Ck_Died(pEm);
}

static void Em20_Mv_run00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;

  pFp = EM20_FP(pEm);
  pEm->Routine_2 = 1;
  SET_MOTION(pEm, EM20_MOT_RUN, 0, 15, 0);
  pFp->No_hit = 0;
  pFp->Jump_flg = 0;
  pFp->House_flg = 0;
  pEm->Damage_cnt &= ~DAMAGE_LOCK;
  pEm->Neck_flg &= ~NECK_NO_YAW;
  pEm->Be_flg &= ~BE_JTG_HIGH;
  pEm->Be_flg |= (BE_JTG_MID | BE_JTG_LOW);
  pFp->Dash_turn = 96;
  if (Ck_em_id(pEm, 0, 32, 0)) {
    pFp->Dash_turn = dash_turn_rnd[Rnd() & 7];
  }
  if (pFp->Outside) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    pFp->Area_keep = Rnd_area();
    pFp->No_hit = 1;
    pFp->Stay = 0;
    pEm->Timer1 = 0;
  }
}

static void Em20_Mv_run10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;
  long dir;
  ENEMY_WORK *pTg;
  long r;

  dir = 0;
  pFp = EM20_FP(pEm);
  if (Hard_flg) {
    Rate_speed_up(pEm, 40, 280);
  } else {
    Rate_speed_up(pEm, 40, 240);
  }
  if (!pFp->Fix_cnt) {
    pTg = Get_target_pl(pEm);
    pTg = pTg;
    Root_ck(pEm, (VECTOR *)&pTg->Pos_x, 0, 0);
    dir = Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, pFp->Dash_turn);
    if (pFp->Stay > 15 && !dir) {
      dir = pFp->Dash_turn;
    }
    pEm->Cdir_y += dir;
  } else if (!--pFp->Fix_cnt || (pEm->Sca_info & 1)) {
    pFp->Fix_cnt = 0;
    pFp->Em_next = 0;
  }
  Add_speedXZ(pEm, 0);
  Set_run_motion(pEm, dir);
  r = Atck_range_ck(pEm);
  if (r) {
    if (r < 0) {
      pFp->Stress += 10;
      if (r == -2) {
        pEm->Routine_1 = EM20_MV_ESCAPE;
        SET_ROUTINE_2_3(pEm, 0, 0);
        return;
      }
      if (r == -4) {
        pFp->Spin_flg = 1;
      }
    } else {
      pEm->Routine_1 = EM20_MV_ATTACK;
      SET_ROUTINE_2_3(pEm, 0, 0);
      return;
    }
  }
  if (pFp->Stress > 450) {
    if (pTg->Life > 12) {
      pFp->Stress = 0;
    }
    pFp->Spin_flg = 1;
  }
  if (pFp->Spin_flg) {
    pFp->Spin_flg = 0;
    SET_ROUTINE_2_3(pEm, 2, 0);
  }
}

static void Em20_Mv_run20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort dir;
  ENEMY_WORK *pTg;

  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    pEm->Timer0 = 0;
  }
  pTg = Get_target_pl(pEm);
  Root_ck(pEm, (VECTOR *)&pTg->Pos_x, 0, 0);
  dir = Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 96);
  Add_speedXZ(pEm, -pEm->Timer0);
  Set_run_motion(pEm, dir);
  if (pEm->Routine_3 == 1) {
    Rate_speed_down(pEm, 6, 10);
    if (pEm->Spd_x <= 10) {
      pEm->Routine_3++;
    }
  } else if (Hard_flg) {
    Rate_speed_up(pEm, 6, 280);
  } else {
    Rate_speed_up(pEm, 6, 240);
  }
  pEm->Cdir_y += dir;
  pEm->Timer0 += dir;
  if (__abs(pEm->Timer0) >= 2048 || dir == 0) {
    pEm->Routine_2 = 1;
  }
}

static void Em20_Mv_run30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;
  ENEMY_WORK *pTg;
  long ck;
  long d0;
  long d1;

  d0 = 0;
  pFp = EM20_FP(pEm);
  pTg = EM20_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  if (pFp->No_atck) {
    pFp->No_atck--;
  }
  if (Hard_flg) {
    Rate_speed_up(pEm, 40, 280);
  } else {
    Rate_speed_up(pEm, 40, 240);
  }
  ck = (uchar)Root_ck(pEm, 0, pFp->Area_keep, 1);
  d0 = Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 64);
  d1 = Goto00_ck(pEm, pTg->Pos_x, pTg->Pos_y, 128);
  if (pEm->Timer1) {
    d0 = pEm->Timer2;
    pEm->Timer1--;
  } else if (EM20_FP(pEm)->Stay > 15) {
    pEm->Timer1 = 30;
    if (d0) {
      pEm->Timer2 = -d0;
    } else {
      pEm->Timer2 = -(d1 >> 1);
    }
  }
  pEm->Cdir_y += d0;
  Add_speedXZ(pEm, 0);
  Set_run_motion(pEm, d0);
  if (pEm->Routine_3 == 0 ||
      (ck == 1 && (long)SquareRoot0((pEm->Pos_x - pEm->Dest_x) * (pEm->Pos_x - pEm->Dest_x) +
                                    (pEm->Pos_z - pEm->Dest_z) * (pEm->Pos_z - pEm->Dest_z)) < 1000)) {
    pEm->Routine_3 = 1;
    ck = pFp->Area_keep;
    pFp->Area_keep = Rnd_area();
    if (ck == pFp->Area_keep) {
      pFp->Area_keep++;
    }
    pFp->Area_keep %= *(short *)G.pRoom->pBlock;
  }
  if (!pFp->No_atck && (Atck_range_ck(pEm) || !d1)) {
    pEm->Routine_1 = EM20_MV_ATTACK;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pFp->No_atck = em20_time_tbl02[Rnd() & 7] + 30;
    return;
  }
}

static void Em20_Move_atck(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_atck_tbl[pEm->Routine_2](pEm, Kan, Seq);
  Dog_rot_neck(pEm);
  Em20_pl_blood = 1;
  Set_blood(pEm, 4, 0);
}

static void Em20_Mv_atck00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    Jump_set(pEm, 65, -280);
    pEm->Neck_flg |= NECK_NO_YAW;
    if (pEm->Move_no == EM20_MOT_RUN_TURN_R) {
      pEm->Cdir_y -= 32;
    } else if (pEm->Move_no == EM20_MOT_RUN_TURN_L) {
      pEm->Cdir_y += 32;
    }
  }
  Add_speedXZ(pEm, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  if (--pEm->Timer0 == 0) {
    SET_ROUTINE_2_3(pEm, 1, 0);
    pEm->Spd_x = 280;
    EM20_FP(pEm)->Jump_flg = 1;
    EM20_FP(pEm)->Bang_ok = 1;
    pEm->Be_flg |= BE_JTG_HIGH;
    pEm->Be_flg &= ~BE_JTG_LOW;
    Snd_se_enem(EM20_SE_JUMP, pEm);
    G.Room_enemy_flg |= ROOM_EM20_ATTACK;
  }
}

static void Jump_set(ENEMY_WORK *pEm, long spd_x, long spd_y) {
  pEm->Spd_x = spd_x;
  pEm->Spd_y = spd_y;
  pEm->Timer0 = 8;
  SET_MOTION(pEm, EM20_MOT_JUMP, 0, 7, 0);
  pEm->Be_flg &= ~BE_JTG_HIGH;
  pEm->Be_flg |= BE_JTG_LOW;
  EM20_FP(pEm)->Hit_type = 0;
  EM20_FP(pEm)->Blood = 0;
}

static void Em20_Mv_atck10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long ck;
  EM20_FREE *pFp;

  pFp = EM20_FP(pEm);
  ck = Em20_Mv_jump10(pEm, Kan, Seq);
  if (ck > 0) {
    Rumble_pulse(5, 0);
    Rumble_set(5, 200, 0);
    return;
  }
  if (ck < 0) {
    if (pFp->Hit_type == 2) {
      pEm->Routine_1 = EM20_MV_KILL;
      SET_ROUTINE_2_3(pEm, 0, 0);
    } else {
      SET_ROUTINE_2_3(pEm, 2, 0);
      SET_MOTION(pEm, EM20_MOT_JUMP_LAND, 0, 15, 0);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
      pFp->Stress += 20;
      pFp->Bang_ok = 0;
    }
    return;
  }
}

static long Em20_Mv_jump10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long d0;

  d0 = 0;
  Add_speedXYZ(pEm, 0, 0);
  pEm->Spd_y += 40;
  if (Atck_hit_ck(pEm) == 1) {
    d0 = 1;
  }
  if (pEm->Spd_y >= 0 && !d0) {
    d0 = -1;
  } else if (pEm->Move_cnt) {
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  }
  return d0;
}

static void Em20_Mv_atck20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (Em20_Mv_jump20(pEm, Kan, Seq)) {
    pEm->Routine_1 = EM20_MV_RUN;
    SET_ROUTINE_2_3(pEm, 0, 0);
    EM20_FP(pEm)->Fix_cnt = 0;
    EM20_FP(pEm)->Hit_type = 0;
  }
}

static long Em20_Mv_jump20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp = EM20_FP(pEm);

  if (pEm->Routine_3 == 0) {
    Add_speedXYZ(pEm, 0, 0);
    pEm->Spd_y += 40;
    if (pEm->Pos_y >= pEm->Ground) {
      pEm->Routine_3 = 1;
      pEm->Pos_y = pEm->Ground;
      EM20_FP(pEm)->Jump_flg = 0;
      pEm->Be_flg &= ~BE_JTG_HIGH;
      pEm->Be_flg |= BE_JTG_LOW;
      Snd_se_enem(EM20_SE_LAND, pEm);
    }
    if (pEm->Move_cnt != 8) {
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
    }
  } else {
    Add_speedXZ(pEm, 0);
    if (Hard_flg) {
      Rate_speed_down(pEm, 64, 280);
    } else {
      Rate_speed_down(pEm, 64, 240);
    }
    if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
      return 1;
    }
  }
  return 0;
}

static void Em20_Mv_atck30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp = EM20_FP(pEm);

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      SET_MOTION(pEm, EM20_MOT_BOUNCE_OFF, 0, 15, 0);
      pEm->Spd_x >>= 2;
      pEm->Timer0 = 0;
      pFp->Hit_type = 0;
      pFp->Blood = 4;
    case 1:
      Add_speedXYZ(pEm, 0x800, 0);
      pEm->Spd_y += 40;
      if (pEm->Pos_y >= pEm->Ground) {
        pEm->Routine_3 = 2;
        pEm->Pos_y = pEm->Ground;
        EM20_FP(pEm)->Jump_flg = 0;
        pEm->Be_flg &= ~BE_JTG_HIGH;
        pEm->Be_flg |= BE_JTG_LOW;
        Snd_se_enem(EM20_SE_LAND, pEm);
      }
      if (pEm->Move_cnt < 17) {
        (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
      } else {
        pEm->Spd_x = 0;
      }
      break;
    case 2:
      if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
        pEm->Routine_1 = EM20_MV_RUN;
        SET_ROUTINE_2_3(pEm, 0, 0);
        pFp->Fix_cnt = em20_time_tbl00[Rnd() & 7];
      }
      break;
  }
  if (pEm->Timer0 < 0x800) {
    pEm->Cdir_y += 0x80;
    pEm->Timer0 += 0x80;
  }
}

static void Em20_Move_sleep(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_sleep_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

static void Em20_Mv_sleep00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  ulong range;

  pPl = EM20_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  range = (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_RUN) ? 5000 : 3500;
  if (pEm->L_pl <= range) {
    pEm->Routine_2 = 2;
    SET_MOTION(pEm, EM20_MOT_WAKE_UP, 0, 15, 0);
  } else if ((G.Room_player_flg & ROOM_PL_SHOT) || (G.Room_enemy_flg & ROOM_EM20_ATTACK)) {
    if (!(G.Room_enemy_flg & ROOM_EM20_WAKE)) {
      pEm->Routine_2 = 2;
      SET_MOTION(pEm, EM20_MOT_WAKE_UP, 0, 15, 0);
      G.Room_enemy_flg |= ROOM_EM20_WAKE;
    } else {
      pEm->Timer0 = em20_time_tbl02[Rnd() & 7];
      pEm->Routine_2 = 1;
    }
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
}

static void Em20_Mv_sleep10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!--pEm->Timer0) {
    pEm->Routine_2 = 2;
    SET_MOTION(pEm, EM20_MOT_WAKE_UP, 0, 15, 0);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
}

static void Em20_Mv_sleep20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
    pEm->Be_flg |= BE_JTG_MID;
    pEm->Type &= ~TYPE_NO_TARGET;
    SET_ROUTINE_2_3(pEm, 3, 0);
  }
}

static void Em20_Mv_sleep30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;

  pTg = EM20_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    pEm->Timer0 = em20_time_tbl01[Rnd() & 7];
    SET_MOTION(pEm, EM20_MOT_STAND, 0, 31, 0);
  }
  if (--pEm->Timer0 == 0) {
    SET_MOTION(pEm, EM20_MOT_WALK, 0, 15, 0);
    pEm->Routine_1 = EM20_MV_APPROACH;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
  Dog_rot_neck(pEm);
}

static void Em20_Move_ikaku(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    SET_MOTION(pEm, EM20_MOT_CROUCH, 0, 3, 0);
    pEm->Neck_flg &= ~NECK_NO_YAW;
    EM20_FP(pEm)->Blood = 32;
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
    if (pEm->Move_no != EM20_MOT_CROUCH_GROWL) {
      *(ulong *)&pEm->Move_no = Swap32((pEm->Move_no + 1) + 0x30000);
      if (pEm->Move_no == EM20_MOT_CROUCH_GROWL) {
        Snd_se_enem(EM20_SE_GROWL, pEm);
      }
    } else {
      SET_ROUTINE(pEm, RT_MOVE, EM20_MV_RUN, 0, 0);
    }
  }
  Dog_rot_neck(pEm);
  Set_blood(pEm, 4, 6);
}

static void Em20_Move_back(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;

  pTg = EM20_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pEm->Spd_x = 50;
    SET_MOTION(pEm, EM20_MOT_BACK_OFF, 0, 3, 0);
    pEm->Neck_flg &= ~NECK_NO_YAW;
  }
  if (pEm->Move_cnt < 15) {
    if (pEm->Move_cnt > 7) {
      Rate_speed_down(pEm, 32, 30);
    }
    Add_speedXZ(pEm, 0x800);
    Goto00(pEm, pTg->Pos_x, pTg->Pos_z, 64);
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
    SET_ROUTINE(pEm, RT_MOVE, EM20_MV_RUN, 0, 0);
  }
  Dog_rot_neck(pEm);
}

static void Em20_Move_critical(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Em20_Mv_critical00(pEm, Kan, Seq);
  } else {
    Em20_Mv_critical10(pEm, Kan, Seq);
  }
}

static void Em20_Mv_critical00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;
  EM20_FREE *pFp;
  PARTS_W *pP_ptr;
  uchar adj;
  ulong i;

  pPl = PL;
  pFp = EM20_FP(pEm);
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    pFp->Em_next = 0;
    pEm->Spd_x = 0;
    pEm->Timer2 = 12;
    SET_MOTION(pEm, EM20_MOT_MAUL, 0, 31, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
    pFp->Blood = 0;
    pPl->pEnemy_ptr = pEm;
    Set_base_pos(pPl, Kan, Seq, 0);
    SET_ROUTINE(pPl, RT_EM_DIE, 0, 0, 0);
    pPl->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
    pPl->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
    pPl->Damage_cnt |= DAMAGE_LOCK;
    pPl->Cdir_y = pEm->Cdir_y + 0x800;
    adj = 0;
    if (G.System_flg & 0x800) {
      adj = 15;
    }
    Rumble_ramp(30, 50, 150, 0);
    Rumble_set(8, 250, 30 - adj);
    Rumble_pulse(5, 50 - adj);
    Rumble_set(60, 120, 50 - adj);
    Rumble_pulse(5, 70 - adj);
    Rumble_pulse(5, 85 - adj);
    Rumble_pulse(20, 100 - adj);
    Rumble_ramp(8, 100, 250, 113 - adj);
    Rumble_ramp(60, 250, 0, 121 - adj);
  } else {
    Set_base_pos(pPl, Kan, Seq, 0);
    Null_pos_set(pEm, Kan, Seq, 0);
    if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(32))) {
      SET_ROUTINE_2_3(pEm, 1, 0);
      SET_MOTION(pEm, 24, 0, 31, 0);
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
      EM20_FP(pEm)->Blood = 0;
      return;
    }
    if (pEm->Move_cnt == 98) {
      pFp->Blood = 18;
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Be_flg |= PARTS_COLOR_CH;
      COLOR_CH_FP(pP_ptr)->Color1 = 96;
      COLOR_CH_FP(pP_ptr)->Color2 = 0x101010;
    }
    if (pEm->Move_cnt == 102) {
      for (i = 0; i < 4; i++) {
        pP_ptr = &PL->pSin_parts_ptr[pl_chi_parts[i]];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 96;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x101010;
      }
    }
  }
  if (pEm->Timer2 == 0 || (pPl->Id & 1)) {
    if (!pFp->Em_next) {
      pFp->Em_next = 1;
      G.System_flg |= SYS_EM_KILL;
      G.System_flg |= SYS_PL_DEAD;
      G.Room_enemy_flg |= ROOM_EM20_PL_DIED;
    }
    Add_speedXYZ(pEm, 0, 0);
    pEm->Spd_y += 40;
    if (pEm->Pos_y >= pEm->Ground) {
      pEm->Pos_y = pEm->Ground;
      pEm->Spd_y = 0;
      EM20_FP(pEm)->Jump_flg = 0;
    }
    if (pPl->Id & 1) {
      pEm->Timer2--;
    }
  } else {
    pEm->Timer2--;
  }
  Set_blood(pEm, 4, 0);
  Set_blood(pEm, 8, 4);
  Set_blood(pEm, 8, 4);
  Em_seq_sound(pEm);
}

static void Em20_Mv_critical10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong eos;

  if (pEm->Routine_3 == 0) {
    Spd_get(pEm, Kan, Seq, 0);
    eos = Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
    Add_speedXZ(pEm, 0);
    if (eos) {
      pEm->Routine_3 = 1;
      pEm->Timer0 = 2;
      SET_MOTION(pEm, 25, 0, 31, 0);
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
    }
  } else {
    Spd_get(pEm, Kan, Seq, 0);
    eos = Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
    if (eos && --pEm->Timer0 == 0) {
      pEm->Routine_1 = EM20_MV_EAT;
      SET_ROUTINE_2_3(pEm, 0, 0);
    }
  }
  Em_seq_sound(pEm);
}

static void Em20_Move_escape(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  long d_tmp;
  EM20_FREE *pFp;
  ENEMY_WORK *pTg;

  pFp = EM20_FP(pEm);
  if (pEm->Routine_2 == 0) {
    pEm->Routine_2 = 1;
    pFp->Area_keep = Rnd_area();
    pEm->Timer0 = em20_time_tbl01[Rnd() & 7] + 30;
    pFp->Stress += 300;
  }
  pTg = Get_target_pl(pEm);
  Root_ck(pEm, 0, pFp->Area_keep, 1);
  d_tmp = Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, pFp->Dash_turn);
  pEm->Cdir_y += d_tmp;
  Add_speedXZ(pEm, 0);
  if (--pEm->Timer0 == 0) {
    pEm->Routine_1 = EM20_MV_RUN;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pFp->Fix_cnt = 0;
  }
  Set_run_motion(pEm, d_tmp);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Dog_rot_neck(pEm);
  Ck_Floor(pEm);
}

static void Em20_Move_floorout(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    pEm->Routine_2 = 1;
    pEm->Timer0 = 60;
    SET_MOTION(pEm, EM20_MOT_STAND, 0, 15, 0);
  }
  if (!--pEm->Timer0) {
    pEm->Routine_1 = EM20_MV_WALK;
    SET_ROUTINE_2_3(pEm, 0, 0);
    SET_MOTION(pEm, EM20_MOT_WALK, 0, 15, 0);
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Dog_rot_neck(pEm);
}

static void Em20_Move_walk2(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em20_rndwalk(pEm, Kan, Seq);
  if (PL->nFloor == pEm->nFloor &&
      (pEm->L_pl < 4000 || (G.Room_enemy_flg & ROOM_EM20_ATTACK) || (G.Room_player_flg & ROOM_PL_SHOT))) {
    pEm->Routine_1 = EM20_MV_RUN;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

static void Em20_Move_died(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pTg;

  pTg = G.pEnemy[1];
  if (!(G.Status_flg & STAT_SUB_PLAYER) || pTg->Life != 0) {
    pTg = PL;
  }
  switch (pEm->Routine_2) {
    case 0:
      pEm->Routine_2 = 1;
      pEm->Spd_x = 30;
      pEm->Spd_z = 0;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      EM20_FP(pEm)->Jump_flg = 0;
      EM20_FP(pEm)->House_flg = 0;
      *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 0x3f) << 8) + ((15 << 16) + EM20_MOT_WALK));
    case 1:
      Root_ck(pEm, (VECTOR *)&pTg->Pos_x, 0, 0);
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 16);
      Add_speedXZ(pEm, 0);
      if ((!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pTg->Pos_x, pEm->Cdir_y, 256) && pEm->L_pl < 2500) ||
          pEm->At_em_no != 0xff) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, EM20_MOT_STAND, 0, 15, 0);
      }
      break;
    case 2:
      break;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  Dog_rot_neck(pEm);
}

static void Em20_Move_eat(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Em20_mv_eat00(pEm, Kan, Seq);
  } else {
    Em20_Mv_sleep30(pEm, Kan, Seq);
  }
}

static void Em20_mv_eat00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong chr_type;
  ulong range;
  ENEMY_WORK *pPl;

  pPl = PL;
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      EM20_FP(pEm)->Jump_flg = 0;
      EM20_FP(pEm)->House_flg = 0;
      *(ulong *)&pEm->Move_no = Swap32(((Rnd() & 0x3f) << 8) + ((31 << 16) + EM20_MOT_EAT));
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
      break;
    case 1:
      if (PL->Life < 0) {
        break;
      }
      range = (pPl->Routine_0 == RT_MOVE && pPl->Routine_1 == PL_MV_RUN) ? 5000 : 3500;
      if (pEm->L_pl <= range) {
        SET_ROUTINE_2_3(pEm, 1, 0);
      } else if (G.Room_player_flg & ROOM_PL_SHOT) {
        if (!(G.Room_enemy_flg & ROOM_EM20_WAKE)) {
          SET_ROUTINE_2_3(pEm, 1, 0);
          G.Room_enemy_flg |= ROOM_EM20_WAKE;
        } else {
          pEm->Routine_3 = 2;
          pEm->Timer0 = em20_time_tbl02[Rnd() & 7];
        }
      }
      break;
    case 2:
      if (--pEm->Timer0 == 0) {
        SET_ROUTINE_2_3(pEm, 1, 0);
      }
      break;
  }
  chr_type = Get_le32(pEm->pNow_seq);
  if (chr_type & EM20_SEQ_BLOOD) {
    EM20_FP(pEm)->Blood = 1;
    Set_blood(pEm, 4, 0);
    if ((chr_type & EM20_SEQ_BLOOD_HEAVY) && !(Rnd() & 3)) {
      EM20_FP(pEm)->Blood = 1;
      Set_blood(pEm, 4, (Rnd() & 1) + 1);
    }
  }
  Em_seq_sound(pEm);
  Spd_get(pEm, Kan, Seq, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(32));
  Add_speedXZ(pEm, 0);
}

static void Em20_Move_house(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    Em20_mv_house00(pEm, Kan, Seq);
  } else {
    Em20_mv_house10(pEm, Kan, Seq);
  }
  Dog_rot_neck(pEm);
}

static void Em20_mv_house00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      *(ulong *)&pEm->Move_no = Swap32(house_mot_rnd[Rnd() & 7] + 0xf0000);
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
      pEm->Timer2 = (Rnd() & 3) + 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
        if (--pEm->Timer2 == 0) {
          SET_ROUTINE_2_3(pEm, 1, 0);
        } else {
          *(ulong *)&pEm->Move_no = Swap32(house_mot_rnd[Rnd() & 7] + 0xf0000);
        }
      }
      if (pEm->Move_no == EM20_MOT_BARK) {
        Add_speedXZ(pEm, 0);
      }
      break;
  }
  Em_seq_sound(pEm);
}

static void Em20_mv_house10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      if (Hard_flg) {
        pEm->Spd_x = 280;
      } else {
        pEm->Spd_x = 240;
      }
      pEm->Timer0 = em20_time_tbl01[Rnd() & 7];
      pEm->Timer1 = (Rnd() & 1) ? 127 : -127;
      if (Rnd() & 1) {
        pEm->Timer1 = -pEm->Timer1;
      }
      SET_MOTION(pEm, EM20_MOT_RUN, 0, 15, 0);
    case 1:
      pEm->Cdir_y += pEm->Timer1;
      if (--pEm->Timer0 == 0) {
        pEm->Routine_3 = 2;
      }
      break;
    case 2:
      pEm->Cdir_y += pEm->Timer1;
      pEm->Cdir_y &= 0xfff;
      if ((ushort)(pEm->Cdir_y - 1920) <= 256) {
        if ((1 << (Rnd() & 0xf)) & 0x1b68) {
          pEm->Routine_1 = EM20_MV_BODY_ATTACK;
          SET_ROUTINE_2_3(pEm, 0, 1);
        } else {
          pEm->Routine_3 = 3;
          pEm->Timer1 = 0;
        }
      }
      break;
    case 3:
      if (pEm->Sca_info & 1) {
        SET_ROUTINE_2_3(pEm, 0, 0);
      }
      break;
  }
  Add_speedXZ(pEm, 0);
  Set_run_motion(pEm, pEm->Timer1);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
}

static void Em20_Move_rush(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_rush_tbl[pEm->Routine_2](pEm, Kan, Seq);
  Dog_rot_neck(pEm);
}

static void Em20_Mv_rush00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_3) {
    case 0:
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg |= NECK_NO_YAW;
      EM20_FP(pEm)->Jump_flg = 0;
      EM20_FP(pEm)->House_flg = 0;
      break;
    case 1:
      pEm->Routine_3 = 2;
      Jump_set(pEm, 65, -320);
      pEm->Neck_flg &= ~NECK_NO_YAW;
    case 2:
      Add_speedXZ(pEm, 0);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      if (--pEm->Timer0 == 0) {
        SET_ROUTINE_2_3(pEm, 1, 0);
        pEm->Spd_x = 280;
        EM20_FP(pEm)->Jump_flg = 1;
        Snd_se_enem(EM20_SE_JUMP, pEm);
      }
      break;
  }
}

static void Em20_Mv_rush10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FP(pEm)->No_hit = 1;
  if (Em20_Mv_jump10(pEm, Kan, Seq) < 0) {
    SET_ROUTINE_2_3(pEm, 2, 0);
    SET_MOTION(pEm, EM20_MOT_JUMP_LAND, 0, 15, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
}

static void Em20_Mv_rush20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (Em20_Mv_jump20(pEm, Kan, Seq)) {
    pEm->Routine_1 = EM20_MV_RUN;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    EM20_FP(pEm)->Fix_cnt = 0;
    EM20_FP(pEm)->No_hit = 0;
  }
}

static void Em20_Move_bodyatck(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_bodyatck_tbl[pEm->Routine_2](pEm, Kan, Seq);
  Dog_rot_neck(pEm);
}

static void Em20_Mv_bodyatck10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FP(pEm)->No_hit = 1;
  if (Em20_Mv_jump10(pEm, Kan, Seq) < 0) {
    SET_ROUTINE_2_3(pEm, 2, 0);
    SET_MOTION(pEm, EM20_MOT_JUMP_LAND, 0, 15, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
  }
  if (pEm->Sca_info & 1) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    SET_MOTION(pEm, EM20_MOT_BOUNCE_OFF, 0, 15, 0);
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
    pEm->Spd_x = -(pEm->Spd_x >> 1);
    pEm->Timer0 = 0;
    pEm->Sce_free0 = EM20_SCE_BOUNCED_OFF;
  }
}

static void Em20_Mv_bodyatck20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (Em20_Mv_jump20(pEm, Kan, Seq)) {
    pEm->Routine_1 = EM20_MV_HOUSE;
    SET_ROUTINE_2_3(pEm, 1, 0);
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
  }
}

static void Em20_Mv_bodyatck30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_3 == 0) {
    Add_speedXYZ(pEm, 0x800, 0);
    pEm->Spd_y += 40;
    if (pEm->Pos_y >= pEm->Ground) {
      pEm->Routine_3 = 1;
      pEm->Pos_y = pEm->Ground;
      EM20_FP(pEm)->Jump_flg = 0;
      pEm->Be_flg &= ~BE_JTG_HIGH;
      pEm->Be_flg |= BE_JTG_LOW;
      Snd_se_enem(EM20_SE_LAND, pEm);
    }
    if (pEm->Move_cnt < 17) {
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(16));
    } else {
      pEm->Spd_x = 0;
    }
  } else if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(16))) {
    pEm->Routine_1 = EM20_MV_HOUSE;
    SET_ROUTINE_2_3(pEm, 1, 0);
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
  }
  if (pEm->Timer0 < 1024) {
    pEm->Cdir_y += 256;
    pEm->Timer0 += 256;
  }
}

static void Em20_Move_jumpin(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  move_jumpin_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

static void Em20_Mv_jumpin00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Dir;

  if (!(pEm->Routine_3 & 0xf)) {
    Dir = pEm->Routine_3 >> 4;
    pEm->Routine_3 = 1;
    Jump_set(pEm, 65, -320);
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg &= ~NECK_NO_YAW;
    pEm->Be_flg |= BE_NO_SCA;
    EM20_FP(pEm)->Outside = 0;
  }
  Add_speedXZ(pEm, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  if (--pEm->Timer0 == 0) {
    SET_ROUTINE_2_3(pEm, 1, 0);
    pEm->Spd_x = 280;
    EM20_FP(pEm)->Jump_flg = 1;
    Snd_se_enem(EM20_SE_JUMP, pEm);
  }
}

static void Em20_Mv_jumpin20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl = PL;

  if (pEm->Pos_y >= pEm->Pos_y + pEm->Atd[0].Ofs_y) {
    pEm->Be_flg &= ~BE_NO_SCA;
  }
  if (Em20_Mv_jump20(pEm, Kan, Seq)) {
    pEm->Routine_1 = EM20_MV_RUN;
    SET_ROUTINE_2_3(pEm, 0, 0);
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    EM20_FP(pEm)->Fix_cnt = 0;
    EM20_FP(pEm)->No_hit = 0;
    pEm->nFloor = PL->nFloor;
  }
}

static void Em20_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!(EM20_FP(pEm)->Combo_flg & EM20_COMBO_HIT)) {
    em20_dmg_tbl[pEm->Routine_1 - 1](pEm, Kan, Seq);
  } else {
    Em20_Dmg_combo(pEm, Kan, Seq);
  }
}

static void Em20_Dmg_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  dmg_nml_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

static void Em20_Dmg_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;

  pFp = EM20_FP(pEm);
  pEm->Timer0 = (PL->Cdir_y & 0xfff) - (pEm->Cdir_y & 0xfff);
  pEm->Timer0 += dir_hosei[Rnd() & 7];
  pEm->Neck_flg |= NECK_NO_YAW;
  pEm->Type &= ~TYPE_NO_TARGET;
  if (pEm->Routine_0 == RT_DAMAGE) {
    Snd_se_enem(EM20_SE_HURT, pEm);
  }
  if (pFp->Combo_flg && !pFp->House_flg) {
    pFp->Combo_flg |= EM20_COMBO_HIT;
    Em20_Dmg_combo00(pEm, Kan, Seq);
  } else {
    if (pFp->Jump_flg) {
      SET_ROUTINE_2_3(pEm, 1, 0);
      pEm->Spd_x >>= 1;
    } else {
      SET_ROUTINE_2_3(pEm, 2, 0);
      if (Hard_flg) {
        pEm->Spd_x = 280;
      } else {
        pEm->Spd_x = 240;
      }
      Set_dmghit(pEm, 0);
    }
    pFp->Em_next = 0;
    EM20_FP(pEm)->Combo_flg = 1;
    SET_MOTION(pEm, EM20_MOT_KNOCKED_DOWN, 0, 7, 0);
    pEm->Timer1 = 512;
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
    pFp->Blood = 1;
    Set_blood(pEm, 0, 0);
  }
}

static void Em20_Dmg_nml10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;

  pFp = EM20_FP(pEm);
  Add_speedXYZ(pEm, pEm->Timer0, 0);
  pEm->Spd_y += 40;
  if (pEm->Pos_y >= pEm->Ground) {
    pEm->Pos_y = pEm->Ground;
    pEm->Timer1 = 512;
    pFp->Jump_flg = 0;
    pFp->Em_next = 1;
    Set_dmghit(pEm, 0);
    if (((1 << (Rnd() & 0xf)) & 0x404) && !(pFp->Combo_flg & EM20_COMBO_HIT) && pEm->Life >= 0 && !pFp->House_flg) {
      Snd_se_enem(EM20_SE_LAND, pEm);
      SET_ROUTINE_2_3(pEm, 3, 0);
    } else {
      Snd_se_enem(EM20_SE_FALL, pEm);
      SET_ROUTINE_2_3(pEm, 2, 0);
    }
  }
  if (pEm->Move_cnt != 3) {
    (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
  }
}

static void Em20_Dmg_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = EM20_FP(pEm)->Target_pl ? G.pEnemy[1] : PL;
  if (!EM20_FP(pEm)->Em_next) {
    Add_speedXZ(pEm, pEm->Timer0);
    Rate_speed_down(pEm, 10, 0);
  }
  if (Joint_move(pEm, Kan, Seq, pEm->Timer1)) {
    switch (pEm->Routine_3) {
      case 0:
        pEm->Routine_3 = 1;
        EM20_FP(pEm)->Combo_flg &= EM20_COMBO_HIT | EM20_COMBO_SLIDE;
        EM20_FP(pEm)->Combo_flg |= 2;
        *(ulong *)&pEm->Move_no = Swap32((pEm->Hokan_flg << 16) + EM20_MOT_KNOCKDOWN_SLIDE);
        break;
      case 1:
        pEm->Routine_3 = 2;
        SET_MOTION(pEm, EM20_MOT_GET_UP, 0, 15, 0);
        pEm->Timer1 = 256;
        break;
      case 2:
        Set_dmghit(pEm, 1);
        EM20_FP(pEm)->Combo_flg = 0;
        pEm->Type &= ~TYPE_NO_TARGET;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        if (EM20_FP(pEm)->House_flg) {
          SET_ROUTINE(pEm, RT_MOVE, EM20_MV_HOUSE, 1, 0);
        } else if (!Goto00_ck(pEm, pPl->Pos_x, pPl->Pos_z, 512)) {
          SET_ROUTINE(pEm, RT_MOVE, EM20_MV_THREATEN, 0, 0);
        } else {
          SET_ROUTINE(pEm, RT_MOVE, EM20_MV_BACK_OFF, 0, 0);
        }
        break;
    }
  }
}

static void Em20_Dmg_nml30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    SET_MOTION(pEm, EM20_MOT_BOUNCE_OFF, 15, 3, 0);
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(4))) {
    Set_dmghit(pEm, 1);
    EM20_FP(pEm)->Combo_flg = 0;
    SET_ROUTINE(pEm, RT_MOVE, EM20_MV_RUN, 0, 0);
  }
}

static void Em20_Dmg_nml40(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    pEm->Life = ((G.System_flg & SYS_EASY) ? Em20_life_easy_jp[Rnd() & 0xf] : Em20_life_jp[Rnd() & 0xf]) + (Rnd() & 3);
    pEm->D_life_u = pEm->D_life_c = pEm->D_life_d = 13;
    pEm->Be_flg &= ~BE_JTG_MASK;
    pEm->Damage_cnt |= DAMAGE_LOCK;
  }
}

static void Em20_Dmg_combo(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  dmg_combo_tbl[pEm->Routine_2](pEm, Kan, Seq);
  Set_blood(pEm, Rnd() & 0xf, 0);
  Set_blood(pEm, Rnd() & 0xf, 0);
  Set_blood(pEm, Rnd() & 0xf, 5);
}

static void Em20_Dmg_combo00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;

  pFp = EM20_FP(pEm);
  if (pEm->Routine_1 == ITEM_SUB_MACHINE_GUN || pEm->Routine_1 == ITEM_GATLING_GUN) {
    pFp->Blood += 3;
    if (!(Rnd() & 3)) {
      pFp->Blood++;
      Set_blood(pEm, Rnd() & 0xf, (Rnd() & 1) + 2);
    }
  } else {
    pFp->Blood = 1;
    Set_blood(pEm, 0, 0);
    Snd_se_enem(EM20_SE_HURT, pEm);
  }
  if ((pFp->Combo_flg & (EM20_COMBO_SLIDE | EM20_COMBO_STEP)) == 1) {
    if (pFp->Jump_flg) {
      SET_ROUTINE_2_3(pEm, 1, 0);
    } else {
      SET_ROUTINE_2_3(pEm, 2, 0);
    }
  } else {
    SET_ROUTINE_2_3(pEm, 3, 1);
    if (!(pFp->Combo_flg & EM20_COMBO_SLIDE)) {
      *(ulong *)&pEm->Move_no = Swap32((pEm->Hokan_flg << 16) + EM20_MOT_KNOCKDOWN_SLIDE);
      Snd_se_enem(EM20_SE_HURT, pEm);
      pFp->Combo_flg |= EM20_COMBO_SLIDE;
    }
    pEm->Timer2 = 0;
    pFp->Em_next = 1;
  }
  pEm->Timer1 = 0;
}

static void Em20_Dmg_combo10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    Add_speedXZ(pEm, pEm->Timer0 + (Rnd() << 1) - 256);
    pEm->Cdir_y += (Rnd() & 0xff) - 128;
  }
  Em20_Dmg_nml10(pEm, Kan, Seq);
}

static void Em20_Dmg_combo20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;

  pFp = EM20_FP(pEm);
  if (!pFp->Em_next) {
    Add_speedXZ(pEm, pEm->Timer0);
    Rate_speed_down(pEm, 10, 0);
    if (!pEm->Routine_3) {
      pEm->Routine_3 = 1;
      pEm->Cdir_y += (Rnd() & 0xff) - 128;
    }
  }
  if (Joint_move(pEm, Kan, Seq, pEm->Timer1)) {
    SET_ROUTINE_2_3(pEm, 3, 0);
    pFp->Combo_flg &= EM20_COMBO_HIT | EM20_COMBO_SLIDE;
    pFp->Combo_flg |= 2;
    pEm->Timer2 = 0;
    *(ulong *)&pEm->Move_no = Swap32((pEm->Hokan_flg << 16) + EM20_MOT_KNOCKDOWN_SLIDE);
  }
}

static void Em20_Dmg_combo30(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Timer2) {
    pEm->Timer2 = 1;
    if (pEm->Routine_1 != ITEM_BOWGUN) {
      pEm->Spd_x = 40;
      Add_speedXZ(pEm, pEm->Timer0);
      pEm->Cdir_y += (Rnd() & 0xff) - 128;
    }
  }
  Em20_Dmg_nml20(pEm, Kan, Seq);
  if (pEm->Routine_3 > 1) {
    EM20_FP(pEm)->Combo_flg &= 0xbf;
  }
}

static void Em20_Dmg_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;

  EM20_FP(pEm)->Blood = DMG_RANGE_FAR - DMG_RANGE(pEm->Damage_no);
  for (i = 0; i < EM20_FP(pEm)->Blood; i++) {
    Set_blood(pEm, Rnd() & 0xf, 8);
  }
  pEm->Routine_1 = ITEM_KNIFE;
  Em20_Dmg_nml(pEm, Kan, Seq);
}

static void Em20_Dmg_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong i;

  EM20_FP(pEm)->Blood = 4 - DMG_RANGE(pEm->Damage_no);
  for (i = 0; i < EM20_FP(pEm)->Blood; i++) {
    Set_blood(pEm, Rnd() & 0xf, 8);
  }
  pEm->Damage_cnt |= DAMAGE_LOCK;
  pEm->Routine_1 = ITEM_KNIFE;
  Em20_Dmg_nml(pEm, Kan, Seq);
}

static void Em20_Dmg_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong d0;

  d0 = Rnd() & 0xf;
  pEm->pSin_parts_ptr[d0].Poly_rgb = 0x3f2f;
  EM20_FP(pEm)->Blood = 1;
  Set_blood(pEm, d0, 9);
  pEm->Routine_1 = ITEM_KNIFE;
  Em20_Dmg_nml(pEm, Kan, Seq);
}

static void Em20_Dmg_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (pEm->Routine_2 == 0) {
    Em20_Dmg_nml00(pEm, Kan, Seq);
    EM20_FP(pEm)->Blood = 8;
    Set_blood(pEm, Rnd() & 0xf, 11);
    pEm->Timer3 = 0;
  }
  Em20_Dmg_nml(pEm, Kan, Seq);
  if (++pEm->Timer3 % 3 == 0) {
    Set_blood(pEm, Rnd() & 0xf, 11);
    Set_blood(pEm, Rnd() & 0xf, 11);
  }
}

static void Em20_Dmg_jump(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  dmg_jump_tbl[pEm->Routine_2](pEm, Kan, Seq);
}

static void Em20_Dmg_jump00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if ((pEm->Be_flg & (BE_JTG_HIGH | BE_JTG_MID)) && !EM20_FP(pEm)->Jump_flg) {
    EM20_FP(pEm)->Jump_flg = 1;
    pEm->Spd_y = -140;
    if (Hard_flg) {
      pEm->Spd_x = 280;
    } else {
      pEm->Spd_x = 240;
    }
  }
  Em20_Dmg_nml00(pEm, Kan, Seq);
}

static void Set_dmghit(ENEMY_WORK *pEm, ulong Type) {
  if (!Type) {
    pEm->Be_flg &= ~(BE_JTG_HIGH | BE_JTG_MID);
    pEm->Be_flg |= BE_JTG_LOW;
    pEm->Atd[0].Ofs_y = -500;
    pEm->Atd[0].At_h = 500;
  } else {
    pEm->Be_flg |= (BE_JTG_MID | BE_JTG_LOW);
    pEm->Atd[0].Ofs_y = -1000;
    pEm->Atd[0].At_h = 1000;
  }
}

static void Em20_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  em20_die_tbl[pEm->Routine_1 - 1](pEm, Kan, Seq);
}

static void Em20_Die_nml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_2) {
    die_nml_init[pEm->Routine_1 - 1](pEm, Kan, Seq);
  } else {
    die_nml_tbl[pEm->Routine_2](pEm, Kan, Seq);
  }
}

static void Em20_Die_nml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ulong tmp;

  Em_dead_flg_on(pEm);
  tmp = EM20_FP(pEm)->Combo_flg & EM20_COMBO_STEP;
  EM20_FP(pEm)->Combo_flg = 0;
  Em20_Dmg_nml00(pEm, Kan, Seq);
  if (!EM20_FP(pEm)->No_voice) {
    Snd_se_enem(EM20_SE_DIE, pEm);
  }
  if (tmp == 2) {
    pEm->Spd_x = 0;
  }
}

static void Em20_Die_nml20(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pPl;

  pPl = PL;
  if (!EM20_FP(pEm)->Em_next) {
    Add_speedXZ(pEm, pEm->Timer0);
    Rate_speed_down(pEm, 10, 0);
  }
  if (Joint_move(pEm, Kan, Seq, pEm->Timer1)) {
    if (!pEm->Routine_3) {
      pEm->Routine_3 = 1;
      *(ulong *)&pEm->Move_no = Swap32((pEm->Hokan_flg << 16) + EM20_MOT_KNOCKDOWN_SLIDE);
    } else {
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    }
  }
}

static void Em20_Die_bang(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  die_bang_tbl[pEm->Routine_2](pEm, Kan, Seq);
  Set_blood(pEm, 3, 0);
  Set_blood(pEm, 2, 0);
  Set_blood(pEm, 2, (Rnd() & 1) + 1);
}

static void Em20_Die_bang00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;

  pFp = EM20_FP(pEm);
  if (!pFp->Jump_flg || !pFp->Bang_ok || !((Rnd() & 0xf) & 0x55) || !DMG_IS_NEAR(pEm->Damage_no)) {
    pEm->Routine_1 = ITEM_KNIFE;
    Em20_Die_nml00(pEm, Kan, Seq);
    return;
  }
  Em_dead_flg_on(pEm);
  SET_ROUTINE_2_3(pEm, 1, 0);
  Set_head_bomb(pEm);
  if (!EM20_FP(pEm)->Target_pl) {
    Em20_Pl_to_dmg(0, Cdir_ck(pEm, PL));
  }
  EM20_FP(pEm)->Blood = 18;
  SET_MOTION(pEm, EM20_MOT_KNOCKED_DOWN, 0, 7, 0);
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
}

static void Set_head_bomb(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  ulong i;

  pEm->Neck_flg |= NECK_OFF;
  for (i = 0; i < 7; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[bang_parts_no[i]];
    pP_ptr->Be_flg |= PARTS_BURST;
    BOMB_FP(pP_ptr)->V0_x = pEm->Cdir_y;
    BOMB_FP(pP_ptr)->Cnt0 = 0;
    BOMB_FP(pP_ptr)->V0_z = 800;
    BOMB_FP(pP_ptr)->V0_y = -150;
    BOMB_FP(pP_ptr)->G = 10;
    BOMB_FP(pP_ptr)->Gxz = -100;
    pP_ptr->Poly_rgb = 0x101040;
  }
}

static void Em20_Die_bang10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM20_FREE *pFp;

  pFp = EM20_FP(pEm);
  Add_speedXYZ(pEm, 0, 0);
  if (pFp->Jump_flg) {
    if (pEm->Routine_3 == 0 && pEm->L_pl < 1400) {
      pEm->Spd_x = 0;
      pEm->Routine_3 = 1;
    }
    pEm->Spd_y += 40;
    if (pEm->Pos_y >= pEm->Ground) {
      pEm->Pos_y = pEm->Ground;
      pEm->Spd_y = 0;
      pFp->Jump_flg = 0;
      pEm->Routine_3 = 0;
    }
    if (pEm->Move_cnt != 3) {
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
    }
  } else if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
    if (pEm->Routine_3 == 0) {
      pEm->Routine_3 = 1;
      *(ulong *)&pEm->Move_no = Swap32((pEm->Hokan_flg << 16) + EM20_MOT_KNOCKDOWN_SLIDE);
    } else {
      SET_ROUTINE(pEm, RT_DEAD, 0, 0, 0);
    }
  }
}

static void Em20_Die_gnml(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  die_gnml_tbl[pEm->Routine_2](pEm, Kan, Seq);
  Set_blood(pEm, 3, 0);
  Set_blood(pEm, 2, 0);
  Set_blood(pEm, 2, (Rnd() & 1) + 1);
}

static void Em20_Die_gnml00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong d0;

  if (pEm->Routine_1 == ITEM_G_LAUNCHER_GRENADE && !DMG_IS_NEAR(pEm->Damage_no)) {
    Em20_Die_nml00(pEm, Kan, Seq);
  } else {
    EM20_FP(pEm)->No_voice = 1;
    Em20_Die_nml00(pEm, Kan, Seq);
    Set_head_bomb(pEm);
    if (pEm->Routine_1 == ITEM_G_LAUNCHER_GRENADE) {
      EM20_FP(pEm)->Blood = 1;
      d0 = Rnd() & 0xf;
      pP_ptr = &pEm->pSin_parts_ptr[d0];
      if (!(pP_ptr->Be_flg & PARTS_BURST)) {
        Set_blood(pEm, d0, 7);
      }
    }
    EM20_FP(pEm)->Blood = 18;
  }
}

static void Em20_Die_fire(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  Em20_Die_nml00(pEm, Kan, Seq);
  if (DMG_IS_NEAR(pEm->Damage_no) || pEm->Routine_1 == ITEM_FLAMETHROWER) {
    EM20_FP(pEm)->Blood = 6;
    for (i = 0; i < 6; i++) {
      Set_blood(pEm, Rnd() & 0xf, 7);
    }
    for (i = 0; i < 17; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Poly_rgb = 0x202020;
    }
  }
}

static void Em20_Die_H2SO4(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  Em20_Die_nml00(pEm, Kan, Seq);
  if (DMG_IS_NEAR(pEm->Damage_no)) {
    for (i = 0; i < 17; i++) {
      pP_ptr = &pEm->pSin_parts_ptr[i];
      pP_ptr->Poly_rgb = 0x3f2f;
    }
    EM20_FP(pEm)->Blood = 2;
    Set_blood(pEm, Rnd() & 7, 9);
    Set_blood(pEm, (Rnd() & 7) + 8, 10);
  }
}

static void Em20_Die_spark(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  die_spark_tbl[pEm->Routine_2](pEm, Kan, Seq);
  if (++pEm->Timer3 & 1) {
    Set_blood(pEm, Rnd() & 0xf, 11);
    Set_blood(pEm, Rnd() & 0xf, 11);
  }
}

static void Em20_Die_spark00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;

  Em20_Die_nml00(pEm, Kan, Seq);
  for (i = 0; i < 17; i++) {
    pP_ptr = &pEm->pSin_parts_ptr[i];
    pP_ptr->Poly_rgb = 0x3f203f;
  }
  EM20_FP(pEm)->Blood = 20;
  pEm->Timer3 = 0;
  Set_blood(pEm, Rnd() & 0xf, 11);
  Set_blood(pEm, Rnd() & 0xf, 12);
  Set_blood(pEm, 1, 12);
}

static void Em20_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Em20_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (!pEm->Routine_1) {
    pEm->Routine_1 = 1;
    pEm->Be_flg |= BE_NO_OBA;
  }
  Em20_Blood_move(pEm);
}

static void Em20_Blood_move(ENEMY_WORK *pEm) {
  EM20_FREE *pFp;
  KAGE_WORK *pKage;

  pKage = pEm->pKage_work;
  pFp = EM20_FP(pEm);
  switch (pFp->Kage_routine) {
    case 0:
      pFp->Kage_routine = 1;
      if (Blood_clut) {
        *(ulong *)&pKage->Prim[0].r0 &= Swap32(0xff000000);
        *(ulong *)&pKage->Prim[0].r0 |= Swap32(0xbf10bf);
        *(ulong *)&pKage->Prim[1].r0 &= Swap32(0xff000000);
        *(ulong *)&pKage->Prim[1].r0 |= Swap32(0xbf10bf);
      } else {
        *(ulong *)&pKage->Prim[0].r0 &= Swap32(0xff000000);
        *(ulong *)&pKage->Prim[0].r0 |= Swap32(0xbfbf10);
        *(ulong *)&pKage->Prim[1].r0 &= Swap32(0xff000000);
        *(ulong *)&pKage->Prim[1].r0 |= Swap32(0xbfbf10);
      }
      pEm->Timer3 = 90;
    case 1:
      pKage->Half_x += 8;
      pKage->Half_z += 8;
      if (!--pEm->Timer3) {
        pFp->Kage_routine = 2;
      }
      break;
    case 2:
      break;
  }
}

static void Pldie_Em120(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_1) {
    case 0:
      pEm->Routine_1 = 1;
      SET_MOTION(pEm, EM20_PLMOT_MAULED, 0, 31, 0);
      pEm->Neck_flg |= NECK_OFF;
      break;
    case 1:
      pEm->Cdir_y += 0x800;
      Null_pos_set(pEm, Kan, Seq, 0);
      pEm->Cdir_y -= 0x800;
      pEm->Pos_y = pEm->Ground;
      if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(32))) {
        pEm->Routine_1 = 2;
      }
      break;
  }
}

static void Dog_rot_neck(ENEMY_WORK *pEm) {
  pEm->Neck_no = 2;
  Rot_neck_em(pEm, pEm->Cdir_y);
  pEm->Neck_no = 3;
  Rot_neck_em(pEm, pEm->Cdir_y);
  pEm->Neck_no = 2;
}

static void Rate_speed_up(ENEMY_WORK *pEm, long g, long limit) {
  if (pEm->Spd_x < limit) {
    pEm->Spd_x += g;
    if (pEm->Spd_x > limit) {
      pEm->Spd_x = limit;
    }
  }
}

static void Rate_speed_down(ENEMY_WORK *pEm, long g, long limit) {
  if (pEm->Spd_x > limit) {
    pEm->Spd_x -= g;
    if (pEm->Spd_x < limit) {
      pEm->Spd_x = limit;
    }
  }
}

static void Set_run_motion(ENEMY_WORK *pEm, short d_tmp) {
  uchar t_tmp;

  t_tmp = mot_tbl[(d_tmp != 0 ? (d_tmp > 0 ? 1 : -1) : 0) + 1];
  if (pEm->Move_no != t_tmp) {
    pEm->Move_no = t_tmp;
    if (pEm->Hokan_flg < 7) {
      pEm->Hokan_flg = 15;
    }
  }
}

static long Atck_range_ck(ENEMY_WORK *pEm) {
  EM20_FREE *pFp;
  ENEMY_WORK *pTg;
  long dist;

  pFp = EM20_FP(pEm);
  pTg = pFp->Target_pl ? G.pEnemy[1] : PL;
  if (pTg->Life < 0) {
    return -2;
  }
  dist = pFp->Target_pl ? pEm->L_spl & 0x3fffffff : pEm->L_pl;
  if (dist < 4000 && pTg->nFloor == pEm->nFloor) {
    if (!Dir_pos_ck((VECTOR *)&pEm->Pos_x, (VECTOR *)&pTg->Pos_x, pEm->Cdir_y, 256)) {
      if (pTg->Damage_cnt & DAMAGE_LOCK) {
        return -4;
      }
      if (pTg->Life <= 12 && Cdir_ck(pEm, pTg) && pFp->Stress < 600) {
        return -2;
      }
      return 1;
    }
    return -1;
  }
  return 0;
}

static ulong hit_ck_main(ENEMY_WORK *pEm, long pl) {
  EM20_FREE *pFp;
  PARTS_W *pP_ptr;
  ENEMY_WORK *pTg;
  ulong Ll;
  long Dm;
  long Life;

  pFp = EM20_FP(pEm);
  pP_ptr = pEm->pSin_parts_ptr;
  pP_ptr += 4;
  pTg = pl ? G.pEnemy[1] : PL;
  Life = pTg->Life;
  Ll = Life > 12 ? 1000 : 700;
  if (pFp->Hit_type == 0) {
    if (!(pTg->Damage_cnt & DAMAGE_LOCK) && L_pos_ckXZ((VECTOR *)&pTg->Pos_x, (VECTOR *)pP_ptr->Workm.t, Ll) &&
        pEm->Pos_y > pEm->Ground - 1800 && pTg->nFloor == pEm->nFloor) {
      pFp->Stress = 0;
      if (pl == 0) {
        if (Hard_flg) {
          Dm = Pl_life_down(24, LIFE_DOWN_CAN_KILL);
        } else {
          Dm = Pl_life_down(12, LIFE_DOWN_CAN_KILL);
        }
      } else {
        if (Hard_flg) {
          Dm = Spl_life_down(pEm, 24, LIFE_DOWN_CAN_KILL);
        } else {
          Dm = Spl_life_down(pEm, 12, LIFE_DOWN_CAN_KILL);
        }
      }
      if (Dm == 2 && !Cdir_ck(pEm, pTg) && !pFp->Target_pl && pTg->Id != PL_SHERRY) {
        pFp->Hit_type = 2;
        pEm->Spd_x = 0;
        pTg->Be_flg |= (BE_NO_SCA | BE_NO_OBA);
        pTg->Damage_cnt = 0xff;
        pTg->Cdir_y = pEm->Cdir_y + 0x800;
        G.System_flg &= ~SYS_PL_DEAD;
        pEm->Damage_cnt |= DAMAGE_LOCK;
      } else {
        SET_ROUTINE_2_3(pEm, 3, 0);
        pFp->Hit_type = 1;
        if (pTg->Life >= 0) {
          Em20_Pl_to_dmg(pl, Cdir_ck(pEm, pTg));
        } else {
          Em20_Pl_to_die(pl);
          pEm->Be_flg |= BE_NO_OBA;
        }
      }
    }
  }
  return pFp->Hit_type;
}

static ulong Atck_hit_ck(ENEMY_WORK *pEm) {
  if (EM20_FP(pEm)->No_hit) {
    return 0;
  }
  if (hit_ck_main(pEm, 0)) {
    return EM20_FP(pEm)->Hit_type;
  }
  if ((G.Status_flg & STAT_SUB_PLAYER) && hit_ck_main(pEm, 1)) {
    return EM20_FP(pEm)->Hit_type;
  }
  return 0;
}

static void Set_blood(ENEMY_WORK *pEm, uchar parts, uchar type) {
  EM20_FREE *pFp;
  ENEMY_WORK *pTg;
  long dir;
  long Id;
  PARTS_W *pP_ptr;
  EM_BLOOD_TBL *tbl;
  SVECTOR Sv;

  pFp = EM20_FP(pEm);
  if (!pFp->Blood) {
    Em20_pl_blood = 0;
    return;
  }
  tbl = &blood_id_tbl[type];
  pTg = (type != 4) ? pEm : PL;
  dir = pTg->Cdir_y + ((uchar)Rnd() & (tbl->Dir * 2 - 1)) - tbl->Dir;
  pP_ptr = pTg->pSin_parts_ptr;
  pP_ptr += parts & 0x7f;
  Id = tbl->Id & 0x7f;
  if (tbl->Id & 0x80) {
    Sv.vx = 0;
    Sv.vy = 0;
    Sv.vz = 0;
    Esp_call(ESP_BIT(Id, tbl->Type, tbl->Zoom), dir, &pP_ptr->Workm, &Sv);
  } else {
    Sv.vx = pP_ptr->Workm.t[0];
    Sv.vy = pP_ptr->Workm.t[1];
    Sv.vz = pP_ptr->Workm.t[2];
    if (Id == 0 && Blood_clut && !(tbl->Type & 0x10) && !Em20_pl_blood) {
      if (PL->Life < 0) {
        Esp_call(ESP_BIT(Id, tbl->Type, tbl->Zoom), dir, &GsIDMATRIX, &Sv);
      } else {
        Esp_call(ESP_BIT(Id, tbl->Type | 0x10, tbl->Zoom), dir, &GsIDMATRIX, &Sv);
      }
    } else {
      Esp_call(ESP_BIT(Id, tbl->Type, tbl->Zoom), dir, &GsIDMATRIX, &Sv);
    }
  }
  Em20_pl_blood = 0;
  pFp->Blood--;
}

static void Em20_Pl_to_dmg(ulong pl, uchar dir) {
  ENEMY_WORK *pPl;

  pPl = pl ? G.pEnemy[1] : PL;
  pPl->Routine_0 = RT_DAMAGE;
  pPl->Routine_1 = dir + PL_DM_STAGGER;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
  pPl->Damage_cnt |= DAMAGE_LOCK;
}

static void Em20_Pl_to_die(ulong pl) {
  ENEMY_WORK *pPl;

  pPl = pl ? G.pEnemy[1] : PL;
  pPl->Routine_0 = RT_DIE;
  pPl->Routine_1 = 0;
  pPl->Routine_2 = 0;
  pPl->Routine_3 = 0;
}

static void Ck_Floor(ENEMY_WORK *pEm) {
  if (PL->nFloor != pEm->nFloor) {
    pEm->Routine_1 = EM20_MV_FLOOR_OUT;
    SET_ROUTINE_2_3(pEm, 0, 0);
    G.Room_enemy_flg &= ~ROOM_EM20_ATTACK;
  }
}

static void Ck_Died(ENEMY_WORK *pEm) {
  if (G.Room_enemy_flg & ROOM_EM20_PL_DIED) {
    pEm->Routine_1 = EM20_MV_PL_DIED;
    SET_ROUTINE_2_3(pEm, 0, 0);
  }
}

static ENEMY_WORK *Get_target_pl(ENEMY_WORK *pEm) {
  ENEMY_WORK *pTg;

  pTg = PL;
  EM20_FP(pEm)->Target_pl = 0;
  if (G.Status_flg & STAT_SUB_PLAYER) {
    if ((pEm->L_spl & 0xc0000000) == 0x40000000) {
      pTg = G.pEnemy[1];
      EM20_FP(pEm)->Target_pl = 1;
    }
    if ((pEm->L_spl & 0xc0000000) == 0x80000000 && pEm->L_pl > (pEm->L_spl & 0x3fffffff) &&
        G.pEnemy[1]->Life > 20) {
      pTg = G.pEnemy[1];
      EM20_FP(pEm)->Target_pl = 1;
    }
  }
  return pTg;
}
