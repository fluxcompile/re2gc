#include "enemy.h"
#include "byteorder.h"
#include "d_put.h"
#include "debug_print.h"
#include "em_sub.h"
#include "esp.h"
#include "gc_misc.h"
#include "gx_model.h"
#include "joint.h"
#include "main.h"
#include "movie.h"
#include "om.h"
#include "pad.h"
#include "sca.h"
#include "sce.h"
#include "sound.h"
#include "spr.h"
#include "status.h"
#include "sub.h"
#include "system.h"

/* Routine_0..3 as one word, stored byte-swapped. */
#define SET_ROUTINE_01(p, r0, r1) (*(ulong *)&(p)->Routine_0 = Swap32((r1) << 8 | (r0)))

/* Neck part's free work: added yaw/roll set by the script. */
#define NECK_ADD_DIR_Y(p) (((uchar *)(p)->Free)[12])
#define NECK_ADD_DIR_Z(p) (((uchar *)(p)->Free)[13])

static MATRIX *Get_matrix(char Work_kind, char Work_no);

/* Walk speeds etc. for the sub player, indexed by character id. */
uchar Subpl_walk[32][2] = {
  {20, 16}, {70, 48}, {20, 16}, {70, 48}, {60, 48}, {50, 48}, {60, 48}, {65, 48},
  {60, 48}, {65, 48}, {30, 16}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {50, 48},
  {75, 48}, {70, 48}, {75, 48}, {70, 48}, {75, 48}, {70, 48}, {75, 48}, {70, 48},
  {75, 48}, {70, 48}, {75, 48}, {75, 48}, {75, 48}, {75, 48}, {70, 48}, {50, 48}
};
uchar Subpl_back[32][2] = {
  {25, 16}, {55, 48}, {25, 16}, {55, 48}, {55, 48}, {35, 48}, {55, 48}, {55, 48},
  {55, 48}, {55, 48}, {25, 16}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {35, 48},
  {70, 48}, {65, 48}, {70, 48}, {65, 48}, {70, 48}, {65, 48}, {70, 48}, {65, 48},
  {70, 48}, {65, 48}, {70, 48}, {70, 48}, {70, 48}, {70, 48}, {55, 48}, {35, 48}
};
uchar Subpl_dir[32][2] = {
  {0, 32}, {0, 88}, {0, 32}, {0, 88}, {0, 88}, {0, 80}, {0, 88}, {0, 88},
  {0, 88}, {0, 88}, {0, 32}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {0, 80},
  {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96},
  {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 96}, {0, 88}, {0, 80}
};
uchar Subpl_ato[32][2] = {
  {10, 8}, {45, 48}, {10, 8}, {45, 48}, {40, 48}, {30, 40}, {40, 48}, {40, 40},
  {40, 40}, {40, 40}, {10, 8}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {30, 40},
  {40, 48}, {45, 48}, {40, 48}, {45, 48}, {40, 48}, {45, 48}, {40, 48}, {45, 48},
  {40, 48}, {45, 48}, {40, 48}, {40, 48}, {40, 48}, {40, 48}, {45, 48}, {30, 40}
};
uchar Subpl_run[32][2] = {
  {30, 30}, {220, 72}, {30, 30}, {220, 72}, {190, 72}, {120, 64}, {190, 72}, {170, 72},
  {160, 60}, {170, 72}, {30, 30}, {0, 0}, {0, 0}, {0, 0}, {0, 0}, {120, 64},
  {200, 72}, {210, 72}, {200, 72}, {210, 72}, {200, 72}, {210, 72}, {200, 72}, {210, 72},
  {200, 72}, {210, 72}, {200, 72}, {200, 72}, {200, 72}, {200, 72}, {220, 72}, {120, 64}
};

ulong Se_on(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;
  ulong D1;
  ulong D2;
  ulong Pos_x;
  ulong Pos_y;
  ulong Pos_z;
  ENEMY_WORK *pW;
  LVECTOR Vec;

  pData = pSce->Data;
  D0 = pData[1];
  D1 = (short)Get_le16(pData + 2);
  D2 = (short)Get_le16(pData + 4);
  DEBUG_PRINT("se %x %x", D0, D1);
  switch (D2 & 0xff) {
  case SCE_WK_NONE:
    Pos_x = 0;
    Pos_y = 0;
    Pos_z = 0;
    goto set;
  case SCE_WK_PLAYER:
    pW = G.pEnemy[0];
    break;
  case SCE_WK_PARTNER:
    pW = G.pEnemy[1];
    break;
  case SCE_WK_ENEMY:
    pW = G.pEnemy[(D2 >> 8) + 2];
    break;
  case SCE_WK_OBJECT:
    pW = (ENEMY_WORK *)&G.Ob_model[D2 >> 8];
    break;
  }
  Pos_x = pW->Pos_x;
  Pos_y = pW->Pos_y;
  Pos_z = pW->Pos_z;
set:
  Vec.vx = (short)Get_le16(pData + 6) + Pos_x;
  Vec.vy = (short)Get_le16(pData + 8) + Pos_y;
  Vec.vz = (short)Get_le16(pData + 10) + Pos_z;
  if (D0 == 0 && Snd_door_name[0x16] == '4' && Snd_door_name[0x17] == '0' && Set_room_st == 1) {
    return 0;
  }
  Snd_se_stad(D0 << 24 | (D1 & 0xff) << 16 | (D1 >> 8), &Vec);
  pSce->Data = pData + 12;
  return 1;
}

ulong Sca_id_set(SCE_TASK *pSce) {
  uchar *pData;
  ushort *D1;
  ulong D0;
  ulong D2;

  pData = pSce->Data;
  D0 = pData[1] + 1;
  D2 = Get_le16(pData + 2);
  D1 = &G.pRoom->pSca[D0].Id;
  *D1 = (*D1 & ~0xff80) | (D2 & 0xff80);
  pSce->Data = pData + 4;
  return 1;
}

ulong Sce_espr_on(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;
  long D1;
  ulong D2;
  SVECTOR Svec;
  MATRIX *pmat;

  pData = pSce->Data;
  D0 = Get_le16(pData + 2);
  D1 = Get_le16(pData + 4);
  pmat = Get_matrix((char)(D1 & 0xff), (char)(D1 >> 8));
  D1 = Get_le16(pData + 6);
  Svec.vx = (short)Get_le16(pData + 8);
  Svec.vy = (short)Get_le16(pData + 10);
  Svec.vz = (short)Get_le16(pData + 12);
  D2 = Get_le16(pData + 14);
  if ((G.Stage_no == 4 && G.Room_no == 0) || (G.Stage_no == 3 && G.Room_no == 10) ||
      (G.Stage_no == 5 && G.Room_no == 4 && G.Cut_no != 12 && G.Cut_no != 9)) {
    if ((D0 & 0xff) != 0) {
      Esp_call(ESP_BIT(D0 & 0xff, D0 >> 8, D1), D2, pmat, &Svec);
    } else {
      Esp_call(ESP_BIT(D0 & 0xff, (D0 >> 8) | Blood_clut, D1), D2, pmat, &Svec);
    }
  } else {
    Esp_call(ESP_BIT(D0 & 0xff, D0 >> 8, D1), D2, pmat, &Svec);
  }
  pSce->Data = pData + 16;
  return 1;
}

ulong Sce_espr_on2(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;
  ulong D2;
  long D1;
  SVECTOR Svec;
  MATRIX *pmat;

  pData = pSce->Data;
  D0 = Get_le16(pData + 2);
  D1 = Get_le16(pData + 4);
  pmat = Get_matrix((char)(D1 & 0xff), (char)(D1 >> 8));
  D1 = Get_le16(pData + 6);
  Svec.vx = (short)Get_le16(pData + 8);
  Svec.vy = (short)Get_le16(pData + 10);
  Svec.vz = (short)Get_le16(pData + 12);
  D2 = Get_le16(pData + 14);
  Esp_call2(ESP_BIT(D0 & 0xff, D0 >> 8, D1), D2 << 16 | pData[1], pmat, &Svec);
  pSce->Data = pData + 16;
  return 1;
}

