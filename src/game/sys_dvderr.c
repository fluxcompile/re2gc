#include "re2.h"
#include "debug_print.h"
#include "heap.h"
#include "hsd_func.h"
#include "sys.h"
#include "sys_dvd.h"
#include "system.h"

/* System code: DVD error state and its messages (English and Japanese, six lines each). */

typedef struct DUMP_ENT {
  long pad0;              /* 0x00 */
  long unk4;              /* 0x04 */
  long unk8;              /* 0x08 */
  long unkC;              /* 0x0C */
  uchar pad10[0x10];      /* 0x10 */
} DUMP_ENT;

typedef struct DUMP_SET {
  long pad0;              /* 0x0 */
  long Num;               /* 0x4 */
  DUMP_ENT *pEnt;         /* 0x8 */
  long unkC;              /* 0xC */
} DUMP_SET;

typedef struct DUMP_GROUP {
  long unk0;              /* 0x00 */
  DUMP_SET *pSet;         /* 0x04 */
  uchar Name[0x80];       /* 0x08 */
} DUMP_GROUP;

typedef struct DUMP_WORK {
  long Num;               /* 0x0 */
  long unk4;              /* 0x4 */
  DUMP_GROUP *pGroup;     /* 0x8 */
  long padC;              /* 0xC */
} DUMP_WORK;

char *Dvd_err_mess_eng[8][6] = {
  {
    "The Disc Cover is open.\n",
    "\n",
    "If you wish to continue the game,\n",
    "please close the Disc Cover.\n",
    "\n",
    "\n",
  },
  {
    "Please insert the RESIDENT EVIL2 Game Disc.\n",
    "\n",
    "\n",
    "\n",
    "\n",
    "\n",
  },
  {
    "This is not the RESIDENT EVIL2 Game Disc.\n",
    "Please insert the RESIDENT EVIL2 Game Disc.\n",
    "\n",
    "\n",
    "\n",
    "\n",
  },
  {
    "The Game Disc could not be read.\n",
    "\n",
    "Please read the\n",
    "Nintendo GameCube Instruction\n",
    "Booklet for more information.\n",
    "\n",
  },
  {
    "An error has occurred.\n",
    "\n",
    "Turn the POWER off and refer to the\n",
    "Nintendo GameCube Instruction\n",
    "Booklet for further instructions.\n",
    "\n",
  },
  {
    "\n",
    "\n",
    "\n",
    "Do you want to display the game\n",
    "in progressive mode?\n",
    "[Yes] No \n",
  },
  {
    "\n",
    "\n",
    "\n",
    "Do you want to display the game\n",
    "in progressive mode?\n",
    " Yes [No]\n",
  },
  {
    "\n",
    "\n",
    "\n",
    "Game will now be displayed\n",
    "in progressive mode.\n",
    "\n",
  },
};

