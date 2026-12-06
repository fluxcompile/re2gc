#ifndef RE2_H
#define RE2_H

#include "common_inline.h"
#include "prim.h"
#include "types.h"

/* Shared game types. */

#define SCE_TASK_FREE 2
#define SCE_TASK_NUM 10
#define SCE_TASK_DOOR 10
#define SCE_TASK_MAX 14

#define SCE_TYPE_ROOM 0

/* Sound (Snd_se_stad) ids. */
#define SE_BIT(bank, no, flg) ((bank) << 24 | (no) << 16 | (flg))
#define SE_ARMS 1
#define SE_ROOM 2
#define SE_ENEM 3
#define SE_CORE 4
#define SE_3D 0x1

/* Effect (Esp_call) ids. The type byte is ESP_TP(clut, var): bits 0-2
   pick the sequence, the rest the CLUT row (16 colors, 4bpp). The
   effect code adds (tp >> 3) * 64 to the Clut ID, one VRAM line per row. */
#define ESP_TP(clut, var) ((clut) << 3 | (var))
#define ESP_BIT(id, tp, mag) ((id) << 24 | (tp) << 16 | (mag))

#define ESP_BLOOD 0
#define ESP_MUZZLE 1
#define ESP_SHELL 2
#define ESP_SMOKE 3
#define ESP_EXPLOSION 4
#define ESP_FIRE 5
#define ESP_SPARK 6
#define ESP_FLARE 7
#define ESP_GORE 8
#define ESP_FLESH 9
#define ESP_POISON2 10
#define ESP_FEATHER 12
#define ESP_BUBBLE 15
#define ESP_GLASS 20
#define ESP_SPLASH 26
#define ESP_SPLASH2 28
#define ESP_POISON 29
#define ESP_G_BLOOD 31
#define ESP_BLOOD2 38
#define ESP_SHELL2 39
#define ESP_POISON3 43

/* The two RELs differ in the scenario digit of the player file names and in the load flags. */
#ifdef CLAIRE
#define PL_SCENARIO_CHAR '1'
#define LOAD_MODE 0x20
#else
#define PL_SCENARIO_CHAR '0'
#define LOAD_MODE 8
#endif

/* Event script task. */
typedef struct SCE_TASK {
  uchar Routine0;        /* 0x000 */
  uchar Status;          /* 0x001 */
  char Sub_ctr;          /* 0x002 */
  uchar Task_level;      /* 0x003 */
  char Ifel_ctr[4];      /* 0x004 */
  char Loop_ctr[4];      /* 0x008 */
  char Loop_if_class[4][4]; /* 0x00C */
  uchar *Data;           /* 0x01C */
  uchar *Lstack[4][4];   /* 0x020 */
  uchar *Lbreak[4][4];   /* 0x060 */
  short Lcnt[4][4];      /* 0x0A0 */
  ulong Stack[4][8];     /* 0x0C0 */
  ulong *pS_SP;          /* 0x140 */
  uchar *Ret_addr[4];    /* 0x144 */
  struct ENEMY_WORK *pWork; /* 0x154 */
  ulong Spd_x[6];        /* 0x158 */
  ulong R_no_bak;        /* 0x170 */
} SCE_TASK;

typedef struct SCENARIO {
  SCE_TASK Sce_task[SCE_TASK_MAX]; /* 0x0000 */
  ulong Random_base;     /* 0x1458 */
  uchar *pCScd;          /* 0x145C */
  void *pC_em;           /* 0x1460 */
  uchar pad1464[4];      /* 0x1464 */
  uchar Type;            /* 0x1468 */
  uchar Cut_old;         /* 0x1469 */
  uchar C_id;            /* 0x146A */
  uchar C_model_type;    /* 0x146B */
  uchar C_kind;          /* 0x146C */
  uchar Mizu_div_max;    /* 0x146D */
  uchar Mizu_div_ctr;    /* 0x146E */
  uchar Rbj_reset_flg;   /* 0x146F */
  uchar Se_tmp0;         /* 0x1470 */
  uchar Se_tmp1;         /* 0x1471 */
  uchar Se_vol;          /* 0x1472 */
  uchar pad1473;         /* 0x1473 */
} SCENARIO;

typedef struct ATD {
  long X;                /* 0x00 */
  long Y;                /* 0x04 */
  long Z;                /* 0x08 */
  ushort W;              /* 0x0C */
  ushort D;              /* 0x0E */
  short Ofs_x;           /* 0x10 */
  short Ofs_z;           /* 0x12 */
  short Ofs_y;           /* 0x14 */
  ushort At_w;           /* 0x16 */
  ushort At_d;           /* 0x18 */
  ushort At_h;           /* 0x1A */
  short Atw_x;           /* 0x1C */
  short Atw_z;           /* 0x1E */
} ATD;

typedef struct MATRIX {
  short m[3][3];         /* 0x00 */
  long t[3];             /* 0x14 */
} MATRIX;

typedef struct SVECTOR {
  short vx;              /* 0x0 */
  short vy;              /* 0x2 */
  short vz;              /* 0x4 */
  short pad;             /* 0x6 */
} SVECTOR;

typedef struct VECTOR {
  long vx;               /* 0x0 */
  long vy;               /* 0x4 */
  long vz;               /* 0x8 */
  long pad;              /* 0xC */
} VECTOR;

typedef struct LVECTOR {
  long vx;               /* 0x0 */
  long vy;               /* 0x4 */
  long vz;               /* 0x8 */
} LVECTOR;

typedef struct RECT {
  short x;               /* 0x0 */
  short y;               /* 0x2 */
  short w;               /* 0x4 */
  short h;               /* 0x6 */
} RECT;

/* PARTS_W.Be_flg */
#define PARTS_ON 0x1
#define PARTS_BOMB 0x8
#define PARTS_RYU 0x10
#define PARTS_FALL 0x20
#define PARTS_DETACH 0x40
#define PARTS_COLOR_CH 0x80
#define PARTS_NOROT 0x200
#define PARTS_SCALE 0x400
#define PARTS_OYA_SCALE 0x800
#define PARTS_NO_CULL 0x1000
#define PARTS_WSCALE 0x2000
#define PARTS_HIDE 0x4000
#define PARTS_CULL 0x8000
#define PARTS_BURST 0x4a
#define PARTS_FLY_OFF 0x1062

/* Model part of an enemy or the player. */
typedef struct PARTS_W {
  ulong Be_flg;          /* 0x00 */
  ulong Attribute;       /* 0x04 */
  ulong pTmd;            /* 0x08 */
  ulong pPacket;         /* 0x0C */
  ulong pTmd2;           /* 0x10 */
  ulong pPacket2;        /* 0x14 */
  short M[3][3];         /* 0x18 */
  long Pos_x;            /* 0x2C */
  long Pos_y;            /* 0x30 */
  long Pos_z;            /* 0x34 */
  short Old_x;           /* 0x38 */
  short Old_y;           /* 0x3A */
  short Old_z;           /* 0x3C */
  short Old_x2;          /* 0x3E */
  short Old_y2;          /* 0x40 */
  short Old_z2;          /* 0x42 */
  uchar pad44[4];        /* 0x44 */
  MATRIX Workm;          /* 0x48 */
  short Cdir_x;          /* 0x68 */
  short Cdir_y;          /* 0x6A */
  short Cdir_z;          /* 0x6C */
  uchar pad6E[2];        /* 0x6E */
  ulong Poly_rgb;        /* 0x70 */
  MATRIX *pSuper;        /* 0x74 */
  uchar Parts_no;        /* 0x78 */
  char Timer1;           /* 0x79 */
  char Timer2;           /* 0x7A */
  uchar Sabun_flg;       /* 0x7B */
  short Rot_x;           /* 0x7C */
  short Rot_y;           /* 0x7E */
  short Rot_z;           /* 0x80 */
  short Sabun_cnt0;      /* 0x82 */
  short Timer0;          /* 0x84 */
  short Timer3;          /* 0x86 */
  ulong *pSa_dat_head;   /* 0x88 */
  short Size_x;          /* 0x8C */
  short Size_y;          /* 0x8E */
  short Size_z;          /* 0x90 */
  uchar pad92[2];        /* 0x92 */
  ulong *pOya_parts;     /* 0x94 */
  short Free[10];        /* 0x98 */
} PARTS_W;

