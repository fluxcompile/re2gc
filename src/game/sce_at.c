#include "enemy.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_sub.h"
#include "main.h"
#include "pad.h"
#include "sca.h"
#include "sce.h"
#include "sound.h"
#include "status.h"
#include "sub.h"

#define AOT_ID_WATER 7
#define SAT_FLOOR_ANY 0x80
#define SAT_SUPER_ON 0x80
#define SAT_SUPER_ENEMY 0x40

typedef struct SCE_ITEM_DATA {
  short Data0;            /* 0x0 */
  ushort Data1;           /* 0x2 */
  ushort Data2;           /* 0x4 */
  uchar Om_no;            /* 0x6 */
  uchar Free;             /* 0x7 */
} SCE_ITEM_DATA;

#define SYSMES_ITEM_USED 5
#define SYSMES_SHERRY_ALONE 8
#define SYSMES_KEY_DISCARD 9
#define SYSMES_UNLOCKED 10
#define SYSMES_LOCKED_INSIDE 11
#define SYSMES_LOCKED_SPADE 0x0c
#define DOOR_KEY_LOCK 0x80
#define DOOR_KEY_FLG 0x3f
#define DOOR_KEY_UNLOCK 0xfe
#define DOOR_KEY_INSIDE 0xff
#define ST_TYPE_PICKUP 2
#define ST_TYPE_ITEMBOX 1
#define ST_TYPE_MENU 0
#define ST_SLOT_SPECIAL 10
#define SYSMES_DESK_LOCKED 2
#define SYSMES_DESK_USE_ITEM 3
#define SYSMES_NOTHING_MORE 4
#define DOORDEMO_WINDOWS 7
#define SYSMES_TYPEWRITER 0
#define SYSMES_TYPEWRITER_RIBBON 1

#define U_ATARI(pG) (((short *)&(pG)->F_atari)[1])

long Mess_set(ulong Pos_xy, ushort Attr, ulong Mess_no, ulong Stop_data);
void Key_lost(void);
void Save_entrance(void);
void Item_box_entrance(void);
void Hikidashi_entrance(void);
ulong Nothing(void *pAot);
ulong Sce_Door(void *pAot);
ulong Sce_Item(SCE_ITEM_DATA *pAot);
ulong Sce_Normal(void *pAot);
ulong Sce_Message(void *pAot);
ulong Sce_Event(void *pAot);
ulong Sce_Flg_chg(void *pAot);
ulong Sce_Water(void *pAot);
ulong Sce_Move(void *pAot);
ulong Sce_Save(void *pAot);
ulong Sce_Itembox(void *pAot);
ulong Sce_Damage(void *pAot);
ulong Sce_Status(void *pAot);
ulong Sce_Hikidashi(void *pAot);
ulong Sce_Windows(void *pAot);

SCE_AOT *pCAot;
ulong Old_Fatari;
ulong Old_Uatari;
long Key_work_11CAC;
short At_Dir_spd;
short At_Spd_add;
OBJ_MODEL_WORK *At_pOwork;
long Key_work2;
SCE_ITEM_DATA *pItem_dat;
void *pAot_bak;
uchar D_sce_at_11CC4[4];

