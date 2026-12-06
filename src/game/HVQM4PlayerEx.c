#include "debug_print.h"
#include "hvqm.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"

/* HVQM4 movie player: DVD stream reader, decode thread, audio/video buffer pools. */

/* ---- HVQM4 library ---- */

typedef struct SEQOBJ {
  ulong Ws;                       /* 0x00 */
  ushort Width;                   /* 0x04 */
  ushort Height;                  /* 0x06 */
  uchar H_samp;                   /* 0x08 */
  uchar V_samp;                   /* 0x09 */
  ushort padA;                    /* 0x0A */
} SEQOBJ;

extern char HVQM4Version[];

/* ---- stream reader, 0x80 bytes ---- */

#define RING_SIZE 0x210000
#define READ_SIZE 0x18000

typedef struct READER {
  DVDFileInfo Fi;                 /* 0x00 */
  void *pRaw;                     /* 0x3C */
  uchar *pTop;                    /* 0x40 */
  uchar *pRead;                   /* 0x44 */
  uchar *pEnd;                    /* 0x48 */
  long Status;                    /* 0x4C */
  ulong Length;                   /* 0x50 */
  ulong Pos;                      /* 0x54, consumed */
  ulong Req_end;                  /* 0x58 */
  uchar *pReq;                    /* 0x5C */
  ulong Req_pos;                  /* 0x60, fetched */
  long State;                     /* 0x64 */
  long Stop;                      /* 0x68 */
  void (*Callback)(void *, void *, long); /* 0x6C */
  void *pArg0;                    /* 0x70 */
  void *pArg1;                    /* 0x74 */
  uchar pad78[8];                 /* 0x78 */
} READER;

/* ---- player, 0x440 bytes ---- */

typedef struct SLOT {
  long Valid;                     /* 0x00 */
  long Ready;                     /* 0x04 */
  ulong Time;                     /* 0x08 */
  void *pBuf;                     /* 0x0C */
  BUFV_ENTRY *pEnt;               /* 0x10 */
} SLOT;

typedef struct GOP_HDR {
  ulong Prev;                     /* 0x00 */
  ulong Next;                     /* 0x04 */
  ulong Nvideo;                   /* 0x08 */
  ulong Naudio;                   /* 0x0C */
  ulong unk10;                    /* 0x10 */
} GOP_HDR;

typedef struct REC_HDR {
  ushort Type;                    /* 0x00 */
  ushort Format;                  /* 0x02 */
  ulong Size;                     /* 0x04 */
} REC_HDR;

typedef struct PLAYER PLAYER;

struct PLAYER {
  READER *pReader;                /* 0x000 */
  uchar Magic[0xC];               /* 0x004, file header (0x44 bytes) */
  ulong unk10;                    /* 0x010 */
  ulong unk14;                    /* 0x014 */
  ulong unk18;                    /* 0x018 */
  ulong Ngop;                     /* 0x01C */
  ulong unk20;                    /* 0x020 */
  ulong unk24;                    /* 0x024 */
  ulong Interval;                 /* 0x028 */
  ulong Rec_max;                  /* 0x02C */
  ulong unk30;                    /* 0x030 */
  ulong Audio_size;               /* 0x034 */
  uchar Vinfo[6];                 /* 0x038 */
  uchar Vflags;                   /* 0x03E */
  uchar unk3F;                    /* 0x03F */
  uchar Ainfo;                    /* 0x040 */
  uchar unk41[2];                 /* 0x041 */
  uchar Extra_tracks;             /* 0x043 */
  ulong Audio_freq;               /* 0x044 */
  SEQOBJ Seq;                     /* 0x048 */
  ulong Width;                    /* 0x054 */
  ulong Height;                   /* 0x058 */
  ulong Nbufv;                    /* 0x05C */
  void *pWork;                    /* 0x060 */
  BUFV *pBufv;                    /* 0x064 */
  BUFA *pBufa;                    /* 0x068 */
  void *pAudio;                   /* 0x06C */
  void *p70;                      /* 0x070 */
  ulong pad74;                    /* 0x074 */
  OSThread Thread;                /* 0x078 */
  void *pStack;                   /* 0x388 */
  ulong Rec_size;                 /* 0x38C */
  void *pRec;                     /* 0x390 */
  long Playing;                   /* 0x394 */
  long Running;                   /* 0x398 */
  long Starting;                  /* 0x39C */
  long Loop;                      /* 0x3A0 */
  ulong Mode;                     /* 0x3A4 */
  long unk3A8;                    /* 0x3A8 */
  long Skip;                      /* 0x3AC */
  long Wait;                      /* 0x3B0 */
  long Latest;                    /* 0x3B4 */
  long Stop;                      /* 0x3B8 */
  ulong Field_mode;               /* 0x3BC */
  ulong Field;                    /* 0x3C0 */
  ulong pad3C4;                   /* 0x3C4 */
  unsigned long long Time;        /* 0x3C8 */
  unsigned long long Next;        /* 0x3D0 */
  ulong Sync;                     /* 0x3D8 */
  ulong Frame_time;               /* 0x3DC */
  void (*Start_cb)(PLAYER *, void *); /* 0x3E0 */
  void *pStart_arg;               /* 0x3E4 */
  ulong Frame_size;               /* 0x3E8 */
  SLOT *pSlot[3];                 /* 0x3EC */
  SLOT Slot[3];                   /* 0x3F8 */
  ulong Nv;                       /* 0x434 */
  ulong Na;                       /* 0x438 */
  ulong Drop;                     /* 0x43C */
};