/* PARTS_W.Free as used by the neck code. */
typedef struct PARTS_NECK_FREE_WORK {
  short N_rot_y;         /* 0x0 */
  short N_rot_z;         /* 0x2 */
  short Add_dir_y;       /* 0x4 */
  short Add_dir_z;       /* 0x6 */
  short L_rot_y;         /* 0x8 */
  short L_rot_z;         /* 0xA */
  uchar Sce_add_dir_y;   /* 0xC */
  uchar Sce_add_dir_z;   /* 0xD */
} PARTS_NECK_FREE_WORK;

#define NECK_FP(pP) ((PARTS_NECK_FREE_WORK *)(pP)->Free)

/* PARTS_W.Free as used by the hair (Kami) code. */
typedef struct PARTS_KAMI_FREE_WORK {
  short Swing_z;         /* 0x0 */
  short Swing_x;         /* 0x2 */
} PARTS_KAMI_FREE_WORK;

#define KAMI_FP(pP) ((PARTS_KAMI_FREE_WORK *)(pP)->Free)

/* PARTS_W.Free as used by the exploding (bomb) and severed (ryu) parts. */
typedef struct PARTS_BOMB_FREE_WORK {
  short V0_x;            /* 0x0 */
  short V0_y;            /* 0x2 */
  short V0_z;            /* 0x4 */
  short G;               /* 0x6 */
  ushort Cnt0;           /* 0x8 */
  short Offset_y;        /* 0xA */
  short Gxz;             /* 0xC */
} PARTS_BOMB_FREE_WORK;

typedef struct PARTS_RYU_FREE_WORK {
  short Gt3_y;           /* 0x0 */
  short Gt4_y;           /* 0x2 */
  char Gt3_gy;           /* 0x4 */
  char Gt4_gy;           /* 0x5 */
  short R_timer;         /* 0x6 */
  uchar Down_flg;        /* 0x8 */
} PARTS_RYU_FREE_WORK;

/* PARTS_W.Free as used by a bow bolt stuck in the part. */
typedef struct PARTS_BOW_FREE_WORK {
  uchar R_0;             /* 0x0 */
  uchar Hit_no;          /* 0x1 */
  short Dir_y;           /* 0x2 */
  struct ENEMY_WORK *pAe; /* 0x4 */
} PARTS_BOW_FREE_WORK;

#define BOW_FP(pP) ((PARTS_BOW_FREE_WORK *)(pP)->Free)
#define BOW_R_0(pP) (*(uchar *)(pP)->Free)

/* PARTS_W.Free as used by the parts that change color. */
typedef struct PARTS_COLOR_CH_FREE_WORK {
  ulong Color1;          /* 0x0 */
  ulong Color2;          /* 0x4 */
} PARTS_COLOR_CH_FREE_WORK;

#define COLOR_CH_FP(pP) ((PARTS_COLOR_CH_FREE_WORK *)(pP)->Free)

/* Partial animation state (Joint_move_p). */
typedef struct JOINT_P {
  uchar Move_no;         /* 0x00 */
  uchar Move_cnt;        /* 0x01 */
  uchar Hokan_flg;       /* 0x02 */
  uchar P0_parts_no;     /* 0x03 */
  ulong On_parts_flg;    /* 0x04 */
  MATRIX P0_m;           /* 0x08 */
  SVECTOR P0_sv;         /* 0x28 */
} JOINT_P;

#define BOMB_FP(pP) ((PARTS_BOMB_FREE_WORK *)(pP)->Free)
#define RYU_FP(pP) ((PARTS_RYU_FREE_WORK *)(pP)->Free)

/* Joint skinning tables (Jh_set / MulJh). */
typedef struct JH_TBL {
  ushort Point;          /* 0x0 */
  ushort Per;            /* 0x2 */
} JH_TBL;

typedef struct JH_HEAD {
  uchar Parts0_no;       /* 0x00 */
  uchar Parts1_no;       /* 0x01 */
  ushort Vn_num;         /* 0x02 */
  SVECTOR *p0Vec;        /* 0x04 */
  SVECTOR *p0Nor;        /* 0x08 */
  SVECTOR *p0Ovec;       /* 0x0C */
  SVECTOR *p0Onor;       /* 0x10 */
  SVECTOR Parts0_off;    /* 0x14 */
  SVECTOR *p1Vec;        /* 0x1C */
  SVECTOR *p1Nor;        /* 0x20 */
  SVECTOR *p1Ovec;       /* 0x24 */
  SVECTOR *p1Onor;       /* 0x28 */
  SVECTOR Parts1_off;    /* 0x2C */
  JH_TBL *pJh;           /* 0x34 */
} JH_HEAD;

#define NECK_OFF 0x1
#define NECK_NO_YAW 0x2
#define NECK_LOOK_POINT 0x4
#define NECK_SET_DIR 0x8
#define NECK_NO_PITCH 0x10
#define NECK_NOD 0x20
#define NECK_SHAKE 0x40
#define NECK_SCE 0x80
#define NECK_FORWARD (NECK_NO_YAW | NECK_NO_PITCH)

/* ENEMY_WORK.Be_flg and OBJ_MODEL_WORK.Be_flg */
#define BE_ACTIVE 0x1
#define BE_NO_OBA 0x2
#define BE_NO_PUSH 0x4
#define BE_NO_SCA 0x8
#define BE_ALWAYS_DRAW 0x10
#define BE_NO_OMA 0x40
#define BE_PUSHABLE 0x80
#define BE_CLIMBABLE 0x100
#define BE_NO_SHADOW 0x400
#define BE_SCALE 0x800
#define BE_GRAB 0x1000
#define BE_SE_ALT 0x2000
#define BE_SCA_PUSHED 0x4000
#define BE_NO_BLOOD 0x10000
#define BE_NO_DRAW 0x80000
#define BE_OBA_SOFT 0x100000
#define BE_OM_GROUP 0x200000
#define BE_BLOOD(n) ((n) << 22)
#define BE_BLOOD_1 0x400000
#define BE_BLOOD_MASK 0xc00000
#define BE_SUPER_POS 0x1000000
#define BE_SUPER 0x2000000
#define BE_JTG_LOW 0x4000000
#define BE_JTG_MID 0x8000000
#define BE_JTG_HIGH 0x10000000
#define BE_JTG_MASK 0x1c000000
#define BE_OM_NO_SET 0x80000000

/* ENEMY_WORK.Damage_cnt */
#define DAMAGE_TIMER_MASK 0x7f
#define DAMAGE_LOCK 0x80

/* ENEMY_WORK.Damage_flg */
#define DMGF_FROM_BEHIND 0x20
#define DMGF_FROM_RIGHT 0x40
#define DMGF_FROM_LEFT 0x80

/* The weapon in the player's Type. */
#define PL_TYPE_WEAPON_MASK 0xfff

/* ENEMY_WORK.Type */
#define TYPE_PARTNER 0x400
#define TYPE_DIRECT 0x1000
#define TYPE_NO_TARGET 0x2000
#define TYPE_SCE 0x4000
#define TYPE_NO_MOVE 0x8000

