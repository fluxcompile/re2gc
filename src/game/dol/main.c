/* Start-up, the global work areas, and the first debug menu that loads leon.rel or claire.rel. */

#include "boot.h"
#include "d_put.h"
#include "debug_print.h"
#include "gxt.h"
#include "hvqm.h"
#include "movie.h"
#include "msl_func.h"
#include "os_func.h"
#include "pad_button.h"
#include "screens.h"
#include "sys_dvd.h"
#include "system.h"
#include "tera.h"

#pragma pool_data on

typedef struct REL_HEAD {
  ulong id;
  ulong next;
  ulong prev;
  ulong numSections;
  ulong sectionInfoOffset;
  ulong nameOffset;
  ulong nameSize;
  ulong version;
  ulong bssSize;          /* 0x20 */
  ulong relOffset;
  ulong impOffset;
  ulong impSize;
  uchar prologSection;
  uchar epilogSection;
  uchar unresolvedSection;
  uchar bssSection;
  void (*prolog)(void);   /* 0x34 */
  void (*epilog)(void);   /* 0x38 */
} REL_HEAD;

/* The four pads. */
typedef struct MAIN_PAD {
  uchar pad0[0x24];
  ulong Button;   /* 0x24 */
  ulong Down;     /* 0x28 */
  uchar pad2C[0x110 - 0x2C];
} MAIN_PAD;

typedef struct MAIN_HEAP {
  ulong unk0[6];
} MAIN_HEAP;

ulong pGxt_page_buf;
ulong pGxt_list;
ulong Gxt_tex_id;
ushort Gxt_clut_x;
ushort Gxt_clut_y;
ulong pGxt_tex;
ulong pGxt_tlut;
ulong pGxt_tlut_buf;
DBG_MENU Boot_work;
DISP_WORK Disp_work;
HVQM_WORK hmw;
SYS_CONF_WORK Sys_conf;
SYSTEM_WORK Sys_work;
MAIN_PAD Pad_status;
MAIN_HEAP Sys_heap;
ulong G[0x8A58 / 4];
ulong Config_data[2];
ulong Sys_task_list[148];
ulong Pad_status_all[20];
ulong pSin_tbl;
ulong pAtan_tbl[2];
GXT_TEX *Gxt_page_tbl[32];
ulong Gxt_list_buf[9280];
uchar Fade_rtn;
uchar Fade_time;
uchar Fade_mode;
ulong Snd_work[1574];
ulong Pl_data_buf[62940];
ulong Free_work_buf[403816];
ulong BG_ADR[57536];
ulong Main[74];

extern char Boot_str_chara_sel_menu[];
extern char Boot_str_movie_test[];
extern char Boot_str_title_test[];
extern char Boot_str_debug_menu[];
extern char Boot_str_mode_sel[];
extern char Boot_str_mode[];
extern char Boot_str_line[];
extern char Boot_str_chara_sel[];
extern char Boot_str_sel_chara[];
extern char Boot_str_leon[];
extern char Boot_str_claire[];
extern char Boot_str_640x320[];
extern char Boot_str_high[];
extern char Boot_str_middle[];
extern char Boot_str_low[];
extern char Boot_mov_opn1stc[];
extern char Boot_mov_r704l[];
extern char Boot_mov_r704l2[];
extern char Boot_mov_r704l3[];
extern char Boot_str_movie_checker[];
extern char Boot_str_play_movie[];
extern char Boot_rel_leon[];
extern char Boot_rel_claire[];

