#include "player.h"
#include "debug_print.h"
#include "gc_misc.h"
#include "gx_model.h"
#include "gxt.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "om.h"
#include "sca.h"
#include "sce.h"
#include "sub.h"
#include "system.h"

CC_WORK Cc_work;

#define OM_ID_BOX 2
#define OM_BOX_IDLE 0
#define OM_BOX_TIP 1
#define OM_BOX_FALL 2
#define OM_BOX_BOUNCE 3
#define OM_BOX_SETTLE 4

/* Explosion parameters in the parts' free work. */
#define BOMB_V0_X(p) ((p)->Free[0])
#define BOMB_V0_Y(p) ((p)->Free[1])
#define BOMB_V0_Z(p) ((p)->Free[2])
#define BOMB_G(p) ((p)->Free[3])
#define BOMB_CNT0(p) (((ushort *)(p)->Free)[4])
#define BOMB_GXZ(p) ((p)->Free[6])

void Om_move_box(OBJ_MODEL_WORK *pOm);
void Om_set_fall_dir(OBJ_MODEL_WORK *pOm);
void Col_chg(CC_PARTS_WORK *pCcp, RECT *pRect, ulong Ctr);
void Tex_chg(CC_PARTS_WORK *pCcp, RECT *pRect, ulong Ctr);

void Om_init(ulong Om_no, ulong pTmd_adr) {
  OBJ_MODEL_WORK *pOm;

  pOm = &G.Ob_model[Om_no];
  if ((ulong)G.pOld_tmd != pTmd_adr) {
    G.pOld_tmd = (void *)pTmd_adr;
    Mapping_tmd(1, pTmd_adr, pOm->Tpage, pOm->Clut);
  }
  *(ulong *)&pOm->Routine_0 = 0;
  pOm->pTmd = pTmd_adr;
  pOm->pTmd += 0xc;
  pOm->pTmd2 = pOm->pTmd + 0x1c;
  pOm->Poly_rgb = 0x808080;
  pOm->pPacket = (ulong)G.pFree_work;
  G.pFree_work = Tmd_prim_copy((struct TMD_OBJ *)pOm->pTmd, G.pFree_work, 0);
  pOm->pPacket2 = (ulong)G.pFree_work;
  G.pFree_work = Tmd_prim_copy((struct TMD_OBJ *)pOm->pTmd2, G.pFree_work, 1);
}

void Col_chg_init(ulong Col_wk_no, CC_PARTS_WORK *pCcp) {
  ulong Clut;
  ulong D0;
  OBJ_MODEL_WORK *pOm;
  ulong i;
  RECT *pRect;

  pOm = pCcp->pOm;
  Clut = GetClut(0x130, Col_wk_no + 0x1e0);
  D0 = Gxm_clut_set((struct GXM_SET *)pOm, Clut);
  for (i = 0; i < 2; i++) {
    pRect = &pCcp->Rect[i];
    pRect->y = (D0 >> 6) & 0x3ff;
    pRect->w = 16;
    pRect->h = 1;
  }
}

void Tex_chg_init(ulong Col_wk_no, CC_PARTS_WORK *pCcp) {
  OBJ_MODEL_WORK *pOm;
  ulong i;
  RECT *pRect;

  pOm = pCcp->pOm;
  if (Cc_work.Tpage != pOm->Tpage) {
    Cc_work.Tpage = pOm->Tpage;
    pCcp = &Cc_work.Cc_parts[Col_wk_no];
    pCcp->Cc_num = pCcp->Cc_num + 1;
    pCcp->Cc_cnt = pCcp->Cc_wait;
    pCcp->Tex_x = (pOm->Tpage % 16) << 6;
    pCcp->Tex_y = (pOm->Tpage / 16) << 8;
    for (i = 0; i < 2; i++) {
      pRect = &pCcp->Rect[i];
      pRect->w = 0x20;
      pRect->h = 0x40;
    }
  }
}

