#include "re2.h"
#include "byteorder.h"
#include "d_put.h"
#include "debug_print.h"
#include "em_sub.h"
#include "esp.h"
#include "gc_misc.h"
#include "gx_func.h"
#include "gx_model.h"
#include "gxt.h"
#include "heap.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "mem_card.h"
#include "moji.h"
#include "movie.h"
#include "om.h"
#include "os_func.h"
#include "pad.h"
#include "sca.h"
#include "sce.h"
#include "screens.h"
#include "shi_han.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "sys.h"
#include "system.h"
#include "tera.h"

#pragma cplusplus on

extern "C" {
long D_main_7E68;
long Load_err;
char D_main_7E70;
char Vloop_bak;
char D_main_7E72;
char D_main_7E73;
long D_main_7E74;
long Play_time;
char D_main_7E7C;
uchar Subtitle_y;
char Movie_rtn;
char D_main_7E7F;
char D_main_7E80[5];
char D_room_7E85;
char D_main_7E86;
char Life_full_flg;
char Next_bg_flg;
char D_main_7E89[2];
char Blood_clut;
char D_main_7E8C;
char D_main_7E8D;
char Hard_flg;
char D_main_7E8F;
long Draw_wait;
long D_main_7E94;
char D_main_7E98;
char D_main_7E99;
char Bow_gas_flg;
char D_main_7E9B;
long Vloop_old;
long Sce_skip_flg;
long D_main_7EA4;
uchar Room_cut_tbl[0x3800];  /* room cut table (common/bin/roomcut.bin), one offset per stage/room/cut */
long Main_i;
long Main_j;
long Bg_tex_mode;
long Set_door_flg;
uchar Curtain_vol_flg;
char D_main_B6B9[3];
long Fade_disp_cnt;
uchar D_main_B6C0[0xA8];    /* unused */
long Room_init_flg;
uchar D_main_B76C[0x38];    /* unused */
MATRIX GsMWSMATRIX;              /* mirrored world-to-screen matrix */
MATRIX GsWSMATRIX;           /* world-to-screen matrix */
uchar D_main_B7E4[6];       /* unused */
char Game_req_flg;
uchar D_main_B7EB[0x15];    /* unused */
long Mirror_draw_flg;                /* mirror pass active */
long D_main_B804;           /* unused */
ulong Mirror_wep[8];     /* mirror weapon parts */
}

#pragma cplusplus off

char Start_wep_no = -1;
char All_wep_flg = -1;
char Us_flg = 1;
MATRIX GsIDMATRIX = {{{4096, 0, 0}, {0, 4096, 0}, {0, 0, 4096}}, {0, 0, 0}};
MATRIX LIGHTMATRIX = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0, 0}};  /* light matrix */
MATRIX COLORMATRIX = {{{0, 0, 0}, {0, 0, 0}, {0, 0, 0}}, {0, 0, 0}};  /* color matrix */
/* Curtain tiles: two bars, one tile per frame buffer each. */
TILE Curtain_tile[2][2] = {
  {{0, 0, 0, 0, 0, 0, 0, 320, 24}, {0, 0, 0, 0, 0, 0, 0, 320, 24}},
  {{0, 0, 0, 0, 0, 0, 216, 320, 25}, {0, 0, 0, 0, 0, 0, 216, 320, 25}},
};
/* Pause tiles. */
TILE Pause_tile[2] = {
  {0, 0, 0, 0, 0, 0, 0, 640, 480},
  {0, 0, 0, 0, 0, 0, 0, 640, 480},
};
char Main_str_paused[] = "Paused";
char Main_str_espdat1[] = "common/bin/espdat1.bin";
char Main_str_roomcut[] = "common/bin/roomcut.bin";
char Main_str_font0[] = "common/datu/font0.adt";
char Main_str_file[] = "main.c";
char Main_str_font1[] = "common/datu/font1.adt";
char Main_str_tex2p[] = "common/datu/tex2p.tim";
char Main_str_tex3p[] = "common/datu/tex3p.tim";
char Main_str_rc20a3_0[] = "common/datu/rc20a3_0.tim";
char Main_str_rc2000[] = "common/bin/rc2000_.adt";
char Main_str_rc2168[] = "common/bin/rc2168_.adt";

void Init_main(void);
void InitGeom_func(void);
void Bg_draw(void);

/* Curtain tiles: two bars, one tile per frame buffer each. */
#define CURTAIN(n) (Curtain_tile[n][pG->Cbuf_id])

void Main_loop(void);
void Swap_Cbuff_skip(void);
void Swap_Cbuff(void);

void Swap_Cbuff_skip(void);
void Swap_Cbuff(void);
void Fade_draw(void);