void Sys_reset_code_ck(void);
void Sys_os_init(void);
void Pad_lib_init(void);
void Sys_heap_create(ulong size);
void Sys_hsd_init(void);
void Sys_rand_init(void);
void Sys_work_init(void);
void Sys_trig_tbl_init(void);
void Sys_task_init(void);
void F_Init(long a);
void F_CacheInit(long a, long b);
void Sys_conf_init(SYS_CONF_WORK *p);
long Dvd_err_loop(void);
void Sys_os_exit(void);
void Sys_mem_report(long a);
void Sys_debug_init(long a);
void Sys_vi_start(void);
ulong Sys_frame_wait(long a);
void Pad_status_read(void);
void Sys_task_run(long a, long b);
void Sys_render(long a);
void Sys_vi_stop(void);
void Sys_debug_exit(void);
void Dbg_printf(char *fmt, ...);
void Dbg_print_color_set(uchar r, uchar g, uchar b, uchar a);
void *Sys_heap_alloc(void *heap, ulong size);
void Sys_heap_free(void *heap, void *p);
void Camera_ortho_task_set(void);
void Read_cb_init(SHI_READ_CB *p);
void Read_cb_pre_set(SHI_READ_CB *p, void (*fn)(void *arg), void *arg);
void Read_cb_prog_set(SHI_READ_CB *p, void (*fn)(long done, long len));
void Read_cb_post_set(SHI_READ_CB *p, void (*fn)(void *arg), void *arg);
long Dvd_read_cb(DVDFileInfo *fi, void *addr, long len, long offset, void *cb, SHI_READ_CB *rcb);
void dol_80022F68(void *arg);
void Loading_mess_disp(long done, long len);
void dol_80023060(void *arg);
void Sys_task_send(long a);
void Sys_task_run_all(void);
void Sys_heap_free_all(void *heap);
void Snd_sys_init(void);
long Scr_fade_init(void);
void Sys_reset_func_set(void (*fn)(long a));
void Sys_soft_reset_ck(void);
long Scr_fade_draw(void);
void Snd_drv_exit(void);

long Boot_menu_main(long a);
long Rel_exec(long chara);
long Boot_title_mode(void);
long Boot_menu_move(void);
long Boot_menu_mode_select(void);
long Boot_menu_chara_select(void);
long Boot_menu_movie_checker(void);

void main(void) {
  uchar boot;

  &pGxt_page_buf; &pGxt_list; &Gxt_tex_id; &Gxt_clut_x; &Gxt_clut_y; &pGxt_tex; &pGxt_tlut;
  &pGxt_tlut_buf; &Boot_work; &Disp_work; &hmw; &Sys_conf; &Sys_work; &Pad_status;
  &Sys_heap; &G;
  Sys_reset_code_ck();
  memset(&Boot_work, 0, sizeof(DBG_MENU));
  Sys_os_init();
  CARDInit();
  boot = 0;
  Boot_work.boot = boot;
  Pad_lib_init();
  Sys_heap_create(0x1000000);
  Sys_hsd_init();
  OSGetTick();
  Sys_rand_init();
  Sys_work_init();
  Sys_trig_tbl_init();
  Sys_task_init();
  F_Init(0);
  F_CacheInit(0, 0);
  Dump_work_init(8);
  Aram_cache_init(200);
  Dvd_queue_init(16);
  Disp_work.Ofs_x = 7;
  Disp_work.Ofs_y = -2;
  memset(&hmw, 0, sizeof(HVQM_WORK));
  Sys_conf_init(&Sys_conf);
  Sys_work.Sys_mode = 2;
  Boot_work.chara = 0;
  Sys_work.Exit_code = 0;
  while (Sys_work.Sys_mode != 3) {
    Dvd_err_loop();
    switch (Sys_work.Sys_mode) {
    case 2:
      Boot_title_mode();
      break;
    case 1:
      Rel_exec(Boot_work.chara);
      break;
    case 0:
      Boot_menu_main(0);
      break;
    default:
      Sys_work.Sys_mode = 1;
      break;
    }
  }
  Sys_os_exit();
}

long Boot_menu_main(long a) {
  Sys_mem_report(3);
  Sys_debug_init(0);
  Sys_vi_start();
  Sys_work.Routine = 0;
  Sys_work.unk50 = 0;
  DEBUG_PRINT("debug menu %d", Sys_work.unk40);
  while (Sys_work.Routine >= 0) {
    Sys_work.Frame_rest = Sys_frame_wait(0);
    while (Sys_work.Frame_rest != 0) {
      Pad_status_read();
      Boot_menu_move();
      Sys_task_run(0, 5);
      Sys_task_run(5, 30);
      Sys_work.Frame_rest--;
    }
    Sys_render(0);
  }
  Sys_vi_stop();
  Sys_debug_exit();
  return 1;
}

