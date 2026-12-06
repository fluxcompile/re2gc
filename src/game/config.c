#include "re2.h"
#include "d_put.h"
#include "gx_func.h"
#include "hsd_func.h"
#include "main.h"
#include "mc_card.h"
#include "moji.h"
#include "msl_func.h"
#include "os_func.h"
#include "pad.h"
#include "prim.h"
#include "screens.h"
#include "sound.h"
#include "spr.h"
#include "sub.h"
#include "sys.h"
#include "system.h"
#include "tera.h"

/* Option (config) screen. */

/* Option settings as kept in the system save data. */
typedef struct CONFIG_DATA {
  uchar Key_idx;          /* 0x00 */
  uchar pad1;             /* 0x01 */
  short Sound_mode;       /* 0x02 */
  uchar Volume_bgm;       /* 0x04 */
  uchar Volume_se;        /* 0x05 */
  uchar Flg;              /* 0x06 */
  uchar Option_flg;       /* 0x07 */
} CONFIG_DATA;

void Spr_sprt_put(SPRT *pS, long a, long b, long c);
void D_put_spr_uv_set(float *pUv);

char Config_con0_name[] = "common/config/con0u.tim";
char Config_src_name[] = "config.c";

void Config_main(void);
void Config_init(void);
void Config_exit(void);
void Config_room_push(void);
void Config_room_pop(void);
void Config_bgm_put(long x, long y, long Sel);
void Config_sound_trans(long Sel);
void Config_default_put(long x, long y, long Yes);
void Config_scrl_trans(void);
void Config_key_put(long x, long y, long Sel);
void Config_key_type_put(long x, long y, long Sel);
void Config_screen_put(long x, long y, long Sel);
void Config_sound_put(long x, long y, long Sel);
void Config_vib_put(long x, long y, long Sel);
void Config_slash_put(long x, long y, long Sel);
void Config_on_put(long x, long y, long Mode, long Sel);
void Config_off_put(long x, long y, long Mode, long Sel);
void Config_mono_put(long x, long y, long Mode, long Sel);
void Config_stereo_put(long x, long y, long Mode, long Sel);
void Config_exit_put(long x, long y, long Sel);
void Config_chara_put(long x, long y, long Sel);
void Config_reset_put(long x, long y, long Sel);
void Config_yes_put(long x, long y, long Mode, long Sel);
void Config_no_put(long x, long y, long Mode, long Sel);
void Config_se_put(long x, long y, long Sel);

void Config_reboot(void);
void Config_main_trans(long Sel, long Yes);

char Config_con1_name[] = "common/config/con1u.tim";
char Config_con_a_name[] = "common/config/con_au.tim";
char Config_con_b_name[] = "common/config/con_bu.tim";
char Config_con_c_name[] = "common/config/con_cu.tim";
char Config_moni1_name[] = "common/config/moni1u.tim";
char Config_moni2_name[] = "common/config/moni2.tpl";
char Config_moni3_name[] = "common/config/moni3u.tim";
char Config_moni4_name[] = "common/config/moni4u.tim";

long Config_timer = 0;     /* timer */
long D_config_1BDBC = 0;
void *pConfig_tpl = 0;    /* tpl */
long D_config_1BDC4 = 0;
long Config_reboot_flg = 0;     /* reset request */
long Config_reboot_rtn = 0;
uchar Config_rtn[1];    /* Routine */
uchar Config_rep_cnt;       /* key repeat counter */
long Config_bgm_vol[3];
long Config_bgm_vol2[2];
long Config_game_flg;
long Config_main_cur;
long Config_cursor;        /* cursor */
long Config_val;
uchar Config_val2[2];
long Config_yes;        /* yes/no */
GXTexObj Config_texobj;   /* texture object */
uchar Config_bright_bak;
uchar Config_scrl_bak;       /* saved Main.Scrl_type */
ushort Config_room_flg_bak;      /* saved G.Room_player_flg */
uchar D_config_1BE24[0xE0C]; /* unused */

void Config_game(void) {
  switch (pCtcb->Routine) {
    case 0:
      Config_room_push();
      Config_init();
      if (!pCtcb->Stop) {
        pCtcb->Routine = 1;
      }
      break;
    case 1:
      Config_main();
      if (!pCtcb->Stop) {
        Task_sleep(1);
      }
      break;
    case 2:
      Config_exit();
      Config_room_pop();
      if (!pCtcb->Stop) {
        pCtcb->Routine = 0;
      }
      break;
  }
}

void Config_title(void) {
  switch (pCtcb->Routine) {
    case 0:
      Config_init();
      if (!pCtcb->Stop) {
        pCtcb->Routine = 1;
      }
      break;
    case 1:
      Config_main();
      if (!pCtcb->Stop) {
        Task_sleep(1);
      }
      break;
    case 2:
      Config_exit();
      if (!pCtcb->Stop) {
        pCtcb->Routine = 0;
      }
      break;
  }
}

#define RTN Config_rtn[0]
#define REP Config_rep_cnt
#define FADE_DONE (Sys_work.Fade_lv == 0 || Sys_work.Fade_lv == 0xff)
#define UP(b) ((G.Padd_trg & (b)) || ((G.System_flg & SYS_PAD_REPEAT) && (G.Padd & (b))))

