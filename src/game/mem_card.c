#include "re2.h"
#include "debug_print.h"
#include "gx_func.h"
#include "heap.h"
#include "main.h"
#include "mc_card.h"
#include "mem_card.h"
#include "moji.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"
#include "pad.h"
#include "sound.h"
#include "spr.h"
#include "status.h"
#include "sub.h"
#include "sys.h"
#include "system.h"
#include "tera.h"

/* Memory card screen (save and load on the GameCube memory card). */

/* One save slot as stored in a card file. */
typedef struct CARD_ENT {
  uchar Data[0x224];
} CARD_ENT;

/* Memory card screen work. */
typedef struct MWORK {
  uchar Mess_no;          /* 0x0000 */
  char Retry_flg;         /* 0x0001 */
  uchar Err_code;         /* 0x0002 */
  uchar Mode;             /* 0x0003 */
  short unk4;             /* 0x0004 */
  uchar pad6[2];          /* 0x0006 */
  uchar Port;             /* 0x0008 */
  uchar Cdisp[1];         /* 0x0009 */
  uchar Input_wait;       /* 0x000A */
  signed char Cursor_x;   /* 0x000B */
  uchar Slot_flg[16];     /* 0x000C */
  uchar Wait_cnt;         /* 0x001C */
  uchar Scrl_ofs;         /* 0x001D */
  uchar Scrl_disp;        /* 0x001E */
  uchar Pad_stop;         /* 0x001F */
  short Bg_kido;          /* 0x0020 */
  short Win_kido;         /* 0x0022 */
  short Scrl_cnt;         /* 0x0024 */
  uchar Cursor;           /* 0x0026 */
  uchar Cursor_bak;       /* 0x0027 */
  long Total_size;        /* 0x0028 */
  ulong Cursor_old;       /* 0x002C */
  short Fade3_x;          /* 0x0030 */
  short Fade3_y;            /* 0x0032 */
  short Fade3_w;          /* 0x0034 */
  short Fade3_h;          /* 0x0036 */
  short Fade1_x;          /* 0x0038 */
  short Fade1_y;          /* 0x003A */
  short Fade1_w;          /* 0x003C */
  short Fade1_h;            /* 0x003E */
  short Fade2_x;          /* 0x0040 */
  short Fade2_y;            /* 0x0042 */
  short Fade2_w;          /* 0x0044 */
  short Fade2_h;            /* 0x0046 */
  uchar Cursor_range;     /* 0x0048 */
  uchar Probe_flg;        /* 0x0049 */
  uchar File_no;          /* 0x004A */
  uchar pad4B;            /* 0x004B */
  CARD_ENT Ent[15];       /* 0x004C */
  CARDStat Stat[15];     /* 0x2068 */
  uchar *pBuf;            /* 0x26BC */
  uchar Access_flg;          /* 0x26C0 */
  uchar File_type;          /* 0x26C1 */
  short Rtn_bak;          /* 0x26C2 */
  uchar unk26C4;          /* 0x26C4 */
  char Title_ofs;           /* 0x26C5 */
  char Title_dir;           /* 0x26C6 */
  uchar Type_sel_flg;          /* 0x26C7 */
} MWORK;

void Card_str_num(char *pStr, long n, long *pNum);
void Save_push(void);
void Card_access(void);
short Card_mes_width(ulong No);

#pragma cplusplus on
extern "C" {
long Card_reset_off;
long D_mem_card_2596C;
long Card_result_flg;
long D_mem_card_25974;
long D_player_25978;
long D_player_2597C;
long D_player_25980;
long Player_dead_flg;
long Clear_save_flg;
long Card_boot_st;
long Card_format_err;
char Card_file_name[0x21];
char Card_item_bak[0x2C];        /* item work copy, put back when saving fails */
uchar Card_equip_bak;             /* equipped item copy */
uchar Cursor_x_old;
long D_mem_card_259E4[2];
MWORK Mcard;
}
#pragma cplusplus off

/* Message text, in font codes. */
uchar card_mes_data[] = {
  /* Do not save */
  0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0xFE, 0x00,
  /* Do not load */
  0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x48, 0x4B, 0x3D, 0x40, 0xFE, 0x00,
  /* Slot A */
  0x2F, 0x48, 0x4B, 0x50, 0x00, 0x1D, 0xFE, 0x00,
  /* Slot B */
  0x2F, 0x48, 0x4B, 0x50, 0x00, 0x1E, 0xFE, 0x00,
  /* Do not */
  0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0xFE, 0x00,
  /* Save on which Memory Card? */
  0x2F, 0x3D, 0x52, 0x41, 0x00, 0x4B, 0x4A, 0x00, 0x53, 0x44, 0x45, 0x3F, 0x44, 0x00, 0x29, 0x41,
  0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x1B, 0xFE, 0x00,
  /* Load from which Memory Card? */
  0x28, 0x4B, 0x3D, 0x40, 0x00, 0x42, 0x4E, 0x4B, 0x49, 0x00, 0x53, 0x44, 0x45, 0x3F, 0x44, 0x00,
  0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x1B, 0xFE, 0x00,
  /* Checking Memory Card. . . */
  0x1F, 0x44, 0x41, 0x3F, 0x47, 0x45, 0x4A, 0x43, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00,
  0x1F, 0x3D, 0x4E, 0x40, 0x01, 0x00, 0x01, 0x00, 0x01, 0xFE, 0x00,
  /* Overwrite the saved data? */
  0x2B, 0x52, 0x41, 0x4E, 0x53, 0x4E, 0x45, 0x50, 0x41, 0x00, 0x50, 0x44, 0x41, 0x00, 0x4F, 0x3D,
  0x52, 0x41, 0x40, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x1B, 0xFE, 0x00,
  /* Yes */
  0x35, 0x41, 0x4F, 0xFE, 0x00,
  /* No */
  0x2A, 0x4B, 0xFE, 0x00,
  0xFE, 0x00,
  /* Format */
  0x22, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0xFE, 0x00,
  /* Do not format */
  0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x42, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0xFE, 0x00,
  /* Select Memory Card */
  0x2F, 0x41, 0x48, 0x41, 0x3F, 0x50, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D,
  0x4E, 0x40, 0xFE, 0x00,
  /* Do you want to delete? */
  0x20, 0x4B, 0x00, 0x55, 0x4B, 0x51, 0x00, 0x53, 0x3D, 0x4A, 0x50, 0x00, 0x50, 0x4B, 0x00, 0x40,
  0x41, 0x48, 0x41, 0x50, 0x41, 0x1B, 0xFE, 0x00,
  /* Now loading... */
  0x2A, 0x4B, 0x53, 0x00, 0x48, 0x4B, 0x3D, 0x40, 0x45, 0x4A, 0x43, 0x01, 0x01, 0x01, 0xFE, 0x00,
  /* No Data */
  0x2A, 0x4B, 0x00, 0x20, 0x3D, 0x50, 0x3D, 0xFE, 0x00,
  /* Are you sure to exit */
  0x1D, 0x4E, 0x41, 0x00, 0x55, 0x4B, 0x51, 0x00, 0x4F, 0x51, 0x4E, 0x41, 0x00, 0x50, 0x4B, 0x00,
  0x41, 0x54, 0x45, 0x50, 0xFE, 0x00,
  /* without saving? */
  0x53, 0x45, 0x50, 0x44, 0x4B, 0x51, 0x50, 0x00, 0x4F, 0x3D, 0x52, 0x45, 0x4A, 0x43, 0x1B, 0xFE,
  0x00,
  /* Failed to format. */
  0x22, 0x3D, 0x45, 0x48, 0x41, 0x40, 0x00, 0x50, 0x4B, 0x00, 0x42, 0x4B, 0x4E, 0x49, 0x3D, 0x50,
  0x01, 0xFE, 0x00,
  /* Access error. */
  0x1D, 0x3F, 0x3F, 0x41, 0x4F, 0x4F, 0x00, 0x41, 0x4E, 0x4E, 0x4B, 0x4E, 0x01, 0xFE, 0x00,
  /* There is not enough free space */
  0x30, 0x44, 0x41, 0x4E, 0x41, 0x00, 0x45, 0x4F, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x41, 0x4A, 0x4B,
  0x51, 0x43, 0x44, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x4F, 0x4C, 0x3D, 0x3F, 0x41, 0xFE, 0x00,
  /* No saved data found. */
  0x2A, 0x4B, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x40, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x00, 0x42, 0x4B,
  0x51, 0x4A, 0x40, 0x01, 0xFE, 0x00,
  /* Memory Card is not inserted. */
  0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x00, 0x45, 0x4F, 0x00, 0x4A,
  0x4B, 0x50, 0x00, 0x45, 0x4A, 0x4F, 0x41, 0x4E, 0x50, 0x41, 0x40, 0x01, 0xFE, 0x00,
  /* Fail in save. */
  0x22, 0x3D, 0x45, 0x48, 0x00, 0x45, 0x4A, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x01, 0xFE, 0x00,
  /* Fail in load. */
  0x22, 0x3D, 0x45, 0x48, 0x00, 0x45, 0x4A, 0x00, 0x48, 0x4B, 0x3D, 0x40, 0x01, 0xFE, 0x00,
  /* This is the saved data of */
  0x30, 0x44, 0x45, 0x4F, 0x00, 0x45, 0x4F, 0x00, 0x50, 0x44, 0x41, 0x00, 0x4F, 0x3D, 0x52, 0x41,
  0x40, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x00, 0x4B, 0x42, 0xFE, 0x00,
  /* This is the saved data of */
  0x30, 0x44, 0x45, 0x4F, 0x00, 0x45, 0x4F, 0x00, 0x50, 0x44, 0x41, 0x00, 0x4F, 0x3D, 0x52, 0x41,
  0x40, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x00, 0x4B, 0x42, 0xFE, 0x00,
  /* This Memory Card */
  0x30, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40,
  0xFE, 0x00,
  /* Not EX battle data. */
  0x2A, 0x4B, 0x50, 0x00, 0x21, 0x34, 0x00, 0x3E, 0x3D, 0x50, 0x50, 0x48, 0x41, 0x00, 0x40, 0x3D,
  0x50, 0x3D, 0x01, 0xFE, 0x00,
  /* LeonA */
  0x28, 0x41, 0x4B, 0x4A, 0x1D, 0xFE, 0x00,
  /* ClaireA */
  0x1F, 0x48, 0x3D, 0x45, 0x4E, 0x41, 0x1D, 0xFE, 0x00,
  /* LeonB */
  0x28, 0x41, 0x4B, 0x4A, 0x1E, 0xFE, 0x00,
  /* ClaireB */
  0x1F, 0x48, 0x3D, 0x45, 0x4E, 0x41, 0x1E, 0xFE, 0x00,
  /* Hunk */
  0x24, 0x51, 0x4A, 0x47, 0xFE, 0x00,
  /* Tofu */
  0x30, 0x4B, 0x42, 0x51, 0xFE, 0x00,
  /* Leon0 */
  0x28, 0x41, 0x4B, 0x4A, 0x0C, 0xFE, 0x00,
  /* Claire0 */
  0x1F, 0x48, 0x3D, 0x45, 0x4E, 0x41, 0x0C, 0xFE, 0x00,
  /* Ada0 */
  0x1D, 0x40, 0x3D, 0x0C, 0xFE, 0x00,
  /* Chris0 */
  0x1F, 0x44, 0x4E, 0x45, 0x4F, 0x0C, 0xFE, 0x00,
  /* ??? */
  0x1B, 0x1B, 0x1B, 0xFE, 0x00,
  0x38, 0x0C, 0x0C, 0x38,
  /* Waiting Room */
  0x33, 0x3D, 0x45, 0x50, 0x45, 0x4A, 0x43, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00,
  /* Hall */
  0x24, 0x3D, 0x48, 0x48, 0xFE, 0x00,
  /* Dark Room */
  0x20, 0x3D, 0x4E, 0x47, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00,
  /* Storeroom L */
  0x2F, 0x50, 0x4B, 0x4E, 0x41, 0x4E, 0x4B, 0x4B, 0x49, 0x00, 0x28, 0xFE, 0x00,
  /* Storeroom R */
  0x2F, 0x50, 0x4B, 0x4E, 0x41, 0x4E, 0x4B, 0x4B, 0x49, 0x00, 0x2E, 0xFE, 0x00,
  /* Control Room1 */
  0x1F, 0x4B, 0x4A, 0x50, 0x4E, 0x4B, 0x48, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0x0D, 0xFE, 0x00,
  /* Control Room2 */
  0x1F, 0x4B, 0x4A, 0x50, 0x4E, 0x4B, 0x48, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0x0E, 0xFE, 0x00,
  /* Water Pool */
  0x33, 0x3D, 0x50, 0x41, 0x4E, 0x00, 0x2C, 0x4B, 0x4B, 0x48, 0xFE, 0x00,
  /* Factory */
  0x22, 0x3D, 0x3F, 0x50, 0x4B, 0x4E, 0x55, 0xFE, 0x00,
  /* Pump Room */
  0x2C, 0x51, 0x49, 0x4C, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00,
  /* Security Room */
  0x2F, 0x41, 0x3F, 0x51, 0x4E, 0x45, 0x50, 0x55, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00,
  /* Monitor Room */
  0x29, 0x4B, 0x4A, 0x45, 0x50, 0x4B, 0x4E, 0x00, 0x2E, 0x4B, 0x4B, 0x49, 0xFE, 0x00,
  /* Gun Shop */
  0x23, 0x51, 0x4A, 0x00, 0x2F, 0x44, 0x4B, 0x4C, 0xFE, 0x00,
  /* Cabin */
  0x1F, 0x3D, 0x3E, 0x45, 0x4A, 0xFE, 0x00,
  /* Train */
  0x30, 0x4E, 0x3D, 0x45, 0x4A, 0xFE, 0x00,
  /* Scenario 1st */
  0x2F, 0x3F, 0x41, 0x4A, 0x3D, 0x4E, 0x45, 0x4B, 0x00, 0x0D, 0x4F, 0x50, 0xFE, 0x00,
  /* Scenario 2nd */
  0x2F, 0x3F, 0x41, 0x4A, 0x3D, 0x4E, 0x45, 0x4B, 0x00, 0x0E, 0x4A, 0x40, 0xFE, 0x00,
  /* 4th Survivor */
  0x10, 0x50, 0x44, 0x00, 0x2F, 0x51, 0x4E, 0x52, 0x45, 0x52, 0x4B, 0x4E, 0xFE, 0x00,
  /* EX Battle 1 */
  0x21, 0x34, 0x00, 0x1E, 0x3D, 0x50, 0x50, 0x48, 0x41, 0x00, 0x0D, 0xFE, 0x00,
  /* EX Battle 2 */
  0x21, 0x34, 0x00, 0x1E, 0x3D, 0x50, 0x50, 0x48, 0x41, 0x00, 0x0E, 0xFE, 0x00,
  /* EX Battle 3 */
  0x21, 0x34, 0x00, 0x1E, 0x3D, 0x50, 0x50, 0x48, 0x41, 0x00, 0x0F, 0xFE, 0x00,
  0xEE, 0x16, 0x16, 0xFE, 0x00,
  0x16, 0xEE, 0x17, 0xFE, 0x00,
  /* Original */
  0x2B, 0x4E, 0x45, 0x43, 0x45, 0x4A, 0x3D, 0x48, 0xFE, 0x00,
  /* Arrange */
  0x1D, 0x4E, 0x4E, 0x3D, 0x4A, 0x43, 0x41, 0xFE, 0x00,
  /* Original Data */
  0x2B, 0x4E, 0x45, 0x43, 0x45, 0x4A, 0x3D, 0x48, 0x00, 0x20, 0x3D, 0x50, 0x3D, 0xFE, 0x00,
  /* Arrange Data */
  0x1D, 0x4E, 0x4E, 0x3D, 0x4A, 0x43, 0x41, 0x00, 0x20, 0x3D, 0x50, 0x3D, 0xFE, 0x00,
  /* Normal and Easy data */
  0x2A, 0x4B, 0x4E, 0x49, 0x3D, 0x48, 0x00, 0x3D, 0x4A, 0x40, 0x00, 0x21, 0x3D, 0x4F, 0x55, 0x00,
  0x40, 0x3D, 0x50, 0x3D, 0xFE, 0x00,
  /* from the Original Game */
  0x42, 0x4E, 0x4B, 0x49, 0x00, 0x50, 0x44, 0x41, 0x00, 0x2B, 0x4E, 0x45, 0x43, 0x45, 0x4A, 0x3D,
  0x48, 0x00, 0x23, 0x3D, 0x49, 0x41, 0xFE, 0x00,
  /* Rookie data */
  0x2E, 0x4B, 0x4B, 0x47, 0x45, 0x41, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0xFE, 0x00,
  /* from the Arrange Game */
  0x42, 0x4E, 0x4B, 0x49, 0x00, 0x50, 0x44, 0x41, 0x00, 0x1D, 0x4E, 0x4E, 0x3D, 0x4A, 0x43, 0x41,
  0x00, 0x23, 0x3D, 0x49, 0x41, 0xFE, 0x00,
  /* Loading. . . */
  0x28, 0x4B, 0x3D, 0x40, 0x45, 0x4A, 0x43, 0x01, 0x00, 0x01, 0x00, 0x01, 0xFE, 0x00,
  /* Saving. . . */
  0x2F, 0x3D, 0x52, 0x45, 0x4A, 0x43, 0x01, 0x00, 0x01, 0x00, 0x01, 0xFE, 0x00,
  /* Formatting. . . */
  0x22, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0x50, 0x45, 0x4A, 0x43, 0x01, 0x00, 0x01, 0x00, 0x01, 0xFE,
  0x00,
  /* Do not touch the Memory Card */
  0x20, 0x4B, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x50, 0x4B, 0x51, 0x3F, 0x44, 0x00, 0x50, 0x44, 0x41,
  0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0xFE, 0x00,
  /* on the Memory Card. */
  0x4B, 0x4A, 0x00, 0x50, 0x44, 0x41, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D,
  0x4E, 0x40, 0x01, 0xFE, 0x00,
  /* Claire's Story. */
  0x1F, 0x48, 0x3D, 0x45, 0x4E, 0x41, 0x3A, 0x4F, 0x00, 0x2F, 0x50, 0x4B, 0x4E, 0x55, 0x01, 0xFE,
  0x00,
  /* Leon's Story. */
  0x28, 0x41, 0x4B, 0x4A, 0x3A, 0x4F, 0x00, 0x2F, 0x50, 0x4B, 0x4E, 0x55, 0x01, 0xFE, 0x00,
  /* needs to be formatted. */
  0x4A, 0x41, 0x41, 0x40, 0x4F, 0x00, 0x50, 0x4B, 0x00, 0x3E, 0x41, 0x00, 0x42, 0x4B, 0x4E, 0x49,
  0x3D, 0x50, 0x50, 0x41, 0x40, 0x01, 0xFE, 0x00,
  /* 1 free file and 1 free block. */
  0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x42, 0x45, 0x48, 0x41, 0x00, 0x3D, 0x4A, 0x40, 0x00,
  0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x3E, 0x48, 0x4B, 0x3F, 0x47, 0x01, 0xFE, 0x00,
  /* Memory Card Slot. */
  0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x00, 0x2F, 0x48, 0x4B, 0x50,
  0x01, 0xFE, 0x00,
  0xFE, 0x00,
  0xFE, 0x00,
  0xFE, 0x00,
  /* To save, you need at least */
  0x30, 0x4B, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0x18, 0x00, 0x55, 0x4B, 0x51, 0x00, 0x4A, 0x41, 0x41,
  0x40, 0x00, 0x3D, 0x50, 0x00, 0x48, 0x41, 0x3D, 0x4F, 0x50, 0xFE, 0x00,
  /* Start game anyway? */
  0x2F, 0x50, 0x3D, 0x4E, 0x50, 0x00, 0x43, 0x3D, 0x49, 0x41, 0x00, 0x3D, 0x4A, 0x55, 0x53, 0x3D,
  0x55, 0x1B, 0xFE, 0x00,
  /* or the POWER Button. */
  0x4B, 0x4E, 0x00, 0x50, 0x44, 0x41, 0x00, 0x2C, 0x2B, 0x33, 0x21, 0x2E, 0x00, 0x1E, 0x51, 0x50,
  0x50, 0x4B, 0x4A, 0x01, 0xFE, 0x00,
  0xFE, 0x00,
  /* You cannot use this Memory Card. */
  0x35, 0x4B, 0x51, 0x00, 0x3F, 0x3D, 0x4A, 0x4A, 0x4B, 0x50, 0x00, 0x51, 0x4F, 0x41, 0x00, 0x50,
  0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0x01,
  0xFE, 0x00,
  /* Save data is corrupted. */
  0x2F, 0x3D, 0x52, 0x41, 0x00, 0x40, 0x3D, 0x50, 0x3D, 0x00, 0x45, 0x4F, 0x00, 0x3F, 0x4B, 0x4E,
  0x4E, 0x51, 0x4C, 0x50, 0x41, 0x40, 0x01, 0xFE, 0x00,
  /* Another device in */
  0x1D, 0x4A, 0x4B, 0x50, 0x44, 0x41, 0x4E, 0x00, 0x40, 0x41, 0x52, 0x45, 0x3F, 0x41, 0x00, 0x45,
  0x4A, 0xFE, 0x00,
  /* There is not enough free space */
  0x30, 0x44, 0x41, 0x4E, 0x41, 0x00, 0x45, 0x4F, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x41, 0x4A, 0x4B,
  0x51, 0x43, 0x44, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x4F, 0x4C, 0x3D, 0x3F, 0x41, 0xFE, 0x00,
  /* on the Memory Card to save */
  0x4B, 0x4A, 0x00, 0x50, 0x44, 0x41, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D,
  0x4E, 0x40, 0x00, 0x50, 0x4B, 0x00, 0x4F, 0x3D, 0x52, 0x41, 0xFE, 0x00,
  /* a new file. */
  0x3D, 0x00, 0x4A, 0x41, 0x53, 0x00, 0x42, 0x45, 0x48, 0x41, 0x01, 0xFE, 0x00,
  /* Existing files can be overwritten. */
  0x21, 0x54, 0x45, 0x4F, 0x50, 0x45, 0x4A, 0x43, 0x00, 0x42, 0x45, 0x48, 0x41, 0x4F, 0x00, 0x3F,
  0x3D, 0x4A, 0x00, 0x3E, 0x41, 0x00, 0x4B, 0x52, 0x41, 0x4E, 0x53, 0x4E, 0x45, 0x50, 0x50, 0x41,
  0x4A, 0x01, 0xFE, 0x00,
  /* Continue without saving */
  0x1F, 0x4B, 0x4A, 0x50, 0x45, 0x4A, 0x51, 0x41, 0x00, 0x53, 0x45, 0x50, 0x44, 0x4B, 0x51, 0x50,
  0x00, 0x4F, 0x3D, 0x52, 0x45, 0x4A, 0x43, 0xFE, 0x00,
  /* Retry */
  0x2E, 0x41, 0x50, 0x4E, 0x55, 0xFE, 0x00,
  /* Manage Memory Card */
  0x29, 0x3D, 0x4A, 0x3D, 0x43, 0x41, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D,
  0x4E, 0x40, 0xFE, 0x00,
  /* This Memory Card is damaged */
  0x30, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40,
  0x00, 0x45, 0x4F, 0x00, 0x40, 0x3D, 0x49, 0x3D, 0x43, 0x41, 0x40, 0xFE, 0x00,
  /* and cannot be used. */
  0x3D, 0x4A, 0x40, 0x00, 0x3F, 0x3D, 0x4A, 0x4A, 0x4B, 0x50, 0x00, 0x3E, 0x41, 0x00, 0x51, 0x4F,
  0x41, 0x40, 0x01, 0xFE, 0x00,
  /* 1 free file and 1 free block */
  0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x42, 0x45, 0x48, 0x41, 0x00, 0x3D, 0x4A, 0x40, 0x00,
  0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x3E, 0x48, 0x4B, 0x3F, 0x47, 0xFE, 0x00,
  /* are required to save. */
  0x3D, 0x4E, 0x41, 0x00, 0x4E, 0x41, 0x4D, 0x51, 0x45, 0x4E, 0x41, 0x40, 0x00, 0x50, 0x4B, 0x00,
  0x4F, 0x3D, 0x52, 0x41, 0x01, 0xFE, 0x00,
  /* Manage files on the Memory Card */
  0x29, 0x3D, 0x4A, 0x3D, 0x43, 0x41, 0x00, 0x42, 0x45, 0x48, 0x41, 0x4F, 0x00, 0x4B, 0x4A, 0x00,
  0x50, 0x44, 0x41, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40, 0xFE,
  0x00,
  /* screen. */
  0x4F, 0x3F, 0x4E, 0x41, 0x41, 0x4A, 0x01, 0xFE, 0x00,
  /* This Memory Card is corrupt and */
  0x30, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40,
  0x00, 0x45, 0x4F, 0x00, 0x3F, 0x4B, 0x4E, 0x4E, 0x51, 0x4C, 0x50, 0x00, 0x3D, 0x4A, 0x40, 0xFE,
  0x00,
  /* needs to be formatted. */
  0x4A, 0x41, 0x41, 0x40, 0x4F, 0x00, 0x50, 0x4B, 0x00, 0x3E, 0x41, 0x00, 0x42, 0x4B, 0x4E, 0x49,
  0x3D, 0x50, 0x50, 0x41, 0x40, 0x01, 0xFE, 0x00,
  /* 1 free file and 1 free block */
  0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x42, 0x45, 0x48, 0x41, 0x00, 0x3D, 0x4A, 0x40, 0x00,
  0x0D, 0x00, 0x42, 0x4E, 0x41, 0x41, 0x00, 0x3E, 0x48, 0x4B, 0x3F, 0x47, 0xFE, 0x00,
  /* are required to save a new file. */
  0x3D, 0x4E, 0x41, 0x00, 0x4E, 0x41, 0x4D, 0x51, 0x45, 0x4E, 0x41, 0x40, 0x00, 0x50, 0x4B, 0x00,
  0x4F, 0x3D, 0x52, 0x41, 0x00, 0x3D, 0x00, 0x4A, 0x41, 0x53, 0x00, 0x42, 0x45, 0x48, 0x41, 0x01,
  0xFE, 0x00,
  /* This Memory Card is formatted */
  0x30, 0x44, 0x45, 0x4F, 0x00, 0x29, 0x41, 0x49, 0x4B, 0x4E, 0x55, 0x00, 0x1F, 0x3D, 0x4E, 0x40,
  0x00, 0x45, 0x4F, 0x00, 0x42, 0x4B, 0x4E, 0x49, 0x3D, 0x50, 0x50, 0x41, 0x40, 0xFE, 0x00,
  /* for another market. */
  0x42, 0x4B, 0x4E, 0x00, 0x3D, 0x4A, 0x4B, 0x50, 0x44, 0x41, 0x4E, 0x00, 0x49, 0x3D, 0x4E, 0x47,
  0x41, 0x50, 0x01, 0xFE, 0x00,
  /* You will not be able to */
  0x35, 0x4B, 0x51, 0x00, 0x53, 0x45, 0x48, 0x48, 0x00, 0x4A, 0x4B, 0x50, 0x00, 0x3E, 0x41, 0x00,
  0x3D, 0x3E, 0x48, 0x41, 0x00, 0x50, 0x4B, 0xFE, 0x00,
  /* save your progress. */
  0x4F, 0x3D, 0x52, 0x41, 0x00, 0x55, 0x4B, 0x51, 0x4E, 0x00, 0x4C, 0x4E, 0x4B, 0x43, 0x4E, 0x41,
  0x4F, 0x4F, 0x01, 0xFE, 0x00, 0x00,
};