ulong Sce_espr3d_on(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;
  long D1;
  ulong D3;
  SVECTOR Svec;
  SVECTOR Svec2;
  MATRIX *D2;

  pData = pSce->Data;
  D0 = Get_le16(pData + 2);
  D1 = (short)Get_le16(pData + 4);
  D2 = Get_matrix((char)(D1 & 0xff), (char)(D1 >> 8));
  D1 = Get_le16(pData + 6);
  Svec.vx = (short)Get_le16(pData + 8);
  Svec.vy = (short)Get_le16(pData + 10);
  Svec.vz = (short)Get_le16(pData + 12);
  Svec2.vx = (short)Get_le16(pData + 14);
  Svec2.vy = (short)Get_le16(pData + 16);
  Svec2.vz = (short)Get_le16(pData + 18);
  D3 = Get_le16(pData + 20);
  Esp_call3D(ESP_BIT(D0 & 0xff, D0 >> 8, D1), D3, D2, &Svec, &Svec2);
  pSce->Data = pData + 22;
  return 1;
}

ulong Sce_espr3d_on2(SCE_TASK *pSce) {
  uchar *pData;
  ulong D0;
  ulong D2;
  long D1;
  SVECTOR Svec;
  SVECTOR Svec2;
  MATRIX *pmat;

  pData = pSce->Data;
  D0 = Get_le16(pData + 2);
  D1 = (short)Get_le16(pData + 4);
  pmat = Get_matrix((char)(D1 & 0xff), (char)(D1 >> 8));
  D1 = Get_le16(pData + 6);
  Svec.vx = (short)Get_le16(pData + 8);
  Svec.vy = (short)Get_le16(pData + 10);
  Svec.vz = (short)Get_le16(pData + 12);
  Svec2.vx = (short)Get_le16(pData + 14);
  Svec2.vy = (short)Get_le16(pData + 16);
  Svec2.vz = (short)Get_le16(pData + 18);
  D2 = Get_le16(pData + 20);
  Esp_call3D2(ESP_BIT(D0 & 0xff, D0 >> 8, D1), D2 << 16 | pData[1], pmat, &Svec, &Svec2);
  pSce->Data = pData + 22;
  return 1;
}

ulong Sce_espr_kill(SCE_TASK *pSce) {
  MATRIX *pMat;

  pMat = Get_matrix((char)pSce->Data[3], (char)pSce->Data[4]);
  Esp_kill(((char *)pSce->Data)[1], ((char *)pSce->Data)[2], pMat);
  pSce->Data += 5;
  return 1;
}

ulong Sce_espr_kill2(SCE_TASK *pSce) {
  Esp_kill2(pSce->Data[1]);
  pSce->Data += 2;
  return 1;
}

ulong Sce_espr_kill_mat(SCE_TASK *pSce) {
  MATRIX *pMat;
  ulong i;
  ulong D0;
  ESP_WORK *pEsp;

  D0 = pSce->Data[1];
  if (D0 != 6) {
    pMat = Get_matrix(D0, pSce->Data[2]);
    i = 0;
    do {
      pEsp = &Esp[i];
      if (pEsp->pMat == pMat) {
        pEsp->Be_flg = pEsp->Routine0 = pEsp->Routine1 = 0;
      }
      i++;
    } while (i < 96);
  } else {
    Esp_all_clr();
  }
  DEBUG_PRINT("espr kill, status %x", G.Status_flg);
  pSce->Data += 3;
  return 1;
}

ulong Sce_espr_control(SCE_TASK *pSce) {
  uchar *pData;
  MATRIX *pMat;

  pData = pSce->Data;
  pMat = Get_matrix((char)pData[4], (char)pData[5]);
  Esp_ctrl(pData[1], pData[2], pData[3], pMat);
  pSce->Data = pData + 6;
  return 1;
}

static MATRIX *Get_matrix(char Work_kind, char Work_no) {
  PARTS_W *pParts;
  ENEMY_WORK *pEm;

  if (!(Work_kind & SCE_WK_PARTS)) {
    switch (Work_kind) {
    case SCE_WK_NONE:
      return &GsIDMATRIX;
    case SCE_WK_PLAYER:
      return (MATRIX *)G.pEnemy[0]->M;
    case SCE_WK_PARTNER:
      return (MATRIX *)G.pEnemy[1]->M;
    case SCE_WK_ENEMY:
      return (MATRIX *)G.pEnemy[Work_no + 2]->M;
    case SCE_WK_OBJECT:
      return &G.Ob_model[Work_no].Workm;
    }
  } else {
    switch ((Work_kind & 0x60) >> 5) {
    case 0:
      pEm = G.pEnemy[0];
      break;
    case 1:
      pEm = G.pEnemy[1];
      break;
    case 2:
      pEm = G.pEnemy[Work_no + 2];
      break;
    }
    pParts = &pEm->pSin_parts_ptr[Work_kind & 0x1f];
    return &pParts->Workm;
  }
  return 0;
}

ulong Plc_motion(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  ENEMY_WORK *pEw;

  pEw = pSce->pWork;
  D0 = pSce->Data[2];
  D1 = pSce->Data[3];
  SET_ROUTINE_01(pEw, RT_SCE, pSce->Data[1]);
  pEw->Move_no = D0;
  pEw->Move_cnt = 0;
  pEw->Sce_flg = D1;
  pEw->Sce_free0 = 0;
  pEw->Sce_free1 = 0;
  pSce->Data += 4;
  return 1;
}

ulong Plc_dest(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;
  uchar *pData;
  ulong Type;
  ulong Id;

  pEw = pSce->pWork;
  pData = pSce->Data;
  Id = pEw->Id;
  Type = pData[2];
  if (!(pEw->Sce_flg & SCEF_LOOP) || pEw->Routine_1 != Type) {
    SET_ROUTINE_01(pEw, RT_SCE, Type);
  }
  if (Id < 16) {
    switch (Type) {
    case 4:
    case 18:
      pEw->Sce_free0 = Subpl_walk[Id + 16][1];
      break;
    case 5:
      pEw->Sce_free0 = Subpl_run[Id + 16][1];
      break;
    case 7:
      pEw->Sce_free0 = Subpl_back[Id + 16][1];
      break;
    case 8:
      pEw->Sce_free0 = Subpl_ato[Id + 16][1];
      break;
    case 9:
      pEw->Sce_free0 = Subpl_dir[Id + 16][1];
      break;
    }
  } else {
    switch (Type) {
    case 4:
    case 18:
      pEw->Sce_free0 = Subpl_walk[Id - 64][1];
      break;
    case 5:
      pEw->Sce_free0 = Subpl_run[Id - 64][1];
      break;
    case 7:
      pEw->Sce_free0 = Subpl_back[Id - 64][1];
      break;
    case 8:
      pEw->Sce_free0 = Subpl_ato[Id - 64][1];
      break;
    case 9:
      pEw->Sce_free0 = Subpl_dir[Id - 64][1];
      break;
    }
  }
  pEw->Set_flg_no = pData[3];
  pEw->Sce_flg = 0;
  pEw->Sce_free1 = 0;
  pEw->Dest_x = (short)Get_le16(pData + 4);
  pEw->Dest_z = (short)Get_le16(pData + 6);
  pEw->Sce_free2 = pEw->Dest_x;
  pEw->Sce_free3 = pEw->Dest_z;
  pSce->Data = pData + 8;
  return 1;
}

