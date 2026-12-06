#include "sce.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_sub.h"
#include "libgte.h"
#include "main.h"
#include "om.h"
#include "player.h"
#include "sca.h"
#include "sub.h"

ulong While_main(SCE_TASK *pSce, uchar *pData, uchar Ofs);
void Calc_branch(ulong Exp, short *Ans, long Num);
void Cut_chg_main(ulong Cut_no);
void Member_set_branch(ENEMY_WORK *pEm, ulong Id, long Data);
long Load_member_branch(ENEMY_WORK *pW, ulong Member);
short *Load_member_addr_branch(ENEMY_WORK *pW, ulong Member);
long Mess_set(ulong Pos_xy, ushort Attr, ulong Mess_no, ulong Stop_data);

extern void *pDwork[];
long Sce_xa_timer;

#define SCE_CMP_EQ 0
#define SCE_CMP_GT 1
#define SCE_CMP_GE 2
#define SCE_CMP_LT 3
#define SCE_CMP_LE 4
#define SCE_CMP_NE 5
#define SCE_CMP_AND 6

#define SCE_CALC_ADD 0
#define SCE_CALC_SUB 1
#define SCE_CALC_MUL 2
#define SCE_CALC_DIV 3
#define SCE_CALC_MOD 4
#define SCE_CALC_OR 5
#define SCE_CALC_AND 6
#define SCE_CALC_XOR 7
#define SCE_CALC_NOT 8
#define SCE_CALC_SHL 9
#define SCE_CALC_SHR 10
#define SCE_CALC_SAR 11

#define AOT_ID_NOTHING 0
#define BE_OM_NO_SET 0x80000000

#define SCE_SUPER_NONE 0x00
#define SCE_SUPER_PLAYER 0x40
#define SCE_SUPER_ENEMY 0x80
#define SCE_SUPER_OBJECT 0xc0
#define SCE_SUPER_PART_FLG 0x80

/* Spd_x..Adspd_z, twelve shorts at SCE_TASK 0x158. */
#define SPD(p) ((short *)(p)->Spd_x)
#define SPD_X 0
#define SPD_Y 1
#define SPD_Z 2
#define DSPD_X 3
#define DSPD_Y 4
#define DSPD_Z 5
#define ASPD_X 6
#define ASPD_Y 7
#define ASPD_Z 8
#define ADSPD_X 9
#define ADSPD_Y 10
#define ADSPD_Z 11

#define MEMB_BE_FLG_LO 0
#define MEMB_BE_FLG_HI 1
#define MEMB_ROUTINE_0 2
#define MEMB_ROUTINE_1 3
#define MEMB_ROUTINE_2 4
#define MEMB_ROUTINE_3 5
#define MEMB_ID 6
#define MEMB_TYPE 7
#define MEMB_AT_OBJ_NO 8
#define MEMB_AT_SCE_NO 9
#define MEMB_ATTRIBUTE 10
#define MEMB_POS_X 11
#define MEMB_POS_Y 12
#define MEMB_POS_Z 13
#define MEMB_CDIR_X 14
#define MEMB_CDIR_Y 15
#define MEMB_CDIR_Z 16
#define MEMB_NFLOOR 17
#define MEMB_STATUS_FLG 18
#define MEMB_GROUND 19
#define MEMB_DEST_X 20
#define MEMB_DEST_Z 21
#define MEMB_SCE_FLG 22
#define MEMB_SCE_FREE0 23
#define MEMB_SCE_FREE1 24
#define MEMB_SCE_FREE2 25
#define MEMB_SCE_FREE3 26
#define MEMB_SPD_X_BYTE 27
#define MEMB_SPD_X 28
#define MEMB_SPD_Y 29
#define MEMB_SPD_Z 30
#define MEMB_HOKAN_FLG 31
#define MEMB_ATD_OFS_X 32
#define MEMB_ATD_OFS_Y 33
#define MEMB_ATD_OFS_Z 34
#define MEMB_ATD_AT_W 35
#define MEMB_ATD_AT_H 36
#define MEMB_ATD_AT_D 37
#define MEMB_PARTS0_POS_Y 38
#define MEMB_SCA_OLD_X 39
#define MEMB_SCA_OLD_Z 40
#define MEMB_FREE_0 41
#define MEMB_FREE_1 42
#define MEMB_DAMAGE_CNT 43

/* Flag arrays the script's Ck/Set opcodes index. */
ulong *Flg_addr[40] = {
  &G.System_flg, &G.Status_flg, &G.Stop_flg, G.Scenario_flg,
  G.Common_flg, G.Room_flg, G.Enemy_flg, G.Enemy_flg2,
  G.Item_flg, G.Map_flg, G.Use_flg, (ulong *)&Moji.Mess_flg,
  (ulong *)&G.Room_enemy_flg, G.Pri_be_flg, &G.Pri_be_flg[4], &G.Pri_be_flg[8],
  &G.Pri_be_flg[12], &G.Pri_be_flg[16], &G.Pri_be_flg[20], &G.Pri_be_flg[24],
  &G.Pri_be_flg[28], &G.Pri_be_flg[32], &G.Pri_be_flg[36], &G.Pri_be_flg[40],
  &G.Pri_be_flg[44], &G.Pri_be_flg[48], &G.Pri_be_flg[52], &G.Pri_be_flg[56],
  &G.Pri_be_flg[60], G.Zapping_flg, &G.Rbj_set_flg, G.Key_flg,
  &G.Map_flg[5], &G.Map_flg[6], G.Item_flg2, &G.Map_o_flg,
  G.Item_rnd_flg, G.Item_rnd_flg2, G.Enemy_rnd_flg, G.Enemy_rnd_flg2
};

ulong Break_point(SCE_TASK *pSce) {
  pSce->Data++;
  return 1;
}

ulong Nop(SCE_TASK *pSce) {
  pSce->Data++;
  return 1;
}

ulong Evt_end(SCE_TASK *pSce) {
  ulong Sub_ctr;
  uchar *D0;
  ulong *D1;

  Sub_ctr = pSce->Sub_ctr;
  if (Sub_ctr != 0) {
    Sub_ctr--;
    D0 = pSce->Ret_addr[Sub_ctr];
    D1 = &pSce->Stack[Sub_ctr][pSce->Ifel_ctr[Sub_ctr] + 1];
    pSce->Data = D0;
    pSce->pS_SP = D1;
    pSce->Sub_ctr = Sub_ctr;
    return 1;
  }
  pSce->Status = 0;
  return 2;
}

ulong Evt_next(SCE_TASK *pSce) {
  pSce->Data++;
  return 2;
}

ulong Evt_chain(SCE_TASK *pSce) {
  Event_init(pSce, pSce->Data[3]);
  return 1;
}

ulong Evt_exec(SCE_TASK *pSce) {
  ulong Task_level;
  ulong Evt_no;

  Task_level = pSce->Data[1];
  Evt_no = pSce->Data[3];
  pSce->Data += 4;
  Event_exec(Task_level, Evt_no);
  return 1;
}

ulong Evt_kill(SCE_TASK *pSce) {
  DEBUG_PRINT("event kill %d", pSce->Data[1]);
  Sce.Sce_task[pSce->Data[1]].Status = 0;
  pSce->Data += 2;
  return 1;
}

ulong Ifel_ck(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;

  pSce->Data += 4;
  pData = pSce->Data;
  D0 = Get_le16(pData - 2);
  pSce->Ifel_ctr[pSce->Sub_ctr]++;
  *pSce->pS_SP++ = (ulong)(pData + D0);
  return 1;
}

ulong Else_ck(SCE_TASK *pSce) {
  pSce->pS_SP--;
  pSce->Data += Get_le16(pSce->Data + 2);
  pSce->Ifel_ctr[pSce->Sub_ctr]--;
  return 1;
}

