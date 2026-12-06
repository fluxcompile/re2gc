#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_sub.h"
#include "esp.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "pad.h"
#include "sca.h"
#include "sce.h"
#include "screens.h"
#include "sound.h"
#include "sub.h"
#include "system.h"

/* Sound code: sound banks, room BGM, sound effects, footsteps and the door/stream sound state. */

void Change_volume(long a);

void Xa_control_stop(void);
void Xa_control_init(void);
void Xa_control_play(void);
void Xa_control_end(void);
void Snd_seq_fadeout(short No, short Vol, long Time);
void Snd_sys_init_sub(void);
void Snd_bgm_fade(void);
uchar Snd_se_pri_ck(uchar a, uchar b);
void Snd_se_3D(VECTOR *pPos, ulong Mode);

/* BGM file table record: the file name and its playback settings. */
extern BGM_TBL Main_bgm_tbl[62];
extern uchar Movie6_flg[12];
extern long Seq_fade_end[3];
extern uchar LRVT[128];
extern uchar PANVT[128];
extern uchar nroom[7];
extern char Snd_str_file[6];
extern uchar Snd_ast_tbl_set_init[24];
extern void (*Xa_control_tbl[5])(void);

/* One room's BGM ids (the table at G + 0x84E0). */
typedef struct ROOM_BGM {
  uchar Main;             /* 0x00 */
  uchar Sub;              /* 0x01 */
} ROOM_BGM;

#pragma cplusplus on
extern "C" {
long Se_pan[2];
long Cd_vol;
char Snd_main_name[2];
SEQ_CTR Seq_ctr[3];
char Vab_id[0x7];
char Snd_enem_name[0x3C];
char Snd_room_name[0x3C];
char Snd_door_name[0x3C];
char Snd_core_name[0x1];
char Snd_arms_name[0x3C];
char Snd_sub_name;
uchar D_snd_132B1[3];
long Snd_req_flg;
long Main_vol;
long Rev_vol;
long RevD_vol;
long Cd_vol_lr;
uchar *pEdt_adr[6];
long Core_duck_flg;
long Core_duck_time;
uchar Bgm_cur[0x1];
uchar D_snd_132E9[3];
uchar *pVh_tbl[5];
long Arms_se_no;
uchar Room_reverb[4];
long Bgm_wait_rtn;
long Bgm_wait_time;
ROOM_BGM *pRoom_bgm;
ushort Bgm_main_no;
ushort Bgm_sub_no;
ulong Bgm_main_chg;
long Seq_fade_time[3];
long Bgm_req_num;
ulong Bgm_req[30];
ulong Se_req[1];
long Se_req_num;
long Tbl_set_init_flg;
long tbl_set_init_count;
ulong Tbl_set_init_work[10];
ushort Se_vol_lr[2];
uchar Volume_Se;
uchar Volume_Bgm;
short Seq_fade_add[3];
long Sesz;
short Sedir;
short Sedir_bak;
char Xa_rtn;
char Xa_on_flg;
uchar D_snd_133F2[0xD6];
}
#pragma cplusplus off

void Snd_sys_init(void) {
  Snd_drv_init(1);
  Cd_vol = 0x78;
  Snd_sys_init_sub();
}

#ifndef DOL
void Snd_sys_init2(void) {
  ulong i;

  Xa_control_stop();
  Snd_all_stop(0);
  Snd_all_key_off();
  Snd_main_name[0] = -1;
  for (i = 0; i < 3; i++) {
    Seq_ctr[i].Status = 0;
    Seq_ctr[i].Id = -1;
  }
  i = 0;
  do {
    if (Vab_id[i] != 0) {
      Snd_bank_close(i);
      Vab_id[i] = 0;
    }
  } while (++i < 7);
  Snd_enem_name[0] = 0;
  Snd_room_name[0] = 0;
  Snd_door_name[0] = 0;
  Snd_core_name[0] = -1;
  Snd_arms_name[0] = 0;
  Snd_main_name[0] = -1;
  Snd_sub_name = -1;
  Snd_req_flg = 0;
}

void Snd_sys_Allvoff(void) {
  Snd_all_key_off();
}
#endif

void Snd_sys_init_sub(void) {
  Fade_rtn = 0;
  Fade_time[0] = 0;
  Main_vol = 0x7f007f;
  Rev_vol = 0x400040;
  RevD_vol = 0x400040;
  Cd_vol_lr = 0x7f007f;
  Vab_id[0] = Vab_id[1] = Vab_id[2] = Vab_id[3] = Vab_id[4] = Vab_id[5] =
      Vab_id[6] = 0;
  pEdt_adr[0] = Pl_data_buf + 0x3A2EC;
  pEdt_adr[1] = Pl_data_buf + 0x395EC;
  pEdt_adr[2] = pEdt_adr[3] = pEdt_adr[5] = 0;
  Core_duck_flg = 0;
  Core_duck_time = 0;
}

#ifndef DOL
void func_5EEE8(void) {
}

void Snd_sys_init_sub2(void) {
  ulong i;

  Bgm_cur[0] = Bgm_cur[1] = 0xff;
  i = 3;
  do {
    i--;
    *(ulong *)&Seq_ctr[i] = Swap32(-0x100);
    *(ulong *)&Seq_ctr[i].L = Swap_half32(0x6e006e);
  } while (i != 0);
}

void Snd_sys_stereo(uchar a) {
  if (a == 1) {
    Snd_output_mode_set(0);
  } else {
    Snd_output_mode_set(1);
  }
}

void Snd_sys_core_set_pl(uchar No) {
  Snd_sys_core_set(No, 1);
}
#endif

void Snd_sys_core_set(uchar No, uchar Mode) {
  uchar Tbl[32] = {
    0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x01, 0x00, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F,
    0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x00, 0x00, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x00,
  };
  long Ret = 0;
  char Name[] = "sound/core/core00.   ";
  void *p;
  long c;
  uchar *pBuf;

  No = Tbl[No];
  if (Mode == 2) {
    Snd_bank_close(0);
    Snd_door_name[0] = 0;
    Snd_bank_close(4);
    Snd_core_name[0] = -1;
    pBuf = (uchar *)((ulong)(Pl_data_buf + 0x3A2FC) & ~0xF);
    pEdt_adr[0] = pBuf;
    Vab_id[0] = 0;
    Vab_id[4] = 0;
  } else {
    Snd_bank_close(4);
    Snd_core_name[0] = -1;
    pBuf = (uchar *)((ulong)(Pl_data_buf + 0x388FC) & ~0xF);
    pEdt_adr[4] = pBuf;
    DEBUG_PRINT("core %x %x", 4, pEdt_adr[4]);
    Vab_id[4] = 0;
  }
  Name[15] = No / 16 + '0';
  if (No % 16 < 10) {
    c = No % 16 + '0';
  } else {
    c = No % 16 + 'W';
  }
  Name[16] = c;
  Name[18] = 'e';
  Name[19] = 'd';
  Name[20] = 'h';
  if ((p = (void *)Snd_file_load(Name, pBuf, 1)) == 0) {
    Load_error(Snd_str_file, 0x22a);
  } else if ((ulong)p != 0xFFFFFFFF) {
    if (Mode == 2) {
      pVh_tbl[0] = pBuf + (pBuf - 8)[(ulong)p];
      Ret = Snd_load(4, No, 0, 0);
      Vab_id[0] = Ret;
      if (Vab_id[0] == 0) {
        DEBUG_PRINT("core bank error %x", p);
      }
    } else {
      DEBUG_PRINT("core %x %x", pBuf + (pBuf - 8)[(ulong)p], (pBuf - 8)[(ulong)p]);
      pVh_tbl[4] = pBuf + (pBuf - 8)[(ulong)p];
      Ret = Snd_load(4, No, 0, 0);
      Vab_id[4] = Ret;
      if (Vab_id[4] == 0) {
        DEBUG_PRINT("core bank error %x", p);
      }
    }
  }
}

#ifndef DOL
void Snd_sys_arms_set(uchar No) {
  char Name[] = "sound/arms/arms00.   ";
  uchar *pBuf;
  long c;
  ulong p;

  Snd_bank_close(1);
  Snd_arms_name[0] = 0;
  Vab_id[1] = 0;
  pBuf = Pl_data_buf + 0x395EC;
  if (No == 0) {
    No = 1;
  }
  Arms_se_no = No;
  Name[15] += No / 16;
  if (No % 16 < 10) {
    c = No % 16 + '0';
  } else {
    c = No % 16 + 'W';
  }
  Name[16] = c;
  Name[18] = 'e';
  Name[19] = 'd';
  Name[20] = 'h';
  if ((p = Snd_file_load(Name, pBuf, 1)) == 0) {
    Load_error(Snd_str_file, 0x278);
  } else if (p != 0xFFFFFFFF) {
    DEBUG_PRINT("arms buf %x, offset %x %x, bank %x -> %x", pBuf, (pBuf - 8)[p], (pBuf - 8)[p], pVh_tbl[1],
                pBuf + (pBuf - 8)[p]);
    pVh_tbl[1] = pBuf + (pBuf - 8)[p];
    DEBUG_PRINT("arms bank %x", pVh_tbl[1]);
    Vab_id[1] = Snd_load(1, No, 0, 0);
  }
}

void Snd_sys_room_set(void) {
  Snd_bank_close(2);
  Snd_room_name[0] = 0;
  Snd_bank_close(3);
  Snd_enem_name[0] = 0;
  Vab_id[2] = 0;
  Vab_id[3] = 0;
  if (G.pRoom->pVh0) {
    Room_reverb[0] = G.pRoom->Reverb_lv << 2;
    pEdt_adr[2] = pEdt_adr[5] = G.pRoom->pEdt0;
    pVh_tbl[2] = G.pRoom->pVh0 + 0x820;
    Vab_id[2] = Snd_load(2, G.Stage_no, G.Room_no, 0);
  }
}

void Snd_sys_enem_set(void) {
  char Name[] = "sound/enemy/enem00.   ";
  void *p;
  uchar *pBuf;
  ulong No;
  long c;

  No = G.Em_se_set_no;
  Snd_bank_close(3);
  Snd_enem_name[0] = 0;
  Vab_id[3] = 0;
  if (No != 0xff) {
    pBuf = (uchar *)((ulong)(Pl_data_buf + 0x379FC) & ~0xF);
    pEdt_adr[3] = pBuf;
    Name[16] = (No >> 4) + '0';
    if ((No & 0xf) < 10) {
      c = (No & 0xf) + '0';
    } else {
      c = (No & 0xf) + 'W';
    }
    Name[17] = c;
    Name[19] = 'e';
    Name[20] = 'd';
    Name[21] = 'h';
    if ((p = (void *)Snd_file_load(Name, pBuf, 1)) == 0) {
      Load_error(Snd_str_file, 0x2ed);
    } else {
      DEBUG_PRINT("enemy buf %x size %x, bank %x, offset %x", pBuf, p, pBuf + (pBuf - 8)[(ulong)p],
                  (pBuf - 8)[(ulong)p]);
      pVh_tbl[3] = pBuf + (pBuf - 8)[(ulong)p];
      Vab_id[3] = Snd_load(3, No, 0, 0);
    }
  }
}

void Snd_sys_pset(void) {
  pEdt_adr[2] = pEdt_adr[5] = G.pRoom->pEdt0;
  pVh_tbl[2] = G.pRoom->pVh0 + 0x820;
}
#endif

