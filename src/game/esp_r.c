#include "enemy.h"
#include "byteorder.h"
#include "em_sub.h"
#include "esp.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "oba.h"
#include "pad.h"
#include "sca.h"
#include "sce.h"
#include "sound.h"
#include "sub.h"

typedef struct ESP_AW2 {
  ATTACK_WORK a[2];
} ESP_AW2;

#define PLIGHT_ON 0x1
#define COM_WATERFALL_STOPPED 118

#define GAME_PLIGHT_FLG (Game.Plight_flg)

#define Abs(x) __abs(x)

static inline void Esp_mseq_copy(MSEQUENCE *pS, ESP_WORK *pD) {
  *(long *)&pD->Routine0 = *(long *)&pS->Routine0;
  *(ulong *)&pD->Transx = Swap_half32(Get_le32(&pS->Transx));
  *(long *)&pD->Add_x = *(long *)&pS->Add_x;
  *(ulong *)&pD->Speed_x = Swap_half32(Get_le32(&pS->Speed_x));
  *(ulong *)&pD->Speed_z = Swap_half32(Get_le32(&pS->Speed_z));
  *(ulong *)&pD->Free4 = Swap_half32(Get_le32(&pS->Free4));
}

#define ESP_MSEQ(pD, pS) (*(MSEQUENCE *)(pD) = *(pS), Esp_mseq_copy((pS), (pD)))

void Esp_01(void);
void Esp_02(void);
void Esp_03(void);
void Esp_04(void);
void Esp_05(void);
void Esp_06(void);
void Esp_07(void);
void Esp_08(void);
void Esp_09(void);
void Esp_0a(void);
void Esp_0b(void);
void Esp_0c(void);
void Esp_0d(void);
void Esp_0e(void);
void Esp_0f(void);
void Esp_10(void);
void Esp_11(void);
void Esp_12(void);
void Esp_13(void);
void Esp_14(void);
void Esp_15(void);
void Esp_16(void);
void Esp_17(void);
void Esp_18(void);
void Esp_19(void);
void Esp_1a(void);
void Esp_1b(void);
void Esp_1c(void);
void Esp_1d(void);
void Esp_1e(void);
void Esp_1f(void);
void Esp_20(void);
void Esp_21(void);
void Esp_22(void);
void Esp_23(void);
void Esp_24(void);
void Esp_25(void);
void Esp_26(void);
void Esp_27(void);
void Esp_28(void);
void Esp_29(void);
void Esp_2a(void);
void Esp_2b(void);
void Esp_2c(void);
void Esp_2d(void);
void Esp_2e(void);
void Esp_2f(void);
void Esp_30(void);
void Esp_31(void);
void Esp_32(void);
void Esp_33(void);
void Esp_34(void);
void Esp_35(void);
void Esp_36(void);
void Esp_37(void);
void Esp_38(void);
void Esp_39(void);
void Esp_3a(void);
void Esp_3b(void);
void Esp_3c(void);
void Esp_3d(void);
void Esp_3e(void);
void Esp_3f(void);
void Esp_40(void);
void Esp_41(void);
void Esp_42(void);
void Esp_43(void);
void Esp_44(void);
void Esp_45(void);
void Esp_46(void);
void Esp_47(void);
void Esp_48(void);
void Esp_49(void);
void Esp_4a(void);
void Esp_4b(void);
void Esp_4c(void);
void Esp_4d(void);
void Esp_4e(void);
void Esp_4f(void);
void Esp_50(void);
void Esp_51(void);
void Esp_52(void);
void Esp_53(void);
void Esp_54(void);
void Esp_55(void);
void Esp_56(void);
void Esp_57(void);
void Esp_58(void);
void Esp_59(void);
void Esp_5a(void);
void Esp_5b(void);
void Esp_5c(void);
void Esp_5d(void);
void Esp_5e(void);
void Esp_5f(void);

void dummy(void) {
}

void Esp_01(void) {
  SSEQUENCE *pAnm;

  pESP->Be_flg = pESP->Free3;
  pESP->Tpage |= pESP->Free4;
  pESP->Anm_cnt = pESP->Free0;
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  pESP->Mov_cnt += (char)pESP->Free2;
  ESP_MSEQ(pESP, &pESP->pMoveseq[pESP->Mov_cnt]);
}

void Esp_02(void) {
  SSEQUENCE *pAnm;

  pESP->Be_flg = pESP->Free3;
  pESP->Tpage |= pESP->Free4;
  pESP->Anm_cnt = pESP->Free0 + Rnd() % (pESP->Free5 + 1);
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  pESP->Mov_cnt += (char)pESP->Free2;
  ESP_MSEQ(pESP, &pESP->pMoveseq[pESP->Mov_cnt]);
}

void Esp_03(void) {
  if (pESP->Free1) {
    pESP->Free1--;
    return;
  }
  pESP->Mov_cnt += (char)pESP->Free2;
  ESP_MSEQ(pESP, &pESP->pMoveseq[pESP->Mov_cnt]);
}

void Esp_04(void) {

  if (pESP->Free1) {
    pESP->Free1--;
  } else {
    Esp_01();
  }
}

void Esp_05(void) {
  VECTOR tvec;
  long ground;

  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground && ground < pESP->Pos_y) {
    Esp_call3(ESP_BIT(ESP_SPLASH, 0x1, pESP->Mag), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
    if (pESP->Id == 0x1d) {
      Esp_tblj[pESP->Free0]();
    }
    return;
  }
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  ground = Sca_get_ground(&tvec, 2, 8192, 0);
  if (ground < tvec.vy) {
    Esp_tblj[pESP->Free0]();
    return;
  }
  if (Ground_in_flg) {
    if (ground != (long)Swap_half32(*(long *)&pESP->Free4)) {
      Esp_tblj[pESP->Free0]();
    } else {
      Esp_tblj[pESP->Free1]();
    }
    return;
  }
  *(long *)&pESP->Free4 = Swap_half32(ground);
}

void Esp_06(void) {

  if (pESP->Free0) {
    pESP->Free0--;
  } else {
    pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
  }
}

void Esp_07(void) {
  ulong bits;
  VECTOR vec;

  pESP->Type += pESP->Free1;
  bits = pESP->Free5;
  bits = (bits << 16) + 1;
  vec.vx = pESP->Pos_x;
  vec.vy = pESP->Pos_y;
  vec.vz = pESP->Pos_z;
  if (pESP->Padd0) {
    Snd_se_stad(SE_BIT(SE_ENEM, 31, SE_3D), &vec);
  } else {
    Snd_se_stad(bits, &vec);
    GAME_PLIGHT_FLG = PLIGHT_ON;
  }
  Esp_01();
}

void Esp_08(void) {
  SSEQUENCE *pAnm;

  Esp_01();
  pESP->Transx += Rnd() % 5 << 9;
  pESP->Anm_cnt += Rnd() % 2;
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  pESP->Hot_x += (char)pESP->Free0;
  pESP->Hot_y += (char)pESP->Free1;
  pESP->Hot_z += (char)pESP->Free2;
  pESP->Cdir_x = pESP->Free3 + Rnd() % 5 * 3;
  pESP->Cdir_y = pESP->Free4 + Rnd() % 5 * 3;
}

void Esp_09(void) {
  pESP->Transx += 0x100;
  Esp_14();
}

void Esp_0a(void) {
  SSEQUENCE *pAnm;

  pESP->Be_flg = (ESPF_ON | ESPF_MOVE | ESPF_ANIM);
  pESP->Anm_cnt = pESP->Free3;
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  if (pESP->Type != 6) {
    pESP->Speed_z = Rnd() % 4 * 5;
    pESP->Speed_y -= Rnd() % 3 * 10;
  }
}

void Esp_0b(void) {

  Esp_01();
  pESP->Add_x = pESP->Add_x * pESP->Mag / 3000;
  pESP->Add_y = pESP->Add_y * pESP->Mag / 3000;
  pESP->Add_z = pESP->Add_z * pESP->Mag / 3000;
  pESP->Speed_x = pESP->Speed_x * pESP->Mag / 3000;
  pESP->Speed_y = pESP->Speed_y * pESP->Mag / 3000;
  pESP->Speed_z = pESP->Speed_z * pESP->Mag / 3000;
}

void Esp_0c(void) {
  ESP_WORK *pEsp;
  uchar D0;

  if (pESP->Free2) {
    if (pESP->Padd0 < 10 && (uchar)pESP->Anm_cnt == pESP->Free0) {
      pESP->Padd0++;
      if (pESP->Padd0 > 5) {
        D0 = Esp_call3(ESP_BIT(pESP->Id, pESP->Type, (ulong)(800.0 * (float)pESP->Mag / 1000.0)),
                       (short)pESP->DirY, pESP->pMat, (SVECTOR *)&pESP->Hot_x);
        if (D0 < 255) {
          pEsp = &Esp[D0];
          pEsp->Id2 = pESP->Id2;
          pEsp->Padd0 = pESP->Padd0;
        }
      } else {
        D0 = Esp_call3(ESP_BIT(pESP->Id, pESP->Type, pESP->Mag), (short)pESP->DirY, pESP->pMat,
                       (SVECTOR *)&pESP->Hot_x);
        if (D0 < 255) {
          pEsp = &Esp[D0];
          pEsp->Id2 = pESP->Id2;
          pEsp->Padd0 = pESP->Padd0;
        }
      }
    }
    if (pESP->Anm_cnt > 18) {
      pESP->Mag = pESP->Mag * 980 / 1000;
      pESP->Add_y = 0;
    }
    if (pESP->Anm_cnt > 20) {
      pESP->Speed_y = 0;
    }
  } else if ((uchar)pESP->Anm_cnt == pESP->Free0) {
    D0 = Esp_call3(ESP_BIT(pESP->Id, pESP->Type, pESP->Mag), (short)pESP->DirY, pESP->pMat,
                   (SVECTOR *)&pESP->Hot_x);
    if (D0 < 255) {
      pEsp = &Esp[D0];
      pEsp->Id2 = pESP->Id2;
      pEsp->Padd0 = pESP->Padd0;
    }
  }
}