long Boot_menu_move(void) {
  switch (Boot_work.step) {
  case 0:
    Boot_work.step++;
    Boot_work.menu = 0;
    Boot_work.cur = 0;
    break;
  case 1:
    switch (Boot_work.menu) {
    case 0:
      Boot_menu_mode_select();
      break;
    case 1:
      Boot_menu_chara_select();
      break;
    case 2:
      Boot_menu_movie_checker();
      break;
    case 3:
      Sys_work.Routine = -1;
      Sys_work.Sys_mode = 2;
      Sys_work.Exit_code = 0;
      Boot_work.step = 0;
      break;
    }
    break;
  case 0xF0:
    Boot_work.step = 0xF1;
    break;
  case 0xF1:
    Sys_work.Routine = -1;
    Sys_work.Sys_mode = 1;
    Sys_work.Exit_code = 0;
    Boot_work.step = 0;
    break;
  }
  return 1;
}

long Boot_menu_mode_select(void) {
  char *names[3] = {Boot_str_chara_sel_menu, Boot_str_movie_test, Boot_str_title_test};

  Dbg_printf(Boot_str_debug_menu);
  Dbg_printf(Boot_str_mode_sel);
  Dbg_printf(Boot_str_mode);
  Dbg_printf(Boot_str_line, names[Boot_work.cur]);
  if ((Pad_status.Down & PAD_BUTTON_RIGHT) || (Pad_status.Down & PAD_STICK_RIGHT)) {
    Boot_work.cur++;
    if (Boot_work.cur >= 3) {
      Boot_work.cur = 0;
    }
  } else if ((Pad_status.Down & PAD_BUTTON_LEFT) || (Pad_status.Down & PAD_STICK_LEFT)) {
    Boot_work.cur--;
    if (Boot_work.cur < 0) {
      Boot_work.cur = 2;
    }
  }
  if (Pad_status.Down & PAD_BUTTON_A) {
    Boot_work.menu = Boot_work.cur + 1;
    Boot_work.cur = 0;
  }
  if (Pad_status.Button & PAD_TRIGGER_Z) {
    if (Pad_status.Down & PAD_TRIGGER_Z) {
      Sys_conf.Flg ^= CONF_DEBUG_DISP;
    }
    if (Pad_status.Down & 0x100000) {
      Dbg_print_color_set(0xFF, 0xFF, 0xFF, 0);
    } else if (Pad_status.Down & 0x200000) {
      Dbg_print_color_set(0xFF, 0xFF, 0xFF, 0xFF);
    }
  }
  return 1;
}

#pragma push
#pragma pool_data off
long Boot_menu_chara_select(void) {
  Dbg_printf(Boot_str_debug_menu);
  Dbg_printf(Boot_str_chara_sel);
  Dbg_printf(Boot_str_sel_chara);
  if (Boot_work.chara == 0) {
    Dbg_printf(Boot_str_leon);
  } else {
    Dbg_printf(Boot_str_claire);
  }
  if ((Pad_status.Down & PAD_BUTTON_RIGHT) || (Pad_status.Down & PAD_STICK_RIGHT)) {
    Boot_work.chara = 1 - Boot_work.chara;
  } else if ((Pad_status.Down & PAD_BUTTON_LEFT) || (Pad_status.Down & PAD_STICK_LEFT)) {
    Boot_work.chara = 1 - Boot_work.chara;
  }
  if (Pad_status.Down & PAD_BUTTON_A) {
    Boot_work.cur = 0;
    Boot_work.step = 0xF0;
  }
  if (Pad_status.Down & PAD_BUTTON_B) {
    Boot_work.menu = 0;
    Boot_work.cur = 0;
  }
  return 1;
}
#pragma pop

