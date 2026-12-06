#include "enemy.h"
#include "byteorder.h"
#include "em_sub.h"
#include "esp.h"
#include "gx_model.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "pad.h"
#include "sca.h"
#include "sce.h"
#include "sound.h"
#include "status.h"
#include "sub.h"

/* Player weapons, part 2: firing handlers and their effects. */

#define SEQF_W_SE 0x100000
#define SEQF_W_SE_NO 0xf0000

#define COM_CUSTOM_HANDGUN_MODE 0x7e

#define IDENT_ROT_SET(m)                                   *(ulong *)&(m)[0][0] = Swap_half32(0x1000);              *(ulong *)&(m)[0][2] = 0;                                *(ulong *)&(m)[1][1] = Swap_half32(0x1000);              *(ulong *)&(m)[2][0] = 0;                                *(ulong *)&(m)[2][2] = Swap_half32(0x1000);
#define SEQF_W_MAG_OUT 0x200000
#define SEQF_W_MAG_IN 0x400000
#define PL_GUN_MOT_FIRE_UP 12

/* Aim directions in the order the sparkshot tries them. */
typedef struct PL_JTG3 {
  uchar v[3];
} PL_JTG3;

long Goto_pro(short Tdir, short Pdir, short Add_dir, short *pDir);
void pl_mv05_sub(ENEMY_WORK *pEm);
uchar pl_bow_init(ENEMY_WORK *pEm, ulong No);

const PL_MOT5 Gun_at_mot_w0 = {{0, 14, 10, 0, 12}};
const ATTACK_WORK Pl_mv05_w0_aw = {-200, 0, 250, 125};
const PL_MOT5 Gun_taiki_mot_w1 = {{0, 15, 11, 0, 13}};
const PL_MOT5 Gun_at_mot_w1 = {{0, 14, 10, 0, 12}};

static inline void G_rot_st(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  pP = pEm->pSin_parts_ptr + 20;
  if (pEm->Id == 14) {
    pP -= 3;
  }
  pP->Timer0 = 0;
  pP->Timer2 = 0;
  pP->Timer3 = 0;
}

void Pl_weapon_rumble(ENEMY_WORK *pEm) {
  uchar No;

  No = (pEm->Type & PL_TYPE_WEAPON_MASK) - 2;
  Rumble_pulse(Pl_weapon_rumble_tbl[No][0], 0);
  Rumble_set(Pl_weapon_rumble_tbl[No][1], Pl_weapon_rumble_tbl[pEm->Type - 2][2], 0);
  Rumble_ramp(Pl_weapon_rumble_tbl[No][5], Pl_weapon_rumble_tbl[No][3], Pl_weapon_rumble_tbl[No][4],
              Pl_weapon_rumble_tbl[No][1]);
}

void pl_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  G.Status_flg |= STAT_PL_BUSY;
  G.Status_flg |= STAT_STATUS_LOCK;
  Pl_wep_proc_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1](pEm, (ulong)pEm->pSub0_kan_t_ptr, (ulong)pEm->pSub0_seq_t_ptr,
                                                  G.Key);
  if (!pEm->Spd_x && (pEm->Routine_2 || !pEm->Hokan_flg)) {
    Foot_set_pl(pEm, 0, Pl_weapon_kyan[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][pEm->Id & 1] >> 7);
  }
}

void pl_w01_t2_init(ENEMY_WORK *pEm) {
}

void pl_w02_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w03_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w04_t2_init(ENEMY_WORK *pEm) {
}

void pl_w05_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w06_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w07_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w08_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w09_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w0a_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w0b_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w0c_t2_init(ENEMY_WORK *pEm) {
  G.Room_player_flg &= ~ROOM_PL_SHOT;
  pl_bow_init(pEm, 0);
  pl_bow_init(pEm, 1);
  pl_bow_init(pEm, 2);
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w0d_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w0e_t2_init(ENEMY_WORK *pEm) {
}

void pl_w0f_t2_init(ENEMY_WORK *pEm) {
}

void pl_w10_t2_init(ENEMY_WORK *pEm) {
}

void pl_w11_t2_init(ENEMY_WORK *pEm) {
  Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
}

void pl_w12_t2_init(ENEMY_WORK *pEm) {
}

void pl_w01_t2_move(ENEMY_WORK *pEm) {
  if (Get_le32(pEm->pNow_seq) & SEQF_W_SE) {
    Snd_se_stad(SE_BIT(SE_ARMS, (Get_le32(pEm->pNow_seq) & SEQF_W_SE_NO) >> 16, SE_3D), (VECTOR *)&pEm->Pos_x);
  }
}

void pl_w02_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 138;
    svec.vy = 615;
    svec.vz = 8;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xa, 0xe00), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0xe00), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 3) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 350;
    svec.vy = 40;
    svec.vz = -15;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0x0, 0x700), G.Player_Cdir_y + 0x514, &pP->Workm, &svec);
  }
}

void pl_w03_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 138;
    svec.vy = 615;
    svec.vz = 8;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xa, 0xe00), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0xe00), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 3) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 160;
    svec.vy = 200;
    svec.vz = 60;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0x0, 0x700), G.Player_Cdir_y + 0x514, &pP->Workm, &svec);
  }
}

void pl_w04_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt == 1 || pEm->Move_cnt == 4 || pEm->Move_cnt == 7) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 120;
    svec.vy = 600;
    svec.vz = -138;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xa, 0xd00), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0xd00), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 3 || pEm->Move_cnt == 6 || pEm->Move_cnt == 10) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 160;
    svec.vy = 200;
    svec.vz = 60;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0x0, 0x700), G.Player_Cdir_y + 0x514, &pP->Workm, &svec);
  }
}

void pl_w05_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 110;
    svec.vy = 670;
    svec.vz = -10;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xa, 0x1400), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x1d00), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 4) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 330;
    svec.vy = 50;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0x0, 0x900), G.Player_Cdir_y + 0x694, &pP->Workm, &svec);
  }
}

void pl_w06_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 130;
    svec.vy = 900;
    svec.vz = -10;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xa, 0x1800), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x2000), 0, &pP->Workm, &svec);
    svec.vy = 1100;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x2, 0x3000), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 4) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 330;
    svec.vy = 50;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0x0, 0x900), G.Player_Cdir_y + 0x694, &pP->Workm, &svec);
  }
  G.Status_flg &= ~STAT_PL_BUSY;
}

void pl_w07_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 150;
    svec.vy = 1300;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x1d00), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x4, 0x1000), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0xc, 0x1800), 0, &pP->Workm, &svec);
    svec.vy = 1800;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xe, 0x1000), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x2, 0x5000), 0, &pP->Workm, &svec);
    svec.vy = 2300;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xe, 0x1d00), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 26) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 184;
    svec.vy = 558;
    svec.vz = -80;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0xd00), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0x2, 0x900), G.Player_Cdir_y + 1300, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 27) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 184;
    svec.vy = 538;
    svec.vz = -80;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0xd00), 0, &pP->Workm, &svec);
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_W_SE) {
    Snd_se_stad(SE_BIT(SE_ARMS, (Get_le32(pEm->pNow_seq) & SEQF_W_SE_NO) >> 16, SE_3D), (VECTOR *)&pEm->Pos_x);
  }
}

void pl_w08_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 780;
    svec.vy = 1330;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x2900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x4, 0x1600), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x5, 0x4000), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0xc, 0x1600), 0, &pP->Workm, &svec);
    svec.vx = 959;
    svec.vy = 1630;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xe, 0xe00), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x4, 0x1800), 0, &pP->Workm, &svec);
    svec.vx = 1253;
    svec.vy = 2130;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xe, 0x1600), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x3, 0x5900), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x4, 0x1a00), 0, &pP->Workm, &svec);
    svec.vx = 1606;
    svec.vy = 2730;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xe, 0x2000), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 5) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 184;
    svec.vy = 558;
    svec.vz = -80;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0xd00), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0x2, 0x900), G.Player_Cdir_y + 1300, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 6) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 184;
    svec.vy = 538;
    svec.vz = -80;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0xd00), 0, &pP->Workm, &svec);
  }
  G.Status_flg &= ~STAT_PL_BUSY;
}

#define SHELL_SET(Ax, Sx, Sy, Sz)                                               n = Esp_call(ESP_BIT(ESP_SHELL, 0xc, 0xa00), (short)pEm->Cdir_y, &pP->Workm, &svec);   if (n < 0xff) {                                                                 Esp[n].Add_x = Ax;                                                            Esp[n].Speed_x = Sx;                                                          Esp[n].Speed_y = Sy;                                                          Esp[n].Speed_z = Sz;                                                        }

void pl_w0b_t2_move(ENEMY_WORK *pEm) {
  short Spd[2][3] = {{0, -120, -240}, {250, 200, 150}};
  SVECTOR svec;
  PARTS_W *pP;
  uchar k;
  uchar n;
  ulong c;

  if (pEm->Move_cnt == 1) {
    k = G.Player_Status_flg >> 15;
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 120;
    svec.vy = 1200;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x2000), 0, &pP->Workm, &svec);
    SHELL_SET(-10, Spd[k][0], 600, 0)
    SHELL_SET(-20, Spd[k][1], 400, 100)
    SHELL_SET(-20, Spd[k][1], 400, -100)
    SHELL_SET(-40, Spd[k][2], 250, 50)
    SHELL_SET(-40, Spd[k][2], 250, -50)
  }
  if (pEm->Move_cnt == 8 && !Tama_ck_i(pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
  }
  c = 10;
  if (pEm->Move_no == PL_GUN_MOT_FIRE_UP) {
    c = 9;
  }
  if (pEm->Move_cnt == c) {
    G_rot_st(pEm);
    Rumble_pulse(3, 0);
    Rumble_set(5, 150, 17);
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_W_SE) {
    Snd_se_stad(SE_BIT(SE_ARMS, (Get_le32(pEm->pNow_seq) & SEQF_W_SE_NO) >> 16, SE_3D), (VECTOR *)&pEm->Pos_x);
  }
}