void Config_main(void) {
  GLOBAL *pG = &G;
  long i;

  if (Config_reboot_flg == 1) {
    Config_reboot();
    return;
  }
  switch (RTN) {
    case 0:
      if (!Fade_status(0)) {
        (void)0;
        break;
      }
      REP = 0;
      RTN = 1;
      for (i = 0; i < 3; i++) {
        Config_bgm_vol[i] = Snd_vol_get(5, i);
      }
      for (i = 0; i < 2; i++) {
        Config_bgm_vol2[i] = Snd_vol_get(6, i);
      }
      if (G.Option_flg == 0) {
        G.Option_flg = 0x80;
      }
      if (Config_game_flg) {
        Pad_mode_select(1);
      }
      if ((G.System_flg & SYS_SURVIVOR) || (G.System_flg & SYS_EX)) {
        Config_main_cur = 1;
      } else {
        Config_main_cur = 0;
      }
      Sys_work.Fade_lv = 0xff;
      Sys_work.Fade_flg = 0xc;
      break;
    case 1:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        Config_cursor = 0;
        RTN = 9;
      }
      break;
    case 9:
      if (Sys_work.Fade_lv != 0) {
        break;
      }
      if (Config_timer == 0) {
        if (UP(0x1000)) {
          if ((G.System_flg & SYS_SURVIVOR) || (G.System_flg & SYS_EX)) {
            if (Config_main_cur > 1) {
              Snd_se_stad(0x4040000, 0);
              Config_main_cur--;
            }
          } else {
            if (Config_main_cur > 0) {
              Snd_se_stad(0x4040000, 0);
              Config_main_cur--;
            }
          }
        } else if (UP(0x4000)) {
          if (Config_main_cur < 6) {
            Snd_se_stad(0x4040000, 0);
            Config_main_cur++;
          }
        }
        if (G.Padd_trg & PADD_A) {
          RTN = Config_main_cur + 2;
          if (RTN == 8) {
            Snd_se_stad(0x4050000, 0);
          } else {
            Snd_se_stad(0x4060000, 0);
            switch (RTN) {
              default:
                Sys_work.Fade_lv = 0x10;
                Sys_work.Fade_flg = 7;
                break;
              case 3:
              case 6:
                Sys_work.Fade_lv = 0x10;
                Sys_work.Fade_flg = 0xc;
                break;
            }
          }
        }
        if (G.Padd_trg & (PADD_START | PADD_B)) {
          Snd_se_stad(0x4050000, 0);
          RTN = 0x1b;
          Fade_set(0x200, 0x400, 7, 1);
          break;
        }
      }
      if (Config_timer < 0) {
        Config_timer = 0;
      } else if (Config_timer > 0) {
        Config_timer--;
      }
      break;
    case 3:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        if (Snd_file_load(Config_con0_name, BG_ADR, 4) == 0) {
          Load_error(Config_src_name, 0x2f4);
          return;
        }
        Tera_tex_load(0x1b, BG_ADR, 1, -0x7fe0);
        if (Snd_file_load(Config_con1_name, BG_ADR, 4) == 0) {
          Load_error(Config_src_name, 0x2f9);
          return;
        }
        Tera_tex_load(0x1c, BG_ADR, 1, -0x7fa0);
        if (Snd_file_load(Config_con_a_name, BG_ADR, 4) == 0) {
          Load_error(Config_src_name, 0x2fe);
          return;
        }
        Tera_tex_load(0x1d, BG_ADR, 1, -0x7f60);
        if (Snd_file_load(Config_con_b_name, BG_ADR, 4) == 0) {
          Load_error(Config_src_name, 0x303);
          return;
        }
        Tera_tex_load(0x1e, BG_ADR, 1, -0x7f20);
        if (Snd_file_load(Config_con_c_name, BG_ADR, 4) == 0) {
          Load_error(Config_src_name, 0x308);
          return;
        }
        Tera_tex_load(0x1f, BG_ADR, 1, -0x7ee0);
        Bg_set_mode(2, 0);
        Config_cursor = 0;
        Config_val = Main.Key_idx;
        Config_val2[0] = G.Sound_mode & 0x40;
        RTN = 10;
      }
      break;
    case 10:
      if (Sys_work.Fade_lv != 0) {
        break;
      }
      if (G.Padd_trg & PADD_UP) {
        if (Config_cursor != 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 0;
        }
      } else if (G.Padd_trg & PADD_DOWN) {
        if (Config_cursor == 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 1;
        }
      }
      if ((Pad_status[0].Button & PAD_TRIGGER_R) && Config_game_flg) {
        if (Pad_status[0].Down & PAD_TRIGGER_Z) {
          REP++;
        }
        if (REP >= 10) {
          G.Sound_mode ^= 0x20;
          if (G.Sound_mode & 0x20) {
            Snd_se_stad(0x4060000, 0);
            pG->Weapon_mugen |= 0xffffdf00;
          } else {
            pG->Weapon_mugen &= 0x2001;
          }
          REP = 0;
        }
      } else if (REP != 0) {
        REP = 0;
      }
      if (Config_cursor) {
        if (G.Padd_trg & PADD_LEFT) {
          if (!(Config_val2[0] & 0x40)) {
            Snd_se_stad(0x4040000, 0);
            Config_val2[0] |= 0x40;
          }
        } else if (G.Padd_trg & PADD_RIGHT) {
          if (Config_val2[0] & 0x40) {
            Snd_se_stad(0x4040000, 0);
            Config_val2[0] &= ~0x40;
          }
        }
      } else {
        if (G.Padd_trg & PADD_LEFT) {
          if (Config_val > 0) {
            Snd_se_stad(0x4040000, 0);
            Config_val--;
          }
        } else if (G.Padd_trg & PADD_RIGHT) {
          if (Config_val < 2) {
            Snd_se_stad(0x4040000, 0);
            Config_val++;
          }
        }
      }
      if (G.Padd_trg & (PADD_Y | PADD_X)) {
        RTN = 11;
        Config_yes = 0;
        break;
      }
      if (G.Padd_trg & (PADD_B | PADD_A)) {
        if (G.Padd_trg & PADD_B) {
          Snd_se_stad(0x4050000, 0);
        } else {
          Snd_se_stad(0x4060000, 0);
          Main.Key_idx = Config_val;
          G.Sound_mode = (G.Sound_mode & ~0x40) | Config_val2[0];
        }
        RTN = 12;
        Sys_work.Fade_lv = 0x10;
        Sys_work.Fade_flg = 0xc;
      }
      break;
    case 11:
      if (G.Padd_trg & PADD_LEFT) {
        if (Config_yes == 0) {
          Snd_se_stad(0x4040000, 0);
          Config_yes = 1;
        }
      } else if (G.Padd_trg & PADD_RIGHT) {
        if (Config_yes != 0) {
          Snd_se_stad(0x4040000, 0);
          Config_yes = 0;
        }
      }
      if (G.Padd_trg & (PADD_B | PADD_A)) {
        if (Config_yes == 0 || (G.Padd_trg & PADD_B)) {
          Snd_se_stad(0x4050000, 0);
        } else {
          Snd_se_stad(0x4060000, 0);
          Config_val = 0;
          Main.Key_idx = Config_val;
          Config_val2[0] = 0;
          G.Sound_mode &= ~0x40;
        }
        D_put_text_select(0);
        D_put_text_flg_on(0x80);
        D_put_text_flg_on(0);
        RTN = 10;
      }
      break;
    case 12:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        RTN = 1;
        Spr_tex_free(0x1b);
        Spr_tex_free(0x1c);
        Spr_tex_free(0x1d);
        Spr_tex_free(0x1e);
        Spr_tex_free(0x1f);
        Bg_set_mode(2, 0);
      }
      break;
    case 6:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        if (Snd_file_load(Config_moni1_name, BG_ADR, 4) == 0) {
          Load_error(Config_src_name, 0x39e);
          return;
        }
        Tera_tex_load(0x1b, BG_ADR, 1, -0x7fe0);
        Sys_work.Flg |= SYSF_NO_RESET;
        TEXGetPalette((struct TEXPalette **)&pConfig_tpl, Config_moni2_name);
        TEXGetGXTexObjFromPalette(pConfig_tpl, &Config_texobj, 0);
        if (Snd_file_load(Config_moni3_name, BG_ADR, 4) == 0) {
          Load_error(Config_src_name, 0x3ad);
          return;
        }
        Tera_tex_load(0x1d, BG_ADR, 1, -0x7f60);
        if (Snd_file_load(Config_moni4_name, BG_ADR, 4) == 0) {
          Load_error(Config_src_name, 0x3b2);
          return;
        }
        Tera_tex_load(0x1e, BG_ADR, 1, -0x7f20);
        Bg_set_mode(2, 0);
        Config_cursor = 0;
        Config_bright_bak = G.Option_flg;
        RTN = 16;
      }
      break;
    case 16:
      if (Sys_work.Flg & SYSF_RESET) {
        TEXReleasePalette((struct TEXPalette **)&pConfig_tpl, 0);
        Sys_work.Flg &= ~SYSF_NO_RESET;
      }
      if (Sys_work.Fade_lv != 0) {
        break;
      }
      if (G.Padd_trg & PADD_LEFT) {
        if (Config_cursor != 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 0;
        }
      } else if (G.Padd_trg & PADD_RIGHT) {
        if (Config_cursor == 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 1;
        }
      }
      if (Config_cursor) {
        if (UP(0x1000)) {
          if (G.Option_flg < 0x94) {
            Snd_se_stad(0x4040000, 0);
            G.Option_flg++;
          }
        } else if (UP(0x4000)) {
          if (G.Option_flg > 0x62) {
            Snd_se_stad(0x4040000, 0);
            G.Option_flg--;
          }
        }
        if (G.Padd_trg & (PADD_B | PADD_A)) {
          if (G.Padd_trg & PADD_B) {
            Snd_se_stad(0x4050000, 0);
            G.Option_flg = Config_bright_bak;
          } else {
            Snd_se_stad(0x4060000, 0);
          }
          RTN = 18;
          Sys_work.Fade_lv = 0x10;
          Sys_work.Fade_flg = 0xc;
          break;
        }
        if (G.Padd_trg & (PADD_Y | PADD_X)) {
          RTN = 17;
          Config_yes = 0;
        }
      } else if (G.Padd_trg & PADD_B) {
        Snd_se_stad(0x4050000, 0);
        G.Option_flg = Config_bright_bak;
        RTN = 18;
        Sys_work.Fade_lv = 0x10;
        Sys_work.Fade_flg = 0xc;
      }
      break;
    case 17:
      if (Sys_work.Flg & SYSF_RESET) {
        TEXReleasePalette((struct TEXPalette **)&pConfig_tpl, 0);
        Sys_work.Flg &= ~SYSF_NO_RESET;
      }
      if (G.Padd_trg & PADD_LEFT) {
        if (Config_yes == 0) {
          Snd_se_stad(0x4040000, 0);
          Config_yes = 1;
        }
      } else if (G.Padd_trg & PADD_RIGHT) {
        if (Config_yes != 0) {
          Snd_se_stad(0x4040000, 0);
          Config_yes = 0;
        }
      }
      if (G.Padd_trg & (PADD_B | PADD_A)) {
        if (Config_yes == 0 || (G.Padd_trg & PADD_B)) {
          Snd_se_stad(0x4050000, 0);
        } else {
          Snd_se_stad(0x4060000, 0);
          G.Option_flg = 0x80;
        }
        D_put_text_select(0);
        D_put_text_flg_on(0x80);
        D_put_text_flg_on(0);
        RTN = 16;
      }
      break;
    case 18:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        RTN = 1;
        Spr_tex_free(0x1b);
        TEXReleasePalette((struct TEXPalette **)&pConfig_tpl, 0);
        Spr_tex_free(0x1d);
        Spr_tex_free(0x1e);
        Bg_set_mode(2, 0);
        Sys_work.Flg &= ~SYSF_NO_RESET;
      }
      break;
    case 5:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        Bg_set_mode(2, 0);
        Config_cursor = 0;
        RTN = 19;
        Config_val = Snd_out_mode;
        Config_val2[0] = Volume_Bgm;
        Config_val2[1] = Volume_Se;
      }
      break;
    case 19:
      if (Sys_work.Fade_lv != 0) {
        break;
      }
      if (UP(0x1000)) {
        if (Config_cursor == 0) {
          break;
        }
        Snd_se_stad(0x4040000, 0);
        Config_cursor--;
      } else if (UP(0x4000)) {
        if (Config_cursor == 3) {
          break;
        }
        Snd_se_stad(0x4040000, 0);
        Config_cursor++;
      }
      if (UP(0x8000)) {
        switch (Config_cursor) {
          case 0:
            if (Snd_out_mode != 2) {
              Snd_se_stad(0x4040000, 0);
              Snd_out_mode = 2;
              Sound_mode_set(Snd_out_mode);
            }
            break;
          case 1:
            if (Volume_Bgm != 0) {
              Snd_se_stad(0x4040000, 0);
              if (G.Padd_trg & PADD_LEFT) {
                REP = 0;
              }
              if (REP > 9) {
                Volume_Bgm -= 10;
              } else {
                Volume_Bgm--;
                REP++;
              }
              if (Volume_Bgm > 100) {
                Volume_Bgm = 0;
              }
              for (i = 0; i < 3; i++) {
                if (Config_bgm_vol[i]) {
                  Snd_vol_set(5, i, Config_bgm_vol[i]);
                }
              }
              for (i = 0; i < 2; i++) {
                if (Config_bgm_vol2[i]) {
                  Snd_vol_set(6, i, Config_bgm_vol2[i]);
                }
              }
            }
            break;
          case 2:
            if (Volume_Se != 0) {
              Snd_se_stad(0x4040000, 0);
              if (G.Padd_trg & PADD_LEFT) {
                REP = 0;
              }
              if (REP > 9) {
                Volume_Se -= 10;
              } else {
                Volume_Se--;
                REP++;
              }
              if (Volume_Se > 100) {
                Volume_Se = 0;
              }
            }
            break;
        }
      }
      if (UP(0x2000)) {
        switch (Config_cursor) {
          case 0:
            if (Snd_out_mode != 1) {
              Snd_se_stad(0x4040000, 0);
              Snd_out_mode = 1;
              Sound_mode_set(Snd_out_mode);
            }
            break;
          case 1:
            if (Volume_Bgm < 100) {
              Snd_se_stad(0x4040000, 0);
              if (G.Padd_trg & PADD_RIGHT) {
                REP = 0;
              }
              if (REP > 9) {
                Volume_Bgm += 10;
              } else {
                Volume_Bgm++;
                REP++;
              }
              if (Volume_Bgm > 100) {
                Volume_Bgm = 100;
              }
              for (i = 0; i < 3; i++) {
                if (Config_bgm_vol[i]) {
                  Snd_vol_set(5, i, Config_bgm_vol[i]);
                }
              }
              for (i = 0; i < 2; i++) {
                if (Config_bgm_vol2[i]) {
                  Snd_vol_set(6, i, Config_bgm_vol2[i]);
                }
              }
            }
            break;
          case 2:
            if (Volume_Se < 100) {
              Snd_se_stad(0x4040000, 0);
              if (G.Padd_trg & PADD_RIGHT) {
                REP = 0;
              }
              if (REP > 9) {
                Volume_Se += 10;
              } else {
                Volume_Se++;
                REP++;
              }
              if (Volume_Se > 100) {
                Volume_Se = 100;
              }
            }
            break;
        }
      }
      if (G.Padd_trg & (PADD_B | PADD_A)) {
        if (G.Padd_trg & PADD_B) {
          Snd_se_stad(0x4050000, 0);
          Snd_out_mode = Config_val;
          Sound_mode_set(Snd_out_mode);
          Volume_Bgm = Config_val2[0];
          Volume_Se = Config_val2[1];
          for (i = 0; i < 3; i++) {
            if (Config_bgm_vol[i]) {
              Snd_vol_set(5, i, Config_bgm_vol[i]);
            }
          }
          for (i = 0; i < 2; i++) {
            if (Config_bgm_vol2[i]) {
              Snd_vol_set(6, i, Config_bgm_vol2[i]);
            }
          }
        } else {
          Snd_se_stad(0x4060000, 0);
        }
        RTN = 20;
        Sys_work.Fade_lv = 0x10;
        Sys_work.Fade_flg = 7;
      }
      break;
    case 20:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        Config_cursor = 0;
        RTN = 1;
      }
      break;
    case 4:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        Bg_set_mode(2, 0);
        RTN = 13;
        Config_cursor = 1;
        Config_val2[0] = G.Sound_mode & SOUND_RUMBLE_OFF;
        if (Config_val2[0] == 0) {
          Config_yes = 1;
        } else {
          Config_yes = 0;
        }
      }
      break;
    case 13:
      if (Sys_work.Fade_lv != 0) {
        break;
      }
      if (G.Padd_trg & PADD_UP) {
        if (Config_cursor == 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 1;
        }
      } else if (G.Padd_trg & PADD_DOWN) {
        if (Config_cursor != 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 0;
        }
      }
      if (Config_cursor) {
        if (G.Padd_trg & PADD_RIGHT) {
          if (Config_yes != 0) {
            Snd_se_stad(0x4040000, 0);
            Config_yes = 0;
            Config_val2[0] |= 0x80;
          }
        } else if (G.Padd_trg & PADD_LEFT) {
          if (Config_yes == 0) {
            Snd_se_stad(0x4040000, 0);
            Config_yes = 1;
            if (D_config_1BDC4 == 0) {
              Config_val2[0] &= ~0x80;
            } else {
              Config_val2[0] |= 0x80;
            }
          }
        }
      }
      if (G.Padd_trg & (PADD_B | PADD_A)) {
        if (G.Padd_trg & PADD_B) {
          Snd_se_stad(0x4050000, 0);
          RTN = 15;
          Sys_work.Fade_lv = 0x10;
          Sys_work.Fade_flg = 7;
          break;
        }
        Snd_se_stad(0x4060000, 0);
        G.Sound_mode = (G.Sound_mode & ~SOUND_RUMBLE_OFF) | Config_val2[0];
        if (!(G.Sound_mode & SOUND_RUMBLE_OFF)) {
          Rumble_pulse(0xf, 0);
          Rumble_set(0xf, 0xff, 0);
          Config_timer = 0x19;
          RTN = 14;
          break;
        }
        RTN = 15;
        Sys_work.Fade_lv = 0x10;
        Sys_work.Fade_flg = 7;
      }
      break;
    case 14:
      Config_timer--;
      if (Config_timer == 0) {
        RTN = 15;
        Sys_work.Fade_lv = 0x10;
        Sys_work.Fade_flg = 7;
      }
      break;
    case 15:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        Config_cursor = 0;
        RTN = 1;
      }
      break;
    case 2:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        Bg_set_mode(2, 0);
        Config_cursor = 1;
        Config_yes = 0;
        RTN = 21;
      }
      break;
    case 21:
      if (Sys_work.Fade_lv != 0) {
        break;
      }
      if (G.Padd_trg & PADD_UP) {
        if (Config_cursor == 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 1;
        }
      } else if (G.Padd_trg & PADD_DOWN) {
        if (Config_cursor != 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 0;
        }
      }
      if (Config_cursor) {
        if (G.Padd_trg & PADD_RIGHT) {
          if (Config_yes != 0) {
            Snd_se_stad(0x4040000, 0);
            Config_yes = 0;
          }
        } else if (G.Padd_trg & PADD_LEFT) {
          if (Config_yes == 0) {
            Snd_se_stad(0x4040000, 0);
            Config_yes = 1;
          }
        }
      }
      if (G.Padd_trg & (PADD_B | PADD_A)) {
        if (Config_cursor == 0 || Config_yes == 0 || (G.Padd_trg & PADD_B)) {
          Snd_se_stad(0x4050000, 0);
          RTN = 22;
        } else {
          Snd_se_stad(0x4060000, 0);
          RTN = 23;
          Config_timer = 0x2d;
        }
        Sys_work.Fade_lv = 0x10;
        Sys_work.Fade_flg = 7;
      }
      break;
    case 22:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        Config_yes = 0;
        Config_cursor = 0;
        RTN = 1;
      }
      break;
    case 23:
      Config_timer--;
      if (FADE_DONE) {
        if (Config_timer <= 0) {
          RTN = 0;
          Config_cursor = 0;
          Config_yes = 0;
          Game_reset();
          Sys_work.Routine = -1;
          Sys_work.Sys_mode = 3;
        }
      }
      break;
    case 7:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        Bg_set_mode(2, 0);
        Config_cursor = 1;
        Config_yes = 0;
        RTN = 24;
      }
      break;
    case 24:
      if (Sys_work.Fade_lv != 0) {
        break;
      }
      if (G.Padd_trg & PADD_UP) {
        if (Config_cursor == 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 1;
        }
      } else if (G.Padd_trg & PADD_DOWN) {
        if (Config_cursor != 0) {
          Snd_se_stad(0x4040000, 0);
          Config_cursor = 0;
        }
      }
      if (Config_cursor) {
        if (G.Padd_trg & PADD_RIGHT) {
          if (Config_yes != 0) {
            Snd_se_stad(0x4040000, 0);
            Config_yes = 0;
          }
        } else if (G.Padd_trg & PADD_LEFT) {
          if (Config_yes == 0) {
            Snd_se_stad(0x4040000, 0);
            Config_yes = 1;
          }
        }
      }
      if (G.Padd_trg & (PADD_B | PADD_A)) {
        if (Config_cursor == 0 || Config_yes == 0 || (G.Padd_trg & PADD_B)) {
          Snd_se_stad(0x4050000, 0);
          RTN = 25;
        } else {
          Snd_se_stad(0x4060000, 0);
          RTN = 26;
          Config_timer = 0x2d;
        }
        Sys_work.Fade_lv = 0x10;
        Sys_work.Fade_flg = 7;
      }
      break;
    case 25:
      if (FADE_DONE) {
        Sys_work.Fade_flg |= 0x10;
        Config_cursor = 0;
        Config_yes = 0;
        RTN = 1;
      }
      break;
    case 26:
      Config_timer--;
      if (FADE_DONE) {
        if (Config_timer <= 0) {
          RTN = 0;
          Config_cursor = 0;
          Config_yes = 0;
          Game_reset();
        }
      }
      break;
    case 8:
      RTN = 0x1b;
      Fade_set(0x200, 0x400, 7, 1);
      break;
    case 27:
      if (Fade_status(0)) {
        Draw_wait_set(6);
        RTN = 0x1c;
      }
      break;
    case 28:
      if (Config_game_flg) {
        Pad_mode_select(2);
      }
      RTN = 0;
      pCtcb->Routine = 2;
      return;
  }
  Config_main_trans(Config_cursor, Config_yes);
}

