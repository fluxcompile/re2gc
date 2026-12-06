#include "re2.h"
#include "camera.h"
#include "d_put.h"
#include "debug_print.h"
#include "gx_func.h"
#include "gx_types.h"
#include "heap.h"
#include "hsd_func.h"
#include "libgte.h"
#include "main.h"
#include "movie.h"
#include "msl_func.h"
#include "os_func.h"
#include "pad.h"
#include "shi_han.h"
#include "sound.h"
#include "sys.h"
#include "sys_dvd.h"
#include "system.h"
#include "trig.h"

/* System code: matrix and camera helpers, video filter setup, a DVD directory browser (debug),
   cubic splines, and the DVD read wrapper with its disc-error loop. */

inline double fabs(double x) {
  return __fabs(x);
}

typedef struct SHI_WORK SHI_WORK;
struct SHI_WORK {
  long Routine;
  long pad4;
  short Pos_x;
  short Pos_y;
  long Dialog;
  long Menu_no;
  long Sel_flg;
  long Cursor;
  long unk1C;
  long unk20;
  long unk24[4];
  long unk34[4];
  long unk44[4];
  long unk54[4];
  long unk64[4];
  float unk74[4];
  long unk84[4];
  long unk94;
  long unk98;
  long unk9C;
  long unkA0;
  void (*Func)(SHI_WORK *p);
};

typedef struct DVDDir {
  ulong entryNum;
  ulong location;
  ulong next;
} DVDDir;

typedef struct DVDDirEntry {
  ulong entryNum;
  long isDir;
  char *name;
} DVDDirEntry;

void PSMTXConcat(Mtx a, Mtx b, Mtx ab);
void PSMTXMultVec(Mtx m, Vec *src, Vec *dst);

static inline void Vec_set(Vec *v, float x, float y, float z) {
  v->x = x;
  v->y = y;
  v->z = z;
}

/* Sine table lookups, angle in degrees. */

/* Last file reads, for debugging. */
typedef struct SHI_READ_LOG {
  DVDFileInfo info;
  DVDFileInfo *pInfo;
  char file[0x100];
  long line;
} SHI_READ_LOG;

extern long Dvd_err_mess_eng[][6];
extern long Dvd_err_mess_jpn[][6];

/* One file or directory in a listing. */
typedef struct DIR_ENT {
  long entryNum;
  long isDir;
  char name[0x24];
} DIR_ENT;

/* One listed directory; the tree is kept as a flat list. */
typedef struct DIR_NODE DIR_NODE;
struct DIR_NODE {
  DIR_NODE *next;
  DIR_ENT *ent;
  short num;
  short cur;
  char path[0x74];
};

#ifndef DOL
static short Dbg_work_s[4];
static long Dbg_work_l[4];
static float Dbg_work_f[4];
#endif
extern GXRenderModeObj Video_rmode_org;
extern GXRenderModeObj Video_rmode_bright;
extern GXRenderModeObj Video_rmode_dbg;
extern DIR_NODE *pDir_root;
extern DIR_ENT *pDir_work;
extern DIR_NODE *pDir_tail;
extern DIR_NODE *pDir_root2;
extern DIR_ENT *pDir_work2;
extern DIR_NODE *pDir_tail2;
extern long D_shi_han_3F348[32];
extern long D_shi_han_3F3C8[33];
extern uchar Light_mtx_tbl[256][32];
extern uchar Light_col_mtx_tbl[256][32];
extern SHI_READ_LOG Dvd_log[16];

#define Dir_root pDir_root
#define Dir_work pDir_work
#define Dir_tail pDir_tail

/* The debug work, render modes and directory work as one block. */
typedef struct SHI_DBG_WORK {
  short s[4];
  long l[4];
  float f[4];
  GXRenderModeObj rmode[3];
  DIR_NODE *root;
  DIR_ENT *work;
  DIR_NODE *tail;
  DIR_NODE *root2;
  DIR_ENT *work2;
  DIR_NODE *tail2;
} SHI_DBG_WORK;

#ifndef DOL
void Mtx_print(void) {
  /* Compiled-out debug output. */
  0.0f;
  1.0f;
  -1.0f;
}
#endif

void Mtx_copy(void *a, void *b) {
#ifdef DOL
  0.0f;
  1.0f;
#endif
  PSMTXCopy(a, b);
}

void Matrix_copy(MATRIX *src, MATRIX *dst) {
  ((long *)dst->m)[0] = ((long *)src->m)[0];
  ((long *)dst->m)[1] = ((long *)src->m)[1];
  ((long *)dst->m)[2] = ((long *)src->m)[2];
  ((long *)dst->m)[3] = ((long *)src->m)[3];
  dst->m[2][2] = src->m[2][2];
  dst->t[0] = src->t[0];
  dst->t[1] = src->t[1];
  dst->t[2] = src->t[2];
}

void Matrix_to_mtx(MATRIX *m, Mtx dst) {
  dst[0][0] = m->m[0][0] / 4096.0f;
  dst[0][1] = m->m[0][1] / 4096.0f;
  dst[0][2] = m->m[0][2] / 4096.0f;
  dst[1][0] = m->m[1][0] / 4096.0f;
  dst[1][1] = m->m[1][1] / 4096.0f;
  dst[1][2] = m->m[1][2] / 4096.0f;
  dst[2][0] = m->m[2][0] / 4096.0f;
  dst[2][1] = m->m[2][1] / 4096.0f;
  dst[2][2] = m->m[2][2] / 4096.0f;
  dst[0][3] = m->t[0];
  dst[1][3] = m->t[1];
  dst[2][3] = m->t[2];
}

#ifndef DOL
void Mtx_axis_get(Mtx m, uchar axis, Vec *v) {
  switch (axis) {
  case 'X':
  case 'x':
    v->x = m[0][0];
    v->y = m[1][0];
    v->z = m[2][0];
    break;
  case 'Y':
  case 'y':
    v->x = m[0][1];
    v->y = m[1][1];
    v->z = m[2][1];
    break;
  case 'Z':
  case 'z':
    v->x = m[0][2];
    v->y = m[1][2];
    v->z = m[2][2];
    break;
  }
}
#endif

void Mtx_trans_clr(Mtx m) {
#ifndef DOL
  0.0054931641f;
#endif
  0.5;
  3.0;
  182.04445f;
  m[0][3] = m[1][3] = m[2][3] = 0.0f;
}

void Mtx_trans_vec_set(Vec *v, Mtx m) {
  m[0][3] = v->x;
  m[1][3] = v->y;
  m[2][3] = v->z;
}