void pl_w09_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;
  ulong Cnt;

  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 120;
    svec.vy = 1200;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x2000), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0xc, 0x1000), (short)pEm->Cdir_y, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x1200), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 8 && !Tama_ck_i(pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
  }
  Cnt = 10;
  if (pEm->Move_no == PL_GUN_MOT_FIRE_UP) {
    Cnt = 9;
  }
  if (pEm->Move_cnt == Cnt) {
    G_rot_st(pEm);
    Rumble_pulse(3, 0);
    Rumble_set(5, 150, 17);
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_W_SE) {
    Snd_se_stad(SE_BIT(SE_ARMS, (Get_le32(pEm->pNow_seq) & SEQF_W_SE_NO) >> 16, SE_3D), (VECTOR *)&pEm->Pos_x);
  }
}

void pl_w0a_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;
  ulong Cnt;

  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 120;
    svec.vy = 1200;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x2000), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0xc, 0x1000), (short)pEm->Cdir_y, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0x8, 0x1200), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt == 8 && !Tama_ck_i(pEm->Type & PL_TYPE_WEAPON_MASK)) {
    SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
  }
  Cnt = 10;
  if (pEm->Move_no == PL_GUN_MOT_FIRE_UP) {
    Cnt = 9;
  }
  if (pEm->Move_cnt == Cnt) {
    G_rot_st(pEm);
    Rumble_pulse(3, 0);
    Rumble_set(5, 150, 17);
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_W_SE) {
    Snd_se_stad(SE_BIT(SE_ARMS, (Get_le32(pEm->pNow_seq) & SEQF_W_SE_NO) >> 16, SE_3D), (VECTOR *)&pEm->Pos_x);
  }
}

void pl_w0c_t2_move(ENEMY_WORK *pEm) {
  if (Get_le32(pEm->pNow_seq) & SEQF_W_SE) {
    Snd_se_stad(SE_BIT(SE_ARMS, (Get_le32(pEm->pNow_seq) & SEQF_W_SE_NO) >> 16, SE_3D), (VECTOR *)&pEm->Pos_x);
  }
}

void pl_w0d_t2_move(ENEMY_WORK *pEm) {
  SVECTOR svec;
  SVECTOR sdir;
  PARTS_W *pP;

  if (pEm->Move_cnt == 2) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 130;
    svec.vy = 730;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x1000), 0, &pP->Workm, &svec);
    svec.vy = 280;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x4, 0x1000), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x6, 0x1000), pEm->Cdir_y + 0x800, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0xa, 0xc00), 0, &pP->Workm, &svec);
    svec.vy = 830;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xc, 0x1000), 0, &pP->Workm, &svec);
    svec.vy = 910;
    sdir.vx = 0;
    sdir.vy = 0;
    sdir.vz = 0x400;
    Esp_call3D(ESP_BIT(ESP_MUZZLE, 0x7, 0x3000), 0, &pP->Workm, &svec, &sdir);
  }
}

void pl_w0e_t2_move(ENEMY_WORK *pEm) {
}

void pl_w0f_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt % 3 == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 70;
    svec.vy = 1000;
    if (G.Player_Id > 3) {
      svec.vz = -100;
    } else {
      svec.vz = -60;
    }
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x1, 0x1000), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0xc, 0x1000), 0, &pP->Workm, &svec);
    Pl_weapon_rumble(pEm);
  }
  if (pEm->Move_cnt % 6 == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 170;
    svec.vy = 280;
    svec.vz = 80;
    Esp_call(ESP_BIT(ESP_SHELL, 0x1, 0x900), G.Player_Cdir_y + 1200, &pP->Workm, &svec);
  }
}

void pl_w10_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt % 3 == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 150;
    svec.vy = 1200;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_SMOKE, 0x1d, 0x1200), (short)G.Player_Cdir_y, &pP->Workm, &svec);
    Game.Plight_flg = 1;
  }
  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    Snd_se_stad(SE_BIT(SE_ARMS, 0, SE_3D), (VECTOR *)&pP->Pos_x);
    Pl_weapon_rumble(pEm);
  }
  if (pEm->Move_cnt == 11) {
    pP = pEm->pSin_parts_ptr + 11;
    Snd_se_stad(SE_BIT(SE_ARMS, 11, SE_3D), (VECTOR *)&pP->Pos_x);
  }
}

void pl_w11_t2_move(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  SVECTOR svec;

  if (pEm->Move_cnt == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = 0;
    svec.vy = 1100;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x2000), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SHELL, 0xd, 0x1000), (short)pEm->Cdir_y, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0xa, 0x1a00), 0, &pP->Workm, &svec);
    svec.vx = 300;
    svec.vy = -900;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xa, 0x1500), 0, &pP->Workm, &svec);
  }
}

void pl_w12_t2_move(ENEMY_WORK *pEm) {
  SVECTOR svec;
  SVECTOR sdir;
  PARTS_W *pP;

  if (pEm->Move_cnt % 3 == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = -200;
    svec.vy = 1230;
    svec.vz = 0;
    sdir.vx = 0;
    sdir.vy = -200;
    sdir.vz = 1024;
    Esp_call(ESP_BIT(ESP_MUZZLE, 0x0, 0x1000), 0, &pP->Workm, &svec);
    Esp_call(ESP_BIT(ESP_SMOKE, 0xc, 0xa00), 0, &pP->Workm, &svec);
    svec.vx = -150;
    svec.vy = 1490;
    Esp_call3D(ESP_BIT(ESP_MUZZLE, 0x7, 0x5000), 0, &pP->Workm, &svec, &sdir);
    Pl_weapon_rumble(pEm);
  }
  if (pEm->Move_cnt % 6 == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = -200;
    svec.vy = 400;
    svec.vz = 0;
    Esp_call(ESP_BIT(ESP_SMOKE, 0xc, 0x1200), 0, &pP->Workm, &svec);
  }
  if (pEm->Move_cnt % 6 == 1) {
    pP = pEm->pSin_parts_ptr + 11;
    svec.vx = -200;
    svec.vy = 130;
    svec.vz = 20;
    Esp_call(ESP_BIT(ESP_SHELL, 0x1, 0xa00), G.Player_Cdir_y + 0xa00 + (Rnd() % 10) * 20, &pP->Workm, &svec);
  }
}

void pl_mv05_w1_t3(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  SVECTOR Sv;
  PARTS_W *pP;

  if (!pEm->Routine_3) {
    pEm->Routine_3 = 1;
    *(ulong *)&pEm->Move_no = Swap32(0xf0109);
  }
  if (pEm->Water) {
    pP = pEm->pSin_parts_ptr + 11;
    Sv.vx = 0;
    Sv.vy = 200;
    Sv.vz = 0;
    if (pEm->Water < pP->Workm.t[1] + 300) {
      Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
    }
    pP = pEm->pSin_parts_ptr + 14;
    if (pEm->Water < pP->Workm.t[1] + 300) {
      Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x60c), (short)pEm->Cdir_y, &pP->Workm, &Sv);
    }
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= 64;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += 64;
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_REVERSE | JOINT_BLEND(16))) {
    *(ulong *)&pEm->Routine_0 = Swap32(RT_MOVE);
    pEm->Neck_flg &= ~NECK_FORWARD;
    G.Status_flg &= ~STAT_PL_BUSY;
  }
}

void pl_mv05_w2_t4(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  SVECTOR Sv;
  PARTS_W *pP;

  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    *(ulong *)&pEm->Move_no = Swap32(0x70010);
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
    SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_W_SE) {
    Snd_se_stad(SE_BIT(SE_ARMS, (Get_le32(pEm->pNow_seq) & SEQF_W_SE_NO) >> 16, SE_3D), (VECTOR *)&pEm->Pos_x);
  }
  if ((Get_le32(pEm->pNow_seq) & SEQF_W_MAG_OUT) && (pEm->Status_flg & ACT_MAG_LOADED)) {
    if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_COLT_SAA) {
      pP = pEm->pSin_parts_ptr + 11;
      Sv.vx = 100;
      Sv.vy = 220;
      Sv.vz = 0;
      Esp_call(ESP_BIT(ESP_SHELL, 0x7, 0x800), (short)pEm->Cdir_y, &pP->Workm, &Sv);
    } else {
      Mag_set(pEm);
    }
    pEm->Status_flg &= ~ACT_MAG_LOADED;
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_W_MAG_IN) {
    Tama_reload();
    pEm->Status_flg |= ACT_MAG_LOADED;
  }
}

void pl_mv05_w1_t5(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  ENEMY_WORK *pTa;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      pl_mv05_sub(pEm);
      pTa = pEm->pEnemy_ptr;
      if (pTa == pEm) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
        return;
      }
      *(ulong *)&pEm->Move_no = Swap32(0xf0309);
      pEm->Timer3 = 12;
    case 1:
      pTa = pEm->pEnemy_ptr;
      if (pTa != pEm) {
        Goto00(pEm, pTa->Pos_x, pTa->Pos_z, 216);
      }
      if (!Goto00_ck(pEm, pTa->Pos_x, pTa->Pos_z, 16)) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
      }
      if (pEm->Timer3-- == 0) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
      }
      break;
  }
}

