#include "enemy.h"
#include "byteorder.h"
#include "em_sub.h"
#include "esp.h"
#include "gxt.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "mem_card.h"
#include "om.h"
#include "pad.h"
#include "sca.h"
#include "sce.h"
#include "sound.h"
#include "spl.h"
#include "status.h"
#include "sub.h"

/* Status screen work (St). */
/* Game work (Game). */

void Pl_before(ENEMY_WORK *pEm);
void Pl_after(ENEMY_WORK *pEm);

void Pl_neck(ENEMY_WORK *pEm, ulong Lim, short Dir);

ulong Lim_dir_ck(ENEMY_WORK *pEm, ulong Lim, short Dir);

extern void (*Pl_dm[])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

extern void (*Pl_die_t[])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern uchar Pl_flare_type[];
extern short Pl_flare_tbl[][4];
void Pl_init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pl_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pl_damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pl_die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pl_Em_damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pl_Em_die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void Pl_dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv00_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv01_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv02_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv03_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv04_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv06_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv07_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv08_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv09_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv0a_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv0b_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
void pl_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_dm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_dm03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
void pl_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

extern VECTOR Pl_kage_pos;
extern void (*Pl_mv_pad[])(ENEMY_WORK *pEm, ulong Key, ulong Key_trg);
extern void (*Pl_mv[])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
extern void (*Pl_routine_0[])(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

uchar Poison_glow = 0;
ulong gpPl_tmd_ptr = 0;
ulong gpPl_tmd2_ptr = 0;
ulong gpPl_pac_ptr = 0;
ulong gpPl_pac2_ptr = 0;
char Pl_file_name[0x28] = "pl0/pld/pl00.pld";
uchar Pl_neck_timer = 45;

void Pl_model_load(ENEMY_WORK *pEm) {
  ulong Mem;
  ulong *pHed;
  PARTS_W *pP;
  ulong Aida;
  uchar Old_clut;
  uchar Old_tpage;
  ulong W;
  ulong H;

  Mem = (ulong)Pl_data_buf;
  pHed = (ulong *)(Mem + Get_le32((ulong *)Mem));
  pEm->pSeq_t_ptr = (ulong *)(Pl_data_buf + Get_le32(pHed) + 0x18000);
  pEm->pKan_t_ptr = (ulong *)(Pl_data_buf + Get_le32(pHed + 1) + 0x18000);
  pEm->Clut = 1;
  pEm->Tpage = 0x17;
  pEm->pTmd = (ulong)(Pl_data_buf + Get_le32(pHed + 2) + 0x18000);
  Old_clut = G.Cclut;
  Old_tpage = G.Ctpage;
  G.Cclut = 1;
  G.Ctpage = 0x17;
  Mapping_tim(Pl_data_buf + Get_le32(pHed + 3));
  switch (pEm->Id) {
  case 14:
  case 15:
    break;
  }
  if (G.Status_flg) {
  }
  Gxt_tpage_pos_get(pEm->Tpage, (long *)&W, (long *)&H);
  Gxt_vram_load_ofs((long)(Pl_data_buf + Get_le32(pHed + 3)), 0, 0, (ushort)W, (ushort)H, 1, 1,
                    (short)(pEm->Clut << 6));
  Memcpy(Pl_data_buf + 0x18000, Pl_data_buf, Get_le32(pHed + 3));
  Mapping_tmd(0x10, pEm->pTmd, pEm->Tpage, pEm->Clut);
  pEm->pTmd += 0xc;
  pEm->pTmd2 = pEm->pTmd + 0x1c;
  Mem = (ulong)(Pl_data_buf + Get_le32(pHed + 3) + 0x18000);
  if (pEm->Id == 14 || pEm->Id == 10) {
    Aida = Mem;
    Mem += 0x2800;
  }
  Mem = PartsWork_set(pEm, Mem);
  G.pPl_emd_top = (PARTS_W *)Mem;
  Mem = PartsWork_link(pEm, (ulong)Pl_data_buf, pEm->pKan_t_ptr, 1);
  if (pEm->Id == 14) {
    Aida_Jh_init(pEm, Aida);
  }
  if (pEm->Id == 10) {
    Mirror_Jh_init(pEm, Aida);
  }
  G.pPl_pac_top = Mem;
  G.Random = 0xd2706ca4;
  pP = &pEm->pSin_parts_ptr[11];
  gpPl_tmd_ptr = pP->pTmd;
  gpPl_tmd2_ptr = pP->pTmd2;
  gpPl_pac_ptr = pP->pPacket;
  gpPl_pac2_ptr = pP->pPacket2;
  pEm->Max_life = 200;
  if (pEm->Id == 13) {
    pEm->Max_life = 400;
  }
  pEm->Status_flg = 0;
  pEm->Parts0_pos_y = 0x1000;
  if (St.Equip_item_no != 0x80) {
    pEm->Type = St.Equip_item_id;
  } else {
    pEm->Type = 0;
  }
}

void Player_set(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  uchar *pBuf;

  pBuf = Pl_data_buf;
  Pl_file_name[11] = '0';
  Pl_file_name[11] += pEm->Id;
  if (pEm->Id > 9) {
    Pl_file_name[11] = pEm->Id + ('a' - 10);
  }
  Pl_file_name[2] = PL_SCENARIO_CHAR;
  if (Snd_file_load(Pl_file_name, pBuf, LOAD_MODE) == 0) {
    Load_error("player.c", 139);
  }
  Pl_model_load(pEm);
  Pl_weapon_ch(pEm);
  Snd_sys_arms_set(pEm->Type & PL_TYPE_WEAPON_MASK);
  pP = &pEm->pSin_parts_ptr[11];
  pEm->Sc_id = 0x80;
  G.Change_player = pEm->Id;
  G.Player_Water = 0;
  pEm->nOba = 1;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -1530;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 450;
  pEm->Atd[0].At_h = 1530;
  pEm->Atd[0].At_d = 450;
  pEm->Atd[0].W = 450;
  pEm->Atd[0].D = 450;
  pEm->pTbefore_func = Pl_before;
  pEm->pTafter_func = Pl_after;
  if (pEm->Id == 14 || pEm->Id == 10) {
    pEm->pSin_parts_ptr->Be_flg |= PARTS_HIDE;
  }
  Poison_glow = 0;
  if ((pEm->Id == 0 || pEm->Id == 2) && Flg_ck(G.Common_flg, 0x3e)) {
    pP = pEm->pSin_parts_ptr;
    Texture_Move(&pP->Attribute, pEm->Tpage + 2, 0, pEm->Clut + 0x1e2);
  }
  if (Tama_ck_i(pEm->Type & PL_TYPE_WEAPON_MASK)) {
    pEm->Status_flg |= ACT_MAG_LOADED;
  }
}

void Pl_before(ENEMY_WORK *pEm) {
  if (!(G.Stop_flg & STOP_PLAYER) && pEm->Id < 10 && (pEm->Id & 1)) {
    Op_PartsSort05(pEm);
    return;
  }
  if (pEm->Id == 14) {
    Aida_Jh_move(pEm);
  }
  if (pEm->Id == 15 && Flg_ck(G.Common_flg, 0xff)) {
    Op_PartsSort06(pEm);
  }
}

void Pl_after(ENEMY_WORK *pEm) {
  if (pEm->Id == 10) {
    Mirror_draw(pEm);
  }
}

void (*Pl_routine_0[8])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  Pl_init, Pl_move, Pl_damage, Pl_die, Spl_Scenario, Pl_Em_damage, Pl_Em_die, Pl_dead
};
void (*Pl_mv_pad[12])(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) = {
  pl_mv00_pad, pl_mv01_pad, pl_mv02_pad, pl_mv03_pad, pl_mv04_pad, pl_mv05_pad,
  pl_mv06_pad, pl_mv07_pad, pl_mv08_pad, pl_mv09_pad, pl_mv0a_pad, pl_mv0b_pad
};
void (*Pl_mv[12])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {
  pl_mv00, pl_mv01, pl_mv02, pl_mv03, pl_mv04, pl_mv05, pl_mv06, pl_mv07, pl_mv08, pl_mv09, pl_mv0a, pl_mv0b
};

