#include "sce.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "gx_model.h"
#include "hsd_func.h"
#include "hvqm.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "mem_card.h"
#include "moji.h"
#include "movie.h"
#include "msl_func.h"
#include "oba.h"
#include "om.h"
#include "pad.h"
#include "pc.h"
#include "player.h"
#include "sca.h"
#include "screens.h"
#include "sound.h"
#include "spr.h"
#include "status.h"
#include "sub.h"
#include "system.h"

/* Main game loop, room changes through doors and the muzzle light. */

#define COUNT_DOWN (*(short *)pGlobal->Count_down_timer) /* seconds on the countdown timer */

void Pollhost_wait(void);
void Set_door(void);
void Gun_light_set(void);
void Gun_light_reset(void);

long Door_pass_flg = 0; /* a door is being passed */
static long Em30_flg = 0;
static short Time_cnt = 0;
static short Time2 = 0;
static ulong Stop_bak = 0;
GAME_WORK Game;
static ulong Status_flg_old;
static VECTOR V;
static SVECTOR Kofs;
static VECTOR Kpos;
uchar D_game_1174[0x14]; /* unused */

GLOBAL *pGlobal = &G;
char Timer_digit_tbl[9] = {0, 3, 6, 1, 4, 7, 2, 5, 9};
char Timer_fmt[] = "%2d^%d%d=%d%d";
char Timer_zero_str[] = " 0^00=00";

void Game_reset(void) {
  Draw_wait_set(8);
  if (hmw.hv) {
    Hvqm_stop();
    Hvqm_close();
  }
  if (Snd_work.idle_state == 1) {
    Snd_work.idle_state = 0;
    Main.Pause_ok = 0;
    Snd_idle_fade_ret();
    if (Snd_work.idle_step != 0) {
      Snd_work.idle_step = 0;
    }
  }
  if (Ending_save_flg == 1) {
    Ending_save_flg = 0;
    G.System_flg &= ~SYS_EX;
    G.System_flg &= ~SYS_SURVIVOR;
    G.System_flg &= ~SYS_TOFU;
    G.Status_flg &= ~STAT_EX;
  }
  Config_data_get((struct CONFIG_DATA *)Config_data);
  Rumble_clear();
  Game_req_flg &= ~4;
  G.Padd1 = 0;
  Bg_set_mode(2, 0);
  Init_scheduler();
  Main.Curtain_kido = 0;
  Moji_mode_init();
  Trans_pointer_set();
  Snd_sys_init2();
  Game_state_clr(1);
  G.System_flg &= ~0x8000;
  G.System_flg |= 2;
  Next_bg_flg = 0;
  G.Scrl_y = 0;
  G.Ex_work[0] = 0;
  Title_reset_flg = 1;
  Door_pass_flg = 0;
  func_342EC();
  D_player_25978 = 0;
  D_player_2597C = 0;
  D_player_25980 = 0;
  Player_dead_flg = 0;
  HSD_PadReset();
  Pad_rumble_off();
  Pad_mode_select(1);
  Movie_rtn = 0;
  Sce_skip_flg = 0;
  Set_door_flg = 0;
  func_B63B0(0);
  Task_execute(0, Title);
}

