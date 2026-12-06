#ifndef SCE_H
#define SCE_H

#include "re2.h"

/* Event scripts: the areas they set up, and what the script commands work on. */

/* SCE_AOT.Type */
#define SAT_PLAYER 0x1
#define SAT_ENEMY 0x2
#define SAT_OBJECT 0x4
#define SAT_PARTNER 0x8
#define SAT_ACTION 0x10
#define SAT_FRONT 0x20
#define SAT_UNDER 0x40
#define SAT_4P 0x80

/* An event area (G.Sce_aot), set by the script. Data[] is little-endian. */
typedef struct SCE_AOT {
  uchar Id;               /* 0x00 */
  uchar Type;             /* 0x01 */
  uchar nFloor;           /* 0x02 */
  uchar Super;            /* 0x03 */
  short X;                /* 0x04 */
  short Z;                /* 0x06 */
  ushort W;               /* 0x08 */
  ushort D;               /* 0x0A */
  ushort Data[8];         /* 0x0C */
} SCE_AOT;

/* SCE_AOT.Data of a door: where it leads, little-endian (G.pSce_aot_on while the door is used). */
typedef struct IN_DOOR_WORK {
  short Next_pos_x;       /* 0x00 */
  short Next_pos_y;       /* 0x02 */
  short Next_pos_z;       /* 0x04 */
  short Next_cdir_y;      /* 0x06 */
  uchar Next_stage;       /* 0x08 */
  uchar Next_room;        /* 0x09 */
  uchar Next_cut;         /* 0x0A */
  uchar Next_nfloor;      /* 0x0B */
  uchar Dtex_type;        /* 0x0C */
  uchar Door_type;        /* 0x0D */
  uchar Knock_type;       /* 0x0E */
  uchar Key_id;           /* 0x0F */
  uchar Key_type;         /* 0x10 */
} IN_DOOR_WORK;

/* Kinds of script work (Work_set). */
#define SCE_WK_NONE 0
#define SCE_WK_PLAYER 1
#define SCE_WK_PARTNER 2
#define SCE_WK_ENEMY 3
#define SCE_WK_OBJECT 4
#define SCE_WK_DOOR 5
#define SCE_WK_PARTS 0x80

/* Script variable n. */
#define SCE_VAR(n) (((short *)&G.F_atari)[n])

/* Texture animation of the room's objects (Cc_work). */
typedef struct CC_PARTS_WORK {
  uchar Cc_ctr;           /* 0x00 */
  uchar Cc_cnt;           /* 0x01 */
  uchar Cc_wait;          /* 0x02 */
  uchar Cc_num;           /* 0x03 */
  ushort Tex_x;           /* 0x04 */
  ushort Tex_y;           /* 0x06 */
  RECT Rect[2];           /* 0x08 */
  OBJ_MODEL_WORK *pOm;    /* 0x18 */
} CC_PARTS_WORK;

typedef struct CC_WORK {
  CC_PARTS_WORK Cc_parts[30]; /* 0x000 */
  ushort Ccol_old;        /* 0x348 */
  uchar Ccol_no;          /* 0x34A */
  uchar Tpage;            /* 0x34B */
} CC_WORK;

/* Game loop state (Game). */
typedef struct GAME_WORK {
  uchar Doordemo_flg;     /* 0x00 */
  uchar Plight_flg;       /* 0x01 */
  uchar Plight_cnt;       /* 0x02 */
  uchar Plight_col[3];    /* 0x03 */
  uchar pad6[2];          /* 0x06 */
  LIGHT_CUT_DATA Plight_bak; /* 0x08 */
  VECTOR Plight_pos;      /* 0x30, vx/vy/vz used */
  ulong Move_flg;         /* 0x40 */
  ulong Stop_bak;         /* 0x44 */
  uchar Pdemo_stage_no;   /* 0x48, a recorded demo: where it starts, the items and the keys */
  uchar Pdemo_room_no;    /* 0x49 */
  uchar Pdemo_cut_no;     /* 0x4A */
  uchar Pdemo_equip_id;   /* 0x4B */
  uchar Pdemo_equip_no;   /* 0x4C */
  uchar Pdemo_key_idx;    /* 0x4D */
  uchar Pdemo_pl_id;      /* 0x4E */
  uchar pad4F;            /* 0x4F */
  ITEM_WORK Pdemo_item[11]; /* 0x50 */
  ushort Pdemo_len;       /* 0x7C */
  short Pdemo_pos_x;      /* 0x7E, little-endian from here on */
  short Pdemo_pos_y;      /* 0x80 */
  short Pdemo_pos_z;      /* 0x82 */
  short Pdemo_dir_y;      /* 0x84 */
  ushort Pdemo_pad[0x384]; /* 0x86 */
  uchar Key_idx_save;     /* 0x78E */
  uchar Set_room_wait;    /* 0x78F */
} GAME_WORK;

