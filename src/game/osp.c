#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "esp.h"
#include "main.h"
#include "screens.h"
#include "spr.h"
#include "sub.h"

/* Background sprite overlays of the room cuts ("common/bin/osp.bin"). */

typedef struct {
  uchar Flg;
  uchar Id;
  ushort Ofs;
} OSP_ENT;

typedef struct {
  ulong Id;
  long Flg;
  signed char Ofs[0x100];
} OSP_DATA;

long Psp_ofs_get(long No);

static OSP_ENT *pOsp_ent;
static SPRT *pOsp_sprt[2];
static char Osp_load_flg;
static OSP_DATA Osp_data[16];

void Psp_init0(void) {
  pOsp_ent = (OSP_ENT *)G.pFree_work;
  G.pFree_work = (uchar *)(pOsp_ent + G.pRoom->nSprite_max);
}

void Psp_init1(void) {
  pOsp_sprt[0] = (SPRT *)G.pFree_work;
  pOsp_sprt[1] = pOsp_sprt[0] + G.pRoom->nSprite_max;
  G.pFree_work = (uchar *)(pOsp_sprt[1] + G.pRoom->nSprite_max);
}

void Psp_set(void) {
  OSP_ENT *p;
  SPRT *s;
  uchar *q;
  ulong Wh;
  ulong n;
  ulong Xy;
  ulong Cnt;
  ulong k;
  ulong Uv;
  ulong Y;
  uchar *pData;
  long Zero;

  pData = (uchar *)G.pRoom->pRcut[G.Cut_no].pSp;
  DEBUG_PRINT("osp flg %x\n", G.Status_flg);
  if (*(ulong *)pData == 0xffffffff) {
    G.pRoom->nSprite = 0;
  } else {
    Zero = 0;
    DEBUG_PRINT("osp data %x\n", pData);
    Psp_page_load(BG_ADR + 0x28014, 0x10, 0, 0, 0, 0);
    G.pRoom->nSprite = Swap32(*(ulong *)pData) >> 16;
    n = G.pRoom->nSprite;
    k = n;
    p = pOsp_ent;
    do {
      p->Flg = 0;
      p++;
    } while (--n != 0);
    Cnt = Swap16(*(ushort *)pData);
    pData += 4;
    q = pData;
    q += Cnt * 8;
    for (; Cnt != 0; Cnt--) {
      n = Swap16(*(ushort *)pData);
      do {
        n--;
        k--;
        p--;
        p->Flg = 1;
        p->Id = Cnt;
        p->Ofs = Swap16(((ushort *)q)[2]);
        Uv = Swap16(((ushort *)q)[0]);
        Y = (Swap16(((short *)pData)[3]) + q[3]) << 16;
        Xy = q[2] + Swap16(((short *)pData)[2]) + Y;
        if (Swap16(((ushort *)q)[3]) == 0) {
          Wh = Swap16(((ushort *)q)[5]);
          Wh = (Wh << 16) + Swap16(((ushort *)q)[4]);
          q += 12;
        } else {
          Wh = Swap16(((ushort *)q)[3]);
          Wh = Wh + (Wh << 16);
          q += 8;
        }
        s = pOsp_sprt[0] + k;
        *(ulong *)&s->r0 = Swap32(0x65808080);
        *(ulong *)&s->x0 = Swap_half32(Xy);
        *(ulong *)&s->u0 = Swap32(Uv);
        *(ulong *)&s->w = Swap_half32(Wh);
        s = pOsp_sprt[1] + k;
        *(ulong *)&s->r0 = Swap32(0x65808080);
        *(ulong *)&s->x0 = Swap_half32(Xy);
        *(ulong *)&s->u0 = Swap32(Uv);
        *(ulong *)&s->w = Swap_half32(Wh);
      } while (n != 0);
      pData += 8;
    }
  }
}

void Psp_data_load(void) {
  long i;

  Osp_load_flg = 1;
  if (Dvd_part_read("common/bin/osp.bin", Osp_data,
                 G.Room_no * 16 * sizeof(OSP_DATA) + G.Stage_no * 32 * 16 * sizeof(OSP_DATA), sizeof(Osp_data),
                 4) == 0) {
    Load_err = 0;
    Osp_load_flg = 0;
  }
  for (i = 0; i < 16; i++) {
    Osp_data[i].Id = Swap32(Osp_data[i].Id);
    Osp_data[i].Flg = Swap32(Osp_data[i].Flg);
  }
}