long Bio2_main(void) {
  MAIN_WORK *pMain;
  GLOBAL *pG;
  ulong *p;

  pMain = &Main;
  pG = &G;
  Sys_work.Routine = Sys_work.unk50 = 0;
  do {
    Vloop_old = pMain->Vloop;
    switch (Sys_work.Routine) {
    case 0:
      Sys_work.Exit_code = 0;
      Gxt_init(0);
      D_put_init(0x40, 0);
      Shi_init();
      D_put_gx_init();
      Camera_ortho_task_set();
      Camera_persp_task_set(1);
      p = (ulong *)Sys_task_add(10, Bg_draw_task, 0x38);
      if (p) {
        *p = 0;
      }
      p = (ulong *)Sys_task_add(15, Model_draw_task, 0x38);
      if (p) {
        *p = 0;
      }
      p = (ulong *)Sys_task_add(18, Mirror_draw_task, 0x38);
      if (p) {
        *p = 0;
      }
      p = (ulong *)Sys_task_add(20, Efb_draw_task, 0x38);
      if (p) {
        *p = 0;
      }
      p = (ulong *)Sys_task_add(25, Model_draw_late_task, 0x38);
      if (p) {
        *p = 0;
      }
      p = (ulong *)Sys_task_add(26, Floor_draw_task, 0x38);
      if (p) {
        *p = 0;
      }
      Sys_work.pFloor_task = (struct SHIBA_TASK *)p;
      p = (ulong *)Sys_task_add(5, Dbg_menu_init_task, 0x38);
      if (p) {
        *p = 0;
        Sys_task_call(p);
      }
      Init_system();
      Sys_debug_init(0);
      Sys_vi_start();
      VIWaitForRetrace();
      Sys_reset_func_set((void (*)(long))Game_reset);
      Sys_work.Routine++;
    case 1:
      if (Sys_work.Shake_flg) {
        Disp_work.Ofs_x = 7;
        Disp_work.Ofs_y = -2;
        D_put_cam_ofs_all(Disp_work.Ofs_x, Disp_work.Ofs_y);
        Sys_work.Shake_flg = 0;
      }
      Sys_work.Frame_rest = Sce_skip_flg & 0xf;
      Sys_frame_wait(Main.Vloop);
      Sys_soft_reset_ck();
      Dvd_err_loop();
      if (Movie_rtn == 0x7f) {
        Movie_rtn = 0;
      }
      if (Movie_rtn) {
        if (Draw_wait) {
          Draw_wait--;
          if (Draw_wait < 0) {
            Draw_wait = 0;
          }
        }
        if (!Movie_task()) {
          GXInvalidateTexAll();
          G.System_flg &= ~SYS_MOVIE;
          Main.Vloop = 2;
          Bg_set_mode(0, 0);
          Draw_wait = 6;
          Movie_rtn = 0x7f;
          if (Sce_skip_flg & 0x20) {
            Snd_bgm_resume();
            Snd_bgm_queue_flush();
            Sce_skip_flg = 0;
            Main.Bg_chg_flg = 1;
          }
          if (Fade_time[0]) {
            Fade_rtn = 1;
          }
          D_put_efb_ctr(0x13);
        }
      } else {
        do {
          if (Draw_wait) {
            Draw_wait--;
            if (Draw_wait < 0) {
              Draw_wait = 0;
            }
          }
          Main_loop();
          if (Sce_skip_flg) {
            Swap_Cbuff_skip();
            Tera_list_clr();
          }
        } while ((Sce_skip_flg & 0xf) == 2);
        if (Sce_skip_flg == 1) {
          Draw_wait = 4;
          Sce_skip_flg = 0x12;
          D_put_efb_ctr(0x13);
        } else if (Sce_skip_flg & 0x10) {
          Pad_queue_flush(0);
          Snd_bgm_resume();
          Snd_bgm_queue_flush();
          Sce_skip_flg = 0;
          Draw_wait = 4;
          Main.Bg_chg_flg = 1;
          D_put_efb_ctr(0x13);
        }
        Swap_Cbuff();
      }
      Sys_render(1);
      break;
    case -1:
      Snd_drv_exit();
      Rumble_clear();
      Pad_rumble_off();
      D_put_exit();
      Shi_exit();
      Tera_exit();
      Gxt_exit();
      Sys_task_send(1);
      Sys_task_run_all();
      Sys_vi_stop();
      Sys_debug_exit();
      Pad_mode_select(1);
      Sys_work.Exit_code = 1;
      break;
    }
  } while (Sys_work.Routine != -1 || Sys_work.Exit_code != 1);
  return 1;
}

