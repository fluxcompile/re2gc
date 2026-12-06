#include "re2.h"
#include "main.h"
#include "spr.h"

/* Screen shake (two shake patterns picked by Status_flg) and the transfer work counters. */

typedef struct TRANS_WORK {
  uchar pad0[3];          /* 0x00 */
  uchar Shake_ct;         /* 0x03 */
  uchar pad4[0xC];        /* 0x04 */
  long unk10;             /* 0x10 */
  long unk14;             /* 0x14 */
} TRANS_WORK;

void Shake_set(ulong Type);

#ifndef DOL
uchar Shake_tbl0[16][2] = {
  {0, 1}, {0, 0}, {0, 0}, {0, 1}, {1, 1}, {0, 0}, {0, 1}, {0, 0},
  {0, 0}, {0, 0}, {0, 1}, {0, 1}, {0, 0}, {0, 0}, {1, 1}, {0, 0},
};
uchar Shake_tbl1[16][2] = {
  {0, 2}, {0, 0}, {0, 2}, {0, 3}, {1, 0}, {0, 1}, {0, 2}, {0, 0},
  {0, 2}, {0, 0}, {2, 1}, {0, 2}, {0, 2}, {0, 0}, {1, 1}, {0, 2},
};

TRANS_WORK Trans_work;

void Shake_ck(void) {
  if (G.Status_flg & STAT_QUAKE1) {
    Shake_set(1);
  } else if (G.Status_flg & STAT_QUAKE2) {
    Shake_set(2);
    return;
  }
}

void Shake_set(ulong Type) {
  ulong i;
  long X;
  long Y;

  i = (uchar)(Trans_work.Shake_ct = (Trans_work.Shake_ct + 1) & 0xF);
  i *= 2;
  if (Type == 1) {
    X = ((uchar *)Shake_tbl0)[i];
    Y = ((uchar *)Shake_tbl0)[i + 1];
  } else {
    X = ((uchar *)Shake_tbl1)[i];
    Y = ((uchar *)Shake_tbl1)[i + 1];
  }
  Spr_shake_ofs_set(X * -1, Y * -1);
}

void Trans_work_clr(void) {
  Trans_work.unk10 = 0;
  Trans_work.unk14 = 0;
}
#endif

void Draw_wait_add(long a) {
  Draw_wait += a;
}

#ifndef DOL
void Draw_wait_set(long a) {
  Draw_wait = a;
}
#endif