long HVQM4PlayerAbort;
long HVQM4PlayerCount;
long HVQM4ReaderAbort[2];

ulong HVQM4FieldTime = 0x412B;
ulong HVQM4LastSync = -1;

long HVQM4ReaderRead(void *dst, long size, READER *r);
long HVQM4ReaderIsBusy(READER *r);
long HVQM4ReaderSeek(READER *r, ulong pos);
ulong HVQM4ReaderTell(READER *r);
long HVQM4ReaderGetStatus(READER *r);
long HVQM4ReaderClose(READER *r);
READER *HVQM4ReaderOpen(char *path, void *cb, void *arg0, void *arg1);
void HVQM4ReaderUpdateStatus(READER *r);
ulong HVQM4PlayerGetExtraTrackNum(PLAYER *p);

static inline long Rec_alloc(PLAYER *p, ulong size) {
  if (size <= p->Rec_size) {
    return 1;
  }
  size = (size + 0x7fff) & ~0x7fff;
  if (p->pRec != NULL) {
    HVQM4Free(p->pRec);
    p->pRec = NULL;
    p->Rec_size = 0;
  }
  p->pRec = HVQM4Alloc(size);
  if (p->pRec == NULL) {
    return 0;
  }
  p->Rec_size = size;
  return 1;
}

static inline void Count_dec(void) {
  long level;

  level = OSDisableInterrupts();
  if (HVQM4PlayerCount > 0) {
    HVQM4PlayerCount--;
  }
  OSRestoreInterrupts(level);
}

long HVQM4PlayerFrameCheck(PLAYER *p) {
  long nv;
  long na;
  long diff;
  long ret;

  if (p->Playing == 0) {
    return 0;
  }
  if (p->Starting != 0) {
    return 0;
  }
  if (p->Field_mode == 1) {
    if (p->Field == VIGetNextField()) {
      p->Time += p->Frame_time;
    }
  } else {
    p->Time += HVQM4FieldTime;
  }
  if (p->Time >= p->Next) {
    if (p->Field_mode == 0 && p->Mode == 0 && p->pBufa != NULL) {
      nv = HVQM4BufvDataNum(p->pBufv);
      na = HVQM4BufaDataNum(p->pBufa);
      diff = nv - na;
      if (na <= 1 || nv <= 1) {
        p->Sync = 0;
      } else if (diff > 2) {
        p->Sync = 1;
      } else if (diff < -2) {
        p->Sync = 2;
      } else if (p->Sync == 1 && diff <= 0) {
        p->Sync = 0;
      } else if (p->Sync == 2 && diff >= 0) {
        p->Sync = 0;
      }
      if (p->Sync == 0) {
        p->Next += p->Frame_time;
      } else if (p->Sync == 1) {
        p->Next += p->Frame_time * 9 / 10;
      } else {
        p->Next += p->Frame_time * 10 / 9;
      }
      if (HVQM4LastSync != p->Sync) {
        if (HVQM4LastSync != -1) {
          switch ((long)p->Sync) {
          case 0:
            OSReport("* %d,%d %d\n", nv, na, diff);
            break;
          case 1:
            OSReport("+ %d,%d %d\n", nv, na, diff);
            break;
          case 2:
            OSReport("- %d,%d %d\n", nv, na, diff);
            break;
          }
        }
        HVQM4LastSync = p->Sync;
      }
    } else {
      p->Next += p->Frame_time;
    }
    ret = 1;
  } else {
    ret = 0;
  }
  return ret;
}