void Main_loop(void) {
  MAIN_WORK *pMain;
  GLOBAL *pG;
  ENEMY_WORK **ppEm;
  ENEMY_WORK *pEm;
  long n;

  pMain = &Main;
  pG = &G;
  pG->pOt0 = pG->Ot0[pG->Cbuf_id];
  pG->pOt1 = pG->Ot1[pG->Cbuf_id];
  pG->pOt2 = pG->Ot2[pG->Cbuf_id];
  pMain->pBg = &pMain->Bg[pG->Cbuf_id];
  if ((G.System_flg & SYS_GAME) && !Main.Bg_chg_flg && !Game.Doordemo_flg && !(G.Stop_flg & STOP_PAD) &&
      !(G.System_flg & (SYS_DOOR | SYS_ENDING | SYS_DEMO | SYS_MOVIE)) &&
      (G.Status_flg & (STAT_CUT_CHANGED | STAT_EVENT)) == 0) {
  }
  pMain->Padoff_stop_flg = 0;
  Pad_set();
  if (G.System_flg & SYS_GAME) {
    if (Main.Vloop == 2) {
      Play_time += 2;
    } else {
      Play_time++;
    }
  }
  if (((G.Status_flg & STAT_EVENT, G.System_flg & SYS_GAME) && !Main.Bg_chg_flg && D_main_7EA4 != 999 &&
       !Game.Doordemo_flg &&
       !(G.Stop_flg & STOP_PAD) && !(G.System_flg & (SYS_DOOR | SYS_ENDING | SYS_DEMO | SYS_MOVIE)) &&
       !(G.Status_flg & (STAT_CUT_CHANGED | STAT_EVENT)) && Fade_status(0)) ||
      Snd_work.idle_state) {
    if (!Main.Pause_ok) {
      if (Pad_status[0].Err < 0) {
        Main.Pause_ok = 1;
        Snd_bgm_pause(0);
        Rumble_clear();
      }
    } else if (Pad_status[0].Err < 0 && !Snd_work.idle_state) {
      Moji_mode_init();
      if (!(G.System_flg & SYS_DIE_SPR)) {
        Psp_trans();
      }
      for (ppEm = G.pEnemy; ppEm != G.ppEnemy_end; ppEm++) {
        pEm = *ppEm;
        G.pEm = pEm;
        if (pEm->Be_flg & BE_ACTIVE) {
          Joint_trans2(pEm, pEm->pSin_parts_ptr, pEm->Be_flg, &pEm->Pos_x);
          if (G.Status_flg & STAT_MIRROR) {
            Mirror_trans(pEm);
          }
        }
      }
      Om_trans();
      Kage_work_sort();
      Kage_work9_sort();
      Trans_pointer_set();
      Prim_trans();
      Pause_tile[pG->Cbuf_id].code = 2;
      Pause_tile[pG->Cbuf_id].tag = 0;
      Pause_tile[pG->Cbuf_id].r0 = 0;
      Spr_tile_put(&Pause_tile[pG->Cbuf_id], 0, 0);
      Print14(0x76, 0x6b, 0, 0, Main_str_paused);
      Moji_trans_main();
      return;
    } else if (Snd_work.idle_state) {
      Pause_tile[pG->Cbuf_id].code = 2;
      Pause_tile[pG->Cbuf_id].tag = 2;
      Pause_tile[pG->Cbuf_id].r0 = Snd_work.idle_alpha;
      Snd_work.idle_alpha += 5;
      if (Snd_work.idle_alpha >= 0xff) {
        Snd_work.idle_alpha = 0xff;
        Main.Bg_mode = 2;
        D_put_efb_ctr(0x13);
      }
      if (G.Padd || ((G.Status_flg & STAT_EVENT) && !(G.Status_flg & STAT_STATUS_SCREEN)) ||
          (G.System_flg & SYS_PL_DEAD)) {
        DEBUG_PRINT("Pad %x %x %x %x %x %x\n", G.Key, G.Key_old, G.Key_trg, G.Padd, G.Padd1_trg, G.Padd_trg);
        Snd_work.idle_key = 1;
        Snd_work.idle_state = 2;
        if (Snd_work.idle_step) {
          Snd_work.idle_step = 3;
        }
        Main.Bg_mode = Snd_work.idle_bg_mode;
        Pad_status_all.Button = Pad_status_all.Trg = Pad_status_all.Down = 0;
        G.Key_old = G.Key;
        G.Key_trg = G.Padd1_trg = G.Padd_trg = G.Padd = 0;
      }
      if (Snd_work.idle_alpha >= 0xff && Snd_work.idle_state <= 1) {
        Moji_mode_init();
        Print14(0x76, 0x6b, 0, 0, Main_str_paused);
        Moji_trans_main();
        n = 0;
        D_put_spr_start(2, 0, 0xf);
        D_put_spr_flg_on(0x25);
        D_put_spr_pos_set(0, 0x108);
        D_put_spr_rgb_set(0, 0, 0);
        D_put_spr_size_set(0x280, 0xd8);
        D_put_spr_end();
      } else {
        n = 2;
      }
      D_put_spr_start(n, 0, 0xf);
      D_put_spr_flg_on(0x25);
      D_put_spr_pos_set(0, 0);
      D_put_spr_rgb_set(0, 0, 0);
      D_put_spr_alpha_set(Snd_work.idle_alpha);
      D_put_spr_size_set(0x280, 0x1e0);
      D_put_spr_end();
      if (Snd_work.idle_alpha >= 0xff && Snd_work.idle_state == 1) {
        return;
      }
    } else {
      Main.Pause_ok = 0;
      Snd_bgm_pause(1);
    }
  } else {
    Main.Pause_ok = 0;
  }
  Trans_pointer_set();
  Moji_mode_init();
  Scheduler();
  Sys_task_run(0, 5);
  Sys_task_run(5, 10);
  pG->Status_flg &= ~(STAT_ACTION_TRG | STAT_CUT_CHANGED);
  if (G.System_flg & SYS_DOOR_FADE) {
    if (Fade_status(0)) {
      Fade_adjust(0, 0x1f, 0x80808, 0);
    }
    pMain->Fade[0].T[pG->Cbuf_id].code = 2;
    pMain->Fade[0].T[pG->Cbuf_id].tag = pMain->Fade[0].Hrate & 3;
    Spr_fade_put(&pMain->Fade[0].T[pG->Cbuf_id], 100, 0);
    if (--pMain->Fade[0].Kido < 0) {
      G.System_flg &= ~SYS_DOOR_FADE;
    }
    return;
  }
  Moji_trans_main();
  Fade_draw();
  Xa_control();
  Vloop_bak = Main.Vloop;
}