long Boot_menu_movie_checker(void) {
  long threads;
  char *modes[4] = {Boot_str_640x320, Boot_str_high, Boot_str_middle, Boot_str_low};
  char *movies[4] = {Boot_mov_opn1stc, Boot_mov_r704l, Boot_mov_r704l2, Boot_mov_r704l3};

  &Sys_conf;
  switch (Boot_work.cur) {
  case 0:
    Boot_work.cur++;
    Boot_work.movie = 0;
    break;
  case 1:
    Dbg_printf(Boot_str_movie_checker);
    Dbg_printf(Boot_str_play_movie);
    Dbg_printf(Boot_str_line, modes[Boot_work.movie]);
    if ((Pad_status.Down & PAD_BUTTON_LEFT) || (Pad_status.Down & PAD_STICK_LEFT)) {
      Boot_work.movie--;
      if (Boot_work.movie < 0) {
        Boot_work.movie = 3;
      }
    } else if ((Pad_status.Down & PAD_BUTTON_RIGHT) || (Pad_status.Down & PAD_STICK_RIGHT)) {
      Boot_work.movie++;
      if (Boot_work.movie >= 4) {
        Boot_work.movie = 0;
      }
    }
    if (Pad_status.Down & PAD_BUTTON_B) {
      Boot_work.cur = 3;
    }
    if (Pad_status.Down & PAD_BUTTON_A) {
      Hvqm_init();
      Hvqm_open(movies[0]);
      Boot_work.cur++;
      threads = OSCheckActiveThreads();
    }
    break;
  case 2:
    Hvqm_start();
    if (Hvqm_state_get() == 0) {
      Hvqm_stop();
      Hvqm_close();
      Boot_work.cur--;
    }
    if ((Pad_status.Down & PAD_BUTTON_A) || (Pad_status.Down & PAD_BUTTON_B) || (Pad_status.Down & PAD_BUTTON_X) ||
        (Pad_status.Down & PAD_BUTTON_Y) || (Pad_status.Down & PAD_BUTTON_X) || (Pad_status.Down & PAD_BUTTON_START) ||
        (Pad_status.Down & PAD_TRIGGER_L) || (Pad_status.Down & PAD_TRIGGER_R)) {
      Hvqm_stop();
      Hvqm_close();
      Boot_work.cur--;
    }
    break;
  case 3:
    Boot_work.menu = 0;
    Boot_work.cur = 0;
    break;
  }
  return 1;
}

long Rel_exec(long chara) {
  REL_HEAD *buf;
  ulong size;
  REL_HEAD *mem;
  char *rels[2] = {Boot_rel_leon, Boot_rel_claire};
  SHI_READ_CB cb;
  DVDFileInfo fi;

  Sys_work.Chara = chara;
  if (DVDOpen(rels[chara], &fi) == 0) {
    return 0;
  }
  size = (fi.length + 0x1F) & ~0x1F;
  DEBUG_PRINT("rel size %x", size);
  buf = Sys_heap_alloc(&Sys_heap, size);
  D_put_init(0x40, 0);
  D_put_gx_init();
  Camera_ortho_task_set();
  Sys_debug_init(0);
  Sys_vi_start();
  Read_cb_init(&cb);
  Read_cb_pre_set(&cb, dol_80022F68, 0);
  Read_cb_prog_set(&cb, Loading_mess_disp);
  Read_cb_post_set(&cb, dol_80023060, 0);
  if (Dvd_read_cb(&fi, buf, size, 0, 0, &cb) < 0) {
    DVDClose(&fi);
    return 0;
  }
  DVDClose(&fi);
  Sys_vi_stop();
  Sys_debug_exit();
  D_put_exit();
  Sys_task_send(1);
  Sys_task_run_all();
  DEBUG_PRINT("rel %x bss size %x", buf, buf->bssSize);
  Sys_work.pRel = buf;
  mem = Sys_heap_alloc(&Sys_heap, buf->bssSize);
  DEBUG_PRINT("bss %x", mem);
  memset(mem, 0, buf->bssSize);
  OSLink(buf, mem);
  buf->prolog();
  buf->epilog();
  OSUnlink(buf);
  Sys_heap_free(&Sys_heap, mem);
  Sys_heap_free(&Sys_heap, buf);
  Sys_heap_free_all(&Sys_heap);
  Sys_trig_tbl_init();
  Sys_task_init();
  F_Init(0);
  F_CacheInit(0, 0);
  Dump_work_init(8);
  Aram_cache_init(200);
  Dvd_queue_init(16);
  Sys_work.Sys_mode = 2;
  Boot_work.boot = (Boot_work.chara ^ 1) | 0x10;
  return 1;
}