void Mtx_trans_set(Mtx m, float x, float y, float z) {
  m[0][3] = x;
  m[1][3] = y;
  m[2][3] = z;
}

void Mtx_trans_copy(Mtx src, Mtx dst) {
  dst[0][3] = src[0][3];
  dst[1][3] = src[1][3];
  dst[2][3] = src[2][3];
}

long Vec_normalize(Vec *dst, Vec *v, uchar axis) {
  float mag;
  float s;

  s = fabs(v->x) + fabs(v->y) + fabs(v->z);
  if (s) {
    mag = PSVECMag(v);
    if (0.0f != mag) {
      mag = 1.0f / mag;
      dst->x = v->x * mag;
      dst->y = v->y * mag;
      dst->z = v->z * mag;
    }
    return 1;
  }
  switch (axis) {
  case 'X':
  case 'x':
    dst->x = 1.0f;
    dst->y = dst->z = 0.0f;
    break;
  case 'Y':
  case 'y':
    dst->y = 1.0f;
    dst->x = dst->z = 0.0f;
    break;
  case 'Z':
  case 'z':
    dst->z = 1.0f;
    dst->x = dst->y = 0.0f;
    break;
  }
  return 0;
}

#ifndef DOL
void *Dbg_work_get(char type, ulong idx) {
  int i;

  if (idx >= 4) {
    idx = 0;
  }
  switch (type) {
  case 'SI':
  case 'si':
  default:
    return &Dbg_work_s[idx];
  case 'I':
  case 'i':
    return &Dbg_work_l[idx];
  case 'F':
  case 'f':
    return &Dbg_work_f[idx];
  case 'R':
  case 'r':
    for (i = 0; i < 4; i++) {
      Dbg_work_s[i] = 0;
    }
    for (i = 0; i < 4; i++) {
      Dbg_work_l[i] = 0;
    }
    for (i = 0; i < 4; i++) {
      Dbg_work_f[i] = 0.0f;
    }
    return 0;
  }
}
void Shi_menu_work_init(SHI_WORK *p, void (*a)(SHI_WORK *p), short w, short h) {
  int i;

  p->Pos_x = w;
  p->Pos_y = h;
  p->Dialog = 0;
  p->Menu_no = 0;
  p->Sel_flg = 0;
  p->Cursor = 0;
  p->unk1C = p->unk20 = 0;
  for (i = 0; i < 4; i++) {
    p->unk24[i] = 0;
  }
  for (i = 0; i < 4; i++) {
    p->unk34[i] = 0;
  }
  for (i = 0; i < 4; i++) {
    p->unk44[i] = 0;
  }
  for (i = 0; i < 4; i++) {
    p->unk54[i] = 0;
  }
  for (i = 0; i < 4; i++) {
    p->unk64[i] = 0;
  }
  for (i = 0; i < 4; i++) {
    p->unk74[i] = 0.0f;
  }
  for (i = 0; i < 4; i++) {
    p->unk84[i] = 0;
  }
  p->unk94 = 0;
  p->unk98 = 0;
  p->unk9C = 0;
  p->unkA0 = 0;
  p->Func = a;
}

long Shi_menu_ud_sel(long *p, long step, long max) {
  if (Pad_status_all.Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
    *p -= step;
    if (max != 0 && *p < 0) {
      *p = max - 1;
    }
    return -1;
  }
  if (Pad_status_all.Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
    *p += step;
    if (max != 0 && *p >= max) {
      *p = 0;
    }
    return 1;
  }
  return 0;
}

long Shi_menu_lr_clamp(long *p, long step, long max) {
  if (Pad_status_all.Trg & (PAD_STICK_LEFT | PAD_BUTTON_LEFT)) {
    *p -= step;
    if (max != 0 && *p < 0) {
      *p = 0;
    }
    return -1;
  }
  if (Pad_status_all.Trg & (PAD_STICK_RIGHT | PAD_BUTTON_RIGHT)) {
    *p += step;
    if (max != 0 && *p >= max) {
      *p = max - 1;
    }
    return 1;
  }
  return 0;
}

long Shi_menu_lr_sel(long *p, long step, long max) {
  if (Pad_status_all.Trg & (PAD_STICK_LEFT | PAD_BUTTON_LEFT)) {
    *p -= step;
    if (max != 0 && *p < 0) {
      *p = max - 1;
    }
    return -1;
  }
  if (Pad_status_all.Trg & (PAD_STICK_RIGHT | PAD_BUTTON_RIGHT)) {
    *p += step;
    if (max != 0 && *p >= max) {
      *p = 0;
    }
    return 1;
  }
  return 0;
}

long Shi_menu_ud_sel_dpad(long *p, long step, long max) {
  if (Pad_status_all.Trg & PAD_BUTTON_UP) {
    *p -= step;
    if (max != 0 && *p < 0) {
      *p = max - 1;
    }
    return -1;
  }
  if (Pad_status_all.Trg & PAD_BUTTON_DOWN) {
    *p += step;
    if (max != 0 && *p >= max) {
      *p = 0;
    }
    return 1;
  }
  return 0;
}

long Shi_menu_lr_sel_dpad(long *p, long step, long max) {
  if (Pad_status_all.Trg & PAD_BUTTON_LEFT) {
    *p -= step;
    if (max != 0 && *p < 0) {
      *p = max - 1;
    }
    return -1;
  }
  if (Pad_status_all.Trg & PAD_BUTTON_RIGHT) {
    *p += step;
    if (max != 0 && *p >= max) {
      *p = 0;
    }
    return 1;
  }
  return 0;
}

long Shi_menu_trg_flg_on(ulong *p, ulong mask, ulong bits) {
  if (Pad_status_all.Down & mask) {
    *p |= bits;
    return 1;
  }
  return 0;
}

long Shi_menu_trg_flg_off(ulong *p, ulong mask, ulong bits) {
  if (Pad_status_all.Down & mask) {
    *p &= ~bits;
    return 1;
  }
  return 0;
}

long Shi_menu_print(SHI_WORK *p) {
  if (p->Func) {
    p->Func(p);
    return 1;
  }
  return 0;
}
#endif