void pl_mv05_sub(ENEMY_WORK *pEm) {
  ulong i;
  ulong Max;
  ulong No;
  ulong Num;
  ulong Ok;
  ulong Mok;
  ulong W_num;
  ENEMY_WORK *pE;
  VECTOR V;

  No = 2;
  Num = 0;
  Ok = 0;
  Mok = 0;
  Max = i = G.Enemy_num;
  if (!Max) {
    pEm->pEnemy_ptr = pEm;
    return;
  }
  do {
    pE = G.pEnemy[No];
    if (pE->Be_flg & BE_ACTIVE) {
      Num++;
      i--;
      if (pEm->pEnemy_ptr == pE) {
        break;
      }
    }
    No++;
  } while (i);
  W_num = No;
  No++;
  if (Max == Num) {
    No = 2;
  }
  i = Max;
  do {
    pE = G.pEnemy[No];
    if (pE->Be_flg & BE_ACTIVE) {
      i--;
      V.vx = pE->Atd[0].X;
      V.vy = pE->pSin_parts_ptr[pEm->Neck_no].Workm.t[1];
      V.vz = pE->Atd[0].Z;
      if (pE->Life >= 0 && !Goto00_ck(pEm, pE->Pos_x, pE->Pos_z, 0x400) &&
          !Sca_ck_line((VECTOR *)pEm->pSin_parts_ptr[pEm->Neck_no].Workm.t, &V, 0x80, 1) &&
          !(pE->Type & (TYPE_NO_MOVE | TYPE_SCE))) {
        Mok = Ok;
        Ok = No;
      }
    }
    if (&G.pEnemy[No] == G.ppEnemy_end) {
      No = 2;
    } else {
      No++;
    }
  } while (i);
  if (!Ok) {
    pEm->pEnemy_ptr = pEm;
    return;
  }
  if (W_num == Ok && Mok) {
    Ok = Mok;
  }
  pEm->pEnemy_ptr = G.pEnemy[Ok];
}

uchar pl_bow_init(ENEMY_WORK *pEm, ulong No) {
  PARTS_W *pP_ptr;
  PARTS_W *pO;
  PARTS_W *pW;
  ulong i;
  ulong j;

  i = 6;
  pP_ptr = pEm->pSin_parts_ptr + 20;
  if (pEm->Id == 14) {
    pP_ptr -= 3;
  }
  pW = pEm->pSin_parts_ptr + 11;
  j = 0;
  do {
    if (BOW_R_0(pP_ptr) == 255) {
      BOW_R_0(pP_ptr) = 0;
      pP_ptr->Be_flg = PARTS_ON;
      pP_ptr[1].Be_flg = PARTS_ON;
      pP_ptr->Pos_x = 200;
      pP_ptr->Pos_y = 912;
      pP_ptr->Pos_z = 0;
      if (No == 1) {
        pP_ptr->Pos_z = 100;
      }
      if (No == 2) {
        pP_ptr->Pos_z = -100;
      }
      IDENT_ROT_SET(pP_ptr->M);
      CompM(pP_ptr->pSuper, (MATRIX *)pP_ptr->M, &pP_ptr->Workm);
      pP_ptr->Rot_y = pEm->Cdir_y;
      pO = pEm->pSin_parts_ptr + 11;
      pP_ptr->Be_flg = PARTS_ON;
      pP_ptr->pSuper = &pO->Workm;
      pP_ptr->pOya_parts = &pO->Be_flg;
      pW->Timer0 = j;
      return 1;
    }
    pP_ptr += 2;
    j++;
  } while (--i);
  pW->Timer0++;
  if (pW->Timer0 > 2) {
    pW->Timer0 = 0;
  }
  pP_ptr = &pEm->pSin_parts_ptr[pW->Timer0 * 2 + 20];
  if (pEm->Id == 14) {
    pP_ptr -= 3;
  }
  BOW_R_0(pP_ptr) = 0;
  pP_ptr->Be_flg = PARTS_ON;
  pP_ptr[1].Be_flg = PARTS_ON;
  pP_ptr->Rot_y = pEm->Cdir_y;
  pO = pEm->pSin_parts_ptr + 11;
  pP_ptr->Be_flg = PARTS_ON;
  pP_ptr->pSuper = &pO->Workm;
  pP_ptr->pOya_parts = &pO->Be_flg;
  pP_ptr->Be_flg |= PARTS_DETACH;
  IDENT_ROT_SET(pP_ptr->M);
  pP_ptr->Pos_x = 200;
  pP_ptr->Pos_y = 912;
  pP_ptr->Pos_z = 0;
  if (No == 1) {
    pP_ptr->Pos_z = 100;
  }
  if (No == 2) {
    pP_ptr->Pos_z = -100;
  }
  CompM(pP_ptr->pSuper, (MATRIX *)pP_ptr->M, &pP_ptr->Workm);
  return 0;
}

long pl_bow_clr(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  PARTS_W *pP2;
  ulong n;

  n = 6;
  pP = pEm->pSin_parts_ptr + 20;
  if (pEm->Id == 14) {
    pP -= 3;
  }
  do {
    BOW_R_0(pP) = 0xff;
    pP->Be_flg = 0;
    pP[1].Be_flg = 0;
    IDENT_ROT_SET(pP->M);
    CompM(pP->pSuper, (MATRIX *)pP->M, &pP->Workm);
    pP->Rot_y = pEm->Cdir_y;
    pP2 = pEm->pSin_parts_ptr + 11;
    pP->pSuper = &pP2->Workm;
    pP->pOya_parts = (ulong *)pP2;
    pP += 2;
  } while (--n);
  pP = pEm->pSin_parts_ptr + 11;
  pP->Timer0 = 0;
  return 0;
}

ENEMY_WORK *Bow_Lim_dir_ck(VECTOR *pV, short Cdir_y, ulong Lim, short Dir) {
  GLOBAL *pG;
  ulong Em_num;
  ENEMY_WORK **ppEm;
  long x;
  long z;
  long CkDir;
  ulong L_max;
  ulong L;
  ENEMY_WORK *pLm;
  ENEMY_WORK *pAem;
  ulong DL_max;
  ENEMY_WORK *pDLm;

  pG = &G;
  L_max = 0x7fffffff;
  pLm = 0;
  DL_max = 0x7fffffff;
  pDLm = 0;
  Em_num = pG->Enemy_num;
  if (!Em_num) {
    return G.pEm;
  }
  L_max = Lim;
  ppEm = &G.pEnemy[2];
  do {
    pAem = *ppEm;
    if (!(pAem->Be_flg & BE_ACTIVE)) {
      ppEm++;
      continue;
    }
    if (pAem->Type & (TYPE_NO_MOVE | TYPE_SCE | TYPE_NO_TARGET)) {
      ppEm++;
      continue;
    }
    x = pV->vx - pAem->Pos_x;
    z = pV->vz - pAem->Pos_z;
    L = SquareRoot0(x * x + z * z);
    CkDir = Direction_ck(pV->vx, pV->vz, pAem->Pos_x, pAem->Pos_z);
    if (pAem->Life >= 0 && !Goto_pro(CkDir, Cdir_y, Dir, (short *)&x) && L_max > L) {
      L_max = L;
      pLm = pAem;
    }
    ppEm++;
  } while (ppEm != pG->ppEnemy_end);
  if (pLm) {
    return pLm;
  }
  return G.pEm;
}

short Rot_3D(long Vx, long Vz);
MATRIX *MulMatrix(MATRIX *m0, MATRIX *m1);
ulong Bow_goto_parts_no(ENEMY_WORK *pTa, MATRIX *pM, void *pBow_t);
void pl_mv05_w2_t1(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w2_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w1_t4(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w3_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w4_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);
void pl_mv05_w5_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key);

void (*pl_mv05_w0_tbl[7])(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) = {
  pl_mv05_w1_t0, pl_mv05_w1_t1, pl_mv05_w0_t2, pl_mv05_w1_t3, pl_mv05_w2_t4, pl_mv05_w1_t5, pl_mv05_w0_t6,
};

void (*pl_mv05_w1_tbl[6])(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) = {
  pl_mv05_w1_t0, pl_mv05_w1_t1, pl_mv05_w1_t2, pl_mv05_w1_t3, pl_mv05_w2_t4, pl_mv05_w1_t5,
};

short Bow_Room509[4] = {-0x2260, -0x7148, 0x67E8, 0x64C8};

/* Enemies whose blood uses the alternate CLUT effect when Blood_clut is set. */
static inline long Blood_clut_ck(long Id) {
  if (Id <= 0x24) {
    return 1;
  }
  if (Id == 0x28) {
    return 1;
  }
  if (Id >= 0x2A && Id <= 0x2D) {
    return 1;
  }
  if (Id >= 0x30 && Id <= 0x37) {
    return 1;
  }
  return 0;
}

