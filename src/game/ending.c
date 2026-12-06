#include "re2.h"
#include "byteorder.h"
#include "debug_print.h"
#include "gc_misc.h"
#include "libgte.h"
#include "main.h"
#include "mem_card.h"
#include "moji.h"
#include "movie.h"
#include "pad.h"
#include "screens.h"
#include "sound.h"
#include "spl.h"
#include "spr.h"
#include "status.h"
#include "sub.h"
#include "system.h"
#include "tera.h"

/* Ending: staff roll, results, the unlock screens and the message screen. */

/* Ending_flg */
#define ENDF_FADE_IN 0x1
#define ENDF_FADE_OUT 0x2
#define ENDF_FADE_EXIT 0x4
#define ENDF_FADE_MAIN 0x8
#define ENDF_GET_SMG 0x10
#define ENDF_GET_ROCKET 0x20
#define ENDF_GET_GATLING 0x40
#define ENDF_NEW_WEAPON 0x80
#define ENDF_UNLOCK_HUNK 0x100
#define ENDF_UNLOCK_TOFU 0x200
#define ENDF_NO_SPECIAL_KEY 0x400
#define ENDF_BG_ON 0x800
#define ENDF_ENT_SHOW 0x1000
#define ENDF_ENT_CLEAR 0x2000
#define ENDF_UNLOCK_EX 0x10000

extern ushort *pRoom_bgm;
extern uchar D_main_7E8D;

void Ending_init(void);
void Ending_exit(void);
void Ending_fade_in(void);
void Ending_fade_out(void);
void Ending_main(void);
void Ending_ent_disp(void);
void Ending_result_disp(void);
void Ending_ent_set(ulong Mask, uchar Val, uchar Clr);
void Ending_result_set(void);
ulong Ending_item_search(uchar Id);
void Ending_clear_data_set(void);
void Init_tbl_load(void);
void Ending_bg_set(uchar No);
void Ending_fade_adjust(long n, long Kido, ulong Rgb, ulong *pRect);
void Ending_mes_init(void);
void Ending_mes(void);
void Ending_mes_draw(void);
void Ending_mes_ent_set(ulong Mask, uchar Val, uchar Clr);

/* Message strings (character = ASCII - 0x24, 0xfe ends a line). */
/* Mission complete */
uchar Ending_str_mission[] = {
  0x29, 0x45, 0x4f, 0x4f, 0x45, 0x4b, 0x4a, 0x00, 0x3f, 0x4b, 0x49, 0x4c, 0x48, 0x41, 0x50, 0x41,
  0x1a, 0x1a, 0xfe, 0x00,
};
/* Thanks to your efforts, */
uchar Ending_str_thanks[] = {
  0x30, 0x44, 0x3d, 0x4a, 0x47, 0x4f, 0x00, 0x50, 0x4b, 0x00, 0x55, 0x4b, 0x51, 0x4e, 0x00, 0x41,
  0x42, 0x42, 0x4b, 0x4e, 0x50, 0x4f, 0x18, 0xfe, 0x00,
};
/* the hazardous virus */
uchar Ending_str_virus[] = {
  0x50, 0x44, 0x41, 0x00, 0x44, 0x3d, 0x56, 0x3d, 0x4e, 0x40, 0x4b, 0x51, 0x4f, 0x00, 0x52, 0x45,
  0x4e, 0x51, 0x4f, 0xfe, 0x00,
};
/* has been eradicated */
uchar Ending_str_eradicated[] = {
  0x44, 0x3d, 0x4f, 0x00, 0x3e, 0x41, 0x41, 0x4a, 0x00, 0x41, 0x4e, 0x3d, 0x40, 0x45, 0x3f, 0x3d,
  0x50, 0x41, 0x40, 0xfe, 0x00,
};
/* from our world. */
uchar Ending_str_world[] = {
  0x42, 0x4e, 0x4b, 0x49, 0x00, 0x4b, 0x51, 0x4e, 0x00, 0x53, 0x4b, 0x4e, 0x48, 0x40, 0x01, 0xfe,
  0x00,
};
/* All of humanity has */
uchar Ending_str_humanity[] = {
  0x1d, 0x48, 0x48, 0x00, 0x4b, 0x42, 0x00, 0x44, 0x51, 0x49, 0x3d, 0x4a, 0x45, 0x50, 0x55, 0x00,
  0x44, 0x3d, 0x4f, 0xfe, 0x00,
};
/* been saved from */
uchar Ending_str_saved[] = {
  0x3e, 0x41, 0x41, 0x4a, 0x00, 0x4f, 0x3d, 0x52, 0x41, 0x40, 0x00, 0x42, 0x4e, 0x4b, 0x49, 0xfe,
  0x00,
};
/* the terror of this */
uchar Ending_str_terror[] = {
  0x50, 0x44, 0x41, 0x00, 0x50, 0x41, 0x4e, 0x4e, 0x4b, 0x4e, 0x00, 0x4b, 0x42, 0x00, 0x50, 0x44,
  0x45, 0x4f, 0xfe, 0x00,
};
/* Bio Hazard. */
uchar Ending_str_biohazard[] = {
  0x1e, 0x45, 0x4b, 0x00, 0x24, 0x3d, 0x56, 0x3d, 0x4e, 0x40, 0x01, 0xfe, 0x00,
};
/* Stories will be */
uchar Ending_str_stories[] = {
  0x2f, 0x50, 0x4b, 0x4e, 0x45, 0x41, 0x4f, 0x00, 0x53, 0x45, 0x48, 0x48, 0x00, 0x3e, 0x41, 0xfe,
  0x00,
};
/* told for generations to */
uchar Ending_str_told[] = {
  0x50, 0x4b, 0x48, 0x40, 0x00, 0x42, 0x4b, 0x4e, 0x00, 0x43, 0x41, 0x4a, 0x41, 0x4e, 0x3d, 0x50,
  0x45, 0x4b, 0x4a, 0x4f, 0x00, 0x50, 0x4b, 0xfe, 0x00,
};
/* come about your great */
uchar Ending_str_great[] = {
  0x3f, 0x4b, 0x49, 0x41, 0x00, 0x3d, 0x3e, 0x4b, 0x51, 0x50, 0x00, 0x55, 0x4b, 0x51, 0x4e, 0x00,
  0x43, 0x4e, 0x41, 0x3d, 0x50, 0xfe, 0x00,
};
/* achievement */
uchar Ending_str_achievement[] = {
  0x3d, 0x3f, 0x44, 0x45, 0x41, 0x52, 0x41, 0x49, 0x41, 0x4a, 0x50, 0xfe, 0x00,
};
/* of singlehandedly */
uchar Ending_str_singlehanded[] = {
  0x4b, 0x42, 0x00, 0x4f, 0x45, 0x4a, 0x43, 0x48, 0x41, 0x44, 0x3d, 0x4a, 0x40, 0x41, 0x40, 0x48,
  0x55, 0xfe, 0x00,
};
/* overcoming all adversity. */
uchar Ending_str_adversity[] = {
  0x4b, 0x52, 0x41, 0x4e, 0x3f, 0x4b, 0x49, 0x45, 0x4a, 0x43, 0x00, 0x3d, 0x48, 0x48, 0x00, 0x3d,
  0x40, 0x52, 0x41, 0x4e, 0x4f, 0x45, 0x50, 0x55, 0x01, 0xfe, 0x00,
};
/* CONGRATULATIONS */
uchar Ending_str_congratulations[] = {
  0x00, 0x1f, 0x2b, 0x2a, 0x23, 0x2e, 0x1d, 0x30, 0x31, 0x28, 0x1d, 0x30, 0x25, 0x2b, 0x2a, 0x2f,
  0xfe, 0x00,
};
/* HERO */
uchar Ending_str_hero[] = {
  0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x24, 0x21, 0x2e, 0x2b, 0x1a, 0x1a, 0xfe,
  0x00,
};
void (*Ending_main_tbl[4])(void) = { Ending_fade_in, Ending_main, Ending_fade_out, Ending_exit };
uchar Ending_str_blank[2] = { 0xfe, 0x00 };
STAFF_TEX Ending_mes_spr[14] = {
  {12, 0, 0x1f1, 0, 0, 255, 32, 255, 32},
  {12, 0, 0x1f1, 0, 32, 255, 32, 255, 32},
  {12, 0, 0x1f1, 0, 64, 255, 32, 255, 32},
  {12, 0, 0x1f1, 0, 96, 255, 32, 255, 32},
  {12, 0, 0x1f1, 0, 128, 255, 32, 255, 32},
  {12, 0, 0x1f1, 0, 160, 255, 32, 255, 32},
  {14, 0, 0x1f3, 0, 0, 120, 180, 80, 120},
  {14, 0, 0x1f3, 3, 20, 120, 180, 80, 120},
  {14, 0, 0x1f3, 5, 30, 120, 180, 80, 120},
  {14, 0, 0x1f3, 7, 0, 120, 180, 80, 120},
  {14, 0, 0x1f3, 0, 75, 120, 180, 80, 120},
  {14, 0, 0x1f3, 5, 50, 120, 180, 80, 120},
  {14, 0, 0x1f3, 3, 40, 120, 180, 80, 120},
  {14, 0, 0x1f3, 7, 75, 120, 180, 80, 120},
};
STAFF_ITEM Ending_mes_ent[12] = {
  {0, 0, 2, 0, 32, 180},
  {0, 1, 2, 0, 32, 180},
  {0, 0, 2, 1, 32, 180},
  {0, 1, 2, 1, 32, 180},
  {0, 0, 2, 2, 32, 180},
  {0, 1, 2, 2, 32, 180},
  {0, 0, 2, 3, 32, 180},
  {0, 1, 2, 3, 32, 180},
  {0, 0, 2, 4, 32, 180},
  {0, 1, 2, 4, 32, 180},
  {0, 0, 2, 5, 32, 180},
  {0, 1, 2, 5, 32, 180},
};
uchar *Ending_mes_tbl[22] = {
  Ending_str_mission, Ending_str_blank, Ending_str_thanks, Ending_str_virus,
  Ending_str_eradicated, Ending_str_world, Ending_str_blank, Ending_str_humanity,
  Ending_str_saved, Ending_str_terror, Ending_str_biohazard, Ending_str_stories,
  Ending_str_told, Ending_str_great, Ending_str_achievement, Ending_str_singlehanded,
  Ending_str_adversity, Ending_str_blank, Ending_str_blank, Ending_str_congratulations,
  Ending_str_blank, Ending_str_hero,
};
uchar Ending_mes_time[0x12C] = {
  5, 3, 5, 5, 3, 3, 5, 10, 5, 3, 5, 5, 5, 3, 5, 3, 6, 4, 5, 5,
  3, 5, 5, 5, 10, 5, 3, 10, 5, 3, 3, 5, 10, 3, 5, 5, 3, 5, 5, 5,
  4, 5, 5, 3, 10, 5, 3, 5, 3, 5, 5, 3, 3, 5, 10, 5, 3, 5, 3, 5,
  5, 3, 5, 10, 5, 3, 3, 5, 10, 3, 5, 3, 5, 3, 5, 3, 5, 3, 5, 5,
  5, 3, 5, 10, 3, 3, 5, 10, 5, 3, 5, 3, 5, 6, 3, 5, 3, 10, 3, 5,
  10, 5, 3, 5, 3, 5, 3, 5, 5, 10, 5, 3, 5, 5, 3, 3, 5, 10, 5, 3,
  5, 3, 5, 10, 5, 5, 3, 5, 5, 5, 3, 10, 5, 3, 5, 5, 3, 5, 10, 3,
  5, 10, 5, 5, 3, 5, 5, 3, 3, 10, 5, 3, 5, 3, 5, 5, 6, 5, 5, 3,
  5, 3, 3, 5, 10, 5, 3, 5, 3, 10, 5, 3, 5, 3, 5, 5, 10, 5, 3, 5,
  10, 5, 3, 5, 3, 5, 3, 5, 3, 3, 5, 5, 10, 5, 3, 5, 3, 5, 3, 10,
  3, 5, 3, 3, 5, 10, 5, 3, 3, 5, 10, 5, 5, 3, 3, 5, 3, 5, 5, 3,
  3, 5, 3, 5, 3, 5, 5, 3, 5, 10, 5, 3, 5, 5, 5, 3, 5, 3, 5, 5,
  3, 5, 5, 5, 3, 5, 3, 5, 5, 3, 5, 3, 5, 5, 10, 3, 5, 3, 10, 3,
  5, 5, 3, 5, 5, 3, 5, 5, 6, 1, 5, 3, 5, 5, 5, 3, 5, 3, 5, 3,
  5, 3, 3, 5, 5, 1, 1, 1, 1, 1, 1, 1, 1, 1, 5, 3, 5, 3, 4, 3,
};
MOVIE_TEX Ending_font_tbl[62] = {
  {0x15, 0x79c0, 0, 0, 13, 14, 13, 14},
  {0x15, 0x79c0, 15, 0, 13, 14, 13, 14},
  {0x15, 0x79c0, 29, 0, 13, 14, 13, 14},
  {0x15, 0x79c0, 43, 0, 13, 14, 13, 14},
  {0x15, 0x79c0, 58, 0, 11, 14, 11, 14},
  {0x15, 0x79c0, 71, 0, 11, 14, 11, 14},
  {0x15, 0x79c0, 84, 0, 14, 14, 14, 14},
  {0x15, 0x79c0, 113, 32, 12, 14, 12, 14},
  {0x15, 0x79c0, 102, 0, 6, 14, 6, 14},
  {0x15, 0x79c0, 112, 0, 13, 14, 13, 14},
  {0x15, 0x79c0, 127, 0, 11, 14, 11, 14},
  {0x15, 0x79c0, 140, 0, 14, 14, 14, 14},
  {0x15, 0x79c0, 154, 0, 13, 14, 13, 14},
  {0x15, 0x79c0, 168, 0, 14, 14, 14, 14},
  {0x15, 0x79c0, 183, 0, 11, 14, 11, 14},
  {0x15, 0x79c0, 197, 0, 13, 14, 13, 14},
  {0x15, 0x79c0, 212, 0, 10, 14, 10, 14},
  {0x15, 0x79c0, 225, 0, 12, 14, 12, 14},
  {0x15, 0x79c0, 238, 0, 13, 14, 13, 14},
  {0x15, 0x79c0, 0, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 14, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 28, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 42, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 56, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 70, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 84, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 98, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 112, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 126, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 140, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 154, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 168, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 182, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 196, 14, 10, 14, 10, 14},
  {0x15, 0x79c0, 213, 14, 8, 14, 8, 14},
  {0x15, 0x79c0, 224, 14, 14, 14, 14, 14},
  {0x15, 0x79c0, 240, 14, 10, 14, 10, 14},
  {0x15, 0x79c0, 152, 32, 10, 14, 10, 14},
  {0x15, 0x79c0, 241, 32, 8, 14, 8, 14},
  {0x15, 0x79c0, 0, 32, 42, 14, 42, 14},
  {0x15, 0x79c0, 56, 32, 42, 14, 42, 14},
  {0x15, 0x79c0, 0, 32, 56, 14, 56, 14},
  {0x15, 0x79c0, 56, 32, 56, 14, 56, 14},
  {0x14, 0x7980, 0, 0, 254, 48, 254, 48},
  {0x14, 0x7980, 0, 48, 254, 32, 254, 32},
  {0x14, 0x7980, 0, 80, 254, 32, 254, 32},
  {0x14, 0x7980, 0, 112, 254, 32, 254, 32},
  {0x13, 0x7940, 0, 160, 254, 32, 254, 32},
  {0x13, 0x7940, 0, 192, 254, 32, 254, 32},
  {0x13, 0x7940, 0, 224, 254, 31, 254, 31},
  {0x13, 0x7900, 0, 0, 254, 64, 254, 64},
  {0x13, 0x7900, 0, 64, 254, 32, 254, 32},
  {0x13, 0x7900, 0, 96, 254, 32, 254, 32},
  {0x13, 0x7900, 0, 128, 254, 32, 254, 32},
  {0x12, 0x7800, 0, 0, 112, 72, 84, 54},
  {0x12, 0x7840, 0, 72, 112, 72, 84, 54},
  {0x12, 0x7880, 0, 144, 112, 72, 84, 54},
  {0x15, 0, 128, 32, 10, 14, 10, 14},
  {0x15, 0, 140, 32, 14, 14, 14, 14},
  {0x15, 0, 156, 32, 10, 14, 10, 14},
  {0x15, 0, 0, 48, 42, 14, 42, 14},
  {0x15, 0, 42, 48, 56, 14, 56, 14},
};

