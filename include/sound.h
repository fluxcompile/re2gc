#ifndef SOUND_H
#define SOUND_H

/* Sound work, BGM tables and the streams. */

#include "os_types.h"

struct ENEMY_WORK;

/* A BGM file table entry. */
typedef struct BGM_TBL {
  char Name[10];          /* 0x00 */
  short Vol;              /* 0x0A */
  char Lr;                /* 0x0C */
  uchar Tbl[5];           /* 0x0D */
} BGM_TBL;

/* A BGM channel. */
typedef struct SEQ_CTR {
  uchar Status;           /* 0x00 */
  uchar Stop;             /* 0x01 */
  char Id;                /* 0x02 */
  uchar pad3;             /* 0x03 */
  ushort L;               /* 0x04 */
  ushort R;               /* 0x06 */
  uchar Vol;              /* 0x08 */
  char Tbl[5];            /* 0x09 */
} SEQ_CTR;

/* A stream file table entry. */
typedef struct STREAM_DAT {
  char name[16];          /* 0x00 */
  ulong v[4];             /* 0x10 */
} STREAM_DAT;

typedef struct STREAM_BGM {
  char name[12];          /* 0x00 */
  long loop_start;        /* 0x0C */
  long loop_end;          /* 0x10 */
} STREAM_BGM;

/* STREAM_FI.flags */
#define STREAM_OPEN 0x1
#define STREAM_LOOP_OPEN 0x2
#define STREAM_READ_DONE 0x4

/* One sndStream channel (fi[1] is the right channel of a stereo stream). */
typedef struct STREAM_FI {
  ulong id;               /* 0x00 SND_STREAMID */
  DVDFileInfo fh[2];      /* 0x04 */
  uchar *buf;             /* 0x7C */
  uchar *src;             /* 0x80 */
  char over;              /* 0x84 */
  char end;               /* 0x85 */
  uchar pad86[0x2];       /* 0x86 */
  long pos;               /* 0x88 */
  long end_ofs;           /* 0x8C */
  long size;              /* 0x90 */
  long len;               /* 0x94 */
  long loop_rest;         /* 0x98 */
  long unk9C;             /* 0x9C */
  long played;            /* 0xA0 */
  long top_ofs;           /* 0xA4 */
  uchar padA8[0x4];       /* 0xA8 */
  long state;             /* 0xAC */
  long align;             /* 0xB0 */
  long flags;             /* 0xB4 */
} STREAM_FI;

/* One stream channel pair. */
typedef struct STREAM {
  uchar base_name[0x32];  /* 0x000 */
  char name[0x106];       /* 0x032 */
  long busy;              /* 0x138 */
  STREAM_BGM *loop;       /* 0x13C */
  char stereo;            /* 0x140 */
  char status;            /* 0x141 */
  char loop_flg;          /* 0x142 */
  char vol;               /* 0x143 */
  char pan;               /* 0x144 */
  char span;              /* 0x145 */
  char auxa;              /* 0x146 */
  char auxb;              /* 0x147 */
  char unk148;            /* 0x148 */
  char base_vol;          /* 0x149 */
  uchar pad14A[0x2];      /* 0x14A */
  STREAM_FI fi[2];        /* 0x14C */
} STREAM;

/* A sound effect request slot (returned by Snd_req_get). */
typedef struct SE_REQ {
  ulong id;               /* 0x0 SND_VOICEID */
  ushort fid;             /* 0x4 */
  uchar vol;              /* 0x6 */
  uchar pan;              /* 0x7 */
  char base_flg;          /* 0x8 */
  uchar base_vol;         /* 0x9 */
  uchar padA[2];          /* 0xA */
} SE_REQ;

/* A loaded sound bank. */
typedef struct SND_BANK {
  long use;               /* 0x00 */
  uchar *buf;             /* 0x04 */
  uchar *proj;            /* 0x08 */
  uchar *sdir;            /* 0x0C */
  uchar pad10[4];         /* 0x10 */
} SND_BANK;

