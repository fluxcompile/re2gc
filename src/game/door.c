#include "sce.h"
#include "byteorder.h"
#include "debug_print.h"
#include "gc_misc.h"
#include "gxt.h"
#include "libgte.h"
#include "main.h"
#include "moji.h"
#include "msl_func.h"
#include "os_func.h"
#include "shi_han.h"
#include "sound.h"
#include "sub.h"
#include "system.h"

/* Door transitions: the door scene runs as a status task, one step routine per stage. */

#define DOOR_A2_PARENT 0x10
#define DOOR_A2_PARENT_NO 0xf
#define DOOR_A2_EXIT_SE 0x800
#define DOOR_A2_SLOW 0x8000
#define DTEX_COSTUME 50
#define DTEX_SIDE_PACK 52
#define SCE_TYPE_DOOR 1

typedef struct DOOR {
  ulong pTim;             /* 0x000 */
  ulong pTmd;             /* 0x004 */
  ulong pBuf;             /* 0x008 */
  ulong ndiv;             /* 0x00C */
  ulong pih;              /* 0x010 */
  ulong piv;              /* 0x014 */
  uchar unk18[0x214];     /* 0x018 */
  short unk22C;           /* 0x22C */
  ushort Ctr2;            /* 0x22E */
  uchar pad230[0x18];     /* 0x230 */
  ushort Sound_flg;       /* 0x248 */
} DOOR;

typedef struct DOOR_WORK {
  ulong Be_flg;           /* 0x000 */
  uchar Routine_0;        /* 0x004 */
  uchar Routine_1;        /* 0x005 */
  uchar Routine_2;        /* 0x006 */
  uchar Routine_3;        /* 0x007 */
  uchar Id;               /* 0x008 */
  uchar Sc_id;            /* 0x009 */
  uchar At_obj_no;        /* 0x00A */
  uchar At_sce_no;        /* 0x00B */
  uchar Work_no;          /* 0x00C */
  uchar At_em_no;         /* 0x00D */
  ushort At_em_flg;       /* 0x00E */
  long Attribute;         /* 0x010 */
  ulong pTmd;             /* 0x014 */
  ulong pPacket;          /* 0x018 */
  ulong pTmd2;            /* 0x01C */
  ulong pPacket2;         /* 0x020 */
  short M[3][3];          /* 0x024 */
  short pad36;            /* 0x036 */
  long Pos_x;             /* 0x038 */
  long Pos_y;             /* 0x03C */
  long Pos_z;             /* 0x040 */
  short Old_x;            /* 0x044 */
  short Old_y;            /* 0x046 */
  short Old_z;            /* 0x048 */
  short Old_x2;           /* 0x04A */
  short Old_y2;           /* 0x04C */
  short Old_z2;           /* 0x04E */
  uchar pad50[4];         /* 0x050 */
  MATRIX Workm;           /* 0x054 */
  short Cdir_x;           /* 0x074 */
  short Cdir_y;           /* 0x076 */
  short Cdir_z;           /* 0x078 */
  uchar pad7A[2];         /* 0x07A */
  ulong Poly_rgb;         /* 0x07C */
  MATRIX *pSuper;         /* 0x080 */
  ATD Atd[4];             /* 0x084 */
  uchar Tpage;            /* 0x104 */
  uchar Clut;             /* 0x105 */
  uchar nFloor;           /* 0x106 */
  uchar Parts_num;        /* 0x107 */
  ulong *pKan_t_ptr;      /* 0x108 */
  short Water;            /* 0x10C */
  ushort Type;            /* 0x10E */
  ulong Sca_info;         /* 0x110 */
  uchar pSca_hit_data[4]; /* 0x114 */
  short Sca_old_x;        /* 0x118 */
  short Sca_old_z;        /* 0x11A */
  MATRIX Super_matrix;    /* 0x11C */
  SVECTOR Super_vector;   /* 0x13C */
  ushort Attribute2;      /* 0x144 */
  ushort Model_no;        /* 0x146 */
  ushort Fade_ctr;        /* 0x148 */
  ushort Fade_lv;         /* 0x14A */
} DOOR_WORK;

void Gxm_door_draw(DOOR_WORK *pDw, ulong pTmd, Mtx m, long No, long Flg);

