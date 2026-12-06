#ifndef ENEMY_H
#define ENEMY_H

#include "re2.h"
#include "player.h"

/* Types and macros of the enemies and the sub players. */

/* ENEMY_WORK.Routine_0 */
#define RT_INIT 0
#define RT_MOVE 1
#define RT_DAMAGE 2
#define RT_DIE 3
#define RT_SCE 4
#define RT_EM_DAMAGE 5
#define RT_EM_DIE 6
#define RT_DEAD 7
#define RT_SPECIAL 8

/* Routine_1 in RT_DAMAGE and RT_DIE once the hit has been dealt with. */
#define DMG_HANDLED 0xff

/* Routine_0..3 and Move_no..Mplay_flg are written as one word, in file (little-endian) order. */
#define ROUTINE(r0, r1, r2, r3) ((r0) + ((r1) << 8) + ((r2) << 16) + ((r3) << 24))
#define SET_ROUTINE_W(pEm, v) (*(ulong *)&(pEm)->Routine_0 = Swap32(v))
#define SET_ROUTINE(pEm, r0, r1, r2, r3) SET_ROUTINE_W(pEm, ROUTINE(r0, r1, r2, r3))
#define SET_ROUTINE_2_3(pEm, r2, r3) (*(ushort *)&(pEm)->Routine_2 = Swap16((r2) | (r3) << 8))
#define SET_MOTION_W(pEm, v) (*(ulong *)&(pEm)->Move_no = Swap32(v))
#define SET_MOTION(pEm, no, cnt, hokan, mplay) SET_MOTION_W(pEm, ROUTINE(no, cnt, hokan, mplay))

/* Joint_move flags. */
#define JOINT_REVERSE 0x10000
#define JOINT_BLEND(n) (0x1000 / (n))

/* Motion sequence flags. */
#define SEQF_OTHER_FOOT 0x2000
#define SEQF_STEP 0x4000
#define SEQF_CUE(n) (0x10000 << (n))
#define SEQF_EM_SE 0x8000000
#define SEQF_EM_SE_FIELD 0xf8000000
#define SEQF_EM_SE_ID(n) (SEQF_EM_SE | (n) << 28)

/* ENEMY_WORK.Damage_no: three distances by three heights. */
#define DMG_RANGE(no) ((no) / 3)
#define DMG_IS_NEAR(no) ((no) <= 2)
#define DMG_RANGE_NEAR 0
#define DMG_RANGE_FAR 2
#define DMG_ZONE(no) ((no) % 3)
#define DMG_ZONE_LOW 0

/* ENEMY_WORK.Free as an array. */
typedef struct EM_FREE_W {
  uchar pad0[0x218];     /* 0x000 */
  ulong Free[12];        /* 0x218 */
} EM_FREE_W;

#define EM_FREE(pEm) (((EM_FREE_W *)(pEm))->Free)

/* Shape animation data (PARTS_W.pSa_dat_head): the weight of each shape. */
typedef struct SA_ENT {
  short Rate;            /* 0x0 */
  short Frame;           /* 0x2 */
} SA_ENT;

typedef struct SA_HEAD {
  ulong Ofs;             /* 0x0 */
  ulong Size;            /* 0x4 */
  ushort Num_hi;         /* 0x8 */
  ushort Num;            /* 0xA */
  SA_ENT Ent[9];         /* 0xC */
} SA_HEAD;

#define SA_HEAD_OF(pP) ((SA_HEAD *)(pP)->pSa_dat_head)
#define SA_RATE(pP, n) (SA_HEAD_OF(pP)->Ent[n].Rate)

/* Shape n - 3, for the mouth (kuchi) parts of Em34 and Em36. */
#define KUCHI_SA(pP, n) (*(short *)&(pP)->pSa_dat_head[n])

#define KAGE(pEm) ((pEm)->pKage_work)

