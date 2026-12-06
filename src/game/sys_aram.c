#include "re2.h"
#include "debug_print.h"
#include "msl_func.h"
#include "os_func.h"
#include "sys.h"
#include "sys_dvd.h"

/* System code: the ARAM file cache. */

CACHE_ENT *Aram_cache_entry(ulong Ofs, char *Name);

#pragma cplusplus on
extern "C" {
ulong Aram_use_max;
ulong Aram_base;
ulong Aram_size;
volatile long Aram_dma_busy;
ARQ_REQUEST Aram_dma_req;
CACHE_WORK Aram_cache;
}
#pragma cplusplus off

#ifdef DOL

void Aram_cache_init(long Max) {
  DEBUG_PRINT("ARAM cache max %d\n", Max);
  if (Max == 0) {
    Aram_cache.unk8 = 0;
    Aram_cache.Ofs = 0;
    Aram_cache.Num = 0;
    Aram_cache.Max = 0;
    Aram_cache.pPool = 0;
    Aram_cache.Head = 1;
    Aram_cache.pList = (LINK *)&Aram_cache.Head;
    Aram_cache.pLast = (LINK *)&Aram_cache.Head;
  } else {
    Aram_cache.unk8 = 0;
    Aram_cache.Ofs = 0;
    Aram_cache.Num = 0;
    Aram_cache.Max = Max;
    Aram_cache.pPool = (POOL *)Pool_create(Aram_cache.Max, sizeof(CACHE_ENT));
    Aram_cache.Head = 1;
    Aram_cache.pList = (LINK *)&Aram_cache.Head;
    Aram_cache.pLast = (LINK *)&Aram_cache.Head;
  }
}
#else

long Aram_dma_cb(ulong pReq) {
  DEBUG_PRINT("ARQ end %x\n", pReq);
  Aram_dma_busy = 0;
}

static inline void Aram_write(void *pSrc, ulong Size) {
  ulong Ofs = Aram_cache.Ofs;

  Aram_dma_busy = 1;
  DCFlushRange(pSrc, (Size + 31) & ~31);
  ARQPostRequest(&Aram_dma_req, 0, 0, 1, (ulong)pSrc, Aram_base + Ofs, Size, Aram_dma_cb);
  while (Aram_dma_busy != 0) {
  }
}

CACHE_ENT *Aram_cache_store(char *Name, void *pBuf, ulong Size, long a) {
  CACHE_ENT *p;
  ulong Ofs;
  long b = 0;

  DEBUG_PRINT("ARAM write %x size %x\n", pBuf, Size);
  Size = (Size + 31) & ~31;
  if (Aram_cache.Num + 1 >= Aram_cache.Max) {
    return 0;
  }
  if (Aram_cache.Ofs + Size >= Aram_size) {
    return 0;
  }
  Ofs = Aram_cache.Ofs;
  Aram_write(pBuf, Size);
  Aram_cache.Ofs += Size;
  if (Aram_use_max < Aram_cache.Ofs) {
    Aram_use_max = Aram_cache.Ofs;
  }
  p = Aram_cache_entry(Ofs, Name);
  p->Size = Size;
  p->unk0 = a;
  p->unk18 = b;
  return p;
}

static inline void *Pool_alloc(POOL *pPool) {
  void **p = pPool->pFree;

  if (p == 0) {
    return 0;
  }
  pPool->pFree = *p;
  return p + 1;
}

static inline void Name_set(char *pDst, char *pSrc) {
  long Len = strlen(pSrc);

  if (Len > 15) {
    pSrc += Len - 15;
  }
  strcpy(pDst, pSrc);
}

static inline void Link_insert(LINK *pList, LINK *p, void *pOwner) {
  LINK *pLast = pList->pPrev;

  pLast->pNext = p;
  p->pOwner = pOwner;
  p->pNext = pList;
  p->pPrev = pList->pPrev;
  pList->pPrev = p;
}

static inline void Cache_link(CACHE_ENT *p) {
  Link_insert(Aram_cache.pList, &p->Link, p);
}

CACHE_ENT *Aram_cache_entry(ulong Ofs, char *Name) {
  CACHE_ENT *p;

  Aram_cache.Num++;
  p = Pool_alloc(Aram_cache.pPool);
  Cache_link(p);
  Name_set(p->Name, Name);
  p->Ofs = Ofs;
  return p;
}

#endif

void Aram_cache_report(long a) {
  LINK *L;
  CACHE_ENT *p;
  long Cnt;

  if (a != 0) {
    Cnt = 0;
    for (L = Aram_cache.pLast; L->pOwner != (void *)1; L = L->pPrev) {
      p = L->pOwner;
      DEBUG_PRINT("%3d %s %x %x\n", Cnt, p->Name, p->Ofs, p->Size);
      p = p;
      p = p;
      Cnt++;
    }
  }
  DEBUG_PRINT("ARAM peak %x base %x\n", Aram_use_max, Aram_base);
  DEBUG_PRINT("ARAM cache max %d, use %x, pool %x\n", Aram_cache.Max, Aram_cache.Ofs, Aram_cache.pPool);
}
