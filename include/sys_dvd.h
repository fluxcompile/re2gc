#ifndef SYS_DVD_H
#define SYS_DVD_H

/* The disc read queue and the ARAM file cache. */

#include "os_types.h"

typedef struct LINK {
  void *pOwner;           /* 0x0 */
  struct LINK *pNext;     /* 0x4 */
  struct LINK *pPrev;     /* 0x8 */
} LINK;

typedef struct POOL {
  void **pFree;           /* 0x0 */
} POOL;

typedef struct ARAM_WORK {
  ulong Max;              /* 0x0 */
  ulong Base;             /* 0x4 */
  ulong Size;             /* 0x8 */
} ARAM_WORK;

/* A file kept in ARAM. */
typedef struct CACHE_ENT {
  long unk0;              /* 0x00 */
  LINK Link;              /* 0x04 */
  ulong Ofs;              /* 0x10 */
  ulong Size;             /* 0x14 */
  long unk18;             /* 0x18 */
  char Name[16];          /* 0x1C */
} CACHE_ENT;

typedef struct CACHE_WORK {
  short Num;              /* 0x00 */
  short Max;              /* 0x02 */
  ulong Ofs;              /* 0x04 */
  long unk8;              /* 0x08 */
  POOL *pPool;            /* 0x0C */
  long Head;              /* 0x10 */
  LINK *pList;            /* 0x14 */
  LINK *pLast;            /* 0x18 */
  long pad1C;             /* 0x1C */
} CACHE_WORK;

/* DVD_ENT.Flg */
#define DVDF_ALLOC 0x2
#define DVDF_ALLOC_END 0x4
#define DVDF_ALLOC_SYS 0x8
#define DVDF_TO_ARAM 0x20
#define DVDF_EXIST_CK 0x40
#define DVDF_SIZE_GET 0x80
#define DVDF_DONE 0x100
#define DVDF_ERR 0x200

/* A file read request. */
typedef struct DVD_ENT {
  ulong Flg;              /* 0x00 */
  uchar pad4[0xC];        /* 0x04 */
  void *pBuf;             /* 0x10 */
  long Wait;              /* 0x14 */
  long Ofs;               /* 0x18 */
  ulong Size;             /* 0x1C */
  ulong Stat;             /* 0x20 */
  long unk24;             /* 0x24 */
  DVDFileInfo Fi;         /* 0x28 */
  char Path[1];           /* 0x64 */
} DVD_ENT;

typedef struct DVD_QUEUE {
  short Num;              /* 0x00 */
  short Max;              /* 0x02 */
  POOL *pPool;            /* 0x04 */
  long Head;              /* 0x08 */
  LINK *pList;            /* 0x0C */
  LINK *pLast;            /* 0x10 */
} DVD_QUEUE;

typedef struct DVD_REQ {
  long unk0;              /* 0x00 */
  long unk4;              /* 0x04 */
  long unk8;              /* 0x08 */
  long unkC;              /* 0x0C */
  DVD_ENT *pEnt;          /* 0x10 */
} DVD_REQ;

/* Callbacks of Dvd_read_cb. */
typedef struct SHI_READ_CB {
  void *arg0;
  void (*fn4)(void *arg);
  void *arg8;
  void (*fnC)(void *arg);
  void (*fn10)(long done, long len);
} SHI_READ_CB;

/* sys_aram.c */
void Aram_cache_init(long Max);
CACHE_ENT *Aram_cache_store(char *Name, void *pBuf, ulong Size, long a);
void Aram_cache_report(long a);

/* sys_dvd.c */
long Dvd_queue_num(void);
void Dvd_queue_init(long Max);

/* sys_dvderr.c */
void Dump_work_init(long Num);
void Dump_work_report(long a);
long Dvd_err_ck(long Stat);
void Dvd_err_draw(void);
void Dvd_err_start(void);
void Dvd_err_disp(long Err, long a);
void Dvd_err_end(void);

#endif
