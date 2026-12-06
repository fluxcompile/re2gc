#ifndef STATUS_H
#define STATUS_H

#include "re2.h"

/* Status screen: its work, the item and file tables and the maps. */

/* A model of the file screen. */
typedef struct MD_WORK {
  ulong Attribute;          /* 0x00 */
  ulong pTmd;               /* 0x04 */
  ulong pPacket;            /* 0x08 */
  ulong pTmd2;              /* 0x0C */
  ulong pPacket2;           /* 0x10 */
  MATRIX M;                 /* 0x14 */
  short Old_x;              /* 0x34 */
  short Old_y;              /* 0x36 */
  short Old_z;              /* 0x38 */
  uchar pad3A[0xA];         /* 0x3A */
  MATRIX Workm;             /* 0x44 */
  SVECTOR Cdir;             /* 0x64 */
  ulong Poly_rgb;           /* 0x6C */
  MATRIX *pSuper;           /* 0x70 */
} MD_WORK;

/* Status screen work (St). */
typedef struct STATUS {
  uchar Main_rtn;           /* 0x00 */
  uchar Sub_rtn0;           /* 0x01 */
  uchar Sub_rtn1;           /* 0x02 */
  uchar Sub_rtn2;           /* 0x03 */
  uchar Sub_rtn3;           /* 0x04 */
  uchar Sub_rtn4;           /* 0x05 */
  uchar Sub_rtn5;           /* 0x06 */
  uchar Sub_rtn6;           /* 0x07 */
  uchar Equip_item_no;      /* 0x08 */
  uchar Equip_item_no_old;  /* 0x09 */
  uchar Equip_item_id;      /* 0x0A */
  uchar Equip_item_id_old;  /* 0x0B */
  uchar Icursol_main;       /* 0x0C */
  uchar Icursol_sub;        /* 0x0D */
  uchar Mcursol0;           /* 0x0E */
  uchar Mcursol1;           /* 0x0F */
  uchar St_type;            /* 0x10 */
  char F_sel_book;          /* 0x11 */
  char F_sel_file;          /* 0x12 */
  uchar F_page_no;          /* 0x13 */
  uchar Itembox_tpage;      /* 0x14 */
  uchar Fread_char;         /* 0x15 */
  uchar Exit_flg;           /* 0x16 */
  uchar Same_id_work_no;    /* 0x17 */
  uchar Using_item_no;      /* 0x18 */
  uchar File_flg;           /* 0x19 */
  uchar Map_no;             /* 0x1A */
  uchar Pl_chenge_flg;      /* 0x1B */
  char Add_cp_x0;           /* 0x1C */
  char Add_cp_y0;           /* 0x1D */
  char X0;                  /* 0x1E */
  char Y0;                  /* 0x1F */
  char Add_cp_x1;           /* 0x20 */
  char Add_cp_y1;           /* 0x21 */
  char X1;                  /* 0x22 */
  char Y1;                  /* 0x23 */
  uchar Ibox_sel;           /* 0x24 */
  char Ibox_moxe;           /* 0x25 */
  uchar Mixed_id;           /* 0x26 */
  uchar Mixed_pix_no;       /* 0x27 */
  uchar blink_timer0;       /* 0x28 */
  uchar blink_sw0;          /* 0x29 */
  uchar blink_timer1;       /* 0x2A */
  uchar blink_sw1;          /* 0x2B */
  short Machinegun_trg;     /* 0x2C */
  short Goffset_add;        /* 0x2E */
  short F_move_x;           /* 0x30 */
  short F_move_y;           /* 0x32 */
  short Itemlist_pos_x;     /* 0x34 */
  short Itemlist_pos_y;     /* 0x36 */
  short Message_pos_x;      /* 0x38 */
  short Message_pos_y;      /* 0x3A */
  short Status_pos_x;       /* 0x3C */
  short Status_pos_y;       /* 0x3E */
  short Sub_pos_x;          /* 0x40 */
  short Sub_pos_y;          /* 0x42 */
  short Menu0_pos_x;        /* 0x44 */
  short Menu0_pos_y;        /* 0x46 */
  short Menu1_pos_x;        /* 0x48 */
  short Menu1_pos_y;        /* 0x4A */
  short Frame_pos_x;        /* 0x4C */
  short Frame_pos_y;        /* 0x4E */
  short Ibox_pos_x;         /* 0x50 */
  short Ibox_pos_y;         /* 0x52 */
  short Map_pos_x;          /* 0x54 */
  short Map_pos_y;          /* 0x56 */
  short Map_offset_x;       /* 0x58 */
  short Map_offset_y;       /* 0x5A */
  short File_pos_x;         /* 0x5C */
  short File_pos_y;         /* 0x5E */
  short Ecg_x;              /* 0x60 */
  char Recover_type;        /* 0x62 */
  char Ecg_rtn;             /* 0x63 */
  short Heal_x;             /* 0x64 */
  short Cure_y;             /* 0x66 */
  MD_WORK Fmodel[30];       /* 0x68 */
  ushort Add_life;          /* 0xE00 */
  uchar Map_view_no;        /* 0xE02 */
  uchar Equip_set_flg;      /* 0xE03 */
  uchar Equip_set_no;       /* 0xE04 */
  uchar Equip_set_id;       /* 0xE05 */
  uchar padE06[2];          /* 0xE06 */
} STATUS;