/* Room BGM start (Set_room): picks the room's main/sub BGM from the table at G + 0x84E0 and restarts the
   tracks that changed (Snd_bgm_main main, Snd_bgm_sub sub). */
#ifndef DOL
void Snd_bgm_set(void) {
  long i;

  if (G.System_flg & SYS_DEMO) {
    return;
  }
  DEBUG_PRINT("set room %x %x", Seq_fade_end[1], Seq_fade_end[2]);
  if (Fade_rtn) {
    Task_sleep(1);
    return;
  }
  if (Bgm_wait_rtn == 0 && G.Stage_no == 3 && G.Room_no == 3 && G.Cut_no == 3 && !(G.System_flg & SYS_EX)) {
    Bgm_wait_rtn = 1;
    Bgm_wait_time = 300;
  }
  if (Bgm_wait_rtn == 0 && (G.System_flg & SYS_EX) && (G.System_flg & SYS_DOOR) && Flg_ck(G.Zapping_flg, 0x3f)) {
    Bgm_wait_rtn = 1;
    Bgm_wait_time = 100;
  }
  if (Bgm_wait_rtn == 1) {
    Bgm_wait_time--;
    if (Bgm_wait_time == 0) {
      Bgm_wait_rtn = 2;
    }
    Task_sleep(1);
    return;
  }
  pRoom_bgm = (ROOM_BGM *)&G.Bgm_tbl[nroom[G.Stage_no] * 2];
  DEBUG_PRINT("stage %d room %d, table %d + %d", G.Stage_no, G.Room_no, nroom[G.Stage_no], G.Room_no);
  pRoom_bgm += G.Room_no;
  DEBUG_PRINT("main %x sub %x", pRoom_bgm->Main, pRoom_bgm->Sub);
  if (G.Stage_no == 5 && G.Room_no == 5) {
    pRoom_bgm->Sub = 0x37;
  }
  Bgm_main_no = pRoom_bgm->Main;
  Bgm_sub_no = pRoom_bgm->Sub;
  if ((Bgm_main_no & 0x3f) != (Bgm_cur[0] & 0x3f)) {
    Bgm_main_chg = 1;
    if (Snd_bgm_main()) {
      Seq_ctr[0].Stop = 0xff;
    } else {
      Seq_ctr[0].Stop = Bgm_main_no >> 6;
      DEBUG_PRINT("main bgm stop %d", Seq_ctr[0].Stop);
    }
  } else {
    Bgm_main_chg = 0;
    if (Bgm_main_no >> 6) {
      if (Seq_ctr[0].Status != 0 && Seq_ctr[0].Status != 0xff) {
        Snd_seq_fadeout(0, 0x7f, 0x5a);
        Seq_ctr[0].Status = 0xf;
      }
    } else if (Seq_ctr[0].Status == 2) {
      if (Seq_ctr[0].Id > -1) {
        for (i = 0; i < 3; i++) {
          Snd_vol_set(5, i, Seq_ctr[0].L);
        }
      }
      Seq_ctr[0].Stop = 0;
    }
  }
  Seq_fade_time[1] = Seq_fade_time[2] = 0;
  DEBUG_PRINT("sub bgm %x -> %x", Bgm_cur[1], Bgm_sub_no);
  if ((Bgm_sub_no & 0x3f) != (Bgm_cur[1] & 0x3f) || Bgm_main_chg == 1) {
    if (Snd_bgm_sub()) {
      Seq_ctr[1].Stop = 0xff;
      Seq_ctr[2].Stop = 0xff;
    } else {
      Seq_ctr[1].Stop = (Bgm_sub_no >> 6) & 1;
      Seq_ctr[2].Stop = Bgm_sub_no >> 7;
      DEBUG_PRINT("sub bgm stop %d %d, %x", Seq_ctr[1].Stop, Seq_ctr[2].Stop, Bgm_sub_no >> 6);
    }
  } else {
    Snd_data_free(2);
    if ((Bgm_sub_no >> 6) & 1) {
      DEBUG_PRINT("sub bgm 1 stop %d", Seq_ctr[1].Stop);
      if (Seq_ctr[1].Status) {
        Snd_seq_fadeout(1, 0x7f, 0x5a);
      }
    }
    if (Bgm_sub_no >> 7) {
      DEBUG_PRINT("sub bgm 2 stop %d", Seq_ctr[2].Stop);
      if (Seq_ctr[2].Status) {
        Snd_seq_fadeout(2, 0x7f, 0x5a);
      }
    }
  }
  *(ROOM_BGM *)Bgm_cur = *pRoom_bgm;
}

/* Fades the room BGM out when the next room's main BGM differs (Snd_bgm_fade_ON), or the sub tracks when only they do. */
void Snd_bgm_ck(void) {
  if (Config_game_flg) {
    switch (pCtcb->Bgm_rtn) {
    case 1:
      break;
    default:
      if (G.System_flg & SYS_DEMO) {
        return;
      }
      pRoom_bgm = (ROOM_BGM *)&G.Bgm_tbl[nroom[G.Stage_no] * 2];
      pRoom_bgm += G.Room_no;
      if ((pRoom_bgm->Main & 0x3f) != (Bgm_cur[0] & 0x3f)) {
        Snd_bgm_fade_ON(0x1e, 0x16);
        return;
      }
      if ((pRoom_bgm->Sub & 0x3f) != (Bgm_cur[1] & 0x3f)) {
        DEBUG_PRINT("sub status %d %d", Seq_ctr[1].Status, Seq_ctr[2].Status);
        if (Seq_ctr[1].Status == 1 && (Snd_play_ck(6, 0) & 1)) {
          Snd_seq_fadeout(1, 0x7f, 0x1e);
          Seq_ctr[1].Status = 0x32;
        }
        if (Seq_ctr[2].Status == 1 && (Snd_play_ck(6, 1) & 1)) {
          Snd_seq_fadeout(2, 0x7f, 0x1e);
          Seq_ctr[2].Status = 0x32;
        }
      }
    }
    pCtcb->Bgm_rtn = 0;
  }
}

/* Starts the stopped BGM tracks and flushes the queued Snd_bgm_ctr / Snd_se_stad / Snd_bgm_tbl_set requests. */
void Snd_bgm_play_ck(void) {
  long i;

  DEBUG_PRINT("stage %d room %d cut %d", G.Stage_no, G.Room_no, G.Cut_no);
  if (Config_game_flg == 0) {
    return;
  }
  if (G.System_flg & SYS_DEMO) {
    return;
  }
  if (Seq_ctr[0].Stop != 0xff && Seq_ctr[0].Stop == 0 && Seq_ctr[0].Id > -1) {
    for (i = 0; i < 3; i++) {
      if (Snd_play_ck(5, i) == 0) {
        Snd_play(5, i, 1);
      }
    }
    Seq_ctr[0].Status = 1;
  }
  if (Seq_ctr[1].Stop != 0xff && Seq_ctr[1].Stop == 0 && Seq_ctr[1].Id > -1) {
    if (Snd_play_ck(6, 0) == 0) {
      Snd_play(6, 0, 1);
    }
    Seq_ctr[1].Status = 1;
  }
  if (Seq_ctr[2].Stop != 0xff && Seq_ctr[2].Stop == 0 && Seq_ctr[2].Id > -1) {
    if (Snd_play_ck(6, 1) == 0) {
      Snd_play(6, 1, 1);
    }
    Seq_ctr[2].Status = 1;
  }
  if (Snd_req_flg == 1) {
    Snd_req_flg = 0;
    for (i = 0; i < Bgm_req_num; i++) {
      DEBUG_PRINT("request %d %08x", i, Bgm_req[i]);
      Snd_bgm_ctr(Bgm_req[i]);
    }
  }
  for (i = 0; i < Se_req_num; i++) {
    DEBUG_PRINT("request %d %08x", i, Se_req[i]);
    Snd_se_stad(Se_req[i], 0);
  }
  if (Tbl_set_init_flg == 1) {
    Tbl_set_init_flg = 0;
    for (i = 0; i < tbl_set_init_count; i++) {
      Snd_bgm_tbl_set(Tbl_set_init_work[i]);
    }
    tbl_set_init_count = 0;
  }
}
#endif

/* Loads the room's main BGM (group 5, three tracks) and sets Seq_ctr[0] from the Main_bgm_tbl file table. */
#ifndef DOL
char Snd_bgm_main(void) {
  long Vol;
  long ret;
  long j;
  long i;

  if (G.System_flg & SYS_DEMO) {
    return 1;
  }
  if (Seq_ctr[0].Id > -1) {
    if (Seq_ctr[0].Status) {
      if (Snd_play_ck(5, 0) & 1) {
        ret = Snd_stop(5, -1);
      }
      Seq_ctr[0].Status = 0;
    }
    Seq_ctr[0].Id = -1;
  }
  if (pRoom_bgm->Main == 0xff) {
    Snd_data_free(1);
    return -1;
  }
  if (Seq_ctr[1].Id > -1) {
    if (Seq_ctr[1].Status) {
      if (Snd_play_ck(6, 0) & 1) {
        ret = Snd_stop(6, 0);
      }
      Seq_ctr[1].Status = 0;
    }
    Seq_ctr[1].Id = -1;
  }
  if (Seq_ctr[2].Id > -1) {
    if (Seq_ctr[2].Status) {
      if (Snd_play_ck(6, 1) & 1) {
        ret = Snd_stop(6, 1);
      }
      Seq_ctr[2].Status = 0;
    }
    Seq_ctr[2].Id = -1;
  }
  Snd_data_free(1);
  Vab_id[5] = Snd_load(5, G.Stage_no, G.Room_no, pRoom_bgm->Main & 0x3f);
  Snd_work.idle_timer = 0xe10;
  Seq_ctr[0].Id = Vab_id[5];
  for (i = 0; i < 3; i++) {
    Vol = Seq_ctr[0].L;
    if (Snd_main_tbl[pRoom_bgm->Main & 0x3f][i] != -1) {
      j = 0;
      while (1) {
        if (Main_bgm_tbl[j].Name[0] == 0) {
          break;
        }
        if (strcmp(Main_bgm_tbl[j].Name, Snd_main_file_tbl[Snd_main_tbl[pRoom_bgm->Main & 0x3f][i]]) == 0) {
          *(char *)&Seq_ctr[0].Vol = Vol = Main_bgm_tbl[j].Vol;
          Seq_ctr[0].L = Seq_ctr[0].R = Main_bgm_tbl[j].Lr;
          Seq_ctr[0].Tbl[0] = Main_bgm_tbl[j].Tbl[0];
          Seq_ctr[0].Tbl[1] = Main_bgm_tbl[j].Tbl[1];
          Seq_ctr[0].Tbl[2] = Main_bgm_tbl[j].Tbl[2];
          Seq_ctr[0].Tbl[3] = Main_bgm_tbl[j].Tbl[3];
          Seq_ctr[0].Tbl[4] = Main_bgm_tbl[j].Tbl[4];
          DEBUG_PRINT("main bgm %s vol %d pan %d, %d %d %d %d", Main_bgm_tbl[j].Name, Seq_ctr[0].Vol, Seq_ctr[0].L,
                      Seq_ctr[0].Tbl[0], Seq_ctr[0].Tbl[1], Seq_ctr[0].Tbl[2], Seq_ctr[0].Tbl[3]);
          break;
        }
        j++;
      }
    }
    DEBUG_PRINT("main bgm stop %d vol %d", Seq_ctr[0].Stop, Vol);
    Snd_base_vol_set(5, i, Vol);
    Snd_vol_set(5, i, Seq_ctr[0].L);
  }
  Seq_ctr[0].Status = 0;
  DEBUG_PRINT("main bgm stop %d id %d pan %d", Seq_ctr[0].Stop, Seq_ctr[0].Id, Seq_ctr[0].L);
  return 0;
}