ulong Endif(SCE_TASK *pSce) {
  pSce->pS_SP--;
  pSce->Data += 2;
  pSce->Ifel_ctr[pSce->Sub_ctr]--;
  return 1;
}

ulong Sleep(SCE_TASK *pSce) {
  ulong Sub_ctr;
  uchar *p;

  p = pSce->Data++;
  Sub_ctr = pSce->Sub_ctr;
  pSce->Lcnt[Sub_ctr][++pSce->Loop_ctr[Sub_ctr]] = (short)Get_le16(p + 2);
  return 1;
}

ulong Sleeping(SCE_TASK *pSce) {
  ulong Sub_ctr;

  Sub_ctr = pSce->Sub_ctr;
  if (--pSce->Lcnt[Sub_ctr][pSce->Loop_ctr[Sub_ctr]] == 0) {
    pSce->Data += 3;
    pSce->Loop_ctr[Sub_ctr]--;
  }
  return 2;
}

ulong Wsleep(SCE_TASK *pSce) {
  pSce->Loop_ctr[pSce->Sub_ctr]++;
  pSce->Data++;
  return 1;
}

ulong Wsleeping(SCE_TASK *pSce) {
  ulong D0;

  D0 = Room_id_get(1);
  if (D0 == 0xA0704) {
    if (!(G.Status_flg & STAT_XA_PLAY)) {
      if (Sce_xa_timer > -2) {
        G.Status_flg |= STAT_XA_PLAY;
        Sce_xa_timer--;
        if (Sce_xa_timer == -2) {
          Sce_xa_timer = 0xc3;
        }
      }
    } else if (Sce_xa_timer > 0) {
      if (--Sce_xa_timer == 0) {
        G.Status_flg &= ~STAT_XA_PLAY;
        Sce_xa_timer = -1;
      }
    }
  } else if (Sce_xa_timer != 0) {
    Sce_xa_timer = 0;
  }
  if (D0 == 0xE0704 || D0 == 0xB0704) {
    G.Status_flg &= ~STAT_XA_PLAY;
  }
  if (!(G.Status_flg & STAT_XA_PLAY) && !(Moji.Mess_flg & MESSF_ACTIVE)) {
    pSce->Data++;
    pSce->Loop_ctr[pSce->Sub_ctr]--;
  }
  return 2;
}

ulong For(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;
  ulong Loop_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  if (Get_le16(pData + 4)) {
    Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
    D0 = (short)Get_le16(pData + 2);
    pSce->Lcnt[Sub_ctr][Loop_ctr] = Get_le16(pData + 4);
    pData += 6;
    pSce->Data = pData;
    pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
    pSce->Lstack[Sub_ctr][Loop_ctr] = pData;
    pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  } else {
    D0 = (short)Get_le16(pData + 2);
    pSce->Data = pData + D0 + 6;
  }
  return 1;
}

ulong For2(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;
  ulong Loop_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  if (SCE_VAR(pData[5])) {
    Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
    D0 = (short)Get_le16(pData + 2);
    pSce->Lcnt[Sub_ctr][Loop_ctr] = SCE_VAR(pData[5]);
    pData += 6;
    pSce->Data = pData;
    pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
    pSce->Lstack[Sub_ctr][Loop_ctr] = pData;
    pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  } else {
    D0 = (short)Get_le16(pData + 2);
    pSce->Data = pData + D0 + 6;
  }
  return 1;
}

ulong Next(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;

  Sub_ctr = pSce->Sub_ctr;
  D0 = pSce->Loop_ctr[Sub_ctr];
  if (--pSce->Lcnt[Sub_ctr][D0]) {
    pSce->Data = pSce->Lstack[Sub_ctr][D0];
  } else {
    pSce->Data += 2;
    pSce->Loop_ctr[Sub_ctr]--;
  }
  return 1;
}

ulong While(SCE_TASK *pSce) {
  ulong D0;
  ulong Loop_ctr;
  ulong Sub_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
  D0 = (short)Get_le16(pData + 2);
  pSce->Lstack[Sub_ctr][Loop_ctr] = pData;
  pData += 4;
  pSce->Data = pData;
  pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
  pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  if (While_main(pSce, pData, pData[-3])) {
    return 1;
  }
  pSce->Data = pSce->Lbreak[Sub_ctr][Loop_ctr];
  pSce->Loop_ctr[Sub_ctr]--;
  return 1;
}

ulong Ewhile(SCE_TASK *pSce) {
  ulong Sub_ctr;

  Sub_ctr = pSce->Sub_ctr;
  pSce->Data = pSce->Lstack[Sub_ctr][pSce->Loop_ctr[Sub_ctr]];
  pSce->Loop_ctr[Sub_ctr]--;
  return 1;
}

ulong Do(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;
  ulong Loop_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
  D0 = (short)Get_le16(pData + 2);
  pData += 4;
  pSce->Data = pData;
  pSce->Lstack[Sub_ctr][Loop_ctr] = pData;
  pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
  pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  return 1;
}

ulong Edwhile(SCE_TASK *pSce) {
  ulong Sub_ctr;
  uchar *p;

  Sub_ctr = pSce->Sub_ctr;
  p = pSce->Data + 2;
  pSce->Data = p;
  if (While_main(pSce, p, p[-1])) {
    pSce->Data = pSce->Lstack[Sub_ctr][pSce->Loop_ctr[Sub_ctr]];
    return 1;
  }
  pSce->Loop_ctr[Sub_ctr]--;
  return 1;
}

ulong While_main(SCE_TASK *pSce, uchar *pData, uchar Ofs) {
  ulong D0;
  ulong D1;
  ulong D2;
  uchar *pCk_end;

  pCk_end = pData + Ofs;
  D0 = Sce_jmp_tbl[*pData](pSce);
  D1 = 0;
  pData = pSce->Data;
  while (pData != pCk_end) {
    D1 = (short)Get_le16(pData);
    pData += 2;
    pSce->Data = pData;
    D2 = Sce_jmp_tbl[*pData](pSce);
    pData = pSce->Data;
    if (D1) {
      D0 |= D2;
    } else {
      D0 &= D2;
    }
  }
  return D0;
}

ulong Switch(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  ulong D2;
  ulong Work_no;
  ulong Sub_ctr;
  ulong Loop_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  Work_no = pData[1];
  D0 = Get_le16(pData + 2);
  Loop_ctr = ++pSce->Loop_ctr[Sub_ctr];
  pData += 4;
  pSce->Lbreak[Sub_ctr][Loop_ctr] = pData + D0;
  pSce->Loop_if_class[Sub_ctr][Loop_ctr] = pSce->Ifel_ctr[Sub_ctr];
  D2 = SCE_VAR(Work_no);
  for (;;) {
    if (*pData == 0x15) {
      pData += 2;
      break;
    }
    if (*pData == 0x16) {
      pSce->Loop_ctr[Sub_ctr]--;
      pData += 2;
      break;
    }
    D0 = Get_le16(pData + 2);
    D1 = (short)Get_le16(pData + 4);
    pData += 6;
    if (D2 == D1) {
      break;
    }
    pData += D0;
  }
  pSce->Data = pData;
  return 1;
}

ulong Case(SCE_TASK *pSce) {
  pSce->Data += 6;
  return 1;
}

ulong Default(SCE_TASK *pSce) {
  pSce->Data += 2;
  return 1;
}

ulong Eswitch(SCE_TASK *pSce) {
  pSce->Loop_ctr[pSce->Sub_ctr]--;
  pSce->Data += 2;
  return 1;
}

ulong Goto(SCE_TASK *pSce) {
  long D0;
  long D1;
  long D2;
  ulong Sub_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  D0 = pData[1];
  D1 = pData[2];
  D2 = (short)Get_le16(pData + 4);
  pSce->Ifel_ctr[Sub_ctr] = D0;
  pSce->pS_SP = &pSce->Stack[Sub_ctr][D0 + 1];
  pSce->Loop_ctr[Sub_ctr] = D1;
  pSce->Data = pData + D2;
  return 1;
}