char *Dvd_err_mess_jpn[8][6] = {
  {
    "\x83\x66\x83\x42\x83\x58\x83\x4E\x83\x4A\x83\x6F\x81\x5B\x82\xAA\x8A\x4A\x82\xA2\x82\xC4\x82\xA2\x82\xDC\x82\xB7\x81\x42\n", /* ディスクカバーが開いています。 */
    "\x83\x51\x81\x5B\x83\x80\x82\xF0\x91\xB1\x82\xAF\x82\xE9\x8F\xEA\x8D\x87\x82\xCD\x81\x41\n", /* ゲームを続ける場合は、 */
    "\x83\x66\x83\x42\x83\x58\x83\x4E\x83\x4A\x83\x6F\x81\x5B\x82\xF0\x95\xC2\x82\xDF\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42\n", /* ディスクカバーを閉めてください。 */
    "\n",
    "\n",
    "\n",
  },
  {
    "\x82\x61\x82\x68\x82\x6E\x82\x67\x82\x60\x82\x79\x82\x60\x82\x71\x82\x63\x82\x51\x82\xCC\x83\x66\x83\x42\x83\x58\x83\x4E\x82\xF0\n", /* ＢＩＯＨＡＺＡＲＤ２のディスクを */
    "\x83\x5A\x83\x62\x83\x67\x82\xB5\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42\n", /* セットしてください。 */
    "\n",
    "\n",
    "\n",
    "\n",
  },
  {
    "\x82\xB1\x82\xCC\x83\x66\x83\x42\x83\x58\x83\x4E\x82\xCD\x82\x61\x82\x68\x82\x6E\x82\x67\x82\x60\x82\x79\x82\x60\x82\x71\x82\x63\x82\x51\x82\xCC\n", /* このディスクはＢＩＯＨＡＺＡＲＤ２の */
    "\x83\x66\x83\x42\x83\x58\x83\x4E\x82\xC5\x82\xCD\x82\xA0\x82\xE8\x82\xDC\x82\xB9\x82\xF1\x81\x42\n", /* ディスクではありません。 */
    "\x82\x61\x82\x68\x82\x6E\x82\x67\x82\x60\x82\x79\x82\x60\x82\x71\x82\x63\x82\x51\x82\xCC\x83\x66\x83\x42\x83\x58\x83\x4E\x82\xF0\n", /* ＢＩＯＨＡＺＡＲＤ２のディスクを */
    "\x83\x5A\x83\x62\x83\x67\x82\xB5\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42\n", /* セットしてください。 */
    "\n",
    "\n",
  },
  {
    "\x83\x66\x83\x42\x83\x58\x83\x4E\x82\xF0\x93\xC7\x82\xDD\x8D\x9E\x82\xDF\x82\xDC\x82\xB9\x82\xF1\x82\xC5\x82\xB5\x82\xBD\x81\x42\n", /* ディスクを読み込めませんでした。 */
    "\n",
    "\x82\xAD\x82\xED\x82\xB5\x82\xAD\x82\xCD\x81\x41\x96\x7B\x91\xCC\x82\xCC\x8E\xE6\x88\xB5\x90\xE0\x96\xBE\x8F\x91\x82\xF0\x82\xA8\x93\xC7\x82\xDD\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42\n", /* くわしくは、本体の取扱説明書をお読みください。 */
    "\n",
    "\n",
    "\n",
  },
  {
    "\x83\x47\x83\x89\x81\x5B\x82\xAA\x94\xAD\x90\xB6\x82\xB5\x82\xDC\x82\xB5\x82\xBD\x81\x42\n", /* エラーが発生しました。 */
    "\n",
    "\x96\x7B\x91\xCC\x82\xCC\x83\x70\x83\x8F\x81\x5B\x83\x7B\x83\x5E\x83\x93\x82\xF0\x89\x9F\x82\xB5\x82\xC4\x93\x64\x8C\xB9\x82\xF0\x4F\x46\x46\x82\xC9\x82\xB5\x81\x41\n", /* 本体のパワーボタンを押して電源をOFFにし、 */
    "\x96\x7B\x91\xCC\x82\xCC\x8E\xE6\x88\xB5\x90\xE0\x96\xBE\x8F\x91\x82\xCC\x8E\x77\x8E\xA6\x82\xC9\x8F\x5D\x82\xC1\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42\n", /* 本体の取扱説明書の指示に従ってください。 */
    "\n",
    "\n",
  },
  {
    "\n",
    "\n",
    "\n",
    "\n",
    "\x83\x76\x83\x8D\x83\x4F\x83\x8C\x83\x62\x83\x56\x83\x75\x83\x82\x81\x5B\x83\x68\x82\xC9\x82\xB5\x82\xDC\x82\xB7\x82\xA9\x81\x48\n", /* プログレッシブモードにしますか？ */
    "\x81\x6D\x82\xCD\x82\xA2\x81\x6E\x81\x40\x82\xA2\x82\xA2\x82\xA6\x81\x40\n", /* ［はい］　いいえ　 */
  },
  {
    "\n",
    "\n",
    "\n",
    "\n",
    "\x83\x76\x83\x8D\x83\x4F\x83\x8C\x83\x62\x83\x56\x83\x75\x83\x82\x81\x5B\x83\x68\x82\xC9\x82\xB5\x82\xDC\x82\xB7\x82\xA9\x81\x48\n", /* プログレッシブモードにしますか？ */
    "\x81\x40\x82\xCD\x82\xA2\x81\x40\x81\x6D\x82\xA2\x82\xA2\x82\xA6\x81\x6E\n", /* 　はい　［いいえ］ */
  },
  {
    "\n",
    "\n",
    "\n",
    "\n",
    "\x83\x76\x83\x8D\x83\x4F\x83\x8C\x83\x62\x83\x56\x83\x75\x83\x82\x81\x5B\x83\x68\x82\xC9\x82\xAB\x82\xE8\x82\xA9\x82\xA6\x82\xDC\x82\xB5\x82\xBD\x81\x42\n", /* プログレッシブモードにきりかえました。 */
    "\x82\x60\x83\x7B\x83\x5E\x83\x93\x82\xF0\x89\x9F\x82\xB5\x82\xC4\x82\xAD\x82\xBE\x82\xB3\x82\xA2\x81\x42\n", /* Ａボタンを押してください。 */
  },
};