void Game_loop(void) {
  char Buf[24];
  ENEMY_WORK *pEm2;
  ENEMY_WORK *pEm;
  KAGE_WORK *pKage;
  ENEMY_WORK **ppEm;
  ENEMY_WORK **ppEm2;
  ENEMY_WORK *pPl;
  ulong Col;
  long x;
  long z;

  if (Life_full_flg & 2) {
    if (G.System_flg & SYS_TOFU) {
      G.Player_Life = 400;
    } else {
      G.Player_Life = 200;
    }
    Life_full_flg &= 1;
  }
  if (Game_req_flg & 1) {
    Game_req_flg &= ~1;
    if (!(G.System_flg & SYS_DEMO)) {
      G.Padd1_trg |= PADD_START;
    }
  }
  if (Game_req_flg & 2) {
    Game_req_flg &= ~2;
    if (!(G.System_flg & SYS_DEMO)) {
      G.Padd1_trg |= 0x100;
    }
  }
  if ((Game_req_flg & 0x40) && !(Game_req_flg & 4)) {
    Game_req_flg &= ~0x40;
    D_main_7E7F = 1;
  }
  if (Game_req_flg & 4) {
    if (!(G.System_flg & 0x8000)) {
      Snd_sys_init2();
      Rumble_clear();
      func_34050();
    } else {
      Game_reset();
      return;
    }
  }
  switch (pCtcb->Routine) {
    case 0:
      Title_game_init();
      if (pCtcb->Stop) {
        return;
      }
      pCtcb->Routine = 1;
      Task_sleep(1);
      return;
    case 1:
      Time_cnt = 0;
      Time2 = 8;
      Stop_bak = pGlobal->Stop_flg = 0;
      if (G.System_flg & SYS_EX) {
        if (!Flg_ck(G.Common_flg, 0xfe)) {
          Task_execute(1, Bop_task);
          Flg_on(G.Common_flg, 0xfe);
        } else {
          D_player_25978 = 0;
          D_player_2597C = 0;
          D_player_25980 = 0;
          Player_dead_flg = 0;
        }
      }
      goto Door_in;
    case 4:
      goto Resume_4;
    case 5:
      goto Resume_5;
    case 6:
      goto Resume_6;
    case 7:
      goto Resume_7;
    case 8:
      goto Resume_8;
    case 9:
      goto Resume_9;
    case 11:
      goto Resume_11;
    case 12:
      goto Resume_12;
    case 22:
      goto Resume_22;
    case 2:
      if (G.System_flg & SYS_ENDING) {
        Task_chain(Ending);
        return;
      }
      if (G.System_flg & SYS_GAME) {
        Game.Move_flg = 0;
        if (Main.Padoff_stop_flg) {
          goto Trans;
        }
        if (G.System_flg & SYS_TIME_UP) {
          Time_cnt++;
          if (Time_cnt != 16) {
            goto Trans;
          }
          G.System_flg |= SYS_PL_DEAD;
          Task_execute(1, Die_demo);
          Moji.Mess_flg = 0;
          Time_cnt = -30000;
          goto Trans;
        }
        if ((G.System_flg & SYS_DEMO) && !Game.Doordemo_flg && pGlobal->Pdemo_cnt > Game.Pdemo_len) {
          pGlobal->Key_idx = Game.Key_idx_save;
          G.Stop_flg |= STOP_ALL;
          if (Main.Pdemo_skip) {
            Fade_set(512, 0x800, 7, 1);
          } else {
            Fade_set(512, 512, 7, 1);
          }
          Game.Doordemo_flg = 2;
        }
        switch (Game.Doordemo_flg) {
          case 0:
            break;
          case 1:
            if (Moji.Mess_flg & MESSF_ACTIVE) {
              break;
            }
            if (!Fade_status(0)) {
              break;
            }
            G.Stop_flg |= STOP_ALL;
            if (!(G.Status_flg & STAT_STATUS_SCREEN) && !(G.System_flg & SYS_SAVE)) {
              if ((G.System_flg & SYS_EX) && (pGlobal->Item_flg[7] & 0xff) == 0xff) {
                Flg_on(pGlobal->Zapping_flg, 0x3f);
              }
              if (!(G.System_flg & SYS_EX) || !Flg_ck(pGlobal->Zapping_flg, 0x3f)) {
                G.System_flg |= SYS_DOOR_FADE;
                Bg_set_mode(1, 0);
                Main.Fade[0].Hrate = 2;
                DEBUG_PRINT("Fade rate %d\n", Main.Fade[0].Hrate & 3);
              }
              Stop_bak = pGlobal->Stop_flg = 0;
              G.System_flg |= SYS_ROOM_CHG;
              pCtcb->Routine = 4;
              Door_pass_flg = 1;
            Resume_4:
              Set_door();
              if (pCtcb->Stop) {
                return;
              }
              Door_pass_flg = 0;
            Resume_22:
              DEBUG_MES("Door end\n");
              goto Door_out;
            }
            Fade_set(512, 0x3000, 7, 1);
            Game.Doordemo_flg = 2;
          case 2:
            if (!Fade_status(0)) {
              break;
            }
            Fade_set(512, 0, 7, 1);
            Fade_adjust(0, 32767, 0xffffff00, 0);
            Task_sleep(12);
            pCtcb->Routine = 5;
            return;
            Resume_5:
            if ((G.System_flg & SYS_DEMO) && pGlobal->Pdemo_cnt > Game.Pdemo_len) {
              func_5EEE8();
              goto Exit;
            }
            Stop_bak = pGlobal->Stop_flg = 0;
            G.System_flg |= SYS_ROOM_CHG;
            if (G.Status_flg & STAT_STATUS_SCREEN) {
              if (G.System_flg & SYS_CONFIG) {
                if (!(G.Status_flg & STAT_EVENT)) {
                  G.System_flg &= ~SYS_CONFIG;
                  if (!(G.Status_flg & STAT_EVENT)) {
                    Config_game_flg = 1;
                    Task_execute(1, Config_game);
                  }
                  Task_sleep(1);
                  pCtcb->Routine = 8;
                  return;
                }
              } else {
            Resume_7:
                Task_execute(1, Status);
                pCtcb->Routine = 8;
                Task_sleep(1);
                return;
              }
            Resume_6:
            Resume_8:
              Stop_bak = Game.Stop_bak;
              Game.Stop_bak = 0;
              G.Status_flg &= ~STAT_STATUS_LOCK;
              G.Status_flg &= ~STAT_STATUS_SCREEN;
            } else if (G.System_flg & SYS_SAVE) {
              G.System_flg &= ~SYS_SAVE;
              Task_execute(1, Mem_card);
              Stop_bak = Game.Stop_bak;
              Game.Stop_bak = 0;
              pCtcb->Routine = 9;
              Task_sleep(1);
              return;
            Resume_9:
              G.System_flg &= ~SYS_CARD_LOAD;
              Game.Doordemo_flg = 3;
              goto Door_in;
            }
            pCtcb->Routine = 11;
            Task_sleep(1);
            return;
            Resume_11:
            Game.Doordemo_flg = 3;
          case 3:
          Door_in:
            pGlobal->pEm = PLAYER(pGlobal);
            *(ulong *)pGlobal->Player_Routine = 0;
            Player_move(PLAYER(pGlobal));
            DEBUG_PRINT("Player %d %d %d\n", PLAYER(pGlobal)->Pos_x, PLAYER(pGlobal)->Pos_y, PLAYER(pGlobal)->Pos_z);
          Door_out:
            Stop_bak |= pGlobal->Stop_flg;
            G.System_flg &= ~SYS_ROOM_CHG;
            G.Stop_flg |= STOP_ALL & ~STOP_ESP;
            Fade_set(512, -6144, 7, 1);
            Fade_adjust(0, 32767, 0xffffff00, 0);
            if ((G.System_flg & SYS_SURVIVOR) && pGlobal->Stage_no == 0 && pGlobal->Room_no == 0x1c) {
              if (Time_cnt == 0) {
                Time_cnt = 29;
                COUNT_DOWN--;
              } else {
                Time_cnt--;
              }
              Time2 = Time_cnt;
            }
            Game.Doordemo_flg = 5;
            break;
          case 4:
            G.Stop_flg |= STOP_ALL;
            Game.Doordemo_flg = 5;
            break;
          case 5:
            if (!Fade_status(0)) {
              pGlobal->Stop_flg = Stop_bak;
              Game.Doordemo_flg = 0;
            }
            break;
          case 6:
            pCtcb->Routine = 12;
            Resume_12:
            if (Game.Doordemo_flg == 6) {
              Task_sleep(1);
              return;
            }
            break;
          case 7:
            Task_execute(1, Windows);
            Game.Doordemo_flg = 0;
            goto Next;
        }
        if (!(G.Status_flg & STAT_TIMER_OFF)) {
          if (G.Status_flg & STAT_TIMER) {
            Col = 1;
            if (G.System_flg & SYS_SURVIVOR) {
              if (Time_cnt > 29 || !(Status_flg_old & 0x8000000)) {
                Time_cnt = 0;
                Time2 = 0;
                COUNT_DOWN++;
              }
              sprintf(Buf, Timer_fmt, COUNT_DOWN / 60, COUNT_DOWN % 60 / 10, COUNT_DOWN % 60 % 10, Time_cnt / 3,
                      Timer_digit_tbl[Time2 % 9]);
              Print14(104, 32, 0, 2, Buf);
              if (COUNT_DOWN == 5999 && Time_cnt == 27) {
                Time2 = 8;
              } else if (!Game.Doordemo_flg && Fade_status(0) &&
                         (pGlobal->Stage_no != 0 || pGlobal->Room_no != 0x1c)) {
                Time_cnt++;
                Time2 = Time_cnt;
              }
            } else {
              if (Time_cnt > 29 || !(Status_flg_old & 0x8000000)) {
                Time_cnt = 0;
                Time2 = 8;
                COUNT_DOWN--;
              }
              if (COUNT_DOWN < 60) {
                Col = 2;
              }
              if (COUNT_DOWN >= 0) {
                sprintf(Buf, Timer_fmt, COUNT_DOWN / 60, COUNT_DOWN % 60 / 10, COUNT_DOWN % 60 % 10,
                        9 - Time_cnt / 3, Time2);
                Print14(104, 32, Col, 2, Buf);
              } else {
                Print14(104, 32, 2, 0, Timer_zero_str);
              }
              if (COUNT_DOWN < 0) {
                if (!Game.Doordemo_flg && Fade_status(0) && !Task_status(1)) {
                  G.Status_flg &= ~STAT_TIMER;
                  G.System_flg |= SYS_TIME_UP;
                  Time_cnt = 0;
                  Time2 = 0;
                }
                goto Trans;
              }
              if (!Game.Doordemo_flg && Fade_status(0)) {
                Time_cnt++;
                Time2 -= 3;
                if (Time2 < 1) {
                  Time2 = 8;
                }
              }
            }
          }
          Status_flg_old = pGlobal->Status_flg;
          if (pGlobal->Front_func) {
            pGlobal->Front_func();
          }
          if (!(G.Status_flg & STAT_CUT_LOCK)) {
            Cut_check(0);
          }
          Sce_scheduler();
          if (!Task_status(1) && pGlobal->Cut_no == pGlobal->Next_cut_no && !Main.Bg_chg_flg &&
              !Game.Doordemo_flg &&
              !(G.Status_flg & STAT_STATUS_LOCK) && !(G.Stop_flg & STOP_PAD) && !PLAYER(pGlobal)->Damage_cnt &&
              !(G.System_flg & SYS_PL_DEAD) && !(G.System_flg & SYS_MOVIE)) {
            if ((G.Padd1_trg & PADD_START) && !(G.Status_flg & STAT_STATUS_SCREEN) && !Draw_wait) {
              G.System_flg |= SYS_CONFIG;
              G.Status_flg |= STAT_STATUS_SCREEN;
            }
            if ((G.Key_trg & KEY_STATUS) && !(G.Status_flg & STAT_EVENT)) {
              DEBUG_PRINT("Status %x\n", G.Status_flg);
              G.Status_flg |= STAT_STATUS_SCREEN;
            }
            if ((G.Key_trg & KEY_MAP) && !(G.Status_flg & STAT_EVENT)) {
              G.Status_flg |= STAT_STATUS_SCREEN;
              St.St_type = 3;
            }
            if (G.Status_flg & STAT_STATUS_SCREEN) {
              G.Status_flg |= STAT_STATUS_LOCK;
              Game.Stop_bak = pGlobal->Stop_flg;
              G.Stop_flg |= STOP_ALL;
              Game.Doordemo_flg = 1;
              if (St.St_type != 2) {
                Snd_se_stad(0x4060000, 0);
              }
              goto Trans;
            }
          }
          Game.Move_flg |= 1;
          pPl = PLAYER(pGlobal);
          pGlobal->Room_enemy_flg &= ~0xff00;
          for (ppEm = &pGlobal->pEnemy[1]; ppEm != pGlobal->ppEnemy_end; ppEm++) {
            pEm = *ppEm;
            pGlobal->pEm = pEm;
            if ((pEm->Be_flg & BE_ACTIVE) && !(pEm->Type & TYPE_NO_MOVE)) {
              x = pEm->Pos_x - pPl->Pos_x;
              z = pEm->Pos_z - pPl->Pos_z;
              pEm->L_pl = SquareRoot0(x * x + z * z);
              if (!Snd_work.idle_state) {
                pGlobal->Em_move_tbl[pEm->Id - 0x10](pEm);
              }
            }
          }
          pGlobal->pEm = pEm = PLAYER(pGlobal);
          if (!(pEm->Type & TYPE_NO_MOVE)) {
            Player_move(pEm);
            Oba_ck_em2(pEm);
            Sca_ck_em(pEm, 0x8000);
            Set_front_pos(pEm);
            V.vx = pEm->Fpos_x;
            V.vz = pEm->Fpos_z;
            pEm->Sca_info |= Sca_ck_hit(&V, 450, 1 << pEm->nFloor, 0x8000) << 16;
          }
          Om_move();
          Sce_at();
          if (pGlobal->Back_func) {
            pGlobal->Back_func();
          }
        }
        if (G.System_flg & SYS_PL_DEAD) {
          DEBUG_PRINT("Die %d %d %d %d\n", Task_status(1), Main.Bg_chg_flg, G.Cut_no, G.Next_cut_no);
        }
        if ((G.System_flg & SYS_PL_DEAD) && !Task_status(1) && !Main.Bg_chg_flg && G.Cut_no == G.Next_cut_no) {
          Task_execute(1, Die_demo);
          G.System_flg &= ~SYS_PL_DEAD;
        }
      Trans:
        if (G.Status_flg & STAT_MIRROR) {
          Mirror_matrix_set();
        }
        if (!(G.System_flg & SYS_DIE_SPR)) {
          Psp_trans();
        }
        if (Game.Plight_flg & 1) {
          Gun_light_set();
        }
        Ambient_scale_set(G.pRoom->pLight[G.Cut_no].Ambient[0], G.pRoom->pLight[G.Cut_no].Ambient[1],
                    G.pRoom->pLight[G.Cut_no].Ambient[2]);
        Em30_flg = 0;
        for (ppEm2 = &pGlobal->pEnemy[0]; ppEm2 != pGlobal->ppEnemy_end; ppEm2++) {
          pEm2 = *ppEm2;
          pGlobal->pEm = pEm2;
          if (pEm2->Be_flg & BE_ACTIVE) {
            if ((pKage = pEm2->pKage_work) == 0) {
              DEBUG_MES("No shadow work\n");
              break;
            }
            if (pEm2 == PLAYER(pGlobal)) {
              Kofs.vx = pEm2->Kage_ofs;
              Kofs.vz = 0;
              Rot_vector(pEm2->Cdir_y, &Kofs, &Kofs);
              Kpos.vx = pKage->pPos->vx + Kofs.vx;
              Kpos.vy = pKage->pPos->vy;
              Kpos.vz = pKage->pPos->vz + Kofs.vz;
              pEm2->Ground = Sca_get_ground(&Kpos, 0, pEm2->Sc_id << 8, 0);
            } else {
              pEm2->Ground = Sca_get_ground(pKage->pPos, 0, pEm2->Sc_id << 8, 0);
            }
            if (pEm2->pTbefore_func) {
              ((void (*)(ENEMY_WORK *))pEm2->pTbefore_func)(pEm2);
            }
            if (pEm2->Id == 0x30) {
              Em30_flg = 1;
            }
            Joint_trans2(pEm2, pEm2->pSin_parts_ptr, pEm2->Be_flg, &pEm2->Pos_x);
            if (G.Status_flg & STAT_MIRROR) {
              Mirror_trans(pEm2);
            }
            MulKage(pKage, pEm2->Ground, pEm2->Cdir_y, (pEm2->Be_flg & BE_NO_SHADOW) >> 9);
            if (pEm2->pTafter_func) {
              ((void (*)(ENEMY_WORK *))pEm2->pTafter_func)(pEm2);
            }
            pEm2->Old_x = pEm2->Pos_x;
            pEm2->Old_y = pEm2->Pos_y;
            pEm2->Old_z = pEm2->Pos_z;
            pEm2->Old_x2 = *(long *)((uchar *)pEm2 + 0x84);
            pEm2->Old_y2 = *(long *)((uchar *)pEm2 + 0x88);
            pEm2->Old_z2 = *(long *)((uchar *)pEm2 + 0x8C);
          }
        }
        if (Game.Plight_flg) {
          Gun_light_reset();
        }
        Kage_work_sort();
        Kage_work9_sort();
        Om_trans();
        if (Game.Move_flg) {
          Esp_move();
        }
        Prim_trans();
        Shake_ck();
        if (G.System_flg & SYS_DEMO) {
          Title_demo_disp();
        }
      Next:
        if (G.System_flg & SYS_ENDING) {
          Bg_set_mode(2, 0);
        }
        pCtcb->Routine = 2;
        Task_sleep(1);
        return;
      }
      if (!(G.System_flg & SYS_SURVIVOR) && !(G.Status_flg & STAT_SCENARIO_B) && !(G.System_flg & 0x80) &&
          (G.System_flg & SYS_NEW_GAME) &&
          !Flg_ck(pGlobal->Common_flg, 6) && !pGlobal->Save_cnt) {
        G.System_flg |= 0x80;
      }
    Exit:
      Rumble_clear();
      Bg_set_mode(2, 0);
      if ((G.System_flg & SYS_DEMO) && !Main.Pdemo_skip) {
        Game_state_clr(1);
        Main.Pollhost_flg = 0;
        G.System_flg |= 2;
        Task_execute(1, Pollhost_wait);
        Task_chain(Title);
      } else {
        Main.Pdemo_skip = 1;
        Game_state_clr(1);
        Task_chain(Title);
      }
      pCtcb->Routine = 0;
  }
}

