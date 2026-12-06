#include "esp.h"
#include "byteorder.h"
#include "debug_print.h"
#include "gx_model.h"
#include "libgte.h"
#include "main.h"
#include "moji.h"
#include "sca.h"
#include "spr.h"
#include "sub.h"

/* Effect sprite drawing: one POLY_FT4 per sprite, with per-room depth adjustments. */

/* Room file header followed by its cuts. */
typedef struct ROOM_CUT {
  ROOM Head;             /* 0x00 */
  RCUT Cut[1];           /* 0x64 */
} ROOM_CUT;

#define CUT_IS(s, r, c) (G.Stage_no == (s) && G.Room_no == (r) && G.Cut_no == (c))

typedef struct {
  POLY_FT4 Pkt[2][0x180];
  POLY_FT4 *pNow;
} MOJI_BUF;

void Eff_sprt_trans(void);
void Esp_trans_main(POLY_FT4 *pP, ESP_WORK *pEff, ulong Def_size, ulong nSpr, long Projection, ulong *pOt, ulong H_clarity,
                ulong pG_offset);
void Esp_trans_3d(POLY_FT4 *pP, ESP_WORK *pEff, ulong Def_size, ulong nSpr, long Projection, ulong *pOt, ulong H_clarity,
                ulong pG_offset);
void gte_ldv3(SVECTOR *v0, SVECTOR *v1, SVECTOR *v2);
long Esp_ofs_get(long No, ushort a, ushort b, ushort c);
long Esp_3d_ofs_get(long No);

char Esp_odd_flg = 1;

#pragma cplusplus on
extern "C" {
char Esp_half_flg;
MOJI_BUF Esp_pkt_buf;
long Esp_cut_no;
long Esp_trans_no;
long Esp_trans_cnt[6];
}
#pragma cplusplus off

void Prim_trans(void) {
  Eff_sprt_trans();
}

void Trans_pointer_set(void) {
  Esp_pkt_buf.pNow = Esp_pkt_buf.Pkt[G.Cbuf_id];
}