void Video_bright_set(long level) {
  uchar tbl_aa[7] = {3, 1, 5, 2, 4, 0, 6};
  uchar tbl[7] = {3, 2, 4, 3, 2, 4, 0};
  GXRenderModeObj *rmode;
  int idx;
  int i;
  int v;

  rmode = &HSD_VIData.rmode;
  Video_rmode_org = *rmode;
  if (level == 0) {
    level = 0x80;
  }
  Video_rmode_bright = Video_rmode_org;
  level -= 0x80;
  i = 0;
  while (level != 0) {
    if (Video_rmode_org.vfilter[0] == 0) {
      idx = tbl[i];
    } else {
      idx = tbl_aa[i];
    }
    v = Video_rmode_bright.vfilter[idx];
    if (level < 0) {
      v--;
      if (idx >= 2 && idx <= 4) {
        if (v < 1) {
          v = 1;
        }
      } else if (v < 0) {
        v = 0;
      }
      level++;
    } else {
      v++;
      if (v > 0xff) {
        v = 0xff;
      }
      level--;
    }
    Video_rmode_bright.vfilter[idx] = v;
    if (Video_rmode_org.vfilter[0] == 0 && i == 5) {
      i = 0;
    } else if (i == 6) {
      i = 0;
    } else {
      i++;
    }
  }
  HSD_VISetConfigure(&Video_rmode_bright);
  GXSetCopyFilter(Video_rmode_bright.aa, Video_rmode_bright.sample_pattern, 1, Video_rmode_bright.vfilter);
}

void Video_bright_reset(void) {
  HSD_VISetConfigure(&Video_rmode_org);
  GXSetCopyFilter(Video_rmode_org.aa, Video_rmode_org.sample_pattern, 1, Video_rmode_org.vfilter);
}

#ifndef DOL
GXRenderModeObj *Video_rmode_get(long which) {
  if (which) {
    return &Video_rmode_org;
  } else {
    return &Video_rmode_dbg;
  }
}

long Shi_frame_wait(long wait) {
  long r;
  ulong t;

  wait = wait;
  if (Sys_conf.Debug) {
    HSD_PerfSetTotalTime();
  }
  if (wait) {
    do {
      t = VIGetRetraceCount();
    } while (t - Sys_vcount_get(1) < wait);
    r = (uchar)HSD_PadGetRawQueueCount();
  } else {
    do {
      r = (uchar)HSD_PadGetRawQueueCount();
    } while (r == 0);
  }
  Sys_vcount_get(0);
  if (Sys_conf.Debug) {
    HSD_PerfInitStat();
  }
  if (Sys_conf.Debug) {
    HSD_PerfSetStartTime();
  }
  return r;
}

DIR_NODE *Dir_list_make(char *path, char *ext, long nested);
void Dir_root_clr(void);
void Dir_list_free(DIR_NODE *node);

long Dir_select(char *out, char *ext, long flags) {
  char buf[0x100];
  DIR_NODE *node;
  DIR_ENT *ent;
  int i;
  DIR_NODE *p;
  char *s;
  long color;
  int d;

  if (Dir_root == 0 && !(flags & 1)) {
    Dir_root = Dir_list_make("", ext, 0);
  }
  node = Dir_root;
  color = 0x1c;
  while (node) {
    Sys_render(0);
    Sys_frame_wait(0);
    Pad_status_read();
    ent = node->ent;
    Dbg_print_pos_save(16, 16, 0);
    if (Dir_root == node) {
      Dbg_printf("ROOT DIRECTORY\n");
    } else {
      Dbg_printf(" SUB DIRECTORY\n");
    }
    Dbg_print_y_set(color);
    d = 0xff;
    for (i = 0; i < node->num; i++) {
      if (node->cur > 30) {
        d = node->cur - i;
        if (d < 30 && d > -10) {
          if (i == node->cur) {
            Dbg_printf_scale_color(16.0f, 16.0f, 0xFFFF00FF, "%s\n", ent[i].name);
          } else if (ent[i].isDir == 1) {
            Dbg_printf_color(0xFFFFFF, "%s\n", ent[i].name);
          } else {
            Dbg_printf("%s\n", ent[i].name);
          }
        }
      } else if (i < 40) {
        if (i == node->cur) {
          Dbg_printf_scale_color(16.0f, 16.0f, 0xFFFF00FF, "%s\n", ent[i].name);
        } else if (ent[i].isDir == 1) {
          Dbg_printf_color(0xFFFFFF, "%s\n", ent[i].name);
        } else {
          Dbg_printf("%s\n", ent[i].name);
        }
      }
    }
    Dbg_print_pos_save(0, 0, 1);
    if (Pad_status_all.Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
      node->cur--;
      if (node->cur < 0) {
        node->cur = node->num - 1;
      }
    } else if (Pad_status_all.Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
      node->cur++;
      if ((short)node->cur >= node->num) {
        node->cur = 0;
      }
    } else if (Pad_status_all.Trg & (PAD_STICK_LEFT | PAD_BUTTON_LEFT)) {
      color += 4;
    } else if (Pad_status_all.Trg & (PAD_STICK_RIGHT | PAD_BUTTON_RIGHT)) {
      color -= 4;
    } else if (Pad_status_all.Down & PAD_BUTTON_A) {
      if (ent[node->cur].isDir == 1) {
        if (strcmp(ent[node->cur].name, ".") == 0) {
          continue;
        }
        if (strcmp(ent[node->cur].name, "..") == 0) {
          if (node == Dir_root) {
            continue;
          }
        up:
          strcpy(buf, node->path);
          s = strrchr(buf, '/');
          *s = 0;
          s = strrchr(buf, '/');
          if (s) {
            s[1] = 0;
            for (p = Dir_root; strcmp(p->path, buf); p = p->next) {
            }
            node = p;
          } else {
            node = Dir_root;
          }
        } else {
          strcpy(buf, node->path);
          strcat(buf, ent[node->cur].name);
          strcat(buf, "/");
          for (p = Dir_root; strcmp(p->path, buf); p = p->next) {
          }
          node = p;
        }
      } else {
        strcpy(out, node->path);
        strcat(out, ent[node->cur].name);
        if (!(flags & 0x10)) {
          Dir_list_free(Dir_root);
          Dir_root_clr();
        }
        return 1;
      }
    } else if (Pad_status_all.Down & PAD_BUTTON_B) {
      if (node != Dir_root) {
        goto up;
      }
      return 0;
    }
  }
  return 0;
}

