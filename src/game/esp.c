#include "esp.h"
#include "byteorder.h"
#include "debug_print.h"
#include "em_move.h"
#include "libgte.h"
#include "main.h"
#include "sound.h"
#include "spr.h"

/* The part of ESP_WORK copied to the other sprites of one effect. */
typedef struct ESPECT_BASE {
  ulong Data[0x19];
} ESPECT_BASE;

typedef struct ESP_STATE {
  long Flg;
  long pad4;
  long pad8;
} ESP_STATE;

extern void Esp_01(), Esp_02(), Esp_03(), Esp_04(), Esp_05(), Esp_06(), Esp_07(), Esp_08(), Esp_09(), Esp_0a(),
    Esp_0b(), Esp_0c(), Esp_0d(), Esp_0e(), Esp_0f(), Esp_10(), Esp_11(), Esp_12(), Esp_13(), Esp_14(), Esp_15(),
    Esp_16(), Esp_17(), Esp_18(), Esp_19(), Esp_1a(), Esp_1b(), Esp_1c(), Esp_1d(), Esp_1e(), Esp_1f(), Esp_20(),
    Esp_21(), Esp_22(), Esp_23(), Esp_24(), Esp_25(), Esp_26(), Esp_27(), Esp_28(), Esp_29(), Esp_2a(), Esp_2b(),
    Esp_2c(), Esp_2d(), Esp_2e(), Esp_2f(), Esp_30(), Esp_31(), Esp_32(), Esp_33(), Esp_34(), Esp_35(), Esp_36(),
    Esp_37(), Esp_38(), Esp_39(), Esp_3a(), Esp_3b(), Esp_3c(), Esp_3d(), Esp_3e(), Esp_3f(), Esp_40(), Esp_41(),
    Esp_42(), Esp_43(), Esp_44(), Esp_45(), Esp_46(), Esp_47(), Esp_48(), Esp_49(), Esp_4a(), Esp_4b(), Esp_4c(),
    Esp_4d(), Esp_4e(), Esp_4f(), Esp_50(), Esp_51(), Esp_52(), Esp_53(), Esp_54(), Esp_55(), Esp_56(), Esp_57(),
    Esp_58(), Esp_59(), Esp_5a(), Esp_5b(), Esp_5c(), Esp_5d(), Esp_5e(), Esp_5f();

void (*Esp_tblj[96])() = {
  dummy, Esp_01, Esp_02, Esp_03, Esp_04, Esp_05, Esp_06, Esp_07, Esp_08, Esp_09, Esp_0a, Esp_0b, Esp_0c, Esp_0d, Esp_0e,
  Esp_0f, Esp_10, Esp_11, Esp_12, Esp_13, Esp_14, Esp_15, Esp_16, Esp_17, Esp_18, Esp_19, Esp_1a, Esp_1b, Esp_1c,
  Esp_1d, Esp_1e, Esp_1f, Esp_20, Esp_21, Esp_22, Esp_23, Esp_24, Esp_25, Esp_26, Esp_27, Esp_28, Esp_29, Esp_2a,
  Esp_2b, Esp_2c, Esp_2d, Esp_2e, Esp_2f, Esp_30, Esp_31, Esp_32, Esp_33, Esp_34, Esp_35, Esp_36, Esp_37, Esp_38,
  Esp_39, Esp_3a, Esp_3b, Esp_3c, Esp_3d, Esp_3e, Esp_3f, Esp_40, Esp_41, Esp_42, Esp_43, Esp_44, Esp_45, Esp_46,
  Esp_47, Esp_48, Esp_49, Esp_4a, Esp_4b, Esp_4c, Esp_4d, Esp_4e, Esp_4f, Esp_50, Esp_51, Esp_52, Esp_53, Esp_54,
  Esp_55, Esp_56, Esp_57, Esp_58, Esp_59, Esp_5a, Esp_5b, Esp_5c, Esp_5d, Esp_5e, Esp_5f
};

#pragma cplusplus on
extern "C" {
ESP_WORK Esp[96];
uchar Espid[16];
ulong *pEspdt[64];
ulong *pEspmv[64];
ESP_STATE Esp_keep;
uchar Esp_dat_buf[0x3B04]; /* espdat1.bin buffer, also used by main.c */
ulong Esp_tim_adr[8];
static long Cnt; /* Esp_data_set1's counter */
ESP_WORK *pESP;
uchar D_esp_7D88[0xC8]; /* unused */
}
#pragma cplusplus off

#define ESP_BUF (Pl_data_buf + 0x3AF6C)

uchar Esp_data_set0(void *ptr8, ulong *pTail, uchar *pBase, long type);
void Esp_data_set1(ulong *pTail, uchar *pBase);