ulong Sce_at_check(ENEMY_WORK *pEm, ulong attribute, ulong auto_flg) {
  SVECTOR Svec;
  VECTOR Vec;
  ulong j;
  ulong Hit_flg;
  ulong i;
  ulong D0;
  short Work[10];
  SCE_AOT *pAot;
  short Dir;

  Svec.vx = 620;
  Svec.vz = 0;
  Rot_vector(pEm->Cdir_y, &Svec, &Svec);
  Vec.vx = Svec.vx + pEm->Pos_x;
  Vec.vz = Svec.vz + pEm->Pos_z;
  G.pEm = pEm;
  i = 0;
  j = 0;
  D0 = G.nSce_aot;
  while (i < D0) {
    pCAot = pAot = (SCE_AOT *)G.Sce_aot[j];
    j++;
    if (!pAot) {
      continue;
    }
    i++;
    Old_Fatari = G.F_atari;
    Old_Uatari = U_ATARI(&G);
    if (!(pAot->Type & attribute)) {
      continue;
    }
    if ((pAot->Type & SAT_ACTION) != auto_flg) {
      continue;
    }
    if (!(pAot->nFloor & SAT_FLOOR_ANY) && pEm->nFloor != pAot->nFloor) {
      continue;
    }
    if (pAot->Super & SAT_SUPER_ON) {
      if (pAot->Super & SAT_SUPER_ENEMY) {
        Work[0] = G.pEnemy[pAot->Super & 0x3f]->Pos_x;
        Work[1] = G.pEnemy[pAot->Super & 0x3f]->Pos_z;
      } else {
        Work[0] = G.Ob_model[pAot->Super & 0x3f].M.t[0];
        Work[1] = G.Ob_model[pAot->Super & 0x3f].M.t[2];
      }
    } else {
      *(ulong *)Work = 0;
    }
    if (pAot->Type & SAT_4P) {
      Work[2] = Work[0] + (short)Get_le16(&pAot->X);
      Work[3] = Work[1] + (short)Get_le16(&pAot->Z);
      Work[4] = Work[0] + (short)Get_le16(&pAot->W);
      Work[5] = Work[1] + (short)Get_le16(&pAot->D);
      Work[6] = Work[0] + (short)Get_le16(&pAot->Data[0]);
      Work[7] = Work[1] + (short)Get_le16(&pAot->Data[1]);
      Work[8] = Work[0] + (short)Get_le16(&pAot->Data[2]);
      Work[9] = Work[1] + (short)Get_le16(&pAot->Data[3]);
    } else {
      Work[2] = Work[0] + (short)Get_le16(&pAot->X);
      Work[3] = Work[1] + (short)Get_le16(&pAot->Z);
      Work[4] = Swap16(pAot->W);
      Work[5] = Swap16(pAot->D);
    }
    if (pAot->Type & SAT_UNDER) {
      if (pAot->Type & SAT_4P) {
        Hit_flg = Hit_ck_point4((VECTOR *)&pEm->Pos_x, (VCUT *)Work);
      } else {
        Hit_flg = Hit_ck_box((VECTOR *)&pEm->Pos_x, (BOX *)&Work[2]);
      }
      if (Hit_flg) {
        U_ATARI(&G) = j - 1;
        goto hit;
      }
    }
    if (!(pAot->Type & SAT_FRONT)) {
      continue;
    }
    if (pAot->Type & SAT_4P) {
      Hit_flg = Hit_ck_point4(&Vec, (VCUT *)Work);
    } else {
      Hit_flg = Hit_ck_box(&Vec, (BOX *)&Work[2]);
    }
    if (G.Stage_no == 0 && G.Room_no == 10 && G.Cut_no == 10 && pAot->Id == 6) {
      Dir = pEm->Cdir_y;
      if (Dir < 0) {
        Dir = -Dir;
        Dir &= 0xfff;
        if (Dir > 1500) {
          Hit_flg = 0;
        }
      } else {
        Dir &= 0xfff;
        if (Dir < 0xa24) {
          Hit_flg = 0;
        }
      }
    }
    if (!Hit_flg) {
      continue;
    }
    G.F_atari = j - 1;
  hit:
    if (auto_flg) {
      if (!pAot->Id) {
        continue;
      }
      if (!Fade_status(0) && Fade_disp_cnt) {
        continue;
      }
      D_sce_at_10B2C = 0;
      pEm->At_sce_no = j - 1;
      if (pAot->Type & SAT_4P) {
        return Sce_at_jump_tbl[pAot->Id](&pAot->Data[4]);
      }
      return Sce_at_jump_tbl[pAot->Id](pAot->Data);
    }
    pEm->At_sce_no = j - 1;
    if (pAot->Type & SAT_4P) {
      Sce_at_jump_tbl[pAot->Id](&pAot->Data[4]);
    } else {
      Sce_at_jump_tbl[pAot->Id](pAot->Data);
    }
  }
  return 0;
}