long decv_open(PLAYER *p, long *err) {
  SEQOBJ *seq;
  ulong w;
  ulong h;
  ulong hs;
  ulong vs;

  seq = &p->Seq;
  w = seq->Width;
  h = seq->Height;
  hs = seq->H_samp;
  vs = seq->V_samp;
  p->Frame_size = w * h * (hs * vs + 2) / (hs * vs);
  p->pBufv = HVQM4BufvAlloc(p->Frame_size, p->Nbufv);
  if (p->pBufv == NULL) {
    *err = 9;
    return 0;
  }
  if ((p->Slot[0].pEnt = HVQM4BufvGetFree(p->pBufv)) == NULL) {
    OSPanic("HVQM4PlayerEx.c", 285, "decv_open(), buff[0].bufv set error !\n");
    *err = 9;
    return 0;
  }
  if ((p->Slot[1].pEnt = HVQM4BufvGetFree(p->pBufv)) == NULL) {
    OSPanic("HVQM4PlayerEx.c", 290, "decv_open(), buff[1].bufv set error !\n");
    *err = 9;
    return 0;
  }
  if ((p->Slot[2].pEnt = HVQM4BufvGetFree(p->pBufv)) == NULL) {
    OSPanic("HVQM4PlayerEx.c", 295, "decv_open(), buff[2].bufv set error !\n");
    *err = 9;
    return 0;
  }
  p->Slot[0].Valid = 0;
  p->Slot[0].Ready = -1;
  p->Slot[1].Valid = 0;
  p->Slot[1].Ready = -1;
  p->Slot[2].Valid = 0;
  p->Slot[2].Ready = -1;
  p->Slot[0].pBuf = p->Slot[0].pEnt->pBuf;
  p->Slot[1].pBuf = p->Slot[1].pEnt->pBuf;
  p->Slot[2].pBuf = p->Slot[2].pEnt->pBuf;
  p->pSlot[0] = &p->Slot[0];
  p->pSlot[1] = &p->Slot[1];
  p->pSlot[2] = &p->Slot[2];
  return 1;
}

long HVQM4PlayerDecodeVideo(PLAYER *p, ushort type, ulong *rec) {
  ulong time;
  SLOT *tmp;
  SLOT *tmp2;

  time = *rec;
  rec++;
  if (type != 0x30) {
    tmp = p->pSlot[0];
    p->pSlot[0] = p->pSlot[2];
    p->pSlot[2] = tmp;
    p->pSlot[2]->Valid = 0;
  }
  if ((type == 0x20 && p->pSlot[0]->Valid == 0) ||
      (type == 0x30 && p->pSlot[0]->Valid == 0 && p->pSlot[2]->Valid == 0)) {
    return 0;
  }
  switch (type) {
  case 0x10:
    HVQM4DecodeIpic(&p->Seq, rec, p->pSlot[1]->pBuf);
    p->pSlot[1]->Ready = p->pSlot[1]->Valid = 1;
    p->pSlot[1]->Time = time;
    break;
  case 0x20:
    HVQM4DecodePpic(&p->Seq, rec, p->pSlot[1]->pBuf, p->pSlot[0]->pBuf);
    p->pSlot[1]->Ready = p->pSlot[1]->Valid = 1;
    p->pSlot[1]->Time = time;
    break;
  case 0x30:
    HVQM4DecodeBpic(&p->Seq, rec, p->pSlot[1]->pBuf, p->pSlot[0]->pBuf, p->pSlot[2]->pBuf);
    p->pSlot[1]->Ready = p->pSlot[1]->Valid = 1;
    p->pSlot[1]->Time = time;
    break;
  default:
    return 0;
  }
  if (type != 0x30) {
    tmp2 = p->pSlot[1];
    p->pSlot[1] = p->pSlot[2];
    p->pSlot[2] = tmp2;
  }
  return 1;
}