void Tex_ctr(void) {
  CC_PARTS_WORK *pCc;
  RECT *pRect;
  ulong i;
  ulong n;
  ulong Ofs;
  uchar *pDb;

  n = Cc_work.Ccol_no;
  if (n) {
    Ofs = G.Cbuf_id;
    pDb = G.Ot2[G.Cbuf_id];
    pCc = Cc_work.Cc_parts;
    i = 0;
    do {
      pRect = &pCc->Rect[Ofs];
      if (pCc->Cc_ctr & 0x80) {
        Col_chg(pCc, pRect, pCc->Cc_ctr & ~0x80);
        Gxt_tlut_copy(pRect, 0x130, i + 0x1e0);
      } else if (pCc->Cc_ctr & 0x40) {
        Tex_chg(pCc, pRect, pCc->Cc_ctr & ~0x40);
        Gxt_vram_copy(pRect, pCc->Tex_x, pCc->Tex_y);
      }
      pCc++;
    } while (++i < n);
  }
}

void Col_chg(CC_PARTS_WORK *pCcp, RECT *pRect, ulong Ctr) {
  switch ((long)Ctr) {
  case 0:
    pRect->x = pCcp->Cc_num << 4;
    break;
  case 1:
    pRect->x = (pCcp->Cc_cnt / pCcp->Cc_wait) << 4;
    if (pCcp->Cc_cnt != pCcp->Cc_num * pCcp->Cc_wait - 1) {
      pCcp->Cc_cnt++;
    }
    break;
  case 2:
    pRect->x = (pCcp->Cc_cnt / pCcp->Cc_wait) << 4;
    pCcp->Cc_cnt++;
    if (pCcp->Cc_cnt == pCcp->Cc_num * pCcp->Cc_wait) {
      pCcp->Cc_cnt = 0;
    }
    break;
  case 3:
    pRect->x = (pCcp->Cc_cnt / pCcp->Cc_wait) << 4;
    pCcp->Cc_cnt++;
    if (pCcp->Cc_cnt == pCcp->Cc_num * pCcp->Cc_wait) {
      pCcp->Cc_cnt -= pCcp->Cc_wait;
      pCcp->Cc_ctr = 0x84;
    }
    break;
  case 4:
    pCcp->Cc_cnt--;
    pRect->x = (pCcp->Cc_cnt / pCcp->Cc_wait) << 4;
    if (!pCcp->Cc_cnt) {
      pCcp->Cc_cnt += pCcp->Cc_wait;
      pCcp->Cc_ctr = 0x83;
    }
    break;
  }
}

#define TEX_X(p) ((p)->Tex_x + (((p)->Cc_cnt / (p)->Cc_wait) / 4 << 5))
#define TEX_Y(p) ((p)->Tex_y + (((p)->Cc_cnt / (p)->Cc_wait) % 4 << 6))

void Tex_chg(CC_PARTS_WORK *pCcp, RECT *pRect, ulong Ctr) {
  switch ((long)Ctr) {
  case 0:
    pRect->x = (pCcp->Cc_num / 4) << 5;
    pRect->y = (pCcp->Cc_num % 4) << 6;
    break;
  case 1:
    pRect->x = TEX_X(pCcp);
    pRect->y = TEX_Y(pCcp);
    if (pCcp->Cc_cnt != pCcp->Cc_num * pCcp->Cc_wait - 1) {
      pCcp->Cc_cnt++;
    }
    break;
  case 2:
    pRect->x = TEX_X(pCcp);
    pRect->y = TEX_Y(pCcp);
    pCcp->Cc_cnt++;
    if (pCcp->Cc_cnt == pCcp->Cc_num * pCcp->Cc_wait) {
      pCcp->Cc_cnt = pCcp->Cc_wait;
    }
    break;
  case 3:
    pRect->x = TEX_X(pCcp);
    pRect->y = TEX_Y(pCcp);
    pCcp->Cc_cnt++;
    if (pCcp->Cc_cnt == pCcp->Cc_num * pCcp->Cc_wait) {
      pCcp->Cc_cnt -= pCcp->Cc_wait;
      pCcp->Cc_ctr = 0x44;
    }
    break;
  case 4:
    pCcp->Cc_cnt--;
    pRect->x = TEX_X(pCcp);
    pRect->y = TEX_Y(pCcp);
    if ((uchar)pCcp->Cc_cnt == pCcp->Cc_wait) {
      pCcp->Cc_cnt += pCcp->Cc_wait;
      pCcp->Cc_ctr = 0x43;
    }
    break;
  }
}