#pragma cplusplus on
extern "C" {
long Ending_save_flg;
uchar Ending_main_rtn;
uchar Ending_bg_err_flg;
ROOM Ending_room;
uchar D_ending_1E6FC[0x20];
ulong Ending_rtn;
ulong Ending_timer;
ulong Ending_flg;
ulong Ending_ent_mask;
INIT_TBL Ending_work;
ushort Ending_rank;
uchar Ending_time_pt;
uchar Ending_save_pt;
uchar Ending_cure_pt;
ushort Ending_bgm;
uchar Ending_rank_disp;
ulong Ending_rgb_add;
uchar Ending_card_bak;
POLY_FT4 *pEnding_ft4;
POLY_FT4 Ending_ft4[2][200];
uchar Ending_result_str[10];
uchar Ending_hour;
uchar Ending_min;
uchar Ending_sec;
uchar Ending_save_cnt;
uchar Init_tbl_buf[6][0x798];
STAFF_ITEM *pEnding_mes_ent;
long Ending_mes_rtn;
ulong Ending_mes_line;
ulong Ending_mes_ch;
ulong Ending_mes_cnt;
ulong Ending_mes_idx;
short Ending_mes_kido;
short Ending_mes_add;
uchar Ending_mes_page;
uchar Ending_mes_ofs;
ushort Ending_mes_wait;
uchar Ending_mes_buf[0x20];
ulong Ending_mes_i;
uchar D_ending_25940[0x28];
}
#pragma cplusplus off

MOVIE_ITEM Ending_ent[33] = {
  {0x00, 0x00, 0x0A, 0x10, 0x20, 0x5A, 0x00000000},
  {0x00, 0x00, 0x0A, 0x11, 0x20, 0x61, 0x00000000},
  {0x00, 0x20, 0x0A, 0x12, 0x20, 0xB4, 0x00808080},
  {0x00, 0x20, 0x0A, 0x13, 0x20, 0xB4, 0x00808080},
  {0x00, 0x00, 0x0A, 0x07, 0xF0, 0x4C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x08, 0xF0, 0x4C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x09, 0xF0, 0x4C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x0A, 0xF0, 0x4C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x0B, 0xF0, 0x4C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x02, 0xD2, 0x6C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x03, 0xC9, 0x6C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x04, 0xD2, 0x6C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x05, 0xC9, 0x6C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x00, 0x3C, 0x19, 0x00000000},
  {0x00, 0x00, 0x0A, 0x06, 0x1E, 0x4C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x01, 0x1E, 0x6C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x0C, 0x1E, 0x8C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x0D, 0x1E, 0xAC, 0x00000000},
  {0x00, 0x10, 0x0A, 0x1B, 0x1C, 0x50, 0x00000000},
  {0x00, 0x11, 0x0A, 0x1C, 0x7A, 0x50, 0x00000000},
  {0x00, 0x12, 0x0A, 0x1D, 0xD8, 0x50, 0x00000000},
  {0x00, 0x00, 0x0A, 0x15, 0x20, 0x96, 0x00808080},
  {0x00, 0x20, 0x0A, 0x16, 0x20, 0x96, 0x00808080},
  {0x00, 0x00, 0x0A, 0x0E, 0x5C, 0x1E, 0x00808080},
  {0x00, 0x00, 0x0A, 0x0F, 0x47, 0xC8, 0x00808080},
  {0x00, 0x20, 0x0A, 0x14, 0x20, 0xB4, 0x00808080},
  {0x00, 0x20, 0x0A, 0x14, 0x20, 0xB4, 0x00808080},
  {0x00, 0x00, 0x0A, 0x17, 0x20, 0x46, 0x00000000},
  {0x00, 0x00, 0x0A, 0x18, 0x20, 0x64, 0x00000000},
  {0x00, 0x20, 0x0A, 0x19, 0x20, 0xB4, 0x00808080},
  {0x00, 0x20, 0x0A, 0x1A, 0x20, 0xB4, 0x00808080},
  {0x00, 0x00, 0x0A, 0x1E, 0xE0, 0x6C, 0x00000000},
  {0x00, 0x00, 0x0A, 0x1F, 0xD9, 0x6C, 0x00000000},
};

