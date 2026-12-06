#include "re2.h"
#include "byteorder.h"
#include "hsd_func.h"
#include "main.h"
#include "pad.h"
#include "sce.h"
#include "sub.h"

/* Pad reading, key mapping, key repeat and rumble. */

typedef struct RUMBLE {
  uchar Active;  /* 0x0 */
  uchar Power;   /* 0x1 */
  ushort Delay;  /* 0x2 */
  ushort Time;   /* 0x4 */
  short Step;    /* 0x6 */
  short Level;   /* 0x8 */
} RUMBLE;

/* Motor pulse state: the motor runs in a 4-frame cycle, on for Time frames of it. */
typedef struct RUMBLE_MOTOR {
  ushort Cnt;    /* 0x0 */
  ushort Time;   /* 0x2 */
  ushort Power;  /* 0x4 */
} RUMBLE_MOTOR;

uchar Rumble_step(RUMBLE *p);
RUMBLE *Rumble_find_free(RUMBLE *p);
ulong Rumble_count(RUMBLE *p);

#pragma cplusplus on
extern "C" {
RUMBLE Rumble_on[33];
RUMBLE Rumble_pow[33];
#ifndef DOL
long D_sce_at_10B2C;
ulong D_status_10B30;
static ulong Stp_bak;
#endif
}
#pragma cplusplus off

extern ushort Key_type[3][16];
extern RUMBLE *pRumble_on;
extern RUMBLE *pRumble_pow;
extern ulong Pad_conv[18][2];
extern RUMBLE_MOTOR Rumble_motor;
extern uchar Key_wait;

#ifndef DOL
void Pad_set(void) {
  uchar Cnt;
  long i;
  ulong Trg;
  uchar Pow[2];

  G.Padd_trg = G.Padd;
  Pad_status_read();
  Pad_queue_flush(0);
  G.Padd = 0;
  for (i = 0; i < 18; i++) {
    if (Pad_status[0].Button & Pad_conv[i][0]) {
      G.Padd |= Pad_conv[i][1];
    }
  }
  if (G.Padd & PADD_UP) {
    G.Padd &= ~PADD_DOWN;
  }
  if (G.Padd & PADD_RIGHT) {
    G.Padd &= ~PADD_LEFT;
  }
  if (G.Key_idx == 2 && Pad_status[0].Trigger[1] > 0.9f) {
    G.Padd |= PADD_R_FULL;
  }
  if (G.Rumble_stop == 0 && Sce_skip_flg == 0) {
    if (!(G.Sound_mode & SOUND_RUMBLE_OFF) && (!(Moji.Mess_flg & MESSF_ACTIVE) || (G.Status_flg & STAT_EVENT)) &&
        !(G.System_flg & SYS_DEMO)) {
      Pow[0] = Rumble_step(Rumble_on);
      Pow[1] = Rumble_step(Rumble_pow);
      if (Pow[0] || Pow[1]) {
        if (Rumble_motor.Power < Pow[1] && (Rumble_motor.Power >> 6) < (Pow[1] >> 6)) {
          Rumble_motor.Cnt = 0;
        }
        Rumble_motor.Power = Pow[1];
        if (Rumble_motor.Cnt == 0 || Pow[0] == 1) {
          Rumble_motor.Cnt = 0;
          if (Pow[0] == 1) {
            Rumble_motor.Time = 3;
          } else {
            Rumble_motor.Time = Pow[1] >> 6;
          }
          HSD_PadRumbleOn(0);
        } else if (Rumble_motor.Time) {
          HSD_PadRumbleOn(0);
          Rumble_motor.Time--;
        } else {
          HSD_PadRumbleOffN(0);
        }
        Rumble_motor.Cnt = (Rumble_motor.Cnt + 1) & 3;
      } else {
        Rumble_motor.Cnt = 0;
        HSD_PadRumbleOffN(0);
      }
    } else {
      Rumble_motor.Cnt = 0;
      Rumble_clear();
      Pad_rumble_off();
    }
  } else {
    Rumble_motor.Cnt = 0;
    Rumble_clear();
    Pad_rumble_off();
  }
  if (G.System_flg & SYS_DEMO) {
    G.Padd = ~((G.Padd_data[1][2] << 24) + (G.Padd_data[1][3] << 16) + (G.Padd_data[0][2] << 8) + G.Padd_data[0][3]);
    Trg = Pad_status[0].Down;
    if ((Trg & 0x1000) || (Trg & 0x100) || G.Pdemo_cnt >= Game.Pdemo_len) {
      if (G.System_flg & SYS_GAME) {
        if (G.Pdemo_cnt < Game.Pdemo_len) {
          Main.Pdemo_skip = 1; /* demo skipped */
        }
        G.Pdemo_cnt = Game.Pdemo_len + 1;
        G.Padd = 0;
      } else {
        G.System_flg |= SYS_RESET;
      }
    } else if (G.System_flg & SYS_GAME) {
      G.Padd = Swap16(Game.Pdemo_pad[G.Pdemo_cnt++]);
      if (G.Padd & PADD_Y) {
        G.Padd = G.Padd & ~PADD_Y;
        G.Padd |= PADD_A;
      }
    }
  }
  G.Key_old = G.Key;
  G.Key = 0;
  Cnt = 16;
  do {
    Cnt--;
    if (G.Padd & Key_type[G.Key_idx][Cnt]) {
      G.Key |= KEY_FORWARD << Cnt;
    }
  } while (Cnt != 0);
  if (G.Stop_flg & STOP_PAD) {
    G.Key &= KEY_CANCEL | KEY_CONFIRM | KEY_MENU_RIGHT | KEY_MENU_LEFT;
    Stp_bak = G.Stop_flg;
  } else if (Stp_bak & STOP_PAD) {
    G.Key_old = G.Key;
    Stp_bak = 0;
  }
  G.Padd_trg = G.Padd & (G.Padd_trg ^ G.Padd);
  G.Padd1_trg = G.Padd_trg;
  G.Key_trg = G.Key & (G.Key_old ^ G.Key);
  G.Padd1 = G.Padd;
  if (G.Padd_trg & Main.Pad_rmask) {
    Key_wait = Main.Pad_wait_time;
  } else if (Key_wait) {
    if (G.Padd & Main.Pad_rmask) {
      Key_wait--;
    }
    G.System_flg &= ~SYS_PAD_REPEAT;
    return;
  } else {
    Key_wait = Main.Pad_repeat_time;
  }
  G.System_flg |= SYS_PAD_REPEAT;
}