ulong Nothing(void *pAot) {
  G.F_atari = Old_Fatari;
  U_ATARI(&G) = Old_Uatari;
  return 0;
}

ulong Sce_Door(void *pAot) {
  IN_DOOR_WORK *pDoor;
  GLOBAL *pG;
  ulong Key_type;
  long Key_work;
  ENEMY_WORK *pSpl;

  pDoor = (IN_DOOR_WORK *)pAot;
  pG = &G;
  if (PLAYER(&G)->pOn_om) {
    return 0;
  }
  if ((G.Status_flg & STAT_CLAIRE) && (G.Status_flg & STAT_SUB_PLAYER) && (G.pEnemy[1]->Be_flg & BE_ACTIVE) &&
      ((pSpl = G.pEnemy[1])->Move_flg & MOVEF_SEPARATED)) {
    DEBUG_PRINT("partner flag %x", pSpl->Move_flg);
    Mess_set(0, MESA_SYS, SYSMES_SHERRY_ALONE, 0xff000000);
    return 0;
  }
  if ((pDoor->Key_id & DOOR_KEY_LOCK) && !Flg_ck(pG->Key_flg, pDoor->Key_id & DOOR_KEY_FLG)) {
    Key_type = pDoor->Key_type;
    if (Key_type == DOOR_KEY_UNLOCK) {
      Mess_set(0, MESA_SYS, SYSMES_UNLOCKED, 0xff000000);
      Snd_se_stad(0x2260000, 0);
      goto unlock;
    }
    if (Key_type == DOOR_KEY_INSIDE) {
      Snd_se_stad(0x2160000, 0);
      Mess_set(0, MESA_SYS, SYSMES_LOCKED_INSIDE, 0xff000000);
      return 0;
    }
    Key_work = Search_item_id(Key_type);
    if (Key_work >= 0) {
      Moji.Mess_item = Key_type;
      Mess_set(0, MESA_SYS, SYSMES_ITEM_USED, 0xff000000);
      Snd_se_stad(0x2250000, 0);
      pG->Front_func = Key_lost;
      pG->Front_func_rtn = Key_work + 1;
    unlock:
      Flg_on(pG->Key_flg, pDoor->Key_id & DOOR_KEY_FLG);
    } else {
      Snd_se_stad(0x2160000, 0);
      Mess_set(0, MESA_SYS, Key_type - ITEM_SPADE_KEY + SYSMES_LOCKED_SPADE, 0xff000000);
    }
    return 0;
  }
  Game.Doordemo_flg = 1;
  G.pSce_aot_on = pAot;
  G.Stop_flg |= STOP_ALL;
  DEBUG_PRINT("door stage %d room %d cut %d", G.Stage_no, G.Room_no, G.Cut_no);
  if (Sce_skip_flg) {
    Sce_skip_flg &= 0x10;
  }
  return 0;
}

void Key_lost(void) {
  GLOBAL *pG;

  pG = &G;
  switch (pG->Front_func_rtn) {
  case 0:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      if (!(Moji.Mess_flg & MESSF_SEL_NO)) {
        pG->Item_work[Key_work_11CAC].Id = 0;
        pG->Item_work[Key_work_11CAC].Size = 0;
        Sort_item();
      } else {
        pG->Item_work[Key_work_11CAC].Num = 1;
      }
      pG->Front_func = 0;
    }
    break;
  default:
    Key_work_11CAC = pG->Front_func_rtn - 1;
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      if (!--pG->Item_work[Key_work_11CAC].Num) {
        Mess_set(0, MESA_SYS, SYSMES_KEY_DISCARD, 0xff000000);
        G.Stop_flg |= STOP_ALL;
      } else {
        pG->Front_func = 0;
      }
      pG->Front_func_rtn = 0;
    }
    break;
  }
}