void Esp_0d(void) {

  pESP->Be_flg = (ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM);
  pESP->Routine0 = 0;
}

void Esp_0e(void) {
  VECTOR tvec;
  VECTOR ev;
  SVECTOR tsvec;
  ATTACK_WORK Aw = {-200, 0, 100, 50};
  uchar *pParts;
  long dirud;
  long dir_y;
  ulong pos_y;
  ulong kyori;
  ulong kosuu;
  ESP_WORK *pEsp;
  ENEMY_WORK *pEnem;
  uchar D0;

  switch (pESP->Free0) {
    case 0:
      pESP->Be_flg = pESP->Free3;
      GAME_PLIGHT_FLG = PLIGHT_ON;
      tvec.vx = pESP->Pos_x;
      tvec.vy = pESP->Pos_y;
      tvec.vz = pESP->Pos_z;
      Snd_se_stad(SE_BIT(SE_ARMS, 16, SE_3D), &tvec);
      pEnem = (ENEMY_WORK *)Swap_half32(*(ulong *)&PL->Sce_free2);
      ev.vx = pEnem->Atd[0].X;
      ev.vy = pEnem->Atd[0].Y;
      ev.vz = pEnem->Atd[0].Z;
      Pos_em_at_ck(&ev, pESP->DirY, &Aw, 0x3000e);
      dirud = 0;
      if (pEnem->Atd[0].Y > tvec.vy) {
        dirud = (pEnem->Atd[0].Y - tvec.vy) * 20 / 100;
      } else if (pEnem->Atd[0].Y < tvec.vy) {
        dirud = (tvec.vy - pEnem->Atd[0].Y) * 20 / 100;
      }
      tvec.vx = Abs(pEnem->Atd[0].X - pESP->Pos_x);
      tvec.vy = Abs(pEnem->Atd[0].Y - pESP->Pos_y);
      tvec.vz = Abs(pEnem->Atd[0].Z - pESP->Pos_z);
      kyori = SquareRoot0(tvec.vy * tvec.vy + SquareRoot0(tvec.vx * tvec.vx + tvec.vz * tvec.vz) *
                                                  SquareRoot0(tvec.vx * tvec.vx + tvec.vz * tvec.vz));
      dir_y = Snd_se_dir_ck(pESP->Pos_x, pESP->Pos_z, pEnem->Atd[0].X, pEnem->Atd[0].Z) - pESP->DirY;
      tsvec.vx = pESP->Hot_x;
      tsvec.vy = pESP->Hot_y;
      tsvec.vz = pESP->Hot_z;
      kosuu = kyori / 432;
      if (!kosuu) {
        kosuu = 1;
      }
      pos_y = (pEnem->Atd[0].Y - pESP->Pos_y) / kosuu;
      pParts = (uchar *)PL->pSin_parts_ptr + 0x764;
      do {
        kosuu--;
        D0 = Esp_call3(ESP_BIT(ESP_SPARK, 0x1, 0x2600), (short)dir_y, &pESP->m, &tsvec);
        if (D0 < 255) {
          pEsp = &Esp[D0];
          pEsp->Cdir_x = Rnd() % 30 * 10 - 150;
          pEsp->Cdir_y = Rnd() % 50 * 40 - 1000;
          pEsp->Cdir_z = Rnd() % 20 * 30 + 824 + ((Rnd() & 2) ? 2048 : 0) + dirud;
        } else {
          kosuu = 0;
        }
        tsvec.vy += 432;
        tsvec.vx -= (short)pos_y;
      } while (kosuu != 0);
      Fade_set(256, 0, 7, 1);
      Fade_adjust(0, 8192, 0x80808000, 0);
      break;
    case 1:
      Fade_adjust(0, 6144, 0x80808000, 0);
      break;
    case 2:
      Fade_adjust(0, 5632, 0x80808000, 0);
      break;
    case 3:
      Fade_off(0);
      break;
    case 4:
      Fade_set(256, 0, 7, 1);
      Fade_adjust(0, 5120, 0x80808000, 0);
      break;
    case 5:
      Fade_adjust(0, 4608, 0x80808000, 0);
      break;
    case 6:
      Fade_off(0);
      pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
      break;
    case 7:
      break;
  }
  pESP->Free0++;
}

void Esp_0f(void) {
  long ground;
  long attack;
  VECTOR tvec;
  ATTACK_WORK Aw = {-1400, 0, 350, 250};

  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground && ground < pESP->Pos_y) {
    pESP->Pos_y += 500;
    Esp_call3(ESP_BIT(ESP_SPLASH, 0x5, 0x1c00), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    Esp_tblj[pESP->Free0 + pESP->Padd0]();
    return;
  }
  pESP->Free2--;
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  ground = Sca_get_ground(&tvec, 2, 0x2000, 0);
  *(long *)&pESP->Free4 = Swap_half32(ground - 10);
  tvec.vy += 1000;
  attack = Pos_em_at_ck(&tvec, pESP->DirY, &Aw, pESP->Padd0 + 0x30009);
  tvec.vy -= 2000;
  attack += Pos_em_at_ck(&tvec, pESP->DirY, &Aw, pESP->Padd0 + 0x30009);
  if (attack || !pESP->Free2) {
    pESP->Be_flg |= ESPF_IMPACT;
    G.Wep_hit_pos.vx = pESP->Pos_x;
    G.Wep_hit_pos.vy = pESP->Pos_y;
    G.Wep_hit_pos.vz = pESP->Pos_z;
    Esp_tblj[pESP->Free0 + pESP->Padd0]();
  } else if (Ground_in_flg) {
    pESP->Speed_x -= pESP->Add_x;
    pESP->Speed_y -= pESP->Add_y;
    pESP->Speed_z -= pESP->Add_z;
    pESP->Mov_x -= pESP->Speed_x;
    pESP->Mov_y -= pESP->Speed_y;
    pESP->Mov_z -= pESP->Speed_z;
    pESP->Speed_x -= pESP->Add_x;
    pESP->Speed_y -= pESP->Add_y;
    pESP->Speed_z -= pESP->Add_z;
    pESP->Mov_x -= pESP->Speed_x / 3;
    pESP->Mov_y -= pESP->Speed_y / 3;
    pESP->Mov_z -= pESP->Speed_z / 3;
    Esp_pos_calc();
    Esp_tblj[pESP->Free1 + pESP->Padd0]();
  }
}

void Esp_10(void) {
  VECTOR tvec;

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  *(long *)&pESP->Free4 = Swap_half32(Sca_get_ground(&tvec, 2, 8192, 0));
  pESP->Routine0 = pESP->Free2;
  pESP->Routine1 = 5;
}

void Esp_11(void) {
  SSEQUENCE *pAnm;

  pESP->Padd0 = (char)((PL->Type & PL_TYPE_WEAPON_MASK) - 9);
  pESP->Routine0 = 0x16;
  pESP->Routine1 = 15;
  pESP->Be_flg = (ESPF_ON | ESPF_DISP | ESPF_SEMI | ESPF_LOCAL | ESPF_MOVE | ESPF_ANIM);
  pESP->Tpage |= 0x20;
  pESP->Anm_cnt = 18;
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  if ((PL->Type & 0x1f) == ITEM_G_LAUNCHER_GRENADE) {
    pESP->Free2 = Rnd() % 3 + 10;
  } else if (*(ushort *)&PL->Status_flg & 0x80000000) {
    pESP->Free2 = 10;
  } else {
    pESP->Free2 = 15;
  }
  Esp_0f();
}

void Esp_12(void) {
  pESP->Transx += 0x100;
}

void Esp_13(void) {

  if (pESP->Padd2) {
    if (pESP->Free5 > 15 && pESP->Transx > 0x1000) {
      Esp_28();
    }
    pESP->Free5++;
  }
  switch (pESP->Padd0) {
    case 0:
      pESP->Be_flg = pESP->Routine0 = pESP->Routine0 = 0; /* sic */
      break;
    case 1:
      if (pESP->Padd1) {
        pESP->Padd1--;
        pESP->Transx = pESP->Transx * 990U / 1000;
        pESP->Transy = pESP->Transy * 980U / 1000;
      } else {
        pESP->Padd0 = 0;
      }
      break;
    case 2:
      if (pESP->Padd1) {
        pESP->Padd1--;
        pESP->Transx = pESP->Transx * 1009U / 1000;
        pESP->Transy = pESP->Transy * 1002U / 1000;
      } else {
        pESP->Padd0 = 1;
        pESP->Padd1 = Rnd() % 11 + 90;
      }
      break;
    case 3:
      if (pESP->Padd1) {
        pESP->Padd1--;
      } else {
        pESP->Padd0 = 2;
        pESP->Padd1 = Rnd() % 8 + 30;
      }
      break;
  }
}