/* Message offsets in card_mes_data. */
ushort card_mes_ofs[] = {
  0x0000, 0x000D, 0x001A, 0x0022, 0x002A, 0x0032, 0x004E, 0x006C,
  0x0087, 0x00A2, 0x00A7, 0x00AB, 0x00AD, 0x00B5, 0x00C4, 0x00D8,
  0x00F0, 0x0100, 0x0109, 0x011F, 0x0130, 0x0143, 0x0152, 0x0172,
  0x0188, 0x01A6, 0x01B5, 0x01C4, 0x01DF, 0x01FA, 0x020C, 0x0221,
  0x0228, 0x0231, 0x0238, 0x0241, 0x0247, 0x024D, 0x0254, 0x025D,
  0x0263, 0x026B, 0x0270, 0x0274, 0x0282, 0x0288, 0x0293, 0x02A0,
  0x02AD, 0x02BC, 0x02CB, 0x02D7, 0x02E0, 0x02EB, 0x02FA, 0x0308,
  0x0312, 0x0319, 0x0320, 0x032E, 0x033C, 0x034A, 0x0357, 0x0364,
  0x0371, 0x0376, 0x037B, 0x0385, 0x038E, 0x039D, 0x03AB, 0x03C1,
  0x03D9, 0x03E6, 0x03FD, 0x040B, 0x0418, 0x0429, 0x0447, 0x045C,
  0x046D, 0x047C, 0x0494, 0x04B3, 0x04C6, 0x04C8, 0x04CA, 0x04CC,
  0x04E8, 0x04FC, 0x0512, 0x0514, 0x0536, 0x054F, 0x0562, 0x0582,
  0x059E, 0x05AB, 0x05CF, 0x05E8, 0x05EF, 0x0603, 0x0620, 0x0635,
  0x0653, 0x066A, 0x068B, 0x0694, 0x06B5, 0x06CD, 0x06EB, 0x070D,
  0x072C, 0x0741, 0x075A, 0x0000,
};

/* Card file header: title and comment, then the version line. */
char Card_head[0x174] =
    "RESIDENTEVIL 2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0"
    "Survival Horror\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0"
    "RESIDENTEVIL 2 for GameCube Ver. 0.0  (C)2002 CAPCOM";

MWORK *pMwork = &Mcard;

/* Save area names. */
char Save_area_tbl[][16] = {
  "Waiting Rm   ",
  "Hall         ",
  "DarkRoom     ",
  "L Storage    ",
  "R Storage    ",
  "Ctrl Rm1     ",
  "Ctrl Rm2     ",
  "WaterPool    ",
  "Factory      ",
  "PumpRoom     ",
  "SecurityRm   ",
  "MonitorRm    ",
  "Gun Shop     ",
  "Cabin        ",
  "Train        ",
  "Scenario1    ",
  "Scenario2    ",
  "4thSurvivor  ",
  "EX Battle 1  ",
  "EX Battle 2  ",
  "EX Battle 3  ",
};

uchar Input_wait_tbl[] = {
  0x0A, 0x10, 0x0C, 0x12, 0x0C, 0x0F, 0x0B, 0x0D, 0x14, 0x13, 0x0D, 0x0C, 0x12, 0x10, 0x11, 0x13,
  0x0E, 0x12, 0x0E, 0x12, 0x0C, 0x14, 0x0E, 0x12, 0x10, 0x11, 0x13, 0x0E, 0x12, 0x0E, 0x12, 0x0C,
  0x14, 0x0E,
};

/* Message control codes. */
uchar Mes_ctrl_tbl[] = { 0xFE, 0xFD, 0xFB, 0xFA, 0xF9, 0xF8 };

char Card_name_base[] = "RESIDENTEVIL2 -";  /* file name */
char Card_name_fmt[] = "%s%02d";
char Card_name_a[] = "RESIDENTEVIL2A-";  /* file name */

#define MES(n) (card_mes_data + card_mes_ofs[n])

short Card_mes_center(ulong No, ulong Prop) {
  uchar *p;
  ulong i;
  ulong W;

  p = MES(No);
  W = 0;
  while (1) {
    if (*p >= 0xEE) {
      for (i = 0; i < 6; i++) {
        if (*p == Mes_ctrl_tbl[i]) {
          if (i == 0) {
            goto Exit;
          }
          p++;
          break;
        }
      }
    } else if (Prop && *p <= 0x56) {
      W += Prop_tbl[*p * 2 + 1];
    } else {
      W += 14;
    }
    p++;
  }
Exit:
  return (320 - W) >> 1;
}

void Mem_card(void) {
  Card_result_flg = 0;
  if ((Game_req_flg & 4) && Card_reset_off == 0) {
    Game_reset();
    return;
  }
  switch (pCtcb->Routine) {
    case 0:
      Task_suspend(0);
      func_B63AC();
      pCtcb->Routine = 1;
      pCtcb->Sub_rtn = 0;
      pCtcb->Sub_rtn2 = 0;
    case 1:
      Card_access();
      if (!pCtcb->Stop) {
        Draw_wait_set(8);
        func_B63B0(G.Stage_no == 0);
        Bg_load();
        Task_signal(0);
        Task_exit();
        pCtcb->Routine = 0;
      }
      break;
  }
}