void pl_bow(ENEMY_WORK *pEm) {
  PARTS_W *pP;
  MATRIX M;
  ulong i = 6;
  SVECTOR Sv;
  SVECTOR Spd;
  ulong L;
  PARTS_W *pP_ptr;
  PARTS_W *pO;
  uchar Ck = 1;
  SVECTOR Ts;
  SVECTOR Rot;
  SVECTOR Rot0;
  short Dy;
  ATTACK_WORK Aw = {-500, 0, 375, 25};
  short Water;
  ulong P_no;
  ENEMY_WORK *pTa;

  pP_ptr = pEm->pSin_parts_ptr + 20;
  if (pEm->Id == 14) {
    pP_ptr -= 3;
  }
  do {
    if (BOW_FP(pP_ptr)->R_0 == 255) {
      pP_ptr += 2;
      continue;
    }
    switch (BOW_FP(pP_ptr)->R_0) {
    case 0:
      pP_ptr->Be_flg |= PARTS_CULL | PARTS_DETACH;
      pP_ptr[1].Be_flg |= PARTS_CULL;
      BOW_FP(pP_ptr)->R_0 = 1;
      pP_ptr->Be_flg |= PARTS_SCALE;
      pP_ptr->Size_x = 0x1000;
      pP_ptr->Size_y = 0x2000;
      pP_ptr->Size_z = 0x1000;
      pP_ptr[1].Be_flg |= PARTS_SCALE;
      pP_ptr[1].Size_x = 0x1000;
      pP_ptr[1].Size_y = 0x2000;
      pP_ptr[1].Size_z = 0x1000;
      pP_ptr->Timer0 = 10;
      pP_ptr->Timer1 = 0;
      pP_ptr->Timer2 = 0;
      Sv.vx = 0;
      Sv.vz = 20 - (Rnd() & 1) * 40;
      if (pP_ptr->Pos_z == -100) {
        Sv.vx = 100;
        Sv.vz = 30 - (Rnd() & 1) * 60;
      }
      if (pP_ptr->Pos_z == 100) {
        Sv.vx = -100;
        Sv.vz = 30 - (Rnd() & 1) * 60;
      }
      Sv.vy = 0;
      RotMatrix(&Sv, &M);
      MulMatrix(&pP_ptr->Workm, &M);
      Sca_get_ground((VECTOR *)pP_ptr->Workm.t, 200, 0x2000, 0);
      if (Ground_in_flg) {
        BOW_FP(pP_ptr)->R_0 = 2;
        return;
      }
      Ck = 0;
    case 1:
      Sv.vx = 0;
      Sv.vy = 800;
      Sv.vz = 0;
      ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Spd);
      pP_ptr->Workm.t[0] += Spd.vx;
      pP_ptr->Workm.t[1] += Spd.vy;
      pP_ptr->Workm.t[2] += Spd.vz;
      if (!Ck) {
        pP_ptr->Workm.t[0] -= Spd.vx;
        pP_ptr->Workm.t[1] -= Spd.vy;
        pP_ptr->Workm.t[2] -= Spd.vz;
      }
      Bow_3D(&Spd, &Rot0);
      BOW_FP(pP_ptr)->Dir_y = Rot0.vy;
      if (!pP_ptr->Pos_z) {
        pTa = Bow_Lim_dir_ck((VECTOR *)pP_ptr->Workm.t, Rot0.vy, 10000, 800);
      } else {
        pTa = Bow_Lim_dir_ck((VECTOR *)pP_ptr->Workm.t, Rot0.vy, 5000, 800);
      }
      P_no = Bow_goto_parts_no(pTa, &pP_ptr->Workm, Pl_bow_hit_parts) & 0xffff;
      pP = &((ENEMY_WORK *)pTa)->pSin_parts_ptr[P_no];
      Ts.vx = (pP->Workm.t[0] - pP_ptr->Workm.t[0]) >> 3;
      Ts.vy = (pP->Workm.t[1] - pP_ptr->Workm.t[1]) >> 3;
      Ts.vz = (pP->Workm.t[2] - pP_ptr->Workm.t[2]) >> 3;
      Bow_3D(&Ts, &Rot);
      if (pTa != pEm && pP_ptr->Timer0) {
        Goto_pro(Rot.vy, Rot0.vy, 32, &Dy);
        Rot0.vy = Dy;
        Goto_pro(Rot.vz, Rot0.vz, 88, &Dy);
        Rot0.vz = Dy;
        RotMatrix(&Rot0, &pP_ptr->Workm);
        pP_ptr->Timer0--;
      }
      Sca_get_ground((VECTOR *)pP_ptr->Workm.t, 100, 0x2000, 0);
      if (Ground_in_flg) {
        BOW_FP(pP_ptr)->R_0 = 2;
      }
      if (pP_ptr->Workm.t[1] < Ceiling) {
        BOW_FP(pP_ptr)->R_0 = 2;
      }
      if (pP_ptr->Workm.t[0] > 30000 || pP_ptr->Workm.t[0] < -30000) {
        BOW_FP(pP_ptr)->R_0 = 2;
        pP_ptr->Timer1 = 1;
      }
      if (pP_ptr->Workm.t[1] > 30000 || pP_ptr->Workm.t[1] < -30000) {
        BOW_FP(pP_ptr)->R_0 = 2;
        pP_ptr->Timer1 = 1;
      }
      if (pP_ptr->Workm.t[2] > 30000 || pP_ptr->Workm.t[2] < -30000) {
        BOW_FP(pP_ptr)->R_0 = 2;
        pP_ptr->Timer1 = 1;
      }
      BOW_FP(pP_ptr)->pAe = (ENEMY_WORK *)Pos_em_at_ck((VECTOR *)pP_ptr->Workm.t, pP_ptr->Rot_y, &Aw, 12);
      if (BOW_FP(pP_ptr)->pAe) {
        P_no = Bow_goto_parts_no(BOW_FP(pP_ptr)->pAe, &pP_ptr->Workm, Pl_bow_hit_parts);
        P_no &= 0xffff;
      }
      Water = Water_ck(pP_ptr->Workm.t[0], pP_ptr->Workm.t[2]);
      if (Water) {
        if (Water < pP_ptr->Workm.t[1]) {
          Esp_call(ESP_BIT(ESP_SPLASH, 0, Rnd() * 2 + 0x418), Rot0.vy + 0x800, &pP_ptr->Workm, 0);
          Sv.vy = 200;
          Esp_call(ESP_BIT(ESP_SPLASH, 0, Rnd() * 2 + 0x418), Rot0.vy + 0x800, &pP_ptr->Workm, &Sv);
          Sv.vy = 400;
          Esp_call(ESP_BIT(ESP_SPLASH, 0, Rnd() * 2 + 0x418), Rot0.vy + 0x800, &pP_ptr->Workm, &Sv);
          Sv.vy = 600;
          Esp_call(ESP_BIT(ESP_SPLASH, 0, Rnd() * 2 + 0x418), Rot0.vy + 0x800, &pP_ptr->Workm, &Sv);
        }
        if (!pP_ptr->Timer2 && Water < pP_ptr->Workm.t[1]) {
          pP_ptr->Timer2 = 1;
          Sv.vx = pP_ptr->Workm.t[0];
          Sv.vy = Water;
          Sv.vz = pP_ptr->Workm.t[2];
          Esp_call(ESP_BIT(ESP_SPLASH, 5, Rnd() * 2 + 0x418), 0, &GsIDMATRIX, &Sv);
        }
      }
      if (BOW_FP(pP_ptr)->pAe) {
        BOW_FP(pP_ptr)->R_0 = 5;
        BOW_FP(pP_ptr)->Hit_no = P_no;
        BOW_FP(pP_ptr)->pAe->pDamage_work = pP_ptr;
        if (BOW_FP(pP_ptr)->pAe->Id == 0x21) {
          BOW_FP(pP_ptr)->pAe->Spd_x = Spd.vx;
          BOW_FP(pP_ptr)->pAe->Spd_y = Spd.vy;
          BOW_FP(pP_ptr)->pAe->Spd_z = Spd.vz;
        }
      }
      break;
    case 2:
      pP_ptr->Be_flg &= ~PARTS_SCALE;
      pP_ptr[1].Be_flg &= ~PARTS_SCALE;
      if (!pP_ptr->Timer1) {
        Snd_se_stad(SE_BIT(SE_ARMS, 10, SE_3D), (VECTOR *)pP_ptr->Workm.t);
      }
      pP_ptr->Timer0 = 20;
      BOW_FP(pP_ptr)->R_0 = 3;
      pP_ptr[1].Be_flg = 0;
      pP_ptr->Timer3 = pP_ptr->Workm.t[1];
      pP_ptr->Timer1 = -1;
      Sv.vx = 0;
      Sv.vy = 400;
      Sv.vz = 0;
      ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Spd);
      Sv.vx = pP_ptr->Workm.t[0] += Spd.vx;
      Sv.vy = pP_ptr->Workm.t[1] += Spd.vy;
      Sv.vz = pP_ptr->Workm.t[2] += Spd.vz;
    case 3:
      Sv.vx = 0;
      Sv.vy = pP_ptr->Timer1 * (pP_ptr->Timer0 << 3);
      Sv.vz = pP_ptr->Timer1 * (pP_ptr->Timer0 << 3);
      RotMatrix(&Sv, &M);
      MulMatrix0(&pP_ptr->Workm, &M, &pP_ptr->Workm);
      pP_ptr->Timer1 *= -1;
      if (pP_ptr->Timer0-- == 0) {
        BOW_FP(pP_ptr)->R_0 = 4;
      }
      if (G.Stage_no == 4 && G.Room_no == 9 && !Hani_ck((VECTOR *)pP_ptr->Workm.t, Bow_Room509)) {
        pP_ptr->Workm.t[1] -= 180;
      }
      break;
    case 4:
      pP_ptr->Be_flg = 0;
      pP_ptr[1].Be_flg = 0;
      BOW_FP(pP_ptr)->R_0 = 255;
      pO = pEm->pSin_parts_ptr + 11;
      pP_ptr->pSuper = &pO->Workm;
      pP_ptr->pOya_parts = &pO->Be_flg;
      pP_ptr->Be_flg |= PARTS_DETACH;
      pP_ptr->Pos_x = 200;
      pP_ptr->Pos_y = 0x390;
      pP_ptr->Pos_z = 0;
      break;
    case 5:
      pP_ptr->Be_flg &= ~PARTS_SCALE;
      pP_ptr[1].Be_flg &= ~PARTS_SCALE;
      pP_ptr->Timer0 = 75;
      if (BOW_FP(pP_ptr)->pAe->Id == 0x36 || BOW_FP(pP_ptr)->pAe->Id == 0x23) {
        pP_ptr->Timer0 = 10;
      }
      if (BOW_FP(pP_ptr)->pAe->Id == 0x26) {
        pP_ptr->Timer0 = 0;
      }
      BOW_FP(pP_ptr)->R_0 = 6;
      pP_ptr->Timer3 = pP_ptr->Workm.t[1];
      pP_ptr->Timer1 = -1;
      pP = &BOW_FP(pP_ptr)->pAe->pSin_parts_ptr[BOW_FP(pP_ptr)->Hit_no];
      Ts.vx = pP->Workm.t[0] - pP_ptr->Workm.t[0];
      Ts.vy = pP->Workm.t[1] - pP_ptr->Workm.t[1];
      Ts.vz = pP->Workm.t[2] - pP_ptr->Workm.t[2];
      Bow_3D(&Ts, &Rot);
      RotMatrix(&Rot, &pP_ptr->Workm);
      L = SquareRoot0(Ts.vx * Ts.vx + Ts.vz * Ts.vz);
      L = SquareRoot0(L * L + Ts.vy * Ts.vy);
      Sv.vx = 0;
      Sv.vy = (L >> 2) * 3;
      Sv.vz = 0;
      ApplyMatrixSV(&pP_ptr->Workm, &Sv, &Spd);
      pP_ptr->Workm.t[0] += Spd.vx;
      pP_ptr->Workm.t[1] += Spd.vy;
      pP_ptr->Workm.t[2] += Spd.vz;
      Snd_se_stad(SE_BIT(SE_ARMS, 15, SE_3D), (VECTOR *)pP_ptr->Workm.t);
      pO = &BOW_FP(pP_ptr)->pAe->pSin_parts_ptr[BOW_FP(pP_ptr)->Hit_no];
      MulLMatrix(&pO->Workm, &pP_ptr->Workm, (MATRIX *)pP_ptr->M);
      pP_ptr->pSuper = &pO->Workm;
      pP_ptr->pOya_parts = &pO->Be_flg;
      pP_ptr->Be_flg &= ~PARTS_DETACH;
      if (!(BOW_FP(pP_ptr)->pAe->Be_flg & BE_NO_BLOOD)) {
        pO = &BOW_FP(pP_ptr)->pAe->pSin_parts_ptr[BOW_FP(pP_ptr)->Hit_no];
        Sv.vx = pP_ptr->Pos_x;
        Sv.vy = pP_ptr->Pos_y;
        Sv.vz = pP_ptr->Pos_z;
        if (Blood_clut) {
          if (Blood_clut_ck(BOW_FP(pP_ptr)->pAe->Id)) {
            Esp_call(ESP_BIT(0, ((BOW_FP(pP_ptr)->pAe->Be_flg & BE_BLOOD_MASK) >> 19) + 0x10, 0x1bb8),
                     BOW_FP(pP_ptr)->Dir_y - 0x800, &pO->Workm, &Sv);
          } else {
            Esp_call(ESP_BIT(0, (BOW_FP(pP_ptr)->pAe->Be_flg & BE_BLOOD_MASK) >> 19, 0x1bb8),
                     BOW_FP(pP_ptr)->Dir_y - 0x800, &pO->Workm, &Sv);
          }
        } else {
          Esp_call(ESP_BIT(0, (BOW_FP(pP_ptr)->pAe->Be_flg & BE_BLOOD_MASK) >> 19, 0x1bb8),
                   BOW_FP(pP_ptr)->Dir_y - 0x800, &pO->Workm, &Sv);
        }
      }
    case 6:
      if (pP_ptr->Timer0-- == 0) {
        BOW_FP(pP_ptr)->R_0 = 4;
      }
      if (!(pP_ptr->Timer0 & 3) && !(BOW_FP(pP_ptr)->pAe->Be_flg & BE_NO_BLOOD)) {
        pO = &BOW_FP(pP_ptr)->pAe->pSin_parts_ptr[BOW_FP(pP_ptr)->Hit_no];
        Sv.vx = pP_ptr->Pos_x;
        Sv.vy = pP_ptr->Pos_y;
        Sv.vz = pP_ptr->Pos_z;
        if (Blood_clut) {
          if (Blood_clut_ck(BOW_FP(pP_ptr)->pAe->Id)) {
            Esp_call(ESP_BIT(0, ((BOW_FP(pP_ptr)->pAe->Be_flg & BE_BLOOD_MASK) >> 19) + 0x10, (Rnd() + 0x200) * 2),
                     BOW_FP(pP_ptr)->Dir_y - 0x800, &pO->Workm, &Sv);
          } else {
            Esp_call(ESP_BIT(0, (BOW_FP(pP_ptr)->pAe->Be_flg & BE_BLOOD_MASK) >> 19, (Rnd() + 0x200) * 2),
                     BOW_FP(pP_ptr)->Dir_y - 0x800, &pO->Workm, &Sv);
          }
        } else {
          Esp_call(ESP_BIT(0, (BOW_FP(pP_ptr)->pAe->Be_flg & BE_BLOOD_MASK) >> 19, (Rnd() + 0x200) * 2),
                   BOW_FP(pP_ptr)->Dir_y - 0x800, &pO->Workm, &Sv);
        }
      }
    }
    pP_ptr += 2;
  } while (--i);
}