void Esp_14(void) {
  VECTOR tvec;
  long ground;

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  ground = Sca_get_ground(&tvec, 2, 0x2000, 0);
  if (Ground_in_flg) {
    pESP->Be_flg = pESP->Routine0 = pESP->Routine0 = 0; /* sic */
  }
}

void Esp_15(void) {
  if (pESP->Free0) {
    if (pESP->Free0 % 2 == 0 && pESP->Pos_x + pESP->Pos_y + pESP->Pos_z != 0) {
      Esp_call3(ESP_BIT(ESP_SMOKE, 0x9, pESP->Mag + 0xb00), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    }
    pESP->Free0--;
  }
}

void Esp_16(void) {
  Esp_call3(ESP_BIT(ESP_SMOKE, 0xb, (ulong)(150.0 * (float)pESP->Mag / 100.0)), 0, &GsIDMATRIX,
            (SVECTOR *)&pESP->Pos_x);
}

void Esp_17(void) {
  Esp_call3(ESP_BIT(ESP_SMOKE, 0xa, 0x1800), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
}

void Esp_18(void) {
  VECTOR tvec;
  ATTACK_WORK Aw = {-800, 0, 400, 200};

  if (pESP->Pos_x > 32000 || pESP->Pos_z > 32000) {
    pESP->Be_flg = pESP->Routine0 = pESP->Routine0 = 0; /* sic */
  }
  if (pESP->Pos_x < -32000 || pESP->Pos_z < -32000) {
    pESP->Be_flg = pESP->Routine0 = pESP->Routine0 = 0; /* sic */
  }
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  if (Pos_em_at_ck(&tvec, pESP->DirY, &Aw, 0x30011)) {
    G.Wep_hit_pos.vx = pESP->Pos_x;
    G.Wep_hit_pos.vy = pESP->Pos_y;
    G.Wep_hit_pos.vz = pESP->Pos_z;
    Esp_tblj[pESP->Free0]();
    return;
  }
  tvec.vy = Sca_get_ground(&tvec, 2, 0x2000, 0);
  *(long *)&pESP->Free4 = Swap_half32(tvec.vy - 10);
  if (Pos_em_at_ck(&tvec, pESP->DirY, &Aw, 0x20011)) {
    Esp_tblj[pESP->Free0]();
    return;
  }
  if (Ground_in_flg) {
    pESP->Speed_x -= pESP->Add_x;
    pESP->Speed_y -= pESP->Add_y;
    pESP->Speed_z -= pESP->Add_z;
    pESP->Mov_x -= pESP->Speed_x;
    pESP->Mov_y -= pESP->Speed_y;
    pESP->Mov_z -= pESP->Speed_z;
    pESP->Speed_x -= pESP->Add_x;
    pESP->Speed_y -= pESP->Add_y;
    pESP->Speed_z -= pESP->Add_z;
    pESP->Mov_x -= pESP->Speed_x / 3;
    pESP->Mov_y -= pESP->Speed_y / 3;
    pESP->Mov_z -= pESP->Speed_z / 3;
    Esp_pos_calc();
    Esp_tblj[pESP->Free1]();
  }
}

void Esp_19(void) {
  long ground;

  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground && ground < pESP->Pos_y) {
    pESP->Be_flg = pESP->Routine0 = pESP->Routine0 = 0; /* sic: Routine1 is not cleared */
  }
}

void Esp_1a(void) {
  pESP->Transx += (short)pESP->Free3;
  pESP->Transy += (short)pESP->Free4;
}

void Esp_1b(void) {
  VECTOR tvec;
  SSEQUENCE *pAnm;

  pESP->Be_flg = (ESPF_ON | ESPF_DISP | ESPF_SEMI | ESPF_MOVE | ESPF_ANIM);
  pESP->Tpage |= 0x20;
  pESP->Anm_cnt = Rnd() % 3;
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  *(long *)&pESP->Free4 = Swap_half32(Sca_get_ground(&tvec, 2, 8192, 0));
  pESP->Routine0 = 58;
  pESP->Routine1 = 28;
  pESP->Padd0 = 2;
  pESP->Padd1 = Rnd() % 3 + 8;
}

void Esp_1c(void) {
  VECTOR tvec;
  long ground;

  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground) {
      if (ground < pESP->Pos_y) {
      pESP->Be_flg = pESP->Routine0 = pESP->Routine0 = 0; /* sic */
    }
  }
  if (pESP->Speed_x < 0) {
    pESP->Speed_x = pESP->Add_x = 0;
  }
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y - 900;
  tvec.vz = pESP->Pos_z;
  ground = Sca_get_ground(&tvec, 2, 8192, 0);
  tvec.vy += 900;
  if (ground < tvec.vy) {
    Esp_tblj[pESP->Free0]();
  } else {
    if (Ground_in_flg) {
      if (ground != Swap_half32(*(long *)&pESP->Free4)) {
        Esp_tblj[pESP->Free0]();
      } else {
        Esp_tblj[pESP->Free1]();
      }
    }
    *(long *)&pESP->Free4 = Swap_half32(ground);
  }
}

void Esp_1d(void) {
  VECTOR tvec;
  uchar D0;

  if (pESP->Speed_x <= 0) {
    pESP->Speed_x = pESP->Add_x = 0;
  } else if (pESP->Speed_x > 60 && pESP->Free0 % 15 == 0) {
    D0 = Esp_call3(ESP_BIT(ESP_FIRE, 0x4, (ulong)(4.0 * (float)pESP->Mag / 5.0)), (short)pESP->DirY, &GsIDMATRIX,
                   (SVECTOR *)&pESP->Pos_x);
    if (D0 < 255) {
      Esp[D0].Padd2 = 1;
    }
  }
  pESP->Free0++;
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y - 100;
  tvec.vz = pESP->Pos_z;
  Sca_get_ground(&tvec, 2, 0x2000, 0);
  if (Ground_in_flg) {
    Esp_tblj[pESP->Free1]();
  }
}

void Esp_1e(void) {
  Esp_02();
  if (pESP->Type == 4) {
    pESP->Padd0 = 2;
    pESP->Padd1 = Rnd() % 8 + 2;
  } else {
    pESP->Padd0 = 3;
    pESP->Padd1 = Rnd() % 6 * 50 + 700;
  }
}