void Mem_card_result(void) {
  Card_result_flg = 1;
  if ((Game_req_flg & 4) && Card_reset_off == 0) {
    Game_reset();
    return;
  }
  switch (pCtcb->Routine) {
    case 0:
      Task_suspend(0);
      func_B63AC();
      pCtcb->Routine = 1;
      pCtcb->Sub_rtn = 0;
    case 1:
      Card_access();
      Main.Bg_chg_flg = 0;
      if (!pCtcb->Stop) {
        Draw_wait_set(8);
        Task_signal(0);
        Task_exit();
        pCtcb->Routine = 0;
      }
      break;
  }
}

short Card_mes_width(ulong No) {
  uchar *p;
  ulong i;
  ulong W;

  p = MES(No);
  W = 0;
  while (1) {
    if (*p >= 0xEE) {
      for (i = 0; i < 6; i++) {
        if (*p == Mes_ctrl_tbl[i]) {
          if (i == 0) {
            goto Exit;
          }
          p++;
          break;
        }
      }
    } else if (*p <= 0x56) {
      W += Prop_tbl[*p * 2 + 1];
    } else {
      W += 14;
    }
    p++;
  }
Exit:
  return W;
}

void Card_slot_clr(void) {
  long i;

  pMwork->File_no = 0;
  for (i = 0; i < 16; i++) {
    pMwork->Slot_flg[i] = 0x80;
  }
  for (i = 0; i < 15; i++) {
    memset(&pMwork->Ent[i], 0, sizeof(CARD_ENT));
  }
}

long Card_file_ck(void) {
  CARDStat *pStat;
  CARD_ENT *pEnt;
  long Ret;
  ulong Sum;
  ulong Sum0;
  long No;

  pStat = &pMwork->Stat[pMwork->File_no];
  Card_str_num(pStat->fileName + strlen(Card_name_base), 2, &No);
  pMwork->Slot_flg[No] = pMwork->File_no;
  if (pStat->commentAddr == 0xFFFFFFFF) {
    pMwork->Slot_flg[No] |= 0x20;
    return 1;
  }
  Sys_work.Flg |= SYSF_NO_RESET;
  pMwork->pBuf = Sys_heap_alloc(&Sys_heap, Mc_get_sector_size(pMwork->Port));
  if (pMwork->pBuf == 0) {
    pMwork->Slot_flg[No] |= 0x20;
    Sys_work.Flg &= ~SYSF_NO_RESET;
    return 1;
  }
  if (Mc_main_open(pMwork->Port, pStat->fileName, 1)) {
    pMwork->Slot_flg[No] |= 0x20;
    Sys_heap_free(&Sys_heap, pMwork->pBuf);
    pMwork->pBuf = 0;
    Sys_work.Flg &= ~SYSF_NO_RESET;
    return 1;
  }
  Mc_main_read(pMwork->Port, (long)pMwork->pBuf, 1, 0);
  if (Mc_get_error(pMwork->Port)) {
    pMwork->Slot_flg[No] |= 0x20;
    Mc_close(pMwork->Port);
    Sys_heap_free(&Sys_heap, pMwork->pBuf);
    pMwork->pBuf = 0;
    Sys_work.Flg &= ~SYSF_NO_RESET;
    return 1;
  }
  while ((Ret = Mc_main_read_wait(pMwork->Port, (long)pMwork->pBuf, 1, 0)) != 0) {
    if (Ret != 22) {
      pMwork->Slot_flg[No] |= 0x20;
      Mc_close(pMwork->Port);
      Sys_heap_free(&Sys_heap, pMwork->pBuf);
      pMwork->pBuf = 0;
      Sys_work.Flg &= ~SYSF_NO_RESET;
      return 1;
    }
  }
  Mc_close(pMwork->Port);
  Sum = Mc_sum(pMwork->pBuf, Mc_get_sector_size(pMwork->Port) - 4);
  Sum0 = *(ulong *)(pMwork->pBuf + 0x1FFC);
  if (Sum != Sum0) {
    pMwork->Slot_flg[No] |= 0x20;
    Sys_heap_free(&Sys_heap, pMwork->pBuf);
    pMwork->pBuf = 0;
    Sys_work.Flg &= ~SYSF_NO_RESET;
    return 1;
  }
  pEnt = &pMwork->Ent[No];
  memcpy(pEnt, pMwork->pBuf + 0x1600, sizeof(CARD_ENT));
  DCStoreRange(pEnt, sizeof(CARD_ENT));
  Sys_heap_free(&Sys_heap, pMwork->pBuf);
  pMwork->pBuf = 0;
  Sys_work.Flg &= ~SYSF_NO_RESET;
  return 0;
}

void Card_save_set(char *pStr) {
  long i;

  i = Search_item_id(30);
  if (--G.Item_work[i].Num == 0) {
    G.Item_work[i].Id = 0;
    G.Item_work[i].Size = 0;
    Sort_item();
  }
  G.Save_cnt++;
  Save_push();
  if (G.Status_bak & 0x4000) {
    sprintf(pStr, Card_name_fmt, Card_name_a, pMwork->Cursor + pMwork->Scrl_ofs);
  } else if (pMwork->File_type) {
    sprintf(pStr, Card_name_fmt, Card_name_a, pMwork->Cursor + pMwork->Scrl_ofs);
  } else {
    sprintf(pStr, Card_name_fmt, Card_name_base, pMwork->Cursor + pMwork->Scrl_ofs);
  }
}

long Mc_save_icon_load(void *p, long n);
void Cardaccess_init(uchar Mode);
void Cardaccess_exit(ulong Mode);
void Card_mess_disp(ulong a, ulong b, ulong c, ulong d);
void Card_mess_make(char *pMess, void *pData, uchar Cursor);
void Load_pop(void);