ulong Plc_gun(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;

  pEw = pSce->pWork;
  SET_ROUTINE_01(pEw, RT_SCE, pSce->Data[1]);
  pEw->Sce_free0 = 0;
  pEw->Sce_free1 = 0;
  pSce->Data += 2;
  return 1;
}

ulong Plc_gun_eff(SCE_TASK *pSce) {
  pSce->Data++;
  return 1;
}

ulong Plc_neck(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  long S0;
  long S1;
  long S2;
  ENEMY_WORK *pEw;
  PARTS_W *pP_ptr;

  D0 = pSce->Data[1];
  pEw = pSce->pWork;
  pP_ptr = &pEw->pSin_parts_ptr[8];
  pEw->Neck_flg = NECK_SCE;
  S0 = (short)Get_le16(pSce->Data + 2);
  S1 = (short)Get_le16(pSce->Data + 4);
  S2 = (short)Get_le16(pSce->Data + 6);
  D1 = (short)Get_le16(pSce->Data + 8);
  switch (D0) {
  case 0:
    pEw->Neck_flg |= NECK_FORWARD;
    break;
  case 1:
    pEw->Neck_flg |= NECK_LOOK_POINT;
    break;
  case 2:
    pEw->Neck_flg |= NECK_SET_DIR;
    break;
  case 3:
    pEw->Neck_flg |= (NECK_NOD | NECK_SET_DIR | NECK_NO_YAW);
    break;
  case 4:
    pEw->Neck_flg |= (NECK_SHAKE | NECK_SET_DIR | NECK_NO_PITCH);
    break;
  case 5:
    pEw->Neck_flg |= NECK_LOOK_POINT;
    break;
  case 6:
    pEw->Neck_flg = 0;
    pEw->Neck_flg &= ~NECK_SCE;
    break;
  }
  pEw->Neck_point_x = S0;
  pEw->Neck_point_y = S1;
  pEw->Neck_point_z = S2;
  if (D0 == 5) {
    switch (pEw->Neck_point_x) {
    case 1:
      pEw->Neck_point_x = 0;
      break;
    case 2:
      pEw->Neck_point_x = 1;
      break;
    default:
      pEw->Neck_point_x = pEw->Neck_point_y + 2;
      break;
    }
    pEw->Neck_point_y = -0x8000;
  }
  NECK_ADD_DIR_Y(pP_ptr) = D1;
  NECK_ADD_DIR_Z(pP_ptr) = D1 >> 8;
  pSce->Data += 10;
  return 1;
}

ulong Plc_ret(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;

  pEw = pSce->pWork;
  *(ulong *)&pEw->Routine_0 = Swap32(RT_MOVE);
  if (pEw->Id < 16) {
    pEw->Type &= 0xfff;
  }
  pEw->Type &= ~TYPE_DIRECT;
  pEw->Type &= ~TYPE_SCE;
  pEw->Neck_flg = 0;
  pEw->Neck_flg &= ~NECK_SCE;
  pSce->Data++;
  return 1;
}

ulong Plc_stop(SCE_TASK *pSce) {
  if (*(ulong *)&pSce->pWork->Routine_0 == Swap32(RT_SCE | 20 << 8)) {
    *(ulong *)&pSce->pWork->Routine_0 = pSce->R_no_bak;
  } else {
    pSce->R_no_bak = *(ulong *)&pSce->pWork->Routine_0;
    *(ulong *)&pSce->pWork->Routine_0 = Swap32(RT_SCE | 20 << 8);
  }
  pSce->Data++;
  return 1;
}

ulong Plc_flg(SCE_TASK *pSce) {
  long D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  switch (D0) {
  case 0:
    pSce->pWork->Sce_flg |= D1;
    break;
  case 1:
    pSce->pWork->Sce_flg = D1;
    break;
  case 2:
    pSce->pWork->Sce_flg ^= D1;
    break;
  }
  pSce->Data += 4;
  return 1;
}

ulong Plc_rot(SCE_TASK *pSce) {
  switch (pSce->Data[1]) {
  case 0:
    pSce->pWork->Sce_free0 = (short)Get_le16(pSce->Data + 2);
    break;
  case 1:
    pSce->pWork->Sce_free1 = (short)Get_le16(pSce->Data + 2);
    break;
  }
  pSce->Data += 4;
  return 1;
}

ulong Plc_cnt(SCE_TASK *pSce) {
  pSce->pWork->Move_cnt = pSce->Data[1];
  pSce->Data += 2;
  return 1;
}

#define ENEMY_FLG ((ulong *)((uchar *)&G + 0x868C))
#define ENEMY_FLG2 ((ulong *)((uchar *)&G + 0x86AC))

/* Script operand of Sce_em_set (22 bytes) and Sce_em_rnd_set (24 bytes, with Rate). */
typedef struct SCE_EM_SET_WORK {
  uchar Com;         /* 0x00 */
  uchar Nop;         /* 0x01 */
  char Em_no;        /* 0x02 */
  uchar Id;          /* 0x03 */
  ushort Type;       /* 0x04 */
  uchar nFloor;      /* 0x06 */
  uchar Sound_flg;   /* 0x07 */
  uchar Model_type;  /* 0x08 */
  uchar Em_set_flg;  /* 0x09 */
  short Pos_x;       /* 0x0A */
  short Pos_y;       /* 0x0C */
  short Pos_z;       /* 0x0E */
  short Cdir_y;      /* 0x10 */
  short Motion;      /* 0x12 */
  short Ctr_flg;     /* 0x14 */
  uchar Rate;        /* 0x16 */
  uchar Pad;         /* 0x17 */
} SCE_EM_SET_WORK;

static SCE_EM_SET_WORK *pSce_em;