void Config_init(void) {
  long Cbuf_id;

  Sys_work.Fade_lv = Sys_work.Fade_flg = 0;
  Task_suspend(0);
  Ambient_scale_set(0x4f, 0x4f, 0x4f);
  Cbuf_id = G.Cbuf_id;
  G.Cbuf_id = 0;
  Fade_adjust(0, 0x7fff, 0, 0);
  G.Cbuf_id = 1;
  Fade_adjust(0, 0x7fff, 0, 0);
  G.Cbuf_id = (uchar)Cbuf_id;
  Config_scrl_bak = Main.Scrl_type;
  Main.Scrl_type = 0;
  Pad_rep_set(0xf000, 0x40c);
  Main.Vloop = 0;
  Config_rtn[0] = 0;
  if (Snd_file_load("common/datu/moji1.tim", BG_ADR, 4) == 0) {
    Load_error(Config_src_name, 1495);
    return;
  }
  Spr_tim_load(BG_ADR, 0x1a, 1);
  Bg_set_mode(2, 0);
  Fade_set(0x200, -0x1800, 7, 1);
  Rumble_clear();
  Pad_rumble_off();
}

void Config_exit(void) {
  Main.Scrl_type = Config_scrl_bak;
  Config_data_set((CONFIG_DATA *)Config_data, Main.Key_idx, Snd_out_mode, Volume_Bgm, Volume_Se, G.Sound_mode,
      G.Option_flg);
  if (G.Sound_mode & 0x40) {
    G.Weapon_mugen &= ~1;
  } else {
    G.Weapon_mugen |= 1;
  }
  G.Key_idx = Main.Key_idx;
  Config_chg_hook();
  Spr_tex_free(0x1a);
  Task_signal(0);
  Task_exit();
}

