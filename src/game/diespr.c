#include "diedemo.h"
#include "debug_print.h"
#include "em_sub.h"
#include "gc_misc.h"
#include "libgte.h"
#include "main.h"
#include "os_func.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "tera.h"

long RotTransPers(SVECTOR *v, short *pXy, long *p, long *pFlag);

/* Death screen sheet: a 17x17 grid of textured quads that drops in, ripples and fades, with blood running
   down it after a critical kill. */

extern RCUT Camera;
extern void (*pDie_spr_tbl[4])(void);

DIESPR *pDiespr;

void Die_spr_init(void) {
  Spr_tex_free(0x10);
  if (!Tera_tex_load(0x12, BG_ADR, 1, 0x260)) {
    DEBUG_MES("Texture load error\n");
  }
  pDiespr = (DIESPR *)(BG_ADR + 0x15000);
  pDiespr->Rno = 0;
  pDiespr->Ctr2 = 0;
  Die_spr_move_init();
  if (Us_flg) {
    Die_blood_move_init();
  }
}

void Die_spr_move(void) {
  Set_view(Camera.View_p, Camera.View_r);
  Camera_pos_set(0, Camera.View_p, Camera.View_r);
  SetGeomScreen(208);
  Camera_fov_set(0, 0x3c);
  SetRotMatrix(&GsWSMATRIX);
  SetTransMatrix(&GsWSMATRIX);
  pDie_spr_tbl[pDiespr->Rno]();
  if (G.System_flg & SYS_EM_KILL) {
    Die_blood_move_main();
  }
}

void Die_spr_move_init(void) {
  short Ctr1;
  short Ctr2;
  short Ctr3;
  short Tx;
  short Ty;
  short Wx;
  short Wy;
  POLY_GT4 *pPgt4;
  uchar Uw;
  uchar Vh;
  short Vx;
  short Vz;
  short Dist;

  for (Ctr3 = 0; Ctr3 <= 1; Ctr3++) {
    pPgt4 = pDiespr->Pgt4[Ctr3];
    Ty = 0;
    for (Ctr2 = 0; Ctr2 <= 16; Ctr2++) {
      Tx = 0;
      for (Ctr1 = 0; Ctr1 <= 16; Ctr1++) {
        if (Ctr3) {
          pDiespr->Pos[Ctr1][Ctr2].vx = Vx = Ctr1 * 30;
          pDiespr->Pos[Ctr1][Ctr2].vz = Ctr2 * 11;
          pDiespr->Pos[Ctr1][Ctr2].vz += rcos(Ctr1 << 12) >> 9;
          Vz = pDiespr->Pos[Ctr1][Ctr2].vz;
          pDiespr->Pos[Ctr1][Ctr2].vy = 530;
          Wx = 240 - Vx;
          Wy = 88 - Vz;
          Dist = SquareRoot0(Wx * Wx + Wy * Wy);
          pDiespr->Dist[Ctr1][Ctr2] = Dist;
        }
        if (Ctr2 != 16 && Ctr1 != 16) {
          pPgt4->tpage = 0xb5;
          pPgt4->clut = 0x7fc0;
          *(ulong *)&pPgt4->r0 = 0x80808020;
          *(ulong *)&pPgt4->r1 = 0x80808020;
          *(ulong *)&pPgt4->r2 = 0x80808020;
          *(ulong *)&pPgt4->r3 = 0x80808020;
          Uw = Ctr1 == 15 ? 15 : 16;
          Vh = Ctr2 == 15 ? 3 : 4;
          pPgt4->u0 = Tx;
          pPgt4->v0 = Ty;
          pPgt4->u1 = Tx + Uw;
          pPgt4->v1 = Ty;
          pPgt4->u2 = Tx;
          pPgt4->v2 = Ty + Vh;
          pPgt4->u3 = Tx + Uw;
          pPgt4->v3 = Ty + Vh;
          pPgt4++;
          Tx += 16;
        }
      }
      Ty += 4;
    }
  }
  pDiespr->Ctr = 0;
  pDiespr->Free = 0;
  pDiespr->Addpos = 15;
  pDiespr->Addctr = 1;
  pDiespr->Move_start = (G.System_flg & SYS_EM_KILL) ? 52 : 22;
}