void Door_init(void);
void Door_move(void);
void Door_exit(void);

uchar Door_mes_data[58] = {
  44, 72, 65, 61, 79, 65, 0, 83, 61, 69, 80, 0, 61, 0, 73, 69, 74, 81, 80, 65, 1, 254, 0, 48, 68, 65, 0, 79, 69,
  64, 65, 0, 76, 61, 63, 71, 0, 69, 79, 0, 62, 65, 69, 74, 67, 254, 0, 65, 77, 81, 69, 76, 76, 65, 64, 1, 254, 0
};
ushort Door_mes_ofs[3] = {0, 23, 47};
MATRIX D_LIGHTMATRIX = {{{0x190, 0x320, -0x1f4}, {-0x708, -0x3e8, -0xa8c}, {0xdac, 0x1a2c, 0x4b0}}, {0, 0, 0}};
MATRIX D_COLORMATRIX = {{{0x640, 0x640, 0x640}, {0x640, 0x640, 0x640}, {0x640, 0x640, 0x640}}, {0, 0, 0}};
typedef struct DOOR_INFO {
  ushort Size;
  ushort unk2[5];
} DOOR_INFO;

extern char Door_file_name[32];
extern DOOR_INFO Door_info_tbl[55];
extern void (*Door_step_tbl[4])(void);
extern char Door_src_name[];

static long Door_no_exit_se = 0;
static long Door_step;
static long Door_unk8;
static long Door_tick;
static long Door_busy;
DOOR *pDoor;
DOOR_WORK *pDwork[10];

void Door_main(void) {
  switch (pCtcb->Routine) {
    case 0:
      Door_step = 0;
      pCtcb->Routine = 1;
      Door_unk8 = Door_tick = 0;
    case 1:
      if (Door_step_tbl[Door_step]) {
        Door_step_tbl[Door_step]();
        if (!pCtcb->Stop) {
          Door_step++;
        }
      }
  }
}

void Door_init(void) {
  long Ctr = 0;
  short *a0;
  SCE_TASK *pSce;
  long W;
  long H;
  RCUT Camera = {0, 0x642d, {10000, 0, 0}, {0, 0, 0}, 0};

  DEBUG_PRINT("door work %d %d %d", G.DSce_work[0], G.DSce_work[1], G.DSce_work[2]);
  Door_busy = 1;
  G.System_flg |= SYS_DOOR;
  pDoor = (DOOR *)(BG_ADR + 0x25000);
  for (Ctr = 0; Ctr < 10; Ctr++) {
    pDwork[Ctr] = (DOOR_WORK *)(BG_ADR + Ctr * sizeof(DOOR_WORK) + 0x2524c);
  }
  for (a0 = (short *)pDwork[0]; a0 <= (short *)&pDwork[9]->Model_no; a0++) {
    *a0 = 0;
  }
  *(ulong *)(BG_ADR + 0x9004) = (ulong)(BG_ADR + 0x9000) + Get_le32(BG_ADR + 0x9004);
  *(ulong *)(BG_ADR + 0x9000) = (ulong)(BG_ADR + 0x9000) + Get_le32(BG_ADR + 0x9000);
  *(ushort *)&G.Ctpage = Swap16(0x1f15);
  pDoor->pTim = *(ulong *)(BG_ADR + 0x9004);
  Mapping_tim((void *)pDoor->pTim);
  Gxt_tpage_pos_get(0x15, &W, &H);
  Gxt_vram_load_ofs(pDoor->pTim, 0, 0, W, H, 1, 1, 0x7c0);
  pDoor->pTmd = *(ulong *)(BG_ADR + 0x9000);
  if (G.pSce_aot_on->Dtex_type != 0x28) {
    Mapping_tmd(16, pDoor->pTmd, 0x15, 0x1f);
  } else {
    Mapping_tmd(16, pDoor->pTmd, 0, 0);
  }
  Door_busy = 0;
  pDoor->pTmd += 12;
  pDoor->ndiv = 3;
  pDoor->pih = 320;
  pDoor->piv = 240;
  pDoor->Ctr2 = 0;
  for (Ctr = SCE_TASK_DOOR; Ctr < SCE_TASK_MAX; Ctr++) {
    pSce = &Sce.Sce_task[Ctr];
    pSce->Task_level = Ctr;
    pSce->Status = 0;
    pSce->Sub_ctr = 0;
    pSce->Ifel_ctr[0] = -1;
    pSce->Loop_ctr[0] = -1;
  }
  Sce.pCScd = BG_ADR + 0x9008;
  DEBUG_PRINT("door script end %x", BG_ADR + 0x10000);
  Event_init(&Sce.Sce_task[SCE_TASK_DOOR], 0);
  SetGeomScreen(290);
  Camera_fov_set(0, 0x2d);
  Set_view(Camera.View_p, Camera.View_r);
  Camera_pos_set(0, Camera.View_p, Camera.View_r);
  Bg_set_mode(2, 0);
  G.DSce_work[0] = G.pSce_aot_on->Door_type & ~0x80;
  G.DSce_work[1] = 1;
  G.DSce_work[2] = G.pSce_aot_on->Door_type & 0x80;
  G.DSce_work[3] = G.pSce_aot_on->Dtex_type;
  pDoor->Sound_flg = 0;
  Set_room_st = 0;
}

