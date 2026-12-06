#include "re2.h"
#include "debug_print.h"
#include "heap.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"
#include "shi_han.h"
#include "sound.h"
#include "sub.h"

/* Small platform layer: empty hooks, Main/G flag accessors, a whole-file DVD read and the sound mode switch. */

#ifndef DOL
void func_34000(void) {
}

long Vloop_get(void) {
  return Main.Vloop;
}

void Pause_ok_set(long a) {
  Main.Pause_ok = (uchar)a;
}

long Pause_ok_get(void) {
  DEBUG_PRINT("pause ok %d", Main.Pause_ok);
  return Main.Pause_ok;
}

long Bg_mode_get(void) {
  return Main.Bg_mode;
}

void func_34050(void) {
}

long Tick_get(void) {
  return 0;
}
#endif

long Dvd_part_read(char *pName, void *pBuf, long Ofs, long Size) {
  DVDFileInfo Fi;
  long Head;
  long Rsize;
  long Ret;
  void *pTmp;
  register long Len;

  DEBUG_PRINT("%s buf %x offset %x size %x", pName, pBuf, Ofs, Size);
  if (!DVDOpen(pName, &Fi)) {
    return 0;
  }
  Head = Ofs % 4;
  Len = Fi.length;
  Rsize = (Size + Head + 0x1F) & ~0x1F;
  DEBUG_PRINT("head %d read size %x end %x", Head, Rsize, Size + Ofs - Head);
  if (Size + Ofs - Head >= Len) {
    Rsize = ((Len - (Ofs - Head)) / 32) * 32;
  }
  pTmp = Sys_heap_alloc(&Sys_heap, Rsize);
  if ((Ret = Dvd_read(&Fi, pTmp, Rsize, Ofs - Head, 0)) < 0) {
    DEBUG_PRINT("read error %d buf %x", Ret, pTmp);
    DVDClose(&Fi);
    Sys_heap_free(&Sys_heap, pTmp);
    return 0;
  }
  memcpy(pBuf, (uchar *)pTmp + Head, Size);
  Sys_heap_free(&Sys_heap, pTmp);
  DVDClose(&Fi);
  DEBUG_PRINT("read %x", Rsize - Head);
  return Rsize;
}

#ifndef DOL
long Bg_read_err_ck(void) {
  if (Load_err >= 10) {
    return 1;
  } else {
    return 0;
  }
}

void func_341F8(void) {
}

long Play_time_ctr(long a) {
  switch (a) {
  case 0:
    Play_time = 0;
    return 0;
  case 1:
    return Play_time;
  default:
    Play_time = a;
  }
}

void func_3424C(void) {
}

long Next_wait_ck(void) {
  return 0;
}

long Sound_mode_set(long Mode) {
  if (Mode == 1) {
    G.Sound_mode |= SOUND_STEREO;
    OSSetSoundMode(0);
    Snd_output_mode_set(0);
  } else {
    G.Sound_mode &= ~SOUND_STEREO;
    OSSetSoundMode(1);
    Snd_output_mode_set(1);
  }
  return 0;
}

void Config_chg_hook(void) {
}
#endif

void Rumble_clear_hook(void) {
}

#ifndef DOL
long func_342E4(void) {
  return 0;
}

void func_342EC(void) {
}
#endif

void CompM(MATRIX *m0, MATRIX *m1, MATRIX *m2) {
  CompMatrix(m0, m1, m2);
}
