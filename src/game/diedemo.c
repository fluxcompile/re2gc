#include "diedemo.h"
#include "debug_print.h"
#include "em_sub.h"
#include "esp.h"
#include "gc_misc.h"
#include "libgte.h"
#include "main.h"
#include "pad.h"
#include "screens.h"
#include "sound.h"
#include "sub.h"

/* Death scene: fade to red, spin the camera around the body, then the "YOU DIED" sheet (diespr.c). */

extern short Critical_wait[16];
extern CUTINFO Cutinfo[15];
extern uchar Critical_id[16];
extern void (*pDie_move_tbl[7])(void);

DIEDEMO Diedemo;
VCUT Dievcut;

void Die_demo(void) {
  switch (pCtcb->Routine) {
    case 0:
      Diedemo.Rno = 0;
      Diedemo.Ctr = 0;
      if (Sce_skip_flg) {
        G.Status_flg &= ~STAT_XA_PLAY;
        Sce_skip_flg &= 0x10;
      }
      pCtcb->Routine = 1;
    case 1:
      Die_demo_move();
      if (pCtcb->Stop) {
        pCtcb->Routine = 2;
        break;
      }
    case 2:
      pCtcb->Routine = 1;
      Task_sleep(1);
      break;
  }
}

void Die_demo_move(void) {
  pDie_move_tbl[Diedemo.Rno]();
}

void Die_move_fade_out(void) {
  uchar enem;
  char i;

  i = 14;
  if (G.System_flg & SYS_PL_DEAD) {
  }
  Diedemo.Free = 0x400;
  Diedemo.Addpos = 0;
  Diedemo.Ctr = 0;
  Diedemo.Free2 = 0;
  Diedemo.Daddpos = 0;
  Diedemo.S_trans_flg = 0;
  if (G.System_flg & SYS_EM_KILL) {
    enem = PL->pEnemy_ptr->Id;
    if (enem == 0x34 && !(PL->pEnemy_ptr->Type & 1)) {
      i = 15;
    } else if (enem < 0x20) {
      i = 1;
    } else {
      if (enem == 0x39) {
        enem = 0x2e;
      }
      while (Critical_id[i] != enem && i > 0) {
        i--;
      }
    }
    Diedemo.Wait_ctr = Critical_wait[i];
  }
  G.Stop_flg |= STOP_SCE;
  G.Status_flg |= STAT_CUT_LOCK;
  G.Status_flg |= STAT_STATUS_LOCK;
  G.Next_cut_no = G.Cut_no;
  if (G.System_flg & SYS_TIME_UP) {
    Snd_bgm_suspend_clr();
    Xa_play(1, 0);
    if (!Sce_skip_flg || !(Sce_skip_flg & 0xf)) {
      G.Status_flg |= STAT_XA_PLAY;
    }
    Rumble_pulse(5, 5);
    Rumble_pulse(5, 15);
    Rumble_pulse(10, 25);
    Rumble_ramp(40, 200, 250, 5);
  } else {
    G.Status_flg &= ~STAT_TIMER;
  }
  if (!Us_flg) {
    if (G.System_flg & SYS_EM_KILL) {
      Diedemo.Rno++;
    } else {
      Diedemo.Rno += 2;
    }
  } else {
    Diedemo.Rno += 2;
  }
}

void Die_move_delay(void) {
  DEBUG_PRINT("die demo %d\n", Diedemo.Rno);
  if (--Diedemo.Wait_ctr < 0) {
    Diedemo.Rno++;
  }
}