const PL_MOT5 Gun_taiki_mot_w2 = {{0, 18, 12, 0, 15}};
const PL_MOT5 Gun_at_mot_w2 = {{0, 16, 10, 0, 13}};
const PL_MOT5 Gun_atend_mot_w2 = {{0, 17, 11, 0, 14}};
const PL_JTG3 Pl_mv05_w3_han = {{4, 1, 2}};

const short pl_mv05_w4_t2_init[6] = {0, 14, 10, 0, 12, 0};

void (*pl_mv05_w2_tbl[6])(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) = {
  pl_mv05_w1_t0, pl_mv05_w2_t1, pl_mv05_w2_t2, pl_mv05_w1_t3, pl_mv05_w1_t4, pl_mv05_w1_t5,
};

void (*pl_mv05_w3_tbl[6])(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) = {
  pl_mv05_w1_t0, pl_mv05_w2_t1, pl_mv05_w3_t2, pl_mv05_w1_t3, pl_mv05_w2_t4, pl_mv05_w1_t5,
};

void (*pl_mv05_w4_tbl[6])(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) = {
  pl_mv05_w1_t0, pl_mv05_w1_t1, pl_mv05_w4_t2, pl_mv05_w1_t3, pl_mv05_w2_t4, pl_mv05_w1_t5,
};

void (*pl_mv05_w5_tbl[6])(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) = {
  pl_mv05_w1_t0, pl_mv05_w2_t1, pl_mv05_w5_t2, pl_mv05_w1_t3, pl_mv05_w2_t4, pl_mv05_w1_t5,
};

long Goto_pro(short Tdir, short Pdir, short Add_dir, short *pDir) {
  ushort D;
  D = (Add_dir + (Tdir - Pdir)) & 0xfff;
  if (D < Add_dir + Add_dir) {
    *pDir = Tdir;
    return 0;
  }
  Pdir -= Add_dir;
  if (D <= 0x800) Pdir += Add_dir + Add_dir;
  *pDir = Pdir;
  return 1;
}

void Bow_3D(SVECTOR *pTs, SVECTOR *pRot) {
  short Dir0;
  short Dir1;
  long Len;

  Dir0 = Rot_3D(pTs->vx, pTs->vz);
  Len = SquareRoot0(pTs->vx * pTs->vx + pTs->vz * pTs->vz);
  Dir1 = Rot_3D(Len, pTs->vy * -1);
  Dir1 -= 0x400;
  Dir1 &= 0xfff;
  pRot->vx = 0;
  pRot->vy = Dir0;
  pRot->vz = Dir1;
}

short Rot_3D(long Vx, long Vz) {
  long Kakudo;
  Kakudo = ((Vz > 0) << 11) + 0x400;
  if (Vx) {
    Kakudo = catan((Vz << 12) / Vx);
    return ((0x1000 - ((Vx < 0) << 11)) - Kakudo) & 0xfff;
  }
  return Kakudo;
}

