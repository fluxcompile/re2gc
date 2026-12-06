#ifndef MC_CARD_H
#define MC_CARD_H

/* Memory card file header. */

#include "types.h"
#include "gx_types.h"

/* Mc_flg */
#define MCF_INSERTED 0x1
#define MCF_MOUNTED 0x2
#define MCF_OPEN 0x4
#define MCF_NO_SPACE 0x8
#define MCF_BROKEN 0x10

typedef struct MC_INFO {
  char Title[32];         /* 0x000 */
  char Comment[32];       /* 0x020 */
  char Text[0x100];       /* 0x040 */
  long nIcons;            /* 0x140 */
  ulong flags;            /* 0x144 */
  void *banner;           /* 0x148 */
  void *bannerTlut;       /* 0x14C */
  void *icon[8];          /* 0x150 */
  void *iconTlut;         /* 0x170 */
} MC_INFO;

/* mc_card.c */
void Mc_init();
long Mc_probe(long chan);
long Mc_probe_ck(long chan);
long Mc_insert_ck(long chan);
long Mc_pull_ck(long chan);
long Mc_mount_ck(long chan);
long Mc_broken_ck(long chan);
long Mc_get_error(long chan);
u16 Mc_get_mem_size(long chan);
u32 Mc_get_sector_size(long chan);
long Mc_mount(long chan);
long Mc_size_ck(long chan, long mode);
void Mc_unmount_all(void);
long Mc_format(long chan);
long Mc_check(long chan);
long Mc_open();
long Mc_space_ck(long chan, long nblocks);
long Mc_create(long chan, char *name, long nblocks);
long Mc_close(long chan);
long Mc_delete(long chan, char *name);
long Mc_read(long chan, void *buf, long len, long offset, long flag);
long Mc_write(long chan, void *buf, long len, long offset, long flag);
long Mc_get_status(long chan);
long Mc_set_status(long chan);
long Mc_head_make(MC_INFO *info, void *buf, long size, ulong flags);
long Mc_stat_icon_set(long chan, MC_INFO *info);
long Mc_free_space(long chan, long *bytes, long *files);
ulong Mc_head_blocks(ulong flags);
long Mc_icon_load(MC_INFO *info, ulong flags);

/* mc_main.c */
void Mc_tpl_load(char *name, long no);
void Mc_tpl_free(void);
ulong Mc_sum(void *p, ulong n);
long Mc_main_probe(long chan);
long Mc_main_probe_ck(long chan);
long Mc_main_mount(long chan);
long Mc_main_format(long chan);
long Mc_main_check(long chan);
long Mc_main_open(long chan, char *name, long blocks);
long Mc_main_create(long chan, char *name, long blocks);
long Mc_main_read(long chan, long a, long b, long c);
long Mc_main_read_wait(long chan, long a, long b, long c);
long Mc_main_write(long chan, long a, long b, long c);
long Mc_main_write_wait(long chan, long a, long b, long c);
void TEXGetPalette(TEXPalette **pal, char *name);
TEXDescriptor *TEXGet(TEXPalette *pal, u32 id);
void TEXReleasePalette(TEXPalette **pal, long id);
void TEXGetGXTexObjFromPalette(TEXPalette *pal, GXTexObj *to, u32 id);

#endif