typedef struct ENEMY_WORK {
  ulong Be_flg;          /* 0x000 */
  uchar Routine_0;       /* 0x004 */
  uchar Routine_1;       /* 0x005 */
  uchar Routine_2;       /* 0x006 */
  uchar Routine_3;       /* 0x007 */
  uchar Id;              /* 0x008 */
  uchar Sc_id;           /* 0x009 */
  uchar At_obj_no;       /* 0x00A */
  uchar At_sce_no;       /* 0x00B */
  uchar Work_no;         /* 0x00C */
  uchar At_em_no;        /* 0x00D */
  ushort At_em_flg;      /* 0x00E */
  long Attribute;        /* 0x010 */
  ulong pTmd;            /* 0x014 */
  ulong pPacket;         /* 0x018 */
  ulong pTmd2;           /* 0x01C */
  ulong pPacket2;        /* 0x020 */
  short M[3][3];         /* 0x024 */
  short pad36;           /* 0x036 */
  long Pos_x;            /* 0x038 */
  long Pos_y;            /* 0x03C */
  long Pos_z;            /* 0x040 */
  short Old_x;           /* 0x044 */
  short Old_y;           /* 0x046 */
  short Old_z;           /* 0x048 */
  short Old_x2;          /* 0x04A */
  short Old_y2;          /* 0x04C */
  short Old_z2;          /* 0x04E */
  uchar pad50[4];        /* 0x050 */
  MATRIX Workm;          /* 0x054 */
  short Cdir_x;          /* 0x074 */
  short Cdir_y;          /* 0x076 */
  short Cdir_z;          /* 0x078 */
  uchar pad7A[2];        /* 0x07A */
  ulong Poly_rgb;        /* 0x07C */
  void *pSuper;          /* 0x080 */
  ATD Atd[4];            /* 0x084 */
  uchar Tpage;           /* 0x104 */
  uchar Clut;            /* 0x105 */
  uchar nFloor;          /* 0x106 */
  uchar Parts_num;       /* 0x107 */
  ulong *pKan_t_ptr;     /* 0x108 */
  short Water;           /* 0x10C */
  ushort Type;           /* 0x10E */
  ulong Sca_info;        /* 0x110 */
  uchar pSca_hit_data[4];       /* 0x114 */
  short Sca_old_x;       /* 0x118 */
  short Sca_old_z;       /* 0x11A */
  MATRIX Super_matrix;   /* 0x11C */
  SVECTOR Super_vector;  /* 0x13C */
  short Spd_x;           /* 0x144 */
  short Spd_y;           /* 0x146 */
  short Spd_z;           /* 0x148 */
  uchar In_screen;       /* 0x14A */
  uchar Model_Tex_type;          /* 0x14B */
  uchar Move_no;         /* 0x14C */
  uchar Move_cnt;        /* 0x14D */
  uchar Hokan_flg;       /* 0x14E */
  uchar Mplay_flg;          /* 0x14F */
  uchar Root_ck_cnt;     /* 0x150 */
  char D_life_u;         /* 0x151 */
  char D_life_c;         /* 0x152 */
  char D_life_d;         /* 0x153 */
  ushort Status_flg;     /* 0x154 */
  short Life;            /* 0x156 */
  short Timer0;          /* 0x158 */
  short Timer1;          /* 0x15A */
  short Fpos_x;          /* 0x15C */
  short Fpos_y;          /* 0x15E */
  short Fpos_z;          /* 0x160 */
  short Max_life;        /* 0x162 */
  short Base_pos_x;      /* 0x164 */
  short Base_pos_y;      /* 0x166 */
  short Base_pos_z;      /* 0x168 */
  char Timer2;           /* 0x16A */
  char Timer3;           /* 0x16B */
  struct KAGE_WORK *pKage_work; /* 0x16C */
  short Neck_point_x;    /* 0x170 */
  short Neck_point_y;    /* 0x172 */
  short Neck_point_z;    /* 0x174 */
  short Size;            /* 0x176 */
  ulong *pNow_seq;       /* 0x178 */
  ulong *pSeq_t_ptr;     /* 0x17C */
  ulong *pSub0_kan_t_ptr; /* 0x180 */
  ulong *pSub0_seq_t_ptr; /* 0x184 */
  ulong *pSub1_kan_t_ptr; /* 0x188 */
  ulong *pSub1_seq_t_ptr; /* 0x18C */
  ulong *pRoom_kan_t_ptr; /* 0x190 */
  ulong *pRoom_seq_t_ptr; /* 0x194 */
  struct PARTS_W *pSin_parts_ptr; /* 0x198 */
  ulong *pParts_tmd;     /* 0x19C */
  ulong *pParts_packet;  /* 0x1A0 */
  struct PARTS_W *pM_char_ptr; /* 0x1A4 */
  ulong *pM_option_tmd;  /* 0x1A8 */
  ulong *pM_option_packet; /* 0x1AC */
  ulong *pM_Kage_work;   /* 0x1B0 */
  struct ENEMY_WORK *pEnemy_ptr; /* 0x1B4 */
  ulong *pEnemy_neck;    /* 0x1B8 */
  ulong *pSa_dat;        /* 0x1BC */
  uchar Neck_flg;        /* 0x1C0 */
  uchar Neck_no;         /* 0x1C1 */
  short Ground;          /* 0x1C2 */
  short Dest_x;          /* 0x1C4 */
  short Dest_z;          /* 0x1C6 */
  short Down_cnt;        /* 0x1C8 */
  uchar At_hit_flg;          /* 0x1CA */
  uchar Set_flg_no;      /* 0x1CB */
  ushort Sce_flg;        /* 0x1CC */
  uchar Em_set_flg;      /* 0x1CE */
  uchar Model_type;      /* 0x1CF */
  ushort Damage_flg;     /* 0x1D0 */
  uchar Damage_no;       /* 0x1D2 */
  uchar Damage_cnt;      /* 0x1D3 */
  short Sce_free0;       /* 0x1D4 */
  short Sce_free1;       /* 0x1D6 */
  short Sce_free2;       /* 0x1D8 */
  short Sce_free3;       /* 0x1DA */
  short Spl_flg;         /* 0x1DC */
  short Parts0_pos_y;    /* 0x1DE */
  uchar pT_xz[4];       /* 0x1E0 */
  void *pOn_om;          /* 0x1E4 */
  long nOba;             /* 0x1E8 */
  uchar Attw_timer;      /* 0x1EC */
  uchar Attw_seq_no;     /* 0x1ED */
  short Eff_at_r;        /* 0x1EE */
  ulong L_pl;            /* 0x1F0 */
  ulong L_spl;           /* 0x1F4 */
  short Dir_spl;         /* 0x1F8 */
  char Se_type;          /* 0x1FA */
  uchar Area_no;          /* 0x1FB */
  ulong Tmp_routine;     /* 0x1FC */
  struct PARTS_W *pDamage_work; /* 0x200 */
  void *pTbefore_func;   /* 0x204 */
  void *pTafter_func;    /* 0x208 */
  short Spd_base_x;      /* 0x20C */
  short Spd_base_y;      /* 0x20E */
  short Spd_base_z;      /* 0x210 */
  short Kage_ofs;        /* 0x212 */
  short Cdir_y_keep;     /* 0x214 */
  uchar pad216[2];       /* 0x216 */
  ulong Free;            /* 0x218 */
  ushort Move_flg;       /* 0x21C, sub player's free work */
  uchar Free_rest[0x2A]; /* 0x21E */
} ENEMY_WORK;

typedef struct EM_BIN_INFO {
  ushort Id;             /* 0x0 */
  ushort Use;            /* 0x2 */
} EM_BIN_INFO;

typedef struct OBJ_MODEL_WORK {
  ulong Be_flg;          /* 0x000 */
  uchar Routine_0;       /* 0x004 */
  uchar Routine_1;       /* 0x005 */
  uchar Routine_2;       /* 0x006 */
  uchar Routine_3;       /* 0x007 */
  uchar Free0;           /* 0x008, the model's Id */
  uchar Sc_id;           /* 0x009 */
  uchar At_obj_no;       /* 0x00A */
  uchar At_sce_no;       /* 0x00B */
  uchar Work_no;         /* 0x00C */
  uchar At_em_no;        /* 0x00D */
  ushort At_em_flg;      /* 0x00E */
  ulong Attribute;       /* 0x010 */
  ulong pTmd;            /* 0x014 */
  ulong pPacket;         /* 0x018 */
  ulong pTmd2;           /* 0x01C */
  ulong pPacket2;        /* 0x020 */
  MATRIX M;              /* 0x024, position in M.t */
  short Old_x;           /* 0x044 */
  short Old_y;           /* 0x046 */
  short Old_z;           /* 0x048 */
  short Atd_old_x;       /* 0x04A */
  short Atd_old_y;       /* 0x04C */
  short Atd_old_z;       /* 0x04E */
  uchar pad50[4];        /* 0x050 */
  MATRIX Workm;          /* 0x054 */
  short Cdir_x;          /* 0x074 */
  short Cdir_y;          /* 0x076 */
  short Cdir_z;          /* 0x078 */
  uchar pad7A[2];        /* 0x07A */
  ulong Poly_rgb;        /* 0x07C */
  MATRIX *pSuper;        /* 0x080 */
  long Atd_x;            /* 0x084 */
  long Atd_y;            /* 0x088 */
  long Atd_z;            /* 0x08C */
  ushort Atd_W;          /* 0x090 */
  ushort Atd_D;          /* 0x092 */
  short Atd_ofs_x;       /* 0x094 */
  short Atd_ofs_z;       /* 0x096 */
  short Atd_ofs_y;       /* 0x098 */
  ushort Atd_w;          /* 0x09A */
  ushort Atd_d;          /* 0x09C */
  ushort Atd_h;          /* 0x09E */
  short Atd_atw_x;       /* 0x0A0 */
  short Atd_atw_z;       /* 0x0A2 */
  ATD Atd_rest[3];       /* 0x0A4 */
  uchar Tpage;          /* 0x104 */
  uchar Clut;          /* 0x105 */
  uchar nFloor;          /* 0x106 */
  uchar Parts_num;       /* 0x107 */
  ulong *pKan_t_ptr;     /* 0x108 */
  short Water;           /* 0x10C */
  ushort Type;           /* 0x10E */
  ulong Sca_info;        /* 0x110 */
  uchar pSca_hit_data[4]; /* 0x114 */
  short Sca_old_x;       /* 0x118 */
  short Sca_old_z;       /* 0x11A */
  MATRIX Super_matrix;   /* 0x11C */
  SVECTOR Super_vector;  /* 0x13C */
  uchar Push_cnt;        /* 0x144 */
  uchar Kira_type;       /* 0x145 */
  struct PARTS_W *pSin_parts_ptr; /* 0x148 */
  PARTS_W Parts;         /* 0x14C */
} OBJ_MODEL_WORK;

