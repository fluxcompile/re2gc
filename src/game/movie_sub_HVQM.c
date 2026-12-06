#include "re2.h"
#include "d_put.h"
#include "debug_print.h"
#include "gx_func.h"
#include "gx_types.h"
#include "heap.h"
#include "hvqm.h"
#include "movie.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"
#include "shi_han.h"
#include "sound.h"
#include "sys.h"
#include "system.h"

/* Movie player: plays HVQM4 movies (.sfd) through the HVQM4 decoder, with the picture converted to an RGBA
   texture drawn by a task and the audio fed to the AI by DMA. Also holds the thread sleep helpers. */

static inline void GXPosition2s16(s16 x, s16 y) {
  GXWGFifo.s16 = x;
  GXWGFifo.s16 = y;
}

static inline void GXTexCoord2u8(u8 s, u8 t) {
  GXWGFifo.u8 = s;
  GXWGFifo.u8 = t;
}

typedef struct OSAlarm {
  void *handler;              /* 0x00 */
  ulong tag;                  /* 0x04 */
  long long fire;             /* 0x08 */
  struct OSAlarm *prev;       /* 0x10 */
  struct OSAlarm *next;       /* 0x14 */
  long long period;           /* 0x18 */
  long long start;            /* 0x20 */
} OSAlarm;

typedef struct MOVIE_TASK {
  GXTexObj *pTex;             /* 0x00 */
  long *pFlg;                 /* 0x04 */
  long Routine;               /* 0x08 */
} MOVIE_TASK;

void *Hvqm_pic_thread(void);
void Hvqm_audio_start(struct PLAYER *p, void *arg);
void Hvqm_ai_cb(void);
void Hvqm_dvd_cb(void *hv, long a, long status);
long Hvqm_draw_task(MOVIE_TASK *pT, ulong flg);
void Hvqm_clamp_init(void);
void Hvqm_yuv_to_rgba(uchar *src, uchar *dst, long w, long h);
void *Hvqm_heap_alloc(ulong size);
void Hvqm_heap_free(void *p);
void Hvqm_dvd_sleep(long ms);

static OSAlarm Sleep_alarm[2];
static OSThread *pSleep_thread[2];
static long Hvqm_volume[2]; /* audio volume (per mille); only [0] is used */

#define ASSERT(line, cond, str) ((cond) ? (void)0 : __assert("movie_sub_HVQM.c", line, str))

long Hvqm_init(void) {
  ulong size;
  long i;

  Sys_work.Flg |= SYSF_NO_RESET;
  memset(&hmw, 0, sizeof(hmw));
  HVQM4SetAllocFunc(Hvqm_heap_alloc);
  HVQM4SetFreeFunc(Hvqm_heap_free);
  hmw.Old_ai_cb = 0;
  hmw.Fb_size = (u16)(((u16)GXNtsc480IntDf.fbWidth + 15) & ~15) * GXNtsc480IntDf.xfbHeight * 2;
  DEBUG_PRINT("fb_size = %d\n", hmw.Fb_size);
  hmw.Fb_width = GXNtsc480IntDf.fbWidth;
  hmw.Xfb_height = GXNtsc480IntDf.xfbHeight;
  hmw.Width = 0x140;
  hmw.Height = 0x140;
  size = (hmw.Width * hmw.Height * 4 + 0x3f) & ~0x3f;
  hmw.Pic_org = hmw.Pic = Sys_heap_alloc(&Sys_heap, size + 0x40);
  ASSERT(141, hmw.Pic != 0, "hmw.pic!=NULL");
  hmw.Pic = (void *)(((ulong)hmw.Pic + 0x3f) & ~0x3f);
  memset(hmw.Pic, 0, size);
  DCFlushRangeNoSync(hmw.Pic, size);
  DEBUG_PRINT("pic = %08x\n", hmw.Pic);
  memset(hmw.Stack, 0, sizeof(hmw.Stack));
  i = OSCreateThread(&hmw.Thread, Hvqm_pic_thread, 0, hmw.Stack + 0xfec, 0xfec, 8, 1);
  if (i == 0) {
    ASSERT(155, i != 0, "i != 0");
  }
  OSResumeThread(&hmw.Thread);
  DEBUG_PRINT("state = %d\n", hmw.State);
  hmw.Skip = 0;
  hmw.State = 1;
  return 1;
}