ulong Gosub(SCE_TASK *pSce) {
  ulong D0;
  ulong Sub_ctr;
  uchar *pData;

  pData = pSce->Data;
  Sub_ctr = pSce->Sub_ctr;
  D0 = pData[1];
  pData += 2;
  pSce->Ret_addr[Sub_ctr] = pData;
  Sub_ctr++;
  pSce->Ifel_ctr[Sub_ctr] = -1;
  pSce->Loop_ctr[Sub_ctr] = -1;
  pSce->pS_SP = pSce->Stack[Sub_ctr];
  pData = Sce.pCScd;
  pSce->Data = pData + Get_le16(&((ushort *)pData)[D0]);
  pSce->Sub_ctr = Sub_ctr;
  return 1;
}

ulong Return(SCE_TASK *pSce) {
  ulong Sub_ctr;

  pSce->Sub_ctr--;
  Sub_ctr = pSce->Sub_ctr;
  pSce->Data = pSce->Ret_addr[Sub_ctr];
  pSce->pS_SP = &pSce->Stack[Sub_ctr][pSce->Ifel_ctr[Sub_ctr] + 1];
  return 1;
}

ulong Break(SCE_TASK *pSce) {
  ulong Sub_ctr;
  ulong Loop_ctr;

  Sub_ctr = pSce->Sub_ctr;
  Loop_ctr = pSce->Loop_ctr[Sub_ctr];
  pSce->Data = pSce->Lbreak[Sub_ctr][Loop_ctr];
  pSce->Ifel_ctr[Sub_ctr] = pSce->Loop_if_class[Sub_ctr][Loop_ctr];
  pSce->Loop_ctr[Sub_ctr] = Loop_ctr - 1;
  return 1;
}

ulong Work_copy(SCE_TASK *pSce) {
  long D0;
  long D1;
  long D2;
  uchar *pData;

  pData = pSce->Data;
  D0 = pData[1];
  D1 = pData[2];
  D2 = pData[3];
  pData += 4;
  pSce->Data = pData;
  if (D2) {
    *(short *)(pData + D1) = (short)Swap16(SCE_VAR(D0));
  } else {
    pData[D1] = SCE_VAR(D0);
  }
  return 1;
}

ulong Rbj_reset(SCE_TASK *pSce) {
  Replace_rdt();
  Sce.Rbj_reset_flg = 1;
  pSce->Data++;
  return 1;
}

ulong Ck(SCE_TASK *pSce) {
  ulong D0;
  long D1;
  ulong *pFlg;
  ulong Flg;
  ulong Ret;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  pFlg = Flg_addr[D0] + ((D1 & 0xff) >> 5);
  if (pFlg == Flg_addr[11] || pFlg == Flg_addr[12]) {
    Flg = Get_le32(pFlg);
  } else {
    Flg = *pFlg;
  }
  Ret = ((Flg & (0x80000000U >> (D1 & 31))) != 0) ^ ((D1 >> 8) == 0);
  return Ret;
}

ulong Set(SCE_TASK *pSce) {
  long D0;
  long D1;
  long D2;
  long D3;
  ulong *pFlg;
  ulong Bit;

  Bit = 0x80000000;
  D0 = pSce->Data[1];
  D1 = pSce->Data[2];
  D2 = pSce->Data[3];
  pSce->Data += 4;
  pFlg = Flg_addr[D0] + (D1 >> 5);
  if (pFlg == Flg_addr[11] || pFlg == Flg_addr[12]) {
    D3 = D1 & 0x1f;
    switch (D2) {
    case 0:
      *pFlg &= Swap32(~(Bit >> D3));
      return 1;
    case 1:
      *pFlg |= Swap32(Bit >> D3);
      return 1;
    case 7:
      *pFlg ^= Swap32(Bit >> D3);
      return 1;
    }
  } else {
    D3 = D1 & 0x1f;
    switch (D2) {
    case 0:
      *pFlg &= ~(Bit >> D3);
      return 1;
    case 1:
      *pFlg |= Bit >> D3;
      return 1;
    case 7:
      *pFlg ^= Bit >> D3;
      return 1;
    }
  }
  return 1;
}

ulong Cmp(SCE_TASK *pSce) {
  ulong D0;
  long D1;
  long D2;

  D0 = Get_le16(pSce->Data + 2);
  D1 = (short)Get_le16(pSce->Data + 4);
  pSce->Data += 6;
  D2 = SCE_VAR(D0 & 0xff);
  switch (D0 >> 8) {
  case SCE_CMP_EQ:
    return D2 == D1;
  case SCE_CMP_GT:
    return D1 < D2;
  case SCE_CMP_GE:
    return !(D2 < D1);
  case SCE_CMP_LT:
    return D2 < D1;
  case SCE_CMP_LE:
    return !(D1 < D2);
  case SCE_CMP_NE:
    return D2 != D1;
  case SCE_CMP_AND:
    return (D2 & D1) != 0;
  }
  return 0;
}

ulong Save(SCE_TASK *pSce) {
  short *pVar;
  long D0;

  pVar = &SCE_VAR(pSce->Data[1]);
  D0 = (short)Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  *pVar = D0;
  return 1;
}

ulong Copy(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = pSce->Data[2];
  pSce->Data += 3;
  SCE_VAR(D0) = SCE_VAR(D1);
  return 1;
}

ulong Calc(SCE_TASK *pSce) {
  ulong D0;
  long D2;
  short *pVar;

  D0 = pSce->Data[2];
  pVar = &SCE_VAR(pSce->Data[3]);
  D2 = (short)Get_le16(pSce->Data + 4);
  pSce->Data += 6;
  Calc_branch(D0, pVar, D2);
  return 1;
}

ulong Calc2(SCE_TASK *pSce) {
  long D0;
  long D1;
  long D2;
  short *pVar;

  D0 = pSce->Data[1];
  D1 = pSce->Data[2];
  D2 = SCE_VAR(pSce->Data[3]);
  pVar = &SCE_VAR(D1);
  pSce->Data += 4;
  Calc_branch(D0, pVar, D2);
  return 1;
}

void Calc_branch(ulong Exp, short *Ans, long Num) {
  switch (Exp) {
  case SCE_CALC_ADD:
    *Ans += (short)Num;
    return;
  case SCE_CALC_SUB:
    *Ans -= (short)Num;
    return;
  case SCE_CALC_MUL:
    *Ans *= (short)Num;
    return;
  case SCE_CALC_DIV:
    *Ans /= (short)Num;
    return;
  case SCE_CALC_MOD:
    *Ans %= (short)Num;
    return;
  case SCE_CALC_OR:
    *Ans |= (short)Num;
    return;
  case SCE_CALC_AND:
    *Ans &= (short)Num;
    return;
  case SCE_CALC_XOR:
    *Ans ^= (short)Num;
    return;
  case SCE_CALC_NOT:
    *Ans = ~*Ans;
    return;
  case SCE_CALC_SHL:
    *(ushort *)Ans <<= Num;
    return;
  case SCE_CALC_SHR:
    *(ushort *)Ans >>= Num;
    return;
  case SCE_CALC_SAR:
    *Ans >>= Num;
    return;
  }
}

ulong Sce_rnd(SCE_TASK *pSce) {
  pSce->Data++;
  Sce_rnd_set();
  return 1;
}

ulong Cut_chg(SCE_TASK *pSce) {
  ulong D0;

  G.Status_flg |= STAT_CUT_LOCK;
  D0 = pSce->Data[1];
  DEBUG_PRINT("cut change %x, status %x", D0, G.Status_flg);
  Cut_chg_main(D0 & 0x7f);
  G.Status_flg |= STAT_CUT_CHANGED;
  if (D0 & 0x80) {
    Main.Bg_chg_flg = 0;
  }
  pSce->Data += 2;
  return 1;
}