void Door_Trans(void);
void Door_scheduler_main(void);

void Door_move(void) {
  static long Dummy;

  if (Set_room_st == 1) {
    Door_Trans();
    Task_sleep(1);
    return;
  }
  if (Set_room_st == 0 && !(G.Status_flg & STAT_DOOR_LOAD) && Fade_status(0)) {
    Set_room_st = 1;
    Door_Trans();
    Task_sleep(1);
    return;
  }
  if (pCtcb->Sub_rtn != 1) {
    if (G.System_flg & SYS_DOOR_FADE) {
      Task_sleep(1);
      return;
    }
    if (!(pDwork[0]->Attribute2 & DOOR_A2_SLOW)) {
      Main.Vloop = 0;
    }
    pCtcb->Sub_rtn = 1;
    Dummy = 0;
  }
  if (Sce.Sce_task[SCE_TASK_DOOR].Status) {
    if (!(G.Status_flg & STAT_DOOR_LOAD)) {
      G.DSce_work[1] = 0;
    }
    Door_scheduler_main();
    Door_Trans();
    if (pDoor->Ctr2 > 40 && pDoor->Ctr2 < 260) {
      if (G.DSce_work[3] == DTEX_COSTUME) {
        Mess_print(32, 200, Door_mes_data + Door_mes_ofs[0], 0x4000);
      }
      if (G.DSce_work[3] == DTEX_SIDE_PACK) {
        Mess_print(32, 184, Door_mes_data + Door_mes_ofs[1], 0x4000);
        Mess_print(32, 200, Door_mes_data + Door_mes_ofs[2], 0x4000);
      }
    }
    pDoor->Ctr2++;
    Task_sleep(1);
    return;
  }
  pCtcb->Sub_rtn = 0;
}

void Door_scheduler_main(void) {
  ulong D0;
  ulong Level;
  SCE_TASK *pSce;

  Sce.Type = SCE_TYPE_DOOR;
  Sce.pCScd = BG_ADR + 0x9008;
  for (Level = SCE_TASK_DOOR; Level < SCE_TASK_MAX; Level++) {
    pSce = &Sce.Sce_task[Level];
    if (!pSce->Status) {
      continue;
    }
  loop:
    D0 = Sce_jmp_tbl[*pSce->Data](pSce);
    if (pCtcb->Stop) {
      return;
    }
    if (D0 == 1) {
      goto loop;
    }
    if (D0 != 2 && pSce->Ifel_ctr[pSce->Sub_ctr] >= 0) {
      pSce->Data = (uchar *)*--pSce->pS_SP;
      pSce->Ifel_ctr[pSce->Sub_ctr]--;
      goto loop;
    }
  }
}

void Door_exit(void) {
  while (!Fade_status(0)) {
    Task_sleep(1);
    return;
  }
  Fade_set(0x200, 0, 7, 1);
  Fade_adjust(0, 0x7fff, -0x100, 0);
  DEBUG_PRINT("door exit %d", pDoor->unk18);
  if (pDoor->Sound_flg && !Door_no_exit_se) {
    Snd_se_stad(0x10000, (VECTOR *)G.Player_M.t);
  }
  G.System_flg &= ~SYS_DOOR;
  Main.Vloop = 2;
  Draw_wait_set(4);
  Task_exit();
  Door_tick = OSGetTick();
}