void Om_move(void) {
  GLOBAL *pG;
  OBJ_MODEL_WORK *pOm;
  OBJ_MODEL_WORK *pOm2;
  OBJ_MODEL_WORK *pHit_om;
  ENEMY_WORK *pEm;
  ENEMY_WORK **ppEm;
  short Bak_pos_x;
  short Bak_pos_z;
  ulong Hit_cnt;

  pG = &G;
  if (G.Stop_flg & STOP_OM) {
    return;
  }
  G.Status_flg &= ~STAT_PUSHING;
  Hit_cnt = 0;
  pHit_om = 0;
  Tex_ctr();
  Om_Jump_ck(PLAYER(&G));
  for (pOm = pG->Ob_model; pOm != pG->pObj_work_end; pOm++) {
    if (pOm->Be_flg & BE_ACTIVE) {
      switch (pOm->Free0) {
      case OM_ID_BOX:
        Om_move_box(pOm);
        break;
      }
      Oma_set_ofs(pOm);
      pOm->nFloor = pOm->M.t[1] / -1800;
      if (PLAYER(pG)->Routine_1 != PL_MV_WALK && PLAYER(pG)->Routine_1 != PL_MV_PUSH) {
        pOm->Push_cnt = 0;
      }
      for (ppEm = &pG->pEnemy[1]; ppEm != pG->ppEnemy_end; ppEm++) {
        pEm = *ppEm;
        if (pEm->Be_flg & BE_ACTIVE) {
          Oma_ck_oba(pEm, pOm, 0);
        }
      }
      if (pOm->Be_flg & 0x200) {
        Oma_ck_oba(PLAYER(pG), pOm, 1);
      } else if (pOm != PLAYER(pG)->pOn_om) {
        if (Oma_ck_oba(PLAYER(pG), pOm, 2)) {
          Hit_cnt++;
          if (PLAYER(pG)->nFloor == pOm->nFloor && Oma_ck_front(PLAYER(pG), pOm)) {
            pHit_om = pOm;
          }
        }
      } else {
        Oma_pull(PLAYER(pG), pOm);
      }
      if (pOm->Free0 == OM_ID_BOX && pOm->Routine_0 == OM_BOX_IDLE && Sca_ck_hit_om(pOm, 0x4000, 0x100) & 4) {
        Om_set_fall_dir(pOm);
        pOm->Routine_0 = OM_BOX_TIP;
      }
    }
    pOm->Water = 0;
  }
  if (Hit_cnt != 1 || !pHit_om) {
    goto end;
  }
  pOm = pHit_om;
  if (pOm->Be_flg & BE_NO_OBA) {
    goto end;
  }
  if (pOm->Be_flg & BE_PUSHABLE) {
    pOm->Push_cnt++;
    Bak_pos_x = pOm->M.t[0];
    Bak_pos_z = pOm->M.t[2];
    if (pOm->Push_cnt > 5) {
      Oma_ck_oba(PLAYER(pG), pOm, 1);
      if (Sca_ck_hit_om(pOm, 0x4000, 0) & 1) {
        pOm->Push_cnt = 0;
      } else {
        Hit_cnt = 0;
        for (ppEm = &pG->pEnemy[1]; ppEm != pG->ppEnemy_end; ppEm++) {
          pEm = *ppEm;
          if (pEm->Be_flg & BE_ACTIVE) {
            Hit_cnt += Oma_ck_oba(pEm, pOm, 1);
          }
        }
        for (pOm2 = pG->Ob_model; pOm2 != pG->pObj_work_end; pOm2++) {
          if (pOm != pOm2 && pOm2->Be_flg & BE_ACTIVE) {
            Hit_cnt += Oma_ck_om(pOm2, pOm);
          }
        }
        if (Hit_cnt) {
          pOm->Push_cnt = 0;
        } else {
          G.Status_flg |= STAT_PUSHING;
          if (pOm->Push_cnt != 6) {
            pOm->Push_cnt = 7;
            goto end;
          }
        }
      }
    }
  set:
    pOm->M.t[0] = Bak_pos_x;
    pOm->M.t[2] = Bak_pos_z;
    Oma_set_ofs(pOm);
    Sca_ck_hit_om(pOm, 0x4000, 0);
  }
end:
  for (pOm = pG->Ob_model; pOm != pG->pObj_work_end; pOm++) {
    if (pOm->Be_flg & BE_ACTIVE) {
      Oma_ck_oba(PLAYER(pG), pOm, 0);
    }
    pOm->Sca_old_x = pOm->Atd_x;
    pOm->Sca_old_z = pOm->Atd_z;
  }
  if (!PLAYER(pG)->pOn_om) {
    *(ushort *)&PLAYER(pG)->Status_flg &= ~0x600;
  }
}