ulong Cut_old(SCE_TASK *pSce) {
  Cut_chg_main(Sce.Cut_old);
  G.Status_flg |= STAT_CUT_CHANGED;
  G.Status_flg &= ~STAT_CUT_LOCK;
  pSce->Data++;
  return 1;
}

void Cut_chg_main(ulong Cut_no) {
  Sce.Cut_old = G.Cut_no;
  G.Cut_no = Cut_no;
  Main.Bg_chg_flg = 1;
  DEBUG_PRINT("cut status %x", G.Status_flg);
  Cut_change(Cut_no);
}

ulong Cut_auto(SCE_TASK *pSce) {
  if (pSce->Data[1] == 1) {
    G.Status_flg &= ~STAT_CUT_LOCK;
  } else {
    G.Status_flg |= STAT_CUT_LOCK;
  }
  pSce->Data += 2;
  return 1;
}

ulong Cut_replace(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  VCUT *pCcut;

  pCcut = G.pRoom->pVcut;
  D0 = pSce->Data[1];
  D1 = pSce->Data[2];
  while (pCcut->Fcut != 0xff) {
    if (pCcut->Fcut == D0) {
      pCcut->Fcut = D1;
    } else if (pCcut->Fcut == D1) {
      pCcut->Fcut = D0;
    }
    if (pCcut->Tcut == D0) {
      pCcut->Tcut = D1;
    } else if (pCcut->Tcut == D1) {
      pCcut->Tcut = D0;
    }
    pCcut++;
  }
  if (G.Cccut_next->Fcut == D0) {
    Cut_change(D1);
  }
  pSce->Data += 3;
  return 1;
}

ulong Cut_be_set(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  VCUT *pCcut;

  pCcut = G.pRoom->pVcut;
  D0 = pSce->Data[1];
  while (pCcut->Fcut != D0) {
    pCcut++;
  }
  D0 = pSce->Data[2];
  D1 = pSce->Data[3];
  pCcut += D0;
  pCcut->Be_flg = D1;
  pSce->Data += 4;
  return 1;
}

ulong Message_on(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  ulong D2;

  D0 = pSce->Data[2];
  D1 = pSce->Data[3];
  D2 = Get_le16(pSce->Data + 4);
  pSce->Data += 6;
  Mess_set(0, D1 + MESA_ROOM, D0, D2 << 16);
  G.Stop_flg |= D2 << 16;
  return 1;
}

ulong Aot_set(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  if (G.Sce_aot[D0] == 0) {
    G.nSce_aot++;
  }
  G.Sce_aot[D0] = pSce->Data + 2;
  pSce->Data += 20;
  return 1;
}

ulong Aot_set_4p(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  if (G.Sce_aot[D0] == 0) {
    G.nSce_aot++;
  }
  G.Sce_aot[D0] = pSce->Data + 2;
  pSce->Data[3] |= SAT_4P;
  pSce->Data += 28;
  return 1;
}

ulong Door_aot_set(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  if (G.Sce_aot[D0] == 0) {
    G.nSce_aot++;
  }
  G.Sce_aot[D0] = pSce->Data + 2;
  pSce->Data += 32;
  return 1;
}

ulong Door_aot_set_4p(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  if (G.Sce_aot[D0] == 0) {
    G.nSce_aot++;
  }
  G.Sce_aot[D0] = pSce->Data + 2;
  pSce->Data[3] |= SAT_4P;
  pSce->Data += 40;
  return 1;
}

ulong Item_aot_set(SCE_TASK *pSce) {
  ulong D0;
  ulong Flg_no;
  ulong Om_no;
  ulong *A0;
  uchar *pData;
  GLOBAL *pG;

  pG = &G;
  pData = pSce->Data;
  Flg_no = Get_le16(pData + 18);
  Om_no = pData[20];
  pG->Ob_model[Om_no].Free0 = 3;
  pSce->Data = pData + 22;
  D0 = pData[1];
  if (!pG->Sce_aot[D0]) {
    pG->nSce_aot++;
  }
  pG->Sce_aot[D0] = pData + 2;
  if (G.Stage_no >= 4) {
    A0 = Flg_addr[34];
  } else {
    A0 = Flg_addr[8];
  }
  if (Flg_ck(A0, Flg_no)) {
    pG->Sce_aot[D0][0] = AOT_ID_NOTHING;
    if (Om_no < 32) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
      pG->Ob_model[Om_no].Kira_type = 0;
    }
  } else if (Om_no < 32) {
    D0 = pData[21];
    pG->Ob_model[Om_no].Kira_type = D0;
    if (D0 & 2) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
    }
  }
  return 1;
}

ulong Item_aot_rnd_set(SCE_TASK *pSce) {
  ulong D0;
  ulong Flg_no;
  ulong Om_no;
  ulong *A0;
  ulong *A1;
  uchar *pData;
  GLOBAL *pG;
  ulong Rate;

  pG = &G;
  pData = pSce->Data;
  Flg_no = Get_le16(pData + 18);
  Om_no = pData[20];
  pG->Ob_model[Om_no].Free0 = 3;
  pSce->Data = pData + 24;
  D0 = pData[1];
  if (!pG->Sce_aot[D0]) {
    pG->nSce_aot++;
  }
  pG->Sce_aot[D0] = pData + 2;
  if (G.Stage_no >= 4) {
    A0 = Flg_addr[34];
    A1 = Flg_addr[37];
  } else {
    A0 = Flg_addr[8];
    A1 = Flg_addr[36];
  }
  if (!Flg_ck(pG->Map_flg, Sce_room_flg_no(pG->Stage_no, pG->Room_no))) {
    Rate = pData[22];
    if ((Rnd() * 100) / 256 < Rate) {
      Flg_on(A1, Flg_no);
    } else {
      Flg_on(A0, Flg_no);
    }
  }
  if (Flg_ck(A0, Flg_no)) {
    pG->Sce_aot[D0][0] = AOT_ID_NOTHING;
    if (Om_no < 32) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
      pG->Ob_model[Om_no].Kira_type = 0;
    }
  } else if (Om_no < 32) {
    D0 = pData[21];
    pG->Ob_model[Om_no].Kira_type = D0;
    if (D0 & 2) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
    }
  }
  return 1;
}

ulong Item_aot_set_4p(SCE_TASK *pSce) {
  ulong D0;
  ulong Flg_no;
  ulong Om_no;
  ulong *A0;
  uchar *pData;
  GLOBAL *pG;

  pG = &G;
  pData = pSce->Data;
  pData[3] |= SAT_4P;
  Flg_no = Get_le16(pData + 26);
  Om_no = pData[28];
  pG->Ob_model[Om_no].Free0 = 3;
  pSce->Data = pData + 30;
  D0 = pData[1];
  if (!pG->Sce_aot[D0]) {
    pG->nSce_aot++;
  }
  pG->Sce_aot[D0] = pData + 2;
  if (G.Stage_no >= 4) {
    A0 = Flg_addr[34];
  } else {
    A0 = Flg_addr[8];
  }
  if (Flg_ck(A0, Flg_no)) {
    pG->Sce_aot[D0][0] = AOT_ID_NOTHING;
    if (Om_no < 32) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
      pG->Ob_model[Om_no].Kira_type = 0;
    }
  } else if (Om_no < 32) {
    D0 = pData[29];
    pG->Ob_model[Om_no].Kira_type = D0;
    if (D0 & 2) {
      pG->Ob_model[Om_no].Be_flg = BE_OM_NO_SET;
    }
  }
  return 1;
}

