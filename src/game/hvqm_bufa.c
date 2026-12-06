#include "re2.h"
#include "hvqm.h"
#include "os_func.h"

/* HVQM4 movie audio buffer pool. */

BUFA *HVQM4BufaAlloc(ulong size, ulong n) {
  ulong total;
  BUFA *pBuf;
  BUFA_ENTRY *pEnt;
  uchar *pData;
  ulong i;

  total = ((size + 0x3f) & ~0x3f) * n + 0x40;
  total += (n * 16 + 0x1f) & ~0x1f;
  total += 0x20;
  pBuf = HVQM4Alloc((total + 0x1f) & ~0x1f);
  if (pBuf == NULL) {
    OSReport("HVQM4 bufa alloc error !\n");
    return 0;
  }
  pEnt = (BUFA_ENTRY *)((uchar *)pBuf + 0x20);
  pData = (uchar *)pEnt + ((n * 16 + 0x1f) & ~0x1f);
  pData = (uchar *)(((ulong)pData + 0x3f) & ~0x3f);
  for (i = 0; i < n; i++) {
    if (i == n - 1) {
      pEnt[i].pNext = NULL;
    } else {
      pEnt[i].pNext = &pEnt[i + 1];
    }
    pEnt[i].pData_next = NULL;
    pEnt[i].Size = 0;
    pEnt[i].pBuf = pData;
    pData += size;
    pData = (uchar *)(((ulong)pData + 0x3f) & ~0x3f);
  }
  pBuf->pFree_top = pEnt;
  pBuf->pFree_end = &pEnt[n - 1];
  pBuf->pData_top = NULL;
  pBuf->pData_end = NULL;
  pBuf->nData = 0;
  return pBuf;
}

long HVQM4BufaFree(BUFA *pBuf) {
  HVQM4Free(pBuf);
  return 1;
}

void HVQM4BufaPutFree(BUFA *pBuf, BUFA_ENTRY *pEnt) {
  long level;

  level = OSDisableInterrupts();
  if (pBuf->pFree_top == NULL) {
    pBuf->pFree_top = pEnt;
    pBuf->pFree_end = pEnt;
  } else {
    pBuf->pFree_end->pNext = pEnt;
    pBuf->pFree_end = pEnt;
  }
  pEnt->pNext = NULL;
  OSRestoreInterrupts(level);
}

BUFA_ENTRY *HVQM4BufaGetFree(BUFA *pBuf) {
  long level;
  BUFA_ENTRY *pEnt;

  level = OSDisableInterrupts();
  pEnt = pBuf->pFree_top;
  if (pEnt != NULL) {
    if (pEnt->pNext == NULL) {
      pBuf->pFree_top = NULL;
      pBuf->pFree_end = NULL;
    } else {
      pBuf->pFree_top = pEnt->pNext;
    }
    pEnt->pNext = NULL;
  }
  OSRestoreInterrupts(level);
  return pEnt;
}

void HVQM4BufaPutData(BUFA *pBuf, BUFA_ENTRY *pEnt) {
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

BUFA_ENTRY *HVQM4BufaGetData(BUFA *pBuf) {
  long level;
  BUFA_ENTRY *pEnt;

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

BUFA_ENTRY *HVQM4BufaPeekData(BUFA *pBuf) {
  long level;
  BUFA_ENTRY *pEnt;

  level = OSDisableInterrupts();
  pEnt = pBuf->pData_top;
  OSRestoreInterrupts(level);
  return pEnt;
}

ulong HVQM4BufaDataNum(BUFA *pBuf) {
  ulong n;

  n = pBuf->nData;
  return n;
}