void Die_blood_move_init(void) {
  short Ctr1;
  short Ctr2;
  short Ctr3;
  short Ctr4;
  short Tx;
  short Ty;
  uchar Uw;
  uchar Vh;
  POLY_FT4 *pBlood;

  for (Ctr4 = 0; Ctr4 < 3; Ctr4++) {
    for (Ctr3 = 0; Ctr3 <= 1; Ctr3++) {
      pBlood = pDiespr->Blood[Ctr4][Ctr3];
      Ty = 64;
      for (Ctr2 = 0; Ctr2 < 16; Ctr2++) {
        Tx = 0;
        for (Ctr1 = 0; Ctr1 < 8; Ctr1++) {
          pBlood->tpage = 0x95;
          pBlood->clut = 0x7fc0;
          *(ulong *)&pBlood->r0 = 0x80000000;
          pBlood->pad1 = 0xff;
          pBlood->tag = 0;
          Uw = Ctr1 == 7 ? 31 : 32;
          Vh = 128;
          pBlood->u0 = Tx;
          pBlood->v0 = Ty;
          pBlood->u1 = Tx + Uw;
          pBlood->v1 = Ty;
          pBlood->u2 = Tx;
          pBlood->v2 = Ty + Vh;
          pBlood->u3 = Tx + Uw;
          pBlood->v3 = Ty + Vh;
          pBlood++;
          Tx += 32;
        }
      }
    }
  }
}

void Die_spr_move_main(void) {
  short Ctr1;
  short Ctr2;
  short r0;
  long Tmp;
  short Mv;
  SVECTOR p0;
  SVECTOR p1;
  SVECTOR p2;
  SVECTOR p3;
  POLY_GT4 *pPgt4;
  POLY_GT4 *pPgt4b;
  long Flag;

  if (++pDiespr->Ctr < pDiespr->Move_start) {
    return;
  }
  for (Ctr2 = 0; Ctr2 <= 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 <= 16; Ctr1++) {
      if (pDiespr->Addpos) {
        pDiespr->Pos[Ctr1][Ctr2].vy += pDiespr->Addpos;
      }
    }
  }
  if (--pDiespr->Addctr == 0) {
    switch (pDiespr->Addpos) {
      case 4:
        pDiespr->Addctr = 3;
        break;
      case 3:
        pDiespr->Addctr = 5;
        break;
      case 2:
        pDiespr->Addctr = 8;
        break;
      default:
        pDiespr->Addctr = 1;
        break;
    }
    pDiespr->Addpos -= pDiespr->Addpos != 0 ? 1 : 0;
  }
  pPgt4 = pDiespr->Pgt4[G.Cbuf_id];
  pPgt4b = pDiespr->Pgt4[G.Cbuf_id ^ 1];
  for (Ctr2 = 0; Ctr2 < 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 < 16; Ctr1++) {
      p0 = pDiespr->Pos[Ctr1][Ctr2];
      p1 = pDiespr->Pos[Ctr1 + 1][Ctr2];
      p2 = pDiespr->Pos[Ctr1][Ctr2 + 1];
      p3 = pDiespr->Pos[Ctr1 + 1][Ctr2 + 1];
      RotTransPers(&p0, &pPgt4->x0, &Flag, &Flag);
      Tmp = pPgt4->x0;
      pPgt4->x0 = pPgt4->y0;
      pPgt4->y0 = Tmp;
      RotTransPers(&p1, &pPgt4->x1, &Flag, &Flag);
      Tmp = pPgt4->x1;
      pPgt4->x1 = pPgt4->y1;
      pPgt4->y1 = Tmp;
      RotTransPers(&p2, &pPgt4->x2, &Flag, &Flag);
      Tmp = pPgt4->x2;
      pPgt4->x2 = pPgt4->y2;
      pPgt4->y2 = Tmp;
      RotTransPers(&p3, &pPgt4->x3, &Flag, &Flag);
      Tmp = pPgt4->x3;
      pPgt4->x3 = pPgt4->y3;
      pPgt4->y3 = Tmp;
      Mv = pDiespr->Ctr - pDiespr->Move_start;
      p0.vz += Mv * Ctr2 >> 1;
      p1.vz += Mv * Ctr2 >> 1;
      p2.vz += Mv * (Ctr2 + 1) >> 1;
      p3.vz += Mv * (Ctr2 + 1) >> 1;
      r0 = (255 - pDiespr->Dist[Ctr1][Ctr2]) / 28;
      r0 += pPgt4->code;
      r0 = r0 > 250 ? 250 : r0;
      pPgt4->code = r0;
      pPgt4b->code = r0;
      r0 = (255 - pDiespr->Dist[Ctr1 + 1][Ctr2]) / 28;
      r0 += pPgt4->p1;
      r0 = r0 > 250 ? 250 : r0;
      pPgt4->p1 = r0;
      pPgt4b->p1 = r0;
      r0 = (255 - pDiespr->Dist[Ctr1][Ctr2 + 1]) / 28;
      r0 += pPgt4->p2;
      r0 = r0 > 250 ? 250 : r0;
      pPgt4->p2 = r0;
      pPgt4b->p2 = r0;
      r0 = (255 - pDiespr->Dist[Ctr1 + 1][Ctr2 + 1]) / 28;
      r0 += pPgt4->p3;
      r0 = r0 > 250 ? 250 : r0;
      pPgt4->p3 = r0;
      pPgt4b->p3 = r0;
      pPgt4->tag = 0;
      pPgt4->clut = 0;
      Spr_gt4_put(pPgt4, 0x12, 0x7a60);
      pPgt4++;
      pPgt4b++;
    }
  }
  if (pDiespr->Ctr > pDiespr->Move_start + 48) {
    pDiespr->Ctr = 0;
    pDiespr->Rno++;
  }
}