void Pollhost_wait(void) {
  if (Main.Pollhost_flg == 0) {
    Task_sleep(1);
  } else {
    Main.Pollhost_flg = 0;
    Task_exit();
  }
}

void Set_door(void) {
  GLOBAL *pG = &G;

  Set_door_flg = 1;
  switch (pCtcb->Sub_rtn) {
  default:
    Rumble_clear();
    if (G.System_flg & SYS_EX) {
      Door_key_ck();
    }
    pCtcb->Sub_rtn = 2;
  case 2:
    if (!(G.System_flg & SYS_EX) || !Flg_ck(pG->Zapping_flg, 0x3F)) {
      Bg_set_mode(2, 0);
      Task_execute(1, Door_main);
      pCtcb->Sub_rtn = 3;
  case 3:
      Door_snd_load();
      if (pCtcb->Stop) {
        return;
      }
      pCtcb->Sub_rtn = 4;
    } else {
      G.Next_cut_no = G.Cut_no;
      G.System_flg |= SYS_DOOR;
      G.unk3C23 = 0xFF;
      Next_work.Routine = 0;
      Task_execute(1, Next_main);
      pCtcb->Sub_rtn = 5;
  case 5:
      if ((G.System_flg & SYS_DOOR) && Next_work.Routine != 4) {
        Task_sleep(1);
        return;
      }
    }
  case 4:
    PL->Pos_x = PL->Sca_old_x = PL->Old_x = Swap16(G.pSce_aot_on->Next_pos_x);
    PL->Pos_y = PL->Old_y = Swap16(G.pSce_aot_on->Next_pos_y);
    PL->Pos_z = PL->Sca_old_z = PL->Old_z = Swap16(G.pSce_aot_on->Next_pos_z);
    G.Player_Cdir_y = Swap16(G.pSce_aot_on->Next_cdir_y);
    G.Player_nFloor = G.pSce_aot_on->Next_nfloor;
    PL->Ground = G.Player_nFloor * -1800;
    G.Cut_no = G.Next_cut_no = G.pSce_aot_on->Next_cut;
    G.Room_no_old = G.Room_no + ((G.Stage_no + 1) << 8);
    G.Room_no = G.pSce_aot_on->Next_room;
    DEBUG_PRINT("Room %d %d %d\n", G.Stage_no, G.pSce_aot_on->Next_room, G.pSce_aot_on->Next_stage % 9);
    if (G.Stage_no != G.pSce_aot_on->Next_stage % 9) {
      G.Stage_no = G.pSce_aot_on->Next_stage % 9;
      Set_stage();
      if (pCtcb->Stop) {
        pCtcb->Sub_rtn = 6;
        return;
      }
    }
    pCtcb->Sub_rtn = 6;
  case 6:
    if (G.Status_flg & STAT_DOOR_LOAD) {
      Task_sleep(1);
      return;
    }
    pCtcb->Sub_rtn = 7;
  case 7:
    Snd_bgm_ck();
    if (pCtcb->Stop) {
      return;
    }
    Kage_work_init();
    Kage_work9_init();
    pCtcb->Sub_rtn = 8;
  case 8:
    Set_room();
    if (pCtcb->Stop) {
      return;
    }
    pCtcb->Sub_rtn = 10;
  case 10:
    if (G.System_flg & SYS_DOOR) {
      Task_sleep(1);
      return;
    }
    Bg_set_mode(0, 0);
    Cut_check(1);
    Main.Bg_chg_flg = 1;
    pCtcb->Sub_rtn = 11;
    Task_sleep(1);
    return;
  case 11:
    DEBUG_PRINT("Status %x\n", G.Status_flg & 0x400000);
    if (G.Status_flg & 0x400000) {
      Bg_set_mode(2, 0);
      G.Status_flg &= ~0x400000;
    }
    D_sce_at_10B2C = 0;
    pCtcb->Sub_rtn = 0;
    Set_door_flg = 0;
  }
}