void Player_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  ulong v;

  if (!(G.Stop_flg & STOP_PLAYER)) {
    G.Status_flg &= ~STAT_PL_BUSY;
    G.Room_player_flg &= ~(ROOM_PL_AIM_GUN | ROOM_PL_AIM | ROOM_PL_RUN | ROOM_PL_WALK | ROOM_PL_SHOT);
    if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
      pEm->Damage_cnt--;
    }
    if (pEm->Id == 13) {
      pP = pEm->pSin_parts_ptr;
      v = (pEm->Life << 15) / pEm->Max_life;
      v >>= 8;
      pP->Poly_rgb = (v << 16 | v << 8) + 0x80;
      if (pEm->Life < 0) {
        pP->Poly_rgb = 0x80;
      }
      if (G.Player_Poison_timer) {
        if (!(pEm->Move_cnt & 1)) {
          Poison_glow++;
        }
        if (Poison_glow > 0x40) {
          Poison_glow = 0x40;
        }
      } else if (Poison_glow && !(pEm->Move_cnt & 1)) {
        Poison_glow--;
      }
      pP->Poly_rgb += Poison_glow << 16;
    }
    if (G.Player_Poison_timer) {
      if (G.Player_Poison_down-- == 0) {
        G.Player_Poison_down = 30;
        if (pEm->Life > 1) {
          pEm->Life--;
        }
      }
    }
    Pl_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
    Pl_neck(pEm, 7000, 1500);
    Rot_neck(pEm, pEm->Cdir_y);
    if ((pEm->Type & PL_TYPE_WEAPON_MASK) == 12) {
      pl_bow(pEm);
    }
    G_rot(pEm);
    Gat_rot(pEm);
    Mag_down(pEm);
  }
}

void Pl_init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP2;
  PARTS_W *pP;
  short w;
  short d;

  SET_ROUTINE_W(pEm, 1);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  pEm->pEnemy_ptr = pEm;
  pEm->pEnemy_neck = &pEm->Be_flg;
  SET_MOTION_W(pEm, 2);
  (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x100);
  pP = &pEm->pSin_parts_ptr[8];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 8;
  pP->Free[0] = 0;
  pP->Free[1] = 0;
  pP->Free[2] = 96;
  pP->Free[3] = 96;
  pP->Free[4] = 512;
  pP->Free[5] = 312;
  w = 500;
  d = 600;
  if (pEm->Id == 1 || pEm->Id == 3 || pEm->Id == 5 || pEm->Id == 7 || pEm->Id == 9) {
    pEm->Atd[0].Ofs_y = -1350;
    pEm->Atd[0].At_w = 350;
    pEm->Atd[0].At_h = 1350;
    pEm->Atd[0].At_d = 350;
    pEm->Atd[0].W = 350;
    pEm->Atd[0].D = 350;
    w = 420;
    d = 520;
  }
  if (pEm->Id == 14) {
    pEm->Atd[0].Ofs_y = -1350;
    pEm->Atd[0].At_w = 350;
    pEm->Atd[0].At_h = 1350;
    pEm->Atd[0].At_d = 350;
    pEm->Atd[0].W = 350;
    pEm->Atd[0].D = 350;
    pP = &pEm->pSin_parts_ptr[15];
    pP2 = pEm->pSin_parts_ptr;
    pP->Be_flg = 0;
    if (Flg_ck(G.Scenario_flg, 0x50)) {
      pP->Be_flg = PARTS_ON;
    }
    pP->pSuper = &pP2->Workm;
    pP->pOya_parts = &pP2->Be_flg;
    pP->Pos_x = 66;
    pP->Pos_y = -654;
    pP->Pos_z = 0;
    pP->Cdir_x = 0;
    pP->Cdir_y = 0;
    pP->Cdir_z = 0;
    pP->Free[0] = 0;
    pP->Free[1] = 0;
    w = 420;
    d = 520;
  }
  if (pEm->Id == 15) {
    pEm->Atd[0].Ofs_y = -810;
    pEm->Atd[0].At_w = 250;
    pEm->Atd[0].At_h = 810;
    pEm->Atd[0].At_d = 250;
    pEm->Atd[0].W = 250;
    pEm->Atd[0].D = 250;
    pP = &pEm->pSin_parts_ptr[15];
    pP2 = pEm->pSin_parts_ptr;
    pP->Be_flg = 0;
    pP->pSuper = &pP2->Workm;
    pP->pOya_parts = &pP2->Be_flg;
    pP->Pos_x = 8;
    pP->Pos_y = -429;
    pP->Pos_z = 0;
    pP->Cdir_x = 0;
    pP->Cdir_y = 0;
    pP->Cdir_z = 0;
    pP->Free[0] = 0;
    pP->Free[1] = 0;
    pP->Be_flg |= PARTS_DETACH;
    if (Flg_ck(G.Common_flg, 0xff)) {
      pP->Be_flg |= PARTS_ON;
    }
    w = 370;
    d = 460;
  }
  if (pEm->Id == 1 || pEm->Id == 3 || pEm->Id == 5 || pEm->Id == 7 || pEm->Id == 9) {
    pP = &pEm->pSin_parts_ptr[15];
    pP->Pos_x = -40;
    pP->Pos_y = -368;
    pP->Pos_z = 0;
    pP->Free[0] = 0;
    pP->Free[1] = 0;
    pP->Cdir_y = 0;
    pP->Be_flg |= PARTS_DETACH | PARTS_ON;
    pP[1].Pos_x = -48;
    pP[1].Pos_y = -32;
    pP[1].Pos_z = 0;
    pP[1].Free[0] = 0;
    pP[1].Free[1] = 0;
    pP[1].Cdir_y = 0;
    pP[1].Be_flg |= PARTS_DETACH | PARTS_ON;
    pP[2].Pos_x = -91;
    pP[2].Pos_y = 97;
    pP[2].Pos_z = 0;
    pP[2].Free[0] = 0;
    pP[2].Free[1] = 0;
    pP[2].Cdir_y = 0;
    pP[2].Be_flg |= PARTS_DETACH | PARTS_ON;
    pP[3].Pos_x = -1;
    pP[3].Pos_y = 127;
    pP[3].Pos_z = 0;
    pP[3].Free[0] = 0;
    pP[3].Free[1] = 0;
    pP[3].Cdir_y = 0;
    pP[3].Be_flg |= PARTS_DETACH | PARTS_ON;
  }
  if (!(G.Kage_sub[0].Use & 1)) {
    Kage_work_set9((ulong *)&pEm->pKage_work, 0, w | d << 16, 0, (VECTOR *)pEm->pSin_parts_ptr->Workm.t);
  }
  if ((pEm->Type & PL_TYPE_WEAPON_MASK) == 12) {
    pl_bow_clr(pEm);
  }
}

void Pl_move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  (*Pl_mv_pad[pEm->Routine_1])(pEm, G.Key, G.Key_trg);
  (*Pl_mv[pEm->Routine_1])(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
}

void pl_mv00_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = pEm->D_life_u;
    pEm->D_life_u = 0;
    if (Ck <= 100) {
      pEm->D_life_u = 1;
    }
    if (G.Player_Poison_timer) {
      pEm->D_life_u = 1;
    }
    if (Ck <= 20) {
      pEm->D_life_u = 2;
    }
    if (Tmp != pEm->D_life_u) {
      pEm->Routine_2 = 0;
    }
  }
  if (Key & (KEY_TURN_LEFT | KEY_TURN_RIGHT)) {
    SET_ROUTINE_W(pEm, 0x401);
  }
  if (Key & KEY_BACK) {
    SET_ROUTINE_W(pEm, 0x301);
  }
  if (Key & KEY_FORWARD) {
    SET_ROUTINE_W(pEm, 0x101);
    if (Key & KEY_RUN) {
      SET_ROUTINE_W(pEm, 0x201);
    }
  }
  if ((Key & KEY_ACTION) || (Key_trg & KEY_ACTION)) {
    if ((pEm->Sca_info >> 16) & 0x10) {
      Sca_hit_stairs(pEm, 450, pStairs);
      return;
    }
    if (Oma_pl_updown_ck(pEm->Id + 4)) {
      return;
    }
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE_W(pEm, 0x501);
  }
}

void pl_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ushort Taiki_mot[3] = {2, 5, 8};

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Taiki_mot[pEm->D_life_u] + 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg &= ~STAT_PL_BUSY;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    pEm->Timer0 = 0;
  case 1:
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    pEm->Timer0++;
    if (pEm->Timer0 > 300 && pEm->Id == 11) {
      if ((pEm->Type & PL_TYPE_WEAPON_MASK) == 0x13 || (pEm->Type & PL_TYPE_WEAPON_MASK) == 1 ||
          (pEm->Type & PL_TYPE_WEAPON_MASK) == 0 ||
          (pEm->Type & PL_TYPE_WEAPON_MASK) == 8) {
        SET_MOTION_W(pEm, 0x70011);
        pEm->Routine_2 = 2;
      }
    }
    break;
  case 2:
    if ((uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200)) {
      SET_MOTION_W(pEm, 0x70012);
      pEm->Routine_2 = 3;
    }
    break;
  case 3:
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    break;
  }
}