void Config_room_push(void) {
  Config_room_flg_bak = G.Room_player_flg;
}

void Config_room_pop(void) {
  G.Room_player_flg = Config_room_flg_bak;
  Bg_load();
  Main.Vloop = 2;
  Main.Bg_chg_flg = 2;
  Bg_set_mode(0, 0);
}

void Config_color_set(SPRT *pS, long Mode, long Sel) {
  long c;

  switch (Mode) {
    default:
      switch (Sel) {
        default:
          pS->r0 = 0x60;
          pS->g0 = 0x60;
          pS->b0 = 0x70;
          pS->code = 2;
          pS->tag = 0;
          break;
        case 1:
          pS->r0 = 0x80;
          pS->g0 = 0x80;
          pS->b0 = 0x80;
          pS->code = 0;
          pS->tag = 0;
          break;
        case 2:
          pS->r0 = 0x40;
          pS->g0 = 0x40;
          pS->b0 = 0x80;
          pS->code = 2;
          pS->tag = 0;
          break;
      }
      break;
    case 1:
      switch (Sel) {
      case 0:
        pS->r0 = 0x60;
        pS->g0 = 0x60;
        pS->b0 = 0x70;
        pS->code = 2;
        pS->tag = 0;
        break;
      default:
        c = (Sys_work.Pad_frame * 2) & 0x7f;
        if (c > 0x40) {
          pS->r0 = 0xc0 - c;
          pS->g0 = 0xc0 - c;
          pS->b0 = 0xc0 - c;
        } else {
          pS->r0 = c + 0x40;
          pS->g0 = c + 0x40;
          pS->b0 = c + 0x40;
        }
        pS->code = 0;
        pS->tag = 0;
        break;
      }
      break;
    case 2:
      pS->r0 = 0x80;
      pS->g0 = 0x80;
      pS->b0 = 0x80;
      pS->code = 0;
      pS->tag = 0;
      break;
  }
}

/* Converts an ASCII string to font codes in place. */
void Config_moji_conv(char *p) {
  uchar c;

  while ((c = *p) != 0) {
    switch (c) {
      default:
        if (c >= 0x61) {
          *p = c - 0x24;
        } else if (c >= 0x5b) {
          switch (c) {
            case 0x5b:
              *p = 0x39;
              break;
            case 0x5c:
              break;
            case 0x5d:
              *p = 0x37;
              break;
          }
        } else if (c >= 0x41) {
          *p = c - 0x24;
        } else if (c >= 0x3a) {
          switch (c) {
            case 0x3a:
              *p = 0x16;
              break;
            case 0x3b:
              break;
            case 0x3d:
              break;
            case 0x3e:
              *p = 2;
              break;
            case 0x3c:
              *p = 0xb;
              break;
            case 0x3f:
              *p = 0x1b;
              break;
          }
        } else if (c >= 0x30) {
          *p = c - 0x24;
        }
        break;
      case 0x2c:
        *p = 0x18;
        break;
      case 0x2e:
        *p = 1;
        break;
      case 0x28:
        *p = 5;
        break;
      case 0x29:
        *p = 6;
        break;
      case 0x21:
        *p = 0x1a;
        break;
      case 0x20:
        *p = 0;
        break;
      case -0x5b:
        *p = 0x3c;
        break;
      case 0x2d:
        *p = 0x3b;
        break;
      case 0x27:
        *p = 0x3a;
        break;
      case 0x2f:
        *p = 0x38;
        break;
      case 0xa:
        *p = 0xfe;
        p[1] = 0;
        break;
    }
    p++;
  }
}

