#include "re2.h"
#include "debug_print.h"
#include "gxt.h"
#include "heap.h"
#include "hsd_func.h"
#include "main.h"
#include "pad.h"
#include "prim.h"
#include "shi_han.h"
#include "sound.h"
#include "spr.h"
#include "sys.h"
#include "system.h"
#include "tera.h"

/* Sprite test mode. */

#pragma force_active on
long D_spr_test_59A38 = 0;
ulong Spr_test_flg = 0;
ulong Spr_test_tim_no = 0;
ulong Spr_test_init_flg = 0;
ulong Spr_test_cnt = 0;
short Spr_test_cnt2 = 0;
short Spr_test_ramp0 = 0;
short Spr_test_ramp1 = 0;
uchar Spr_test_rno = 0;
long Spr_test_start_flg = 0;
#pragma force_active reset

extern char *Spr_test_tim_tbl[];
extern float Spr_test_x;
extern float Spr_test_y;
extern float Spr_test_add_x;
extern float Spr_test_add_y;
extern float Spr_test_rate;
extern float Spr_test_rate_add;
extern char Spr_test_str_loop[];
extern char Spr_test_str_start[];
extern char Spr_test_str_espcore[];
extern char Spr_test_str_naka[];
extern char Spr_test_str_ot_mae[];
extern char Spr_test_str_ot_ato[];
extern char Spr_test_str_end[];

void Spr_test_init(void);
void TERA_Main00(long Mode);
long Spr_test_loop(void);
void Spr_test_disp_init(void);

long Spr_test_start(ulong *pFlg) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Sys_debug_init(0);
    Sys_vi_start();
    Init_scheduler();
    Spr_test_init();
    Sys_work.Routine++;
    break;
  case 1:
    Sys_work.Frame_rest = 0;
    Shi_frame_wait(0);
    Pad_status_read();
    *pFlg = (*pFlg & ~0xff) | 1;
    Sys_work.Routine++;
    Sys_task_run(5, 0x1e);
    Sys_task_run(0, 5);
    Sys_render(0);
    Sys_work.Frame_rest = HSD_PadGetRawQueueCount();
    while (Sys_work.Frame_rest != 0) {
      Pad_status_read();
      Sys_task_run(5, 0x1e);
      Sys_task_run(0, 5);
      Sys_work.Frame_rest--;
    }
    break;
  case 2:
    Sys_work.Routine++;
    break;
  case 3:
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    *pFlg &= ~0x200;
    Sys_work.Routine = Sys_work.unk50 = 0;
    break;
  }
  return Sys_work.Exit_code;
}

long Spr_test_main(long a) {
  DEBUG_PRINT("sprite test %d\n", a);
  Spr_test_flg &= 0xff;
  Spr_test_flg |= 0x200;
  Sys_work.Routine = Sys_work.unk50 = 0;
  func_153248();
  do {
    switch (Spr_test_flg & 0x3ff) {
    default:
      Spr_test_start(&Spr_test_flg);
      break;
    case 0:
      Spr_test_loop();
      break;
    case 1:
      Spr_test_loop();
      break;
    case 2:
      Sys_work.Exit_code = 1;
      Sys_work.Routine = -1;
      break;
    }
  } while (Sys_work.Routine != -1 || Sys_work.Exit_code != 1);
  Sys_work.Exit_code = Spr_test_flg;
  func_15324C();
  return Sys_work.Exit_code;
}

void Spr_test_init(void) {
  Tera_ent_init();
}