void pl_mv01_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  uchar Rot[3] = {40, 32, 16};
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = pEm->D_life_u;
    pEm->D_life_u = 0;
    if (Ck <= 100) {
      pEm->D_life_u = 1;
    }
    if (G.Player_Poison_timer) {
      pEm->D_life_u = 1;
    }
    if (Ck <= 20) {
      pEm->D_life_u = 2;
    }
    if (Tmp != pEm->D_life_u) {
      pEm->Routine_2 = 0;
    }
  }
  if (!(Key & KEY_FORWARD)) {
    SET_ROUTINE_W(pEm, 1);
    if (Key & (KEY_TURN_LEFT | KEY_TURN_RIGHT)) {
      SET_ROUTINE_W(pEm, 0x401);
    }
    if (Key & KEY_BACK) {
      SET_ROUTINE_W(pEm, 0x301);
    }
    return;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += Rot[pEm->D_life_u];
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= Rot[pEm->D_life_u];
  }
  if (Key & KEY_RUN) {
    SET_ROUTINE_W(pEm, 0x201);
  }
  if (G.Status_flg & STAT_PUSHING) {
    SET_ROUTINE_W(pEm, 0xa01);
  }
  if ((Key & KEY_ACTION) || (Key_trg & KEY_ACTION)) {
    if ((pEm->Sca_info >> 16) & 0x10) {
      Sca_hit_stairs(pEm, 450, pStairs);
      return;
    }
    if (Oma_pl_updown_ck(pEm->Id + 4)) {
      return;
    }
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE_W(pEm, 0x501);
  }
}

void pl_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Walk_mot[3] = {0, 3, 6};
  SVECTOR Sv;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Walk_mot[pEm->D_life_u] + 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg &= ~STAT_PL_BUSY;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    G.Room_player_flg |= ROOM_PL_WALK;
  case 1:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    if (Get_le32(pEm->pNow_seq) & 0x4000) {
      Snd_se_walk(0, ((Get_le32(pEm->pNow_seq) & 0x2000) >> 13) * 3 + 4, pEm);
      G.Room_player_flg |= ROOM_PL_WALK;
    }
    if (pEm->Water && (pEm->Move_cnt & 1)) {
      pP = &pEm->pSin_parts_ptr[11];
      Sv.vx = 0;
      Sv.vy = 300;
      Sv.vz = 0;
      if (pEm->Water < pP->Workm.t[1] + 300) {
        Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
      }
      pP = &pEm->pSin_parts_ptr[14];
      if (pEm->Water < pP->Workm.t[1] + 300) {
        Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
      }
    }
    break;
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

void pl_mv02_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  uchar Rot[3] = {56, 48, 24};
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = pEm->D_life_u;
    pEm->D_life_u = 0;
    if (Ck <= 100) {
      pEm->D_life_u = 1;
    }
    if (G.Player_Poison_timer) {
      pEm->D_life_u = 1;
    }
    if (Ck <= 20) {
      pEm->D_life_u = 2;
    }
    if (Tmp != pEm->D_life_u) {
      pEm->Routine_2 = 0;
    }
  }
  if (!(Key & KEY_RUN) || !(Key & KEY_FORWARD)) {
    SET_ROUTINE_W(pEm, 1);
    if (Key & (KEY_TURN_LEFT | KEY_TURN_RIGHT)) {
      SET_ROUTINE_W(pEm, 0x401);
    }
    if (Key & KEY_BACK) {
      SET_ROUTINE_W(pEm, 0x301);
    }
    if (Key & KEY_FORWARD) {
      SET_ROUTINE_W(pEm, 0x101);
    }
    return;
  }
  if (pEm->Spd_x > 50) {
    if (Key & KEY_TURN_RIGHT) {
      pEm->Cdir_y += Rot[pEm->D_life_u];
    }
    if (Key & KEY_TURN_LEFT) {
      pEm->Cdir_y -= Rot[pEm->D_life_u];
    }
  }
  if ((Key & KEY_ACTION) || (Key_trg & KEY_ACTION)) {
    if ((pEm->Sca_info >> 16) & 0x10) {
      Sca_hit_stairs(pEm, 450, pStairs);
      return;
    }
    if (Oma_pl_updown_ck(pEm->Id + 4)) {
      return;
    }
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE_W(pEm, 0x501);
  }
}

void pl_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  uchar Run_mot[3] = {1, 4, 7};
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Run_mot[pEm->D_life_u] + 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg &= ~STAT_PL_BUSY;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    G.Room_player_flg |= ROOM_PL_RUN;
  case 1:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    if (Get_le32(pEm->pNow_seq) & 0x4000) {
      Snd_se_walk(1, ((Get_le32(pEm->pNow_seq) & 0x2000) >> 13) * 3 + 4, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    if (pEm->Water && (pEm->Move_cnt & 1)) {
      pP = &pEm->pSin_parts_ptr[11];
      Sv.vx = 0;
      Sv.vy = 300;
      Sv.vz = 0;
      if (pEm->Water < pP->Workm.t[1] + 300) {
        Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
      }
      pP = &pEm->pSin_parts_ptr[14];
      if (pEm->Water < pP->Workm.t[1] + 300) {
        Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
      }
    }
    if (pEm->Id == 13 && (pEm->Move_cnt & 7) == 7) {
      pP = pEm->pSin_parts_ptr;
      Sv.vx = 256 - Rnd() * 2;
      Sv.vy = -744 - Rnd() * 2;
      Sv.vz = 256 - Rnd() * 2;
      Esp_call(ESP_BIT(ESP_MUZZLE, 0x26, 0x2000), (short)(pEm->Cdir_y + 0x900 - Rnd() * 2), &pP->Workm, &Sv);
    }
    break;
  }
  if (pEm->D_life_u < 2) {
    pEm->Spd_x -= 17;
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

void pl_mv03_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  uchar Rot[3] = {40, 16, 16};
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = pEm->D_life_u;
    pEm->D_life_u = 0;
    if (Ck <= 100) {
      pEm->D_life_u = 1;
    }
    if (G.Player_Poison_timer) {
      pEm->D_life_u = 1;
    }
    if (Ck <= 20) {
      pEm->D_life_u = 2;
    }
    if (Tmp != pEm->D_life_u) {
      pEm->Routine_2 = 0;
    }
  }
  if (!(Key & KEY_BACK)) {
    SET_ROUTINE_W(pEm, 1);
    if (Key & (KEY_TURN_LEFT | KEY_TURN_RIGHT)) {
      SET_ROUTINE_W(pEm, 0x401);
    }
    if (Key & KEY_FORWARD) {
      SET_ROUTINE_W(pEm, 0x101);
    }
    return;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += Rot[pEm->D_life_u];
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= Rot[pEm->D_life_u];
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE_W(pEm, 0x501);
  }
}

void pl_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  uchar Back_mot[3] = {0, 9, 9};
  uchar Tmp;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Back_mot[pEm->D_life_u] + 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg &= ~STAT_PL_BUSY;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    pEm->Timer2 = 0;
    pEm->Timer3 = 0;
    G.Room_player_flg |= ROOM_PL_WALK;
  case 1:
    if (!pEm->Timer3 && !pEm->D_life_u) {
      if (Lim_dir_ck(pEm, 5000, 800)) {
        if (!pEm->Timer2) {
          pEm->Timer2 = pEm->Move_no = 1;
          pEm->Hokan_flg = 7;
          Tmp = pEm->Move_cnt;
          pEm->Move_cnt = 0;
          Spd_get(pEm, Kan, Seq, 0);
          pEm->Move_cnt = Tmp;
          Spd_get(pEm, Kan, Seq, 0);
        }
      } else if (pEm->Timer2) {
        pEm->Timer2 = pEm->Move_no = 0;
        pEm->Hokan_flg = 7;
        pEm->Move_cnt /= 7;
        pEm->Move_cnt *= 7;
        Tmp = pEm->Move_cnt;
        pEm->Move_cnt = 0;
        Spd_get(pEm, Kan, Seq, 0);
        pEm->Move_cnt = Tmp;
        Spd_get(pEm, Kan, Seq, 0);
      }
      pEm->Timer3 = 15;
    }
    pEm->Timer3--;
    Spd_get(pEm, Kan, Seq, 0);
    (uchar)Joint_move(pEm, Kan, Seq, 0x200);
    if (Get_le32(pEm->pNow_seq) & 0x4000) {
      Snd_se_walk(0, ((Get_le32(pEm->pNow_seq) & 0x2000) >> 13) * 3 + 4, pEm);
      G.Room_player_flg |= ROOM_PL_WALK;
    }
    if (pEm->Water && (pEm->Move_cnt & 1)) {
      pP = &pEm->pSin_parts_ptr[11];
      Sv.vx = 0;
      Sv.vy = 300;
      Sv.vz = 0;
      if (pEm->Water < pP->Workm.t[1] + 300) {
        Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
      }
      pP = &pEm->pSin_parts_ptr[14];
      if (pEm->Water < pP->Workm.t[1] + 300) {
        Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
      }
    }
    break;
  }
  if (pEm->Water < pEm->Ground - 500) {
    pEm->Spd_x -= pEm->Spd_x / 3;
  }
  Add_speedXZ(pEm, 0);
}