DIR_NODE *Dir_list_make(char *path, char *ext, long nested) {
  char buf[0x80];
  DVDDir dir;
  DVDDirEntry de;
  DIR_NODE *node;
  DIR_ENT *ents;
  int n;
  int i;
  char *s;

  node = 0;
  ents = 0;
  n = 0;
  if (nested == 0) {
    Dir_tail = 0;
    if (Dir_work == 0) {
      Dir_work = Sys_heap_alloc(&Sys_heap, 0x800 * sizeof(DIR_ENT));
    }
  }
  strcpy(buf, path);
  strcat(buf, ".");
  if (DVDOpenDir(buf, &dir) == 1) {
    Dir_work[n].entryNum = -1;
    Dir_work[n].isDir = 1;
    strcpy(Dir_work[n].name, ".");
    n++;
    Dir_work[n].entryNum = -2;
    Dir_work[n].isDir = 1;
    strcpy(Dir_work[n].name, "..");
    n++;
    while (DVDReadDir(&dir, &de) == 1) {
      if (de.isDir != 1 && ext != 0) {
        s = strrchr(de.name, '.');
        if (s == 0) {
          continue;
        }
        if (strcmp(s + 1, ext) != 0) {
          continue;
        }
      }
      Dir_work[n].entryNum = de.entryNum;
      Dir_work[n].isDir = de.isDir;
      strcpy(Dir_work[n].name, de.name);
      n++;
      if (n >= 0x800) {
        break;
      }
    }
    if (n != 0) {
      node = Sys_heap_alloc(&Sys_heap, sizeof(DIR_NODE));
      ents = Sys_heap_alloc(&Sys_heap, n * sizeof(DIR_ENT));
      if (ents != 0 && node != 0) {
        node->next = 0;
        node->ent = ents;
        node->num = n;
        node->cur = 0;
        strcpy(node->path, path);
        for (i = 0; i < n; i++) {
          ents[i] = Dir_work[i];
        }
        if (Dir_tail == 0) {
          Dir_tail = node;
        }
        for (i = 0; i < n; i++) {
          if (ents[i].isDir == 1 && strcmp(ents[i].name, ".") != 0 && strcmp(ents[i].name, "..") != 0) {
            strcpy(buf, path);
            strcat(buf, ents[i].name);
            strcat(buf, "/");
            Dir_tail = Dir_tail->next = Dir_list_make(buf, ext, 1);
          }
        }
      } else {
        if (ents != 0) {
          Sys_heap_free(&Sys_heap, ents);
        }
        if (node != 0) {
          Sys_heap_free(&Sys_heap, node);
        }
        ents = 0;
        node = 0;
      }
    } else {
      DEBUG_MES("No directory work\n");
    }
  } else {
    DEBUG_MES("Directory open error\n");
  }
  return node;
}

void Dir_root_clr(void) {
  Dir_root = 0;
}

void Dir_list_free(DIR_NODE *node) {
  DIR_NODE *p;

  if (Dir_work != 0) {
    Sys_heap_free(&Sys_heap, Dir_work);
    Dir_work = 0;
  }
  while (node) {
    p = node;
    node = node->next;
    if (p->ent != 0) {
      Sys_heap_free(&Sys_heap, p->ent);
    }
    Sys_heap_free(&Sys_heap, p);
  }
}

static inline void Dir_free(SHI_DBG_WORK *b, DIR_NODE *node) {
  DIR_NODE *p;

  if (b->work != 0) {
    Sys_heap_free(&Sys_heap, b->work);
    b->work = 0;
  }
  while (node) {
    p = node;
    node = node->next;
    if (p->ent != 0) {
      Sys_heap_free(&Sys_heap, p->ent);
    }
    Sys_heap_free(&Sys_heap, p);
  }
}

static inline void Dir_free2(SHI_DBG_WORK *b, DIR_NODE *node) {
  DIR_NODE *p;

  if (b->work2 != 0) {
    Sys_heap_free(&Sys_heap, b->work2);
    b->work2 = 0;
  }
  while (node) {
    p = node;
    node = node->next;
    if (p->ent != 0) {
      Sys_heap_free(&Sys_heap, p->ent);
    }
    Sys_heap_free(&Sys_heap, p);
  }
}

void func_153248(void) {
}

void func_15324C(void) {
}

long Usb_load(void) {
  return 1;
}

long Usb_save(void) {
  return 1;
}

void Dir_exit(void) {
  SHI_DBG_WORK *b = (SHI_DBG_WORK *)Dbg_work_s;

  Dir_free(b, b->root);
  b->root = 0;
  Dir_free2(b, b->root2);
  b->root2 = 0;
}
#endif

void Camera_init(SHI_CAMERA *cam, ushort a) {
  cam->Mode = cam->unk2 = cam->unk4 = 0;
  cam->Flg = a;
  cam->Dist = 0.0f;
  cam->Ofs_x = cam->Ofs_y = 0;
  cam->Rot.x = cam->Rot.y = cam->Rot.z = 0.0f;
  cam->At.x = cam->At.y = cam->At.z = 0.0f;
  cam->Eye.x = cam->Eye.y = cam->Eye.z = 0.0f;
  PSMTXIdentity(cam->mV);
  PSMTXIdentity(cam->mC);
  PSMTXIdentity(cam->mX);
  PSMTXIdentity(cam->mY);
  PSMTXIdentity(cam->mZ);
}

void Camera_param_set(SHI_CAMERA *cam, float *a, float *b, float *c, float f1, float f2) {
  cam->Up[0] = a[0];
  cam->Up[1] = a[1];
  cam->Up[2] = a[2];
  cam->View[2] = b[2];
  cam->View[3] = b[3];
  cam->View[0] = b[0];
  cam->View[1] = b[1];
  cam->Scissor[2] = c[2];
  cam->Scissor[3] = c[3];
  cam->Scissor[0] = c[0];
  cam->Scissor[1] = c[1];
  cam->Fovy = f1;
  cam->Aspect = f2;
}

Mtx *Camera_view_mtx_get(SHI_CAMERA *cam) {
  return &cam->mV;
}

#ifndef DOL
Mtx *Camera_mtx_get(char axis) {
  SHI_CAMERA *cx;
  SHI_CAMERA *cy;
  SHI_CAMERA *cz;
  SHI_CAMERA *cv;
  SHI_CAMERA *cc;

  switch (axis) {
  case 'X':
  case 'x':
    cx = pCam_now;
    return &cx->mX;
  case 'Y':
  case 'y':
    cy = pCam_now;
    return &cy->mY;
  case 'Z':
  case 'z':
    cz = pCam_now;
    return &cz->mZ;
  case 'V':
  case 'v':
  case 0:
    cv = pCam_now;
    return &cv->mV;
  case 'C':
  case 'c':
  case 'W':
  case 'w':
  default:
    cc = pCam_now;
    return &cc->mC;
  }
}