ulong Aot_reset(SCE_TASK *pSce) {
  ulong D0;
  char *pData;
  uchar *pAot;
  short *pPos;
  long Z;
  long W;

  pData = (char *)pSce->Data;
  pAot = G.Sce_aot[pData[1]];
  if (pAot) {
    D0 = pAot[1];
    pAot[0] = pData[2];
    pAot[1] = (D0 & SAT_4P) | pData[3];
    if (D0 & SAT_4P) {
      pPos = (short *)(pAot + 0x14);
    } else {
      pPos = (short *)(pAot + 0xc);
    }
    D0 = (short)Get_le16(pData + 4);
    Z = (short)Get_le16(pData + 6);
    W = (short)Get_le16(pData + 8);
    pPos[0] = (short)Swap16(D0);
    pPos[1] = (short)Swap16(Z);
    pPos[2] = (short)Swap16(W);
  }
  pSce->Data = (uchar *)pData + 10;
  return 1;
}

ulong Aot_on(SCE_TASK *pSce) {
  uchar *pAot;
  uchar *pD;
  ulong Type;

  DEBUG_PRINT("aot on %d", pSce->Data[1]);
  pCAot = (SCE_AOT *)(pAot = G.Sce_aot[pSce->Data[1]]);
  Type = pAot[1];
  if (Type & SAT_4P) {
    pD = pAot + 0x14;
  } else {
    pD = pAot + 0xc;
  }
  (*Sce_at_jump_tbl[pAot[0]])(pD);
  pSce->Data += 2;
  return 1;
}

ulong Obj_model_set(SCE_TASK *pSce) {
  OBJ_MODEL_WORK *A0;
  GLOBAL *pG;
  ulong D0;
  long D1;
  uchar *pData;
  long S0;
  long S1;
  long S2;
  long S3;
  CC_PARTS_WORK *pCcp;
  void *pTmd;

  pG = &G;
  pData = pSce->Data;
  D0 = pData[1];
  A0 = &pG->Ob_model[D0];
  S0 = pData[2];
  S1 = pData[6];
  S2 = Get_le16(pData + 8);
  if (S0 != 0 || A0->Free0 != 3) {
    A0->Free0 = S0;
  }
  A0->nFloor = S1;
  A0->Type = (uchar)S2;
  D1 = pData[7];
  if (A0->Be_flg) {
    A0->Be_flg = 0;
  } else {
    A0->Be_flg = (short)Get_le16(pData + 10) | 1;
  }
  if (G.pObj_work_end < A0 + 1) {
    G.pObj_work_end = A0 + 1;
  }
  S0 = (short)Get_le16(pData + 12);
  S1 = (short)Get_le16(pData + 14);
  S2 = (short)Get_le16(pData + 16);
  S3 = (short)Get_le16(pData + 18);
  A0->Attribute = S0;
  A0->M.t[0] = S1;
  A0->M.t[1] = S2;
  A0->M.t[2] = S3;
  if (((G.Stage_no + 1) << 8 | (uchar)G.Room_no) == 0x303 && D0 < 4) {
    A0->M.t[0] -= 40;
  }
  if (S0 & 0x20) {
    A0->Be_flg &= ~BE_ACTIVE;
  }
  S0 = (short)Get_le16(pData + 20);
  S1 = (short)Get_le16(pData + 22);
  S2 = (short)Get_le16(pData + 24);
  A0->Cdir_x = S0;
  A0->Cdir_y = S1;
  A0->Cdir_z = S2;
  S0 = (short)Get_le16(pData + 26);
  S1 = (short)Get_le16(pData + 28);
  S2 = (short)Get_le16(pData + 30);
  A0->Atd_ofs_x = S0;
  A0->Atd_ofs_y = S1;
  A0->Atd_ofs_z = S2;
  S0 = (short)Get_le16(pData + 32);
  S1 = (short)Get_le16(pData + 34);
  S2 = (short)Get_le16(pData + 36);
  A0->Atd_w = S0;
  A0->Atd_h = S1;
  A0->Atd_d = S2;
  A0->Parts.Be_flg = 1;
  switch (D1 & 0xc0) {
  case SCE_SUPER_NONE:
    A0->pSuper = &GsIDMATRIX;
    break;
  case SCE_SUPER_PLAYER:
    A0->pSuper = &pG->Player_M;
    break;
  case SCE_SUPER_ENEMY:
    A0->pSuper = (MATRIX *)pG->pEnemy[D1 & ~0xc0]->M;
    break;
  case SCE_SUPER_OBJECT:
    A0->pSuper = &pG->Ob_model[D1 & ~0xc0].Workm;
    break;
  }
  pTmd = (void *)pG->pRoom->pOmodel[D0].pTmd;
  if (pTmd != pG->pRoom) {
    Om_init(D0, (ulong)pTmd);
  } else {
    A0->Be_flg = 0;
  }
  RotMatrix((SVECTOR *)&A0->Cdir_x, &A0->M);
  CompM(A0->pSuper, &A0->M, &A0->Workm);
  S0 = pData[3];
  S1 = pData[4];
  S2 = pData[5];
  if (S0 & 0xc0) {
    pCcp = &Cc_work.Cc_parts[Cc_work.Ccol_no];
    pCcp->Cc_ctr = S0;
    pCcp->Cc_wait = S1;
    pCcp->Cc_num = S2;
    pCcp->Cc_cnt = 0;
    pCcp->pOm = A0;
    Cc_work.Ccol_no++;
  }
  Oma_set_ofs(A0);
  pSce->Data = pData + 38;
  return 1;
}

ulong Super_set(SCE_TASK *pSce) {
  long D0;
  ulong D1;
  ENEMY_WORK *A0;
  ENEMY_WORK *A1;
  uchar *pData;
  GLOBAL *pG;
  long S0;
  long S1;
  long S2;

  pG = &G;
  pData = pSce->Data;
  D0 = pData[2];
  D1 = pData[3];
  A0 = pSce->pWork;
  switch (D0 & 0xc0) {
  case SCE_SUPER_NONE:
    A0->pSuper = &GsIDMATRIX;
    break;
  case SCE_SUPER_PLAYER:
    if (D1 & SCE_SUPER_PART_FLG) {
      A1 = (ENEMY_WORK *)&pG->Player_Be_flg;
      A0->pSuper = &A1->pSin_parts_ptr[D1 & 0x7f].Workm;
    } else {
      A0->pSuper = &pG->Player_M;
    }
    break;
  case SCE_SUPER_ENEMY:
    if (D1 & SCE_SUPER_PART_FLG) {
      A1 = pG->pEnemy[D0 - SCE_SUPER_ENEMY];
      A0->pSuper = &A1->pSin_parts_ptr[D1 & 0x7f].Workm;
    } else {
      A0->pSuper = pG->pEnemy[D0 - SCE_SUPER_ENEMY]->M;
    }
    break;
  case SCE_SUPER_OBJECT:
    A0->pSuper = &pG->Ob_model[D0 - SCE_SUPER_OBJECT].Workm;
    break;
  }
  S0 = (short)Get_le16(pData + 4);
  S1 = (short)Get_le16(pData + 6);
  S2 = (short)Get_le16(pData + 8);
  A0->Pos_x = S0;
  A0->Pos_y = S1;
  A0->Pos_z = S2;
  S0 = (short)Get_le16(pData + 10);
  S1 = (short)Get_le16(pData + 12);
  S2 = (short)Get_le16(pData + 14);
  A0->Cdir_x = S0;
  A0->Cdir_y = S1;
  A0->Cdir_z = S2;
  pSce->Data = pData + 16;
  return 1;
}