void Psp_trans(void) {
  SPRT S;
  SPRT S2;
  SPRT S3;
  SPRT *pS;
  OSP_ENT *pE;
  ulong i;
  ulong Id;
  long Ofs;
  char Flg;
  long Dy;
  long Cnt;
  ulong Max;
  ulong *pFlg;

  Cnt = 0;
  if (Osp_off_flg != 1) {
    Id = G.Cut_no | (G.Stage_no << 16 | G.Room_no << 8);
    pFlg = (ulong *)((uchar *)&G + G.Cut_no * 16 + 0x8738);
    pE = pOsp_ent;
    i = G.pRoom->nSprite;
    Max = i;
    if (G.Stage_no == 3 && G.Room_no == 14 && G.Cut_no == 11) {
      Flg = 1;
    } else {
      Flg = 0;
    }
    if (Osp_load_flg) {
      DEBUG_PRINT("osp flg %x\n", Osp_data[G.Cut_no].Flg);
    }
    for (i = 0; i < Max; i++, pE++) {
      if ((pE->Flg & 1) && Flg_ck(pFlg, pE->Id)) {
        pS = &pOsp_sprt[G.Cbuf_id][i];
        pS->clut = 0;
        pS->code = 0;
        if (Cnt++ == 0) {
          S = *pS;
          S.x0 = 0x140;
          S.y0 = 0xf0;
          S.u0 = 0;
          S.v0 = 0;
          S.w = 8;
          S.h = 8;
          Psp_sprt_put(&S, 0x10, 0x7fe0, Id);
        }
        Dy = 0;
        if (Id == 0x5030a) {
          if (i == 0x1b || i == 0x1a || i == 0x22 || i == 0x23) {
            Dy = -15;
          }
        }
        Ofs = Psp_ofs_get(i);
        switch (G.Stage_no) {
        case 0:
          switch (G.Room_no) {
          case 1:
            switch (G.Cut_no) {
            case 0:
              switch (i) {
              case 0x30:
                pS->x0 = 0x13f;
                pS->y0 = 0xef;
              }
            }
          }
        }
        if (Osp_load_flg && Osp_data[G.Cut_no].Flg) {
          if (Flg) {
            Psp_sprt_put(pS, 0x10, (Ofs + Osp_data[G.Cut_no].Ofs[i] * 2 + pE->Ofs) << 5, Id);
          } else {
            Psp_sprt_put(pS, 0x10, (Ofs + (pE->Ofs + Osp_data[G.Cut_no].Ofs[i] - Dy)) << 5, Id);
          }
        } else {
          Psp_sprt_put(pS, 0x10, (pE->Ofs + Ofs) << 5, Id);
        }
      }
    }
    switch (Id) {
    case 0x11902:
    case 0x20803:
      S2.x0 = 0;
      S2.y0 = 0x38;
      S2.u0 = 0;
      S2.v0 = 0x38;
      S2.w = 0x37;
      S2.h = 0xa0;
      Psp_sprt_z_put(&S2, 0x15c0);
      break;
    case 0x120a:
      S3.x0 = 0xaa;
      S3.y0 = 0x96;
      S3.u0 = 0xaa;
      S3.v0 = 0x96;
      S3.w = 0x32;
      S3.h = 0x32;
      Psp_sprt_z_put(&S3, 0x2e20);
      break;
    }
  }
}