typedef struct OM_ENTRY {
  void *pModel;          /* 0x0 */
  ulong pTmd;            /* 0x4 */
} OM_ENTRY;

/* Room data (RDT) pieces. The file is little-endian and swapped in place after loading. */
typedef struct RCUT {
  ushort end_flg;        /* 0x00 */
  ushort ViewR;          /* 0x02 */
  long View_p[3];        /* 0x04 */
  long View_r[3];        /* 0x10 */
  ulong *pSp;            /* 0x1C */
} RCUT;

typedef struct VCUT {
  uchar Be_flg;          /* 0x00 */
  uchar nFloor;          /* 0x01 */
  uchar Fcut;            /* 0x02 */
  uchar Tcut;            /* 0x03 */
  short Xz[4][2];        /* 0x04 */
} VCUT;

typedef struct SCA_DATA {
  short X;               /* 0x00 */
  short Z;               /* 0x02 */
  ushort W;              /* 0x04 */
  ushort D;              /* 0x06 */
  ushort Id;             /* 0x08 */
  ushort Type;           /* 0x0A */
  ulong Floor;           /* 0x0C */
} SCA_DATA;

/* The first SCA_DATA of a room. */
typedef struct SCA_HEAD {
  short Cx;              /* 0x0 */
  short Cz;              /* 0x2 */
  ulong Num;             /* 0x4 */
  long Ceiling;          /* 0x8 */
  ulong Dummy;           /* 0xC */
} SCA_HEAD;

typedef struct LIGHT_CUT_DATA {
  uchar Mag;             /* 0x00 */
  uchar Mode[3];         /* 0x01 */
  uchar Col[3][3];       /* 0x04 */
  uchar Ambient[3];      /* 0x0D */
  short Pos[3][3];       /* 0x10 */
  ushort L[3];           /* 0x22 */
} LIGHT_CUT_DATA;

typedef struct ROOM {
  uchar nSprite;         /* 0x00 */
  uchar nCut;            /* 0x01 */
  uchar nOmodel;         /* 0x02 */
  uchar nItem;           /* 0x03 */
  uchar nDoor;           /* 0x04 */
  uchar nRoom_at;        /* 0x05 */
  uchar Reverb_lv;       /* 0x06 */
  uchar nSprite_max;     /* 0x07 */
  uchar *pEdt0;          /* 0x08 */
  uchar *pVh0;           /* 0x0C */
  uchar *pVb0;           /* 0x10 */
  ulong padd0;           /* 0x14 */
  ulong padd1;           /* 0x18 */
  ulong *pRbj_end;       /* 0x1C */
  SCA_DATA *pSca;        /* 0x20 */
  RCUT *pRcut;           /* 0x24 */
  VCUT *pVcut;           /* 0x28 */
  LIGHT_CUT_DATA *pLight; /* 0x2C */
  OM_ENTRY *pOmodel;     /* 0x30 */
  ushort *pFloor;        /* 0x34 */
  ushort *pBlock;        /* 0x38 */
  uchar *pMessage;       /* 0x3C */
  uchar *pMessage_sub;   /* 0x40 */
  ulong *pScrl;          /* 0x44 */
  ushort *pScdx;         /* 0x48 */
  uchar *pScd;           /* 0x4C */
  ulong *pEsp_hed;       /* 0x50 */
  ulong *pEsp_end;       /* 0x54 */
  ulong *pEsp_tim;       /* 0x58 */
  ulong *pEsp_tim_end;   /* 0x5C */
  ulong *pRbj;           /* 0x60 */
} ROOM;

/* Shadow work. */
typedef struct KAGE_WORK {
  short Off_x;           /* 0x00 */
  short Off_z;           /* 0x02 */
  short Half_x;          /* 0x04 */
  short Half_z;          /* 0x06 */
  short Pos_x;           /* 0x08 */
  short Pos_y;           /* 0x0A */
  short Pos_z;           /* 0x0C */
  uchar Use;             /* 0x0E */
  uchar padF;            /* 0x0F */
  short Dir_y;           /* 0x10 */
  uchar pad12[2];        /* 0x12 */
  VECTOR *pPos;          /* 0x14 */
  POLY_FT4 Prim[2];      /* 0x18 */
} KAGE_WORK;

typedef struct KAGE_SUB {
  short Off_x;           /* 0x00 */
  short Off_z;           /* 0x02 */
  short Half_x;          /* 0x04 */
  short Half_z;          /* 0x06 */
  short Pos_x;           /* 0x08 */
  short Pos_y;           /* 0x0A */
  short Pos_z;           /* 0x0C */
  uchar Use;             /* 0x0E */
  uchar padF;            /* 0x0F */
  short Dir_y;           /* 0x10 */
  uchar pad12[2];        /* 0x12 */
  VECTOR *pPos;          /* 0x14 */
  KAGE_WORK *pKw;        /* 0x18 */
} KAGE_SUB;

/* Item ids. A weapon's id is also the Type of the player who holds it and the Routine_1 of an enemy it hits. */
#define ITEM_NONE 0
#define ITEM_KNIFE 1
#define ITEM_HANDGUN_LEON 2
#define ITEM_CUSTOM_MAGNUM 6
#define ITEM_SHOTGUN 7
#define ITEM_CUSTOM_SHOTGUN 8
#define ITEM_G_LAUNCHER_GRENADE 9
#define ITEM_G_LAUNCHER_FLAME 10
#define ITEM_G_LAUNCHER_ACID 11
#define ITEM_BOWGUN 12
#define ITEM_COLT_SAA 13
#define ITEM_SPARKSHOT 14
#define ITEM_SUB_MACHINE_GUN 15
#define ITEM_FLAMETHROWER 16
#define ITEM_ROCKET_LAUNCHER 17
#define ITEM_GATLING_GUN 18
#define ITEM_INK_RIBBON 0x1e
#define ITEM_SMALL_KEY 0x1f
#define ITEM_LOCKPICK 0x30
#define ITEM_SPADE_KEY 0x58

/* Inventory slot. */
typedef struct ITEM_WORK {
  uchar Id;              /* 0x0 */
  uchar Num;             /* 0x1 */
  uchar Size;            /* 0x2 */
  uchar pad3;            /* 0x3 */
} ITEM_WORK;

/* Results screen record (G.Result_rec). */
typedef struct RESULT_REC {
  short Rank;            /* 0x0 */
  short Flg;             /* 0x2 */
  ulong Time[3];         /* 0x4 */
} RESULT_REC;