long HVQM4PlayerReadGop(PLAYER *p, GOP_HDR *gop) {
  void *abuf;
  long level;
  REC_HDR hdr;
  ulong i;
  ulong rsize;
  ulong nrec;
  ulong size;
  uchar *buf;
  ushort type;
  ushort format;
  long ret;
  long shown;
  ulong n;
  long ok;

  if (p->Stop != 0) {
    p->Skip = 1;
  }
  if (p->Mode == 4) {
    p->Skip = 1;
  } else if (p->Mode == 3) {
    p->Skip = 1;
  } else if (p->Mode == 2) {
    p->Skip = 1;
  } else {
    p->Skip = 0;
  }
  nrec = gop->Nvideo + gop->Naudio;
  i = 0;
  while (i < nrec) {
    i++;
    if (HVQM4PlayerAbort != 0) {
      return 0;
    }
    if (HVQM4ReaderRead(&hdr, 8, p->pReader) <= 0) {
      return 0;
    }
    size = hdr.Size;
    rsize = size;
    if (rsize <= p->Rec_size) {
      ok = 1;
    } else {
      rsize = (rsize + 0x7fff) & ~0x7fff;
      if (p->pRec != NULL) {
        HVQM4Free(p->pRec);
        p->pRec = NULL;
        p->Rec_size = 0;
      }
      p->pRec = HVQM4Alloc(rsize);
      if (p->pRec == NULL) {
        ok = 0;
      } else {
        p->Rec_size = rsize;
        ok = 1;
      }
    }
    if (!ok) {
      return 0;
    }
    buf = p->pRec;
    if (HVQM4ReaderRead(buf, size, p->pReader) <= 0) {
      return 0;
    }
    type = hdr.Type;
    format = hdr.Format;
    if (type == 1) {
      BUFV_ENTRY *ent;

      while ((ent = HVQM4BufvGetFree(p->pBufv)) == NULL) {
        p->Starting = 0;
        if (p->Running != 0 && p->Time == 0 && HVQM4ReaderIsBusy(p->pReader) == 0) {
          p->Time = 1;
          p->Playing = 1;
          if (p->Start_cb != NULL) {
            p->Start_cb(p, p->pStart_arg);
          }
        }
      }
      HVQM4BufvPutFree(p->pBufv, p->pSlot[1]->pEnt);
      p->pSlot[1]->pEnt = ent;
      p->pSlot[1]->pBuf = ent->pBuf;
      ret = HVQM4PlayerDecodeVideo(p, format, (ulong *)buf);
      if (ret == 0) {
        return 0;
      }
      if (p->pSlot[1]->Ready == 1) {
        p->pSlot[1]->Ready = 0;
        p->pSlot[1]->pEnt->Use = 1;
        HVQM4BufvPutData(p->pBufv, p->pSlot[1]->pEnt);
        shown = 1;
      } else if (p->pSlot[0]->Ready == 1) {
        p->pSlot[0]->Ready = 0;
        p->pSlot[0]->pEnt->Use = 1;
        HVQM4BufvPutData(p->pBufv, p->pSlot[0]->pEnt);
        shown = 1;
      } else if (p->pSlot[0]->Ready == 0 && p->pSlot[1]->Ready == 0 && p->pSlot[2]->Ready == 1) {
        p->pSlot[2]->Ready = 0;
        p->pSlot[2]->pEnt->Use = 1;
        HVQM4BufvPutData(p->pBufv, p->pSlot[2]->pEnt);
        shown = 1;
      } else {
        shown = 0;
      }
      (void)0;
    } else if (type == 0) {
      BUFA_ENTRY *aent;

    retry:
      if ((aent = HVQM4BufaGetFree(p->pBufa)) == NULL) {
        if (HVQM4PlayerAbort != 0) {
          goto next;
        }
        VIWaitForRetrace();
        goto retry;
      }
      abuf = aent->pBuf;
      DEBUG_PRINT("audio buffer %x\n", abuf);
      n = *(ulong *)buf;
      aent->Size = n * 4;
      HVQM4AudioDecode(p->pAudio, &hdr, n, buf + 4, p->p70, abuf);
      HVQM4BufaPutData(p->pBufa, aent);
    }
  next:
    if (i >= 4 && (i & 1) == 0 && p->Skip != 0) {
      break;
    }
    if ((i & 1) == 0) {
      if (p->unk3A8 == 0 && p->Mode == 1) {
        level = OSDisableInterrupts();
        p->Wait++;
        OSRestoreInterrupts(level);
        DEBUG_PRINT("wait %d, level %d\n", p->Wait, level);
        for (;;) {
          if (p->Wait <= 0) {
            break;
          }
          if (HVQM4PlayerAbort != 0 || p->Stop != 0) {
            p->Wait = 0;
            break;
          }
          VIWaitForRetrace();
        }
      }
      p->unk3A8 = 0;
    }
  }
  return 1;
}