ulong Pos_em_at_ck(VECTOR *pP, short Cdir_y, ATTACK_WORK *pAtw, ulong W_no) {
  GLOBAL *pG;
  ulong Em_num;
  ENEMY_WORK **ppEm;
  ulong Off;
  ENEMY_WORK *pLm;
  ENEMY_WORK *pAem;
  ulong Ck;
  ulong Dy;
  ATTACK_WEAPON_EM *pAwe;
  long Dir;

  pG = &G;
  pLm = 0;
  Em_num = pG->Enemy_num;
  if (!Em_num) {
    return 0;
  }
  Off = W_no >> 28;
  ppEm = &G.pEnemy[2];
  do {
    pAem = *ppEm;
    if (!(pAem->Be_flg & BE_ACTIVE)) {
      ppEm++;
      continue;
    }
    if (pAem->Damage_cnt) {
      ppEm++;
      continue;
    }
    if (pAem->Life < 0) {
      ppEm++;
      continue;
    }
    if (pAem->Type & (TYPE_NO_MOVE | TYPE_SCE)) {
      ppEm++;
      continue;
    }
    Ck = 0;
    pAem->Damage_flg &= 0xff00;
    Dy = pAem->Pos_y + pAem->Atd[0].Ofs_y + (pAem->Atd[0].At_h + 100) - pP->vy;
    if (Dy < (pAem->Atd[0].At_h + 100) * 2) {
      pAtw->Half_R_z += pAem->Eff_at_r >> 2;
      pAtw->R_x += pAem->Eff_at_r >> 2;
      if (Attack_r_ck1(pP, Cdir_y, (VECTOR *)pAem->Atd, pAtw)) {
        Ck = 1;
        pAem->Damage_flg |= Ck;
        pLm = pAem;
        if (!(W_no & 0x10000)) {
          break;
        }
        pAwe = pEnemy_damage_tbl[pLm->Id - 16];
        pAwe += (W_no & 0xffff) - 1;
        pLm->Life -= (pAwe->Damage >> (Off * 10)) & 0x3ff;
        if (*(ulong *)&pLm->Routine_0 != Swap32(0xc02)) {
          pLm->Tmp_routine = Get_le32(&pLm->Routine_0);
        }
        *(ulong *)&pLm->Routine_0 = Swap32(2);
        if (pLm->Life < 0) {
          *(ulong *)&pLm->Routine_0 = Swap32(3);
        }
        pLm->Damage_no = 1;
        if (W_no & 0x20000) {
          Dir = pLm->Atd[0].Ofs_y >> 1;
          if (pLm->Pos_y + Dir < pP->vy) {
            pLm->Damage_no = 0;
          }
          if ((pLm->Be_flg & BE_JTG_HIGH) && pLm->Pos_y + Dir * 2 + Dir > pP->vy) {
            pLm->Damage_no = 2;
          }
        }
        pLm->Damage_no += Off * 3;
        pLm->Routine_1 = W_no & 0xffff;
        pLm->Damage_cnt &= DAMAGE_LOCK;
        pLm->Damage_cnt |= (pAwe->SubDamage >> 9) & 0x7f;
        Dir = Direction_ck(pP->vx, pP->vz, pLm->Pos_x, pLm->Pos_z);
        Dir -= pLm->Cdir_y;
        if (((Dir + 0x400) & 0xfff) < 0x800) {
          pLm->Damage_flg |= DMGF_FROM_BEHIND;
        }
        if (((Dir + 0x600) & 0xfff) < 0x400) {
          pLm->Damage_flg |= DMGF_FROM_RIGHT;
        }
        if (((Dir - 0x200) & 0xfff) < 0x400) {
          pLm->Damage_flg |= DMGF_FROM_LEFT;
        }
        ppEm++;
        continue;
      }
      pAtw->Half_R_z -= pAem->Eff_at_r >> 2;
      pAtw->R_x -= pAem->Eff_at_r >> 2;
    }
    ppEm++;
  } while (ppEm != pG->ppEnemy_end);
  if (W_no & 0x10000) {
    return (ulong)pLm;
  }
  if (pLm) {
    pAwe = pEnemy_damage_tbl[pLm->Id - 16];
    pAwe += (W_no & 0xffff) - 1;
    pLm->Life -= (pAwe->Damage >> (Off * 10)) & 0x3ff;
    if (*(ulong *)&pLm->Routine_0 != Swap32(0xc02) && *(ulong *)&pLm->Routine_0 != Swap32(0xc03)) {
      pLm->Tmp_routine = Get_le32(&pLm->Routine_0);
    }
    *(ulong *)&pLm->Routine_0 = Swap32(2);
    if (pLm->Life < 0) {
      *(ulong *)&pLm->Routine_0 = Swap32(3);
    }
    pLm->Damage_no = 1;
    if (W_no & 0x20000) {
      Dir = pLm->Atd[0].Ofs_y >> 1;
      if (pLm->Pos_y + Dir < pP->vy) {
        pLm->Damage_no = 0;
      }
      if ((pLm->Be_flg & BE_JTG_HIGH) && pLm->Pos_y + Dir * 2 + Dir > pP->vy) {
        pLm->Damage_no = 2;
      }
    }
    if ((W_no & 0x40000) && pLm->nFloor == G.pEm->nFloor) {
      pLm->Damage_no = 0;
    }
    pLm->Damage_no += Off * 3;
    pLm->Routine_1 = W_no & 0xffff;
    pLm->Damage_cnt &= DAMAGE_LOCK;
    pLm->Damage_cnt |= (pAwe->SubDamage >> 9) & 0x7f;
    Dir = Direction_ck(pP->vx, pP->vz, pLm->Pos_x, pLm->Pos_z);
    Dir -= pLm->Cdir_y;
    if (((Dir + 0x400) & 0xfff) < 0x800) {
      pLm->Damage_flg |= DMGF_FROM_BEHIND;
    }
    if (((Dir + 0x600) & 0xfff) < 0x400) {
      pLm->Damage_flg |= DMGF_FROM_RIGHT;
    }
    if (((Dir - 0x200) & 0xfff) < 0x400) {
      pLm->Damage_flg |= DMGF_FROM_LEFT;
    }
    return (ulong)pLm;
  }
  return 0;
}

ulong Pos_pl_at_ck(VECTOR *pP, ulong Len, long Down_life) {
  GLOBAL *pG = &G;
  ENEMY_WORK **ppEm;
  long x;
  long z;
  long Pl_num;
  long i;
  ENEMY_WORK *pLm;
  ENEMY_WORK *pAem;
  ulong Y;
  ulong L;

  pLm = 0;
  i = 0;
  Pl_num = 1;
  if (G.Status_flg & STAT_SUB_PLAYER) {
    Pl_num = 2;
  }
  ppEm = G.pEnemy;
  do {
    pAem = *ppEm;
    if (!(pAem->Be_flg & BE_ACTIVE)) {
      ppEm++;
      i++;
      continue;
    }
    if (pAem->Damage_cnt) {
      ppEm++;
      i++;
      continue;
    }
    if (pAem->Life < 0) {
      ppEm++;
      i++;
      continue;
    }
    if (pAem->Type & (TYPE_NO_MOVE | TYPE_SCE)) {
      ppEm++;
      i++;
      continue;
    }
    pAem->Damage_flg &= 0xff00;
    Y = pAem->Pos_y + pAem->Atd[0].Ofs_y + pAem->Atd[0].At_h - pP->vy;
    if (Y < (ulong)(pAem->Atd[0].At_h * 2)) {
      x = pP->vx - pAem->Pos_x;
      z = pP->vz - pAem->Pos_z;
      L = SquareRoot0(x * x + z * z);
      if (L < Len) {
        pLm = pAem;
        *(ulong *)&pAem->Routine_0 = Swap32(2);
        if (i) {
          pAem->Life -= Down_life;
          G.Partner_life -= Down_life;
          if (pAem->Life < 0) {
            *(ulong *)&pAem->Routine_0 = Swap32(3);
          }
        } else if (Pl_life_down(Down_life, 0) == 2) {
          *(ulong *)&pAem->Routine_0 = Swap32(3);
        }
      }
    }
    i++;
    ppEm++;
  } while (--Pl_num != 0);
  return (ulong)pLm;
}

ulong Bow_goto_parts_no(ENEMY_WORK *pTa, MATRIX *pM, void *pBow_t) {
  ulong LL;
  ulong i;
  ulong j;
  uchar *pBhp;
  PARTS_W *pP_ptr;
  ulong S_parts_no;
  ulong S_ll;

  S_ll = 0x7fffffff;
  if (pTa->Id < 16) {
    return 0;
  }
  pBhp = (uchar *)pBow_t + (pTa->Id - 16) * 8;
  i = 4;
  j = 0;
  do {
    pP_ptr = &pTa->pSin_parts_ptr[*pBhp];
    LL = __abs(pP_ptr->Workm.t[1] - pM->t[1]);
    LL += SquareRoot0((pP_ptr->Workm.t[0] - pM->t[0]) * (pP_ptr->Workm.t[0] - pM->t[0]) +
                      (pP_ptr->Workm.t[2] - pM->t[2]) * (pP_ptr->Workm.t[2] - pM->t[2]));
    if (S_ll > LL) {
      S_ll = LL;
      S_parts_no = *pBhp | j << 16;
    }
    pBhp += 2;
    j++;
  } while (--i != 0);
  return S_parts_no;
}

static inline void init_Weapon_at(ENEMY_WORK *pEm, ATTACK_WEAPON_TBL *At_tbl_top) {
  if (G.Enemy_num != 0) {
    pEm->Attw_seq_no = 0;
    pEm->Attw_timer = At_tbl_top->At_seq_top[pEm->Attw_seq_no].Timer;
  }
}

static inline void Hand_ck(ENEMY_WORK *pEm, long Ck_pos_y, short Type) {
  long Base_pos_y;

  pEm->Be_flg &= ~(PL_AIM_UP | PL_AIM_LEVEL | PL_AIM_DOWN);
  Base_pos_y = pEm->Pos_y + Ghand_len[Type - 1][Mw_ck[pEm->Id] + 2];
  if (Type == 13 && pEm->Id == 14) {
    Base_pos_y = Ghand_len[12][2] + pEm->Pos_y;
  }
  Base_pos_y *= pEm->Parts0_pos_y;
  Base_pos_y >>= 12;
  if (Ck_pos_y < Base_pos_y + Ghand_len[Type - 1][0]) {
    pEm->Be_flg |= PL_AIM_UP;
  } else if (Ck_pos_y > Base_pos_y + Ghand_len[Type - 1][1]) {
    pEm->Be_flg |= PL_AIM_DOWN;
  } else {
    pEm->Be_flg |= PL_AIM_LEVEL;
  }
}

static inline void Pl_water(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  pP_ptr = pEm->pSin_parts_ptr;
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr->M, &pP_ptr->Workm);
  Sv.vx = pP_ptr->Workm.t[0];
  Sv.vy = pEm->Water;
  Sv.vz = pP_ptr->Workm.t[2];
  Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x818), pEm->Cdir_y - Rnd() * 4, &GsIDMATRIX, &Sv);
  Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0x818), pEm->Cdir_y + 0x400 - Rnd() * 4, &GsIDMATRIX, &Sv);
  Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0xc00), pEm->Cdir_y + 0x800 - Rnd() * 4, &GsIDMATRIX, &Sv);
  Esp_call(ESP_BIT(ESP_SPLASH, 0x0, Rnd() * 4 + 0xc00), pEm->Cdir_y + 0xc00 - Rnd() * 4, &GsIDMATRIX, &Sv);
}