typedef struct SND_MAIN_WORK {
  long init_flg;          /* 0x000 */
  long state[2];          /* 0x004 thread states: 0 idle, 1 running, 2 done */
  long busy;              /* 0x00C */
  long unk10;             /* 0x010 */
  uchar pad14[4];         /* 0x014 */
  char read_name[0x3C];   /* 0x018 */
  long group_num;         /* 0x054 */
  long sub_no;            /* 0x058 */
  long sub_num;           /* 0x05C */
  long reverb;            /* 0x060 reverb */
  long bgm_bank[2];       /* 0x064 bank of each BGM channel */
  uchar st_resume[3];     /* 0x06C per stream channel */
  uchar se_resume[3];     /* 0x06F per SE request (type 6) */
  uchar pad72[0x6];       /* 0x072 */
  uchar thread[2][0x310]; /* 0x078 OSThread */
  uchar *stack;           /* 0x698 */
  long idle_state;        /* 0x69C */
  long idle_st_resume[3]; /* 0x6A0 stream channel was playing when the BGM was faded out */
  long idle_step;         /* 0x6AC BGM fade-out step (Snd_idle_fade_move) */
  long idle_bgm_vol;      /* 0x6B0 saved Volume_Bgm */
  char idle_st_vol[3];    /* 0x6B4 saved STREAM.vol */
  char idle_st_base[3];   /* 0x6B7 saved STREAM.base_vol */
  char idle_st_pan[3];    /* 0x6BA saved STREAM.pan */
  long idle_vol_add;      /* 0x6C0 volume step */
  long idle_fade_cnt;     /* 0x6C4 steps left */
  long idle_alpha;        /* 0x6C8 */
  long idle_key;          /* 0x6CC */
  long idle_bg_mode;      /* 0x6D0 */
  long idle_off;          /* 0x6D4 */
  long idle_timer;        /* 0x6D8 */
  DVDFileInfo fh;         /* 0x6DC */
  long group_load;        /* 0x718 */
  long pos;               /* 0x71C */
  uchar *buf;             /* 0x720 */
  long unk724;            /* 0x724 */
  long unk728;            /* 0x728 */
  long unk72C;            /* 0x72C */
  ulong aram_blk[20];     /* 0x730 ARAM block lengths (ARInit) */
  long unk780;            /* 0x780 */
  SND_BANK bank[14];      /* 0x784 */
  long se7_no;            /* 0x89C current se7 slot */
  char voice_path[0x104]; /* 0x8A0 loaded voice file path */
  long voice_flg;         /* 0x9A4 voice bank loaded */
  long voice_bank;        /* 0x9A8 voice bank index */
  SE_REQ se0[4];          /* 0x9AC request table, type 0 (Snd_req_get) */
  SE_REQ se1[32];         /* 0x9DC type 1 */
  SE_REQ se3[32];         /* 0xB5C type 3 */
  SE_REQ se[48];          /* 0xCDC type 2 */
  SE_REQ se4[22];         /* 0xF1C type 4 */
  STREAM st[3];           /* 0x1024 */
  SE_REQ se6[2];          /* 0x1858 type 6 */
  SE_REQ se7[2];          /* 0x1870 type 7 */
  SE_REQ se8[1];          /* 0x1888 type 8 */
  uchar pad1894[4];       /* 0x1894 */
} SND_MAIN_WORK;

extern SEQ_CTR Seq_ctr[3];
extern SND_MAIN_WORK Snd_work;