/* Draws every active effect, and its reflection in rooms with a mirror. */
void Eff_sprt_trans(void) {
  POLY_FT4 *pP;
  ESP_WORK *pEff;
  GLOBAL *pG;
  ulong nSpr;
  ulong D0;
  ulong D1;
  ulong D2;
  VCUT *pCcut;
  SSEQUENCE *pAseq;
  ulong *pOt;
  long Proj;
  MATRIX *pWs;
  POLY_FT4 *pP_limit;
  ulong Be_flg;
  ulong Flg;
  MATRIX *pMws;
  MATRIX m;
  MATRIX workm;
  MATRIX workm2;
  VECTOR Vec;

  Esp_odd_flg = 1;
  pG = &G;
  pP = Esp_pkt_buf.pNow;
  D0 = pG->Cbuf_id;
  pP_limit = Esp_pkt_buf.Pkt[D0] + 0x180;
  Proj = ((ROOM_CUT *)pG->pRoom)->Cut[pG->Cut_no].ViewR >> 7;
  Esp_cut_no = pG->Cut_no;
  pCcut = pG->Cccut;
  pOt = (ulong *)pG->Ot1[D0];
  pEff = &Esp[96];
  pWs = &GsWSMATRIX;
  pMws = &GsMWSMATRIX;
  SetRotMatrix(pWs);
  SetTransMatrix(pWs);
  Esp_trans_no = 96;
  Esp_half_flg = 0;
  switch (G.Stage_no) {
  case 0:
    switch (G.Room_no) {
    case 0:
    case 4:
    case 8:
    case 10:
    case 27:
      Esp_half_flg = 1;
      break;
    }
    break;
  case 1:
  case 2:
  case 3:
  case 4:
  case 5:
  case 6:
    break;
  }
loop:
    Esp_trans_no--;
    Esp_odd_flg ^= 1;
    pEff--;
    D0 = pEff->Pos_x;
    D1 = pEff->Pos_y;
    D2 = pEff->Pos_z;
    workm.t[0] = D0;
    workm.t[1] = D1;
    workm.t[2] = D2;
    Be_flg = pEff->Be_flg;
    if (!Be_flg) {
      goto next;
    }
    pAseq = &pEff->pAnmseq[pEff->Anm_cnt];
    nSpr = pAseq->nSpr;
    if ((Be_flg & (ESPF_ON | ESPF_DISP)) != (ESPF_ON | ESPF_DISP) || !Hit_ck_point4((VECTOR *)workm.t, pCcut) || !nSpr) {
      goto next;
    }
    if (Be_flg & ESPF_SEMI) {
      D0 = 0x2E;
    } else {
      D0 = 0x2C;
    }
    D1 = pAseq->Twh;
    D2 = pAseq->pGp;
    if (Be_flg & ESPF_3D) {
      workm.t[0] = pEff->Hot_x + pEff->Mov_x;
      workm.t[1] = pEff->Hot_y + pEff->Mov_y;
      workm.t[2] = pEff->Hot_z + pEff->Mov_z;
      RotMatrix((SVECTOR *)&pEff->Cdir_x, &workm);
      CompM(&pEff->m, &workm, &workm2);
      CompM(pWs, &workm2, &m);
      gte_SetRotMatrix(&m);
      gte_SetTransMatrix(&m);
      if (G.Status_flg & STAT_MIRROR) {
        if (pP + nSpr + nSpr >= pP_limit) {
          pEff->Be_flg = 0;
          goto next;
        }
        Esp_trans_3d(pP, pEff, D1, nSpr, Proj, pOt, D0, D2);
        pP += nSpr;
        Vec.vx = pEff->Pos_x;
        Vec.vy = pEff->Pos_y;
        Vec.vz = pEff->Pos_z;
        if (Mirror_in_view(&pG->pRoom->pRcut[G.Cut_no], pG->Mirror_flg, &Vec.vx)) {
          CompM(pMws, &workm2, &m);
          gte_SetRotMatrix(&m);
          gte_SetTransMatrix(&m);
          Esp_trans_3d(pP, pEff, D1, nSpr, Proj, pOt, D0, D2);
          pP += nSpr;
        }
      } else {
        if (pP + nSpr >= pP_limit) {
          pEff->Be_flg = 0;
          goto next;
        }
        Esp_trans_3d(pP, pEff, D1, nSpr, Proj, pOt, D0, D2);
        pP += nSpr;
      }
      Flg = 1;
    } else {
      if (Flg) {
        gte_SetRotMatrix(pWs);
        gte_SetTransMatrix(pWs);
        Flg = 0;
      }
      if (G.Status_flg & STAT_MIRROR) {
        if (pP + nSpr + nSpr >= pP_limit) {
          pEff->Be_flg = 0;
          goto next;
        }
        Esp_trans_main(pP, pEff, D1, nSpr, Proj, pOt, D0, D2);
        pP += nSpr;
        Vec.vx = pEff->Pos_x;
        Vec.vy = pEff->Pos_y;
        Vec.vz = pEff->Pos_z;
        if (Mirror_in_view(&pG->pRoom->pRcut[G.Cut_no], pG->Mirror_flg, &Vec.vx)) {
          gte_SetRotMatrix(pMws);
          gte_SetTransMatrix(pMws);
          Esp_trans_main(pP, pEff, D1, nSpr, Proj, pOt, D0, D2);
          pP += nSpr;
          Flg = 1;
        }
      } else {
        if (pP + nSpr >= pP_limit) {
          pEff->Be_flg = 0;
          goto next;
        }
        Esp_trans_main(pP, pEff, D1, nSpr, Proj, pOt, D0, D2);
        pP += nSpr;
      }
    }
next:
  if (pEff != Esp) {
    goto loop;
  }
  Esp_pkt_buf.pNow = pP;
}

long Esp_3d_ofs = -300;