void Camera_rot_move(SHI_CAMERA *cam) {
  cam->Rot.x = cam->Rot.x - 2.0f * Pad_status[0].Stick[1];
  cam->Rot.y = cam->Rot.y - 2.0f * Pad_status[0].Stick[0];
  MTXRotRad(cam->mX, 'x', 0.017453292f * cam->Rot.x);
  MTXRotRad(cam->mY, 'y', 0.017453292f * cam->Rot.y);
  cam->Dist -= 100.0f * Pad_status[0].Trigger[0] - 100.0f * Pad_status[0].Trigger[1];
  if (cam->Dist > -0.1f) {
    cam->Dist = -0.1f;
  }
  D_put_circle(0x24, (f32 *)&cam->At, 100.0f, 0xFF000080);
  PSMTXConcat(cam->mY, cam->mX, cam->mC);
}

void Camera_pos_move(SHI_CAMERA *cam) {
  Vec v;
  float x;
  float y;

  if (!(Pad_status[0].Button & PAD_TRIGGER_Z)) {
    y = -(40.0f * Pad_status[0].Stick[3]);
    x = 40.0f * Pad_status[0].Stick[2];
    v.x = x;
    v.y = y;
    v.z = 0.0f;
    PSMTXMultVec(cam->mC, &v, &v);
    cam->At.x += v.x;
    cam->At.y += v.y;
    cam->At.z += v.z;
  }
}

void Camera_persp_view_set(SHI_CAMERA *cam) {
  Mtx44 proj;
  Vec v;
  float dist;
  float d;

  GXSetViewport(cam->View[0] + cam->Ofs_x, cam->View[2] + cam->Ofs_y, cam->View[1], cam->View[3], 0.0f, 1.0f);
  GXSetScissor(cam->Scissor[0] + cam->Ofs_x, cam->Scissor[2] + cam->Ofs_y, cam->Scissor[1] + cam->Ofs_x,
               cam->Scissor[3] + cam->Ofs_y);
  C_MTXPerspective(proj, cam->Fovy, cam->Aspect, cam->Near, cam->Far);
  switch (cam->Mode) {
  case 0:
    dist = cam->Dist;
    cam->Eye.x = 0.0f;
    cam->Eye.y = 0.0f;
    cam->Eye.z = dist;
    PSMTXMultVec(cam->mC, &cam->Eye, &cam->Eye);
    cam->Eye.x += cam->At.x;
    cam->Eye.y += cam->At.y;
    cam->Eye.z += cam->At.z;
    break;
  case 1:
    d = PSVECDistance(&cam->At, &cam->Eye);
    cam->Dist = -d;
    v.x = cam->At.x - cam->Eye.x;
    v.y = cam->At.y - cam->Eye.y;
    v.z = cam->At.z - cam->Eye.z;
    cam->Rot.x = -(0.0054931641f * Atan2_ang(v.y, sqrtf(v.z * v.z + v.x * v.x)));
    cam->Rot.y = 0.0054931641f * Atan2_ang(v.x, v.z);
    MTXRotRad(cam->mX, 'x', 0.017453292f * cam->Rot.x);
    MTXRotRad(cam->mY, 'y', 0.017453292f * cam->Rot.y);
    PSMTXConcat(cam->mY, cam->mX, cam->mC);
    break;
  }
  GXSetProjection(proj, 0);
  C_MTXLookAt(cam->mV, &cam->Eye, (Vec *)cam->Up, &cam->At);
}

void Matrix_to_view_mtx(MATRIX *m, Mtx dst) {
  int i;
  int j;

  Matrix_to_mtx(m, dst);
  for (i = 1; i < 3; i++) {
    for (j = 0; j < 4; j++) {
      dst[i][j] *= -1.0f;
    }
  }
}
#endif

void Camera_persp_set(SHI_CAMERA *cam) {
  Mtx44 proj;

  GXSetViewport(cam->View[0] + cam->Ofs_x, cam->View[2] + cam->Ofs_y, cam->View[1], cam->View[3], 0.0f, 1.0f);
  GXSetScissor(cam->Scissor[0] + cam->Ofs_x, cam->Scissor[2] + cam->Ofs_y, cam->Scissor[1] + cam->Ofs_x,
               cam->Scissor[3] + cam->Ofs_y);
  C_MTXPerspective(proj, cam->Fovy, cam->Aspect, cam->Near, cam->Far);
  GXSetProjection(proj, 0);
}

void Camera_ortho_view_set(SHI_CAMERA *cam) {
  Mtx44 proj;
  Vec eye;
  Vec at;

  GXSetViewport(cam->View[0] + cam->Ofs_x, cam->View[2] + cam->Ofs_y, cam->View[1], cam->View[3], 0.0f, 1.0f);
  GXSetScissor(cam->Scissor[0] + cam->Ofs_x, cam->Scissor[2] + cam->Ofs_y, cam->Scissor[1] + cam->Ofs_x,
               cam->Scissor[3] + cam->Ofs_y);
  C_MTXOrtho(proj, cam->Scissor[2], cam->Scissor[3], cam->Scissor[0], cam->Scissor[1], cam->Near, cam->Far);
  GXSetProjection(proj, 1);
  Vec_set(&eye, 0.0f, 0.0f, cam->Dist);
  Vec_set(&at, cam->At.x, cam->At.y, cam->At.z);
  C_MTXLookAt(cam->mV, &eye, (Vec *)cam->Up, &at);
}

void Camera_ortho_set(SHI_CAMERA *cam) {
  Mtx44 proj;

  GXSetViewport(cam->View[0] + cam->Ofs_x, cam->View[2] + cam->Ofs_y, cam->View[1], cam->View[3], 0.0f, 1.0f);
  GXSetScissor(cam->Scissor[0] + cam->Ofs_x, cam->Scissor[2] + cam->Ofs_y, cam->Scissor[1] + cam->Ofs_x,
               cam->Scissor[3] + cam->Ofs_y);
  C_MTXOrtho(proj, cam->Scissor[2], cam->Scissor[3], cam->Scissor[0], cam->Scissor[1], cam->Near, cam->Far);
  GXSetProjection(proj, 1);
}

void Rot_to_axis(float *dst, float *src) {
  float s0;
  float c0;
  float c1;
  float s1;

  c0 = Cos_deg(src[0]);
  s0 = Sin_deg(src[0]);
  c1 = Cos_deg(src[1]);
  s1 = Sin_deg(src[1]);
  dst[0] = c0;
  dst[1] = s0 * c1;
  dst[2] = s0 * s1;
  dst[3] = src[3];
}