void Door_Trans(void) {
  DOOR_WORK *pCdwork;
  long Ctr;
  ulong pBuf;
  long Dir;
  MATRIX Temp_matrix;

  if (!G.Cbuf_id) {
    pBuf = pDoor->pTim;
  } else {
    pBuf = pDoor->pTim + 0x5000;
  }
  pDoor->pBuf = pBuf;
  pDoor->unk22C = 0;
  pCdwork = pDwork[0];
  for (Ctr = 0; Ctr < 10; Ctr++, pCdwork++) {
    if (pCdwork->Be_flg) {
      if ((pCdwork->Attribute2 & 0x400) && pDoor->Ctr2 == pCdwork->Type) {
        if ((pCdwork->Attribute2 & 0xc0) == 0xc0) {
          pCdwork->Attribute2 &= 0xff7f;
        } else {
          pCdwork->Attribute2 |= 0x80;
        }
      }
      RotMatrix((SVECTOR *)&pCdwork->Cdir_x, (MATRIX *)pCdwork->M);
      if (pCdwork->Attribute2 & 0x3000) {
        Ambient_scale_set(0xcc, 0xcc, 0xcc);
      } else {
        Ambient_scale_set(0x66, 0x66, 0x66);
      }
      SetColorMatrix(&D_COLORMATRIX);
      MulMatrix0(&D_LIGHTMATRIX, &pCdwork->Workm, &Temp_matrix);
      SetLightMatrix(&Temp_matrix);
      Light_mtx_set(255 - Ctr, &D_LIGHTMATRIX, &D_COLORMATRIX);
      if (pCdwork->Attribute2 & 0x100) {
        pCdwork->Fade_ctr += 8;
        pCdwork->Fade_ctr &= 0x1ff;
        if (pCdwork->Fade_ctr & 0x100) {
          pCdwork->Fade_lv = 0x100 - (pCdwork->Fade_ctr & 0xff);
        } else {
          pCdwork->Fade_lv = pCdwork->Fade_ctr & 0xff;
        }
        pCdwork->Poly_rgb = pCdwork->Fade_lv | (pCdwork->Fade_lv << 16 | pCdwork->Fade_lv << 8);
      }
      CompMatrix(pCdwork->pSuper, (MATRIX *)pCdwork->M, &pCdwork->Workm);
      SetRotMatrix(&pCdwork->Workm);
      SetTransMatrix(&pCdwork->Workm);
      if (G.DSce_work[3] != 31 && (pCdwork->Attribute2 & 0xc0) == 0x40 && G.DSce_work[3] == 45) {
        Dir = G.Stage_no == 6 ? 0x600 : 0xc00;
      }
    }
  }
}

ulong Door_model_set(SCE_TASK *pSce) {
  ulong D1;
  DOOR_WORK *A0;
  uchar *pData;

  pData = pSce->Data;
  A0 = pDwork[pData[1]];
  A0->Id = pData[2];
  A0->Type = pData[3];
  A0->Be_flg = pData[4];
  A0->Model_no = pData[5];
  D1 = A0->Attribute2 = (short)Get_le16(pData + 6);
  DEBUG_PRINT("door model attribute %x", D1);
  A0->Attribute = (short)Get_le16(pData + 8);
  A0->Pos_x = (short)Get_le16(pData + 10);
  A0->Pos_y = (short)Get_le16(pData + 12);
  A0->Pos_z = (short)Get_le16(pData + 14);
  A0->Cdir_x = Get_le16(pData + 16);
  A0->Cdir_y = Get_le16(pData + 18);
  A0->Cdir_z = Get_le16(pData + 20);
  if (D1 & DOOR_A2_PARENT) {
    A0->pSuper = &pDwork[D1 & DOOR_A2_PARENT_NO]->Workm;
  } else {
    A0->pSuper = &GsIDMATRIX;
  }
  if (D1 & DOOR_A2_EXIT_SE) {
    pDoor->Sound_flg = 1;
  }
  pSce->Data = pData + 22;
  A0->Poly_rgb = 0x808080;
  return 1;
}