uchar Ending_str_tbl[0xAD] = {
  0x02, 0x0D, 0x0C, 0x06, 0x0F, 0x00, 0x11, 0x12, 0x0A, 0x00, 0x11, 0x08, 0x0D, 0x0C, 0x10, 0x22,
  0x22, 0xFF, 0x02, 0x0A, 0x04, 0x00, 0x0F, 0x26, 0x06, 0x00, 0x0B, 0x04, 0xFF, 0x0A, 0x04, 0x0D,
  0x0C, 0x26, 0x00, 0xFF, 0x02, 0x0A, 0x00, 0x08, 0x0F, 0x04, 0x26, 0x00, 0xFF, 0x0A, 0x04, 0x0D,
  0x0C, 0x26, 0x01, 0xFF, 0x02, 0x0A, 0x00, 0x08, 0x0F, 0x04, 0x26, 0x01, 0xFF, 0x0F, 0x00, 0x0C,
  0x09, 0x08, 0x0C, 0x06, 0xFF, 0x00, 0xFF, 0x01, 0xFF, 0x02, 0xFF, 0x03, 0xFF, 0x04, 0xFF, 0x11,
  0x0D, 0x11, 0x00, 0x0A, 0x26, 0x11, 0x08, 0x0B, 0x04, 0xFF, 0x0C, 0x12, 0x0B, 0x01, 0x04, 0x0F,
  0x26, 0x0D, 0x05, 0x26, 0x10, 0x00, 0x13, 0x04, 0x10, 0xFF, 0x16, 0x0D, 0x12, 0x0F, 0x26, 0x0F,
  0x04, 0x14, 0x00, 0x0F, 0x03, 0xFF, 0x02, 0x07, 0x04, 0x02, 0x09, 0x26, 0x08, 0x11, 0x04, 0x0B,
  0x26, 0x01, 0x0D, 0x15, 0x22, 0x22, 0xFF, 0x2B, 0xFF, 0x2C, 0xFF, 0x2D, 0xFF, 0x2E, 0xFF, 0x2F,
  0xFF, 0x30, 0xFF, 0x31, 0xFF, 0x32, 0xFF, 0x33, 0xFF, 0x34, 0xFF, 0x35, 0xFF, 0x36, 0xFF, 0x37,
  0xFF, 0x38, 0xFF, 0x07, 0x12, 0x0C, 0x09, 0xFF, 0x11, 0x0D, 0x05, 0x12, 0xFF,
};

static inline void Ending_snd_load(void) {
  long Room;
  long Stage;

  Stage = G.Stage_no;
  Room = G.Room_no;
  G.Stage_no = 7;
  G.Room_no = 0;
  Snd_sys_room_set();
  G.Stage_no = Stage;
  G.Room_no = Room;
}

void Ending(void) {
  switch (pCtcb->Routine) {
    default:
      Ending_init();
      pCtcb->Routine = 1;
      if (G.System_flg & SYS_EX) {
    case 1:
        Ending_mes();
        break;
      }
      pCtcb->Routine = 2;
    case 2:
      Ending_main_tbl[Ending_main_rtn]();
      if (pCtcb->Stop) {
        pCtcb->Routine = 3;
        break;
      }
    case 3:
      pCtcb->Routine = 2;
      Ending_ent_disp();
      Task_sleep(1);
  }
}

void Ending_init(void) {
  char Name[] = "common/datu/end00.adt";
  ushort Bgm;
  long i;
  uchar *p;
  ulong Cbuf;

  for (i = 0; i < 33; i++) {
    Ending_ent[i].Flg = 0;
  }
  for (i = 0; (ulong)i < 12; i++) {
    Ending_mes_ent[i].Flg = 0;
  }
  Snd_bgm_fade_ON(180, 24);
  G.Status_flg &= ~STAT_EVENT;
  Bg_set_mode(2, 0);
  Main.Bg_chg_flg = 0;
  Pad_rep_set(0xf01c, 0x308);
  SetGeomScreen(200);
  Camera_fov_set(0, 0x3e);
  Main.Vloop = 0;
  Ending_bg_err_flg = 0;
  G.pFree_work = Free_work_buf + 0x30000 - 0x6000;
  func_B63B4();
  if (!(G.System_flg & SYS_EX)) {
    if (!Adt_load(Name, G.pFree_work, 4)) {
      Load_error("ending.c", 1579);
      return;
    }
    if (!Tera_tex_load(0x12, G.pFree_work, 1, 0x30)) {
      DEBUG_MES("ending texture error\n");
      return;
    }
    if (!Tera_tex_load(0x13, G.pFree_work + 0x10220, 1, 0x60)) {
      DEBUG_MES("ending texture error\n");
      return;
    }
    if (!Tera_tex_load(0x14, G.pFree_work + 0x20440, 1, 0xb0)) {
      DEBUG_MES("ending texture error\n");
      return;
    }
    if (!Tera_tex_load(0x15, G.pFree_work + 0x30660, 1, 0xe0)) {
      DEBUG_MES("ending texture error\n");
      return;
    }
  }
  p = Free_work_buf + 0x30000 - 0x571e;
  *p = 0x7f;
  Ending_room.Reverb_lv = 0;
  Ending_room.pEdt0 = Free_work_buf + 0x30000 - 0x6000;
  Ending_room.pVh0 = Free_work_buf + 0x30000 - 0x5f40;
  Ending_room.pVb0 = Free_work_buf + 0x30000 - 0x5320;
  G.pRoom = &Ending_room;
  Ending_main_rtn = 1;
  if (G.Status_flg & STAT_SURVIVOR) {
    Ending_rtn = 17;
  } else {
    Ending_rtn = 0;
  }
  if (G.System_flg & SYS_EX) {
    G.Ex_work[2] = G.Ex_level;
    G.Result_rec[0] = G.Result_rec_bk[0];
    G.Result_rec[1] = G.Result_rec_bk[1];
    G.Result_rec[2] = G.Result_rec_bk[2];
    G.Result_time[0] = G.Result_time_bk[0];
    G.Result_time[1] = G.Result_time_bk[1];
    G.Result_time[2] = G.Result_time_bk[2];
    G.Ex_work[3] = G.Ex_pl_no;
  }
  Ending_timer = 0;
  Ending_flg = ENDF_ENT_CLEAR;
  Ending_ent_mask = 0;
  Mem_copy(&Ending_work, INIT_TBL_ADR, sizeof(INIT_TBL));
  Ending_rank = 0;
  Ending_time_pt = 0;
  Ending_save_pt = 0;
  Ending_cure_pt = 0;
  Ending_result_set();
  Snd_data_free(0);
  if (G.System_flg & SYS_EX) {
    do {
      Snd_se_call();
      Task_sleep(1);
    } while (Fade_rtn);
    Bgm = Swap16(0xff38);
    pRoom_bgm = &Bgm;
    Seq_ctr[0].Stop = 0;
    Seq_ctr[0].L = 100;
    Seq_ctr[0].R = 100;
    Snd_bgm_main();
    Snd_bgm_ctr(0x1000000);
  }
  Ending_snd_load();
  Cbuf = G.Cbuf_id;
  G.Cbuf_id = 0;
  Fade_adjust(0, -1, 0xffffff, 0);
  Fade_adjust(1, -1, 0xffffff, 0);
  Fade_adjust(2, -1, 0xffffff, 0);
  Fade_adjust(3, -1, 0xffffff, 0);
  G.Cbuf_id = 1;
  Fade_adjust(0, -1, 0xffffff, 0);
  Fade_adjust(1, -1, 0xffffff, 0);
  Fade_adjust(2, -1, 0xffffff, 0);
  Fade_adjust(3, -1, 0xffffff, 0);
  G.Cbuf_id = Cbuf;
}

void Ending_exit(void) {
  ulong i;

  i = 60;
  do {
    i--;
    Bg_set_mode(2, 0);
    Task_sleep(1);
  } while (i != 0);
  Game_state_clr(1);
  Bg_set_mode(2, 0);
  Tera_tex_clr(0x12);
  Tera_tex_clr(0x13);
  Tera_tex_clr(0x14);
  Tera_tex_clr(0x15);
  if (G.System_flg & SYS_EX) {
    G.Ex_work[0] = 1;
  }
  Task_chain(Title);
}

void Ending_fade_in(void) {
  if (Ending_flg & ENDF_FADE_IN) {
    if (Fade_status(0)) {
      Ending_flg ^= ENDF_FADE_IN;
      Ending_main_rtn = 1;
    }
  } else {
    Fade_set(0x200, -0x100, 7, 1);
    Ending_flg |= ENDF_FADE_IN;
    Ending_main_rtn = 0;
    if (Ending_flg & ENDF_BG_ON) {
      Bg_set_mode(0, 0);
      Ending_flg ^= ENDF_BG_ON;
    } else {
      Bg_set_mode(2, 0);
    }
    if (Ending_flg & ENDF_ENT_SHOW) {
      Ending_ent_set(Ending_ent_mask, 1, 0);
      Ending_flg ^= ENDF_ENT_SHOW;
      Ending_ent_mask = 0;
    }
  }
}

void Ending_fade_out(void) {
  if (Ending_flg & ENDF_FADE_OUT) {
    if (Fade_status(0)) {
      Ending_flg ^= ENDF_FADE_OUT;
      if (Ending_flg & ENDF_FADE_EXIT) {
        Ending_flg ^= ENDF_FADE_EXIT;
        Ending_main_rtn = 3;
      } else if (Ending_flg & ENDF_FADE_MAIN) {
        Ending_flg ^= ENDF_FADE_MAIN;
        Ending_main_rtn = 1;
      } else {
        Ending_main_rtn = 0;
      }
      if (Ending_flg & ENDF_ENT_CLEAR) {
        Ending_flg ^= ENDF_ENT_CLEAR;
        Ending_ent_set(-1, 0, 1);
        Ending_ent[31].Flg = 0;
        Ending_ent[32].Flg = 0;
      }
      Bg_set_mode(2, 0);
    }
  } else {
    Fade_set(0x200, 0x100, 7, 1);
    Ending_flg |= ENDF_FADE_OUT;
    Ending_main_rtn = 2;
  }
}