void Init_system(void) {
  MAIN_WORK *pMain;
  GLOBAL *pG;

  pMain = &Main;
  pG = &G;
  Sys_work.Flg |= SYSF_NO_RESET;
  Draw_wait = 4;
  Init_scheduler();
  G.System_flg |= SYS_US;
  InitGeom();
  Pad_mode_select(2);
  Tera_init();
  Game_state_clr(0);
  pG->Cbuf_id = 0;
  Volume_Se = 100;
  Volume_Bgm = 100;
  Main.Key_idx = 0;
  pMain->Rect[0] = 0;
  pMain->Rect[1] = Swap_half32(0xf00140);
  Moji_init();
  Trans_work_init();
  Trans_work_clr();
  Task_execute(0, Init_main);
  Task_execute(1, InitGeom_func);
  Task_execute(2, InitGeom_func);
  SetGeomOffset(0xa0, 0x78);
}

void InitGeom_func(void) {
  Task_exit();
}

void Init_main(void) {
  MAIN_WORK *pMain;
  long n;
  uchar *p;
  uchar t;

  pMain = &Main;
  switch (pCtcb->Routine) {
  case 0:
    Vram_clr(0, 0, 0x400, 0x200);
    Bg_set_mode(2, 0);
    for (Main_i = 0; Main_i < 4; Main_i++) {
      for (Main_j = 0; Main_j < 2; Main_j++) {
        pMain->Fade[Main_i].T[Main_j].x0 = 0;
        pMain->Fade[Main_i].T[Main_j].y0 = 0;
        pMain->Fade[Main_i].T[Main_j].w = 320;
        pMain->Fade[Main_i].T[Main_j].h = 240;
        pMain->Fade[Main_i].T[Main_j].code = 0;
        pMain->Fade[Main_i].T[Main_j].r0 = 0;
        pMain->Fade[Main_i].T[Main_j].g0 = 0;
        pMain->Fade[Main_i].T[Main_j].b0 = 0;
      }
    }
    pCtcb->Routine = 1;
    Snd_sys_init();
    Loading_mess_disp(0, 0);
    Task_sleep(1);
    break;
  case 1:
    if (!Adt_load(Main_str_font0, Free_work_buf + 0x1a000, 4)) {
      Load_error(Main_str_file, 0x524);
      break;
    }
    if (!Tera_tex_load(0x50, Free_work_buf + 0x1a000, 1, 0)) {
      DEBUG_MES("Texture load error\n");
      break;
    }
    Gxt_tlut_move(0x100, 0x1e0, 0, 0x140);
    if (!Adt_load(Main_str_font1, Free_work_buf + 0x1a000, 4)) {
      Load_error(Main_str_file, 0x52e);
      break;
    }
    if (!Tera_tex_load(0x51, Free_work_buf + 0x1a000, 1, 0)) {
      DEBUG_MES("Texture load error\n");
      break;
    }
    Gxt_tlut_move(0x100, 0x1e0, 0, 0x140);
    Gxt_tlut_move(0x100, 0x1e1, 0, 0x141);
    Gxt_tlut_move(0x100, 0x1e2, 0, 0x142);
    Gxt_tlut_move(0x100, 0x1e3, 0, 0x143);
    Gxt_tlut_move(0x100, 0x1e4, 0, 0x144);
    if (!Snd_file_load(Main_str_tex2p, Free_work_buf + 0x1a000, 4)) {
      Load_error(Main_str_file, 0x53c);
      break;
    }
    Spr_page_load(Free_work_buf + 0x1a000, 10, 0);
    if (!Snd_file_load(Main_str_tex3p, Free_work_buf + 0x1a000, 4)) {
      Load_error(Main_str_file, 0x542);
      break;
    }
    Spr_page_load(Free_work_buf + 0x1a000, 11, 0);
    Main.Pollhost_flg = 2;
    Snd_common_load();
    pCtcb->Routine = 2;
  case 2:
    if (!Snd_load_ck(1)) {
      Loading_mess_disp(0, 0);
      break;
    }
    D_put_text_select(0);
    D_put_text_flg_on(0x80);
    D_put_text_flg_on(0);
    if (!Main.Pollhost_flg) {
      Task_sleep(1);
      break;
    }
    func_34000();
    for (Main_i = 0; Main_i < 2; Main_i++) {
      for (Main_j = 0; Main_j < 2; Main_j++) {
        Curtain_tile[Main_i][Main_j].code |= 2;
      }
    }
    D_main_7E99 = 0;
    Dvd_part_read(Main_str_espdat1, Esp_dat_buf, 0, 0x3800, 4);
    for (n = 0; n < 0xe00; n++) {
      p = (uchar *)&((ulong *)Esp_dat_buf)[n];
      t = p[3];
      p[3] = p[0];
      p[0] = t;
      t = p[2];
      p[2] = p[1];
      p[1] = t;
    }
    Dvd_part_read(Main_str_roomcut, Room_cut_tbl, 0, 0x3800, 4);
    for (n = 0; n < 0xe00; n++) {
      p = (uchar *)&((ulong *)Room_cut_tbl)[n];
      t = p[3];
      p[3] = p[0];
      p[0] = t;
      t = p[2];
      p[2] = p[1];
      p[1] = t;
    }
    G.Last_stage_no = 0;
    if (!OSGetSoundMode()) {
      G.Sound_mode = SOUND_STEREO;
      Snd_out_mode = 1;
    } else {
      G.Sound_mode = 0;
      Snd_out_mode = 2;
    }
    Snd_sys_stereo(G.Sound_mode & SOUND_STEREO);
    G.Random = 0xd2706ca4;
    Config_data_set((struct CONFIG_DATA *)Config_data, Main.Key_idx, Snd_out_mode, Volume_Bgm, Volume_Se,
                    G.Sound_mode, G.Option_flg);
    Sys_work.Flg &= ~SYSF_NO_RESET;
    Card_boot_ck();
    G.System_flg |= 2;
    Task_chain(Title);
  }
}

