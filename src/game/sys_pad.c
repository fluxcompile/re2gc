#include "re2.h"
#include "gx_func.h"
#include "hsd_func.h"
#include "msl_func.h"
#include "os_func.h"
#include "pad.h"
#include "sys.h"
#include "system.h"

/* System code: per-frame DVD/reset state, pad settings and reading, a debug text menu. */

/* Pad settings set by the sub-thread mode (0x20 bytes). */
typedef struct PAD_MODE {
  long Repeat_start;      /* 0x00 */
  long Repeat_interval;   /* 0x04 */
  uchar Adc_type;         /* 0x08 */
  uchar Adc_th;           /* 0x09 */
  float Adc_angle;        /* 0x0C */
  uchar Clamp_stick[4];   /* 0x10 */
  uchar Scale_stick;      /* 0x14 */
  uchar unk15[4];         /* 0x15 */
  uchar Clamp_lr[3];      /* 0x19 */
  uchar Scale_lr;         /* 0x1C */
  uchar Cross_dir;        /* 0x1D */
} PAD_MODE;

/* HSD_PadStatus */
typedef struct PAD_MASTER {
  ulong Button;           /* 0x00 */
  ulong Last;             /* 0x04 */
  ulong Down;             /* 0x08 */
  ulong Trg;              /* 0x0C */
  ulong Up;               /* 0x10 */
  long Repeat_cnt;        /* 0x14 */
  signed char Stick_raw[4]; /* 0x18 */
  uchar Analog_raw[4];    /* 0x1C */
  float Stick[4];         /* 0x20 */
  float Trigger[2];       /* 0x30 */
  float Analog_ab[2];     /* 0x38 */
  uchar Cross_dir;        /* 0x40 */
  uchar unk41;            /* 0x41 */
  signed char Err;        /* 0x42 */
  uchar pad43;            /* 0x43 */
} PAD_MASTER;

extern PAD_MASTER HSD_PadMasterStatus[4];
extern PAD_MASTER HSD_PadCopyStatus[4];

void *Pad_mode_set(PAD_MODE *p);
void Menu_move(MENU *pM);
void Menu_disp(MENU *pM);
void Menu_cursor_move(MENU *pM);
void Menu_cursor_print(MENU *pM);
void Menu_space_print(MENU *pM);

PAD_MODE Pad_mode1 = {30, 2, 0, 40, 0.0f, {0x00, 0x01, 0x57, 0x0F}, 0x48, {0x01, 0x0F, 0x00, 0x0F}, {0x01, 0xAA,
  0x28}, 0x82, 0x03};
PAD_MODE Pad_mode2 = {15, 2, 0, 40, 0.6981317f, {0x00, 0x01, 0x57, 0x0F}, 0x48, {0x01, 0x0F, 0x00, 0x0F}, {0x01, 0xAA,
  0x28}, 0x82, 0x00};

#pragma cplusplus on
extern "C" {
#ifdef DOL
uchar D_sys_pad_60[0x104];
uchar Pad_rumble_list[0x180];
#else
uchar D_sys_pad_60[0x284];
#endif
PAD_MODE Pad_mode3;
PAD_MODE *pPad_mode_def;
PAD_MODE *pPad_mode;
}
#pragma cplusplus off

#ifdef DOL
void Pad_status_clr(void);

void Pad_lib_init(void) {
  HSD_PadInit(5, D_sys_pad_60, 12, Pad_rumble_list);
  HSD_Rumble_80378524(3);
  HSD_PadSetQueueType(0);
  Pad_mode3 = Pad_mode1;
  Pad_mode_select(1);
  Pad_status_clr();
  OSGetResetCode();
}
#endif

void Vi_retrace_cb(void) {
  Sys_work.Frame++;
  HSD_PadRenewRawStatus();
  Sys_work.Drive_status = DVDGetDriveStatus();
  if (Sys_work.Flg & SYSF_RESET_DOWN) {
    if (OSGetResetButtonState() == 0) {
      Sys_work.Flg |= SYSF_RESET;
    }
  } else if (OSGetResetButtonState() == 1) {
    Sys_work.Flg |= SYSF_RESET_DOWN;
  }
}