void Esp_init_C(void) {
  ulong D0;
  ulong *pTail;

  D0 = 96;
  do {
    D0--;
    Esp[D0].Be_flg = 0;
  } while (D0 != 0);
  D0 = 16;
  do {
    D0--;
    Espid[D0] = 0xff;
  } while (D0 != 0);
  D0 = 64;
  do {
    D0--;
    pEspdt[D0] = (ulong *)-1;
    pEspmv[D0] = (ulong *)-1;
  } while (D0 != 0);
  if (!(D0 = Snd_file_load("common/datu/core00.esp", ESP_BUF, 4))) {
    Load_error("esp.c", 237);
    return;
  }
  pTail = (ulong *)ESP_BUF;
  pTail = (ulong *)((uchar *)pTail + (D0 >> 2 << 2));
  if (D0 & 3) {
    pTail++;
  }
  pTail--;
  DEBUG_PRINT("core esp %x\n", D0);
  Esp_data_set0((void *)ESP_BUF, pTail, ESP_BUF, 0);
}

void Esp_init_R(void) {
  ulong cnt0;
  ulong cnt1;

  if (Esp_keep.Flg) {
    Esp_keep.Flg = 0;
  } else {
    cnt0 = 96;
    do {
      cnt0--;
      Esp[cnt0].Be_flg = 0;
    } while (cnt0 != 0);
    cnt0 = 8;
    do {
      cnt1 = Espid[cnt0];
      if (cnt1 == 0xff) {
        cnt0 = 16;
      } else {
        pEspdt[cnt1] = (ulong *)-1;
        pEspmv[cnt1] = (ulong *)-1;
        Espid[cnt0] = 0xff;
        cnt0++;
      }
    } while (cnt0 < 16);
    if (!G.pRoom->pEsp_hed) {
      return;
    }
    if (*G.pRoom->pEsp_hed == 0xffffffff) {
      return;
    }
    Esp_data_set0((void *)G.pRoom->pEsp_hed, G.pRoom->pEsp_end, (uchar *)G.pRoom->pEsp_hed, 8);
  }
  Esp_data_set1(G.pRoom->pEsp_tim_end, (uchar *)G.pRoom->pEsp_tim);
}

uchar Esp_data_set0(void *ptr8, ulong *pTail, uchar *pBase, long type) {
  ulong cnt0;
  ulong D0;
  ulong id;
  ulong D1;
  uchar *addres;

  cnt0 = 0;
  do {
    id = Espid[cnt0 + type] = ((uchar *)ptr8)[cnt0];
    if (id == 0xff) {
      return cnt0;
    }
    addres = (uchar *)Get_le32(pTail - cnt0);
    cnt0++;
    addres += (ulong)pBase;
    pEspdt[id] = (ulong *)addres;
    D0 = Get_le32(addres);
    D1 = D0 >> 16;
    D0 = (ushort)D0;
    DEBUG_PRINT("esp %d: %d %d\n", (ulong)id, (ulong)D1, (ulong)D0);
    addres += (D1 + D0 * 2 + 2) * 4;
    pEspmv[id] = (ulong *)addres;
  } while (cnt0 < 8);
  DEBUG_PRINT("esp type %d, %d\n", (long)type, cnt0);
  return cnt0;
}

void Esp_data_set1(ulong *pTail, uchar *pBase) {
  ulong i;
  uchar *pTim;
  ulong *pU32;
  uchar n;
  ulong b;
  ulong a;
  ulong c;

  i = 0;
  do {
    pTail--;
    pTim = pBase;
    pTim += Get_le32(pTail);
    Esp_tim_adr[i] = (ulong)pTim;
  } while (++i < 8);
  for (Cnt = 0; Cnt < 8; Cnt++) {
    Spr_page_free(Cnt);
  }
  n = 0;
  c = 0;
  b = c;
  a = 0;
  i = 0;
  do {
    if (Espid[i + 8] == 0xff) {
      break;
    }
    pU32 = pEspdt[Espid[i + 8]];
    Spr_page_load((void *)Esp_tim_adr[i], n, 0);
    ((ushort *)pU32)[2] = 0;
    ((uchar *)pU32)[6] = n;
    n++;
  } while (++i < 8);
  DEBUG_PRINT("esp tim %d\n", n);
}

#define ESP_SET_SEQ(pEsp)                                          \
  *(ulong *)&pEsp->Routine0 = ((ulong *)pEsp->pMoveseq)[0];                               \
  *(ulong *)&pEsp->Transx = Swap_half32(Get_le32((ulong *)pEsp->pMoveseq + 1));      \
  *(ulong *)&pEsp->Add_x = ((ulong *)pEsp->pMoveseq)[2];                                   \
  *(ulong *)&pEsp->Speed_x = Swap_half32(Get_le32((ulong *)pEsp->pMoveseq + 3));   \
  *(ulong *)&pEsp->Speed_z = Swap_half32(Get_le32((ulong *)pEsp->pMoveseq + 4));    \
  *(ulong *)&pEsp->Free4 = Swap_half32(Get_le32((ulong *)pEsp->pMoveseq + 5))