ulong Sce_Item(SCE_ITEM_DATA *pAot) {
  SCE_AOT *p;

  p = pCAot;
  Moji.Mess_item = Get_le16(&pAot->Data0);
  G.Get_item_id = (uchar)Moji.Mess_item;
  G.pAot_data = pCAot;
  if (Us_flg && G.Get_item_id == ITEM_INK_RIBBON) {
    pAot->Data1 = Swap16(2);
    if (G.System_flg & SYS_EASY) {
      pAot->Data1 = Swap16(3);
    }
  }
  if (Hard_flg) {
    if (G.Get_item_id == 0x14) {
      if (pAot->Data1 == Swap16(15)) {
        pAot->Data1 = Swap16(10);
      } else {
        pAot->Data1 = Swap16(20);
      }
    }
    if (G.Get_item_id == 0x15) {
      pAot->Data1 = Swap16(5);
    }
    if (G.Get_item_id == 0x16) {
      pAot->Data1 = Swap16(6);
    }
    if (G.Get_item_id == 0x18) {
      pAot->Data1 = Swap16(4);
    }
    if (G.Get_item_id == 0x19) {
      pAot->Data1 = Swap16(4);
    }
    if (G.Get_item_id == 0x1a) {
      pAot->Data1 = Swap16(4);
    }
    if (G.Get_item_id == 0x1d) {
      pAot->Data1 = Swap16(12);
    }
  }
  if (pAot->Free & 1) {
    PLAYER(&G)->Routine_1 = PL_MV_PICKUP;
    PLAYER(&G)->Routine_2 = 0;
    return 1;
  }
  St.St_type = ST_TYPE_PICKUP;
  Game.Stop_bak = G.Stop_flg;
  G.Status_flg |= STAT_STATUS_SCREEN;
  Game.Doordemo_flg = 1;
  return 0;
}

ulong Sce_Normal(void *pAot) {
  return 0;
}

ulong Sce_Message(void *pAot) {
  Mess_set(0, Get_le16((ushort *)pAot + 1) + MESA_ROOM, Get_le16(pAot), Get_le16((ushort *)pAot + 2) << 16);
  return 0;
}

ulong Sce_Event(void *pAot) {
  if ((G.Stop_flg & STOP_SCE) == 0) {
    Event_exec(Get_le16(pAot), ((uchar *)pAot)[3]);
  }
  return 0;
}

ulong Sce_Flg_chg(void *pAot) {
  ulong *pFlg;

  pFlg = Flg_addr[Get_le16(pAot)] + ((Get_le16((ushort *)pAot + 1) & 0xff) >> 5);
  if (Get_le16((ushort *)pAot + 2)) {
    *pFlg |= 0x80000000 >> (Get_le16((ushort *)pAot + 1) & 0x1f);
  } else {
    *pFlg &= ~(0x80000000 >> (Get_le16((ushort *)pAot + 1) & 0x1f));
  }
  return 0;
}

ulong Sce_Water(void *pAot) {
  G.pEm->Water = (short)Get_le16(pAot);
  return 0;
}

ulong Sce_Move(void *pAot) {
  long *pPos;

  pPos = &G.pEm->Pos_x;
  pPos[0] += (short)Get_le16(pAot);
  pPos[1] += (short)Get_le16((ushort *)pAot + 1);
  pPos[2] += (short)Get_le16((ushort *)pAot + 2);
  G.pEm->Be_flg |= 0x20000;
  return 0;
}

ulong Sce_Save(void *pAot) {
  GLOBAL *pG;
  SCE_AOT *p;

  pG = &G;
  p = pCAot;
  pG->Back_func = Save_entrance;
  pG->Back_func_rtn = 0;
  pG->Save_area = Swap16(p->Data[0]);
  Game.Stop_bak = G.Stop_flg;
  G.Stop_flg |= STOP_ALL;
  return 0;
}