/* G.Status_flg */
#define STAT_US 0x2
#define STAT_QUAKE2 0x4
#define STAT_QUAKE1 0x8
#define STAT_EVENT 0x10
#define STAT_XA_PLAY 0x20
#define STAT_STATUS_LOCK 0x40
#define STAT_PL_BUSY 0x80
#define STAT_CUT_LOCK 0x100
#define STAT_PC_FINGERPRINT 0x200
#define STAT_PUSHING 0x2000
#define STAT_EX 0x4000
#define STAT_STATUS_SCREEN 0x8000
#define STAT_MIRROR 0x10000
#define STAT_DOOR_LOAD 0x20000
#define STAT_PL_SHOT 0x40000
#define STAT_BOW_GAS 0x80000
#define STAT_CUT_CHANGED 0x100000
#define STAT_ACTION_TRG 0x200000
#define STAT_MUGEN_USED 0x800000
#define STAT_TIMER_OFF 0x1000000
#define STAT_SURVIVOR 0x2000000
#define STAT_ROOKIE 0x4000000
#define STAT_TIMER 0x8000000
#define STAT_SUB_PLAYER 0x10000000
#define STAT_ARRANGE 0x20000000
#define STAT_SCENARIO_B 0x40000000
#define STAT_CLAIRE 0x80000000

/* G.Stop_flg */
#define STOP_PAD 0x1000000
#define STOP_SCE 0x2000000
#define STOP_OM 0x8000000
#define STOP_ESP 0x10000000
#define STOP_ENEMY 0x20000000
#define STOP_PARTNER 0x40000000
#define STOP_PLAYER 0x80000000
#define STOP_ALL 0xff000000

/* G.System_flg */
#define SYS_TOFU 0x1
#define SYS_TIME_UP 0x4
#define SYS_SURVIVOR 0x8
#define SYS_EASY 0x20
#define SYS_US 0x40
#define SYS_EM_KILL 0x100
#define SYS_MOVIE 0x200
#define SYS_CARD_LOAD 0x400
#define SYS_RESET 0x1000
#define SYS_DEMO 0x2000
#define SYS_ROOM_CHG 0x4000
#define SYS_DOOR_FADE 0x10000
#define SYS_NEW_GAME 0x20000
#define SYS_SAVE 0x40000
#define SYS_ARRANGE 0x80000
#define SYS_DIE_SPR 0x100000
#define SYS_ENDING 0x200000
#define SYS_EX 0x1000000 /* Extreme Battle */
#define SYS_DOOR 0x2000000
#define SYS_PL_DEAD 0x4000000
#define SYS_CONFIG 0x8000000
#define SYS_GAME 0x40000000
#define SYS_PAD_REPEAT 0x80000000

/* G.Room_enemy_flg. Each enemy type has its own bits. */
#define ROOM_EM20_ATTACK 0x20
#define ROOM_EM20_PL_DIED 0x40
#define ROOM_EM20_WAKE 0x80
#define ROOM_EM21_ATTACK 0x1
#define ROOM_EM25_TO_WALL 0x20
#define ROOM_EM27_ATTACK 0x1
#define ROOM_EM2E_CATCH 0x80
#define ROOM_EM2E_PL_LAST 0x20
#define ROOM_EM2F_DEAD 0x10
#define ROOM_EM3A_CATCH 0x20
#define ROOM_EM3B_ATTACK 0x10

/* G.Room_player_flg */
#define ROOM_PL_SHOT 0x1
#define ROOM_PL_WALK 0x2
#define ROOM_PL_RUN 0x4
#define ROOM_PL_AIM 0x8
#define ROOM_PL_AIM_GUN 0x10

/* G.Padd, G.Padd_trg, G.Padd1 and G.Padd1_trg */
#define PADD_X 0x1
#define PADD_R_FULL 0x2
#define PADD_L 0x4
#define PADD_R 0x8
#define PADD_Z 0x10
#define PADD_A 0x20
#define PADD_B 0x40
#define PADD_Y 0x80
#define PADD_START 0x800
#define PADD_UP 0x1000
#define PADD_RIGHT 0x2000
#define PADD_DOWN 0x4000
#define PADD_LEFT 0x8000
#define PADD_BUTTONS 0x9ff

/* G.Key, G.Key_trg and G.Key_old */
#define KEY_FORWARD 0x1
#define KEY_TURN_RIGHT 0x2
#define KEY_BACK 0x4
#define KEY_TURN_LEFT 0x8
#define KEY_AIM_UP 0x10
#define KEY_AIM_DOWN 0x20
#define KEY_FIRE 0x40
#define KEY_ACTION 0x80
#define KEY_AIM 0x100
#define KEY_RUN 0x200
#define KEY_MENU_LEFT 0x400
#define KEY_MENU_RIGHT 0x800
#define KEY_CONFIRM 0x1000
#define KEY_CANCEL 0x2000
#define KEY_MAP 0x4000
#define KEY_STATUS 0x8000
#define KEY_MASH (KEY_FORWARD | KEY_TURN_RIGHT | KEY_BACK | KEY_TURN_LEFT | KEY_FIRE | KEY_AIM | KEY_RUN)

/* G.Sound_mode */
#define SOUND_STEREO 0x1
#define SOUND_RUMBLE_OFF 0x80

/* G.Option_flg */
#define OPT_VIOLENCE_HIGH 0x8