void TERA_Main00(long Mode) {
  POLY_FT4 Poly;
  LINE_G2 Line;
  long Rest;
  uchar *pBuf;
  long i, j, k, x, y;

  Pad_status_read();
  /* Compiled-out debug code. */
  if (0) {
    i++;
    j++;
    k++;
    x++;
    y++;
  }
  if (Mode != 0) {
    Pad_queue_flush(0);
    Scheduler();
  }
  Dbg_printf(Spr_test_str_loop, Spr_test_cnt);
  Rest = Tera_mem_rest_size();
  Dbg_printf(Spr_test_str_start, Rest);
  if (Spr_test_cnt < 2) {
    DEBUG_PRINT("rest %d\n", Rest);
  }
  if (Spr_test_init_flg == 0) {
    Spr_test_tim_no = 0;
    if (Tera_tex_load_bg(0, Spr_test_tim_tbl[Spr_test_tim_no]) == 0) {
      DEBUG_MES("Texture load error\n");
    }
    pBuf = Sys_heap_alloc(&Sys_heap, 0x105B8);
    if (Snd_file_load(Spr_test_str_espcore, pBuf, 4) != 0) {
      Spr_page_load(pBuf, 10, 0);
      Spr_page_load(pBuf + 0x54A0, 11, 0);
      Spr_page_load(pBuf + 0x7D40, 12, 0);
      Spr_page_load(pBuf + 0xA9E0, 13, 0);
      Spr_page_load(pBuf + 0xD2A0, 14, 0);
      Spr_page_load(pBuf + 0xE6E0, 15, 0);
    }
    Sys_heap_free(&Sys_heap, pBuf);
  }
  if (Pad_status_all.Down & PAD_BUTTON_A) {
    Spr_test_tim_no++;
    if (Spr_test_tim_tbl[Spr_test_tim_no] == 0) {
      Spr_test_tim_no = 0;
    }
    if (Tera_tex_load_bg(0, Spr_test_tim_tbl[Spr_test_tim_no]) == 0) {
      DEBUG_MES("Texture load error\n");
    }
  }
  Spr_test_cnt2++;
  if (0.01f >= Spr_test_rate) {
    Spr_test_rate_add = 0.01f;
  }
  if (1.0f <= Spr_test_rate) {
    Spr_test_rate_add = -0.01f;
  }
  Spr_test_rate += Spr_test_rate_add;
  if (Spr_test_x >= 640.0f) {
    Spr_test_add_x = -5.0f;
  }
  if (Spr_test_x <= 0.0f) {
    Spr_test_add_x = 5.0f;
  }
  Spr_test_x += Spr_test_add_x;
  if (Spr_test_y >= 480.0f) {
    Spr_test_add_y = -5.0f;
  }
  if (Spr_test_y <= 0.0f) {
    Spr_test_add_y = 5.0f;
  }
  Spr_test_y += Spr_test_add_y;
  if (Spr_test_init_flg == 1) {
    Tera_quad_set(10, 1, 320.0f, 240.0f, -16769022.0f, 640, 480, 0, 1.0f, 0xff, 0xff, 0xff, 0xff, 0xbb);
  }
  Poly.r0 = 0xff;
  Poly.g0 = 0xff;
  Poly.b0 = 0xff;
  Poly.code = 0xff;
  Poly.x0 = 10;
  Poly.y0 = 10;
  Poly.x1 = Poly.x0 + 0x100;
  Poly.y1 = Poly.y0;
  Poly.x2 = Poly.x0;
  Poly.y2 = Poly.y0 + 0xa8;
  Poly.x3 = Poly.x1;
  Poly.y3 = Poly.y2;
  Poly.u0 = 0;
  Poly.v0 = 0;
  Poly.u1 = 0xff;
  Poly.v1 = 0;
  Poly.u2 = 0;
  Poly.v2 = 0xff;
  Poly.u3 = 0xff;
  Poly.v3 = 0xff;
  Spr_esp_put(&Poly, 10, 200.0f, 4);
  Line.x0 = 0;
  Line.y0 = 0;
  Line.r0 = 0xff;
  Line.g0 = 0;
  Line.b0 = 0;
  Line.code = 0xff;
  Line.x1 = 640;
  Line.y1 = 480;
  Line.r1 = 0;
  Line.g1 = 0xff;
  Line.b1 = 0;
  Line.p1 = 0xff;
  switch (Spr_test_rno) {
  case 0:
    if (Spr_test_ramp0 == 0x80) {
      Spr_test_rno = 1;
    } else {
      Spr_test_ramp0++;
    }
    Spr_test_ramp1 = 0;
    break;
  case 1:
    if (Spr_test_ramp1 == 0x80) {
      Spr_test_rno = 2;
    } else {
      Spr_test_ramp1++;
    }
    break;
  case 2:
    if (Spr_test_ramp0 == 0) {
      Spr_test_rno = 3;
    } else {
      Spr_test_ramp0--;
    }
    break;
  case 3:
    if (Spr_test_ramp1 == 0) {
      Spr_test_rno = 0;
    } else {
      Spr_test_ramp1--;
    }
    break;
  }
  Rest = Tera_mem_rest_size();
  Dbg_printf(Spr_test_str_naka, Rest);
  Dbg_printf(Spr_test_str_ot_mae, Tera_mem_link_num());
  Tera_draw();
  Dbg_printf(Spr_test_str_ot_ato, Tera_mem_link_num());
  Rest = Tera_mem_rest_size();
  Dbg_printf(Spr_test_str_end, Rest);
  Spr_test_cnt++;
  Spr_test_init_flg = 1;
  Sys_task_run(0, 5);
  Sys_task_run(5, 0xf);
}