/* Loads the room's sub BGM (group 6, tracks 1-2) and sets Seq_ctr[1..2] from the Sub_bgm_tbl file table. */
char Snd_bgm_sub(void) {
  long i;
  long Vol;
  long j;
  long Sub;

  if (G.System_flg & SYS_DEMO) {
    return 0;
  }
  if (Seq_ctr[1].Id > -1) {
    if (Seq_ctr[1].Status) {
      if (Snd_play_ck(6, 0) & 1) {
        Snd_stop(6, 0);
      }
      Seq_ctr[1].Status = 0;
    }
    Seq_ctr[1].Id = -1;
  }
  if (Seq_ctr[2].Id > -1) {
    if (Seq_ctr[2].Status) {
      if (Snd_play_ck(6, 1) & 1) {
        Snd_stop(6, 1);
      }
      Seq_ctr[2].Status = 0;
    }
    Seq_ctr[2].Id = -1;
  }
  if (Vab_id[6] != 0) {
    Snd_bank_close(6);
    Snd_sub_name = -1;
    Vab_id[6] = 0;
  }
  DEBUG_PRINT("sub bgm %x", pRoom_bgm->Sub);
  if (pRoom_bgm->Sub == 0xff) {
    return -1;
  }
  Snd_data_free(3);
  Sub = pRoom_bgm->Sub & 0x3f;
  if (Sub == 0x3e) {
    Sub = 0x2c;
  }
  Snd_work.sub_no = 0;
  Vab_id[6] = Snd_load(6, Sub, 0, 0);
  for (i = 1; i < 3; i++) {
    Seq_ctr[i].Id = (Vab_id[6] >> i) & 1;
    if (Seq_ctr[i].Id > -1) {
      Vol = Seq_ctr[i].L;
      if (Snd_sub_tbl[Sub][i - 1] != -1) {
        DEBUG_PRINT("sub bgm file %d %s", Snd_sub_tbl[Sub][i - 1], Snd_sub_file_tbl[Snd_sub_tbl[Sub][i - 1]]);
        j = 0;
        while (1) {
          if (Sub_bgm_tbl[j].Name[0] == 0) {
            break;
          }
          if (strcmp(Sub_bgm_tbl[j].Name, Snd_sub_file_tbl[Snd_sub_tbl[Sub][i - 1]]) == 0) {
            if (Sub_bgm_tbl[j].Vol == -1) {
              Seq_ctr[i].Vol = 0x7f;
              Vol = 0;
            } else {
              *(char *)&Seq_ctr[i].Vol = Vol = Sub_bgm_tbl[j].Vol;
              DEBUG_PRINT("sub bgm vol %d", Seq_ctr[i].Vol);
            }
            Seq_ctr[i].L = Seq_ctr[i].R = Sub_bgm_tbl[j].Lr;
            Seq_ctr[i].Tbl[0] = Sub_bgm_tbl[j].Tbl[0];
            Seq_ctr[i].Tbl[1] = Sub_bgm_tbl[j].Tbl[1];
            Seq_ctr[i].Tbl[2] = Sub_bgm_tbl[j].Tbl[2];
            DEBUG_PRINT("sub bgm table %d %d %d", Seq_ctr[i].Tbl[0], Seq_ctr[i].Tbl[1], Seq_ctr[i].Tbl[2]);
            break;
          }
          j++;
        }
      }
      DEBUG_PRINT("sub bgm %d vol %d pan %d %d", i, Vol, Seq_ctr[i].L, Seq_ctr[i].L);
      Snd_base_vol_set(6, i - 1, Vol);
      Snd_vol_set(6, i - 1, Seq_ctr[i].L);
    }
    Seq_ctr[i].Status = 0;
  }
  return 0;
}

/* Starts a BGM fade-out of Time frames (Mode 0x18 also ramps the volume down in Snd_bgm_fade). */
void Snd_bgm_fade_ON(uchar Time, uchar Mode) {
  if (!(G.System_flg & SYS_DEMO)) {
    Fade_mode[0] = Mode;
    Fade_rtn = 1;
    Fade_time[0] = Time;
    if (Seq_ctr[0].Status == 1) {
      Snd_seq_fadeout(0, 0x7f, Fade_time[0]);
    }
    if (Seq_ctr[1].Status == 1) {
      Snd_seq_fadeout(1, 0x7f, Fade_time[0]);
    }
    if (Seq_ctr[2].Status == 1) {
      Snd_seq_fadeout(2, 0x7f, Fade_time[0]);
    }
  }
}

/* Per-frame BGM fade: stops tracks whose Status counted down to 5, runs the Snd_bgm_fade_ON fade and its end. */
void Snd_bgm_fade(void) {
  long i;

  if (G.System_flg & SYS_DEMO) {
    return;
  }
  switch (Fade_rtn) {
  case 0:
    if (Seq_ctr[0].Status > 5) {
      Seq_ctr[0].Status--;
      if (Seq_ctr[0].Status == 5) {
        Seq_ctr[0].Status = 0;
        for (i = 0; i < 3; i++) {
          if (Snd_play_ck(5, i) & 1) {
            Snd_stop(5, i);
          }
        }
        Seq_fade_time[0] = 0;
        Seq_fade_end[0] = 0;
      }
    }
    if (Seq_ctr[1].Status > 5) {
      Seq_ctr[1].Status--;
      if (Seq_ctr[1].Status == 5) {
        Seq_ctr[1].Status = 0;
        if (Snd_play_ck(6, 0) & 1) {
          Snd_stop(6, 0);
          Seq_fade_time[1] = 0;
          Seq_fade_end[1] = 0;
        }
      }
    }
    if (Seq_ctr[2].Status > 5) {
      Seq_ctr[2].Status--;
      if (Seq_ctr[2].Status == 5) {
        Seq_ctr[2].Status = 0;
        if (Snd_play_ck(6, 1) & 1) {
          Snd_stop(6, 1);
          Seq_fade_time[2] = 0;
          Seq_fade_end[2] = 0;
        }
      }
    }
    break;
  case 1:
    Fade_time[0]--;
    if (Fade_mode[0] == 0x18) {
      ((ushort *)&Main_vol)[0] = ((ushort *)&Main_vol)[0] * 98 / 100;
      ((ushort *)&Main_vol)[1] = ((ushort *)&Main_vol)[1] * 98 / 100;
      for (i = 0; i < 3; i++) {
        Snd_vol_set(5, i, (((ushort *)&Main_vol)[0] + ((ushort *)&Main_vol)[1]) / 2);
      }
      Snd_vol_set(6, 0, (((ushort *)&Main_vol)[0] + ((ushort *)&Main_vol)[1]) / 2);
      Snd_vol_set(6, 1, (((ushort *)&Main_vol)[0] + ((ushort *)&Main_vol)[1]) / 2);
    }
    if (Fade_time[0] == 1) {
      if (Seq_ctr[0].Status) {
        Seq_ctr[0].Status = 0;
        for (i = 0; i < 3; i++) {
          if (Snd_play_ck(5, i) & 1) {
            Snd_stop(5, i);
          }
        }
      }
      for (i = 0; i < 2; i++) {
        if (Seq_ctr[i + 1].Status) {
          Seq_ctr[i + 1].Status = 0;
          if (Snd_play_ck(6, i) & 1) {
            Snd_stop(6, i);
          }
        }
      }
      if (Fade_mode[0] == 0x18) {
        Main_vol = 0x7f007f;
        for (i = 0; i < 3; i++) {
          Snd_vol_set(5, i, (((ushort *)&Main_vol)[0] + ((ushort *)&Main_vol)[1]) / 2);
        }
        Snd_vol_set(6, 0, (((ushort *)&Main_vol)[0] + ((ushort *)&Main_vol)[1]) / 2);
        Snd_vol_set(6, 1, (((ushort *)&Main_vol)[0] + ((ushort *)&Main_vol)[1]) / 2);
      }
      Fade_rtn = 2;
    }
    break;
  case 2:
    Snd_bank_close(5);
    Snd_main_name[0] = -1;
    Snd_bank_close(6);
    Snd_sub_name = -1;
    Fade_time[0] = 0;
    Fade_rtn = 0;
    break;
  }
}

/* Enters BGM request queueing mode (see Snd_bgm_ctr). */
void Snd_req_queue_start(void) {
  Snd_req_flg = 1;
  Bgm_req_num = 0;
  Se_req_num = 0;
  Bgm_wait_rtn = 0;
}
#endif

/* Script BGM control. Ctr = Ch << 28 | Mode << 24 | No << 16 | Vol << 8 | Pan (see Sce_bgm_control).
   Ch 0 drives sound group 5 (three tracks), Ch 1/2 group 6 track Ch - 1. Mode 4 sets volume 0 and stops,
   mode 5 fades out (Snd_seq_fadeout); Seq_ctr[Ch].Status records the mode. While Snd_req_flg == 1 the
   requests are only queued in Bgm_req (at most 30). */
#ifndef DOL
void Snd_bgm_ctr(ulong Ctr) {
  uchar Ch;
  uchar Vol;
  uchar Unk = 2;
  long Vol_tbl0[3] = {72, 57, 29};
  long Vol_tbl1[3] = {0, 69, 29};
  long i;
  uchar Mode;
  uchar No;
  uchar Pan;

  if (Snd_work.idle_state != 0) {
    DEBUG_MES("bgm off");
    return;
  }
  if (Snd_req_flg == 1) {
    if (Bgm_req_num >= 30) {
      DEBUG_MES("too many bgm requests");
      return;
    }
    if (Ctr != Bgm_req[Bgm_req_num - 1]) {
      Bgm_req[Bgm_req_num] = Ctr;
      Bgm_req_num++;
    }
    return;
  }
  if (G.System_flg & SYS_DEMO) {
    return;
  }
  Ch = Ctr >> 28;
  Mode = (Ctr & 0x0F000000) >> 24;
  No = (Ctr & 0xFF0000) >> 16;
  Vol = (Ctr & 0xFF00) >> 8;
  Pan = Ctr & 0xFF;
  DEBUG_PRINT("bgm request %08x: ch %d vol %d", Ctr, Ch, Vol);
  if (No > 5) {
    if (G.Stage_no == 0 && G.Room_no == 9) {
      No = 0;
    } else {
      return;
    }
  }
  if (G.Stage_no == 1 && G.Room_no == 21 && G.Cut_no == 5) {
    Pan = 0x40;
    Vol = 0x7F;
  }
  if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 13) {
    No = Ch;
  }
  if (G.Stage_no == 3 && G.Room_no == 8 && Vol == 100) {
    Vol = 60;
  }
  if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 10) {
    No = Ch;
  }
  if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 9) {
    Vol = 0;
  }
  if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 3 && Ch == 2 && Mode == 1) {
    No = 2;
  }
  if ((G.System_flg & SYS_SURVIVOR) && G.Stage_no == 2 && G.Room_no == 4 && G.Cut_no == 0) {
    DEBUG_MES("bgm request skipped");
    return;
  }
  if (G.Stage_no == 3 && G.Room_no == 7 && Ch != 0) {
    Vol += 28;
    if (Vol > 0x7F) {
      Vol = 0x7F;
    }
  }
  if (G.Stage_no == 1 && G.Room_no == 6 && G.Cut_no == 12 && Ch == 2 && No == 1) {
    No = Ch;
  }