void Save_entrance(void) {
  GLOBAL *pG;

  pG = &G;
  switch (pG->Back_func_rtn) {
  case 0:
    if (Search_item_id(ITEM_INK_RIBBON) >= 0) {
      Mess_set(0, MESA_SYS, SYSMES_TYPEWRITER_RIBBON, 0xff000000);
      pG->Back_func_rtn = 1;
    } else {
      G.Stop_flg = Game.Stop_bak;
      Mess_set(0, MESA_SYS, SYSMES_TYPEWRITER, 0xff000000);
      pG->Back_func = 0;
      pG->Back_func_rtn = 0;
    }
    break;
  case 1:
    if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
      if (!(Moji.Mess_flg & MESSF_SEL_NO)) {
        Game.Doordemo_flg = 1;
        G.System_flg |= SYS_SAVE;
      } else {
        G.Stop_flg = Game.Stop_bak;
      }
      pG->Back_func = 0;
      pG->Back_func_rtn = 0;
    }
    break;
  }
}

ulong Sce_Itembox(void *pAot) {
  GLOBAL *pG;
  SCE_AOT *pAot2;

  pG = &G;
  pAot2 = pCAot;
  pG->Ibox_Futa_no = Swap16(pAot2->Data[0]);
  St.Itembox_tpage = Swap16(pAot2->Data[1]);
  pG->Back_func_rtn = 0;
  pG->Back_func = Item_box_entrance;
  return 0;
}

void Item_box_entrance(void) {
  GLOBAL *pG;

  pG = &G;
  switch (pG->Back_func_rtn) {
  case 0:
    At_Dir_spd = 1;
    At_Spd_add = 3;
    Game.Stop_bak = G.Stop_flg;
    G.Stop_flg |= (STOP_ALL & ~STOP_PLAYER);
    Snd_se_stad(0x2150000, 0);
    At_pOwork = &pG->Ob_model[pG->Ibox_Futa_no];
    pG->Back_func_rtn = 1;
  case 1:
    At_pOwork->Cdir_z -= At_Dir_spd;
    At_Dir_spd += At_Spd_add;
    if (At_pOwork->Cdir_z <= -400) {
      pG->Back_func_rtn = 2;
      At_Spd_add *= -1;
    }
    break;
  case 2:
    At_pOwork->Cdir_z -= At_Dir_spd;
    At_Dir_spd += At_Spd_add;
    if (At_Dir_spd > 0) {
      break;
    }
    St.St_type = ST_TYPE_ITEMBOX;
    G.Status_flg |= STAT_STATUS_SCREEN;
    Game.Doordemo_flg = 1;
    At_Dir_spd = 0;
    pG->Back_func_rtn = 3;
  case 3:
    if (++At_Dir_spd <= 4) {
      break;
    }
    At_pOwork->Cdir_z = 0;
    pG->Back_func_rtn = 0;
    pG->Back_func = 0;
    break;
  }
}

#define AOT_CX(p) (Swap16((p)->X) + Swap16((p)->W) / 2)
#define AOT_CZ(p) (Swap16((p)->Z) + Swap16((p)->D) / 2)

