#include "re2.h"
#include "debug_print.h"
#include "gc_misc.h"
#include "gxt.h"
#include "heap.h"
#include "movie.h"
#include "msl_func.h"
#include "musyx_func.h"
#include "os_func.h"
#include "pad.h"
#include "sce.h"
#include "shi_han.h"
#include "sound.h"
#include "sub.h"
#include "system.h"

/* Sound driver: sound banks, sound effects, BGM and the stream/door sound requests. */

/* A voice table entry (Snd_voice_pl0_tbl, Snd_voice_pl1_tbl): name, file, number. */
typedef struct VOICE_TBL {
  char *name;             /* 0x0 */
  char *file;             /* 0x4 */
  char *no;               /* 0x8 */
} VOICE_TBL;                /* 0xC */

/* A sound bank table entry: name, first sound id, request slot masks. */
typedef struct SND_ITEM {
  char name[8];           /* 0x00 */
  long no;                /* 0x08 */
  long a;                 /* 0x0C */
  long b;                 /* 0x10 */
} SND_ITEM;                 /* 0x14 */

/* DVDFileInfo of the Dolphin SDK and 0x20 bytes that nothing uses. */
typedef struct DVD_LOAD_INFO {
  uchar cb[0x30];         /* 0x00 DVDCommandBlock */
  ulong startAddr;        /* 0x30 */
  long length;            /* 0x34 */
  void *callback;         /* 0x38 */
  uchar pad3C[0x20];      /* 0x3C */
} DVD_LOAD_INFO;            /* 0x5C */

/* Arguments of the loader thread Snd_bgm_load_thread. */
typedef struct SND_LOAD_REQ {
  char name[0x14];        /* 0x00 */
  long a;                 /* 0x14 */
  long b;                 /* 0x18 */
  long pad1C;             /* 0x1C */
} SND_LOAD_REQ;             /* 0x20 */

/* Heap functions given to sndSetHooks. */
typedef struct SND_HOOKS {
  void *(*malloc)(ulong size); /* 0x0 */
  void (*free)(void *addr);    /* 0x4 */
} SND_HOOKS;                /* 0x8 */

void *Snd_common_load_thread(void *arg);
long Snd_se_all_off(void);
void *Snd_heap_alloc(ulong size);
void Snd_heap_free(void *p);
void Satoh_main(void);
long Snd_item_search(char *name, long type, long *a, long *b, long *no);
long Snd_bank_set(long type, long no, long sub, long mode);
long Snd_foot_bank_load(long stage, long room);
long Snd_bank_name_make(char *name, char *path, long type, long no, long sub, long mode);
long Snd_req_set(long type, long no, long id, long room);
long Snd_bank_read(char *name, long a, long b);
uchar *Snd_upload_cb(long unused, long size);
SE_REQ *Snd_req_get(long type, long no);
long Snd_bgm_load(char *name, long a, long b);
void *Snd_bgm_load_thread(void *arg);
long Snd_voice_bank_load(char *name, long stage, long a, long mode);
ulong Snd_bank_size_get(char *name, long type, ulong *out);
long Snd_stream_open(long type, long no, long ch, long mode);

extern SND_ITEM Snd_room1_item_tbl[];
extern long Snd_room1_item_num;
extern SND_ITEM Snd_room2_item_tbl[];
extern long Snd_room2_item_num;
extern SND_ITEM Snd_room3_item_tbl[];
extern long Snd_room3_item_num;
extern SND_ITEM Snd_room4_item_tbl[];
extern long Snd_room4_item_num;
extern SND_ITEM Snd_room5_item_tbl[];
extern long Snd_room5_item_num;
extern SND_ITEM Snd_room6_item_tbl[];
extern long Snd_room6_item_num;
extern SND_ITEM Snd_room7_item_tbl[];
extern long Snd_room7_item_num;
extern SND_ITEM Snd_room8_item_tbl[];
extern long Snd_room8_item_num;
extern SND_ITEM Snd_enemy_item_tbl[];
extern long Snd_enemy_item_num;
extern VOICE_TBL Snd_voice_pl0_tbl[];
extern VOICE_TBL Snd_voice_pl1_tbl[];

#ifndef DOL
const float Gxt_lod_zero = 0.0f;
#endif

/* Stream file of each main BGM number. */
char *Snd_main_file_tbl[64] = {
  "main00_1", "main01", "main02", "main03", "main04", "main05", "main06", "main07",
  "main08", "main09", "main0a", "main00", "main0c", "main0d", "main0e", "main0f",
  "main10", "main11", "main12", "main13", "main14", "main15", "main16", "main17",
  "main18", "main19", "main1a", "main1b", "main1c", "main1d", "main1e", "main1f",
  "main20", "main21", "main22", "main23", "main24", "main25", "main26", "main27",
  "main28", "main29", "main2a", "main2b", "main2c", "main2d", "main2e", "main2f",
  "main30", "main31", "", "main33", "main34", "main35", "main36", "main37",
  "main38", "main39", "", "main00_2", "main04_1", "main0f_1", "main14_1", "main1b",
};

/* Main BGM numbers of the three stream channels, -1 for none. */
char Snd_main_tbl[59][3] = {
  {0, 11, 59}, {1, -1, -1}, {2, -1, -1}, {3, -1, -1}, {4, 60, -1}, {5, -1, -1}, {6, -1, -1}, {7, -1, -1},
  {8, -1, -1}, {-1, -1, -1}, {10, -1, -1}, {0, 59, -1}, {12, -1, -1}, {13, -1, -1}, {14, -1, -1}, {15, 61, -1},
  {16, -1, -1}, {17, -1, -1}, {18, -1, -1}, {19, -1, -1}, {20, 62, -1}, {21, -1, -1}, {22, -1, -1}, {23, -1, -1},
  {24, -1, -1}, {25, -1, -1}, {26, -1, -1}, {27, -1, -1}, {28, -1, -1}, {29, -1, -1}, {30, -1, -1}, {31, -1, -1},
  {32, -1, -1}, {33, -1, -1}, {34, -1, -1}, {35, -1, -1}, {36, -1, -1}, {37, -1, -1}, {38, -1, -1}, {39, -1, -1},
  {40, -1, -1}, {41, -1, -1}, {42, -1, -1}, {43, -1, -1}, {44, -1, -1}, {45, -1, -1}, {46, -1, -1}, {47, -1, -1},
  {48, -1, -1}, {49, -1, -1}, {50, -1, -1}, {51, -1, -1}, {52, -1, -1}, {53, -1, -1}, {54, -1, -1}, {55, -1, -1},
  {56, -1, -1}, {57, -1, -1}, {58, -1, -1},
};

/* Name of each sub BGM number. */
char *Snd_sub_file_tbl[70] = {
  "sbb_00", "sbb_01", "sbb_02", "sbb_03", "sbb_04", "sbb_05", "sbb_2f_1", "main16",
  "main04_1", "sbb_09", "sbb_0a", "sbb_0b", "sbb_0c", "sbb_0d", "sbb_0e", "sbb_0f",
  "sbb_10", "sbb_11", "sbb_12", "sbb_13", "sbb_14", "sbb_15", "sbb_16", "sbb_17",
  "sbb_18", "", "sbb_1a", "sbb_1b", "sbb_1c", "main0f", "sbb_1e", "sbb_1f",
  "sbb_20", "sbb_21", "sbb_22", "sbb_23", "sbb_24", "", "sbb_26", "sbb_27",
  "sbb_28", "sbb_29", "sbb_2a", "main14", "main1b", "sbb_2d", "sbb_2e", "sbb_2f",
  "sbb_30", "main0a", "sbb_32", "sbb_33", "sbb_34", "sbb_35", "sbb_36", "sbb_37",
  "sbb_36", "sbb_39", "sbb_3a", "sbb_3b", "main12", "sbb_20", "sbb_3e", "sbb_3f",
  "sbb_40", "sbb_41", "sbb_42", "sbb_43", "sbb_44", "sbb_2f_1",
};

/* Sub BGM numbers of the two BGM channels, -1 for none. */
char Snd_sub_tbl[56][2] = {
  {0, -1}, {1, -1}, {2, -1}, {3, -1}, {4, -1}, {5, -1}, {6, -1}, {7, -1},
  {8, 9}, {10, 11}, {10, 12}, {13, -1}, {14, -1}, {15, -1}, {16, -1}, {17, 18},
  {19, -1}, {20, 21}, {22, 23}, {20, 24}, {26, -1}, {27, -1}, {32, 28}, {35, 43},
  {30, 31}, {32, 33}, {30, 34}, {29, -1}, {36, -1}, {37, -1}, {38, -1}, {40, -1},
  {39, 46}, {41, -1}, {42, -1}, {44, -1}, {45, -1}, {47, 48}, {49, -1}, {50, -1},
  {50, 51}, {50, 52}, {56, 53}, {54, -1}, {62, -1}, {57, -1}, {63, -1}, {59, 55},
  {60, -1}, {58, -1}, {20, 64}, {65, 66}, {67, -1}, {68, -1}, {37, 11}, {47, 69},
};

/* Request slots of each sound type. */
long Snd_req_num[9] = {4, 32, 48, 32, 22, 3, 2, 2, 1};

#pragma cplusplus on
extern "C" {
long D_snd_sub_59160;
DVD_LOAD_INFO Dvd_load_info;
long Snd_ai_buf_no __attribute__((aligned(32)));
uchar Snd_ai_buf[2][0x3C0] __attribute__((aligned(32)));
#ifdef DOL
long Snd_heap_total[2]; /* only the first is used */
#else
long Snd_heap_total[1];
long Snd_out_mode;
#endif
SND_LOAD_REQ Snd_bgm_load_req;
}
#pragma cplusplus off

long Dvd_load_alloc(char *name, void **out) {
  long wait;
  ulong t;
  ulong alen;
  long len;
  void *p;

  wait = 600;
  while ((Sys_work.Flg & SYSF_STREAM_READ) && wait != 0) {
    if (Dvd_err_loop() == 0) {
      t = VIGetRetraceCount();
      while (t == VIGetRetraceCount()) {
      }
    }
    wait--;
  }
  if (DVDOpen(name, &Dvd_load_info) == 0) {
    DEBUG_PRINT("open error %s wait %d", name, wait);
    return 0;
  }
  len = Dvd_load_info.length;
  alen = (len + 31) & ~31;
  p = Sys_heap_alloc_end(&Sys_heap, alen);
  if (p == 0) {
    DVDClose(&Dvd_load_info);
    return 0;
  }
  Dvd_read((DVDFileInfo *)&Dvd_load_info, p, alen, 0, 0);
  DVDClose(&Dvd_load_info);
  *out = p;
  return len;
}

long Dvd_load_copy(char *name, void *dst) {
  long wait;
  ulong t;
  long len;
  ulong alen;
  void *p;

  wait = 600;
  while ((Sys_work.Flg & SYSF_STREAM_READ) && wait != 0) {
    if (Dvd_err_loop() == 0) {
      t = VIGetRetraceCount();
      while (t == VIGetRetraceCount()) {
      }
    }
    wait--;
  }
  if (DVDOpen(name, &Dvd_load_info) == 0) {
    DEBUG_PRINT("open error %s wait %d", name, wait);
    return 0;
  }
  len = Dvd_load_info.length;
  alen = (len + 31) & ~31;
  p = Sys_heap_alloc_end(&Sys_heap, alen);
  if (p == 0) {
    DEBUG_PRINT("no memory for %08x", dst);
    DVDClose(&Dvd_load_info);
    return 0;
  }
  Dvd_read((DVDFileInfo *)&Dvd_load_info, p, alen, 0, 0);
  DVDClose(&Dvd_load_info);
  memcpy(dst, p, len);
  Sys_heap_free(&Sys_heap, p);
  return len;
}

#ifndef DOL
void Ambient_scale_set(uchar r, uchar g, uchar b) {
  float f;

  f = r;
  f *= Ambient_scale[0];
  if (f > 255.0f) {
    f = 255.0f;
  }
  r = f;
  f = g;
  f *= Ambient_scale[1];
  if (f > 255.0f) {
    f = 255.0f;
  }
  g = f;
  f = b;
  f *= Ambient_scale[2];
  if (f > 255.0f) {
    f = 255.0f;
  }
  b = f;
  Light_amb_set(r, g, b, 255);
}
#endif

long Snd_drv_init(void) {
  SND_HOOKS hooks = {Snd_heap_alloc, Snd_heap_free};
  long i;

  if (Snd_work.init_flg != 0) {
    return 1;
  }
  memset(&Snd_work, -1, 0x1898);
  Snd_work.group_num = 0;
  Snd_work.unk10 = 0;
  Snd_work.idle_state = 0;
  Snd_work.idle_step = 0;
  Snd_work.idle_timer = 3600;
  Snd_work.idle_alpha = 0;
  Snd_work.se7_no = 0;
  Snd_work.idle_key = 0;
  memset(Snd_work.st, 0, sizeof(Snd_work.st));
  Snd_work.bank[0].buf = Sys_heap_alloc(&Sys_heap, 0x2300);
  Snd_work.bank[0].use = 0;
  Snd_work.bank[1].buf = Sys_heap_alloc(&Sys_heap, 0x3400);
  Snd_work.bank[1].use = 0;
  for (i = 2; i < 14; i++) {
    Snd_work.bank[i].buf = Sys_heap_alloc(&Sys_heap, 0xF00);
    memset(Snd_work.bank[i].buf, 0, 0xF00);
    Snd_work.bank[i].use = 0;
  }
  Snd_work.voice_bank = -1;
  Snd_work.state[0] = Snd_work.state[1] = 0;
  for (i = 0; i < 3; i++) {
    Snd_work.st[i].status = 0;
    Snd_work.st[i].fi[0].buf = Sys_heap_alloc(&Sys_heap, 0x3E820);
    Snd_work.st[i].fi[0].src = Sys_heap_alloc(&Sys_heap, 0x1F410);
    Snd_work.st[i].fi[1].buf = Sys_heap_alloc(&Sys_heap, 0x3E820);
    Snd_work.st[i].fi[1].src = Sys_heap_alloc(&Sys_heap, 0x1F410);
    DEBUG_PRINT("stream buffers %08x %08x %08x %08x", Snd_work.st[i].fi[0].buf, Snd_work.st[i].fi[0].src,
                Snd_work.st[i].fi[1].buf, Snd_work.st[i].fi[1].src);
  }
  ARInit(Snd_work.aram_blk, 20);
  ARQInit();
  ARGetSize();
  AIInit(0);
  AIInitDMA(Snd_ai_buf[Snd_ai_buf_no], 0x3C0);
  AIStartDMA();
  AISetDSPSampleRate(0);
  sndSetHooks(&hooks);
  sndInit(32, 0, 32, 1, 0, 0x1000000);
  sndVolume(127, 0, 255);
  sndMasterVolume(127, 0, 0, 0);
  Volume_Se = 100;
  Snd_work.unk724 = 100;
  Snd_work.unk728 = 100;
  Snd_work.unk72C = 100;
  Snd_work.reverb = 64;
  sndSetSampleDataUploadCallback((void *(*)(ulong, ulong))Snd_upload_cb, 0xA000);
  Snd_work.stack = Sys_heap_alloc(&Sys_heap, 0x1000);
  Snd_work.busy = 0;
  Snd_work.init_flg = 1;
  return 1;
}

long Snd_drv_exit(void) {
  long i;

  for (i = 0; i < 14; i++) {
    if (Snd_work.bank[i].buf != 0) {
      Sys_heap_free(&Sys_heap, Snd_work.bank[i].buf);
    }
  }
  for (i = 0; i < 3; i++) {
    DVDClose(&Snd_work.st[i].fi[0].fh[0]);
    DVDClose(&Snd_work.st[i].fi[1].fh[0]);
    Sys_heap_free(&Sys_heap, Snd_work.st[i].fi[0].buf);
    Sys_heap_free(&Sys_heap, Snd_work.st[i].fi[1].buf);
    Sys_heap_free(&Sys_heap, Snd_work.st[i].fi[0].src);
    Sys_heap_free(&Sys_heap, Snd_work.st[i].fi[1].src);
  }
  Snd_data_free(0);
  sndPopGroup();
  sndPopGroup();
  sndQuit();
  ARQReset();
  AIReset();
  Snd_work.init_flg = 0;
  return 1;
}

long Snd_common_load(void) {
  Snd_work.state[1] = 1;
  Sys_work.Flg |= SYSF_BUSY;
  memset(Snd_work.stack, 0, 0x1000);
  if (OSCreateThread(Snd_work.thread[1], Snd_common_load_thread, 0, Snd_work.stack + 0xFFC, 0xFFC, 10, 1) == 0) {
    DEBUG_MES("OSCreateThread error");
  }
  OSResumeThread(Snd_work.thread[1]);
  return 1;
}