long Psp_ofs_get(long No) {
  long r;

  r = 0;
  switch (G.Stage_no) {
  case 0:
    switch (G.Room_no) {
    case 0:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0x3:
        case 0x4:
        case 0x5:
        case 0x6:
          r = 7;
          break;
        }
        break;
      }
      break;
    case 3:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0x38:
        case 0x39:
        case 0x3a:
        case 0x3b:
        case 0x3c:
        case 0x3d:
          r = 10;
          break;
        }
        break;
      case 12:
        switch (No) {
        case 0x1f:
        case 0x21:
        case 0x24:
        case 0x26:
          r = 10;
          break;
        }
        break;
      }
      break;
    case 5:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x17:
        case 0x19:
        case 0x1b:
          r = 20;
          break;
        }
        break;
      }
      break;
    case 8:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0x2:
        case 0x6:
          r = 10;
          break;
        }
        break;
      case 11:
        switch (No) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x4:
        case 0x5:
        case 0x6:
          r = 10;
          break;
        case 0x3:
          break;
        }
        break;
      case 13:
        switch (No) {
        case 0x3:
        case 0x8:
        case 0xf:
          r = 10;
          break;
        case 0x4:
        case 0x6:
        case 0x9:
        case 0xb:
        case 0xd:
          r = 10;
          break;
        }
        break;
      }
      break;
    case 12:
      switch (G.Cut_no) {
      case 1:
        switch (No) {
        case 0x32:
          r = 10;
          break;
        }
        break;
      }
      break;
    case 16:
      switch (G.Cut_no) {
      case 14:
        switch (No) {
        case 0x1d:
        case 0x20:
          r = 100;
          break;
        }
        break;
      }
      break;
    case 17:
      switch (G.Cut_no) {
      case 6:
        switch (No) {
        case 0x11:
        case 0x12:
        case 0x13:
          break;
        }
        break;
      }
      break;
    case 27:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0x1e:
        case 0x1f:
          r = 15;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 1:
    switch (G.Room_no) {
    case 5:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x17:
        case 0x18:
        case 0x1a:
        case 0x1c:
        case 0x1e:
          r = 24;
          break;
        case 0x14:
        case 0x23:
        case 0x24:
        case 0x25:
        case 0x26:
        case 0x28:
        case 0x2b:
        case 0x2d:
        case 0x2e:
          r = 52;
          break;
        }
        break;
      }
      break;
    case 8:
      switch (G.Cut_no) {
      case 1:
        switch (No) {
        case 0x34:
        case 0x35:
          r = 6;
          break;
        }
        break;
      }
      break;
    case 12:
      switch (G.Cut_no) {
      case 3:
        if (No >= 0x40 && No <= 0x4e) {
          r = 18;
        }
        break;
      }
      break;
    case 15:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0x0:
        case 0x2:
          r = 10;
          break;
        case 0x1:
          break;
        }
        break;
      case 4:
        switch (No) {
        case 0x6:
        case 0x8:
        case 0xa:
          r = 10;
          break;
        }
        break;
      case 3:
        break;
      }
      break;
    case 16:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x50:
        case 0x51:
          r = 3;
          break;
        }
        break;
      }
      break;
    case 19:
      switch (G.Cut_no) {
      case 1:
        switch (No) {
        case 0x9:
        case 0xa:
        case 0xb:
          r = 100;
          break;
        }
        break;
      }
      break;
    case 22:
      switch (G.Cut_no) {
      case 1:
        switch (No) {
        case 0x5:
        case 0x7:
        case 0x9:
          r = 10;
          break;
        }
        break;
      }
      break;
    case 27:
      switch (G.Cut_no) {
      case 2:
        switch (No) {
        case 0x3b:
        case 0x3c:
          r = 6;
          break;
        }
        break;
      case 3:
        switch (No) {
        case 0x31:
        case 0x32:
        case 0x39:
        case 0x3a:
          r = 3;
          break;
        case 0x56:
          r = 6;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 2:
    switch (G.Room_no) {
    case 0:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x8:
        case 0xa:
        case 0xb:
        case 0xc:
          if (G.Status_flg & STAT_EVENT) {
            r = -15;
          }
          break;
        case 0x9:
          break;
        }
        break;
      }
      break;
    case 5:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x8:
        case 0xc:
        case 0xd:
        case 0x11:
        case 0x12:
        case 0x16:
          r = 10;
          break;
        }
        break;
      }
      break;
    case 6:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0x5:
        case 0x8:
          r = 31;
          break;
        }
        break;
      }
      break;
    case 11:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0xf:
        case 0x11:
        case 0x12:
          r = 30;
          break;
        case 0x10:
          break;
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
      case 0:
        switch (No) {
        case 0x32:
        case 0x33:
        case 0x35:
        case 0x36:
          r = 20;
          break;
        case 0x34:
          break;
        }
        break;
      case 4:
        switch (No) {
        case 0x20:
        case 0x22:
          r = -4;
          break;
        case 0x21:
          break;
        }
        break;
      case 5:
        switch (No) {
        case 0x0:
        case 0x1:
        case 0x3:
        case 0x4:
        case 0x5:
        case 0x7:
        case 0x8:
        case 0x9:
        case 0xb:
        case 0xc:
        case 0xe:
        case 0xf:
          r = 40;
          break;
        }
        break;
      case 6:
        switch (No) {
        case 0x0:
        case 0x1:
        case 0x2:
        case 0x5:
        case 0x6:
        case 0x7:
        case 0xa:
        case 0xb:
        case 0xc:
        case 0xf:
        case 0x10:
        case 0x11:
        case 0x14:
        case 0x15:
        case 0x16:
          r = 40;
          break;
        }
        break;
      case 7:
        switch (No) {
        case 0x2a:
        case 0x2c:
        case 0x2e:
          r = 15;
          break;
        }
        break;
      }
      break;
    case 3:
      switch (G.Cut_no) {
      case 0:
        switch (No) {
        case 0x41:
        case 0x42:
        case 0x44:
        case 0x45:
          r = 30;
          break;
        case 0x43:
          break;
        }
        break;
      case 2:
        switch (No) {
        case 0x39:
        case 0x3a:
        case 0x44:
          r = 5;
          break;
        }
        break;
      case 1:
        break;
      }
      break;
    case 10:
      switch (G.Cut_no) {
      case 9:
        switch (No) {
        case 0x28:
        case 0x2b:
        case 0x2c:
          r = -10;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 4:
    switch (G.Room_no) {
    case 4:
      switch (G.Cut_no) {
      case 1:
        switch (No) {
        case 0x18:
          r = 5;
          break;
        }
        break;
      case 4:
        switch (No) {
        case 0x20:
        case 0x22:
          r = 16;
          break;
        case 0x21:
          break;
        }
        break;
      case 9:
        switch (No) {
        case 0x1a:
        case 0x1b:
        case 0x1d:
        case 0x1f:
        case 0x21:
          r = 46;
          break;
        case 0x18:
        case 0x19:
        case 0x1c:
        case 0x1e:
        case 0x20:
        case 0x30:
        case 0x31:
        case 0x32:
        case 0x33:
          r = 46;
          break;
        }
        break;
      }
      break;
    case 5:
      switch (G.Cut_no) {
      case 1:
        switch (No) {
        case 0x18:
        case 0x1c:
          r = -1;
          break;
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
      case 3:
        switch (No) {
        case 0x12:
        case 0x13:
          r = -6;
          break;
        case 0x10:
        case 0x11:
          r = -10;
          break;
        }
        break;
      case 10:
        switch (No) {
        case 0x52:
          r = -12;
          break;
        case 0x51:
          r = -18;
          break;
        case 0x50:
          r = -29;
          break;
        case 0x4f:
          r = -38;
          break;
        case 0x4e:
          r = -14;
          break;
        case 0x4d:
          r = -40;
          break;
        case 0x55:
          r = 6;
          break;
        }
        break;
      }
      break;
    case 6:
      switch (G.Cut_no) {
      case 5:
        switch (No) {
        case 0x0:
        case 0x5:
          r = 9;
          break;
        }
        break;
      }
      break;
    case 13:
      switch (G.Cut_no) {
      case 4:
        switch (No) {
        case 0x2:
          r = -4;
          break;
        }
        break;
      }
      break;
    case 22:
      switch (G.Cut_no) {
      case 11:
        switch (No) {
        case 0x3b:
        case 0x3c:
        case 0x3d:
        case 0x3e:
        case 0x41:
        case 0x42:
        case 0x45:
        case 0x46:
        case 0x47:
        case 0x48:
          r = 10;
          break;
        }
        break;
      }
      break;
    case 23:
      switch (G.Cut_no) {
      case 3:
        switch (No) {
        case 0xf:
        case 0x10:
        case 0x15:
          if (!(G.Status_flg & STAT_EVENT)) {
            r = 10;
          }
          break;
        }
        break;
      case 15:
        switch (No) {
        case 0x23:
        case 0x24:
        case 0x25:
        case 0x29:
          r = 10;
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
      case 3:
        switch (No) {
        case 0x14:
        case 0x15:
        case 0x1a:
        case 0x1b:
          r = 11;
          break;
        }
        break;
      case 11:
        switch (No) {
        case 0x8:
        case 0x9:
          r = 7;
          break;
        }
        break;
      }
      break;
    }
    break;
  case 7:
    break;
  }

  return r;
}
