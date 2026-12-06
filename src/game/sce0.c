#include "sce.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_sub.h"
#include "esp.h"
#include "gx_model.h"
#include "gxt.h"
#include "libgte.h"
#include "main.h"
#include "om.h"
#include "player.h"
#include "sound.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

#pragma cplusplus on
extern "C" {
SCENARIO Sce;
ulong Sce_level;     /* Sce_scheduler_main's task index, kept for resuming */
SCE_TASK *Sce_pTask; /* Sce_scheduler_main's current task */
}
#pragma cplusplus off

uchar em_se_tbl[] = {
  0x03, 0x00, 0x05, 0x00, 0x06, 0x00, 0x24, 0x00, 0x2e, 0x00, 0x2f, 0x00, 0x0c, 0x00, 0x0d, 0x00,
  0x0e, 0x00, 0x33, 0x00, 0x0f, 0x00, 0x10, 0x00, 0x12, 0x00, 0x13, 0x00, 0x30, 0x00, 0x32, 0x00,
  0x14, 0x00, 0x16, 0x00, 0x17, 0x00, 0x18, 0x00, 0x1c, 0x00, 0x21, 0x00, 0x23, 0x00, 0x22, 0x00,
  0x26, 0x00, 0x27, 0x00, 0x1a, 0x00, 0x28, 0x00, 0x00, 0x1d, 0x00, 0x1e, 0x00, 0x1f, 0x00, 0x20,
  0x01, 0x02, 0x03, 0x04, 0x03, 0x06, 0x03, 0x2a, 0x03, 0x0a, 0x03, 0x1f, 0x03, 0x20, 0x04, 0x06,
  0x05, 0x06, 0x05, 0x0a, 0x05, 0x11, 0x05, 0x1f, 0x05, 0x20, 0x06, 0x2b, 0x06, 0x1f, 0x06, 0x20,
  0x07, 0x08, 0x07, 0x29, 0x09, 0x29, 0x09, 0x0b, 0x09, 0x2d, 0x25, 0x1f, 0x25, 0x20, 0x2a, 0x2b,
  0x2a, 0x2c, 0x2e, 0x20, 0x2f, 0x20, 0x14, 0x15, 0x12, 0x20, 0x1c, 0x20, 0x23, 0x1f, 0x23, 0x20,
  0x31, 0x28, 0x10, 0x1f, 0x10, 0x20, 0x16, 0x1f, 0x16, 0x20, 0x17, 0x28, 0x13, 0x1f, 0x13, 0x20,
  0x34, 0x00, 0xff, 0x00,
};

/* Scenario script opcode handlers. */
ulong (*Sce_jmp_tbl[])(SCE_TASK *pSce) = {
  Nop, Evt_end, Evt_next, Evt_chain,
  Evt_exec, Evt_kill, Ifel_ck, Else_ck,
  Endif, Sleep, Sleeping, Wsleep,
  Wsleeping, For, Next, While,
  Ewhile, Do, Edwhile, Switch,
  Case, Default, Eswitch, Goto,
  Gosub, Return, Break, For2,
  Break_point, Work_copy, Nop, Nop,
  Nop, Ck, Set, Cmp,
  Save, Copy, Calc, Calc2,
  Sce_rnd, Cut_chg, Cut_old, Message_on,
  Aot_set, Obj_model_set, Work_set, Speed_set,
  Add_speed, Add_aspeed, Pos_set, Dir_set,
  Member_set, Member_set2, Se_on, Sca_id_set,
  Flr_set, Dir_ck, Sce_espr_on, Door_aot_set,
  Cut_auto, Member_copy, Member_cmp, Plc_motion,
  Plc_dest, Plc_neck, Plc_ret, Plc_flg,
  Sce_em_set, Col_chg_set, Aot_reset, Aot_on,
  Super_set, Super_reset, Plc_gun, Cut_replace,
  Sce_espr_kill, Door_model_set, Item_aot_set, Sce_key_ck,
  Sce_trg_ck, Sce_bgm_control, Sce_espr_control, Sce_fade_set,
  Sce_espr3d_on, Member_calc, Member_calc2, Sce_bgmtbl_set,
  Plc_rot, Xa_on, Weapon_chg, Plc_cnt,
  Sce_shake_on, Mizu_div_set, Keep_Item_ck, Xa_vol,
  Kage_set, Cut_be_set, Sce_Item_lost, Plc_gun_eff,
  Sce_espr_on2, Sce_espr_kill2, Plc_stop, Aot_set_4p,
  Door_aot_set_4p, Item_aot_set_4p, Light_pos_set, Light_kido_set,
  Rbj_reset, Sce_scr_move, Parts_set, Movie_on,
  Splc_ret, Splc_sce, Super_on, Mirror_set,
  Sce_fade_adjust, Sce_espr3d_on2, Sce_item_get, Sce_line_start,
  Sce_line_main, Sce_line_end, Sce_parts_bomb, Sce_parts_down,
  Light_color_set, Light_pos_set2, Light_kido_set2, Light_color_set2,
  Se_vol, Sce_item_num_ck, Sce_espr_kill_mat, Sce_pl_heal,
  Sce_status_set, Sce_em_line_ck, Sce_poison_ck, Sce_poison_cure,
  Sce_item_take, Sce_partner_life_set, Sce_rumble_pulse, Sce_rumble_set,
  Sce_rumble_ramp, Item_aot_rnd_set, Sce_em_rnd_set,
};