#define ENDING_BGM(n)            \
  Ending_bgm = Swap16(n);   \
  pRoom_bgm = &Ending_bgm;       \
  Seq_ctr[0].Stop = 0;           \
  Seq_ctr[0].L = 100;            \
  Seq_ctr[0].R = 100;            \
  Snd_bgm_main()

#define ENDING_SAVE(sub)                  \
  Ending_clear_data_set();                \
  G.System_flg &= ~SYS_SAVE;                  \
  Clear_save_flg = 1;                     \
  Task_execute(1, Mem_card);              \
  Task_sleep(1);                          \
  pCtcb->Sub_rtn = sub;          \
  return

void Ending_main(void) {
  switch (pCtcb->Sub_rtn) {
    case 1:
      goto sub1;
    case 2:
      goto sub2;
    case 3:
      goto end;
    case 4:
      goto sub4;
    case 6:
      goto sub6;
    case 7:
      goto sub7;
    case 8:
      goto sub8;
    case 10:
      goto sub10;
    case 11:
      goto sub11;
    case 12:
      goto sub12;
  }
  switch (Ending_rtn) {
    case 0:
      if (Fade_rtn) {
        break;
      }
      if (!(G.Status_flg & STAT_SCENARIO_B)) {
        Ending_rtn = 1;
        Ending_timer = 0;
        break;
      }
      Movie_start(14, 0);
      Ending_rtn = 3;
      Ending_timer = 0;
      break;
    case 1:
      if (Ending_timer == 30) {
        Movie_start(17, 0);
        Ending_rtn = 3;
        Ending_timer = 0;
      }
      break;
    case 3:
      if (G.System_flg & SYS_MOVIE) {
        break;
      }
      if (!(G.Status_flg & STAT_SCENARIO_B)) {
        Ending_flg |= ENDF_BG_ON;
        Snd_bgm_fade_ON(180, 24);
      }
      Ending_rtn = 4;
      Ending_timer = 0;
      Bg_set_mode(2, 0);
      break;
    case 4:
      if (Fade_rtn) {
        break;
      }
      if (!(G.Status_flg & STAT_SCENARIO_B)) {
        Ending_bgm = 0xffff;
        pRoom_bgm = &Ending_bgm;
        Seq_ctr[0].Stop = 0;
        Seq_ctr[0].L = 100;
        Seq_ctr[0].R = 100;
        Snd_bgm_main();
        Ending_snd_load();
      }
      if (G.Status_flg & STAT_CLAIRE) {
        Ending_bg_set(1);
        if (pCtcb->Stop) {
          return;
        }
      } else {
        Ending_bg_set(0);
        if (pCtcb->Stop) {
          return;
        }
      }
      Ending_fade_adjust(0, 0, 0, 0);
      Ending_flg |= ENDF_BG_ON;
      Ending_fade_in();
      ENDING_BGM(0xff2a);
      Ending_snd_load();
      Snd_bgm_ctr(0x1000000);
      Ending_rtn = 5;
      Ending_timer = 0;
      Ending_rank_disp = 0;
      break;
    case 5:
      if (G.Padd1_trg & PADD_BUTTONS) {
        if (Ending_timer < 150) {
          if (!Ending_rank_disp) {
            Ending_timer = 240;
          }
        } else {
          if (!Ending_rank_disp) {
            Ending_timer = 240;
          }
          if (Ending_rank_disp == 1) {
            Ending_timer = 601;
          }
        }
      }
      if (Ending_timer == 240 && !Ending_rank_disp) {
        Ending_ent[Ending_rank + 4].Flg = ITEMF_FADE_IN | ITEMF_SHOW;
        if (G.Status_flg & STAT_SCENARIO_B) {
          if (G.Status_flg & STAT_CLAIRE) {
            Ending_ent[12].Flg = ITEMF_FADE_IN | ITEMF_SHOW;
          } else {
            Ending_ent[11].Flg = ITEMF_FADE_IN | ITEMF_SHOW;
          }
        } else {
          if (G.Status_flg & STAT_CLAIRE) {
            Ending_ent[10].Flg = ITEMF_FADE_IN | ITEMF_SHOW;
          } else {
            Ending_ent[9].Flg = ITEMF_FADE_IN | ITEMF_SHOW;
          }
        }
        Ending_ent_set(0x3e000, 5, 0);
        Ending_rgb_add = 0x101010;
        Ending_rank_disp = 1;
        Ending_timer = 0;
      }
      if (Ending_timer > 600) {
        if (Ending_flg & ENDF_NEW_WEAPON) {
          Ending_flg |= ENDF_ENT_CLEAR | ENDF_ENT_SHOW;
          Ending_ent_mask = 0x1bc0000;
          Ending_rtn = 6;
        } else {
          Snd_bgm_fade_ON(180, 24);
          Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
          Ending_rtn = 7;
        }
        Ending_fade_out();
        Ending_timer = 0;
      }
      break;
    case 6:
      if (Ending_timer > 90 && (G.Padd1_trg & PADD_BUTTONS)) {
        Ending_timer = 901;
      }
      if (Ending_timer > 450) {
        Snd_bgm_fade_ON(180, 24);
        Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
        Ending_fade_out();
        Ending_rtn = 7;
        Ending_timer = 0;
      }
      break;
    case 7:
      if (!Fade_status(0)) {
        break;
      }
      if (Fade_rtn) {
        break;
      }
      if (G.Status_flg & STAT_SCENARIO_B) {
        G.Status_flg &= ~STAT_SCENARIO_B;
      } else {
        G.Status_flg |= STAT_SCENARIO_B;
      }
      if (G.Status_flg & STAT_CLAIRE) {
        G.Status_flg &= ~STAT_CLAIRE;
      } else {
        G.Status_flg |= STAT_CLAIRE;
      }
      Ending_clear_data_set();
      G.System_flg &= ~SYS_SAVE;
      Ending_card_bak = D_main_7E8D;
      Snd_sys_core_set(0x10, 0);
      Clear_save_flg = 1;
      Task_execute(1, Mem_card);
      Task_sleep(1);
      pCtcb->Sub_rtn = 1;
      return;
    sub1:
      pCtcb->Sub_rtn = 0;
      if (G.Status_flg & STAT_SCENARIO_B) {
        G.Status_flg &= ~STAT_SCENARIO_B;
      } else {
        G.Status_flg |= STAT_SCENARIO_B;
      }
      if (G.Status_flg & STAT_CLAIRE) {
        G.Status_flg &= ~STAT_CLAIRE;
      } else {
        G.Status_flg |= STAT_CLAIRE;
      }
      if (G.Status_flg & STAT_SCENARIO_B) {
        Ending_bgm = 0xffff;
        pRoom_bgm = &Ending_bgm;
        Seq_ctr[0].Stop = 0;
        Seq_ctr[0].L = 100;
        Seq_ctr[0].R = 100;
        Snd_bgm_main();
        Ending_bgm = Swap16(0x33ff);
        pRoom_bgm = &Ending_bgm;
        Seq_ctr[1].Stop = 0;
        Seq_ctr[1].L = 100;
        Seq_ctr[1].R = 100;
        Seq_ctr[2].Stop = 0;
        Seq_ctr[2].L = 100;
        Seq_ctr[2].R = 100;
        Snd_bgm_main();
        Snd_work.sub_no = -1;
        Snd_work.sub_num = 0;
        Snd_bgm_sub();
        pCtcb->Sub_rtn = 10;
      } else {
        pCtcb->Sub_rtn = 12;
      }
    sub10:
      if (Snd_load_ck(0) == 1) {
        pCtcb->Sub_rtn = 11;
        Snd_load(6, Snd_work.sub_no, 0, 0);
        break;
      }
      Draw_wait_add(1);
      break;
    sub11:
      if (Snd_load_ck(0) == 1) {
        pCtcb->Sub_rtn = 12;
        Snd_sys_core_set(0x16, 0x10);
        Ending_snd_load();
        break;
      }
      Draw_wait_add(1);
      break;
    sub12:
      if (G.Status_flg & STAT_SCENARIO_B) {
        pCtcb->Sub_rtn = 0;
        Ending_rtn = 8;
        Ending_timer = 0;
        if (!(Ending_flg & ENDF_UNLOCK_EX)) {
          break;
        }
        Ending_bg_set(8);
        Ending_fade_adjust(0, 0, 0, 0);
        Ending_flg |= ENDF_BG_ON;
        Ending_fade_in();
        Snd_bgm_ctr(0x11000000);
        Ending_rtn = 20;
        Ending_rank_disp = 0;
        break;
      }
      pCtcb->Sub_rtn = 2;
    sub2:
      Ending_exit();
      if (pCtcb->Stop) {
        return;
      }
      break;
    case 20:
      if ((G.Padd1_trg & PADD_BUTTONS) && Ending_timer > 180 && Ending_rank_disp == 1) {
        Ending_timer = 341;
      }
      if (Ending_timer == 40 && !Ending_rank_disp) {
        Ending_ent_set(0x2000000, 1, 0);
        Ending_rank_disp = 1;
      }
      if (Ending_timer > 340) {
        Ending_ent_set(0x2000000, 0, 0);
        Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
        Ending_fade_out();
        Ending_rtn = 21;
        Ending_timer = 0;
      }
      break;
    case 21:
      if (Ending_timer == 60) {
        G.Status_flg |= STAT_EX;
        G.System_flg |= SYS_EX;
        Ending_save_flg = 1;
        ENDING_SAVE(6);
      }
      break;
    sub6:
      pCtcb->Sub_rtn = 0;
      Ending_save_flg = 0;
      G.Status_flg &= ~STAT_EX;
      G.System_flg &= ~SYS_EX;
      Ending_rtn = 8;
      Ending_timer = 0;
      break;
    case 8:
      if (Ending_flg & ENDF_UNLOCK_HUNK) {
        Ending_bg_set(2);
        Ending_fade_adjust(0, 0, 0, 0);
        Ending_flg |= ENDF_BG_ON;
        Ending_fade_in();
        Snd_bgm_ctr(0x11000000);
        Ending_rtn = 9;
        Ending_timer = 0;
        Ending_rank_disp = 1;
      } else {
        Ending_rtn = 11;
        Ending_timer = 0;
        Ending_rank_disp = 1;
      }
      break;
    case 9:
      if ((G.Padd1_trg & PADD_BUTTONS) && Ending_timer > 180 && Ending_rank_disp == 1) {
        Ending_timer = 341;
      }
      if (Ending_timer == 40 && !Ending_rank_disp) {
        Ending_ent_set(0x2000000, 1, 0);
        Ending_rank_disp = 1;
      }
      if (Ending_timer > 340) {
        Ending_ent_set(0x2000000, 0, 0);
        Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
        Ending_fade_out();
        Ending_rtn = 10;
        Ending_timer = 0;
      }
      break;
    case 10:
      if (Ending_timer == 60) {
        G.System_flg |= SYS_SURVIVOR;
        Ending_save_flg = 1;
        ENDING_SAVE(7);
      }
      break;
    sub7:
      pCtcb->Sub_rtn = 0;
      Ending_save_flg = 0;
      G.System_flg &= ~SYS_SURVIVOR;
      Ending_rtn = 11;
      Ending_timer = 0;
      break;
    case 11:
      if (Ending_flg & ENDF_UNLOCK_TOFU) {
        Ending_bg_set(4);
        Ending_fade_adjust(0, 0, 0, 0);
        Ending_flg |= ENDF_BG_ON;
        Ending_fade_in();
        Snd_bgm_ctr(0x11000000);
        Ending_rtn = 12;
        Ending_timer = 0;
        Ending_rank_disp = 1;
      } else {
        Ending_rtn = 14;
        Ending_timer = 0;
        Ending_rank_disp = 1;
      }
      break;
    case 12:
      if ((G.Padd1_trg & PADD_BUTTONS) && Ending_timer > 180 && Ending_rank_disp == 1) {
        Ending_timer = 341;
      }
      if (Ending_timer == 40 && !Ending_rank_disp) {
        Ending_ent_set(0x4000000, 1, 0);
        Ending_rank_disp = 1;
        Ending_timer = 0;
      }
      if (Ending_timer > 340) {
        Ending_ent_set(0x4000000, 0, 0);
        Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
        Ending_fade_out();
        Ending_rtn = 13;
        Ending_timer = 0;
      }
      break;
    case 13:
      if (Ending_timer == 60) {
        G.System_flg |= SYS_SURVIVOR;
        G.System_flg |= SYS_TOFU;
        Ending_save_flg = 1;
        ENDING_SAVE(8);
      }
      break;
    sub8:
      pCtcb->Sub_rtn = 0;
      Ending_save_flg = 0;
      G.System_flg &= ~SYS_SURVIVOR;
      G.System_flg &= ~SYS_TOFU;
      Ending_rtn = 14;
      Ending_timer = 0;
      break;
    case 14:
      if (Ending_flg & ENDF_NO_SPECIAL_KEY) {
        Ending_bg_set(3);
        if (pCtcb->Stop) {
          return;
        }
        Ending_fade_adjust(0, 0, 0, 0);
        Ending_flg |= ENDF_BG_ON;
        Ending_fade_in();
        Snd_bgm_ctr(0x21000000);
        Ending_rtn = 15;
        Ending_timer = 0;
        Ending_rank_disp = 0;
      } else {
        Ending_rtn = 16;
        Ending_timer = 0;
      }
      break;
    case 15:
      if (Ending_timer == 40 && !Ending_rank_disp) {
        Ending_ent_set(0x8000000, 5, 0);
      }
      if (Ending_timer == 60) {
        Ending_ent_set(0x20000000, 1, 0);
      }
      if (Ending_timer == 240) {
        Ending_ent_set(0x28000000, 0, 0);
        Ending_ent_set(0x10000000, 5, 0);
      }
      if (Ending_timer == 260) {
        Ending_ent_set(0x40000000, 1, 0);
      }
      if (Ending_timer > 440) {
        Ending_ent_set(0x40000000, 0, 0);
        Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
        Ending_fade_out();
        Ending_rtn = 16;
        Ending_timer = 0;
      }
      break;
    case 23:
      if ((G.Padd1_trg & PADD_BUTTONS) && Ending_timer > 180) {
        Ending_timer = 341;
      }
      if (Ending_timer > 340) {
        Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
        Ending_fade_out();
        Ending_rtn = 16;
        Ending_timer = 0;
      }
      break;
    case 16:
      Main.Bg_mode = 1;
      if (Ending_timer == 30) {
        Ending_ent_set(0x50000000, 0, 0);
        pCtcb->Sub_rtn = 4;
    sub4:
        Ending_exit();
        if (pCtcb->Stop) {
          return;
        }
      }
      break;
    case 17:
      if (Fade_rtn) {
        break;
      }
      ENDING_BGM(0xff30);
      Snd_bgm_ctr(0x1000000);
      Ending_snd_load();
      Ending_fade_in();
      Ending_rgb_add = 0x101010;
      Ending_rtn = 18;
      Ending_timer = 0;
      break;
    case 18:
      if (Ending_timer == 180) {
        Ending_ent_set(1, 5, 0);
      }
      if (Ending_timer == 200) {
        Ending_ent_set(4, 1, 0);
      }
      if (Ending_timer == 500) {
        Ending_ent_set(4, 0, 0);
        Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
        Ending_fade_out();
      }
      if (Ending_timer == 640) {
        Ending_ent_set(2, 5, 0);
      }
      if (Ending_timer == 660) {
        Ending_ent_set(8, 1, 0);
      }
      if (Ending_timer == 1060) {
        Ending_ent_set(8, 0, 0);
        Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
        Ending_fade_out();
        Snd_bgm_fade_ON(180, 24);
      }
      if (Ending_timer == 1200) {
        if (G.System_flg & SYS_TOFU) {
          Ending_bg_set(6);
        } else {
          Ending_bg_set(5);
        }
        if (pCtcb->Stop) {
          return;
        }
        Ending_fade_adjust(0, 0, 0, 0);
        Ending_flg |= ENDF_BG_ON;
        Ending_fade_in();
        ENDING_BGM(0xff2a);
        Ending_snd_load();
        Snd_bgm_ctr(0x1000000);
        Ending_rtn = 19;
        Ending_timer = 0;
        Ending_rank_disp = 0;
      }
      break;
    case 19:
      if (G.Padd1_trg & PADD_BUTTONS) {
        if (Ending_timer < 300) {
          if (!Ending_rank_disp) {
            Ending_timer = 480;
          }
        } else {
          if (!Ending_rank_disp) {
            Ending_timer = 480;
          }
          if (Ending_rank_disp == 1) {
            Ending_timer = 1201;
          }
        }
      }
      if (Ending_timer > 480 && !Ending_rank_disp) {
        Ending_ent[Ending_rank + 4].Flg = ITEMF_FADE_IN | ITEMF_SHOW;
        Ending_ent[9].Flg = 0;
        Ending_ent[10].Flg = 0;
        Ending_ent[11].Flg = 0;
        Ending_ent[12].Flg = 0;
        Ending_ent_set(0x1e000, 5, 0);
        if (G.System_flg & SYS_TOFU) {
          Ending_ent[31].Flg = 0;
          Ending_ent[32].Flg = ITEMF_FADE_IN | ITEMF_SHOW;
        } else {
          Ending_ent[31].Flg = ITEMF_FADE_IN | ITEMF_SHOW;
          Ending_ent[32].Flg = 0;
        }
        Ending_rgb_add = 0x101010;
        Ending_rank_disp = 1;
        Ending_timer = 0;
      }
      if (Ending_timer == 1201) {
        Snd_bgm_fade_ON(180, 24);
        Ending_flg |= ENDF_ENT_CLEAR | ENDF_FADE_MAIN;
        Ending_fade_out();
        Ending_rank_disp = 2;
      }
      if (Ending_timer >= 1300) {
        pCtcb->Sub_rtn = 5;
        Ending_exit();
        if (pCtcb->Stop) {
          return;
        }
      }
      break;
    case 2:
    case 22:
      break;
  }
end:
  Ending_timer++;
}

