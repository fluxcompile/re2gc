#ifndef TRK_TYPES_H
#define TRK_TYPES_H

/* Stand-in for the reference decomp's project-wide types.h: only what MetroTRK uses. */
/* MetroTRK was built with MSL's size_t (unsigned long); the SDK libc's stddef.h has unsigned
 * int, which changes code generation in msgbuf.c. Take its place. */
#ifndef _STDDEF_H_
#define _STDDEF_H_
#define offsetof(type, member) ((size_t) & (((type*)0)->member))
typedef unsigned long size_t;
#ifndef NULL
#define NULL 0L
#endif
#endif

#include <dolphin/types.h>

typedef unsigned int uint;

typedef volatile u8 vu8;
typedef volatile u16 vu16;
typedef volatile u32 vu32;
typedef volatile s32 vs32;

#define ARRAY_COUNT(arr) (int)(sizeof(arr) / sizeof(arr[0]))

#endif
