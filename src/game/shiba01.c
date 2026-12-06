#include "re2.h"
#include "byteorder.h"
#include "d_put.h"
#include "debug_print.h"
#include "em_sub.h"
#include "esp.h"
#include "gc_misc.h"
#include "gx_func.h"
#include "gx_model.h"
#include "gx_types.h"
#include "gxt.h"
#include "heap.h"
#include "hsd_func.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "os_func.h"
#include "pad.h"
#include "player.h"
#include "shi_han.h"
#include "sound.h"
#include "spl.h"
#include "status.h"
#include "sub.h"
#include "sys.h"
#include "system.h"
#include "tera.h"

/* Debug select menu ("BIO2 MAIN" / "MODEL TEST") and its model viewer tasks. */

/* Task work, 0x38 bytes. */
typedef struct SHIBA_TASK {
  long Routine;               /* 0x00 */
  long pad4;                  /* 0x04 */
  short No;                   /* 0x08 */
  short padA;                 /* 0x0A */
  short unkC;                 /* 0x0C */
  short Sel_no;               /* 0x0E */
  long pad10;                 /* 0x10 */
  long pad14;                 /* 0x14 */
  long unk18;                 /* 0x18 */
  long Cut_no;                /* 0x1C */
  long Link;                  /* 0x20, linked draw task; in a draw task 1 while it has a model */
  long pEm;                   /* 0x24 */
} SHIBA_TASK;

void Gxt_model_gx_set(long a, GXColor Amb, GXColor Mat);
void Light_gx_load(Mtx m, void *pV0, void *pV1, void *pV2);
void Matrix_to_mtx(void *pSrc, float m[3][4]);
long Gxm_mtx_set(Mtx m, Mtx m2);
void Gxm_strip_draw(long p, long a, long b, long c);
void D_put_project_vec(float x, float y, float z, Mtx m, float *pOut);

void PSMTXMultVec(Mtx m, float *pSrc, float *pDst);
static long Shiba_boot(ulong *pMode);
static void Shiba_boot_print(void);
static long Shiba_tim_test(void);
static void Shiba_tim_test_init(void);
static long Shiba_card_test(void);
static long Shiba_model_test(void);
static void Shiba_model_test_init(void);
static long Shiba_sel_menu_task(SHIBA_TASK *pT, ulong Flg);
static long Shiba_pl_task(SHIBA_TASK *pT, ulong Flg);
static long Shiba_pl_draw_task(SHIBA_TASK *pT, ulong Flg);
static long Shiba_em_task(SHIBA_TASK *pT, ulong Flg);
static long Shiba_em_draw_task(SHIBA_TASK *pT, ulong Flg);
static long Shiba_game_test(void);
static void Shiba_game_test_init(void);

#ifndef DOL
static ulong Shiba_mode;
#endif

long Efb_copy_task(SHIBA_TASK *pT, ulong Flg) {
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    pT->Routine++;
  case 1:
    if (Movie_rtn == 0) {
      Efb_copy_move(pT);
    }
    break;
  case 0xf0:
    D_put_efb_ctr(0x16);
    D_put_flg &= ~DPUT_EFB_ALL;
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

void Efb_copy_move() {
  if (!(D_put_flg & DPUT_EFB_READY) && (D_put_flg & DPUT_EFB_REQ)) {
    D_put_efb_ctr(4);
    if (D_put_efb_ctr(0xb)) {
      D_put_flg |= DPUT_EFB_READY;
    }
  } else if (D_put_flg & DPUT_EFB_FREE) {
    D_put_efb_ctr(0x16);
    D_put_flg &= ~DPUT_EFB_ALL;
  }
  if ((D_put_flg & (DPUT_EFB_READY | 0x100)) == (DPUT_EFB_READY | 0x100)) {
    if (!(G.System_flg & SYS_CONFIG) && !(G.System_flg & SYS_PL_DEAD) && !(G.System_flg & SYS_DOOR) &&
        !(G.System_flg & SYS_ENDING) && !(G.System_flg & SYS_MOVIE) && !(G.Status_flg & STAT_STATUS_SCREEN)) {
      D_put_efb_ctr(7);
      D_put_efb_ctr(9);
    } else {
      D_put_efb_ctr(0x13);
    }
  }
}

#ifndef DOL
static long Shiba_boot(ulong *pMode) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Sys_debug_init(0);
    Sys_vi_start();
    Shiba_boot_print();
    Sys_work.Routine++;
    break;
  case 1:
    Sys_work.Frame_rest = 0;
    Shi_frame_wait(0);
    Pad_status_read();
    *pMode = (*pMode & ~0xFF) | 1;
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
    *pMode &= ~0x200;
    Sys_work.Routine = Sys_work.unk50 = 0;
    break;
  }
  return Sys_work.Exit_code;
}