uchar Esp_call(ulong bit, short dir_y, MATRIX *pmat, SVECTOR *svec) {
  ulong nseq;
  ulong b_wk;
  ulong cnt;
  ulong id;
  ushort *pU16;
  ulong *pAddr2;
  ulong tp;
  ulong nmvgp;
  ulong *pAddr;
  ulong wk;
  ESP_WORK *pEsp;

  id = (uchar)(bit >> 24);
  tp = (uchar)((bit >> 16) & 0xff);
  pAddr = pEspmv[id];
  if ((ulong)pAddr == 0xffffffff) {
    return 0;
  }
  if (!Get_le16((ushort *)pAddr + (tp & 7))) {
    return 0;
  }
  pAddr += Get_le16((ushort *)pAddr + (tp & 7));
  nmvgp = Get_le16(pAddr);
  pAddr++;
  pU16 = (ushort *)pEspdt[id];
  nseq = Get_le16(pU16) * 4 + 4;
  wk = 96;
  pEsp = 0;
  while (wk) {
    wk--;
    if (!Esp[wk].Be_flg) {
      pEsp = &Esp[wk];
      pEsp->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
      pEsp->Wk_no = 0;
      b_wk = wk;
      goto found;
    }
  }
  return 0xff;
found:
  pEsp->Padd0 = 0;
  *(ulong *)&pEsp->Id = Swap32((tp << 16) + id);
  *(ushort *)&pEsp->Anm_time = Swap16(((uchar *)pU16)[10] & 0xffff);
  pEsp->DirY = dir_y;
  *(ulong *)&pEsp->Mov_x = 0;
  *(ulong *)&pEsp->Mov_z = Swap_half32(Get_le16(pU16 + 3) << 16);
  if (svec) {
    *(ulong *)&pEsp->Hot_x = *(ulong *)&svec->vx;
    *(ulong *)&pEsp->Hot_z = *(ulong *)&svec->vz;
  } else {
    *(ulong *)&pEsp->Hot_x = 0;
    *(ulong *)&pEsp->Hot_z = 0;
  }
  pEsp->Clut = Get_le16(pU16 + 2) + (tp >> 3) * 64;
  *(ulong *)&pEsp->Pos_x = 0;
  *(ulong *)&pEsp->Pos_z = Swap_half32(bit << 16);
  *(ulong *)&pEsp->Old_x = 0;
  *(ulong *)&pEsp->Old_z = Swap_half32(0x10000);
  *(ulong *)&pEsp->Cdir_x = 0;
  *(ulong *)&pEsp->Cdir_z = 0;
  pEsp->m = *pmat;
  pEsp->pMat = pmat;
  pEsp->pAnmseq = (SSEQUENCE *)(pU16 + 4);
  pEsp->pSprg = (SPRITEGp *)(pU16 + nseq);
  pEsp->pMoveseq = (MSEQUENCE *)(pAddr + 1);
  ESP_SET_SEQ(pEsp);
  for (nmvgp--; nmvgp != 0; nmvgp--) {
    while (wk) {
      wk--;
      if (!Esp[wk].Be_flg) {
        pEsp = &Esp[wk];
        pEsp->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
        goto found2;
      }
    }
    return 0xfe;
  found2:
    pEsp->Padd0 = 0;
    *(ESPECT_BASE *)&pEsp->Be_flg = *(ESPECT_BASE *)&Esp[b_wk].Be_flg;
    pEsp->Wk_no = b_wk;
    pAddr2 = pAddr;
    cnt = nmvgp;
    do {
      pAddr2 += Get_le16(pAddr2) * 6 + 1;
      cnt -= 1;
    } while (cnt != 0);
    pAddr2++;
    pEsp->pMoveseq = (MSEQUENCE *)pAddr2;
    ESP_SET_SEQ(pEsp);
  }
  return b_wk;
}