/* Keeps the gatling gun's barrel turning. */
static inline void Gat_lp_st(ENEMY_WORK *pEm) {
  PARTS_W *pP;

  pP = pEm->pSin_parts_ptr + 16;
  if ((pEm->Id & 1) && pEm->Id < 10) {
    pP += 4;
  }
  if (pEm->Id == 14) {
    pP++;
  }
  pP->Timer2 = 1;
}

void pl_mv05_w2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  (*pl_mv05_w2_tbl[pEm->Routine_2])(pEm, Kan, Seq, Key);
}

void pl_mv05_w2_t1(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  PL_MOT5 Gun_taiki_mot = Gun_taiki_mot_w2;
  ushort Work;

  Work = (pEm->Status_flg & ACT_AIM_MASK) >> 13;
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    *(ulong *)&pEm->Move_no = Swap32(Gun_taiki_mot.v[Work] + 0x70000);
    G.Room_player_flg |= ROOM_PL_AIM_GUN | ROOM_PL_AIM;
  }
  if (!(Key & KEY_AIM)) {
    SET_ROUTINE_2_3_W(pEm, PL_WEP_LOWER);
    return;
  }
  if ((pEm->Type & PL_TYPE_WEAPON_MASK) != ITEM_SPARKSHOT && (pEm->Type & PL_TYPE_WEAPON_MASK) != ITEM_GATLING_GUN) {
    if ((Key & KEY_AIM_UP) && !(pEm->Status_flg & ACT_AIM_UP)) {
      pEm->Routine_3 = 0;
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_UP;
      return;
    }
    if ((Key & KEY_AIM_DOWN) && !(pEm->Status_flg & ACT_AIM_DOWN)) {
      pEm->Routine_3 = 0;
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_DOWN;
      return;
    }
    if (!(Key & (KEY_AIM_UP | KEY_AIM_DOWN)) && !(pEm->Status_flg & ACT_AIM_LEVEL)) {
      pEm->Routine_3 = 0;
      pEm->Status_flg &= ~ACT_AIM_MASK;
      pEm->Status_flg |= ACT_AIM_LEVEL;
      return;
    }
  }
  if (!(G.Weapon_mugen & 1) && (!(G.System_flg & SYS_US) || !(G.System_flg & 0x800))) {
    if (G.Key_idx == 2) {
      if (G.Padd1_trg & PADD_R) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_RETARGET);
      }
    } else if (G.Padd1_trg & PADD_L) {
      SET_ROUTINE_2_3_W(pEm, PL_WEP_RETARGET);
    }
  }
  if (Key & KEY_FIRE) {
    if (Tama_ck_i(pEm->Type & PL_TYPE_WEAPON_MASK)) {
      SET_ROUTINE_2_3_W(pEm, PL_WEP_FIRE);
      return;
    }
    if (G.Key_trg & KEY_FIRE) {
      if ((uchar)Tama_reload_ck()) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_RELOAD);
      } else {
        Snd_se_stad(SE_BIT(SE_ARMS, 1, SE_3D), (VECTOR *)&pEm->Pos_x);
      }
    }
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= 64;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += 64;
  }
  (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
}

void pl_mv05_w2_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  PL_MOT5 Gun_at_mot = Gun_at_mot_w2;
  PL_MOT5 Gun_atend_mot = Gun_atend_mot_w2;
  uchar Jtg_no;

  Hand_ck(pEm, pEm->pSin_parts_ptr[14].Workm.t[1], pEm->Type & PL_TYPE_WEAPON_MASK);
  Jtg_no = (pEm->Be_flg & (PL_AIM_UP | PL_AIM_LEVEL | PL_AIM_DOWN)) >> 29;
  switch (pEm->Routine_3) {
    case 0:
      *(ulong *)&pEm->Move_no = Swap32(Gun_at_mot.v[(pEm->Status_flg & ACT_AIM_MASK) >> 13] + 0x70000);
      (*pl_mv05_t2_init[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
      Rumble_ramp(10, 0, Pl_weapon_rumble_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 2][2], 0);
    case 1:
      pEm->Move_no = Gun_at_mot.v[(pEm->Status_flg & ACT_AIM_MASK) >> 13];
      pEm->Hokan_flg = 7;
      init_Weapon_at(pEm, &Pl_weapon_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][Gun_jtg_bit[Jtg_no]]);
      pEm->Routine_3 = 2;
      pEm->Timer3 = 9;
    case 2:
      if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_SUB_MACHINE_GUN) {
        if (pEm->Move_cnt % 3 == 0 && !Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0)) {
          pEm->Routine_3 = 3;
          return;
        }
      } else if (!Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0)) {
        pEm->Routine_3 = 3;
        return;
      }
      G.Room_player_flg |= ROOM_PL_SHOT;
      Weapon_at_ck(pEm, ((pEm->Type & PL_TYPE_WEAPON_MASK) - 1) << 16 | Jtg_no,
                   &Pl_weapon_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][Gun_jtg_bit[Jtg_no]]);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      (*pl_mv05_t2_spr[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
      if (!(Key & KEY_AIM)) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_LOWER);
        return;
      }
      if ((Key & KEY_AIM_UP) && !(pEm->Status_flg & ACT_AIM_UP)) {
        pEm->Routine_3 = 1;
        pEm->Status_flg &= ~ACT_AIM_MASK;
        pEm->Status_flg |= ACT_AIM_UP;
        if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_FLAMETHROWER) {
          Snd_se_stad(SE_BIT(SE_ARMS, 13, SE_3D), (VECTOR *)&pEm->Pos_x);
          Rumble_pulse(4, 0);
          Rumble_set(5, 250, 0);
        }
        return;
      }
      if ((Key & KEY_AIM_DOWN) && !(pEm->Status_flg & ACT_AIM_DOWN)) {
        pEm->Routine_3 = 1;
        pEm->Status_flg &= ~ACT_AIM_MASK;
        pEm->Status_flg |= ACT_AIM_DOWN;
        if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_FLAMETHROWER) {
          Snd_se_stad(SE_BIT(SE_ARMS, 13, SE_3D), (VECTOR *)&pEm->Pos_x);
          Rumble_pulse(4, 0);
          Rumble_set(5, 250, 0);
        }
        return;
      }
      if (!(Key & (KEY_AIM_UP | KEY_AIM_DOWN)) && !(pEm->Status_flg & ACT_AIM_LEVEL)) {
        pEm->Routine_3 = 1;
        pEm->Status_flg &= ~ACT_AIM_MASK;
        pEm->Status_flg |= ACT_AIM_LEVEL;
        if ((pEm->Type & PL_TYPE_WEAPON_MASK) == ITEM_FLAMETHROWER) {
          Snd_se_stad(SE_BIT(SE_ARMS, 13, SE_3D), (VECTOR *)&pEm->Pos_x);
        }
        return;
      }
      if (!(Key & KEY_FIRE)) {
        pEm->Routine_3 = 3;
        return;
      }
      if (pEm->Water && (short)pEm->Water < pEm->Ground && !(pEm->Move_cnt & 3)) {
        Pl_water(pEm);
      }
      break;
    case 3:
      *(ulong *)&pEm->Move_no = Swap32(Gun_atend_mot.v[(pEm->Status_flg & ACT_AIM_MASK) >> 13] + 0x70000);
      pEm->Routine_3 = 4;
    case 4:
      pEm->Routine_3 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      if (Key & KEY_FIRE) {
        if (Tama_ck_i(pEm->Type & PL_TYPE_WEAPON_MASK)) {
          SET_ROUTINE_2_3_W(pEm, 0x100 | PL_WEP_FIRE);
          return;
        }
        if (G.Key_trg & KEY_FIRE) {
          if ((uchar)Tama_reload_ck()) {
            SET_ROUTINE_2_3_W(pEm, PL_WEP_RELOAD);
          } else {
            Snd_se_stad(SE_BIT(SE_ARMS, 1, SE_3D), (VECTOR *)&pEm->Pos_x);
          }
        }
      }
      break;
    case 5:
      SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
      break;
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= 32;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += 32;
  }
}

void pl_mv05_w1_t4(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    *(ulong *)&pEm->Move_no = Swap32(0x70013);
  }
  if (Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
    SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_W_SE) {
    Snd_se_stad(SE_BIT(SE_ARMS, (Get_le32(pEm->pNow_seq) & SEQF_W_SE_NO) >> 16, SE_3D), (VECTOR *)&pEm->Pos_x);
  }
  if ((Get_le32(pEm->pNow_seq) & SEQF_W_MAG_OUT) && (pEm->Status_flg & ACT_MAG_LOADED)) {
    Mag_set(pEm);
    pEm->Status_flg &= ~ACT_MAG_LOADED;
  }
  if (Get_le32(pEm->pNow_seq) & SEQF_W_MAG_IN) {
    Tama_reload();
    pEm->Status_flg |= ACT_MAG_LOADED;
  }
}

void pl_mv05_w3(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  (*pl_mv05_w3_tbl[pEm->Routine_2])(pEm, Kan, Seq, Key);
}