#ifdef CLAIRE
  if (G.Stage_no == 3 && G.Room_no == 8 && Ch == 2 && No == 0) {
    No = 2;
  }
#else
  if (G.Stage_no == 3 && G.Room_no == 0 && G.Cut_no == 6 && Ch == 1 && Mode == 0 && No == 1) {
    Vol = 91;
  }
  if (G.Stage_no == 3 && G.Room_no == 0 && G.Cut_no == 7 && Ch == 1 && Mode == 0 && No == 1) {
    Vol = 91;
  }
  if (G.Stage_no == 3 && G.Room_no == 0 && G.Cut_no == 8 && Ch == 1 && Mode == 0 && No == 1) {
    Vol = 91;
  }
  if (G.Stage_no == 3 && G.Room_no == 0 && G.Cut_no == 9 && Ch == 1 && Mode == 0 && No == 1) {
    Vol = 71;
  }
#endif
  if (G.Stage_no == 5 && G.Room_no == 2 && G.Cut_no == 3 && Ch == 1 && Mode == 2 && No == 0) {
    Mode = 0;
  }
  if (Snd_cut_ck(0, 11, 13) == 1) {
    Pan = 0x40;
  }
  if (Seq_ctr[Ch].Stop == 0xFF || Seq_ctr[Ch].Id == -1) {
    return;
  }
  if (Ch != 0) {
    if (Vol != 0) {
      Vol--;
      if (No != 0) {
        DEBUG_PRINT("sub bgm %d table %d %d %d", (long)No, Seq_ctr[No].Tbl[0], Seq_ctr[No].Tbl[1], Seq_ctr[No].Tbl[2]);
        if (No - 1 < 3) {
          if (Vol == Seq_ctr[No].Tbl[0] || Vol == Seq_ctr[No].Tbl[1] || Vol == Seq_ctr[No].Tbl[2]) {
            DEBUG_PRINT("sub bgm vol %d", Seq_ctr[No].Vol);
            Vol = (long)Seq_ctr[No].Vol;
          }
        }
        Snd_base_vol_set(6, No - 1, Vol);
      } else {
        for (i = 0; i < 2; i++) {
          if (Vol == Seq_ctr[i + 1].Tbl[0] || Vol == Seq_ctr[i + 1].Tbl[1] ||
              Vol == Seq_ctr[i + 1].Tbl[2]) {
            DEBUG_PRINT("sub bgm %d vol %d", i, Seq_ctr[i + 1].Vol);
            Vol = (long)Seq_ctr[i + 1].Vol;
          }
          Snd_base_vol_set(6, i, Vol);
        }
      }
    }
    if (Pan != 0) {
      if (No != 0) {
        Snd_pan_set(6, No - 1, Pan);
      } else {
        if ((G.System_flg & SYS_SURVIVOR) && G.Stage_no == 0 && G.Room_no == 28) {
          Pan = 0x40;
        }
        for (i = 0; i < 2; i++) {
          Snd_pan_set(6, i, Pan);
        }
      }
    }
  } else {
    if (Vol != 0) {
      Vol--;
      if (No != 0) {
        if (No < 4) {
          DEBUG_PRINT("main bgm %d table %d %d %d %d %d", (long)No, Seq_ctr[0].Tbl[0], Seq_ctr[0].Tbl[1],
                      Seq_ctr[0].Tbl[2],
                      Seq_ctr[0].Tbl[3], Seq_ctr[0].Tbl[4]);
          if (Seq_ctr[0].Tbl[0] == Vol || Seq_ctr[0].Tbl[1] == Vol || Seq_ctr[0].Tbl[2] == Vol ||
              Seq_ctr[0].Tbl[3] == Vol || Seq_ctr[0].Tbl[4] == Vol) {
            DEBUG_PRINT("main bgm vol %d", Seq_ctr[0].Vol);
            Vol = (long)Seq_ctr[0].Vol;
          }
          Snd_base_vol_set(5, No - 1, Vol);
        }
      } else {
        for (i = 0; i < 3; i++) {
          if (G.Stage_no == 0 && G.Room_no == 8 && Ch == 0 && G.Cut_no == 0) {
            Vol = Vol_tbl0[i];
          }
          if (G.Stage_no == 0 && G.Room_no == 8 && Ch == 0 && G.Cut_no == 13) {
            Vol = Vol_tbl1[i];
          }
          DEBUG_PRINT("main bgm %d table %d %d %d %d %d", i, Seq_ctr[0].Tbl[0], Seq_ctr[0].Tbl[1], Seq_ctr[0].Tbl[2],
                      Seq_ctr[0].Tbl[3], Seq_ctr[0].Tbl[4]);
          if (Seq_ctr[0].Tbl[0] == Vol || Seq_ctr[0].Tbl[1] == Vol || Seq_ctr[0].Tbl[2] == Vol) {
            DEBUG_PRINT("main bgm vol %d", Seq_ctr[0].Vol);
            Vol = (long)Seq_ctr[0].Vol;
          }
          Snd_base_vol_set(5, i, Vol);
        }
      }
    }
    if (Pan != 0) {
      if (No != 0) {
        if (No < 3) {
          Snd_pan_set(5, No - 1, (Pan - 0x40) * 2);
        }
      } else {
        for (i = 0; i < 3; i++) {
          Snd_pan_set(5, i, (Pan - 0x40) * 2);
        }
      }
    }
  }
  switch (Mode) {
  case 0:
    break;
  case 1:
    if (Ch != 0) {
      if (G.Player_Id == 14 && Snd_sub_name == 0x50) {
        return;
      }
      DEBUG_PRINT("sub bgm pan %d", Seq_ctr[Ch].L);
      Snd_vol_set(6, Ch - 1, Seq_ctr[Ch].L);
      Snd_play(6, Ch - 1, 1);
    } else {
      for (i = 0; i < 3; i++) {
        DEBUG_PRINT("main bgm pan %d", Seq_ctr[0].L);
        Snd_vol_set(5, Ch, Seq_ctr[Ch].L);
        Snd_play(5, i, 1);
      }
    }
    Seq_ctr[Ch].Status = 1;
    break;
  case 2:
    if (Seq_ctr[Ch].Status == 0) {
      break;
    }
    if (Ch != 0) {
      if (Snd_play_ck(6, Ch - 1) & 1) {
        Snd_vol_set(6, Ch - 1, Seq_ctr[Ch].L);
        Snd_stop(6, Ch - 1);
      }
    } else {
      if (Snd_play_ck(5, Ch) & 1) {
        for (i = 0; i < 3; i++) {
          Snd_vol_set(5, i, Seq_ctr[Ch].L);
        }
        Snd_stop(5, -1);
      }
    }
    Seq_ctr[Ch].Status = 2;
    break;
  case 3:
    if (Ch != 0) {
      Snd_vol_set(6, Ch - 1, Seq_ctr[Ch].L);
      Snd_play(6, Ch - 1, 0);
    } else {
      for (i = 0; i < 3; i++) {
        Snd_vol_set(5, i, Seq_ctr[Ch].L);
        Snd_play(5, i, 1);
      }
    }
    Seq_ctr[Ch].Status = 1;
    break;
  case 4:
    if (Ch != 0) {
      Snd_vol_set(6, Ch - 1, 0);
      Snd_stop(6, Ch - 1);
    } else {
      for (i = 0; i < 3; i++) {
        Snd_vol_set(5, i, 0);
        Snd_stop(5, i);
      }
    }
    Seq_ctr[Ch].Status = 4;
    break;
  case 5:
    if (Sce_skip_flg != 0) {
      if (Ch == 0) {
        for (i = 0; i < 3; i++) {
          Snd_vol_set(5, i, 0);
        }
      } else {
        Snd_vol_set(6, Ch - 1, 0);
      }
    } else {
      Snd_seq_fadeout(Ch, 0x7F, 0x5A);
      Seq_ctr[Ch].Status = 50;
    }
    break;
  }
}
#endif

/* Script BGM table set: in set-up mode (Tbl_set_init_flg == 1) queue Ctr (at most 10), otherwise write its low
   half into the script BGM table nroom[(Ctr >> 24) - 1] + ((Ctr >> 16) & 0xFF) at G + 0x84E0. */
#ifndef DOL
void Snd_bgm_tbl_set(ulong Ctr) {
  ushort *p;

  if (Tbl_set_init_flg == 1) {
    (tbl_set_init_count < 10) ? (void)0 : __assert((char *)Snd_str_file, 2073, (char *)Snd_ast_tbl_set_init);
    Tbl_set_init_work[tbl_set_init_count] = Ctr;
    tbl_set_init_count++;
  } else {
    p = (ushort *)&G.Bgm_tbl[nroom[(Ctr >> 24) - 1] * 2];
    p += (Ctr & 0xFF0000) >> 16;
    DEBUG_PRINT("bgm table set %08x: %d %d", Ctr, Ctr >> 24, (Ctr & 0xFF0000) >> 16);
    *p = Ctr & 0xFFFF;
  }
}
#endif

/* Sound effect start. Id = Type << 24 | No << 16 | (unused) << 8 | Flag; Flag bits 0-6 select positional
   handling (Snd_se_3D with pPos), bit 7 (Mono) sends the effect to type 8, voice 0. While Snd_req_flg == 1
   one request is queued in Se_req. pEdt_adr[Type][No] gives bank and program; the program entry
   (pVh_tbl[Type] + bank * 0x200 + prog * 0x20) holds the volume at +2 and the Snd_play value at +5/+6.
   Se_vol_lr is the left/right volume pair, Se_pan[0] the pan; stage/room/cut special cases follow. */