uchar Esp_call3D(ulong bit, short dir_y, MATRIX *pmat, SVECTOR *svec, SVECTOR *dsv) {
  ulong nseq;
  ulong b_wk;
  ulong cnt;
  ulong id;
  ushort *pU16;
  ulong *pAddr2;
  ulong tp;
  ulong nmvgp;
  ulong *pAddr;
  ulong wk;
  ESP_WORK *pEsp;

  id = (uchar)(bit >> 24);
  tp = (uchar)((bit >> 16) & 0xff);
  pAddr = pEspmv[id];
  if ((ulong)pAddr == 0xffffffff) {
    return 0;
  }
  if (!Get_le16((ushort *)pAddr + (tp & 7))) {
    return 0;
  }
  pAddr += Get_le16((ushort *)pAddr + (tp & 7));
  nmvgp = Get_le16(pAddr);
  pAddr++;
  pU16 = (ushort *)pEspdt[id];
  nseq = Get_le16(pU16) * 4 + 4;
  wk = 96;
  while (wk) {
    wk--;
    if (!Esp[wk].Be_flg) {
      pEsp = &Esp[wk];
      pEsp->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
      pEsp->Wk_no = 0;
      b_wk = wk;
      goto found;
    }
  }
  return 0xff;
found:
  pEsp->Padd0 = 0;
  *(ulong *)&pEsp->Id = Swap32((tp << 16) + id);
  *(ushort *)&pEsp->Anm_time = Swap16(((uchar *)pU16)[10] & 0xffff);
  pEsp->DirY = dir_y;
  *(ulong *)&pEsp->Mov_x = 0;
  *(ulong *)&pEsp->Mov_z = Swap_half32(Get_le16(pU16 + 3) << 16);
  if (svec) {
    *(ulong *)&pEsp->Hot_x = *(ulong *)&svec->vx;
    *(ulong *)&pEsp->Hot_z = *(ulong *)&svec->vz;
  } else {
    *(ulong *)&pEsp->Hot_x = 0;
    *(ulong *)&pEsp->Hot_z = 0;
  }
  pEsp->Clut = Get_le16(pU16 + 2) + (tp >> 3) * 64;
  *(ulong *)&pEsp->Pos_x = 0;
  *(ulong *)&pEsp->Pos_z = Swap_half32(bit << 16);
  *(ulong *)&pEsp->Old_x = 0;
  *(ulong *)&pEsp->Old_z = Swap_half32(0x10000);
  *(ulong *)&pEsp->Cdir_x = 0;
  *(ulong *)&pEsp->Cdir_z = 0;
  pEsp->m = *pmat;
  pEsp->pMat = pmat;
  pEsp->pAnmseq = (SSEQUENCE *)(pU16 + 4);
  pEsp->pSprg = (SPRITEGp *)(pU16 + nseq);
  pEsp->pMoveseq = (MSEQUENCE *)(pAddr + 1);
  ESP_SET_SEQ(pEsp);
  *(ulong *)&pEsp->Cdir_x = *(ulong *)&dsv->vx;
  pEsp->Cdir_z = dsv->vz;
  for (nmvgp--; nmvgp != 0; nmvgp--) {
    while (wk) {
      wk--;
      if (!Esp[wk].Be_flg) {
        pEsp = &Esp[wk];
        pEsp->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
        goto found2;
      }
    }
    return 0xfe;
  found2:
    pEsp->Padd0 = 0;
    *(ESPECT_BASE *)&pEsp->Be_flg = *(ESPECT_BASE *)&Esp[b_wk].Be_flg;
    pEsp->Wk_no = b_wk;
    pAddr2 = pAddr;
    cnt = nmvgp;
    do {
      pAddr2 += Get_le16(pAddr2) * 6 + 1;
      cnt -= 1;
    } while (cnt != 0);
    pAddr2++;
    pEsp->pMoveseq = (MSEQUENCE *)pAddr2;
    ESP_SET_SEQ(pEsp);
    *(ulong *)&pEsp->Cdir_x = *(ulong *)&dsv->vx;
    pEsp->Cdir_z = dsv->vz;
  }
  return b_wk;
}