ulong Sce_em_set(SCE_TASK *pSce) {
  static ENEMY_WORK *pEm;
  static ulong Mem_top;
  static ENEMY_WORK *pT;
  static ulong Kind;
  static ulong Ret;
  GLOBAL *pG;
  long Em_no;
  ulong *A0;

  pG = &G;
  if (Sce_load_st == 3) {
    goto resume;
  }
  pSce_em = (SCE_EM_SET_WORK *)pSce->Data;
  if (G.Stage_no >= 3) {
    A0 = ENEMY_FLG2;
  } else if (G.Status_flg & STAT_SURVIVOR) {
    A0 = ENEMY_FLG2;
  } else {
    A0 = ENEMY_FLG;
  }
  if (pSce_em->Em_set_flg == 0xff || !Flg_ck(A0, pSce_em->Em_set_flg)) {
    Em_bin_load(pSce_em->Id);
    if (pCtcb->Stop) {
      return 1;
    }
    Em_no = pSce_em->Em_no + 2;
    if (Em_no != 1) {
      pG->Enemy_num++;
    }
    pEm = pG->pEnemy[Em_no] = (ENEMY_WORK *)pG->pFree_work;
    pEm->Work_no = Em_no;
    pG->pFree_work += sizeof(ENEMY_WORK);
    if (pG->ppEnemy_end < &pG->pEnemy[Em_no + 1]) {
      pG->ppEnemy_end = &pG->pEnemy[Em_no + 1];
    }
    Mem_top = (ulong)pG->pFree_work;
    pEm->Be_flg = BE_ACTIVE;
    pEm->Se_type = pSce_em->Sound_flg;
    if (Sce.Se_tmp0 != pSce_em->Sound_flg) {
      if (Sce.Se_tmp0) {
        Sce.Se_tmp1 = pSce_em->Sound_flg;
      } else {
        Sce.Se_tmp0 = pSce_em->Sound_flg;
      }
    }
    pEm->Pos_x = pEm->Old_x = (short)Get_le16(&pSce_em->Pos_x);
    pEm->Pos_y = pEm->Old_y = (short)Get_le16(&pSce_em->Pos_y);
    pEm->Pos_z = pEm->Old_z = (short)Get_le16(&pSce_em->Pos_z);
    pEm->Sca_old_x = (short)Get_le16(&pSce_em->Pos_x);
    pEm->Sca_old_z = (short)Get_le16(&pSce_em->Pos_z);
    pEm->Cdir_x = 0;
    pEm->Cdir_y = (short)Get_le16(&pSce_em->Cdir_y);
    pEm->Cdir_z = 0;
    pEm->Id = pSce_em->Id;
    DEBUG_PRINT("em type %x", pSce_em->Type);
    pEm->Type = Get_le16(&pSce_em->Type);
    pEm->Em_set_flg = pSce_em->Em_set_flg;
    pEm->Model_type = pSce_em->Model_type;
    pEm->nFloor = pSce_em->nFloor;
    pEm->Ground = pSce_em->nFloor * -1800;
    *(ulong *)&pEm->Routine_0 = 0;
    pEm->Damage_flg = 0;
    pEm->Damage_cnt = 0;
    pEm->Status_flg = 0;
    pEm->In_screen = 0;
    pEm->Sce_flg = 0;
    pEm->Parts0_pos_y = 0x1000;
    pEm->Sce_free0 = 0;
    pEm->Sce_free1 = 0;
    pEm->Sce_free2 = 0;
    pEm->Sce_free3 = 0;
    pEm->pTbefore_func = 0;
    pEm->pTafter_func = 0;
    pEm->pOn_om = 0;
    pEm->Kage_ofs = 0;
    pEm->Water = 0;
    pEm->L_pl = 0;
    pEm->L_spl = 0;
    if (pEm->Id < 0x40) {
      pEm->Sc_id = 4;
    } else {
      pEm->Sc_id = 0x80;
    }
    pEm->nOba = 0;
    pEm->Atd[0].Ofs_x = 0;
    pEm->Atd[0].Ofs_y = -1530;
    pEm->Atd[0].Ofs_z = 0;
    pEm->Atd[0].At_w = 450;
    pEm->Atd[0].At_h = 1530;
    pEm->Atd[0].At_d = 450;
    pEm->Atd[0].W = 450;
    pEm->Atd[0].D = 450;
    pEm->Root_ck_cnt = Em_no & 7;
    if (pEm->Id != Sce.C_id) {
      Sce.C_id = pEm->Id;
      Sce.C_model_type = pEm->Model_type;
      pT = Sce.pC_em;
      Sce.pC_em = pEm;
      Kind = Em_kind_search(pEm->Id);
      if (Kind != Sce.C_kind) {
        pEm->Model_type &= ~0x80;
      }
      Sce.C_kind = Kind;
      if (Sce_load_st != 0) {
        Sce_load_st = 3;
      }
    resume:
      Ret = Emd_load(Sce.C_id, pEm, Mem_top, Sce_load_st != 0);
      if (pCtcb->Stop) {
        return 1;
      }
      Mem_top = Ret;
      if (Sce_load_st != 0) {
        Sce_load_st = 2;
      }
      Sce.Type = 0;
      Sce.pCScd = G.pRoom->pScd;
      DEBUG_PRINT("scd %x", Sce.pCScd);
      if (pEm->Model_type & 0x80) {
        pEm->pSub0_kan_t_ptr = pT->pSub0_kan_t_ptr;
        pEm->pSub0_seq_t_ptr = pT->pSub0_seq_t_ptr;
        pEm->pSub1_kan_t_ptr = pT->pSub1_kan_t_ptr;
        pEm->pSub1_seq_t_ptr = pT->pSub1_seq_t_ptr;
      }
    } else {
      pEm->pKan_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pKan_t_ptr;
      pEm->pSeq_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSeq_t_ptr;
      switch (pEm->Id) {
      case 0x2a:
      case 0x2f:
      case 0x37:
        pEm->pTmd = Mem_top + 0xc;
        Mem_top = Tmd_copy(((ENEMY_WORK *)Sce.pC_em)->pTmd, Mem_top);
        break;
      default:
        pEm->pTmd = ((ENEMY_WORK *)Sce.pC_em)->pTmd;
        break;
      }
      pEm->pTmd2 = ((ENEMY_WORK *)Sce.pC_em)->pTmd2;
      pEm->pSub0_kan_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSub0_kan_t_ptr;
      pEm->pSub0_seq_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSub0_seq_t_ptr;
      pEm->pSub1_kan_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSub1_kan_t_ptr;
      pEm->pSub1_seq_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSub1_seq_t_ptr;
      pEm->pSa_dat = ((ENEMY_WORK *)Sce.pC_em)->pSa_dat;
      pEm->Tpage = ((ENEMY_WORK *)Sce.pC_em)->Tpage;
      pEm->Clut = ((ENEMY_WORK *)Sce.pC_em)->Clut;
    }
    Mem_top = PartsWork_set(pEm, Mem_top);
    Mem_top = PartsWork_link(pEm, Mem_top, pEm->pKan_t_ptr, 0);
    Sa_dat_set(pEm, pEm->pSa_dat);
    pG->pFree_work = (uchar *)Mem_top;
    if (G.Status_flg & STAT_MIRROR) {
      pG->pFree_work = (uchar *)Mirror_parts_set(pEm, (PARTS_W *)pG->pFree_work);
    }
    pEm->Move_no = 0;
    pEm->Timer0 = (short)Get_le16(&pSce_em->Motion);
    pEm->Timer1 = (short)Get_le16(&pSce_em->Ctr_flg);
    if (pEm->Type & TYPE_SCE) {
      pEm->Neck_flg = 0;
      pEm->Neck_flg |= NECK_SCE;
      pEm->Neck_flg |= NECK_FORWARD;
    }
  }
  pSce->Data += 22;
  return 1;
}

/* Sce_em_set with a random roll. The first time the room is entered (room flag clear), the
   enemy is placed with probability Rate% (its flag goes into the random-set flags); otherwise its set flag is turned on
   and it is skipped. */