ulong Sce_Damage(void *pAot) {
  long Dir;

  if (!(G.pEm->Damage_cnt & DAMAGE_LOCK)) {
    if (G.pEm->Status_flg & ACT_DAMAGE_SKIP) {
      G.pEm->Status_flg &= ~ACT_DAMAGE_SKIP;
    } else {
      G.pEm->Damage_cnt |= DAMAGE_LOCK;
      G.pEm->Life -= Get_le16((ushort *)pAot + 1);
      if (G.pEm->Life < 0) {
        if (G.pEm->Routine_0 != RT_DIE) {
          G.pEm->Routine_0 = RT_DIE;
          G.pEm->Routine_1 = 0;
          G.pEm->Routine_2 = 0;
          G.pEm->Routine_3 = 0;
        }
      } else {
        G.pEm->Routine_0 = RT_DAMAGE;
        G.pEm->Routine_1 = Get_le16(pAot);
        G.pEm->Routine_2 = 0;
        G.pEm->Routine_3 = 0;
        DEBUG_PRINT("damage from %d %d to %d %d", AOT_CX(pCAot), AOT_CZ(pCAot), G.pEm->Pos_x, G.pEm->Pos_z);
        Dir = (short)Direction_ck(AOT_CX(pCAot), AOT_CZ(pCAot), G.pEm->Pos_x, G.pEm->Pos_z);
        Dir -= G.pEm->Cdir_y;
        G.pEm->Spd_x = 200;
        DEBUG_PRINT("dir %d, pos %d %d", Dir, G.pEm->Pos_x, G.pEm->Pos_z);
        Add_speedXZ(G.pEm, Dir);
        DEBUG_PRINT("moved to %d %d", G.pEm->Pos_x, G.pEm->Pos_z);
        Rumble_pulse(4, 0);
        Rumble_set(10, 150, 0);
      }
    }
  }
  return 1;
}

ulong Sce_Status(void *pAot) {
  Game.Stop_bak = G.Stop_flg;
  St.St_type = ST_TYPE_MENU;
  G.Status_flg |= STAT_STATUS_SCREEN;
  Game.Doordemo_flg = 1;
  return 0;
}

ulong Sce_Hikidashi(void *pAot) {
  GLOBAL *pG;
  ushort *pDat;
  SCE_ITEM_DATA *pI;
  ulong *pFlg;

  pG = &G;
  pDat = pAot;
  if (!pG->Front_func && !PLAYER(pG)->Damage_cnt && !(G.Status_flg & STAT_STATUS_SCREEN) &&
      !(G.Status_flg & STAT_STATUS_LOCK) && G.Next_cut_no == G.Cut_no) {
    if (G.Stage_no >= 4) {
      pFlg = pG->Item_flg2;
    } else {
      pFlg = pG->Item_flg;
    }
    if (!Flg_ck(pFlg, Swap16(((SCE_AOT *)pG->Sce_aot[Swap16(pDat[1])])->Data[2]))) {
      if (!Flg_ck(pG->Key_flg, Swap16(pDat[0]))) {
        if (Search_item_id(ITEM_SMALL_KEY) >= 0 || pG->Item_work[ST_SLOT_SPECIAL].Id == ITEM_LOCKPICK) {
          pG->pAot_data = pCAot;
          pG->Front_func_rtn = 1;
          pG->Front_func = Hikidashi_entrance;
        } else {
          Mess_set(0, MESA_SYS, SYSMES_DESK_LOCKED, 0xff000000);
        }
      } else {
        pG->pAot_data = pCAot;
        Snd_se_stad(0x2280000, 0);
        pI = (SCE_ITEM_DATA *)((SCE_AOT *)pG->Sce_aot[Swap16(pDat[1])])->Data;
        pG->Ob_model[pI->Om_no].Be_flg |= BE_ALWAYS_DRAW | BE_ACTIVE;
        Cut_change(Swap16(pDat[2]));
        Game.Stop_bak = G.Stop_flg;
        G.Stop_flg |= STOP_ALL;
        G.Status_flg |= STAT_STATUS_LOCK;
        pG->Cccut_next->Xz[0][0] = -32700;
        pG->Cccut_next->Xz[1][0] = -32700;
        pG->Cccut_next->Xz[2][0] = -32600;
        pG->Cccut_next->Xz[3][0] = -32600;
        pG->Cccut_next->Xz[0][1] = -32700;
        pG->Cccut_next->Xz[1][1] = -32600;
        pG->Cccut_next->Xz[2][1] = -32600;
        pG->Cccut_next->Xz[3][1] = -32700;
        pG->Front_func_rtn = 35;
        pG->Front_func = Hikidashi_entrance;
      }
    } else {
      Mess_set(0, MESA_SYS, SYSMES_NOTHING_MORE, 0xff000000);
    }
  }
  return 0;
}

