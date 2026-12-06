#include "re2.h"
#include "hvqm.h"
#include "os_func.h"

/* Movie memory hooks: alloc/free through replaceable function pointers. */

extern long __OSCurrHeap;

void *HVQM4DefaultAlloc(ulong size) {
  return OSAllocFromHeap(__OSCurrHeap, size);
}

void HVQM4DefaultFree(void *p) {
  OSFreeToHeap(__OSCurrHeap, p);
}

void *(*HVQM4AllocFunc)(ulong size) = HVQM4DefaultAlloc;
void (*HVQM4FreeFunc)(void *p) = HVQM4DefaultFree;

void *HVQM4Alloc(ulong size) {
  return HVQM4AllocFunc(size);
}

void HVQM4Free(void *p) {
  HVQM4FreeFunc(p);
}

void HVQM4SetAllocFunc(void *(*func)(ulong size)) {
  HVQM4AllocFunc = func;
}

void HVQM4SetFreeFunc(void (*func)(void *p)) {
  HVQM4FreeFunc = func;
}