long Snd_load_ck(long no) {
  switch (Snd_work.state[no]) {
  case 0:
    return 1;
  case 1:
    return 0;
  case 2:
    if (OSIsThreadTerminated(Snd_work.thread[no]) == 1) {
      Snd_work.state[no] = 0;
      Sys_work.Flg &= ~SYSF_BUSY;
      return 1;
    }
  }
  return 0;
}

void *Snd_common_load_thread(void *arg) {
  char name[0x100];

  sprintf(name, "sound/door/door.dat");
  Snd_bank_read(name, 0, 0);
  sprintf(name, "sound/arms/arms.dat");
  Snd_bank_read(name, 1, 0);
  Snd_work.state[1] = 2;
  return 0;
}

long Snd_data_free(long n) {
  long i;
  long num;

  Sys_work.Flg |= SYSF_BUSY;
  DEBUG_PRINT("mode %d", n);
  switch (n) {
  case 0:
    Snd_all_stop(0);
    while (Snd_work.group_num > 0) {
      DEBUG_PRINT("groups %d", Snd_work.group_num);
      if (sndPopGroup() == 0) {
        DEBUG_MES("sndPopGroup error");
      }
      Snd_work.group_num--;
    }
    Snd_work.bgm_bank[0] = Snd_work.bgm_bank[1] = 0;
    for (i = 2; i < 14; i++) {
      if (Snd_work.bank[i].use == 1) {
        DEBUG_PRINT("bank %d state %d", i, Snd_work.bank[i].use);
        Snd_work.bank[i].use = 0;
      }
    }
    memset(Snd_work.voice_path, 0, sizeof(Snd_work.voice_path));
    Snd_work.voice_flg = 0;
    break;
  case 1:
    for (i = 0; i < 3; i++) {
      if (Snd_work.st[i].status != 0) {
        Stream_close(&Snd_work.st[i]);
      }
    }
    break;
  case 2:
    num = Snd_work.group_num;
    if (Snd_work.bgm_bank[0] != 0) {
      num--;
    }
    if (Snd_work.bgm_bank[1] != 0) {
      num--;
    }
    while (num > 0) {
      DEBUG_PRINT("groups %d", num);
      if (sndPopGroup() == 0) {
        DEBUG_MES("sndPopGroup error");
      }
      num--;
      Snd_work.group_num--;
    }
    for (i = 2; i < 14; i++) {
      DEBUG_PRINT("bank %d state %d, keep %d %d", i, Snd_work.bank[i].use, Snd_work.bgm_bank[0],
                  Snd_work.bgm_bank[1]);
      if (Snd_work.bank[i].use == 1 && i != Snd_work.bgm_bank[0] && i != Snd_work.bgm_bank[1]) {
        DEBUG_PRINT("bank %d state %d", i, Snd_work.bank[i].use);
        Snd_work.bank[i].use = 0;
      }
    }
    memset(Snd_work.voice_path, 0, sizeof(Snd_work.voice_path));
    Snd_work.voice_flg = 0;
    break;
  case 3:
    Snd_all_stop(1);
    while (Snd_work.group_num > 0) {
      DEBUG_PRINT("groups %d", Snd_work.group_num);
      if (sndPopGroup() == 0) {
        DEBUG_MES("sndPopGroup error");
      }
      Snd_work.group_num--;
    }
    Snd_work.bgm_bank[0] = Snd_work.bgm_bank[1] = 0;
    for (i = 2; i < 14; i++) {
      if (Snd_work.bank[i].use == 1) {
        DEBUG_PRINT("bank %d state %d", i, Snd_work.bank[i].use);
        Snd_work.bank[i].use = 0;
      }
    }
    memset(Snd_work.voice_path, 0, sizeof(Snd_work.voice_path));
    Snd_work.voice_flg = 0;
    break;
  }
  Sys_work.Flg &= ~SYSF_BUSY;
  return 1;
}

#pragma auto_inline off
long Snd_bgm_suspend(void) {
  long i;
  SE_REQ *p;

  if (Snd_work.init_flg == 0) {
    return 1;
  }
  DEBUG_PRINT("busy %d", Snd_work.busy);
  if (Snd_work.busy != 0) {
    DEBUG_PRINT("already busy %d", Snd_work.busy);
    return 1;
  }
  Snd_work.st_resume[0] = Snd_work.st_resume[1] = Snd_work.st_resume[2] = 0;
  Snd_work.se_resume[0] = Snd_work.se_resume[1] = Snd_work.se_resume[2] = 0;
  for (i = 0; i < 3; i++) {
    DEBUG_PRINT("stream %d status %d", i, Snd_work.st[i].status);
    if (Snd_work.st[i].status == 3) {
      Stream_close(&Snd_work.st[i]);
      Snd_work.st_resume[i] = 1;
    }
  }
  for (i = 0; i < 2; i++) {
    p = Snd_req_get(6, i);
    if (p->id != -1) {
      if (sndFXKeyOff(p->id) == 0) {
        (void)0;
      } else {
        sndFXCtrl(p->id, 7, 0);
        Snd_work.se_resume[i] = 1;
      }
    }
  }
  return 1;
}
#pragma auto_inline on

long Snd_bgm_resume(void) {
  long i;
  SE_REQ *p;
  long vol;

  if (Snd_work.init_flg == 0) {
    return 1;
  }
  DEBUG_PRINT("busy %d", Snd_work.busy);
  if (Snd_work.busy != 0) {
    DEBUG_PRINT("already busy %d", Snd_work.busy);
    return 1;
  }
  Snd_work.busy = 1;
  DEBUG_PRINT("restart streams %d %d %d", Snd_work.st_resume[0], Snd_work.st_resume[1], Snd_work.st_resume[2]);
  DEBUG_PRINT("stage %d room %d cut %d flag %x", G.Stage_no, G.Room_no, G.Cut_no, G.System_flg & SYS_DOOR);
#if defined(DOL) || defined(CLAIRE)
  if ((G.Stage_no == 3 && G.Room_no == 4 && (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 5 && G.Room_no == 23 && (G.Room_flg[0] & 0x40000000) && (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 4 && G.Room_no == 4 && G.Cut_no == 7 && (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 1 && G.Room_no == 27 && G.Cut_no == 15 && G.pSce_aot_on->Next_stage == 2 &&
         G.pSce_aot_on->Next_room == 8 && G.pSce_aot_on->Next_cut == 0 && (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 2 && G.Room_no == 0 && G.Cut_no == 3 && (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 5 && G.Room_no == 4 && G.Cut_no == 6 && (G.Status_flg & STAT_SCENARIO_B) &&
         (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 2 && G.Room_no == 10 && G.Cut_no == 5 && (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 3 && G.Room_no == 12 && G.Cut_no == 3 && (G.System_flg & SYS_EX) == 0)) {
#else
  if ((G.Stage_no == 3 && G.Room_no == 4 && (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 5 && G.Room_no == 23 && (G.Room_flg[0] & 0x40000000) && (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 4 && G.Room_no == 4 && G.Cut_no == 7 && (G.System_flg & SYS_EX) == 0) ||
        (G.Stage_no == 1 && G.Room_no == 27 && G.Cut_no == 15 && G.pSce_aot_on->Next_stage == 2 &&
         G.pSce_aot_on->Next_room == 8 && G.pSce_aot_on->Next_cut == 0 && (G.System_flg & SYS_EX) == 0)) {
#endif
    Snd_work.se_resume[0] = Snd_work.se_resume[1] = Snd_work.se_resume[2] = 0;
    Snd_work.st_resume[0] = Snd_work.st_resume[1] = Snd_work.st_resume[2] = 0;
    Snd_work.busy = 0;
    return 1;
  }
  if (G.Stage_no == 0 && G.Room_no == 8 && G.Cut_no == 15) {
    Snd_work.st_resume[0] = 0;
  }
  if (G.Stage_no == 0 && G.Room_no == 18 && G.Cut_no == 0) {
    Seq_fade_time[0] = Seq_fade_time[1] = Seq_fade_time[2] = 0;
  }
#if !defined(DOL) && !defined(CLAIRE)
  if (G.Stage_no == 5 && G.Room_no == 17 && G.Cut_no == 8) {
    Snd_work.st_resume[0] = 1;
  }
#endif
  for (i = 0; i < 3; i++) {
    if (Snd_work.st_resume[i] == 1) {
      vol = Snd_work.st[i].vol;
      Stream_open(&Snd_work.st[i], (char *)&Snd_work.st[i]);
      Snd_work.st[i].vol = vol;
    }
  }
  for (i = 0; i < 3; i++) {
    if (Snd_work.st_resume[i] == 1) {
      Stream_play(&Snd_work.st[i]);
      Snd_work.st_resume[i] = 0;
    }
  }
#if !defined(DOL) && !defined(CLAIRE)
  if (G.Stage_no == 5 && G.Room_no == 17 && G.Cut_no == 8) {
    Snd_work.se_resume[1] = 0;
    Snd_work.busy = 0;
    return 1;
  }
  if (G.Stage_no == 3 && G.Room_no == 16 && G.Cut_no == 6) {
    Snd_work.se_resume[0] = Snd_work.se_resume[1] = Snd_work.se_resume[2] = 0;
    Snd_work.busy = 0;
    return 1;
  }
#endif
  if (G.Stage_no == 3 && G.Room_no == 7 && G.Cut_no == 0 && Snd_work.se_resume[1] != 0) {
    Snd_work.se_resume[1] = 0;
  }
#if defined(DOL) || defined(CLAIRE)
  if ((G.Stage_no == 1 && G.Room_no == 25 && G.Cut_no == 1) ||
        (G.Stage_no == 5 && G.Room_no == 12 && G.Cut_no == 0) ||
        (G.Stage_no == 0 && G.Room_no == 8 && G.Cut_no == 15) ||
        (G.Stage_no == 0 && G.Room_no == 20) ||
        (G.Stage_no == 4 && G.Room_no == 5 && (G.Status_flg & STAT_SCENARIO_B) == 0) ||
        (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 3) ||
        (G.Stage_no == 0 && G.Room_no == 21 && G.Cut_no == 2) ||
        (G.Stage_no == 2 && G.Room_no == 8 && G.Cut_no == 1) ||
        (G.Stage_no == 5 && G.Room_no == 20) ||
        (G.Stage_no == 3 && G.Room_no == 12 && G.Cut_no == 3)) {
#else
  if ((G.Stage_no == 1 && G.Room_no == 25 && G.Cut_no == 1) ||
        (G.Stage_no == 5 && G.Room_no == 12 && G.Cut_no == 0) ||
        (G.Stage_no == 0 && G.Room_no == 8 && G.Cut_no == 15) ||
        (G.Stage_no == 0 && G.Room_no == 20) ||
        (G.Stage_no == 4 && G.Room_no == 5 && (G.Status_flg & STAT_SCENARIO_B) == 0) ||
        (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 3) ||
        (G.Stage_no == 2 && G.Room_no == 1 && G.Cut_no == 1) ||
        (G.Stage_no == 2 && G.Room_no == 1 && G.Cut_no == 0) ||
        (G.Stage_no == 0 && G.Room_no == 19 && G.Cut_no == 5) ||
        (G.Stage_no == 2 && G.Room_no == 4 && G.Cut_no == 1) ||
        (G.Stage_no == 3 && G.Room_no == 16 && G.Cut_no == 6) ||
        (G.Stage_no == 5 && G.Room_no == 4 && (G.Status_flg & STAT_SCENARIO_B))) {
#endif
    Snd_work.se_resume[0] = Snd_work.se_resume[1] = Snd_work.se_resume[2] = 0;
    Snd_work.busy = 0;
    return 1;
  }
#if defined(DOL) || defined(CLAIRE)
  if (G.Stage_no == 1 && G.Room_no == 27 && G.Cut_no == 2) {
    Snd_work.se_resume[1] = 0;
  }
  if (G.Stage_no == 3 && G.Room_no == 0 && G.Cut_no == 0) {
    Snd_work.se_resume[1] = 0;
  }
  if (G.Stage_no == 3 && G.Room_no == 8 && G.Cut_no == 10 && (G.Status_flg & STAT_SCENARIO_B) == 0) {
    Snd_work.se_resume[1] = 0;
  }
#endif
  for (i = 0; i < 2; i++) {
    if (Snd_work.se_resume[i] == 1) {
      p = Snd_req_get(6, i);
      if (G.Stage_no == 6 && G.Room_no == 2 && (G.Status_flg & STAT_SCENARIO_B)) {
        p->vol = 100;
      }
      if ((p->id = sndFXStartEx((ushort)(ulong)p->fid, 0xFF, 0xFF, 0)) == 0xFFFFFFFF) {
      }
      vol = p->vol * p->base_vol / 127;
      vol = vol * Volume_Bgm / 100;
      if (sndFXCtrl(p->id, 7, vol) == 0) {
        DEBUG_MES("sndFXCtrl error");
      }
      if (sndFXCtrl(p->id, 10, p->pan) == 0) {
        DEBUG_MES("sndFXCtrl error");
      }
    }
    Snd_work.se_resume[i] = 0;
  }
  Snd_work.busy = 0;
  return 1;
}

#ifndef DOL
#pragma auto_inline off
long Snd_se_all_off(void) {
  long i;

  for (i = 0; i < 4; i++) {
    if (sndFXCheck(Snd_work.se0[i].id) != 0xFFFFFFFF) {
      DEBUG_PRINT("se0 %d id %08x", i, Snd_work.se0[i].id);
      sndFXCtrl(Snd_work.se0[i].id, 7, 0);
      sndFXKeyOff(Snd_work.se0[i].id);
    }
  }
  for (i = 0; i < 32; i++) {
    if (sndFXCheck(Snd_work.se1[i].id) != 0xFFFFFFFF) {
      DEBUG_PRINT("se1 %d id %08x", i, Snd_work.se1[i].id);
      sndFXCtrl(Snd_work.se1[i].id, 7, 0);
      sndFXKeyOff(Snd_work.se1[i].id);
    }
  }
  for (i = 0; i < 32; i++) {
    if (sndFXCheck(Snd_work.se3[i].id) != 0xFFFFFFFF) {
      DEBUG_PRINT("se3 %d id %08x", i, Snd_work.se3[i].id);
      sndFXCtrl(Snd_work.se3[i].id, 7, 0);
      sndFXKeyOff(Snd_work.se3[i].id);
    }
  }
  for (i = 0; i < 48; i++) {
    if (sndFXCheck(Snd_work.se[i].id) != 0xFFFFFFFF) {
      DEBUG_PRINT("se %d id %08x", i, Snd_work.se[i].id);
      if (sndFXCtrl(Snd_work.se[i].id, 7, 0) == 0) {
        DEBUG_MES("sndFXCtrl error");
      }
      if (sndFXKeyOff(Snd_work.se[i].id) == 0) {
        DEBUG_MES("sndFXKeyOff error");
      }
    }
  }
  for (i = 0; i < 22; i++) {
    if (sndFXCheck(Snd_work.se4[i].id) != 0xFFFFFFFF) {
      DEBUG_PRINT("se4 %d id %08x", i, Snd_work.se4[i].id);
      sndFXCtrl(Snd_work.se4[i].id, 7, 0);
      sndFXKeyOff(Snd_work.se4[i].id);
    }
  }
  for (i = 0; i < 2; i++) {
    if (sndFXCheck(Snd_work.se7[i].id) != 0xFFFFFFFF) {
      DEBUG_PRINT("se7 %d id %08x", i, Snd_work.se7[i].id);
      sndFXCtrl(Snd_work.se7[i].id, 7, 0);
      sndFXKeyOff(Snd_work.se7[i].id);
    }
  }
  return 1;
}
#pragma auto_inline on

long Snd_pause(void) {
  ulong id;
  ulong lo;

  id = Room_id_get(1);
  lo = id & 0xFFFF;
  DEBUG_PRINT("room cut %08x %04x", id, lo);
  if (id == 0x80202 || lo == 0x200 || id == 0x400 || id == 0x301 || lo == 0x704 || id == 0x3060C || lo == 0x102 ||
      id == 0xD0110 || lo == 0x10C || (lo == 0x601 && (G.System_flg & SYS_EX)) ||
      (lo == 0x40E && (G.System_flg & SYS_EX)) ||
      (lo == 0x21B && (G.System_flg & SYS_EX))) {
    Snd_req_queue_start();
    Snd_se_all_off();
    Snd_work.st_resume[0] = Snd_work.st_resume[1] = Snd_work.st_resume[2] = 0;
  } else {
    Snd_req_queue_start();
    Snd_se_all_off();
    Snd_bgm_suspend();
  }
  return 1;
}

long Snd_bgm_queue_flush(void) {
  long i;
  long no;
  long type;
  long ch;
  long vol;
  long time;

  if (Snd_req_flg == 1) {
    Snd_req_flg = 0;
    for (i = 0; i < Bgm_req_num; i++) {
      no = Bgm_req[i] >> 28;
      type = (Bgm_req[i] & 0x0F000000) >> 24;
      ch = (Bgm_req[i] & 0x00FF0000) >> 16;
      vol = (Bgm_req[i] & 0x0000FF00) >> 8;
      time = Bgm_req[i] & 0xFF;
#ifdef CLAIRE
      if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 3 && no == 2 && type == 1 && ch == 1) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 4 && G.Room_no == 5 && G.Cut_no == 7) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 2 && G.Room_no == 0 && G.Cut_no == 3 && no == 2 && type == 1 && ch == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 3 && G.Room_no == 7 && G.Cut_no == 0 && no == 2 && type == 1 && ch == 1) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 2 && G.Room_no == 1 && G.Cut_no == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 1 && G.Room_no == 25 && G.Cut_no == 1 && no == 2 && type == 1 && ch == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 1 && G.Room_no == 25 && G.Cut_no == 1 && no == 1 && type == 1 && ch == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 3 && G.Room_no == 0 && G.Cut_no == 0 && no == 2 && type == 1 && ch == 0) {
        Bgm_req[i] = Bgm_req[i] & ~0x0F000000;
      }
      if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 10) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 5 && G.Room_no == 12 && G.Cut_no == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 3 && G.Room_no == 4) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 0 && G.Room_no == 21 && G.Cut_no == 2) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 2 && G.Room_no == 8 && G.Cut_no == 1) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 2 && G.Room_no == 10 && G.Cut_no == 5) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 3 && G.Room_no == 12 && G.Cut_no == 3) {
        DEBUG_MES("skipped");
        continue;
      }
#else
      if (G.Stage_no == 5 && G.Room_no == 17 && G.Cut_no == 8) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 5 && G.Room_no == 4 && G.Cut_no == 9 && no == 2 && type == 1 && ch == 0 && vol == 0 &&
          time == 0) {
        DEBUG_MES("skipped");
      }
      if (G.Stage_no == 3 && G.Room_no == 16 && G.Cut_no == 6 && no == 1 && type == 1) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 2 && G.Room_no == 4 && G.Cut_no == 1 && no == 1 && type == 1 && ch == 0 && vol == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 5 && G.Room_no == 4 && G.Cut_no == 6 && (G.Status_flg & STAT_SCENARIO_B) && no == 2 &&
          type == 1 && ch == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 3 && no == 2 && type == 1 && ch == 1) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 4 && G.Room_no == 5 && G.Cut_no == 7) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 2 && G.Room_no == 0 && G.Cut_no == 3 && no == 2 && type == 1 && ch == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 3 && G.Room_no == 7 && G.Cut_no == 0 && no == 2 && type == 1 && ch == 1) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 2 && G.Room_no == 1 && G.Cut_no == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 1 && G.Room_no == 25 && G.Cut_no == 1 && no == 2 && type == 1 && ch == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 1 && G.Room_no == 25 && G.Cut_no == 1 && no == 1 && type == 1 && ch == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 3 && G.Room_no == 0 && G.Cut_no == 0 && no == 2 && type == 1 && ch == 0) {
        Bgm_req[i] = Bgm_req[i] & ~0x0F000000;
      }
      if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 10) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 5 && G.Room_no == 12 && G.Cut_no == 0) {
        DEBUG_MES("skipped");
        continue;
      }
      if (G.Stage_no == 3 && G.Room_no == 4) {
        DEBUG_MES("skipped");
        continue;
      }
