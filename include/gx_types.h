#ifndef GX_TYPES_H
#define GX_TYPES_H

/* SDK graphics types, and the library's video and vertex types. */

#include "types.h"

typedef u8 GXBool;

typedef float Mtx[3][4];
typedef float Mtx44[4][4];

typedef struct Vec {
  float x, y, z;
} Vec;

typedef struct GXColor {
  uchar r, g, b, a;
} GXColor;

typedef struct GXTexObj {
  ulong dummy[8];
} GXTexObj;

typedef struct GXTlutObj {
  ulong dummy[3];
} GXTlutObj;

typedef struct GXRenderModeObj {
  long viTVmode;          /* 0x00 */
  ushort fbWidth;         /* 0x04 */
  ushort efbHeight;       /* 0x06 */
  ushort xfbHeight;       /* 0x08 */
  ushort viXOrigin;       /* 0x0A */
  ushort viYOrigin;       /* 0x0C */
  ushort viWidth;         /* 0x0E */
  ushort viHeight;        /* 0x10 */
  long xFBmode;           /* 0x14 */
  uchar field_rendering;  /* 0x18 */
  uchar aa;               /* 0x19 */
  uchar sample_pattern[12][2]; /* 0x1A */
  uchar vfilter[7];       /* 0x32 */
} GXRenderModeObj;

/* The write gather pipe: anything stored here goes to the graphics FIFO. */
typedef union PPCWGPipe {
  uchar u8;
  ushort u16;
  ulong u32;
  signed char s8;
  short s16;
  long s32;
  float f32;
} PPCWGPipe;

#define GXWGFifo (*(volatile PPCWGPipe *)0xCC008000)

/* HSD_VIData */
typedef struct VI_DATA {
  GXRenderModeObj rmode;  /* 0x00 */
  long black;             /* 0x3C */
  uchar vf;               /* 0x40 */
  long gamma;             /* 0x44 */
  GXColor clear_clr;      /* 0x48 */
  ulong clear_z;          /* 0x4C */
  uchar update_clr;       /* 0x50 */
} VI_DATA;

/* A vertex format entry. The list ends with attr 0xFF. */
typedef struct VTX_DESC {
  long attr;              /* 0x00 */
  long type;              /* 0x04 */
  long cnt;               /* 0x08 */
  long comp;              /* 0x0C */
  uchar frac;             /* 0x10 */
  ushort stride;          /* 0x12 */
  void *array;            /* 0x14 */
} VTX_DESC;

/* Texture palette file (.tpl). */
typedef struct TEXHeader {
  ushort height;          /* 0x00 */
  ushort width;           /* 0x02 */
  ulong format;           /* 0x04 */
  char *data;             /* 0x08 */
  long wrapS;             /* 0x0C */
  long wrapT;             /* 0x10 */
  long minFilter;         /* 0x14 */
  long magFilter;         /* 0x18 */
  float LODBias;          /* 0x1C */
  uchar edgeLODEnable;    /* 0x20 */
  uchar minLOD;           /* 0x21 */
  uchar maxLOD;           /* 0x22 */
  uchar unpacked;         /* 0x23 */
} TEXHeader;

typedef struct CLUTHeader {
  ushort numEntries;      /* 0x00 */
  uchar unpacked;         /* 0x02 */
  uchar pad8;             /* 0x03 */
  long format;            /* 0x04 */
  char *data;             /* 0x08 */
} CLUTHeader;

typedef struct TEXDescriptor {
  TEXHeader *textureHeader; /* 0x00 */
  CLUTHeader *CLUTHeader; /* 0x04 */
} TEXDescriptor;

typedef struct TEXPalette {
  ulong versionNumber;    /* 0x00 */
  ulong numDescriptors;   /* 0x04 */
  TEXDescriptor *descriptorArray; /* 0x08 */
} TEXPalette;

#endif