void Swap_Cbuff_skip(void) {
  Snd_se_call();
  if (!(G.Status_flg & STAT_PL_BUSY) && G.Cut_no != G.Next_cut_no) {
    Main.Bg_chg_flg = 1;
  }
  if (!Main.Bg_mode) {
    if (Main.Bg_chg_flg) {
      G.Cut_no_old = G.Cut_no;
      DEBUG_PRINT("Cut %d <- %d\n", G.Next_cut_no, G.Cut_no);
      G.Cut_no = G.Next_cut_no;
      G.Cccut = Ccut_serach(G.Cut_no);
      Bg_tex_mode = 1;
      D_main_7E98 = 0;
      G.Status_flg |= STAT_CUT_CHANGED;
      Rdt_read_flg = 0;
      if (G.System_flg & SYS_MOVIE) {
        goto end;
      }
    } else {
      DEBUG_PRINT("Cut %d\n", G.Cut_no);
    }
  }
end:
  G.Cbuf_id ^= 1;
  if (!(G.System_flg & SYS_MOVIE)) {
    Main.Bg_chg_flg = 0;
  }
}

void Swap_Cbuff(void) {
  MAIN_WORK *pMain;
  GLOBAL *pG;

  pMain = &Main;
  pG = &G;
  Snd_se_call();
  if (!(G.Status_flg & STAT_PL_BUSY) && pG->Cut_no != pG->Next_cut_no) {
    pMain->Bg_chg_flg = 1;
  }
  if (!pMain->Bg_mode) {
    if (pMain->Bg_chg_flg) {
      Bg_draw();
      if (Bg_read_err_ck()) {
        return;
      }
      G.Status_flg |= STAT_CUT_CHANGED;
      Rdt_read_flg = 0;
      if (G.System_flg & SYS_MOVIE) {
        goto end;
      }
      goto end2;
    } else if (pG->Scrl_y) {
      Spr_bg_scrl_req(pG->Scrl_y);
    } else {
      Spr_bg_req();
    }
  }
  if (pMain->Bg_mode == 2) {
  }
end:
end2:
  pG->Cbuf_id ^= 1;
  if (!(G.System_flg & SYS_MOVIE)) {
    pMain->Bg_chg_flg = 0;
  }
}

void Bg_set_mode(ulong Mode, ulong Rgb) {
  MAIN_WORK *pMain;
  ulong i;

  pMain = &Main;
  pMain->Bg_mode = Mode;
  if (Mode == 2) {
    for (i = 0; i < 2; i++) {
      *(ulong *)&pMain->Bg[i].r0 = Rgb;
      *(ulong *)&pMain->Bg[i].x0 = 0;
      *(ulong *)&pMain->Bg[i].w = Swap_half32(0xf00140);
    }
  } else {
    for (i = 0; i < 2; i++) {
      *(ulong *)&pMain->Bg[i].r0 = 0;
      *(ulong *)&pMain->Bg[i].x0 = 0;
      *(ulong *)&pMain->Bg[i].w = Swap_half32(0xf00140);
    }
  }
}