long Pad_mode_select(ulong Mode) {
  if (Mode == 1) {
    Mode = (ulong)&Pad_mode1;
  }
  if (Mode == 2) {
    Mode = (ulong)&Pad_mode2;
  }
  if (Mode == 3) {
    Mode = (ulong)&Pad_mode3;
  }
  pPad_mode_def = (PAD_MODE *)Mode;
  return (long)Pad_mode_set((PAD_MODE *)Mode);
}

static inline void Pad_repeat_set(long Start, long Interval) {
  HSD_PadLibData.Repeat_start = Start;
  HSD_PadLibData.Repeat_interval = Interval;
}

static inline void Pad_clamp_set(uchar Type, signed char Clamp_type, float Scale) {
  HSD_PadLibData.Adc_type = Type;
  HSD_PadLibData.Adc_th = Clamp_type;
  HSD_PadLibData.Adc_angle = Scale;
}

static inline void Pad_clamp_stick_set(uchar a, uchar b, uchar c, uchar d) {
  HSD_PadLibData.Clamp_stick[0] = a;
  HSD_PadLibData.Clamp_stick[1] = b;
  HSD_PadLibData.Clamp_stick[2] = c;
  HSD_PadLibData.Clamp_stick[3] = d;
}

static inline void Pad_analog_shift_set(uchar a) {
  HSD_PadLibData.Scale_stick = a;
}

static inline void Pad_analog_set(uchar a, uchar b, uchar c) {
  HSD_PadLibData.Clamp_lr[0] = a;
  HSD_PadLibData.Clamp_lr[1] = b;
  HSD_PadLibData.Clamp_lr[2] = c;
}

static inline void Pad_27_set(uchar a) {
  HSD_PadLibData.Scale_lr = a;
}

static inline void Pad_29_set(uchar a) {
  HSD_PadLibData.Cross_dir = a;
}

void *Pad_mode_set(PAD_MODE *p) {
  PAD_MODE *Old;

  Old = pPad_mode;
  if (p == 0) {
    p = pPad_mode_def;
  }
  if ((ulong)p == 1) {
    p = &Pad_mode1;
  }
  if ((ulong)p == 2) {
    p = &Pad_mode2;
  }
  if ((ulong)p == 3) {
    p = &Pad_mode3;
  }
  pPad_mode = p;
  Pad_repeat_set(p->Repeat_start, p->Repeat_interval);
  Pad_clamp_set(p->Adc_type, p->Adc_th, p->Adc_angle);
  Pad_clamp_stick_set(p->Clamp_stick[0], p->Clamp_stick[1], p->Clamp_stick[2], p->Clamp_stick[3]);
  Pad_analog_shift_set(p->Scale_stick);
  Pad_analog_set(p->Clamp_lr[0], p->Clamp_lr[1], p->Clamp_lr[2]);
  Pad_27_set(p->Scale_lr);
  Pad_29_set(p->Cross_dir);
  return Old;
}

void Pad_queue_flush(long n) {
  HSD_PadFlushQueue(1);
}

static inline signed char Pad_err(uchar No) {
  return HSD_PadMasterStatus[No].Err;
}

static inline ulong Pad_trg(uchar No) {
  return HSD_PadCopyStatus[No].Trg;
}

static inline ulong Pad_button(uchar No) {
  return HSD_PadCopyStatus[No].Button;
}

static inline ulong Pad_down(uchar No) {
  return HSD_PadCopyStatus[No].Down;
}

static inline ulong Pad_up(uchar No) {
  return HSD_PadCopyStatus[No].Up;
}

static inline float Pad_trigger_l(uchar No) {
  return HSD_PadCopyStatus[No].Trigger[0];
}

static inline float Pad_trigger_r(uchar No) {
  return HSD_PadCopyStatus[No].Trigger[1];
}

static inline float Pad_stick(uchar No, long n) {
  return HSD_PadCopyStatus[No].Stick[n];
}

