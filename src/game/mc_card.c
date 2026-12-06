#include "re2.h"
#include "debug_print.h"
#include "gx_types.h"
#include "mc_card.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"

/* Memory card access (CARD API wrappers with retries and result states) and save-file icon/banner setup. */

typedef struct CARDFileInfo {
  long chan;
  long fileNo;
  long offset;
  long length;
  u16 iBlock;
  u16 __padding;
} CARDFileInfo;

#ifdef DOL
#pragma pool_data off
#endif

#pragma cplusplus on
extern "C" {
long Mc_flg[2];
long Mc_err[2];
#ifndef DOL
u32 Mc_sector_size[2];
u16 Mc_mem_size[2];
void *pMc_work[2];
u8 Mc_work_buf[2][0xA000] __attribute__((aligned(32)));
u16 Mc_encoding[2];
#endif
long Mc_file_no[2];
#ifndef DOL
long D_mc_card_58C8C[2];
CARDStat Mc_stat[2];
#endif
CARDFileInfo Mc_file_info[2];
}
#pragma cplusplus off

u16 Mc_encoding_ck(long chan);

#ifndef DOL
void Mc_callback0(long chan, long result) {
  if (Mc_flg[0] & MCF_OPEN) {
    Mc_err[0] = 0x18;
  } else if (Mc_flg[0] & MCF_MOUNTED) {
    Mc_err[0] = 0x17;
  } else {
    Mc_err[0] = 0x16;
  }
  Mc_flg[0] = 0;
}

void Mc_callback1(long chan, long result) {
  if (Mc_flg[1] & MCF_OPEN) {
    Mc_err[1] = 0x18;
  } else if (Mc_flg[1] & MCF_MOUNTED) {
    Mc_err[1] = 0x17;
  } else {
    Mc_err[1] = 0x16;
  }
  Mc_flg[1] = 0;
}

CARDCallback Mc_callback_tbl[2] = { Mc_callback0, Mc_callback1 };
void *pMc_tpl[4] = { 0 };

void Mc_init(void) {
  long i;

  for (i = 0; i < 2; i++) {
    Mc_sector_size[i] = 0;
    Mc_mem_size[i] = 0;
    Mc_flg[i] = 0;
    pMc_work[i] = Mc_work_buf[i];
    Mc_encoding[i] = 0xFFFF;
    Mc_file_no[i] = -1;
    D_mc_card_58C8C[i] = 0;
    Mc_err[i] = 0;
  }
}

long Mc_probe(long chan) {
  long ret;

  ret = CARDProbe(chan);
  if (ret == 1) {
    Mc_flg[chan] = MCF_INSERTED;
    Mc_err[chan] = 0;
  } else {
    Mc_flg[chan] = 0;
    Mc_err[chan] = 1;
  }
  return ret;
}

long Mc_probe_ck(long chan) {
  long ret;

  ret = CARDProbe(chan);
  if (ret == 1) {
    Mc_flg[chan] |= MCF_INSERTED;
    Mc_err[chan] = 0;
  } else {
    if (Mc_flg[chan] & MCF_MOUNTED) {
      Mc_unmount(chan);
    }
    Mc_flg[chan] = 0;
    Mc_err[chan] = 1;
  }
  return ret;
}

long Mc_insert_ck(long chan) {
  if (Mc_flg[chan] & MCF_INSERTED) {
    return 0;
  } else {
    return 1;
  }
}

long Mc_pull_ck(long chan) {
  if (Mc_insert_ck(chan)) {
    switch (Mc_get_error(chan)) {
    case 0x17:
    case 0x18:
      Mc_unmount(chan);
    }
    return 1;
  }
  return 0;
}

long Mc_mount_ck(long chan) {
  if (Mc_flg[chan] & MCF_MOUNTED) {
    return 0;
  } else {
    return 1;
  }
}

long Mc_broken_ck(long chan) {
  if ((Mc_flg[chan] & MCF_BROKEN) == 0) {
    return 0;
  } else {
    return 1;
  }
}

long Mc_get_error(long chan) {
  return Mc_err[chan];
}