void Door_snd_load(void) {
  static short Sleep_done;
  static ulong Dtype;
  static DOOR_INFO *pInfo;
  static ulong Size;
  static long unk54;
  long Bank;
  long Ret;
  long Id;

  DEBUG_PRINT("door load, status %x", G.Status_flg);
  switch (pCtcb->Load_rtn) {
    case 0:
      Sleep_done = 0;
      Dtype = G.pSce_aot_on->Dtex_type;
      pInfo = &Door_info_tbl[G.pSce_aot_on->Dtex_type];
      if (G.pSce_aot_on->Dtex_type == 0x2b) {
        Door_no_exit_se = 1;
      } else {
        Door_no_exit_se = 0;
      }
      Size = pInfo->Size;
      Size = (Size + 0x7ff) & ~0x7ff;
      Door_file_name[16] = (Dtype >> 4) + '0';
      Door_file_name[17] = (Dtype & 0xf) < 10 ? (Dtype & 0xf) + '0' : (Dtype & 0xf) + 'a' - 10;
      if ((Ret = Snd_file_load(Door_file_name, BG_ADR + 0x9000 - Size, 4)) <= 0) {
        Door_file_name[17] = '0';
        if (Snd_file_load(Door_file_name, BG_ADR + 0x9000 - Size, 4) == 0) {
          Load_error(Door_src_name, 815);
          return;
        }
      }
      DEBUG_PRINT("door sound size %x", Ret);
      memcpy(Pl_data_buf + 0x3a2ec, BG_ADR + 0x9000 - Size, 0xc38);
      pVh_tbl[0] = Pl_data_buf + 0x3a2fc;
      pEdt_adr[0] = Pl_data_buf + 0x3a2ec;
      if (Vab_id[0]) {
        Snd_bank_close(0);
        Snd_door_name[0] = 0;
        Vab_id[0] = 0;
      }
      unk54 = 0;
      Bank = Dtype;
      if (Dtype == 2 || Dtype == 3 || Dtype == 5 || Dtype == 0xb || Dtype == 0xd || Dtype == 0x18) {
        Bank = 0;
      }
      if (Dtype == 4 || Dtype == 9 || Dtype == 0x11) {
        Bank = 1;
      }
      if (Dtype == 7 || Dtype == 8 || Dtype == 0x22 || Dtype == 0x2f) {
        Bank = 6;
      }
      if (Dtype == 0x1a || Dtype == 0x23) {
        Bank = 0x15;
      }
      if (Dtype == 0x30) {
        Bank = 0x1b;
      }
      if (Dtype == 0x29) {
        Bank = 0x24;
      }
      if (Dtype == 0x31) {
        Bank = 0x26;
      }
      G.Status_flg |= STAT_DOOR_LOAD;
      DEBUG_PRINT("door bank %d", Bank);
      Id = Bank;
      if (Id == 0x2c && G.Stage_no == 4 && G.Room_no == 0) {
        Id = 0x37;
      }
      Vab_id[0] = Snd_load(0, Id, 0, 0);
    case 1:
      if (!(G.System_flg & SYS_DOOR_FADE) && !Sleep_done) {
        Bg_set_mode(2, 0);
        Sleep_done = 1;
      }
      G.Status_flg &= ~STAT_DOOR_LOAD;
      pCtcb->Load_rtn = 0;
  }
}

char Door_file_name[32] = "common/door/door00.do2";