void Ending_ent_disp(void) {
  POLY_FT4 *p;
  MOVIE_ITEM *pE;
  MOVIE_TEX *pPc;
  uchar *pStr;
  ulong Attr;
  short X;
  ulong i;
  ulong n;
  ushort u;
  short Y;
  short u1;
  short v3;
  short x3;
  short y3;
  ushort Tp;

  pEnding_ft4 = Ending_ft4[G.Cbuf_id];
  pE = Ending_ent;
  i = 33;
  do {
    i--;
    if (pE->Attr & 0x20) {
      pE->Flg = 0;
    }
    if (pE->Flg & ITEMF_SHOW) {
      u = pE->No;
      pStr = Ending_str_tbl;
      for (n = 0; u != n; pStr++) {
        if (*pStr == 0xff) {
          n++;
        }
      }
      u = pE->Abr;
      Attr = 0x2c000000;
      if (pE->Flg & ITEMF_FADE_OUT) {
        Attr = 0x2e000000;
        pE->Rgb -= Ending_rgb_add;
        if (pE->Rgb >= 0x808080) {
          pE->Flg = 0;
          pE->Rgb = 0;
        }
      }
      if (pE->Flg & ITEMF_FADE_IN) {
        Attr = 0x2e000000;
        pE->Rgb += Ending_rgb_add;
        if (pE->Rgb >= 0x808080) {
          pE->Flg &= 0xfb;
          pE->Rgb = 0x808080;
          Attr = 0x2c000000;
        }
      }
      Attr += pE->Rgb;
      X = pE->x;
      Y = pE->y;
      Tp = 0x80;
      while (*pStr != 0xff) {
        pPc = &Ending_font_tbl[*pStr];
        p = pEnding_ft4;
        x3 = X + pPc->W;
        y3 = Y + pPc->H;
        u1 = pPc->U + pPc->Du;
        v3 = pPc->V + pPc->Dv;
        *(ulong *)&p->r0 = Swap32(Attr);
        p->x0 = X;
        p->y0 = Y;
        p->u0 = pPc->U;
        p->v0 = pPc->V;
        p->clut = pPc->Clut + 0x400;
        p->x1 = x3 - 1;
        p->y1 = Y;
        p->u1 = u1 - 1;
        p->v1 = pPc->V;
        p->x2 = X;
        p->y2 = y3 - 1;
        p->u2 = pPc->U;
        p->v2 = v3 - 1;
        p->x3 = x3 - 1;
        p->y3 = y3 - 1;
        p->u3 = u1 - 1;
        p->v3 = v3 - 1;
        p->clut = 0;
        p->code = 0;
        Spr_ft4_put(p, pPc->Tpage, u, ((pPc->Tpage + 0x1ce) << 6) | 0x30);
        pEnding_ft4++;
        X += pPc->W;
        pStr++;
      }
    }
    pE++;
  } while (i);
  if (Ending_ent[13].Flg & ITEMF_SHOW) {
    Ending_result_disp();
  }
}