void Esp_1f(void) {
  uchar D0;

  if (pESP->Padd1 > 3) {
    if (pESP->Padd0) {
      if (pESP->Padd0 < 3) {
        D0 = Esp_call3(ESP_BIT(ESP_POISON2, 0x0, pESP->Mag), (short)pESP->DirY, pESP->pMat, (SVECTOR *)&pESP->Hot_x);
        if (D0 < 255) {
          Esp[D0].Padd0 = pESP->Padd0 + 1;
        }
      }
    } else {
      D0 = Esp_call3(ESP_BIT(ESP_POISON2, 0x0, pESP->Mag), (short)pESP->DirY, pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      if (D0 < 255) {
        Esp[D0].Padd0 = 1;
        Esp[D0].Padd1 = 1;
      }
    }
    Esp_10();
    pESP->Routine1 = 53;
  } else {
    pESP->Padd1++;
  }
}

void Esp_20(void) {
  VECTOR tvec;
  ENEMY_WORK *pAem;

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  pAem = (ENEMY_WORK *)Pos_pl_at_ck(&tvec, 800, 20);
  if (pAem) {
    if (pAem->Id < 16) {
      if (pESP->Type & 8) {
        PL->Damage_cnt |= DAMAGE_LOCK;
        G.Player_Poison_timer = 5400;
        G.Player_Poison_down = 30;
      }
      Rumble_pulse(8, 0);
      Rumble_ramp(14, 180, 60, 0);
    } else if (pESP->Type & 8) {
      G.Partner_poison |= 1;
    }
    Esp_tblj[pESP->Free0]();
  } else {
    if (pESP->Padd0 < 20) {
      pESP->Transx += pESP->Transx * 38U / 1000;
      pESP->Padd0++;
    } else {
      pESP->Transx = pESP->Transx;
    }
    pESP->Transy += pESP->Transy * 5 / 1000;
  }
}

void Esp_21(void) {
  SSEQUENCE *pAnm;

  if (pESP->Free1) {
    pESP->Free1--;
    if (pESP->Anm_cnt == 18) {
      pESP->Be_flg = ESPF_ON;
      pESP->Anm_cnt = 11;
      pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
      pESP->Anm_time = pAnm->Time;
    }
  } else {
    pESP->Be_flg = (ESPF_ON | ESPF_DISP | ESPF_SEMI | ESPF_FOLLOW | ESPF_MOVE | ESPF_ANIM);
    pESP->Free1 = Rnd() % 30 + 60;
  }
}

void Esp_22(void) {
  if (pESP->Free3) {
    if ((short)pESP->Speed_y < (short)pESP->Padd2) {
      pESP->Speed_x = (Rnd() % 70 + 50) * (char)pESP->Padd1;
      pESP->Speed_z = (Rnd() % 50) * (char)pESP->Padd1;
      pESP->Speed_y = (short)(Rnd() % 20 + 40);
      pESP->Padd2 = (short)pESP->Speed_y * -3 / 10;
      pESP->Padd1 *= -1;
      pESP->Free3 = 0;
    }
  } else if (pESP->Speed_y < 1) {
    pESP->Free3 = 1;
  }
}

void Esp_23(void) {

  pESP->Be_flg = pESP->Routine0 = pESP->Routine0 = 0; /* sic: Routine1 is not cleared */
}

void Esp_24(void) {
  pESP->Speed_x = (Rnd() % 70 + 50) * (char)pESP->Padd1;
  pESP->Speed_z = (Rnd() % 50) * (char)pESP->Padd1;
  pESP->Speed_y = (short)(Rnd() % 20 + 40);
  pESP->Padd2 = (short)pESP->Speed_y * -3 / 10;
  pESP->Padd1 *= -1;
  *(long *)&pESP->Pos_x = *(long *)&pESP->Old_x;
  pESP->Pos_z = pESP->Old_z;
}

void Esp_25(void) {
  SSEQUENCE *pAnm;

  *(ulong *)&pESP->Routine0 = 0;
  pESP->Add_x = pESP->Add_y = 0;
  pESP->Speed_x = pESP->Speed_y = 0;
  pESP->Anm_cnt = 6;
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  pESP->Be_flg &= ESPF_ON | ESPF_DISP | ESPF_ANIM;
}

void Esp_26(void) {

  pESP->Free1 = 0;
  pESP->Speed_x = 0;
  pESP->Add_x = 0;
}

void Esp_27(void) {
  pESP->Routine0 = 84;
  pESP->Routine1 = 0;
  Esp_call3(ESP_BIT(ESP_GLASS, 0x0, pESP->Mag), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
}

void Esp_28(void) {
  VECTOR tvec;
  ATTACK_WORK Aw = {-600, 0, 300, 150};

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y - 100;
  tvec.vz = pESP->Pos_z;
  if (Pos_em_at_ck(&tvec, pESP->DirY, &Aw, 0x2002000a)) {
    Esp_32();
  }
}

void Esp_29(void) {
  Esp_call3(ESP_BIT(ESP_FLESH, pESP->Free0, 0x800), (short)(Rnd() << 4), pESP->pMat, (SVECTOR *)&pESP->Hot_x);
  Esp_call3(ESP_BIT(ESP_FLESH, pESP->Free0 + 1, 0x1000), (short)(Rnd() << 4), pESP->pMat, (SVECTOR *)&pESP->Hot_x);
  Esp_call3(ESP_BIT(ESP_FLESH, pESP->Free0 + 2, 0xc00), (short)(Rnd() << 4), pESP->pMat, (SVECTOR *)&pESP->Hot_x);
  pESP->Routine0 = 42;
}

void Esp_2a(void) {
  Esp_call3(ESP_BIT(ESP_FLESH, pESP->Free0 + 3, 0xc00), (short)(Rnd() << 4), pESP->pMat, (SVECTOR *)&pESP->Hot_x);
  Esp_call3(ESP_BIT(ESP_FLESH, pESP->Free0 + 4, 0xa00), (short)(Rnd() << 4), pESP->pMat, (SVECTOR *)&pESP->Hot_x);
  pESP->Routine0 = 0;
}

void Esp_2b(void) {
  SSEQUENCE *pAnm;

  pESP->Routine0 = 0;
  pESP->Routine1 = 0;
  pESP->Pos_y = Swap_half32(*(long *)&pESP->Free4);
  pESP->Anm_cnt = 30;
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  pESP->Be_flg &= 0xfffd;
}

void Esp_2c(void) {
  VECTOR Pos;
  ulong Se;

  pESP->Free0 = 0x23;
  pESP->Speed_x = pESP->Speed_x * 60 / 100;
  pESP->Speed_y = pESP->Speed_y * -40 / 100;
  pESP->Speed_z = Rnd() % 4 * 3;
  Se = pESP->Free3;
  Se = (Se << 16) + 1;
  Pos.vx = pESP->Pos_x;
  Pos.vy = pESP->Pos_y;
  Pos.vz = pESP->Pos_z;
  Snd_se_stad(Se, &Pos);
}

void Esp_2d(void) {
  ulong bits;
  VECTOR vec;

  pESP->Free1 = 35;
  pESP->Speed_x *= -1;
  pESP->Speed_z = Rnd() % 4 * 3;
  bits = pESP->Free3;
  bits = (bits << 16) + 1;
  vec.vx = pESP->Pos_x;
  vec.vy = pESP->Pos_y;
  vec.vz = pESP->Pos_z;
  Snd_se_stad(bits, &vec);
}

void Esp_2e(void) {

  pESP->Free0 = 0;
  pESP->Add_y = 0;
  pESP->Speed_y = 0;
  pESP->Routine0 = 19;
  pESP->Routine1 = 29;
  pESP->Speed_x = 180;
  pESP->Add_x = -10 - Rnd() % 11;
  pESP->Padd1 = Rnd() % 8 + 38;
  pESP->Free3 &= 0xfffe;
}

void Esp_2f(void) {
  VECTOR tvec;
  ATTACK_WORK Aw[2] = {{-2000, 0, 1000, 500}, {-1000, 0, 500, 250}};
  ushort Ofs;

  switch (pESP->Free3) {
    case 0:
      Ofs = (pESP->Type - 12) * 0xa00;
      tvec.vx = pESP->Pos_x;
      tvec.vy = pESP->Pos_y;
      tvec.vz = pESP->Pos_z;
      pESP->Be_flg = (ESPF_ON | ESPF_LOCAL);
      pESP->Routine0 = 0;
      pESP->Routine1 = 47;
      if (pESP->Type == 12) {
        Snd_se_stad(SE_BIT(SE_ARMS, 17, SE_3D), &tvec);
        Pos_em_at_ck(&tvec, pESP->DirY, &Aw[pESP->Type - 12], 0x10020009);
        tvec.vy += 900;
        Pos_em_at_ck(&tvec, pESP->DirY, &Aw[pESP->Type - 12], 0x10020009);
      } else {
        Snd_se_stad(SE_BIT(SE_ARMS, 20, SE_3D), &tvec);
      }
      if (pESP->Free2 == 255) {
        pESP->Pos_y -= 470;
      }
      Esp_call3(ESP_BIT(ESP_SMOKE, 0x1f, Ofs + 0x1700), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      Esp_call3(ESP_BIT(ESP_EXPLOSION, 0xc, Ofs + 0x1f00), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      Esp_call3(ESP_BIT(ESP_EXPLOSION, 0x1d, Ofs + 0x1700), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      pESP->Free3 = 1;
      break;
    case 1:
      pESP->Free3 = 2;
      break;
    case 2:
      pESP->Free3 = 3;
      break;
    case 3:
      pESP->Free3 = 4;
      break;
    case 4:
      Ofs = (pESP->Type - 12) * 0x1000;
      if (pESP->Free2 == 255) {
        pESP->Pos_y -= 600;
      }
      Esp_call3(ESP_BIT(ESP_EXPLOSION, 0x15, 0x2700), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
      break;
  }
}

void Esp_30(void) {
  VECTOR tvec;
  ESP_AW2 Aw = {{{-1200, 0, 600, 300}, {-600, 0, 300, 150}}};
  uchar D0;

  switch (pESP->Free3) {
    case 0:
      tvec.vx = pESP->m.t[0];
      tvec.vy = pESP->m.t[1];
      tvec.vz = pESP->m.t[2];
      pESP->m.t[0] = pESP->Pos_x;
      pESP->m.t[1] = pESP->Pos_y;
      pESP->m.t[2] = pESP->Pos_z;
      pESP->Free3 = 1;
      pESP->Be_flg = ESPF_ON;
      pESP->Routine0 = 0;
      pESP->Routine1 = 48;
      Snd_se_stad(SE_BIT(SE_ARMS, 18, SE_3D), (VECTOR *)pESP->m.t);
      if (!(pESP->Be_flg & ESPF_IMPACT)) {
        Pos_em_at_ck((VECTOR *)pESP->m.t, pESP->DirY, &Aw.a[0], 0x2000a);
        tvec.vy += 1800;
        Pos_em_at_ck((VECTOR *)pESP->m.t, pESP->DirY, &Aw.a[0], 0x2000a);
        tvec.vy += 1800;
        Esp_call3(ESP_BIT(ESP_EXPLOSION, 0xc, 0x2800), 0, &pESP->m, 0);
        Esp_call3(ESP_BIT(ESP_EXPLOSION, 0x1d, 0x2700), 0, &pESP->m, 0);
        D0 = Esp_call3(ESP_BIT(ESP_FIRE, 0x5, Rnd() % 8 * 768 + 0x1c00), (short)(pESP->DirY + Rnd() % 40),
                       &pESP->m, 0);
        if (D0 < 255) {
          Esp[D0].Speed_x += Rnd() % 25;
          Esp[D0].Add_y += Rnd() % 8;
          Esp[D0].Padd2 = 1;
        }
        D0 = Esp_call3(ESP_BIT(ESP_FIRE, 0x5, Rnd() % 8 * 768 + 0x1c00), (short)(pESP->DirY + Rnd() % 80 + 400),
                       &pESP->m, 0);
        if (D0 < 255) {
          Esp[D0].Speed_x += Rnd() % 25;
          Esp[D0].Add_y += Rnd() % 8;
          Esp[D0].Padd2 = 1;
        }
        D0 = Esp_call3(ESP_BIT(ESP_FIRE, 0x5, Rnd() % 8 * 768 + 0x1c00), (short)(pESP->DirY + Rnd() % 80 - 400),
                       &pESP->m, 0);
        if (D0 < 255) {
          Esp[D0].Speed_x += Rnd() % 25;
          Esp[D0].Add_y += Rnd() % 8;
          Esp[D0].Padd2 = 1;
        }
      } else {
        Pos_em_at_ck((VECTOR *)pESP->m.t, pESP->DirY, &Aw.a[1], 0x2000a);
        tvec.vy -= 1800;
        Pos_em_at_ck((VECTOR *)pESP->m.t, pESP->DirY, &Aw.a[1], 0x2000a);
        tvec.vy += 1800;
        Esp_call3(ESP_BIT(ESP_EXPLOSION, 0xc, 0x2800), 0, &pESP->m, 0);
        Esp_call3(ESP_BIT(ESP_EXPLOSION, 0x1d, 0x2700), 0, &pESP->m, 0);
      }
      pESP->m.t[0] = tvec.vx;
      pESP->m.t[1] = tvec.vy;
      pESP->m.t[2] = tvec.vz;
      break;
    case 1:
      pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
      break;
  }
}

void Esp_31(void) {
  VECTOR tvec;
  ESP_AW2 Aw = {{{-1200, 0, 600, 300}, {-600, 0, 300, 150}}};

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  switch (pESP->Free3) {
    case 0:
      pESP->Free3 = 1;
      pESP->Be_flg = (ESPF_ON | ESPF_LOCAL | ESPF_MOVE | ESPF_ANIM);
      pESP->Routine0 = 0;
      pESP->Routine1 = 49;
      Snd_se_stad(SE_BIT(SE_ARMS, 19, SE_3D), &tvec);
      if (!(pESP->Be_flg & ESPF_IMPACT)) {
        Pos_em_at_ck(&tvec, pESP->DirY, &Aw.a[0], 0x1002000b);
        tvec.vy += 1800;
        Pos_em_at_ck(&tvec, pESP->DirY, &Aw.a[0], 0x1002000b);
      } else {
        Pos_em_at_ck(&tvec, pESP->DirY, &Aw.a[1], 0x1002000b);
        tvec.vy += 1800;
        Pos_em_at_ck(&tvec, pESP->DirY, &Aw.a[1], 0x1002000b);
      }
      if (pESP->Free2 == 255) {
        pESP->Pos_y -= 470;
        pESP->Speed_x = 0;
        pESP->Speed_y = 240;
        pESP->Add_x = 0;
        pESP->Add_y = 0;
      } else {
        pESP->Speed_x = 0;
        pESP->Speed_y = 240;
        pESP->Add_x = -23;
        pESP->Add_y = 0;
      }
      Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x2000), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      Esp_call3(ESP_BIT(ESP_EXPLOSION, 0xc, 0x2000), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      Esp_call3(ESP_BIT(ESP_EXPLOSION, 0x1d, 0x1800), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      break;
    case 1:
      pESP->Free3 = 2;
      if (pESP->Free2 == 255) {
        pESP->Pos_y -= 600;
      }
      Esp_call3(ESP_BIT(ESP_SMOKE, 0x1f, 0x2000), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      if (pESP->Free2 == 255) {
        pESP->Pos_y -= 470;
      }
      break;
    case 2:
      pESP->Free3 = 3;
      if (pESP->Free2 == 255) {
        pESP->Pos_y -= 600;
      }
      Esp_call3(ESP_BIT(ESP_SMOKE, 0x14, 0x2000), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      break;
    case 3:
      pESP->Free3 = 4;
      if (pESP->Free2 == 255) {
        pESP->Pos_y -= 600;
      }
      Esp_call3(ESP_BIT(ESP_EXPLOSION, 0xd, 0x2800), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      break;
    case 4:
      if (pESP->Free2 == 255) {
        pESP->Pos_y -= 600;
      }
      Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x2000), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
      break;
  }
}

void Esp_32(void) {
  pESP->Free0 = 64;
  pESP->Free1 = 0;
  pESP->Speed_x = 0;
  pESP->Add_x = 0;
  pESP->Free3 &= 0xfffd;
}

void Esp_33(void) {
  VECTOR vec;

  vec.vx = pESP->Pos_x;
  vec.vy = pESP->Pos_y;
  vec.vz = pESP->Pos_z;
  Snd_se_stad(SE_BIT(SE_ENEM, 6, SE_3D), &vec);
  Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x1400), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
  pESP->Add_x = pESP->Add_y = 0;
  pESP->Speed_x = pESP->Speed_y = 0;
  *(ulong *)&pESP->Routine0 = 0;
}

void Esp_34(void) {
  VECTOR tvec;

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  Snd_se_stad(SE_BIT(SE_ENEM, 4, SE_3D), &tvec);
  pESP->Anm_cnt = 13;
  pESP->Anm_time = 2;
  Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x2800), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
  pESP->Add_x = pESP->Add_y = 0;
  pESP->Speed_x = pESP->Speed_y = 0;
  pESP->Be_flg = (ESPF_ON | ESPF_DISP | ESPF_SEMI | ESPF_ANIM);
  *(ulong *)&pESP->Routine0 = 0;
}

void Esp_35(void) {
  VECTOR tvec;
  long ground;
  ENEMY_WORK *pAem;

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground && ground < pESP->Pos_y) {
    Esp_tblj[pESP->Free0]();
  } else {
  ground = Sca_get_ground(&tvec, 2, 8192, 0);
  pAem = (ENEMY_WORK *)Pos_pl_at_ck(&tvec, 500, 5);
  if (pAem) {
    if (pAem->Be_flg & BE_SE_ALT) {
      Snd_se_stad(SE_BIT(SE_ENEM, 22, SE_3D), &tvec);
    } else {
      Snd_se_stad(SE_BIT(SE_ENEM, 6, SE_3D), &tvec);
    }
    if (pAem->Id < 16) {
      Rumble_pulse(8, 0);
      Rumble_ramp(14, 180, 60, 0);
    }
    return;
  }
  if (ground < tvec.vy) {
    Esp_tblj[pESP->Free0]();
  } else {
    if (Ground_in_flg) {
      if (ground != Swap_half32(*(long *)&pESP->Free4)) {
        Esp_tblj[pESP->Free0]();
      } else {
        Esp_tblj[pESP->Free1]();
      }
    }
    *(long *)&pESP->Free4 = Swap_half32(ground);
  }
  }
}

void Esp_36(void) {
  Esp_10();
  pESP->Routine1 = 56;
  pESP->Cdir_y = pESP->Free3;
}

void Esp_37(void) {
  if (pESP->Padd0 < 20) {
    pESP->Transx -= pESP->Transx * 50U / 1000;
    pESP->Transy += pESP->Transy * 90U / 1000;
    pESP->Padd0++;
  } else {
    pESP->Transx -= pESP->Transx * 5U / 1000;
    pESP->Transy += pESP->Transy * 10U / 1000;
  }
}

void Esp_38(void) {
  VECTOR tvec;
  long ground;
  ENEMY_WORK *pAem;

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  pAem = (ENEMY_WORK *)Pos_pl_at_ck(&tvec, 600, 20);
  if (pAem) {
    if (pAem->Id < 16) {
      if (pESP->Type & 8) {
        PL->Damage_cnt |= DAMAGE_LOCK;
        G.Player_Poison_timer = 5400;
        G.Player_Poison_down = 30;
      }
      Rumble_pulse(8, 0);
      Rumble_ramp(14, 180, 60, 0);
    } else if (pESP->Type & 8) {
      G.Partner_poison |= 1;
    }
    Esp_tblj[pESP->Free0]();
    return;
  }
  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground && ground < pESP->Pos_y) {
    Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x2800), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    Esp_tblj[pESP->Free0]();
    return;
  }
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y + 700;
  tvec.vz = pESP->Pos_z;
  ground = Sca_get_ground(&tvec, 2, 8192, 0);
  if (ground < tvec.vy) {
    Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x2800), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    Esp_tblj[pESP->Free0]();
    return;
  }
  if (Ground_in_flg) {
    if (ground != Swap_half32(*(long *)&pESP->Free4)) {
      Esp_tblj[pESP->Free0]();
    } else {
      Esp_tblj[pESP->Free1]();
    }
  }
  *(long *)&pESP->Free4 = Swap_half32(ground);
}

void Esp_39(void) {
  VECTOR tvec;
  long ground;

  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground && ground < pESP->Pos_y) {
    pESP->Add_y = 0;
    pESP->Speed_y = 0;
    pESP->Pos_y = ground;
  }
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  ground = Sca_get_ground(&tvec, 2, 8192, 0);
  if (ground < tvec.vy) {
    pESP->Add_y = 0;
    pESP->Speed_y = 0;
  }
  if (pESP->Transy > 4096) {
    pESP->Routine0 = 0;
    pESP->Routine1 = 57;
    pESP->Transx += pESP->Transx * 100U / 1000;
    pESP->Transy -= pESP->Transy * 300U / 1000;
  } else {
    pESP->Transx = 4352;
    pESP->Transy = 2560;
    pESP->Mag += pESP->Mag * 30 / 100;
    Esp_34();
  }
}

void Esp_3a(void) {
  switch (pESP->Padd0) {
    case 0:
      pESP->Be_flg = pESP->Routine0 = pESP->Routine0 = 0; /* sic */
      break;
    case 1:
      if (pESP->Padd1) {
        pESP->Padd1--;
        pESP->Transx = pESP->Transx * 880U / 1000;
        pESP->Transy = pESP->Transy * 800U / 1000;
      } else {
        pESP->Padd0 = 0;
      }
      break;
    case 2:
      if (pESP->Padd1) {
        pESP->Padd1--;
        pESP->Transx = pESP->Transx * 1010U / 1000;
        pESP->Transy = pESP->Transy * 1007U / 1000;
      } else {
        pESP->Padd0 = 1;
        pESP->Padd1 = Rnd() % 2 + 2;
      }
      break;
  }
}

void Esp_3b(void) {
  Esp_02();
  pESP->Padd0 = 2;
  pESP->Padd1 = Rnd() % 4 + 10;
}

void Esp_3c(void) {
  pESP->Mag += 0x87;
}

void Esp_3d(void) {
  VECTOR tvec;
  ATTACK_WORK Aw = {-800, 0, 400, 200};
  ENEMY_WORK *pAem;

  if (pESP->Anm_cnt <= 5) {
    return;
  }
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  pAem = (ENEMY_WORK *)Pos_pl_at_ck(&tvec, 500, 5);
  if (pAem) {
    Snd_se_stad(SE_BIT(SE_ENEM, 29, SE_3D), &tvec);
    Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x2000), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    if (pAem->Id < 16) {
      Rumble_pulse(8, 0);
      Rumble_ramp(14, 180, 60, 0);
    }
  }
}

void Esp_3e(void) {
  ulong kosuu;
  SVECTOR tsvec;
  uchar *pParts;
  ESP_WORK *pEsp;
  uchar D0;

  GAME_PLIGHT_FLG = PLIGHT_ON;
  tsvec.vx = pESP->Hot_x;
  tsvec.vy = pESP->Hot_y;
  tsvec.vz = pESP->Hot_z;
  kosuu = 19;
  pParts = (uchar *)PL->pSin_parts_ptr + 0x764;
  do {
    kosuu--;
    D0 = Esp_call3(ESP_BIT(ESP_SPARK, 0x4, 0x2000), (short)pESP->DirY, &pESP->m, &tsvec);
    if (D0 < 255) {
      pEsp = &Esp[D0];
      pEsp->Cdir_y = Rnd() % 50 * 40 - 1000;
      pEsp->Cdir_z = (Rnd() & 2) ? 1024 : 3072;
    } else {
      kosuu = 0;
    }
    tsvec.vy += 432;
  } while (kosuu != 0);
  pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
}

void Esp_3f(void) {
  VECTOR tvec;

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  Sca_get_ground(&tvec, 2, 0x80, 1);
  if (Ground_in_flg) {
    pESP->Be_flg &= 0xdfff;
  }
}

void Esp_40(void) {
  pESP->Pos_y = Swap_half32(*(long *)&pESP->Free4);
  pESP->Free0 = 0;
  pESP->Add_y = 0;
  pESP->Speed_y = 0;
  pESP->Routine1 = 0;
  pESP->Free3 &= 0xfffe;
}

void Esp_41(void) {
  SSEQUENCE *pAnm;

  if (pESP->Free1) {
    pESP->Free1--;
    if (!pESP->Free1) {
      pESP->Be_flg |= (ESPF_DISP | ESPF_MOVE | ESPF_ANIM);
      pESP->Transx = pESP->Transy = pESP->Mag - Rnd() % 10 * 10;
    }
  } else if ((uchar)pESP->Anm_cnt == pESP->Free0) {
    pESP->Anm_cnt = pESP->Free2;
    pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
    pESP->Anm_time = pAnm->Time;
    pESP->Be_flg &= 0xdffc;
    pESP->Free1 = Rnd() % 50 + 50;
  }
}

void Esp_42(void) {
  if (PL->Pos_y + PL->Atd[0].Ofs_y - 1000 < pESP->Pos_y) {
    Esp_tblj[pESP->Free0]();
    return;
  }
  if (pESP->Padd0 < 20) {
    pESP->Transx += pESP->Transx * 38U / 1000;
    pESP->Padd0++;
  } else {
    pESP->Transx = pESP->Transx + 0;
  }
  pESP->Transy += pESP->Transy * 5 / 1000;
}

void Esp_43(void) {
  long ground;

  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground > pESP->Pos_y) {
    pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
    ground = (uchar)Esp_call3(ESP_BIT(ESP_BUBBLE, 0x1, pESP->Mag * 140 / 100), (short)pESP->DirY, &GsIDMATRIX,
                              (SVECTOR *)&pESP->Pos_x);
    if (ground < 255) {
      Esp[ground].Free0 = 3;
    }
  }
}