u16 Mc_get_mem_size(long chan) {
  return Mc_mem_size[chan];
}

u32 Mc_get_sector_size(long chan) {
  return Mc_sector_size[chan];
}

u16 Mc_get_encoding(long chan) {
  return Mc_encoding[chan];
}

long Mc_mount(long chan) {
  long first;
  long retry;
  long ret;

  first = 1;
  retry = 0x7FFFFFFF;
  DEBUG_PRINT("mount work %x\n", pMc_work[chan]);
  if (pMc_work[chan] != 0) {
    do {
      if (first) {
        ret = CARDMountAsync(chan, pMc_work[chan], Mc_callback_tbl[chan], 0);
      } else {
        ret = CARDGetResultCode(chan);
      }
      retry--;
      switch (ret) {
      case 0:
        if (first) {
          retry = 0x7FFFFFFF;
          first = 0;
        } else {
          retry = 0;
          Mc_flg[chan] |= MCF_MOUNTED;
          Mc_encoding_ck(chan);
          Mc_size_ck(chan, 1);
          if (Mc_err[chan] != 0) {
            Mc_err[chan] = 8;
            break;
          }
          Mc_size_ck(chan, 0);
          if (Mc_err[chan] != 0) {
            if (Mc_err[chan] == 4) {
              Mc_err[chan] = 9;
            } else {
              Mc_err[chan] = 10;
            }
            break;
          }
        }
        Mc_err[chan] = 0;
        break;
      case -6:
        Mc_flg[chan] |= MCF_BROKEN;
      case -13:
        retry = 0;
        Mc_flg[chan] |= MCF_MOUNTED;
        Mc_size_ck(chan, 0);
        if (Mc_err[chan] != 0) {
          if (Mc_err[chan] == 4) {
            Mc_err[chan] = 11;
          } else {
            Mc_err[chan] = 12;
          }
          break;
        }
        Mc_err[chan] = 1;
        break;
      case -1:
        Mc_err[chan] = 2;
        break;
      case -5:
        Mc_flg[chan] |= MCF_BROKEN;
      case -128:
      case -4:
      default:
        retry = 0;
        Mc_flg[chan] &= ~MCF_MOUNTED;
        Mc_err[chan] = 1;
        break;
      }
    } while (retry != 0);
  } else {
    ret = 0;
    Mc_flg[chan] &= ~MCF_MOUNTED;
    Mc_err[chan] = 7;
  }
  return ret;
}

long Mc_size_ck(long chan, long mode) {
  long retry;
  long ret;

  retry = 0x7FFFFFFF;
  if (mode != 0) {
    do {
      retry--;
      ret = CARDGetMemSize(chan, &Mc_mem_size[chan]);
      switch (ret) {
      case 0:
        retry = 0;
        Mc_err[chan] = 0;
        break;
      case -1:
        Mc_err[chan] = 2;
        break;
      case -128:
      case -3:
      default:
        retry = 0;
        Mc_err[chan] = 3;
        break;
      }
    } while (retry != 0);
    return Mc_mem_size[chan];
  } else {
    do {
      retry--;
      ret = CARDGetSectorSize(chan, &Mc_sector_size[chan]);
      switch (ret) {
      case 0:
        retry = 0;
        if (Mc_sector_size[chan] != 0x2000) {
          Mc_err[chan] = 5;
        } else {
          Mc_err[chan] = 0;
        }
        break;
      case -1:
        Mc_err[chan] = 2;
        break;
      case -128:
      case -3:
      default:
        retry = 0;
        Mc_err[chan] = 4;
        break;
      }
    } while (retry != 0);
    return Mc_sector_size[chan];
  }
}

u16 Mc_encoding_ck(long chan) {
  long retry;
  long ret;

  retry = 0x7FFFFFFF;
  do {
    retry--;
    ret = CARDGetEncoding(chan, &Mc_encoding[chan]);
    switch (ret) {
    case 0:
      retry = 0;
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -128:
    case -3:
    default:
      retry = 0;
      Mc_encoding[chan] = 0xFFFF;
      Mc_err[chan] = 6;
      break;
    }
  } while (retry != 0);
  return Mc_encoding[chan];
}
#endif