void Boot_reset(long a) {
  DEBUG_PRINT("debug menu init %d", a);
  if (Hvqm_state_get() == 1) {
    Hvqm_stop();
    Hvqm_close();
  }
  Boot_work.title_step = 0;
  Boot_work.sub = 0;
  Boot_work.disp = 0;
  Boot_work.bg = 0;
  Boot_work.r = Boot_work.g = Boot_work.b = 0;
}

#pragma push
#pragma pool_data off
long Boot_title_mode(void) {
  switch (Boot_work.cur) {
  case 0:
    if (Boot_work.boot) {
      Boot_work.chara = Boot_work.boot & 0xF;
      Sys_work.Sys_mode = 1;
      if (hmw.hv) {
        Hvqm_stop();
        Hvqm_close();
      }
    } else {
      Boot_work.title_step = Boot_work.sub = Boot_work.bg = Boot_work.disp = 0;
      Boot_work.select = 0;
      Boot_work.r = Boot_work.g = Boot_work.b = 0;
      Boot_work.snd = 0;
      Boot_work.cur++;
      Gxt_init(0);
      D_put_init(0x40, 0);
      D_put_gx_init();
      Tera_init();
      Camera_ortho_task_set();
      Boot_work.buf44 = Sys_heap_alloc(&Sys_heap, 0x70800);
      memset(Boot_work.buf44, 0, 0x70800);
      Boot_work.buf48 = Sys_heap_alloc(&Sys_heap, 0x4B000);
      memset(Boot_work.buf48, 0, 0x4B000);
      Sys_debug_init(0);
      Sys_vi_start();
      Snd_sys_init();
      Scr_fade_init();
      Sys_reset_func_set(Boot_reset);
    }
    break;
  case 1:
    Sys_work.Frame_rest = Sys_frame_wait(0);
    Sys_soft_reset_ck();
    Pad_status_read();
    Boot_title();
    Scr_fade_draw();
    Tera_draw();
    Sys_task_run(0, 5);
    Sys_task_run(5, 30);
    Sys_render(0);
    break;
  case 2:
    Sys_heap_free(&Sys_heap, Boot_work.buf44);
    Sys_heap_free(&Sys_heap, Boot_work.buf48);
    Boot_work.cur++;
    break;
  case 3:
    Sys_work.Sys_mode = 1;
    Sys_vi_stop();
    Sys_debug_exit();
    Snd_drv_exit();
    Boot_work.cur = 0;
    Sys_task_send(1);
    Sys_task_run_all();
    Tera_exit();
    D_put_exit();
    Gxt_exit();
    break;
  }
  return 1;
}
#pragma pop

/* Used by gx_tex.c. Log2 of the pixels per 16-bit word, by TIM pixel mode. */
ushort Gxt_pix_shift_tbl[8] = {2, 1, 0, 0, 0, 1, 2, 0};
char Boot_str_chara_sel_menu[] = "Character select";
char Boot_str_movie_test[] = "Movie Test";
char Boot_str_title_test[] = "Title Test";
char Boot_str_debug_menu[] = "\nRelocatable Module BIOHAZARD2 First DEBUG MENU\n\n";
char Boot_str_mode_sel[] = " [ Debug Mode Select ]\n";
char Boot_str_mode[] = " mode : ";
char Boot_str_line[] = "%s\n";
char Boot_str_chara_sel[] = " [ Character Select ]\n";
char Boot_str_sel_chara[] = " Select Character : ";
char Boot_str_leon[] = "LEON\n";
char Boot_str_claire[] = "CLAIRE\n";
char Boot_str_640x320[] = "640x320";
char Boot_str_high[] = "HIGH";
char Boot_str_middle[] = "MIDDLE";
char Boot_str_low[] = "LOW";
char Boot_mov_opn1stc[] = "zmovie/opn1stc.sfd";
char Boot_mov_r704l[] = "zmovie/r704l.sfd";
char Boot_mov_r704l2[] = "zmovie/r704l2.sfd";
char Boot_mov_r704l3[] = "zmovie/r704l3.sfd";
char Boot_str_movie_checker[] = "BIOHAZARD2 for GAMECUBE Movie Checker\n\n";
char Boot_str_play_movie[] = "Play movie : ";
char Boot_rel_leon[] = "leon.rel";
char Boot_rel_claire[] = "claire.rel";