uchar Em_kind_tbl[] = {
  0x10, 0x10, 0x11, 0x10, 0x12, 0x10, 0x13, 0x10, 0x15, 0x10, 0x16, 0x10, 0x17, 0x10, 0x18, 0x10,
  0x1e, 0x10, 0x1f, 0x10, 0x20, 0x20, 0x21, 0x21, 0x22, 0x22, 0x23, 0x23, 0x25, 0x25, 0x26, 0x26,
  0x27, 0x27, 0x28, 0x28, 0x29, 0x29, 0x2a, 0x2a, 0x2b, 0x2b, 0x2c, 0x2c, 0x2d, 0x2d, 0x2e, 0x2e,
  0x2f, 0x2f, 0x30, 0x30, 0x31, 0x31, 0x33, 0x33, 0x34, 0x34, 0x36, 0x36, 0x37, 0x37, 0x39, 0x39,
  0x3a, 0x3a, 0x3b, 0x3b, 0x3e, 0x3e, 0x3f, 0x3f, 0x40, 0x40, 0x41, 0x51, 0x42, 0x50, 0x43, 0x51,
  0x44, 0x50, 0x45, 0x45, 0x46, 0x50, 0x47, 0x51, 0x48, 0x50, 0x49, 0x51, 0x4a, 0x10, 0x4b, 0x51,
  0x4f, 0x45, 0x50, 0x50, 0x51, 0x51, 0x54, 0x50, 0x55, 0x51, 0x58, 0x50, 0x59, 0x51, 0x5a, 0x50,
  0x5b, 0x51, 0xff, 0x00,
};

void Sce_aot_init(void);

void Sce_test_init(void) {
  SCE_TASK *pSce;
  ulong i;

  pSce = Sce.Sce_task;
  i = SCE_TASK_MAX;
  do {
    i--;
    pSce->Task_level = i;
    pSce->Status = 0;
    pSce->Sub_ctr = 0;
    pSce->Ifel_ctr[0] = -1;
    pSce->Loop_ctr[0] = -1;
    pSce++;
  } while (i != 0);
  Sce.Random_base = 0x138201c3;
}

/* Rolls the four-of-eight bit pattern stored (and inverted) in two flag bytes. */
void Sce_rnd_flg_set(void) {
  ulong i;
  uchar Bits;
  ulong Cnt;
  uchar *p1;
  uchar *p2;

  i = VSync(-1) % 512;
  while (i--) {
    Rnd();
  }
  Bits = 0;
  Cnt = 0;
  i = 0;
  do {
    if ((uchar)Rnd() % 2 != 0) {
      Bits |= 1 << i;
      Cnt++;
      if (Cnt == 4) {
        break;
      }
    }
    i++;
    if (i - Cnt >= 4) {
      Bits |= (uchar)(0xf0 << Cnt);
      break;
    }
  } while (i < 8);
  p1 = (uchar *)&G.Item_flg[7] + 3;
  p2 = (uchar *)&G.Item_rnd_flg[7] + 3;
  *p1 = Bits;
  *p2 = ~Bits;
}