void Die_move_wait(void) {
  static ulong Ctr2;
  static ulong Ctr;

  DEBUG_PRINT("die demo %d %d, %x\n", pCtcb->Sub_rtn, Diedemo.Rno, Diedemo.Free);
  if (pCtcb->Sub_rtn != 1) {
    if ((ushort)Diedemo.Free < 0x7fff) {
      Diedemo.Ctr += Diedemo.Addpos;
      if (G.System_flg & SYS_EM_KILL) {
        Diedemo.Addpos += 24;
      } else {
        Diedemo.Addpos += 2;
      }
      Diedemo.Free2++;
      if (Diedemo.Free2 < 3) {
        G.Stop_flg |= STOP_ALL;
      } else {
        G.Stop_flg ^= 0xfc000000;
        Diedemo.Free2 = 0;
        Snd_bgm_ctr(0x2000000);
        Snd_bgm_ctr(0x12000000);
        Snd_bgm_ctr(0x22000000);
      }
      Diedemo.Free += Diedemo.Ctr;
      if ((ushort)Diedemo.Free >= 0x7fff) {
        Diedemo.Free = 0x7fff;
        if (G.System_flg & SYS_TIME_UP) {
          if (G.Status_flg & STAT_XA_PLAY) {
            Rumble_set(1, 250, 0);
            Diedemo.Ctr = 1;
            Diedemo.Addpos = 0;
            Diedemo.Free = 0x7ffe;
          } else {
            Rumble_ramp(60, 250, 120, 0);
          }
        }
      }
      Fade_set(0x100, 0, 7, 3);
      Fade_adjust(0, Diedemo.Free, -0x100, 0);
    } else {
      Diedemo.Free2 = 0;
      G.Rumble_stop = 1;
      Die_spr_load();
      G.Rumble_stop = 0;
      G.System_flg |= SYS_DIE_SPR;
      Bg_set_mode(2, 0);
      if (G.System_flg & SYS_TIME_UP) {
        Esp_all_clr();
      } else {
        Esp_die();
      }
      G.Player_Be_flg |= BE_NO_SCA;
      Ctr2 = G.pRoom->nOmodel;
      for (Ctr = 0; Ctr < Ctr2; Ctr++) {
        G.Ob_model[Ctr].Be_flg |= BE_NO_DRAW;
      }
      if (PL->pEnemy_ptr->Id == 0x23 && G.Ob_model[1].pSuper != &GsIDMATRIX) {
        G.Ob_model[1].Be_flg &= ~BE_NO_DRAW;
      }
      if (G.System_flg & SYS_EM_KILL) {
        Die_move_set_cut();
      } else {
        Die_move_set_cut_usual();
      }
      pCtcb->Sub_rtn = 1;
      Task_sleep(1);
    }
  } else {
    pCtcb->Sub_rtn = 0;
    Diedemo.Ctr = 0;
    Diedemo.Rno += G.System_flg & SYS_EM_KILL ? 1 : 2;
    G.Stop_flg &= 0x3ffffff;
    if (!(Diedemo.Free2 & 1)) {
      G.Stop_flg |= STOP_PARTNER;
    } else {
      G.Stop_flg |= STOP_PLAYER;
    }
    Fade_set(0x100, -0xbbc, 7, 3);
  }
}

void Die_move_set_cut(void) {
  MATRIX *pMx;
  CUTINFO *pCutinfo;
  uchar Enem_id;
  char Id_ctr;
  RCUT *pRcut;

  Id_ctr = 14;
  Diedemo.Ctr = 0;
  Diedemo.Prad = 0;
  Enem_id = PL->pEnemy_ptr->Id;
  if (Enem_id == 0x34 && !(PL->pEnemy_ptr->Type & 1)) {
    Enem_id = 0x33;
  }
  if (Enem_id == 0x39) {
    Enem_id = 0x2e;
  }
  while (Critical_id[Id_ctr] != Enem_id && Id_ctr > 0) {
    Id_ctr--;
  }
  pCutinfo = &Cutinfo[Id_ctr];
  Diedemo.pCutinfo = pCutinfo;
  Diedemo.Radius = pCutinfo->Radius;
  Diedemo.P_radius = pCutinfo->P_radius;
  Diedemo.Theta = G.Player_Cdir_y;
  Diedemo.Theta &= 0xfff;
  if (Cdir_ck(PL, PL->pEnemy_ptr)) {
    Diedemo.Theta += pCutinfo->P_theta;
    Diedemo.Prad = pCutinfo->Prad;
  } else {
    Diedemo.Theta += pCutinfo->M_theta;
    Diedemo.Prad = pCutinfo->Mrad;
  }
  switch (pCutinfo->R_obj) {
    case 0:
      if (!(Diedemo.Free2 & 1)) {
        pMx = &G.Player_pSin_parts_ptr[pCutinfo->R_ptr].Workm;
      } else {
        pMx = &G.pEnemy[1]->pSin_parts_ptr[pCutinfo->R_ptr].Workm;
      }
      break;
    case 1:
      pMx = &PL->pEnemy_ptr->pSin_parts_ptr[pCutinfo->R_ptr].Workm;
      break;
  }
  pRcut = &Diedemo.Rcut;
  pRcut->View_p[1] = pMx->t[1] + pCutinfo->P_viewp;
  Diedemo.Addpos = pCutinfo->Addpos;
  Diedemo.Daddpos = 0;
  pRcut->View_r[0] = pMx->t[0];
  pRcut->View_r[2] = pMx->t[2];
  pRcut->View_r[1] = pMx->t[1] - 300;
  Die_vcut_set();
  Die_enemy_set();
  Die_light_set();
  Spiral_move();
}