void Om_trans(void) {
  OBJ_MODEL_WORK *pOm;
  PARTS_W *pP;
  ulong i;
  ulong n;
  ulong Id;
  ulong Draw;
  ulong Flg;
  long Sp;
  ulong Room;
  MATRIX Mtx;

  Flg = 0;
  n = G.pRoom->nOmodel;
  Id = Room_id_get(1);
  Sys_work.Draw_flg |= 4;
  i = 0;
  while (i < n) {
    pOm = &G.Ob_model[i];
    i++;
    if (!(pOm->Be_flg & BE_ACTIVE)) {
      continue;
    }
    if (pOm->Be_flg & BE_NO_DRAW) {
      continue;
    }
    Sp = 0;
    Draw = 1;
    if (Id == 0xC0409 && i == 5) {
      pOm->Cdir_z = -40;
    }
    RotMatrix((SVECTOR *)&pOm->Cdir_x, &pOm->M);
    CompM(pOm->pSuper, &pOm->M, &pOm->Workm);
    if (pOm->Free0 == OM_ID_BOX) {
      pOm->Workm.t[1] -= 900;
    }
    if (G.System_flg & SYS_EX) {
      if (Id == 0xA0112) {
        continue;
      }
      if (Id == 0x40A && i == 1) {
        pOm->Workm.t[0] += 150;
      }
      if (Id == 0x1040A && i == 1) {
      }
    } else {
      if ((G.System_flg & SYS_TOFU) || (G.System_flg & SYS_SURVIVOR)) {
        if (Id == 0xC011C && i <= 3) {
          Sp = -1;
        }
      }
      if (G.Status_flg & STAT_SCENARIO_B) {
        if ((Id == 0x7010E || Id == 0x6010E) && i == 2) {
          pOm->Workm.t[0] -= 50;
        }
        if (Id == 0x2060A && i == 8) {
          Draw = 0;
        }
        if ((Id == 0x80701 || Id == 0x90701) && i >= 3 && i <= 8) {
          pOm->Workm.t[0] += 250;
          pOm->Workm.t[1] += 50;
        }
      } else {
        if ((Id == 0xC0615 || Id == 0xB0615) && (i == 7 || i == 8)) {
          pOm->Workm.t[0] += 20;
          pOm->Workm.t[1] += 50;
          pOm->Workm.t[2] -= 100;
          Draw = 0;
        }
        if (Id == 0x90615 && i == 4) {
          continue;
        }
        if (Id == 0x4060D && i == 4) {
          Draw = 0;
        }
      }
      if ((Id & 0xffff) == 0x60D && (i == 5 || i == 6 || i == 7)) {
        Sp = -1;
      }
      if ((Id & 0xffff) == 0x502 && i == 3) {
        Draw = 0;
      }
      if (Id == 0xA040A && i == 1) {
        pOm->Workm.t[1] += 650;
      }
      if (Id == 0x40A && i == 3) {
        pOm->Workm.t[0] += 150;
      }
      if (Id == 0x1040A && i == 3) {
      }
      if (Id == 0x2060A && i <= 4) {
        Draw = -1;
      }
      if (Id == 0x30307 && i == 3 && pOm->Workm.t[1] != 0) {
        continue;
      }
      if (Id == 0x2040B && i == 2) {
        continue;
      }
      if (Id == 0x60111 && i == 5) {
        pOm->Workm.t[0] -= 120;
        pOm->Workm.t[1] += 140;
        pOm->Workm.t[2] -= 350;
      }
    }
    if (Id == 0x40703 && i == 1) {
      pOm->Workm.t[0] += 200;
      pOm->Workm.t[2] += 450;
    }
    if (Id == 0x20615 && i == 1) {
    }
    if (Id == 0x30409 && i == 3) {
    }
    if (Id == 0xE0110 && i <= 3) {
      pOm->Workm.t[0] += 500;
      pOm->Workm.t[2] -= 450;
    }
    Set_light(pOm->Workm.t);
    Light_mtx_save(i + 0xbf);
    SetColorMatrix(&COLORMATRIX);
    MulMatrix0(&LIGHTMATRIX, &pOm->Workm, &Mtx);
    SetLightMatrix(&Mtx);
    CompM(&GsWSMATRIX, &pOm->Workm, &Mtx);
    SetRotMatrix(&Mtx);
    SetTransMatrix(&Mtx);
    Flg = (pOm->Attribute >> 1) & 1;
    if (Draw) {
      Gxm_om_draw_req(pOm, i - 1, 0, Sp);
    }
    if (Id == 0x30616 && pOm->Work_no == 1) {
      goto next;
    }
    if (pOm->Free0 == 1) {
      Om_cell_hide(pOm, Flg);
      goto next;
    }
    if (!Hit_ck_point4((VECTOR *)pOm->Workm.t, G.Cccut) && !(pOm->Be_flg & BE_ALWAYS_DRAW)) {
      goto next;
    }
    pP = &pOm->Parts;
    if (pP->Be_flg & PARTS_BOMB) {
      Bomb_Parts_Sort(&pOm->Parts, pOm->Work_no);
      ((ushort *)pP->Free)[4]++;
      if (((ushort *)pP->Free)[4] == 30) {
        pOm->Be_flg = 0;
      }
      goto next;
    }
    Room = Id & 0xfff;
    if (Room == 0x302 && Flg) {
      pOm->Poly_rgb = 0xff808080;
    } else {
      pOm->Poly_rgb &= 0xffffff;
    }
  next:
    pOm->Old_x = pOm->M.t[0];
    pOm->Old_y = pOm->M.t[1];
    pOm->Old_z = pOm->M.t[2];
    pOm->Atd_old_x = pOm->Atd_x;
    pOm->Atd_old_y = pOm->Atd_y;
    pOm->Atd_old_z = pOm->Atd_z;
  }
}