void pl_mv05_w3_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  SVECTOR svec;
  PL_JTG3 Han = Pl_mv05_w3_han;
  PARTS_W *pP;
  uchar i;
  ATTACK_WEAPON_TBL *pAwt;
  uchar Jtg_no;

  switch (pEm->Routine_3) {
    case 0:
      pEm->Routine_3 = 1;
      *(ulong *)&pEm->Move_no = Swap32(0x7000a);
      G.Room_player_flg |= ROOM_PL_SHOT;
      (*pl_mv05_t2_init[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
      i = 2;
      do {
        Jtg_no = Han.v[i];
        pAwt = &Pl_weapon_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][Gun_jtg_bit[Jtg_no]];
        init_Weapon_at(pEm, pAwt);
        *(ulong *)&pEm->Sce_free2 =
          Swap_half32(Weapon_at_ck(pEm, ((pEm->Type & PL_TYPE_WEAPON_MASK) - 1) << 16 | Jtg_no | 0x8000, pAwt));
        if (*(ulong *)&pEm->Sce_free2) {
          break;
        }
      } while (--i);
      Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
      Rumble_pulse(3, 0);
      Rumble_set(5, 150, 0);
    case 1:
      if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
      }
      if (pEm->Move_cnt == 4 && Swap_half32(*(ulong *)&pEm->Sce_free2)) {
        pEm->Routine_3 = 2;
        *(ulong *)&pEm->Move_no = Swap32(0xb);
        Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 1);
        Pl_weapon_rumble(pEm);
      }
      if (pEm->Move_cnt == 1) {
        pP = pEm->pSin_parts_ptr + 11;
        svec.vx = 130;
        svec.vy = 1300;
        svec.vz = 0;
        Esp_call(ESP_BIT(ESP_MUZZLE, 0x28, 0x1800), 0, &pP->Workm, &svec);
      }
      if (pEm->Move_cnt == 1 && !*(ulong *)&pEm->Sce_free2) {
        pP = pEm->pSin_parts_ptr + 11;
        svec.vx = 130;
        svec.vy = 1720;
        svec.vz = 0;
        Esp_call(ESP_BIT(ESP_SPARK, 0x3, 0x1000), (short)pEm->Cdir_y, &pP->Workm, &svec);
      }
      if (pEm->Water && (short)pEm->Water < pEm->Ground && pEm->Move_cnt < 6 && (pEm->Move_cnt & 1)) {
        Pl_water(pEm);
      }
      break;
    case 2:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
        *(ulong *)&pEm->Spd_x = 0;
        pEm->Spd_z = 0;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt > 20 && !(Key & KEY_AIM)) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
        *(ulong *)&pEm->Spd_x = 0;
        pEm->Spd_z = 0;
        return;
      }
      if (pEm->Water && (short)pEm->Water < pEm->Ground && pEm->Move_cnt < 6 && (pEm->Move_cnt & 1)) {
        Pl_water(pEm);
      }
      if (pEm->Move_cnt == 1) {
        pP = pEm->pSin_parts_ptr + 11;
        svec.vx = 130;
        svec.vy = 1720;
        svec.vz = 0;
        Esp_call(ESP_BIT(ESP_SPARK, 0x2, 0x1000), (short)pEm->Cdir_y, &pP->Workm, &svec);
      }
      G.Status_flg &= ~STAT_PL_BUSY;
      break;
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= 8;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += 8;
  }
  if (!(Key & KEY_AIM) && pEm->Move_cnt > (Pl_weapon_kyan[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][2] & 0x7f)) {
    SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
    return;
  }
}

void pl_mv05_w4(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  (*pl_mv05_w4_tbl[pEm->Routine_2])(pEm, Kan, Seq, Key);
}

void pl_mv05_w4_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  PL_MOT5 Gun_at_mot = *(PL_MOT5 *)pl_mv05_w4_t2_init;
  uchar Jtg_no;

  if (pEm->Routine_3 == 0) {
    pEm->Routine_3 = 1;
    *(ulong *)&pEm->Move_no = Swap32(Gun_at_mot.v[(pEm->Status_flg & ACT_AIM_MASK) >> 13] + 0x70000);
    G.Room_player_flg |= ROOM_PL_SHOT;
    (*pl_mv05_t2_init[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
  }
  Hand_ck(pEm, pEm->pSin_parts_ptr[14].Workm.t[1], pEm->Type & PL_TYPE_WEAPON_MASK);
  Jtg_no = (pEm->Be_flg & (PL_AIM_UP | PL_AIM_LEVEL | PL_AIM_DOWN)) >> 29;
  if (Flg_ck(G.Common_flg, COM_CUSTOM_HANDGUN_MODE) && pEm->Move_cnt == 3) {
    pEm->Move_cnt = 10;
    pEm->Hokan_flg = 3;
  }
  if (pEm->Move_cnt == 0 || pEm->Move_cnt == 3 || pEm->Move_cnt == 6) {
    if (pEm->Move_cnt) {
      if (Key & KEY_FIRE) {
        if (!Tama_ck_i(pEm->Type & PL_TYPE_WEAPON_MASK)) {
          pEm->Move_cnt = 10;
          pEm->Hokan_flg = 3;
        } else {
          init_Weapon_at(pEm, &Pl_weapon_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][Gun_jtg_bit[Jtg_no]]);
          Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
          Pl_gun_flare(pEm, pEm->pSin_parts_ptr + 11);
          Pl_weapon_rumble(pEm);
        }
      } else {
        pEm->Move_cnt = 10;
        pEm->Hokan_flg = 3;
      }
    } else {
      init_Weapon_at(pEm, &Pl_weapon_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][Gun_jtg_bit[Jtg_no]]);
      Tama_decrease_i(pEm->Type & PL_TYPE_WEAPON_MASK, 0);
      Pl_gun_flare(pEm, pEm->pSin_parts_ptr + 11);
      Pl_weapon_rumble(pEm);
    }
  }
  Weapon_at_ck(pEm, ((pEm->Type & PL_TYPE_WEAPON_MASK) - 1) << 16 | Jtg_no,
               &Pl_weapon_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][Gun_jtg_bit[Jtg_no]]);
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= 8;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += 8;
  }
  if (!(Key & KEY_AIM) && pEm->Move_cnt > (Pl_weapon_kyan[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][2] & 0x7f)) {
    SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
    return;
  }
  if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
    SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
    *(ulong *)&pEm->Spd_x = 0;
    pEm->Spd_z = 0;
  }
  if (pEm->Water && (short)pEm->Water < pEm->Ground && pEm->Move_cnt < 6 && (pEm->Move_cnt & 1)) {
    Pl_water(pEm);
  }
  (*pl_mv05_t2_spr[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
}

void pl_mv05_w5(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  (*pl_mv05_w5_tbl[pEm->Routine_2])(pEm, Kan, Seq, Key);
}

void pl_mv05_w5_t2(ENEMY_WORK *pEm, ulong Kan, ulong Seq, ulong Key) {
  uchar Jtg_no;

  Jtg_no = 2;
  switch (pEm->Routine_3) {
    case 0:
      pEm->Status_flg |= ACT_AIM_LEVEL;
      *(ulong *)&pEm->Move_no = Swap32(0x7000a);
      (*pl_mv05_t2_init[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
      init_Weapon_at(pEm, &Pl_weapon_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][Gun_jtg_bit[Jtg_no]]);
      pEm->Routine_3 = 1;
      Snd_se_stad(SE_BIT(SE_ARMS, 11, SE_3D), (VECTOR *)&pEm->Pos_x);
      Rumble_ramp(15, 0, Pl_weapon_rumble_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 2][2], 0);
    case 1:
      Gat_lp_st(pEm);
      if ((uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8))) {
        *(ulong *)&pEm->Move_no = Swap32(0x7000b);
        pEm->Routine_3 = 2;
      }
      break;
    case 2:
      Gat_lp_st(pEm);
      G.Room_player_flg |= ROOM_PL_SHOT;
      Weapon_at_ck(pEm, ((pEm->Type & PL_TYPE_WEAPON_MASK) - 1) << 16 | Jtg_no,
                   &Pl_weapon_tbl[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1][Gun_jtg_bit[Jtg_no]]);
      (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      (*pl_mv05_t2_spr[(pEm->Type & PL_TYPE_WEAPON_MASK) - 1])(pEm);
      if (!(Key & KEY_AIM)) {
        SET_ROUTINE_2_3_W(pEm, PL_WEP_LOWER);
        Snd_se_stad(SE_BIT(SE_ARMS, 12, SE_3D), (VECTOR *)&pEm->Pos_x);
        return;
      }
      if (!(Key & KEY_FIRE)) {
        pEm->Routine_3 = 3;
        return;
      }
      if (pEm->Water && (short)pEm->Water < pEm->Ground && !(pEm->Move_cnt & 3)) {
        Pl_water(pEm);
      }
      break;
    case 3:
      *(ulong *)&pEm->Move_no = Swap32(0x7000d);
      pEm->Routine_3 = 4;
      pEm->Spd_x = 0;
      Snd_se_stad(SE_BIT(SE_ARMS, 12, SE_3D), (VECTOR *)&pEm->Pos_x);
    case 4:
      pEm->Routine_3 += (uchar)Joint_move(pEm, Kan, Seq, JOINT_BLEND(8));
      if (Key & KEY_FIRE) {
        if (Tama_ck_i(pEm->Type & PL_TYPE_WEAPON_MASK)) {
          SET_ROUTINE_2_3_W(pEm, 0x100 | PL_WEP_FIRE);
          return;
        }
        if (G.Key_trg & KEY_FIRE) {
          if ((uchar)Tama_reload_ck()) {
            SET_ROUTINE_2_3_W(pEm, PL_WEP_RELOAD);
          } else {
            Snd_se_stad(SE_BIT(SE_ARMS, 1, SE_3D), (VECTOR *)&pEm->Pos_x);
          }
        }
      }
      break;
    case 5:
      SET_ROUTINE_2_3_W(pEm, PL_WEP_AIM);
      break;
  }
  if (Key & KEY_TURN_LEFT) {
    pEm->Cdir_y -= 8;
  }
  if (Key & KEY_TURN_RIGHT) {
    pEm->Cdir_y += 8;
  }
}