#endif
      Snd_bgm_ctr(Bgm_req[i]);
    }
  }
  return 1;
}

long Snd_idle_fade_move(void) {
  long i;

  switch (Snd_work.idle_step) {
  case 0:
    break;
  case 1:
    Snd_work.idle_bgm_vol = Volume_Bgm;
    Snd_work.idle_vol_add = Volume_Bgm / 20;
    Snd_work.idle_fade_cnt = 20;
    Snd_work.idle_alpha = 0;
    Snd_work.idle_step++;
#ifdef CLAIRE
    if (G.Stage_no == 2 && G.Room_no == 0) {
      Snd_work.se6[0].vol = 0;
    }
    if (G.Stage_no == 5 && G.Room_no == 20 && (G.Status_flg & STAT_STATUS_SCREEN)) {
      Snd_work.se6[0].vol = 0;
    }
#else
    if (G.Stage_no == 2 && G.Room_no == 1) {
      Snd_work.se6[0].vol = 0;
      Snd_work.se6[1].vol = 0;
    }
#endif
    break;
  case 2:
    Volume_Bgm -= Snd_work.idle_vol_add;
    Snd_vol_set(5, 0, Snd_work.st[0].vol);
    Snd_vol_set(5, 1, Snd_work.st[1].vol);
    Snd_vol_set(5, 2, Snd_work.st[2].vol);
    Snd_vol_set(6, 0, Snd_work.se6[0].vol);
    Snd_vol_set(6, 1, Snd_work.se6[1].vol);
    Snd_work.idle_fade_cnt--;
    if (Snd_work.idle_fade_cnt == 0) {
      Snd_work.idle_step++;
    }
    break;
  case 3:
#ifdef CLAIRE
    if (G.Stage_no == 2 && G.Room_no == 0) {
      Snd_work.se6[0].vol = 0;
    }
#endif
    Snd_work.idle_st_resume[0] = Snd_work.idle_st_resume[1] = Snd_work.idle_st_resume[2] = 0;
    Volume_Bgm = 0;
    for (i = 0; i < 3; i++) {
      if (Snd_work.st[i].status == 3) {
        Snd_work.idle_st_resume[i] = 1;
        Snd_work.idle_st_vol[i] = Snd_work.st[i].vol;
        Snd_work.idle_st_pan[i] = Snd_work.st[i].pan;
        Snd_work.idle_st_base[i] = Snd_work.st[i].base_vol;
        DEBUG_PRINT("stream %d save vol %d pan %d mix %d", i, Snd_work.idle_st_vol[i], Snd_work.idle_st_pan[i],
                    Snd_work.idle_st_base[i]);
        Stream_close(&Snd_work.st[i]);
      }
    }
    Snd_vol_set(6, 0, Snd_work.se6[0].vol);
    Snd_vol_set(6, 1, Snd_work.se6[1].vol);
    Volume_Bgm = Snd_work.idle_bgm_vol;
    Snd_work.idle_step = 0;
    break;
  }
  return 1;
}

