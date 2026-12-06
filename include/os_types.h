#ifndef OS_TYPES_H
#define OS_TYPES_H

/* SDK types other than the graphics ones (gx_types.h). */

#include "types.h"

typedef struct DVDCommandBlock {
  struct DVDCommandBlock *next; /* 0x00 */
  struct DVDCommandBlock *prev; /* 0x04 */
  ulong command;          /* 0x08 */
  long state;             /* 0x0C */
  ulong offset;           /* 0x10 */
  ulong length;           /* 0x14 */
  void *addr;             /* 0x18 */
  ulong currTransferSize; /* 0x1C */
  ulong transferredSize;  /* 0x20 */
  void *id;               /* 0x24 */
  void *callback;         /* 0x28 */
  void *userData;         /* 0x2C */
} DVDCommandBlock;

typedef struct DVDFileInfo {
  DVDCommandBlock cb;     /* 0x00 */
  ulong startAddr;        /* 0x30 */
  ulong length;           /* 0x34 */
  void *callback;         /* 0x38 */
} DVDFileInfo;

typedef struct OSContext {
  ulong gpr[32];          /* 0x000 */
  ulong cr;               /* 0x080 */
  ulong lr;               /* 0x084 */
  ulong ctr;              /* 0x088 */
  ulong xer;              /* 0x08C */
  double fpr[32];         /* 0x090 */
  ulong fpscr_pad;        /* 0x190 */
  ulong fpscr;            /* 0x194 */
  ulong srr0;             /* 0x198 */
  ulong srr1;             /* 0x19C */
  ushort mode;            /* 0x1A0 */
  ushort state;           /* 0x1A2 */
  ulong gqr[8];           /* 0x1A4 */
  double psf[32];         /* 0x1C8 */
} OSContext;

typedef struct OSThreadQueue {
  struct OSThread *head;  /* 0x0 */
  struct OSThread *tail;  /* 0x4 */
} OSThreadQueue;

typedef struct OSThreadLink {
  struct OSThread *next;  /* 0x0 */
  struct OSThread *prev;  /* 0x4 */
} OSThreadLink;

typedef struct OSMutexQueue {
  struct OSMutex *head;   /* 0x0 */
  struct OSMutex *tail;   /* 0x4 */
} OSMutexQueue;

typedef struct OSThread {
  OSContext context;      /* 0x000 */
  ushort state;           /* 0x2C8 */
  ushort attr;            /* 0x2CA */
  long suspend;           /* 0x2CC */
  long priority;          /* 0x2D0 */
  long base;              /* 0x2D4 */
  void *val;              /* 0x2D8 */
  OSThreadQueue *queue;   /* 0x2DC */
  OSThreadLink link;      /* 0x2E0 */
  OSThreadQueue queueJoin; /* 0x2E8 */
  struct OSMutex *mutex;  /* 0x2F0 */
  OSMutexQueue queueMutex; /* 0x2F4 */
  OSThreadLink linkActive; /* 0x2FC */
  uchar *stackBase;       /* 0x304 */
  ulong *stackEnd;        /* 0x308 */
} OSThread;

typedef struct OSCalendarTime {
  long sec;
  long min;
  long hour;
  long mday;
  long mon;
  long year;
  long wday;
  long yday;
  long msec;
  long usec;
} OSCalendarTime;

typedef struct ARQ_REQUEST {
  struct ARQ_REQUEST *next; /* 0x00 */
  ulong owner;            /* 0x04 */
  ulong type;             /* 0x08 */
  ulong priority;         /* 0x0C */
  ulong source;           /* 0x10 */
  ulong dest;             /* 0x14 */
  ulong length;           /* 0x18 */
  void *callback;         /* 0x1C */
} ARQ_REQUEST;

typedef struct CARDStat {
  char fileName[32];      /* 0x00 */
  ulong length;           /* 0x20 */
  ulong time;             /* 0x24 */
  uchar gameName[4];      /* 0x28 */
  uchar company[2];       /* 0x2C */
  uchar bannerFormat;     /* 0x2E */
  uchar pad2F;            /* 0x2F */
  ulong iconAddr;         /* 0x30 */
  ushort iconFormat;      /* 0x34 */
  ushort iconSpeed;       /* 0x36 */
  ulong commentAddr;      /* 0x38 */
  ulong offsetBanner;     /* 0x3C */
  ulong offsetBannerTlut; /* 0x40 */
  ulong offsetIcon[8];    /* 0x44 */
  ulong offsetIconTlut;   /* 0x64 */
  ulong offsetData;       /* 0x68 */
} CARDStat;

typedef void (*CARDCallback)(long chan, long result);
typedef void (*DVDCallback)(long result, DVDFileInfo *fileInfo);

#endif