long Hvqm_close(void) {
  if (hmw.Skip == 2) {
    DEBUG_MES("movie is stopping\n");
    return 1;
  }
  if (hmw.State < 2) {
    DEBUG_MES("movie is not open\n");
    return 1;
  }
  if (hmw.Pic_org != 0) {
    Sys_heap_free(&Sys_heap, hmw.Pic_org);
    hmw.Pic_org = 0;
  }
  if (hmw.hv != 0) {
    hmw.Stop = 1;
    HVQM4PlayerClose(hmw.hv, 0);
    hmw.hv = 0;
  }
  DEBUG_PRINT("stage %d room %d\n", G.Stage_no, G.Room_no);
  if (G.Stage_no == 6 && G.Room_no == 3) {
    Snd_work.st[0].base_vol = 100;
    DEBUG_PRINT("volume = %d\n", Snd_work.st[0].base_vol);
  }
  Sys_work.Flg &= ~SYSF_NO_RESET;
  return 1;
}

long Hvqm_open(char *name) {
  long i;
  uchar tmp[8];

  Hvqm_volume[0] = 600;
  if (strcmp(name, "zmovie/r200.sfd") == 0) {
    Hvqm_volume[0] = 800;
  }
  hmw.hv = 0;
  DEBUG_PRINT("open %s\n", name);
  hmw.hv = HVQM4PlayerOpen(name, 10, 0x18, 0x2000, -1, Hvqm_dvd_cb, 0, (long *)tmp);
  if (hmw.hv == 0) {
    Hvqm_stop();
    Hvqm_close();
    return 0;
  }
  HVQM4PlayerSetLoop(hmw.hv, 0);
  Hvqm_clamp_init();
  hmw.Ai_buf_org = Sys_heap_alloc(&Sys_heap, 0xb40);
  ASSERT(275, hmw.Ai_buf_org != 0, "hmw.ai_buf_org!=NULL");
  memset(hmw.Ai_buf_org, 0, 0xb40);
  hmw.Ai_idx = 0;
  for (i = 0; i < 3; i++) {
    hmw.Ai_buf[i] = (short *)((uchar *)hmw.Ai_buf_org + i * 0x3c0);
    DEBUG_PRINT("ai_buf[%d] = %08x\n", i, hmw.Ai_buf[i]);
  }
  HVQM4PlayerSetStartCallback(hmw.hv, Hvqm_audio_start, 0);
  hmw.Mode = 0;
  hmw.Stop = 0;
  hmw.Frame = 0;
  hmw.Draw_end = 0;
  hmw.State++;
  return 1;
}

long Hvqm_stop(void) {
  long i;

  i = 0;
  if (hmw.Skip == 2) {
    return 1;
  }
  if (hmw.State < 2) {
    return 1;
  }
  Sys_work.Flg |= SYSF_NO_RESET;
  DEBUG_PRINT("state = %d\n", hmw.State);
  hmw.Draw_end = -1;
  Sys_task_send(0x10000);
  hmw.Skip = 2;
  hmw.Mode = 1;
  hmw.Dvd_err = 0;
  if (hmw.hv != 0) {
    while (1) {
      if (hmw.State == 2) {
        (void)0;
        break;
      }
      if (hmw.Frame > 0) {
        (void)0;
        break;
      }
      i++;
      Thread_sleep(20);
    }
    HVQM4PlayerStop(hmw.hv);
    while (1) {
      Dvd_err_loop();
      if (HVQM4PlayerIsRunning(hmw.hv) == 0) {
        (void)0;
        break;
      }
      i++;
      Thread_sleep(20);
    }
  }
  DEBUG_PRINT("wait %d ms\n", i * 20);
  hmw.Mode = 2;
  if (hmw.Old_ai_cb != 0) {
    AIRegisterDMACallback(hmw.Old_ai_cb);
    AIStartDMA();
    hmw.Old_ai_cb = 0;
  }
  if (hmw.Ai_buf_org != 0 && hmw.Ai_buf_org != 0) {
    Sys_heap_free(&Sys_heap, hmw.Ai_buf_org);
    hmw.Ai_buf_org = 0;
  }
  hmw.Skip = 0;
  return 1;
}