void Esp_44(void) {
  SSEQUENCE *pAnm;
  long D0;
  VECTOR v;

  if (pESP->Anm_cnt == 10) {
    pESP->Anm_cnt = 6;
    pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
    pESP->Anm_time = pAnm->Time;
  }
  D0 = Em_hit_ck_cylinder((SVECTOR *)&pESP->Pos_x, 150, 1 << (pESP->Pos_y / -1800));
  if (D0) {
    if (D0 == 2) {
      Rumble_ramp(4, 120, 20, 0);
    }
    pESP->Anm_cnt = 11;
    pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
    pESP->Anm_time = pAnm->Time;
    pESP->Transy = 0x1000;
    pESP->Routine0 = pESP->Routine1 = 0;
    pESP->Add_y = 0;
    pESP->Speed_y = 0;
    Esp_call3(ESP_BIT(ESP_SPLASH, 0x0, pESP->Mag + Rnd() % 8 * 128), (short)(pESP->DirY + 624 - Rnd() % 10 * 12),
              &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    Esp_call3(ESP_BIT(ESP_SPLASH, 0x0, pESP->Mag + Rnd() % 8 * 128), (short)(pESP->DirY + 3472 + Rnd() % 10 * 12),
              &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    return;
  }
  pESP->Transy += 120;
  D0 = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (D0 && D0 < pESP->Pos_y) {
    pESP->Anm_cnt = 11;
    pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
    pESP->Anm_time = pAnm->Time;
    pESP->Transy = 0x1000;
    pESP->Routine0 = pESP->Routine1 = 0;
    pESP->Add_y = 0;
    pESP->Speed_y = 0;
  }
  v.vx = pESP->Pos_x;
  v.vy = pESP->Pos_y;
  v.vz = pESP->Pos_z;
  D0 = Sca_get_ground(&v, 2, 0x2000, 1);
  if (D0 < pESP->Pos_y) {
    pESP->Anm_cnt = 8;
    pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
    pESP->Anm_time = pAnm->Time;
    pESP->Routine0 = pESP->Routine1 = 0;
    pESP->Add_y = 0;
    pESP->Speed_y = 0;
    pESP->Pos_y = D0;
  }
}

void Esp_45(void) {
  uchar type;

  type = pESP->Type & 0xf8;
  switch (pESP->Free0) {
    case 0:
      pESP->Be_flg = (ESPF_ON | ESPF_MOVE);
      pESP->Free0 = 1;
      pESP->Free1 = 90;
    case 1:
      if (pESP->Free1) {
        Esp_call3(ESP_BIT(ESP_BLOOD2, Blood_clut | (type + Rnd() % 3), pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                  (SVECTOR *)&pESP->Hot_x);
        Esp_call3(ESP_BIT(ESP_BLOOD2, Blood_clut | (type + Rnd() % 3), pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                  (SVECTOR *)&pESP->Hot_x);
        Esp_call3(ESP_BIT(ESP_BLOOD2, Blood_clut | (type + Rnd() % 3), pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                  (SVECTOR *)&pESP->Hot_x);
        if (pESP->Free1 < 65) {
          pESP->Mag = pESP->Mag * 955 / 1000;
        }
        pESP->Free1--;
      } else {
        pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
      }
      break;
  }
}

void Esp_46(void) {
  VECTOR tvec;
  long ground;
  long ck;
  SSEQUENCE *pAnm;
  ATTACK_WORK Aw = {-1400, 0, 400, 200};

  pESP->Free0--;
  if (!pESP->Free0) {
    pESP->Add_y = -10;
  }
  if (pESP->Free1) {
    if (pESP->Free0 == 3) {
      Esp_call3(ESP_BIT(ESP_EXPLOSION, 0xc, 0x2000), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    }
    return;
  }
  ck = 0;
  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  ground = Water_ck(pESP->Pos_x, pESP->Pos_x);
  if (ground && ground < pESP->Pos_y) {
    pESP->Mag = pESP->Mag * 65 / 100;
    Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x2000), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
    ck = 3;
  }
  if (Pos_em_at_ck(&tvec, pESP->DirY, &Aw, 0x20010)) {
    G.Wep_hit_pos.vx = pESP->Pos_x;
    G.Wep_hit_pos.vy = pESP->Pos_y;
    G.Wep_hit_pos.vz = pESP->Pos_z;
    ck = 2;
  }
  if (Sca_get_ground(&tvec, 2, 8192, 0) < tvec.vy) {
    ck = 1;
  }
  if (Ground_in_flg) {
    pESP->Mag = pESP->Mag * 70 / 100;
    ck = 1;
  }
  if (ck) {
    pESP->Add_x = 0;
    pESP->Speed_x = 0;
    pESP->Add_y = 0;
    pESP->Anm_cnt = 12;
    pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
    pESP->Anm_time = pAnm->Time;
    pESP->Speed_y = 20;
    pESP->Free0 = 6;
    pESP->Free1 = 1;
  }
}

void Esp_47(void) {
  long flg;
  long cnt0;
  long ground;
  VECTOR tvec;
  ESP_WORK *pEsp;
  uchar no;
  long water;

  Esp_01();
  pEsp = pESP;
  flg = 1;
  do {
    flg++;
    if (flg % 4 == 0) {
      no = Esp_call3(ESP_BIT(ESP_SPLASH2, 0x2, pEsp->Mag), (short)pEsp->DirY, &GsIDMATRIX, (SVECTOR *)&pEsp->Hot_x);
      if (no < 0xff) {
        pESP = &Esp[no];
        cnt0 = flg;
        do {
          cnt0--;
          Esp_pos(1);
          pESP->Free3 = 0;
        } while (cnt0 != 0);
        pESP->Be_flg = (ESPF_ON | ESPF_DISP | ESPF_SEMI | ESPF_MOVE | ESPF_ANIM);
        pESP->Free3 = 6;
        pESP->Routine0 = 0;
        pESP->Routine1 = 0x44;
        tvec.vx = pESP->Pos_x;
        tvec.vy = pESP->Pos_y;
        tvec.vz = pESP->Pos_z;
        water = Water_ck(pESP->Pos_x, pESP->Pos_z);
        ground = Sca_get_ground(&tvec, 2, 0x2000, 1);
        if (water) {
          if (water < pESP->Pos_y) {
            pESP->Anm_cnt = 10;
            pESP->Transy = 0x1000;
            pESP->Routine0 = pESP->Routine1 = 0;
            pESP->Add_y = 0;
            pESP->Speed_y = 0;
            flg = 0;
          }
        } else if (ground < pESP->Pos_y) {
          pESP->Anm_cnt = 10;
          pESP->Transy = 0x1000;
          pESP->Routine0 = pESP->Routine1 = 0;
          pESP->Add_y = 0;
          pESP->Speed_y = 0;
          flg = 0;
        }
      } else {
        flg = 0;
      }
    }
  } while (flg != 0);
  pESP = pEsp;
  pESP->Be_flg = ESPF_ON;
  pESP->Routine0 = 0x55;
  pESP->Routine1 = 0;
}

void Esp_48(void) {
  SSEQUENCE *pAnm;

  Esp_01();
  pESP->Transx += Rnd() % 5 << 9;
  pESP->Anm_cnt += Rnd() % 2;
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  pESP->Cdir_x = pESP->Free3 + Rnd() % 5 * 3;
  pESP->Cdir_y = pESP->Free4 + Rnd() % 5 * 3;
  pESP->Free0 = 4;
}

void Esp_49(void) {

  if (pESP->Anm_cnt == pESP->Free0) {
    pESP->Add_y = -1;
    pESP->Add_x = -3;
    pESP->Speed_x = pESP->Speed_x / 2;
    pESP->Routine0 = 0;
  }
}

void Esp_4a(void) {
  ulong cnt0;
  uchar tp;

  tp = pESP->Type & 0xf8;
  cnt0 = 10;
  do {
    cnt0--;
    Esp_call3(ESP_BIT(ESP_SPLASH, tp, pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
              (SVECTOR *)&pESP->Hot_x);
  } while (cnt0 != 0);
  pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
}

void Esp_4b(void) {
  ESP_WORK *pEsp;
  uchar D0;

  if (Flg_ck(G.Common_flg, COM_WATERFALL_STOPPED)) {
    pESP->Free4++;
    if (pESP->Free4 > 90) {
      pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
    } else if (pESP->Free3 % 5 == 0) {
      pESP->Transx = pESP->Transx * 80U / 100;
      D0 = Esp_call3(ESP_BIT(pESP->Id, 0x1, pESP->Mag), (short)pESP->DirY, pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      if (D0 < 255) {
        pEsp = &Esp[D0];
        pEsp->Be_flg = (ESPF_ON | ESPF_DISP | ESPF_SEMI | ESPF_FOLLOW | ESPF_MOVE | ESPF_ANIM);
        pEsp->Transx = pESP->Transx;
      }
    }
  } else {
    pESP->Be_flg = ESPF_ON;
    if (pESP->Free3 % 5 == 0) {
      D0 = Esp_call3(ESP_BIT(pESP->Id, 0x1, pESP->Mag), (short)pESP->DirY, pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      if (D0 < 255) {
        pEsp = &Esp[D0];
        pEsp->Be_flg = (ESPF_ON | ESPF_DISP | ESPF_SEMI | ESPF_FOLLOW | ESPF_MOVE | ESPF_ANIM);
      }
    }
  }
  pESP->Free3++;
}

void Esp_4c(void) {
  ENEMY_WORK *pAem;
  VECTOR tvec;

  tvec.vx = pESP->Pos_x;
  tvec.vy = pESP->Pos_y;
  tvec.vz = pESP->Pos_z;
  pAem = (ENEMY_WORK *)Pos_pl_at_ck(&tvec, 300, 5);
  if (pAem) {
    if (pAem->Id < 16) {
      G.Player_Poison_timer = 5400;
      G.Player_Poison_down = 30;
      Rumble_pulse(8, 0);
      Rumble_ramp(14, 180, 60, 0);
    } else {
      G.Partner_poison |= 1;
    }
    Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x2000), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
  }
}

void Esp_4d(void) {
  SVECTOR svec;
  uchar type;

  type = pESP->Type & 0xf8;
  svec.vx = pESP->Hot_x;
  svec.vy = pESP->Hot_y;
  svec.vz = pESP->Hot_z;
  Esp_call3(ESP_BIT(ESP_SPLASH, type, pESP->Mag * 60 / 100 + Rnd() % 8 * 128),
            (short)(pESP->DirY + 624 - Rnd() % 10 * 12), pESP->pMat, &svec);
  Esp_call3(ESP_BIT(ESP_SPLASH, type, pESP->Mag * 60 / 100 + Rnd() % 8 * 128),
            (short)(pESP->DirY + 3472 + Rnd() % 10 * 12), pESP->pMat, &svec);
  svec.vy += pESP->Mag * 200 / 3000;
  Esp_call3(ESP_BIT(ESP_SPLASH, type, pESP->Mag * 80 / 100 + Rnd() % 8 * 128),
            (short)(pESP->DirY + 624 - Rnd() % 10 * 12), pESP->pMat, &svec);
  Esp_call3(ESP_BIT(ESP_SPLASH, type, pESP->Mag * 80 / 100 + Rnd() % 8 * 128),
            (short)(pESP->DirY + 3472 + Rnd() % 10 * 12), pESP->pMat, &svec);
  svec.vy += pESP->Mag * 200 / 3000;
  Esp_call3(ESP_BIT(ESP_SPLASH, type, pESP->Mag + Rnd() % 8 * 128), (short)(pESP->DirY + 624 - Rnd() % 10 * 12),
            pESP->pMat, &svec);
  Esp_call3(ESP_BIT(ESP_SPLASH, type, pESP->Mag + Rnd() % 8 * 128), (short)(pESP->DirY + 3472 + Rnd() % 10 * 12),
            pESP->pMat, &svec);
  pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
}

void Esp_4e(void) {

  Esp_02();
  pESP->Add_x = pESP->Add_x * pESP->Mag / 3000;
  pESP->Add_y = pESP->Add_y * pESP->Mag / 3000;
  pESP->Add_z = pESP->Add_z * pESP->Mag / 3000;
  pESP->Speed_x = (pESP->Speed_x * pESP->Mag) / 3000;
  pESP->Speed_y = (pESP->Speed_y * pESP->Mag) / 3000;
  pESP->Speed_z = (pESP->Speed_z * pESP->Mag) / 3000;
}

void Esp_4f(void) {
  VECTOR tvec;
  SVECTOR tsvec;
  ENEMY_WORK *pAem;

  if (pESP->Padd0 == 3) {
    pESP->Transx = pESP->Transx * 93U / 100;
    pESP->Transy = pESP->Transy * 98U / 100;
  } else {
    pESP->Transx = pESP->Transx * 103U / 100;
    tvec.vx = pESP->Old_x;
    tvec.vy = pESP->Old_y;
    tvec.vz = pESP->Old_z;
    pAem = (ENEMY_WORK *)Pos_pl_at_ck(&tvec, 600, 5);
    if (pAem) {
      if (!pESP->Padd0) {
        pESP->Padd0 |= 0x80;
        tvec.vx = pESP->Pos_x;
        tvec.vy = pESP->Pos_y;
        tvec.vz = pESP->Pos_z;
        Snd_se_stad(SE_BIT(SE_ENEM, 29, SE_3D), &tvec);
        tsvec.vx = tvec.vx - pAem->Pos_x;
        tsvec.vy = tvec.vy - pAem->Pos_y;
        tsvec.vz = tvec.vz - pAem->Pos_z;
        Esp_call3(ESP_BIT(ESP_SMOKE, 0xf, 0x1000), 0, (MATRIX *)pAem->M, &tsvec);
      }
      pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
      if (pAem->Id < 16) {
        Rumble_pulse(8, 0);
        Rumble_ramp(14, 180, 60, 0);
      }
    }
  }
}

void Esp_50(void) {
  VECTOR tvec;
  VECTOR tsvec;
  SSEQUENCE *pAnm;

  pESP->Transx = 0x1000;
  pESP->Transy = 0x1000;
  pESP->Anm_cnt = 10;
  pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
  pESP->Anm_time = pAnm->Time;
  pESP->Add_x = 0;
  pESP->Speed_x = 0;
  pESP->Add_y = 0;
  pESP->Speed_y = 0;
  pESP->Routine1 = 0;
  switch (pESP->Padd0 & 0x7f) {
    case 0:
      pESP->Padd0 = 3;
      pESP->Cdir_z = 0;
      if (!(pESP->Padd0 & 0x80)) {
        tvec.vx = pESP->Pos_x;
        tvec.vy = pESP->Pos_y;
        tvec.vz = pESP->Pos_z;
        tsvec.vx = pESP->Mov_x;
        tsvec.vy = pESP->Mov_y;
        tsvec.vz = pESP->Mov_z;
        Snd_se_stad(SE_BIT(SE_ENEM, 29, SE_3D), &tvec);
        Esp_call3(ESP_BIT(ESP_EXPLOSION, 0x9, 0x1800), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
      }
      break;
    case 1:
      pESP->Padd0 = 3;
      pESP->Cdir_x = 1024;
      pESP->Cdir_y = 2048;
      pESP->Cdir_z = 0;
      break;
    case 2:
      pESP->Padd0 = 3;
      pESP->Cdir_x = 3072;
      pESP->Cdir_y = 2048;
      pESP->Cdir_z = 0;
      break;
  }
}

void Esp_51(void) {
  ESP_WORK *pEsp;
  uchar D0;

  Esp_01();
  pESP->Cdir_y = 2048;
  pESP->Cdir_z = 130;
  D0 = Esp_call3(ESP_BIT(pESP->Id, pESP->Type, pESP->Mag), (short)pESP->DirY, pESP->pMat,
                 (SVECTOR *)&pESP->Hot_x);
  if (D0 < 255) {
    pEsp = &Esp[D0];
    pEsp->Routine0 = 1;
    pEsp->Padd0 = 1;
    pEsp->Cdir_x = 1024;
    pEsp->Cdir_y = 1896;
    pEsp->Cdir_z = 4036;
  }
  D0 = Esp_call3(ESP_BIT(pESP->Id, pESP->Type, pESP->Mag), (short)pESP->DirY, pESP->pMat,
                 (SVECTOR *)&pESP->Hot_x);
  if (D0 < 255) {
    pEsp = &Esp[D0];
    pEsp->Routine0 = 1;
    pEsp->Padd0 = 2;
    pEsp->Cdir_x = 3072;
    pEsp->Cdir_y = 2200;
    pEsp->Cdir_z = 4036;
  }
}

void Esp_52(void) {
  uchar type;

  type = pESP->Type & 0xf8;
  switch (pESP->Free0) {
    case 0:
      pESP->Be_flg = (ESPF_ON | ESPF_MOVE);
      pESP->Free0 = 1;
      pESP->Free3 = (short)pESP->Hot_y;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 180 / 100), (short)(pESP->DirY + Rnd() % 30 * 400),
                pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      pESP->Hot_y -= pESP->Mag * 300 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 150 / 100), (short)(pESP->DirY + Rnd() % 30 * 400),
                pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      pESP->Hot_y -= pESP->Mag * 290 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 120 / 100), (short)(pESP->DirY + Rnd() % 30 * 400),
                pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      break;
    case 1:
      pESP->Free0 = 2;
      pESP->Hot_y -= pESP->Mag * 260 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 115 / 100), (short)(pESP->DirY + Rnd() % 30 * 400),
                pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      pESP->Hot_y -= pESP->Mag * 230 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 100 / 100), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                (SVECTOR *)&pESP->Hot_x);
      break;
    case 2:
      pESP->Free0 = 3;
      pESP->Hot_y -= pESP->Mag * 190 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 90 / 100), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                (SVECTOR *)&pESP->Hot_x);
      break;
    case 3:
      pESP->Free0 = 4;
      pESP->Hot_y += pESP->Mag * 190 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 90 / 100), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                (SVECTOR *)&pESP->Hot_x);
      pESP->Hot_y += pESP->Mag * 230 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 105 / 100), (short)(pESP->DirY + Rnd() % 30 * 400),
                pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      break;
    case 4:
      pESP->Hot_y += pESP->Mag * 260 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 110 / 100), (short)(pESP->DirY + Rnd() % 30 * 400),
                pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      pESP->Hot_y += pESP->Mag * 290 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 140 / 100), (short)(pESP->DirY + Rnd() % 30 * 400),
                pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      pESP->Hot_y += pESP->Mag * 300 / 4096;
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 1, pESP->Mag * 170 / 100), (short)(pESP->DirY + Rnd() % 30 * 400),
                pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      Esp_call3(ESP_BIT(ESP_SPLASH, type + 4, pESP->Mag), (short)pESP->DirY, pESP->pMat, (SVECTOR *)&pESP->Hot_x);
      pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
      break;
  }
}