uchar Esp_call3D2(ulong bit, ulong dir_y_id2, MATRIX *pmat, SVECTOR *svec, SVECTOR *dsv) {
  ulong nseq;
  ulong b_wk;
  ulong cnt;
  ulong id;
  ushort *pU16;
  ulong *pAddr2;
  ulong tp;
  ulong nmvgp;
  ulong *pAddr;
  ulong wk;
  ESP_WORK *pEsp;

  id = (uchar)(bit >> 24);
  tp = (uchar)((bit >> 16) & 0xff);
  pAddr = pEspmv[id];
  if ((ulong)pAddr == 0xffffffff) {
    return 0;
  }
  if (!Get_le16((ushort *)pAddr + (tp & 7))) {
    return 0;
  }
  pAddr += Get_le16((ushort *)pAddr + (tp & 7));
  nmvgp = Get_le16(pAddr);
  pAddr++;
  pU16 = (ushort *)pEspdt[id];
  nseq = Get_le16(pU16) * 4 + 4;
  wk = 96;
  while (wk) {
    wk--;
    if (!Esp[wk].Be_flg) {
      pEsp = &Esp[wk];
      pEsp->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
      pEsp->Wk_no = 0;
      b_wk = wk;
      goto found;
    }
  }
  return 0xff;
found:
  pEsp->Padd0 = 0;
  *(ulong *)&pEsp->Id = Swap32((tp << 16) + (id + (ushort)(dir_y_id2 << 8)));
  *(ushort *)&pEsp->Anm_time = Swap16(((uchar *)pU16)[10] & 0xffff);
  pEsp->DirY = dir_y_id2 >> 16;
  *(ulong *)&pEsp->Mov_x = 0;
  *(ulong *)&pEsp->Mov_z = Swap_half32(Get_le16(pU16 + 3) << 16);
  if (svec) {
    *(ulong *)&pEsp->Hot_x = *(ulong *)&svec->vx;
    *(ulong *)&pEsp->Hot_z = *(ulong *)&svec->vz;
  } else {
    *(ulong *)&pEsp->Hot_x = 0;
    *(ulong *)&pEsp->Hot_z = 0;
  }
  pEsp->Clut = Get_le16(pU16 + 2) + (tp >> 3) * 64;
  *(ulong *)&pEsp->Pos_x = 0;
  *(ulong *)&pEsp->Pos_z = Swap_half32(bit << 16);
  *(ulong *)&pEsp->Old_x = 0;
  *(ulong *)&pEsp->Old_z = Swap_half32(0x10000);
  *(ulong *)&pEsp->Cdir_x = 0;
  *(ulong *)&pEsp->Cdir_z = 0;
  pEsp->m = *pmat;
  pEsp->pMat = pmat;
  pEsp->pAnmseq = (SSEQUENCE *)(pU16 + 4);
  pEsp->pSprg = (SPRITEGp *)(pU16 + nseq);
  pEsp->pMoveseq = (MSEQUENCE *)(pAddr + 1);
  ESP_SET_SEQ(pEsp);
  *(ulong *)&pEsp->Cdir_x = *(ulong *)&dsv->vx;
  pEsp->Cdir_z = dsv->vz;
  for (nmvgp--; nmvgp != 0; nmvgp--) {
    while (wk) {
      wk--;
      if (!Esp[wk].Be_flg) {
        pEsp = &Esp[wk];
        pEsp->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
        goto found2;
      }
    }
    return 0xfe;
  found2:
    pEsp->Padd0 = 0;
    *(ESPECT_BASE *)&pEsp->Be_flg = *(ESPECT_BASE *)&Esp[b_wk].Be_flg;
    pEsp->Wk_no = b_wk;
    pAddr2 = pAddr;
    cnt = nmvgp;
    do {
      pAddr2 += Get_le16(pAddr2) * 6 + 1;
      cnt -= 1;
    } while (cnt != 0);
    pAddr2++;
    pEsp->pMoveseq = (MSEQUENCE *)pAddr2;
    ESP_SET_SEQ(pEsp);
    *(ulong *)&pEsp->Cdir_x = *(ulong *)&dsv->vx;
    pEsp->Cdir_z = dsv->vz;
  }
  return b_wk;
}