char Config_title_str[] = "OPTION\n";

void Config_screen_trans(long Flg) {
  float Uv[8];
  char Buf[16];
  long w;
  long y;
  float f;

  w = 0x40;
  y = 0x1c;
  f = 0.03125f;
  Uv[0] = 0.0f;
  Uv[1] = 0.0f;
  Uv[2] = 0.5f;
  Uv[3] = 0.0f;
  Uv[4] = 0.5f;
  Uv[5] = 0.5f;
  Uv[6] = 0.0f;
  Uv[7] = 0.5f;
  D_put_spr_start(0, 0x1b, 8);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xb024);
  D_put_spr_pos_set(0, y);
  D_put_spr_size_set(w + 0x100, 0x20);
  D_put_spr_uv_set(Uv);
  if (Flg) {
    D_put_spr_rgb_set(0x40, 0x40, 0x40);
  }
  D_put_spr_end();
  Uv[0] = 0.5f;
  Uv[1] = 0.0f;
  Uv[2] = 1.0f;
  Uv[3] = 0.0f;
  Uv[4] = 1.0f;
  Uv[5] = 0.5f;
  Uv[6] = 0.5f;
  Uv[7] = 0.5f;
  D_put_spr_start(0, 0x1b, 8);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xb024);
  D_put_spr_pos_set(0x140, y);
  D_put_spr_size_set(w + 0x100, 0x20);
  D_put_spr_uv_set(Uv);
  if (!Flg) {
    D_put_spr_rgb_set(0x40, 0x40, 0x40);
  }
  D_put_spr_end();
  if (Flg) {
    Uv[0] = 0.0f;
    Uv[1] = 0.5f;
    Uv[2] = f;
    Uv[3] = 0.5f;
    Uv[4] = f;
    Uv[5] = 1.0f;
    Uv[6] = 0.0f;
    Uv[7] = 1.0f;
  } else {
    Uv[0] = f;
    Uv[1] = 0.5f;
    Uv[2] = 2.0f * f;
    Uv[3] = 0.5f;
    Uv[4] = 2.0f * f;
    Uv[5] = 1.0f;
    Uv[6] = f;
    Uv[7] = 1.0f;
  }
  D_put_spr_start(0, 0x1b, 8);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xb024);
  if (Flg) {
    D_put_spr_pos_set(w + 0xec, y);
  } else {
    D_put_spr_pos_set(w + 0x104, y);
  }
  D_put_spr_size_set(0x10, 0x20);
  D_put_spr_uv_set(Uv);
  D_put_spr_end();
  D_put_spr_start(0, 0, 7);
  D_put_spr_flg_on(0xa044);
  D_put_spr_texobj_set(&Config_texobj);
  D_put_spr_pos_set(0, y + 0x20);
  D_put_spr_size_set(w * 2 + 0x200, 0xfc);
  D_put_spr_alpha_set(0x60);
  D_put_spr_end();
  D_put_spr_start(0, 0, 7);
  D_put_spr_flg_on(0xa044);
  D_put_spr_texobj_set(&Config_texobj);
  D_put_spr_pos_set(0, y + 0x20);
  D_put_spr_size_set(w * 2 + 0x200, 0xfc);
  D_put_spr_end();
  if (Flg) {
    D_put_spr_start(0, 0x1e, 8);
    D_put_spr_clut_set(0xe0);
  } else {
    D_put_spr_start(0, 0x1d, 8);
    D_put_spr_clut_set(0xa0);
  }
  D_put_spr_flg_on(0xa024);
  D_put_spr_pos_set(0, y + 0xfc);
  D_put_spr_size_set(w * 2 + 0x200, 0xb0);
  D_put_spr_end();
  if (Flg) {
    sprintf(Buf, "%03d\n", G.Option_flg - 0x30);
    Config_moji_conv(Buf);
    Mess_print(0x10, 0x9a, (uchar *)Buf, 0);
  }
}

void Config_key_trans(long Flg) {
  float Uv[8];
  long y;
  long w;
  long Sel;
  long b;

  Sel = Config_val;
  b = Config_val2[0];
  w = 0x40;
  y = 0x12;
  Uv[0] = 0.0f;
  Uv[1] = 0.0f;
  Uv[2] = 1.0f;
  Uv[3] = 0.0f;
  Uv[4] = 1.0f;
  Uv[5] = 0.5f;
  Uv[6] = 0.0f;
  Uv[7] = 0.5f;
  D_put_spr_start(0, 0x1b, 8);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xb024);
  D_put_spr_pos_set(0, y);
  D_put_spr_size_set(w * 2 + 0x200, 0x28);
  D_put_spr_uv_set(Uv);
  D_put_spr_end();
  Uv[0] = 0.0f;
  Uv[1] = 0.0f;
  Uv[2] = 1.0f;
  Uv[3] = 0.0f;
  Uv[4] = 1.0f;
  Uv[5] = 1.0f;
  Uv[6] = 0.0f;
  Uv[7] = 1.0f;
  switch (Sel) {
    case 0:
      D_put_spr_start(0, 0x1d, 7);
      D_put_spr_clut_set(0xa0);
      break;
    case 1:
      D_put_spr_start(0, 0x1e, 7);
      D_put_spr_clut_set(0xe0);
      break;
    case 2:
      D_put_spr_start(0, 0x1f, 7);
      D_put_spr_clut_set(0x120);
      break;
  }
  D_put_spr_flg_on(0xb024);
  D_put_spr_pos_set(0, y + 0x28);
  D_put_spr_size_set(w * 2 + 0x200, 0x120);
  D_put_spr_uv_set(Uv);
  D_put_spr_end();
  Uv[0] = 0.0f;
  Uv[1] = 0.0f;
  Uv[2] = 1.0f;
  Uv[3] = 0.0f;
  Uv[4] = 1.0f;
  Uv[5] = 0.18f;
  Uv[6] = 0.0f;
  Uv[7] = 0.18f;
  D_put_spr_start(0, 0x1c, 9);
  D_put_spr_clut_set(0x60);
  D_put_spr_flg_on(0xb024);
  D_put_spr_pos_set(0, y + 0x144);
  D_put_spr_size_set(w * 2 + 0x200, 0x1a);
  D_put_spr_uv_set(Uv);
  D_put_spr_end();
  Uv[0] = 0.0f;
  Uv[1] = 0.18f;
  Uv[2] = 1.0f;
  Uv[3] = 0.18f;
  Uv[4] = 1.0f;
  Uv[5] = 1.0f;
  Uv[6] = 0.0f;
  Uv[7] = 1.0f;
  D_put_spr_start(0, 0x1c, 8);
  D_put_spr_clut_set(0x60);
  D_put_spr_flg_on(0xb024);
  D_put_spr_pos_set(0, y + 0x154);
  D_put_spr_size_set(w * 2 + 0x200, 0x76);
  D_put_spr_uv_set(Uv);
  D_put_spr_end();
  D_put_spr_start(0, 0, 10);
  D_put_spr_flg_on(0x2024);
  D_put_spr_size_set(0xa4, 0x20);
  D_put_spr_rgba_set(0xc0);
  if (Flg) {
    D_put_spr_pos_set(0x10, y + 0x162);
  } else {
    D_put_spr_pos_set(0x10, y + 0x182);
  }
  D_put_spr_end();
  Uv[0] = 0.0f;
  Uv[1] = 0.6f;
  Uv[2] = 0.21875f;
  Uv[3] = 0.6f;
  Uv[4] = 0.21875f;
  Uv[5] = 1.0f;
  Uv[6] = 0.0f;
  Uv[7] = 1.0f;
  D_put_spr_start(0, 0x1b, 9);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xb024);
  if (G.Sound_mode & 0x20) {
    D_put_spr_rgba_set(0xff8080ff);
  }
  D_put_spr_pos_set(Sel * 0x8e + 0xcf, y + 0x162);
  D_put_spr_size_set(0x8e, 0x20);
  D_put_spr_uv_set(Uv);
  D_put_spr_end();
  D_put_spr_start(0, 0x1b, 9);
  D_put_spr_clut_set(0x20);
  D_put_spr_flg_on(0xb024);
  if (G.Sound_mode & 0x20) {
    D_put_spr_rgba_set(0xff8080ff);
  }
  if (b) {
    D_put_spr_pos_set(0xcf, y + 0x182);
  } else {
    D_put_spr_pos_set(0x15d, y + 0x182);
  }
  D_put_spr_size_set(0x8e, 0x20);
  D_put_spr_uv_set(Uv);
  D_put_spr_end();
}

