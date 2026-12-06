#include "re2.h"
#include "debug_print.h"
#include "main.h"
#include "sca.h"

/* Camera cut switching: the player crossing a cut-change area (VCUT) picks the next camera. */

#ifndef DOL
ulong Cut_check(ulong Flg) {
  GLOBAL *pG;
  VCUT *cp;

  pG = &G;
  for (cp = pG->Cccut_next + 1; (uchar)cp->Fcut == pG->Next_cut_no; cp++) {
    if (cp->Be_flg && (cp->nFloor == 0xff || (uchar)cp->nFloor == pG->Player_nFloor) &&
        Hit_ck_point4((VECTOR *)pG->Player_M.t, cp)) {
      Cut_change(cp->Tcut);
      return 1;
    }
  }
  if (Flg) {
    Cut_change(pG->Next_cut_no);
    return 1;
  }
  return 0;
}

void Cut_change(uchar Fc) {
  Subtitle_y = 0;
  G.Next_cut_no = Fc;
  G.Cccut_next = Ccut_serach(Fc);
  DEBUG_PRINT("cut change, room %x\n", G.pRoom);
}

VCUT *Ccut_serach(ulong Fc) {
  VCUT *pCcut;

  pCcut = G.pRoom->pVcut;
  while (pCcut->Fcut != Fc) {
    pCcut++;
  }
  return pCcut;
}
#endif

ulong Hit_ck_point4(VECTOR *p, VCUT *cp) {
  long dx;
  long dz;
  long x0;
  long z0;
  long x1;
  long z1;
  long x3;
  long z3;

  if (p && cp) {
    x0 = cp->Xz[0][0];
    z0 = cp->Xz[0][1];
    dx = p->vx - x0;
    dz = p->vz - z0;
    x1 = cp->Xz[1][0] - x0;
    z1 = cp->Xz[1][1] - z0;
    x3 = cp->Xz[3][0] - x0;
    z3 = cp->Xz[3][1] - z0;
    if (x1 * dz > z1 * dx || x3 * dz < z3 * dx) {
      return 0;
    }
    dx -= cp->Xz[2][0] - x0;
    dz -= cp->Xz[2][1] - z0;
    x1 -= cp->Xz[2][0] - x0;
    z1 -= cp->Xz[2][1] - z0;
    x3 -= cp->Xz[2][0] - x0;
    z3 -= cp->Xz[2][1] - z0;
    if (x1 * dz < z1 * dx || x3 * dz > z3 * dx) {
      return 0;
    }
  }
  return 1;
}

#ifndef DOL
ulong Hit_ck_box(VECTOR *p, BOX *q) {
  if ((ulong)(p->vx - q->X) > q->W || (ulong)(p->vz - q->Z) > q->D) {
    return 0;
  }
  return 1;
}
#endif