void Ending_result_disp(void) {
  short X[10] = {0xc3, 0xd1, 0xdf, 0xe9, 0xf7, 0x105, 0x10f, 0x11d, 0xe9, 0xf7};
  short Y[10] = {0x8c, 0x8c, 0x8c, 0x8c, 0x8c, 0x8c, 0x8c, 0x8c, 0xac, 0xac};
  POLY_FT4 *p;
  MOVIE_TEX *pPc;
  ulong Attr;
  ulong i;
  short u1;
  short v3;
  short x3;
  short y3;

  Attr = Ending_ent[13].Rgb;
  if (Ending_ent[13].Flg & (ITEMF_FADE_OUT | ITEMF_FADE_IN)) {
    Attr |= 0x2e000000;
  } else {
    Attr |= 0x2c000000;
  }
  i = 10;
  do {
    i--;
    pPc = &Ending_font_tbl[Ending_result_str[i]];
    p = pEnding_ft4;
    x3 = pPc->W + X[i];
    y3 = pPc->H + Y[i];
    u1 = pPc->U + pPc->Du;
    v3 = pPc->V + pPc->Dv;
    *(ulong *)&p->r0 = Swap32(Attr);
    p->x0 = X[i];
    p->y0 = Y[i];
    p->u0 = pPc->U;
    p->v0 = pPc->V;
    p->clut = pPc->Clut + 0x400;
    p->x1 = x3 - 1;
    p->y1 = Y[i];
    p->u1 = u1 - 1;
    p->v1 = pPc->V;
    p->tpage = pPc->Tpage + 0x80;
    p->x2 = X[i];
    p->y2 = y3 - 1;
    p->u2 = pPc->U;
    p->v2 = v3 - 1;
    p->x3 = x3 - 1;
    p->y3 = y3 - 1;
    p->u3 = u1 - 1;
    p->v3 = v3 - 1;
    p->clut = 0;
    p->code = 0;
    Spr_ft4_put(p, pPc->Tpage, 10, ((pPc->Tpage + 0x1ce) << 6) | 0x30);
    pEnding_ft4++;
  } while (i);
}

void Ending_ent_set(ulong Mask, uchar Val, uchar Clr) {
  MOVIE_ITEM *p = Ending_ent;
  ulong i;

  i = 0;
  do {
    if ((Mask >> i) & 1) {
      p->Flg = Val;
    } else if (Clr) {
      p->Flg = 0;
    }
    if (p->Attr & 0x20) {
      p->Flg = 0;
    }
    i++;
    p++;
  } while (i < 31);
}

void Ending_result_set(void) {
  GLOBAL *pG = &G;
  ushort Tbl[5] = {269, 199, 144, 99, 0};
  ulong r;
  ulong t;
  ulong i;

  if (G.Status_flg & STAT_SURVIVOR) {
    t = *(short *)&pG->Count_down_timer * 60;
    r = t;
  } else {
    t = pG->Game_play_time = Play_time_ctr(1);
    r = t;
  }
  DEBUG_PRINT("play time %d", r);
  t /= 60;
  r /= 60;
  Ending_hour = r / 3600;
  if (r >= 360000) {
    Ending_result_str[0] = 0x20;
    Ending_result_str[1] = 0x20;
    Ending_result_str[2] = 0x24;
    Ending_result_str[3] = 0x1c;
    Ending_result_str[4] = 0x20;
    Ending_result_str[5] = 0x24;
    Ending_result_str[6] = 0x1c;
    Ending_result_str[7] = 0x20;
  } else {
    if (Ending_hour) {
      if (Ending_hour > 98) {
        Ending_result_str[0] = 0x20;
        Ending_result_str[1] = 0x20;
      } else {
        Ending_result_str[0] = Ending_hour / 10 + 0x17;
        Ending_result_str[1] = Ending_hour % 10 + 0x17;
      }
    } else {
      Ending_result_str[0] = 0x17;
      Ending_result_str[1] = 0x17;
    }
    Ending_result_str[2] = 0x24;
    r = t % 3600;
    Ending_min = r / 60;
    Ending_result_str[3] = Ending_min / 10 + 0x17;
    Ending_result_str[4] = Ending_min % 10 + 0x17;
    Ending_result_str[5] = 0x24;
    Ending_sec = t % 60;
    Ending_result_str[6] = Ending_sec / 10 + 0x17;
    Ending_result_str[7] = Ending_sec % 10 + 0x17;
  }
  Ending_save_cnt = Ending_work.Save_cnt;
  if (Ending_save_cnt > 98) {
    Ending_result_str[8] = 0x20;
    Ending_result_str[9] = 0x20;
  } else {
    Ending_result_str[8] = Ending_save_cnt / 10 + 0x17;
    Ending_result_str[9] = Ending_save_cnt % 10 + 0x17;
  }
  if (G.Status_flg & STAT_SURVIVOR) {
    Ending_result_str[8] = 0x26;
    Ending_result_str[9] = 0x26;
  }
  if (G.Status_flg & STAT_SURVIVOR) {
    i = 0;
    r = 240;
    while (t > r) {
      r += 60;
      i++;
      if (i >= 4) {
        i = 4;
        break;
      }
    }
    Ending_rank = i;
    return;
  }
  i = 0;
  r = 9000;
  while (t > r) {
    r += 3600;
    i++;
    if (i >= 10) {
      i = 10;
      break;
    }
  }
  Ending_time_pt = 100 - i * 10;
  if (Ending_work.Save_cnt > 19) {
    Ending_save_pt = 0;
  } else {
    Ending_save_pt = 100 - Ending_work.Save_cnt * 5;
  }
  if (Ending_work.Cure_cnt > 5) {
    Ending_cure_pt = 0;
  } else {
    Ending_cure_pt = 100 - Ending_work.Cure_cnt * 15;
  }
  Ending_rank = Ending_time_pt + Ending_save_pt + Ending_cure_pt;
  if (G.Status_flg & STAT_MUGEN_USED) {
    if (Ending_rank > 49) {
      Ending_rank -= 50;
    } else {
      Ending_rank = 0;
    }
  }
  i = 0;
  while (Ending_rank < Tbl[i]) {
    i++;
  }
  Ending_rank = i;
  if (G.Status_flg & STAT_ROOKIE) {
    return;
  }
  if (Ending_time_pt == 100 && Ending_rank < 2) {
    pG = (GLOBAL *)Ending_item_search(0x11);
    if (pG) {
      Ending_flg |= ENDF_GET_ROCKET;
      Ending_ent[19].Rgb = 0;
    } else {
      Ending_flg |= ENDF_NEW_WEAPON;
      Ending_flg |= ENDF_GET_ROCKET;
      Ending_ent[19].Rgb = 0x808080;
    }
  } else if (Ending_item_search(0x11)) {
    Ending_flg |= ENDF_GET_ROCKET;
    Ending_ent[19].Rgb = 0;
  }
  if (G.Status_flg & STAT_SCENARIO_B) {
    if (Ending_cure_pt == 100 && Ending_rank < 2) {
      if (Ending_item_search(0xf)) {
        Ending_flg |= ENDF_GET_SMG;
        Ending_ent[18].Rgb = 0;
      } else {
        Ending_flg |= ENDF_NEW_WEAPON;
        Ending_flg |= ENDF_GET_SMG;
        Ending_ent[18].Rgb = 0x808080;
      }
    } else if (Ending_item_search(0xf)) {
      Ending_flg |= ENDF_GET_SMG;
      Ending_ent[18].Rgb = 0;
    }
    if (Ending_save_pt == 100 && Ending_rank < 2) {
      if (Ending_item_search(0x12)) {
        Ending_flg |= ENDF_GET_GATLING;
        Ending_ent[20].Rgb = 0;
      } else {
        Ending_flg |= ENDF_NEW_WEAPON;
        Ending_flg |= ENDF_GET_GATLING;
        Ending_ent[20].Rgb = 0x808080;
      }
    } else if (Ending_item_search(0x12)) {
      Ending_flg |= ENDF_GET_GATLING;
      Ending_ent[20].Rgb = 0;
    }
    if (Flg_ck(Ending_work.Zapping_flg, 0x13)) {
      if (!Flg_ck(Ending_work.Zapping_flg, 0x14) && Ending_work.Clear_cnt > 1) {
        Flg_on(Ending_work.Zapping_flg, 0x14);
        Ending_flg |= ENDF_UNLOCK_TOFU;
      }
    } else if (Ending_rank == 0) {
      Flg_on(Ending_work.Zapping_flg, 0x13);
      Ending_flg |= ENDF_UNLOCK_HUNK;
    }
    if (!Flg_ck(Ending_work.Item_flg, 0x9c) && Flg_ck(Ending_work.Zapping_flg, 0x12)) {
      Ending_flg |= ENDF_NO_SPECIAL_KEY;
    }
    if (!Flg_ck(Ending_work.Zapping_flg, 0x15)) {
      Flg_on(Ending_work.Zapping_flg, 0x15);
      Ending_flg |= ENDF_UNLOCK_EX;
    }
  } else {
    if (Ending_item_search(0xf)) {
      Ending_flg |= ENDF_GET_SMG;
      Ending_ent[18].Rgb = 0;
    }
    if (Ending_item_search(0x12)) {
      Ending_flg |= ENDF_GET_GATLING;
      Ending_ent[20].Rgb = 0;
    }
    if (!Flg_ck(Ending_work.Item_flg, 0x9c)) {
      Flg_on(Ending_work.Zapping_flg, 0x12);
    }
  }
}