extern ulong Bgm_req[30];
extern long Bgm_req_num;
extern long Cd_vol;
extern long Snd_out_mode;
extern const float Gxt_lod_zero;
extern long Seq_fade_time[3];
extern char Snd_core_name[0x1];
extern char *Snd_main_file_tbl[64];
extern char Snd_main_tbl[59][3];
extern long Snd_req_flg;
extern char *Snd_sub_file_tbl[70];
extern char Snd_sub_tbl[56][2];
extern STREAM_DAT Stream_arms_tbl[1];
extern STREAM_DAT Stream_bgm_tbl[70];
extern STREAM_DAT Stream_core_tbl[22];
extern STREAM_DAT Stream_die_tbl[8];
extern STREAM_DAT Stream_door_tbl[1];
extern STREAM_DAT Stream_enem_tbl[72];
extern STREAM_DAT Stream_room_tbl[235];
extern STREAM_DAT Stream_voice_tbl[];
extern BGM_TBL Sub_bgm_tbl[68];
extern long Tbl_set_init_flg;

extern char Snd_door_name[0x3C];
extern char Vab_id[0x7];
extern uchar Volume_Bgm;
extern uchar Volume_Se;

extern char Snd_arms_name[0x3C];
extern char Snd_enem_name[0x3C];
extern char Snd_room_name[0x3C];

extern uchar *pEdt_adr[6];
extern uchar *pVh_tbl[5];

/* SND.c */
void Snd_sys_init(void);
void Snd_sys_init2(void);
void Snd_sys_Allvoff(void);
void func_5EEE8(void);
void Snd_sys_init_sub2(void);
void Snd_sys_stereo(uchar a);
void Snd_sys_core_set_pl(uchar No);
void Snd_sys_core_set(uchar No, uchar Mode);
void Snd_sys_arms_set(uchar No);
void Snd_sys_room_set(void);
void Snd_sys_enem_set(void);
void Snd_sys_pset(void);
void Snd_bgm_set(void);
void Snd_bgm_ck(void);
void Snd_bgm_play_ck(void);
char Snd_bgm_main(void);
char Snd_bgm_sub(void);
void Snd_bgm_fade_ON(uchar Time, uchar Mode);
void Snd_req_queue_start(void);
void Snd_bgm_ctr(ulong Ctr);
void Snd_bgm_tbl_set(ulong Ctr);
void Snd_se_stad(ulong Id, void *pPos);
void Snd_se_enem(uchar No, struct ENEMY_WORK *pEm);
void Snd_se_walk(ushort a, ushort b, struct ENEMY_WORK *pEm);
void Snd_se_call(void);
short Snd_se_dir_ck(long B_x, long B_z, long T_x, long T_z);
void Snd_bgm_pause();
void Xa_load(ulong a, ulong No);
void Xa_start(void);
void Xa_play(ulong a, ulong No);
void Xa_stop(void);
void Xa_control(void);
long Snd_cut_ck(long Stage, long Room, long Cut);
long Snd_r700_ck(void);
long Snd_file_load(char *pName, void *pBuf, long Mode);

/* snd_sub.c */
long Dvd_load_alloc(char *name, void **out);
long Dvd_load_copy(char *name, void *dst);
void Ambient_scale_set(uchar r, uchar g, uchar b);
long Snd_drv_init();
long Snd_drv_exit(void);
long Snd_common_load(void);
long Snd_load_ck(long no);
long Snd_data_free(long n);
long Snd_bgm_suspend(void);
long Snd_bgm_resume(void);
long Snd_pause(void);
long Snd_bgm_queue_flush(void);
long Snd_idle_fade_move(void);
long Snd_idle_fade_ret(void);
long Snd_bgm_suspend_clr(void);
long Snd_output_mode_set(long mode);
long Snd_bank_close();
long Snd_load(long type, long no, long sub, long mode);
long Snd_play(long type, long no, long pan);
long Snd_all_stop(long n);
long Snd_all_key_off(void);
long Snd_play_ck(long type, long no);
long Snd_vol_set(long type, long no, long vol);
long Snd_base_vol_set(long type, long no, long vol);
long Snd_vol_get(long type, long no);
long Snd_pan_set(long type, long no, long pan);
long Snd_stop(long type, long no);
long Dvd_drive_ck(void);

/* stream_pcm.c */
long Stream_open(STREAM *s, char *name);
long Stream_play(STREAM *s);
long Stream_stop(STREAM *s);
long Stream_close(STREAM *s);

#endif