/* Draws an effect's sprites as screen-aligned quads scaled by distance. */
void Esp_trans_main(POLY_FT4 *pP, ESP_WORK *pEff, ulong Def_size, ulong nSpr, long Projection, ulong *pOt, ulong H_clarity,
                ulong pG_offset) {
  long D0;
  long D1;
  long D2;
  ulong Clut;
  long Hot_y;
  ulong Mag_x;
  ulong Mag_y;
  long Dummy;
  float Dummy_f;
  long Num;
  long Mode;
  long D3;
  long Tp;
  SPRITEGp *pSpGp;
  long Add;
  ulong *pOld_prim;
  long Def_size_s;
  long Disp;
  long Xsize;
  long Ysize;
  ulong Tpage;
  long Hot_x;
  float z;

  Dummy = 0;
  Disp = 1;
  Add = 0;
  Num = 0;
  Mode = 0;
  Esp_trans_cnt[0]++;
  gte_ldv0((SVECTOR *)&pEff->Pos_x);
  Dummy_f = 0.0f;
  Def_size_s = Def_size << 8;
  D3 = pEff->Mag;
  gte_rtps();
  pSpGp = &pEff->pSprg[pG_offset];
  Clut = pEff->Clut << 16;
  Tpage = pEff->Tpage << 16;
  D2 = Projection * (Def_size * D3);
  D0 = nSpr;
  gte_stsz(&D1);
  Tp = (Tpage >> 16) & 0x1F;
  if (Tp >= 30) {
    Tp -= 20;
  }
  D3 = (long)pP;
  if (D1 < 0) {
    return;
  }
  if (D1 >> 9 == 0) {
    return;
  }
  if ((ulong)D1 > 0x7FFF) {
    D1 = 0x7FFF;
  }
  if (CUT_IS(3, 0, 7) && D1 < 0x300) {
    return;
  }
  pOld_prim = pOt + (D1 >> 5);
  Add = 0;
  z = D1;
  do {
    *(ulong *)D3 = (*pOld_prim & 0xFFFFFF) | 0x9000000;
    *pOld_prim = D3 & 0xFFFFFF;
    D3 += sizeof(POLY_FT4);
  } while (--D0);
  gte_stsxy(&D0);
  Hot_x = D0 << 16;
  Hot_y = D0 & 0xFFFF0000;
  D0 = D2 / (D1 << 4);
  Xsize = D0 * pEff->Transx;
  Ysize = D0 * pEff->Transy;
  Mag_x = Xsize / Def_size;
  Mag_y = Ysize / Def_size;
  if (Mag_x >= 0x20000) {
    Def_size--;
  }
  if (Mag_y >= 0x20000) {
    Def_size_s -= 0x100;
  }
  Dummy = 0;
  Num = nSpr;
  DEBUG_PRINT("num %d mode %d dummy %d size %d clut %x hot %x mag %x %x", Num, Mode, Dummy, D2, Clut, Hot_y, Mag_x,
              Mag_y);
  do {
    pP->code = H_clarity;
    D2 = pSpGp->Ofsx;
    D3 = pSpGp->Ofsy;
    D0 = Hot_x + D2 * Mag_x;
    D1 = Hot_y + D3 * Mag_y;
    D2 = D0 + Xsize;
    D3 = D1 + Ysize;
    D0 = (ulong)D0 >> 16;
    D1 &= 0xFFFF0000;
    D2 = (ulong)D2 >> 16;
    D3 &= 0xFFFF0000;
    *(ulong *)&pP->x0 = Swap_half32(D0 | D1);
    *(ulong *)&pP->x1 = Swap_half32(D2 | D1);
    *(ulong *)&pP->x2 = Swap_half32(D0 | D3);
    *(ulong *)&pP->x3 = Swap_half32(D2 | D3);
    D0 = pSpGp->U;
    D1 = pSpGp->V << 8;
    D2 = D0 + Def_size;
    D3 = D1 + Def_size_s;
    *(ulong *)&pP->u0 = Swap32(D0 | D1 | Clut);
    *(ulong *)&pP->u1 = Swap32(D2 | D1 | Tpage);
    *(ulong *)&pP->u2 = Swap32(D0 | D3);
    *(ulong *)&pP->u3 = Swap32(D2 | D3);
    pP->tpage = Swap16(pP->tpage);
    pP->clut = Swap16(pP->clut);
    if (Num == 1) {
      Add = Esp_ofs_get((long)z, Tp, pP->u0, pP->v0);
    }
    if (CUT_IS(3, 2, 2)) {
      if (Tp == 1 && pP->u0 == 0 && pP->v0 == 0x28 && pP->u3 == 0x30 && pP->v3 == 0x57) {
        pP->v0++;
        pP->v1++;
      }
      if (Tp == 2 && pP->u0 == 0 && pP->v0 == 0x28 && pP->u3 == 0x30 && pP->v3 == 0x57) {
        pP->v0++;
        pP->v1++;
      }
    }
    if (Tp < 0 || Tp > 7) {
      switch (Tp) {
      case 10:
        pP->clut = (ushort)(((pP->clut >> 6) - 0x1E0) << 6);
        break;
      case 11:
        pP->clut = (ushort)(((pP->clut >> 6) - 0x1E8) << 6);
        if (pP->clut == 10) {
          pP->clut = 0;
        }
        break;
      default:
        DEBUG_MES("Sprite tpage error\n");
        break;
      }
    } else {
      pP->clut = (ushort)(pP->clut & ~0x3F);
    }
    if (CUT_IS(5, 1, 4)) {
      switch ((short)z) {
      case 0x17BE:
      case 0x17C2:
        Disp = 0;
        break;
      }
    }
    if (Add == 99999) {
      Disp = 0;
    }
    if (CUT_IS(0, 8, 3) && Tp == 3 && pP->u0 >= 0xE0) {
      pP->v0++;
      pP->v1++;
    }
    if (Disp == 1) {
      if ((D_room_7E85 & 1) && Esp_half_flg) {
        if (Esp_odd_flg) {
          if (Mode) {
            Spr_esp_put2(pP, 0, z + (Add << 5), 1);
          } else {
            Spr_esp_put(pP, Tp, z + (Add << 5), 1);
          }
        }
      } else {
        if (Mode) {
          Spr_esp_put2(pP, 0, z + (Add << 5), 1);
        } else {
          Spr_esp_put(pP, Tp, z + (Add << 5), 1);
        }
      }
    }
    pP++;
    pSpGp++;
  } while (--nSpr);
}