ulong Ending_item_search(uchar Id) {
  ulong i;

  i = 11;
  do {
    i--;
    if ((uchar)Ending_work.Item_work[i].Id == (uchar)Id) {
      if ((Id != 0x11 && Id != 0xf) || Ending_work.Item_work[i].Num == 0xff) {
        return ++i;
      }
    }
  } while (i != 0);
  i = 64;
  do {
    i--;
    if ((uchar)Ending_work.Item_boxwork[i].Id == (uchar)Id) {
      if ((Id != 0x11 && Id != 0xf) || Ending_work.Item_boxwork[i].Num == 0xff) {
        return ++i << 16;
      }
    }
  } while (i != 0);
  return 0;
}

void Ending_clear_data_set(void) {
  GLOBAL *pG = &G;
  uchar Area[6] = {0x0f, 0x10, 0x0f, 0x10, 0x11, 0x12};
  ulong i;
  ulong Ex;

  if (G.Status_flg & STAT_EX) {
    Ex = 1;
  } else {
    Ex = 0;
  }
  if (Ex) {
    G.Scenario_id = 5;
  } else if (G.System_flg & SYS_SURVIVOR) {
    G.Scenario_id = 4;
  } else if (G.Status_flg & STAT_SCENARIO_B) {
    G.Scenario_id = 1;
    if (G.Status_flg & STAT_CLAIRE) {
      G.Scenario_id = 3;
    }
  } else {
    G.Scenario_id = 0;
    if (G.Status_flg & STAT_CLAIRE) {
      G.Scenario_id = 2;
    }
  }
  Init_tbl_load();
  if (pCtcb->Stop) {
    return;
  }
  if (Ex) {
    pG->Ex_work[2] = pG->Ex_level = 1;
    pG->Ex_open_bak = 0;
    pG->Ex_work[1] = 0;
    i = 3;
    do {
      i--;
      pG->Result_rec_bk[i].Rank = 0;
      pG->Result_rec_bk[i].Flg = 0;
      pG->Result_rec_bk[i].Time[0] = 0;
      pG->Result_rec_bk[i].Time[1] = 0;
      pG->Result_rec_bk[i].Time[2] = 0;
      pG->Result_time_bk[i] = 0;
      pG->Result_rec[i].Rank = 0;
      pG->Result_rec[i].Flg = 0;
      pG->Result_rec[i].Time[0] = 0;
      pG->Result_rec[i].Time[1] = 0;
      pG->Result_rec[i].Time[2] = 0;
      pG->Result_time[i] = 0;
    } while (i != 0);
    pG->Ex_work[3] = pG->Pl_id = pG->Player_Id = 16;
  } else if (G.System_flg & SYS_SURVIVOR) {
    pG->Stage_no = 2;
    pG->Room_no = 4;
    pG->Cut_no = pG->Next_cut_no = 3;
    pG->Player_M.t[0] = -0x1cff;
    pG->Player_M.t[1] = 0;
    pG->Player_M.t[2] = -0x5fac;
    pG->Player_Cdir_y = 0x800;
    if (G.System_flg & SYS_TOFU) {
      pG->Pl_id = pG->Player_Id = 13;
      pG->Partner_life = pG->Player_Life = pG->Pl_life = 400;
    } else {
      pG->Pl_id = pG->Player_Id = 12;
      pG->Partner_life = pG->Player_Life = pG->Pl_life = 200;
    }
  } else {
    if (G.Status_flg & STAT_SCENARIO_B) {
      pG->Stage_no = 0;
      pG->Room_no = 4;
      pG->Cut_no = pG->Next_cut_no = 0;
      pG->Player_M.t[0] = -0x4600;
      pG->Player_M.t[1] = 0;
      pG->Player_M.t[2] = -0x54da;
      pG->Player_Cdir_y = 400;
    } else {
      pG->Stage_no = 0;
      pG->Room_no = 0;
      pG->Cut_no = pG->Next_cut_no = 0;
      pG->Player_M.t[0] = 0x4972;
      pG->Player_M.t[1] = 0;
      pG->Player_M.t[2] = -0xc5c;
      pG->Player_Cdir_y = 0x800;
    }
    pG->Pl_id = pG->Player_Id = 0;
    if (G.Status_flg & STAT_CLAIRE) {
      pG->Pl_id = pG->Player_Id = 1;
    }
    pG->Partner_life = pG->Player_Life = pG->Pl_life = 200;
    pG->Partner_poison = 0;
  }
  Init_item_set();
  St_reset();
  pG->Game_play_time = 0;
  pG->Max_item_num = 8;
  pG->Stereo = pG->Sound_mode;
  pG->Save_area = Area[G.Scenario_id];
  pG->Vol_Se = Volume_Se;
  pG->Vol_Bgm = Volume_Bgm;
  pG->Key_idx = Main.Key_idx;
  pG->Player_Poison_down = pG->Pl_poison_down = 0;
  pG->Player_Poison_timer = pG->Pl_poison_timer = 0;
  pG->Ex_level_bak = Ending_work.Save_cnt;
  pG->Status_flg = pG->Status_bak = pG->Status_flg & (STAT_CLAIRE | STAT_SCENARIO_B | STAT_ROOKIE);
  if (G.System_flg & SYS_SURVIVOR) {
    Flg_on(&pG->Status_flg, 6);
    Flg_on(&pG->Status_bak, 6);
  }
  if (G.System_flg & SYS_TOFU) {
    Flg_on(&pG->Status_flg, 6);
    Flg_on(&pG->Status_bak, 6);
  }
  if (Ex) {
    Flg_on(&pG->Status_flg, 0x11);
    Flg_on(&pG->Status_bak, 0x11);
  }
  pG->Cure_cnt = 0;
  pG->Save_cnt = 0xffff;
  if (!(G.System_flg & SYS_SURVIVOR) && !(G.Status_flg & STAT_EX)) {
    pG->Zonbi_cnt = Ending_work.Zonbi_cnt;
    if (G.Status_flg & STAT_SCENARIO_B) {
      pG->Front_play_time = 0;
      pG->Clear_cnt = Ending_work.Clear_cnt;
      pG->Zapping_flg[0] = Ending_work.Zapping_flg[0];
      pG->Zapping_flg[1] = Ending_work.Zapping_flg[1];
    } else {
      pG->Front_play_time = 0;
      pG->Clear_cnt = Ending_work.Clear_cnt + 1;
      if (Flg_ck(Ending_work.Zapping_flg, 0x14)) {
        Flg_on(pG->Zapping_flg, 0x14);
      }
      if (Flg_ck(Ending_work.Zapping_flg, 0x13)) {
        Flg_on(pG->Zapping_flg, 0x13);
      }
    }
    pG->Weapon_mugen = Ending_work.Weapon_mugen & 1;
    i = 2;
    if (Ending_flg & ENDF_GET_SMG) {
      pG->Item_boxwork[i].Id = 0xf;
      pG->Item_boxwork[i].Num = 0xff;
      pG->Item_boxwork[i].Size = 1;
      i++;
    }
    if (Ending_flg & ENDF_GET_ROCKET) {
      pG->Item_boxwork[i].Id = 0x11;
      pG->Item_boxwork[i].Num = 0xff;
      pG->Item_boxwork[i].Size = 1;
      i++;
    }
    if (Ending_flg & ENDF_GET_GATLING) {
      Flg_on(&pG->Weapon_mugen, 0x12);
      pG->Item_boxwork[i].Id = 0x12;
      pG->Item_boxwork[i].Num = 1;
      pG->Item_boxwork[i].Size = 1;
      i++;
    }
    G.Mode_flg_bk[0] = (uchar)Hard_flg;
    G.Mode_flg_bk[1] = (uchar)Us_flg;
  }
}

void Init_tbl_load(void) {
  GLOBAL *pG = &G;
  INIT_TBL *pS;
  ushort *p;
  INIT_TBL Tmp;
  long i;

  if (!Snd_file_load("common/datu/init_tbl.dat", Init_tbl_buf, 4)) {
    Load_error("ending.c", 4003);
    return;
  }
  pS = INIT_TBL_ADR;
  Tmp = *pS;
  Mem_copy(pG->Card_head, Init_tbl_buf[G.Scenario_id], 0x798);
  pS->Game_play_time = Swap32(pS->Game_play_time);
  pS->Front_play_time = Swap32(pS->Front_play_time);
  pS->Pl_poison_timer = Swap16(pS->Pl_poison_timer);
  pS->Ex_level_bak = Swap16(pS->Ex_level_bak);
  pS->Status_bak = Swap32(pS->Status_bak);
  pS->Pl_life = Get_le16(&pS->Pl_life);
  pS->Zonbi_cnt = Swap16(pS->Zonbi_cnt);
  pS->Cure_cnt = Swap16(pS->Cure_cnt);
  pS->Save_cnt = Swap16(pS->Save_cnt);
  pS->Pl_pos_x = Get_le16(&pS->Pl_pos_x);
  pS->Pl_pos_y = Get_le16(&pS->Pl_pos_y);
  pS->Pl_pos_z = Get_le16(&pS->Pl_pos_z);
  pS->Weapon_mugen = Swap32(pS->Weapon_mugen);
  for (i = 0; i < 0x8e; i++) {
    p = &pS->Bgm_tbl[i];
  }
  pS->Stereo = Tmp.Stereo;
  pS->Vol_Se = Tmp.Vol_Se;
  pS->Vol_Bgm = Tmp.Vol_Bgm;
  pS->Key_idx = Tmp.Key_idx;
  pS->Option_flg = Tmp.Option_flg;
}