void Axis_to_mtx(float *q, Mtx m) {
  Mtx r;
  float t;
  float s;
  float c;
  float yy;
  float zz;

  t = 1.0f / sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]);
  m[0][0] = q[0] * t;
  m[1][0] = q[1] * t;
  m[2][0] = q[2] * t;
  yy = m[1][0] * m[1][0];
  zz = m[2][0] * m[2][0];
  t = yy + zz;
  if (0.0f != t) {
    t = (1.0f - m[0][0]) / t;
    m[0][1] = -m[1][0];
    m[1][1] = zz * t + m[0][0];
    m[2][1] = t * (-m[2][0] * m[1][0]);
    m[0][2] = -m[2][0];
    m[1][2] = t * (-m[2][0] * m[1][0]);
    m[2][2] = yy * t + m[0][0];
    if (0.0f != q[3]) {
      s = Sin_deg(q[3]);
      c = Cos_deg(q[3]);
      r[0][0] = 1.0f;
      r[0][1] = 0.0f;
      r[0][2] = 0.0f;
      r[1][0] = 0.0f;
      r[1][1] = c;
      r[1][2] = -s;
      r[2][0] = 0.0f;
      r[2][1] = s;
      r[2][2] = c;
      PSMTXConcat(m, r, m);
    }
  } else {
    s = Sin_deg(q[3]);
    c = Cos_deg(q[3]);
    m[0][1] = 0.0f;
    m[0][2] = 0.0f;
    m[1][1] = c;
    m[1][2] = -s;
    m[2][1] = s;
    m[2][2] = c;
  }
  m[0][3] = 0.0f;
  m[1][3] = 0.0f;
  m[2][3] = 0.0f;
}

#ifndef DOL
/* Tridiagonal solve (a: sub, b: main, c: super diagonal). */
static inline long Spline_solve(float *a, float *b, float *c, Vec2 *d, ulong n, Vec2 *x) {
  float *g;
  float bet;
  int j;

  g = Sys_heap_alloc(&Sys_heap, n * sizeof(float));
  if (g != 0) {
    bet = b[0];
    x[0].x = d[0].x / bet;
    x[0].y = d[0].y / bet;
    for (j = 1; j < n; j++) {
      g[j] = c[j - 1] / bet;
      bet = b[j] - a[j] * g[j];
      x[j].x = (d[j].x - a[j] * x[j - 1].x) / bet;
      x[j].y = (d[j].y - a[j] * x[j - 1].y) / bet;
    }
    for (j = n - 2; j >= 0; j--) {
      x[j].x = x[j].x - g[j + 1] * x[j + 1].x;
      x[j].y = x[j].y - g[j + 1] * x[j + 1].y;
    }
    Sys_heap_free(&Sys_heap, g);
    return 0;
  }
  return 1;
}

long Spline_init(SHI_SPLINE *sp, Vec2 *buf) {
  float *a;
  float *b;
  float *c;
  Vec2 *d;
  int i;
  Vec2 *p0;
  Vec2 *p1;
  Vec2 *p2;
  long ret;

  if (buf != 0) {
    sp->c = buf;
  }
  if (sp->c == 0) {
    return 1;
  }
  a = Sys_heap_alloc(&Sys_heap, sp->n * sizeof(float));
  b = Sys_heap_alloc(&Sys_heap, sp->n * sizeof(float));
  c = Sys_heap_alloc(&Sys_heap, sp->n * sizeof(float));
  d = Sys_heap_alloc(&Sys_heap, sp->n * sizeof(Vec2));
  if (a != 0 && b != 0 && c != 0 && d != 0) {
    b[0] = 2.0f * sp->h;
    c[0] = sp->h;
    a[sp->n - 1] = sp->h;
    b[sp->n - 1] = 2.0f * sp->h;
    for (i = 1; i <= sp->n - 2; i++) {
      a[i] = sp->h;
      b[i] = 2.0f * (sp->h + sp->h);
      c[i] = sp->h;
    }
    d[0].x = 3.0f * (sp->pts[1].x - sp->pts[0].x);
    d[0].y = 3.0f * (sp->pts[1].y - sp->pts[0].y);
    d[sp->n - 1].x = 3.0f * (sp->pts[sp->n - 1].x - sp->pts[sp->n - 2].x);
    d[sp->n - 1].y = 3.0f * (sp->pts[sp->n - 1].y - sp->pts[sp->n - 2].y);
    for (i = 1; i <= sp->n - 2; i++) {
      p2 = &sp->pts[i + 1];
      p1 = &sp->pts[i];
      p0 = &sp->pts[i - 1];
      d[i].x = 3.0f * ((p1->x - p0->x) + (p2->x - p1->x));
      d[i].y = 3.0f * ((p1->y - p0->y) + (p2->y - p1->y));
    }
    ret = Spline_solve(a, b, c, d, sp->n, sp->c);
  } else {
    ret = 1;
  }
  if (a != 0) {
    Sys_heap_free(&Sys_heap, a);
  }
  if (b != 0) {
    Sys_heap_free(&Sys_heap, b);
  }
  if (c != 0) {
    Sys_heap_free(&Sys_heap, c);
  }
  if (d != 0) {
    Sys_heap_free(&Sys_heap, d);
  }
  return ret;
}

void Spline_point_get(SHI_SPLINE *sp, ulong i, float t, Vec2 *out) {
  Vec2 k0;
  Vec2 k1;
  Vec2 k2;
  Vec2 k3;

  if (i >= sp->n - 1) {
    i = sp->n - 1;
  }
  k3.x = 2.0f * (sp->pts[i].x - sp->pts[i + 1].x) / pow(sp->h, 3.0) + (sp->c[i].x + sp->c[i + 1].x) / (sp->h * sp->h);
  k3.y = 2.0f * (sp->pts[i].y - sp->pts[i + 1].y) / pow(sp->h, 3.0) + (sp->c[i].y + sp->c[i + 1].y) / (sp->h * sp->h);
  k2.x = 3.0f * (sp->pts[i + 1].x - sp->pts[i].x) / (sp->h * sp->h) - (2.0f * sp->c[i].x + sp->c[i + 1].x) / sp->h;
  k2.y = 3.0f * (sp->pts[i + 1].y - sp->pts[i].y) / (sp->h * sp->h) - (2.0f * sp->c[i].y + sp->c[i + 1].y) / sp->h;
  k1.x = sp->c[i].x;
  k1.y = sp->c[i].y;
  k0.x = sp->pts[i].x;
  k0.y = sp->pts[i].y;
  out->x = t * (t * (k3.x * t + k2.x) + k1.x) + k0.x;
  out->y = t * (t * (k3.y * t + k2.y) + k1.y) + k0.y;
}
#endif