ulong Super_on(SCE_TASK *pSce) {
  long D0;
  ulong D1;
  long S0;
  long S1;
  long S2;
  ENEMY_WORK *A0;
  uchar *pData;
  MATRIX *pMat;
  MATRIX Workm;
  MATRIX Workm2;
  SVECTOR Svec;
  SVECTOR Svec2;

  pData = pSce->Data;
  D0 = pData[2];
  D1 = pData[3];
  switch (D0 & 0xc0) {
  case SCE_SUPER_NONE:
    pMat = &GsIDMATRIX;
    break;
  case SCE_SUPER_PLAYER:
    if (D1 & SCE_SUPER_PART_FLG) {
      A0 = (ENEMY_WORK *)&G.Player_Be_flg;
      pMat = &A0->pSin_parts_ptr[D1 & 0x7f].Workm;
    } else {
      pMat = &G.Player_M;
    }
    break;
  case SCE_SUPER_ENEMY:
    if (D1 & SCE_SUPER_PART_FLG) {
      A0 = G.pEnemy[D0 - SCE_SUPER_ENEMY];
      pMat = &A0->pSin_parts_ptr[D1 & 0x7f].Workm;
    } else {
      pMat = (MATRIX *)G.pEnemy[D0 - SCE_SUPER_ENEMY]->M;
    }
    break;
  case SCE_SUPER_OBJECT:
    pMat = &G.Ob_model[D0 - SCE_SUPER_OBJECT].Workm;
    break;
  }
  S0 = (short)Get_le16(pData + 4);
  S1 = (short)Get_le16(pData + 6);
  S2 = (short)Get_le16(pData + 8);
  Workm.t[0] = S0;
  Workm.t[1] = S1;
  Workm.t[2] = S2;
  S0 = (short)Get_le16(pData + 10);
  S1 = (short)Get_le16(pData + 12);
  S2 = (short)Get_le16(pData + 14);
  Svec.vx = S0;
  Svec.vy = S1;
  Svec.vz = S2;
  RotMatrix(&Svec, &Workm);
  CompM(pMat, &Workm, &Workm2);
  A0 = pSce->pWork;
  A0->Pos_x = Workm2.t[0];
  A0->Pos_y = Workm2.t[1];
  A0->Pos_z = Workm2.t[2];
  Svec.vx = 1000;
  Svec.vy = 0;
  Svec.vz = 0;
  ApplyMatrixSV(&Workm2, &Svec, &Svec2);
  Bow_3D(&Svec2, &Svec);
  A0->Cdir_x = Svec.vx;
  A0->Cdir_y = Svec.vy;
  A0->Cdir_z = Svec.vz + 0x400;
  pSce->Data = pData + 16;
  return 1;
}

ulong Super_reset(SCE_TASK *pSce) {
  ENEMY_WORK *A0;
  uchar *pData;
  long S0;
  long S1;
  long S2;

  pData = pSce->Data;
  A0 = pSce->pWork;
  A0->pSuper = &GsIDMATRIX;
  A0->Pos_x = A0->Workm.t[0];
  A0->Pos_y = A0->Workm.t[1];
  A0->Pos_z = A0->Workm.t[2];
  S0 = (short)Get_le16(pData + 2);
  S1 = (short)Get_le16(pData + 4);
  S2 = (short)Get_le16(pData + 6);
  A0->Cdir_x = S0;
  A0->Cdir_y = S1;
  A0->Cdir_z = S2;
  pSce->Data = pData + 8;
  return 1;
}

ulong Work_set(SCE_TASK *pSce) {
  long D0;
  long D1;
  long *pClr;

  pClr = (long *)pSce->Spd_x;
  pClr[0] = 0;
  pClr[1] = 0;
  pClr[2] = 0;
  pClr[3] = 0;
  pClr[4] = 0;
  pClr[5] = 0;
  D0 = pSce->Data[1];
  D1 = ((char *)pSce->Data)[2];
  pSce->Data += 3;
  switch (D0) {
  case SCE_WK_PLAYER:
    pSce->pWork = G.pEnemy[0];
    break;
  case SCE_WK_PARTNER:
    pSce->pWork = G.pEnemy[1];
    break;
  case SCE_WK_ENEMY:
    pSce->pWork = G.pEnemy[D1 + 2];
    break;
  case SCE_WK_OBJECT:
    pSce->pWork = (ENEMY_WORK *)&G.Ob_model[D1];
    break;
  case SCE_WK_DOOR:
    pSce->pWork = (ENEMY_WORK *)pDwork[D1];
    break;
  }
  return 1;
}

ulong Parts_set(SCE_TASK *pSce) {
  long D0;
  long D1;
  ulong D2;
  PARTS_W *pP;
  char *pData;

  pData = (char *)pSce->Data;
  D0 = pData[2];
  D1 = pData[3];
  D2 = Get_le16(pData + 4);
  pP = &pSce->pWork->pSin_parts_ptr[D0];
  switch (D1) {
  case 2:
    pP->Be_flg = (pP->Be_flg & 0xffff0000) | (ushort)D2;
    break;
  case 3:
    pP->Be_flg = (pP->Be_flg & 0xffff) | (D2 << 16);
    break;
  case 0:
    pP->Poly_rgb = (pP->Poly_rgb & 0xffff0000) | D2;
    break;
  case 1:
    pP->Poly_rgb = (pP->Poly_rgb & 0xffff) | (D2 << 16);
    break;
  case 4:
    pP->Cdir_x = D2;
    break;
  case 5:
    pP->Cdir_y = D2;
    break;
  case 6:
    pP->Cdir_z = D2;
    break;
  }
  if (((G.Stage_no + 1) << 8 | (uchar)G.Room_no) == 0x702) {
    switch (D1) {
    case 0:
      pP->Poly_rgb = (pP->Poly_rgb & 0xffff0000) | 0x505;
      break;
    case 1:
      pP->Poly_rgb = (pP->Poly_rgb & 0xffff) | 0x50000;
      break;
    }
  }
  pSce->Data += 6;
  return 1;
}

ulong Speed_set(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  SPD(pSce)[D0] = D1;
  return 1;
}

ulong Add_speed(SCE_TASK *pSce) {
  long S0;
  long S1;
  long S2;
  ENEMY_WORK *A0;

  A0 = pSce->pWork;
  S0 = SPD(pSce)[SPD_X];
  S1 = SPD(pSce)[SPD_Y];
  S2 = SPD(pSce)[SPD_Z];
  A0->Pos_x += S0;
  A0->Pos_y += S1;
  A0->Pos_z += S2;
  S0 = SPD(pSce)[DSPD_X];
  S1 = SPD(pSce)[DSPD_Y];
  S2 = SPD(pSce)[DSPD_Z];
  A0->Cdir_x += (short)S0;
  A0->Cdir_y += (short)S1;
  A0->Cdir_z += (short)S2;
  pSce->Data++;
  return 1;
}

ulong Add_aspeed(SCE_TASK *pSce) {
  SPD(pSce)[SPD_X] += SPD(pSce)[ASPD_X];
  SPD(pSce)[SPD_Y] += SPD(pSce)[ASPD_Y];
  SPD(pSce)[SPD_Z] += SPD(pSce)[ASPD_Z];
  SPD(pSce)[DSPD_X] += SPD(pSce)[ADSPD_X];
  SPD(pSce)[DSPD_Y] += SPD(pSce)[ADSPD_Y];
  SPD(pSce)[DSPD_Z] += SPD(pSce)[ADSPD_Z];
  pSce->Data++;
  return 1;
}