/* Main game state. */
typedef struct GLOBAL {
  uchar Ot0[2][0x20];         /* 0x0000, one per frame buffer */
  uchar *pOt0;                /* 0x0040 */
  uchar Ot1[2][0x1000];       /* 0x0044 */
  uchar *pOt1;                /* 0x2044 */
  uchar Ot2[2][0x40];     /* 0x2048, one per frame buffer (indexed by Cbuf_id) */
  uchar *pOt2;                /* 0x20C8 */
  uchar Padd_data[2][0x24];   /* 0x20CC */
  ulong Padd;                 /* 0x2114 */
  ulong Padd_trg;             /* 0x2118 */
  ushort Padd1;               /* 0x211C */
  ushort Padd1_trg;           /* 0x211E */
  ushort Padd2;               /* 0x2120 */
  ushort Padd2_trg;           /* 0x2122 */
  ulong Key;                  /* 0x2124 */
  ulong Key_trg;              /* 0x2128 */
  ulong Key_old;              /* 0x212C */
  ulong Random;               /* 0x2130 */
  PARTS_W *pPl_emd_top;       /* 0x2134 */
  ulong pPl_pac_top;              /* 0x2138, packet buffer for the player parts */
  ROOM *pRoom;                /* 0x213C */
  uchar *pFree_work_head;     /* 0x2140 */
  uchar *pFree_work;          /* 0x2144 */
  ENEMY_WORK *pEm;            /* 0x2148 */
  ENEMY_WORK **ppEnemy_end;   /* 0x214C */
  VCUT *Cccut;                /* 0x2150 */
  VCUT *Cccut_next;           /* 0x2154 */
  void (*pPldamage_Em[64])(ENEMY_WORK *pEm, ulong *pKan, ulong *pSeq); /* 0x2158 */
  void (*pPldie_Em[64])(ENEMY_WORK *pEm, ulong *pKan, ulong *pSeq); /* 0x2258 */
  uchar pad2358[4];           /* 0x2358 */
  void *pOld_tim;             /* 0x235C */
  void *pOld_tmd;             /* 0x2360 */
  struct IN_DOOR_WORK *pSce_aot_on; /* 0x2364 */
  ulong *Sp_bak;              /* 0x2368 */
  uchar *Sce_aot[32];         /* 0x236C */
  void *pAot_data;            /* 0x23EC */
  uchar Cbuf_id;              /* 0x23F0 */
  uchar Sound_mode;              /* 0x23F1 */
  uchar Bk_equip_no;          /* 0x23F2 */
  uchar Bk_item_num;          /* 0x23F3 */
  ITEM_WORK Bk_item_work[10]; /* 0x23F4 */
  KAGE_SUB Kage_sub[5];       /* 0x241C */
  KAGE_WORK Kage_work[50];    /* 0x24A8 */
  uchar pad38F8[8];           /* 0x38F8 */
  SCA_DATA *pSca_hit_data[32]; /* 0x3900, walls found by Sca_ck_hit (null-terminated) */
  ulong Rbj_set_flg;          /* 0x3980 */
  ulong System_flg;           /* 0x3984 */
  uchar pad3988[4];           /* 0x3988 */
  uchar Window_no;            /* 0x398C */
  uchar Mirror_flg;           /* 0x398D */
  short Mirror_pos;           /* 0x398E */
  short Mirror_max;           /* 0x3990 */
  short Mirror_min;           /* 0x3992 */
  uchar Save_cursor;              /* 0x3994 */
  uchar Last_stage_no;              /* 0x3995 */
  uchar Scenario_id;          /* 0x3996 */
  uchar Pdemo_no;             /* 0x3997 */
  VECTOR Wep_hit_pos;         /* 0x3998 */
  uchar Ex_work[4];           /* 0x39A8 */
  RESULT_REC Result_rec[3];   /* 0x39AC, best time per scenario */
  ulong Result_time[3];       /* 0x39DC, this run's times */
  ulong Status_flg;           /* 0x39E8 */
  ulong Stop_flg;             /* 0x39EC */
  ulong Use_flg[4];           /* 0x39F0 */
  uchar Ctpage;              /* 0x3A00 */
  uchar Cclut;              /* 0x3A01 */
  uchar Next_cut_no;              /* 0x3A02 */
  uchar Enemy_num;            /* 0x3A03 */
  ushort Room_enemy_flg;      /* 0x3A04 */
  ushort Room_player_flg;     /* 0x3A06 */
  ulong Player_Be_flg;        /* 0x3A08 */
  uchar Player_Routine[4];           /* 0x3A0C */
  uchar Player_Id;            /* 0x3A10 */
  uchar Player_Sc_id;         /* 0x3A11 */
  uchar Player_At_obj_no;     /* 0x3A12 */
  uchar Player_At_sce_no;     /* 0x3A13 */
  uchar Player_Work_no;       /* 0x3A14 */
  uchar Player_At_em_no;      /* 0x3A15 */
  ushort Player_At_em_flg;    /* 0x3A16 */
  long Player_Attribute;      /* 0x3A18 */
  ulong Player_pTmd;          /* 0x3A1C */
  ulong Player_pPacket;       /* 0x3A20 */
  ulong Player_pTmd2;         /* 0x3A24 */
  ulong Player_pPacket2;      /* 0x3A28 */
  MATRIX Player_M;            /* 0x3A2C */
  short Player_Old_x;         /* 0x3A4C */
  short Player_Old_y;         /* 0x3A4E */
  short Player_Old_z;         /* 0x3A50 */
  short Player_Old_x2;        /* 0x3A52 */
  short Player_Old_y2;        /* 0x3A54 */
  short Player_Old_z2;        /* 0x3A56 */
  uchar pad3A58[4];           /* 0x3A58 */
  MATRIX Player_Workm;        /* 0x3A5C */
  short Player_Cdir_x;        /* 0x3A7C */
  short Player_Cdir_y;        /* 0x3A7E */
  short Player_Cdir_z;        /* 0x3A80 */
  uchar pad3A82[2];           /* 0x3A82 */
  ulong Player_Poly_rgb;      /* 0x3A84 */
  void *Player_pSuper;        /* 0x3A88 */
  ATD Player_Atd[4];          /* 0x3A8C */
  uchar Player_Tpage;         /* 0x3B0C */
  uchar Player_Clut;          /* 0x3B0D */
  uchar Player_nFloor;        /* 0x3B0E */
  uchar Player_Parts_num;     /* 0x3B0F */
  ulong *Player_pKan_t_ptr;   /* 0x3B10 */
  short Player_Water;         /* 0x3B14 */
  ushort Player_Type;         /* 0x3B16 */
  ulong Player_Sca_info;      /* 0x3B18 */
  uchar Player_pSca_hit_data[4]; /* 0x3B1C */
  short Player_Sca_old_x;     /* 0x3B20 */
  short Player_Sca_old_z;     /* 0x3B22 */
  MATRIX Player_Super_matrix; /* 0x3B24 */
  SVECTOR Player_Super_vector; /* 0x3B44 */
  short Player_Spd_x;         /* 0x3B4C */
  short Player_Spd_y;         /* 0x3B4E */
  short Player_Spd_z;         /* 0x3B50 */
  uchar Player_In_screen;     /* 0x3B52 */
  uchar Player_Model_Tex_type; /* 0x3B53 */
  uchar Player_Move_no;       /* 0x3B54 */
  uchar Player_Move_cnt;      /* 0x3B55 */
  uchar Player_Hokan_flg;     /* 0x3B56 */
  uchar Player_Mplay_flg;     /* 0x3B57 */
  uchar Player_Root_ck_cnt;   /* 0x3B58 */
  char Player_D_life_u;       /* 0x3B59 */
  char Player_D_life_c;       /* 0x3B5A */
  char Player_D_life_d;       /* 0x3B5B */
  ushort Player_Status_flg;   /* 0x3B5C */
  short Player_Life;          /* 0x3B5E */
  short Player_Timer0;        /* 0x3B60 */
  short Player_Timer1;        /* 0x3B62 */
  short Player_Fpos_x;        /* 0x3B64 */
  short Player_Fpos_y;        /* 0x3B66 */
  short Player_Fpos_z;        /* 0x3B68 */
  short Player_Max_life;      /* 0x3B6A */
  short Player_Base_pos_x;    /* 0x3B6C */
  short Player_Base_pos_y;    /* 0x3B6E */
  short Player_Base_pos_z;    /* 0x3B70 */
  char Player_Timer2;         /* 0x3B72 */
  char Player_Timer3;         /* 0x3B73 */
  struct KAGE_WORK *Player_pKage_work; /* 0x3B74 */
  short Player_Neck_point_x;  /* 0x3B78 */
  short Player_Neck_point_y;  /* 0x3B7A */
  short Player_Neck_point_z;  /* 0x3B7C */
  short Player_Size;          /* 0x3B7E */
  ulong *Player_pNow_seq;     /* 0x3B80 */
  ulong *Player_pSeq_t_ptr;   /* 0x3B84 */
  ulong *Player_pSub0_kan_t_ptr; /* 0x3B88 */
  ulong *Player_pSub0_seq_t_ptr; /* 0x3B8C */
  ulong *Player_pSub1_kan_t_ptr; /* 0x3B90 */
  ulong *Player_pSub1_seq_t_ptr; /* 0x3B94 */
  ulong *Player_pRoom_kan_t_ptr; /* 0x3B98 */
  ulong *Player_pRoom_seq_t_ptr; /* 0x3B9C */
  PARTS_W *Player_pSin_parts_ptr; /* 0x3BA0 */
  ulong *Player_pParts_tmd;   /* 0x3BA4 */
  ulong *Player_pParts_packet; /* 0x3BA8 */
  struct PARTS_W *Player_pM_char_ptr; /* 0x3BAC */
  ulong *Player_pM_option_tmd; /* 0x3BB0 */
  ulong *Player_pM_option_packet; /* 0x3BB4 */
  ulong *Player_pM_Kage_work; /* 0x3BB8 */
  struct ENEMY_WORK *Player_pEnemy_ptr; /* 0x3BBC */
  ulong *Player_pEnemy_neck;  /* 0x3BC0 */
  ulong *Player_pSa_dat;      /* 0x3BC4 */
  uchar Player_Neck_flg;      /* 0x3BC8 */
  uchar Player_Neck_no;       /* 0x3BC9 */
  short Player_Ground;        /* 0x3BCA */
  short Player_Dest_x;        /* 0x3BCC */
  short Player_Dest_z;        /* 0x3BCE */
  short Player_Down_cnt;      /* 0x3BD0 */
  uchar Player_At_hit_flg;    /* 0x3BD2 */
  uchar Player_Set_flg_no;    /* 0x3BD3 */
  ushort Player_Sce_flg;      /* 0x3BD4 */
  uchar Player_Em_set_flg;    /* 0x3BD6 */
  uchar Player_Model_type;    /* 0x3BD7 */
  ushort Player_Damage_flg;   /* 0x3BD8 */
  uchar Player_Damage_no;     /* 0x3BDA */
  uchar Player_Damage_cnt;    /* 0x3BDB */
  short Player_Sce_free0;     /* 0x3BDC */
  short Player_Sce_free1;     /* 0x3BDE */
  short Player_Sce_free2;     /* 0x3BE0 */
  short Player_Sce_free3;     /* 0x3BE2 */
  short Player_Spl_flg;       /* 0x3BE4 */
  short Player_Parts0_pos_y;  /* 0x3BE6 */
  uchar Player_pT_xz[4];      /* 0x3BE8 */
  void *Player_pOn_om;        /* 0x3BEC */
  long Player_nOba;           /* 0x3BF0 */
  uchar Player_Attw_timer;    /* 0x3BF4 */
  uchar Player_Attw_seq_no;   /* 0x3BF5 */
  short Player_Eff_at_r;      /* 0x3BF6 */
  ulong Player_L_pl;          /* 0x3BF8 */
  ulong Player_L_spl;         /* 0x3BFC */
  short Player_Dir_spl;       /* 0x3C00 */
  char Player_Se_type;        /* 0x3C02 */
  uchar Player_Area_no;       /* 0x3C03 */
  ulong Player_Tmp_routine;   /* 0x3C04 */
  struct PARTS_W *Player_pDamage_work; /* 0x3C08 */
  void *Player_pTbefore_func; /* 0x3C0C */
  void *Player_pTafter_func;  /* 0x3C10 */
  short Player_Spd_base_x;    /* 0x3C14 */
  short Player_Spd_base_y;    /* 0x3C16 */
  short Player_Spd_base_z;    /* 0x3C18 */
  short Player_Kage_ofs;      /* 0x3C1A */
  short Player_Cdir_y_keep;   /* 0x3C1C */
  uchar pad3C1E[2];           /* 0x3C1E */
  ushort Player_Poison_timer; /* 0x3C20 */
  uchar Player_Poison_down;   /* 0x3C22 */
  uchar unk3C23;              /* 0x3C23 */
  ENEMY_WORK *pEnemy[34];     /* 0x3C24 */
  void (*Em_move_tbl[0x60])(ENEMY_WORK *); /* 0x3CAC, 0x30.. are the sub players */
  void (*Em_ov_mtbl[2][0x60])(ENEMY_WORK *); /* 0x3E2C */
  EM_BIN_INFO Em_bin_info[2]; /* 0x412C */
  OBJ_MODEL_WORK Ob_model[32]; /* 0x4134 */
  OBJ_MODEL_WORK *pObj_work_end; /* 0x8034 */
  short Root_rot;             /* 0x8038 */
  short Root_area_no;         /* 0x803A */
  short Root_dest_x;          /* 0x803C */
  short Root_dest_z;          /* 0x803E */
  uchar nSce_aot;             /* 0x8040 */
  uchar Get_item_id;          /* 0x8041 */
  ushort Pdemo_cnt;           /* 0x8042 */
  uchar Up_event_no;          /* 0x8044 */
  uchar Up_eve_rtn;           /* 0x8045 */
  uchar Up_key_rtn;           /* 0x8046 */
  uchar Up_wnd_rtn;           /* 0x8047 */
  ushort Movie_Isrgb24;       /* 0x8048 */
  uchar Movie_id;             /* 0x804A */
  uchar Ibox_Futa_no;         /* 0x804B */
  short Light3_pos_x;         /* 0x804C */
  short Light3_pos_y;         /* 0x804E */
  short Light3_pos_z;         /* 0x8050 */
  ushort Light3_L;            /* 0x8052 */
  uchar Light3_col[4];        /* 0x8054 */
  uchar Memcard_rtn;          /* 0x8058 */
  uchar Front_func_rtn;       /* 0x8059 */
  uchar Back_func_rtn;        /* 0x805A */
  uchar Em_se_set_no;         /* 0x805B */
  ENEMY_WORK Em_default;      /* 0x805C */
  short Scrl_y;              /* 0x82A4 */
  short Scrl_flg;             /* 0x82A6 */
  void (*Front_func)(void);   /* 0x82A8 */
  void (*Back_func)(void);    /* 0x82AC */
  uchar Stage_ofs;              /* 0x82B0 */
  uchar Rumble_stop;              /* 0x82B1 */
  uchar pad82B2[2];           /* 0x82B2 */
  uchar Card_head[0x200];     /* 0x82B4 */
  ulong Game_play_time;       /* 0x84B4 */
  ulong Front_play_time;      /* 0x84B8 */
  uchar Max_item_num;         /* 0x84BC */
  uchar Stereo;               /* 0x84BD */
  uchar Pl_id;                /* 0x84BE */
  uchar Save_area;            /* 0x84BF */
  uchar Vol_Se;               /* 0x84C0 */
  uchar Vol_Bgm;              /* 0x84C1 */
  uchar Key_idx;              /* 0x84C2 */
  uchar Pl_poison_down;       /* 0x84C3 */
  ushort Pl_poison_timer;     /* 0x84C4 */
  ushort Ex_level_bak;        /* 0x84C6 */
  ulong Status_bak;           /* 0x84C8 */
  uchar Equip_id;             /* 0x84CC */
  uchar Equip_no;             /* 0x84CD */
  short Pl_life;              /* 0x84CE */
  ushort Zonbi_cnt;           /* 0x84D0 */
  ushort Cure_cnt;            /* 0x84D2 */
  ushort Save_cnt;            /* 0x84D4 */
  short Pl_pos_x;             /* 0x84D6 */
  short Pl_pos_y;             /* 0x84D8 */
  short Pl_pos_z;             /* 0x84DA */
  ulong Weapon_mugen;         /* 0x84DC */
  uchar Bgm_tbl[0x11C];       /* 0x84E0 */
  short F_atari;              /* 0x85FC, first of the script variables */
  short U_atari;              /* 0x85FE */
  short Use_id;               /* 0x8600 */
  short Get_id;               /* 0x8602 */
  uchar Sce_work[0x10];        /* 0x8604 */
  short DSce_work[4];         /* 0x8614, door script variables */
  uchar Sce_tmp_work[0x10];        /* 0x861C */
  short Stage_no;             /* 0x862C */
  short Room_no;              /* 0x862E */
  short Cut_no;               /* 0x8630 */
  short Room_no_old;          /* 0x8632 */
  short Cut_no_old;           /* 0x8634 */
  short Sce_random;           /* 0x8636 */
  short Ex_pl_no;              /* 0x8638 */
  short Ex_level;              /* 0x863A */
  short Change_player;        /* 0x863C */
  short Def_em_set;           /* 0x863E */
  short Def_aot_set;          /* 0x8640 */
  uchar Count_down_timer[2];           /* 0x8642 */
  ulong Scenario_flg[8];      /* 0x8644 */
  ulong Common_flg[8];        /* 0x8664 */
  ulong Room_flg[2];          /* 0x8684 */
  ulong Enemy_flg[8];         /* 0x868C */
  ulong Enemy_flg2[8];        /* 0x86AC */
  ulong Item_flg[8];          /* 0x86CC */
  ulong Item_flg2[4];         /* 0x86EC */
  ulong Item_c_flg[7];        /* 0x86FC */
  ulong Map_o_flg;            /* 0x8718 */
  ulong Map_flg[7];           /* 0x871C */
  ulong Pri_be_flg[64];       /* 0x8738 */
  uchar File_flg[4];           /* 0x8838 */
  ulong Zapping_flg[2];       /* 0x883C */
  ulong Key_flg[2];           /* 0x8844 */
  ITEM_WORK Item_work[11];    /* 0x884C */
  ITEM_WORK Item_boxwork[64]; /* 0x8878 */
  uchar File_tag_bk[24];      /* 0x8978 */
  uchar Pl_dir[2];           /* 0x8990 */
  uchar Clear_cnt;            /* 0x8992 */
  uchar Partner_poison;       /* 0x8993 */
  short Partner_life;         /* 0x8994 */
  ushort Ex_open_bak;         /* 0x8996 */
  ulong Item_rnd_flg[8];      /* 0x8998 */
  ulong Item_rnd_flg2[4];     /* 0x89B8 */
  ulong Enemy_rnd_flg[8];     /* 0x89C8 */
  ulong Enemy_rnd_flg2[8];    /* 0x89E8 */
  RESULT_REC Result_rec_bk[3]; /* 0x8A08, copied back into Result_rec by the ending */
  ulong Result_time_bk[3];    /* 0x8A38 */
  uchar Mode_flg_bk[3];           /* 0x8A44 */
  uchar Option_flg;           /* 0x8A47 */
  uchar pad8A48[4];           /* 0x8A48 */
  ulong Zero_clr_end[1];      /* 0x8A4C */
} GLOBAL;