float Camera_depth_get(long z, long id) {
  Mtx b;
  Mtx a;
  Mtx44 proj;
  float sx;
  float sy;
  float sz;
  SHI_CAMERA *cam;

  cam = D_put_cam3d_get(id);
  PSMTXIdentity(a);
  PSMTXIdentity(b);
  GXSetViewport(cam->View[0] + cam->Ofs_x, cam->View[2] + cam->Ofs_y, cam->View[1], cam->View[3], 0.0f, 1.0f);
  GXSetScissor(cam->Scissor[0] + cam->Ofs_x, cam->Scissor[2] + cam->Ofs_y, cam->Scissor[1] + cam->Ofs_x,
               cam->Scissor[3] + cam->Ofs_y);
  C_MTXPerspective(proj, cam->Fovy, cam->Aspect, cam->Near, cam->Far);
  GXSetProjection(proj, 0);
  if (z != 0) {
    b[0][3] = 0.0f;
    b[1][3] = 0.0f;
    b[2][3] = -z;
  } else {
    b[0][3] = 0.0f;
    b[1][3] = 0.0f;
    b[2][3] = -0.5f;
  }
  PSMTXConcat(a, b, b);
  D_put_project(0.0f, 0.0f, 0.0f, b, &sx, &sy, &sz);
  return sz;
}

#ifndef DOL
void Pos_to_screen(VECTOR *pos, long a, long b) {
  MATRIX m;
  SVECTOR rot = {0, 0, 0, 0};

  m.m[0][0] = m.m[1][1] = m.m[2][2] = 0x1000;
  m.m[0][1] = m.m[0][2] = m.m[1][0] = m.m[1][2] = m.m[2][0] = m.m[2][1] = 0;
  m.t[0] = m.t[1] = m.t[2] = 0;
  m.t[0] = pos->vx;
  m.t[1] = pos->vy;
  m.t[2] = pos->vz;
  CompMatrix(&GsWSMATRIX, &m, &m);
  SetRotMatrix(&m);
  SetTransMatrix(&m);
  SetGeomOffset(0xA0, 0x78);
  gte_ldv0(&rot);
  gte_rtps();
  gte_stsxy2((long *)a);
  gte_stsz((long *)b);
}

void Shi_init(void) {
  int i;

  for (i = 0; i < 32; i++) {
    D_shi_han_3F348[i] = 0;
  }
  D_shi_han_3F3C8[0] = -1;
}

void Shi_exit(void) {
}
#endif

void *Light_mtx_get(ulong i) {
  if (i >= 256) {
    i = 255;
  }
  return Light_mtx_tbl[i];
}

void *Light_col_mtx_get(ulong i) {
  if (i >= 256) {
    i = 255;
  }
  return Light_col_mtx_tbl[i];
}

#ifdef DOL
/* Callbacks Dvd_read_cb runs while it waits for a read. */
void Read_cb_init(SHI_READ_CB *p) {
  p->arg0 = p->arg8 = 0;
  p->fn4 = 0;
  p->fn10 = 0;
  p->fnC = 0;
}

void Read_cb_pre_set(SHI_READ_CB *p, void (*fn)(void *arg), void *arg) {
  p->arg0 = arg;
  p->fn4 = fn;
}

void Read_cb_prog_set(SHI_READ_CB *p, void (*fn)(long done, long len)) {
  p->fn10 = fn;
}

void Read_cb_post_set(SHI_READ_CB *p, void (*fn)(void *arg), void *arg) {
  p->arg8 = arg;
  p->fnC = fn;
}
#endif

SHI_READ_LOG *Dvd_log_set(ulong idx, DVDFileInfo *fi, char *file, long line);

void Dvd_log_add(DVDFileInfo *fi, char *file, long line) {
  Dvd_log_set(Sys_work.Dvd_log_no & 0xF, fi, file, line);
  Sys_work.Dvd_log_no++;
  if (!(Sys_work.Dvd_log_no & 0x10000) && Sys_work.Dvd_log_no > 15) {
    Sys_work.Dvd_log_no |= 0x10000;
  }
  Sys_work.Dvd_log_no &= 0x1000F;
}

SHI_READ_LOG *Dvd_log_set(ulong idx, DVDFileInfo *fi, char *file, long line) {
  if (fi != 0 || file != 0) {
    Dvd_log[idx & 0xF].info = *fi;
    Dvd_log[idx & 0xF].pInfo = fi;
    strcpy(Dvd_log[idx & 0xF].file, file);
    Dvd_log[idx & 0xF].line = line;
  }
  return &Dvd_log[idx & 0xF];
}

long Dvd_read(DVDFileInfo *fi, void *addr, long len, long offset, void *cb) {
  ulong own;
  long retry;
  ulong t;

  retry = 30;
  if (Sys_work.Flg & SYSF_BUSY) {
    own = 0;
  } else {
    own = 1;
    Sys_work.Flg |= SYSF_BUSY;
  }
  Dvd_log_add(fi, "shi_han.c", 2707);
  Pad_rumble_off();
  while (DVDReadAsyncPrio(fi, addr, len, offset, cb, 2) != 1) {
    t = VIGetRetraceCount();
    while (t == VIGetRetraceCount()) {
    }
    if (--retry < 0) {
      return -1;
    }
  }
  if (cb == 0) {
    while ((Sys_work.Drive_status = DVDGetCommandBlockStatus(fi)) != 0) {
      DEBUG_PRINT("dvd error %d", Dvd_err_loop() < 0);
    }
    len = DVDGetTransferredSize(fi);
  }
  if (own) {
    Sys_work.Flg &= ~SYSF_BUSY;
  }
  return len;
}

#ifdef DOL
static inline void Read_cb(SHI_READ_CB *rcb, long done, long len) {
  if (rcb) {
    if (rcb->fn4) {
      rcb->fn4(rcb->arg0);
    }
    if (rcb->fn10) {
      rcb->fn10(done, len);
    }
    if (rcb->fnC) {
      rcb->fnC(rcb->arg8);
    }
  }
}