ulong Sce_em_rnd_set(SCE_TASK *pSce) {
  static ulong Rate;
  static ENEMY_WORK *pEm;
  static ulong Mem_top;
  static ENEMY_WORK *pT;
  static ulong Kind;
  static ulong Ret;
  GLOBAL *pG;
  long Em_no;
  ulong *A0;
  ulong *A1;

  pG = &G;
  if (Sce_load_st == 3) {
    goto resume;
  }
  pSce_em = (SCE_EM_SET_WORK *)pSce->Data;
  if (G.Stage_no >= 3) {
    A0 = ENEMY_FLG2;
    A1 = G.Enemy_rnd_flg2;
  } else if (G.Status_flg & STAT_SURVIVOR) {
    A0 = ENEMY_FLG2;
    A1 = G.Enemy_rnd_flg2;
  } else {
    A0 = ENEMY_FLG;
    A1 = G.Enemy_rnd_flg;
  }
  if (!Flg_ck(pG->Map_flg, Sce_room_flg_no(pG->Stage_no, pG->Room_no))) {
    Rate = pSce_em->Rate;
    if (Rnd() * 100 / 256 < Rate) {
      Flg_on(A1, pSce_em->Em_set_flg);
    } else {
      Flg_on(A0, pSce_em->Em_set_flg);
    }
  }
  if (pSce_em->Em_set_flg == 0xff || !Flg_ck(A0, pSce_em->Em_set_flg)) {
    Em_bin_load(pSce_em->Id);
    if (pCtcb->Stop) {
      return 1;
    }
    Em_no = pSce_em->Em_no + 2;
    if (Em_no != 1) {
      pG->Enemy_num++;
    }
    pEm = pG->pEnemy[Em_no] = (ENEMY_WORK *)pG->pFree_work;
    pEm->Work_no = Em_no;
    pG->pFree_work += sizeof(ENEMY_WORK);
    if (pG->ppEnemy_end < &pG->pEnemy[Em_no + 1]) {
      pG->ppEnemy_end = &pG->pEnemy[Em_no + 1];
    }
    Mem_top = (ulong)pG->pFree_work;
    pEm->Be_flg = BE_ACTIVE;
    pEm->Se_type = pSce_em->Sound_flg;
    if (Sce.Se_tmp0 != pSce_em->Sound_flg) {
      if (Sce.Se_tmp0) {
        Sce.Se_tmp1 = pSce_em->Sound_flg;
      } else {
        Sce.Se_tmp0 = pSce_em->Sound_flg;
      }
    }
    pEm->Pos_x = pEm->Old_x = (short)Get_le16(&pSce_em->Pos_x);
    pEm->Pos_y = pEm->Old_y = (short)Get_le16(&pSce_em->Pos_y);
    pEm->Pos_z = pEm->Old_z = (short)Get_le16(&pSce_em->Pos_z);
    pEm->Sca_old_x = (short)Get_le16(&pSce_em->Pos_x);
    pEm->Sca_old_z = (short)Get_le16(&pSce_em->Pos_z);
    pEm->Cdir_x = 0;
    pEm->Cdir_y = (short)Get_le16(&pSce_em->Cdir_y);
    pEm->Cdir_z = 0;
    pEm->Id = pSce_em->Id;
    pEm->Type = Get_le16(&pSce_em->Type);
    pEm->Em_set_flg = pSce_em->Em_set_flg;
    pEm->Model_type = pSce_em->Model_type;
    pEm->nFloor = pSce_em->nFloor;
    pEm->Ground = pSce_em->nFloor * -1800;
    *(ulong *)&pEm->Routine_0 = 0;
    pEm->Damage_flg = 0;
    pEm->Damage_cnt = 0;
    pEm->Status_flg = 0;
    pEm->In_screen = 0;
    pEm->Sce_flg = 0;
    pEm->Parts0_pos_y = 0x1000;
    pEm->Sce_free0 = 0;
    pEm->Sce_free1 = 0;
    pEm->Sce_free2 = 0;
    pEm->Sce_free3 = 0;
    pEm->pTbefore_func = 0;
    pEm->pTafter_func = 0;
    pEm->pOn_om = 0;
    pEm->Kage_ofs = 0;
    pEm->Water = 0;
    pEm->L_pl = 0;
    pEm->L_spl = 0;
    if (pEm->Id < 0x40) {
      pEm->Sc_id = 4;
    } else {
      pEm->Sc_id = 0x80;
    }
    pEm->nOba = 0;
    pEm->Atd[0].Ofs_x = 0;
    pEm->Atd[0].Ofs_y = -1530;
    pEm->Atd[0].Ofs_z = 0;
    pEm->Atd[0].At_w = 450;
    pEm->Atd[0].At_h = 1530;
    pEm->Atd[0].At_d = 450;
    pEm->Atd[0].W = 450;
    pEm->Atd[0].D = 450;
    pEm->Root_ck_cnt = Em_no & 7;
    if (pEm->Id != Sce.C_id) {
      Sce.C_id = pEm->Id;
      Sce.C_model_type = pEm->Model_type;
      pT = Sce.pC_em;
      Sce.pC_em = pEm;
      Kind = Em_kind_search(pEm->Id);
      if (Kind != Sce.C_kind) {
        pEm->Model_type &= ~0x80;
      }
      Sce.C_kind = Kind;
      if (Sce_load_st != 0) {
        Sce_load_st = 3;
      }
    resume:
      Ret = Emd_load(Sce.C_id, pEm, Mem_top, Sce_load_st != 0);
      if (pCtcb->Stop) {
        return 1;
      }
      Mem_top = Ret;
      if (Sce_load_st != 0) {
        Sce_load_st = 2;
      }
      Sce.Type = 0;
      Sce.pCScd = G.pRoom->pScd;
      DEBUG_PRINT("scd %x", Sce.pCScd);
      if (pEm->Model_type & 0x80) {
        pEm->pSub0_kan_t_ptr = pT->pSub0_kan_t_ptr;
        pEm->pSub0_seq_t_ptr = pT->pSub0_seq_t_ptr;
        pEm->pSub1_kan_t_ptr = pT->pSub1_kan_t_ptr;
        pEm->pSub1_seq_t_ptr = pT->pSub1_seq_t_ptr;
      }
    } else {
      pEm->pKan_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pKan_t_ptr;
      pEm->pSeq_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSeq_t_ptr;
      switch (pEm->Id) {
      case 0x2a:
      case 0x2f:
      case 0x37:
        pEm->pTmd = Mem_top + 0xc;
        Mem_top = Tmd_copy(((ENEMY_WORK *)Sce.pC_em)->pTmd, Mem_top);
        break;
      default:
        pEm->pTmd = ((ENEMY_WORK *)Sce.pC_em)->pTmd;
        break;
      }
      pEm->pTmd2 = ((ENEMY_WORK *)Sce.pC_em)->pTmd2;
      pEm->pSub0_kan_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSub0_kan_t_ptr;
      pEm->pSub0_seq_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSub0_seq_t_ptr;
      pEm->pSub1_kan_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSub1_kan_t_ptr;
      pEm->pSub1_seq_t_ptr = ((ENEMY_WORK *)Sce.pC_em)->pSub1_seq_t_ptr;
      pEm->pSa_dat = ((ENEMY_WORK *)Sce.pC_em)->pSa_dat;
      pEm->Tpage = ((ENEMY_WORK *)Sce.pC_em)->Tpage;
      pEm->Clut = ((ENEMY_WORK *)Sce.pC_em)->Clut;
    }
    Mem_top = PartsWork_set(pEm, Mem_top);
    Mem_top = PartsWork_link(pEm, Mem_top, pEm->pKan_t_ptr, 0);
    Sa_dat_set(pEm, pEm->pSa_dat);
    pG->pFree_work = (uchar *)Mem_top;
    if (G.Status_flg & STAT_MIRROR) {
      pG->pFree_work = (uchar *)Mirror_parts_set(pEm, (PARTS_W *)pG->pFree_work);
    }
    pEm->Move_no = 0;
    pEm->Timer0 = (short)Get_le16(&pSce_em->Motion);
    pEm->Timer1 = (short)Get_le16(&pSce_em->Ctr_flg);
    if (pEm->Type & TYPE_SCE) {
      pEm->Neck_flg = 0;
      pEm->Neck_flg |= NECK_SCE;
      pEm->Neck_flg |= NECK_FORWARD;
    }
  }
  pSce->Data += 24;
  return 1;
}

ulong Sce_key_ck(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  if (G.Key & D1) {
    return D0;
  }
  return D0 ^ 1;
}

ulong Sce_trg_ck(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;

  D0 = pSce->Data[1];
  D1 = Get_le16(pSce->Data + 2);
  pSce->Data += 4;
  if (G.Key_trg & D1) {
    return D0;
  }
  return D0 ^ 1;
}

ulong Sce_bgm_control(SCE_TASK *pSce) {
  uchar *pData;

  pData = pSce->Data;
  Snd_bgm_ctr((ulong)pData[1] << 28 | (ulong)pData[2] << 24 | pData[3] << 16 | pData[4] << 8 | pData[5]);
  pSce->Data = pData + 6;
  return 1;
}

ulong Sce_bgmtbl_set(SCE_TASK *pSce) {
  ulong D0;
  ulong D1;
  ulong D2;

  D0 = Get_le16(pSce->Data + 2);
  D1 = *(ushort *)(pSce->Data + 4);
  D2 = *(ushort *)(pSce->Data + 6);
  DEBUG_PRINT("bgm table %x %x %x", D0, D1, D2);
  Snd_bgm_tbl_set(D0 << 16 | D1 | D2);
  pSce->Data += 8;
  return 1;
}

