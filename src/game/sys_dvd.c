#include "re2.h"
#include "debug_print.h"
#include "heap.h"
#include "os_func.h"
#include "pad.h"
#include "sys.h"
#include "sys_dvd.h"
#include "system.h"

/* System code: the DVD read queue. */

long Dvd_queue_move(DVD_REQ *pReq, ulong a);

#pragma cplusplus on
extern "C" {
DVD_REQ Dvd_req;
DVD_QUEUE Dvd_queue;
}
#pragma cplusplus off

#ifndef DOL
long Dvd_queue_main(long a) {
  long Ret = 0;

  Dvd_queue_move(&Dvd_req, 0);
  if (Sys_work.Flg & SYSF_DVD_ERR) {
    Dvd_err_start();
    do {
      Sys_work.Frame_rest = 0;
      Dvd_err_disp(Sys_work.Dvd_err, 0);
      Sys_render(0);
      Ret = Sys_frame_wait(0);
      Pad_status_read();
      if (!(Sys_work.Flg & SYSF_DVD_FATAL)) {
        Dvd_queue_move(&Dvd_req, 0);
      }
    } while (Sys_work.Flg & (SYSF_DVD_FATAL | SYSF_DVD_ERR));
    Dvd_err_end();
  }
  return Ret;
}

long Dvd_queue_move(DVD_REQ *pReq, ulong a) {
  DVD_ENT *p;
  LINK *L;
  long Stat;
  long Num;
  long Num2;

  if (a != 0) {
    return 0;
  }
  Sys_reset_ck(0);
  if (Dvd_queue.pPool == 0) {
    return 0;
  }
  p = pReq->pEnt;
  if (pReq->pEnt == 0) {
    for (L = Dvd_queue.pLast; L->pOwner != (void *)1; L = L->pPrev) {
      p = L->pOwner;
      if (!(p->Flg & DVDF_DONE)) {
        pReq->pEnt = p;
        break;
      }
    }
  }
  if (pReq->pEnt == 0) {
    goto end;
  }
  p->Flg &= ~DVDF_ERR;
  if (p->Stat != 0) {
    if (Dvd_err_ck(DVDGetCommandBlockStatus(&p->Fi))) {
      p->Flg |= DVDF_ERR;
      return 0;
    }
  }
  if (p->Stat == 0) {
    p->Stat++;
  }
  if (p->Wait != 0) {
    p->Wait--;
    return 0;
  }
  if (p->Flg & DVDF_EXIST_CK) {
    Num = DVDConvertPathToEntrynum(p->Path);
    if (Num < 0) {
      p->Size = 0;
    } else {
      p->Size = 1;
    }
    p->Flg |= DVDF_DONE;
    pReq->pEnt = 0;
    return 0;
  }
  if (p->Flg & DVDF_SIZE_GET) {
    switch (p->Stat) {
    case 0:
    case 1:
      if (DVDOpen(p->Path, &p->Fi) == 1) {
        p->Size = (p->Fi.length + 31) & ~31;
        p->Stat++;
      }
      return 0;
    case 2:
      if (DVDClose(&p->Fi) == 1) {
        p->Flg |= DVDF_DONE;
        pReq->pEnt = 0;
      }
      return 0;
    }
  }
  if (p->Flg & 0x3f) {
    switch (p->Stat) {
    case 0:
    case 1:
      Num2 = DVDConvertPathToEntrynum(p->Path);
      if (Num2 < 0) {
        p->Flg |= DVDF_DONE;
        p->pBuf = 0;
        p->Size = 0;
        pReq->pEnt = 0;
        break;
      }
      if (DVDOpen(p->Path, &p->Fi) == 1) {
        if (p->Size == 0) {
          p->Size = (p->Fi.length + 31) & ~31;
        }
        if (p->Flg & (DVDF_TO_ARAM | DVDF_ALLOC)) {
          p->pBuf = Sys_heap_alloc(&Sys_heap, p->Size);
        }
        if (p->Flg & DVDF_ALLOC_END) {
          p->pBuf = Sys_heap_alloc_end(&Sys_heap, p->Size);
        }
        if (p->Flg & DVDF_ALLOC_SYS) {
          p->pBuf = F_SystemAlloc(p->Size);
        }
        p->Stat++;
      }
      break;
    case 2:
      if (DVDReadAsyncPrio(&p->Fi, p->pBuf, p->Size, p->Ofs, 0, 2)) {
        p->Stat++;
      }
      break;
    case 3:
      Stat = DVDGetCommandBlockStatus(&p->Fi);
      if (Stat == 0) {
        p->Stat++;
      }
      break;
    case 4:
      if (DVDClose(&p->Fi) == 1) {
        p->Stat++;
      }
    case 5:
      if (p->Flg & DVDF_TO_ARAM) {
        Aram_cache_store(p->Path, p->pBuf, p->Size, p->unk24);
      }
      if (p->Flg & DVDF_TO_ARAM) {
        Sys_heap_free(&Sys_heap, p->pBuf);
        p->pBuf = 0;
      }
      p->Flg |= DVDF_DONE;
      pReq->pEnt = 0;
      break;
    }
  }
end:
  return 0;
}

#endif

long Dvd_queue_num(void) {
  long n = 0;
  LINK *L;
  DVD_ENT *p;

  if (Dvd_queue.pPool == 0) {
    return 0;
  }
  for (L = Dvd_queue.pLast; L->pOwner != (void *)1; L = L->pPrev) {
    p = L->pOwner;
    if (!(p->Flg & DVDF_DONE)) {
      n++;
    }
  }
  return n;
}

#ifdef DOL

void Dvd_queue_init(long Max) {
  DVD_REQ *pReq;

  DEBUG_PRINT("DVD queue max %d\n", Max);
  if (Max == 0) {
    Dvd_queue.Num = 0;
    Dvd_queue.Max = 0;
    Dvd_queue.pPool = 0;
    Dvd_queue.Head = 1;
    Dvd_queue.pList = (LINK *)&Dvd_queue.Head;
    Dvd_queue.pLast = (LINK *)&Dvd_queue.Head;
  } else {
    Dvd_queue.Num = 0;
    Dvd_queue.Max = Max;
    Dvd_queue.pPool = (POOL *)Pool_create(Dvd_queue.Max, 0xA4);
    Dvd_queue.Head = 1;
    Dvd_queue.pList = (LINK *)&Dvd_queue.Head;
    Dvd_queue.pLast = (LINK *)&Dvd_queue.Head;
    pReq = &Dvd_req;
    pReq->unk0 = 0;
    pReq->unk4 = 0;
    pReq->unk8 = 0x14;
    pReq->unkC = 0;
    pReq->pEnt = 0;
  }
}
#endif
