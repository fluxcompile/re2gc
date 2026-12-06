#include "re2.h"
#include "debug_print.h"
#include "gx_func.h"
#include "gx_types.h"
#include "heap.h"
#include "mc_card.h"
#include "os_func.h"
#include "sound.h"

/* Memory card result codes and texture palette (TPL) loading. */

extern TEXPalette *pMc_tpl[4];

void Mc_tpl_load(char *name, long no) {
  if (no < 4 && pMc_tpl[no] == 0) {
    TEXGetPalette(&pMc_tpl[no], name);
  }
}

void Mc_tpl_free(void) {
  long i;

  for (i = 0; i < 4; i++) {
    TEXReleasePalette(&pMc_tpl[i], i);
  }
}

ulong Mc_sum(void *p, ulong n) {
  uchar *q = p;
  ulong i;
  ulong sum;

  sum = 0;
  for (i = 0; i < n; i++, q++) {
    sum += *q;
  }
  return sum;
}

long Mc_main_probe(long chan) {
  if (Mc_probe(chan) == 1) {
    return 0;
  } else {
    return 1;
  }
}

long Mc_main_probe_ck(long chan) {
  if (Mc_probe_ck(chan) == 1) {
    return 0;
  } else {
    return 1;
  }
}

long Mc_main_mount(long chan) {
  long ret;
  long i;

  if (Mc_insert_ck(chan) != 0) {
    return 0x42;
  }
  ret = Mc_mount(chan);
  switch (Mc_get_error(chan)) {
  case 0:
    ret = 0;
    break;
  default:
    if (Mc_mount_ck(chan) != 0) {
      switch (ret) {
      default:
        ret = 0x42;
        break;
      case -2:
        ret = 0x45;
        break;
      case -5:
        ret = 0x46;
        break;
      }
    } else {
      switch (ret) {
      default:
        ret = 0x2e;
        break;
      case -13:
        ret = 0x44;
        break;
      }
    }
    break;
  case 7:
    ret = 0x42;
    break;
  case 8:
    for (i = 0; i < 10; i++) {
      if (Mc_size_ck(chan, 1) == 0) {
        break;
      }
    }
    if (i == 10) {
      ret = 0x42;
      break;
    }
  case 9:
  case 11:
    for (i = 0; i < 10; i++) {
      if (Mc_size_ck(chan, 0) == 0) {
        break;
      }
    }
    if (i == 10) {
      ret = 0x42;
      break;
    }
    ret = 0;
    break;
  case 10:
  case 12:
    ret = 0x48;
    break;
  }
  return ret;
}

long Mc_main_format(long chan) {
  long ret;
  long i;

  if (Mc_mount_ck(chan) != 0) {
    return 0x42;
  }
  ret = Mc_format(chan);
  switch (Mc_get_error(chan)) {
  case 0:
    ret = 0;
    break;
  case 1:
  default:
    switch (ret) {
    default:
      ret = 0x42;
      break;
    case -5:
      ret = 0x46;
      break;
    }
    break;
  case 13:
    for (i = 0; i < 10; i++) {
      if (Mc_size_ck(chan, 1) == 0) {
        break;
      }
    }
    if (i == 10) {
      ret = 0x42;
      break;
    }
  case 14:
    for (i = 0; i < 10; i++) {
      if (Mc_size_ck(chan, 0) == 0) {
        break;
      }
    }
    if (i == 10) {
      ret = 0x42;
      break;
    }
    ret = 0;
    break;
  case 15:
    ret = 0x48;
    break;
  }
  return ret;
}

long Mc_main_check(long chan) {
  long ret;

  ret = Mc_check(chan);
  switch (Mc_get_error(chan)) {
  case 0:
    ret = 0;
    break;
  case 1:
  default:
    switch (ret) {
    case -3:
      ret = 0x42;
      break;
    case -128:
    case -6:
    default:
      ret = 0x43;
      break;
    case -13:
      ret = 0x44;
      break;
    }
    break;
  }
  return ret;
}

long Mc_main_open(long chan, char *name, long blocks) {
  long ret;

  ret = Mc_open(chan, name, blocks);
  switch (Mc_get_error(chan)) {
  case 0:
    ret = 0;
    break;
  case 16:
    ret = 0x23;
    break;
  case 1:
  default:
    switch (ret) {
    case -128:
    case -10:
    case -3:
    default:
      ret = 0x42;
      break;
    case -6:
      ret = 0x43;
      break;
    case -13:
      ret = 0x44;
      break;
    }
    break;
  }
  return ret;
}

long Mc_main_create(long chan, char *name, long blocks) {
  long ret;

  ret = Mc_create(chan, name, blocks);
  switch (Mc_get_error(chan)) {
  case 0:
    ret = 0;
    break;
  case 1:
  default:
    switch (ret) {
    case -128:
    case -12:
    case -6:
    case -3:
    default:
      ret = 0x42;
      break;
    case -8:
      ret = 0x38;
      break;
    case -9:
      ret = 0x3a;
      break;
    case -5:
      ret = 0x46;
      break;
    }
    break;
  }
  return ret;
}