uchar Esp_call2(ulong bit, ulong dir_y_id2, MATRIX *pmat, SVECTOR *svec) {
  ulong nseq;
  ulong b_wk;
  ulong cnt;
  ulong id;
  ushort *pU16;
  ulong *pAddr2;
  ulong tp;
  ulong nmvgp;
  ulong *pAddr;
  ulong wk;
  ESP_WORK *pEsp;

  id = (uchar)(bit >> 24);
  tp = (uchar)((bit >> 16) & 0xff);
  pAddr = pEspmv[id];
  if ((ulong)pAddr == 0xffffffff) {
    return 0;
  }
  if (!Get_le16((ushort *)pAddr + (tp & 7))) {
    return 0;
  }
  pAddr += Get_le16((ushort *)pAddr + (tp & 7));
  nmvgp = Get_le16(pAddr);
  pAddr++;
  pU16 = (ushort *)pEspdt[id];
  nseq = Get_le16(pU16) * 4 + 4;
  wk = 96;
  while (wk) {
    wk--;
    if (!Esp[wk].Be_flg) {
      pEsp = &Esp[wk];
      pEsp->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
      pEsp->Wk_no = 0;
      b_wk = wk;
      goto found;
    }
  }
  return 0xff;
found:
  pEsp->Padd0 = 0;
  *(ulong *)&pEsp->Id = Swap32((tp << 16) + (id + (ushort)(dir_y_id2 << 8)));
  *(ushort *)&pEsp->Anm_time = Swap16(((uchar *)pU16)[10] & 0xffff);
  pEsp->DirY = dir_y_id2 >> 16;
  *(ulong *)&pEsp->Mov_x = 0;
  *(ulong *)&pEsp->Mov_z = Swap_half32(Get_le16(pU16 + 3) << 16);
  if (svec) {
    *(ulong *)&pEsp->Hot_x = *(ulong *)&svec->vx;
    *(ulong *)&pEsp->Hot_z = *(ulong *)&svec->vz;
  } else {
    *(ulong *)&pEsp->Hot_x = 0;
    *(ulong *)&pEsp->Hot_z = 0;
  }
  pEsp->Clut = Get_le16(pU16 + 2) + (tp >> 3) * 64;
  *(ulong *)&pEsp->Pos_x = 0;
  *(ulong *)&pEsp->Pos_z = Swap_half32(bit << 16);
  *(ulong *)&pEsp->Old_x = 0;
  *(ulong *)&pEsp->Old_z = Swap_half32(0x10000);
  *(ulong *)&pEsp->Cdir_x = 0;
  *(ulong *)&pEsp->Cdir_z = 0;
  pEsp->m = *pmat;
  pEsp->pMat = pmat;
  pEsp->pAnmseq = (SSEQUENCE *)(pU16 + 4);
  pEsp->pSprg = (SPRITEGp *)(pU16 + nseq);
  pEsp->pMoveseq = (MSEQUENCE *)(pAddr + 1);
  ESP_SET_SEQ(pEsp);
  for (nmvgp--; nmvgp != 0; nmvgp--) {
    while (wk) {
      wk--;
      if (!Esp[wk].Be_flg) {
        pEsp = &Esp[wk];
        pEsp->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
        goto found2;
      }
    }
    return 0xfe;
  found2:
    pEsp->Padd0 = 0;
    *(ESPECT_BASE *)&pEsp->Be_flg = *(ESPECT_BASE *)&Esp[b_wk].Be_flg;
    pEsp->Wk_no = b_wk;
    pAddr2 = pAddr;
    cnt = nmvgp;
    do {
      pAddr2 += Get_le16(pAddr2) * 6 + 1;
      cnt -= 1;
    } while (cnt != 0);
    pAddr2++;
    pEsp->pMoveseq = (MSEQUENCE *)pAddr2;
    ESP_SET_SEQ(pEsp);
  }
  return b_wk;
}

uchar Esp_call3(ulong bit, short dir_y, MATRIX *pmat, SVECTOR *svec) {
  ulong nseq;
  ulong b_wk;
  ulong cnt;
  ulong id;
  ushort *pU16;
  ulong *pAddr2;
  ulong tp;
  ulong nmvgp;
  ulong *pAddr;
  ulong wk;
  ESP_WORK *pEsp;

  id = (uchar)(bit >> 24);
  tp = (uchar)((bit >> 16) & 0xff);
  pAddr = pEspmv[id];
  if ((ulong)pAddr == 0xffffffff) {
    return 0;
  }
  if (!Get_le16((ushort *)pAddr + (tp & 7))) {
    return 0;
  }
  pAddr += Get_le16((ushort *)pAddr + (tp & 7));
  nmvgp = Get_le16(pAddr);
  pAddr++;
  pU16 = (ushort *)pEspdt[id];
  nseq = Get_le16(pU16) * 4 + 4;
  wk = 96;
  pEsp = 0;
  while (wk) {
    wk--;
    if (!Esp[wk].Be_flg) {
      pEsp = &Esp[wk];
      pEsp->Be_flg = ESPF_NEW;
      pEsp->Wk_no = 0;
      b_wk = wk;
      goto found;
    }
  }
  return 0xff;
found:
  pEsp->Padd0 = 0;
  *(ulong *)&pEsp->Id = Swap32((tp << 16) + id);
  *(ushort *)&pEsp->Anm_time = Swap16(((uchar *)pU16)[10] & 0xffff);
  pEsp->DirY = dir_y;
  *(ulong *)&pEsp->Mov_x = 0;
  *(ulong *)&pEsp->Mov_z = Swap_half32(Get_le16(pU16 + 3) << 16);
  if (svec) {
    *(ulong *)&pEsp->Hot_x = *(ulong *)&svec->vx;
    *(ulong *)&pEsp->Hot_z = *(ulong *)&svec->vz;
  } else {
    *(ulong *)&pEsp->Hot_x = 0;
    *(ulong *)&pEsp->Hot_z = 0;
  }
  pEsp->Clut = Get_le16(pU16 + 2) + (tp >> 3) * 64;
  *(ulong *)&pEsp->Pos_x = 0;
  *(ulong *)&pEsp->Pos_z = Swap_half32(bit << 16);
  *(ulong *)&pEsp->Old_x = 0;
  *(ulong *)&pEsp->Old_z = Swap_half32(0x10000);
  *(ulong *)&pEsp->Cdir_x = 0;
  *(ulong *)&pEsp->Cdir_z = 0;
  pEsp->m = *pmat;
  pEsp->pMat = pmat;
  pEsp->pAnmseq = (SSEQUENCE *)(pU16 + 4);
  pEsp->pSprg = (SPRITEGp *)(pU16 + nseq);
  pEsp->pMoveseq = (MSEQUENCE *)(pAddr + 1);
  ESP_SET_SEQ(pEsp);
  for (nmvgp--; nmvgp != 0; nmvgp--) {
    while (wk) {
      wk--;
      if (!Esp[wk].Be_flg) {
        pEsp = &Esp[wk];
        pEsp->Be_flg = ESPF_NEW;
        goto found2;
      }
    }
    return 0xfe;
  found2:
    pEsp->Padd0 = 0;
    *(ESPECT_BASE *)&pEsp->Be_flg = *(ESPECT_BASE *)&Esp[b_wk].Be_flg;
    pEsp->Wk_no = b_wk;
    pAddr2 = pAddr;
    cnt = nmvgp;
    do {
      pAddr2 += Get_le16(pAddr2) * 6 + 1;
      cnt -= 1;
    } while (cnt != 0);
    pAddr2++;
    pEsp->pMoveseq = (MSEQUENCE *)pAddr2;
    ESP_SET_SEQ(pEsp);
  }
  return b_wk;
}