void Hikidashi_entrance(void) {
  GLOBAL *pG;
  ushort *pDat;

  pG = &G;
  pDat = ((SCE_AOT *)pG->pAot_data)->Data;
  switch (pG->Front_func_rtn) {
  case 0:
    break;
  case 1:
    if (pG->Item_work[ST_SLOT_SPECIAL].Id == ITEM_LOCKPICK) {
      Moji.Mess_item = ITEM_LOCKPICK;
    } else {
      Key_work2 = Search_item_id(ITEM_SMALL_KEY);
      Moji.Mess_item = ITEM_SMALL_KEY;
    }
    Mess_set(0, MESA_SYS, SYSMES_DESK_USE_ITEM, 0xff000000);
    pG->Front_func_rtn = 2;
    break;
  case 2:
    if (Moji.Mess_flg & MESSF_ACTIVE) {
      break;
    }
    if (!(Moji.Mess_flg & MESSF_SEL_NO)) {
      Flg_on(pG->Key_flg, Swap16(pDat[0]));
      Snd_se_stad(0x2270000, 0);
      if (pG->Item_work[ST_SLOT_SPECIAL].Id == ITEM_LOCKPICK) {
        Moji.Mess_item = ITEM_LOCKPICK;
      } else {
        Moji.Mess_item = ITEM_SMALL_KEY;
        pG->Item_work[Key_work2].Num--;
        if (!pG->Item_work[Key_work2].Num) {
          pG->Item_work[Key_work2].Size = 0;
          pG->Item_work[Key_work2].Id = 0;
        }
        Sort_item();
      }
      Mess_set(0, MESA_SYS, SYSMES_ITEM_USED, 0xff000000);
    }
    pG->Front_func = 0;
    pG->Front_func_rtn = 0;
    break;
  case 4:
    if (G.Status_flg & STAT_STATUS_SCREEN) {
      break;
    }
    G.Status_flg &= ~STAT_CUT_LOCK;
    pG->Ob_model[pItem_dat->Om_no].Be_flg &= ~(BE_ALWAYS_DRAW | BE_ACTIVE);
    pG->Front_func = 0;
    pG->Front_func_rtn = 0;
    break;
  case 5:
    pAot_bak = pG->pAot_data;
    pItem_dat = (SCE_ITEM_DATA *)((SCE_AOT *)pG->Sce_aot[Swap16(pDat[1])])->Data;
    pG->pAot_data = pG->Sce_aot[Swap16(pDat[1])];
    St.St_type = ST_TYPE_PICKUP;
    G.Status_flg &= ~STAT_STATUS_LOCK;
    G.Status_flg |= STAT_STATUS_SCREEN;
    Game.Doordemo_flg = 1;
    Cut_change(pG->Cut_no_old);
    pG->Cut_no = pG->Cut_no_old;
    G.Status_flg |= STAT_CUT_LOCK;
    Moji.Mess_item = Swap16(pItem_dat->Data0);
    pG->Get_item_id = (uchar)Moji.Mess_item;
    pG->Front_func_rtn--;
    break;
  default:
    pG->Front_func_rtn--;
    break;
  }
}

ulong Sce_Windows(void *pAot) {
  DEBUG_PRINT("window %d %d", Swap16(((short *)pAot)[0]), Swap16(((short *)pAot)[1]));
  G.Window_no = (Swap16(((short *)pAot)[1]) << 4) + Swap16(((short *)pAot)[0]);
  DEBUG_PRINT("status %x", G.Status_flg);
  Game.Doordemo_flg = DOORDEMO_WINDOWS;
  return 0;
}