/* Blood effects per weapon. */
typedef struct EM_BLOOD_TBL {
  uchar Id;              /* 0x0 */
  uchar Type;            /* 0x1 */
  ushort Dir;            /* 0x2 */
  ushort Zoom;           /* 0x4 */
} EM_BLOOD_TBL;

typedef struct WEP_BLOOD {
  uchar Num;               /* 0x0 */
  uchar Ofs_f;             /* 0x1 */
  uchar Ofs_b;             /* 0x2 */
  uchar Range;             /* 0x3 */
  uchar Id;                /* 0x4 */
  uchar Type;              /* 0x5 */
  ushort Zoom;             /* 0x6 */
} WEP_BLOOD;

typedef struct BLOOD_DATA {
  short Pos_x;             /* 0x0 */
  short Pos_y;             /* 0x2 */
  short Pos_z;             /* 0x4 */
  short Parts_no;          /* 0x6 */
} BLOOD_DATA;

/* Effect positions on the model parts. */
typedef struct DM_ESP {
  short X;                 /* 0x0 */
  short Y;                 /* 0x2 */
  short Z;                 /* 0x4 */
  short Dir_y;             /* 0x6 */
  ulong Parts;             /* 0x8 */
} DM_ESP;

typedef struct DM_ESP2 {
  short X;                 /* 0x0 */
  short Y;                 /* 0x2 */
  short Z;                 /* 0x4 */
  short Dir_y;             /* 0x6 */
  ushort Parts;            /* 0x8 */
  ushort Next_flg;         /* 0xA */
} DM_ESP2;

/* Eyeball movement. */
typedef struct MEDAMA {
  char Tate;               /* 0x00 */
  char Yoko;               /* 0x01 */
  char Tate_d;             /* 0x02 */
  char Yoko_d;             /* 0x03 */
  short Tate_mv;           /* 0x04 */
  short Yoko_mv;           /* 0x06 */
  short Tate_a;            /* 0x08 */
  short Yoko_a;            /* 0x0A */
  uchar *pMe3;             /* 0x0C */
  uchar *pMe4;             /* 0x10 */
  uchar Parts_no;          /* 0x14 */
  char T_max;              /* 0x15 */
  char T_min;              /* 0x16 */
  char Y_max;              /* 0x17 */
  char Y_min;              /* 0x18 */
} MEDAMA;

/* ENEMY_WORK.Free as Ivy uses it. */
typedef struct EM2E_FREE {
  uchar Target_pl;         /* 0x00 */
  uchar Twins_flg;         /* 0x01 */
  uchar Nomove_flg;        /* 0x02 */
  uchar Atck_type;         /* 0x03 */
  uchar Flower_flg;        /* 0x04 */
  uchar Dmg_point;         /* 0x05 */
  short Flower_rate;       /* 0x06 */
  uchar No_atck;           /* 0x08 */
  uchar No_catch;          /* 0x09 */
  uchar No_poison;         /* 0x0A */
  uchar Stick_cnt;         /* 0x0B */
  uchar Em_next;           /* 0x0C */
  uchar Hand_req;          /* 0x0D */
  uchar Hand_rest;         /* 0x0E */
  uchar Req_att;           /* 0x0F */
  short Life_half;         /* 0x10 */
  uchar Flower_r0;         /* 0x12 */
  uchar Flower_r1;         /* 0x13 */
  uchar Flower_free;       /* 0x14 */
  uchar Stay;              /* 0x15 */
  uchar Rno1_stk;          /* 0x16 */
  uchar Rno2_stk;          /* 0x17 */
  uchar Rno3_stk;          /* 0x18 */
  uchar Rev_flg;           /* 0x19 */
  uchar No_rev;            /* 0x1A */
  uchar Kage_routine;      /* 0x1B */
  ENEMY_WORK *pTg_em;      /* 0x1C */
  ushort Die_cnt;          /* 0x20 */
  uchar No_atck2[2];       /* 0x22 */
  uchar Biri_cnt;          /* 0x24 */
  uchar Sick_flg;          /* 0x25 */
  uchar Poison_type;       /* 0x26 */
  uchar No_fire;           /* 0x27 */
  uchar Catch_cnt;         /* 0x28 */
} EM2E_FREE;