/* Scenario introduction camera (Next_work). */
typedef struct NEXT_WORK {
  RCUT Cut;               /* 0x00, working copy of the cut's camera */
  long Dist;              /* 0x20 */
  short Ang;              /* 0x24 */
  ushort Ang_add;         /* 0x26 */
  long Dist_add;          /* 0x28 */
  long Ofs_py;            /* 0x2C */
  long Ofs_ry;            /* 0x30 */
  long Pos_py;            /* 0x34 */
  long Pos_ry;            /* 0x38 */
  uchar Timer;            /* 0x3C */
  uchar Timer_max;        /* 0x3D */
  uchar Routine;          /* 0x3E */
  uchar Flg;              /* 0x3F */
  long Ofs_x;             /* 0x40 */
  long Ofs_z;             /* 0x44 */
  ulong Time;             /* 0x48 */
} NEXT_WORK;

extern GAME_WORK Game;

extern ulong *Flg_addr[40];
extern NEXT_WORK Next_work;
extern ulong (*Sce_at_jump_tbl[16])(void *p);
extern ulong (*Sce_jmp_tbl[])(SCE_TASK *pSce);

extern SCE_AOT *pCAot;

/* sce0.c */
void Sce_test_init(void);
void Sce_rnd_flg_set(void);
ulong Em_kind_search(ulong Id);
void Sce_rnd_set(void);
void Sce_model_init(void);
void Event_init(SCE_TASK *pSce, ulong Evt_no);
void Event_exec(ulong Task_level, ulong Evt_no);
ulong Sce_room_flg_no(ulong Stage_no, ulong Room_no);
void Sce_scheduler_set(void);
void Sce_scheduler(void);

/* sce1.c */
ulong Break_point(SCE_TASK *pSce);
ulong Nop(SCE_TASK *pSce);
ulong Evt_end(SCE_TASK *pSce);
ulong Evt_next(SCE_TASK *pSce);
ulong Evt_chain(SCE_TASK *pSce);
ulong Evt_exec(SCE_TASK *pSce);
ulong Evt_kill(SCE_TASK *pSce);
ulong Ifel_ck(SCE_TASK *pSce);
ulong Else_ck(SCE_TASK *pSce);
ulong Endif(SCE_TASK *pSce);
ulong Sleep(SCE_TASK *pSce);
ulong Sleeping(SCE_TASK *pSce);
ulong Wsleep(SCE_TASK *pSce);
ulong Wsleeping(SCE_TASK *pSce);
ulong For(SCE_TASK *pSce);
ulong For2(SCE_TASK *pSce);
ulong Next(SCE_TASK *pSce);
ulong While(SCE_TASK *pSce);
ulong Ewhile(SCE_TASK *pSce);
ulong Do(SCE_TASK *pSce);
ulong Edwhile(SCE_TASK *pSce);
ulong Switch(SCE_TASK *pSce);
ulong Case(SCE_TASK *pSce);
ulong Default(SCE_TASK *pSce);
ulong Eswitch(SCE_TASK *pSce);
ulong Goto(SCE_TASK *pSce);
ulong Gosub(SCE_TASK *pSce);
ulong Return(SCE_TASK *pSce);
ulong Break(SCE_TASK *pSce);
ulong Work_copy(SCE_TASK *pSce);
ulong Rbj_reset(SCE_TASK *pSce);
ulong Ck(SCE_TASK *pSce);
ulong Set(SCE_TASK *pSce);
ulong Cmp(SCE_TASK *pSce);
ulong Save(SCE_TASK *pSce);
ulong Copy(SCE_TASK *pSce);
ulong Calc(SCE_TASK *pSce);
ulong Calc2(SCE_TASK *pSce);
ulong Sce_rnd(SCE_TASK *pSce);
ulong Cut_chg(SCE_TASK *pSce);
ulong Cut_old(SCE_TASK *pSce);
ulong Cut_auto(SCE_TASK *pSce);
ulong Cut_replace(SCE_TASK *pSce);
ulong Cut_be_set(SCE_TASK *pSce);
ulong Message_on(SCE_TASK *pSce);
ulong Aot_set(SCE_TASK *pSce);
ulong Aot_set_4p(SCE_TASK *pSce);
ulong Door_aot_set(SCE_TASK *pSce);
ulong Door_aot_set_4p(SCE_TASK *pSce);
ulong Item_aot_set(SCE_TASK *pSce);
ulong Item_aot_rnd_set(SCE_TASK *pSce);
ulong Item_aot_set_4p(SCE_TASK *pSce);
ulong Aot_reset(SCE_TASK *pSce);
ulong Aot_on(SCE_TASK *pSce);
ulong Obj_model_set(SCE_TASK *pSce);
ulong Super_set(SCE_TASK *pSce);
ulong Super_on(SCE_TASK *pSce);
ulong Super_reset(SCE_TASK *pSce);
ulong Work_set(SCE_TASK *pSce);
ulong Parts_set(SCE_TASK *pSce);
ulong Speed_set(SCE_TASK *pSce);
ulong Add_speed(SCE_TASK *pSce);
ulong Add_aspeed(SCE_TASK *pSce);
ulong Pos_set(SCE_TASK *pSce);
ulong Dir_set(SCE_TASK *pSce);
ulong Member_set(SCE_TASK *pSce);
ulong Member_set2(SCE_TASK *pSce);
ulong Member_copy(SCE_TASK *pSce);
ulong Member_cmp(SCE_TASK *pSce);
ulong Member_calc(SCE_TASK *pSce);
ulong Member_calc2(SCE_TASK *pSce);
ulong Dir_ck(SCE_TASK *pSce);