ulong Sce_fade_set(SCE_TASK *pSce) {
  uchar *pData;
  short Add;
  ulong No;
  FADE *pF;
  RECT Rect;

  DEBUG_PRINT("stage %d room %d cut %d flag %x", G.Stage_no, G.Room_no, G.Cut_no, G.System_flg & SYS_DOOR);
  pData = pSce->Data;
  No = pData[1];
  Add = Get_le16(pData + 4);
  DEBUG_PRINT("fade %d add %d", No, Add);
  Rect.x = 0;
  Rect.y = 0;
  Rect.w = 320;
  Rect.h = 240;
  if (Add == 0x400 && G.Stage_no == 3 && G.Room_no == 0 && G.Cut_no == 0 && (G.System_flg & SYS_DOOR)) {
    Add = 0x100;
  }
  Fade_set(No | pData[2] << 8, Add, pData[3], 7);
  Fade_adjust(pData[1], 0x7fff, -0x100, (RECT8 *)&Rect);
  if (G.Stage_no == 4 && G.Room_no == 5 && G.Cut_no == 4 && Add == -0x1000) {
    Draw_wait_set(10);
  }
  if ((G.System_flg & SYS_EX) && G.Stage_no == 6 && G.Room_no == 0 && G.Cut_no == 10 && No == 2 &&
      pData[2] == 2 && Add == 0xfffffc01 && pData[3] == 7 && pData[1] == 2) {
    Draw_wait_set(8);
  }
  pF = &Main.Fade[No];
  if (Add) {
    pF->Kido = Add > 0 ? 0 : (short)(Add + 0x8000);
  }
  pSce->Data = pData + 6;
  return 1;
}

ulong Sce_fade_adjust(SCE_TASK *pSce) {
  uchar *pData;
  long Skip;

  pData = pSce->Data;
  Skip = 0;
  if ((G.Status_flg & STAT_BOW_GAS) && G.Stage_no == 5) {
    switch (G.Room_no) {
    case 9:
    case 10:
    case 11:
    case 12:
    case 14:
    case 15:
    case 16:
    case 0x16:
      if (pData[1] == 2) {
        Skip = 1;
      }
    }
  }
  if (Skip == 0) {
    Fade_adjust(pData[1], (short)Get_le16(pData + 2), 0, 0);
  }
  pSce->Data = pData + 4;
  return 1;
}

void D_put_spr_uv_set(float *pV);

ulong Xa_on(SCE_TASK *pSce) {
  Get_le16(pSce->Data + 2);
  Xa_play(pSce->Data[1], Get_le16(pSce->Data + 2));
  if (Sce_skip_flg == 0) {
    G.Status_flg |= STAT_XA_PLAY;
  }
  pSce->Data += 4;
  return 1;
}

ulong Xa_vol(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  if (D0 < 0x80) {
    Cd_vol = D0;
  }
  pSce->Data += 2;
  return 1;
}

ulong Se_vol(SCE_TASK *pSce) {
  if (Sce.Se_vol == 0xff) {
    Sce.Se_vol = Volume_Se;
    Volume_Se = Volume_Se * pSce->Data[1] / 100;
  } else {
    Volume_Se = Sce.Se_vol;
    Sce.Se_vol = 0xff;
  }
  pSce->Data += 2;
  return 1;
}

ulong Sce_shake_on(SCE_TASK *pSce) {
  long X;
  long Y;

  X = pSce->Data[1];
  X = (char)X;
  Y = pSce->Data[2];
  Y = (char)Y;
  Spr_shake_ofs_set(X * -1, Y * -1);
  pSce->Data += 3;
  return 1;
}

ulong Sce_line_start(SCE_TASK *pSce) {
  DEBUG_PRINT("line start %d %d", pSce->Data[1], Get_le16(pSce->Data + 2));
  D_put_flg_on(DPUT_EFB_EXT | 0x100 | DPUT_EFB_REQ);
  pSce->Data += 4;
  return 1;
}

ulong Sce_line_main(SCE_TASK *pSce) {
  ulong Id;
  ulong No;
  long D1;
  long D2;
  float X;
  float Y;
  float W;
  float Pos;
  float H;
  float V[8];

  Id = Room_id_get(1);
  No = pSce->Data[1];
  D1 = (short)Get_le16(pSce->Data + 2);
  D2 = (short)Get_le16(pSce->Data + 4);
  DEBUG_PRINT("line %d %d %d %d", pSce->Data[1], No, D1, D2);
  Subtitle_y = No;
  if (D_put_flg_ck(DPUT_EFB_READY) && !(Sys_work.Draw_flg & 0x1000) && D_put_flg_ck(DPUT_EFB_COPIED) &&
      Sys_work.Line_cnt > 1) {
    if (Id == 0x20601) {
      Subtitle_y += 0x10;
      Pos = Subtitle_y * 2;
      Y = Pos / 480.0f;
      W = 0.328125f;
      X = 0.39375f;
      if (Pos > 304.0f) {
        H = (16.0f - (Pos - 304.0f)) / 480.0f;
      } else {
        H = 1.0f / 30.0f;
      }
      if (H > 0.0f) {
        V[0] = X;
        V[1] = 0.003f + Y;
        V[2] = X + W;
        V[3] = 0.003f + Y;
        V[4] = 0.003f + (X + W);
        V[5] = (Y + H) - 0.003f;
        V[6] = 0.003f + X;
        V[7] = (Y + H) - 0.003;
        D_put_spr_start(2, 0, 0);
        D_put_spr_type_set(7);
        D_put_spr_flg_on(0x3000);
        D_put_spr_pos_set(0xfc, Subtitle_y * 2);
        D_put_spr_size_set(0xd2, 0x10);
        D_put_spr_uv_set(V);
        D_put_spr_mode_set(0x10);
        D_put_spr_end();
      }
    } else {
      Pos = Subtitle_y * 2;
      Y = Pos / 480.0f;
      W = 0.875f;
      X = 0.0625f;
      H = 1.0f / 30.0f;
      V[0] = 0.003f + X;
      V[1] = 0.001f + Y;
      V[2] = X + W;
      V[3] = 0.001f + Y;
      V[4] = (X + W) - 0.003f;
      V[5] = (Y + H) - 0.001f;
      V[6] = X;
      V[7] = (Y + H) - 0.001f;
      D_put_spr_start(0, 0, 0);
      D_put_spr_flg_on(0x3000);
      D_put_spr_pos_set(0x28, Subtitle_y * 2);
      D_put_spr_size_set(0x230, 0x10);
      D_put_spr_uv_set(V);
      D_put_spr_mode_set(0x10);
      D_put_spr_end();
    }
  }
  pSce->Data += 6;
  return 1;
}

ulong Sce_line_end(SCE_TASK *pSce) {
  Sys_work.Line_cnt++;
  pSce->Data += 1;
  return 1;
}

ulong Mizu_div_set(SCE_TASK *pSce) {
  long D0;

  D0 = pSce->Data[1];
  Sce.Mizu_div_max = D0;
  if (D0 == 0) {
    return 0;
  }
  pSce->Data += 2;
  return 1;
}

#define ST_EQUIP_NONE 0x80

ulong Keep_Item_ck(SCE_TASK *pSce) {
  ulong D0;

  D0 = pSce->Data[1];
  pSce->Data += 2;
  if (Search_item_id(D0) < 0) {
    return 0;
  }
  return 1;
}

ulong Sce_item_num_ck(SCE_TASK *pSce) {
  uchar *pData;
  ulong Num;
  ulong D0;

  pData = pSce->Data;
  if (St.Equip_item_no & ST_EQUIP_NONE) {
    Num = 0;
  } else {
    Num = G.Item_work[St.Equip_item_no].Num;
  }
  pSce->Data += 3;
  D0 = pData[2];
  switch (pData[1]) {
  case 0:
    return Num == D0;
  case 1:
    return Num > D0;
  case 2:
    return Num >= D0;
  case 3:
    return Num < D0;
  case 4:
    return Num <= D0;
  case 5:
    return Num != D0;
  case 6:
    return (Num & D0) != 0;
  }
  return 1;
}

