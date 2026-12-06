#ifndef HVQM_H
#define HVQM_H

/* The HVQM4 movie player: its work and its buffer rings. */

#include "os_types.h"

struct PLAYER;
struct SEQOBJ;

typedef struct BUFA_ENTRY {
  struct BUFA_ENTRY *pNext; /* 0x00, free list */
  struct BUFA_ENTRY *pData_next; /* 0x04, data list */
  ulong Size;             /* 0x08 */
  void *pBuf;             /* 0x0C */
} BUFA_ENTRY;

typedef struct BUFA {
  BUFA_ENTRY *pFree_top;  /* 0x00 */
  BUFA_ENTRY *pFree_end;  /* 0x04 */
  BUFA_ENTRY *pData_top;  /* 0x08 */
  BUFA_ENTRY *pData_end;  /* 0x0C */
  ulong nData;            /* 0x10 */
} BUFA;

typedef struct BUFV_ENTRY {
  struct BUFV_ENTRY *pNext; /* 0x00, free ring */
  struct BUFV_ENTRY *pPrev; /* 0x04, free ring */
  struct BUFV_ENTRY *pData_next; /* 0x08, data list */
  ulong Size;             /* 0x0C */
  void *pBuf;             /* 0x10 */
  long Use;               /* 0x14 */
} BUFV_ENTRY;

typedef struct BUFV {
  BUFV_ENTRY *pFree;      /* 0x00 */
  BUFV_ENTRY *pData_top;  /* 0x04 */
  BUFV_ENTRY *pData_end;  /* 0x08 */
  ulong nData;            /* 0x0C */
} BUFV;

typedef struct HVQM_WORK {
  void *hv;               /* 0x000, decoder handle */
  long Stop;              /* 0x004 */
  long State;             /* 0x008, 1 after init, 2 while open */
  long Dvd_err;           /* 0x00C */
  uchar Tex_obj[0x20];    /* 0x010, GXTexObj of Hvqm_draw_task */
  long Width;             /* 0x030 */
  long Height;            /* 0x034 */
  long Mode;              /* 0x038, 0 run, 1 drawing, 2 stop */
  long Draw_end;          /* 0x03C, -1 ends Hvqm_draw_task */
  long Frame;             /* 0x040, pictures decoded */
  uchar Skip;             /* 0x044, 1 fade audio, 2 stopping */
  uchar Clamp[0x200];     /* 0x045, clamp table for -0x80..0x17F */
  uchar pad245[3];        /* 0x245 */
  void *Old_ai_cb;        /* 0x248 */
  long Ai_idx;            /* 0x24C */
  long Ai_rest;           /* 0x250 */
  short *Ai_buf[3];       /* 0x254 */
  void *Ai_buf_org;       /* 0x260 */
  short *pAudio;          /* 0x264 */
  void *Audio_pkt;        /* 0x268 */
  long Fb_size;           /* 0x26C */
  long Fb_width;          /* 0x270 */
  long Xfb_height;        /* 0x274 */
  uchar pad278[0xC];      /* 0x278 */
  void *Pic;              /* 0x284 */
  void *Pic_org;          /* 0x288 */
  uchar pad28C[4];        /* 0x28C */
  OSThread Thread;        /* 0x290 */
  uchar Stack[0x1000];    /* 0x5A0 */
} HVQM_WORK;

extern HVQM_WORK hmw;

ulong HVQM4AudioBuffSize(void *audio, ulong a, ulong b);
void HVQM4AudioClose(void *audio);
void HVQM4AudioDecode(void *audio, void *hdr, ulong n, void *code, void *arg, void *out);
void *HVQM4AudioOpen(void *info);
ulong HVQM4BuffSize(struct SEQOBJ *seq);
void HVQM4DecodeBpic(struct SEQOBJ *seq, void *code, void *out, void *ref1, void *ref2);
void HVQM4DecodeIpic(struct SEQOBJ *seq, void *code, void *out);
void HVQM4DecodePpic(struct SEQOBJ *seq, void *code, void *out, void *ref1);
void HVQM4InitDecoder(void);
void HVQM4InitSeqObj(struct SEQOBJ *seq, void *info);
void HVQM4SetBuffer(struct SEQOBJ *seq, void *work);

/* HVQM4PlayerEx.c */
long HVQM4PlayerFrameCheck(struct PLAYER *p);
struct PLAYER *HVQM4PlayerOpen(char *path, ulong nbufv, long prio, ulong stack_size, long field, void *cb, void *arg,
                               long *err);
void HVQM4PlayerSetLoop(struct PLAYER *p, long loop);
long HVQM4PlayerClose(struct PLAYER *p, long *err);
void HVQM4PlayerSetStartCallback(struct PLAYER *p, void (*cb)(struct PLAYER *, void *), void *arg);
long HVQM4PlayerStart(struct PLAYER *p);
long HVQM4PlayerIsRunning(struct PLAYER *p);
ulong HVQM4PlayerGetWidth(struct PLAYER *p);
ulong HVQM4PlayerGetHeight(struct PLAYER *p);
ulong HVQM4PlayerGetAudioFreq(struct PLAYER *p);
void *HVQM4PlayerVideoData(BUFV_ENTRY *ent);
void HVQM4PlayerVideoSetUse(BUFV_ENTRY *ent, long use);
BUFV_ENTRY *HVQM4PlayerGetVideo(struct PLAYER *p);
void *HVQM4PlayerAudioData(BUFA_ENTRY *ent);
ulong HVQM4PlayerAudioSize(BUFA_ENTRY *ent);
void HVQM4PlayerAudioRelease(struct PLAYER *p, BUFA_ENTRY *ent);
BUFA_ENTRY *HVQM4PlayerGetAudio(struct PLAYER *p);
long HVQM4PlayerStop(struct PLAYER *p);

/* hvqm_alloc.c */
void *HVQM4Alloc(ulong size);
void HVQM4Free(void *p);
void HVQM4SetFreeFunc(void (*func)(void *p));
void HVQM4SetAllocFunc(void *(*func)(ulong size));

/* hvqm_bufa.c */
BUFA *HVQM4BufaAlloc(ulong size, ulong n);
long HVQM4BufaFree(BUFA *pBuf);
void HVQM4BufaPutFree(BUFA *pBuf, BUFA_ENTRY *pEnt);
BUFA_ENTRY *HVQM4BufaGetFree(BUFA *pBuf);
void HVQM4BufaPutData(BUFA *pBuf, BUFA_ENTRY *pEnt);
BUFA_ENTRY *HVQM4BufaGetData(BUFA *pBuf);
BUFA_ENTRY *HVQM4BufaPeekData(BUFA *pBuf);
ulong HVQM4BufaDataNum(BUFA *pBuf);

/* hvqm_bufv.c */
BUFV *HVQM4BufvAlloc(ulong size, ulong n);
long HVQM4BufvFree(BUFV *pBuf);
void HVQM4BufvPutFree(BUFV *pBuf, BUFV_ENTRY *pEnt);
BUFV_ENTRY *HVQM4BufvGetFree(BUFV *pBuf);
void HVQM4BufvPutData(BUFV *pBuf, BUFV_ENTRY *pEnt);
BUFV_ENTRY *HVQM4BufvGetData(BUFV *pBuf);
BUFV_ENTRY *HVQM4BufvPeekData(BUFV *pBuf);
ulong HVQM4BufvDataNum(BUFV *pBuf);

#endif