void Bg_load(void) {
  long n;
  ulong Size;
  uchar *p;
  long Ret;

  n = G.Cut_no + (G.Room_no + (G.Stage_no << 5) << 4);
  Size = ((ulong *)Room_cut_tbl)[n + 1] - ((ulong *)Room_cut_tbl)[n];
  p = (uchar *)Sys_heap_alloc(&Sys_heap, Size);
  if (p) {
    if (!Dvd_part_read(Main_str_roomcut, p, ((ulong *)Room_cut_tbl)[n], Size, 4)) {
      Load_err = 11;
      Load_error(Main_str_file, 0x76d);
      return;
    }
    Load_err = 0;
    Ret = Adt_unpack_mem(p, BG_ADR + 0x14);
    Sys_heap_free(&Sys_heap, p);
    D_main_7E98 = 0;
    *(ulong *)&BG_ADR[0] = 0x10000000;
    *(ulong *)&BG_ADR[4] = 0x2000000;
    *(ulong *)&BG_ADR[8] = Swap32(0x1e00c);
    *(ulong *)&BG_ADR[0xc] = 0;
    *(ulong *)&BG_ADR[0x10] = Swap32(0xf00100);
    if (Tera_tex_load(0xbb, BG_ADR, 1, 0) == 0) {
      DEBUG_MES("Texture load error\n");
    }
    *(ulong *)&BG_ADR[0x1e000] = 0x10000000;
    *(ulong *)&BG_ADR[0x1e004] = 0x2000000;
    *(ulong *)&BG_ADR[0x1e008] = Swap32(0xa00c);
    *(ulong *)&BG_ADR[0x1e00c] = 0;
    *(ulong *)&BG_ADR[0x1e010] = Swap32(0xa00080);
    if (Tera_tex_load(0xbc, BG_ADR + 0x1e000, 1, 0) == 0) {
      DEBUG_MES("Texture load error\n");
    }
    Bg_tex_mode = 1;
    switch (G.Stage_no) {
    case 1:
      switch (G.Room_no) {
      case 10:
        switch (G.Cut_no) {
        case 3:
          if (Tera_tex_load(0xbb, Main_str_rc20a3_0, 0, 0) == 0) {
            DEBUG_MES("Texture load error\n");
          }
          break;
        }
        break;
      }
      break;
    }
  }
}

void Bg_draw(void) {
  GLOBAL *pG;

  pG = &G;
  Sys_work.Draw_flg |= 0x1000;
  Pad_rumble_off();
  if (Main.Bg_chg_flg != 2) {
    pG->Cut_no_old = pG->Cut_no;
    DEBUG_PRINT("Cut %d <- %d\n", pG->Next_cut_no, pG->Cut_no);
    pG->Cut_no = pG->Next_cut_no;
    pG->Cccut = Ccut_serach(pG->Cut_no);
    Bg_load();
    if (Bg_read_err_ck()) {
      return;
    }
    if (!(G.System_flg & SYS_DIE_SPR)) {
      Psp_set();
    }
    if (G.Stage_no == 1 && G.Room_no == 0 && G.Cut_no == 11) {
      if (!Adt_load(Main_str_rc2000, BG_ADR + 0x14, 4)) {
        Load_error(Main_str_file, 0x7f6);
        return;
      }
      *(ulong *)&BG_ADR[0] = 0x10000000;
      *(ulong *)&BG_ADR[4] = 0x2000000;
      *(ulong *)&BG_ADR[8] = Swap32(0x1e00c);
      *(ulong *)&BG_ADR[0xc] = 0;
      *(ulong *)&BG_ADR[0x10] = Swap32(0xf00100);
      if (Tera_tex_load(0xbd, BG_ADR, 1, 0) == 0) {
        DEBUG_MES("Texture load error\n");
      }
      *(ulong *)&BG_ADR[0x1e000] = 0x10000000;
      *(ulong *)&BG_ADR[0x1e004] = 0x2000000;
      *(ulong *)&BG_ADR[0x1e008] = Swap32(0xa00c);
      *(ulong *)&BG_ADR[0x1e00c] = 0;
      *(ulong *)&BG_ADR[0x1e010] = Swap32(0xa00080);
      if (Tera_tex_load(0xbe, BG_ADR + 0x1e000, 1, 0) == 0) {
        DEBUG_MES("Texture load error\n");
      }
      Bg_tex_mode = 1;
    } else if (G.Stage_no == 1 && G.Room_no == 0x16 && G.Cut_no == 8) {
      if (!Adt_load(Main_str_rc2168, BG_ADR + 0x14, 4)) {
        Load_error(Main_str_file, 0x814);
        return;
      }
      *(ulong *)&BG_ADR[0] = 0x10000000;
      *(ulong *)&BG_ADR[4] = 0x2000000;
      *(ulong *)&BG_ADR[8] = Swap32(0x1e00c);
      *(ulong *)&BG_ADR[0xc] = 0;
      *(ulong *)&BG_ADR[0x10] = Swap32(0xf00100);
      if (Tera_tex_load(0xbd, BG_ADR, 1, 0) == 0) {
        DEBUG_MES("Texture load error\n");
      }
      *(ulong *)&BG_ADR[0x1e000] = 0x10000000;
      *(ulong *)&BG_ADR[0x1e004] = 0x2000000;
      *(ulong *)&BG_ADR[0x1e008] = Swap32(0xa00c);
      *(ulong *)&BG_ADR[0x1e00c] = 0;
      *(ulong *)&BG_ADR[0x1e010] = Swap32(0xa00080);
      if (Tera_tex_load(0xbe, BG_ADR + 0x1e000, 1, 0) == 0) {
        DEBUG_MES("Texture load error\n");
      }
      Bg_tex_mode = 1;
    } else {
      Spr_bg_tex_free();
    }
  }
  SetGeomScreen(pG->pRoom->pRcut[pG->Cut_no].ViewR >> 7);
  Camera_fov_set(0, pG->pRoom->pRcut[pG->Cut_no].ViewR & 0x7f);
  Set_view(pG->pRoom->pRcut[pG->Cut_no].View_p, pG->pRoom->pRcut[pG->Cut_no].View_r);
  Camera_pos_set(0, pG->pRoom->pRcut[pG->Cut_no].View_p, pG->pRoom->pRcut[pG->Cut_no].View_r);
}