/* Draws an effect's sprites as quads turned by the current matrix. */
void Esp_trans_3d(POLY_FT4 *pP, ESP_WORK *pEff, ulong Def_size, ulong nSpr, long Projection, ulong *pOt, ulong H_clarity,
                ulong pG_offset) {
  SVECTOR Svec[4];
  ulong Clut;
  ulong Size_x;
  ulong Size_y;
  long Sz0;
  long Sz1;
  long Sz2;
  long Sz3;
  float Px;
  float Py;
  float Pz;
  SPRITEGp *pSpGp;
  long D1;
  long D0;
  long Otz;
  long Tp;
  long Ofs;
  long D2;
  long D3;
  long Add;
  ulong Tpage;
  long Mag_x;
  long Mag_y;
  float W;
  float H;

  Add = 0;
  Px = pEff->Pos_x;
  Py = pEff->Pos_y;
  Pz = pEff->Pos_z;
  D0 = (long)&pEff->pSprg[pG_offset];
  pSpGp = (SPRITEGp *)D0;
  if (pSpGp->U == 0) {
    pSpGp->U = 1;
  }
  Clut = pEff->Clut << 16;
  Tpage = pEff->Tpage << 16;
  Projection >>= 4;
  Tp = (Tpage >> 16) & 0x1F;
  if (Tp >= 30) {
    Tp -= 20;
  }
  Ofs = 0;
  if (CUT_IS(3, 14, 11)) {
    Ofs = 2000;
  }
  if (CUT_IS(6, 3, 11)) {
    Ofs = Esp_3d_ofs;
  }
  W = 16.0 * ((float)pEff->Transx / 4096.0 * ((float)Def_size * ((float)pEff->Mag / 4096.0)));
  H = 16.0 * ((float)pEff->Transy / 4096.0 * ((float)Def_size * ((float)pEff->Mag / 4096.0)));
  W *= 0.5;
  H *= 0.5;
  D1 = pEff->Mag * Projection;
  Mag_x = D1 * pEff->Transx >> 12;
  Mag_y = D1 * pEff->Transy >> 12;
  Size_x = Def_size * Mag_x >> 12;
  Size_y = Def_size * Mag_y >> 12;
  Def_size--;
  Svec[0].vz = 0;
  Svec[1].vz = 0;
  Svec[2].vz = 0;
  Svec[3].vz = 0;
  do {
    D0 = pSpGp->Ofsx * Mag_x >> 12;
    D1 = pSpGp->Ofsy * Mag_y >> 12;
    Svec[0].vx = D0;
    Svec[0].vy = D1;
    gte_ldv0(&Svec[0]);
    D2 = D0 + Size_x;
    D3 = D1 + Size_y;
    gte_rtps();
    Svec[1].vx = D2;
    Svec[1].vy = D1;
    Svec[2].vx = D0;
    Svec[2].vy = D3;
    Svec[3].vx = D2;
    Svec[3].vy = D3;
    gte_stsxy((long *)&pP->x0);
    *(ulong *)&pP->x0 = Swap_half32(*(ulong *)&pP->x0);
    gte_stsz(&Sz0);
    gte_ldv3(&Svec[1], &Svec[2], &Svec[3]);
    gte_rtpt();
    gte_stsz3(&Sz1, &Sz2, &Sz3);
    Otz = Sz0 + Sz1 + Sz2 + Sz3;
    Otz >>= 4;
    gte_stsxy3((long *)&pP->x1, (long *)&pP->x2, (long *)&pP->x3);
    *(ulong *)&pP->x1 = Swap_half32(*(ulong *)&pP->x1);
    *(ulong *)&pP->x2 = Swap_half32(*(ulong *)&pP->x2);
    *(ulong *)&pP->x3 = Swap_half32(*(ulong *)&pP->x3);
    if (Otz > 0x1FFF) {
      Otz = 0x1FFF;
    }
    if (Otz < 0) {
      return;
    }
    if (Otz >> 8 == 0) {
      return;
    }
    D0 = pSpGp->U;
    D1 = pSpGp->V << 8;
    D2 = D0 + Def_size;
    D3 = D1 + (Def_size << 8);
    *(ulong *)&pP->u0 = Swap32(D0 | D1 | Clut);
    *(ulong *)&pP->u1 = Swap32(D2 | D1 | Tpage);
    *(ulong *)&pP->u2 = Swap32(D0 | D3);
    *(ulong *)&pP->u3 = Swap32(D2 | D3);
    pP->code = H_clarity;
    pP->tpage = Swap16(pP->tpage);
    pP->clut = Swap16(pP->clut);
    Add = Esp_3d_ofs_get(Otz);
    if (Tp < 0 || Tp > 7) {
      switch (Tp) {
      case 10:
        pP->clut = (ushort)(((pP->clut >> 6) - 0x1E0) << 6);
        break;
      case 11:
        pP->clut = (ushort)(((pP->clut >> 6) - 0x1E8) << 6);
        if (pP->clut == 10) {
          pP->clut = 0;
        }
        break;
      default:
        DEBUG_MES("Sprite tpage error\n");
        break;
      }
    } else {
      pP->clut = (ushort)(pP->clut & ~0x3F);
    }
    if (CUT_IS(4, 3, 1) || CUT_IS(4, 3, 2)) {
      if (Tp == 0) {
        pP->clut = 0x480;
      }
    }
    if ((D_room_7E85 & 1) && Esp_half_flg) {
      if (Esp_odd_flg) {
        Spr_esp_3d_put(pP, Tp, Ofs + ((Otz + Add) << 2), 2);
      }
    } else {
      if (CUT_IS(3, 10, 5)) {
        Ofs -= 500;
      }
      Spr_esp_3d_put(pP, Tp, Ofs + ((Otz + Add) << 2), 2);
    }
    pSpGp++;
    pP++;
  } while (--nSpr);
}