long Spr_test_loop(void) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Gxt_init(0);
    Spr_test_disp_init();
    Sys_debug_init(0);
    Sys_vi_start();
    Sys_work.Routine++;
  case 1:
    if (Spr_test_start_flg == 0) {
      Spr_test_start_flg = 1;
    }
    Sys_work.Frame_rest = 0;
    Shi_frame_wait(0);
    Sys_reset_ck(0);
    TERA_Main00(0);
    Sys_render(0);
    Sys_work.Frame_rest = HSD_PadGetRawQueueCount();
    while (Sys_work.Frame_rest != 0) {
      TERA_Main00(0);
      Sys_work.Frame_rest--;
    }
    break;
  case -1:
    Tera_exit();
    Gxt_exit();
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    Sys_work.Exit_code = 1;
    break;
  }
  return Sys_work.Exit_code;
}

void Spr_test_disp_init(void) {
  Dbg_print_pos_set(0x20, 0x20);
  Tera_init();
}

char *Spr_test_tim_tbl[] = {
  "cut/tim/stage1/rc1000.tim",
  "cut/tim/stage1/rc1001.tim",
  "cut/tim/stage1/rc1002.tim",
  "cut/tim/stage1/rc1003.tim",
  "cut/tim/stage1/rc1004.tim",
  "cut/tim/stage1/rc1005.tim",
  "cut/tim/stage1/rc1006.tim",
  "cut/tim/stage1/rc1007.tim",
  "cut/tim/stage1/rc1008.tim",
  "cut/tim/stage1/rc1009.tim",
  NULL,
};
float Spr_test_x = 320.0f;
float Spr_test_y = 240.0f;
float Spr_test_add_x = 5.0f;
float Spr_test_add_y = 5.0f;
float Spr_test_rate = 1.0f;
float Spr_test_rate_add = 0.01f;
char Spr_test_str_loop[] = "sprite test mainLoop %d .\n";
char Spr_test_str_start[] = "start memory buffer resti size : [ %d ]\n";
char Spr_test_str_espcore[] = "common/datu/espcore.bin";
char Spr_test_str_naka[] = "naka  memory buffer resti size : [ %d ]\n";
char Spr_test_str_ot_mae[] = "[ TERA_Main00 ] ot Mae memory Link Num: [ %d ]\n";
char Spr_test_str_ot_ato[] = "[ TERA_Main00 ] ot Ato memory Link Num: [ %d ]\n";
char Spr_test_str_end[] = "end   memory buffer resti size : [ %d ]\n";