void *HVQM4PlayerThread(void *arg) {
  PLAYER *p;
  ulong ngop;
  ulong start;
  ulong i;
  ulong pos;
  GOP_HDR gop;
  ulong prev;
  ulong next;
  long mode;
  long level;

  p = arg;
  ngop = p->Ngop;
  ngop = ngop;
  p->Frame_time = p->Interval;
  p->Time = 0;
  p->Next = 0;
  p->Stop = 0;
  start = HVQM4ReaderTell(p->pReader);
  do {
    HVQM4ReaderSeek(p->pReader, start);
    i = 0;
    while (i < ngop && p->Stop == 0 && HVQM4PlayerAbort == 0) {
      pos = HVQM4ReaderTell(p->pReader);
      if (HVQM4ReaderRead(&gop, 0x14, p->pReader) <= 0) {
        break;
      }
      prev = pos - gop.Prev;
      next = gop.Next + 0x14;
      next = pos + next;
      mode = p->Mode;
      if (HVQM4PlayerReadGop(p, &gop) == 0) {
        break;
      }
      switch (mode) {
      case 4:
        if (i == 0) {
          p->Mode = 2;
          HVQM4ReaderSeek(p->pReader, pos);
        } else {
          HVQM4ReaderSeek(p->pReader, prev);
          i--;
        }
        break;
      case 3:
        if (i + 1 == ngop) {
          p->Mode = 2;
          HVQM4ReaderSeek(p->pReader, pos);
        } else {
          HVQM4ReaderSeek(p->pReader, next);
          i++;
        }
        break;
      case 2:
        HVQM4ReaderSeek(p->pReader, pos);
        level = OSDisableInterrupts();
        p->Wait++;
        OSRestoreInterrupts(level);
        for (;;) {
          if (p->Wait <= 0) {
            break;
          }
          if (HVQM4PlayerAbort != 0 || p->Stop != 0) {
            p->Wait = 0;
            break;
          }
          VIWaitForRetrace();
        }
        break;
      default:
        HVQM4ReaderSeek(p->pReader, next);
        i++;
        break;
      }
    }
  } while (p->Loop != 0 && p->Stop == 0 && HVQM4PlayerAbort == 0);
  if (p->pSlot[1]->Ready == 1) {
    p->pSlot[1]->Ready = 0;
    p->pSlot[1]->pEnt->Use = 1;
    HVQM4BufvPutData(p->pBufv, p->pSlot[1]->pEnt);
  } else if (p->pSlot[0]->Ready == 1) {
    p->pSlot[0]->Ready = 0;
    p->pSlot[0]->pEnt->Use = 1;
    HVQM4BufvPutData(p->pBufv, p->pSlot[0]->pEnt);
  } else if (p->pSlot[0]->Ready == 0 && p->pSlot[1]->Ready == 0 && p->pSlot[2]->Ready == 1) {
    p->pSlot[2]->Ready = 0;
    p->pSlot[2]->pEnt->Use = 1;
    HVQM4BufvPutData(p->pBufv, p->pSlot[2]->pEnt);
  }
  p->Nv = HVQM4BufvDataNum(p->pBufv);
  if (p->pBufa == NULL) {
    p->Na = 0;
  } else {
    p->Na = HVQM4BufaDataNum(p->pBufa);
  }
  p->Starting = 0;
  if (p->Playing != 0) {
    do {
    } while (HVQM4BufvPeekData(p->pBufv) != NULL);
    if (p->pBufa != NULL) {
      do {
      } while (HVQM4BufaPeekData(p->pBufa) != NULL);
    }
  }
  p->Playing = 0;
  do {
  } while (HVQM4ReaderIsBusy(p->pReader) != 0 && HVQM4PlayerAbort == 0);
  p->Running = 0;
  return NULL;
}

long HVQM4PlayerFree(PLAYER *p, long *err) {
  long ret;
  long status;

  ret = 1;
  if (p->pRec != NULL) {
    HVQM4Free(p->pRec);
    p->pRec = NULL;
    p->Rec_size = 0;
  }
  if (p->pReader != NULL) {
    status = HVQM4ReaderGetStatus(p->pReader);
    if (status == -1) {
      if (err != NULL) {
        *err = 12;
      }
      ret = 0;
    }
    HVQM4ReaderClose(p->pReader);
    p->pReader = NULL;
  }
  if (p->pWork != NULL) {
    HVQM4Free(p->pWork);
    p->pWork = NULL;
  }
  if (p->pBufv != NULL) {
    HVQM4BufvFree(p->pBufv);
    p->pBufv = NULL;
  }
  if (p->pBufa != NULL) {
    HVQM4BufaFree(p->pBufa);
    p->pBufa = NULL;
  }
  if (p->pAudio != NULL) {
    HVQM4AudioClose(p->pAudio);
    p->pAudio = NULL;
  }
  if (p->pStack != NULL) {
    HVQM4Free(p->pStack);
    p->pStack = NULL;
  }
  HVQM4Free(p);
  Count_dec();
  return ret;
}

static inline long Audio_open(PLAYER *p, long *err) {
  ulong size;

  if (p->Audio_freq == 0 && p->Ainfo == 0) {
    return 1;
  }
  if ((p->pAudio = HVQM4AudioOpen(&p->Ainfo)) == NULL) {
    *err = 11;
    return 0;
  }
  size = HVQM4AudioBuffSize(p->pAudio, p->Audio_size, HVQM4PlayerGetExtraTrackNum(p) + 1);
  if (size == 0) {
    size = p->Audio_freq;
    size *= p->Interval;
    size /= 1000000;
    size = (size + 0x40) & ~0x1f;
    size *= 4;
  } else {
    size = (size + 0x40) & ~0x1f;
  }
  p->pBufa = HVQM4BufaAlloc(size, p->Nbufv * 2);
  if (p->pBufa == NULL) {
    *err = 10;
    return 0;
  }
  return 1;
}