uchar Esp_kill(uchar id, uchar tp, MATRIX *pmat) {
  ulong wk_no;
  ESP_WORK *pEsp;

  wk_no = 0;
  if (pmat) {
    do {
      pEsp = &Esp[wk_no];
      if (pEsp->Id == id && pEsp->Type == tp && pEsp->pMat == pmat) {
        pEsp->Be_flg = pEsp->Routine0 = pEsp->Routine1 = 0;
      }
    } while (++wk_no < 96);
  } else {
    do {
      pEsp = &Esp[wk_no];
      if (pEsp->Id == id && pEsp->Type == tp) {
        pEsp->Be_flg = pEsp->Routine0 = pEsp->Routine1 = 0;
      }
    } while (++wk_no < 96);
  }
  return 0;
}

uchar Esp_kill2(ulong id2) {
  ESP_WORK *pEsp;
  ESP_WORK *pEsp_end;

  pEsp_end = &Esp[95];
  pEsp = Esp;
  pEsp--;
  do {
    pEsp++;
    if (pEsp->Id2 == id2) {
      pEsp->Be_flg = pEsp->Routine0 = pEsp->Routine1 = 0;
    }
  } while (pEsp != pEsp_end);
  return 0;
}

void Esp_die(void) {
  ulong flg;
  ESP_WORK *pEsp;
  ESP_WORK *pEsp_end;

  pEsp_end = &Esp[95];
  pEsp = Esp;
  pEsp--;
  do {
    pEsp++;
    flg = 1;
    if (!pEsp->Id) {
      flg = 0;
    } else if (pEsp->Id == 5) {
      if (pEsp->Type == 2) {
        flg = 0;
      }
      if (pEsp->Type == 3) {
        flg = 0;
      }
    }
    if (flg) {
      pEsp->Be_flg = pEsp->Routine0 = pEsp->Routine1 = 0;
    }
  } while (pEsp != pEsp_end);
}

void Esp_all_clr(void) {
  ESP_WORK *pEnd;
  ESP_WORK *p;

  pEnd = &Esp[95];
  p = Esp;
  p--;
  do {
    p++;
    p->Be_flg = p->Routine0 = p->Routine1 = 0;
  } while (p != pEnd);
}

void Esp_ctrl(uchar id, uchar tp, ushort rtn, MATRIX *pmat) {
  ulong wk_no;
  ESP_WORK *pEsp;

  wk_no = 0;
  if (pmat) {
    do {
      pEsp = &Esp[wk_no];
      if (pEsp->Id == id && pEsp->Type == tp && pEsp->pMat == pmat) {
        pEsp->Routine0 = rtn;
      }
    } while (++wk_no < 96);
  } else {
    do {
      pEsp = &Esp[wk_no];
      if (pEsp->Id == id && pEsp->Type == tp) {
        pEsp->Routine0 = rtn;
      }
    } while (++wk_no < 96);
  }
}