/* Item table (Item_data_tbl). */
typedef struct ITEM_MIX_DATA {
  uchar Object_item_id;     /* 0x0 */
  uchar Mix_type;           /* 0x1 */
  uchar Result_item;        /* 0x2 */
  uchar Mixed_pix_no;       /* 0x3 */
} ITEM_MIX_DATA;

typedef struct ITEM_DATA {
  uchar Item_max;          /* 0x0 */
  uchar Item_attribute;    /* 0x1 */
  uchar Item_num_col;      /* 0x2 */
  uchar Item_mix_num;      /* 0x3 */
  ITEM_MIX_DATA *Item_mix_data; /* 0x4 */
} ITEM_DATA;

/* Files (File_data). */
typedef struct FILE_DATA {
  ushort Page_max;          /* 0x0 */
  ushort Back_h;            /* 0x2 */
} FILE_DATA;

/* Map screen (Map_info). */
typedef struct MAP_DATA {
  uchar U;                  /* 0x0 */
  uchar V;                  /* 0x1 */
  uchar W;                  /* 0x2 */
  uchar H;                  /* 0x3 */
  short C_pos_x;            /* 0x4 */
  short C_pos_y;            /* 0x6 */
  short B_pos_x;            /* 0x8 */
  short B_pos_y;            /* 0xA */
  uchar Map_flg;            /* 0xC */
  uchar Change_flag;        /* 0xD */
  uchar Pl0_flg;            /* 0xE */
  uchar Pl1_flg;            /* 0xF */
} MAP_DATA;

typedef struct MAP_STAGE_INFO {
  MAP_DATA *pMap_data;      /* 0x0 */
  uchar Room_num;           /* 0x4 */
  uchar Map;                /* 0x5 */
  ushort File_no;           /* 0x6 */
} MAP_STAGE_INFO;

extern STATUS St;

extern uchar bk_cut;
extern ulong D_status_13528;
extern short f_x;
extern short f_y;
extern FILE_DATA File_data[25];
extern ITEM_DATA Item_data_tbl[129];
extern MAP_STAGE_INFO Map_info[20];
extern uchar timer;
extern short xx;
extern short yy;

/* st_sub00.c */
void St_init00(void);
void St_main00(void);
ulong Check_map_no(ulong stage, ulong room);
void St_init03(void);
void St_main03(void);
void St_init_map_view(void);
void St_main_map_view(void);

/* st_sub01.c */
void St_init01(void);
void St_main01(void);

/* st_sub02.c */
void St_init02(void);
void St_main02(void);
long St_item_tim_load(ulong Id, void *pBuf);

/* st_sub04.c */
void St_init_disp_num(void);
void St_disp_num(void);
void St_init_disp_cursol0(void);
void St_disp_cursol0(ulong type);
void St_init_disp_cursol1(void);
void St_disp_cursol1(ulong type);
void St_init_disp_face(void);
void St_disp_face(void);
void St_init_disp_message(void);
void St_disp_message(void);
void St_init_disp_frame(ulong type);
void St_disp_frame(ulong type);
void St_init_disp_menu0(void);
void St_disp_menu0(void);
void St_init_disp_menu1(ulong ctype, ulong wtype);
void St_disp_menu1(ulong wtype);
void St_init_disp_itemlist(void);
void St_disp_itemlist(void);
void St_init_disp_equip(void);
void St_disp_equip(void);
void St_init_disp_wall(void);
void St_disp_wall(void);
void St_init_disp_ECG(void);
void St_disp_ECG();
void St_init_disp_itp(ulong type);
void St_disp_itp(ulong type);
void St_init_disp_filesel(void);
void St_disp_filesel(void);
void St_init_disp_file(void);
void St_disp_file(void);
void ST_Om_trans(void);

/* status.c */
void St_reset(void);
void Status(void);
void St_fade_out_set(void);
void St_fade_out_wait(void);
void St_chenge_pl(ulong pl_id);
ulong St_file_add(ulong Id);
void St_room_set(void);
void St_disp_name(long x, long y, ulong at, ulong id);
void Set_iwork(ulong no, ulong id, ulong num, ulong size);
void Set_iwork_num(ulong no, ulong num);
ulong Check_pl_life(void);
ulong Check_item_space(ulong id);
ulong Check_item_mix(void);
long Search_item(ulong type);
long Search_item_id(ulong id);
void Sort_item(void);
void Shift_item(ulong type);
void Set_item(ulong id, ulong num, ulong *adr);
ulong Tama_ck_i(ulong id);
ulong Tama_decrease_i(ulong id, ulong flag);
uchar Tama_reload_ck(void);
void Tama_reload(void);
void Check_cursol_distance(ulong type);

#endif
