#ifndef EM25_H
#define EM25_H

#include "enemy.h"

/* The spider (enemy 0x25): types and prototypes for em25.c. */

#define EM_SPIDER 0x25
#define EM_SPIDER_CHILD 0x26

#define EM25_MV_IDLE 0
#define EM25_MV_WALK 1
#define EM25_MV_TURN 4
#define EM25_MV_FACE 5
#define EM25_MV_ATTACK 7
#define EM25_MV_SPIT 8
#define EM25_MV_DODGE 9
#define EM25_MV_TO_WALL 10
#define EM25_MV_AVOID 11

#define EM25_WALL_INIT 0
#define EM25_WALL_CRAWL 1
#define EM25_WALL_WAIT 2
#define EM25_WALL_TURN 3
#define EM25_WALL_CLIMB 4
#define EM25_WALL_TO_CEIL 5
#define EM25_WALL_ATTACK 6
#define EM25_WALL_SPIT 7

#define EM25_MOT_IDLE 0
#define EM25_MOT_WALK_FAST 1
#define EM25_MOT_WALK 2
#define EM25_MOT_WALK_SLOW 3
#define EM25_MOT_REAR_UP 4
#define EM25_MOT_REARED 5
#define EM25_MOT_REAR_DOWN 7
#define EM25_MOT_HOP 8
#define EM25_MOT_LAND 9
#define EM25_MOT_SPIT_HIGH 10
#define EM25_MOT_SPIT 11
#define EM25_MOT_DIE_FLIP_OVER 12
#define EM25_MOT_DEAD_FLIPPED 13
#define EM25_MOT_LEAP 14

#define EM25_SE_STEP_A 0
#define EM25_SE_ATTACK_HIT 1
#define EM25_SE_SPIT 3
#define EM25_SE_LAND 5
#define EM25_SE_LAND_WATER 6
#define EM25_SE_STEP_B 8
#define EM25_SE_STEP_C 9
#define EM25_SE_STEP_WATER 10

#define EM25_SEQ_SPIT SEQF_CUE(0)
#define EM25_SEQ_FTL_DOWN SEQF_CUE(2)
#define EM25_SEQ_DOWN SEQF_CUE(3)
#define EM25_SEQ_STEP SEQF_CUE(4)

/* ENEMY_WORK.Free as the spider uses it. */
typedef struct EM25_FREE {
  short at_cnt;            /* 0x00 */
  short Flip;              /* 0x02 */
  short sch_flg;           /* 0x04 */
  short sc_timer;          /* 0x06 */
  uchar Foot_flg;          /* 0x08 */
  uchar Foot_cnt;          /* 0x09 */
  uchar Place;             /* 0x0A */
  uchar Jump_flg;          /* 0x0B */
  uchar Die_weak;          /* 0x0C */
  uchar Kage_routine;      /* 0x0D */
  short Sc_dir;            /* 0x0E */
  SCA_DATA *pWall;         /* 0x10 */
  long Down_point;         /* 0x14 */
  uchar Wall_pos;          /* 0x18 */
  uchar Em_next;           /* 0x19 */
  uchar Nowall_cnt;        /* 0x1A */
  uchar Rno1_bak;          /* 0x1B */
  uchar Rno2_bak;          /* 0x1C */
  uchar Rno3_bak;          /* 0x1D */
  uchar Cont_flg;          /* 0x1E */
  uchar Target_pl;         /* 0x1F */
  uchar Foot_se;           /* 0x20 */
  uchar No_redie;          /* 0x21 */
  char Hitline;            /* 0x22 */
  uchar Spark_cnt;         /* 0x23 */
  uchar Dmg_type;          /* 0x24 */
  uchar No_fire;           /* 0x25 */
  uchar Water_rno;         /* 0x26 */
  uchar Float_flg;         /* 0x27 */
  ENEMY_WORK *pPartner;    /* 0x28 */
  short Water_ofs_y;       /* 0x2C */
} EM25_FREE;

#define EM25_FP(pEm) ((EM25_FREE *)&(pEm)->Free)

#endif