void Die_move_set_cut_usual(void) {
  RCUT *pRcut;
  MATRIX *pMx;

  Diedemo.Ctr = 0;
  Diedemo.Radius = 3000;
  Diedemo.P_radius = 0;
  Diedemo.Addpos = 8;
  Diedemo.Daddpos = 1;
  Diedemo.Prad = 16;
  Diedemo.Theta = G.Player_Cdir_y;
  Diedemo.pCutinfo = Cutinfo;
  pMx = &G.Player_pSin_parts_ptr->Workm;
  pRcut = &Diedemo.Rcut;
  pRcut->View_p[1] = pMx->t[1] - 1000;
  pRcut->View_r[0] = pMx->t[0];
  pRcut->View_r[2] = pMx->t[2];
  pRcut->View_r[1] = pMx->t[1] - 300;
  Die_vcut_set();
  Die_enemy_set();
  Die_light_set();
  Spiral_move();
}

void Die_enemy_set(void) {
  ENEMY_WORK *pEm;
  ENEMY_WORK **ppEm;

  if (G.System_flg & SYS_TIME_UP) {
    for (ppEm = &G.pEnemy[1]; ppEm != G.ppEnemy_end; ppEm++) {
      pEm = *ppEm;
      if (pEm->Be_flg & BE_ACTIVE) {
        pEm->Be_flg |= BE_NO_DRAW;
      }
    }
    G.Player_Be_flg |= BE_NO_DRAW;
    return;
  }
  for (ppEm = &G.pEnemy[1]; ppEm != G.ppEnemy_end; ppEm++) {
    pEm = *ppEm;
    if (pEm->Be_flg & BE_ACTIVE) {
      if (pEm->Type & (TYPE_NO_MOVE | TYPE_SCE | TYPE_PARTNER)) {
        pEm->Be_flg |= BE_NO_DRAW;
      } else if (!(Diedemo.Free2 & 1)) {
        if (SquareRoot0((PL->Pos_x - pEm->Pos_x) * (PL->Pos_x - pEm->Pos_x) +
                        (PL->Pos_z - pEm->Pos_z) * (PL->Pos_z - pEm->Pos_z)) > 7200) {
          if (pEm->Id != 41) {
            pEm->Be_flg |= BE_NO_DRAW;
          }
        } else {
          pEm->Be_flg |= BE_NO_SCA;
        }
      } else {
        if (SquareRoot0((G.pEnemy[1]->Pos_x - pEm->Pos_x) * (G.pEnemy[1]->Pos_x - pEm->Pos_x) +
                        (G.pEnemy[1]->Pos_z - pEm->Pos_z) * (G.pEnemy[1]->Pos_z - pEm->Pos_z)) > 7200) {
          if (pEm->Id != 41) {
            pEm->Be_flg |= BE_NO_DRAW;
          }
        } else {
          pEm->Be_flg |= BE_NO_SCA;
        }
      }
    }
  }
  if (!(Diedemo.Free2 & 1)) {
    PL->pEnemy_ptr->Be_flg &= ~BE_NO_DRAW;
    PL->pEnemy_ptr->Be_flg |= BE_NO_SCA;
  } else {
    G.pEnemy[1]->pEnemy_ptr->Be_flg &= ~BE_NO_DRAW;
    G.pEnemy[1]->pEnemy_ptr->Be_flg |= BE_NO_SCA;
    G.Player_Be_flg |= BE_NO_DRAW;
    G.pEnemy[1]->Be_flg &= ~BE_NO_DRAW;
  }
}