#ifdef DOL
static inline
#endif
long Mc_unmount(long chan) {
  long retry;
  long ret;

  retry = 0x7FFFFFFF;
  if (Mc_flg[chan] & MCF_OPEN) {
    Mc_close(chan);
  }
  do {
    retry--;
    ret = CARDUnmount(chan);
    switch (ret) {
    case -3:
    case 0:
      retry = 0;
      Mc_flg[chan] &= ~MCF_MOUNTED;
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -128:
    case -2:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

void Mc_unmount_all(void) {
  long i;

  for (i = 0; i < 2; i++) {
    if (Mc_flg[i] & MCF_MOUNTED) {
      Mc_unmount(i);
    }
  }
}

#ifndef DOL
long Mc_format(long chan) {
  long retry;
  long ret;
  long first;

  first = 1;
  retry = 0x7FFFFFFF;
  do {
    if (first) {
      ret = CARDFormatAsync(chan, 0);
    } else {
      ret = CARDGetResultCode(chan);
    }
    retry--;
    switch (ret) {
    case 0:
      if (first) {
        retry = 0x7FFFFFFF;
        first = 0;
      } else {
        retry = 0;
        Mc_size_ck(chan, 1);
        if (Mc_err[chan] != 0) {
          Mc_err[chan] = 13;
          break;
        }
        Mc_size_ck(chan, 0);
        if (Mc_err[chan] != 0) {
          if (Mc_err[chan] == 4) {
            Mc_err[chan] = 14;
          } else {
            Mc_err[chan] = 15;
          }
          break;
        }
      }
      Mc_flg[chan] &= ~MCF_BROKEN;
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -5:
      Mc_flg[chan] |= MCF_BROKEN;
    case -128:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

long Mc_check(long chan) {
  long retry;
  long ret;
  long first;

  first = 1;
  retry = 0x7FFFFFFF;
  do {
    if (first) {
      ret = CARDCheckAsync(chan, 0);
    } else {
      ret = CARDGetResultCode(chan);
    }
    retry--;
    switch (ret) {
    case 0:
      if (first) {
        retry = 0x7FFFFFFF;
        first = 0;
      } else {
        retry = 0;
      }
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -6:
      Mc_flg[chan] |= MCF_BROKEN;
    case -128:
    case -13:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

long Mc_open(long chan, char *name) {
  long retry;
  long ret;

  retry = 0x7FFFFFFF;
  do {
    retry--;
    ret = CARDOpen(chan, name, &Mc_file_info[chan]);
    switch (ret) {
    case -4:
      retry = 0;
      Mc_err[chan] = 0x10;
      break;
    case 0:
      retry = 0;
      Mc_file_no[chan] = Mc_file_info[chan].fileNo;
      Mc_flg[chan] |= MCF_OPEN;
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -6:
      Mc_flg[chan] |= MCF_BROKEN;
    case -128:
    case -13:
    case -10:
    case -2:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

long Mc_space_ck(long chan, long nblocks) {
  long retry;
  long ret;
  u32 bytes;
  long files;

  retry = 0x7FFFFFFF;
  do {
    retry--;
    ret = CARDFreeBlocks(chan, (long *)&bytes, &files);
    switch (ret) {
    case 0:
      retry = 0;
      if (files <= 0) {
        Mc_flg[chan] |= MCF_NO_SPACE;
        Mc_err[chan] = 0x11;
      } else if (bytes < nblocks << 13) {
        Mc_flg[chan] |= MCF_NO_SPACE;
        Mc_err[chan] = 0x12;
      } else {
        Mc_err[chan] = 0;
      }
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -6:
      Mc_flg[chan] |= MCF_BROKEN;
    case -128:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

long Mc_create(long chan, char *name, long nblocks) {
  long retry;
  long ret;
  long first;

  first = 1;
  retry = 0x7FFFFFFF;
  do {
    if (first) {
      ret = CARDCreateAsync(chan, name, nblocks * Mc_sector_size[chan], &Mc_file_info[chan], 0);
    } else {
      ret = CARDGetResultCode(chan);
    }
    retry--;
    switch (ret) {
    case 0:
      if (first) {
        retry = 0x7FFFFFFF;
        first = 0;
      } else {
        retry = 0;
        Mc_file_no[chan] = Mc_file_info[chan].fileNo;
        Mc_flg[chan] |= MCF_OPEN;
      }
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -5:
      Mc_flg[chan] |= MCF_BROKEN;
    case -128:
    case -12:
    case -9:
    case -8:
    case -7:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}
#endif

long Mc_close(long chan) {
  long retry;
  long ret;

  retry = 0x7FFFFFFF;
  if ((Mc_flg[chan] & MCF_OPEN) == 0) {
    Mc_err[chan] = 0x13;
    return 0;
  }
  do {
    retry--;
    ret = CARDClose(&Mc_file_info[chan]);
    switch (ret) {
    case 0:
      retry = 0;
      Mc_file_no[chan] = -1;
      Mc_flg[chan] &= ~MCF_OPEN;
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -128:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

#ifndef DOL
long Mc_delete(long chan, char *name) {
  long retry;
  long ret;
  long first;

  first = 1;
  retry = 0x7FFFFFFF;
  do {
    if (first) {
      ret = CARDDeleteAsync(chan, name, 0);
    } else {
      ret = CARDGetResultCode(chan);
    }
    retry--;
    switch (ret) {
    case 0:
      if (first) {
        retry = 0x7FFFFFFF;
        first = 0;
      } else {
        retry = 0;
      }
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -128:
    case -10:
    case -4:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

long Mc_read(long chan, void *buf, long len, long offset, long flag) {
  long retry;
  long ret;
  long first;

  first = 1;
  retry = 0x7FFFFFFF;
  if ((u32)buf & 0x1F) {
    Mc_err[chan] = 0x14;
    return 0;
  }
  len *= Mc_sector_size[chan];
  offset *= Mc_sector_size[chan];
  do {
    if ((flag & 1) || first == 0) {
      ret = CARDGetResultCode(chan);
    } else {
      ret = CARDReadAsync(&Mc_file_info[chan], buf, len, offset, 0);
    }
    retry--;
    switch (ret) {
    case 0:
      if (first && (flag & 1) == 0 && (flag & 2)) {
        retry = 0x7FFFFFFF;
        first = 0;
      } else {
        retry = 0;
      }
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      if ((flag & 2) == 0) {
        retry = 0;
      }
      break;
    case -5:
      Mc_flg[chan] |= MCF_BROKEN;
    case -128:
    case -14:
    case -11:
    case -10:
    case -4:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

long Mc_write(long chan, void *buf, long len, long offset, long flag) {
  long retry;
  long ret;
  long first;

  first = 1;
  retry = 0x7FFFFFFF;
  if ((u32)buf & 0x1F) {
    Mc_err[chan] = 0x14;
    return 0;
  }
  len *= Mc_sector_size[chan];
  offset *= Mc_sector_size[chan];
  do {
    if ((flag & 1) || first == 0) {
      ret = CARDGetResultCode(chan);
    } else {
      ret = CARDWriteAsync(&Mc_file_info[chan], buf, len, offset, 0);
    }
    retry--;
    switch (ret) {
    case 0:
      if (first && (flag & 1) == 0 && (flag & 2)) {
        retry = 0x7FFFFFFF;
        first = 0;
      } else {
        retry = 0;
      }
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      if ((flag & 2) == 0) {
        retry = 0;
      }
      break;
    case -5:
      Mc_flg[chan] |= MCF_BROKEN;
    case -128:
    case -14:
    case -11:
    case -10:
    case -4:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

long Mc_get_status(long chan) {
  long retry;
  long ret;

  retry = 0x7FFFFFFF;
  if ((Mc_flg[chan] & MCF_OPEN) == 0 || Mc_file_no[chan] == -1) {
    Mc_err[chan] = 0x15;
    return 0;
  }
  do {
    retry--;
    ret = CARDGetStatus(chan, Mc_file_no[chan], &Mc_stat[chan]);
    switch (ret) {
    case 0:
      retry = 0;
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -128:
    case -10:
    case -4:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

long Mc_set_status(long chan) {
  long retry;
  long ret;
  long first;

  first = 1;
  retry = 0x7FFFFFFF;
  do {
    if (first) {
      ret = CARDSetStatusAsync(chan, Mc_file_no[chan], &Mc_stat[chan], 0);
    } else {
      ret = CARDGetResultCode(chan);
    }
    retry--;
    switch (ret) {
    case 0:
      if (first) {
        retry = 0x7FFFFFFF;
        first = 0;
      } else {
        retry = 0;
      }
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -128:
    case -10:
    case -4:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}
#endif

#define CARDSetBannerFormat(stat, f) ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~3) | (f)))
#define CARDSetIconAnim(stat, f) ((stat)->bannerFormat = (u8)(((stat)->bannerFormat & ~4) | (f)))
#define CARDSetIconFormat(stat, n, f) ((stat)->iconFormat = (u16)(((stat)->iconFormat & ~(3 << (2 * (n)))) | ((f) << (2 * (n)))))
#define CARDSetIconSpeed(stat, n, f) ((stat)->iconSpeed = (u16)(((stat)->iconSpeed & ~(3 << (2 * (n)))) | ((f) << (2 * (n)))))

#ifndef DOL
void Mc_set_icon(CARDStat *stat, MC_INFO *info) {
  long i;

  stat->commentAddr = 0;
  stat->iconAddr = 0x1C0;
  if (info->banner != 0) {
    if (info->bannerTlut != 0) {
      CARDSetBannerFormat(stat, 1);
    } else {
      CARDSetBannerFormat(stat, 2);
    }
  } else {
    CARDSetBannerFormat(stat, 0);
  }
  if (info->flags & 0x10000) {
    CARDSetIconAnim(stat, 4);
  } else {
    CARDSetIconAnim(stat, 0);
  }
  for (i = 0; i < info->nIcons; i++) {
    if (info->iconTlut != 0) {
      CARDSetIconFormat(stat, i, 1);
    } else {
      CARDSetIconFormat(stat, i, 2);
    }
    switch ((info->flags >> (i * 2)) & 3) {
    default:
      CARDSetIconSpeed(stat, i, 1);
      break;
    case 2:
      CARDSetIconSpeed(stat, i, 2);
      break;
    case 3:
      CARDSetIconSpeed(stat, i, 3);
      break;
    }
  }
  if (i != 8) {
    CARDSetIconSpeed(stat, i, 0);
  }
}

long Mc_head_make(MC_INFO *info, void *buf, long size, ulong flags) {
  u8 *p;
  long i;
  long len;

  len = 0x1C0;
  if (info->banner != 0) {
    if (info->bannerTlut != 0) {
      len += 0xE00;
    } else {
      len += 0x1800;
    }
  }
  if (info->iconTlut != 0) {
    len += info->nIcons * 0x400 + 0x200;
  } else {
    len += info->nIcons * 0x800;
  }
  if (len > size) {
    return len - size;
  }
  if (flags == 0) {
    if (info->flags == 0) {
      return 1;
    }
  } else {
    info->flags = flags;
  }
  p = buf;
  memcpy(p, info, 0x140);
  p += 0x1C0;
  if (info->banner != 0) {
    if (info->bannerTlut != 0) {
      memcpy(p, info->banner, 0xC00);
      p += 0xC00;
      memcpy(p, info->bannerTlut, 0x200);
      p += 0x200;
    } else {
      memcpy(p, info->banner, 0x1800);
      p += 0x1800;
    }
  }
  if (info->iconTlut != 0) {
    for (i = 0; i < info->nIcons; i++) {
      memcpy(p, info->icon[i], 0x400);
      p += 0x400;
    }
    memcpy(p, info->iconTlut, 0x200);
  } else {
    for (i = 0; i < info->nIcons; i++) {
      memcpy(p, info->icon[i], 0x800);
      p += 0x800;
    }
  }
  return 0;
}

long Mc_stat_icon_set(long chan, MC_INFO *info) {
  Mc_set_icon((CARDStat *)&Mc_stat[chan], info);
  return 0;
}

long Mc_free_space(long chan, long *bytes, long *files) {
  long retry;
  long ret;

  retry = 0x7FFFFFFF;
  do {
    retry--;
    ret = CARDFreeBlocks(chan, bytes, files);
    switch (ret) {
    case 0:
      retry = 0;
      Mc_err[chan] = 0;
      break;
    case -1:
      Mc_err[chan] = 2;
      break;
    case -6:
      Mc_flg[chan] |= MCF_BROKEN;
    case -128:
    case -3:
    default:
      retry = 0;
      Mc_err[chan] = 1;
      break;
    }
  } while (retry != 0);
  return ret;
}

ulong Mc_head_blocks(ulong flags) {
  ulong len;

  len = 0x1C0;
  switch (flags & 3) {
  default:
    len = len;
    break;
  case 1:
    len += 0x1800;
    break;
  case 2:
    len += 0xC00;
    len += 0x200;
    break;
  case 3:
    len += 0xC00;
    len += 0x200;
    break;
  }
  switch (flags & 0xF0) {
  default:
    len += 0x800;
    break;
  case 0x10:
    len += 0x2000;
    len += 0x200;
    break;
  case 0x20:
    len += 0x400;
    len += 0x200;
    break;
  }
  return (len + 0x1FFF) >> 13;
}
#endif

extern void *pMc_tpl[4];

#pragma push
#pragma pool_data off
#pragma push
#pragma pool_data off
#ifndef DOL
long Mc_icon_load(MC_INFO *info, ulong flags) {
  long no;
  TEXDescriptor *pD;
  ulong i;
  long ret;

  no = 2;
  switch (flags & 3) {
  default:
    info->banner = 0;
    info->bannerTlut = 0;
    break;
  case 1:
    Mc_tpl_load("/common/icon/gamecube.tpl", no);
    if (pMc_tpl[no] == 0) {
      return 0;
    }
    pD = TEXGet(pMc_tpl[no], 0);
    if (pD == 0) {
      return 0;
    }
    info->banner = pD->textureHeader->data;
    info->bannerTlut = 0;
    break;
  case 2:
    Mc_tpl_load("/common/icon/bannerc.tpl", no);
    if (pMc_tpl[no] == 0) {
      return 0;
    }
    pD = TEXGet(pMc_tpl[no], 0);
    if (pD == 0) {
      return 0;
    }
    info->banner = pD->textureHeader->data;
    info->bannerTlut = pD->CLUTHeader->data;
    break;
  case 3:
    Mc_tpl_load("/common/icon/banner.tpl", no);
    if (pMc_tpl[no] == 0) {
      return 0;
    }
    pD = TEXGet(pMc_tpl[no], 0);
    if (pD == 0) {
      return 0;
    }
    info->banner = pD->textureHeader->data;
    info->bannerTlut = pD->CLUTHeader->data;
    break;
  }
  no = 3;
  switch (flags & 0xF0) {
  default:
    Mc_tpl_load("/common/icon/testicon.tpl", no);
    if (pMc_tpl[no] == 0) {
      return 0;
    }
    info->nIcons = 1;
    pD = TEXGet(pMc_tpl[no], 0);
    if (pD == 0) {
      return 0;
    }
    info->icon[0] = pD->textureHeader->data;
    info->iconTlut = 0;
    ret = 3;
    break;
  case 0x10:
    Mc_tpl_load("/common/icon/icon.tpl", no);
    if (pMc_tpl[no] == 0) {
      return 0;
    }
    info->nIcons = 8;
    for (i = 0; i < info->nIcons; i++) {
      pD = TEXGet(pMc_tpl[no], i);
      if (pD == 0) {
        return 0;
      }
      info->icon[i] = pD->textureHeader->data;
    }
    info->iconTlut = pD->CLUTHeader->data;
    ret = 0xAAAA;
    break;
  case 0x20:
    Mc_tpl_load("/common/icon/icon1.tpl", no);
    if (pMc_tpl[no] == 0) {
      return 0;
    }
    info->nIcons = 1;
    for (i = 0; i < info->nIcons; i++) {
      pD = TEXGet(pMc_tpl[no], i);
      if (pD == 0) {
        return 0;
      }
      info->icon[i] = pD->textureHeader->data;
    }
    info->iconTlut = pD->CLUTHeader->data;
    ret = 2;
    break;
  }
  info->flags = ret;
  return ret;
}

long Mc_save_icon_load(MC_INFO *info, long flags) {
  long no;
  TEXDescriptor *pD;
  long i;
  long ret;

  DEBUG_PRINT("icon flags %x\n", flags);
  info->banner = 0;
  info->bannerTlut = 0;
  no = 0;
  Mc_tpl_load("/common/icon/banner.tpl", 0);
  if (pMc_tpl[no] == 0) {
    return 0;
  }
  pD = TEXGet(pMc_tpl[no], 0);
  if (pD == 0) {
    return 0;
  }
  info->banner = pD->textureHeader->data;
  info->bannerTlut = pD->CLUTHeader->data;
  no = 1;
  if ((flags & 0x10) == 0) {
    switch (flags & 0xF) {
#ifdef CLAIRE
    case 5:
      Mc_tpl_load("/common/icon/sicon5.tpl", no);
      break;
    case 4:
      Mc_tpl_load("/common/icon/sicon4.tpl", no);
      break;
    case 3:
      Mc_tpl_load("/common/icon/sicon2.tpl", no);
      break;
    case 2:
      Mc_tpl_load("/common/icon/sicon0.tpl", no);
      break;
    case 1:
      Mc_tpl_load("/common/icon/sicon3.tpl", no);
      break;
    case 0:
      Mc_tpl_load("/common/icon/sicon1.tpl", no);
      break;
#else
    case 5:
      Mc_tpl_load("/common/icon/sicon5.tpl", no);
      break;
    case 4:
      Mc_tpl_load("/common/icon/sicon4.tpl", no);
      break;
    case 3:
      Mc_tpl_load("/common/icon/sicon3.tpl", no);
      break;
    case 2:
      Mc_tpl_load("/common/icon/sicon1.tpl", no);
      break;
    case 1:
      Mc_tpl_load("/common/icon/sicon2.tpl", no);
      break;
    case 0:
      Mc_tpl_load("/common/icon/sicon0.tpl", no);
      break;
#endif
    }
  } else {
    switch (flags & 0xF) {
#ifdef CLAIRE
    case 5:
      Mc_tpl_load("/common/icon/icon5.tpl", no);
      break;
    case 4:
      Mc_tpl_load("/common/icon/icon4.tpl", no);
      break;
    case 3:
      Mc_tpl_load("/common/icon/icon2.tpl", no);
      break;
    case 2:
      Mc_tpl_load("/common/icon/icon0.tpl", no);
      break;
    case 1:
      Mc_tpl_load("/common/icon/icon3.tpl", no);
      break;
    case 0:
      Mc_tpl_load("/common/icon/icon1.tpl", no);
      break;
#else
    case 5:
      Mc_tpl_load("/common/icon/icon5.tpl", no);
      break;
    case 4:
      Mc_tpl_load("/common/icon/icon4.tpl", no);
      break;
    case 3:
      Mc_tpl_load("/common/icon/icon3.tpl", no);
      break;
    case 2:
      Mc_tpl_load("/common/icon/icon1.tpl", no);
      break;
    case 1:
      Mc_tpl_load("/common/icon/icon2.tpl", no);
      break;
    case 0:
      Mc_tpl_load("/common/icon/icon0.tpl", no);
      break;
#endif
    }
  }
  if (pMc_tpl[no] == 0) {
    return 0;
  }
  info->nIcons = 1;
  for (i = 0; i < info->nIcons; i++) {
    pD = TEXGet(pMc_tpl[no], i);
    if (pD == 0) {
      return 0;
    }
    info->icon[i] = pD->textureHeader->data;
  }
  info->iconTlut = pD->CLUTHeader->data;
  ret = 1;
  info->flags = ret;
  return ret;
}
#endif
#pragma pop
#pragma pop