void Fade_set(ushort A0, short Add, ulong Mask, ulong Pri) {
  FADE *pF;
  ulong r;
  ulong g;
  ulong b;

  pF = &Main.Fade[(uchar)A0];
  pF->Add = Add;
  pF->Hrate = A0 >> 8;
  pF->Pri = Pri;
  if (Mask & 4) {
    r = 0xff;
  } else {
    r = 0;
  }
  pF->Mask_r = r;
  if (Mask & 2) {
    g = 0xff;
  } else {
    g = 0;
  }
  pF->Mask_g = g;
  if (Mask & 1) {
    b = 0xff;
  } else {
    b = 0;
  }
  pF->Mask_b = b;
  pF->Xy = 0;
  pF->Wh = Swap_half32(0xf00140);
  if (Add >= 0) {
    pF->Kido = 0;
  } else {
    pF->Kido = Add + 0x8000U;
  }
}

void Fade_adjust(ulong No, ulong Kido, ulong Rgb, RECT8 *Rect) {
  FADE *pF;
  GLOBAL *pG;

  pF = &Main.Fade[No];
  pG = &G;
  pG = pG;
  Rgb |= pF->T[0].code << 24;
  pF->Kido = Kido;
  *(ulong *)&pF->T[pG->Cbuf_id].r0 = Swap32(Rgb);
  if (Rect) {
    pF->Xy = Rect->Xy;
    pF->Wh = Rect->Wh;
  } else {
    pF->Xy = 0;
    pF->Wh = Swap_half32(0xf00140);
  }
}

void Fade_off(ulong No) {
  Main.Fade[No].Kido = -1;
}

ulong Fade_status(ulong No) {
  return (ulong)(short)Main.Fade[No].Kido >> 31;
}