ulong Lim_dir_ck(ENEMY_WORK *pEm, ulong Lim, short Dir) {
  GLOBAL *pG;
  ulong Em_num;
  ENEMY_WORK **ppEm;
  long x;
  long z;
  ulong L_max;
  ulong L;
  ENEMY_WORK *pLm;
  ENEMY_WORK *pAem;
  ulong DL_max;
  ENEMY_WORK *pDLm;

  pG = &G;
  L_max = 0x7fffffff;
  pLm = 0;
  DL_max = 0x7fffffff;
  pDLm = 0;
  Em_num = pG->Enemy_num;
  if (!Em_num) {
    pEm->pEnemy_ptr = pEm;
    return 0;
  }
  L_max = Lim;
  ppEm = &G.pEnemy[2];
  do {
    pAem = *ppEm;
    if (!(pAem->Be_flg & BE_ACTIVE)) {
      ppEm++;
      continue;
    }
    if (pAem->Type & (TYPE_NO_MOVE | TYPE_SCE | TYPE_NO_TARGET)) {
      ppEm++;
      continue;
    }
    x = pEm->Pos_x - pAem->Pos_x;
    z = pEm->Pos_z - pAem->Pos_z;
    L = SquareRoot0(x * x + z * z);
    if (pAem->Life >= 0 &&
        !Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t,
                     (VECTOR *)pAem->pSin_parts_ptr[pAem->Neck_no].Workm.t, 0x2080,
                     1) &&
        !Goto00_ck(pEm, pAem->Pos_x, pAem->Pos_z, Dir) && !Cdir_ck(pEm, pAem) && L_max > L) {
      L_max = L;
      pLm = pAem;
    }
    ppEm++;
  } while (ppEm != pG->ppEnemy_end);
  if (pLm) {
    pEm->pEnemy_ptr = pLm;
    return 1;
  }
  pEm->pEnemy_ptr = pEm;
  return 0;
}

void Pl_neck(ENEMY_WORK *pEm, ulong Lim, short Dir) {
  GLOBAL *pG;
  ulong Em_num;
  ENEMY_WORK **ppEm;
  ulong L_max;
  ulong L;
  ENEMY_WORK *pLm;
  ENEMY_WORK *pAem;
  ulong DL_max;
  ENEMY_WORK *pDLm;

  pG = &G;
  L_max = 0x7fffffff;
  pLm = 0;
  DL_max = 0x7fffffff;
  pDLm = 0;
  if (pEm->Neck_flg & NECK_OFF) {
    return;
  }
  if (Pl_neck_timer-- != 0) {
    return;
  }
  Pl_neck_timer = 45;
  Em_num = pG->Enemy_num;
  if (!Em_num && !(G.Status_flg & STAT_SUB_PLAYER)) {
    pEm->pEnemy_neck = &pEm->Be_flg;
    return;
  }
  L_max = Lim;
  ppEm = &G.pEnemy[1];
  do {
    pAem = *ppEm;
    if (!(pAem->Be_flg & BE_ACTIVE)) {
      ppEm++;
      continue;
    }
    if (pAem->Type & (TYPE_NO_MOVE | TYPE_SCE)) {
      ppEm++;
      continue;
    }
    L = (ulong)pAem->L_pl;
    if (!Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t,
                     (VECTOR *)pAem->pSin_parts_ptr[pAem->Neck_no].Workm.t, 0x2080, 1) &&
        !Goto00_ck(pEm, pAem->Pos_x, pAem->Pos_z, Dir)) {
      if (!(pAem->Type & TYPE_NO_TARGET)) {
        if (L_max > L) {
          L_max = L;
          pLm = pAem;
        }
      } else if (DL_max > L) {
        DL_max = L;
        pDLm = pAem;
      }
    }
    ppEm++;
  } while (ppEm != pG->ppEnemy_end);
  if (pLm) {
    pEm->pEnemy_neck = &pLm->Be_flg;
    return;
  }
  if (pDLm) {
    pEm->pEnemy_neck = &pDLm->Be_flg;
    return;
  }
  pEm->pEnemy_neck = &pEm->Be_flg;
}

void pl_mv04_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  uchar Rot[3] = {80, 48, 32};
  long Ck;
  long Tmp;

  if (!pEm->Routine_2 || !pEm->Move_cnt) {
    Ck = pEm->Life;
    Tmp = pEm->D_life_u;
    pEm->D_life_u = 0;
    if (Ck <= 100) {
      pEm->D_life_u = 1;
    }
    if (G.Player_Poison_timer) {
      pEm->D_life_u = 1;
    }
    if (Ck <= 20) {
      pEm->D_life_u = 2;
    }
    if (Tmp != pEm->D_life_u) {
      pEm->Routine_2 = 0;
    }
  }
  if (!(Key & (KEY_TURN_LEFT | KEY_TURN_RIGHT))) {
    SET_ROUTINE_W(pEm, 1);
  }
  if (Key & KEY_BACK) {
    SET_ROUTINE_W(pEm, 0x301);
  }
  if (Key & KEY_FORWARD) {
    SET_ROUTINE_W(pEm, 0x101);
    if (Key & KEY_RUN) {
      SET_ROUTINE_W(pEm, 0x201);
    }
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += Rot[pEm->D_life_u];
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= Rot[pEm->D_life_u];
  }
  if ((Key & KEY_ACTION) || (Key_trg & KEY_ACTION)) {
    if ((pEm->Sca_info >> 16) & 0x10) {
      Sca_hit_stairs(pEm, 450, pStairs);
      return;
    }
    if (Oma_pl_updown_ck(pEm->Id + 4)) {
      return;
    }
  }
  if (Key_trg & KEY_ACTION) {
    G.Status_flg |= STAT_ACTION_TRG;
  }
  if ((Key & KEY_AIM) && (pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE_W(pEm, 0x501);
  }
}

void pl_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Rot_mot[3] = {0, 3, 6};
  SVECTOR Sv;
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, Rot_mot[pEm->D_life_u] + 0x70000);
    pEm->Routine_2 = 1;
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
    G.Status_flg &= ~STAT_PL_BUSY;
    G.Status_flg &= ~STAT_STATUS_LOCK;
  case 1:
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    if (Get_le32(pEm->pNow_seq) & 0x4000) {
      Snd_se_walk(0, ((Get_le32(pEm->pNow_seq) & 0x2000) >> 13) * 3 + 4, pEm);
      G.Room_player_flg |= ROOM_PL_WALK;
    }
    if (pEm->Water && (pEm->Move_cnt & 1)) {
      pP = &pEm->pSin_parts_ptr[11];
      Sv.vx = 0;
      Sv.vy = 300;
      Sv.vz = 0;
      if (pEm->Water < pP->Workm.t[1] + 300) {
        Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
      }
      pP = &pEm->pSin_parts_ptr[14];
      if (pEm->Water < pP->Workm.t[1] + 300) {
        Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
      }
    }
    break;
  }
}

void pl_mv06_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x70006);
    pEm->Routine_2 = 1;
    *(ulong *)&pEm->Spd_x = 0;
    G.Status_flg |= STAT_PL_BUSY;
    G.Status_flg |= STAT_STATUS_LOCK;
  case 1:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x200);
    break;
  case 2:
    St.St_type = 2;
    G.Status_flg |= STAT_STATUS_SCREEN;
    Game.Doordemo_flg = 1;
    Game.Stop_bak = G.Stop_flg;
    pEm->Routine_2 = 3;
    break;
  case 4:
    SET_MOTION_W(pEm, 0x70006);
    pEm->Routine_2 = 5;
  case 5:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x10200);
    break;
  case 6:
    SET_ROUTINE_W(pEm, 1);
    G.Status_flg &= ~STAT_PL_BUSY;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    break;
  }
}