void Ending_bg_set(uchar No) {
  uchar Name[] = "common/datu/end10.adt";

  Name[16] = No + '0';
  if (No > 1 && No != 2 && No != 4 && No != 8) {
    if (!Adt_load((char *)Name, BG_ADR + 0x14, 4)) {
      Load_error("ending.c", 4065);
      return;
    }
    ((ulong *)BG_ADR)[0] = 0x10000000;
    ((ulong *)BG_ADR)[1] = 0x2000000;
    ((ulong *)BG_ADR)[2] = Swap32(0x1e00c);
    ((ulong *)BG_ADR)[3] = 0;
    ((ulong *)BG_ADR)[4] = Swap32(0xf00100);
    if (!Tera_tex_load(0xbb, BG_ADR, 1, 0)) {
      DEBUG_MES("ending texture error\n");
    }
    ((ulong *)(BG_ADR + 0x1e000))[0] = 0x10000000;
    ((ulong *)(BG_ADR + 0x1e000))[1] = 0x2000000;
    ((ulong *)(BG_ADR + 0x1e000))[2] = Swap32(0xa00c);
    ((ulong *)(BG_ADR + 0x1e000))[3] = 0;
    ((ulong *)(BG_ADR + 0x1e000))[4] = Swap32(0xa00080);
    if (!Tera_tex_load(0xbc, BG_ADR + 0x1e000, 1, 0)) {
      DEBUG_MES("ending texture error\n");
    }
    Bg_tex_mode = 1;
  } else {
    if (!Adt_load((char *)Name, BG_ADR, 4)) {
      Load_error("ending.c", 4091);
      return;
    }
    if (!Tera_tex_load(0xbb, BG_ADR, 1, 0)) {
      DEBUG_MES("ending texture error\n");
    }
    Bg_tex_mode = 0;
  }
}

void Ending_fade_adjust(long n, long Kido, ulong Rgb, ulong *pRect) {
  FADE *p;
  GLOBAL *pG;

  p = &Main.Fade[n];
  pG = &G;
  Rgb |= p->T[0].code << 24;
  p->Kido = (short)Kido;
  *(ulong *)&p->T[0].r0 = Swap32(Rgb);
  *(ulong *)&p->T[1].r0 = Swap32(Rgb);
  if (pRect) {
    *(ulong *)&p->T[0].x0 = pRect[0];
    *(ulong *)&p->T[0].w = pRect[1];
    *(ulong *)&p->T[1].x0 = pRect[0];
    *(ulong *)&p->T[1].w = pRect[1];
  } else {
    *(ulong *)&p->T[0].x0 = 0;
    *(ulong *)&p->T[0].w = Swap32(0xf00140);
    *(ulong *)&p->T[1].x0 = 0;
    *(ulong *)&p->T[1].w = Swap32(0xf00140);
  }
}

void Ending_mes_init(void) {
  if (pCtcb->Sub_rtn2 != 1) {
    if (Ending_timer) {
      goto run;
    }
    pEnding_mes_ent = Ending_mes_ent;
    Ending_mes_rtn = 0;
    Ending_mes_line = 0;
    Ending_mes_ch = 0;
    Ending_mes_cnt = 0;
    Ending_mes_idx = 0;
    Ending_mes_kido = 0;
    Ending_mes_add = 0;
    Ending_mes_page = 0;
    Ending_mes_ofs = 0;
    Fade_set(0x200, 0, 7, 0);
    Ending_mes_wait = 90;
    pCtcb->Sub_rtn2 = 1;
  }
  if (Ending_mes_wait) {
    Ending_mes_wait--;
    Task_sleep(1);
    return;
  }
run:
  if (Ending_timer == 146) {
    Ending_mes_ent_set(3, 1, 0);
  }
  if (Ending_timer == 286) {
    Ending_mes_ent_set(3, 0, 0);
  }
  if (Ending_timer == 308) {
    Ending_mes_ent_set(0xc, 1, 0);
  }
  if (Ending_timer == 681) {
    Ending_mes_ent_set(0xc, 0, 0);
  }
  if (Ending_timer == 705) {
    Ending_mes_ent_set(0x30, 1, 0);
  }
  if (Ending_timer == 1200) {
    Ending_mes_ent_set(0x30, 0, 0);
  }
  if (Ending_timer == 1243 && G.Ex_level == 3) {
    Ending_bg_set(7);
    if (pCtcb->Stop) {
      return;
    }
    Bg_set_mode(0, 0);
  }
  if (Ending_timer == 1247) {
    Ending_mes_ent_set(0xc0, 1, 0);
  }
  if (Ending_timer == 1635) {
    Ending_mes_ent_set(0xc0, 0, 0);
  }
  if (Ending_timer == 1657) {
    Ending_mes_ent_set(0x300, 1, 0);
  }
  if (Ending_timer == 2036) {
    Ending_mes_ent_set(0x300, 0, 0);
  }
  Ending_timer++;
  pCtcb->Sub_rtn2 = 0;
}

void Ending_mes(void) {
loop:
  Ending_mes_init();
  if (pCtcb->Stop) {
    return;
  }
  Ending_mes_kido += Ending_mes_add;
  Fade_adjust(0, Ending_mes_kido, 0, 0);
  if (Fade_status(0)) {
    Ending_mes_add = 0;
    Ending_mes_kido = -1;
    goto next;
  }
  switch (Ending_mes_rtn) {
    case 0:
      Ending_mes_ch = 0;
      Ending_mes_rtn = 1;
    case 1:
      if (Ending_mes_tbl[Ending_mes_line + Ending_mes_ofs][Ending_mes_ch] == 0xfe) {
        Ending_mes_line++;
        if (Ending_mes_line > 10) {
          Ending_mes_rtn = 3;
          break;
        }
        Snd_se_stad(0x2230000, 0);
        Ending_mes_rtn = 2;
        break;
      }
      Memcpy(Ending_mes_buf, Ending_mes_tbl[Ending_mes_line + Ending_mes_ofs], Ending_mes_ch + 1);
      Ending_mes_buf[Ending_mes_ch + 1] = 0xfe;
      Mess_print(60, Ending_mes_line * 13 + 32, Ending_mes_buf, 0x4004);
      if (!Ending_mes_cnt) {
        if (Ending_mes_buf[Ending_mes_ch]) {
          Snd_se_stad(0x2220000, 0);
        } else {
          Snd_se_stad(0x2240000, 0);
        }
      }
      if (Ending_mes_cnt < 1) {
        Ending_mes_buf[Ending_mes_ch] = 0xfe;
      }
      Mess_print(60, Ending_mes_line * 13 + 32, Ending_mes_buf, 0x4002);
      if (++Ending_mes_cnt > Ending_mes_time[Ending_mes_idx]) {
        Ending_mes_idx++;
        Ending_mes_ch++;
        Ending_mes_cnt = 0;
      }
      break;
    case 2:
      if (++Ending_mes_cnt > 20) {
        Ending_mes_cnt = 0;
        Ending_mes_rtn = 0;
      }
      break;
    case 3:
      Ending_mes_cnt = 60;
      Ending_mes_rtn = 4;
    case 4:
      if (--Ending_mes_cnt == 0) {
        if (Ending_mes_add == 0) {
          if (!Ending_mes_page) {
            Ending_mes_add = 0x400;
          } else {
            Ending_mes_add = 0x80;
          }
        }
        Ending_mes_rtn = 5;
      }
      break;
    case 5:
      if (Fade_status(0)) {
        goto next;
      }
      break;
  }
  for (Ending_mes_i = 0; Ending_mes_i < Ending_mes_line; Ending_mes_i++) {
    if (Ending_mes_tbl[Ending_mes_i + Ending_mes_ofs]) {
      Mess_print(60, Ending_mes_i * 13 + 32, Ending_mes_tbl[Ending_mes_i + Ending_mes_ofs], 0x4002);
    }
  }
  Ending_mes_draw();
  Task_sleep(1);
  return;
next:
  if (!Ending_mes_page) {
    if (G.Ex_level == 3) {
      Fade_set(0x203, -0x100, 7, 0xb);
    }
    Fade_set(0x200, 0, 7, 0);
    Ending_mes_rtn = 0;
    Ending_mes_line = 0;
    Ending_mes_ch = 0;
    Ending_mes_cnt = 0;
    Ending_mes_idx = 0;
    Ending_mes_kido = 0;
    Ending_mes_add = 0;
    Ending_mes_page = 1;
    Ending_mes_ofs = 11;
    goto loop;
  }
  Ending_exit();
}

void Ending_mes_draw(void) {
  POLY_FT4 *p;
  STAFF_TEX *pS;
  STAFF_ITEM *pE;
  ulong i;
  short X;
  short Y;
  POLY_FT4 *pF;
  short u1;
  short v3;
  short x3;
  short y3;

  pF = Ending_ft4[G.Cbuf_id];
  pE = pEnding_mes_ent;
  i = 12;
  do {
    i--;
    if (pE->Flg & 1) {
      pS = &Ending_mes_spr[pE->Spr_no];
      X = pE->x;
      Y = pE->y;
      p = pF;
      x3 = X + pS->W;
      y3 = Y + pS->H;
      u1 = pS->U + pS->Du;
      v3 = pS->V + pS->Dv;
      *(ulong *)&p->r0 = Swap32(0x2e808080);
      p->x0 = X;
      p->y0 = Y;
      p->u0 = pS->U;
      p->v0 = pS->V;
      p->x1 = x3;
      p->y1 = Y;
      p->u1 = u1;
      p->v1 = pS->V;
      p->clut = GetClut(pS->Cx << 4, pS->Cy);
      p->tpage = GetTPage(0, 0, pS->Tp << 6, 0);
      p->x2 = X;
      p->y2 = y3;
      p->u2 = pS->U;
      p->v2 = v3;
      p->x3 = x3;
      p->y3 = y3;
      p->u3 = u1;
      p->v3 = v3;
      p->clut = 0;
      p->code = 0;
      pF++;
    }
    pE++;
  } while (i);
}

void Ending_mes_ent_set(ulong Mask, uchar Val, uchar Clr) {
  STAFF_ITEM *p = pEnding_mes_ent;
  ulong i;

  i = 0;
  do {
    if ((Mask >> i) & 1) {
      p->Flg = Val;
    } else if (Clr) {
      p->Flg = 0;
    }
    if (p->Attr & 0x20) {
      p->Flg = 0;
    }
    i++;
    p++;
  } while (i < 12);
}