ulong Pos_set(SCE_TASK *pSce) {
  long S0;
  long S1;
  long S2;
  uchar *pData;
  ENEMY_WORK *pW;

  pData = pSce->Data;
  pW = pSce->pWork;
  S0 = (short)Get_le16(pData + 2);
  S1 = (short)Get_le16(pData + 4);
  S2 = (short)Get_le16(pData + 6);
  pW->Pos_x = S0;
  pW->Pos_y = S1;
  pW->Pos_z = S2;
  pSce->Data = pData + 8;
  if (((G.Stage_no + 1) << 8 | (uchar)G.Room_no) == 0x303 && pW->Pos_x != 0) {
    if (pSce->pWork == (ENEMY_WORK *)&G.Ob_model[0] || pSce->pWork == (ENEMY_WORK *)&G.Ob_model[1] ||
        pSce->pWork == (ENEMY_WORK *)&G.Ob_model[2] || pSce->pWork == (ENEMY_WORK *)&G.Ob_model[3]) {
      pW->Pos_x -= 40;
    }
  }
  return 1;
}

ulong Dir_set(SCE_TASK *pSce) {
  uchar *pData;
  ENEMY_WORK *pW;
  long S0;
  long S1;
  long S2;

  pData = pSce->Data;
  pW = pSce->pWork;
  S0 = (short)Get_le16(pData + 2);
  S1 = (short)Get_le16(pData + 4);
  S2 = (short)Get_le16(pData + 6);
  pW->Cdir_x = S0;
  pW->Cdir_y = S1;
  pW->Cdir_z = S2;
  pSce->Data = pData + 8;
  return 1;
}

ulong Member_set(SCE_TASK *pSce) {
  Member_set_branch(pSce->pWork, pSce->Data[1], (short)Get_le16(pSce->Data + 2));
  pSce->Data += 4;
  return 1;
}

ulong Member_set2(SCE_TASK *pSce) {
  Member_set_branch(pSce->pWork, pSce->Data[1], SCE_VAR(pSce->Data[2]));
  pSce->Data += 3;
  return 1;
}

void Member_set_branch(ENEMY_WORK *pEm, ulong Id, long Data) {
  switch (Id) {
  case MEMB_BE_FLG_LO:
    pEm->Be_flg = (pEm->Be_flg & 0xffff0000) | (ushort)Data;
    break;
  case MEMB_BE_FLG_HI:
    pEm->Be_flg = (pEm->Be_flg & 0xffff) | (Data << 16);
    break;
  case MEMB_ROUTINE_0:
    pEm->Routine_0 = Data;
    break;
  case MEMB_ROUTINE_1:
    pEm->Routine_1 = Data;
    break;
  case MEMB_ROUTINE_2:
    pEm->Routine_2 = Data;
    break;
  case MEMB_ROUTINE_3:
    pEm->Routine_3 = Data;
    break;
  case MEMB_ID:
    pEm->Id = Data;
    break;
  case MEMB_TYPE:
    pEm->Type = Data;
    break;
  case MEMB_AT_OBJ_NO:
    pEm->At_obj_no = Data;
    break;
  case MEMB_AT_SCE_NO:
    pEm->At_sce_no = Data;
    break;
  case MEMB_ATTRIBUTE:
    pEm->Attribute = Data;
    break;
  case MEMB_POS_X:
    pEm->Pos_x = Data;
    break;
  case MEMB_POS_Y:
    pEm->Pos_y = Data;
    break;
  case MEMB_POS_Z:
    pEm->Pos_z = Data;
    break;
  case MEMB_CDIR_X:
    pEm->Cdir_x = Data;
    break;
  case MEMB_CDIR_Y:
    pEm->Cdir_y = Data;
    break;
  case MEMB_CDIR_Z:
    pEm->Cdir_z = Data;
    break;
  case MEMB_NFLOOR:
    pEm->nFloor = Data;
    break;
  case MEMB_STATUS_FLG:
    *(ushort *)&pEm->Status_flg = Data;
    break;
  case MEMB_GROUND:
    pEm->Ground = Data;
    break;
  case MEMB_DEST_X:
    pEm->Dest_x = Data;
    break;
  case MEMB_DEST_Z:
    pEm->Dest_z = Data;
    break;
  case MEMB_SCE_FLG:
    pEm->Sce_flg = Data;
    break;
  case MEMB_SCE_FREE0:
    pEm->Sce_free0 = Data;
    break;
  case MEMB_SCE_FREE1:
    pEm->Sce_free1 = Data;
    break;
  case MEMB_SCE_FREE2:
    pEm->Sce_free2 = Data;
    break;
  case MEMB_SCE_FREE3:
    pEm->Sce_free3 = Data;
    break;
  case MEMB_SPD_X_BYTE:
    *(uchar *)&pEm->Spd_x = Data;
    break;
  case MEMB_SPD_X:
    pEm->Spd_x = Data;
    break;
  case MEMB_SPD_Y:
    pEm->Spd_y = Data;
    break;
  case MEMB_SPD_Z:
    pEm->Spd_z = Data;
    break;
  case MEMB_HOKAN_FLG:
    pEm->Hokan_flg = Data;
    break;
  case MEMB_ATD_OFS_X:
    pEm->Atd[0].Ofs_x = Data;
    break;
  case MEMB_ATD_OFS_Y:
    pEm->Atd[0].Ofs_y = Data;
    break;
  case MEMB_ATD_OFS_Z:
    pEm->Atd[0].Ofs_z = Data;
    break;
  case MEMB_ATD_AT_W:
    pEm->Atd[0].At_w = Data;
    break;
  case MEMB_ATD_AT_H:
    pEm->Atd[0].At_h = Data;
    break;
  case MEMB_ATD_AT_D:
    pEm->Atd[0].At_d = Data;
    break;
  case MEMB_PARTS0_POS_Y:
    pEm->Parts0_pos_y = Data;
    break;
  case MEMB_SCA_OLD_X:
    pEm->Sca_old_x = Data;
    break;
  case MEMB_SCA_OLD_Z:
    pEm->Sca_old_z = Data;
    break;
  case MEMB_FREE_0:
    pEm->Free = (pEm->Free & 0xffff0000) | (ushort)Data;
    break;
  case MEMB_FREE_1:
    pEm->Free = (pEm->Free & 0xffff) | (Data << 16);
    break;
  case MEMB_DAMAGE_CNT:
    pEm->Damage_cnt = Data;
    break;
  }
}

ulong Member_copy(SCE_TASK *pSce) {
  char *pData;
  long D0;
  long D1;

  pData = (char *)pSce->Data;
  D0 = pData[1];
  D1 = pData[2];
  pSce->Data = (uchar *)(pData + 3);
  SCE_VAR(D0) = (short)Load_member_branch(pSce->pWork, D1);
  return 1;
}

ulong Member_cmp(SCE_TASK *pSce) {
  long D0;
  long D1;
  long D2;
  uchar *pData;

  pData = pSce->Data;
  D0 = Get_le16(pData + 2);
  D1 = (short)Get_le16(pData + 4);
  pSce->Data = pData + 6;
  D2 = Load_member_branch(pSce->pWork, D0 & 0xff);
  switch (D0 >> 8) {
  case SCE_CMP_EQ:
    return D2 == D1;
  case SCE_CMP_GT:
    return D1 < D2;
  case SCE_CMP_GE:
    return !(D2 < D1);
  case SCE_CMP_LT:
    return D2 < D1;
  case SCE_CMP_LE:
    return !(D1 < D2);
  case SCE_CMP_NE:
    return D2 != D1;
  case SCE_CMP_AND:
    return (D2 & D1) != 0;
  }
  return 0;
}