VECTOR Pl_kage_pos = {0, 0, 0, 0};

void pl_mv07_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Mot[2] = {0, 3};
  SVECTOR Sv = {0, 0, 0, 0};
  PARTS_W *pP;

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg |= STAT_STATUS_LOCK;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Be_flg |= BE_NO_PUSH;
  case 1:
    Goto01(pEm, pEm->Timer0, 80);
    if (!Goto01_ck(pEm, pEm->Timer0, 40)) {
      pEm->Routine_2 = 2;
      Goto01(pEm, pEm->Timer0, 80);
    }
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    break;
  case 2:
    SET_MOTION_W(pEm, Mot[pEm->Timer2] + 0x30000);
    pEm->Routine_2 = 3;
    pEm->nFloor += pEm->Timer1;
    if (pEm->Timer2) {
      pEm->nFloor -= pEm->Timer1 << 1;
    }
    KAGE(pEm)->pPos = &Pl_kage_pos;
    pEm->Timer0 = 0;
  case 3:
    Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
    if ((uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400)) {
      pEm->Routine_2 = 4;
      SET_MOTION_W(pEm, Mot[pEm->Timer2] + 1);
      pEm->Timer1--;
      if (!pEm->Timer1) {
        pEm->Routine_2 = 5;
        SET_MOTION_W(pEm, Mot[pEm->Timer2] + 2);
      }
    }
    Add_speedXYZ(pEm, 0, 0);
    if (!pEm->Timer2) {
      pEm->Timer0 -= 20;
      pEm->Kage_ofs += 20;
      if (pEm->Timer0 < -200) {
        pEm->Timer0 = -200;
        pEm->Kage_ofs = 200;
      }
      Sv.vx = pEm->Timer0;
    } else {
      pEm->Timer0 += 20;
      pEm->Kage_ofs += 20;
      if (pEm->Timer0 > 200) {
        pEm->Timer0 = 200;
        pEm->Kage_ofs = 200;
      }
      Sv.vx = pEm->Timer0;
    }
    ApplyMatrixSV((MATRIX *)pEm->M[0], &Sv, &Sv);
    pP = pEm->pSin_parts_ptr;
    Pl_kage_pos.vx = Sv.vx + pP->Workm.t[0];
    Pl_kage_pos.vy = Sv.vy + pP->Workm.t[1];
    Pl_kage_pos.vz = Sv.vz + pP->Workm.t[2];
    break;
  case 4:
    Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
    if ((uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200)) {
      pEm->Timer1--;
      if (!pEm->Timer1) {
        pEm->Routine_2 = 5;
        SET_MOTION_W(pEm, Mot[pEm->Timer2] + 2);
      }
    }
    Add_speedXYZ(pEm, 0, 0);
    Sv.vx = 200;
    if (!pEm->Timer2) {
      Sv.vx = -200;
    }
    ApplyMatrixSV((MATRIX *)pEm->M[0], &Sv, &Sv);
    pP = pEm->pSin_parts_ptr;
    Pl_kage_pos.vx = Sv.vx + pP->Workm.t[0];
    Pl_kage_pos.vy = Sv.vy + pP->Workm.t[1];
    Pl_kage_pos.vz = Sv.vz + pP->Workm.t[2];
    break;
  case 5:
    Spd_get(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0);
    if ((uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200)) {
      pEm->Routine_2 = 6;
    }
    Add_speedXYZ(pEm, 0, 0);
    Sv.vx = 200;
    if (!pEm->Timer2) {
      Sv.vx = -200;
    }
    ApplyMatrixSV((MATRIX *)pEm->M[0], &Sv, &Sv);
    pP = pEm->pSin_parts_ptr;
    Pl_kage_pos.vx = Sv.vx + pP->Workm.t[0];
    Pl_kage_pos.vy = Sv.vy + pP->Workm.t[1];
    Pl_kage_pos.vz = Sv.vz + pP->Workm.t[2];
    break;
  case 6:
    SET_MOTION_W(pEm, 0x70000);
    pEm->Routine_2 = 7;
    pEm->Timer0 = 200;
    if (!pEm->Timer2) {
      pEm->Timer0 = -200;
    }
  case 7:
    if (pEm->Timer2) {
      pEm->Timer0 -= 50;
      pEm->Kage_ofs -= 50;
      if (pEm->Timer0 < 0) {
        pEm->Timer0 = 0;
        pEm->Kage_ofs = 0;
      }
    } else {
      pEm->Timer0 += 50;
      pEm->Kage_ofs -= 50;
      if (pEm->Timer0 > 0) {
        pEm->Timer0 = 0;
        pEm->Kage_ofs = 0;
      }
    }
    Sv.vx = pEm->Timer0;
    ApplyMatrixSV((MATRIX *)pEm->M[0], &Sv, &Sv);
    pP = pEm->pSin_parts_ptr;
    Pl_kage_pos.vx = Sv.vx + pP->Workm.t[0];
    Pl_kage_pos.vy = Sv.vy + pP->Workm.t[1];
    Pl_kage_pos.vz = Sv.vz + pP->Workm.t[2];
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    Add_speedXZ(pEm, 0);
    if (pEm->Move_cnt > 9) {
      pEm->Be_flg &= ~BE_NO_SCA;
      SET_ROUTINE_W(pEm, 1);
      G.Status_flg &= ~STAT_STATUS_LOCK;
      pEm->Damage_cnt &= ~DAMAGE_LOCK;
      pEm->Be_flg &= ~BE_NO_PUSH;
      KAGE(pEm)->pPos = (VECTOR *)pEm->pSin_parts_ptr->Workm.t;
    }
    break;
  }
  if (Get_le32(pEm->pNow_seq) & 0x4000) {
    Snd_se_walk(0, ((Get_le32(pEm->pNow_seq) & 0x2000) >> 13) * 3 + 4, pEm);
    G.Room_player_flg |= ROOM_PL_RUN;
  }
}

void pl_mv08_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP;

  pP = &pEm->pSin_parts_ptr[3];
  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    pEm->Move_no = 6;
    if (pEm->Routine_2 & 2) {
      pEm->Move_no = 7;
    }
    pEm->Move_cnt = 0;
    pEm->Hokan_flg = 7;
    SET_MOTION_W(pEm, 0x70000);
    pEm->Spd_x = 50;
    G.Status_flg |= STAT_STATUS_LOCK;
    pEm->Be_flg |= BE_NO_PUSH;
  case 1:
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    if (pEm->Cdir_y & 0x200) {
      pEm->Cdir_y += (pEm->Cdir_y >> 2) & 0xff;
    } else {
      pEm->Cdir_y -= (pEm->Cdir_y >> 2) & 0xff;
    }
    if (!(pEm->Cdir_y & 0x3e0)) {
      pEm->Cdir_y &= 0xff00;
      pEm->Routine_3 = 2;
      if (pEm->Routine_2 & 2) {
        pEm->Routine_1 = 9;
        pEm->Routine_3 = 0;
      }
      return;
    }
    return;
  case 2:
    pEm->Routine_3 = 3;
    pEm->Move_no = 6;
    pEm->Hokan_flg = 3;
  case 3:
    if (pEm->pOn_om) {
      Oma_ob_pull2((ENEMY_WORK *)&G.Player_Be_flg, pEm->pOn_om, pEm->Sc_id << 8, 4);
    }
    if (pEm->Move_cnt == 17) {
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->nFloor++;
      pEm->Be_flg |= BE_NO_SCA;
    }
    if (pEm->Id != 15) {
      if (pEm->Move_cnt == 29) {
        pEm->Spd_x = 1000;
        Add_speedXZ(pEm, 0);
        pEm->Pos_y -= 1800;
        pEm->Ground -= 1800;
      }
      if (pEm->Move_cnt == 49) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Be_flg &= ~BE_NO_PUSH;
        pEm->Be_flg &= ~BE_NO_SCA;
      }
    } else {
      if (pEm->Move_cnt == 57 && (Rnd() & 3)) {
        SET_MOTION_W(pEm, 0x55606);
      }
      if (pEm->Move_cnt == 99) {
        pEm->Spd_x = 548;
        Add_speedXZ(pEm, 0);
        pEm->Pos_y -= 1800;
        pEm->Ground -= 1800;
      }
      if (pEm->Move_cnt == 119) {
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Be_flg &= ~BE_NO_PUSH;
        pEm->Be_flg &= ~BE_NO_SCA;
      }
    }
    pEm->Routine_3 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x400);
    if (pEm->Water < pEm->Ground && pEm->Move_cnt < 15 && (pEm->Move_cnt & 1)) {
      Pl_water(pEm);
    }
    break;
  case 4:
    if (pEm->pOn_om) {
      Oma_ob_pull2((ENEMY_WORK *)&G.Player_Be_flg, pEm->pOn_om, pEm->Sc_id << 8, 1000);
    }
    pEm->Routine_1 = 0;
    pEm->Routine_2 = 0;
    pEm->Routine_3 = 0;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    return;
  }
  if (Get_le32(pEm->pNow_seq) & 0x4000) {
    Snd_se_walk(1, ((Get_le32(pEm->pNow_seq) & 0x2000) >> 13) * 3 + 4, pEm);
    G.Room_player_flg |= ROOM_PL_RUN;
  }
}