ulong Em_kind_search(ulong Id) {
  uchar *p;

  p = Em_kind_tbl;
  do {
    if (*p == Id) {
      return p[1];
    }
    p += 2;
  } while (*p == 0xff);
  return 0x80;
}

void Sce_se_set(void) {
  uchar *A0;
  ENEMY_WORK *pEm;
  ENEMY_WORK **ppEm;
  ulong i;
  ulong Flg;
  ulong D0;

  if (!Sce.Se_tmp0 && !Sce.Se_tmp1) {
    G.Em_se_set_no = 0xff;
    return;
  }
  Flg = 0;
  i = 0;
  A0 = em_se_tbl;
  D0 = Sce.Se_tmp0;
  while (*A0 != 0xff) {
    if (*A0 == D0 && (Sce.Se_tmp1 == 0 || Sce.Se_tmp1 == A0[1])) {
      goto found;
    }
    if (A0[1] == D0 && (Sce.Se_tmp1 == 0 || Sce.Se_tmp1 == *A0)) {
      goto found2;
    }
    A0 += 2;
    i++;
  }
  G.Em_se_set_no = 0xff;
  return;
found2:
  Flg = 1;
found:
  G.Em_se_set_no = i;
  for (ppEm = &G.pEnemy[1]; ppEm != G.ppEnemy_end; ppEm++) {
    pEm = *ppEm;
    if (pEm->Be_flg & BE_ACTIVE) {
      if (pEm->Se_type == Sce.Se_tmp0) {
        if (Flg == 1) {
          pEm->Be_flg |= BE_SE_ALT;
        }
      } else if (pEm->Se_type == Sce.Se_tmp1) {
        if (!Flg) {
          pEm->Be_flg |= BE_SE_ALT;
        }
      }
    }
  }
}

void Sce_rnd_set(void) {
  ulong D1;
  ulong D0;

  if (G.System_flg & SYS_EX) {
    G.Sce_random = Rnd();
  } else {
    D1 = Sce.Random_base;
    D0 = D1 << 1;
    D1 += D0 >> 0x10;
    D1 &= 0xffff;
    D1 += D0 & 0xffff0000;
    Sce.Random_base = D1;
    G.Sce_random = D1;
  }
}

void Sce_model_init(void) {
  OBJ_MODEL_WORK *pOm;
  GLOBAL *pG;
  ushort *pS;
  uchar *pM;
  void *pModel;
  ulong i;
  ulong j;
  uchar *pB;
  OM_ENTRY *pList;
  long k;
  ulong A;
  ulong B;
  ulong Id;
  long H;
  long W;

  pG = &G;
  pG->pOld_tim = 0;
  pG->pOld_tmd = 0;
  pOm = pG->Ob_model;
  i = 32;
  do {
    pOm->Be_flg = 0;
    pOm->Kira_type = 0;
    pOm->Free0 = 0;
    pOm++;
  } while (--i != 0);
  pOm = pG->Ob_model;
  pList = pG->pRoom->pOmodel;
  i = pG->pRoom->nOmodel;
  for (j = 0; j < i; j++) {
    pOm[j].Work_no = pOm[j].Parts.Parts_no = j;
  }
  if (i) {
    do {
      pModel = pList->pModel;
      A = pG->Ctpage;
      B = pG->Cclut;
      pOm->Tpage = A;
      pOm->Clut = B;
      if (pG->pOld_tim != pModel) {
        pG->pOld_tim = pModel;
        if (pModel != pG->pRoom) {
          if (!(G.System_flg & SYS_EX) && !(G.System_flg & SYS_SURVIVOR)) {
            if (pG->Stage_no == 1 && pG->Room_no == 0 && pOm == pG->Ob_model) {
              pM = pModel;
              pM[0x34] = 0;
              pM[0x35] = 0;
              pM[0x54] = 0;
              pM[0x55] = 0;
              pM[0x74] = 0;
              pM[0x75] = 0;
              if (!Tera_tex_load(0x30, pModel, 1, 0x610)) {
                pM = pM; /* body unknown */
              }
            }
            if (pG->Stage_no == 5 && pG->Room_no == 0x13 && pOm == pG->Ob_model) {
              pS = pModel;
              pS += 0xA;
              pS += 0xC0;
              *pS = 0;
              pS += 0x10;
              *pS = 0;
              pS += 0x10;
              *pS = 0;
              pS += 0x10;
              *pS = 0;
              pS += 0x16;
              pB = (uchar *)pS;
              for (k = 0; k < 0x1e00; k++) {
                if (*pB == 0) {
                  *pB = 0xc0;
                }
                pB++;
              }
              if (!Tera_tex_load(0x30, pModel, 1, 0x610)) {
                pS = pS; /* body unknown */
              }
            }
          }
          Id = (uchar)G.Stage_no << 8 | (uchar)G.Room_no;
          Mapping_tim(pModel);
          Gxt_tpage_pos_get(pOm->Tpage, &H, &W);
          Gxt_vram_load_ofs((long)pModel, 0, 0, H, W, 1, 1, pOm->Clut << 6);
        } else {
          pOm->Be_flg = BE_OM_NO_SET;
        }
      } else {
        pOm->Tpage = pOm[-1].Tpage;
        pOm->Clut = pOm[-1].Clut;
      }
      pOm++;
      pList++;
    } while (--i != 0);
  }
}