long Load_member_branch(ENEMY_WORK *pW, ulong Member) {
  switch (Member) {
  case MEMB_BE_FLG_LO:
    return pW->Be_flg & 0xffff;
  case MEMB_BE_FLG_HI:
    return pW->Be_flg >> 16;
  case MEMB_ROUTINE_0:
    return pW->Routine_0;
  case MEMB_ROUTINE_1:
    return pW->Routine_1;
  case MEMB_ROUTINE_2:
    return pW->Routine_2;
  case MEMB_ROUTINE_3:
    return pW->Routine_3;
  case MEMB_ID:
    return pW->Id;
  case MEMB_TYPE:
    return pW->Type;
  case MEMB_AT_OBJ_NO:
    return pW->At_obj_no;
  case MEMB_AT_SCE_NO:
    return pW->At_sce_no;
  case MEMB_ATTRIBUTE:
    return pW->Attribute;
  case MEMB_POS_X:
    return pW->Pos_x;
  case MEMB_POS_Y:
    return pW->Pos_y;
  case MEMB_POS_Z:
    return pW->Pos_z;
  case MEMB_CDIR_X:
    return pW->Cdir_x;
  case MEMB_CDIR_Y:
    return pW->Cdir_y;
  case MEMB_CDIR_Z:
    return pW->Cdir_z;
  case MEMB_NFLOOR:
    return pW->nFloor;
  case MEMB_STATUS_FLG:
    return *(ushort *)&pW->Status_flg;
  case MEMB_GROUND:
    return pW->Ground;
  case MEMB_DEST_X:
    return pW->Dest_x;
  case MEMB_DEST_Z:
    return pW->Dest_z;
  case MEMB_SCE_FLG:
    return pW->Sce_flg;
  case MEMB_SCE_FREE0:
    return pW->Sce_free0;
  case MEMB_SCE_FREE1:
    return pW->Sce_free1;
  case MEMB_SCE_FREE2:
    return pW->Sce_free2;
  case MEMB_SCE_FREE3:
    return pW->Sce_free3;
  case MEMB_SPD_X_BYTE:
    return *(uchar *)&pW->Spd_x;
  case MEMB_SPD_X:
    return pW->Spd_x;
  case MEMB_SPD_Y:
    return pW->Spd_y;
  case MEMB_SPD_Z:
    return pW->Spd_z;
  case MEMB_HOKAN_FLG:
    return pW->Hokan_flg;
  case MEMB_ATD_OFS_X:
    return pW->Atd[0].Ofs_x;
  case MEMB_ATD_OFS_Y:
    return pW->Atd[0].Ofs_y;
  case MEMB_ATD_OFS_Z:
    return pW->Atd[0].Ofs_z;
  case MEMB_ATD_AT_W:
    return pW->Atd[0].At_w;
  case MEMB_ATD_AT_H:
    return pW->Atd[0].At_h;
  case MEMB_ATD_AT_D:
    return pW->Atd[0].At_d;
  case MEMB_PARTS0_POS_Y:
    return pW->Parts0_pos_y;
  case MEMB_SCA_OLD_X:
    return pW->Sca_old_x;
  case MEMB_SCA_OLD_Z:
    return pW->Sca_old_z;
  case MEMB_FREE_0:
    return pW->Free & 0xffff;
  case MEMB_FREE_1:
    return pW->Free >> 16;
  case MEMB_DAMAGE_CNT:
    return pW->Damage_cnt;
  }
  return 0;
}

ulong Member_calc(SCE_TASK *pSce) {
  long D0;
  long D1;

  D0 = Get_le16(pSce->Data + 2);
  D1 = (short)Get_le16(pSce->Data + 4);
  Calc_branch(D0 & 0xff, Load_member_addr_branch(pSce->pWork, D0 >> 8), D1);
  pSce->Data += 6;
  return 1;
}

ulong Member_calc2(SCE_TASK *pSce) {
  long D0;
  long D1;

  D0 = Get_le16(pSce->Data + 2);
  D1 = (short)Get_le16(pSce->Data + 4);
  Calc_branch(pSce->Data[1], Load_member_addr_branch(pSce->pWork, pSce->Data[2]), SCE_VAR(pSce->Data[3]));
  pSce->Data += 4;
  return 1;
}

short *Load_member_addr_branch(ENEMY_WORK *pW, ulong Member) {
  switch (Member) {
  case MEMB_BE_FLG_LO:
    return (short *)&pW->Be_flg + 1;
  case MEMB_BE_FLG_HI:
    return (short *)&pW->Be_flg;
  case MEMB_ROUTINE_0:
    return (short *)&pW->Routine_0;
  case MEMB_ROUTINE_1:
    return (short *)&pW->Routine_1;
  case MEMB_ROUTINE_2:
    return (short *)&pW->Routine_2;
  case MEMB_ROUTINE_3:
    return (short *)&pW->Routine_3;
  case MEMB_ID:
    return (short *)&pW->Id;
  case MEMB_TYPE:
    return (short *)&pW->Type;
  case MEMB_AT_OBJ_NO:
    return (short *)&pW->At_obj_no;
  case MEMB_AT_SCE_NO:
    return (short *)&pW->At_sce_no;
  case MEMB_ATTRIBUTE:
    return (short *)&pW->Attribute;
  case MEMB_POS_X:
    return (short *)&pW->Pos_x;
  case MEMB_POS_Y:
    return (short *)&pW->Pos_y;
  case MEMB_POS_Z:
    return (short *)&pW->Pos_z;
  case MEMB_CDIR_X:
    return (short *)&pW->Cdir_x;
  case MEMB_CDIR_Y:
    return (short *)&pW->Cdir_y;
  case MEMB_CDIR_Z:
    return (short *)&pW->Cdir_z;
  case MEMB_NFLOOR:
    return (short *)&pW->nFloor;
  case MEMB_STATUS_FLG:
    return (short *)&pW->Status_flg;
  case MEMB_GROUND:
    return (short *)&pW->Ground;
  case MEMB_DEST_X:
    return (short *)&pW->Dest_x;
  case MEMB_DEST_Z:
    return (short *)&pW->Dest_z;
  case MEMB_SCE_FLG:
    return (short *)&pW->Sce_flg;
  case MEMB_SCE_FREE0:
    return (short *)&pW->Sce_free0;
  case MEMB_SCE_FREE1:
    return (short *)&pW->Sce_free1;
  case MEMB_SCE_FREE2:
    return (short *)&pW->Sce_free2;
  case MEMB_SCE_FREE3:
    return (short *)&pW->Sce_free3;
  case MEMB_SPD_X_BYTE:
    return (short *)&pW->Spd_x;
  case MEMB_SPD_X:
    return (short *)&pW->Spd_x;
  case MEMB_SPD_Y:
    return (short *)&pW->Spd_y;
  case MEMB_SPD_Z:
    return (short *)&pW->Spd_z;
  case MEMB_HOKAN_FLG:
    return (short *)&pW->Hokan_flg;
  case MEMB_ATD_OFS_X:
    return (short *)&pW->Atd[0].Ofs_x;
  case MEMB_ATD_OFS_Y:
    return (short *)&pW->Atd[0].Ofs_y;
  case MEMB_ATD_OFS_Z:
    return (short *)&pW->Atd[0].Ofs_z;
  case MEMB_ATD_AT_W:
    return (short *)&pW->Atd[0].At_w;
  case MEMB_ATD_AT_H:
    return (short *)&pW->Atd[0].At_h;
  case MEMB_ATD_AT_D:
    return (short *)&pW->Atd[0].At_d;
  case MEMB_PARTS0_POS_Y:
    return (short *)&pW->Parts0_pos_y;
  case MEMB_SCA_OLD_X:
    return (short *)&pW->Sca_old_x;
  case MEMB_SCA_OLD_Z:
    return (short *)&pW->Sca_old_z;
  case MEMB_FREE_0:
    return (short *)&pW->Free + 1;
  case MEMB_FREE_1:
    return (short *)&pW->Free;
  case MEMB_DAMAGE_CNT:
    return (short *)&pW->Damage_cnt;
  }
  return 0;
}

ulong Dir_ck(SCE_TASK *pSce) {
  pSce->Data += 8;
  if (Goto00_ck(pSce->pWork, (short)Get_le16(pSce->Data - 6), (short)Get_le16(pSce->Data - 4),
                (short)Get_le16(pSce->Data - 2))) {
    return 0;
  }
  return 1;
}