void Die_spr_move_hold(void) {
  short Ctr1;
  short Ctr2;
  short Ctr3;
  long Tmp;
  SVECTOR p0;
  SVECTOR p1;
  SVECTOR p2;
  SVECTOR p3;
  POLY_GT4 *pPgt4;
  long Flag;

  pPgt4 = pDiespr->Pgt4[G.Cbuf_id];
  for (Ctr2 = 0; Ctr2 <= 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 <= 16; Ctr1++) {
      if (Ctr2 == 15 && (Ctr1 & 1)) {
        pDiespr->Pos[Ctr1][Ctr2].vz += Rnd() & 1;
      }
      if (Ctr2 == 12 && !(Ctr1 & 1) && (pDiespr->Ctr & 1)) {
        for (Ctr3 = Ctr2; Ctr3 <= 16; Ctr3++) {
          pDiespr->Pos[Ctr1][Ctr3].vz += Rnd() & 1;
        }
      }
    }
  }
  for (Ctr2 = 0; Ctr2 < 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 < 16; Ctr1++) {
      p0 = pDiespr->Pos[Ctr1][Ctr2];
      p1 = pDiespr->Pos[Ctr1 + 1][Ctr2];
      p2 = pDiespr->Pos[Ctr1][Ctr2 + 1];
      p3 = pDiespr->Pos[Ctr1 + 1][Ctr2 + 1];
      RotTransPers(&p0, &pPgt4->x0, &Flag, &Flag);
      Tmp = pPgt4->x0;
      pPgt4->x0 = pPgt4->y0;
      pPgt4->y0 = Tmp;
      RotTransPers(&p1, &pPgt4->x1, &Flag, &Flag);
      Tmp = pPgt4->x1;
      pPgt4->x1 = pPgt4->y1;
      pPgt4->y1 = Tmp;
      RotTransPers(&p2, &pPgt4->x2, &Flag, &Flag);
      Tmp = pPgt4->x2;
      pPgt4->x2 = pPgt4->y2;
      pPgt4->y2 = Tmp;
      RotTransPers(&p3, &pPgt4->x3, &Flag, &Flag);
      Tmp = pPgt4->x3;
      pPgt4->x3 = pPgt4->y3;
      pPgt4->y3 = Tmp;
      pPgt4->tag = 0;
      pPgt4->clut = 0;
      Spr_gt4_put(pPgt4, 0x12, 0x7a60);
      pPgt4++;
    }
  }
  if (++pDiespr->Ctr > 60) {
    pDiespr->Ctr = 0;
    pDiespr->Rno++;
  }
}