void Card_access(void) {
  long Ret;
  long i;
  uchar *pEnt;
  ulong Sum0;
  CARDStat *pStat;
  ulong Sum;
  ulong Size;
  char Name[32];

  switch (pCtcb->Sub_rtn) {
    case 0:
      Card_boot_st = 2;
      if (G.System_flg & SYS_CARD_LOAD) {
        i = 1;
      } else {
        i = 0;
      }
      Cardaccess_init(i);
      pCtcb->Sub_rtn++;
    case 1:
      if (Card_format_err == 2) {
        Card_format_err = 1;
      } else {
        Card_format_err = 0;
      }
      if (!Fade_status(0)) {
        Task_sleep(1);
      }
      pMwork->Mess_no = 2;
      pMwork->Wait_cnt = 10;
      pMwork->Cursor = 0xFF;
      pMwork->Cursor_range = 2;
      pCtcb->Sub_rtn++;
    case 2:
      i = Mc_main_probe(0);
      i |= Mc_main_probe(1) << 4;
      if (pMwork->Probe_flg != i) {
        Card_format_err = 0;
        pMwork->Probe_flg = i;
        if (pMwork->Probe_flg == 0x11) {
          pMwork->Cursor_range = 0;
          pMwork->Cursor = 2;
        } else {
          pMwork->Cursor_range = 2;
          if (!(pMwork->Probe_flg & 1)) {
            pMwork->Cursor = 0;
          } else {
            pMwork->Cursor = 1;
          }
        }
        pMwork->Wait_cnt = 10;
      } else if (pMwork->Cursor == 0xFF) {
        if (pMwork->Cursor_range) {
          if (!(pMwork->Probe_flg & 1)) {
            pMwork->Cursor = 0;
          } else {
            pMwork->Cursor = 1;
          }
        } else {
          pMwork->Cursor = 2;
        }
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (pMwork->Cursor_range) {
        i = 0;
        if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
          pMwork->Cursor--;
          Snd_se_stad(0x4040000, 0);
          i = -1;
          pMwork->Cdisp[0] = 0;
        } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
          pMwork->Cursor++;
          Snd_se_stad(0x4040000, 0);
          i = 1;
          pMwork->Cdisp[0] = 0;
        }
        if ((char)pMwork->Cursor < 0) {
          pMwork->Cursor = pMwork->Cursor_range;
        }
        if (pMwork->Cursor > pMwork->Cursor_range) {
          pMwork->Cursor = 0;
        }
        if (pMwork->Probe_flg) {
          if (i < 0) {
            if (pMwork->Probe_flg == 0x10 && pMwork->Cursor == 1) {
              pMwork->Cursor--;
            } else if (pMwork->Probe_flg == 1 && pMwork->Cursor == 0) {
              pMwork->Cursor = pMwork->Cursor_range;
            }
          } else if (i > 0) {
            if (pMwork->Probe_flg == 0x10 && pMwork->Cursor == 1) {
              pMwork->Cursor++;
            } else if (pMwork->Probe_flg == 1 && pMwork->Cursor == 0) {
              pMwork->Cursor++;
            }
          }
        }
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        pMwork->Wait_cnt = 20;
        if (pMwork->Cursor_range == 0 || pMwork->Cursor == pMwork->Cursor_range) {
          Snd_se_stad(0x4050000, 0);
          if (Clear_save_flg) {
            pMwork->Mess_no = 0x16;
            pMwork->Cursor = 1;
            pMwork->Cursor_range = 1;
            pCtcb->Sub_rtn = 0x21;
          } else {
            pCtcb->Sub_rtn = 0x24;
          }
        } else {
          Snd_se_stad(0x4060000, 0);
          pMwork->Port = pMwork->Cursor;
          pMwork->Mess_no = 6;
          pMwork->Retry_flg = 0;
          pMwork->unk4 = 30;
          pCtcb->Sub_rtn = 3;
        }
      } else if (Pad_status[0].Down & PAD_BUTTON_B) {
        Snd_se_stad(0x4050000, 0);
        if (Clear_save_flg) {
          pMwork->Wait_cnt = 10;
          pMwork->Mess_no = 0x16;
          pMwork->Cursor = 1;
          pMwork->Cursor_range = 1;
          pCtcb->Sub_rtn = 0x21;
        } else {
          pCtcb->Sub_rtn = 0x24;
        }
      }
      Task_sleep(1);
      break;
    case 3:
      if (--pMwork->unk4 > 0 && Mc_main_probe(pMwork->Port)) {
        Task_sleep(1);
      }
      if (Mc_insert_ck(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      Ret = Mc_main_mount(pMwork->Port);
      if (Ret) {
        Mc_main_check(pMwork->Port);
        if (pMwork->Retry_flg == 0) {
          pMwork->Mess_no = 6;
          pMwork->Retry_flg = 1;
          pMwork->unk4 = 30;
          Task_sleep(1);
          break;
        }
        pMwork->Retry_flg = 0;
        pMwork->Mess_no = 0x19;
        if (pMwork->Mode) {
          switch (Ret) {
            case 0x2E:
              if (Card_format_err) {
                pMwork->Err_code = 0xB;
              } else if (Mc_broken_ck(pMwork->Port)) {
                pMwork->Mess_no = 0x1C;
                pMwork->Err_code = 0x9B;
              } else {
                pMwork->Err_code = 9;
              }
              break;
            case 0x44:
              pMwork->Err_code = 0xCB;
              pMwork->Mess_no = 0x1C;
              break;
            case 0x45:
              pMwork->Err_code = 0xD;
              break;
            case 0x46:
            case 0x48:
              pMwork->Err_code = 0xB;
              break;
            default:
              pMwork->Err_code = 1;
              break;
          }
          pCtcb->Sub_rtn = 0x1D;
        } else {
          switch (Ret) {
            case 0x2E:
              if (Card_format_err) {
                pMwork->Err_code = 0xB;
                pCtcb->Sub_rtn = 0x1D;
              } else if (Mc_broken_ck(pMwork->Port)) {
                pMwork->Mess_no = 0x1C;
                pMwork->Err_code = 0x9B;
                pCtcb->Sub_rtn = 0x16;
              } else {
                pMwork->Err_code = 9;
                pCtcb->Sub_rtn = 0x16;
              }
              break;
            case 0x44:
              pMwork->Mess_no = 0x1C;
              pMwork->Err_code = 0xCB;
              pCtcb->Sub_rtn = 0x19;
              break;
            case 0x45:
              pMwork->Err_code = 0xD;
              pCtcb->Sub_rtn = 0x1D;
              break;
            case 0x46:
            case 0x48:
              pMwork->Err_code = 0xB;
              pCtcb->Sub_rtn = 0x1D;
              break;
            default:
              pMwork->Err_code = 1;
              pCtcb->Sub_rtn = 0x1D;
              break;
          }
        }
        Task_sleep(1);
        break;
      }
      if (Mc_main_check(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 1;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      pMwork->Scrl_cnt = 0;
      if (pMwork->Type_sel_flg) {
        pMwork->Mess_no = 3;
        pMwork->Cursor = 0;
        pMwork->Cursor_range = 1;
        pCtcb->Sub_rtn = 0x1A;
        Task_sleep(1);
        break;
      }
      pCtcb->Sub_rtn++;
    case 4:
      if (Mc_pull_ck(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      Card_slot_clr();
      for (i = 0; i < 127; i++) {
        do {
          Ret = CARDGetStatus(pMwork->Port, i, &pMwork->Stat[pMwork->File_no]);
        } while (Ret == -1);
        if (Ret == 0) {
          Ret = 0;
          if (pMwork->File_type) {
            if (strstr(pMwork->Stat[pMwork->File_no].fileName, Card_name_a)) {
              Ret = 1;
            }
          } else if (strstr(pMwork->Stat[pMwork->File_no].fileName, Card_name_base)) {
            Ret = 1;
          }
          if (Ret) {
            Card_file_ck();
            pMwork->File_no++;
            if (pMwork->File_no >= 15) {
              break;
            }
          }
        }
      }
      pMwork->Wait_cnt = 10;
      pMwork->Mess_no = 8;
      pMwork->Cursor_range = 4;
      pMwork->Access_flg = 0;
      if (pMwork->Mode) {
        if (pMwork->File_no == 0) {
          pMwork->Mess_no = 0x19;
          pMwork->Err_code = 3;
          pCtcb->Sub_rtn = 0x1D;
        } else {
          if (G.Save_cursor > 4) {
            pMwork->Cursor = 4;
            pMwork->Scrl_ofs = G.Save_cursor - 4;
          } else {
            pMwork->Cursor = G.Save_cursor;
            pMwork->Scrl_ofs = 0;
          }
          pMwork->pBuf = 0;
          pCtcb->Sub_rtn = 7;
        }
      } else {
        if (G.Save_cursor > 4) {
          pMwork->Cursor = 4;
          pMwork->Scrl_ofs = G.Save_cursor - 4;
        } else {
          pMwork->Cursor = G.Save_cursor;
          pMwork->Scrl_ofs = 0;
        }
        pMwork->pBuf = 0;
        pCtcb->Sub_rtn = 0xC;
      }
      Task_sleep(1);
      break;
    case 6:
      if (Mc_pull_ck(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      switch (pMwork->Mess_no) {
        case 0x12:
          pMwork->Scrl_cnt += 5;
          if (pMwork->Scrl_cnt == 0) {
            pMwork->Mess_no = 8;
            pCtcb->Sub_rtn = pMwork->unk4;
          }
          break;
        case 0x13:
          pMwork->Scrl_cnt -= 5;
          if (pMwork->Scrl_cnt == -20) {
            pMwork->Scrl_cnt = 0;
            pMwork->Mess_no = 8;
            pCtcb->Sub_rtn = pMwork->unk4;
          }
          break;
      }
      Task_sleep(1);
      break;
    case 7:
      if (Mc_pull_ck(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
        if (pMwork->Cursor == 0) {
          if (pMwork->Scrl_ofs) {
            pMwork->Cdisp[0] = 0;
            Snd_se_stad(0x4040000, 0);
            pMwork->Scrl_ofs--;
            pMwork->Scrl_cnt = -20;
            pMwork->Mess_no = 0x12;
            pMwork->unk4 = 7;
            pCtcb->Sub_rtn = 6;
          } else if (Pad_status[0].Down & (PAD_STICK_UP | PAD_BUTTON_UP)) {
            pMwork->Scrl_ofs = 10;
            pMwork->Cursor = 4;
            Snd_se_stad(0x4040000, 0);
          }
        } else {
          pMwork->Cdisp[0] = 0;
          pMwork->Cursor--;
          Snd_se_stad(0x4040000, 0);
        }
      } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
        if (pMwork->Cursor == 4) {
          if (pMwork->Scrl_ofs < 10) {
            pMwork->Cdisp[0] = 0;
            Snd_se_stad(0x4040000, 0);
            pMwork->Scrl_ofs++;
            pMwork->Mess_no = 0x13;
            pMwork->unk4 = 7;
            pCtcb->Sub_rtn = 6;
          } else if (Pad_status[0].Down & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
            pMwork->Scrl_ofs = 0;
            pMwork->Cursor = 0;
            Snd_se_stad(0x4040000, 0);
          }
        } else {
          pMwork->Cdisp[0] = 0;
          pMwork->Cursor++;
          Snd_se_stad(0x4040000, 0);
        }
      }
      if ((char)pMwork->Cursor < 0) {
        pMwork->Cursor = pMwork->Cursor_range;
      }
      if (pMwork->Cursor > pMwork->Cursor_range) {
        pMwork->Cursor = 0;
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        Snd_se_stad(0x4060000, 0);
        pMwork->Wait_cnt = 10;
        pMwork->Cursor_bak = pMwork->Cursor;
        pMwork->Mess_no = 0xE;
        pCtcb->Sub_rtn++;
      } else if (Pad_status[0].Down & PAD_BUTTON_B) {
        Snd_se_stad(0x4050000, 0);
        if (pMwork->Type_sel_flg) {
          pMwork->Mess_no = 3;
          pMwork->Cursor = 0;
          pMwork->Cursor_range = 1;
          pMwork->Wait_cnt = 20;
          pCtcb->Sub_rtn = 0x1A;
        } else {
          Mc_unmount(pMwork->Port);
          pCtcb->Sub_rtn = 1;
        }
      }
      Task_sleep(1);
      break;
    case 8:
      if (Mc_pull_ck(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      if (pMwork->Slot_flg[pMwork->Cursor + pMwork->Scrl_ofs] & 0x80) {
        pMwork->Err_code = 3;
        pCtcb->Sub_rtn = 0x1C;
        Task_sleep(1);
        break;
      }
      pEnt = pMwork->Ent[pMwork->Cursor + pMwork->Scrl_ofs].Data;
      if (pMwork->Slot_flg[pMwork->Cursor + pMwork->Scrl_ofs] & 0x20) {
        pMwork->Mess_no = 0x18;
        pCtcb->Sub_rtn = 0x15;
        pMwork->Wait_cnt = 20;
        pMwork->Cursor = 1;
        pMwork->Cursor_range = 1;
        Task_sleep(1);
        break;
      }
      if (G.System_flg & SYS_EX) {
        if (!(*(ulong *)(pEnt + 0x214) & 0x4000)) {
          pMwork->Err_code = 0xA;
          pCtcb->Sub_rtn = 0x1C;
          Task_sleep(1);
          break;
        }
#ifndef CLAIRE
      } else if (!(*(ulong *)(pEnt + 0x214) & 0x4000) && pEnt[0x20A] != 12 && pEnt[0x20A] != 13 &&
                 (pEnt[0x20A] & 1) == 1) {
        pMwork->Err_code = 7;
#else
      } else if (!(*(ulong *)(pEnt + 0x214) & 0x4000) && pEnt[0x20A] != 12 && pEnt[0x20A] != 13 &&
                 (pEnt[0x20A] & 1) == 0) {
        pMwork->Err_code = 8;
#endif
        pCtcb->Sub_rtn = 0x1C;
        Task_sleep(1);
        break;
      }
      pCtcb->Sub_rtn++;
    case 9:
      pStat = &pMwork->Stat[pMwork->Slot_flg[pMwork->Cursor + pMwork->Scrl_ofs]];
      strcpy(Card_file_name, pStat->fileName);
      pMwork->Access_flg = 1;
      Ret = Mc_main_open(pMwork->Port, Card_file_name, 1);
      if (Ret) {
        pCtcb->Sub_rtn = 0x1C;
        switch (Ret) {
          case 0x23:
            pMwork->Err_code = 3;
            break;
          case 0x42:
            pMwork->Err_code = 1;
            break;
          case 0x43:
          case 0x44:
            pMwork->Mess_no = 0x1C;
            pMwork->Err_code = 0xCB;
            pCtcb->Sub_rtn = 0x19;
            break;
        }
        Task_sleep(1);
        break;
      }
      if (pMwork->Stat[pMwork->Slot_flg[pMwork->Cursor + pMwork->Scrl_ofs]].commentAddr == 0xFFFFFFFF) {
        Mc_close(pMwork->Port);
        pMwork->Err_code = 0xC;
        pCtcb->Sub_rtn = 0x1C;
        Task_sleep(1);
        break;
      }
      Sys_work.Flg |= SYSF_NO_RESET;
      pMwork->pBuf = Sys_heap_alloc(&Sys_heap, Mc_get_sector_size(pMwork->Port));
      if (pMwork->pBuf == 0) {
        Mc_close(pMwork->Port);
        pMwork->Err_code = 1;
        pCtcb->Sub_rtn = 0x1C;
        Task_sleep(1);
        break;
      }
      memset(pMwork->pBuf, 0, Mc_get_sector_size(pMwork->Port));
      Ret = Mc_main_read(pMwork->Port, (long)pMwork->pBuf, 1, 0);
      if (Ret) {
        Mc_close(pMwork->Port);
        switch (Ret) {
          case 0x46:
            pMwork->Err_code = 0xB;
            break;
          default:
            pMwork->Err_code = 6;
            break;
        }
        pCtcb->Sub_rtn = 0x1C;
        Task_sleep(1);
        break;
      }
      pCtcb->Sub_rtn++;
    case 10:
      if (Mc_pull_ck(pMwork->Port)) {
        Mc_close(pMwork->Port);
        Sys_heap_free(&Sys_heap, pMwork->pBuf);
        pMwork->pBuf = 0;
        Sys_work.Flg &= ~SYSF_NO_RESET;
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      Ret = Mc_main_read_wait(pMwork->Port, (long)pMwork->pBuf, 1, 0);
      if (Ret) {
        if (Ret != 0x16) {
          Mc_close(pMwork->Port);
          switch (Ret) {
            case 0x46:
              pMwork->Err_code = 0xB;
              break;
            default:
              pMwork->Err_code = 6;
              break;
          }
          pCtcb->Sub_rtn = 0x1C;
        }
        Task_sleep(1);
        break;
      }
      Mc_close(pMwork->Port);
      Sum = Mc_sum(pMwork->pBuf, Mc_get_sector_size(pMwork->Port) - 4);
      Sum0 = *(ulong *)(pMwork->pBuf + 0x1FFC);
      if (Sum != Sum0) {
        pMwork->Err_code = 0xC;
        pCtcb->Sub_rtn = 0x1C;
        Task_sleep(1);
        break;
      }
      G.Save_cursor = pMwork->Cursor + pMwork->Scrl_ofs;
      Mc_unmount(pMwork->Port);
      pCtcb->Sub_rtn++;
    case 11:
      Size = (uchar *)G.Zero_clr_end - G.Card_head;
      memcpy(G.Card_head, pMwork->pBuf + 0x1600, Size);
      DCStoreRange(G.Card_head, Size);
      Sys_heap_free(&Sys_heap, pMwork->pBuf);
      pMwork->pBuf = 0;
      if (G.Pl_id == 12 || G.Pl_id == 13) {
        G.System_flg &= ~SYS_TOFU;
        G.System_flg |= SYS_SURVIVOR;
        G.Next_cut_no = G.Cut_no;
        if (G.Pl_id == 13) {
          G.System_flg |= SYS_TOFU;
        }
        pMwork->Mess_no = 0;
        pCtcb->Sub_rtn = 0x24;
        Task_sleep(1);
        break;
      }
      G.Status_flg = G.Status_bak;
      if (G.Status_flg & STAT_EX) {
        G.Ex_work[1] = G.Ex_open_bak;
        G.Ex_work[2] = G.Ex_level;
        G.Ex_work[3] = G.Pl_id;
        Memcpy(&G.Ex_work[4], G.Result_rec_bk, 0x3C);
      }
      if ((!(G.System_flg & SYS_EX) && (G.Status_flg & STAT_EX)) ||
          ((G.System_flg & SYS_EX) && !Flg_ck(G.Common_flg, 0xFE))) {
        G.System_flg |= SYS_EX;
        G.Next_cut_no = G.Cut_no;
      } else {
        Load_pop();
        G.System_flg &= ~SYS_CARD_LOAD;
      }
      pMwork->Mess_no = 0;
      pCtcb->Sub_rtn = 0x24;
      Task_sleep(1);
      break;
    case 12:
      if (Mc_pull_ck(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
        if (pMwork->Cursor == 0) {
          if (pMwork->Scrl_ofs) {
            Snd_se_stad(0x4040000, 0);
            pMwork->Cdisp[0] = 0;
            pMwork->Scrl_ofs--;
            pMwork->Scrl_cnt = -20;
            pMwork->Mess_no = 0x12;
            pMwork->unk4 = 0xC;
            pCtcb->Sub_rtn = 6;
          } else if (Pad_status[0].Down & (PAD_STICK_UP | PAD_BUTTON_UP)) {
            pMwork->Scrl_ofs = 10;
            pMwork->Cursor = 4;
            Snd_se_stad(0x4040000, 0);
          }
        } else {
          pMwork->Cdisp[0] = 0;
          pMwork->Cursor--;
          Snd_se_stad(0x4040000, 0);
        }
      } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
        if (pMwork->Cursor == 4) {
          if (pMwork->Scrl_ofs < 10) {
            pMwork->Cdisp[0] = 0;
            Snd_se_stad(0x4040000, 0);
            pMwork->Scrl_ofs++;
            pMwork->Mess_no = 0x13;
            pMwork->unk4 = 0xC;
            pCtcb->Sub_rtn = 6;
          } else if (Pad_status[0].Down & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
            pMwork->Scrl_ofs = 0;
            pMwork->Cursor = 0;
            Snd_se_stad(0x4040000, 0);
          }
        } else {
          pMwork->Cdisp[0] = 0;
          pMwork->Cursor++;
          Snd_se_stad(0x4040000, 0);
        }
      }
      if ((char)pMwork->Cursor < 0) {
        pMwork->Cursor = pMwork->Cursor_range;
      }
      if (pMwork->Cursor > pMwork->Cursor_range) {
        pMwork->Cursor = 0;
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        Snd_se_stad(0x4060000, 0);
        pMwork->Wait_cnt = 10;
        pMwork->Cursor_bak = pMwork->Cursor;
        pMwork->Mess_no = 0xC;
        pCtcb->Sub_rtn++;
      } else if (Pad_status[0].Down & PAD_BUTTON_B) {
        Snd_se_stad(0x4050000, 0);
        Mc_unmount(pMwork->Port);
        pCtcb->Sub_rtn = 1;
      }
      Task_sleep(1);
      break;
    case 13:
      if (Mc_pull_ck(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      Memcpy(Card_item_bak, G.Item_work, 0x2C);
      Card_equip_bak = G.Equip_no;
      Card_save_set(Card_file_name);
      pMwork->pBuf = Sys_heap_alloc(&Sys_heap, Mc_get_sector_size(pMwork->Port));
      if (pMwork->pBuf == 0) {
        pMwork->Err_code = 1;
        pCtcb->Sub_rtn = 0x1B;
        Task_sleep(1);
        break;
      }
      if (G.Save_area > 0x15) {
        pMwork->Err_code = 5;
        pCtcb->Sub_rtn = 0x1B;
        Task_sleep(1);
        break;
      }
      memset(pMwork->pBuf, 0, Mc_get_sector_size(pMwork->Port));
      if (G.System_flg & SYS_EX) {
        Mc_save_icon_load(Card_head, 5);
      } else if (G.Pl_id == 12 || G.Pl_id == 13) {
        Mc_save_icon_load(Card_head, 4);
      } else if (Clear_save_flg) {
        if (G.Status_bak & 0x40000000) {
          Mc_save_icon_load(Card_head, 3);
        } else {
          Mc_save_icon_load(Card_head, 2);
        }
      } else if (G.Status_bak & 0x40000000) {
        Mc_save_icon_load(Card_head, 1);
      } else {
        Mc_save_icon_load(Card_head, 0);
      }
      Card_mess_make(Card_head, (uchar *)&G.Game_play_time, pMwork->Cursor + pMwork->Scrl_ofs);
      Ret = Mc_head_make((struct MC_INFO *)Card_head, pMwork->pBuf, 0x1600, 0);
      Mc_tpl_free();
      if (Ret) {
        pMwork->Err_code = 1;
        pCtcb->Sub_rtn = 0x1B;
        Task_sleep(1);
        break;
      }
      if (!(pMwork->Slot_flg[pMwork->Cursor + pMwork->Scrl_ofs] & 0x80)) {
        pMwork->Cursor = 1;
        pMwork->Cursor_range = 1;
        pMwork->Wait_cnt = 20;
        pMwork->Mess_no = 7;
        pCtcb->Sub_rtn = 0x14;
        Task_sleep(1);
        break;
      }
      pCtcb->Sub_rtn++;
    case 14:
      pMwork->Access_flg = 1;
      Mc_space_ck(pMwork->Port, 1);
      if (Mc_get_error(pMwork->Port)) {
        Sys_heap_free(&Sys_heap, pMwork->pBuf);
        pMwork->pBuf = 0;
        G.Save_cnt--;
        Memcpy(G.Item_work, Card_item_bak, 0x2C);
        G.Equip_no = Card_equip_bak;
        pMwork->Mess_no = 0x19;
        switch (Mc_get_error(pMwork->Port)) {
          case 0x11:
          case 0x12:
            pMwork->Mess_no = 0x1C;
            if (pMwork->File_no) {
              pMwork->Err_code = 0xFE;
            } else {
              pMwork->Err_code = 0x2E;
            }
            break;
          case 1:
            if (Mc_broken_ck(pMwork->Port)) {
              pMwork->Err_code = 0xB;
            } else {
              pMwork->Err_code = 1;
            }
            break;
        }
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      pCtcb->Sub_rtn++;
    case 15:
      Sys_work.Flg |= SYSF_NO_RESET;
      Ret = Mc_main_create(pMwork->Port, Card_file_name, 1);
      if (Ret) {
        switch (Ret) {
          case 0x38:
          case 0x3A:
            pMwork->Err_code = 2;
            break;
          case 0x46:
            pMwork->Err_code = 0xB;
            break;
          default:
            pMwork->Err_code = 1;
            break;
        }
        pCtcb->Sub_rtn = 0x1B;
        Task_sleep(1);
        break;
      }
      pCtcb->Sub_rtn++;
    case 16:
      Mc_stat_icon_set(pMwork->Port, (struct MC_INFO *)Card_head);
      Size = (uchar *)G.Zero_clr_end - G.Card_head;
      memcpy(pMwork->pBuf + 0x1600, G.Card_head, Size);
      Sum = Mc_sum(pMwork->pBuf, Mc_get_sector_size(pMwork->Port) - 4);
      *(ulong *)(pMwork->pBuf + 0x1FFC) = Sum;
      DCStoreRange(pMwork->pBuf, Mc_get_sector_size(pMwork->Port));
      Ret = Mc_main_write(pMwork->Port, (long)pMwork->pBuf, 1, 0);
      if (Ret) {
        Mc_close(pMwork->Port);
        Mc_main_check(pMwork->Port);
        Mc_delete(pMwork->Port, Card_file_name);
        switch (Ret) {
          case 0x46:
            pMwork->Err_code = 0xB;
            break;
          default:
            pMwork->Err_code = 5;
            break;
        }
        pCtcb->Sub_rtn = 0x1B;
        Task_sleep(1);
        break;
      }
      pCtcb->Sub_rtn++;
    case 17:
      if (Mc_pull_ck(pMwork->Port)) {
        Mc_close(pMwork->Port);
        Sys_heap_free(&Sys_heap, pMwork->pBuf);
        pMwork->pBuf = 0;
        G.Save_cnt--;
        Memcpy(G.Item_work, Card_item_bak, 0x2C);
        G.Equip_no = Card_equip_bak;
        Sys_work.Flg &= ~SYSF_NO_RESET;
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      Ret = Mc_main_write_wait(pMwork->Port, (long)pMwork->pBuf, 1, 0);
      if (Ret) {
        if (Ret != 0x16) {
          Mc_close(pMwork->Port);
          Mc_main_check(pMwork->Port);
          Mc_delete(pMwork->Port, Card_file_name);
          switch (Ret) {
            case 0x46:
              pMwork->Err_code = 0xB;
              break;
            default:
              pMwork->Err_code = 5;
              break;
          }
          pCtcb->Sub_rtn = 0x1B;
        }
        Task_sleep(1);
        break;
      }
      Sys_heap_free(&Sys_heap, pMwork->pBuf);
      pMwork->pBuf = 0;
      Mc_set_status(pMwork->Port);
      if (Mc_get_error(pMwork->Port)) {
        Mc_close(pMwork->Port);
        Mc_main_check(pMwork->Port);
        Mc_delete(pMwork->Port, Card_file_name);
        pMwork->Err_code = 5;
        pCtcb->Sub_rtn = 0x1B;
        Task_sleep(1);
        break;
      }
      Mc_close(pMwork->Port);
      Sys_work.Flg &= ~SYSF_NO_RESET;
      pMwork->Mess_no = 0xD;
      pCtcb->Sub_rtn++;
    case 18:
      Card_slot_clr();
      for (i = 0; i < 127; i++) {
        do {
          Ret = CARDGetStatus(pMwork->Port, i, &pMwork->Stat[pMwork->File_no]);
        } while (Ret == -1);
        if (Ret == 0) {
          Ret = 0;
          if (pMwork->File_type) {
            if (strstr(pMwork->Stat[pMwork->File_no].fileName, Card_name_a)) {
              Ret = 1;
            }
          } else if (strstr(pMwork->Stat[pMwork->File_no].fileName, Card_name_base)) {
            Ret = 1;
          }
          if (Ret) {
            Card_file_ck();
            pMwork->File_no++;
            if (pMwork->File_no >= 15) {
              break;
            }
          }
        }
      }
      pMwork->Cursor_x = -1;
      pMwork->Input_wait = Input_wait_tbl[0];
      pMwork->Wait_cnt = 0;
      G.Save_cursor = pMwork->Cursor + pMwork->Scrl_ofs;
      Mc_unmount(pMwork->Port);
      if (Mc_pull_ck(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      pCtcb->Sub_rtn++;
    case 19:
      if (--pMwork->Input_wait == 0) {
        pMwork->Cursor_x++;
        if (pMwork->Cursor_x < 0) {
          pMwork->Mess_no = 0;
          pMwork->Access_flg = 0;
          pCtcb->Sub_rtn = 0x24;
          Task_sleep(1);
          break;
        }
        pMwork->Wait_cnt++;
        pMwork->Input_wait = Input_wait_tbl[pMwork->Wait_cnt];
      }
      Task_sleep(1);
      break;
    case 20:
      if (Mc_pull_ck(pMwork->Port)) {
        Sys_heap_free(&Sys_heap, pMwork->pBuf);
        pMwork->pBuf = 0;
        G.Save_cnt--;
        Memcpy(G.Item_work, Card_item_bak, 0x2C);
        G.Equip_no = Card_equip_bak;
        pMwork->Cursor = pMwork->Cursor_bak;
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
        if (pMwork->Cursor) {
          pMwork->Cursor--;
          Snd_se_stad(0x4040000, 0);
        }
      } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
        if (pMwork->Cursor < pMwork->Cursor_range) {
          pMwork->Cursor++;
          Snd_se_stad(0x4040000, 0);
        }
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        pMwork->Cursor_range = 4;
        if (pMwork->Cursor) {
          Sys_heap_free(&Sys_heap, pMwork->pBuf);
          pMwork->pBuf = 0;
          G.Save_cnt--;
          Memcpy(G.Item_work, Card_item_bak, 0x2C);
          G.Equip_no = Card_equip_bak;
          Snd_se_stad(0x4050000, 0);
          pMwork->Cursor = pMwork->Cursor_bak;
          pMwork->Wait_cnt = 20;
          pMwork->Mess_no = 0xC;
          pCtcb->Sub_rtn = 0xC;
        } else {
          Snd_se_stad(0x4060000, 0);
          pMwork->Cursor = pMwork->Cursor_bak;
          pMwork->Wait_cnt = 10;
          pMwork->Access_flg = 1;
          Sys_work.Flg |= SYSF_NO_RESET;
          if (Mc_main_open(pMwork->Port, Card_file_name, 1)) {
            pMwork->Cursor = pMwork->Cursor_bak;
            pMwork->Err_code = 5;
            pCtcb->Sub_rtn = 0x1B;
            Task_sleep(1);
            break;
          }
          pMwork->Mess_no = 0xC;
          pCtcb->Sub_rtn = 0x10;
        }
      } else if (Pad_status[0].Down & PAD_BUTTON_B) {
        Sys_heap_free(&Sys_heap, pMwork->pBuf);
        pMwork->pBuf = 0;
        G.Save_cnt--;
        Memcpy(G.Item_work, Card_item_bak, 0x2C);
        G.Equip_no = Card_equip_bak;
        Snd_se_stad(0x4050000, 0);
        pMwork->Cursor_range = 4;
        pMwork->Cursor = pMwork->Cursor_bak;
        pMwork->Wait_cnt = 20;
        pMwork->Mess_no = 0xC;
        pCtcb->Sub_rtn = 0xC;
      }
      Task_sleep(1);
      break;
    case 21:
      if (Mc_pull_ck(pMwork->Port)) {
        pMwork->Cursor = pMwork->Cursor_bak;
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
        if (pMwork->Cursor) {
          pMwork->Cursor--;
          Snd_se_stad(0x4040000, 0);
        }
      } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
        if (pMwork->Cursor < pMwork->Cursor_range) {
          pMwork->Cursor++;
          Snd_se_stad(0x4040000, 0);
        }
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        pMwork->Cursor_range = 4;
        if (pMwork->Cursor) {
          Snd_se_stad(0x4050000, 0);
          pMwork->Wait_cnt = 20;
          pMwork->Mess_no = 0xE;
          pCtcb->Sub_rtn = 7;
        } else {
          Snd_se_stad(0x4060000, 0);
          pMwork->Wait_cnt = 10;
          if (pMwork->File_type) {
            sprintf(Name, Card_name_fmt, Card_name_a, pMwork->Cursor_bak + pMwork->Scrl_ofs);
          } else {
            sprintf(Name, Card_name_fmt, Card_name_base, pMwork->Cursor_bak + pMwork->Scrl_ofs);
          }
          if (Mc_delete(pMwork->Port, Name)) {
            pMwork->Cursor = pMwork->Cursor_bak;
            pMwork->Err_code = 1;
            pCtcb->Sub_rtn = 0x1C;
            Task_sleep(1);
            break;
          }
          pMwork->Slot_flg[pMwork->Cursor_bak + pMwork->Scrl_ofs] = 0x80;
          pMwork->Mess_no = 0xE;
          pCtcb->Sub_rtn = 7;
        }
        pMwork->Cursor = pMwork->Cursor_bak;
      } else if (Pad_status[0].Down & PAD_BUTTON_B) {
        Snd_se_stad(0x4050000, 0);
        pMwork->Cursor_range = 4;
        pMwork->Cursor = pMwork->Cursor_bak;
        pMwork->Wait_cnt = 20;
        pMwork->Mess_no = 0xE;
        pCtcb->Sub_rtn = 7;
      }
      Task_sleep(1);
      break;
    case 22:
      if (Mc_pull_ck(pMwork->Port)) {
        pCtcb->Sub_rtn = 1;
        Task_sleep(1);
        break;
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        Snd_se_stad(0x4060000, 0);
        pMwork->Wait_cnt = 20;
        pMwork->Mess_no = 0x10;
        pMwork->Cursor = 0;
        pMwork->Cursor_range = 1;
        pCtcb->Sub_rtn = 0x17;
      }
      Task_sleep(1);
      break;
    case 23:
      if (Mc_pull_ck(pMwork->Port)) {
        pCtcb->Sub_rtn = 1;
        Task_sleep(1);
        break;
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
        if (pMwork->Cursor) {
          pMwork->Cursor--;
          Snd_se_stad(0x4040000, 0);
        }
      } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
        if (pMwork->Cursor < pMwork->Cursor_range) {
          pMwork->Cursor++;
          Snd_se_stad(0x4040000, 0);
        }
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        if (pMwork->Cursor) {
          Snd_se_stad(0x4050000, 0);
          Mc_unmount(pMwork->Port);
          pCtcb->Sub_rtn = 1;
        } else {
          Snd_se_stad(0x4060000, 0);
          pMwork->Mess_no = 0x11;
          pCtcb->Sub_rtn = 0x18;
        }
      } else if (Pad_status[0].Down & PAD_BUTTON_B) {
        Snd_se_stad(0x4050000, 0);
        Mc_unmount(pMwork->Port);
        pCtcb->Sub_rtn = 1;
      }
      Task_sleep(1);
      break;
    case 24:
      if (Mc_pull_ck(pMwork->Port)) {
        pCtcb->Sub_rtn = 1;
        Task_sleep(1);
        break;
      }
      Sys_work.Flg |= SYSF_NO_RESET;
      Ret = Mc_main_format(pMwork->Port);
      if (Ret) {
        Sys_work.Flg &= ~SYSF_NO_RESET;
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 0;
        Card_format_err = 2;
        pCtcb->Sub_rtn = 0x1D;
      } else {
        Mc_unmount(pMwork->Port);
        pMwork->Mess_no = 6;
        pMwork->unk4 = 30;
        pMwork->Retry_flg = 0;
        pCtcb->Sub_rtn = 3;
      }
      Sys_work.Flg &= ~SYSF_NO_RESET;
      Task_sleep(1);
      break;
    case 25:
      if (Mc_main_probe_ck(pMwork->Port)) {
        pCtcb->Sub_rtn = 1;
        Task_sleep(1);
        break;
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        Snd_se_stad(0x4060000, 0);
        pMwork->Wait_cnt = 20;
        pMwork->Mess_no = 0x10;
        pMwork->Cursor = 0;
        pMwork->Cursor_range = 1;
        pCtcb->Sub_rtn = 0x17;
      }
      Task_sleep(1);
      break;
    case 26:
      if (Mc_pull_ck(pMwork->Port)) {
        pMwork->Mess_no = 0x19;
        pMwork->Err_code = 4;
        pCtcb->Sub_rtn = 0x1D;
        Task_sleep(1);
        break;
      }
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
        if (pMwork->Cursor) {
          pMwork->Cursor--;
          Snd_se_stad(0x4040000, 0);
        }
      } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
        if (pMwork->Cursor < pMwork->Cursor_range) {
          pMwork->Cursor++;
          Snd_se_stad(0x4040000, 0);
        }
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        Snd_se_stad(0x4060000, 0);
        pMwork->Wait_cnt = 10;
        pMwork->File_type = pMwork->Cursor;
        pMwork->Mess_no = 6;
        pCtcb->Sub_rtn = 4;
      } else if (Pad_status[0].Down & PAD_BUTTON_B) {
        Mc_unmount(pMwork->Port);
        Snd_se_stad(0x4050000, 0);
        pCtcb->Sub_rtn = 1;
      }
      Task_sleep(1);
      break;
    case 29:
      Mc_main_check(pMwork->Port);
      Mc_unmount(pMwork->Port);
      pCtcb->Sub_rtn = 0x1E;
    case 30:
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (pMwork->Err_code == 4) {
        if (!Mc_main_probe(pMwork->Port)) {
          pMwork->Mess_no = 6;
          pMwork->unk4 = 30;
          pMwork->Wait_cnt = 10;
          pMwork->Retry_flg = 0;
          pCtcb->Sub_rtn = 3;
          Task_sleep(1);
          break;
        }
      } else if (Mc_main_probe_ck(pMwork->Port)) {
        pCtcb->Sub_rtn = 1;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Down & (PAD_BUTTON_B | PAD_BUTTON_A)) {
        if (Card_format_err) {
          Card_format_err = 2;
        }
        Snd_se_stad(0x4040000, 0);
        pCtcb->Sub_rtn = 1;
      }
      Task_sleep(1);
      break;
    case 27:
      G.Save_cnt--;
      Memcpy(G.Item_work, Card_item_bak, 0x2C);
      G.Equip_no = Card_equip_bak;
      pMwork->Rtn_bak = 12;
      if (pMwork->pBuf) {
        Sys_heap_free(&Sys_heap, pMwork->pBuf);
        pMwork->pBuf = 0;
      }
      Sys_work.Flg &= ~SYSF_NO_RESET;
      pMwork->Mess_no = 0x1B;
      Mc_main_check(pMwork->Port);
      pMwork->Access_flg = 0;
      pCtcb->Sub_rtn = 0x1F;
      Task_sleep(1);
      break;
    case 28:
      pMwork->Rtn_bak = 7;
      if (pMwork->pBuf) {
        Sys_heap_free(&Sys_heap, pMwork->pBuf);
        pMwork->pBuf = 0;
      }
      Sys_work.Flg &= ~SYSF_NO_RESET;
      pMwork->Mess_no = 0x1B;
      Mc_main_check(pMwork->Port);
      pMwork->Access_flg = 0;
      pCtcb->Sub_rtn = 0x1F;
      Task_sleep(1);
      break;
    case 31:
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (pMwork->Err_code == 4) {
        if (!Mc_main_probe(pMwork->Port)) {
          pMwork->Cursor = pMwork->Cursor_bak;
          pMwork->Mess_no = 6;
          pMwork->unk4 = 30;
          pMwork->Wait_cnt = 10;
          pMwork->Retry_flg = 0;
          pCtcb->Sub_rtn = 3;
          Task_sleep(1);
          break;
        }
      } else if (Mc_main_probe_ck(pMwork->Port)) {
        pMwork->Cursor = pMwork->Cursor_bak;
        pCtcb->Sub_rtn = 1;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Down & (PAD_BUTTON_B | PAD_BUTTON_A)) {
        Snd_se_stad(0x4040000, 0);
        pMwork->Mess_no = 8;
        pMwork->Wait_cnt = 10;
        pCtcb->Sub_rtn = pMwork->Rtn_bak;
        pMwork->Cursor = pMwork->Cursor_bak;
      }
      Task_sleep(1);
      break;
    case 33:
      if (pMwork->Wait_cnt) {
        pMwork->Wait_cnt--;
        Task_sleep(1);
        break;
      }
      if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
        if (pMwork->Cursor) {
          pMwork->Cursor--;
          Snd_se_stad(0x4040000, 0);
        }
      } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
        if (pMwork->Cursor < pMwork->Cursor_range) {
          pMwork->Cursor++;
          Snd_se_stad(0x4040000, 0);
        }
      }
      if (Pad_status[0].Down & PAD_BUTTON_A) {
        if (pMwork->Cursor) {
          Snd_se_stad(0x4050000, 0);
          pCtcb->Sub_rtn = 1;
        } else {
          Snd_se_stad(0x4060000, 0);
          pCtcb->Sub_rtn = 0x24;
        }
      } else if (Pad_status[0].Down & PAD_BUTTON_B) {
        Snd_se_stad(0x4050000, 0);
        pCtcb->Sub_rtn = 1;
      }
      Task_sleep(1);
      break;
    case 36:
      Card_format_err = 0;
      Cardaccess_exit(pMwork->Mode);
      Rumble_clear();
      pCtcb->Sub_rtn++;
      Task_sleep(1);
      break;
    case 37:
      if (!Fade_status(0)) {
        Task_sleep(1);
      }
      break;
  }
  Card_mess_disp(pMwork->Mess_no, pMwork->Mode, pMwork->Cursor, pMwork->Err_code);
}

/* Card check work, allocated from the heap while Card_boot_ck runs. */
typedef struct CHK_WORK {
  long Rtn;               /* 0x00 */
  uchar pad4[4];          /* 0x04 */
  short Stat[4];          /* 0x08 */
  uchar pad10[8];         /* 0x10 */
  long Size[4];           /* 0x18 */
  uchar pad28[0x10];      /* 0x28 */
} CHK_WORK;

void Cardaccess_init(uchar Mode);
void Cardaccess_exit(ulong Mode);
void Card_mess_disp(ulong a, ulong b, ulong c, ulong d);

void Card_boot_ck(void) {
  CHK_WORK *pW;
  long i;
  long Flg;
  long Ret;
  long Mode;

  if (Card_boot_st == 0) {
    Card_boot_st = 1;
    pW = Sys_heap_alloc(&Sys_heap, sizeof(CHK_WORK));
    for (i = 0; i < 4; i++) {
      pW->Stat[i] = -1;
    }
    for (i = 0; i < 4; i++) {
      pW->Size[i] = 0;
    }
    pW->Rtn = 0;
    Sys_work.Flg |= SYSF_NO_RESET;
    Mode = 0;
    while (pW) {
      Moji_init();
      Sys_work.Frame_rest = 0;
      Sys_frame_wait(0);
      if (!(Sys_work.Flg & (SYSF_NO_RESET | SYSF_BUSY)) && (Sys_work.Flg & SYSF_RESET) && pW->Rtn < 36) {
        Sys_work.Flg &= ~(SYSF_RESET | SYSF_RESET_DOWN);
        Mc_unmount_all();
        pW->Rtn = 1;
      }
      Pad_status_read();
      switch (pW->Rtn) {
        case 0:
          Cardaccess_init(0x11);
          G.Save_cursor = 0;
          pW->Rtn++;
        case 1:
          if (Card_format_err == 2) {
            Card_format_err = 1;
          } else {
            Card_format_err = 0;
          }
          pMwork->Port = 0;
          pMwork->Mess_no = Mode;
          pMwork->Retry_flg = 0;
          pMwork->Wait_cnt = 10;
          pMwork->unk4 = 30;
          while (--pMwork->unk4 > 0) {
            if (Mc_main_probe(0) == 0) {
              break;
            }
            VIWaitForRetrace();
          }
          if (Mc_insert_ck(0)) {
            pW->Stat[0] = 4;
          } else {
            pW->Stat[0] = -1;
          }
          pMwork->unk4 = 30;
          while (--pMwork->unk4 > 0) {
            if (Mc_main_probe(1) == 0) {
              break;
            }
            VIWaitForRetrace();
          }
          if (Mc_insert_ck(1)) {
            pW->Stat[1] = 4;
          } else {
            pW->Stat[1] = -1;
          }
          pW->Rtn++;
        case 2:
          pMwork->Cursor = 0;
          pMwork->Mess_no = Mode;
          pW->Rtn++;
        case 3:
          if (Mc_insert_ck(pMwork->Port)) {
            pW->Stat[pMwork->Port] = 4;
            pW->Rtn = 29;
            break;
          }
          if ((Ret = Mc_main_mount(pMwork->Port)) != 0) {
            Mc_main_check(pMwork->Port);
            if (pMwork->Retry_flg == 0) {
              pMwork->Retry_flg = 1;
              break;
            }
            pMwork->Retry_flg = 0;
            pW->Rtn = 29;
            switch (Ret) {
              case 0x2E:
                if (Card_format_err) {
                  pW->Stat[pMwork->Port] = 0xB;
                } else if (Mc_broken_ck(pMwork->Port)) {
                  pW->Stat[pMwork->Port] = 0x9B;
                } else {
                  pW->Stat[pMwork->Port] = 9;
                }
                break;
              case 0x44:
                pW->Stat[pMwork->Port] = 0xCB;
                break;
              case 0x45:
                pW->Stat[pMwork->Port] = 0xD;
                break;
              case 0x46:
              case 0x48:
                pW->Stat[pMwork->Port] = 0xB;
                break;
              default:
                pW->Stat[pMwork->Port] = 1;
                break;
            }
            break;
          }
          if (Mc_main_check(pMwork->Port)) {
            pW->Stat[pMwork->Port] = 1;
            pW->Rtn = 29;
            break;
          }
          pW->Rtn++;
        case 4:
          Flg = 0;
          pMwork->File_no = 0;
          for (i = 0; i < 127; i++) {
            do {
              Ret = CARDGetStatus(pMwork->Port, i, pMwork->Stat);
            } while (Ret == -1);
            if (Ret == 0) {
              if (strstr(pMwork->Stat->fileName, Card_name_base)) {
                Flg |= 1;
                pMwork->File_no++;
              }
              if (strstr(pMwork->Stat->fileName, Card_name_a)) {
                Flg |= 0x10;
                pMwork->File_no++;
              }
            }
          }
          if (pMwork->File_no && (Flg & 0x11) == 0x11) {
            pW->Stat[pMwork->Port] = -1;
            pW->Rtn = 34;
            break;
          }
          pW->Stat[pMwork->Port] = 1;
          pW->Rtn = 5;
          break;
        case 5:
          if (Mc_free_space(pMwork->Port, &pW->Size[pMwork->Port * 2], &pW->Size[pMwork->Port * 2 + 1])) {
            pW->Stat[pMwork->Port] = 1;
            pW->Rtn = 29;
            break;
          }
          if (pW->Size[pMwork->Port * 2] && pW->Size[pMwork->Port * 2 + 1]) {
            pW->Rtn = 36;
            break;
          }
          pW->Stat[pMwork->Port] = 2;
          pW->Rtn = 29;
          break;
        case 22:
          for (i = 0; i < 2; i++) {
            if (pW->Stat[i] == 4) {
              if (Mc_main_probe(i) == 0) {
                pW->Rtn = 1;
                break;
              }
            } else if (Mc_main_probe_ck(i)) {
              pW->Rtn = 1;
              break;
            }
          }
          if (pMwork->Wait_cnt) {
            pMwork->Wait_cnt--;
            break;
          }
          if (Pad_status[0].Down & PAD_BUTTON_A) {
            Snd_se_stad(0x4060000, 0);
            pMwork->Wait_cnt = 20;
            pMwork->Mess_no = 0x10;
            pMwork->Cursor = 0;
            pMwork->Cursor_range = 1;
            pW->Rtn = 23;
          }
          break;
        case 23:
          for (i = 0; i < 2; i++) {
            if (pW->Stat[i] == 4) {
              if (Mc_main_probe(i) == 0) {
                pW->Rtn = 1;
                break;
              }
            } else if (Mc_main_probe_ck(i)) {
              pW->Rtn = 1;
              break;
            }
          }
          if (pMwork->Wait_cnt) {
            pMwork->Wait_cnt--;
            break;
          }
          if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
            if (pMwork->Cursor) {
              pMwork->Cursor--;
              Snd_se_stad(0x4040000, 0);
            }
          } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
            if ((uchar)pMwork->Cursor < pMwork->Cursor_range) {
              pMwork->Cursor++;
              Snd_se_stad(0x4040000, 0);
            }
          }
          if (Pad_status[0].Down & PAD_BUTTON_A) {
            if (pMwork->Cursor) {
              Snd_se_stad(0x4050000, 0);
              Mc_unmount(pMwork->Port);
              pMwork->Mess_no = 0x17;
              pMwork->Cursor = 0;
              pMwork->Cursor_range = 1;
              pMwork->Wait_cnt = 20;
              pW->Rtn = 32;
            } else {
              Snd_se_stad(0x4060000, 0);
              pMwork->Mess_no = 0x11;
              pW->Rtn = 24;
            }
          } else if (Pad_status[0].Down & PAD_BUTTON_B) {
            Snd_se_stad(0x4050000, 0);
            Mc_unmount(pMwork->Port);
            pMwork->Mess_no = 0x17;
            pMwork->Cursor = 0;
            pMwork->Cursor_range = 1;
            pMwork->Wait_cnt = 20;
            pW->Rtn = 32;
          }
          break;
        case 24:
          if (Mc_pull_ck(pMwork->Port)) {
            pW->Rtn = 1;
            break;
          }
          Sys_work.Flg |= SYSF_NO_RESET;
          if ((Ret = Mc_main_format(pMwork->Port)) != 0) {
            Mc_main_check(pMwork->Port);
            Mc_unmount(pMwork->Port);
            Sys_work.Flg &= ~SYSF_NO_RESET;
            pMwork->Mess_no = 0x19;
            pMwork->Err_code = 0;
            Card_format_err = 2;
            pW->Stat[pMwork->Port] = 0;
            pW->Rtn = 30;
          } else {
            Mc_unmount(pMwork->Port);
            pW->Rtn = 1;
          }
          Sys_work.Flg &= ~SYSF_NO_RESET;
          break;
        case 25:
          for (i = 0; i < 2; i++) {
            if (pW->Stat[i] == 4) {
              if (Mc_main_probe(i) == 0) {
                pW->Rtn = 1;
                break;
              }
            } else if (Mc_main_probe_ck(i)) {
              pW->Rtn = 1;
              break;
            }
          }
          if (pMwork->Wait_cnt) {
            pMwork->Wait_cnt--;
            break;
          }
          if (Pad_status[0].Down & PAD_BUTTON_A) {
            Snd_se_stad(0x4060000, 0);
            pMwork->Wait_cnt = 20;
            pMwork->Mess_no = 0x10;
            pMwork->Cursor = 0;
            pMwork->Cursor_range = 1;
            pW->Rtn = 23;
          }
          break;
        case 29:
          Mc_main_check(pMwork->Port);
          if (pMwork->Port == 0) {
            pMwork->Port++;
            pMwork->Retry_flg = 0;
            pW->Rtn = 2;
            break;
          }
          Mode = 6;
          pMwork->Mess_no = 0x19;
          if (pW->Stat[0] == pW->Stat[1]) {
            pMwork->Port = 0;
            pMwork->Err_code = pW->Stat[0];
            Mc_unmount(1);
          } else if (pW->Stat[0] == 4) {
            pMwork->Port = 1;
            pMwork->Err_code = pW->Stat[1];
            Mc_unmount(0);
          } else {
            pMwork->Port = 0;
            pMwork->Err_code = pW->Stat[0];
            Mc_unmount(1);
          }
          if (pMwork->Err_code == 0xCB) {
            pMwork->Mess_no = 0x1C;
            pW->Rtn = 25;
            break;
          }
          if (pMwork->Err_code == 9) {
            pW->Rtn = 22;
            break;
          }
          if (pMwork->Err_code == 0x9B) {
            pMwork->Mess_no = 0x1C;
            pW->Rtn = 22;
            break;
          }
          Mc_unmount(pMwork->Port);
          pW->Rtn++;
        case 30:
          for (i = 0; i < 2; i++) {
            if (pW->Stat[i] == 4) {
              if (Mc_main_probe(i) == 0) {
                pW->Rtn = 1;
                break;
              }
            } else if (Mc_main_probe_ck(i)) {
              pW->Rtn = 1;
              break;
            }
          }
          if (pMwork->Wait_cnt) {
            pMwork->Wait_cnt--;
            break;
          }
          if (Pad_status[0].Down & (PAD_BUTTON_B | PAD_BUTTON_A)) {
            Snd_se_stad(0x4040000, 0);
            pMwork->Wait_cnt = 20;
            pMwork->Mess_no = 0x17;
            pMwork->Cursor = 0;
            if (pMwork->Err_code == 2) {
              pMwork->Cursor_range = 2;
            } else {
              pMwork->Cursor_range = 1;
            }
            pW->Rtn = 32;
          }
          break;
        case 32:
          for (i = 0; i < 2; i++) {
            if (pW->Stat[i] == 4) {
              if (Mc_main_probe(i) == 0) {
                pW->Rtn = 1;
                break;
              }
            } else if (Mc_main_probe_ck(i)) {
              pW->Rtn = 1;
              break;
            }
          }
          if (pMwork->Wait_cnt) {
            pMwork->Wait_cnt--;
            break;
          }
          if (Pad_status[0].Trg & (PAD_STICK_UP | PAD_BUTTON_UP)) {
            if (pMwork->Cursor) {
              pMwork->Cursor--;
              Snd_se_stad(0x4040000, 0);
            }
          } else if (Pad_status[0].Trg & (PAD_STICK_DOWN | PAD_BUTTON_DOWN)) {
            if ((uchar)pMwork->Cursor < pMwork->Cursor_range) {
              pMwork->Cursor++;
              Snd_se_stad(0x4040000, 0);
            }
          }
          if (Pad_status[0].Down & PAD_BUTTON_A) {
            switch (pMwork->Cursor) {
              default:
                Snd_se_stad(0x4060000, 0);
                pW->Rtn = 36;
                break;
              case 1:
                if (Card_format_err) {
                  Card_format_err = 2;
                }
                Snd_se_stad(0x4050000, 0);
                pW->Rtn = 1;
                break;
              case 2:
                Sys_render(0);
                Sys_render(0);
                GXFlush();
                OSResetSystem(1, 0, 1);
                break;
            }
          } else if (Pad_status[0].Down & PAD_BUTTON_B) {
            if (Card_format_err) {
              Card_format_err = 2;
            }
            Snd_se_stad(0x4050000, 0);
            pW->Rtn = 1;
          }
          break;
        case 35:
          for (i = 0; i < 2; i++) {
            if (pW->Stat[i] == 4) {
              if (Mc_main_probe(i) == 0) {
                pW->Rtn = 1;
                break;
              }
            } else if (Mc_main_probe_ck(i)) {
              pW->Rtn = 1;
              break;
            }
          }
          if (pMwork->Wait_cnt) {
            pMwork->Wait_cnt--;
            break;
          }
          if (Pad_status[0].Down & (PAD_BUTTON_B | PAD_BUTTON_A)) {
            pW->Rtn = 36;
          }
          break;
        case 34:
          if (Mc_free_space(pMwork->Port, &pW->Size[pMwork->Port * 2], &pW->Size[pMwork->Port * 2 + 1])) {
            Mc_unmount(pMwork->Port);
            Mode = 6;
            pMwork->Mess_no = 0x19;
            pMwork->Err_code = 1;
            pW->Rtn = 30;
            break;
          }
          if (!pW->Size[pMwork->Port * 2] || !pW->Size[pMwork->Port * 2 + 1]) {
            Mc_unmount(pMwork->Port);
            pMwork->Wait_cnt = 10;
            pMwork->Mess_no = 0x1C;
            pMwork->Err_code = 0xFE;
            pW->Rtn = 35;
            break;
          }
          pW->Rtn = 36;
        case 36:
          Card_format_err = 0;
          Cardaccess_exit(pMwork->Mode);
          pW->Rtn++;
          break;
        case 37:
          if (pW) {
            Sys_heap_free(&Sys_heap, pW);
            pW = 0;
            pW = 0;
          }
          break;
      }
      Card_mess_disp(pMwork->Mess_no, pMwork->Mode, pMwork->Cursor, pMwork->Err_code);
      Moji_trans_main();
      Sys_render(0);
    }
    Moji_init();
    Sys_work.Flg &= ~SYSF_NO_RESET;
  }
}

#define MW(o, t) (*(t *)((uchar *)pMwork + (o)))

void Cardaccess_init(uchar Mode) {
  MWORK *p;

  p = pMwork;
  Mc_init(1);
  memset(p, 0, sizeof(MWORK));
  p->Mode = Mode & 0xF;
  if (!(Mode & 0x10)) {
    Fade_set(0x101, 0, 7, 3);
    Fade_adjust(1, 0, 0, 0);
    Fade_set(0x102, 0, 7, 3);
    Fade_adjust(2, 0, 0, 0);
    Fade_set(0x103, 0, 7, 1);
    Fade_adjust(3, 0, 0, 0);
    Main.Vloop = 0;
    if (Adt_load("common/datu/type00.adt", BG_ADR, 4) == 0) {
      Load_error("mem_card.c", 3295);
      return;
    }
    if (Tera_tex_load(0xBB, BG_ADR, 1, 0) == 0) {
      DEBUG_MES("Texture load error\n");
    }
    Bg_tex_mode = 0;
    Bg_set_mode(0, 0);
    Fade_set(0x200, -0x1800, 7, 1);
    Task_sleep(1);
  } else {
    Main.Vloop = 0;
  }
  p->Bg_kido = 0;
  p->Fade3_x = 9;
  p->Fade3_w = 0x130;
  p->Fade3_y = 0x32;
  p->Fade3_h = 0x6A;
  p->Win_kido = 0;
  p->Fade1_x = p->Fade2_x = Card_mes_center(71, 1) + 1;
  p->Fade1_y = 0x3C;
  p->Fade2_y = 0x88;
  p->Fade1_w = p->Fade2_w = 0xE6;
  p->Fade1_h = p->Fade2_h = 0x2A;
  p->Scrl_ofs = 0;
  p->Scrl_cnt = 0;
  p->Scrl_disp = 0;
  p->Pad_stop = 0;
  p->unk26C4 = 0;
  p->Title_ofs = 0;
  p->Title_dir = 1;
  p->Type_sel_flg = 1;
  if (Mode == 0 || (G.System_flg & SYS_EX)) {
    p->Type_sel_flg = 0;
  }
  p->File_type = 0;
  if ((G.System_flg & SYS_EX) || (G.System_flg & SYS_ARRANGE)) {
    p->File_type = 1;
  }
  if (!(Mode & 0x10)) {
    Task_sleep(2);
  }
  HSD_PadLibData.Repeat_start = 12;
  HSD_PadLibData.Repeat_interval = 4;
}

void Cardaccess_exit(ulong Mode) {
  Mc_unmount(pMwork->Port);
  if (pMwork->pBuf) {
    Sys_heap_free(&Sys_heap, pMwork->pBuf);
    pMwork->pBuf = 0;
  }
  Sys_work.Flg &= ~SYSF_NO_RESET;
  Main.Vloop = 2;
  Fade_set(0x200, 0x1800, 7, 1);
  pMwork->Mess_no = 0;
  HSD_PadLibData.Repeat_start = 15;
  HSD_PadLibData.Repeat_interval = 2;
}

void Card_str_num(char *pStr, long Arg, long *pNum) {
  long Num;
  long i;
  uchar c;
  long Hex;

  Hex = Arg >> 16;
  Arg &= 0xFFFF;
  Num = 0;
  for (i = 0; i < Arg; i++) {
    c = pStr[i];
    if (Hex) {
      if (i) {
        Num <<= 4;
      }
      if (c >= 'a') {
        Num += c - '0';
      } else if (c >= 'A') {
        Num += c - '0';
      } else if (c >= '0') {
        Num += c - '0';
      }
    } else {
      if (i) {
        Num *= 10;
      }
      Num += c - '0';
    }
  }
  *pNum = Num;
}

void Card_cursor_disp(ulong x, ulong y);
void Card_cursor_disp2(ulong x, ulong y);
void Card_title_disp();
long Tera_fill_set(short a, short b, float x, float y, float z, short d, short e, short f, float g, uchar r,
                 uchar gg, uchar bb, uchar aa);

#define MESC(n) (MES(n))
#define SFLG(p) (*(ulong *)((p) + 0x214))
#define SPID(p) ((p)[0x20A])

void Card_mess_disp(ulong Mes, ulong Flg, ulong Cur, ulong Err) {
  static uchar Num_pos[16] = {4, 6, 4, 6, 4, 6, 4, 6, 4, 6, 0, 5, 0, 0, 3, 0};
  uchar Mess[72];
  long Dummy;
  MWORK *pMw;
  ulong Up;
  ulong Up2;
  ulong Err2;
  ulong i;
  ulong No;
  uchar *pS;
  uchar Len;
  ulong Color;
  uchar Done;
  uchar *q;

  Dummy = 0;
  pMw = pMwork;
  Up = Up2 = 0;
  Err2 = (Err >> 4) & 0xF;
  Err &= 0xF;
  pMwork->Cdisp[0]++;
  switch (Mes) {
    case 1:
      Mess_print(Card_mes_center(15, 1), 0x60, MESC(14), 0x4002);
      Mess_print(Card_mes_center(15, 1), 0x78, MESC(15), 0x4002);
      Card_cursor_disp(Card_mes_center(15, 1) - 16, Cur * 24 + 0x60);
      break;
    case 2:
      if (!Flg) {
        Mess_print(Card_mes_center(5, 1), 0x40, MESC(5), 0x4002);
        Mess_print(Card_mes_center(3, 1), 0x90, MESC(0), 0x4002);
      } else {
        Mess_print(Card_mes_center(6, 1), 0x40, MESC(6), 0x4002);
        Mess_print(Card_mes_center(3, 1), 0x90, MESC(1), 0x4002);
      }
      if (pMwork->Probe_flg & 1) {
        Mess_print(Card_mes_center(3, 1), 0x60, MESC(2), 0x4402);
      } else {
        Mess_print(Card_mes_center(3, 1), 0x60, MESC(2), 0x4002);
      }
      if (pMwork->Probe_flg & 0x10) {
        Mess_print(Card_mes_center(3, 1), 0x78, MESC(3), 0x4402);
      } else {
        Mess_print(Card_mes_center(3, 1), 0x78, MESC(3), 0x4002);
      }
      Card_cursor_disp(Card_mes_center(3, 1) - 16, Cur * 24 + 0x60);
      break;
    case 3:
      Mess_print(Card_mes_center(71, 1) - 7, 0x2C, MESC(68), 0x4002);
      Mess_print(Card_mes_center(71, 1) + 7, 0x40, MESC(70), 0x4002);
      Mess_print(Card_mes_center(71, 1) + 7, 0x54, MESC(71), 0x4002);
      Mess_print(Card_mes_center(71, 1) - 7, 0x78, MESC(69), 0x4002);
      Mess_print(Card_mes_center(71, 1) + 7, 0x8C, MESC(72), 0x4002);
      Mess_print(Card_mes_center(71, 1) + 7, 0xA0, MESC(73), 0x4002);
      Up2 = 1;
      if (Main.Vloop) {
        if ((pMwork->Cdisp[0] >> 4) & 1) {
          if (Cur) {
            Print14(Card_mes_center(71, 1) - 0x15, 0x78, 0, 2, "&", 0);
          } else {
            Print14(Card_mes_center(71, 1) - 0x15, 0x2C, 0, 2, "&", 0);
          }
        }
      } else {
        if ((pMwork->Cdisp[0] >> 5) & 1) {
          if (Cur) {
            Print14(Card_mes_center(71, 1) - 0x15, 0x78, 0, 2, "&", 0);
          } else {
            Print14(Card_mes_center(71, 1) - 0x15, 0x2C, 0, 2, "&", 0);
          }
        }
      }
      break;
    case 6:
      Mess_print(Card_mes_center(7, 1), 0xB2, MESC(7), 0x4002);
      Mess_print(Card_mes_center(77, 1), 0xC2, MESC(77), 0x4002);
      Mess_print(Card_mes_center(89, 1), 0xD2, MESC(89), 0x4002);
      break;
    case 24:
      Mess_print(Card_mes_center(92, 1), 0xA2, MESC(92), 0x4012);
      Mess_print(Card_mes_center(15, 1), 0xB2, MESC(15), 0x4012);
      Mess_print(0x8B, 0xC2, MESC(9), 0x4002);
      Mess_print(0x8B, 0xD2, MESC(10), 0x4002);
      Card_cursor_disp(0x7B, Cur * 16 + 0xC2);
      Print14(6, pMw->Cursor_bak * 20 + 0x38, 3, 2, "&", 0);
      goto File_sel;
    case 7:
      Mess_print(Card_mes_center(8, 1), 0xB2, MESC(8), 0x4012);
      Mess_print(0x8B, 0xC4, MESC(9), 0x4002);
      Mess_print(0x8B, 0xD6, MESC(10), 0x4002);
      Card_cursor_disp(0x7B, Cur * 18 + 0xC4);
      Print14(6, pMw->Cursor_bak * 20 + 0x38, 3, 2, "&", 0);
    case 8:
    case 9:
    case 10:
    case 11:
    case 12:
    case 13:
    case 14:
    case 15:
    case 18:
    case 19:
    case 27:
    File_sel:
      if (Mes == 27) {
        if (Err > 10) {
          switch (Err) {
            case 11:
              Mess_print(Card_mes_center(101, 1), 0xA4, MESC(101), 0x4012);
              Mess_print(Card_mes_center(102, 1), 0xB4, MESC(102), 0x4012);
              Mess_print(Card_mes_center(113, 1), 0xC4, MESC(113), 0x4012);
              Mess_print(Card_mes_center(114, 1), 0xD4, MESC(114), 0x4012);
              break;
            case 13:
              Mess_print(Card_mes_center(93, 1), 0xC4, MESC(93), 0x4012);
              Mess_print(Card_mes_center(83, 1), 0xD4, MESC(83), 0x4012);
              break;
            default:
              Mess_print(Card_mes_center(Err + 80, 1), 0xC4, MESC(Err + 80), 0x4012);
              break;
          }
        } else {
          switch (Err) {
            default:
              Mess_print(Card_mes_center(Err + 20, 1), 0xC4, MESC(Err + 20), 0x4012);
              break;
            case 7:
            case 8:
            case 9:
              Mess_print(Card_mes_center(Err + 20, 1), 0xC4, MESC(Err + 20), 0x4012);
              Mess_print(Card_mes_center(Err + 72, 1), 0xD4, MESC(Err + 72), 0x4012);
              break;
          }
        }
      }
      Card_title_disp(Flg);
      for (i = 0; i < (pMw->Scrl_cnt != 0) + 5; i++) {
        Color = 0;
        Color = Color;
        if (Mes == 19) {
          No = pMw->Scrl_ofs - 1; No = i + No;
        } else {
          No = i + pMw->Scrl_ofs;
        }
        if (No < 9) {
          Mess[0] = 0;
        } else {
          Mess[0] = (No + 1) / 10 + 12;
        }
        Mess[1] = (No + 1) % 10 + 12;
        Mess[2] = 0xFE;
        Mess_print(15, pMw->Scrl_cnt + 0x38 + i * 20, Mess, 0x4002);
        Mess[0] = 1;
        Mess[1] = 0xFE;
        Mess_print(38, pMw->Scrl_cnt + 0x38 + i * 20, Mess, 2);
        if (pMw->Slot_flg[No] < 15) {
          pS = pMwork->Ent[No].Data;
          Len = 0;
          if (SFLG(pS) & 0x40000000) {
            if (SPID(pS) & 1) {
              Memcpy(Mess, MES(34), 14);
              Color = 2;
            } else {
              Memcpy(Mess, MES(33), 14);
              Color = 4;
            }
          } else if (SPID(pS) & 1) {
            Memcpy(Mess, MES(32), 14);
            Color = 2;
          } else {
            Memcpy(Mess, MES(31), 14);
            Color = 4;
          }
          if (SFLG(pS) & 0x4000000) {
            Color = 0;
          }
          if (SFLG(pS) & 0x4000) {
            if (SPID(pS) == 0) {
              Memcpy(Mess, MES(37), 14);
            } else {
              Memcpy(Mess, MES(38), 14);
            }
            if (SPID(pS) == 11) {
              Memcpy(Mess, MES(40), 14);
            }
            if (SPID(pS) == 14) {
              Memcpy(Mess, MES(39), 14);
            }
            if (SPID(pS) == 16) {
              Memcpy(Mess, MES(41), 14);
            } else {
              Mess[Num_pos[SPID(pS)]] += *(ushort *)(pS + 0x212);
            }
            Color = 1;
          }
          if (SPID(pS) == 12) {
            Memcpy(Mess, MES(35), 14);
            Color = 3;
          }
          if (SPID(pS) == 13) {
            Memcpy(Mess, MES(36), 14);
            Color = 0;
          }
          for (q = Mess, Len = 0; *q != 0xFE; Len++, q++) {
          }
          Memcpy(Mess + Len, MES(42), 4);
          Mess[Len + 1] += *(ushort *)(pS + 0x220) / 10;
          Mess[Len + 2] += *(ushort *)(pS + 0x220) % 10;
          Memcpy(&Mess[Len + 4], MES(pS[0x20B] + 43), 24);
          if (Mes == 13 && i == Cur) {
            Done = 0;
            if (pMw->Input_wait == 1 && Mess[pMw->Cursor_x + 1] == 0xFE) {
              Done = 1;
            }
            if (pMw->Cursor_x >= 0) {
              if (Mess[pMw->Cursor_x] == 0xEE || Mess[pMw->Cursor_x] == 0xEF || Mess[pMw->Cursor_x] == 0xF0) {
                pMw->Cursor_x++;
              }
              if (Cursor_x_old != pMw->Cursor_x) {
                if (Mess[pMw->Cursor_x]) {
                  Snd_se_stad(0x2220000, 0);
                } else {
                  Snd_se_stad(0x2240000, 0);
                  pMw->Input_wait = 20;
                }
              }
              Mess[pMw->Cursor_x + 1] = 0xFE;
            } else {
              Mess[0] = 0xFE;
            }
            if (pMw->Cursor_x >= Len) {
              Mess_print(Card_mes_width(34) + 50, pMw->Scrl_cnt + 0x38 + i * 20, Mess + Len, 0x4002);
            }
            if (Done) {
              pMw->Cursor_x = -2;
            }
          } else {
            Mess_print(Card_mes_width(34) + 50, pMw->Scrl_cnt + 0x38 + i * 20, Mess + Len, 0x4002);
          }
          Mess[Len] = 0xFE;
          Mess[Len + 1] = 0;
        } else if (pMw->Slot_flg[No] & 0x20) {
          Memcpy(Mess, MES(41), 5);
        } else {
          if (pMw->Total_size == 0x1E000) {
            Color = 3;
          }
          Memcpy(Mess, MES(17), 15);
        }
        Mess_print(50, pMw->Scrl_cnt + 0x38 + i * 20, Mess, Color << 4 | 2 | 0x4000);
      }
      if (!pMw->Port) {
        Mess_print(Card_mes_center(2, 1), 0x14, MESC(2), 0x4002);
      } else {
        Mess_print(Card_mes_center(3, 1), 0x14, MESC(3), 0x4002);
      }
      if (Mes != 7 && Mes != 24 && Mes != 27 && Mes != 13) {
        Card_cursor_disp(6, Cur * 20 + 0x38);
      }
      if (Mes == 27 && (Err == 2 || Err == 3 || Err == 7 || Err == 8)) {
        Print14(6, pMw->Cursor_bak * 20 + 0x38, 3, 2, "&", 0);
      }
      Up = 1;
      if (pMwork->Access_flg) {
        if (!Flg) {
          Mess_print(Card_mes_center(75, 1), 0xB2, MESC(75), 0x4022);
        } else {
          Mess_print(Card_mes_center(74, 1), 0xB2, MESC(74), 0x4022);
        }
        Mess_print(Card_mes_center(77, 1), 0xC2, MESC(77), 0x4022);
        Mess_print(Card_mes_center(89, 1), 0xD2, MESC(89), 0x4022);
      }
      if (Mes == 13) {
        break;
      }
      if (pMw->Scrl_cnt) {
        Tera_fill_set(5, 10, 322.0f, 86.0f, 11.0f, 0x260, 0x1C, 0, 1.0f, 0, 0, 0, 1);
        Tera_fill_set(5, 10, 322.0f, 326.0f, 11.0f, 0x260, 0x1C, 0, 1.0f, 0, 0, 0, 1);
      }
      Mess[0] = 0xFE;
      Mess[1] = 0xFE;
      pMw->Scrl_disp++;
      if (!Main.Vloop) {
        if (pMw->Scrl_disp > 63) {
          pMw->Scrl_disp = 0;
        }
        if (pMw->Scrl_disp < 32) {
          i = 1;
        } else {
          i = 0;
        }
      } else {
        if (pMw->Scrl_disp > 31) {
          pMw->Scrl_disp = 0;
        }
        if (pMw->Scrl_disp < 16) {
          i = 1;
        } else {
          i = 0;
        }
      }
      if (i) {
        if (pMw->Scrl_ofs) {
          Mess[0] = 0x9C;
          Mess_print(0x99, 0x24, Mess, 0x802);
        }
        if (pMw->Scrl_ofs < 10) {
          Mess[0] = 0xB;
          Mess_print(0x99, 0x9C, Mess, 0x802);
        }
      }
      break;
    case 16:
      if (!pMw->Port) {
        Mess_print(Card_mes_center(2, 1), 0x14, MESC(2), 0x4002);
      } else {
        Mess_print(Card_mes_center(3, 1), 0x14, MESC(3), 0x4002);
      }
      Mess_print(Card_mes_center(29, 1), 0x30, MESC(29), 0x4012);
      Mess_print(Card_mes_center(81, 1), 0x40, MESC(81), 0x4012);
      Mess_print(Card_mes_center(13, 1), 0x60, MESC(12), 0x4002);
      Mess_print(Card_mes_center(13, 1), 0x78, MESC(13), 0x4002);
      Card_cursor_disp(Card_mes_center(13, 1) - 16, Cur * 24 + 0x60);
      Card_title_disp(Flg);
      break;
    case 17:
      if (!pMwork->Port) {
        Mess_print(Card_mes_center(2, 1), 0x14, MESC(2), 0x4002);
      } else {
        Mess_print(Card_mes_center(3, 1), 0x14, MESC(3), 0x4002);
      }
      Mess_print(Card_mes_center(76, 1), 0x60, MESC(76), 0x4012);
      Mess_print(Card_mes_center(77, 1), 0x70, MESC(77), 0x4012);
      Mess_print(Card_mes_center(89, 1), 0x80, MESC(89), 0x4012);
      break;
    case 22:
      Mess_print(Card_mes_center(18, 1), 0x40, MESC(18), 0x4012);
      Mess_print(Card_mes_center(18, 1), 0x54, MESC(19), 0x4012);
      Mess_print(Card_mes_center(10, 1), 0x74, MESC(9), 0x4002);
      Mess_print(Card_mes_center(10, 1), 0x8C, MESC(10), 0x4002);
      Card_cursor_disp(Card_mes_center(10, 1) - 16, Cur * 24 + 0x74);
      break;
    case 23:
      Mess_print(Card_mes_center(98, 1), 0x60, MESC(98), 0x4012);
      if (pMwork->Cursor_range == 1) {
        Mess_print(0x8B, 0x88, MESC(9), 0x4002);
        Mess_print(0x8B, 0x9A, MESC(10), 0x4002);
        Card_cursor_disp(0x7B, Cur * 18 + 0x88);
      } else {
        Mess_print(Card_mes_center(9, 1), 0x88, MESC(9), 0x4002);
        Mess_print(Card_mes_center(9, 1), 0x9A, MESC(10), 0x4002);
        Mess_print(Card_mes_center(100, 1), 0xAC, MESC(100), 0x4002);
        switch (Cur) {
          default:
            Card_cursor_disp(Card_mes_center(9, 1) - 16, Cur * 18 + 0x88);
            break;
          case 1:
            Card_cursor_disp(Card_mes_center(9, 1) - 16, Cur * 18 + 0x88);
            break;
          case 2:
            Card_cursor_disp(Card_mes_center(100, 1) - 16, Cur * 18 + 0x88);
            break;
        }
      }
      break;
    case 25:
      if (!pMwork->Port) {
        Mess_print(Card_mes_center(2, 1), 0x14, MESC(2), 0x4002);
      } else {
        Mess_print(Card_mes_center(3, 1), 0x14, MESC(3), 0x4002);
      }
      if (Err != 4) {
        Card_title_disp(Flg);
      }
      if (Err > 10) {
        switch (Err) {
          case 11:
            Mess_print(Card_mes_center(101, 1), 0x50, MESC(101), 0x4012);
            Mess_print(Card_mes_center(102, 1), 0x60, MESC(102), 0x4012);
            Mess_print(Card_mes_center(113, 1), 0x70, MESC(113), 0x4012);
            Mess_print(Card_mes_center(114, 1), 0x80, MESC(114), 0x4012);
            break;
          case 13:
            Mess_print(Card_mes_center(93, 1), 0x60, MESC(93), 0x4012);
            Mess_print(Card_mes_center(83, 1), 0x70, MESC(83), 0x4012);
            break;
          default:
            Mess_print(Card_mes_center(Err + 80, 1), 0x60, MESC(Err + 80), 0x4012);
            break;
        }
      } else {
        switch (Err) {
          case 0:
            Mess_print(Card_mes_center(20, 1), 0x50, MESC(20), 0x4012);
            Mess_print(Card_mes_center(101, 1), 0x60, MESC(101), 0x4012);
            Mess_print(Card_mes_center(102, 1), 0x70, MESC(102), 0x4012);
            break;
          case 2:
            Mess_print(Card_mes_center(22, 1), 0x40, MESC(22), 0x4012);
            Mess_print(Card_mes_center(78, 1), 0x50, MESC(78), 0x4012);
            Mess_print(Card_mes_center(103, 1), 0x60, MESC(103), 0x4012);
            Mess_print(Card_mes_center(104, 1), 0x70, MESC(104), 0x4012);
            Mess_print(Card_mes_center(105, 1), 0x80, MESC(105), 0x4012);
            Mess_print(Card_mes_center(106, 1), 0x90, MESC(106), 0x4012);
            break;
          case 7:
          case 8:
          case 9:
            Mess_print(Card_mes_center(Err + 20, 1), 0x60, MESC(Err + 20), 0x4012);
            Mess_print(Card_mes_center(Err + 72, 1), 0x70, MESC(Err + 72), 0x4012);
            break;
          default:
            Mess_print(Card_mes_center(Err + 20, 1), 0x60, MESC(Err + 20), 0x4012);
            break;
        }
      }
      Card_cursor_disp2(0x99, 0xB0);
      break;
    case 26:
      if (Err != 4) {
        Card_title_disp(Flg);
      }
      if (Err > 10) {
        Mess_print(Card_mes_center(Err + 80, 1), 0x60, MESC(Err + 80), 0x4012);
      } else {
        Mess_print(Card_mes_center(Err + 20, 1), 0x60, MESC(Err + 20), 0x4012);
      }
      Card_cursor_disp2(0x99, 0xB0);
      break;
    case 28:
      if (!pMwork->Port) {
        Mess_print(Card_mes_center(2, 1), 0x14, MESC(2), 0x4002);
      } else {
        Mess_print(Card_mes_center(3, 1), 0x14, MESC(3), 0x4002);
      }
      if (Err != 4) {
        Card_title_disp(Flg);
      }
      if (Err == 11 && Err2 == 9) {
        Mess_print(Card_mes_center(107, 1), 0x60, MESC(107), 0x4012);
        Mess_print(Card_mes_center(108, 1), 0x70, MESC(108), 0x4012);
      } else if (Err == 14) {
        if (Err2 == 2) {
          Mess_print(Card_mes_center(22, 1), 0x40, MESC(22), 0x4012);
          Mess_print(Card_mes_center(78, 1), 0x50, MESC(78), 0x4012);
          Mess_print(Card_mes_center(103, 1), 0x60, MESC(103), 0x4012);
          Mess_print(Card_mes_center(104, 1), 0x70, MESC(104), 0x4012);
          Mess_print(Card_mes_center(113, 1), 0x80, MESC(113), 0x4012);
          Mess_print(Card_mes_center(114, 1), 0x90, MESC(114), 0x4012);
        } else {
          Mess_print(Card_mes_center(94, 1), 0x40, MESC(94), 0x4012);
          Mess_print(Card_mes_center(95, 1), 0x50, MESC(95), 0x4012);
          Mess_print(Card_mes_center(96, 1), 0x60, MESC(96), 0x4012);
          Mess_print(Card_mes_center(109, 1), 0x70, MESC(109), 0x4012);
          Mess_print(Card_mes_center(110, 1), 0x80, MESC(110), 0x4012);
          Mess_print(Card_mes_center(97, 1), 0x90, MESC(97), 0x4012);
        }
      } else if (Err == 11 && Err2 == 12) {
        Mess_print(Card_mes_center(111, 1), 0x60, MESC(111), 0x4012);
        Mess_print(Card_mes_center(112, 1), 0x70, MESC(112), 0x4012);
      } else {
        if (Err > 10) {
          Mess_print(Card_mes_center(Err + 80, 1), 0x60, MESC(Err + 80), 0x4012);
        } else {
          Mess_print(Card_mes_center(Err + 20, 1), 0x60, MESC(Err + 20), 0x4012);
        }
        if (Err2 > 10) {
          Mess_print(Card_mes_center(Err2 + 80, 1), 0x70, MESC(Err2 + 80), 0x4012);
        } else {
          Mess_print(Card_mes_center(Err2 + 20, 1), 0x70, MESC(Err2 + 20), 0x4012);
        }
        if (Err2 == 9) {
          Mess_print(Card_mes_center(81, 1), 0x80, MESC(81), 0x4012);
        }
      }
      Card_cursor_disp2(0x99, 0xB0);
      break;
  }
  if (Up) {
    pMw->Bg_kido += 3;
    if (pMw->Bg_kido > 30) {
      pMw->Bg_kido = 30;
    }
  } else {
    pMw->Bg_kido = 0;
  }
  if (Up2) {
    pMw->Win_kido += 3;
    if (pMw->Win_kido > 30) {
      pMw->Win_kido = 30;
    }
  } else {
    pMw->Win_kido = 0;
  }
  Cursor_x_old = pMw->Cursor_x;
  Fade_adjust(1, pMw->Win_kido << 7, 0, (RECT8 *)&pMw->Fade1_x);
  Fade_adjust(2, pMw->Win_kido << 7, 0, (RECT8 *)&pMw->Fade2_x);
  Fade_adjust(3, pMw->Bg_kido << 7, 0, (RECT8 *)&pMw->Fade3_x);
}

void Card_cursor_disp(ulong x, ulong y) {
  if (Main.Vloop) {
    if (!((pMwork->Cdisp[0] >> 4) & 1)) {
      Print14(x, y, 0, 2, "&", 0);
    }
  } else {
    if (!((pMwork->Cdisp[0] >> 5) & 1)) {
      Print14(x, y, 0, 2, "&", 0);
    }
  }
}

void Card_cursor_disp2(ulong x, ulong y) {
  uchar s[2];

  s[0] = 0xFE;
  s[1] = 0xFE;
  if (Main.Vloop) {
    if ((pMwork->Cdisp[0] >> 4) & 1) {
      Print14(x, y, 0, 2, "/", 0);
    }
  } else {
    if ((pMwork->Cdisp[0] >> 5) & 1) {
      Print14(x, y, 0, 2, "/", 0);
    }
  }
}

void Card_mess_make(char *pMess, void *pData, uchar Cursor) {
  char *p;
  char *pTitle;
  uchar *pCom;
  GLOBAL *pG;

  p = *&pMess;
  pTitle = p;
  pCom = (uchar *)p + 0x20;
  pG = &G;
  Cursor++;
  memset(pTitle, 0, 0x20);
  memset(pCom, 0, 0x20);
  Memcpy(pTitle, "RESIDENT EVIL2  ", 0x10);
  if (G.System_flg & SYS_EX) {
    if (pG->Pl_id & 1) {
      Memcpy(pCom, "00.Claire0/00/", 14);
    } else {
      Memcpy(pCom, "00.Leon0/00/", 14);
    }
    if (pG->Pl_id == 11) {
      Memcpy(pCom, "00.Chris0/00/", 14);
    }
    if (pG->Pl_id == 14) {
      Memcpy(pCom, "00.Ada0/00/", 14);
    }
    if (pG->Pl_id == 16) {
      Memcpy(pCom, "00.?\?\?/00/", 14);
    } else {
      pCom[(uchar)((uchar *)strstr((char *)pCom, "0/") - pCom)] += pG->Ex_level;
    }
  } else if (pG->Pl_id != 12 && pG->Pl_id != 13) {
    if (pG->Status_bak & 0x40000000) {
      if (pG->Pl_id & 1) {
        Memcpy(pCom, "00.ClaireB/00/", 14);
      } else {
        Memcpy(pCom, "00.LeonB/00/", 14);
      }
    } else if (pG->Pl_id & 1) {
      Memcpy(pCom, "00.ClaireA/00/", 14);
    } else {
      Memcpy(pCom, "00.LeonA/00/", 14);
    }
  } else if (pG->Pl_id == 12) {
    Memcpy(pCom, "00.Hunk/00/", 14);
  } else {
    Memcpy(pCom, "00.Tofu/00/", 14);
  }
  Memcpy(&pCom[(uchar)((uchar *)strstr((char *)pCom, "/00/") - pCom) + 4], Save_area_tbl[pG->Save_area], 0x10);
  if (Cursor > 9) {
    pCom[0] += Cursor / 10;
    pCom[1] += Cursor % 10;
  } else {
    Memcpy(pCom, pCom + 1, 0x1F);
    pCom[0] += Cursor % 10;
  }
  pCom[(uchar)((uchar *)strchr((char *)pCom, '/') - pCom) + 1] += pG->Save_cnt / 10;
  pCom[(uchar)((uchar *)strchr((char *)pCom, '/') - pCom) + 2] += pG->Save_cnt % 10;
  Memcpy(pTitle + 0x10, "    Normal    ", 14);
  if (pG->Status_bak & 0x4000000) {
    Memcpy(pTitle + 0x10, "     Easy     ", 14);
  }
  if (pG->Status_bak & 0x20000000) {
    Memcpy(pTitle + 0x10, "    Rookie    ", 14);
  }
  if (pG->Status_bak & 0x4000) {
    Memcpy(pTitle + 0x10, "  Ex.Battle   ", 14);
  }
}

void Save_push(void) {
  GLOBAL *pG;

  pG = &G;
  pG->Pl_id = pG->Player_Id;
  pG->Pl_pos_x = pG->Player_M.t[0];
  pG->Pl_pos_y = pG->Player_M.t[1];
  pG->Pl_pos_z = pG->Player_M.t[2];
  *(short *)pG->Pl_dir = pG->Player_Cdir_y;
  if (G.System_flg & SYS_ENDING) {
    pG->Game_play_time = 0;
  } else {
    pG->Game_play_time = Play_time_ctr(1);
  }
  pG->Equip_id = St.Equip_item_id;
  pG->Equip_no = St.Equip_item_no;
  if (G.System_flg & SYS_EX) {
    G.Status_flg |= STAT_EX;
    pG->Ex_level_bak = pG->Ex_level;
    Memcpy(pG->Result_rec_bk, &pG->Ex_work[4], 0x3C);
  }
  if (G.System_flg & SYS_EASY) {
    G.Status_flg |= STAT_ROOKIE;
  }
  if (G.System_flg & SYS_ARRANGE) {
    G.Status_flg |= STAT_ARRANGE;
  }
  if (G.System_flg & SYS_US) {
    G.Status_flg |= STAT_US;
  }
  pG->Status_bak = pG->Status_flg;
  pG->Pl_life = pG->Player_Life;
  pG->Pl_poison_down = pG->Player_Poison_down;
  pG->Pl_poison_timer = pG->Player_Poison_timer;
  if (Snd_out_mode == 1) {
    G.Sound_mode |= SOUND_STEREO;
  } else {
    G.Sound_mode &= ~SOUND_STEREO;
  }
  pG->Vol_Se = Volume_Se;
  pG->Vol_Bgm = Volume_Bgm;
  pG->Stereo = pG->Sound_mode;
  pG->Key_idx = Main.Key_idx;
}

void Load_pop(void) {
  GLOBAL *pG;

  pG = &G;
  DEBUG_PRINT("load flg %x\n", pG->Status_bak);
  pG->Status_flg = pG->Status_bak;
  if (G.Status_flg & STAT_ROOKIE) {
    G.System_flg |= SYS_EASY;
  }
  if (G.Status_flg & STAT_ARRANGE) {
    G.System_flg |= SYS_ARRANGE;
  }
  if (G.Status_flg & STAT_US) {
    G.System_flg |= SYS_US;
  }
  pG->Next_cut_no = pG->Cut_no;
  St.Equip_item_id = pG->Equip_id;
  St.Equip_item_no = pG->Equip_no;
  pG->Player_Life = pG->Pl_life;
  pG->Player_Poison_down = pG->Pl_poison_down;
  pG->Player_Poison_timer = pG->Pl_poison_timer;
  Volume_Se = pG->Vol_Se;
  Volume_Bgm = pG->Vol_Bgm;
  pG->Sound_mode = pG->Stereo;
  Main.Key_idx = pG->Key_idx;
  if (!OSGetSoundMode()) {
    G.Sound_mode |= SOUND_STEREO;
    Snd_out_mode = 1;
  } else {
    G.Sound_mode &= ~SOUND_STEREO;
    Snd_out_mode = 2;
  }
  Snd_sys_stereo(pG->Sound_mode & SOUND_STEREO);
}

void Card_title_disp(void) {
  MWORK *p;

  p = pMwork;
  if (Card_boot_st >= 2) {
    p->Title_ofs += p->Title_dir;
    if (p->Title_ofs == 15 || p->Title_ofs == 0) {
      p->Title_dir *= -1;
    }
    if (p->File_type) {
      Mess_print(22, (p->Title_ofs >> 3) + 36, MES(67), 0x44802);
    } else {
      Mess_print(22, (p->Title_ofs >> 3) + 36, MES(66), 0x44802);
    }
  }
}
