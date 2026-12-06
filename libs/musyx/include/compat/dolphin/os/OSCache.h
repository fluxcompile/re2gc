#ifndef _DOLPHIN_OSCACHE_H
#define _DOLPHIN_OSCACHE_H
#include <dolphin/types.h>
void DCFlushRange(void *addr, u32 nBytes);
void DCFlushRangeNoSync(void *addr, u32 nBytes);
void DCStoreRange(void *addr, u32 nBytes);
void DCStoreRangeNoSync(void *addr, u32 nBytes);
void DCInvalidateRange(void *addr, u32 nBytes);
#endif