static inline void Pad_edge(PAD_STATUS *p) {
  PAD_LIB *pLib = &HSD_PadLibData;

  p->Down = p->Button & (p->Last ^ p->Button);
  p->Up = p->Last & (p->Last ^ p->Button);
}

static inline float Pad_add(float a, float b) {
  if (a == 0.0f) {
    a = b;
  } else if (a > 0.0f) {
    if (b > 0.0f) {
      if (b > a) {
        a = b;
      }
    } else {
      a += b;
    }
  } else {
    if (b < 0.0f) {
      if (b < a) {
        a = b;
      }
    } else {
      a += b;
    }
  }
  return a;
}

#ifdef DOL
void Pad_status_clr(void) {
  PAD_STATUS *p;
  long i;

  Pad_status_all.Last = Pad_status_all.Trg = Pad_status_all.Down = Pad_status_all.Button = Pad_status_all.Up = 0;
  Pad_status_all.Trigger[0] = Pad_status_all.Trigger[1] = 0.0f;
  Pad_status_all.Stick[0] = Pad_status_all.Stick[1] = 0.0f;
  Pad_status_all.Stick[2] = Pad_status_all.Stick[3] = 0.0f;
  for (i = 0; i < 4; i++) {
    p = &Pad_status[i];
    p->unk0 = p->Last = p->Trg = p->Down = p->Button = p->Up = p->unk30 = p->unk34 = p->Reset_cnt = 0;
    p->Trigger[0] = p->Trigger[1] = 0.0f;
    p->Stick[0] = p->Stick[1] = 0.0f;
    p->Stick[2] = p->Stick[3] = 0.0f;
    p->Reset_frame = 0;
  }
}
#endif

void Pad_status_read(void) {
  PAD_STATUS *p;
  long i;

  Sys_work.Pad_frame++;
  Dbg_print_clr();
  HSD_PadRenewMasterStatus();
  HSD_PadRenewCopyStatus();
  Pad_status_all.Trg = Pad_status_all.Down = Pad_status_all.Button = Pad_status_all.Up = 0;
  Pad_status_all.Stick[0] = Pad_status_all.Stick[1] = Pad_status_all.Stick[2] = Pad_status_all.Stick[3] =
      Pad_status_all.Trigger[0] = Pad_status_all.Trigger[1] = 0.0f;
  for (i = 0; i < 4; i++) {
    p = &Pad_status[i];
    p->Err = Pad_err(i);
    if (p->Err == 0) {
      p->Trg = Pad_trg(i);
      p->Last = p->Button;
      p->Button = Pad_button(i);
      p->Down = Pad_down(i);
      p->Up = Pad_up(i);
      p->Trigger[0] = Pad_trigger_l(i);
      p->Trigger[1] = Pad_trigger_r(i);
      p->Stick[0] = Pad_stick(i, 0);
      p->Stick[1] = Pad_stick(i, 1);
      p->Stick[2] = Pad_stick(i, 2);
      p->Stick[3] = Pad_stick(i, 3);
      if (p->Trigger[0] > 0.0f) {
        p->Button |= PAD_TRIGGER_L;
      }
      if (p->Trigger[1] > 0.0f) {
        p->Button |= PAD_TRIGGER_R;
      }
      Pad_edge(p);
      Pad_status_all.Trg |= p->Trg;
      Pad_status_all.Down |= p->Down;
      Pad_status_all.Button |= p->Button;
      Pad_status_all.Up |= p->Up;
      Pad_status_all.Stick[0] = Pad_add(Pad_status_all.Stick[0], p->Stick[0]);
      Pad_status_all.Stick[1] = Pad_add(Pad_status_all.Stick[1], p->Stick[1]);
      Pad_status_all.Stick[2] = Pad_add(Pad_status_all.Stick[2], p->Stick[2]);
      Pad_status_all.Stick[3] = Pad_add(Pad_status_all.Stick[3], p->Stick[3]);
      if (Pad_status_all.Trigger[0] < p->Trigger[0]) {
        Pad_status_all.Trigger[0] = p->Trigger[0];
      }
      if (Pad_status_all.Trigger[1] < p->Trigger[1]) {
        Pad_status_all.Trigger[1] = p->Trigger[1];
      }
      if (p == &Pad_status[0]) {
        if (!(Sys_work.Flg & SYSF_BUSY) &&
            (p->Button & (PAD_BUTTON_START | PAD_BUTTON_X | PAD_BUTTON_B)) ==
                (PAD_BUTTON_START | PAD_BUTTON_X | PAD_BUTTON_B)) {
          if (Sys_work.Frame != p->Reset_frame) {
            p->Reset_frame = Sys_work.Frame;
            Pad_status[i].Reset_cnt++;
            if (p->Reset_cnt > 30) {
              p->Reset_cnt = -1800;
              Sys_work.Flg |= SYSF_RESET;
            }
          }
        } else {
          p->Reset_cnt = 0;
        }
      }
    } else {
      p->unk0 = p->Last = p->Trg = p->Down = p->Button = p->Up = p->unk30 = p->unk34 = p->Reset_cnt = 0;
      p->Trigger[0] = p->Trigger[1] = p->Stick[0] = p->Stick[1] = p->Stick[2] = p->Stick[3] = 0.0f;
    }
  }
}