long Hvqm_start(void) {
  void **pT;

  if (hmw.Mode == 0) {
    if (HVQM4PlayerStart(hmw.hv) == 0) {
      (void)0;
    }
    if ((pT = Sys_task_add(20, Hvqm_draw_task, 12)) != 0) {
      pT[0] = hmw.Tex_obj;
      pT[1] = &hmw.Draw_end;
      pT[2] = 0;
      DEBUG_PRINT("task = %08x\n", pT);
    }
    hmw.Mode = 1;
    Sys_work.Flg &= ~SYSF_NO_RESET;
  }
  return 1;
}

#ifndef DOL
long Hvqm_frame_get(void) {
  return hmw.Frame;
}
#endif

long Hvqm_state_get(void) {
  if (hmw.hv == 0) {
    return 2;
  }
  return HVQM4PlayerIsRunning(hmw.hv);
}

void *Hvqm_pic_thread(void) {
  void *pic;
  void *p;

  for (;; VIWaitForRetrace()) {
    if (hmw.Mode == 2) {
      (void)0;
      break;
    }
    if (hmw.hv != 0 && HVQM4PlayerFrameCheck(hmw.hv) != 0 && (pic = HVQM4PlayerGetVideo(hmw.hv)) != 0) {
      p = HVQM4PlayerVideoData(pic);
      hmw.Width = HVQM4PlayerGetWidth(hmw.hv);
      hmw.Height = HVQM4PlayerGetHeight(hmw.hv);
      Hvqm_yuv_to_rgba(p, hmw.Pic, hmw.Width, hmw.Height);
      DCStoreRange(hmw.Pic, hmw.Width * hmw.Height * 4);
      HVQM4PlayerVideoSetUse(pic, 0);
      hmw.Frame++;
      DEBUG_PRINT("frame = %d\n", hmw.Frame);
      continue;
    } else {
      (void)0;
    }
  }
  return 0;
}

void Hvqm_audio_start(struct PLAYER *p, void *arg) {
  long rate;

  rate = HVQM4PlayerGetAudioFreq(hmw.hv);
  DEBUG_PRINT("rate = %d\n", rate);
  hmw.Audio_pkt = 0;
  hmw.Ai_rest = 0;
  hmw.Old_ai_cb = AIRegisterDMACallback(Hvqm_ai_cb);
  Hvqm_ai_cb();
  AIStartDMA();
  hmw.State++;
}

void Hvqm_ai_cb(void) {
  short *p;
  short *end;
  void *pkt;
  short r;
  short l;
  long vr;
  long vl;

  switch (hmw.Mode) {
  case 0:
    DEBUG_MES("movie is not drawn yet\n");
    return;
  case 1:
    break;
  case 2:
    DEBUG_MES("movie is stopped\n");
    return;
  }
  p = hmw.Ai_buf[hmw.Ai_idx];
  end = hmw.Ai_buf[hmw.Ai_idx] + 0x1e0;
  while (p < end) {
    if (hmw.Ai_rest <= 0) {
      if (hmw.Audio_pkt != 0) {
        HVQM4PlayerAudioRelease(hmw.hv, hmw.Audio_pkt);
      }
      pkt = HVQM4PlayerGetAudio(hmw.hv);
      if (pkt == 0) {
        break;
      }
      hmw.Audio_pkt = pkt;
      hmw.pAudio = HVQM4PlayerAudioData(hmw.Audio_pkt);
      hmw.Ai_rest = HVQM4PlayerAudioSize(hmw.Audio_pkt);
    }
    if (hmw.Skip == 1) {
      l = hmw.pAudio[0];
      vl = l * Hvqm_volume[0] / 1000;
      p[0] = vl;
      r = hmw.pAudio[1];
      vr = r * Hvqm_volume[0] / 1000;
      p[1] = vr;
    } else {
      l = hmw.pAudio[0];
      vl = l * Hvqm_volume[0] / 1000;
      p[0] = vl;
      r = hmw.pAudio[1];
      vr = r * Hvqm_volume[0] / 1000;
      p[1] = vr;
    }
    hmw.pAudio += 2;
    hmw.Ai_rest -= 4;
    p += 2;
  }
  if (hmw.Skip == 1) {
    Hvqm_volume[0] -= 50;
    if (Hvqm_volume[0] < 0) {
      Hvqm_volume[0] = 0;
    }
  }
  while (p < end) {
    *(long *)p = 0;
    p += 2;
  }
  DCFlushRange(hmw.Ai_buf[hmw.Ai_idx], 0x3c0);
  AIInitDMA(hmw.Ai_buf[hmw.Ai_idx], 0x3c0);
  hmw.Ai_idx++;
  hmw.Ai_idx = hmw.Ai_idx % 3;
}