void Die_spr_move_erase(void) {
  short Ctr1;
  short Ctr2;
  short r0;
  long Tvy;
  short Dist;
  long Tmp;
  SVECTOR p0;
  SVECTOR p1;
  SVECTOR p2;
  SVECTOR p3;
  POLY_GT4 *pPgt4;
  long Flag;

  for (Ctr2 = 0; Ctr2 <= 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 <= 16; Ctr1++) {
      pDiespr->Pos[Ctr1][Ctr2].vy = 0;
      Dist = pDiespr->Dist[Ctr1][Ctr2];
      Tvy = rsin((Dist << 6) - (pDiespr->Ctr << 7)) >> 6;
      Tvy *= pDiespr->Ctr;
      Tvy /= Dist * 20 / 255 + 80;
      Tvy += 671;
      pDiespr->Pos[Ctr1][Ctr2].vy += (short)Tvy;
    }
  }
  pPgt4 = pDiespr->Pgt4[G.Cbuf_id];
  for (Ctr2 = 0; Ctr2 < 16; Ctr2++) {
    for (Ctr1 = 0; Ctr1 < 16; Ctr1++) {
      p0 = pDiespr->Pos[Ctr1][Ctr2];
      p1 = pDiespr->Pos[Ctr1 + 1][Ctr2];
      p2 = pDiespr->Pos[Ctr1][Ctr2 + 1];
      p3 = pDiespr->Pos[Ctr1 + 1][Ctr2 + 1];
      RotTransPers(&p0, &pPgt4->x0, &Flag, &Flag);
      Tmp = pPgt4->x0;
      pPgt4->x0 = pPgt4->y0;
      pPgt4->y0 = Tmp;
      RotTransPers(&p1, &pPgt4->x1, &Flag, &Flag);
      Tmp = pPgt4->x1;
      pPgt4->x1 = pPgt4->y1;
      pPgt4->y1 = Tmp;
      RotTransPers(&p2, &pPgt4->x2, &Flag, &Flag);
      Tmp = pPgt4->x2;
      pPgt4->x2 = pPgt4->y2;
      pPgt4->y2 = Tmp;
      RotTransPers(&p3, &pPgt4->x3, &Flag, &Flag);
      Tmp = pPgt4->x3;
      pPgt4->x3 = pPgt4->y3;
      pPgt4->y3 = Tmp;
      r0 = pPgt4->code;
      r0 -= (255 - pDiespr->Dist[Ctr1][Ctr2]) >> 5;
      r0 = r0 < 0 ? 0 : r0;
      pPgt4->code = r0;
      r0 = pPgt4->p1;
      r0 -= (255 - pDiespr->Dist[Ctr1 + 1][Ctr2]) >> 5;
      r0 = r0 < 0 ? 0 : r0;
      pPgt4->p1 = r0;
      r0 = pPgt4->p2;
      r0 -= (255 - pDiespr->Dist[Ctr1][Ctr2 + 1]) >> 5;
      r0 = r0 < 0 ? 0 : r0;
      pPgt4->p2 = r0;
      r0 = pPgt4->p3;
      r0 -= (255 - pDiespr->Dist[Ctr1 + 1][Ctr2 + 1]) >> 5;
      r0 = r0 < 0 ? 0 : r0;
      pPgt4->p3 = r0;
      pPgt4->tag = 0;
      pPgt4->clut = 0;
      Spr_gt4_put(pPgt4, 0x12, 0x7a60);
      pPgt4++;
    }
  }
  if (++pDiespr->Ctr > 200) {
    pDiespr->Ctr = 0;
    pDiespr->Rno++;
  }
}

void Die_spr_move_end(void) {
  if (++pDiespr->Ctr > 180) {
    pDiespr->Ctr = 0;
    pDiespr->Rno = 0;
    Spr_tex_free(0x12);
  }
}