/* Dvd_read with callbacks run while it waits. */
long Dvd_read_cb(DVDFileInfo *fi, void *addr, long len, long offset, void *cb, SHI_READ_CB *rcb) {
  ulong own;
  long retry;
  long save3C;
  ulong t;
  long done;

  retry = 30;
  if (Sys_work.Flg & SYSF_BUSY) {
    own = 0;
  } else {
    own = 1;
    Sys_work.Flg |= SYSF_BUSY;
  }
  Dvd_log_add(fi, "shi_han.c", 2741);
  Pad_rumble_off();
  while (DVDReadAsyncPrio(fi, addr, len, offset, cb, 2) != 1) {
    t = VIGetRetraceCount();
    while (t == VIGetRetraceCount()) {
    }
    if (--retry < 0) {
      return -1;
    }
  }
  if (cb == 0) {
    save3C = Sys_work.Frame_rest;
    while ((Sys_work.Drive_status = DVDGetCommandBlockStatus(fi)) != 0) {
      DEBUG_PRINT("dvd error %d", Dvd_err_loop() < 0);
      done = DVDGetTransferredSize(fi);
      Read_cb(rcb, done, len);
    }
    done = DVDGetTransferredSize(fi);
    Read_cb(rcb, done, len);
    Sys_work.Frame_rest = save3C;
    len = done;
  }
  if (own) {
    Sys_work.Flg &= ~SYSF_BUSY;
  }
  return len;
}
#endif

long Dvd_status_ck(void) {
  Sys_work.Dvd_err = 0;
  switch (Sys_work.Drive_status) {
  case -1:
    Sys_work.Dvd_err = 5;
    return -1;
  case 4:
    Sys_work.Dvd_err = 2;
    return 1;
  case 5:
    Sys_work.Dvd_err = 1;
    return 1;
  case 6:
    Sys_work.Dvd_err = 3;
    return 1;
  case 11:
    Sys_work.Dvd_err = 4;
    return 1;
  }
  return 0;
}

static inline long Video_get50(void) {
  return HSD_VIData.update_clr;
}

long Dvd_err_loop(void) {
  long err;
  long mode;
  ulong flags;
  long retry;
  long save3C;
  long save50;
  long msg;

  err = Dvd_status_ck();
  mode = 0;
  flags = 0;
  retry = 3;
  while (err) {
    if (mode == 0) {
      Snd_work.unk10 |= 2;
      save3C = Sys_work.Frame_rest;
      save50 = Video_get50();
      HSD_VIData.update_clr = 1;
      GXFlush();
      Draw_wait_add(1);
      Sys_work.Flg |= SYSF_DVD_ERR;
      if (Sys_work.Flg & SYSF_BUSY) {
        flags |= 1;
        Sys_work.Flg &= ~SYSF_BUSY;
      }
      if (Sys_work.Flg & SYSF_NO_RESET) {
        flags |= 0x10;
        Sys_work.Flg &= ~SYSF_NO_RESET;
      }
      Pad_rumble_off();
      if (Hvqm_state_get() == 1) {
        mode = 2;
      } else {
        Snd_bgm_suspend();
        mode = 1;
      }
    }
    Sys_render(1);
    Sys_work.Frame_rest = 0;
    Sys_frame_wait(0);
    Sys_reset_ck(0);
    Pad_status_read();
    DVDCheckDisk();
    Sys_work.Drive_status = DVDGetDriveStatus();
    DEBUG_PRINT("drive status %d", Sys_work.Drive_status);
    err = Dvd_status_ck();
    if (err == 0) {
      if (--retry > 0) {
        err = 1;
      }
    } else {
      retry = 3;
    }
    if (Sys_work.Dvd_err != 0) {
      msg = Sys_work.Dvd_err - 1;
      D_put_sysfont_flg_on(0x100);
      D_put_text_clear(0);
      D_put_text_select(0);
      D_put_text_rgba_set(-1);
      D_put_text_pos_set(0x10, 0xA8);
      D_put_text_flg_on(0x13);
      D_put_text_size_set(0x18, 0x18);
      switch (Sys_work.Language) {
      case 0:
        D_put_text_str_set(Dvd_err_mess_jpn[msg][0]);
        D_put_text_str_set(Dvd_err_mess_jpn[msg][1]);
        D_put_text_str_set(Dvd_err_mess_jpn[msg][2]);
        D_put_text_str_set(Dvd_err_mess_jpn[msg][3]);
        D_put_text_str_set(Dvd_err_mess_jpn[msg][4]);
        D_put_text_str_set(Dvd_err_mess_jpn[msg][5]);
        break;
      case 1:
        D_put_text_str_set(Dvd_err_mess_eng[msg][0]);
        D_put_text_str_set(Dvd_err_mess_eng[msg][1]);
        D_put_text_str_set(Dvd_err_mess_eng[msg][2]);
        D_put_text_str_set(Dvd_err_mess_eng[msg][3]);
        D_put_text_str_set(Dvd_err_mess_eng[msg][4]);
        D_put_text_str_set(Dvd_err_mess_eng[msg][5]);
        break;
      }
      D_put_text_flg_and(-20);
    }
  }
  if (mode != 0) {
    Sys_work.Flg &= ~SYSF_DVD_ERR;
    if (flags & 1) {
      Sys_work.Flg |= SYSF_BUSY;
    }
    if (flags & 0x10) {
      Sys_work.Flg |= SYSF_NO_RESET;
    }
    Draw_wait_add(-1);
    HSD_VIData.update_clr = (uchar)save50;
    D_put_sysfont_flg_and(-0x101);
    D_put_text_clear(0);
    D_put_text_select(0);
    D_put_text_flg_on(0x80);
    D_put_text_flg_on(0);
    if (mode == 1) {
      Snd_bgm_resume();
    } else if (mode == 2) {
      Hvqm_stop();
      Hvqm_close();
    }
    Sys_work.Frame_rest = save3C;
  }
  return mode;
}

SHI_READ_LOG Dvd_log[16];
uchar Light_col_mtx_tbl[256][32];
uchar Light_mtx_tbl[256][32];
#ifndef DOL
long D_shi_han_3F3C8[33];
long D_shi_han_3F348[32];
#endif
SHI_CAMERA *pCam_now;
#ifndef DOL
DIR_NODE *pDir_tail2;
DIR_ENT *pDir_work2;
DIR_NODE *pDir_root2;
DIR_NODE *pDir_tail;
DIR_ENT *pDir_work;
DIR_NODE *pDir_root;
GXRenderModeObj Video_rmode_dbg;
#endif
GXRenderModeObj Video_rmode_bright;
GXRenderModeObj Video_rmode_org;