ulong Sce_Item_lost(SCE_TASK *pSce) {
  long D0;

  DEBUG_PRINT("item lost %d", pSce->Data[1]);
  D0 = Search_item_id(pSce->Data[1]);
  if (D0 >= 0) {
    G.Item_work[D0].Id = ITEM_NONE;
    G.Item_work[D0].Num = 0;
    G.Item_work[D0].Size = 0;
  }
  Sort_item();
  pSce->Data += 2;
  return 1;
}

ulong Sce_item_take(SCE_TASK *pSce) {
  uchar *pData;
  long no;

  pData = pSce->Data;
  pSce->Data += 3;
  no = Search_item_id(pData[1]);
  if (no < 0) {
    return 1;
  }
  G.Item_work[no].Num -= (long)pData[2];
  if (!G.Item_work[no].Num) {
    G.Item_work[no].Id = ITEM_NONE;
    G.Item_work[no].Num = 0;
    G.Item_work[no].Size = 0;
  }
  Sort_item();
  return 1;
}

ulong Weapon_chg(SCE_TASK *pSce) {
  ulong Id;
  ENEMY_WORK *pEm;

  DEBUG_PRINT("weapon change %d", pSce->Data[1]);
  pEm = (ENEMY_WORK *)&G.Player_Be_flg;
  Id = pSce->Data[1];
  pEm->Type &= ~0xfff;
  pEm->Type |= Id;
  if (Id) {
    St.Equip_item_no = Search_item_id(Id);
    St.Equip_item_id = Id;
  } else {
    St.Equip_item_no = ST_EQUIP_NONE;
    St.Equip_item_id = ITEM_NONE;
  }
  Weapon_cls(pEm);
  Pl_weapon_ch(pEm);
  pSce->Data += 2;
  return 1;
}

ulong Sce_item_get(SCE_TASK *pSce) {
  ulong Id;

  Id = pSce->Data[1];
  if (!St_item_tim_load(Id, BG_ADR + 0x8000)) {
    return 0;
  }
  Set_item(Id, pSce->Data[2], (ulong *)(G.pFree_work + 0x21a0));
  pSce->Data += 3;
  return 1;
}

ulong Kage_set(SCE_TASK *pSce) {
  KAGE_WORK *pKw;
  ulong R;
  ulong Gr;
  ulong B;
  long Flg;

  Flg = 0;
  switch (pSce->Data[1]) {
  case 1:
    pKw = G.pEnemy[0]->pKage_work;
    break;
  case 2:
    pKw = G.pEnemy[1]->pKage_work;
    break;
  case 3:
    pKw = G.pEnemy[(char)pSce->Data[2] + 2]->pKage_work;
    if (G.pEnemy[(char)pSce->Data[2] + 2]->Id < 0x40) {
      Flg = 1;
    }
    break;
  }
  R = pSce->Data[3];
  Gr = pSce->Data[4];
  B = pSce->Data[5];
  if (Blood_clut && Flg && pSce->Data[1] == 3 && R < Gr && R < B) {
    R = pSce->Data[4];
    Gr = pSce->Data[3];
  }
  if (pKw->Use & 2) {
    Kage_work9_color_set(pKw, B << 16 | (R | Gr << 8));
  } else {
    Kage_work_color_set((ulong)pKw, B << 16 | (R | Gr << 8));
  }
  pKw->Half_x = (short)Get_le16(pSce->Data + 6);
  pKw->Half_z = (short)Get_le16(pSce->Data + 8);
  pKw->Off_x = (short)Get_le16(pSce->Data + 0xa);
  pKw->Off_z = (short)Get_le16(pSce->Data + 0xc);
  pSce->Data += 0xe;
  return 1;
}

ulong Light_pos_set(SCE_TASK *pSce) {
  ushort *pPos_work;
  uchar *pData;

  pData = pSce->Data;
  pPos_work = (ushort *)G.pRoom->pLight[G.Cut_no].Pos[pData[2]];
  switch (pData[3]) {
  case 11:
    pPos_work[0] = (short)Get_le16(pData + 4);
    break;
  case 12:
    pPos_work[1] = (short)Get_le16(pData + 4);
    break;
  case 13:
    pPos_work[2] = (short)Get_le16(pData + 4);
    break;
  }
  pSce->Data = pData + 6;
  return 1;
}

ulong Light_kido_set(SCE_TASK *pSce) {
  uchar *pData;

  pData = pSce->Data;
  G.pRoom->pLight[G.Cut_no].L[pData[1]] = Get_le16(pData + 2);
  pSce->Data = pData + 4;
  return 1;
}

ulong Light_color_set(SCE_TASK *pSce) {
  uchar *pData;
  uchar *pCol;

  pData = pSce->Data;
  pCol = G.pRoom->pLight[G.Cut_no].Col[pData[1]];
  pCol[0] = pData[2];
  pCol[1] = pData[3];
  pCol[2] = pData[4];
  pSce->Data = pData + 6;
  return 1;
}

ulong Light_pos_set2(SCE_TASK *pSce) {
  ushort *pPos_work;
  uchar *pData;

  pData = pSce->Data;
  pPos_work = (ushort *)G.pRoom->pLight[pData[1]].Pos[pData[2]];
  switch (pData[3]) {
  case 11:
    pPos_work[0] = (short)Get_le16(pData + 4);
    break;
  case 12:
    pPos_work[1] = (short)Get_le16(pData + 4);
    break;
  case 13:
    pPos_work[2] = (short)Get_le16(pData + 4);
    break;
  }
  pSce->Data = pData + 6;
  return 1;
}

ulong Light_kido_set2(SCE_TASK *pSce) {
  uchar *pData;

  pData = pSce->Data;
  G.pRoom->pLight[pData[2]].L[pData[3]] = Get_le16(pData + 4);
  pSce->Data = pData + 6;
  return 1;
}

ulong Light_color_set2(SCE_TASK *pSce) {
  uchar *pData;
  uchar *pCol;

  pData = pSce->Data;
  pCol = G.pRoom->pLight[pData[1]].Col[pData[2]];
  pCol[0] = pData[3];
  pCol[1] = pData[4];
  pCol[2] = pData[5];
  pSce->Data = pData + 6;
  return 1;
}

ulong Sce_scr_move(SCE_TASK *pSce) {
  G.Scrl_y = (short)Get_le16(pSce->Data + 2);
  DEBUG_PRINT("scr move %d", G.Scrl_y);
  pSce->Data += 4;
  return 1;
}

ulong Flr_set(SCE_TASK *pSce) {
  ushort *A0;
  ulong D0;

  A0 = G.pRoom->pFloor;
  D0 = pSce->Data[1];
  if (Get_le16(A0) > D0) {
    A0 += 1;
    A0 += D0 * 6 + 5;
    if (pSce->Data[2] == 1) {
      *A0 &= ~0x80;
    } else {
      *A0 |= 0x80;
    }
  }
  pSce->Data += 3;
  return 1;
}

extern long Movie6_flg;

ulong Movie_on(SCE_TASK *pSce) {
  Movie_start(pSce->Data[1], 0);
  if (pSce->Data[1] == 6) {
    Movie6_flg = 1;
  }
  pSce->Data += 2;
  return 1;
}

/* Sub player's move flags (in ENEMY_WORK.Free). */
#define SPL_MOVE_FLG(pEm) (*(ushort *)((uchar *)(pEm) + 0x21c))