void Die_blood_move_main(void) {
  short Ctr;
  short Ctr1;
  short Ctr2;
  short Ctr3;
  long Tvy;
  short D;
  long Mul;
  long Tmp;
  SVECTOR p0;
  SVECTOR p1;
  SVECTOR p2;
  SVECTOR p3;
  POLY_FT4 *pBlood;
  long Flag;

  Ctr = 100 - pDiespr->Ctr2;
  if (Ctr == 100) {
    Snd_se_stad(0x4000080, 0);
  }
  if (!Us_flg) {
    pDiespr->Ctr2++;
    return;
  }
  if (Ctr < 0) {
    return;
  }
  for (Ctr3 = 0; Ctr3 < 3; Ctr3++) {
    pBlood = pDiespr->Blood[Ctr3][G.Cbuf_id];
    Ctr2 = 0;
    for (Ctr1 = 0; Ctr1 < 16; Ctr1 += 2) {
      p0 = pDiespr->Pos[Ctr1][Ctr2];
      p1 = pDiespr->Pos[Ctr1 + 2][Ctr2];
      p2 = pDiespr->Pos[Ctr1][Ctr2 + 1];
      p3 = pDiespr->Pos[Ctr1 + 2][Ctr2 + 1];
      switch (Ctr3) {
        case 0:
          if (pDiespr->Ctr2 < 5) {
            pBlood->pad1 = pDiespr->Ctr2 * 40;
            Tvy = pDiespr->Ctr2 * pDiespr->Ctr2 * 14 + 360;
          } else {
            pBlood->pad1 = 240;
            Tvy = 600;
          }
          p0.vx += 90, p1.vx += 90, p2.vx += 90, p3.vx += 90;
          break;
        case 1:
          D = pDiespr->Ctr2 - 4;
          if (D < 0) {
            break;
          }
          if (D < 5) {
            pBlood->pad1 = D * 40;
            Tvy = D * D * 14 + 200;
          } else {
            pBlood->pad1 = 240;
            Tvy = 440;
          }
          p0.vx += 260;
          p1.vx += 260;
          p2.vx += 260;
          p3.vx += 260;
          p0.vz -= 112;
          p1.vz -= 112;
          p2.vz -= 112;
          p3.vz -= 112;
          break;
        case 2:
          D = pDiespr->Ctr2 - 9;
          if (D < 0) {
            break;
          }
          if (D < 3) {
            pBlood->pad1 = D * 40;
            Tvy = D * D * 10 + 160;
          } else {
            pBlood->pad1 = 240;
            Tvy = 320;
          }
          p0.vx -= 270;
          p1.vx -= 270;
          p2.vx -= 270;
          p3.vx -= 270;
          p0.vz -= 84;
          p1.vz -= 84;
          p2.vz -= 84;
          p3.vz -= 84;
          break;
      }
      if (pBlood->pad1) {
        p0.vz *= 2;
        p1.vz *= 2;
        p2.vz *= 2;
        p3.vz *= 2;
        p0.vy = Tvy;
        p1.vy = Tvy;
        p2.vy = Tvy;
        p3.vy = Tvy;
        if (pDiespr->Ctr2 > 20) {
          Mul = rcos((Ctr3 << 16) + (Ctr1 << 6)) + 4096 + rcos((Ctr1 + Ctr3 * 7) << 8);
          Mul /= 320;
          Mul *= pDiespr->Ctr2 - 20;
          switch ((Ctr1 >> 1) & 3) {
            case 0:
            case 3:
              p0.vz += Mul * (Ctr2 + 1) / 40;
              p1.vz += Mul * (Ctr2 + 1) / 40;
              p2.vz += Mul * (Ctr2 + 2) / 40;
              p3.vz += Mul * (Ctr2 + 2) / 40;
              break;
            case 1:
              p0.vz += Mul * (Ctr2 + 1) / 40;
              p1.vz += Mul * (Ctr2 + 1) / 40;
              p2.vz += Mul * (Ctr2 + 2) / 40;
              p3.vz += Mul * (Ctr2 + 2) / 40;
              break;
            case 2:
              p0.vz += Mul * (Ctr2 + 1) / 40;
              p1.vz += Mul * (Ctr2 + 1) / 40;
              p2.vz += Mul * (Ctr2 + 2) / 40;
              p3.vz += Mul * (Ctr2 + 2) / 40;
              break;
          }
          if (Ctr2 == 15) {
            p2.vz += (short)Mul;
            p3.vz += (short)Mul;
          }
        }
        p2.vz += 240;
        p3.vz += 240;
        RotTransPers(&p0, &pBlood->x0, &Flag, &Flag);
        Tmp = pBlood->x0;
        pBlood->x0 = pBlood->y0;
        pBlood->y0 = Tmp;
        RotTransPers(&p1, &pBlood->x1, &Flag, &Flag);
        Tmp = pBlood->x1;
        pBlood->x1 = pBlood->y1;
        pBlood->y1 = Tmp;
        RotTransPers(&p2, &pBlood->x2, &Flag, &Flag);
        Tmp = pBlood->x2;
        pBlood->x2 = pBlood->y2;
        pBlood->y2 = Tmp;
        RotTransPers(&p3, &pBlood->x3, &Flag, &Flag);
        Tmp = pBlood->x3;
        pBlood->x3 = pBlood->y3;
        pBlood->y3 = Tmp;
        if (Ctr <= 40) {
          pBlood->pad1 = Ctr * 12 / 2;
          if (Ctr < 20) {
            pDiespr->Free = 1;
            pBlood->pad1 = Ctr * 12 / 4;
          }
        }
        pBlood->code = 2;
        pBlood->tpage = 0x1015;
        pBlood->clut = 0;
        DCStoreRange(pBlood, 0x28);
        Spr_die_ft4_put(pBlood, 0x12, 31328.0f);
      }
      pBlood++;
    }
  }
  pDiespr->Ctr2++;
}