/* sce2.c */
ulong Se_on(SCE_TASK *pSce);
ulong Sca_id_set(SCE_TASK *pSce);
ulong Sce_espr_on(SCE_TASK *pSce);
ulong Sce_espr_on2(SCE_TASK *pSce);
ulong Sce_espr3d_on(SCE_TASK *pSce);
ulong Sce_espr3d_on2(SCE_TASK *pSce);
ulong Sce_espr_kill(SCE_TASK *pSce);
ulong Sce_espr_kill2(SCE_TASK *pSce);
ulong Sce_espr_kill_mat(SCE_TASK *pSce);
ulong Sce_espr_control(SCE_TASK *pSce);
ulong Plc_motion(SCE_TASK *pSce);
ulong Plc_dest(SCE_TASK *pSce);
ulong Plc_gun(SCE_TASK *pSce);
ulong Plc_gun_eff(SCE_TASK *pSce);
ulong Plc_neck(SCE_TASK *pSce);
ulong Plc_ret(SCE_TASK *pSce);
ulong Plc_stop(SCE_TASK *pSce);
ulong Plc_flg(SCE_TASK *pSce);
ulong Plc_rot(SCE_TASK *pSce);
ulong Plc_cnt(SCE_TASK *pSce);
ulong Sce_em_set(SCE_TASK *pSce);
ulong Sce_em_rnd_set(SCE_TASK *pSce);
ulong Sce_key_ck(SCE_TASK *pSce);
ulong Sce_trg_ck(SCE_TASK *pSce);
ulong Sce_bgm_control(SCE_TASK *pSce);
ulong Sce_bgmtbl_set(SCE_TASK *pSce);
ulong Sce_fade_set(SCE_TASK *pSce);
ulong Sce_fade_adjust(SCE_TASK *pSce);
ulong Xa_on(SCE_TASK *pSce);
ulong Xa_vol(SCE_TASK *pSce);
ulong Se_vol(SCE_TASK *pSce);
ulong Sce_shake_on(SCE_TASK *pSce);
ulong Sce_line_start(SCE_TASK *pSce);
ulong Sce_line_main(SCE_TASK *pSce);
ulong Sce_line_end(SCE_TASK *pSce);
ulong Mizu_div_set(SCE_TASK *pSce);
ulong Keep_Item_ck(SCE_TASK *pSce);
ulong Sce_item_num_ck(SCE_TASK *pSce);
ulong Sce_Item_lost(SCE_TASK *pSce);
ulong Sce_item_take(SCE_TASK *pSce);
ulong Weapon_chg(SCE_TASK *pSce);
ulong Sce_item_get(SCE_TASK *pSce);
ulong Kage_set(SCE_TASK *pSce);
ulong Light_pos_set(SCE_TASK *pSce);
ulong Light_kido_set(SCE_TASK *pSce);
ulong Light_color_set(SCE_TASK *pSce);
ulong Light_pos_set2(SCE_TASK *pSce);
ulong Light_kido_set2(SCE_TASK *pSce);
ulong Light_color_set2(SCE_TASK *pSce);
ulong Sce_scr_move(SCE_TASK *pSce);
ulong Flr_set(SCE_TASK *pSce);
ulong Movie_on(SCE_TASK *pSce);
ulong Splc_ret(SCE_TASK *pSce);
ulong Splc_sce(SCE_TASK *pSce);
ulong Sce_partner_life_set(SCE_TASK *pSce);
ulong Mirror_set(SCE_TASK *pSce);
ulong Sce_parts_bomb(SCE_TASK *pSce);
ulong Sce_parts_down(SCE_TASK *pSce);
ulong Col_chg_set(SCE_TASK *pSce);
ulong Sce_pl_heal(SCE_TASK *pSce);
ulong Sce_status_set(SCE_TASK *pSce);
ulong Sce_em_line_ck(SCE_TASK *pSce);
ulong Sce_poison_ck(SCE_TASK *pSce);
ulong Sce_poison_cure(SCE_TASK *pSce);
ulong Sce_rumble_pulse(SCE_TASK *pSce);
ulong Sce_rumble_set(SCE_TASK *pSce);
ulong Sce_rumble_ramp(SCE_TASK *pSce);

/* sce_at.c */
void Sce_at(void);
long Water_ck(long Pos_x, long Pos_z);
uchar Floor_check(long check_x, long check_z, ulong nfloor);

#endif