void Hvqm_dvd_cb(void *hv, long a, long status) {
  long ret;

  if (status == -1 || status == 5 || status == 6 || status == 4 || status == 11) {
    DEBUG_PRINT("state = %d, dvd error = %d\n", hmw.State, status);
    DVDCheckDisk();
    Sys_work.Drive_status = DVDGetDriveStatus();
    ret = Dvd_status_ck();
    hmw.Dvd_err = 1;
    if (ret == -1) {
      DEBUG_PRINT("fatal dvd error %d\n", ret);
      return;
    }
    while (ret != 0) {
      if (hmw.State == 1) {
        Dvd_err_loop();
        ret = 0;
      } else {
        Hvqm_dvd_sleep(30);
        DVDCheckDisk();
        Sys_work.Drive_status = DVDGetDriveStatus();
        ret = Dvd_status_ck();
      }
    }
    hmw.Dvd_err = 0;
  }
}

static VTX_DESC Hvqm_vtx_desc[] = {
  {9, 1, 0, 3, 0, 0, 0},
  {13, 1, 1, 0, 7, 0, 0},
  {0xff, 2, 0, 4, 0, 0, 0},
};

long Hvqm_draw_task(MOVIE_TASK *pT, ulong flg) {
  Mtx m;

  if (flg != 0) {
    if (flg & 0x10000) {
      pT->Routine = 0xf0;
      return 1;
    }
    if (flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  if (*pT->pFlg == -1) {
    *pT->pFlg = 0;
    if (pT->Routine != 0xf0) {
      pT->Routine = 0xf0;
      return 1;
    }
  }
  if (hmw.Dvd_err == 1) {
    return 1;
  }
  switch (pT->Routine) {
  case 0:
    pT->Routine++;
    break;
  case 1:
    GXInitTexObj(pT->pTex, hmw.Pic, (u16)hmw.Width, (u16)hmw.Height, 6, 0, 0, 0);
    GXInvalidateTexAll();
    PSMTXTrans(m, 0.0f, 0.0f, -1.0f);
    GXSetCullMode(0);
    D_put_vtx_desc_set(0, Hvqm_vtx_desc);
    D_put_blend_set(0, 0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3c, 0, 0x7d);
    GXLoadTexObj(pT->pTex, 0);
    GXInitTexObjLOD(pT->pTex, 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 4);
    D_put_tev_set(0, 0xe);
    GXSetCurrentMtx(0);
    GXLoadPosMtxImm(m, 0);
    GXBegin(0x80, 0, 4);
    GXPosition2s16(0, 0x3c);
    GXTexCoord2u8(0, 0);
    GXPosition2s16(0x27f, 0x3c);
    GXTexCoord2u8(0x80, 0);
    GXPosition2s16(0x27f, 0x17b);
    GXTexCoord2u8(0x80, 0x80);
    GXPosition2s16(0, 0x17b);
    GXTexCoord2u8(0, 0x80);
    break;
  case 0xf0:
    pT->Routine = 0xf1;
    break;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 1;
}

void Hvqm_clamp_init(void) {
  long i;
  long v;
  uchar c;

  for (i = 0, v = -0x80; i < 0x200; i++, v++) {
    c = (v < 0) ? 0 : ((v > 0xff) ? 0xff : v);
    hmw.Clamp[i] = c;
  }
}

void Hvqm_yuv_to_rgba(uchar *src, uchar *dst, long w, long h) {
  uchar *pU;
  uchar *pV;
  long hw;
  long hh;
  long w4;
  long cnt_x;
  long cnt_y;
  uchar *row;
  long v;
  long u;
  long x;
  long y;
  uchar *pY;
  uchar *pY0;
  uchar *pY1;
  long rv;
  long gv;
  long bv;
  uchar *d;
  uchar *d2;
  long yy;

  hw = w >> 1;
  hh = h >> 1;
  w4 = w << 2;
  x = 0;
  y = 0;
  pY = src;
  pU = src = src + w * h;
  pV = src = src + hw * hh;
  for (cnt_y = hh; cnt_y > 0; cnt_y--) {
    pY0 = pY;
    pY += w;
    pY1 = pY;
    row = dst + (((y >> 1) * w) << 4);
    row += (y & 1) ? 0x10 : 0;
    x = 0;
    for (cnt_x = hw; cnt_x > 0; cnt_x--) {
      v = *pV++ - 0x80;
      u = *pU++ - 0x80;
      rv = v * 0x66 + 0x2020;
      gv = u * -0x19 + v * -0x34 + 0x2020;
      bv = u * 0x81 + 0x2020;
      d = row + ((x >> 1) << 6);
      d += (x & 1) ? 4 : 0;
      d2 = d + 8;
      yy = (*pY0++ - 0x10) * 0x4a;
      d[0] = hmw.Clamp[3];
      d[1] = hmw.Clamp[(yy + rv) >> 6];
      d[0x20] = hmw.Clamp[(yy + gv) >> 6];
      d[0x21] = hmw.Clamp[(yy + bv) >> 6];
      yy = (*pY0++ - 0x10) * 0x4a;
      d[2] = hmw.Clamp[3];
      d[3] = hmw.Clamp[(yy + rv) >> 6];
      d[0x22] = hmw.Clamp[(yy + gv) >> 6];
      d[0x23] = hmw.Clamp[(yy + bv) >> 6];
      yy = (*pY1++ - 0x10) * 0x4a;
      d2[0] = hmw.Clamp[3];
      d2[1] = hmw.Clamp[(yy + rv) >> 6];
      d2[0x20] = hmw.Clamp[(yy + gv) >> 6];
      d2[0x21] = hmw.Clamp[(yy + bv) >> 6];
      yy = (*pY1++ - 0x10) * 0x4a;
      d2[2] = hmw.Clamp[3];
      d2[3] = hmw.Clamp[(yy + rv) >> 6];
      d2[0x22] = hmw.Clamp[(yy + gv) >> 6];
      d2[0x23] = hmw.Clamp[(yy + bv) >> 6];
      x++;
    }
    y++;
    pY += w;
  }
}

void *Hvqm_heap_alloc(ulong size) {
  void *p;

  p = Sys_heap_alloc(&Sys_heap, size);
  DEBUG_PRINT("alloc %08x %d\n", p, size);
  return p;
}

void Hvqm_heap_free(void *p) {
  DEBUG_PRINT("free %08x\n", p);
  Sys_heap_free(&Sys_heap, p);
}

void Thread_sleep_cb(void) {
  OSResumeThread(pSleep_thread[0]);
}

void Thread_sleep(long ms) {
  DEBUG_PRINT("sleep %d\n", ms);
  memset(&Sleep_alarm[0], 0, sizeof(OSAlarm));
  pSleep_thread[0] = OSGetCurrentThread();
  OSSetAlarm(&Sleep_alarm[0], ms * ((*(ulong *)0x800000F8 >> 2) / 1000), Thread_sleep_cb);
  OSSuspendThread(pSleep_thread[0]);
}

void Hvqm_dvd_sleep_cb(void) {
  OSResumeThread(pSleep_thread[1]);
}

void Hvqm_dvd_sleep(long ms) {
  DEBUG_PRINT("sleep %d\n", ms);
  memset(&Sleep_alarm[1], 0, sizeof(OSAlarm));
  pSleep_thread[1] = OSGetCurrentThread();
  OSSetAlarm(&Sleep_alarm[1], ms * ((*(ulong *)0x800000F8 >> 2) / 1000), Hvqm_dvd_sleep_cb);
  OSSuspendThread(pSleep_thread[1]);
}