long Mc_main_read(long chan, long a, long b, long c) {
  long res;
  long ret;

  res = Mc_read(chan, (void *)a, b, c, 0);
  ret = res;
  switch (Mc_get_error(chan)) {
  case 0:
    ret = 0;
    break;
  case 2:
    ret = 0x16;
    break;
  case 1:
  default:
    switch (ret) {
    case -128:
    case -14:
    case -11:
    case -10:
    case -4:
    case -3:
    default:
      ret = 0x1a;
      break;
    case -5:
      ret = 0x46;
      break;
    }
    break;
  }
  return ret;
}

long Mc_main_read_wait(long chan, long a, long b, long c) {
  long res;
  long ret;

  res = Mc_read(chan, (void *)a, b, c, 1);
  ret = res;
  switch (Mc_get_error(chan)) {
  case 0:
    ret = 0;
    break;
  case 2:
    ret = 0x16;
    break;
  case 1:
  default:
    switch (ret) {
    case -128:
    case -14:
    case -11:
    case -10:
    case -4:
    case -3:
    default:
      ret = 0x1a;
      break;
    case -5:
      ret = 0x46;
      break;
    }
    break;
  }
  return ret;
}

long Mc_main_write(long chan, long a, long b, long c) {
  long res;
  long ret;

  res = Mc_write(chan, (void *)a, b, c, 0);
  ret = res;
  switch (Mc_get_error(chan)) {
  case 0:
    ret = 0;
    break;
  case 2:
    ret = 0x16;
    break;
  case 1:
  default:
    switch (ret) {
    case -128:
    case -14:
    case -11:
    case -10:
    case -4:
    case -3:
    default:
      ret = 0x1f;
      break;
    case -5:
      ret = 0x46;
      break;
    }
    break;
  }
  return ret;
}

long Mc_main_write_wait(long chan, long a, long b, long c) {
  long res;
  long ret;

  res = Mc_write(chan, (void *)a, b, c, 1);
  ret = res;
  switch (Mc_get_error(chan)) {
  case 0:
    ret = 0;
    break;
  case 2:
    ret = 0x16;
    break;
  case 1:
  default:
    switch (ret) {
    case -128:
    case -14:
    case -11:
    case -10:
    case -4:
    case -3:
    default:
      ret = 0x1f;
      break;
    case -5:
      ret = 0x46;
      break;
    }
    break;
  }
  return ret;
}

static inline void UnpackTexPalette(TEXPalette *pal) {
  u16 i;

  if (pal->versionNumber != 2142000) {
    OSPanic("mc_main.c", 830, "invalid version number for texture palette");
  }
  pal->descriptorArray = (TEXDescriptor *)((u32)pal->descriptorArray + (u32)pal);
  for (i = 0; i < pal->numDescriptors; i++) {
    if (pal->descriptorArray[i].textureHeader) {
      pal->descriptorArray[i].textureHeader =
        (TEXHeader *)((u32)pal->descriptorArray[i].textureHeader + (u32)pal);
      if (!pal->descriptorArray[i].textureHeader->unpacked) {
        pal->descriptorArray[i].textureHeader->data =
          (char *)((u32)pal->descriptorArray[i].textureHeader->data + (u32)pal);
        pal->descriptorArray[i].textureHeader->unpacked = 1;
      }
    }
    if (pal->descriptorArray[i].CLUTHeader) {
      pal->descriptorArray[i].CLUTHeader =
        (CLUTHeader *)((u32)pal->descriptorArray[i].CLUTHeader + (u32)pal);
      if (!pal->descriptorArray[i].CLUTHeader->unpacked) {
        pal->descriptorArray[i].CLUTHeader->data =
          (char *)((u32)pal->descriptorArray[i].CLUTHeader->data + (u32)pal);
        pal->descriptorArray[i].CLUTHeader->unpacked = 1;
      }
    }
  }
}

void TEXGetPalette(TEXPalette **pal, char *name) {
  TEXPalette *buf;

  Dvd_load_alloc(name, (void **)&buf);
  *pal = buf;
  if (*pal) {
    UnpackTexPalette(*pal);
  }
}

TEXDescriptor *TEXGet(TEXPalette *pal, u32 id) {
  return &pal->descriptorArray[id];
}

void TEXReleasePalette(TEXPalette **pal, long id) {
  if (*pal) {
    Sys_heap_free(&Sys_heap, *pal);
    *pal = 0;
  }
}

void TEXGetGXTexObjFromPalette(TEXPalette *pal, GXTexObj *to, u32 id) {
  TEXDescriptor *tdp;
  GXBool mipMap;

  tdp = TEXGet(pal, id);
  if (tdp->textureHeader->minLOD == tdp->textureHeader->maxLOD) {
    mipMap = 0;
  } else {
    mipMap = 1;
  }
  DEBUG_PRINT("format %d %d, mipmap %d\n", tdp->textureHeader->format, tdp->textureHeader->format, mipMap);
  GXInitTexObj(to, tdp->textureHeader->data, tdp->textureHeader->width, tdp->textureHeader->height,
               tdp->textureHeader->format, tdp->textureHeader->wrapS, tdp->textureHeader->wrapT, mipMap);
  GXInitTexObjLOD(to, tdp->textureHeader->minFilter, tdp->textureHeader->magFilter, tdp->textureHeader->minLOD,
                  tdp->textureHeader->maxLOD, tdp->textureHeader->LODBias, 0, tdp->textureHeader->edgeLODEnable,
                  0);
}