PLAYER *HVQM4PlayerOpen(char *path, ulong nbufv, long prio, ulong stack_size, long field, void *cb, void *arg,
                    long *err) {
  PLAYER *p;
  long dummy;
  ulong work_size;
  long thread;
  long level;

  if (err == NULL) {
    err = &dummy;
  }
  if (HVQM4PlayerAbort != 0) {
    *err = 13;
    return NULL;
  }
  level = OSDisableInterrupts();
  HVQM4PlayerCount++;
  OSRestoreInterrupts(level);
  switch (VIGetTvFormat()) {
  case 0:
    HVQM4FieldTime = 0x412b;
    break;
  case 2:
    HVQM4FieldTime = 0x412b;
    break;
  case 1:
    HVQM4FieldTime = 0x4e20;
    break;
  }
  p = HVQM4Alloc(0x440);
  if (p == NULL) {
    *err = 1;
    Count_dec();
    return NULL;
  }
  p->pReader = NULL;
  p->pWork = NULL;
  p->pBufa = NULL;
  p->pBufv = NULL;
  p->pAudio = NULL;
  p->p70 = NULL;
  p->pStack = NULL;
  p->pRec = NULL;
  p->Rec_size = 0;
  p->Nbufv = nbufv;
  p->Start_cb = NULL;
  p->pStart_arg = NULL;
  p->Sync = 0;
  p->Mode = 0;
  p->unk3A8 = 0;
  p->Skip = 0;
  p->Wait = 0;
  p->Latest = 0;
  p->Drop = 0;
  if ((p->pReader = HVQM4ReaderOpen(path, cb, p, arg)) == NULL) {
    HVQM4PlayerFree(p, NULL);
    *err = 2;
    return NULL;
  }
  if (HVQM4ReaderRead(p->Magic, 0x44, p->pReader) <= 0) {
    HVQM4PlayerFree(p, NULL);
    *err = 3;
    return NULL;
  }
  if (strncmp(HVQM4Version, (char *)p->Magic, strlen(HVQM4Version)) != 0) {
    HVQM4PlayerFree(p, NULL);
    *err = 4;
    return NULL;
  }
  p->Field_mode = 0;
  p->Field = 1;
  if ((p->Vflags & 3) != 0) {
    if ((VIGetTvFormat() == 0 || VIGetTvFormat() == 2) && (p->Interval == 0x8256 || p->Interval == 0x8257)) {
      p->Field_mode = 1;
    }
    if (VIGetTvFormat() == 1 && p->Interval == 0x9c40) {
      p->Field_mode = 1;
    }
  }
  if (p->Field_mode == 1) {
    if (field == -1) {
      p->Field = p->Vflags & 1;
    } else {
      p->Field = field;
    }
  }
  HVQM4InitDecoder();
  HVQM4InitSeqObj(&p->Seq, p->Vinfo);
  p->Width = p->Seq.Width;
  p->Height = p->Seq.Height;
  work_size = HVQM4BuffSize(&p->Seq);
  if ((p->pWork = HVQM4Alloc((work_size + 0x1f) & ~0x1f)) == NULL) {
    HVQM4PlayerFree(p, NULL);
    *err = 5;
    return NULL;
  }
  HVQM4SetBuffer(&p->Seq, p->pWork);
  if (decv_open(p, err) == 0) {
    HVQM4PlayerFree(p, NULL);
    return NULL;
  }
  if (!Audio_open(p, err)) {
    HVQM4PlayerFree(p, NULL);
    return NULL;
  }
  stack_size = (stack_size + 0x1f) & ~0x1f;
  if ((p->pStack = HVQM4Alloc(stack_size)) == NULL) {
    HVQM4PlayerFree(p, NULL);
    *err = 6;
    return NULL;
  }
  if (!Rec_alloc(p, p->Rec_max)) {
    HVQM4PlayerFree(p, NULL);
    *err = 7;
    return NULL;
  }
  thread = OSCreateThread(&p->Thread, HVQM4PlayerThread, p, (uchar *)p->pStack + stack_size, stack_size, prio, 0);
  if (thread == 0) {
    HVQM4PlayerFree(p, NULL);
    *err = 8;
    return NULL;
  }
  p->Playing = 0;
  p->Running = 1;
  p->Starting = 1;
  return p;
}

void HVQM4PlayerSetLoop(PLAYER *p, long loop) {
  p->Loop = loop;
}

long HVQM4PlayerClose(PLAYER *p, long *err) {
  long ret;
  void *val;

  ret = 1;
  OSJoinThread(&p->Thread, &val);
  if (HVQM4PlayerFree(p, err) == 0) {
    ret = 0;
  }
  if (HVQM4PlayerAbort != 0) {
    if (err != NULL) {
      *err = 13;
    }
    ret = 0;
  }
  return ret;
}

void HVQM4PlayerSetStartCallback(PLAYER *p, void (*cb)(PLAYER *, void *), void *arg) {
  p->Start_cb = cb;
  p->pStart_arg = arg;
}

long HVQM4PlayerStart(PLAYER *p) {
  OSResumeThread(&p->Thread);
  return 1;
}

long HVQM4PlayerIsRunning(PLAYER *p) {
  return p->Running;
}

ulong HVQM4PlayerGetWidth(PLAYER *p) {
  return p->Width;
}

ulong HVQM4PlayerGetHeight(PLAYER *p) {
  return p->Height;
}

ulong HVQM4PlayerGetAudioFreq(PLAYER *p) {
  return p->Audio_freq;
}