ulong Splc_ret(SCE_TASK *pSce) {
  ENEMY_WORK *pEm;

  pEm = pSce->pWork;
  SET_ROUTINE_01(pEm, RT_MOVE, 0);
  pEm->pEnemy_neck = (ulong *)&G.Player_Be_flg;
  pEm->Neck_flg = 0;
  pEm->Neck_flg &= ~NECK_SCE;
  pEm->Type &= ~TYPE_DIRECT;
  pEm->Type &= ~TYPE_SCE;
  pEm->Type |= TYPE_PARTNER;
  G.Status_flg |= STAT_SUB_PLAYER;
  pEm->Life = G.Partner_life;
  pEm->Max_life = 200;
  if (pEm->Id == SPL_SHERRY || pEm->Id == SPL_SHERRY2) {
    SPL_MOVE_FLG(pEm) &= ~MOVEF_SEPARATED;
  }
  pSce->Data++;
  return 1;
}

ulong Splc_sce(SCE_TASK *pSce) {
  ENEMY_WORK *pEw;

  pEw = pSce->pWork;
  SET_ROUTINE_01(pEw, RT_SCE, 6);
  pEw->pEnemy_neck = (ulong *)pEw;
  pEw->Neck_flg = 0;
  pEw->Neck_flg |= NECK_SCE;
  pEw->Neck_flg |= NECK_FORWARD;
  pEw->Type |= TYPE_DIRECT;
  pEw->Type |= TYPE_SCE;
  pEw->Type &= ~TYPE_PARTNER;
  G.Status_flg &= ~STAT_SUB_PLAYER;
  pEw->Life = -1;
  pEw->Max_life = -1;
  pSce->Data++;
  return 1;
}

ulong Sce_partner_life_set(SCE_TASK *pSce) {
  G.Partner_poison = 0;
  G.Partner_life = 200;
  G.pEnemy[1]->Life = 200;
  G.pEnemy[1]->Max_life = 200;
  pSce->Data++;
  return 1;
}

ulong Mirror_set(SCE_TASK *pSce) {
  G.Status_flg |= STAT_MIRROR;
  G.Mirror_flg = pSce->Data[1];
  G.Mirror_pos = (short)Get_le16(pSce->Data + 2);
  G.Mirror_min = (short)Get_le16(pSce->Data + 4);
  G.Mirror_max = (short)Get_le16(pSce->Data + 6);
  pSce->Data += 8;
  return 1;
}

ulong Sce_parts_bomb(SCE_TASK *pSce) {
  ENEMY_WORK *pEm;
  uchar *pData;
  PARTS_W *pP_ptr;

  pEm = pSce->pWork;
  pData = pSce->Data;
  pP_ptr = pEm->pSin_parts_ptr + pData[2];
  pP_ptr->Be_flg |= PARTS_BURST;
  pP_ptr->Poly_rgb = pData[3] | (pData[4] << 8) | (pData[5] << 16);
  BOMB_FP(pP_ptr)->Cnt0 = 0;
  BOMB_FP(pP_ptr)->V0_x = (short)Get_le16(pData + 6);
  BOMB_FP(pP_ptr)->V0_z = (short)Get_le16(pData + 8);
  BOMB_FP(pP_ptr)->Gxz = (short)Get_le16(pData + 10);
  BOMB_FP(pP_ptr)->V0_y = (short)Get_le16(pData + 12);
  BOMB_FP(pP_ptr)->G = (short)Get_le16(pData + 14);
  pSce->Data += 16;
  return 1;
}

ulong Sce_parts_down(SCE_TASK *pSce) {
  ENEMY_WORK *pEm;
  uchar *pData;
  PARTS_W *pP_ptr;

  pEm = pSce->pWork;
  pData = pSce->Data;
  pP_ptr = pEm->pSin_parts_ptr + pData[1];
  pP_ptr->Be_flg |= PARTS_FLY_OFF;
  pP_ptr->Timer3 = 0;
  pP_ptr->Old_x = (short)Get_le16(pData + 2);
  pP_ptr->Old_z = (short)Get_le16(pData + 4);
  pP_ptr->Old_y = (short)Get_le16(pData + 6);
  pP_ptr->Timer1 = (short)Get_le16(pData + 8);
  pP_ptr->Old_x2 = (short)Get_le16(pData + 10);
  pP_ptr->Old_y2 = (short)Get_le16(pData + 0xc);
  pP_ptr->Old_z2 = (short)Get_le16(pData + 0xe);
  pSce->Data += 0x10;
  return 1;
}

ulong Col_chg_set(SCE_TASK *pSce) {
  CC_PARTS_WORK *pCcp;
  ulong D0;
  ulong i;
  uchar *pData;

  D0 = Cc_work.Ccol_no;
  for (i = 0; i < D0; i++) {
    pCcp = &Cc_work.Cc_parts[i];
    if ((ENEMY_WORK *)pCcp->pOm == pSce->pWork) {
      goto found;
    }
  }
  goto end;
found:
  pData = pSce->Data;
  pCcp->Cc_ctr = (pCcp->Cc_ctr & 0xc0) | pData[1];
  pCcp->Cc_cnt = pData[2];
  pCcp->Cc_wait = pData[3];
  pCcp->Cc_num = pData[4];
end:
  pSce->Data += 5;
  return 1;
}

#define ST_TYPE_MAP_VIEW 4
#define DOORDEMO_REQ 1

ulong Sce_pl_heal(SCE_TASK *pSce) {
  pSce->Data++;
  G.Player_Life = G.Player_Max_life;
  G.Player_Poison_timer = 0;
  G.Player_Poison_down = 0;
  return 1;
}

ulong Sce_status_set(SCE_TASK *pSce) {
  Game.Stop_bak = G.Stop_flg;
  St.St_type = ST_TYPE_MAP_VIEW;
  G.Status_flg |= STAT_STATUS_SCREEN;
  Game.Doordemo_flg = DOORDEMO_REQ;
  St.Map_view_no = pSce->Data[1];
  pSce->Data += 2;
  return 1;
}

ulong Sce_em_line_ck(SCE_TASK *pSce) {
  uchar *pData;
  VECTOR a;
  VECTOR b;
  ulong n1;
  ulong n2;

  pData = pSce->Data;
  n1 = pData[1];
  n2 = pData[2];
  a.vx = G.pEnemy[n1]->Pos_x;
  a.vy = G.pEnemy[n1]->Pos_y;
  a.vz = G.pEnemy[n1]->Pos_z;
  b.vx = G.pEnemy[n2]->Pos_x;
  b.vy = G.pEnemy[n2]->Pos_y;
  b.vz = G.pEnemy[n2]->Pos_z;
  pSce->Data += 6;
  if (Sca_ck_line(&a, &b, Get_le16(pData + 4), pData[3])) {
    return 0;
  }
  return 1;
}

ulong Sce_poison_ck(SCE_TASK *pSce) {
  pSce->Data++;
  if (G.Player_Poison_timer == 0) {
    return 0;
  }
  return 1;
}

ulong Sce_poison_cure(SCE_TASK *pSce) {
  pSce->Data++;
  *(ulong *)&G.Player_Routine = Swap32(1);
  G.Player_Poison_timer = 0;
  G.Player_Poison_down = 0;
  return 1;
}

ulong Sce_rumble_pulse(SCE_TASK *pSce) {
  uchar *pData;

  pData = pSce->Data;
  Rumble_pulse(Get_le16(pData + 2), Get_le16(pData + 4));
  pSce->Data += 6;
  return 1;
}

ulong Sce_rumble_set(SCE_TASK *pSce) {
  uchar *pData;

  pData = pSce->Data;
  Rumble_set(Get_le16(pData + 2), pData[1], Get_le16(pData + 4));
  pSce->Data += 6;
  return 1;
}

ulong Sce_rumble_ramp(SCE_TASK *pSce) {
  uchar *pData;

  pData = pSce->Data;
  Rumble_ramp(Get_le16(pData + 4), pData[2], pData[3], Get_le16(pData + 6));
  pSce->Data += 8;
  return 1;
}