/* The option window's title frame. */
#define DRAW_FRAME()                      {                                         SPRT s;                                 s.r0 = 0x40;                            s.g0 = 0x40;                            s.b0 = 0x40;                            s.x0 = 0x20;                            s.y0 = 0x58;                            s.u0 = 0;                               s.v0 = 0x2f;                            s.w = 0x100;                            s.h = 0x3f;                             s.clut = 0;                             s.code = 0;                             s.tag = 0;                              Spr_sprt_put(&s, 0x1a, 0xb, 0);         }

void Config_main_trans(long Sel, long Yes) {
  ENEMY_WORK *pEm;
  char Buf[16];
  long y;

  pEm = G.pEm;
  if (Sys_work.Fade_lv) {
    D_put_spr_start(2, 0, Sys_work.Fade_flg & 0xf);
    D_put_spr_flg_on(0x25);
    D_put_spr_pos_set(0, 0);
    D_put_spr_rgb_set(0, 0, 0);
    D_put_spr_alpha_set((uchar)Sys_work.Fade_lv);
    D_put_spr_size_set(0x280, 0x1e0);
    D_put_spr_end();
    if (Sys_work.Fade_flg & 0x10) {
      Sys_work.Fade_lv -= 0x10;
      if (Sys_work.Fade_lv < 0) {
        Sys_work.Fade_lv = 0;
      }
    } else {
      Sys_work.Fade_lv += 0x10;
      if (Sys_work.Fade_lv > 0xff) {
        Sys_work.Fade_lv = 0xff;
      }
    }
  }
  switch (Config_rtn[0]) {
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
    case 7:
    case 9:
      DRAW_FRAME();
      sprintf(Buf, Config_title_str);
      Config_moji_conv(Buf);
      Mess_print(0x70, 0x30, (uchar *)Buf, 0);
      if (!(G.System_flg & SYS_SURVIVOR) && !(G.System_flg & SYS_TOFU) && !(G.System_flg & SYS_EX)) {
        Config_chara_put(0x1a, 0x42, Config_main_cur == 0 ? 1 : 0);
        y = 0;
      } else {
        y = -0x12;
      }
      Config_key_put(0x1a, y + 0x54, Config_main_cur == 1 ? 1 : 0);
      Config_key_type_put(0xca, y + 0x54, 0);
      Config_vib_put(0x1a, y + 0x66, Config_main_cur == 2 ? 1 : 0);
      if (!(G.Sound_mode & SOUND_RUMBLE_OFF)) {
        Config_on_put(0x100, y + 0x66, 0, 2);
      } else {
        Config_off_put(0xfc, y + 0x66, 0, 2);
      }
      Config_sound_put(0x1a, y + 0x78, Config_main_cur == 3 ? 1 : 0);
      if (Snd_out_mode == 1) {
        Config_mono_put(0xac, y + 0x78, 0, 2);
      } else {
        Config_stereo_put(0xca, y + 0x78, 0, 2);
      }
      Config_screen_put(0x1a, y + 0x8a, Config_main_cur == 4 ? 1 : 0);
      Config_reset_put(0x1a, y + 0x9c, Config_main_cur == 5 ? 1 : 0);
      Config_exit_put(0x1a, y + 0xae, Config_main_cur == 6 ? 1 : 0);
      Config_scrl_trans();
      break;
    case 19:
    case 20:
      DRAW_FRAME();
      Config_sound_put(0x7d, 0x3c, 2);
      Config_sound_trans(Sel);
      Config_scrl_trans();
      break;
    case 17:
      Config_default_put(0, 0xaa, Yes);
    case 16:
    case 18:
      Config_screen_trans(Sel);
      break;
    case 21:
    case 22:
      DRAW_FRAME();
#ifdef CLAIRE
      Config_chara_put(0x58, 0x3c, 2);
#else
      Config_chara_put(0x50, 0x3c, 2);
#endif
      if (Sel) {
        Config_yes_put(0x60, 0x70, 1, Yes ? 1 : 0);
      } else {
        Config_yes_put(0x60, 0x70, 0, 0);
      }
      Config_slash_put(0x98, 0x70, 0);
      if (Sel) {
        Config_no_put(0xc0, 0x70, 1, Yes ? 0 : 1);
      } else {
        Config_no_put(0xc0, 0x70, 0, 0);
      }
      Config_exit_put(0x84, 0xa4, Sel == 0 ? 1 : 0);
      Config_scrl_trans();
      break;
    case 24:
    case 25:
      DRAW_FRAME();
      Config_reset_put(0x60, 0x3c, 2);
      if (Sel) {
        Config_yes_put(0x60, 0x70, 1, Yes ? 1 : 0);
      } else {
        Config_yes_put(0x60, 0x70, 0, 0);
      }
      Config_slash_put(0x98, 0x70, 0);
      if (Sel) {
        Config_no_put(0xc0, 0x70, 1, Yes ? 0 : 1);
      } else {
        Config_no_put(0xc0, 0x70, 0, 0);
      }
      Config_exit_put(0x84, 0xa4, Sel == 0 ? 1 : 0);
      Config_scrl_trans();
      break;
    case 11:
      Config_default_put(0, 0xaa, Yes);
    case 10:
    case 12:
      Config_key_trans(Sel);
      break;
    case 13:
      DRAW_FRAME();
      Config_vib_put(0x74, 0x3c, 2);
      Config_on_put(0x60, 0x70, Sel ? 1 : 0, Yes ? 1 : 0);
      Config_slash_put(0x98, 0x70, 0);
      Config_off_put(0xc0, 0x70, Sel ? 1 : 0, Yes ? 0 : 1);
      Config_exit_put(0x84, 0xa4, Sel == 0 ? 1 : 0);
      Config_scrl_trans();
      break;
    case 14:
    case 15:
      DRAW_FRAME();
      Config_vib_put(0x74, 0x3c, 2);
      Config_on_put(0x60, 0x70, 0, Yes ? 1 : 0);
      Config_slash_put(0x98, 0x70, 0);
      Config_off_put(0xc0, 0x70, Sel ? 1 : 0, Yes ? 0 : 1);
      Config_exit_put(0x84, 0xa4, Sel == 0 ? 1 : 0);
      Config_scrl_trans();
      break;
  }
  Spr_bg_req();
}