void *HVQM4PlayerVideoData(BUFV_ENTRY *ent) {
  return ent->pBuf;
}

void HVQM4PlayerVideoSetUse(BUFV_ENTRY *ent, long use) {
  ent->Use = use;
}

BUFV_ENTRY *HVQM4PlayerGetVideo(PLAYER *p) {
  BUFV_ENTRY *ent;
  BUFV_ENTRY *next;

  if (p->Starting != 0) {
    return NULL;
  }
  if (HVQM4PlayerAbort != 0 || p->Stop != 0) {
    while ((ent = HVQM4BufvGetData(p->pBufv)) != NULL) {
      ent->Use = 0;
    }
  } else {
    ent = HVQM4BufvGetData(p->pBufv);
    if (ent != NULL && p->Latest != 0) {
      while ((next = HVQM4BufvGetData(p->pBufv)) != NULL) {
        ent->Use = 0;
        ent = next;
      }
    }
    if (ent == NULL) {
      p->Drop++;
    }
  }
  return ent;
}

void *HVQM4PlayerAudioData(BUFA_ENTRY *ent) {
  return ent->pBuf;
}

ulong HVQM4PlayerAudioSize(BUFA_ENTRY *ent) {
  return ent->Size;
}

void HVQM4PlayerAudioRelease(PLAYER *p, BUFA_ENTRY *ent) {
  HVQM4BufaPutFree(p->pBufa, ent);
}

BUFA_ENTRY *HVQM4PlayerGetAudio(PLAYER *p) {
  BUFA_ENTRY *ent;
  BUFA_ENTRY *next;

  if (p->Starting != 0 || p->Playing == 0) {
    return NULL;
  }
  if (p->pBufa == NULL) {
    return NULL;
  }
  if (HVQM4PlayerAbort != 0) {
    while ((ent = HVQM4BufaGetData(p->pBufa)) != NULL) {
      HVQM4BufaPutFree(p->pBufa, ent);
    }
  } else {
    ent = HVQM4BufaGetData(p->pBufa);
    if (ent != NULL && p->Latest != 0) {
      while ((next = HVQM4BufaGetData(p->pBufa)) != NULL) {
        HVQM4BufaPutFree(p->pBufa, ent);
        ent = next;
      }
    }
  }
  return ent;
}

ulong HVQM4PlayerGetExtraTrackNum(PLAYER *p) {
  return p->Extra_tracks & 0xf;
}

long HVQM4PlayerStop(PLAYER *p) {
  p->Stop = 1;
  p->Skip = 1;
  return 1;
}

void HVQM4ReaderReadCallback(long result, DVDFileInfo *fi);

static inline long Read_start(READER *r) {
  ulong base;
  ulong size;
  ulong ofs;

  if (r->Stop != 0) {
    r->State = 1;
    return 0;
  }
  if (r->Req_pos >= r->Length) {
    r->State = 2;
    return 0;
  }
  base = r->Pos;
  base /= READ_SIZE;
  base *= READ_SIZE;
  if (r->Req_pos >= base + RING_SIZE) {
    r->State = 1;
    return 0;
  }
  size = r->Length - r->Req_pos;
  if (size > READ_SIZE) {
    size = READ_SIZE;
  } else {
    size += 0x1f;
    size >>= 5;
    size <<= 5;
  }
  ofs = r->Req_pos;
  ofs = ofs % RING_SIZE;
  r->pReq = r->pTop + ofs;
  r->Req_end = r->Req_pos + size;
  r->State = 0;
  if (!DVDReadAsyncPrio(&r->Fi, r->pReq, size, r->Req_pos, HVQM4ReaderReadCallback, 2)) {
    r->State = -1;
    return 0;
  }
  return 1;
}

void HVQM4ReaderReadCallback(long result, DVDFileInfo *fi) {
  READER *r;

  r = (READER *)fi;
  HVQM4ReaderUpdateStatus(r);
  if (r->State == 0) {
    if (result < 0) {
      r->State = -1;
    } else if (result == r->Req_end - r->Req_pos) {
      if (HVQM4ReaderAbort[0] != 0) {
        r->State = -1;
      } else {
        r->Req_pos = r->Req_end;
        Read_start(r);
      }
      return;
    }
  }
}

void HVQM4ReaderUpdateStatus(READER *r) {
  long level;
  long status;

  level = OSDisableInterrupts();
  status = DVDGetCommandBlockStatus((DVDFileInfo *)&r->Fi.cb);
  if (status == r->Status) {
    OSRestoreInterrupts(level);
    return;
  }
  r->Status = status;
  OSRestoreInterrupts(level);
  if (r->Callback != NULL) {
    r->Callback(r->pArg0, r->pArg1, status);
  }
}