#define EM2E_FP(pEm) ((EM2E_FREE *)&(pEm)->Free)

/* ENEMY_WORK.Free as em36.c uses it. */
typedef struct EM36_FREE {
  uchar R0;                /* 0x00 */
  uchar R1;                /* 0x01 */
  uchar R2;                /* 0x02 */
  char T1;                 /* 0x03 */
  short T0;                /* 0x04 */
  short T2;                /* 0x06 */
  char T3;                 /* 0x08 */
  uchar Dm_timer0;         /* 0x09 */
  uchar Dm_cnt;            /* 0x0A */
  uchar Q0_t;              /* 0x0B */
  uchar Q1_t;              /* 0x0C */
  uchar Q_timer;           /* 0x0D */
  ushort Etc_flg;          /* 0x0E */
  uchar Syoku_flg;         /* 0x10 */
  uchar Kuchi_at_timer;    /* 0x11 */
} EM36_FREE;

#define EM36_FP(pEm) ((EM36_FREE *)&(pEm)->Free)

/* Sub player ids. */
#define SPL_SHERRY 0x45
#define SPL_SHERRY2 0x4f

/* ENEMY_WORK.Free as the sub players use it. */
typedef struct SPL_FREE {
  short Dest_x;       /* 0x00 */
  short Dest_z;       /* 0x02 */
  ushort Move_flg;    /* 0x04 */
  ushort Dest_ll;     /* 0x06 */
  short Sake_dir;     /* 0x08 */
  uchar padA;         /* 0x0A */
  uchar Em_pos_flg;   /* 0x0B */
  short Sake_timer;   /* 0x0C */
  short Back_spd;     /* 0x0E */
  short pad10;        /* 0x10 */
  uchar Wait_timer;   /* 0x12 */
} SPL_FREE;

#define SPL_FP(pEm) ((SPL_FREE *)&(pEm)->Free)

/* SPL_FREE.Move_flg */
#define MOVEF_ST_POS_MASK 0x3
#define MOVEF_UNSTICK 0x1000
#define MOVEF_SEPARATED 0x2000
#define MOVEF_KEEP_FIRING 0x4000
#define MOVEF_TYPE_CHANGED 0x8000

/* Scripted moves of the sub players (Routine_1 in RT_SCE). */
#define SPL_SCE_WALK_TO 4
#define SPL_SCE_RUN_TO 5
#define SPL_SCE_IDLE 6
#define SPL_SCE_BACK_WALK 7
#define SPL_SCE_BACK_AWAY 8
#define SPL_SCE_TURN_TO 9
#define SPL_SCE_STAIRS_WALK_TO 0x12
#define SPL_SCE_NOP 0x14
#define SPL_SCE_TURN_DIR 0x15
#define SPL_SCE_WALK_UPDOWN 0x16
#define SPL_SCE_WALK_JUMP_DOWN 0x17
#define SPL_SCE_RUN_UPDOWN 0x18
#define SPL_SCE_RUN_JUMP_DOWN 0x19
#define SPL_SCE_STAIRS 0x1a

/* ENEMY_WORK.Sce_flg */
#define SCEF_PIN_FOOT0 0x1
#define SCEF_PIN_FOOT1 0x2
#define SCEF_LOOP 0x4
#define SCEF_DOUBLE_SPEED 0x8
#define SCEF_HALF_SPEED 0x10
#define SCEF_ODD_FRAME 0x20
#define SCEF_NO_BLEND 0x40
#define SCEF_REVERSE 0x80
#define SCEF_START_IN_PLACE 0x100

#define SPL_MOT_BACK_WALK 0

#endif