void Fade_draw(void) {
  GLOBAL *pG;
  FADE *pF;
  long Vol;
  ulong c;
  long i;
  ulong k;
  uchar Kido;
  ulong Xa2;
  ulong Xa;
  ulong Xa_lo;

  pF = Main.Fade;
  pG = &G;
  Fade_disp_cnt = 0;
  i = 4;
  Curtain_vol_flg &= 0xf0;
  for (; i > 0; pF++, i--) {
    if (pF->Kido >= 0) {
      k = pF->Kido >> 7;
      if ((pF->Hrate & 3) == 2) {
        c = k + k;
        if (c > 0xff) {
          c = 0xff;
        }
      } else {
        c = k;
      }
      pF->T[pG->Cbuf_id].r0 = c & pF->Mask_r;
      pF->T[pG->Cbuf_id].g0 = c & pF->Mask_g;
      pF->T[pG->Cbuf_id].b0 = c & pF->Mask_b;
      pF->Kido += pF->Add;
      *(ulong *)&pF->T[pG->Cbuf_id].x0 = pF->Xy;
      *(ulong *)&pF->T[pG->Cbuf_id].w = pF->Wh;
      pF->T[pG->Cbuf_id].code = 2;
      pF->T[pG->Cbuf_id].tag = pF->Hrate & 3;
      if (k) {
        if (i < 2) {
          Spr_fade_put(&pF->T[pG->Cbuf_id], 1, 1);
        } else {
          Spr_fade_put(&pF->T[pG->Cbuf_id], pF->Pri, 0);
        }
        Fade_disp_cnt++;
      } else {
        DEBUG_MES("Fade off\n");
      }
    }
  }
  if (G.Status_flg & STAT_EVENT) {
    Xa = Room_id_get(1);
    if (!(G.System_flg & SYS_DOOR) && !(G.System_flg & SYS_PL_DEAD) && !(G.System_flg & SYS_ENDING) &&
        !(G.Status_flg & STAT_STATUS_SCREEN) && !Main.Curtain_kido && Xa == 0xe0704) {
      Main.Curtain_kido = 0x40;
    }
    if (Main.Curtain_kido <= 0xef) {
      Main.Curtain_kido += 16;
    } else if ((Pad_status[0].Down & PAD_BUTTON_START) && !Sce_skip_flg) {
      Xa2 = Room_id_get(1);
      Xa_lo = (ushort)Xa2;
      if (!(G.System_flg & SYS_DOOR) && !(G.System_flg & SYS_PL_DEAD) && !(G.System_flg & SYS_ENDING) &&
          !(G.Status_flg & STAT_STATUS_SCREEN) && Set_door_flg != 1) {
        if (G.System_flg & SYS_EX) {
          if (G.Stage_no == 6) {
            DEBUG_MES("Pause off\n");
            goto end;
          }
#ifdef CLAIRE
        } else if ((Xa2 == 0xa010a && !(G.Room_flg[0] & 0x30000000)) || Xa2 == 0x40200 || Xa_lo == 0x704) {
#else
        } else if (Xa2 == 0x40200 || Xa_lo == 0x704) {
#endif
          goto end;
        }
        Sce_skip_flg = 1;
        DEBUG_PRINT("Pause %d %d %d\n", G.Stage_no, G.Room_no, G.Cut_no);
        Snd_pause();
        Sys_work.Frame_rest = 1;
      }
    }
  } else {
    if (Main.Curtain_kido >= 16) {
      Main.Curtain_kido -= 16;
    }
    if (Sce_skip_flg) {
      Sce_skip_flg &= 0x10;
    }
  }
end:
  Kido = Main.Curtain_kido;
  if (Kido >= 0xf0) {
    Kido = 0xff;
  }
  CURTAIN(0).b0 = CURTAIN(0).g0 = CURTAIN(0).r0 = CURTAIN(1).b0 = CURTAIN(1).g0 = CURTAIN(1).r0 = Kido;
  if (!(G.System_flg & SYS_ROOM_CHG) && Main.Curtain_kido) {
    CURTAIN(0).code = 2;
    CURTAIN(0).tag = 2;
    CURTAIN(1).code = 2;
    CURTAIN(1).tag = 2;
    D_put_spr_start(2, 0, 0xf);
    D_put_spr_pos_set(CURTAIN(0).x0 * 2, CURTAIN(0).y0 * 2);
    D_put_spr_size_set(CURTAIN(0).w * 2, CURTAIN(0).h * 2);
    D_put_spr_flg_on(0x27);
    D_put_spr_rgb_set(0, 0, 0);
    D_put_spr_alpha_set(CURTAIN(0).r0);
    D_put_spr_end();
    D_put_spr_start(2, 0, 0xf);
    D_put_spr_pos_set(CURTAIN(1).x0 * 2, CURTAIN(1).y0 * 2);
    D_put_spr_size_set(CURTAIN(1).w * 2, CURTAIN(1).h * 2);
    D_put_spr_flg_on(0x27);
    D_put_spr_rgb_set(0, 0, 0);
    D_put_spr_alpha_set(CURTAIN(1).r0);
    D_put_spr_end();
    D_main_7E73 = 1;
    if (Snd_cut_ck(5, 0x12, 0) == 1 && !(G.Status_flg & STAT_SCENARIO_B) && !Curtain_vol_flg) {
      Vol = Snd_vol_get(5, 0);
      Vol -= 0x19;
      if (Vol < 0) {
        Vol = 0;
      }
      Snd_vol_set(5, 0, Vol);
      Curtain_vol_flg = 0xff;
    }
    if (Curtain_vol_flg == 0xf0) {
      Curtain_vol_flg = 0xff;
    }
  }
  if (Curtain_vol_flg == 0xf0) {
    Vol = Snd_vol_get(5, 0);
    Vol += 0x19;
    if (Vol < 0) {
      Vol = 0;
    }
    Snd_vol_set(5, 0, Vol);
    Curtain_vol_flg = 0;
  }
}

void Game_state_clr(long Keep_option) {
  MAIN_WORK *pMain;
  FADE *pF;
  GLOBAL *pG;
  uchar Flg;
  long Size;

  pMain = &Main;
  pF = pMain->Fade;
  pG = &G;
  if (Keep_option) {
    Flg = pG->Option_flg;
  } else {
    Flg = 0x80;
  }
  Size = (uchar *)pG->Zero_clr_end - (uchar *)&pG->Status_flg;
  Memclr(&pG->Status_flg, Size / 4);
  G.System_flg &= 0x10088d9;
  pF[0].Kido = -1;
  pF[1].Kido = -1;
  pF[2].Kido = -1;
  pF[3].Kido = -1;
  pG->Cut_no_old = -1;
  pG->Room_no_old = -1;
  pG->Key_idx = pMain->Key_idx;
  Moji.Mess_flg = 0;
  pG->Option_flg = Flg;
  *(ulong *)pG->Padd_data[0] = Swap32(0xffff0000);
  *(ulong *)pG->Padd_data[1] = Swap32(0xffff0000);
#ifdef CLAIRE
  G.Status_flg |= STAT_CLAIRE;
#endif
}