long Shiba_main(long a) {
  DEBUG_PRINT("mode %d", a);
  Shiba_mode &= 0xFF;
  Shiba_mode |= 0x200;
  Sys_work.Routine = Sys_work.unk50 = 0;
  do {
    switch (Shiba_mode & 0x3FF) {
    default:
      Shiba_boot(&Shiba_mode);
      break;
    case 0:
      Shiba_tim_test();
      break;
    case 1:
      Shiba_model_test();
      break;
    case 2:
      Shiba_game_test();
      break;
    case 3:
      Shiba_card_test();
      break;
    case 4:
      Sys_work.Exit_code = 1;
      Sys_work.Routine = -1;
      break;
    }
  } while (Sys_work.Routine != -1 || Sys_work.Exit_code != 1);
  Sys_work.Exit_code = Shiba_mode;
  Sys_work.Routine = 0;
  return Sys_work.Exit_code;
}

static void Shiba_boot_print(void) {
  float M[3][4];

  PSMTXScale(M, -1.0f, 1.0f, 1.0f);
  Mtx_print(M);
  DEBUG_PRINT("global offset %x %x %x", (char *)&G.Stage_no - (char *)G.Card_head,
              (char *)&G.Zero_clr_end - (char *)G.Card_head, (char *)&G.Result_rec_bk - (char *)G.Card_head);
}

static long Shiba_tim_test(void) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    D_put_init(0x40, 0);
    Gxt_init(0);
    Shiba_tim_test_init();
    Sys_debug_init(0);
    Sys_vi_start();
    Sys_work.Routine++;
  case 1:
    Sys_work.Frame_rest = 0;
    Shi_frame_wait(0);
    Sys_reset_ck(0);
    Pad_set();
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    Sys_render(0);
    Sys_work.Frame_rest = HSD_PadGetRawQueueCount();
    while (Sys_work.Frame_rest != 0) {
      Pad_set();
      Sys_task_run(0, 5);
      Sys_task_run(5, 10);
      Sys_work.Frame_rest--;
    }
    break;
  case -1:
    D_put_exit();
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

static void Shiba_tim_test_init(void) {
  Dbg_print_pos_set(0x10, 0x10);
  D_put_gx_init();
  Camera_ortho_task_set();
  Camera_persp_task_set(0);
  Tim_test_task_set();
}

static long Shiba_card_test(void) {
  SHIBA_TASK *pT;

  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    D_put_init(0x40, 0);
    Gxt_init(0);
    pT = Sys_task_add(8, Card_test_task, 0xa8);
    pT->Routine = 0;
    Sys_debug_init(0);
    Sys_vi_start();
    Sys_work.Routine++;
  case 1:
    Sys_work.Frame_rest = 0;
    Shi_frame_wait(0);
    Sys_reset_ck(0);
    Pad_set();
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    Sys_render(0);
    Sys_work.Frame_rest = HSD_PadGetRawQueueCount();
    while (Sys_work.Frame_rest != 0) {
      Pad_set();
      Sys_task_run(0, 5);
      Sys_task_run(5, 10);
      Sys_work.Frame_rest--;
    }
    break;
  case -1:
    D_put_exit();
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

static long Shiba_model_test(void) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Gxt_init(0);
    D_put_init(0x40, 0);
    Shi_init();
    Tera_init();
    Sys_work.Frame_wait = 2;
    Sys_debug_init(0);
    Sys_vi_start();
    Shiba_model_test_init();
    VIWaitForRetrace();
    Sys_work.Routine++;
  case 1:
    Sys_work.Frame_rest = 0;
    Shi_frame_wait(Sys_work.Frame_wait);
    Sys_reset_ck(0);
    Pad_set();
    Pad_queue_flush(0);
    Scheduler();
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    Sys_render(1);
    break;
  case -1:
    Shi_exit();
    D_put_exit();
    Gxt_exit();
    Tera_exit();
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    Pad_mode_select(1);
    if (Sys_work.Exit_code < 0x10) {
      Sys_work.Exit_code = 1;
    }
    break;
  }
  return Sys_work.Exit_code;
}

