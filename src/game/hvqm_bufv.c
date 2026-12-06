#include "re2.h"
#include "hvqm.h"
#include "os_func.h"

/* HVQM4 movie video buffer pool. */

BUFV *HVQM4BufvAlloc(ulong size, ulong n) {
  ulong total;
  BUFV *pBuf;
  BUFV_ENTRY *pEnt;
  uchar *pData;
  long i;

  total = ((size + 0x3f) & ~0x3f) * n + 0x40;
  total += (n * sizeof(BUFV_ENTRY) + 0x1f) & ~0x1f;
  total += 0x20;
  pBuf = HVQM4Alloc((total + 0x1f) & ~0x1f);
  if (pBuf == NULL) {
    OSReport("HVQM4 bufv alloc error !\n");
    return 0;
  }
  pEnt = (BUFV_ENTRY *)((uchar *)pBuf + 0x20);
  pData = (uchar *)pEnt + ((n * sizeof(BUFV_ENTRY) + 0x1f) & ~0x1f);
  pData = (uchar *)(((ulong)pData + 0x3f) & ~0x3f);
  for (i = 0; i < n; i++) {
    if (i == 0) {
      pEnt[i].pPrev = &pEnt[n - 1];
      pEnt[i].pNext = &pEnt[i + 1];
    } else if (i == n - 1) {
      pEnt[i].pPrev = &pEnt[i - 1];
      pEnt[i].pNext = &pEnt[0];
    } else {
      pEnt[i].pPrev = &pEnt[i - 1];
      pEnt[i].pNext = &pEnt[i + 1];
    }
    pEnt[i].pData_next = NULL;
    pEnt[i].Use = 0;
    pEnt[i].Size = size;
    pEnt[i].pBuf = pData;
    pData += size;
    pData = (uchar *)(((ulong)pData + 0x3f) & ~0x3f);
  }
  pBuf->pFree = pEnt;
  pBuf->pData_top = NULL;
  pBuf->pData_end = NULL;
  pBuf->nData = 0;
  return pBuf;
}

long HVQM4BufvFree(BUFV *pBuf) {
  HVQM4Free(pBuf);
  return 1;
}

void HVQM4BufvPutFree(BUFV *pBuf, BUFV_ENTRY *pEnt) {
  long level;
  BUFV_ENTRY *pTop;
  BUFV_ENTRY *pEnd;

  level = OSDisableInterrupts();
  if (pBuf->pFree == NULL) {
    pEnt->pNext = pEnt;
    pEnt->pPrev = pEnt;
    pBuf->pFree = pEnt;
  } else {
    pTop = pBuf->pFree;
    pEnd = pTop->pPrev;
    pTop->pPrev = pEnt;
    pEnt->pNext = pTop;
    pEnt->pPrev = pEnd;
    pEnd->pNext = pEnt;
  }
  OSRestoreInterrupts(level);
}

BUFV_ENTRY *HVQM4BufvGetFree(BUFV *pBuf) {
  long level;
  BUFV_ENTRY *pRet;
  BUFV_ENTRY *pEnt;

  pRet = NULL;
  level = OSDisableInterrupts();
  pEnt = pBuf->pFree;
  if (pEnt != NULL) {
    do {
      if (pEnt->Use == 0) {
        pRet = pEnt;
        if (pEnt == pBuf->pFree) {
          if (pEnt->pNext == pEnt) {
            pBuf->pFree = NULL;
          } else {
            pBuf->pFree = pEnt->pNext;
            pEnt->pPrev->pNext = pEnt->pNext;
            pEnt->pNext->pPrev = pEnt->pPrev;
          }
        } else {
          pEnt->pPrev->pNext = pEnt->pNext;
          pEnt->pNext->pPrev = pEnt->pPrev;
        }
        pEnt->pPrev = NULL;
        pEnt->pNext = NULL;
        break;
      }
      pEnt = pEnt->pNext;
    } while (pEnt != pBuf->pFree);
  }
  OSRestoreInterrupts(level);
  return pRet;
}

void HVQM4BufvPutData(BUFV *pBuf, BUFV_ENTRY *pEnt) {
  long level;

  level = OSDisableInterrupts();
  if (pBuf->pData_top == NULL) {
    pBuf->pData_top = pEnt;
    pBuf->pData_end = pEnt;
  } else {
    pBuf->pData_end->pData_next = pEnt;
    pBuf->pData_end = pEnt;
  }
  pEnt->pData_next = NULL;
  pBuf->nData++;
  OSRestoreInterrupts(level);
}

BUFV_ENTRY *HVQM4BufvGetData(BUFV *pBuf) {
  long level;
  BUFV_ENTRY *pEnt;

  level = OSDisableInterrupts();
  pEnt = pBuf->pData_top;
  if (pEnt != NULL) {
    if (pEnt->pData_next == NULL) {
      pBuf->pData_top = NULL;
      pBuf->pData_end = NULL;
    } else {
      pBuf->pData_top = pEnt->pData_next;
    }
    pEnt->pData_next = NULL;
    pBuf->nData--;
  }
  OSRestoreInterrupts(level);
  return pEnt;
}

BUFV_ENTRY *HVQM4BufvPeekData(BUFV *pBuf) {
  long level;
  BUFV_ENTRY *pEnt;

  level = OSDisableInterrupts();
  pEnt = pBuf->pData_top;
  OSRestoreInterrupts(level);
  return pEnt;
}

ulong HVQM4BufvDataNum(BUFV *pBuf) {
  ulong n;

  n = pBuf->nData;
  return n;
}
