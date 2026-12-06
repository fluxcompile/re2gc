#ifndef EM22_H
#define EM22_H

#include "enemy.h"

/* The licker (enemy 0x22). em24.c, the other licker, uses it too. */

#define COM_ANTI_BOW_GAS 0xa4

#define EM22_MV_IDLE 0
#define EM22_MV_CLIMB 1
#define EM22_MV_TURN 2
#define EM22_MV_CALM 4
#define EM22_MV_SEARCH 5
#define EM22_MV_BACK_OFF 6
#define EM22_MV_WALL_CRAWL 7
#define EM22_MV_TONGUE 8
#define EM22_MV_SLASH 9
#define EM22_MV_LEAP 10
#define EM22_MV_CEILING 11
#define EM22_MV_CRAWL 12
#define EM22_MV_WALL_DROP 13
#define EM22_MV_ALERT 14
#define EM22_MV_THINK 15
#define EM22_MV_SCE_CEILING_DROP 16
#define EM22_MV_SCE_FALL 17
#define EM22_MV_SCE_CRAWL 18
#define EM22_MV_APPROACH 19
#define EM22_MV_RUN 20
#define EM22_MV_CEILING_CHASE 21
#define EM22_MV_SCE_ENTRY 22
#define EM22_MV_CEILING_CUE 23

#define EM22_ATTR_JUST_HIT 0x1
#define EM22_ATTR_CROUCH 0x2
#define EM22_ATTR_MUTE 0x4
#define EM22_ATTR_TURN_XZ_DONE 0x10
#define EM22_ATTR_TURN_Y_DONE 0x20
#define EM22_ATTR_FLOOR_WALL_TURN 0x40
#define EM22_ATTR_ON_WALL 0x80
#define EM22_ATTR_SCA_SKIP 0x100
#define EM22_ATTR_LEAP_AIR 0x200

#define EM22_MOT_CRAWL 0
#define EM22_MOT_CREEP 1
#define EM22_MOT_WALK_RAISED 2
#define EM22_MOT_IDLE_CROUCHED 3
#define EM22_MOT_IDLE_RAISED 4
#define EM22_MOT_CROUCH_SLOW 5
#define EM22_MOT_CROUCH 6
#define EM22_MOT_TONGUE 7
#define EM22_MOT_FLINCH 8
#define EM22_MOT_BLOWN_BACK 9
#define EM22_MOT_BLOWN_FORWARD 10
#define EM22_MOT_DYING_ON_BACK 11

/* em22.c only; em24.c has other motions from 12 on. */
#define EM22_MOT_WALL_DROP_RIGHT 12
#define EM22_MOT_JUMP_DOWN 14
#define EM22_MOT_TURN_CORNER_OUT 16
#define EM22_MOT_TURN_CORNER_IN 17
#define EM22_MOT_DROP_OFF_CEILING 18
#define EM22_MOT_FALL_LAND 19
#define EM22_MOT_SLASH 21
#define EM22_MOT_GET_UP_FROM_BACK 22
#define EM22_MOT_FALL_ONTO_BACK 25
#define EM22_MOT_WALL_DROP_LEFT 26
#define EM22_MOT_CRAWL_SIDE 27
#define EM22_MOT_FALL_BACK 28
#define EM22_MOT_FALL_FORWARD 29
#define EM22_MOT_RUN 30
#define EM22_MOT_LEAP_START 31
#define EM22_MOT_LEAP_AIR 32
#define EM22_MOT_LEAP_LAND 33
#define EM22_MOT_KNOCKED_OFF_WALL 34

#define EM22_SE_LAND 2
#define EM22_SE_TONGUE 5
#define EM22_SE_HURT 7
#define EM22_SE_DIE 8
#define EM22_SE_LEAP_HIT 10

/* ENEMY_WORK.Free as the lickers use it. */
typedef struct EM22_FREE {
  uchar Wall_dir_new;      /* 0x00 */
  uchar Sence_lv;          /* 0x01 */
  uchar Tongue_Rno;        /* 0x02 */
  uchar Kage_Rno;          /* 0x03 */
  ushort Kage_x;           /* 0x04 */
  ushort Kage_z;           /* 0x06 */
  SCA_DATA *pSca_dat;      /* 0x08 */
  SCA_DATA *pDest_wall;    /* 0x0C */
  ENEMY_WORK *pTarget;     /* 0x10 */
  ushort Attribute;        /* 0x14 */
  uchar At_cnt;            /* 0x16 */
  uchar Wep_no;            /* 0x17 */
  uchar Wall_at;           /* 0x18 */
  uchar Wep_bak;           /* 0x19 */
  uchar Gun_area;          /* 0x1A */
  uchar Dm_eff_rtn;        /* 0x1B */
  short Dest_x;            /* 0x1C */
  short Dest_y;            /* 0x1E */
  short Dest_z;            /* 0x20 */
  short Sca_ofs;           /* 0x22 */
  void (*Dm_eff_func)();   /* 0x24 */
  uchar Sa_step;           /* 0x28 */
  char Leap_dx;            /* 0x29 */
  short Leap_dy;           /* 0x2A */
  short Leap_y0;           /* 0x2C */
} EM22_FREE;

#define EM22_FP(pEm) ((EM22_FREE *)&(pEm)->Free)

#endif