void Gun_light_set(void) {
  LIGHT_CUT_DATA *pLight;

  pLight = &G.pRoom->pLight[G.Cut_no];
  Memcpy(&Game.Plight_bak, pLight, sizeof(LIGHT_CUT_DATA));
  pLight->Mode[2] = 0;
  pLight->L[2] = 1;
  Esp_tmp_sv.vx = 1200;
  Esp_tmp_sv.vz = 0;
  Rot_vector(G.Player_Cdir_y, &Esp_tmp_sv, &Esp_tmp_sv);
  Game.Plight_pos.vx = G.Player_M.t[0] + Esp_tmp_sv.vx;
  Game.Plight_pos.vy = -2400;
  Game.Plight_pos.vz = G.Player_M.t[2] + Esp_tmp_sv.vz;
  Game.Plight_col[0] = 255;
  Game.Plight_col[1] = 230;
  Game.Plight_col[2] = 160;
  switch (Game.Plight_cnt) {
    case 0:
      if (pLight->Col[2][0] < Game.Plight_col[0]) {
        pLight->Col[2][0] = Game.Plight_col[0];
      }
      if (pLight->Col[2][1] < Game.Plight_col[1]) {
        pLight->Col[2][1] = Game.Plight_col[1];
      }
      if (pLight->Col[2][2] < Game.Plight_col[2]) {
        pLight->Col[2][2] = Game.Plight_col[2];
      }
      Game.Plight_cnt++;
      break;
    case 1:
      if (pLight->Col[2][0] < Game.Plight_col[0] / 2) {
        pLight->Col[2][0] = Game.Plight_col[0] / 2;
      }
      if (pLight->Col[2][1] < Game.Plight_col[1] / 2) {
        pLight->Col[2][1] = Game.Plight_col[1] / 2;
      }
      if (pLight->Col[2][2] < Game.Plight_col[2] / 2) {
        pLight->Col[2][2] = Game.Plight_col[2] / 2;
      }
      Game.Plight_cnt++;
      break;
  }
  pLight->Pos[2][0] = Game.Plight_pos.vx;
  pLight->Pos[2][1] = Game.Plight_pos.vy;
  pLight->Pos[2][2] = Game.Plight_pos.vz;
  pLight->L[2] = 6000;
}

void Gun_light_reset(void) {
  Memcpy(&G.pRoom->pLight[G.Cut_no], &Game.Plight_bak, sizeof(LIGHT_CUT_DATA));
  if (Game.Plight_cnt > 1) {
    Game.Plight_flg = 0;
    Game.Plight_cnt = 0;
  }
}

void func_1BC48(void) {
}