void Trans_work_init(void) {
  POLY_FT4 *p;
  ulong n;

  p = Esp_pkt_buf.Pkt[0];
  n = 0x300;
  do {
    p->tag = Swap32(0x9000000);
    *(ulong *)&p->r0 = Swap32(0x2c808080);
    p++;
  } while (--n != 0);
  Esp_pkt_buf.pNow = Esp_pkt_buf.Pkt[G.Cbuf_id];
}

#define MOJI_CK (a == 10 && b >= 0xa0 && b <= 0xd0 && c == 0xd0)

long Esp_ofs_get(long No, ushort a, ushort b, ushort c) {
  long r;

  r = 0;
  r = -2;
  switch (G.Stage_no) {
  case 0:
    switch (G.Room_no) {
    case 12:
      switch (G.Cut_no) {
      case 8:
        switch (No) {
        case 0xfa7:
          if (MOJI_CK) {
            r += 6;
          }
          break;
        }
        break;
      }
      break;
    case 21:
      switch (G.Cut_no) {
      case 1:
        if (MOJI_CK) {
          r = 99999;
        }
        break;
      }
      break;
    }
    break;
  case 2:
    switch (G.Room_no) {
    case 1:
      switch (G.Cut_no) {
      case 6:
        if (MOJI_CK) {
          r = 99999;
        }
        break;
      }
      break;
    case 11:
      switch (G.Cut_no) {
      case 2:
        if (MOJI_CK) {
          r = 99999;
        }
        break;
      }
      break;
    }
    break;
  case 3:
    switch (G.Room_no) {
    case 1:
      switch (G.Cut_no) {
      case 5:
        if (MOJI_CK) {
          r = 99999;
        }
        break;
      }
      break;
    case 9:
      switch (G.Cut_no) {
      case 8:
        if (MOJI_CK) {
          r = -16;
        }
        break;
      }
      break;
    }
    break;
  case 5:
    switch (G.Room_no) {
    case 3:
      switch (G.Cut_no) {
      case 15:
        r += 3;
        break;
      }
      break;
    case 8:
      switch (G.Cut_no) {
      case 8:
        if (MOJI_CK) {
          r = 8;
        }
        break;
      }
      break;
    case 10:
      switch (G.Cut_no) {
      case 2:
        if (MOJI_CK) {
          r = -150;
        }
        break;
      }
      break;
    case 16:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x1a53:
          if (MOJI_CK) {
            r += 1;
          }
          break;
        }
        break;
      case 10:
        switch (No) {
        case 0x1bc7:
          if (MOJI_CK) {
            r = -7;
          }
          break;
        }
        break;
      }
      break;
    }
    break;
  case 6:
    switch (G.Room_no) {
    case 4:
      switch (G.Cut_no) {
      case 4:
      case 5:
      case 6:
        if (MOJI_CK) {
          r = 99999;
        }
        break;
      }
      break;
    }
    break;
  }
  return r;
}

long Esp_3d_ofs_get(long No) {
  long r;

  r = 0;
  switch (G.Stage_no) {
  case 1:
    switch (G.Room_no) {
    case 19:
      switch (G.Cut_no) {
      case 4:
        switch (No) {
        case 0xd0b:
        case 0xd0f:
        case 0xd14:
        case 0xd18:
        case 0xd1d:
          r = 0xca;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 2:
    break;
  case 3:
    switch (G.Room_no) {
    case 9:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x91a:
          r = 0x78;
          break;
        }
        break;
      }
      break;
    case 10:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0xb47:
          r = 0x34;
          break;
        case 0xb4a:
          r = 0x48;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 4:
    break;
  case 5:
    switch (G.Room_no) {
    case 16:
      switch (G.Cut_no) {
      case 1:
      case 6:
        switch (No) {
        case 0xaf3:
          r = 0xa0;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 6:
    switch (G.Room_no) {
    case 3:
      switch (G.Cut_no) {
      case 11:
        switch (No) {
        case 0x3d9:
        case 0x458:
          r = 0x78;
          break;
        case 0x4e8:
        case 0x4f0:
          r = 0x78;
          break;
        }
        break;
      }
      break;
    }
    break;
  }
  return r;
}