void Sce_at(void) {
  ENEMY_WORK **ppEw;
  ENEMY_WORK *pEw;
  ENEMY_WORK *pEw2;

  if (PLAYER(&G)->Life < 0) {
    return;
  }
  PLAYER(&G)->Water = 0;
  if (G.Status_flg & STAT_ACTION_TRG) {
    Sce_at_check(PLAYER(&G), SAT_PLAYER, SAT_ACTION);
  }
  Sce_at_check(PLAYER(&G), SAT_PLAYER, 0);
  for (ppEw = &G.pEnemy[2]; ppEw != G.ppEnemy_end; ppEw++) {
    pEw = *ppEw;
    if (pEw->Be_flg & BE_ACTIVE) {
      pEw->Water = 0;
      Sce_at_check(pEw, SAT_ENEMY, 0);
    }
  }
  pEw = (ENEMY_WORK *)G.Ob_model;
  pEw2 = (ENEMY_WORK *)&G.Ob_model[G.pRoom->nOmodel];
  while (pEw < pEw2) {
    if (pEw->Be_flg & BE_ACTIVE) {
      pEw->Water = 0;
      Sce_at_check(pEw, SAT_OBJECT, 0);
    }
    pEw = (ENEMY_WORK *)((OBJ_MODEL_WORK *)pEw + 1);
  }
  if (G.pEnemy[1]->Be_flg & BE_ACTIVE) {
    G.pEnemy[1]->Water = 0;
    Sce_at_check(G.pEnemy[1], SAT_PARTNER, 0);
  }
}

long Water_ck(long Pos_x, long Pos_z) {
  VECTOR Vec;
  ulong j;
  ulong i;
  ulong D0;
  SCE_AOT *pAot;
  short Work[10];

  Vec.vx = Pos_x;
  Vec.vy = 0;
  Vec.vz = Pos_z;
  i = 0;
  j = 0;
  D0 = G.nSce_aot;
  while (i < D0) {
    pAot = (SCE_AOT *)G.Sce_aot[j];
    j++;
    if (!pAot) {
      continue;
    }
    i++;
    if (pAot->Id != AOT_ID_WATER) {
      continue;
    }
    if (pAot->Type & SAT_4P) {
      Work[2] = Get_le16(&pAot->X);
      Work[3] = Get_le16(&pAot->Z);
      Work[4] = Get_le16(&pAot->W);
      Work[5] = Get_le16(&pAot->D);
      Work[6] = Get_le16(&pAot->Data[0]);
      Work[7] = Get_le16(&pAot->Data[1]);
      Work[8] = Get_le16(&pAot->Data[2]);
      Work[9] = Get_le16(&pAot->Data[3]);
      if (Hit_ck_point4(&Vec, (VCUT *)Work)) {
        return (short)Get_le16(&pAot->Data[4]);
      }
    } else {
      Work[2] = Get_le16(&pAot->X);
      Work[3] = Get_le16(&pAot->Z);
      Work[4] = Swap16(pAot->W);
      Work[5] = Swap16(pAot->D);
      if (Hit_ck_box(&Vec, (BOX *)&Work[2])) {
        return (short)Get_le16(&pAot->Data[0]);
      }
    }
  }
  return 0;
}

uchar Floor_check(long check_x, long check_z, ulong nfloor) {
  short *A0;
  ulong D0;
  ulong D1;
  VECTOR Vec;

  A0 = (short *)G.pRoom->pFloor;
  D0 = *A0++;
  A0 += D0 * 6;
  Vec.vx = check_x;
  Vec.vz = check_z;
  while (D0--) {
    A0 -= 6;
    D1 = A0[5];
    if (!(D1 & 0x80) && nfloor == (D1 & 0x7f) && Hit_ck_box(&Vec, (BOX *)A0)) {
      return A0[4];
    }
  }
  return 29;
}

ulong (*Sce_at_jump_tbl[16])(void *p) = {
  Nothing,     Sce_Door,     (ulong (*)(void *))Sce_Item, Sce_Normal, Sce_Message, Sce_Event,     Sce_Flg_chg, Sce_Water,
  Sce_Move,    Sce_Save,     Sce_Itembox, Sce_Damage, Sce_Status, Sce_Hikidashi, Sce_Windows, 0
};