void Sce_work_clr_set(void) {
  SCE_TASK *pSce;
  GLOBAL *pG;
  ulong i;
  ulong *A0;

  pG = &G;
  pSce = Sce.Sce_task;
  i = 0;
  do {
    pSce->Task_level = i;
    pSce->Status = 0;
    pSce->Sub_ctr = 0;
    pSce->Ifel_ctr[0] = -1;
    pSce->Loop_ctr[0] = -1;
    pSce++;
  } while (++i < SCE_TASK_NUM);
  Sce_aot_init();
  pG->Room_flg[0] = 0;
  Sce.Mizu_div_max = 0;
  Sce.Mizu_div_ctr = 0;
  Sce.Rbj_reset_flg = 0;
  G.Status_flg &= ~0x800;
  G.Status_flg &= ~0x400;
  pG->Room_enemy_flg = 0;
  pG->Room_player_flg = 0;
  pG->Def_em_set = -1;
  pG->Def_aot_set = -1;
  Cc_work.Ccol_no = 0;
  Cc_work.Tpage = 0xff;
  Sce.pC_em = G.pEnemy[2];
  Sce.C_id = 0xff;
  Sce.C_model_type = 0xff;
  Sce.C_kind = 0xff;
  Sce.Se_tmp0 = 0;
  Sce.Se_tmp1 = 0;
  Sce.Se_vol = 0xff;
  Cd_vol = 120;
  A0 = G.Pri_be_flg;
  i = 64;
  do {
    *A0++ = -1;
  } while (--i);
  if (G.Player_Be_flg & BE_NO_SHADOW) {
    G.Player_Be_flg &= ~BE_NO_SHADOW;
  }
  G.Player_Type &= 0xfff;
}

void Sce_aot_init(void) {
  ulong *pAot;
  ulong i;

  pAot = (ulong *)G.Sce_aot;
  i = 0x20;
  do {
    *pAot++ = 0;
  } while (--i != 0);
  G.nSce_aot = 0;
}

void Event_init(SCE_TASK *pSce, ulong Evt_no) {
  uchar *pScd;
  ulong D0;

  pScd = Sce.pCScd;
  D0 = Get_le16(&((ushort *)pScd)[Evt_no]);
  pSce->Status = 1;
  pSce->Routine0 = 0;
  pSce->pS_SP = pSce->Stack[pSce->Sub_ctr];
  pSce->Ifel_ctr[0] = -1;
  pSce->Loop_ctr[0] = -1;
  pSce->Data = pScd + D0;
}

