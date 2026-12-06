#ifndef SYS_H
#define SYS_H

#include "os_types.h"
#include "heap.h"
#include "pad.h"
#include "system.h"

struct Pool;

/* Types shared by the system files. */

/* A debug text menu (set up by Menu_init, run by Menu_move). */
typedef struct MENU {
  short unk0;             /* 0x00 */
  uchar Routine;          /* 0x02 */
  uchar Stop;             /* 0x03 */
  uchar Hide;             /* 0x04 */
  uchar Dir;              /* 0x05 */
  uchar nItem;            /* 0x06 */
  uchar Cur;              /* 0x07 */
  long (*Func)(void *pArg, ushort Msg); /* 0x08 */
  uchar padC[4];          /* 0x0C */
  void *pArg;             /* 0x10 */
  short unk14;            /* 0x14 */
  short unk16;            /* 0x16 */
  PAD_STATUS *pPad;       /* 0x18 */
} MENU;

/* The start menu. */
typedef struct SYS_MENU {
  MENU Menu;              /* 0x00 */
  long State;             /* 0x1C */
  long Exit;              /* 0x20 */
  short Sys_mode;         /* 0x24 */
  short Sub_mode;         /* 0x26 */
  short Country;          /* 0x28 */
  short Language;         /* 0x2A */
  short File_mode;        /* 0x2C */
  short Debug;            /* 0x2E */
} SYS_MENU;

void *OSGetStackPointer(void);
void Rel_main(long argc, char **argv);
long Sys_menu_main(long a);
long Shiba_main(long a);
long Emd_test_main();
void Satoh_main();
long Spr_test_main(long a);
long Bio2_main(void);
long Dvd_queue_main(long a);
long Sys_menu_move(SYS_MENU *pW, ulong Flg);
long Sys_menu_item(SYS_MENU *pW, ushort Msg);
void Menu_init(MENU *pM, long (*Func)(void *pArg, ushort Msg), long nItem);
void Menu_move(MENU *pM);
long F_GetMode(void);
long Menu_val_change(short *pVal, short Min, short Max, long Flg);
void F_CacheClear(void);
void F_SetMode(long Mode);
void Sys_mem_info_print(void);
long F_CacheGetNum(void);
void Pad_status_print(PAD_STATUS *p);

/* dol/fade.c */
long Scr_fade_init(void);
long Scr_fade_set(long kind, long speed, long r, long g, long b, long unused);
long Scr_fade_status(long no);
long Scr_fade_draw(void);

/* dol/sys_init.c */
void Sys_os_init(void);
void Sys_os_exit(void);
void Sys_heap_create(ulong Size);
void Sys_trig_tbl_init(void);

/* sys_frame.c */
void Sys_vi_start(void);
void Sys_vi_stop(void);
ulong Sys_vcount_get(long a);
ulong Sys_frame_wait(long n);
void Sys_render(long a);
void Sys_debug_init(long a);
void Sys_debug_exit(void);

/* sys_line.c */
void Sys_heap_draw(Heap *h, long x, long y);
struct Pool *Pool_create(ulong num, ulong size);
void *Sys_task_add_top(long idx, void *func, ulong size);
void *Sys_task_add(long idx, void *func, ulong size);
void Sys_task_init(void);
void Sys_task_run_all(void);
void Sys_task_run(long start, long end);
void Sys_task_call(void *p);
long Sys_task_send(long arg);
void Sys_task_del(void *p);
long Sys_task_num(void);

/* sys_print.c */
void *Dbg_print_init(void *pFont, long Max);
void Dbg_print_exit(void);
void Dbg_print_pos_set(long X, long Y);
void Dbg_print_y_set(long Y);
void Dbg_print_pos_save(long X, long Y, long Mode);
void Dbg_print_color_set(uchar r, uchar g, uchar b, uchar a);
long Dbg_printf(char *fmt, ...);
long Dbg_printf_color(ulong Col, char *fmt, ...);
long Dbg_printf_scale(float Sx, float Sy, char *fmt, ...);
long Dbg_printf_scale_color(float Sx, float Sy, ulong Col, char *fmt, ...);
void Dbg_print_draw(void);
void Dbg_print_clr(void);

#endif