void pl_mv09_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  OBJ_MODEL_WORK *pOm;

  switch (pEm->Routine_3) {
  case 0:
    pEm->Routine_3 = 1;
    SET_MOTION_W(pEm, 0x70007);
    pEm->Be_flg |= BE_NO_PUSH;
  case 1:
    pEm->Routine_3 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
    if (pEm->Id != 15) {
      if (pEm->Move_cnt == 14) {
        pEm->Routine_3 = 2;
      }
    } else if (pEm->Move_cnt == 26) {
      pEm->Routine_3 = 2;
    }
    return;
  case 2:
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Routine_3 = 3;
    SET_MOTION_W(pEm, 8);
    pEm->Timer0 = 0;
    pEm->Spd_x = 1000;
    pEm->Pos_y += 550;
    pEm->Timer0 = 5;
    if (pEm->Id == 15) {
      pEm->Spd_x = 600;
      pEm->Pos_y -= 400;
      pEm->Timer0 = 3;
    }
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    pEm->nFloor--;
    pEm->Sca_old_x = pEm->Pos_x;
    pEm->Sca_old_z = pEm->Pos_z;
    pEm->Timer3 = 0;
  case 3:
    pEm->Pos_y += pEm->Timer0++ * 30;
    pEm->Ground = (short)Sca_get_ground((VECTOR *)&pEm->Pos_x, pEm->Atd[0].At_w, 0x8000, 0);
    pEm->nFloor = pEm->Pos_y / -1800;
    for (pOm = G.Ob_model; pOm < G.pObj_work_end; pOm++) {
      if (pOm->Be_flg & BE_ACTIVE) {
        if (!(pOm->Be_flg & BE_NO_OBA)) {
          Oma_set_ofs(pOm);
          if (Omd_in_check((VECTOR *)&pEm->Pos_x, pOm, pEm->Atd[0].At_w, 0) &&
              pEm->Ground == pOm->Atd_y - pOm->Atd_h) {
            pEm->pOn_om = pOm;
            break;
          }
        }
      }
    }
    if (pEm->pOn_om) {
      Oma_ob_pull2((ENEMY_WORK *)&G.Player_Be_flg, pEm->pOn_om, pEm->Sc_id << 8, 48);
    }
    (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
    if (pEm->Water < pEm->Ground && !pEm->Timer3) {
      pEm->Timer3 = -123;
    }
    if (pEm->Timer3 & 0x7f) {
      pEm->Timer3--;
      Pl_water(pEm);
    }
    if (pEm->Pos_y > pEm->Ground - 300) {
      pEm->Routine_3 = 4;
      Rumble_pulse(1, 0);
      Rumble_set(6, 150, 0);
    }
    break;
  case 4:
    pEm->Routine_3 = 5;
    pEm->Move_no = 9;
    if (((pEm->Routine_2 & 0xc) >> 2) > 1) {
      pEm->Move_no = 7;
    }
    pEm->Move_cnt = 4;
    pEm->Hokan_flg = 7;
    pEm->Pos_y = pEm->Ground;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    pEm->Be_flg &= ~BE_NO_PUSH;
    Snd_se_walk(1, 4, pEm);
    G.Room_player_flg |= ROOM_PL_RUN;
  case 5:
    if (pEm->Move_cnt == 6) {
      Snd_se_walk(1, 7, pEm);
    }
    pEm->nFloor = pEm->Pos_y / -1800;
    if (pEm->pOn_om) {
      Oma_ob_pull2((ENEMY_WORK *)&G.Player_Be_flg, pEm->pOn_om, pEm->Sc_id << 8, 48);
    }
    pEm->Routine_3 += (uchar)Joint_move(pEm, (ulong)pEm->pRoom_kan_t_ptr, (ulong)pEm->pRoom_seq_t_ptr, 0x200);
    break;
  case 6:
    G.Status_flg &= ~STAT_STATUS_LOCK;
    if (pEm->pOn_om) {
      Oma_ob_pull2((ENEMY_WORK *)&G.Player_Be_flg, pEm->pOn_om, pEm->Sc_id << 8, 1000);
    }
    pEm->Routine_1 = 0;
    pEm->Routine_2 = 0;
    pEm->Routine_3 = 0;
    return;
  }
}

void pl_mv0a_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
  if ((!(Key & KEY_FORWARD) || !(G.Status_flg & STAT_PUSHING)) && pEm->Routine_2 == 5) {
    pEm->Routine_2 = 6;
    pEm->Move_no = 7;
    pEm->Move_cnt = 0;
    pEm->Hokan_flg = 7;
    Snd_se_stad(0x2000001, &pEm->Pos_x);
    Rumble_clear();
  }
}

void pl_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Walk_mot[3] = {0, 3, 6};

  switch (pEm->Routine_2) {
  case 0:
    pEm->Routine_2 = 1;
    SET_MOTION_W(pEm, Walk_mot[pEm->D_life_u] + 0x70000);
  case 1:
    if (Get_le32(pEm->pNow_seq) & 0x4000) {
      Snd_se_walk(1, ((Get_le32(pEm->pNow_seq) & 0x2000) >> 13) * 3 + 4, pEm);
      G.Room_player_flg |= ROOM_PL_RUN;
    }
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    if (pEm->Cdir_y & 0x200) {
      pEm->Cdir_y += (pEm->Cdir_y >> 2) & 0xff;
    } else {
      pEm->Cdir_y -= (pEm->Cdir_y >> 2) & 0xff;
    }
    if (!(pEm->Cdir_y & 0x3e0)) {
      pEm->Cdir_y &= 0xff00;
      pEm->Routine_2 = 2;
    }
    break;
  case 2:
    pEm->Routine_2 = 3;
    SET_MOTION_W(pEm, 0x70007);
  case 3:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x200);
    break;
  case 4:
    pEm->Routine_2 = 5;
    SET_MOTION_W(pEm, 0x70008);
  case 5:
    if (pEm->Move_cnt == 1) {
      Snd_se_stad(0x2040001, &pEm->Pos_x);
      Rumble_pulse(2, 0);
      Rumble_set(3, 150, 0);
      Rumble_ramp(20, 150, 0, 3);
    }
    (uchar)Joint_move(pEm, Kan, Seq, 0x200);
    if (pEm->Id == 15) {
      pEm->Spd_x = 5;
    }
    if (Get_le32(pEm->pNow_seq) & 0x2000) {
      if (pEm->Id != 15) {
        Foot_set_pl(pEm, 1, 0);
      } else {
        Foot_set_pl(pEm, 1, 1);
      }
    }
    pEm->Spd_z = 0;
    Add_speedXZ(pEm, 0);
    break;
  case 6:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x10200);
    break;
  case 7:
    SET_ROUTINE_W(pEm, 1);
    break;
  }
}

void pl_mv0b_pad(ENEMY_WORK *pEm, ulong Key, ulong Key_trg) {
}

void pl_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  uchar Mot[2] = {0, 3};
  SVECTOR Sv = {0, 0, 0, 0};

  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x70000);
    pEm->Routine_2 = 1;
    G.Status_flg |= STAT_STATUS_LOCK;
    pEm->Damage_cnt |= DAMAGE_LOCK;
  case 1:
    if (pEm->Cdir_y & 0x200) {
      pEm->Cdir_y += (pEm->Cdir_y >> 2) & 0xff;
    } else {
      pEm->Cdir_y -= (pEm->Cdir_y >> 2) & 0xff;
    }
    if (!(pEm->Cdir_y & 0x3e0)) {
      pEm->Cdir_y &= 0xff00;
      pEm->Routine_2 = 2;
      pEm->Timer0 = 45;
    }
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    break;
  case 2:
    Spd_get(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0);
    (uchar)Joint_move(pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr, 0x200);
    if (pEm->Timer0-- == 0) {
      SET_ROUTINE_W(pEm, 1);
    }
    Add_speedXZ(pEm, 0);
    break;
  }
  if (Get_le32(pEm->pNow_seq) & 0x4000) {
    Snd_se_walk(0, ((Get_le32(pEm->pNow_seq) & 0x2000) >> 13) * 3 + 4, pEm);
    G.Room_player_flg |= ROOM_PL_WALK;
  }
}