void Event_exec(ulong Task_level, ulong Evt_no) {
  SCE_TASK *pTask;
  SCENARIO *pSce;
  ulong *pSpd;
  ulong i;

  pSce = &Sce;
  if (pSce->Type == SCE_TYPE_ROOM) {
    if (Task_level >= SCE_TASK_NUM) {
      Task_level = SCE_TASK_FREE;
      pTask = &pSce->Sce_task[SCE_TASK_FREE];
      while (pTask->Status && Task_level != SCE_TASK_NUM - 1) {
        Task_level++;
        pTask++;
        if (Task_level >= SCE_TASK_NUM) {
          return;
        }
      }
    }
  } else if (Task_level >= SCE_TASK_MAX) {
    Task_level = SCE_TASK_DOOR;
    pTask = &pSce->Sce_task[SCE_TASK_DOOR];
    while (pTask->Status && Task_level != SCE_TASK_MAX - 1) {
      Task_level++;
      pTask++;
      if (Task_level >= SCE_TASK_MAX) {
        return;
      }
    }
  }
  pTask = &pSce->Sce_task[Task_level];
  pTask->Sub_ctr = 0;
  pSpd = pTask->Spd_x;
  i = 6;
  do {
    *pSpd++ = 0;
  } while (--i != 0);
  Event_init(pTask, Evt_no);
}

/* Index of the stage's first room in the per-room flag arrays. */
ulong Sce_room_flg_no(ulong Stage_no, ulong Room_no) {
  ulong Ofs;

  switch (Stage_no) {
  case 0:
    Ofs = 0;
    break;
  case 1:
    Ofs = 30;
    break;
  case 2:
    Ofs = 58;
    break;
  case 3:
    Ofs = 72;
    break;
  case 4:
    Ofs = 89;
    break;
  case 5:
    Ofs = 99;
    break;
  case 6:
    Ofs = 123;
    break;
  }
  Ofs += Room_no;
  return Ofs;
}

void Sce_scheduler_main(void);

static inline void Sce_work_clr(void) {
  G.F_atari = -1;
  G.U_atari = -1;
  G.Use_id = -1;
  G.Get_id = -1;
  G.Room_flg[1] = 0;
  G.Use_flg[0] = 0;
  G.Use_flg[1] = 0;
  G.Use_flg[2] = 0;
  G.Use_flg[3] = 0;
  Sce.Mizu_div_ctr = 0;
}

static inline void Sce_work_clr_at(void) {
  ENEMY_WORK **ppEw;
  ENEMY_WORK *pEw;
  OBJ_MODEL_WORK *pOm;
  OBJ_MODEL_WORK *pOm2;

  *(ushort *)&PL->At_obj_no = 0xffff;
  for (ppEw = &G.pEnemy[2]; ppEw != G.ppEnemy_end; ppEw++) {
    pEw = *ppEw;
    if (pEw->Be_flg & BE_ACTIVE) {
      *(ushort *)&pEw->At_obj_no = 0xffff;
    }
  }
  pOm = G.Ob_model;
  pOm2 = &G.Ob_model[G.pRoom->nOmodel];
  while (pOm < pOm2) {
    if (pOm->Be_flg & BE_ACTIVE) {
      *(ushort *)&((ENEMY_WORK *)pOm)->At_obj_no = 0xffff;
    }
    pOm++;
  }
}

static inline void Sce_col_chg_init(void) {
  CC_PARTS_WORK *pCc;
  ulong D0;
  ulong i;

  D0 = Cc_work.Ccol_no;
  for (i = 0; i < D0; i++) {
    pCc = &Cc_work.Cc_parts[i];
    if (pCc->Cc_ctr & 0x80) {
      Col_chg_init(i, pCc);
    } else if (pCc->Cc_ctr & 0x40) {
      Tex_chg_init(i, pCc);
    }
  }
}

static inline void Sce_mirror_init(void) {
  ENEMY_WORK *pPl;
  PARTS_W *pP;

  pPl = PL;
  if (G.Status_flg & STAT_MIRROR) {
    Weapon_cls(pPl);
    pP = &pPl->pSin_parts_ptr[11];
    pP->pTmd = gpPl_tmd_ptr;
    pP->pTmd2 = gpPl_tmd2_ptr;
    pP->pPacket = gpPl_pac_ptr;
    pP->pPacket2 = gpPl_pac2_ptr;
    G.pFree_work = (uchar *)Mirror_parts_set(PL, (PARTS_W *)G.pFree_work);
    Pl_weapon_ch(pPl);
    G.pFree_work = (uchar *)Mirror_weapon_set(pPl, (ulong)G.pFree_work);
    Mirror_weapon_cp(pPl);
  }
}