/* The part of G that is saved, from 0x84B4 on. common/datu/init_tbl.dat has its initial contents. */
typedef struct INIT_TBL {
  ulong Game_play_time;       /* 0x000 */
  ulong Front_play_time;      /* 0x004 */
  uchar Max_item_num;         /* 0x008 */
  uchar Stereo;               /* 0x009 */
  uchar Pl_id;                /* 0x00A */
  uchar Save_area;            /* 0x00B */
  uchar Vol_Se;               /* 0x00C */
  uchar Vol_Bgm;              /* 0x00D */
  uchar Key_idx;              /* 0x00E */
  uchar Pl_poison_down;       /* 0x00F */
  ushort Pl_poison_timer;     /* 0x010 */
  ushort Ex_level_bak;        /* 0x012 */
  ulong Status_bak;           /* 0x014 */
  uchar Equip_id;             /* 0x018 */
  uchar Equip_no;             /* 0x019 */
  short Pl_life;              /* 0x01A */
  ushort Zonbi_cnt;           /* 0x01C */
  ushort Cure_cnt;            /* 0x01E */
  ushort Save_cnt;            /* 0x020 */
  short Pl_pos_x;             /* 0x022 */
  short Pl_pos_y;             /* 0x024 */
  short Pl_pos_z;             /* 0x026 */
  ulong Weapon_mugen;         /* 0x028 */
  ushort Bgm_tbl[0x8E];       /* 0x02C */
  short F_atari;              /* 0x148 */
  short U_atari;              /* 0x14A */
  short Use_id;               /* 0x14C */
  short Get_id;               /* 0x14E */
  uchar Sce_work[0x10];       /* 0x150 */
  short DSce_work[4];         /* 0x160 */
  uchar Sce_tmp_work[0x10];   /* 0x168 */
  short Stage_no;             /* 0x178 */
  short Room_no;              /* 0x17A */
  short Cut_no;               /* 0x17C */
  short Room_no_old;          /* 0x17E */
  short Cut_no_old;           /* 0x180 */
  short Sce_random;           /* 0x182 */
  short Ex_pl_no;             /* 0x184 */
  short Ex_level;             /* 0x186 */
  short Change_player;        /* 0x188 */
  short Def_em_set;           /* 0x18A */
  short Def_aot_set;          /* 0x18C */
  uchar Count_down_timer[2];  /* 0x18E */
  ulong Scenario_flg[8];      /* 0x190 */
  ulong Common_flg[8];        /* 0x1B0 */
  ulong Room_flg[2];          /* 0x1D0 */
  ulong Enemy_flg[8];         /* 0x1D8 */
  ulong Enemy_flg2[8];        /* 0x1F8 */
  ulong Item_flg[8];          /* 0x218 */
  ulong Item_flg2[4];         /* 0x238 */
  ulong Item_c_flg[7];        /* 0x248 */
  ulong Map_o_flg;            /* 0x264 */
  ulong Map_flg[7];           /* 0x268 */
  ulong Pri_be_flg[64];       /* 0x284 */
  uchar File_flg[4];          /* 0x384 */
  ulong Zapping_flg[2];       /* 0x388 */
  ulong Key_flg[2];           /* 0x390 */
  ITEM_WORK Item_work[11];    /* 0x398 */
  ITEM_WORK Item_boxwork[64]; /* 0x3C4 */
  uchar File_tag_bk[24];      /* 0x4C4 */
  uchar Pl_dir[2];            /* 0x4DC */
  uchar Clear_cnt;            /* 0x4DE */
  uchar Partner_poison;       /* 0x4DF */
  short Partner_life;         /* 0x4E0 */
  ushort Ex_open_bak;         /* 0x4E2 */
  ulong Item_rnd_flg[8];      /* 0x4E4 */
  ulong Item_rnd_flg2[4];     /* 0x504 */
  ulong Enemy_rnd_flg[8];     /* 0x514 */
  ulong Enemy_rnd_flg2[8];    /* 0x534 */
  RESULT_REC Result_rec_bk[3]; /* 0x554 */
  ulong Result_time_bk[3];    /* 0x584 */
  uchar Mode_flg_bk[3];       /* 0x590 */
  uchar Option_flg;           /* 0x593 */
  uchar pad594[4];            /* 0x594 */
} INIT_TBL;