void Snd_se_stad(ulong Id, void *pPos) {
  ulong Type;
  ulong No;
  ulong Unk24;
  ulong Unk20;
  ulong Unk1c;
  uchar *pTbl;
  uchar *pW;
  uchar Unk10;
  uchar *pSe;
  ulong Flag;
  uchar *pBase;
  long Cnt;
  long Prog;
  ulong Bank;
  long Vol;
  uchar Mono;

  if (Sce_skip_flg != 0) {
    DEBUG_MES("se off");
    return;
  }
  if (Snd_req_flg == 1 && !(G.System_flg & SYS_DEMO)) {
    if (Se_req_num >= 1) {
      DEBUG_MES("too many se requests");
    } else {
      Se_req[Se_req_num] = Id;
      Se_req_num++;
      return;
    }
  }
  Type = Id >> 24;
  if (Type >= 5) {
    DEBUG_MES("bad se type");
    return;
  }
  if ((G.System_flg & SYS_DOOR) && Type == 2 && G.Stage_no == 5) {
    DEBUG_MES("se request skipped");
    return;
  }
  Vol = Vab_id[Type];
  No = (Id & 0xFF0000) >> 16;
  Unk24 = (Id & 0xFF00) >> 8;
  Flag = Id & 0xFF;
  Mono = Flag & 0x80;
  Flag &= 0x7F;
  if (Type == 2 && No == 0) {
    Core_duck_flg = 1;
    Core_duck_time = 0x10;
  }
  pTbl = pEdt_adr[Type];
  if (pTbl == 0) {
    DEBUG_MES("no se table");
    return;
  }
  pTbl += No * 4;
  if (Config_game_flg != 0) {
    if (*(ulong *)pTbl == 0xFFFFFFFF || Vol == 0) {
      pW = pEdt_adr[Type];
      DEBUG_PRINT("bad se %x: %x %x %x %x %x %x %x %x, table %x", pW, pW[0], pW[1], pW[2], pW[3], pW[4], pW[5],
                  pW[6], pW[7], pEdt_adr[Type]);
      return;
    }
  } else if ((*(ulong *)pTbl == 0xFFFFFFFF || Vol == 0) && No == 8 && Type == 4) {
    pTbl[0] = 0;
    pTbl[1] = 0;
    pTbl[2] = 0x53;
    pTbl[3] = 6;
  }
  if (pTbl[0] & 0x80) {
    Vol = pTbl[0] & 0x7F;
  }
  Unk20 = pTbl[3] & 0x1F;
  Bank = pTbl[1] & 0x7F;
  Prog = pTbl[2] >> 4;
  Unk1c = pTbl[2] & 0xF;
  Cnt = pTbl[3] >> 5;
  pBase = pVh_tbl[Type];
  DEBUG_PRINT("se %08x pos %x: %d %d %x, table %x: %x %x", Id, pPos, Type, No, Unk24, pTbl, Unk20, Unk1c);
  if (pBase == 0) {
    DEBUG_MES("no se bank");
    return;
  }
  pBase = pBase + ((Bank << 9) + (Prog << 5));
  pSe = pBase;
  if (Config_game_flg == 0 && Type == 4) {
    pSe[2] = 0x6E;
  }
  if ((G.System_flg & SYS_EX) && Type == 0) {
    if (Snd_cut_ck(4, 4, 7) || Snd_cut_ck(2, 10, 5) || Snd_cut_ck(2, 4, 3)) {
      pSe[2] = 0x6E;
    }
  }
  if (Type == 2 && No == 20) {
    pSe[2] = 0x6E;
  }
  if (G.Stage_no == 3 && G.Room_no == 4 && G.Player_Id == 14 && Type == 2 && No >= 10 && No <= 14) {
    Flag = 1;
  }
  if (Flag != 0 && pPos != 0) {
    Snd_se_3D(pPos, Flag);
    if (Type == 1 && Bank == 0) {
      Se_vol_lr[0] += 10;
      Se_vol_lr[1] += 10;
    }
    if (Snd_cut_ck(0, 10, -1) && No == 10) {
      Se_vol_lr[0] += 20;
      Se_vol_lr[1] += 20;
    }
    if (Se_vol_lr[0] > 0x7F) {
      Se_vol_lr[0] = 0x7F;
    }
    if (Se_vol_lr[1] > 0x7F) {
      Se_vol_lr[1] = 0x7F;
    }
  } else {
    if (Snd_vol_get(Type, No) < 0x7F) {
      pSe[2] = Snd_vol_get(Type, No);
    }
    if (pSe[2] > 0x7F) {
      pSe[2] = 0x7F;
    }
    Se_vol_lr[0] = Se_vol_lr[1] = pSe[2];
    Se_pan[0] = 0;
    Se_pan[0] = 0x40;
  }
  if (Type == 2 && No == 36) {
    Se_vol_lr[0] = Se_vol_lr[1] = 0x5A;
  }
  if (Type == 2 && No == 35) {
    Se_vol_lr[0] = Se_vol_lr[1] = 0x5A;
  }
  if (Type == 2 && No == 13 && G.Stage_no == 3 && G.Room_no == 10) {
    Se_vol_lr[0] = Se_vol_lr[0] * 80 / 127;
    Se_vol_lr[1] = Se_vol_lr[1] * 80 / 127;
  }
  if (Type == 2 && No == 19 && G.Stage_no == 5 && G.Room_no == 12) {
    Se_vol_lr[0] = Se_vol_lr[1] = 100;
  }
  if (Type == 2 && No == 18 && G.Stage_no == 5 && G.Room_no == 12) {
    Se_vol_lr[0] = Se_vol_lr[1] = 100;
  }
  if (Type == 2 && No == 16 && G.Stage_no == 1 && G.Room_no == 0) {
    Se_vol_lr[0] = Se_vol_lr[1] = 0x5A;
  }
  if (Type == 2 && No == 16 && G.Stage_no == 5 && G.Room_no == 19) {
    Se_vol_lr[0] = Se_vol_lr[1] = 0x5A;
  }
  if (Type == 2 && No == 9 && G.Stage_no == 5 && G.Room_no == 19) {
    Se_vol_lr[0] = Se_vol_lr[1] = 0x5A;
  }
  if (Type == 2 && No == 16 && G.Stage_no == 5 && G.Room_no == 19) {
    Se_vol_lr[0] = Se_vol_lr[1] = 0x5A;
  }
  if (Type == 2 && No == 10 && G.Stage_no == 0 && G.Room_no == 19) {
    Se_vol_lr[0] = Se_vol_lr[1] = 0x55;
    Snd_vol_set(Type, No, 0x55);
  }
  if (Type == 2 && No == 11 && G.Stage_no == 4 && G.Room_no == 9) {
    Se_vol_lr[1] = Se_vol_lr[0] = 0x55;
  }
  if (Type == 4 && No == 16 && (G.System_flg & SYS_EX)) {
    Se_vol_lr[1] = Se_vol_lr[0] = 0x46;
  }
  if (Type == 2 && No == 10 && G.Stage_no == 6 && G.Room_no == 0 && (G.System_flg & SYS_EX)) {
    Se_vol_lr[1] = Se_vol_lr[0] = 0x5A;
  }
  if (Type == 2 && No == 12 && G.Stage_no == 6 && G.Room_no == 0 && (G.System_flg & SYS_EX)) {
    Se_vol_lr[1] = Se_vol_lr[0] = 0x5A;
  }
  if (G.Stage_no == 3 && G.Room_no == 4 && G.Player_Id == 14 && Type == 2 && No >= 15 && No <= 17) {
    Se_vol_lr[1] = Se_vol_lr[0] = 0x7F;
  }
  if (G.Stage_no == 3 && G.Room_no == 1 && Type == 4 && No == 5) {
    Se_vol_lr[1] += 30;
    Se_vol_lr[0] += 30;
    if (Se_vol_lr[1] > 0x7F) {
      Se_vol_lr[1] = 0x7F;
    }
    if (Se_vol_lr[0] > 0x7F) {
      Se_vol_lr[0] = 0x7F;
    }
  }
#ifndef CLAIRE
  if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 12 && Type == 2 && No == 15 &&
      (G.Status_flg & STAT_SCENARIO_B)) {
    Se_vol_lr[1] = Se_vol_lr[0] = 100;
    Se_pan[0] = 0;
  }
  if (G.Stage_no == 3 && G.Room_no == 9 && G.Cut_no == 12 && Type == 2 && No == 16 &&
      (G.Status_flg & STAT_SCENARIO_B)) {
    Se_vol_lr[1] = Se_vol_lr[0] = 100;
    Se_pan[0] = 0x7F;
  }
#endif
  if (Type == 2 && No == 34) {
    Se_vol_lr[0] = Se_vol_lr[1] = 0x6E;
  }
  if (Mono) {
    Type = 8;
    No = 0;
  }
  if (Cnt > 0) {
    DEBUG_PRINT("se vol %d %d", Se_vol_lr[0], Se_vol_lr[1]);
    Cnt = 0;
    Se_vol_lr[0] = Se_vol_lr[0] * 110 / 100;
    if (Se_vol_lr[0] > 0x7F) {
      Se_vol_lr[0] = 0x7F;
    }
    Se_vol_lr[1] = Se_vol_lr[1] * 110 / 100;
    if (Se_vol_lr[1] > 0x7F) {
      Se_vol_lr[1] = 0x7F;
    }
    DEBUG_PRINT("se vol %d %d", Se_vol_lr[0], Se_vol_lr[1]);
  }
  if (Volume_Se != 0) {
    if (Flag == 1) {
      Snd_base_vol_set(Type, No, (ushort)Se_vol_lr[1] > Se_vol_lr[0] ? Se_vol_lr[1] : Se_vol_lr[0]);
      if (Type == 2 && No == 4) {
        Snd_vol_set(Type, No, pSe[2]);
      }
    } else {
      Snd_vol_set(Type, No, (ushort)Se_vol_lr[1] > Se_vol_lr[0] ? Se_vol_lr[1] : Se_vol_lr[0]);
    }
    Snd_pan_set(Type, No, Se_pan[0]);
    Unk10 = 0;
    DEBUG_PRINT("se %d", Unk10);
    if (G.Stage_no == 0 && G.Room_no == 18 && Type == 2 && No == 7) {
    }
    if (G.Stage_no == 3 && G.Room_no == 8 && Type == 2 && No == 15) {
      Snd_play(Type, 47, 1);
      Snd_vol_set(Type, 47, 0x7F);
    }
    if (G.Stage_no == 5 && G.Room_no == 1 && Type == 2 && No == 13) {
      Snd_play(Type, 47, 1);
      Snd_vol_set(Type, 47, 0x7F);
    }
    Snd_play(Type, No, (pSe[6] << 16) | pSe[5]);
    if (G.Stage_no == 1 && G.Room_no == 0 && Type == 2 && No == 18) {
      Snd_vol_set(Type, No + 1, 0x7F);
      Snd_pan_set(Type, No + 1, 0);
      Snd_play(Type, No + 1, 0);
    }
    if (G.Stage_no == 1 && G.Room_no == 26 && Type == 2 && No == 14) {
      Snd_vol_set(Type, 10, (ushort)Se_vol_lr[1] > Se_vol_lr[0] ? Se_vol_lr[1] : Se_vol_lr[0]);
      Snd_pan_set(Type, 10, Se_vol_lr[1] - Se_vol_lr[0]);
      Snd_play(Type, 10, 0);
    }
    if (G.Stage_no == 3 && G.Room_no == 8 && Type == 2 && No == 14) {
      Snd_stop(2, 47);
    }
    if (G.Stage_no == 3 && G.Room_no == 8 && Type == 2 && No == 16) {
      Snd_stop(2, 47);
    }
    if (G.Stage_no == 5 && G.Room_no == 1 && Type == 2 && No == 14) {
      Snd_stop(2, 47);
    }
    if (G.Stage_no == 5 && G.Room_no == 12 && Type == 2 && No == 14) {
      Snd_stop(2, 13);
    }
  }
  while (Cnt != 0) {
    Cnt--;
    Prog++;
    pBase = pVh_tbl[Type];
    pBase = (Bank << 9) + 0x820 + (Prog << 5) + pBase;
    pSe = pBase;
    if (Flag == 0) {
      Snd_vol_set(Type, No, (ushort)Se_vol_lr[1] > Se_vol_lr[0] ? Se_vol_lr[1] : Se_vol_lr[0]);
    } else {
      Snd_base_vol_set(Type, No, (ushort)Se_vol_lr[1] > Se_vol_lr[0] ? Se_vol_lr[1] : Se_vol_lr[0]);
    }
    Snd_play(Type, No, (pSe[6] << 16) | pSe[5]);
  }
}