#ifndef DOL
void Pad_status_print(PAD_STATUS *p) {
  Dbg_printf("%08x %08x %08x %08x %d\n", p->Button, p->Down, p->Up, p->Trg, p->Err);
  Dbg_printf("(%+1.2f %+1.2f) ", p->Stick[0], p->Stick[1]);
  Dbg_printf("(%+1.2f %+1.2f) ", p->Stick[2], p->Stick[3]);
  Dbg_printf("%+1.2f %+1.2f\n", p->Trigger[0], p->Trigger[1]);
}

#endif

void Pad_rumble_off(void) {
  HSD_PadRumbleOffN(0);
  HSD_PadRumbleOffN(1);
  HSD_PadRumbleOffN(2);
  HSD_PadRumbleOffN(3);
  HSD_PadRumbleRemoveAll();
}

#ifndef DOL
void Menu_init(MENU *pM, long (*Func)(void *pArg, ushort Msg), long nItem) {
  pM->unk0 = 0;
  pM->Routine = 0;
  pM->Stop = 0;
  pM->Hide = 0;
  pM->Dir = 0;
  pM->Func = Func;
  pM->nItem = nItem;
  pM->Cur = 1;
  pM->pArg = pM;
  pM->unk14 = 0;
  pM->unk16 = 0;
  pM->pPad = 0;
}

void Menu_move(MENU *pM) {
  switch (pM->Routine) {
  case 0:
    pM->Routine++;
  case 1:
    if (pM->Stop == 0) {
      Menu_cursor_move(pM);
      pM->Func(pM->pArg, pM->Cur);
    }
    Menu_disp(pM);
    break;
  case 0xf0:
    break;
  case 0xf8:
    break;
  }
}

void Menu_disp(MENU *pM) {
  long i;

  i = 0;
  pM->Func(pM->pArg, (ushort)(i + 0x100));
  for (i++; i <= pM->nItem; i++) {
    if (i == pM->Cur) {
      Menu_cursor_print(pM);
    } else {
      Menu_space_print(pM);
    }
    pM->Func(pM->pArg, (ushort)(i + 0x100));
  }
  pM->Func(pM->pArg, 0x1ff);
}