/* Color cycling work, then the falling box state. */
short Dir_sum;
short Pos_spd;
short Pos_spd_add;
short Om_Dir_spd;
short Dir_spd_add;
SVECTOR Om_Add_dir;
short Fall_spd;
uchar In_water_flg;
short Om_fall_dir_x;
short Om_fall_dir_z;
short Om_Ground;
short Om_fall_old_dir_x;
short Om_fall_old_dir_z;
uchar D_om_934[0xC]; /* unused */

void Om_move_box(OBJ_MODEL_WORK *pOm) {
  LVECTOR Water_pos;

  switch (pOm->Routine_0) {
  case OM_BOX_IDLE:
    return;
  case OM_BOX_TIP:
    Dir_sum = 0;
    Pos_spd = Pos_spd_add = 13;
    Om_Dir_spd = 0;
    Dir_spd_add = 8;
    Om_Add_dir.vx = 0;
    Om_Add_dir.vy = 0;
    Om_Add_dir.vz = 0;
    Fall_spd = 0;
    In_water_flg = 0;
    pOm->Routine_0 = OM_BOX_FALL;
    pOm->Routine_1 = 0;
  case OM_BOX_FALL:
    pOm->M.t[0] += Pos_spd * Om_fall_dir_x;
    pOm->M.t[2] += Pos_spd * Om_fall_dir_z;
    if (Dir_sum < 1024) {
      Dir_sum += Om_Dir_spd;
      if (Dir_sum > 1024) {
        Om_Dir_spd -= Dir_sum - 1024;
      }
      Om_Add_dir.vx = Om_Dir_spd * -Om_fall_dir_z;
      Om_Add_dir.vz = Om_Dir_spd * Om_fall_dir_x;
    } else {
      Om_Add_dir.vx = Om_Add_dir.vz = 0;
    }
    Om_Dir_spd += Dir_spd_add;
    Pos_spd += Pos_spd_add;
    pOm->Routine_1++;
    if (pOm->Routine_1 > 12) {
      Pos_spd_add = 0;
      pOm->M.t[1] += Fall_spd;
      Fall_spd += 160;
      if (pOm->Routine_1 == 13) {
        Om_Ground = Sca_get_ground((VECTOR *)&pOm->Atd_x, 450, 0x4000, 0);
        pOm->Old_x = pOm->M.t[0];
        pOm->Old_z = pOm->M.t[2];
        pOm->nFloor = Om_Ground / -1800;
      }
      if (!In_water_flg && pOm->Water && pOm->M.t[1] > pOm->Water) {
        In_water_flg = 1;
        Water_pos.vy = pOm->M.t[1];
        Water_pos.vx = pOm->M.t[0] + 900;
        Water_pos.vz = pOm->M.t[2] + 900;
        Water_pos.vz = pOm->M.t[2] + 225;
        Water_pos.vz = pOm->M.t[2] - 225;
        Water_pos.vz = pOm->M.t[2] - 900;
        Water_pos.vx = pOm->M.t[0] + 225;
        Water_pos.vz = pOm->M.t[2] + 900;
        Water_pos.vz = pOm->M.t[2] - 900;
        Water_pos.vx = pOm->M.t[0] - 225;
        Water_pos.vz = pOm->M.t[2] + 900;
        Water_pos.vz = pOm->M.t[2] - 900;
        Water_pos.vx = pOm->M.t[0] - 900;
        Water_pos.vz = pOm->M.t[2] + 900;
        Water_pos.vz = pOm->M.t[2] + 225;
        Water_pos.vz = pOm->M.t[2] - 225;
        Water_pos.vz = pOm->M.t[2] - 900;
      }
      if (pOm->M.t[1] > Om_Ground) {
        pOm->M.t[1] = Om_Ground;
        pOm->Routine_0 = OM_BOX_BOUNCE;
      }
    } else {
      pOm->M.t[1] += Pos_spd / 3;
    }
    break;
  case OM_BOX_BOUNCE:
    DEBUG_PRINT("no water %d\n", !(short)pOm->Water);
    pOm->M.t[1] -= 30;
    pOm->M.t[0] += Om_fall_dir_x * 20;
    pOm->M.t[2] += Om_fall_dir_z * 20;
    Om_Add_dir.vx = Om_fall_dir_z * -30;
    Om_Add_dir.vz = Om_fall_dir_x * 30;
    pOm->Routine_0++;
    break;
  case OM_BOX_SETTLE:
    pOm->M.t[1] += 30;
    pOm->M.t[0] += Om_fall_dir_x * 20;
    pOm->M.t[2] += Om_fall_dir_z * 20;
    Om_Add_dir.vx = Om_fall_dir_z * 30;
    Om_Add_dir.vz = Om_fall_dir_x * -30;
    pOm->Routine_0 = OM_BOX_IDLE;
    break;
  }
  Rot_add_matrix(pOm->M.t, &pOm->Cdir_x, &pOm->M, &Om_Add_dir);
}