#pragma cplusplus on
extern "C" {
DUMP_WORK Dump_work;
}
#pragma cplusplus off

#ifdef DOL

void Dump_work_init(long Num) {
  DUMP_WORK *pW = &Dump_work;
  long i;

  if (Num == 0) {
    pW->Num = 0;
    pW->unk4 = 0;
    pW->pGroup = 0;
  } else {
    pW->Num = Num;
    pW->unk4 = 0;
    pW->pGroup = Sys_heap_alloc(&Sys_heap, pW->Num * sizeof(DUMP_GROUP));
    for (i = 0; i < pW->Num; i++) {
      pW->pGroup[i].unk0 = 0;
      pW->pGroup[i].pSet = 0;
      pW->pGroup[i].Name[0] = 0;
    }
  }
}
#endif

void Dump_work_report(long a) {
  long i;
  long j;
  DUMP_SET *pSet;
  DUMP_ENT *pEnt;
  DUMP_WORK *pW = &Dump_work;

  if (a != 0) {
    for (i = 0; i < pW->Num; i++) {
      pSet = pW->pGroup[i].pSet;
      if (pSet != 0) {
        DEBUG_PRINT("group %d: %d %s\n", i, pW->pGroup[i].unk0, pW->pGroup[i].Name);
        DEBUG_PRINT("set %08x: %d %08x %d\n", pSet, pSet->Num, pSet->pEnt, pSet->unkC);
        for (j = 0; j < pSet->Num; j++) {
          pEnt = &pSet->pEnt[j];
          DEBUG_PRINT("entry %d %08x: %d %d %d\n", j, pEnt, pEnt->unk4, pEnt->unk8, pEnt->unkC);
        }
      }
    }
  }
}

#ifndef DOL
long Dvd_err_ck(long Stat) {
  Sys_work.Flg &= ~SYSF_DVD_ERR;
  switch (Stat) {
  case 5:
    Sys_work.Dvd_err = 0;
    Sys_work.Flg |= SYSF_DVD_ERR;
    break;
  case 4:
    Sys_work.Dvd_err = 1;
    Sys_work.Flg |= SYSF_DVD_ERR;
    break;
  case 6:
    Sys_work.Dvd_err = 2;
    Sys_work.Flg |= SYSF_DVD_ERR;
    break;
  case 11:
    Sys_work.Dvd_err = 3;
    Sys_work.Flg |= SYSF_DVD_ERR;
    break;
  case -1:
    Sys_work.Dvd_err = 4;
    Sys_work.Flg |= SYSF_DVD_FATAL | SYSF_DVD_ERR;
  }
  return Sys_work.Flg & SYSF_DVD_ERR;
}

#endif

void Dvd_err_draw(void) {
  Sys_task_run(10, 30);
}

#ifndef DOL
void Dvd_err_start(void) {
  HSD_VISetBlack(0);
}

void Dvd_err_disp(long Err, long a) {
}

void Dvd_err_end(void) {
}
#endif