static inline void Sce_kirakira_set(void) {
  ulong Cnt;
  ulong i;
  ulong D1;
  ulong Tp;
  SVECTOR Svec;
  OBJ_MODEL_WORK *pOm;

  Cnt = G.pRoom->nOmodel;
  DEBUG_PRINT("object num %d", Cnt);
  for (i = 0; i < Cnt; ) {
    pOm = &G.Ob_model[i];
    i++;
    if (!(pOm->Be_flg & BE_ACTIVE)) {
      continue;
    }
    D1 = pOm->Kira_type;
    if (!(pOm->Kira_type & 0x80)) {
      continue;
    }
    Svec.vx = 0;
    Svec.vy = -90;
    Svec.vz = 0;
    D1 = (D1 & 0x60) >> 5;
    if (!D1) {
      D1 = 1;
    }
    Tp = D1 * 8 + 7;
    Esp_call(ESP_BIT(ESP_FIRE, Tp, 0x2800), 0, &pOm->M, &Svec);
  }
}

void Sce_scheduler_set(void) {
  if (Sce_load_st <= 1) {
    if (G.System_flg & SYS_EX) {
      if (!Flg_ck(G.Map_flg, Sce_room_flg_no(G.Stage_no, G.Room_no))) {
        Flg_on(G.Common_flg, 0xff);
      } else {
        Flg_off(G.Common_flg, 0xff);
      }
    }
    Sce_rnd_set();
    Sce_work_clr();
    Sce_work_clr_set();
    Sce.Type = SCE_TYPE_ROOM;
    Sce.pCScd = (uchar *)G.pRoom->pScdx;
    Event_exec(0, 0);
    Sce.pCScd = G.pRoom->pScd;
    Event_exec(1, 0);
    if (Sce_load_st != 0) {
      Sce_load_st = 2;
    }
  }
  Sce_scheduler_main();
  if (pCtcb->Stop) {
    return;
  }
  Sce_se_set();
  Sce_col_chg_init();
  Sce_mirror_init();
  Sce_kirakira_set();
}

static inline void Sce_bow_gas_fade(void) {
  if ((G.Status_flg & STAT_BOW_GAS) && G.Stage_no == 5) {
    Bow_gas_flg = 0;
    switch (G.Room_no) {
    case 9:
    case 10:
    case 11:
    case 12:
    case 14:
    case 15:
    case 16:
    case 22:
      Bow_gas_flg = 1;
      break;
    }
  }
}

void Sce_scheduler(void) {
  Sce_bow_gas_fade();
  if ((G.Stop_flg & STOP_SCE) == 0) {
    Sce_rnd_set();
    Sce.Type = SCE_TYPE_ROOM;
    Sce.pCScd = G.pRoom->pScd;
    Event_exec(0, 1);
    Sce_scheduler_main();
  }
}

void Sce_scheduler_main(void) {
  ulong D0;

  if (Sce_load_st > 2) {
    goto resume;
  }
  for (Sce_level = 0; Sce_level < SCE_TASK_NUM; Sce_level++) {
    Sce_pTask = &Sce.Sce_task[Sce_level];
    if (!Sce_pTask->Status) {
      continue;
    }
  resume:
    if (Sce_level != 0) {
    }
    D0 = Sce_jmp_tbl[*Sce_pTask->Data](Sce_pTask);
    if (Sce_level != 0) {
    }
    if (pCtcb->Stop) {
      return;
    }
    if (D0 == 1) {
      goto resume;
    }
    if (D0 == 2) {
      continue;
    }
    if (Sce_pTask->Ifel_ctr[Sce_pTask->Sub_ctr] < 0) {
      continue;
    }
    Sce_pTask->Data = (uchar *)*--Sce_pTask->pS_SP;
    Sce_pTask->Ifel_ctr[Sce_pTask->Sub_ctr]--;
    goto resume;
  }
  Sce_work_clr();
  Sce_work_clr_at();
}