void Om_set_fall_dir(OBJ_MODEL_WORK *pOm) {
  short dx;
  short dz;

  dx = pOm->M.t[0] - PLAYER(&G)->Pos_x;
  dz = pOm->M.t[2] - PLAYER(&G)->Pos_z;
  if (__abs(dx) < 900) {
    Om_fall_dir_x = 0;
    Om_fall_dir_z = (dz >> 15) | 1;
  } else {
    Om_fall_dir_z = 0;
    Om_fall_dir_x = (dx >> 15) | 1;
  }
  Om_fall_old_dir_x = pOm->Cdir_x;
  Om_fall_old_dir_z = pOm->Cdir_z;
}

void Oma_set_ofs(OBJ_MODEL_WORK *pOm) {
  if (pOm->Cdir_y & 0x400) {
    pOm->Atd_atw_x = pOm->Atd_ofs_z;
    pOm->Atd_atw_z = pOm->Atd_ofs_x;
    pOm->Atd_W = pOm->Atd_d;
    pOm->Atd_D = pOm->Atd_w;
  } else {
    pOm->Atd_atw_x = pOm->Atd_ofs_x;
    pOm->Atd_atw_z = pOm->Atd_ofs_z;
    pOm->Atd_W = pOm->Atd_w;
    pOm->Atd_D = pOm->Atd_d;
  }
  pOm->Atd_x = pOm->M.t[0] + pOm->Atd_atw_x;
  pOm->Atd_y = pOm->M.t[1] + pOm->Atd_ofs_y;
  pOm->Atd_z = pOm->M.t[2] + pOm->Atd_atw_z;
}

void Om_explosion_set(OBJ_MODEL_WORK *pOm) {
  PARTS_W *pPw;

  pPw = &pOm->Parts;
  pPw->Be_flg |= PARTS_BURST;
  BOMB_V0_X(pPw) = pOm->Cdir_y + 0x800;
  BOMB_CNT0(pPw) = 0x8000;
  BOMB_V0_Z(pPw) = 0;
  BOMB_V0_Y(pPw) = -10;
  BOMB_G(pPw) = 0;
  BOMB_GXZ(pPw) = 0;
  pPw->Poly_rgb = 0x404040;
}