void Menu_cursor_move(MENU *pM) {
  PAD_STATUS *pPad;

  pPad = &Pad_status_all;
  if (pM->pPad) {
    pPad = pM->pPad;
  }
  if ((pPad->Button & 0xfff0fff0) == 0) {
    switch (pM->Dir) {
    case 0:
      if (pPad->Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
        if (pM->Cur >= pM->nItem) {
          pM->Cur = 1;
        } else {
          pM->Cur++;
        }
      }
      if (pPad->Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
        if (pM->Cur == 1) {
          pM->Cur = pM->nItem;
        } else {
          pM->Cur--;
        }
      }
      break;
    case 1:
      if (pPad->Trg & PAD_STICK_DOWN) {
        if (pM->Cur >= pM->nItem) {
          pM->Cur = 1;
        } else {
          pM->Cur++;
        }
      }
      if (pPad->Trg & PAD_STICK_UP) {
        if (pM->Cur == 1) {
          pM->Cur = pM->nItem;
        } else {
          pM->Cur--;
        }
      }
      break;
    case 2:
      if (pPad->Trg & (PAD_STICK_RIGHT | PAD_BUTTON_RIGHT)) {
        if (pM->Cur >= pM->nItem) {
          pM->Cur = 1;
        } else {
          pM->Cur++;
        }
      }
      if (pPad->Trg & (PAD_STICK_LEFT | PAD_BUTTON_LEFT)) {
        if (pM->Cur == 1) {
          pM->Cur = pM->nItem;
        } else {
          pM->Cur--;
        }
      }
      break;
    }
  }
}

void Menu_cursor_print(MENU *pM) {
  switch (pM->Hide) {
  case 0:
    Dbg_printf("> ");
    break;
  }
}

void Menu_space_print(MENU *pM) {
  switch (pM->Hide) {
  case 0:
    Dbg_printf("  ");
    break;
  }
}

long Menu_val_change(short *pVal, short Min, short Max, long Flg) {
  long Old;
  ulong Key;

  Old = *pVal;
  if (*pVal < Min) {
    *pVal = Min;
  }
  if (*pVal > Max) {
    *pVal = Max;
  }
  if (Pad_status_all.Button & 0xfff0fff0) {
    return 0;
  }
  if (Flg & 0xf0) {
    Key = Pad_status_all.Button;
  } else {
    Key = Pad_status_all.Trg;
  }
  if (Key & 0x80002) {
    (*pVal)++;
    if (*pVal > Max) {
      *pVal = Min;
    }
  }
  if (Key & 0x40001) {
    (*pVal)--;
    if (*pVal < Min) {
      *pVal = Max;
    }
  }
  if (Old == *pVal) {
    return 0;
  }
  return 1;
}

#endif

void Sys_conf_init(SYS_CONF_WORK *p) {
  p->Debug = 0;
  p->Sys_mode = 2;
  p->Sub_mode = 0;
  p->Flg = 0;
  p->unk8 = 0;
  p->unkA = 10;
}

#ifdef DOL
void Sys_work_init(void) {
  memset(&Sys_work, 0, 0x89C);
  memset(&Disp_work, 0, 0x40);
  PSMTXIdentity(Sys_work.Mtx_ident);
  Sys_work.unk860 = 0;
  Sys_work.Country = 1;
  if (Sys_work.Country == 0) {
    Sys_work.Language = 0;
  } else {
    Sys_work.Language = 1;
  }
  Sys_work.Dvd_err = 0;
  Sys_work.Flg = 0;
  Disp_work.unk0 = 4;
  Disp_work.unk4 = 1;
  Disp_work.unk8 = 0;
  Disp_work.unk34 = 0;
  Disp_work.unk38 = 0;
}

void Sys_hsd_init(void) {
  void *pFifo;
  long *p;
  void *pMode;

  pMode = (char *)&GXNtsc480IntDf;
  Disp_work.Width = 640;
  Disp_work.Height = 480;
  Disp_work.Ofs_x = 0;
  Disp_work.Ofs_y = 0;
  HSD_SetInitParameter(0, 0x40000);
  HSD_SetInitParameter(1, 2);
  HSD_SetInitParameter(5, 0);
  HSD_SetInitParameter(4, &GXNtsc480IntDf);
  p = HSD_AllocateXFB(2, pMode);
  Disp_work.Xfb = *p;
  pFifo = HSD_AllocateFifo(0x40000);
  GXInit(pFifo, 0x40000);
  HSD_GXSetFifoObj();
  HSD_InitComponent();
  HSD_ZListSetSortMode(0, 0);
}
#endif