DOOR_INFO Door_info_tbl[55] = {
  {0x4b08, {0x8dd0, 0x0000, 0x000a, 0x9a42, 0x0000}},
  {0x5d78, {0xba70, 0x0000, 0x000c, 0x2ed0, 0x0000}},
  {0x4b08, {0x94f0, 0x0000, 0x000a, 0x9ab3, 0x0000}},
  {0x4b08, {0x8e0c, 0x0000, 0x000a, 0x9abc, 0x0000}},
  {0x5d78, {0xafb8, 0x0000, 0x000c, 0x2eb2, 0x0000}},
  {0x4b08, {0xb7ec, 0x0000, 0x000a, 0x9a43, 0x0000}},
  {0x4c98, {0x908c, 0x0000, 0x000a, 0x8561, 0x0000}},
  {0x4c98, {0x8a64, 0x0000, 0x000a, 0x8536, 0x0000}},
  {0x4c98, {0x9528, 0x0000, 0x000a, 0x8595, 0x0000}},
  {0x5d78, {0x9510, 0x0000, 0x000c, 0x2ec3, 0x0000}},
  {0x59f8, {0xd06c, 0x0000, 0x000c, 0x5224, 0x0000}},
  {0x4b08, {0x8e70, 0x0000, 0x000a, 0x9a1d, 0x0000}},
  {0x5d48, {0x901c, 0x0000, 0x000c, 0x59b8, 0x0000}},
  {0x4b08, {0x91a4, 0x0000, 0x000a, 0x9adb, 0x0000}},
  {0x3a28, {0xaa04, 0x0000, 0x0008, 0x910c, 0x0000}},
  {0x2a88, {0x8bcc, 0x0000, 0x0006, 0xdb36, 0x0000}},
  {0x4b18, {0x8d98, 0x0000, 0x000a, 0x9712, 0x0000}},
  {0x5d78, {0x9690, 0x0000, 0x000c, 0x2e3e, 0x0000}},
  {0x3b08, {0x8bcc, 0x0000, 0x0008, 0x9f4b, 0x0000}},
  {0x3da8, {0x9504, 0x0000, 0x0008, 0x96c1, 0x0000}},
  {0x5dd8, {0x98d8, 0x0000, 0x000c, 0x3d87, 0x0000}},
  {0x5338, {0x9cdc, 0x0000, 0x000b, 0xf5ec, 0x0000}},
  {0x2af8, {0xb5ec, 0x0000, 0x0006, 0xe867, 0x0000}},
  {0x5a48, {0x9c50, 0x0000, 0x000c, 0x255c, 0x0000}},
  {0x4b08, {0x8dcc, 0x0000, 0x000a, 0x9a8a, 0x0000}},
  {0x5c98, {0xb354, 0x0000, 0x000c, 0xaaa6, 0x0000}},
  {0x5338, {0x92fc, 0x0000, 0x000b, 0xf5f4, 0x0000}},
  {0x52b8, {0x9f28, 0x0000, 0x000b, 0x7546, 0x0000}},
  {0x5cb8, {0x94ec, 0x0000, 0x000c, 0x8613, 0x0000}},
  {0x5d78, {0x8d04, 0x0000, 0x000c, 0xeb48, 0x0000}},
  {0x5958, {0xbf0c, 0x0000, 0x000c, 0x28f3, 0x0000}},
  {0x5298, {0x9878, 0x0000, 0x000b, 0xbe7e, 0x0000}},
  {0x5c68, {0x8c0c, 0x0000, 0x000c, 0x5634, 0x0000}},
  {0x5c28, {0x8c0c, 0x0000, 0x000c, 0x8134, 0x0000}},
  {0x4c98, {0x8654, 0x0000, 0x000a, 0x85c1, 0x0000}},
  {0x5338, {0x9afc, 0x0000, 0x000b, 0xf5dc, 0x0000}},
  {0x58c8, {0xa7f4, 0x0000, 0x000c, 0xac11, 0x0000}},
  {0x44d8, {0x85fc, 0x0000, 0x0009, 0x1822, 0x0000}},
  {0x5548, {0xe5b8, 0x0000, 0x000b, 0x175a, 0x0000}},
  {0x5a88, {0xd2ac, 0x0000, 0x000c, 0x1e8f, 0x0000}},
  {0x5a08, {0xb2ac, 0x0000, 0x000c, 0xfc38, 0x0000}},
  {0x58c8, {0xbf9c, 0x0000, 0x000c, 0xac77, 0x0000}},
  {0x4028, {0x8754, 0x0000, 0x0009, 0x623f, 0x0000}},
  {0x4848, {0x90c0, 0x0000, 0x000a, 0x6918, 0x0000}},
  {0x5ef8, {0x9698, 0x0000, 0x000c, 0xaf27, 0x0000}},
  {0x58b8, {0xd158, 0x0000, 0x000c, 0xe3d0, 0x0000}},
  {0x4ae8, {0xd7fc, 0x0000, 0x000a, 0x4f9d, 0x0000}},
  {0x4c98, {0x8e44, 0x0000, 0x000a, 0x859f, 0x0000}},
  {0x52b8, {0xa4ec, 0x0000, 0x000b, 0x750b, 0x0000}},
  {0x5548, {0xe5b8, 0x0000, 0x000b, 0x17e6, 0x0000}},
  {0x5d88, {0x8c0c, 0x0000, 0x000c, 0xd134, 0x0000}},
  {0x48e8, {0xbf1c, 0x0000, 0x000a, 0x671a, 0x0000}},
  {0x5ef8, {0x8c0c, 0x0000, 0x000c, 0x7034, 0x0000}},
  {0x4d78, {0xbf18, 0x0000, 0x000a, 0x064d, 0x0000}},
  {0x52f8, {0x8c1c, 0x0000, 0x000b, 0x5850, 0x0000}},
};
void (*Door_step_tbl[4])(void) = {Door_init, Door_move, Door_exit, 0};
char Door_src_name[12] = "door.c";