void Pad_rep_set(ulong Mask, ushort Data) {
  Main.Pad_rmask = Mask;
  *(ushort *)&Main.Pad_wait_time = Swap16(Data);
}

void Rumble_pulse(ulong Time, ulong Delay) {
  if (Rumble_count(Rumble_on) < 32 && Time) {
    pRumble_on = Rumble_find_free(Rumble_on);
    pRumble_on->Active = 1;
    pRumble_on->Time = Time;
    pRumble_on->Power = Time != 0;
    pRumble_on->Delay = Delay;
    pRumble_on->Step = 0;
  }
}

void Rumble_set(ulong Time, ulong Power, ulong Delay) {
  if (Rumble_count(Rumble_pow) < 32 && Time) {
    pRumble_pow = Rumble_find_free(Rumble_pow);
    pRumble_pow->Active = 1;
    pRumble_pow->Time = Time;
    pRumble_pow->Power = Power;
    pRumble_pow->Delay = Delay;
    pRumble_pow->Step = 0;
  }
}

void Rumble_ramp(ulong Time, long From, long To, ulong Delay) {
  if (Rumble_count(Rumble_pow) < 32 && Time) {
    pRumble_pow = Rumble_find_free(Rumble_pow);
    pRumble_pow->Active = 1;
    pRumble_pow->Time = Time;
    pRumble_pow->Delay = Delay;
    pRumble_pow->Level = From << 7;
    pRumble_pow->Step = ((To - From) << 7) / (long)Time;
  }
}
#endif

void Rumble_clear(void) {
  ulong i;

  for (i = 0; i < 33; i++) {
    Rumble_on[i].Active = 0;
    Rumble_pow[i].Active = 0;
  }
  pRumble_on = Rumble_on;
  pRumble_pow = Rumble_pow;
  Rumble_clear_hook(0);
}

#ifndef DOL
uchar Rumble_step(RUMBLE *p) {
  uchar Max = 0;
  ulong i;

  for (i = 0; i < 32; i++, p++) {
    if (p->Active) {
      if (p->Delay) {
        p->Delay--;
      } else {
        p->Time--;
        if (p->Time == 0) {
          p->Active = 0;
        }
        if (p->Step) {
          p->Level += p->Step;
          p->Power = p->Level >> 7;
        }
        if (p->Power > Max) {
          Max = p->Power;
        }
      }
    }
  }
  return Max;
}

RUMBLE *Rumble_find_free(RUMBLE *p) {
  ulong i;

  for (i = 0; i < 32; i++, p++) {
    if (!p->Active) {
      break;
    }
  }
  return p;
}

ulong Rumble_count(RUMBLE *p) {
  ulong i;
  ulong n = 0;

  for (i = 0; i < 32; i++, p++) {
    if (p->Active) {
      n++;
    }
  }
  return n;
}

/* Key bits by pad button, one table per key type (Key_idx). */
ushort Key_type[3][16] = {
  {0x1000, 0x2000, 0x4000, 0x8000, 0x1000, 0x4000, 0x0020, 0x0020, 0x0008, 0x0040, 0x8000, 0x2000, 0x0020, 0x0040, 0x0010, 0x0080},
  {0x1000, 0x2000, 0x4000, 0x8000, 0x1000, 0x4000, 0x0020, 0x0020, 0x0008, 0x0040, 0x8000, 0x2000, 0x0020, 0x0040, 0x0001, 0x0080},
  {0x0008, 0x2000, 0x4000, 0x8000, 0x1000, 0x4000, 0x0020, 0x0020, 0x0004, 0x0002, 0x8000, 0x2000, 0x0020, 0x0040, 0x0080, 0x0001},
};
#endif
RUMBLE *pRumble_on = Rumble_on;
RUMBLE *pRumble_pow = Rumble_pow;
#ifndef DOL
/* Controller button -> game pad bit. */
ulong Pad_conv[18][2] = {
  {PAD_BUTTON_A, PADD_A}, {PAD_BUTTON_B, PADD_B}, {PAD_TRIGGER_Z, PADD_Z}, {PAD_BUTTON_Y, PADD_Y},
  {PAD_BUTTON_START, PADD_START}, {PAD_STICK_UP, PADD_UP}, {PAD_STICK_DOWN, PADD_DOWN},
  {PAD_STICK_LEFT, PADD_LEFT}, {PAD_STICK_RIGHT, PADD_RIGHT}, {PAD_BUTTON_UP, PADD_UP},
  {PAD_BUTTON_DOWN, PADD_DOWN}, {PAD_BUTTON_LEFT, PADD_LEFT}, {PAD_BUTTON_RIGHT, PADD_RIGHT},
  {PAD_TRIGGER_L, PADD_L}, {PAD_BUTTON_X, PADD_X}, {PAD_TRIGGER_R, PADD_R}, {0, PADD_R_FULL}, {0, 0x100},
};
RUMBLE_MOTOR Rumble_motor = {0, 0, 0};
uchar Key_wait = 1;
#endif