#define INIT_TBL_ADR ((INIT_TBL *)&G.Game_play_time)

/* The player, viewed as an enemy work. */
#define PLAYER(pG) ((ENEMY_WORK *)&(pG)->Player_Be_flg)
#define PL PLAYER(&G)

/* Mess_set attributes. */
#define MESA_COLOR_MASK 0xf0
#define MESA_SYS 0x100
#define MESA_SUB 0x200
#define MESA_ROOM 0x300
#define MESA_PRESET 0x300
#define MESA_SRC 0xc00
#define MESA_SRC_SUB 0x400
#define MESA_SRC_ROOM 0x800
#define MESA_SRC_PTR 0xc00
#define MESA_SE 0x2000
#define MESA_PROP 0x4000
#define MESA_FAST 0x8000

/* MOJI_WORK.Mess_flg */
#define MESSF_SEL_NO 0x1
#define MESSF_SEL_MASK 0xf
#define MESSF_TEXT_STARTED 0x40
#define MESSF_ACTIVE 0x80

/* Message display state (mojidisp.c). */
typedef struct MOJI_WORK {
  uchar Sprt_work[2][0x1E00]; /* 0x0000, 0x180 14-dot font sprites per frame buffer */
  uchar Sprt8_work[2][0x800]; /* 0x3C00, 0x80 8-dot font sprites per frame buffer */
  ulong pSprt_keep[2];        /* 0x4C00, next free 14-dot / 8-dot sprite */
  uchar Moji_buff[0x200];     /* 0x4C08, queued Print strings */
  uchar *pBuff_ptr;           /* 0x4E08 */
  uchar Mess_flg;             /* 0x4E0C */
  uchar Mess_r_no0;           /* 0x4E0D */
  uchar Mess_type;            /* 0x4E0E */
  uchar Mess_item;            /* 0x4E0F */
  uchar Mess_wait;            /* 0x4E10 */
  char Mess_time;             /* 0x4E11 */
  uchar Mcol_init;            /* 0x4E12 */
  uchar Mcol_next;            /* 0x4E13 */
  uchar *Mess_top;            /* 0x4E14 */
  uchar *Mess_end;            /* 0x4E18 */
  uchar *Mess_svp;            /* 0x4E1C */
  ushort Mess_pos_x;          /* 0x4E20 */
  ushort Mess_pos_y;          /* 0x4E22 */
  ushort Pos_x_def;           /* 0x4E24 */
  ushort Pos_y_def;           /* 0x4E26 */
  ushort Mess_attr;           /* 0x4E28 */
  char Timer;                 /* 0x4E2A */
  uchar dummy0;               /* 0x4E2B */
  ulong Stop_keep;            /* 0x4E2C */
  ulong Stop_data;            /* 0x4E30 */
} MOJI_WORK;

typedef struct FADE {
  short Kido;                 /* 0x00 */
  short Add;                  /* 0x02 */
  uchar Hrate;                /* 0x04 */
  uchar Mask_r;               /* 0x05 */
  uchar Mask_g;               /* 0x06 */
  uchar Mask_b;               /* 0x07 */
  uchar Pri;                  /* 0x08 */
  uchar pad9[3];              /* 0x09 */
  TILE T[2];                  /* 0x0C, one per frame buffer */
  ulong Xy;                   /* 0x2C */
  ulong Wh;                   /* 0x30 */
} FADE;

/* Main loop state. */
typedef struct MAIN_WORK {
  TILE Bg[2];                 /* 0x00, one per frame buffer */
  TILE *pBg;                  /* 0x20 */
  ulong Pad_rmask;            /* 0x24 */
  uchar Pad_wait_time;        /* 0x28 */
  uchar Pad_repeat_time;      /* 0x29 */
  uchar Vloop;                /* 0x2A */
  uchar Bg_chg_flg;           /* 0x2B */
  FADE Fade[4];               /* 0x2C */
  ulong Rect[2];              /* 0xFC */
  uchar Bg_mode;              /* 0x104 */
  uchar Curtain_kido;         /* 0x105 */
  uchar Key_idx;              /* 0x106 */
  uchar Scrl_type;            /* 0x107 */
  uchar Padoff_stop_flg;      /* 0x108 */
  uchar Pollhost_flg;         /* 0x109 */
  uchar Pause_ok;             /* 0x10A */
  uchar Pdemo_skip;               /* 0x10B */
} MAIN_WORK;

extern MAIN_WORK Main;

extern GLOBAL G;
extern SCENARIO Sce;
extern MOJI_WORK Moji;

/* Reads a little-endian halfword (the data files are little-endian). */

#endif