void Die_light_set(void) {
  LIGHT_CUT_DATA *pLc;
  RCUT *pRcut;
  MATRIX *pM;

  pRcut = &Diedemo.Rcut;
  pLc = &G.pRoom->pLight[G.Cut_no];
  pM = &G.Player_pSin_parts_ptr->Workm;
  pLc->Pos[2][0] = pRcut->View_r[0] + 500;
  pLc->Pos[2][1] = pRcut->View_r[1] + 3000;
  pLc->Pos[2][2] = pRcut->View_r[2] + 500;
  pLc->Col[2][0] = 132;
  pLc->Col[2][1] = 132;
  pLc->Col[2][2] = 132;
  pLc->L[2] = 8000;
  pLc->Pos[0][0] = pM->t[0];
  pLc->Pos[0][1] = pM->t[1] - 300;
  pLc->Pos[0][2] = pM->t[2];
  pLc->Col[0][0] = 120;
  pLc->Col[0][1] = 120;
  pLc->Col[0][2] = 120;
  pLc->L[0] = 4000;
  pLc->Mode[0] = 0;
  pLc->Col[1][0] = 0;
  pLc->Col[1][1] = 0;
  pLc->Col[1][2] = 0;
}

void Die_vcut_set(void) {
  VCUT *pVcut;
  long Ctr1;
  MATRIX *pM;

  pVcut = &Dievcut;
  pM = &G.Player_pSin_parts_ptr->Workm;
  if (!Us_flg) {
    pVcut->Xz[0][0] = -1;
    pVcut->Xz[0][1] = 1;
    pVcut->Xz[1][0] = -1;
    pVcut->Xz[1][1] = -1;
    pVcut->Xz[2][0] = 1;
    pVcut->Xz[2][1] = 1;
    pVcut->Xz[3][0] = 1;
    pVcut->Xz[3][1] = -1;
  } else {
    for (Ctr1 = 0; Ctr1 <= 3; Ctr1++) {
      pVcut->Xz[Ctr1][0] = 0;
      pVcut->Xz[Ctr1][1] = 0;
    }
  }
  G.Cccut = pVcut;
}

void Die_move_pause(void) {
  Spiral_move();
  if (++Diedemo.Ctr > Diedemo.pCutinfo->Wait_ctr) {
    Diedemo.P_radius = 0;
    Diedemo.Prad = 0;
    Diedemo.Addpos = 0;
    Diedemo.Ctr = 0;
    Diedemo.Rno++;
  }
}

void Die_move_main(void) {
  LIGHT_CUT_DATA *pLc;

  pLc = &G.pRoom->pLight[G.Cut_no];
  if (G.System_flg & SYS_EM_KILL) {
    if (Diedemo.Ctr >= 6 && Diedemo.Ctr <= 9) {
      pLc->Col[2][0] = 255;
      pLc->Col[2][1] = 0;
      pLc->Col[2][2] = 0;
      pLc->L[2] = 20000;
    } else if (Diedemo.Ctr >= 10 && Diedemo.Ctr <= 20) {
      pLc->Col[2][0] -= 12;
      pLc->Col[2][1] += 13;
      pLc->Col[2][2] += 13;
      pLc->L[2] -= 1200;
    }
  }
  if (!Diedemo.Ctr) {
    Die_snd_trans(0xc68);
    Rumble_clear();
    Pad_rumble_off();
    Die_spr_init();
  }
  Die_spr_move();
  Spiral_move();
  if (++Diedemo.Ctr == 170) {
    Diedemo.Addpos = 10;
    Diedemo.Daddpos = 2;
    Diedemo.Prad = 16;
    Diedemo.Ctr = 0;
    Diedemo.Rno++;
  }
  if ((pDiespr->Free = 1) != 0) {
    pLc->Col[0][0] = 60;
    pLc->Col[0][1] = 60;
    pLc->Col[0][2] = 60;
  }
}

void Die_move_out(void) {
  LIGHT_CUT_DATA *pLc;

  pLc = &G.pRoom->pLight[G.Cut_no];
  Die_spr_move();
  Spiral_move();
  if (++Diedemo.Ctr == 110) {
    Fade_set(0x200, 0x200, 7, 3);
  }
  if (Diedemo.Ctr > 162) {
    Diedemo.Rno++;
  }
  pLc->Col[0][0] -= pLc->Col[0][0] != 0 ? 1 : 0;
  pLc->Col[0][1] -= pLc->Col[0][1] != 0 ? 1 : 0;
  pLc->Col[0][2] -= pLc->Col[0][2] != 0 ? 1 : 0;
  pLc->L[0] -= pLc->L[0] > 100 ? 100 : 0;
}