static void Shiba_model_test_init(void) {
  GLOBAL *pG;
  SHIBA_TASK *pT;
  long Size;
  char Name[0x48];
  void *pPl;

  Dbg_print_pos_set(0x10, 0x20);
  Sce_load_st = 0;
  Init_scheduler();
  Game_state_clr(0);
  D_put_gx_init();
  Camera_ortho_task_set();
  Camera_persp_task_set(0);
  Dbg_work_get(0x72, 0);
  G.System_flg |= SYS_NEW_GAME;
  Sys_task_run_all();
  Test_em_add(0);
  Test_em_set(0, 0);
  Init_item_set();
  St_reset();
  Esp_init_C();
  Em_move_tbl_set();
  Set_stage();
  pG = &G;
  pG->Cut_no = 0;
  strcpy(Name, "Pl0/Rdu/room1000.adt");
  pPl = &pG->Player_Be_flg;
#ifdef CLAIRE
  Name[2]++;
#endif
  Name[12] = '1';
#ifdef CLAIRE
  Name[15]++;
#endif
  pG->pFree_work = pG->pFree_work_head;
  pG->pRoom = (ROOM *)pG->pFree_work;
#ifdef CLAIRE
  Size = Snd_file_load(Name, pG->pRoom, 0x20);
#else
  Size = Snd_file_load(Name, pG->pRoom, 8);
#endif
  if (Size == 0) {
    Load_error("shiba01.c", 0x97);
    return;
  }
  Rdt_reloc(pG->pRoom);
  pG->pFree_work += Size;
  Esp_init_R();
  Rbj_set();
  G.System_flg |= SYS_GAME;
  pT = Sys_task_add(0x10, Floor_draw_task, 0x38);
  if (pT) {
    pT->Routine = 0;
  }
  Sys_work.pFloor_task = pT;
  pT = Sys_task_add(5, Shiba_sel_menu_task, 0x38);
  if (pT) {
    pT->Routine = 0;
  }
}