void Esp_53(void) {
  long ground;

  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground && ground < pESP->Pos_y) {
    Esp_call3(ESP_BIT(ESP_SPLASH, 0x5, pESP->Mag), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
  }
  pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
}

void Esp_54(void) {

  pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
  Esp_call3(ESP_BIT(ESP_GLASS, 0x0, pESP->Mag), 0, &GsIDMATRIX, (SVECTOR *)&pESP->Pos_x);
}

void Esp_55(void) {
  if (pESP->Free3 % 4 == 0) {
    Esp_call3(ESP_BIT(ESP_SPLASH2, 0x2, pESP->Mag), (short)pESP->DirY, &GsIDMATRIX, (SVECTOR *)&pESP->Hot_x);
  }
  pESP->Free3++;
}

void Esp_56(void) {
  switch (pESP->Free0) {
    case 0:
      Esp_call3(ESP_BIT(ESP_SHELL, 0x6, pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                (SVECTOR *)&pESP->Hot_x);
      break;
    case 1:
      Esp_call3(ESP_BIT(ESP_SHELL, 0x6, pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                (SVECTOR *)&pESP->Hot_x);
      Esp_call3(ESP_BIT(ESP_SHELL, 0x6, pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                (SVECTOR *)&pESP->Hot_x);
      break;
    case 3:
      Esp_call3(ESP_BIT(ESP_SHELL, 0x6, pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                (SVECTOR *)&pESP->Hot_x);
      Esp_call3(ESP_BIT(ESP_SHELL, 0x6, pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                (SVECTOR *)&pESP->Hot_x);
      break;
    case 6:
      Esp_call3(ESP_BIT(ESP_SHELL, 0x6, pESP->Mag), (short)(pESP->DirY + Rnd() % 30 * 400), pESP->pMat,
                (SVECTOR *)&pESP->Hot_x);
      pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
      break;
  }
  pESP->Free0++;
}

void Esp_57(void) {
  VECTOR tvec;
  long ground;
  SSEQUENCE *pAnm;

  ground = Water_ck(pESP->Pos_x, pESP->Pos_z);
  if (ground && ground < pESP->Pos_y) {
    pESP->Anm_cnt = 8;
    pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
    pESP->Anm_time = pAnm->Time;
    pESP->Routine0 = pESP->Routine1 = 0;
    pESP->Add_y = 0;
    pESP->Speed_y = 0;
    pESP->Pos_y = ground;
  } else {
    tvec.vx = pESP->Pos_x;
    tvec.vy = pESP->Pos_y;
    tvec.vz = pESP->Pos_z;
    ground = Sca_get_ground(&tvec, 2, 0x2000, 1);
    if (ground >= pESP->Pos_y) {
      return;
    }
    pESP->Anm_cnt = 8;
    pAnm = &pESP->pAnmseq[pESP->Anm_cnt];
    pESP->Anm_time = pAnm->Time;
    pESP->Routine0 = pESP->Routine1 = 0;
    pESP->Add_y = 0;
    pESP->Speed_y = 0;
    pESP->Pos_y = ground;
  }
}

void Esp_58(void) {
}

void Esp_59(void) {
}

void Esp_5a(void) {
}

void Esp_5b(void) {
}

void Esp_5c(void) {
}

void Esp_5d(void) {
}

void Esp_5e(void) {
}

void Esp_5f(void) {
}