void Die_move_end(void) {
  G.System_flg &= ~SYS_EM_KILL;
  G.System_flg &= ~SYS_DIE_SPR;
  G.System_flg &= ~SYS_GAME;
  Diedemo.Rno = 0;
  Snd_sys_init2();
  Task_exit();
}

void Spiral_move(void) {
  RCUT *pRcut;
  DIEDEMO *pDiedemo;
  MATRIX *pMx;

  pDiedemo = &Diedemo;
  pRcut = &pDiedemo->Rcut;
  pDiedemo->Radius -= pDiedemo->P_radius;
  switch (Diedemo.pCutinfo->R_obj) {
    case 0:
      if (!(Diedemo.Free2 & 1)) {
        pMx = &G.Player_pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
      } else {
        pMx = &G.pEnemy[1]->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
      }
      break;
    case 1:
      pMx = &PL->pEnemy_ptr->pSin_parts_ptr[Diedemo.pCutinfo->R_ptr].Workm;
      break;
  }
  pRcut->View_p[1] -= pDiedemo->Addpos;
  pDiedemo->Addpos += pDiedemo->Daddpos;
  pRcut->View_p[0] = pMx->t[0] + (pDiedemo->Radius * rcos(pDiedemo->Theta) >> 12);
  pRcut->View_p[2] = pMx->t[2] - (pDiedemo->Radius * rsin(pDiedemo->Theta) >> 12);
  pDiedemo->Theta -= pDiedemo->Prad;
  pDiedemo->Theta &= 0xfff;
  pRcut->View_r[0] += (pMx->t[0] - pRcut->View_r[0]) / 30;
  pRcut->View_r[2] += (pMx->t[2] - pRcut->View_r[2]) / 30;
  pRcut->View_r[1] += (pMx->t[1] - 300 - pRcut->View_r[1]) / 5;
  Set_view(pRcut->View_p, pRcut->View_r);
  Camera_pos_set(0, pRcut->View_p, pRcut->View_r);
  SetGeomScreen(208);
  Camera_fov_set(0, 0x3c);
  gte_SetRotMatrix(&GsWSMATRIX);
  gte_SetTransMatrix(&GsWSMATRIX);
}

short Critical_wait[16] = {180, 95, 10, 90, 145, 145, 0, 84, 81, 0, 0, 90, 95, 100, 10, 0};

CUTINFO Cutinfo[15] = {
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 91, 0, 0, 0},
  {3000, 8, -5, 2, 600, 2, 1500, -1000, 91, 0, 0, 35},
  {3500, 8, -4, 7, 0, -7, 2048, -1000, 96, 0, 0, 35},
  {3500, 10, 20, 4, 600, -4, 1500, -600, 86, 0, 2, 35},
  {3000, 8, 2, 4, 600, -4, 1500, -600, 150, 0, 1, 35},
  {3000, 8, 2, 4, 600, -4, 1500, -600, 120, 0, 8, 35},
  {3000, 8, 2, 4, 600, -4, 1500, -600, 120, 0, 8, 25},
  {3600, 8, 2, 4, 600, -4, 1500, -600, 86, 0, 0, 0},
  {3000, -6, 8, 8, 600, -8, 1500, -600, 82, 0, 0, 0},
  {4000, 8, -10, 12, 600, 12, 1500, -2000, 75, 0, 0, 0},
  {3000, 8, -10, 2, 600, 2, 1500, -600, 83, 0, 0, 35},
  {3000, 8, -10, 2, 600, 2, 1500, -600, 81, 0, 0, 35},
  {3500, 8, -10, 2, 600, 2, 1500, -600, 81, 0, 0, 0},
  {8600, 4, -10, 2, 2148, -2, 1948, 1800, 85, 1, 0, 0},
  {3500, 8, -4, 7, 0, -7, 2048, -1000, 96, 0, 0, 35},
};

uchar Critical_id[16] = {
  0x00, 0x10, 0x22, 0x20, 0x30, 0x27, 0x2e, 0x33, 0x31, 0x23, 0x2a, 0x2b, 0x34, 0x36, 0x24, 0xff,
};

void (*pDie_move_tbl[7])(void) = {Die_move_fade_out, Die_move_delay, Die_move_wait, Die_move_pause,
                                  Die_move_main,     Die_move_out,   Die_move_end};