void Config_key_put(long x, long y, long Sel) {
  SPRT s;

  Config_color_set(&s, Sel, 3);
  s.x0 = x;
  s.y0 = ++y;
  s.u0 = 0xb4;
  s.v0 = 0xf3;
  s.w = 0x4c;
  s.h = 0xd;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
  s.x0 = x + 0x50;
  s.u0 = 0xac;
  s.v0 = 0xd8;
  s.w = 0x54;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_key_type_put(long x, long y, long Sel) {
  SPRT s;

  Config_color_set(&s, Sel, 2);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0xcf;
  s.v0 = 0xe5;
  s.w = 0x30;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
  s.x0 = x + 0x40;
  s.v0 = 0xbc;
  s.w = 0xe;
  switch (Main.Key_idx) {
    default:
      s.u0 = 0xc1;
      break;
    case 1:
      s.u0 = 0xd3;
      break;
    case 2:
      s.u0 = 0xe2;
      break;
  }
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_screen_put(long x, long y, long Sel) {
  SPRT s;

  Config_color_set(&s, Sel, 3);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0x9e;
  s.v0 = 0x7e;
  s.w = 0x62;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
  s.x0 = x + 0x6a;
  s.y0 = y;
  s.u0 = 0x9f;
  s.v0 = 0x70;
  s.w = 0x52;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_sound_put(long x, long y, long Sel) {
  SPRT s;

  Config_color_set(&s, Sel, 3);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0x36;
  s.v0 = 0xd7;
  s.w = 0x4a;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_vib_put(long x, long y, long Sel) {
  SPRT s;

  Config_color_set(&s, Sel, 3);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0;
  s.v0 = 0xc9;
  s.w = 0x80;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_slash_put(long x, long y, long Sel) {
  char Buf[16];

  sprintf(Buf, "/\n");
  Config_moji_conv(Buf);
  Mess_print(x, y, (uchar *)Buf, 0x30);
}

void Config_on_put(long x, long y, long Mode, long Sel) {
  SPRT s;

  Config_color_set(&s, Mode, Sel);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0x80;
  s.v0 = 0xc9;
  s.w = 0x1c;
  s.h = 14;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_off_put(long x, long y, long Mode, long Sel) {
  SPRT s;

  Config_color_set(&s, Mode, Sel);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0xa0;
  s.v0 = 0xc9;
  s.w = 0x24;
  s.h = 14;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_mono_put(long x, long y, long Mode, long Sel) {
  SPRT s;

  Config_color_set(&s, Mode, Sel);
  s.x0 = x;
  s.y0 = ++y;
  s.u0 = 0;
  s.v0 = 0xf3;
  s.w = 0x6f;
  s.h = 0xd;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_stereo_put(long x, long y, long Mode, long Sel) {
  SPRT s;

  Config_color_set(&s, Mode, Sel);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0;
  s.v0 = 0xe5;
  s.w = 0x54;
  s.h = 14;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_exit_put(long x, long y, long Sel) {
  SPRT s;

  Config_color_set(&s, Sel, 3);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0;
  s.v0 = 0xd7;
  s.w = 0x35;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_sound_trans(long Sel) {
  SPRT s;

  Config_mono_put(0x9e, 0x5a, (Sel == 0 ? 1 : 0), (Snd_out_mode == 1 ? 1 : 0));
  Config_stereo_put(0x32, 0x5a, (Sel == 0 ? 1 : 0), (Snd_out_mode == 2 ? 1 : 0));
  Config_bgm_put(0x32, 0x70, (Sel == 1 ? 1 : 0));
  Config_se_put(0x32, 0x86, (Sel == 2 ? 1 : 0));
  Config_color_set(&s, (Sel == 3 ? 1 : 0), 3);
  s.x0 = 0x84;
  s.y0 = 0xa4;
  s.u0 = 0;
  s.v0 = 0xd7;
  s.w = 0x35;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_bgm_put(long x, long y, long Sel) {
  SPRT s;
  long n;
  long bx;
  long by;
  long d;

  bx = x;
  by = y;
  Config_color_set(&s, Sel, 3);
  s.x0 = bx;
  s.y0 = by;
  s.u0 = 0x71;
  s.v0 = 0xe5;
  s.w = 0x5e;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
  s.code = 0;
  s.tag = 0;
  bx = 0xd6;
  d = 2;
  if (Volume_Bgm) {
    s.r0 = 0x40;
    s.g0 = 0x80;
    s.b0 = 0x40;
    if ((n = Volume_Bgm / 100) != 0) {
      s.x0 = bx;
      s.y0 = by - d;
      s.u0 = 0xb6;
      s.v0 = 0x1c;
      s.w = 0xe;
      s.h = 0xe;
      s.clut = 0;
      Spr_sprt_alpha_put(&s, 0x50, 10, 0x5000);
    }
    if ((n = Volume_Bgm / 10) != 0) {
      if (n == 10) {
        n = 0;
      }
      s.x0 = bx + 0xe;
      s.y0 = by - d;
      s.u0 = (n * 0xe + 0xa8) % 0xfc;
      s.v0 = n / 6 * 0xe + 0x1c;
      s.w = 0xe;
      s.h = 0xe;
      s.clut = 0;
      Spr_sprt_alpha_put(&s, 0x50, 10, 0x5000);
    }
    n = Volume_Bgm % 10;
    s.x0 = bx + 0x1c;
    s.y0 = by - d;
    s.u0 = (n * 0xe + 0xa8) % 0xfc;
    s.v0 = n / 6 * 0xe + 0x1c;
    s.w = 0xe;
    s.h = 0xe;
    s.clut = 0;
    Spr_sprt_alpha_put(&s, 0x50, 10, 0x5000);
  } else {
    s.r0 = 0x80;
    s.g0 = 0x80;
    s.b0 = 0x80;
    s.x0 = bx + 8;
    s.y0 = by - d;
    s.u0 = 0xa0;
    s.v0 = 0xc9;
    s.w = 0x24;
    s.h = 0xe;
    s.clut = 0;
    Spr_sprt_put(&s, 0x1a, 10, 0);
  }
  if ((G.Padd & PADD_LEFT) && Sel) {
    s.r0 = 0x20;
    s.g0 = 0x60;
    s.b0 = 0x20;
  } else {
    s.r0 = 0x40;
    s.g0 = 0x40;
    s.b0 = 0x40;
  }
  s.x0 = bx - 0xe;
  s.y0 = y - 2;
  s.u0 = 0xd1;
  s.v0 = 0xca;
  s.w = 0xe;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
  if ((G.Padd & PADD_RIGHT) && Sel) {
    s.r0 = 0x20;
    s.g0 = 0x60;
    s.b0 = 0x20;
  } else {
    s.r0 = 0x40;
    s.g0 = 0x40;
    s.b0 = 0x40;
  }
  s.x0 = bx + 0x2a;
  s.y0 = y - 2;
  s.u0 = 0xdf;
  s.v0 = 0xca;
  s.w = 0xe;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_se_put(long x, long y, long Sel) {
  SPRT s;
  long n;
  long bx;
  long by;
  long d;

  bx = x;
  by = y;
  Config_color_set(&s, Sel, 3);
  s.x0 = bx;
  s.y0 = by + 1;
  s.u0 = 0x71;
  s.v0 = 0xf3;
  s.w = 0x44;
  s.h = 0xd;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
  s.code = 0;
  s.tag = 0;
  bx = 0xd6;
  d = 2;
  if (Volume_Se) {
    s.r0 = 0x40;
    s.g0 = 0x80;
    s.b0 = 0x40;
    if ((n = Volume_Se / 100) != 0) {
      s.x0 = bx;
      s.y0 = by - d;
      s.u0 = 0xb6;
      s.v0 = 0x1c;
      s.w = 0xe;
      s.h = 0xe;
      s.clut = 0;
      Spr_sprt_alpha_put(&s, 0x50, 10, 0x5000);
    }
    if ((n = Volume_Se / 10) != 0) {
      if (n == 10) {
        n = 0;
      }
      s.x0 = bx + 0xe;
      s.y0 = by - d;
      s.u0 = (n * 0xe + 0xa8) % 0xfc;
      s.v0 = n / 6 * 0xe + 0x1c;
      s.w = 0xe;
      s.h = 0xe;
      s.clut = 0;
      Spr_sprt_alpha_put(&s, 0x50, 10, 0x5000);
    }
    n = Volume_Se % 10;
    s.x0 = bx + 0x1c;
    s.y0 = by - d;
    s.u0 = (n * 0xe + 0xa8) % 0xfc;
    s.v0 = n / 6 * 0xe + 0x1c;
    s.w = 0xe;
    s.h = 0xe;
    s.clut = 0;
    Spr_sprt_alpha_put(&s, 0x50, 10, 0x5000);
  } else {
    s.r0 = 0x80;
    s.g0 = 0x80;
    s.b0 = 0x80;
    s.x0 = bx + 8;
    s.y0 = by - d;
    s.u0 = 0xa0;
    s.v0 = 0xc9;
    s.w = 0x24;
    s.h = 0xe;
    s.clut = 0;
    Spr_sprt_put(&s, 0x1a, 10, 0);
  }
  if ((G.Padd & PADD_LEFT) && Sel) {
    s.r0 = 0x20;
    s.g0 = 0x60;
    s.b0 = 0x20;
  } else {
    s.r0 = 0x40;
    s.g0 = 0x40;
    s.b0 = 0x40;
  }
  s.x0 = bx - 0xe;
  s.y0 = y - 2;
  s.u0 = 0xd1;
  s.v0 = 0xca;
  s.w = 0xe;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
  if ((G.Padd & PADD_RIGHT) && Sel) {
    s.r0 = 0x20;
    s.g0 = 0x60;
    s.b0 = 0x20;
  } else {
    s.r0 = 0x40;
    s.g0 = 0x40;
    s.b0 = 0x40;
  }
  s.x0 = bx + 0x2a;
  s.y0 = y - 2;
  s.u0 = 0xdf;
  s.v0 = 0xca;
  s.w = 0xe;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_default_put(long x, long y, long Yes) {
  D_put_spr_start(2, 0x1b, 0xb);
  D_put_spr_flg_on(0x2027);
  D_put_spr_pos_set(0, 0);
  D_put_spr_rgba_set(0xc0);
  D_put_spr_size_set(0x280, 0x1e0);
  D_put_spr_end();
  D_put_text_select(0);
  D_put_text_pos_set(x, y);
  D_put_text_blend_set(0x27);
  D_put_text_flg_on(0x13);
  D_put_text_size_set(0x1c, 0x1c);
  D_put_text_rgb_set(0xff, 0xff, 0xff);
  D_put_text_print("Reverse settings to default?\n");
  D_put_text_flg_and(-3);
  D_put_text_pos_set(0xec, y + 0x38);
  if (Yes) {
    D_put_text_rgb_set(0xff, 0xff, 0xff);
  } else {
    D_put_text_rgb_set(0x80, 0x80, 0x80);
  }
  D_put_text_print("Yes\n");
  D_put_text_pos_set(0x14e, y + 0x38);
  if (Yes) {
    D_put_text_rgb_set(0x80, 0x80, 0x80);
  } else {
    D_put_text_rgb_set(0xff, 0xff, 0xff);
  }
  D_put_text_print("No\n");
  D_put_text_rgba_set(-1);
  D_put_text_flg_and(-0x12);
  D_put_text_blend_set(0x26);
}

void Config_chara_put(long x, long y, long Sel) {
  SPRT s;

  Config_color_set(&s, Sel, 3);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0;
#ifdef CLAIRE
  s.v0 = 0x7e;
#else
  s.v0 = 0x70;
#endif
  s.w = 0x9e;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_reset_put(long x, long y, long Sel) {
  SPRT s;

  Config_color_set(&s, Sel, 3);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0;
  s.v0 = 0xbb;
  s.w = 0x7e;
  s.h = 0xe;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_yes_put(long x, long y, long Mode, long Sel) {
  SPRT s;

  Config_color_set(&s, Mode, Sel);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0x80;
  s.v0 = 0xbb;
  s.w = 0x20;
  s.h = 14;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_no_put(long x, long y, long Mode, long Sel) {
  SPRT s;

  Config_color_set(&s, Mode, Sel);
  s.x0 = x;
  s.y0 = y;
  s.u0 = 0xa0;
  s.v0 = 0xbb;
  s.w = 0x20;
  s.h = 14;
  s.clut = 0;
  Spr_sprt_put(&s, 0x1a, 10, 0);
}

void Config_scrl_trans(void) {
  float uv[8];
  short x0, x1, x2, x3, x4, x5, x6, x7, x8, x9, x10, x11, x12, x13, x14, x15, x16, x17, x18, x19;

  uv[0] = 0.0f;
  uv[1] = 0.0f;
  uv[2] = 0.25f;
  uv[3] = 0.0f;
  uv[4] = 0.25f;
  uv[5] = 0.1796875f;
  uv[6] = 0.0f;
  uv[7] = 0.1796875f;
  x0 = ((Sys_work.Pad_frame >> 1) % 240 - 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x0, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x1 = ((Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x1, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x2 = ((Sys_work.Pad_frame >> 1) % 240 + 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x2, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  uv[0] = 0.25f;
  uv[1] = 0.0f;
  uv[2] = 0.5f;
  uv[3] = 0.0f;
  uv[4] = 0.5f;
  uv[5] = 0.1796875f;
  uv[6] = 0.25f;
  uv[7] = 0.1796875f;
  x3 = ((Sys_work.Pad_frame >> 1) % 240 - 181) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x3, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x4 = ((Sys_work.Pad_frame >> 1) % 240 + 59) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x4, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x5 = ((Sys_work.Pad_frame >> 1) % 240 + 299) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x5, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  uv[0] = 0.5f;
  uv[1] = 0.0f;
  uv[2] = 0.75f;
  uv[3] = 0.0f;
  uv[4] = 0.75f;
  uv[5] = 0.1796875f;
  uv[6] = 0.5f;
  uv[7] = 0.1796875f;
  x6 = ((Sys_work.Pad_frame >> 1) % 240 - 120) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x6, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x7 = ((Sys_work.Pad_frame >> 1) % 240 + 120) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x7, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  uv[0] = 0.75f;
  uv[1] = 0.0f;
  uv[2] = 1.0f;
  uv[3] = 0.0f;
  uv[4] = 1.0f;
  uv[5] = 0.1796875f;
  uv[6] = 0.75f;
  uv[7] = 0.1796875f;
  x8 = ((Sys_work.Pad_frame >> 1) % 240 - 60) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x8, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x9 = ((Sys_work.Pad_frame >> 1) % 240 + 180) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x9, 0);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  uv[0] = 0.0f;
  uv[1] = 0.546875f;
  uv[2] = 0.25f;
  uv[3] = 0.546875f;
  uv[4] = 0.25f;
  uv[5] = 0.7265625f;
  uv[6] = 0.0f;
  uv[7] = 0.7265625f;
  x10 = (440 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x10, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x11 = (200 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x11, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x12 = (-40 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x12, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  uv[0] = 0.25f;
  uv[1] = 0.546875f;
  uv[2] = 0.5f;
  uv[3] = 0.546875f;
  uv[4] = 0.5f;
  uv[5] = 0.7265625f;
  uv[6] = 0.25f;
  uv[7] = 0.7265625f;
  x13 = (500 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x13, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x14 = (260 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x14, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x15 = (20 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x15, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  uv[0] = 0.5f;
  uv[1] = 0.546875f;
  uv[2] = 0.75f;
  uv[3] = 0.546875f;
  uv[4] = 0.75f;
  uv[5] = 0.7265625f;
  uv[6] = 0.5f;
  uv[7] = 0.7265625f;
  x16 = (320 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x16, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x17 = (80 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x17, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  uv[0] = 0.75f;
  uv[1] = 0.546875f;
  uv[2] = 1.0f;
  uv[3] = 0.546875f;
  uv[4] = 1.0f;
  uv[5] = 0.7265625f;
  uv[6] = 0.75f;
  uv[7] = 0.7265625f;
  x18 = (380 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x18, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
  x19 = (140 - (Sys_work.Pad_frame >> 1) % 240) * 2;
  D_put_spr_start(2, 0x1a, 8);
  D_put_spr_clut_set(0);
  D_put_spr_flg_on(0xb000);
  D_put_spr_pos_set(x19, 388);
  D_put_spr_mode_set(0x40);
  D_put_spr_size_set(0x80, 0x5c);
  D_put_spr_uv_set(uv);
  D_put_spr_end();
}

void Config_reboot(void) {
  switch (Config_reboot_rtn) {
    case 0:
      Snd_bgm_fade_ON(0xf, 0x18);
      Config_reboot_rtn++;
      break;
    case 1:
      if (!Fade_rtn) {
        Config_reboot_rtn++;
      }
      break;
    case 2:
      Snd_drv_exit();
      Rumble_clear();
      Pad_rumble_off();
      HSD_VISetUserPreRetraceCallback(0);
      HSD_VISetUserPostRetraceCallback(0);
      HSD_VISetBlack(1);
      VISetBlack(1);
      Sys_render(0);
      Sys_render(0);
      GXFlush();
#ifdef CLAIRE
      *(uchar *)0x80700000 = 0x80;
#else
      *(uchar *)0x80700000 = 0x81;
#endif
      OSResetSystem(0, 1, 0);
      break;
  }
}

void Config_data_set(CONFIG_DATA *pC, uchar Key_idx, short Sound_mode, uchar Bgm, uchar Se, uchar Flg, uchar Option_flg) {
  pC->Key_idx = Key_idx;
  pC->Sound_mode = Sound_mode;
  pC->Volume_bgm = Bgm;
  pC->Volume_se = Se;
  pC->Flg = Flg;
  pC->Option_flg = Option_flg;
}

void Config_data_get(CONFIG_DATA *pC) {
  Main.Key_idx = pC->Key_idx;
  Snd_out_mode = pC->Sound_mode;
  Volume_Bgm = pC->Volume_bgm;
  Volume_Se = pC->Volume_se;
  G.Sound_mode = pC->Flg;
  G.Option_flg = pC->Option_flg;
  if (G.Sound_mode & 0x40) {
    G.Weapon_mugen &= ~1;
  } else {
    G.Weapon_mugen |= 1;
  }
  G.Key_idx = Main.Key_idx;
  Config_chg_hook();
}