#ifndef DOL
void Snd_se_enem(uchar No, ENEMY_WORK *pEm) {
  uchar *pTbl;
  uchar *pSe;
  uchar *pBank;
  long Vol;
  ushort Max;
  long A;
  long B;
  long Mode;
  long Bank;
  long Prog;

  if (Sce_skip_flg != 0) {
    DEBUG_MES("enemy se off");
  } else {
    if (pEm->Be_flg & BE_SE_ALT) {
      No += 0x10;
    }
    if ((pTbl = pEdt_adr[3]) == 0) {
      return;
    }
    Vol = Vab_id[3];
    pTbl += No * 4;
    if (*(ulong *)pTbl == 0xffffffff || Vol == 0) {
      return;
    }
    if (pTbl[0] & 0x80) {
      Vol = pTbl[0] & 0x7f;
    }
    B = pTbl[2] & 0xf;
    A = pTbl[3] & 0x1f;
    if (Snd_se_pri_ck(A, B)) {
      return;
    }
    Bank = pTbl[1] & 0x7f;
    Prog = pTbl[2] >> 4;
    Mode = pTbl[3] >> 5;
    if ((pBank = pVh_tbl[3]) == 0) {
      pSe = 0;
    } else {
      pBank += 0x820 + (Bank << 9) + (Prog << 5);
      pSe = pBank;
    }
    Snd_se_3D((VECTOR *)&pEm->Pos_x, 1);
    if (Mode > 0) {
      Se_vol_lr[1] = Se_vol_lr[1] * 110 / 100;
      Se_vol_lr[0] = Se_vol_lr[0] * 110 / 100;
      if (Se_vol_lr[1] > 0x7f) {
        Se_vol_lr[1] = 0x7f;
      }
      if (Se_vol_lr[0] > 0x7f) {
        Se_vol_lr[0] = 0x7f;
      }
    }
    if (G.Stage_no == 2 && G.Room_no == 9 && (pEm->Id == 0x27 || pEm->Id == 0x28)) {
      DEBUG_PRINT("se vol %d %d", Se_vol_lr[0], Se_vol_lr[1]);
      Se_vol_lr[1] = Se_vol_lr[1] * 135 / 100;
      Se_vol_lr[0] = Se_vol_lr[0] * 135 / 100;
      if (Se_vol_lr[1] > 0x7f) {
        Se_vol_lr[1] = 0x7f;
      }
      if (Se_vol_lr[0] > 0x7f) {
        Se_vol_lr[0] = 0x7f;
      }
      DEBUG_PRINT("se vol %d %d", Se_vol_lr[0], Se_vol_lr[1]);
    }
    if (Volume_Se != 0) {
      if ((ushort)Se_vol_lr[1] > (ulong)Se_vol_lr[0]) {
        Max = Se_vol_lr[1];
      } else {
        Max = Se_vol_lr[0];
      }
      Snd_vol_set(3, No, Max);
      Snd_pan_set(3, No, Se_pan[0]);
      if (pSe != 0) {
        Snd_play(3, No, (pSe[6] << 16) | pSe[5]);
      } else {
        Snd_play(3, No, 0);
      }
    }
  }
}