void Esp_move(void) {
  ESP_WORK *pEsp_st;
  ESP_WORK *pEsp_ed;

  pEsp_st = Esp;
  pEsp_ed = &Esp[96];
  if (G.Stop_flg & STOP_ESP) {
    pESP = pEsp_st;
    do {
      if (pESP->Id == 26 || pESP->Id == 28 || pESP->Id == 40 || pESP->Id == 21 || pESP->Id == 22) {
        if (pESP->Be_flg & ESPF_ON) {
          if (pESP->Wk_no && !Esp[pESP->Wk_no].Be_flg) {
            pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
          }
          Esp_tblj[pESP->Routine0]();
        }
      }
      pESP++;
    } while (pESP < pEsp_ed);
    pESP = pEsp_st;
    do {
      if (pESP->Id == 26 || pESP->Id == 28 || pESP->Id == 40 || pESP->Id == 21 || pESP->Id == 22) {
        if (pESP->Be_flg & ESPF_NEW) {
          pESP->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
          Esp_tblj[pESP->Routine0]();
        }
        if (pESP->Be_flg & ESPF_ON) {
          Esp_pos(0);
        }
      }
      pESP++;
    } while (pESP < pEsp_ed);
  } else {
    pESP = pEsp_st;
    do {
      if (pESP->Be_flg & ESPF_ON) {
        if (pESP->Wk_no && !Esp[pESP->Wk_no].Be_flg) {
          pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
        }
        Esp_tblj[pESP->Routine0]();
      }
      pESP++;
    } while (pESP < pEsp_ed);
    pESP = pEsp_st;
    do {
      if (pESP->Be_flg & ESPF_NEW) {
        pESP->Be_flg = ESPF_ON | ESPF_DISP | ESPF_MOVE | ESPF_ANIM;
        Esp_tblj[pESP->Routine0]();
      }
      if (pESP->Be_flg & ESPF_ON) {
        Esp_pos(0);
      }
      pESP++;
    } while (pESP < pEsp_ed);
  }
}

void Esp_pos(ulong Flg) {
  uchar *pAnm;

  if (Flg) {
    Esp_tblj[pESP->Routine0]();
  }
  Esp_pos_calc();
  Esp_tblj[pESP->Routine1]();
  if (pESP->Be_flg & ESPF_MOVE) {
    pESP->Mov_x += pESP->Speed_x;
    pESP->Mov_y += pESP->Speed_y;
    pESP->Mov_z += pESP->Speed_z;
    pESP->Speed_x += pESP->Add_x;
    pESP->Speed_y += pESP->Add_y;
    pESP->Speed_z += pESP->Add_z;
  }
  if (pESP->Be_flg & ESPF_ANIM) {
    if (!pESP->Anm_time) {
      pESP->Anm_cnt += pESP->Be_flg & ESPF_ANIM;
      pAnm = (uchar *)pESP->pAnmseq + pESP->Anm_cnt * 8;
      if (!pAnm[2]) {
        if (!pAnm[0]) {
          pESP->Be_flg = pESP->Routine0 = pESP->Routine1 = 0;
        }
      } else if (pAnm[2] == 0xff) {
        pESP->Anm_cnt = pAnm[0];
        pAnm = (uchar *)pESP->pAnmseq;
        pAnm += pESP->Anm_cnt * 8;
      }
      pESP->Anm_time = pAnm[2];
    }
    pESP->Anm_time--;
  }
}

void Esp_pos_calc(void) {
  if (pESP->Be_flg & ESPF_FOLLOW) {
    pESP->m = *pESP->pMat;
  }
  Esp_tmp_m = GsIDMATRIX;
  *(ulong *)&pESP->Old_x = *(ulong *)&pESP->Pos_x;
  pESP->Old_z = pESP->Pos_z;
  if (pESP->Be_flg & ESPF_LOCAL) {
    Esp_tmp_sv.vx = pESP->Mov_x + pESP->Hot_x;
    Esp_tmp_sv.vy = pESP->Mov_y + pESP->Hot_y;
    Esp_tmp_sv.vz = pESP->Mov_z + pESP->Hot_z;
    ApplyMatrix(&pESP->m, &Esp_tmp_sv, &Esp_tmp_v);
    pESP->Pos_x = pESP->m.t[0] + Esp_tmp_v.vx;
    pESP->Pos_y = pESP->m.t[1] + Esp_tmp_v.vy;
    pESP->Pos_z = pESP->m.t[2] + Esp_tmp_v.vz;
  } else {
    RotMatrixY(pESP->DirY, &Esp_tmp_m);
    ApplyMatrix(&Esp_tmp_m, (SVECTOR *)&pESP->Mov_x, &Esp_tmp_v);
    pESP->Pos_x = Esp_tmp_v.vx;
    pESP->Pos_y = Esp_tmp_v.vy;
    pESP->Pos_z = Esp_tmp_v.vz;
    ApplyMatrix(&pESP->m, (SVECTOR *)&pESP->Hot_x, &Esp_tmp_v);
    pESP->Pos_x += (short)(pESP->m.t[0] + Esp_tmp_v.vx);
    pESP->Pos_y += (short)(pESP->m.t[1] + Esp_tmp_v.vy);
    pESP->Pos_z += (short)(pESP->m.t[2] + Esp_tmp_v.vz);
  }
}