static long Shiba_sel_menu_task(SHIBA_TASK *pT, ulong Flg) {
  long *pSel;
  SHIBA_TASK *pT2;

  pSel = Dbg_work_get(0x69, 0);
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    Pad_queue_flush(0);
    pT->Sel_no = 0;
    pT->unkC = 1;
    pT->Routine++;
    break;
  case 1:
    Dbg_print_pos_set(0xc8, 0xa0);
    if (Pad_status[0].Down & (PAD_BUTTON_START | PAD_BUTTON_A)) {
      if (pT->Sel_no) {
        pSel[0] = 0x10;
        pSel[1] = 1;
        pT->Routine++;
      } else {
        pT->Routine += 2;
      }
      break;
    }
    if (Pad_status[0].Down & (PAD_STICK_UP | PAD_BUTTON_UP)) {
      pT->Sel_no = 0;
    } else if (Pad_status[0].Down & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
      pT->Sel_no = 1;
    }
    Dbg_printf("---- SELECT MENU ----\n\n");
    if (pT->Sel_no) {
      Dbg_printf("      BIO2 MAIN\n\n");
      Dbg_printf_color(0xffff00ff, "      MODEL TEST\n");
    } else {
      Dbg_printf_color(0xffff00ff, "      BIO2 MAIN\n\n");
      Dbg_printf("      MODEL TEST\n");
    }
    break;
  case 3:
    Sys_work.Routine = -1;
    Sys_work.unk50 = 1;
    pT->Routine = 0xf0;
    break;
  case 2:
    pT2 = Sys_task_add(0x10, Shiba_pl_draw_task, 0x38);
    if (pT2) {
      pT2->Routine = 0;
      pT2->Link = 0;
    }
    Sys_work.pPl_draw_task = pT2;
    if (pSel[0] != 0x10) {
      pT2 = Shiba_pl_task_set(pSel[0], Sys_work.pPl_draw_task, 0);
      Sys_work.pPl_task = pT2;
    } else {
      Sys_work.pPl_task = 0;
    }
    pT2 = Sys_task_add(0x10, Shiba_em_draw_task, 0x38);
    if (pT2) {
      pT2->Routine = 0;
      pT2->Link = 0;
    }
    Sys_work.pEm_draw_task = pT2;
    pT2 = Shiba_em_task_set(pSel[1], Sys_work.pEm_draw_task, 0);
    Sys_work.pEm_task = pT2;
    pT2 = Sys_task_add(5, Dbg_menu_task, 0x38);
    if (pT2) {
      pT2->Routine = 0;
    }
    pT->Routine = 0xf0;
  case 0xf0:
    Pad_mode_select(2);
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

static long Shiba_pl_pos[2] = {0, 0};

static long Shiba_pl_task(SHIBA_TASK *pT, ulong Flg) {
  ENEMY_WORK *pPl;
  SHIBA_TASK *pLink;
  long Skip;
  long *pMenu;
  float x;
  float z;
  float V[3];

  pPl = (ENEMY_WORK *)&G.Player_Be_flg;
  pLink = (SHIBA_TASK *)pT->Link;
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    pPl->Id = pT->No;
    Skip = 0;
#ifdef CLAIRE
    if (pT->No & 1) {
      switch (pT->No) {
      case 11:
      case 13:
        Skip = 1;
        break;
      default:
        St_chenge_pl(pPl->Id);
        break;
      }
    } else {
      Skip = 1;
    }
#else
    if (pT->No & 1) {
      Skip = 1;
    } else {
      switch (pT->No) {
      default:
        St_chenge_pl(pPl->Id);
        break;
      }
    }
#endif
    if (Skip) {
      pMenu = (long *)Dbg_menu_get();
      if (pMenu) {
        ((long *)pMenu[7])[15] = 0;
      }
      pT->Routine = 0xf0;
      break;
    }
    pPl->Be_flg |= BE_ACTIVE;
    pPl->Type &= ~PL_TYPE_WEAPON_MASK;
    Player_set(pPl);
    pPl->Life = pPl->Max_life;
    pPl->Pos_x = Shiba_pl_pos[0];
    pPl->Pos_z = Shiba_pl_pos[1];
    pPl->Pos_y = 0;
    pPl->Type |= 2;
    G.pEm = pPl;
    pPl->Move_no = 0;
    *(long *)G.Player_Routine = 0;
    Player_move(pPl);
    pT->unk18 = 0;
    pT->Cut_no = G.Cut_no;
    pT->Sel_no = -1;
    pLink->Link = 1;
    pT->Routine++;
    break;
  case 1:
    if (Pad_status_all.Down & PAD_BUTTON_A) {
      pT->unk18 = 1;
      pT->Sel_no = (pT->Sel_no + 1) & 7;
    }
    if (Pad_status_all.Trg & PAD_BUTTON_B) {
      pT->unk18 = 0;
    }
    if (Pad_status_all.Down & PAD_BUTTON_START) {
      pT->Sel_no = -1;
      pT->unk18 = 0;
      pPl->Cdir_y = 0;
    }
    if (pT->unk18 & 1) {
      G.Key_old = G.Key;
      G.Key = KEY_FORWARD << pT->Sel_no;
      if (G.Key & (KEY_FIRE | KEY_AIM_DOWN | KEY_AIM_UP)) {
        G.Key |= KEY_AIM;
      }
      if (G.Key & KEY_ACTION) {
        G.Key &= ~KEY_ACTION;
        G.Key |= KEY_RUN | KEY_FORWARD;
      }
      G.Key_trg = G.Key & (G.Key_old ^ G.Key);
    }
    if (pT->Cut_no != G.Cut_no) {
      pT->Cut_no = G.Cut_no;
    }
    G.pEm = pPl;
    if (pT->unk18 & 1) {
      Dbg_printf("M CNT %d:", pPl->Move_cnt);
      Player_move(pPl);
      Set_front_pos(pPl);
    }
    z = 64.0f * Pad_status[0].Stick[1];
    x = 64.0f * Pad_status[0].Stick[0];
    V[0] = x;
    V[1] = 0.0f;
    V[2] = z;
    PSMTXMultVec(*Camera_mtx_get(0x79), V, V);
    Shiba_pl_pos[0] += (long)V[0];
    Shiba_pl_pos[1] += (long)V[2];
    pPl->Pos_x = Shiba_pl_pos[0];
    pPl->Pos_z = Shiba_pl_pos[1];
    Test_em_trans(pPl);
    Shiba_pl_pos[0] = pPl->Pos_x;
    Shiba_pl_pos[1] = pPl->Pos_z;
    break;
  case 0xf0:
    pLink->Link = 0;
    pLink->pEm = 0;
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

static long Shiba_pl_draw_task(SHIBA_TASK *pT, ulong Flg) {
  float M[3][4];
  ENEMY_WORK *pPl;
  PARTS_W *pP;
  long i;

  pPl = (ENEMY_WORK *)&G.Player_Be_flg;
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    pT->Routine++;
  case 1:
    if (pT->Link != 0 && pPl != 0) {
      GXColor Amb = {0xFF, 0xFF, 0xFF, 0xFF};
      GXColor Mat = {0xFF, 0xFF, 0xFF, 0xFF};

      GXInvalidateTexAll();
      Gxt_model_gx_set(0, Mat, Amb);
      if (pPl->Be_flg & BE_ACTIVE) {
        pP = pPl->pSin_parts_ptr;
        Gxm_light_set(pP->Workm.t, 0);
        Light_gx_load(*Camera_mtx_get(0x76), 0, 0, 0);
        for (i = 0; i < pPl->Parts_num; pP++, i++) {
          if (pP->Be_flg & PARTS_ON) {
            Matrix_to_mtx(&pP->Workm, M);
            D_put_axis(0, M, 100.0f);
            Gxm_mtx_set(M, *Camera_mtx_get(0x76));
            if (pP->pPacket && pP->pPacket2) {
              Gxm_obj_draw(&pP->Attribute, 0, 0, 0);
            } else {
              Gxm_strip_draw(pP->pTmd, 0, 0, 0);
            }
          }
        }
      }
    }
    break;
  case 0xf0:
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

SHIBA_TASK *Shiba_pl_task_set(long a, SHIBA_TASK *pLink, long Start) {
  SHIBA_TASK *pT;

  pT = Sys_task_add(6, Shiba_pl_task, 0x38);
  if (pT) {
    pT->Routine = 0;
    pT->No = a;
    pT->Link = (long)pLink;
    if (Start) {
      Sys_task_call(pT);
    }
  }
  return pT;
}

static uchar Shiba_em_id_tbl[0x3E] = {
  0x00, 0x10, 0x11, 0x12, 0x13, 0x15, 0x16, 0x17, 0x18, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24,
  0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F, 0x30, 0x31, 0x33, 0x34, 0x36,
  0x37, 0x39, 0x3A, 0x3B, 0x3E, 0x3F, 0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x48, 0x49,
  0x4A, 0x4B, 0x4C, 0x4D, 0x4E, 0x4F, 0x50, 0x51, 0x54, 0x55, 0x58, 0x59, 0x5A, 0x5B,
};

static long Shiba_em_task(SHIBA_TASK *pT, ulong Flg) {
  ENEMY_WORK *pEm;
  SHIBA_TASK *pLink;
  ENEMY_WORK *pPl;
  long Dx;
  long Dz;

  pEm = (ENEMY_WORK *)pT->pEm;
  pLink = (SHIBA_TASK *)pT->Link;
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    if (pT->No == 0) {
      pT->Routine = 2;
      pLink->Link = 0;
      pT->pEm = 0;
      break;
    }
    pT->pEm = (long)Sys_heap_alloc(&Sys_heap, 0x248);
    if (pT->pEm == 0) {
      break;
    }
    G.Cclut = 0x11;
    G.Ctpage = 0x1a;
    pEm = (ENEMY_WORK *)pT->pEm;
    Test_em_add((ENEMY_WORK *)pEm);
    Test_em_set(pEm, Shiba_em_id_tbl[pT->No]);
    pT->unk18 = 0;
    pEm->Be_flg |= BE_ACTIVE;
    pEm->Pos_x = pEm->Pos_y = pEm->Pos_z = 0;
    if (pT->No < 10) {
      pEm->Neck_no = 8;
    } else {
      pEm->Neck_no = 0;
    }
    pEm->Damage_flg = 0;
    pEm->Sce_flg = 0;
    pEm->Down_cnt = 0;
    pEm->Damage_cnt = 0;
    if (pEm->Id == 0x13) {
      pEm->Parts0_pos_y = 0xe66;
    }
    if (pEm->Id == 0x1e) {
      pEm->Parts0_pos_y = 0xe66;
    }
    *(void **)&pEm->Move_no = (void *)Swap32(1);
    pT->Cut_no = G.Cut_no;
    pLink->pEm = pT->pEm;
    pLink->Link = 1;
    pT->Routine++;
    break;
  case 1:
    G.pEm = pEm;
    if (pT->unk18 & 1) {
      Dbg_printf("NAME %s: M CNT %d\n", Em_name_get(pT->No), pEm->Move_cnt);
      (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x100);
      Dbg_printf("POS %d,%d:%d,%d\n", pEm->Pos_x, pEm->Pos_z, *(short *)((uchar *)pEm + 0x20C), *(short *)((uchar *)pEm + 0x210));
    }
    if (pLink->Link & 1) {
      pPl = (ENEMY_WORK *)&G.Player_Be_flg;
      Dx = pEm->Pos_x - pPl->Pos_x;
      Dz = pEm->Pos_z - pPl->Pos_z;
      pEm->L_pl = SquareRoot0(Dx * Dx + Dz * Dz);
    } else {
      pEm->L_pl = -1;
    }
    Test_em_trans(pEm);
    break;
  case 0xf0:
    pLink->Link = 0;
    pLink->pEm = 0;
    pT->Routine = 0xf1;
  case 0xf1:
    if (pEm) {
      Test_em_del(pEm);
      Sys_heap_free(&Sys_heap, pEm);
    }
    Sys_task_del(pT);
    break;
  case 2:
    break;
  }
  return 0;
}
static long Shiba_em_draw_task(SHIBA_TASK *pT, ulong Flg) {
  float M[3][4];
  float V[3];
  ENEMY_WORK *pEm;
  PARTS_W *pP;
  long i;

  pEm = (ENEMY_WORK *)pT->pEm;
  if (Flg) {
    if (Flg & 1) {
      pT->Routine = 0xf0;
      return 1;
    }
    return 0;
  }
  switch (pT->Routine) {
  case 0:
    pT->unk18 = 0;
    pT->Routine++;
  case 1:
    if (pT->Link != 0 && pEm != 0) {
    GXColor Amb = {0xFF, 0xFF, 0xFF, 0xFF};
    GXColor Mat = {0xFF, 0xFF, 0xFF, 0xFF};

    GXInvalidateTexAll();
    Gxt_model_gx_set(0, Mat, Amb);
    if (!(pEm->Be_flg & BE_ACTIVE)) {
      break;
    }
    pP = pEm->pSin_parts_ptr;
    Gxm_light_set(pP->Workm.t, 0);
    Light_gx_load(*Camera_mtx_get(0x76), 0, 0, 0);
    if (Pad_status_all.Trg & PAD_BUTTON_LEFT) {
      pT->unk18--;
    } else if (Pad_status_all.Trg & PAD_BUTTON_RIGHT) {
      pT->unk18++;
    }
    if (pT->unk18 < 0) {
      pT->unk18 = 0;
    } else if (pT->unk18 >= pEm->Parts_num) {
      pT->unk18 = pEm->Parts_num - 1;
    }
    for (i = 0; i < pEm->Parts_num; pP++, i++) {
      if (pP->Be_flg & PARTS_ON) {
        Matrix_to_mtx(&pP->Workm, M);
        {
        GXColor Sel = {0x00, 0x00, 0x00, 0xFF};

        if (i == pT->unk18) {
          D_put_project_vec(pP->Workm.t[0], pP->Workm.t[1], pP->Workm.t[2], *Camera_mtx_get(0x76), V);
          Dbg_print_pos_save(V[0], V[1], 0);
          Dbg_printf_scale(8.0f, 12.0f, "%d:", i);
          Dbg_print_pos_save(0, 0, 1);
          GXSetChanMatColor(4, Sel);
        }
        }
        Gxm_mtx_set(M, *Camera_mtx_get(0x76));
        if (pP->pPacket && pP->pPacket2) {
          if ((pEm->Id == 0x33 && i == 3) || (pEm->Id == 0x34 && i == 0x1a)) {
            Gxm_obj_draw(&pP->Attribute, 0, 0, 0x1000);
          } else {
            Gxm_obj_draw(&pP->Attribute, 0, 0, 0);
          }
        } else {
          if ((pEm->Id == 0x33 && i == 3) || (pEm->Id == 0x34 && i == 0x1a)) {
            Gxm_strip_draw(pP->pTmd, 0, 0, 0x1000);
          } else {
            Gxm_strip_draw(pP->pTmd, 0, 0, 0);
          }
        }
        if (i == pT->unk18) {
          GXSetChanMatColor(4, Amb);
        }
      }
    }
    }
    break;
  case 0xf0:
    pT->Routine = 0xf1;
  case 0xf1:
    Sys_task_del(pT);
    break;
  }
  return 0;
}

SHIBA_TASK *Shiba_em_task_set(long a, SHIBA_TASK *pLink, long Start) {
  SHIBA_TASK *pT;

  pT = Sys_task_add(7, Shiba_em_task, 0x38);
  if (pT) {
    pT->Routine = 0;
    pT->No = a;
    pT->Link = (long)pLink;
    if (Start) {
      Sys_task_call(pT);
    }
  }
  return pT;
}

static long Shiba_game_test(void) {
  switch (Sys_work.Routine) {
  case 0:
    Sys_work.Exit_code = 0;
    Gxt_init(0);
    D_put_init(0x40, 0);
    Shi_init();
    Shiba_game_test_init();
    Sys_work.Frame_wait = 2;
    Sys_debug_init(0);
    Sys_vi_start();
    VIWaitForRetrace();
    Sys_work.Routine++;
  case 1:
    Sys_work.Frame_rest = 0;
    Shi_frame_wait(Sys_work.Frame_wait);
    Sys_reset_ck(0);
    Pad_set();
    Pad_queue_flush(0);
    Scheduler();
    Sys_task_run(0, 5);
    Sys_task_run(5, 10);
    Sys_render(1);
    break;
  case -1:
    Shi_exit();
    D_put_exit();
    Gxt_exit();
    Sys_task_send(1);
    Sys_task_run_all();
    Sys_vi_stop();
    Sys_debug_exit();
    Pad_mode_select(1);
    Sys_work.Exit_code = 1;
    break;
  }
  return Sys_work.Exit_code;
}

static void Shiba_game_test_init(void) {
  SHIBA_TASK *pT;

  Dbg_print_pos_set(0x10, 0x20);
  Sce_load_st = 0;
  Init_system();
  D_put_gx_init();
  Camera_ortho_task_set();
  Camera_persp_task_set(1);
  G.System_flg |= SYS_NEW_GAME;
  Snd_sys_init();
  Snd_common_load();
  G.pRoom = 0;
  G.ppEnemy_end = &G.pEnemy[0];
  Task_chain(Game_loop);
  pT = Sys_task_add(0x12, Model_draw_task, 0x38);
  if (pT) {
    pT->Routine = 0;
  }
  pT = Sys_task_add(0x10, Floor_draw_task, 0x38);
  if (pT) {
    pT->Routine = 0;
  }
  Sys_work.pFloor_task = pT;
  Tim_test_task_set();
  pT = Sys_task_add(5, Dbg_menu_init_task, 0x38);
  if (pT) {
    pT->Routine = 0;
  }
  Pad_mode_select(2);
}
#endif