RCUT Camera = {0, 0x683c, {240, 1008, 88}, {240, -792, 88}, 0};

void (*pDie_spr_tbl[4])(void) = {Die_spr_move_main, Die_spr_move_hold, Die_spr_move_erase, Die_spr_move_end};

void Die_spr_load(void) {
  uchar Id;

  Id = G.Player_Id;
  if (!(G.System_flg & SYS_EM_KILL) && (G.Status_flg & STAT_SUB_PLAYER) && G.pEnemy[1]->Routine_0 == 3) {
    Diedemo.Free2 = 1;
    if (G.pEnemy[1]->Id & 4) {
      Id = 15;
    } else {
      Id = 14;
    }
  }
  switch (Id) {
    case 0:
    case 2:
    case 4:
    case 6:
    case 8:
    case 10:
      Snd_file_load("common/datu/died00.die", BG_ADR, 4);
      break;
    case 1:
    case 3:
    case 5:
    case 7:
    case 9:
      Snd_file_load("common/datu/died01.die", BG_ADR, 4);
      break;
    case 14:
      Snd_file_load("common/datu/died0e.die", BG_ADR, 4);
      break;
    case 15:
      Snd_file_load("common/datu/died0f.die", BG_ADR, 4);
      break;
    case 12:
      Snd_file_load("common/datu/died0c.die", BG_ADR, 4);
      break;
    case 13:
      Snd_file_load("common/datu/died0d.die", BG_ADR, 4);
      break;
    case 11:
      Snd_file_load("common/datu/died0b.die", BG_ADR, 4);
      break;
    default:
      Snd_file_load("common/datu/died00.die", BG_ADR, 4);
      break;
  }
}

void Die_snd_trans(ulong Size) {
  ulong no;

  if (G.Player_Id & 1) {
    no = 0x19;
  } else {
    no = 0x18;
  }
  switch (G.Player_Id) {
    case 11:
      no = 0x1a;
      break;
    case 12:
      no = 0x1b;
      break;
    case 13:
      no = 0x1c;
      break;
    case 14:
      no = 0x1d;
      break;
    case 15:
      no = 0x1e;
      break;
  }
  DEBUG_PRINT("die sound %d\n", no);
  Snd_sys_core_set((uchar)no, 0);
}
