#ifndef EM23_H
#define EM23_H

#include "enemy.h"

/* The alligator (enemy 0x23): types and prototypes for em23.c. */

/* ENEMY_WORK.Free as the alligator uses it. */
typedef struct EM23_FREE {
  ushort Attribute;        /* 0x00 */
  uchar Turn_cnt;          /* 0x02 */
  uchar Blood_rtn;         /* 0x03 */
  short Def_x;             /* 0x04 */
  short Def_z;             /* 0x06 */
  ulong Rno_bak;           /* 0x08 */
  char Mouse_rtn;          /* 0x0C */
  char Turn_flg;           /* 0x0D */
  uchar Gget_rtn;          /* 0x0E */
  uchar Earthquake_ctr;    /* 0x0F */
  short Mouse_ctr;         /* 0x10 */
  short Neck_ctr;          /* 0x12 */
  uchar Stumble_cnt;       /* 0x14 */
  uchar Head_rtn;          /* 0x15 */
  uchar Dm_timer;          /* 0x16 */
  uchar Dm_flg;            /* 0x17 */
  uchar Dm_rtn_type;       /* 0x18 */
  uchar Dm_eff_rtn;        /* 0x19 */
  uchar Roar_cnt;          /* 0x1A */
  uchar Rensha_cnt;        /* 0x1B */
  void (*Dm_eff_func)();   /* 0x1C */
  uchar Act_wait;          /* 0x20 */
} EM23_FREE;

#define EM23_FP(pEm) ((EM23_FREE *)&(pEm)->Free)

/* EM23_FREE.Attribute */
#define EM23_ATTR_NO_STUMBLE 0x2
#define EM23_ATTR_NECK_ON 0x4
#define EM23_ATTR_ESCAPED 0x8
#define EM23_ATTR_HIT_ENDS_FIGHT 0x10
#define EM23_ATTR_WOUNDED 0x20
#define EM23_ATTR_BLAST_CUT 0x40

/* Object model position (OBJ_MODEL_WORK.M.t). */
#define OM_POS_X(pOm) ((pOm)->M.t[0])
#define OM_POS_Y(pOm) ((pOm)->M.t[1])
#define OM_POS_Z(pOm) ((pOm)->M.t[2])

#endif