void (*Pl_dm[6])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {pl_dm00, pl_dm00, pl_dm01, pl_dm01, pl_dm02, pl_dm03};

void Pl_damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  G.Status_flg |= STAT_STATUS_LOCK;
  (*Pl_dm[pEm->Routine_1])(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
}

void pl_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x30005);
    pEm->Routine_2 = 1;
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    if (!pEm->Routine_1) {
      Snd_se_stad(0x4000001, &pEm->Pos_x);
    } else {
      Snd_se_stad(0x4010001, &pEm->Pos_x);
    }
    pEm->Neck_flg |= NECK_FORWARD;
    pEm->Be_flg &= ~BE_NO_PUSH;
  case 1:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x400);
    break;
  case 2:
    SET_ROUTINE_W(pEm, 1);
    pEm->Damage_cnt = 0;
    pEm->Neck_flg &= ~NECK_FORWARD;
    pEm->Status_flg |= ACT_DAMAGE_SKIP;
    break;
  }
}

void pl_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, (pEm->Routine_1 & 1) + 0x30003);
    pEm->Routine_2 = 1;
    *(ulong *)&pEm->Spd_x = Swap_half32((pEm->Routine_1 & 1) * 400 - 200);
    pEm->Spd_z = 0;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    Snd_se_stad(((pEm->Routine_1 & 1) + 1) << 16 | 0x4000000 | 1, &pEm->Pos_x);
    pEm->Neck_flg |= NECK_FORWARD;
    pEm->Be_flg &= ~BE_NO_PUSH;
  case 1:
    if (pEm->Hokan_flg) {
      Add_speedXZ(pEm, 0);
    }
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x400);
    break;
  case 2:
    SET_ROUTINE_W(pEm, 1);
    pEm->Damage_cnt = 0;
    pEm->Neck_flg &= ~NECK_FORWARD;
    pEm->Status_flg |= ACT_DAMAGE_SKIP;
    break;
  }
}

void pl_dm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x30002);
    pEm->Routine_2 = 1;
    pEm->Spd_x = -800;
    pEm->Spd_y = 0;
    pEm->Spd_z = 0;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg |= NECK_FORWARD;
    Snd_se_stad(0x4010001, &pEm->Pos_x);
    pEm->Be_flg &= ~BE_NO_PUSH;
  case 1:
    if (!pEm->Hokan_flg) {
      pEm->Routine_2 = 2;
    }
    Add_speedXZ(pEm, 0);
    (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
    pEm->Spd_x += 150;
    if (pEm->Sca_info & 1) {
      pEm->Routine_2 = 5;
    }
    break;
  case 2:
    SET_MOTION_W(pEm, 0x30003);
    pEm->Routine_2 = 3;
    Snd_se_stad(0x22a0001, &pEm->Pos_x);
  case 3:
    Add_speedXZ(pEm, 0);
    pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
    pEm->Spd_x += 15;
    if (pEm->Spd_x > 0) {
      pEm->Spd_x = 0;
    }
    break;
  case 4:
    SET_ROUTINE_W(pEm, 1);
    pEm->Damage_cnt = 0;
    pEm->Neck_flg &= ~NECK_FORWARD;
    break;
  case 5:
    SET_MOTION_W(pEm, 0x30000);
    pEm->Routine_2 = 6;
    Snd_se_stad(0x2290001, &pEm->Pos_x);
    Snd_se_stad(0x4020001, &pEm->Pos_x);
    Rumble_pulse(1, 0);
    Rumble_set(5, 250, 0);
  case 6:
    pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
    break;
  case 7:
    SET_MOTION_W(pEm, 0x30004);
    pEm->Routine_2 = 8;
    pEm->Timer0 = 30;
    if (pEm->Life < 150) {
      pEm->Timer0 += 30;
    }
    if (pEm->Life < 70) {
      pEm->Timer0 += 50;
    }
    if (pEm->Life < 30) {
      pEm->Timer0 += 50;
    }
    if (!pEm->Life) {
      pEm->Timer0 += 100;
    }
  case 8:
    (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x10400);
    pEm->Timer0 -= (short)(Gacha_ch() * 5 + 1);
    if (pEm->Timer0 < 0) {
      pEm->Routine_2 = 9;
    }
    break;
  case 9:
    SET_MOTION_W(pEm, 0x30001);
    pEm->Routine_2 = 10;
    pEm->Damage_cnt = 0;
  case 10:
    if ((uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400)) {
      pEm->Routine_2 = 11;
      SET_MOTION_W(pEm, 0x30006);
    }
    break;
  case 11:
    if ((uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10400)) {
      pEm->Routine_2 = 4;
    }
    break;
  }
}

void pl_dm03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x30005);
    pEm->Routine_2 = 1;
    pEm->Spd_x = 400;
    pEm->Spd_y = 0;
    pEm->Spd_z = 0;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    pEm->Neck_flg |= NECK_FORWARD;
    Snd_se_stad(0x4020001, &pEm->Pos_x);
    pEm->Be_flg &= ~BE_NO_PUSH;
  case 1:
    if (pEm->Move_cnt == 5 && G.Player_Hokan_flg == 3) {
      Snd_se_stad(0x4020001, &pEm->Pos_x);
    }
    Add_speedXZ(pEm, 0);
    pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400);
    if (pEm->Hokan_flg) {
      pEm->Spd_x -= 20;
    } else {
      pEm->Spd_x -= 50;
    }
    if (pEm->Spd_x < 0) {
      pEm->Spd_x = 0;
    }
    break;
  case 2:
    SET_MOTION_W(pEm, 0x30004);
    pEm->Routine_2 = 3;
    pEm->Timer0 = 30;
    if (pEm->Life < 150) {
      pEm->Timer0 += 30;
    }
    if (pEm->Life < 70) {
      pEm->Timer0 += 50;
    }
    if (pEm->Life < 30) {
      pEm->Timer0 += 50;
    }
    if (!pEm->Life) {
      pEm->Timer0 += 100;
    }
  case 3:
    (uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x10400);
    pEm->Timer0 -= (short)(Gacha_ch() * 3 + 1);
    if (pEm->Timer0 < 0) {
      pEm->Routine_2 = 4;
    }
    break;
  case 4:
    SET_MOTION_W(pEm, 0x30001);
    pEm->Routine_2 = 5;
    pEm->Damage_cnt = 0;
  case 5:
    if ((uchar)Joint_move(pEm, (ulong)pEm->pSub1_kan_t_ptr, (ulong)pEm->pSub1_seq_t_ptr, 0x400)) {
      pEm->Routine_2 = 6;
      SET_MOTION_W(pEm, 0x30006);
    }
    break;
  case 6:
    if ((uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10400)) {
      SET_ROUTINE_W(pEm, 1);
      pEm->Damage_cnt = 0;
      pEm->Neck_flg &= ~NECK_FORWARD;
    }
    break;
  }
}

void (*Pl_die_t[1])(ENEMY_WORK *pEm, ulong Kan, ulong Seq) = {pl_die00};

void Pl_die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  G.Status_flg |= STAT_STATUS_LOCK;
  (*Pl_die_t[pEm->Routine_1])(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
}

void pl_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
  case 0:
    SET_MOTION_W(pEm, 0x70002);
    pEm->Routine_2 = 1;
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
    pEm->Damage_cnt |= DAMAGE_LOCK;
    Snd_se_stad(0x4030001, &pEm->Pos_x);
    pEm->Neck_flg = NECK_OFF;
    Rumble_pulse(3, 0);
    Rumble_set(8, 200, 0);
    Rumble_ramp(90, 200, 0, 8);
  case 1:
    pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x200);
    break;
  case 2:
    SET_ROUTINE_W(pEm, 7);
    break;
  }
  if (!pEm->Hokan_flg) {
    Foot_set_pl(pEm, 0, 1);
  }
}

void Pl_Em_damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  G.Status_flg |= STAT_STATUS_LOCK;
  pEm->Be_flg &= ~BE_NO_PUSH;
  (*G.pPldamage_Em[pEm->pEnemy_ptr->Id - 0x10])(pEm, pEm->pSub1_kan_t_ptr, pEm->pSub1_seq_t_ptr);
}