long Snd_idle_fade_ret(void) {
  long i;
  long old;

  old = Snd_work.busy;
  Snd_work.busy = 1;
  for (i = 0; i < 3; i++) {
    if (Snd_work.idle_st_resume[i] == 1) {
      Stream_open(&Snd_work.st[i], (char *)&Snd_work.st[i]);
      DEBUG_PRINT("stream %d status %d", i, Snd_work.st[i].status);
    }
  }
  Snd_work.busy = old;
  for (i = 0; i < 3; i++) {
    if (Snd_work.idle_st_resume[i] == 1) {
      Stream_play(&Snd_work.st[i]);
#ifdef CLAIRE
      if (G.Stage_no == 2 && G.Room_no == 0 && G.Cut_no == 3 && (G.Status_flg & STAT_SCENARIO_B) && i == 0 &&
          (G.System_flg & SYS_EX) == 0) {
#else
      if (G.Stage_no == 3 && G.Room_no == 4 && i == 0 && (G.System_flg & SYS_EX) == 0) {
#endif
        Snd_work.idle_st_vol[i] = 0;
      }
      Snd_work.st[i].vol = Snd_work.idle_st_vol[i];
      Snd_work.st[i].base_vol = Snd_work.idle_st_base[i];
      DEBUG_PRINT("load vol %d -> %d mix %d", Snd_work.idle_st_vol[i], Snd_work.st[i].vol,
                  Snd_work.st[i].base_vol);
      Snd_pan_set(5, i, (Snd_work.idle_st_pan[i] - 0x3F) * 2);
      Snd_work.idle_st_resume[i] = 0;
    }
  }
  Snd_vol_set(6, 0, Snd_work.se6[0].vol);
  Snd_vol_set(6, 1, Snd_work.se6[1].vol);
  Snd_work.idle_alpha = 0;
  return 1;
}

long Snd_bgm_suspend_clr(void) {
  Snd_work.st_resume[0] = Snd_work.st_resume[1] = Snd_work.st_resume[2] = Snd_work.se_resume[0] =
    Snd_work.se_resume[1] = Snd_work.se_resume[2] = 0;
  return 1;
}

long Snd_output_mode_set(long mode) {
  if (mode == 0) {
    sndOutputMode(0);
  } else if (mode == 1) {
    sndOutputMode(1);
  }
  return 1;
}
#endif

long Snd_bank_close(void) {
  return 1;
}

long Snd_load(long type, long no, long sub, long mode) {
  long n;
  long i;

  DEBUG_PRINT("type %d no %d sub %d mode %d", type, no, sub, mode);
  switch (type) {
  case 0:
    if (Snd_bank_set(type, no, 0, 0) == 0) {
      return 0;
    }
    break;
  case 1:
    if (Snd_bank_set(type, no, 0, 0) == 0) {
      return 0;
    }
    break;
  case 2:
    if (Snd_foot_bank_load(no, sub) == 0) {
      return 0;
    }
    if (Snd_bank_set(type, no, sub, 0) == 0) {
      return 0;
    }
    DEBUG_PRINT("groups %d", Snd_work.group_num);
    break;
  case 3:
    n = Snd_bank_set(type, no, 0, 0);
    if (n == 0) {
      return 0;
    }
    DEBUG_PRINT("groups %d", Snd_work.group_num);
    break;
  case 4:
    if (Snd_bank_set(type, no, 0, 0) == 0) {
      return 0;
    }
    if (no != 0x15 && no < 0x20) {
      if (Snd_bank_set(type, 0x16, 0, 0) == 0) {
        return 0;
      }
    }
    DEBUG_PRINT("groups %d", Snd_work.group_num);
    break;
  case 5:
    if (mode > 0x3A) {
      DEBUG_MES("skipped");
      break;
    }
    for (i = 0; i < 3; i++) {
      n = Snd_main_tbl[mode][i];
      DEBUG_PRINT("stream %d file %d stage %d room %d cut %d status %d", i, n, G.Stage_no, G.Room_no, G.Cut_no,
                  Snd_work.st[i].status);
      if (n != -1) {
        DEBUG_PRINT("stream buffers %08x %08x %08x %08x", Snd_work.st[i].fi[0].buf, Snd_work.st[i].fi[0].src,
                    Snd_work.st[i].fi[1].buf, Snd_work.st[i].fi[1].src);
        if (Snd_stream_open(type, n, i, 0) == 0) {
          return 0;
        }
      }
    }
    break;
  case 6:
    if (no > 0x37 || no < 0) {
      DEBUG_MES("skipped");
      break;
    }
    n = Snd_sub_tbl[no][Snd_work.sub_num];
    DEBUG_PRINT("bgm slot %d", Snd_work.sub_num);
    if (n != -1) {
      Sys_work.Flg |= SYSF_BUSY;
      if (Snd_bank_set(type, n, Snd_work.sub_num, 0) == 0) {
        return 0;
      }
      Snd_work.sub_no = no;
      Snd_work.sub_num++;
      DEBUG_PRINT("groups %d", Snd_work.group_num);
    }
    break;
  case 7:
    if (Snd_bank_set(type, no, sub, mode) == 0) {
      return 0;
    }
    break;
  }
  return 1;
}

#ifndef DOL
long Satoh_mode = -1;
#endif

SND_ITEM Snd_core_item_tbl[21] __attribute__((aligned(8))) = {
  {"core00", 0xA8, 0xF, 0x0},
  {"core01", 0xA8, 0xF, 0x0},
  {"core11", 0xA8, 0xF, 0x0},
  {"core12", 0xA8, 0xF, 0x0},
  {"core13", 0xA8, 0x780F, 0x0},
  {"core14", 0xA8, 0xF, 0x0},
  {"core15", 0xA8, 0xF, 0x0},
  {"core16", 0xA8, 0x3, 0x0},
  {"core17", 0xA8, 0x3, 0x0},
  {"core18", 0xA8, 0x3, 0x0},
  {"core19", 0xA8, 0x3, 0x0},
  {"core20", 0xA8, 0x3, 0x0},
  {"core21", 0xA8, 0x11C50, 0x0},
  {"core22", 0xB0, 0x7F0, 0x0},
  {"core32", 0xA8, 0x1, 0x0},
  {"core33", 0xA8, 0x1, 0x0},
  {"core34", 0xA8, 0x1, 0x0},
  {"core35", 0xA8, 0x1, 0x0},
  {"core36", 0xA8, 0x1, 0x0},
  {"core37", 0xA8, 0x1, 0x0},
  {"core38", 0xA8, 0x1, 0x0},
};
long Snd_core_item_num = 21;

SND_ITEM Snd_door_item_tbl[39] = {
  {"door00", 0x0, 0x3, 0x0},
  {"door01", 0x2, 0x3, 0x0},
  {"door06", 0x4, 0x3, 0x0},
  {"door10", 0x6, 0x3, 0x0},
  {"door12", 0x8, 0x3, 0x0},
  {"door14", 0xA, 0x1, 0x0},
  {"door15", 0xB, 0x1, 0x0},
  {"door16", 0xC, 0x3, 0x0},
  {"door18", 0xE, 0x1, 0x0},
  {"door19", 0xF, 0x3, 0x0},
  {"door20", 0x11, 0x3, 0x0},
  {"door21", 0x13, 0x3, 0x0},
  {"door22", 0x15, 0x1, 0x0},
  {"door23", 0x16, 0x3, 0x0},
  {"door25", 0x18, 0x3, 0x0},
  {"door27", 0x1A, 0x3, 0x0},
  {"door28", 0x1C, 0x3, 0x0},
  {"door29", 0x1E, 0x3, 0x0},
  {"door30", 0x20, 0x3, 0x0},
  {"door31", 0x22, 0x3, 0x0},
  {"door32", 0x24, 0x1, 0x0},
  {"door33", 0x25, 0x1, 0x0},
  {"door36", 0x26, 0x3, 0x0},
  {"door37", 0x28, 0x3, 0x0},
  {"door38", 0x2A, 0x3, 0x0},
  {"door39", 0x2C, 0x3, 0x0},
  {"door40", 0x2E, 0x3, 0x0},
  {"door42", 0x30, 0x3, 0x0},
  {"door43", 0x32, 0x3, 0x0},
  {"door44", 0x34, 0x3, 0x0},
  {"door45", 0x36, 0x3, 0x0},
  {"door46", 0x38, 0x3, 0x0},
  {"door50", 0x3A, 0x1, 0x0},
  {"door51", 0x3B, 0x1, 0x0},
  {"door52", 0x3C, 0x1, 0x0},
  {"door53", 0x3D, 0x1, 0x0},
  {"door54", 0x3E, 0x1, 0x0},
  {"door98", 0x3F, 0x1, 0x0},
  {"door99", 0x40, 0x7, 0x0},
};
long Snd_door_item_num = 39;

SND_ITEM Snd_weapon_item_tbl[19] = {
  {"weapon01", 0x43, 0x1E1, 0x0},
  {"weapon02", 0x48, 0x401F, 0x0},
  {"weapon03", 0x4E, 0x401F, 0x0},
  {"weapon04", 0x54, 0x401F, 0x0},
  {"weapon05", 0x5A, 0x401F, 0x0},
  {"weapon06", 0x60, 0x401F, 0x0},
  {"weapon07", 0x66, 0x21B, 0x0},
  {"weapon08", 0x6B, 0x20B, 0x0},
  {"weapon09", 0x6F, 0x2400B, 0x0},
  {"weapon10", 0x74, 0x4400B, 0x0},
  {"weapon11", 0x79, 0x8400B, 0x0},
  {"weapon12", 0x7E, 0x840B, 0x0},
  {"weapon13", 0x83, 0x1F, 0x0},
  {"weapon14", 0x88, 0x1401B, 0x0},
  {"weapon15", 0x8E, 0x401F, 0x0},
  {"weapon16", 0x94, 0x780B, 0x0},
  {"weapon17", 0x9B, 0x100003, 0x0},
  {"weapon18", 0x9E, 0x1805, 0x0},
  {"weapon19", 0xA2, 0x401F, 0x0},
};
long Snd_weapon_item_num = 19;

/* First sound group of each sound type. */
long Snd_group_no_tbl[9] = {0, 1, 6, 4, 2, 5, 8, 10, 11};

long Snd_play(long type, long no, long pan) {
  SE_REQ *p;
  long vol;
  long rnd;
  ulong id;
  long hi;

  if (type == 5) {
    if (Snd_work.st[no].status != 0) {
      Stream_play(&Snd_work.st[no]);
    } else {
      DEBUG_PRINT("stream not ready %d %d", type, no);
    }
    return 1;
  }
  p = Snd_req_get(type, no);
  if (type == 2 && Snd_r700_ck() == 1) {
    if (no < 0x22) {
      no += 6;
    }
    p = Snd_req_get(type, no);
    if (p->fid == 0xE4) {
      p->vol = 0x5A;
    }
  }
  if (p->vol > 0x80) {
    p->vol = 0x80;
  }
  if (type == 6) {
    vol = p->vol * Volume_Bgm / 100;
    vol = vol * p->base_vol / 127;
    if (sndFXCheck(p->id) != 0xFFFFFFFF) {
      return 1;
    }
  } else if (type == 7) {
    vol = p->vol;
  } else {
    vol = p->vol * Volume_Se / 100;
    if (p->base_flg == 1) {
      vol = p->base_vol;
      vol = Snd_work.unk724 * (vol * Volume_Se / 100) / 100;
      vol = vol * p->vol / 100;
      if (vol > 127) {
        vol = 127;
      }
      p->base_flg = 0;
    }
  }
  id = sndFXStartEx(p->fid, 0xFF, 0xFF, 0);
  if (id == 0xFFFFFFFF) {
    DEBUG_PRINT("start error type %d no %d vol %d pan %d", type, no, vol, pan);
    p->vol = 0xFF;
    return 0;
  }
  if (sndFXCtrl(id, 7, vol) == 0) {
    DEBUG_MES("sndFXCtrl error");
  }
  if (sndFXCtrl(id, 10, p->pan) == 0) {
    DEBUG_MES("sndFXCtrl error");
  }
  if (sndFXCtrl(id, 0x5B, Snd_work.reverb) == 0) {
    return 0;
  }
  hi = pan >> 16;
  rnd = pan & 0xFFFF;
  if (rnd > 127) {
    rnd = 0;
  }
  p->id = id;
  if (type != 6) {
    rnd = rnd * 0x10A / 100;
    if (sndFXCtrl14(p->id, 0x80, rnd + 0x2000) == 0) {
      DEBUG_PRINT("pitch error %d", hi);
    }
  }
  return 1;
}

long Snd_all_stop(long n) {
  long i;

  DEBUG_PRINT("stage %d room %d cut %d", G.Stage_no, G.Room_no, G.Cut_no);
  if (G.Stage_no == 2 && G.Room_no == 0) {
    (void)0;
  } else {
    for (i = 0; i < 4; i++) {
      DEBUG_PRINT("se0 id %08x", Snd_work.se0[i].id);
      if (Snd_work.se0[i].id != 0xFFFFFFFF) {
        if (sndFXCtrl(Snd_work.se0[i].id, 7, 0) == 0) {
          DEBUG_MES("sndFXCtrl error");
        }
        if (sndFXKeyOff(Snd_work.se0[i].id) == 0) {
          DEBUG_MES("sndFXKeyOff error");
        }
      }
    }
  }
  for (i = 0; i < 32; i++) {
    if (Snd_work.se1[i].id != 0xFFFFFFFF) {
      sndFXKeyOff(Snd_work.se1[i].id);
    }
  }
  for (i = 0; i < 48; i++) {
    if (Snd_work.se[i].id != 0xFFFFFFFF) {
      sndFXKeyOff(Snd_work.se[i].id);
    }
  }
  for (i = 0; i < 32; i++) {
    if (Snd_work.se3[i].id != 0xFFFFFFFF) {
      sndFXKeyOff(Snd_work.se3[i].id);
    }
  }
  for (i = 0; i < 22; i++) {
    if (Snd_work.se4[i].id != 0xFFFFFFFF) {
      sndFXKeyOff(Snd_work.se4[i].id);
    }
  }
  for (i = 0; i < 2; i++) {
    if (Snd_work.se7[i].id != 0xFFFFFFFF) {
      sndFXKeyOff(Snd_work.se7[i].id);
    }
  }
  if (n == 0) {
    for (i = 0; i < 3; i++) {
      Stream_stop(&Snd_work.st[i]);
    }
  }
  for (i = 0; i < 2; i++) {
    if (Snd_work.se6[i].id != 0xFFFFFFFF) {
      sndFXKeyOff(Snd_work.se6[i].id);
    }
  }
  return 1;
}

#ifndef DOL
long Snd_all_key_off(void) {
  return 1;
}

long Snd_play_ck(long type, long no) {
  ulong ret;
  SE_REQ *p;

  ret = 0;
  if (type == 5) {
    if (Snd_work.st[no].status == 3) {
      ret = 1;
    }
  } else {
    p = Snd_req_get(type, no);
    ret = sndFXCheck(p->id);
    if (ret != 0xFFFFFFFF) {
      ret = 1;
    } else {
      ret = 0;
    }
  }
  return ret;
}
#endif

long Snd_vol_set(long type, long no, long vol) {
  SE_REQ *p;
  long v;
  long pan;
  long now;

  DEBUG_PRINT("vol %d", vol);
  if (type == 5) {
    Snd_work.st[no].vol = vol;
    vol = vol * Volume_Bgm / 100;
    if (Snd_work.st[no].status == 0 || Snd_work.st[no].status == 2) {
      return 1;
    }
    vol = vol * Snd_work.st[no].base_vol / 127;
    if (Snd_work.st[no].stereo == 1) {
      pan = Snd_work.st[no].pan - 0x40;
      sndStreamMixParameterEx(Snd_work.st[no].fi[0].id, vol, pan < 0 ? 0 : pan, Snd_work.st[no].span,
                              Snd_work.st[no].auxa, Snd_work.st[no].auxb);
      sndStreamMixParameterEx(Snd_work.st[no].fi[1].id, vol, pan + 127 > 127 ? 127 : pan + 127,
                              Snd_work.st[no].span, Snd_work.st[no].auxa, Snd_work.st[no].auxb);
    } else {
      sndStreamMixParameterEx(Snd_work.st[no].fi[0].id, vol, Snd_work.st[no].pan,
                              Snd_work.st[no].span, Snd_work.st[no].auxa, Snd_work.st[no].auxb);
    }
  } else {
    p = Snd_req_get(type, no);
    p->vol = vol;
    if (type == 6) {
      now = p->base_vol * (p->vol * Volume_Bgm) / 100 / 127;
      v = vol * Volume_Bgm / 100;
    } else if (type == 7) {
      now = p->vol * p->base_vol / 127;
    } else {
      v = vol * Volume_Se / 100;
      now = p->vol * Volume_Se / 100;
    }
    if (type == 6) {
      v = v * p->base_vol / 127;
    }
    if (type == 6 && sndFXCheck(p->id) != 0xFFFFFFFF) {
      if (sndFXCtrl(p->id, 7, v) == 0) {
        DEBUG_MES("sndFXCtrl error");
      }
    }
    if (type == 2 && no == 4 && sndFXCheck(p->id) != 0xFFFFFFFF) {
      if (sndFXCtrl(p->id, 7, v) == 0) {
        DEBUG_MES("sndFXCtrl error");
      }
    }
  }
  return 1;
}

long Snd_base_vol_set(long type, long no, long vol) {
  SE_REQ *p;
  long now;
  long pan;

  if (type == 5) {
    Snd_work.st[no].base_vol = vol;
    if (Snd_work.st[no].status == 0 || Snd_work.st[no].status == 2) {
      return 1;
    }
    vol = Snd_work.st[no].vol * Snd_work.st[no].base_vol / 127;
    vol = vol * Volume_Bgm / 100;
    DEBUG_PRINT("stream %d vol %d %d mix %d", no, vol, Snd_work.st[no].vol, Snd_work.st[no].base_vol);
    if (Snd_work.st[no].stereo == 1) {
      pan = Snd_work.st[no].pan - 0x40;
      sndStreamMixParameterEx(Snd_work.st[no].fi[0].id, vol, pan < 0 ? 0 : pan, Snd_work.st[no].span,
                              Snd_work.st[no].auxa, Snd_work.st[no].auxb);
      sndStreamMixParameterEx(Snd_work.st[no].fi[1].id, vol, pan + 127 > 127 ? 127 : pan + 127,
                              Snd_work.st[no].span, Snd_work.st[no].auxa, Snd_work.st[no].auxb);
    } else {
      sndStreamMixParameterEx(Snd_work.st[no].fi[0].id, vol, Snd_work.st[no].pan,
                              Snd_work.st[no].span, Snd_work.st[no].auxa, Snd_work.st[no].auxb);
    }
  } else {
    p = Snd_req_get(type, no);
    now = p->base_vol * p->vol;
    p->base_vol = vol;
    p->base_flg = 1;
    if (type == 6) {
      now *= Volume_Bgm;
      vol = p->vol * Volume_Bgm / 100;
    } else if (type == 7) {
      vol = p->vol;
    } else {
      now *= Volume_Se;
      vol = p->vol * Volume_Se / 100;
    }
    vol = vol * p->base_vol / 127;
    now = now / 100 / 127;
    if (type == 6 && sndFXCheck(p->id) != 0xFFFFFFFF) {
      sndFXCtrl(p->id, 7, vol);
    }
  }
  return 1;
}

long Snd_vol_get(long type, long no) {
  SE_REQ *p;

  if (type == 5) {
    return Snd_work.st[no].vol;
  }
  p = Snd_req_get(type, no);
  return p->vol;
}

long Snd_pan_set(long type, long no, long pan) {
  long vol;
  ushort upan;
  SE_REQ *p;

  vol = 0;
  upan = pan;
  if (upan > 0x80) {
    upan = 0x40;
  }
  DEBUG_PRINT("pan %d vol %d", pan, vol);
  if (type == 5) {
    upan = pan / 2 + 0x3F;
    Snd_work.st[no].pan = upan;
    if (Snd_work.st[no].status == 0 || Snd_work.st[no].status == 2) {
      return 1;
    }
    if (Snd_work.st[no].stereo == 1) {
      pan = Snd_work.st[no].pan - 0x40;
      vol = Snd_work.st[no].vol * Snd_work.st[no].base_vol / 127;
      vol = vol * Volume_Bgm / 100;
      sndStreamMixParameterEx(Snd_work.st[no].fi[0].id, vol, pan < 0 ? 0 : pan, Snd_work.st[no].span,
                              Snd_work.st[no].auxa, Snd_work.st[no].auxb);
      sndStreamMixParameterEx(Snd_work.st[no].fi[1].id, vol, pan + 127 > 127 ? 127 : pan + 127,
                              Snd_work.st[no].span, Snd_work.st[no].auxa, Snd_work.st[no].auxb);
    } else {
      vol = Snd_work.st[no].vol * Snd_work.st[no].base_vol / 127;
      vol = vol * Volume_Bgm / 100;
      sndStreamMixParameterEx(Snd_work.st[no].fi[0].id, vol, Snd_work.st[no].pan,
                              Snd_work.st[no].span, Snd_work.st[no].auxa, Snd_work.st[no].auxb);
    }
  } else {
    p = Snd_req_get(type, no);
    if (p->pan == upan) {
      return 1;
    }
    p->pan = upan;
    if (type == 6 && sndFXCheck(p->id) != 0xFFFFFFFF) {
      sndFXCtrl(p->id, 10, p->pan);
    }
  }
  return 1;
}

long Snd_stop(long type, long no) {
  long i;
  long j;
  SE_REQ *r;

  if (type == 5) {
    if (no == -1) {
      for (i = 0; i < 3; i++) {
        Stream_stop(&Snd_work.st[i]);
      }
    } else {
      Stream_stop(&Snd_work.st[no]);
    }
  } else if (no == -1) {
    for (j = 0; j < Snd_req_num[type]; j++) {
      r = Snd_req_get(type, j);
      if (r->id == -1) {
        return 1;
      }
      if (sndFXKeyOff(r->id) == 0) {
        DEBUG_PRINT("key off error %d %d", type, no);
        return 0;
      }
      if (sndFXCtrl(r->id, 7, 0) == 0) {
        DEBUG_MES("sndFXCtrl error");
      }
    }
  } else {
    r = Snd_req_get(type, no);
    if (r->id == -1) {
      return 1;
    }
    if (sndFXCtrl(r->id, 7, 0) == 0) {
      DEBUG_MES("sndFXCtrl error");
    }
    if (sndFXKeyOff(r->id) == 0) {
      return 0;
    }
  }
  return 1;
}

void *Snd_heap_alloc(ulong size) {
  void *p;

  Snd_heap_total[0] += size;
  p = Sys_heap_alloc(&Sys_heap, size);
  DEBUG_PRINT("alloc %d", size);
  return p;
}

void Snd_heap_free(void *p) {
  DEBUG_PRINT("free %08x", (ulong)p);
  Sys_heap_free(&Sys_heap, p);
}

#ifndef DOL
void Satoh_main(void) {
  Sys_work.Routine = Sys_work.unk50 = 0;
  Satoh_mode = 1;
  do {
    switch (Satoh_mode) {
    case 4:
      Sys_work.Exit_code = 1;
      Sys_work.Routine = -1;
    }
  } while (Sys_work.Routine != -1 || Sys_work.Exit_code != 1);
}
#endif

long Snd_item_search(char *name, long type, long *a, long *b, long *no) {
  SND_ITEM *tbl;
  long i;
  long n;

  n = 0;
  DEBUG_PRINT("name %s %d", name, n);
  switch (type) {
  case 0:
    tbl = Snd_door_item_tbl;
    n = Snd_door_item_num;
    break;
  case 1:
    tbl = Snd_weapon_item_tbl;
    n = Snd_weapon_item_num;
    break;
  case 2:
    i = name[4] - '0';
    if (i < 1 || i > 8) {
      *a = 7;
      *b = 0;
      *no = 0xD4;
      return 1;
    }
    switch (i) {
    case 1:
      tbl = Snd_room1_item_tbl;
      n = Snd_room1_item_num;
      break;
    case 2:
      tbl = Snd_room2_item_tbl;
      n = Snd_room2_item_num;
      break;
    case 3:
      tbl = Snd_room3_item_tbl;
      n = Snd_room3_item_num;
      break;
    case 4:
      tbl = Snd_room4_item_tbl;
      n = Snd_room4_item_num;
      break;
    case 5:
      tbl = Snd_room5_item_tbl;
      n = Snd_room5_item_num;
      break;
    case 6:
      tbl = Snd_room6_item_tbl;
      n = Snd_room6_item_num;
      break;
    case 7:
      tbl = Snd_room7_item_tbl;
      n = Snd_room7_item_num;
      break;
    case 8:
      tbl = Snd_room8_item_tbl;
      n = Snd_room8_item_num;
      break;
    }
    break;
  case 3:
    tbl = Snd_enemy_item_tbl;
    n = Snd_enemy_item_num;
    break;
  case 4:
    tbl = Snd_core_item_tbl;
    n = Snd_core_item_num;
    break;
  case 5:
  case 6:
  case 7:
    break;
  }
  for (i = 0; i < n; i++) {
    if (strcmp(tbl[i].name, name) == 0) {
      *a = tbl[i].a;
      *b = tbl[i].b;
      *no = tbl[i].no;
      return 1;
    }
  }
  return 0;
}

long Snd_bank_set(long type, long no, long sub, long mode) {
  long a;
  long b;
  long id;
  char name[0x104];
  char path[0x104];
  long i;
  long n;

  DEBUG_PRINT("load type %d no %d sub %d mode %d", type, no, sub, mode);
  memset(name, 0, 0x104);
  memset(path, 0, 0x104);
  Snd_bank_name_make(name, path, type, no, sub, mode);
  id = 0;
  if (type == 6) {
    a = sub + 1;
    b = 0;
    id = sub + 0xF5;
  } else if (type == 7) {
    a = 1;
    b = 0;
    id = Snd_voice_bank_load(name, no, type, mode);
  } else if (type == 4 && no >= 0x20) {
    sprintf(path, "sound/core/die%01d.dat", no - 0x20);
    a = 1;
    b = 0;
    id = 0x107;
    type = 8;
  } else {
    Snd_item_search(name, type, &a, &b, &id);
  }
  i = 0;
  if (type == 4 && no == 0x16) {
    i = 1;
  }
  if (type == 2 || type == 3 || type == 4 || type == 8) {
    Snd_bank_read(path, type, i);
  }
  n = 0;
  for (i = n; i < 32; i++) {
    if ((a >> i) & 1) {
      if (Snd_req_set(type, i, id + n, no) == 0) {
        n++;
      } else {
        n++;
      }
    }
  }
  for (i = 0; i < 16; i++) {
    if ((b >> i) & 1) {
      if (Snd_req_set(type, i + 32, id + n, no) == 0) {
        n++;
      } else {
        n++;
      }
    }
  }
  if (type == 2 && (G.System_flg & SYS_EX) && G.Stage_no == 6 && G.Room_no == 0) {
    Snd_work.se[12].fid = 0xDF;
  }
  if (type == 6) {
    Snd_bgm_load(name, type, sub);
  }
  return 1;
}

long Snd_foot_bank_load(long stage, long room) {
  long i;
  long no;
  long b;
  long a;
  char name[0x100];

  i = 0x17;
  DEBUG_PRINT("stage %d room %d", stage, room);
  sprintf(name, "sound/room/fs%d%02x.dat", stage + 1, room);
  no = Snd_work.unk780 + 1;
  Snd_item_search(name, 2, &b, &a, &no);
  Snd_bank_read(name, 2, -1);
  Snd_work.se[i].fid = no;
  Snd_work.se[i + 1].fid = no + 1;
  Snd_work.se[i + 2].fid = no + 2;
  Snd_work.se[i + 3].fid = no + 3;
  Snd_work.se[i + 4].fid = no + 4;
  Snd_work.se[i + 5].fid = no + 5;
  Snd_work.se[i + 6].fid = no + 6;
  Snd_work.se[i + 7].fid = no + 7;
  Snd_work.se[i + 8].fid = no + 8;
  return 1;
}

long Snd_bank_name_make(char *name, char *path, long type, long no, long sub, long mode) {
  switch (type) {
  case 0:
    sprintf(name, "door%02d", no);
    strcpy(Snd_door_name, name);
    break;
  case 1:
    sprintf(name, "weapon%02d", no);
    strcpy(Snd_arms_name, name);
    break;
  case 2:
    sprintf(name, "room%d%02x", no + 1, sub);
    sprintf(path, "sound/room/%s.dat", name);
    if (no + 1 > 0) {
      strcpy(Snd_room_name, name);
    }
    break;
  case 3:
    sprintf(name, "enem%02d", no);
    sprintf(path, "sound/enemy/%s.dat", name);
    strcpy(Snd_enem_name, name);
    break;
  case 4:
    sprintf(name, "core%02d", no);
    sprintf(path, "sound/core/%s.dat", name);
    if (no != 0x16) {
      strcpy(Snd_core_name, name);
    }
    break;
  case 5:
    strcpy(name, Snd_main_file_tbl[no]);
    break;
  case 6:
    sprintf(name, "sub%02d", no);
    sprintf(path, "sound/bgm/%s.dat", name);
    break;
  case 7:
    if (mode != 0) {
      sprintf(name, "stage%d/v%03d", no, sub);
    } else {
      sprintf(name, "stage%d/v%03d", no, sub);
    }
    break;
  default:
    DEBUG_PRINT("bad type %d mode %d %08x %08x", type, mode, name, path);
    return 0;
  }
  return 1;
}

long Snd_req_set(long type, long no, long id, long room) {
  SE_REQ *p;

  DEBUG_PRINT("type %d no %d", type, no);
  if (no >= Snd_req_num[type] || no < 0) {
    return 0;
  }
  switch (type) {
  case 0:
    p = Snd_work.se0;
    break;
  case 1:
    p = Snd_work.se1;
    break;
  case 4:
    p = Snd_work.se4;
    break;
  case 2:
    p = Snd_work.se;
    break;
  case 3:
    p = Snd_work.se3;
    break;
  case 5:
    (void)0;
    break;
  case 6:
    p = Snd_work.se6;
    break;
  case 7:
    DEBUG_PRINT("se7 no %d", Snd_work.se7_no);
    p = &Snd_work.se7[Snd_work.se7_no];
    break;
  case 8:
    p = Snd_work.se8;
    break;
  }
  p[no].fid = id;
  switch (id) {
  case 0x15:
    p[no].vol = 0x6E;
    break;
  case 0x4A:
    p[no].vol = 0x5A;
    break;
  case 0x50:
    p[no].vol = 0x5A;
    break;
  case 0x56:
    p[no].vol = 0x5A;
    break;
  case 0x5C:
    p[no].vol = 0x5F;
    break;
  case 0x62:
    p[no].vol = 0x5F;
    break;
  case 0x6A:
    p[no].vol = 0x64;
    break;
  case 0x6E:
    p[no].vol = 0x64;
    break;
  case 0x73:
    p[no].vol = 0x64;
    break;
  case 0x78:
    p[no].vol = 0x64;
    break;
  case 0x7D:
    p[no].vol = 0x6E;
    break;
  case 0x85:
    p[no].vol = 0x5A;
    break;
  case 0x88:
    p[no].vol = 0x50;
    break;
  case 0x8D:
    p[no].vol = 0x50;
    break;
  case 0x90:
    p[no].vol = 0x5A;
    break;
  case 0xA8:
    p[no].vol = 0x7F;
    switch (room) {
    case 0x10:
      p[no].vol = 0x56;
      break;
    case 0x11:
      p[no].vol = 0x5F;
      break;
    case 0x12:
      p[no].vol = 0x56;
      break;
    case 0x13:
      p[no].vol = 0x5A;
      break;
    case 0x14:
      p[no].vol = 0x5F;
      break;
    }
    break;
  case 0xB0:
    p[no].vol = 0x5F;
    break;
  case 0xB1:
    p[no].vol = 0x5F;
    break;
  case 0xB2:
    p[no].vol = 0x64;
    break;
  case 0xB3:
    p[no].vol = 0x5F;
    break;
  default:
    p[no].vol = 0x7F;
    break;
  }
  p[no].pan = 0x40;
  return 1;
}

long Snd_bank_read(char *name, long type, long no) {
  SND_BANK *p;
  long flag;
  DVDFileInfo fh;
  ulong size[3];
  long gid;
  long i;
  long len2;
  long len;

  for (i = 0; i < 14; i++) {
    if (Snd_work.bank[i].use == 0) {
      break;
    }
  }
  if (i >= 14) {
    DEBUG_PRINT("no free bank %d %s type %d no %d", i, name, type, no);
    return 0;
  }
  Rumble_clear();
  Pad_rumble_off();
  gid = no + Snd_group_no_tbl[type];
  if (type == 6) {
    Snd_work.bgm_bank[no] = i;
  }
  if (type == 7) {
    Snd_work.voice_bank = i;
  }
  len2 = Snd_bank_size_get(name, type, size);
  if (size[0] + size[1] + size[2] == 0) {
    return 1;
  }
  p = &Snd_work.bank[i];
  if (DVDOpen(name, &fh) == 0) {
    DEBUG_PRINT("open error %s group %d size %d", name, gid, len2);
    return 0;
  }
  len = (size[0] + size[1] + size[2] + 31) & ~31;
  while (1) {
    if (Dvd_drive_ck() != 0) {
      break;
    }
    Thread_sleep(30);
  }
  if (type == 6 || type == 0 || type == 1) {
    len = DVDReadPrio(&fh, p->buf, len, 12, 2);
  } else {
    len = Dvd_read(&fh, p->buf, len, 12, 0);
  }
  if (DVDClose(&fh) == 0) {
    DEBUG_PRINT("close error %d", len);
    return 0;
  }
  p->proj = p->buf + size[0];
  p->sdir = p->proj + size[1];
  Snd_work.pos = 12 + size[0] + size[1] + size[2];
  Snd_work.group_load = 1;
  if (DVDOpen(name, &Snd_work.fh) == 0) {
    Sys_heap_free(&Sys_heap, Snd_work.buf);
    return 0;
  }
  flag = 0;
  if ((Sys_work.Flg & SYSF_NO_RESET) == 0) {
    Sys_work.Flg |= SYSF_NO_RESET;
    flag = 1;
  }
  if (type == 6 || type == 0 || type == 1) {
    Snd_work.buf = Sys_heap_alloc(&Sys_heap, 0xA000);
    (Snd_work.buf != 0) ? (void)0 : __assert("snd_sub.c", 848, "ssw.buf!=NULL");
    sndSetSampleDataUploadCallback((void *)Snd_upload_cb, 0xA000);
    if (sndPushGroup(p->proj, gid, 0, p->sdir, p->buf) == 0) {
      Sys_heap_free(&Sys_heap, Snd_work.buf);
      DVDClose(&Snd_work.fh);
      return 0;
    }
  } else {
    len = Snd_work.fh.length - 12 - size[0] - size[1] - size[2];
    len = len & ~31;
    Snd_work.buf = Sys_heap_alloc(&Sys_heap, len);
    (Snd_work.buf != 0) ? (void)0 : __assert("snd_sub.c", 873, "ssw.buf != NULL");
    sndSetSampleDataUploadCallback(0, 0xA000);
    Dvd_read(&Snd_work.fh, Snd_work.buf, len, 12 + size[0] + size[1] + size[2], 0);
    if (sndPushGroup(p->proj, gid, Snd_work.buf, p->sdir, p->buf) == 0) {
      Sys_heap_free(&Sys_heap, Snd_work.buf);
      DVDClose(&Snd_work.fh);
      return 0;
    }
  }
  if (flag == 1) {
    Sys_work.Flg &= ~SYSF_NO_RESET;
  }
  Snd_work.group_load = 0;
  if (DVDClose(&Snd_work.fh) == 0) {
    Sys_heap_free(&Sys_heap, Snd_work.buf);
    return 0;
  }
  Sys_heap_free(&Sys_heap, Snd_work.buf);
  if (type != 0 && type != 1) {
    Snd_work.group_num++;
  }
  p->use = 1;
  return 1;
}

uchar *Snd_upload_cb(long unused, long size) {
  while (Sys_work.Flg & SYSF_STREAM_READ) {
    Thread_sleep(8);
  }
  memset(Snd_work.buf, 0, size);
  while (1) {
    if (Dvd_drive_ck() != 0) {
      break;
    }
    Thread_sleep(15);
  }
  Dvd_log_add(&Snd_work.fh, "snd_sub.c", 985);
  if (0 > DVDReadPrio(&Snd_work.fh, Snd_work.buf, size, Snd_work.pos, 2)) {
  }
  Snd_work.pos += size;
  return Snd_work.buf;
}

SE_REQ *Snd_req_get(long type, long no) {
  SE_REQ *p;

  switch (type) {
  case 0:
    p = Snd_work.se0;
    break;
  case 1:
    p = Snd_work.se1;
    break;
  case 4:
    p = Snd_work.se4;
    break;
  case 2:
    p = Snd_work.se;
    break;
  case 3:
    p = Snd_work.se3;
    break;
  case 5:
    return 0;
  case 6:
    p = Snd_work.se6;
    break;
  case 7:
    p = Snd_work.se7;
    break;
  case 8:
    p = Snd_work.se8;
    break;
  }
  return &p[no];
}

long Snd_bgm_load(char *name, long a, long b) {
  memset(&Snd_bgm_load_req, 0, 0x1C);
  strcpy(Snd_bgm_load_req.name, name);
  Snd_bgm_load_req.a = a;
  Snd_bgm_load_req.b = b;
  memset(Snd_work.stack, 0, 0x1000);
  OSCreateThread(Snd_work.thread[0], Snd_bgm_load_thread, &Snd_bgm_load_req, Snd_work.stack + 0xFFC, 0xFFC,
                 10, 1);
  Snd_work.state[0] = 1;
  OSResumeThread(Snd_work.thread[0]);
  return 1;
}

void *Snd_bgm_load_thread(void *arg) {
  SND_LOAD_REQ *req;
  long i;
  long n;
  char path[0x108];

  req = arg;
  sprintf(path, "sound/bgm/%s.dat", req);
  if (Snd_bank_read(path, req->a, req->b) == 0) {
    DEBUG_PRINT("load error %s", req->name);
    return 0;
  }
  n = atoi(req->name + 3);
  DEBUG_PRINT("bgm %s", Snd_sub_file_tbl[n]);
  for (i = 0;; i++) {
    if (Sub_bgm_tbl[i].Name[0] == 0) {
      DEBUG_PRINT("bgm %d volume not found %d", n, i);
      break;
    }
    if (strcmp(Snd_sub_file_tbl[n], Sub_bgm_tbl[i].Name) == 0) {
      if (Sub_bgm_tbl[i].Vol == -1) {
        Snd_work.se6[req->b].base_vol = 0;
      } else {
        Snd_work.se6[req->b].base_vol = Sub_bgm_tbl[i].Vol;
      }
      Snd_work.se6[req->b].vol = Sub_bgm_tbl[i].Lr;
      DEBUG_PRINT("vol %d no %d mix %d", Snd_work.se6[req->b].vol, req->b, Snd_work.se6[req->b].base_vol);
      break;
    }
  }
  Snd_work.state[0] = 2;
  return 0;
}

long Snd_voice_bank_load(char *name, long stage, long a, long mode) {
  long i;
  long ret;
  char path[0x110];

  ret = -1;
  if (mode == 0) {
    for (i = 0; i < 0x11B; i++) {
      if (strcmp(Snd_voice_pl0_tbl[i].name, name) == 0) {
        sprintf(path, "Pl0/VOICE/stage%d/%s", stage, Snd_voice_pl0_tbl[i].file);
        ret = atoi(Snd_voice_pl0_tbl[i].no);
        break;
      }
    }
    if (i == 0x11B) {
      return 0;
    }
  } else {
    for (i = 0; i < 0x13E; i++) {
      if (strcmp(Snd_voice_pl1_tbl[i].name, name) == 0) {
        sprintf(path, "Pl1/VOICE/stage%d/%s", stage, Snd_voice_pl1_tbl[i].file);
        ret = atoi(Snd_voice_pl1_tbl[i].no);
        break;
      }
    }
    if (i == 0x13E) {
      return 0;
    }
  }
  ret += 0xF7;
  if (strcmp(path, Snd_work.voice_path) == 0) {
    return ret;
  }
  strcpy(Snd_work.voice_path, path);
  if (Snd_work.voice_flg == 1) {
    sndPopGroup();
    Snd_work.group_num--;
    Snd_work.voice_flg = 0;
    Snd_work.bank[Snd_work.voice_bank].use = 0;
  }
  if (Snd_bank_read(path, a, 0) == 0) {
    DEBUG_PRINT("voice load error %s %d", name, ret);
    return ret;
  }
  Snd_work.voice_flg = 1;
  return ret;
}

ulong Snd_bank_size_get(char *name, long type, ulong *out) {
  STREAM_DAT *tbl;
  ulong size;
  long i;
  char file[0x104];

  tbl = 0;
  size = 0;
  memset(file, 0, 0x104);
  for (i = strlen(name); i > 0; i--) {
    if (name[i] == '\\' || name[i] == '/') {
      strcpy(file, &name[i] + 1);
      break;
    }
  }
  switch (type) {
  case 0:
    size = Stream_door_tbl[0].v[0] + Stream_door_tbl[0].v[1] + Stream_door_tbl[0].v[2] +
           Stream_door_tbl[0].v[3];
    out[0] = Stream_door_tbl[0].v[0];
    out[1] = Stream_door_tbl[0].v[1];
    out[2] = Stream_door_tbl[0].v[2];
    break;
  case 1:
    size = Stream_arms_tbl[0].v[0] + Stream_arms_tbl[0].v[1] + Stream_arms_tbl[0].v[2] +
           Stream_arms_tbl[0].v[3];
    out[0] = Stream_arms_tbl[0].v[0];
    out[1] = Stream_arms_tbl[0].v[1];
    out[2] = Stream_arms_tbl[0].v[2];
    break;
  case 2:
    tbl = Stream_room_tbl;
    break;
  case 3:
    tbl = Stream_enem_tbl;
    break;
  case 4:
    tbl = Stream_core_tbl;
    break;
  case 6:
    tbl = Stream_bgm_tbl;
    break;
  case 7:
    tbl = Stream_voice_tbl;
    break;
  case 8:
    tbl = Stream_die_tbl;
    break;
  default:
    size = 0;
    out[0] = out[1] = out[2] = 0;
    break;
  }
  if (tbl != 0) {
    for (i = 0;; i++) {
      if (tbl[i].name[0] == 0) {
        break;
      }
      if (strcmp(tbl[i].name, file) == 0) {
        size = tbl[i].v[0] + tbl[i].v[1] + tbl[i].v[2] + tbl[i].v[3];
        out[0] = tbl[i].v[0];
        out[1] = tbl[i].v[1];
        out[2] = tbl[i].v[2];
        break;
      }
    }
    if (size == 0) {
      out[0] = out[1] = out[2] = size = 0;
    }
  }
  size += 12;
  return (size + 31) & ~31;
}

long Snd_stream_open(long type, long no, long ch, long mode) {
  DEBUG_PRINT("type %d no %d ch %d", type, no, ch);
  if (Snd_main_file_tbl[no] == 0) {
    return 1;
  }
  DEBUG_PRINT("stream %08x", &Snd_work.st[ch]);
  Stream_open(&Snd_work.st[ch], Snd_main_file_tbl[no]);
  return 1;
}

long Dvd_drive_ck(void) {
  long ret;
  long status;

  status = DVDGetDriveStatus();
  switch (status) {
  case -1:
    ret = 0;
    break;
  case 4:
    ret = 0;
    break;
  case 5:
    ret = 0;
    break;
  case 6:
    ret = 0;
    break;
  case 11:
    ret = 0;
    break;
  default:
    ret = 1;
    break;
  }
  return ret;
}

/* Room sounds of each stage. The counts don't always agree with the table sizes: Snd_item_search runs on into the
   next table. */
SND_ITEM Snd_room1_item_tbl[29] __attribute__((aligned(8))) = {
  {"room000", 0xDD, 0x300000, 0x0},
  {"room100", 0xDD, 0x0, 0x0},
  {"room101", 0xDD, 0x40FC00, 0x2},
  {"room102", 0xDD, 0x400, 0x3},
  {"room103", 0xDD, 0x400, 0x0},
  {"room104", 0xDD, 0x0, 0x0},
  {"room105", 0xDD, 0x400000, 0x20},
  {"room106", 0xDD, 0x1C00, 0x1C},
  {"room107", 0xDD, 0x0, 0x0},
  {"room108", 0xDD, 0x1C20, 0x0},
  {"room109", 0xDD, 0x7C00, 0x42},
  {"room10a", 0xDD, 0x400, 0x0},
  {"room10b", 0xDD, 0xC00, 0x2},
  {"room10c", 0xDD, 0x400C10, 0x0},
  {"room10d", 0xDD, 0x0, 0x0},
  {"room10e", 0xDD, 0x2C00, 0x100},
  {"room10f", 0xDD, 0x300000, 0x1C},
  {"room110", 0xDD, 0x400C00, 0x0},
  {"room111", 0xDD, 0x3FC00, 0x0},
  {"room112", 0xDD, 0x797EFE, 0x180},
  {"room113", 0xDD, 0x400, 0x180},
  {"room114", 0xDD, 0x400000, 0x20},
  {"room115", 0xDD, 0xC00, 0x100},
  {"room116", 0xDD, 0x400000, 0x0},
  {"room117", 0xDD, 0x1C00, 0x0},
  {"room118", 0xDD, 0x0, 0x0},
  {"room119", 0xDD, 0x0, 0x0},
  {"room11a", 0xDD, 0x0, 0x0},
  {"room11c", 0xDD, 0x3C00, 0x0},
};
long Snd_room1_item_num = 58;

SND_ITEM Snd_room2_item_tbl[27] = {
  {"room000", 0xDD, 0x300000, 0x0},
  {"room200", 0xDD, 0x4FFFC0, 0x1C},
  {"room201", 0xDD, 0x700000, 0x1A0},
  {"room202", 0xDD, 0x400400, 0x40},
  {"room203", 0xDD, 0x50, 0x0},
  {"room204", 0xDD, 0x427800, 0x20},
  {"room205", 0xDD, 0xC00, 0x0},
  {"room206", 0xDD, 0x1C00, 0x0},
  {"room207", 0xDD, 0x400400, 0x20},
  {"room208", 0xDD, 0x301000, 0x19C},
  {"room209", 0xDD, 0x0, 0x1C0},
  {"room20a", 0xDD, 0x400000, 0x60},
  {"room20b", 0xDD, 0x401C00, 0x20},
  {"room20c", 0xDD, 0x400400, 0x20},
  {"room20d", 0xDD, 0xFC00, 0x0},
  {"room20e", 0xDD, 0x0, 0x2},
  {"room20f", 0xDD, 0x402400, 0x20},
  {"room210", 0xDD, 0x0, 0x100},
  {"room211", 0xDD, 0x403800, 0x20},
  {"room212", 0xDD, 0x400, 0x0},
  {"room213", 0xDD, 0x9C00, 0x0},
  {"room214", 0xDD, 0x400, 0x180},
  {"room215", 0xDD, 0x6C00, 0x100},
  {"room216", 0xDD, 0x1C20, 0x0},
  {"room219", 0xDD, 0x7C00, 0x0},
  {"room21a", 0xDD, 0x7C00, 0x0},
  {"room21b", 0xDD, 0xFFC00, 0x0},
};
long Snd_room2_item_num = 51;

SND_ITEM Snd_room3_item_tbl[15] = {
  {"room000", 0xDD, 0x300000, 0x0},
  {"room300", 0xDD, 0xFC00, 0x0},
  {"room301", 0xDD, 0xF7F00, 0x800},
  {"room302", 0xDD, 0xC, 0x0},
  {"room303", 0xDD, 0xC00, 0x600},
  {"room304", 0xDD, 0x1C0C, 0x800},
  {"room305", 0xDD, 0x0, 0x0},
  {"room306", 0xDD, 0x1C50, 0x0},
  {"room307", 0xDD, 0xFC00, 0x800},
  {"room308", 0xDD, 0x3C00, 0x0},
  {"room309", 0xDD, 0x1C00, 0x600},
  {"room30a", 0xDD, 0x40C, 0x0},
  {"room30b", 0xDD, 0xFFF00, 0x800},
  {"room30c", 0xDD, 0x300000, 0x1C},
  {"room30d", 0xDD, 0x300000, 0x1C},
};
long Snd_room3_item_num = 22;

SND_ITEM Snd_room4_item_tbl[17] = {
  {"room000", 0xDD, 0x300000, 0x0},
  {"room400", 0xDD, 0x1C0C, 0x0},
  {"room401", 0xDD, 0x700C00, 0x13C},
  {"room402", 0xDD, 0xC, 0x0},
  {"room403", 0xDD, 0x301F10, 0x11C},
  {"room404", 0xDD, 0x3FC00, 0x0},
  {"room405", 0xDD, 0xC, 0x0},
  {"room407", 0xDD, 0x1C0C, 0x0},
  {"room408", 0xDD, 0x1FC0C, 0x801C},
  {"room409", 0xDD, 0xFDF0C, 0x0},
  {"room40a", 0xDD, 0x4FEF00, 0x0},
  {"room40b", 0xDD, 0x0, 0x0},
  {"room40c", 0xDD, 0xFC00, 0x0},
  {"room40d", 0xDD, 0x400, 0x0},
  {"room40e", 0xDD, 0x41FC00, 0x0},
  {"room40f", 0xDD, 0x0, 0x0},
  {"room410", 0xDD, 0x3C0C, 0x0},
};
long Snd_room4_item_num = 24;

SND_ITEM Snd_room5_item_tbl[11] = {
  {"room000", 0xDD, 0x300000, 0x0},
  {"room500", 0xDD, 0x7FC00, 0x0},
  {"room501", 0xDD, 0x3C00, 0x0},
  {"room502", 0xDD, 0x0, 0x0},
  {"room503", 0xDD, 0x300C00, 0x1C},
  {"room504", 0xDD, 0x1C00, 0x0},
  {"room505", 0xDD, 0x3FC00, 0x0},
  {"room506", 0xDD, 0x800, 0x0},
  {"room507", 0xDD, 0xC00, 0x0},
  {"room508", 0xDD, 0x0, 0x0},
  {"room509", 0xDD, 0x401C00, 0x600},
};
long Snd_room5_item_num = 15;

SND_ITEM Snd_room6_item_tbl[25] = {
  {"room000", 0xDD, 0x300000, 0x0},
  {"room600", 0xDD, 0x0, 0x0},
  {"room601", 0xDD, 0xF400, 0x8000},
  {"room602", 0xDD, 0x3FC00, 0x0},
  {"room603", 0xDD, 0x73CF50, 0x83C},
  {"room604", 0xDD, 0x3FFFFE, 0x1},
  {"room605", 0xDD, 0xC00, 0x0},
  {"room606", 0xDD, 0x400000, 0x20},
  {"room607", 0xDD, 0x300000, 0x11C},
  {"room608", 0xDD, 0x400, 0x0},
  {"room609", 0xDD, 0x0, 0x140},
  {"room60a", 0xDD, 0x1FC00, 0x180},
  {"room60b", 0xDD, 0x400C00, 0x0},
  {"room60c", 0xDD, 0x4FEE00, 0x20},
  {"room60d", 0xDD, 0x0, 0x0},
  {"room60e", 0xDD, 0x400, 0x0},
  {"room60f", 0xDD, 0x0, 0x0},
  {"room610", 0xDD, 0x17C00, 0x0},
  {"room611", 0xDD, 0x7F800, 0x0},
  {"room612", 0xDD, 0x303C00, 0x1C},
  {"room613", 0xDD, 0x113C0, 0x0},
  {"room614", 0xDD, 0x7C00, 0x20},
  {"room615", 0xDD, 0xFC00, 0x180},
  {"room616", 0xDD, 0x1C00, 0x0},
  {"room617", 0xDD, 0x47FC00, 0x200},
};
long Snd_room6_item_num = 38;

SND_ITEM Snd_room7_item_tbl[6] = {
  {"room000", 0xDD, 0x300000, 0x0},
  {"room700", 0xDD, 0x470C00, 0x3F},
  {"room701", 0xDD, 0x303C00, 0x1C},
  {"room702", 0xDD, 0x4FFC00, 0x600},
  {"room703", 0xDD, 0x40FC00, 0x1C},
  {"room704", 0xDD, 0x701C00, 0x61C},
};
long Snd_room7_item_num = 11;

SND_ITEM Snd_room8_item_tbl[2] __attribute__((aligned(8))) = {
  {"room000", 0xDD, 0x300000, 0x0},
  {"room800", 0xDD, 0x300000, 0x1C},
};
long Snd_room8_item_num = 2;

SND_ITEM Snd_enemy_item_tbl[71] __attribute__((aligned(8))) = {
  {"enem00", 0xB8, 0x3FFF, 0x0},
  {"enem01", 0xB8, 0x3FFF, 0x0},
  {"enem02", 0xB8, 0x3FFF, 0x0},
  {"enem03", 0xB8, 0x3FFF, 0x0},
  {"enem04", 0xB8, 0x3FFF, 0x0},
  {"enem05", 0xB8, 0x3FFF, 0x0},
  {"enem06", 0xB8, 0x1DFF, 0x0},
  {"enem07", 0xB8, 0x7F, 0x0},
  {"enem08", 0xB8, 0x7FF, 0x0},
  {"enem09", 0xB8, 0x7FF, 0x0},
  {"enem10", 0xB8, 0xF, 0x0},
  {"enem11", 0xB8, 0x7FF, 0x0},
  {"enem12", 0xB8, 0x1F, 0x0},
  {"enem13", 0xB8, 0x3FFF, 0x0},
  {"enem14", 0xB8, 0x3FFF, 0x0},
  {"enem15", 0xB8, 0x3FFF, 0x0},
  {"enem16", 0xB8, 0x7BB, 0x0},
  {"enem17", 0xB8, 0x3F, 0x0},
  {"enem18", 0xB8, 0xFF, 0x0},
  {"enem19", 0xB8, 0x3FF, 0x0},
  {"enem20", 0xB8, 0x3FF, 0x0},
  {"enem21", 0xB8, 0x7FFF, 0x0},
  {"enem22", 0xB8, 0x1F, 0x0},
  {"enem23", 0xB8, 0x7FFF, 0x0},
  {"enem24", 0xB8, 0x7FFF015F, 0x0},
  {"enem25", 0xB8, 0xDFFF, 0x0},
  {"enem26", 0xB8, 0x13FF, 0x0},
  {"enem27", 0xB8, 0x3, 0x0},
  {"enem28", 0xB8, 0xF0000, 0x0},
  {"enem29", 0xB8, 0xF0000, 0x0},
  {"enem30", 0xB8, 0x800F0000, 0x0},
  {"enem31", 0xB8, 0xF0000, 0x0},
  {"enem32", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem33", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem34", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem35", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem36", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem37", 0xB8, 0x800F3FFF, 0x0},
  {"enem38", 0xB8, 0xF3FFF, 0x0},
  {"enem39", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem40", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem41", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem42", 0xB8, 0xFF3FFF, 0x0},
  {"enem43", 0xB8, 0x800F3FFF, 0x0},
  {"enem44", 0xB8, 0xF3FFF, 0x0},
  {"enem45", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem48", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem49", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem50", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem51", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem52", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem53", 0xB8, 0x800F3FFF, 0x0},
  {"enem54", 0xB8, 0xF3FFF, 0x0},
  {"enem55", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem56", 0xB8, 0x3FFF3FFF, 0x0},
  {"enem59", 0xB8, 0x3FEF07BB, 0x0},
  {"enem60", 0xB8, 0xF001F, 0x0},
  {"enem61", 0xB8, 0xF01FF, 0x0},
  {"enem62", 0xB8, 0x800F001F, 0x0},
  {"enem63", 0xB8, 0xF001F, 0x0},
  {"enem64", 0xB8, 0x30D6B, 0x0},
  {"enem65", 0xB8, 0x800F07FF, 0x0},
  {"enem66", 0xB8, 0xF07FF, 0x0},
  {"enem67", 0xB8, 0x800F003F, 0x0},
  {"enem68", 0xB8, 0xF003F, 0x0},
  {"enem69", 0xB8, 0x300FF, 0x0},
  {"enem70", 0xB8, 0x800F3FFF, 0x0},
  {"enem71", 0xB8, 0xF3FFF, 0x0},
  {"enem72", 0xB8, 0x7FFF015F, 0x0},
  {"enem98", 0xB8, 0x800F3FFF, 0x0},
  {"enem99", 0xB8, 0xF3FFF, 0x0},
};
long Snd_enemy_item_num = 71;

/* Voice files of Pl0 and Pl1. */
VOICE_TBL Snd_voice_pl0_tbl[283] = {
  {"stage0/v000", "v0p0.dat", "0"},
  {"stage0/v001", "v0p0.dat", "1"},
  {"stage0/v002", "v0p0.dat", "2"},
  {"stage0/v003", "v0p0.dat", "3"},
  {"stage0/v004", "v0p0.dat", "4"},
  {"stage0/v005", "v0p0.dat", "5"},
  {"stage0/v006", "v0p0.dat", "6"},
  {"stage0/v007", "v0p0.dat", "7"},
  {"stage0/v008", "v0p0.dat", "8"},
  {"stage0/v009", "v0p0.dat", "9"},
  {"stage0/v010", "v0p0.dat", "10"},
  {"stage0/v011", "v0p0.dat", "11"},
  {"stage0/v012", "v0p0.dat", "12"},
  {"stage1/v000", "v1p0.dat", "0"},
  {"stage1/v001", "v1p0.dat", "1"},
  {"stage1/v002", "v1p0.dat", "2"},
  {"stage1/v003", "v1p0.dat", "3"},
  {"stage1/v004", "v1p0.dat", "4"},
  {"stage1/v005", "v1p0.dat", "5"},
  {"stage1/v006", "v1p0.dat", "6"},
  {"stage1/v007", "v1p0.dat", "7"},
  {"stage1/v008", "v1p0.dat", "8"},
  {"stage1/v009", "v1p0.dat", "9"},
  {"stage1/v010", "v1p0.dat", "10"},
  {"stage1/v011", "v1p0.dat", "11"},
  {"stage1/v012", "v1p0.dat", "12"},
  {"stage1/v013", "v1p0.dat", "13"},
  {"stage1/v014", "v1p0.dat", "14"},
  {"stage1/v015", "v1p0.dat", "15"},
  {"stage1/v016", "v1p1.dat", "0"},
  {"stage1/v017", "v1p1.dat", "1"},
  {"stage1/v018", "v1p1.dat", "2"},
  {"stage1/v019", "v1p1.dat", "3"},
  {"stage1/v020", "v1p1.dat", "4"},
  {"stage1/v021", "v1p1.dat", "5"},
  {"stage1/v022", "v1p1.dat", "6"},
  {"stage1/v023", "v1p1.dat", "7"},
  {"stage1/v024", "v1p1.dat", "8"},
  {"stage1/v025", "v1p1.dat", "9"},
  {"stage1/v026", "v1p1.dat", "10"},
  {"stage1/v027", "v1p1.dat", "11"},
  {"stage1/v028", "v1p1.dat", "12"},
  {"stage1/v029", "v1p1.dat", "13"},
  {"stage2/v001", "v2p0.dat", "0"},
  {"stage2/v002", "v2p0.dat", "1"},
  {"stage2/v003", "v2p0.dat", "2"},
  {"stage2/v004", "v2p0.dat", "3"},
  {"stage2/v006", "v2p0.dat", "4"},
  {"stage2/v007", "v2p0.dat", "5"},
  {"stage2/v008", "v2p0.dat", "6"},
  {"stage2/v009", "v2p0.dat", "7"},
  {"stage2/v010", "v2p0.dat", "8"},
  {"stage2/v011", "v2p0.dat", "9"},
  {"stage2/v012", "v2p0.dat", "10"},
  {"stage2/v013", "v2p0.dat", "11"},
  {"stage2/v014", "v2p0.dat", "12"},
  {"stage2/v015", "v2p0.dat", "13"},
  {"stage2/v016", "v2p0.dat", "14"},
  {"stage2/v017", "v2p0.dat", "15"},
  {"stage2/v019", "v2p1.dat", "0"},
  {"stage2/v020", "v2p1.dat", "1"},
  {"stage2/v021", "v2p1.dat", "2"},
  {"stage2/v022", "v2p1.dat", "3"},
  {"stage2/v023", "v2p1.dat", "4"},
  {"stage2/v024", "v2p1.dat", "5"},
  {"stage2/v025", "v2p1.dat", "6"},
  {"stage2/v026", "v2p1.dat", "7"},
  {"stage2/v027", "v2p1.dat", "8"},
  {"stage2/v028", "v2p1.dat", "9"},
  {"stage2/v029", "v2p1.dat", "10"},
  {"stage2/v030", "v2p1.dat", "11"},
  {"stage2/v032", "v2p1.dat", "12"},
  {"stage3/v000", "v3p0.dat", "0"},
  {"stage3/v001", "v3p0.dat", "1"},
  {"stage3/v002", "v3p0.dat", "2"},
  {"stage3/v003", "v3p0.dat", "3"},
  {"stage3/v004", "v3p0.dat", "4"},
  {"stage3/v006", "v3p0.dat", "5"},
  {"stage3/v007", "v3p0.dat", "6"},
  {"stage3/v008", "v3p0.dat", "7"},
  {"stage3/v009", "v3p0.dat", "8"},
  {"stage3/v010", "v3p0.dat", "9"},
  {"stage3/v011", "v3p0.dat", "10"},
  {"stage3/v012", "v3p0.dat", "11"},
  {"stage3/v013", "v3p0.dat", "12"},
  {"stage3/v014", "v3p0.dat", "13"},
  {"stage3/v015", "v3p0.dat", "14"},
  {"stage3/v016", "v3p0.dat", "15"},
  {"stage3/v017", "v3p1.dat", "0"},
  {"stage3/v018", "v3p1.dat", "1"},
  {"stage3/v019", "v3p1.dat", "2"},
  {"stage3/v020", "v3p1.dat", "3"},
  {"stage3/v021", "v3p1.dat", "4"},
  {"stage3/v022", "v3p1.dat", "5"},
  {"stage3/v023", "v3p1.dat", "6"},
  {"stage3/v024", "v3p1.dat", "7"},
  {"stage3/v025", "v3p1.dat", "8"},
  {"stage3/v026", "v3p1.dat", "9"},
  {"stage3/v027", "v3p1.dat", "10"},
  {"stage3/v028", "v3p1.dat", "11"},
  {"stage3/v030", "v3p1.dat", "12"},
  {"stage3/v031", "v3p1.dat", "13"},
  {"stage3/v032", "v3p1.dat", "14"},
  {"stage3/v033", "v3p1.dat", "15"},
  {"stage3/v034", "v3p2.dat", "0"},
  {"stage3/v035", "v3p2.dat", "1"},
  {"stage3/v036", "v3p2.dat", "2"},
  {"stage3/v037", "v3p2.dat", "3"},
  {"stage3/v038", "v3p2.dat", "4"},
  {"stage3/v039", "v3p2.dat", "5"},
  {"stage3/v040", "v3p2.dat", "6"},
  {"stage3/v041", "v3p2.dat", "7"},
  {"stage3/v042", "v3p2.dat", "8"},
  {"stage3/v043", "v3p2.dat", "9"},
  {"stage3/v044", "v3p2.dat", "10"},
  {"stage3/v045", "v3p2.dat", "11"},
  {"stage3/v046", "v3p2.dat", "12"},
  {"stage3/v047", "v3p2.dat", "13"},
  {"stage3/v048", "v3p2.dat", "14"},
  {"stage3/v049", "v3p2.dat", "15"},
  {"stage3/v050", "v3p3.dat", "0"},
  {"stage3/v051", "v3p3.dat", "1"},
  {"stage3/v052", "v3p3.dat", "2"},
  {"stage3/v053", "v3p3.dat", "3"},
  {"stage3/v054", "v3p3.dat", "4"},
  {"stage3/v055", "v3p3.dat", "5"},
  {"stage3/v056", "v3p3.dat", "6"},
  {"stage3/v057", "v3p3.dat", "7"},
  {"stage3/v058", "v3p3.dat", "8"},
  {"stage3/v059", "v3p3.dat", "9"},
  {"stage3/v060", "v3p3.dat", "10"},
  {"stage3/v061", "v3p3.dat", "11"},
  {"stage3/v062", "v3p3.dat", "12"},
  {"stage3/v063", "v3p3.dat", "13"},
  {"stage3/v064", "v3p3.dat", "14"},
  {"stage3/v065", "v3p3.dat", "15"},
  {"stage3/v066", "v3p4.dat", "0"},
  {"stage3/v067", "v3p4.dat", "1"},
  {"stage3/v068", "v3p4.dat", "2"},
  {"stage3/v069", "v3p4.dat", "3"},
  {"stage3/v070", "v3p4.dat", "4"},
  {"stage3/v071", "v3p4.dat", "5"},
  {"stage4/v001", "v4p0.dat", "0"},
  {"stage4/v002", "v4p0.dat", "1"},
  {"stage4/v003", "v4p0.dat", "2"},
  {"stage4/v004", "v4p0.dat", "3"},
  {"stage4/v005", "v4p0.dat", "4"},
  {"stage4/v006", "v4p0.dat", "5"},
  {"stage4/v007", "v4p0.dat", "6"},
  {"stage4/v008", "v4p0.dat", "7"},
  {"stage4/v009", "v4p0.dat", "8"},
  {"stage4/v010", "v4p0.dat", "9"},
  {"stage4/v011", "v4p0.dat", "10"},
  {"stage4/v012", "v4p0.dat", "11"},
  {"stage4/v013", "v4p0.dat", "12"},
  {"stage4/v014", "v4p0.dat", "13"},
  {"stage4/v015", "v4p0.dat", "14"},
  {"stage4/v016", "v4p0.dat", "15"},
  {"stage4/v017", "v4p1.dat", "0"},
  {"stage4/v018", "v4p1.dat", "1"},
  {"stage4/v019", "v4p1.dat", "2"},
  {"stage4/v020", "v4p1.dat", "3"},
  {"stage4/v021", "v4p1.dat", "4"},
  {"stage4/v022", "v4p1.dat", "5"},
  {"stage4/v023", "v4p1.dat", "6"},
  {"stage4/v025", "v4p1.dat", "7"},
  {"stage4/v026", "v4p1.dat", "8"},
  {"stage4/v027", "v4p1.dat", "9"},
  {"stage4/v028", "v4p1.dat", "10"},
  {"stage4/v029", "v4p1.dat", "11"},
  {"stage4/v032", "v4p1.dat", "12"},
  {"stage4/v033", "v4p1.dat", "13"},
  {"stage4/v034", "v4p1.dat", "14"},
  {"stage4/v035", "v4p1.dat", "15"},
  {"stage4/v036", "v4p2.dat", "0"},
  {"stage4/v037", "v4p2.dat", "1"},
  {"stage4/v038", "v4p2.dat", "2"},
  {"stage4/v039", "v4p2.dat", "3"},
  {"stage4/v040", "v4p2.dat", "4"},
  {"stage4/v041", "v4p2.dat", "5"},
  {"stage5/v000", "v5p0.dat", "0"},
  {"stage5/v001", "v5p0.dat", "1"},
  {"stage5/v003", "v5p0.dat", "2"},
  {"stage5/v004", "v5p0.dat", "3"},
  {"stage5/v005", "v5p0.dat", "4"},
  {"stage5/v006", "v5p0.dat", "5"},
  {"stage5/v007", "v5p0.dat", "6"},
  {"stage5/v008", "v5p0.dat", "7"},
  {"stage5/v009", "v5p0.dat", "8"},
  {"stage5/v010", "v5p0.dat", "9"},
  {"stage5/v011", "v5p0.dat", "10"},
  {"stage5/v012", "v5p0.dat", "11"},
  {"stage5/v013", "v5p0.dat", "12"},
  {"stage5/v014", "v5p0.dat", "13"},
  {"stage5/v015", "v5p0.dat", "14"},
  {"stage5/v016", "v5p0.dat", "15"},
  {"stage5/v017", "v5p1.dat", "0"},
  {"stage5/v019", "v5p1.dat", "1"},
  {"stage5/v020", "v5p1.dat", "2"},
  {"stage6/v000", "v6p0.dat", "0"},
  {"stage6/v001", "v6p0.dat", "1"},
  {"stage6/v002", "v6p0.dat", "2"},
  {"stage6/v003", "v6p0.dat", "3"},
  {"stage6/v004", "v6p0.dat", "4"},
  {"stage6/v005", "v6p0.dat", "5"},
  {"stage6/v006", "v6p0.dat", "6"},
  {"stage6/v007", "v6p0.dat", "7"},
  {"stage6/v008", "v6p0.dat", "8"},
  {"stage6/v009", "v6p0.dat", "9"},
  {"stage6/v010", "v6p0.dat", "10"},
  {"stage6/v011", "v6p0.dat", "11"},
  {"stage6/v012", "v6p0.dat", "12"},
  {"stage6/v013", "v6p0.dat", "13"},
  {"stage6/v014", "v6p0.dat", "14"},
  {"stage6/v015", "v6p0.dat", "15"},
  {"stage6/v016", "v6p1.dat", "0"},
  {"stage6/v017", "v6p1.dat", "1"},
  {"stage6/v018", "v6p1.dat", "2"},
  {"stage6/v019", "v6p1.dat", "3"},
  {"stage6/v020", "v6p1.dat", "4"},
  {"stage6/v021", "v6p1.dat", "5"},
  {"stage6/v022", "v6p1.dat", "6"},
  {"stage6/v023", "v6p1.dat", "7"},
  {"stage6/v024", "v6p1.dat", "8"},
  {"stage6/v025", "v6p1.dat", "9"},
  {"stage6/v026", "v6p1.dat", "10"},
  {"stage6/v027", "v6p1.dat", "11"},
  {"stage6/v028", "v6p1.dat", "12"},
  {"stage6/v029", "v6p1.dat", "13"},
  {"stage6/v030", "v6p1.dat", "14"},
  {"stage6/v031", "v6p1.dat", "15"},
  {"stage6/v032", "v6p2.dat", "0"},
  {"stage6/v033", "v6p2.dat", "1"},
  {"stage6/v034", "v6p2.dat", "2"},
  {"stage6/v035", "v6p2.dat", "3"},
  {"stage6/v036", "v6p2.dat", "4"},
  {"stage6/v037", "v6p2.dat", "5"},
  {"stage6/v038", "v6p2.dat", "6"},
  {"stage6/v039", "v6p2.dat", "7"},
  {"stage6/v040", "v6p2.dat", "8"},
  {"stage6/v041", "v6p2.dat", "9"},
  {"stage6/v042", "v6p2.dat", "10"},
  {"stage6/v043", "v6p2.dat", "11"},
  {"stage6/v044", "v6p2.dat", "12"},
  {"stage6/v045", "v6p2.dat", "13"},
  {"stage6/v046", "v6p2.dat", "14"},
  {"stage6/v047", "v6p2.dat", "15"},
  {"stage6/v048", "v6p3.dat", "0"},
  {"stage6/v050", "v6p3.dat", "1"},
  {"stage6/v051", "v6p3.dat", "2"},
  {"stage6/v052", "v6p3.dat", "3"},
  {"stage6/v053", "v6p3.dat", "4"},
  {"stage6/v054", "v6p3.dat", "5"},
  {"stage6/v055", "v6p3.dat", "6"},
  {"stage6/v056", "v6p3.dat", "7"},
  {"stage6/v057", "v6p3.dat", "8"},
  {"stage6/v058", "v6p3.dat", "9"},
  {"stage6/v059", "v6p3.dat", "10"},
  {"stage6/v060", "v6p3.dat", "11"},
  {"stage6/v061", "v6p3.dat", "12"},
  {"stage6/v062", "v6p3.dat", "13"},
  {"stage6/v063", "v6p3.dat", "14"},
  {"stage6/v064", "v6p3.dat", "15"},
  {"stage6/v065", "v6p4.dat", "0"},
  {"stage7/v000", "v7p0.dat", "0"},
  {"stage7/v001", "v7p0.dat", "1"},
  {"stage7/v002", "v7p0.dat", "2"},
  {"stage7/v003", "v7p0.dat", "3"},
  {"stage7/v004", "v7p0.dat", "4"},
  {"stage7/v005", "v7p0.dat", "5"},
  {"stage7/v006", "v7p0.dat", "6"},
  {"stage7/v007", "v7p0.dat", "7"},
  {"stage7/v008", "v7p0.dat", "8"},
  {"stage7/v009", "v7p0.dat", "9"},
  {"stage7/v010", "v7p0.dat", "10"},
  {"stage7/v011", "v7p0.dat", "11"},
  {"stage7/v012", "v7p0.dat", "12"},
  {"stage7/v013", "v7p0.dat", "13"},
  {"stage7/v014", "v7p0.dat", "14"},
  {"stage7/v015", "v7p0.dat", "15"},
  {"stage8/v000", "v8p0.dat", "0"},
  {"stage8/v002", "v8p0.dat", "1"},
  {"stage8/v100", "v8p0.dat", "2"},
};

VOICE_TBL Snd_voice_pl1_tbl[318] = {
  {"stage0/v000", "v0p0.dat", "0"},
  {"stage0/v001", "v0p0.dat", "1"},
  {"stage0/v002", "v0p0.dat", "2"},
  {"stage0/v003", "v0p0.dat", "3"},
  {"stage0/v004", "v0p0.dat", "4"},
  {"stage0/v005", "v0p0.dat", "5"},
  {"stage0/v006", "v0p0.dat", "6"},
  {"stage0/v007", "v0p0.dat", "7"},
  {"stage0/v008", "v0p0.dat", "8"},
  {"stage0/v009", "v0p0.dat", "9"},
  {"stage0/v010", "v0p0.dat", "10"},
  {"stage0/v011", "v0p0.dat", "11"},
  {"stage0/v012", "v0p0.dat", "12"},
  {"stage0/v013", "v0p0.dat", "13"},
  {"stage0/v014", "v0p0.dat", "14"},
  {"stage1/v000", "v1p0.dat", "0"},
  {"stage1/v001", "v1p0.dat", "1"},
  {"stage1/v002", "v1p0.dat", "2"},
  {"stage1/v003", "v1p0.dat", "3"},
  {"stage1/v004", "v1p0.dat", "4"},
  {"stage1/v005", "v1p0.dat", "5"},
  {"stage1/v006", "v1p0.dat", "6"},
  {"stage1/v007", "v1p0.dat", "7"},
  {"stage1/v008", "v1p0.dat", "8"},
  {"stage1/v009", "v1p0.dat", "9"},
  {"stage1/v010", "v1p0.dat", "10"},
  {"stage1/v011", "v1p0.dat", "11"},
  {"stage1/v012", "v1p0.dat", "12"},
  {"stage1/v013", "v1p0.dat", "13"},
  {"stage1/v014", "v1p0.dat", "14"},
  {"stage1/v015", "v1p0.dat", "15"},
  {"stage1/v016", "v1p1.dat", "0"},
  {"stage1/v017", "v1p1.dat", "1"},
  {"stage1/v018", "v1p1.dat", "2"},
  {"stage1/v019", "v1p1.dat", "3"},
  {"stage1/v020", "v1p1.dat", "4"},
  {"stage1/v021", "v1p1.dat", "5"},
  {"stage1/v022", "v1p1.dat", "6"},
  {"stage1/v023", "v1p1.dat", "7"},
  {"stage1/v024", "v1p1.dat", "8"},
  {"stage1/v025", "v1p1.dat", "9"},
  {"stage1/v026", "v1p1.dat", "10"},
  {"stage1/v027", "v1p1.dat", "11"},
  {"stage1/v028", "v1p1.dat", "12"},
  {"stage1/v029", "v1p1.dat", "13"},
  {"stage1/v030", "v1p1.dat", "14"},
  {"stage1/v031", "v1p1.dat", "15"},
  {"stage1/v032", "v1p2.dat", "0"},
  {"stage1/v033", "v1p2.dat", "1"},
  {"stage1/v034", "v1p2.dat", "2"},
  {"stage1/v035", "v1p2.dat", "3"},
  {"stage1/v036", "v1p2.dat", "4"},
  {"stage1/v037", "v1p2.dat", "5"},
  {"stage1/v038", "v1p2.dat", "6"},
  {"stage1/v039", "v1p2.dat", "7"},
  {"stage1/v040", "v1p2.dat", "8"},
  {"stage1/v041", "v1p2.dat", "9"},
  {"stage1/v042", "v1p2.dat", "10"},
  {"stage1/v043", "v1p2.dat", "11"},
  {"stage1/v044", "v1p2.dat", "12"},
  {"stage1/v045", "v1p2.dat", "13"},
  {"stage1/v046", "v1p2.dat", "14"},
  {"stage1/v047", "v1p2.dat", "15"},
  {"stage1/v048", "v1p3.dat", "0"},
  {"stage1/v049", "v1p3.dat", "1"},
  {"stage1/v050", "v1p3.dat", "2"},
  {"stage2/v000", "v2p0.dat", "0"},
  {"stage2/v001", "v2p0.dat", "1"},
  {"stage2/v002", "v2p0.dat", "2"},
  {"stage2/v003", "v2p0.dat", "3"},
  {"stage2/v004", "v2p0.dat", "4"},
  {"stage2/v005", "v2p0.dat", "5"},
  {"stage2/v006", "v2p0.dat", "6"},
  {"stage2/v007", "v2p0.dat", "7"},
  {"stage2/v008", "v2p0.dat", "8"},
  {"stage2/v009", "v2p0.dat", "9"},
  {"stage2/v010", "v2p0.dat", "10"},
  {"stage2/v011", "v2p0.dat", "11"},
  {"stage2/v012", "v2p0.dat", "12"},
  {"stage2/v013", "v2p0.dat", "13"},
  {"stage2/v014", "v2p0.dat", "14"},
  {"stage2/v015", "v2p0.dat", "15"},
  {"stage2/v016", "v2p1.dat", "0"},
  {"stage2/v017", "v2p1.dat", "1"},
  {"stage2/v018", "v2p1.dat", "2"},
  {"stage2/v019", "v2p1.dat", "3"},
  {"stage2/v020", "v2p1.dat", "4"},
  {"stage2/v021", "v2p1.dat", "5"},
  {"stage2/v022", "v2p1.dat", "6"},
  {"stage2/v023", "v2p1.dat", "7"},
  {"stage2/v024", "v2p1.dat", "8"},
  {"stage2/v025", "v2p1.dat", "9"},
  {"stage2/v026", "v2p1.dat", "10"},
  {"stage2/v027", "v2p1.dat", "11"},
  {"stage2/v028", "v2p1.dat", "12"},
  {"stage2/v029", "v2p1.dat", "13"},
  {"stage2/v030", "v2p1.dat", "14"},
  {"stage2/v031", "v2p1.dat", "15"},
  {"stage2/v032", "v2p2.dat", "0"},
  {"stage2/v033", "v2p2.dat", "1"},
  {"stage2/v034", "v2p2.dat", "2"},
  {"stage2/v035", "v2p2.dat", "3"},
  {"stage2/v036", "v2p2.dat", "4"},
  {"stage2/v037", "v2p2.dat", "5"},
  {"stage2/v038", "v2p2.dat", "6"},
  {"stage2/v039", "v2p2.dat", "7"},
  {"stage2/v040", "v2p2.dat", "8"},
  {"stage2/v041", "v2p2.dat", "9"},
  {"stage2/v042", "v2p2.dat", "10"},
  {"stage2/v043", "v2p2.dat", "11"},
  {"stage2/v044", "v2p2.dat", "12"},
  {"stage3/v000", "v3p0.dat", "0"},
  {"stage3/v001", "v3p0.dat", "1"},
  {"stage3/v002", "v3p0.dat", "2"},
  {"stage3/v003", "v3p0.dat", "3"},
  {"stage3/v004", "v3p0.dat", "4"},
  {"stage3/v005", "v3p0.dat", "5"},
  {"stage3/v006", "v3p0.dat", "6"},
  {"stage3/v007", "v3p0.dat", "7"},
  {"stage3/v008", "v3p0.dat", "8"},
  {"stage3/v009", "v3p0.dat", "9"},
  {"stage3/v010", "v3p0.dat", "10"},
  {"stage3/v011", "v3p0.dat", "11"},
  {"stage3/v012", "v3p0.dat", "12"},
  {"stage3/v013", "v3p0.dat", "13"},
  {"stage3/v014", "v3p0.dat", "14"},
  {"stage3/v015", "v3p0.dat", "15"},
  {"stage3/v016", "v3p1.dat", "0"},
  {"stage3/v017", "v3p1.dat", "1"},
  {"stage3/v018", "v3p1.dat", "2"},
  {"stage3/v019", "v3p1.dat", "3"},
  {"stage3/v020", "v3p1.dat", "4"},
  {"stage3/v021", "v3p1.dat", "5"},
  {"stage3/v022", "v3p1.dat", "6"},
  {"stage3/v023", "v3p1.dat", "7"},
  {"stage3/v024", "v3p1.dat", "8"},
  {"stage3/v025", "v3p1.dat", "9"},
  {"stage3/v026", "v3p1.dat", "10"},
  {"stage3/v027", "v3p1.dat", "11"},
  {"stage3/v028", "v3p1.dat", "12"},
  {"stage3/v029", "v3p1.dat", "13"},
  {"stage3/v030", "v3p1.dat", "14"},
  {"stage3/v031", "v3p1.dat", "15"},
  {"stage3/v032", "v3p2.dat", "0"},
  {"stage3/v033", "v3p2.dat", "1"},
  {"stage3/v034", "v3p2.dat", "2"},
  {"stage3/v035", "v3p2.dat", "3"},
  {"stage3/v036", "v3p2.dat", "4"},
  {"stage3/v037", "v3p2.dat", "5"},
  {"stage3/v038", "v3p2.dat", "6"},
  {"stage3/v039", "v3p2.dat", "7"},
  {"stage3/v040", "v3p2.dat", "8"},
  {"stage3/v041", "v3p2.dat", "9"},
  {"stage3/v042", "v3p2.dat", "10"},
  {"stage3/v043", "v3p2.dat", "11"},
  {"stage3/v044", "v3p2.dat", "12"},
  {"stage3/v045", "v3p2.dat", "13"},
  {"stage3/v046", "v3p2.dat", "14"},
  {"stage3/v047", "v3p2.dat", "15"},
  {"stage3/v048", "v3p3.dat", "0"},
  {"stage3/v049", "v3p3.dat", "1"},
  {"stage3/v050", "v3p3.dat", "2"},
  {"stage3/v051", "v3p3.dat", "3"},
  {"stage4/v000", "v4p0.dat", "0"},
  {"stage4/v001", "v4p0.dat", "1"},
  {"stage4/v002", "v4p0.dat", "2"},
  {"stage4/v003", "v4p0.dat", "3"},
  {"stage4/v004", "v4p0.dat", "4"},
  {"stage4/v005", "v4p0.dat", "5"},
  {"stage4/v006", "v4p0.dat", "6"},
  {"stage4/v007", "v4p0.dat", "7"},
  {"stage4/v008", "v4p0.dat", "8"},
  {"stage4/v009", "v4p0.dat", "9"},
  {"stage4/v010", "v4p0.dat", "10"},
  {"stage4/v011", "v4p0.dat", "11"},
  {"stage4/v012", "v4p0.dat", "12"},
  {"stage4/v013", "v4p0.dat", "13"},
  {"stage4/v014", "v4p0.dat", "14"},
  {"stage4/v015", "v4p0.dat", "15"},
  {"stage4/v016", "v4p1.dat", "0"},
  {"stage4/v017", "v4p1.dat", "1"},
  {"stage4/v018", "v4p1.dat", "2"},
  {"stage4/v019", "v4p1.dat", "3"},
  {"stage4/v020", "v4p1.dat", "4"},
  {"stage4/v021", "v4p1.dat", "5"},
  {"stage4/v022", "v4p1.dat", "6"},
  {"stage4/v023", "v4p1.dat", "7"},
  {"stage4/v024", "v4p1.dat", "8"},
  {"stage4/v025", "v4p1.dat", "9"},
  {"stage4/v026", "v4p1.dat", "10"},
  {"stage4/v027", "v4p1.dat", "11"},
  {"stage4/v028", "v4p1.dat", "12"},
  {"stage4/v029", "v4p1.dat", "13"},
  {"stage4/v030", "v4p1.dat", "14"},
  {"stage4/v031", "v4p1.dat", "15"},
  {"stage4/v032", "v4p2.dat", "0"},
  {"stage4/v033", "v4p2.dat", "1"},
  {"stage4/v034", "v4p2.dat", "2"},
  {"stage4/v035", "v4p2.dat", "3"},
  {"stage4/v036", "v4p2.dat", "4"},
  {"stage4/v037", "v4p2.dat", "5"},
  {"stage4/v038", "v4p2.dat", "6"},
  {"stage4/v039", "v4p2.dat", "7"},
  {"stage4/v040", "v4p2.dat", "8"},
  {"stage4/v041", "v4p2.dat", "9"},
  {"stage4/v042", "v4p2.dat", "10"},
  {"stage4/v043", "v4p2.dat", "11"},
  {"stage4/v044", "v4p2.dat", "12"},
  {"stage4/v045", "v4p2.dat", "13"},
  {"stage4/v046", "v4p2.dat", "14"},
  {"stage4/v047", "v4p2.dat", "15"},
  {"stage4/v048", "v4p3.dat", "0"},
  {"stage4/v049", "v4p3.dat", "1"},
  {"stage4/v050", "v4p3.dat", "2"},
  {"stage4/v051", "v4p3.dat", "3"},
  {"stage4/v052", "v4p3.dat", "4"},
  {"stage5/v000", "v5p0.dat", "0"},
  {"stage5/v001", "v5p0.dat", "1"},
  {"stage5/v002", "v5p0.dat", "2"},
  {"stage5/v003", "v5p0.dat", "3"},
  {"stage5/v004", "v5p0.dat", "4"},
  {"stage5/v005", "v5p0.dat", "5"},
  {"stage5/v006", "v5p0.dat", "6"},
  {"stage5/v007", "v5p0.dat", "7"},
  {"stage5/v008", "v5p0.dat", "8"},
  {"stage5/v009", "v5p0.dat", "9"},
  {"stage5/v010", "v5p0.dat", "10"},
  {"stage5/v011", "v5p0.dat", "11"},
  {"stage5/v012", "v5p0.dat", "12"},
  {"stage5/v013", "v5p0.dat", "13"},
  {"stage5/v014", "v5p0.dat", "14"},
  {"stage5/v015", "v5p0.dat", "15"},
  {"stage5/v016", "v5p1.dat", "0"},
  {"stage5/v017", "v5p1.dat", "1"},
  {"stage5/v018", "v5p1.dat", "2"},
  {"stage5/v019", "v5p1.dat", "3"},
  {"stage5/v020", "v5p1.dat", "4"},
  {"stage5/v021", "v5p1.dat", "5"},
  {"stage6/v000", "v6p0.dat", "0"},
  {"stage6/v001", "v6p0.dat", "1"},
  {"stage6/v002", "v6p0.dat", "2"},
  {"stage6/v003", "v6p0.dat", "3"},
  {"stage6/v004", "v6p0.dat", "4"},
  {"stage6/v005", "v6p0.dat", "5"},
  {"stage6/v006", "v6p0.dat", "6"},
  {"stage6/v007", "v6p0.dat", "7"},
  {"stage6/v008", "v6p0.dat", "8"},
  {"stage6/v009", "v6p0.dat", "9"},
  {"stage6/v010", "v6p0.dat", "10"},
  {"stage6/v011", "v6p0.dat", "11"},
  {"stage6/v013", "v6p0.dat", "12"},
  {"stage6/v014", "v6p0.dat", "13"},
  {"stage6/v015", "v6p0.dat", "14"},
  {"stage6/v016", "v6p0.dat", "15"},
  {"stage6/v017", "v6p1.dat", "0"},
  {"stage6/v018", "v6p1.dat", "1"},
  {"stage6/v019", "v6p1.dat", "2"},
  {"stage6/v020", "v6p1.dat", "3"},
  {"stage6/v021", "v6p1.dat", "4"},
  {"stage6/v022", "v6p1.dat", "5"},
  {"stage6/v023", "v6p1.dat", "6"},
  {"stage6/v024", "v6p1.dat", "7"},
  {"stage6/v025", "v6p1.dat", "8"},
  {"stage6/v026", "v6p1.dat", "9"},
  {"stage6/v027", "v6p1.dat", "10"},
  {"stage6/v028", "v6p1.dat", "11"},
  {"stage6/v029", "v6p1.dat", "12"},
  {"stage6/v030", "v6p1.dat", "13"},
  {"stage6/v031", "v6p1.dat", "14"},
  {"stage6/v032", "v6p1.dat", "15"},
  {"stage6/v033", "v6p2.dat", "0"},
  {"stage6/v034", "v6p2.dat", "1"},
  {"stage6/v035", "v6p2.dat", "2"},
  {"stage6/v036", "v6p2.dat", "3"},
  {"stage6/v037", "v6p2.dat", "4"},
  {"stage6/v038", "v6p2.dat", "5"},
  {"stage6/v039", "v6p2.dat", "6"},
  {"stage6/v040", "v6p2.dat", "7"},
  {"stage6/v041", "v6p2.dat", "8"},
  {"stage6/v042", "v6p2.dat", "9"},
  {"stage6/v043", "v6p2.dat", "10"},
  {"stage6/v044", "v6p2.dat", "11"},
  {"stage6/v045", "v6p2.dat", "12"},
  {"stage6/v046", "v6p2.dat", "13"},
  {"stage6/v047", "v6p2.dat", "14"},
  {"stage6/v048", "v6p2.dat", "15"},
  {"stage6/v049", "v6p3.dat", "0"},
  {"stage6/v050", "v6p3.dat", "1"},
  {"stage6/v051", "v6p3.dat", "2"},
  {"stage6/v052", "v6p3.dat", "3"},
  {"stage6/v053", "v6p3.dat", "4"},
  {"stage6/v054", "v6p3.dat", "5"},
  {"stage6/v055", "v6p3.dat", "6"},
  {"stage6/v056", "v6p3.dat", "7"},
  {"stage6/v057", "v6p3.dat", "8"},
  {"stage6/v058", "v6p3.dat", "9"},
  {"stage6/v059", "v6p3.dat", "10"},
  {"stage6/v100", "v6p3.dat", "11"},
  {"stage7/v000", "v7p0.dat", "0"},
  {"stage7/v001", "v7p0.dat", "1"},
  {"stage7/v002", "v7p0.dat", "2"},
  {"stage7/v003", "v7p0.dat", "3"},
  {"stage7/v004", "v7p0.dat", "4"},
  {"stage7/v005", "v7p0.dat", "5"},
  {"stage7/v006", "v7p0.dat", "6"},
  {"stage7/v007", "v7p0.dat", "7"},
  {"stage7/v008", "v7p0.dat", "8"},
  {"stage7/v009", "v7p0.dat", "9"},
  {"stage7/v010", "v7p0.dat", "10"},
  {"stage7/v011", "v7p0.dat", "11"},
  {"stage7/v012", "v7p0.dat", "12"},
  {"stage7/v013", "v7p0.dat", "13"},
  {"stage7/v014", "v7p0.dat", "14"},
  {"stage7/v015", "v7p0.dat", "15"},
  {"stage8/v000", "v8p0.dat", "0"},
  {"stage8/v002", "v8p0.dat", "1"},
  {"stage8/v100", "v8p0.dat", "2"},
  {(char *)0x0, (char *)0x0, (char *)0x0},
};