void Door_key_ck(void) {
  ulong Cnt;
  ulong i;
  ulong j;

  Cnt = 0;
  if (!Flg_ck(G.Common_flg, 0xfc)) {
    for (i = 0xf8; i <= 0xff; i++) {
      if (Flg_ck(G.Item_flg, i)) {
        Cnt++;
      }
    }
    if (Cnt >= 7) {
      Flg_on(G.Common_flg, 0xfc);
      Snd_bgm_tbl_set(0x10534ff);
      for (j = 7; j < 0x18; j++) {
        if (j == 0xf) {
          j++;
        }
        Snd_bgm_tbl_set(0x1000000 | j << 16 | 0x34ff);
      }
      for (j = 0; j < 0x1c; j++) {
        if (j == 8) {
          j++;
        }
        if (j == 0x17) {
          j += 2;
        }
        Snd_bgm_tbl_set(0x2000000 | j << 16 | 0x34ff);
      }
      for (j = 0; j < 0xc; j++) {
        if (j == 5) {
          j += 2;
        }
        Snd_bgm_tbl_set(0x3000000 | j << 16 | 0x34ff);
      }
    }
  }
}

void Door_draw(void) {
  DOOR_WORK *pCdwork;
  Mtx *pView;
  ulong Id;
  ulong Mask;
  long Ctr;

  pView = Camera_mtx_get(0x76);
  Id = Room_id_get(1);
  pCdwork = pDwork[0];
  if (pDoor->pTmd) {
    Mask = 0;
    if (Id == 0x700) {
      Mask = 0x38003;
    }
    for (Ctr = 0; Ctr < 10; Ctr++, pCdwork++) {
      if (pCdwork->Be_flg) {
        if (pCdwork->Attribute2 & 0x4000) {
          switch (pCdwork->Attribute2 & 0xc0) {
            default:
              Mask |= (1 << Ctr | 0x8000) | 1 << (Ctr + 16);
              break;
            case 0x40:
            case 0x80:
              Mask |= 1 << Ctr | 0x8000;
              break;
          }
        }
        if (!(Mask & 0x8000) || !((Mask >> Ctr) & 1)) {
          switch (pCdwork->Attribute2 & 0xc0) {
            case 0x40:
            case 0x80:
              DEBUG_PRINT("door draw %d", Ctr);
              Gxm_door_draw(pCdwork, pDoor->pTmd, *pView, Ctr, 0);
              break;
          }
        }
      }
    }
    pCdwork = pDwork[0];
    for (Ctr = 0; Ctr < 10; Ctr++, pCdwork++) {
      if (pCdwork->Be_flg) {
        if (!(Mask & 0x8000) || !((Mask >> Ctr) & 1)) {
          switch (pCdwork->Attribute2 & 0xc0) {
            case 0x40:
            case 0x80:
              break;
            default:
              Gxm_door_draw(pCdwork, pDoor->pTmd, *pView, Ctr, 1 << (Ctr + 16));
              Gxm_door_draw(pCdwork, pDoor->pTmd, *pView, Ctr, 0);
              break;
          }
        }
      }
    }
    if (Mask & 0x8000) {
      pCdwork = pDwork[0];
      for (Ctr = 0; Ctr < 10; Ctr++, pCdwork++) {
        if ((Mask >> Ctr) & 1) {
          Gxm_door_draw(pCdwork, pDoor->pTmd, *pView, Ctr, Mask);
        }
      }
    }
  }
}