void Pl_Em_die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  G.Status_flg |= STAT_STATUS_LOCK;
  pEm->Be_flg &= ~BE_NO_PUSH;
  (*G.pPldie_Em[pEm->pEnemy_ptr->Id - 0x10])(pEm, pEm->pSub1_kan_t_ptr, pEm->pSub1_seq_t_ptr);
}

void Pl_dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  KAGE_WORK *pKage;

  pKage = KAGE(pEm);
  switch (pEm->Routine_1) {
  case 0:
    pEm->Routine_1 = 1;
    Kage_work9_color_set(pKage, 0xbfbf10);
    pEm->Timer0 = 60;
  case 1:
    pKage->Half_x += 8;
    pKage->Half_z += 8;
    if (pEm->Timer0-- == 0) {
      pEm->Routine_1 = 2;
    }
    break;
  case 2:
    break;
  }
}

ulong Pl_life_down(long Down_life, ulong Mode) {
  ENEMY_WORK *pPl;

  pPl = (ENEMY_WORK *)&G.Player_Be_flg;
  if (!Us_flg) {
    if (pPl->Life > 120 && Down_life <= 40) {
      if (Down_life <= 20) {
        Down_life += Down_life >> 1;
      } else {
        Down_life += Down_life >> 1;
      }
    }
  } else if (Down_life <= 40) {
    Down_life += Down_life >> 1;
  }
  if (G.Ex_level == 3) {
    if (Down_life < 30) {
      Down_life *= 5;
    } else if (Down_life < 60) {
      Down_life *= 2;
    }
  }
  if (Hard_flg) {
    if (Us_flg) {
      if (Down_life < 60) {
        Down_life += Down_life / 2;
      }
    } else if (Down_life < 60) {
      Down_life += Down_life / 4;
    }
    if (G.Player_Life >= 50 && Down_life > G.Player_Life) {
      Down_life = G.Player_Life;
    }
  }
  pPl->Life -= (short)Down_life;
  if (Mode == 1) {
    if (pPl->Life < 0) {
      pPl->Life = 0;
      pPl->Status_flg |= 0x1000;
      return 1;
    }
    return 0;
  } else if (Mode == 0) {
    if (pPl->Life < 0) {
      if (pPl->Life >= -14 && !(pPl->Status_flg & 0x1000)) {
        pPl->Life = 0;
        pPl->Status_flg |= 0x1000;
        return 1;
      }
      D_player_25978 = 0;
      D_player_2597C = 0;
      D_player_25980 = 0;
      Player_dead_flg = 1;
      pPl->Damage_cnt |= DAMAGE_LOCK;
      G.System_flg |= SYS_PL_DEAD;
      return 2;
    }
    return 0;
  }
  return 0;
}

uchar Pl_flare_type[20] = {0, 0, 1, 1, 1, 1, 1, 2, 3, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 1};
short Pl_flare_tbl[3][4] = {
  {100, 0, 0x1000, 120},
  {0x190, 0, 0x1000, 150},
  {0x190, 0xc30, 0x14c8, 0},
};

void Pl_gun_flare(ENEMY_WORK *pEm, PARTS_W *pP) {
  MATRIX M;
  VECTOR Vd;
  VECTOR Vp;
  VECTOR Vm;
  VECTOR V1;
  SVECTOR Sb;
  SVECTOR Sv;
  RCUT *pC;
  long x;
  long z;
  short Dir;
  short a;
  short b;
  short n;

  if (G.Enemy_num <= 2 && (n = Pl_flare_type[pEm->Type & 0xfff])) {
    n--;
    a = Pl_flare_tbl[n][0];
    b = Pl_flare_tbl[n][3];
    pC = &G.pRoom->pRcut[G.Cut_no];
    x = pC->View_r[0] - pC->View_p[0];
    z = pC->View_r[2] - pC->View_p[2];
    Dir = Direction_ck(pC->View_p[0], pC->View_p[2], pC->View_r[0], pC->View_r[2]);
    Sb.vx = a;
    Sb.vy = 0;
    Sb.vz = 0;
    *(ulong *)&M.m[0][0] = Swap_half32(0x1000);
    *(ulong *)&M.m[0][2] = 0;
    *(ulong *)&M.m[1][1] = Swap_half32(0x1000);
    *(ulong *)&M.m[2][0] = 0;
    *(ulong *)&M.m[2][2] = Swap_half32(0x1000);
    RotMatrixY(Dir + 0x400, &M);
    ApplyMatrixSV((MATRIX *)M.m[0], &Sb, &Sv);
    Vp.vx = (pC->View_p[0] + Sv.vx - pP->Workm.t[0]) >> 4;
    Vp.vy = (pC->View_p[1] + a - pP->Workm.t[1] - b) >> 4;
    Vp.vz = (pC->View_p[2] + Sv.vz - pP->Workm.t[2]) >> 4;
    Vm.vx = (pC->View_p[0] - Sv.vx - pP->Workm.t[0]) >> 4;
    Vm.vy = (pC->View_p[1] - a - pP->Workm.t[1] - b) >> 4;
    Vm.vz = (pC->View_p[2] - Sv.vz - pP->Workm.t[2]) >> 4;
    Sv.vx = Pl_flare_tbl[n][1];
    Sv.vy = Pl_flare_tbl[n][2];
    Sv.vz = 0;
    ApplyMatrix(&pP->Workm, &Sv, &V1);
    OuterProduct0(&V1, &Vp, &Vp);
    OuterProduct0(&V1, &Vm, &Vm);
    if (!(Vp.vy & 0x80000000) || (Vm.vy & 0x80000000)) {
      return;
    }
    if (!((Vp.vx ^ Vm.vx) & 0x80000000)) {
      return;
    }
    if (!((Vp.vz ^ Vm.vz) & 0x80000000)) {
      return;
    }
    Vd.vx = x;
    Vd.vy = pC->View_r[1] - pC->View_p[1];
    Vd.vz = z;
    VectorNormal(&Vd, &Vd);
    Sv.vx = (Vd.vx >> 3) + pC->View_p[0] + 0x80 - Rnd();
    Sv.vy = (Vd.vy >> 3) + pC->View_p[1] + 0x80 - Rnd();
    Sv.vz = (Vd.vz >> 3) + pC->View_p[2] + 0x80 - Rnd();
    Esp_call(ESP_BIT(ESP_FLARE, 0x0, 0x2c8), 0, &GsIDMATRIX, &Sv);
    if (n) {
      Sb.vx = (Vd.vx >> 3) + pC->View_p[0];
      Sb.vy = (Vd.vy >> 3) + pC->View_p[1];
      Sb.vz = (Vd.vz >> 3) + pC->View_p[2];
    Sv.vx = Sb.vx + 0x100 - Rnd() * 2;
    Sv.vy = Sb.vy + 0x100 - Rnd() * 2;
    Sv.vz = Sb.vz + 0x100 - Rnd() * 2;
    Esp_call(ESP_BIT(ESP_FLARE, 0x0, 0x2c8), 0, &GsIDMATRIX, &Sv);
    Sv.vx = Sb.vx + 0x100 - Rnd() * 2;
    Sv.vy = Sb.vy + 0x100 - Rnd() * 2;
    Sv.vz = Sb.vz + 0x100 - Rnd() * 2;
    Esp_call(ESP_BIT(ESP_FLARE, 0x0, 0x2c8), 0, &GsIDMATRIX, &Sv);
    Sv.vx = Sb.vx + 0x100 - Rnd() * 2;
    Sv.vy = Sb.vy + 0x100 - Rnd() * 2;
    Sv.vz = Sb.vz + 0x100 - Rnd() * 2;
    Esp_call(ESP_BIT(ESP_FLARE, 0x0, 0x2c8), 0, &GsIDMATRIX, &Sv);
    Sv.vx = Sb.vx + 0x100 - Rnd() * 2;
    Sv.vy = Sb.vy + 0x100 - Rnd() * 2;
    Sv.vz = Sb.vz + 0x100 - Rnd() * 2;
    Esp_call(ESP_BIT(ESP_FLARE, 0x0, 0x2c8), 0, &GsIDMATRIX, &Sv);
    Sv.vx = Sb.vx + 0x100 - Rnd() * 2;
    Sv.vy = Sb.vy + 0x100 - Rnd() * 2;
    Sv.vz = Sb.vz + 0x100 - Rnd() * 2;
    Esp_call(ESP_BIT(ESP_FLARE, 0x0, 0x2c8), 0, &GsIDMATRIX, &Sv);
    }
  }
}