void Snd_se_walk(ushort a, ushort b, ENEMY_WORK *pEm) {
  uchar *pTbl;
  SVECTOR Sv;
  long Bank;
  long Prog;
  PARTS_W *pParts;
  uchar *pSe;
  ushort Kind;
  uchar *pBank;
  long Pitch;
  ulong Run;
  long Vol;
  long Rev;
  long Gain;

  if (Sce_skip_flg != 0) {
    DEBUG_MES("walk se off");
  } else {
    if (pEm->Id == 0xd) {
      pTbl = pEdt_adr[4];
      if (pTbl == 0) {
        return;
      }
      pBank = pVh_tbl[4];
      Vol = Vab_id[4];
      Run = (b == 4) ? 0 : 1;
      Kind = 0xb;
    } else {
      Kind = Floor_check(pEm->Pos_x, pEm->Pos_z, pEm->nFloor);
      pTbl = pEdt_adr[2];
      if (pTbl == 0) {
        return;
      }
      Vol = Vab_id[2];
      pBank = pVh_tbl[2];
      if (pEm->Id > 0xf) {
        Run = (b == 4) ? 2 : 3;
      } else {
        Run = (b == 4) ? 0 : 1;
      }
    }
    if (pEm->Water != 0) {
      pTbl = pEdt_adr[2];
      if (pTbl == 0) {
        return;
      }
      Vol = Vab_id[2];
      pBank = pVh_tbl[2];
      Kind = 0x1a;
      pParts = pEm->pSin_parts_ptr;
      pParts++;
      Sv.vy = pEm->Water - pParts->Workm.t[1];
      if (b == 4) {
        Sv.vz = -160;
      } else {
        Sv.vz = 160;
      }
      if (pEm->Id == 0xf) {
        if (Sv.vy < 500 && pEm->Id < 0x10) {
          if (a == 0) {
            Rumble_ramp(1, 130, 100, 0);
            Rumble_ramp(9, 85, 10, 1);
          }
          if (a == 1) {
            Rumble_ramp(3, 50, 100, 0);
            Rumble_ramp(5, 85, 0, 3);
          }
        }
        Sv.vy += 100;
        if (a == 0) {
          Sv.vx = 100;
          Esp_call(0x1a000e00, (short)(G.Player_Cdir_y + 0), &pParts->Workm, &Sv);
          Sv.vx = 0;
          Esp_call(0x1a000c00, G.Player_Cdir_y + 0x400, &pParts->Workm, &Sv);
          Esp_call(0x1a000c00, G.Player_Cdir_y + 0xc00, &pParts->Workm, &Sv);
        }
        if (a == 1) {
          Sv.vx = 300;
          Esp_call(0x1a001200, (short)(G.Player_Cdir_y + 0), &pParts->Workm, &Sv);
          Sv.vx = 0;
          Esp_call(0x1a000e00, G.Player_Cdir_y + 0x400, &pParts->Workm, &Sv);
          Esp_call(0x1a000e00, G.Player_Cdir_y + 0xc00, &pParts->Workm, &Sv);
        }
      } else {
        if (Sv.vy < 1200 && pEm->Id < 0x10) {
          if (a == 0) {
            Rumble_ramp(1, 130, 100, 0);
            Rumble_ramp(9, 85, 10, 1);
          }
          if (a == 1) {
            Rumble_ramp(3, 50, 100, 0);
            Rumble_ramp(5, 85, 10, 3);
          }
        }
        if (a == 0) {
          Sv.vx = 200;
          Esp_call(0x1a000e00, (short)(G.Player_Cdir_y + 0), &pParts->Workm, &Sv);
          Sv.vx = 0;
          Esp_call(0x1a000c00, G.Player_Cdir_y + 0x400, &pParts->Workm, &Sv);
          Esp_call(0x1a000c00, G.Player_Cdir_y + 0xc00, &pParts->Workm, &Sv);
        }
        if (a == 1) {
          Sv.vx = 600;
          Esp_call(0x1a001600, (short)(G.Player_Cdir_y + 0), &pParts->Workm, &Sv);
          Sv.vx = 0;
          Esp_call(0x1a001100, G.Player_Cdir_y + 0x400, &pParts->Workm, &Sv);
          Esp_call(0x1a001100, G.Player_Cdir_y + 0xc00, &pParts->Workm, &Sv);
        }
      }
    }
    pParts = pEm->pSin_parts_ptr;
    pParts += b;
    Kind = Kind & 0x7f;
    if (pEm->pOn_om != 0) {
      a = 6;
    } else {
      a += Kind;
    }
    pTbl += a * 4;
    if (*(ulong *)pTbl == 0xffffffff || Vol == 0) {
      return;
    }
    Gain = pTbl[2] & 0xf;
    Gain -= 1;
    Bank = pTbl[1] & 0x7f;
    Prog = pTbl[2] >> 4;
    pBank += 0x820 + (Bank << 9) + (Prog << 5);
    pSe = pBank;
    DEBUG_PRINT("walk se %x bank %d prog %d", pTbl, Bank, Prog);
    if (pSe == 0) {
      Rev = Pitch = 0;
    }
    Rev = pSe[6];
#ifdef CLAIRE
    if ((G.System_flg & SYS_DEMO) && G.Pdemo_no == 0) {
#else
    if ((G.System_flg & SYS_DEMO) && G.Pdemo_no == 2) {
#endif
      Pitch = pSe[5];
    } else {
      Pitch = pSe[5] + Rnd() % 2 * 100;
    }
    if (pEm->Id == 0xd && pEm->Water == 0) {
      Snd_se_3D((VECTOR *)&pEm->Pos_x, 1);
      if (Volume_Se == 0) {
        return;
      }
      if (Run != 0) {
        a += 2;
      }
      Snd_vol_set(4, a, (ushort)Se_vol_lr[1] > (ulong)Se_vol_lr[0] ? Se_vol_lr[1] : Se_vol_lr[0]);
      Snd_pan_set(4, a, Se_pan[0]);
      Snd_play(4, a, (Rev << 16) | (ushort)Pitch);
      return;
    }
    Snd_se_3D((VECTOR *)&pEm->Pos_x, 1);
    if (Volume_Se == 0) {
      return;
    }
    if ((G.Stage_no == 2 && G.Room_no == 10) || (G.Stage_no == 3 && G.Room_no == 0)) {
      Se_vol_lr[0] = Se_vol_lr[0] * 70 / 100;
      Se_vol_lr[1] = Se_vol_lr[1] * 70 / 100;
    }
    Snd_vol_set(2, a, (ushort)Se_vol_lr[1] > (ulong)Se_vol_lr[0] ? Se_vol_lr[1] : Se_vol_lr[0]);
    Snd_pan_set(2, a, Se_pan[0]);
    Snd_play(2, a, (Rev << 16) | (ushort)Pitch);
  }
}

void Snd_se_call(void) {
  long V;
  long Vol;
  long i;
  long j;
  long Flg;

  if (Sce_skip_flg == 0) {
    if (!(G.System_flg & SYS_DEMO) && !(G.System_flg & SYS_SAVE) && Snd_work.idle_off == 0) {
      Flg = 1;
    } else {
      Flg = 0;
    }
    Snd_idle_fade_move();
    if (Pad_status[0].Button == 0 && Flg == 0 && Snd_work.idle_key == 0) {
      Snd_work.idle_timer = 3600;
    } else if (Pad_status[0].Button == 0 && Snd_work.busy == 0 && Snd_work.idle_state != 2 &&
               (!(G.Status_flg & STAT_EVENT) || ((G.Status_flg & STAT_EVENT) && (G.Status_flg & STAT_STATUS_SCREEN)))) {
      if (Snd_work.idle_state == 0) {
        if (Vloop_get() == 2) {
          Snd_work.idle_timer -= 2;
        } else {
          Snd_work.idle_timer -= 1;
        }
        if (Snd_work.idle_timer <= 0) {
          Pad_rumble_off();
          Snd_work.idle_state = 1;
          Snd_work.idle_alpha = 0;
          Snd_work.idle_bg_mode = Bg_mode_get();
          Snd_work.idle_key = 0;
          if (Pause_ok_get() == 0) {
            Pause_ok_set(1);
            Snd_work.idle_step = 1;
          } else {
            Snd_work.idle_alpha = 0xff;
            Snd_work.idle_step = 3;
            Snd_work.idle_bgm_vol = Volume_Bgm;
          }
        }
      }
    } else {
      Snd_work.idle_timer = 3600;
      Snd_work.idle_key = 0;
      if (Snd_work.idle_state == 2) {
        Snd_work.idle_state = 0;
        Pause_ok_set(0);
        Snd_idle_fade_ret();
      }
    }
    if (Core_duck_flg == 1) {
      Vol = Snd_vol_get(2, 4);
      Vol = Vol * 90 / 100;
      DEBUG_PRINT("se vol %d", Vol);
      Snd_vol_set(2, 4, Vol);
      Core_duck_time -= 1;
      if (Core_duck_time == 0) {
        Core_duck_flg = 0;
      }
    }
    for (i = 0; i < 3; i++) {
      if (Seq_fade_time[i] != 0) {
        Seq_fade_time[i] -= 1;
        switch (i) {
        case 0:
          for (j = 0; j < 3; j++) {
            V = Snd_vol_get(5, j);
            V -= Seq_fade_add[i];
            if (V < 0) {
              V = 0;
            }
            Snd_vol_set(5, j, V);
          }
          *(long *)Seq_fade_end = 1;
          break;
        case 1:
        case 2:
          V = Snd_vol_get(6, i - 1);
          V -= Seq_fade_add[i];
          if (V < 0) {
            V = 0;
          }
          DEBUG_PRINT("fade %d step %d time %d", V, Seq_fade_add[i], Seq_fade_time[i]);
          if (Snd_vol_set(6, i - 1, V) == 1) {
            ((long *)Seq_fade_end)[i] = 1;
          }
          break;
        }
      }
    }
    Snd_bgm_fade();
  }
}

uchar Snd_se_pri_ck(uchar a, uchar b) {
  return 0;
}
#endif

void Snd_se_3D(VECTOR *pPos, ulong Mode) {
  RCUT *pCut;
  long Dir0;
  long Dir1;
  long L;
  long R;
  VECTOR V;

  pCut = &G.pRoom->pRcut[G.Cut_no];
  V.vx = __abs(pCut->View_p[0] - pPos->vx);
  V.vy = __abs(pCut->View_p[1] - pPos->vy);
  V.vz = __abs(pCut->View_p[2] - pPos->vz);
  Sesz = SquareRoot0(V.vy * V.vy + SquareRoot0(V.vx * V.vx + V.vz * V.vz) * SquareRoot0(V.vx * V.vx +
      V.vz * V.vz)) / 250;
  if (Sesz > 0x7f) {
    Sesz = 0x7f;
  }
  Dir0 = Snd_se_dir_ck(pCut->View_p[0], pCut->View_p[2], pPos->vx, pPos->vz);
  Dir1 = Snd_se_dir_ck(pCut->View_p[0], pCut->View_p[2], pCut->View_r[0], pCut->View_r[2]);
  Dir0 -= Snd_se_dir_ck(0, 0, pCut->View_p[0], pCut->View_p[2]);
  Dir1 -= Snd_se_dir_ck(0, 0, pCut->View_p[0], pCut->View_p[2]);
  if (Dir0 < Dir1) {
    Sedir = 0x1000 - Dir1 + Dir0;
  } else {
    Sedir = Dir0 - Dir1;
  }
  if (Sedir == 0 || Sedir == 0x1000 || Sedir == 0x800) {
    Se_vol_lr[0] = Se_vol_lr[1] = 0x7f;
  } else {
    if (Sedir & 0x800) {
      L = 1;
      R = 0;
    } else {
      L = 0;
      R = 1;
    }
    Sedir = Sedir & 0x7ff;
    if (Sedir & 0x400) {
      Sedir = 0x800 - Sedir;
    }
    Sedir = Sedir / 8;
    Dir0 = 0x7f;
    Dir1 = LRVT[Sedir];
    Se_vol_lr[1] = (short)(L * Dir1 + R * Dir0);
    Se_vol_lr[0] = (short)(L * Dir0 + R * Dir1);
  }
  Sedir_bak = Sedir;
  if (Se_vol_lr[0] > PANVT[Sesz]) {
    Se_vol_lr[0] -= PANVT[Sesz];
  }
  if (Se_vol_lr[1] > PANVT[Sesz]) {
    Se_vol_lr[1] -= PANVT[Sesz];
  }
  V.vx = pPos->vx;
  V.vy = pPos->vy - 1500;
  V.vz = pPos->vz;
  if (Mode != 2 && Sca_ck_line((VECTOR *)pCut->View_p, &V, 0x8400, 1)) {
    Se_vol_lr[0] = Se_vol_lr[0] * 65 / 100;
    Se_vol_lr[1] = Se_vol_lr[1] * 65 / 100;
  }
  if (Se_vol_lr[0] > 0x7f) {
    Se_vol_lr[0] = 0x7f;
  }
  if (Se_vol_lr[1] > 0x7f) {
    Se_vol_lr[1] = 0x7f;
  }
  Se_pan[0] = Se_vol_lr[0] - Se_vol_lr[1];
  if (Se_pan[0] > 0) {
    Se_pan[0] = (0x7f - Se_pan[0]) / 2;
  } else if (Se_pan[0] < 0) {
    Se_pan[0] = Se_pan[0] * -1 / 2 + 0x40;
  } else {
    Se_pan[0] = 0x40;
  }
}

short Snd_se_dir_ck(long B_x, long B_z, long T_x, long T_z) {
  long Dir;

  T_x -= B_x;
  T_z -= B_z;
  if (T_x != 0) {
    Dir = catan((T_z << 12) / T_x);
    return (short)((0x1000 - ((ulong)T_x >> 31 << 11) - Dir) & 0xfff);
  }
  return (short)(((T_z > 0) << 11) + 0x400);
}

#ifndef DOL
void Snd_bgm_pause(void) {
}

void Xa_load(ulong a, ulong No) {
  long Id;

  if (a) {
    Id = 0;
  } else {
    Id = G.Stage_no + 1;
  }
#ifdef CLAIRE
  Snd_load(7, Id, No, 1);
#else
  Snd_load(7, Id, No, 0);
#endif
  if (No == 100) {
    Snd_vol_set(7, 0, 0x41);
  } else {
    Snd_vol_set(7, 0, 0x78);
  }
  Xa_rtn = 0;
  func_341F8();
}

void Xa_start(void) {
  Xa_rtn = 1;
  Xa_on_flg = 1;
  Change_volume(1);
  G.Status_flg |= STAT_XA_PLAY;
  Snd_base_vol_set(7, 0, 0x7f);
  Snd_play(7, Snd_work.se7_no, 0);
}

void Xa_play(ulong a, ulong No) {
  if (Sce_skip_flg && (Sce_skip_flg & 0xf)) {
    DEBUG_MES("xa off");
  } else {
    Xa_load(a, No);
    Xa_start();
  }
}

void Xa_stop(void) {
  Snd_stop(7, -1);
  Change_volume(0);
  Xa_rtn = 3;
}

void Xa_control_stop(void) {
  Xa_on_flg = 0;
  Xa_rtn = 0;
  G.Status_flg &= ~STAT_XA_PLAY;
}

void Xa_control_init(void) {
  Xa_rtn = 2;
}

void Xa_control_play(void) {
  long i;

  for (i = 0; i < 2; i++) {
    if (Snd_play_ck(7, i) & 1) {
      return;
    }
  }
  Xa_rtn = 3;
}

void Xa_control_end(void) {
  Xa_rtn = 0;
  G.Status_flg &= ~STAT_XA_PLAY;
  Snd_stop(7, -1);
  Change_volume(0);
  Snd_bank_close(7);
}

void Change_volume(long a) {
  Cd_vol = 0x78;
  Snd_vol_set(7, 0, Cd_vol);
}

void Xa_control(void) {
  if (Xa_on_flg == 1) {
    Xa_control_tbl[Xa_rtn]();
  }
}

void Snd_seq_fadeout(short No, short Vol, long Time) {
  DEBUG_PRINT("fade no %d vol %d time %d", No, Vol, Time);
  Seq_fade_time[No] = Time;
  Seq_fade_add[No] = Vol / Time;
  if (Seq_fade_add[No] == 0) {
    Seq_fade_add[No] = 1;
  }
  DEBUG_PRINT("fade step %d", Seq_fade_add[No]);
}
#endif

long Snd_cut_ck(long Stage, long Room, long Cut) {
  if (Cut == -1) {
    if (G.Stage_no == Stage && G.Room_no == Room) {
      return 1;
    }
  } else if (G.Stage_no == Stage && G.Room_no == Room && G.Cut_no == Cut) {
    return 1;
  }
  return 0;
}

long Snd_r700_ck(void) {
  if (G.Stage_no == 6 && G.Room_no == 0 && G.Cut_no == 10 && (G.System_flg & SYS_EX)) {
    return 1;
  }
  return 0;
}

long Snd_file_load(char *pName, void *pBuf, long Mode) {
  void *p;

  if ((p = (void *)Dvd_load_copy(pName, pBuf)) == 0) {
    DEBUG_PRINT("load error %s", pName);
  }
  DEBUG_PRINT("load %x %x %x", p, ((uchar *)p)[4], *(uchar *)pBuf);
  return (long)p;
}

BGM_TBL Main_bgm_tbl[62] = {
  {"main00", 0, 127, {255, 255, 255, 255, 255}},
  {"main00_1", 0, 127, {255, 255, 255, 255, 255}},
  {"main00_2", 0, 110, {255, 255, 255, 255, 255}},
  {"main01", 127, 95, {89, 255, 255, 255, 255}},
  {"main02", 127, 100, {80, 255, 255, 255, 255}},
  {"main03", 127, 110, {255, 255, 255, 255, 255}},
  {"main04", 0, 127, {255, 255, 255, 255, 255}},
  {"main04_1", 0, 127, {255, 255, 255, 255, 255}},
  {"main05", 127, 100, {255, 255, 255, 255, 255}},
  {"main06", 127, 120, {255, 255, 255, 255, 255}},
  {"main07", 127, 127, {255, 255, 255, 255, 255}},
  {"main08", 127, 127, {63, 255, 255, 255, 255}},
  {"main0a", 127, 115, {255, 255, 255, 255, 255}},
  {"main0c", 127, 115, {84, 255, 255, 255, 255}},
  {"main0d", 127, 100, {255, 255, 255, 255, 255}},
  {"main0e", 127, 105, {255, 255, 255, 255, 255}},
  {"main0f", 0, 100, {255, 255, 255, 255, 255}},
  {"main0f_1", 0, 100, {255, 255, 255, 255, 255}},
  {"main10", 127, 90, {255, 255, 255, 255, 255}},
  {"main11", 127, 95, {255, 255, 255, 255, 255}},
  {"main12", 127, 105, {90, 255, 255, 255, 255}},
  {"main13", 127, 105, {255, 255, 255, 255, 255}},
  {"main14", 0, 80, {255, 255, 255, 255, 255}},
  {"main14_1", 0, 80, {255, 255, 255, 255, 255}},
  {"main15", 127, 120, {255, 255, 255, 255, 255}},
  {"main16", 0, 127, {255, 255, 255, 255, 255}},
  {"main17", 127, 110, {255, 255, 255, 255, 255}},
  {"main18", 127, 110, {255, 255, 255, 255, 255}},
  {"main19", 0, 110, {255, 255, 255, 255, 255}},
  {"main1a", 127, 95, {119, 255, 255, 255, 255}},
  {"main1b", 0, 127, {255, 255, 255, 255, 255}},
  {"main1b_1", 0, 127, {255, 255, 255, 255, 255}},
  {"main1c", 127, 127, {255, 255, 255, 255, 255}},
  {"main1d", 127, 127, {255, 255, 255, 255, 255}},
  {"main1e", 127, 125, {255, 255, 255, 255, 255}},
  {"main1f", 127, 120, {99, 69, 79, 59, 49}},
  {"main20", 0, 127, {255, 255, 255, 255, 255}},
  {"main21", 127, 127, {255, 255, 255, 255, 255}},
  {"main22", 127, 110, {255, 255, 255, 255, 255}},
  {"main23", 0, 127, {255, 255, 255, 255, 255}},
  {"main24", 127, 110, {255, 255, 255, 255, 255}},
  {"main25", 127, 90, {255, 255, 255, 255, 255}},
  {"main26", 0, 0, {255, 255, 255, 255, 255}},
  {"main27", 127, 110, {89, 255, 255, 255, 255}},
  {"main28", 127, 105, {255, 255, 255, 255, 255}},
  {"main29", 127, 127, {255, 255, 255, 255, 255}},
  {"main2a", 127, 110, {255, 255, 255, 255, 255}},
  {"main2b", 127, 90, {255, 255, 255, 255, 255}},
  {"main2c", 127, 110, {255, 255, 255, 255, 255}},
  {"main2d", 127, 65, {255, 255, 255, 255, 255}},
  {"main2e", 0, 127, {255, 255, 255, 255, 255}},
  {"main2f", 127, 110, {255, 255, 255, 255, 255}},
  {"main30", 127, 120, {255, 255, 255, 255, 255}},
  {"main31", 127, 90, {255, 255, 255, 255, 255}},
  {"main33", 127, 95, {255, 255, 255, 255, 255}},
  {"main34", 127, 105, {255, 255, 255, 255, 255}},
  {"main35", 127, 95, {255, 255, 255, 255, 255}},
  {"main36", 127, 100, {255, 255, 255, 255, 255}},
  {"main37", 127, 95, {255, 255, 255, 255, 255}},
  {"main38", 127, 95, {255, 255, 255, 255, 255}},
  {"main39", 127, 100, {255, 255, 255, 255, 255}},
  {"", 0, 0, {0, 0, 0, 255, 255}},
};
BGM_TBL Sub_bgm_tbl[68] = {
  {"sbb_00", -1, 95, {89, 0, 255, 255, 255}},
  {"sbb_01", 127, 110, {255, 255, 255, 255, 255}},
  {"sbb_02", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_03", 127, 100, {89, 255, 255, 255, 255}},
  {"sbb_04", 127, 110, {89, 255, 255, 255, 255}},
  {"sbb_05", 127, 110, {255, 255, 255, 255, 255}},
  {"sbb_2f_1", 0, 70, {255, 255, 255, 255, 255}},
  {"main16", 0, 127, {255, 255, 255, 255, 255}},
  {"main04_1", 0, 120, {255, 255, 255, 255, 255}},
  {"sbb_09", 0, 120, {255, 255, 255, 255, 255}},
  {"sbb_0a", 127, 110, {255, 255, 255, 255, 255}},
  {"sbb_0b", 127, 100, {255, 255, 255, 255, 255}},
  {"sbb_0c", 127, 100, {255, 255, 255, 255, 255}},
  {"sbb_0d", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_0e", 127, 120, {255, 255, 255, 255, 255}},
  {"sbb_0f", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_10", 127, 100, {89, 255, 255, 255, 255}},
  {"sbb_11", 127, 120, {255, 255, 255, 255, 255}},
  {"sbb_12", 127, 100, {255, 255, 255, 255, 255}},
  {"sbb_13", 127, 120, {255, 255, 255, 255, 255}},
  {"sbb_14", 127, 127, {89, 255, 255, 255, 255}},
  {"sbb_15", 127, 127, {89, 255, 255, 255, 255}},
  {"sbb_16", 127, 100, {89, 255, 255, 255, 255}},
  {"sbb_17", 127, 100, {255, 255, 255, 255, 255}},
  {"sbb_18", 127, 120, {255, 255, 255, 255, 255}},
  {"sbb_1a", 127, 110, {255, 255, 255, 255, 255}},
  {"sbb_1b", 127, 110, {99, 255, 255, 255, 255}},
  {"sbb_1c", 127, 127, {99, 255, 255, 255, 255}},
  {"main0f", 127, 127, {255, 255, 255, 255, 255}},
  {"sbb_1e", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_1f", -1, 127, {255, 255, 255, 255, 255}},
  {"sbb_20", 0, 100, {255, 255, 255, 255, 255}},
  {"sbb_21", 127, 100, {255, 255, 255, 255, 255}},
  {"sbb_22", 127, 80, {99, 59, 255, 255, 255}},
  {"sbb_23", 127, 127, {99, 255, 255, 255, 255}},
  {"sbb_24", 127, 127, {255, 255, 255, 255, 255}},
  {"sbb_26", 127, 127, {255, 255, 255, 255, 255}},
  {"sbb_27", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_28", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_29", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_2a", 127, 110, {99, 255, 255, 255, 255}},
  {"main14", 0, 75, {255, 255, 255, 255, 255}},
  {"main1b", 127, 110, {255, 255, 255, 255, 255}},
  {"sbb_2d", 127, 90, {100, 255, 255, 255, 255}},
  {"sbb_2e", 127, 100, {255, 255, 255, 255, 255}},
  {"sbb_2f", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_30", 127, 127, {255, 255, 255, 255, 255}},
  {"main0a", 127, 115, {255, 255, 255, 255, 255}},
  {"sbb_32", 0, 100, {255, 255, 255, 255, 255}},
  {"sbb_33", 127, 90, {255, 255, 255, 255, 255}},
  {"sbb_34", 127, 100, {255, 255, 255, 255, 255}},
  {"sbb_35", 127, 127, {255, 255, 255, 255, 255}},
  {"sbb_36", 127, 110, {99, 255, 255, 255, 255}},
  {"sbb_37", 127, 100, {255, 255, 255, 255, 255}},
  {"sbb_36", 127, 110, {255, 255, 255, 255, 255}},
  {"sbb_39", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_3a", 127, 95, {255, 255, 255, 255, 255}},
  {"sbb_3b", 0, 127, {255, 255, 255, 255, 255}},
  {"main12", 127, 105, {255, 255, 255, 255, 255}},
  {"sbb_20", 0, 127, {255, 255, 255, 255, 255}},
  {"sbb_3e", 127, 120, {255, 255, 255, 255, 255}},
  {"sbb_3f", 127, 75, {255, 255, 255, 255, 255}},
  {"sbb_40", 127, 127, {255, 255, 255, 255, 255}},
  {"sbb_41", 127, 127, {255, 255, 255, 255, 255}},
  {"sbb_42", 127, 127, {255, 255, 255, 255, 255}},
  {"sbb_43", 127, 127, {255, 255, 255, 255, 255}},
  {"sbb_44", 127, 110, {255, 255, 255, 255, 255}},
  {"", 0, 0, {0, 0, 0, 255, 255}},
};
#ifndef DOL
uchar Movie6_flg[12] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
};
long Seq_fade_end[3] = {0, 0, 0};
#endif
uchar LRVT[128] = {
  0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7F, 0x7E, 0x7E, 0x7E, 0x7E, 0x7E, 0x7D, 0x7D, 0x7D, 0x7D, 0x7C,
  0x7C, 0x7C, 0x7B, 0x7B, 0x7B, 0x7A, 0x7A, 0x79, 0x79, 0x78, 0x77, 0x76, 0x75, 0x74, 0x73, 0x72,
  0x71, 0x70, 0x6F, 0x6E, 0x6D, 0x6C, 0x6B, 0x6A, 0x69, 0x68, 0x67, 0x66, 0x65, 0x64, 0x63, 0x62,
  0x61, 0x60, 0x5F, 0x5E, 0x5D, 0x5C, 0x5B, 0x5A, 0x59, 0x58, 0x57, 0x56, 0x55, 0x54, 0x53, 0x52,
  0x51, 0x50, 0x4F, 0x4E, 0x4D, 0x4C, 0x4B, 0x4A, 0x49, 0x48, 0x47, 0x46, 0x45, 0x44, 0x43, 0x42,
  0x41, 0x40, 0x3F, 0x3E, 0x3D, 0x3C, 0x3B, 0x3A, 0x39, 0x38, 0x37, 0x36, 0x35, 0x34, 0x33, 0x32,
  0x31, 0x30, 0x2F, 0x2E, 0x2D, 0x2C, 0x2B, 0x2A, 0x29, 0x28, 0x27, 0x26, 0x25, 0x24, 0x23, 0x22,
  0x21, 0x20, 0x1F, 0x1E, 0x1D, 0x1C, 0x1B, 0x1A, 0x19, 0x18, 0x17, 0x16, 0x15, 0x14, 0x13, 0x12,
};
uchar PANVT[128] = {
  0x00, 0x02, 0x04, 0x06, 0x08, 0x0A, 0x0C, 0x0E, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
  0x18, 0x19, 0x1A, 0x1B, 0x1C, 0x1D, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x23, 0x24, 0x24, 0x25,
  0x25, 0x26, 0x26, 0x27, 0x27, 0x28, 0x28, 0x29, 0x29, 0x29, 0x2A, 0x2A, 0x2A, 0x2B, 0x2B, 0x2B,
  0x2C, 0x2C, 0x2C, 0x2D, 0x2D, 0x2D, 0x2E, 0x2E, 0x2E, 0x2F, 0x2F, 0x2F, 0x30, 0x30, 0x30, 0x31,
  0x31, 0x31, 0x32, 0x32, 0x32, 0x33, 0x33, 0x33, 0x34, 0x34, 0x34, 0x35, 0x35, 0x35, 0x36, 0x36,
  0x36, 0x37, 0x37, 0x37, 0x38, 0x38, 0x38, 0x39, 0x39, 0x39, 0x3A, 0x3A, 0x3A, 0x3B, 0x3B, 0x3B,
  0x3C, 0x3C, 0x3C, 0x3D, 0x3D, 0x3D, 0x3E, 0x3E, 0x3E, 0x3F, 0x3F, 0x3F, 0x40, 0x40, 0x40, 0x41,
  0x41, 0x41, 0x42, 0x42, 0x42, 0x43, 0x43, 0x43, 0x44, 0x44, 0x44, 0x45, 0x45, 0x45, 0x45, 0x46,
};
#ifndef DOL
uchar nroom[7] = {
  0x00, 0x1F, 0x3D, 0x4D, 0x60, 0x6C, 0x86,
};
#endif
char Snd_str_file[6] = {
  0x53, 0x4E, 0x44, 0x2E, 0x63, 0x00,
};
#ifndef DOL
uchar Snd_ast_tbl_set_init[24] = {
  0x74, 0x62, 0x6C, 0x5F, 0x73, 0x65, 0x74, 0x5F, 0x69, 0x6E, 0x69, 0x74, 0x5F, 0x63, 0x6F, 0x75,
  0x6E, 0x74, 0x20, 0x3C, 0x20, 0x31, 0x30, 0x00,
};

void (*Xa_control_tbl[5])(void) = {Xa_control_stop, Xa_control_init, Xa_control_play, Xa_control_end, 0};
#endif