READER *HVQM4ReaderOpen(char *path, void *cb, void *arg0, void *arg1) {
  READER *r;
  ulong *p;
  ulong *end;

  if (HVQM4ReaderAbort[0] != 0) {
    return NULL;
  }
  r = HVQM4Alloc(0x80);
  if (r == NULL) {
    return NULL;
  }
  if ((r->pRaw = HVQM4Alloc(RING_SIZE + 0x80)) == NULL) {
    HVQM4Free(r);
    return NULL;
  }
  r->pTop = (uchar *)(((ulong)r->pRaw + 0x40) & ~0x3f);
  p = (ulong *)r->pTop;
  end = (ulong *)((uchar *)p + RING_SIZE);
  while (p < end) {
    *p = 0;
    p++;
  }
  DCFlushRange(r->pTop, RING_SIZE);
  if (!DVDOpen(path, &r->Fi)) {
    HVQM4Free(r->pRaw);
    HVQM4Free(r);
    return NULL;
  }
  r->pRead = r->pTop;
  r->pEnd = r->pTop + RING_SIZE;
  r->Status = 0;
  r->Length = r->Fi.length;
  r->Pos = 0;
  r->Req_end = 0;
  r->Req_pos = 0;
  r->State = 1;
  r->Stop = 0;
  r->Length = r->Fi.length;
  r->Callback = cb;
  r->pArg0 = arg0;
  r->pArg1 = arg1;
  if (!Read_start(r)) {
    HVQM4Free(r->pRaw);
    HVQM4Free(r);
    return NULL;
  }
  HVQM4ReaderUpdateStatus(r);
  return r;
}

long HVQM4ReaderClose(READER *r) {
  HVQM4ReaderUpdateStatus(r);
  while (r->State == 0) {
    if (HVQM4ReaderAbort[0] != 0) {
      DVDCancel(&r->Fi.cb);
    }
    HVQM4ReaderUpdateStatus(r);
  }
  DVDClose(&r->Fi);
  HVQM4Free(r->pRaw);
  HVQM4Free(r);
  if (HVQM4ReaderAbort[0] != 0) {
    return 0;
  }
  return 1;
}

long HVQM4ReaderIsBusy(READER *r) {
  HVQM4ReaderUpdateStatus(r);
  if (r->State == 0) {
    return 1;
  }
  return 0;
}

long HVQM4ReaderRead(void *dst, long size, READER *r) {
  uchar *p;
  long total;
  long n;

  p = dst;
  total = 0;
  while (total < size) {
    n = r->Req_pos - r->Pos;
    if (n > size - total) {
      n = size - total;
    }
    HVQM4ReaderUpdateStatus(r);
    if (r->State == 1) {
      Read_start(r);
    }
    if (r->State == -1) {
      return -1;
    }
    if (HVQM4ReaderAbort[0] != 0) {
      DVDCancel(&r->Fi.cb);
      n = 0;
    }
    if (n > 0) {
      if (p == NULL) {
        uchar *rp;
        uchar *top;
        uchar *end;

        rp = r->pRead;
        top = r->pTop;
        end = r->pEnd;
        rp += n;
        if (rp >= end) {
          rp = top + (rp - end);
        }
        r->pRead = rp;
      } else {
        uchar *src;
        uchar *top;
        uchar *end;
        uchar *last;

        src = r->pRead;
        top = r->pTop;
        end = r->pEnd;
        last = p + n;
        while (p < last) {
          *p = *src;
          p++;
          src++;
          if (src == end) {
            src = top;
          }
        }
        r->pRead = src;
      }
      r->Pos += n;
      total += n;
    }
  }
  if (r->State == 1) {
    Read_start(r);
  }
  if (r->State == -1) {
    return -1;
  }
  HVQM4ReaderUpdateStatus(r);
  return total;
}

long HVQM4ReaderSeek(READER *r, ulong pos) {
  ulong base;
  long n;

  if (r->State == -1) {
    return 0;
  }
  if (pos == r->Pos) {
    return 1;
  }
  if (r->Req_pos > pos && pos >= r->Pos) {
    n = pos - r->Pos;
    if (n != HVQM4ReaderRead(NULL, n, r)) {
      return 0;
    }
    return 1;
  }
  r->Stop = 1;
  while (r->State == 0) {
    HVQM4ReaderUpdateStatus(r);
  }
  r->Stop = 0;
  base = pos / READ_SIZE * READ_SIZE;
  r->pRead = r->pTop + base % RING_SIZE;
  r->Pos = base;
  r->Req_end = 0;
  r->Req_pos = base;
  if (r->State == 2) {
    r->State = 1;
  }
  n = pos - base;
  if (n != HVQM4ReaderRead(NULL, n, r)) {
    return 0;
  }
  return 1;
}

ulong HVQM4ReaderTell(READER *r) {
  return r->Pos;
}

long HVQM4ReaderGetStatus(READER *r) {
  long status;

  status = DVDGetCommandBlockStatus((DVDFileInfo *)&r->Fi.cb);
  return status;
}
