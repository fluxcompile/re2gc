#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "oba.h"
#include "pad.h"
#include "sca.h"
#include "sound.h"
#include "sub.h"

/* Em34: G, fourth form. */

typedef struct EM34_FREE {
  short Kabe_dir;          /* 0x00 */
  ushort Etc_flg;          /* 0x02 */
  uchar Dm_timer0;         /* 0x04 */
  uchar Dm_cnt;            /* 0x05 */
  uchar At_timer;          /* 0x06 */
  uchar Kabe_no;           /* 0x07 */
  uchar Mg_rout0;          /* 0x08 */
  char Mg_timer0;          /* 0x09 */
  short Mg_dir;            /* 0x0A */
  short Jyu;               /* 0x0C */
  uchar Tj_r;              /* 0x0E */
  uchar Iki;               /* 0x0F */
  uchar Kuchi_r0;          /* 0x10 */
  uchar Kuchi_r1;          /* 0x11 */
  short Kuchi_t0;          /* 0x12 */
  short Kuchi_t1;          /* 0x14 */
  char Kuchi_t2;           /* 0x16 */
  char Kuchi_t3;           /* 0x17 */
  short Kubi_dir_z;        /* 0x18 */
  uchar J_timer0;          /* 0x1A */
  uchar J_timer1;          /* 0x1B */
  uchar Kuchi_no;          /* 0x1C */
  uchar Kuchi_no1;         /* 0x1D */
  uchar Jump_num;          /* 0x1E */
  uchar Kin_cnt;           /* 0x1F */
  ushort Etc_timer;        /* 0x20 */
  uchar Cu_cnt;            /* 0x22 */
  uchar Up_cnt;            /* 0x23 */
  uchar Atk_wait;          /* 0x24 */
} EM34_FREE;

#define EM34_FP(pEm) ((EM34_FREE *)&(pEm)->Free)

/* EM34_FREE.Etc_flg */
#define EM34_ETC_DM_DECAY 0x1
#define EM34_ETC_HIT_PL 0x2
#define EM34_ETC_NO_DODGE 0x4
#define EM34_ETC_WALL_JUMPED 0x8
#define EM34_ETC_FALLING 0x10
#define EM34_ETC_ON_UPPER 0x20
#define EM34_ETC_WIDE_SCA 0x40
#define EM34_ETC_AIRBORNE 0x80
#define EM34_ETC_DIE_PENDING 0x100
#define EM34_ETC_JUST_HIT 0x200
#define EM34_ETC_FLINCHING 0x400
#define EM34_ETC_EYES_STILL 0x800
#define EM34_ETC_HOLD_HITBOX 0x1000

typedef void (*EM34_FUNC)(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
typedef void (*EM34_BR_FUNC)(ENEMY_WORK *pEm);
typedef void (*EM34_KUCHI_FUNC)(ENEMY_WORK *pEm, PARTS_W *pP_ptr);

#define EM34_COLOR1(pP) (*(ulong *)&(pP)->Free[0])
#define EM34_COLOR2(pP) (*(ulong *)&(pP)->Free[2])

static void Em34_after(ENEMY_WORK *pEm);
static void Em34_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv00_br(ENEMY_WORK *pEm);
static void Em34_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv01_br(ENEMY_WORK *pEm);
static void Em34_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv02_br(ENEMY_WORK *pEm);
static void Em34_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv03_br(ENEMY_WORK *pEm);
static void Em34_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv04_br(ENEMY_WORK *pEm);
static void Em34_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv05_br(ENEMY_WORK *pEm);
static void Em34_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv06_br(ENEMY_WORK *pEm);
static void Em34_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv07_br(ENEMY_WORK *pEm);
static void Em34_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv08_br(ENEMY_WORK *pEm);
static void Em34_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv09_br(ENEMY_WORK *pEm);
static void Em34_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv0a_br(ENEMY_WORK *pEm);
static void Em34_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv0b_br(ENEMY_WORK *pEm);
static void Em34_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv0c_br(ENEMY_WORK *pEm);
static void Em34_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv0d_br(ENEMY_WORK *pEm);
static void Em34_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv0e_br(ENEMY_WORK *pEm);
static void Em34_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv0f_br(ENEMY_WORK *pEm);
static void Em34_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_mv10_br(ENEMY_WORK *pEm);
static void Em34_mv10(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_Tume_color(ENEMY_WORK *pEm, ulong Flg);
static void Em34_spdm(ENEMY_WORK *pEm);
static void Em34_mgdm(ENEMY_WORK *pEm);
static void Em34_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_Damage_33(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_Damage_34(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldamege_Em134(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldie_Em134(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em34_pldie01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static ulong Em34_kabe_dir(ENEMY_WORK *pEm, short Ck);
static void Em34_hand_right(ENEMY_WORK *pEm, MATRIX *pM);
static void Em34_hand_left(ENEMY_WORK *pEm, MATRIX *pM);
static void Em34_kuchi_move(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em34_kuchi_mv0(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em34_kuchi_mv1(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em34_kuchi_mv2(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em34_kuchi_mv3(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em34_kuchi_mv4(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em34_kuchi_mv5(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em34_kuchi_mv6(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em34_kubi(ENEMY_WORK *pEm);
static void Em34_dir_spd(ENEMY_WORK *pEm, short Dir, SVECTOR *pSpd);
static ulong Em34_Jh_init(ENEMY_WORK *pEm, ulong Mem_top);
static void Em34_Jh_move(ENEMY_WORK *pEm);
static void Em34_core_set_dest(uchar No, short D_x, short D_y);
static void Em34_core_me_mv(ENEMY_WORK *pEm, uchar No);
static ulong Em34_pl_pos(ENEMY_WORK *pEm, SVECTOR *pSv, ulong L, ushort Flg);
static void Em34_pos_set(ENEMY_WORK *pEm);

static SVECTOR Em34_T_PL_POS = {0, 0, 0, 0};
static short Em34_hosei_pos[9][2] = {
  {0, 0}, {700, 700}, {700, -700}, {-700, 700}, {-700, 700},
  {1400, 1400}, {1400, -1400}, {-1400, 1400}, {-1400, -1400},
};
static short Em34_mv10_pos[8][2] = {
  {-18000, -11000}, {-18000, -14500}, {-18000, -18000}, {-18000, -21300},
  {-9000, -11000}, {-9000, -14500}, {-9000, -18000}, {-9000, -21300},
};
static uchar Em34_uppos_no[4] = {0, 0, 0, 0};
static short Em34_mv10_downpos[16][2] = {
  {-21800, -7400}, {-21800, -16200}, {-21800, -25100}, {-18000, -25200},
  {-13200, -25200}, {-13200, -16100}, {-13200, -7300}, {-17900, -7300},
  {-13800, -7300}, {-13900, -16200}, {-13900, -25400}, {-9200, -25400},
  {-5100, -25400}, {-5100, -16700}, {-5100, -7200}, {-9100, -7200},
};
static EM34_FUNC Em34_routine_0[8] = {
  Em34_Init, Em34_Move, Em34_Damage, Em34_Die, Em34_Scenario, 0, 0, Em34_Dead,
};
static uchar Em34_Me3_0[4] = {3, 46, 54, 58};
static uchar Em34_Me4_0[15] = {14, 26, 29, 31, 32, 33, 34, 35, 44, 45, 46, 47, 48, 49, 52};
static uchar Em34_Me3_1[9] = {8, 0, 24, 28, 33, 40, 41, 42, 43};
static uchar Em34_Me4_1[1] = {0};
static uchar Em34_Me3_2[13] = {12, 47, 48, 49, 50, 51, 52, 53, 54, 57, 186, 189, 190};
static uchar Em34_Me4_2[6] = {5, 23, 24, 25, 26, 68};
static MEDAMA Em34_Me[3] = {
  {0, 0, 0, 0, 0, 0, 0, 0, Em34_Me3_0, Em34_Me4_0, 16, 18, -17, 15, -12},
  {0, 0, 0, 0, 0, 0, 0, 0, Em34_Me3_1, Em34_Me4_1, 5, 5, -5, 5, -5},
  {0, 0, 0, 0, 0, 0, 0, 0, Em34_Me3_2, Em34_Me4_2, 10, 18, -17, 15, -12},
};
static EM34_FUNC Em34_Move_type[4] = {
  Em34_Move_type00, Em34_Move_type01, Em34_Move_type01, Em34_Move_type01,
};
static EM34_BR_FUNC Em34_mv_br_type00[18] = {
  Em34_mv00_br, Em34_mv01_br, Em34_mv02_br, Em34_mv03_br, Em34_mv04_br, Em34_mv05_br, Em34_mv06_br,
  Em34_mv07_br, Em34_mv08_br, Em34_mv09_br, Em34_mv0a_br, Em34_mv0b_br, Em34_mv0c_br, Em34_mv0d_br,
  Em34_mv0e_br, Em34_mv0f_br, Em34_mv10_br, Em34_mv10_br,
};
static EM34_FUNC Em34_mv_type00[18] = {
  Em34_mv00, Em34_mv01, Em34_mv02, Em34_mv03, Em34_mv04, Em34_mv05, Em34_mv06, Em34_mv07,
  Em34_mv08, Em34_mv09, Em34_mv0a, Em34_mv0b, Em34_mv0c, Em34_mv0d, Em34_mv0e, Em34_mv0f,
  Em34_mv10, Em34_mv10,
};
static char Em34_iki[64] = {
  12, 23, 35, 43, 51, 60, 66, 71, 75, 79, 82, 86, 89, 92, 94, 96, 97, 98, 99, 100, 99, 98, 97, 96, 94, 92, 89, 87, 85,
  83, 80, 78, 75, 72, 68, 65, 62, 58, 54, 49, 44, 39, 34, 29, 24, 19, 13, 7, 0, -6, -15, -11, -26, -30, -32, -34, -35,
  -35, -34, -31, -25, -20, -10, 0
};

static short D_em34_3F1F8 = 0;
static uchar Em34_uppos = 0;
static uchar Em34_pl_downpos_no = 0;
static short Em34_back_pos_x = 0;
static short Em34_back_pos_z = 0;
static short Em34_sake_cnt = 0;
static short Chg_t = 0;
static ulong Em34_kage_rgb = 0;

void Em134(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  KAGE_WORK *pKw;
  ENEMY_WORK **ppEm;
  ENEMY_WORK *pWk;

  Root_ck(pEm, (VECTOR *)&PL->Pos_x, 0, 0);
  if ((uchar)Guide_check(pEm->Pos_x, pEm->Pos_z) == 0xff) {
    pEm->Dest_x = PL->Pos_x;
    pEm->Dest_z = PL->Pos_z;
  }
  if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (EM34_FP(pEm)->Etc_flg & EM34_ETC_DM_DECAY && EM34_FP(pEm)->Dm_timer0-- == 0) {
    if (EM34_FP(pEm)->Dm_cnt) {
      EM34_FP(pEm)->Dm_cnt--;
    }
    EM34_FP(pEm)->Dm_timer0 = 15;
    if (!EM34_FP(pEm)->Dm_cnt) {
      EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_DM_DECAY;
    }
  }
  if (EM34_FP(pEm)->At_timer) {
    EM34_FP(pEm)->At_timer--;
  }
  if (EM34_FP(pEm)->J_timer0) {
    EM34_FP(pEm)->J_timer0--;
  }
  if (EM34_FP(pEm)->J_timer1) {
    EM34_FP(pEm)->J_timer1--;
  }
  if (EM34_FP(pEm)->Atk_wait) {
    EM34_FP(pEm)->Atk_wait--;
  }
  if (pEm->Routine_0 && pEm->Type & 1) {
    pKw = pEm->pKage_work;
    pKw->Half_x = pEm->Pos_y * 23 / 100 + 2300;
    pKw->Half_z = pEm->Pos_y * 13 / 100 + 1300;
  }
  Em34_pos_set(pEm);
  Em34_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  Em34_mgdm(pEm);
  Em34_kuchi_move(pEm, &pEm->pSin_parts_ptr[10]);
  Em34_kubi(pEm);
  if (!(pEm->Move_cnt & 0x1f) && !(EM34_FP(pEm)->Etc_flg & EM34_ETC_EYES_STILL)) {
    Em34_core_set_dest(0, 15 - Rnd() % 30, 15 - Rnd() % 30);
    Em34_core_set_dest(1, 10 - Rnd() % 20, 10 - Rnd() % 20);
    Em34_core_set_dest(2, 15 - Rnd() % 30, 15 - Rnd() % 30);
  }
  Em34_core_me_mv(pEm, 0);
  Em34_core_me_mv(pEm, 1);
  Em34_core_me_mv(pEm, 2);
  Em_seq_sound(pEm);
  Oba_set_ofs(pEm, (VECTOR *)&pEm->Pos_x);
  pP_ptr = &pEm->pSin_parts_ptr[26];
  pEm->Atd[1].X = pP_ptr->Workm.t[0];
  pEm->Atd[1].Z = pP_ptr->Workm.t[2];
  pEm->At_em_no = 0xff;
  ppEm = G.pEnemy;
  pWk = *ppEm;
  Oba_ck_hit(pWk, pEm);
  if (EM34_FP(pEm)->Etc_flg & EM34_ETC_WIDE_SCA) {
    Sca_ck_em(pEm, 0x600);
  } else {
    Sca_ck_em(pEm, 0x400);
  }
  EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_WIDE_SCA;
  if (!(EM34_FP(pEm)->Etc_flg & EM34_ETC_HOLD_HITBOX) && pEm->Atd[0].At_w < 1400) {
    pEm->Atd[0].At_w += 10;
    pEm->Atd[0].At_d += 10;
    pEm->Atd[0].W += 10;
    pEm->Atd[0].D += 10;
  }
  pEm->Be_flg &= ~BE_NO_SHADOW;
  if (pEm->Ground) {
    pEm->Be_flg |= BE_NO_SHADOW;
  }
}

static void Em34_after(ENEMY_WORK *pEm) {
  if (pEm->Type & 1) {
    Em34_Jh_move(pEm);
  }
}

static void Em34_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  KAGE_WORK *pKw;

  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  if (G.System_flg & SYS_US) {
    pEm->Life = 1000;
    if (G.System_flg & SYS_EASY) {
      pEm->Life = 900;
    }
  } else {
    pEm->Life = 1100;
    if (G.System_flg & SYS_EASY) {
      pEm->Life = 1000;
    }
  }
  if (Hard_flg) {
    pEm->Life = 1300;
  }
  pEm->D_life_u = -126;
  pEm->D_life_c = -126;
  pEm->D_life_d = -126;
  pP_ptr = &pEm->pSin_parts_ptr[26];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 26;
  NECK_FP(pP_ptr)->N_rot_y = 0;
  NECK_FP(pP_ptr)->N_rot_z = 0;
  NECK_FP(pP_ptr)->Add_dir_y = 16;
  NECK_FP(pP_ptr)->Add_dir_z = 32;
  NECK_FP(pP_ptr)->L_rot_y = 228;
  NECK_FP(pP_ptr)->L_rot_z = 212;
  EM34_FP(pEm)->Dm_timer0 = 0;
  EM34_FP(pEm)->Dm_cnt = 0;
  EM34_FP(pEm)->At_timer = 0;
  EM34_FP(pEm)->Etc_flg = 0;
  EM34_FP(pEm)->Kuchi_r0 = 0;
  EM34_FP(pEm)->Kuchi_r1 = 0;
  EM34_FP(pEm)->Kubi_dir_z = 0;
  EM34_FP(pEm)->Tj_r = 0;
  EM34_FP(pEm)->Iki = 0;
  EM34_FP(pEm)->J_timer0 = 0;
  EM34_FP(pEm)->J_timer1 = 0;
  EM34_FP(pEm)->Etc_timer = 0;
  EM34_FP(pEm)->Cu_cnt = 0;
  EM34_FP(pEm)->Kin_cnt = 0;
  EM34_FP(pEm)->Atk_wait = 0;
  pEm->nOba = 2;
  pEm->Atd[0].Ofs_x = 400;
  pEm->Atd[0].Ofs_y = -2000;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 1100;
  pEm->Atd[0].At_h = 2000;
  pEm->Atd[0].At_d = 1100;
  pEm->Atd[0].W = 1100;
  pEm->Atd[0].D = 1100;
  pEm->Atd[1].Ofs_x = 0;
  pEm->Atd[1].Ofs_y = -2000;
  pEm->Atd[1].Ofs_z = 0;
  pEm->Atd[1].At_w = 1000;
  pEm->Atd[1].At_h = 2000;
  pEm->Atd[1].At_d = 1000;
  pEm->Atd[1].W = 1000;
  pEm->Atd[1].D = 1000;
  Em34_Me[0].Tate = 0;
  Em34_Me[0].Yoko = 0;
  Em34_Me[0].Tate_d = 0;
  Em34_Me[0].Yoko_d = 0;
  Em34_Me[0].Tate_mv = 0;
  Em34_Me[0].Yoko_mv = 0;
  Em34_Me[0].Tate_a = 0;
  Em34_Me[0].Yoko_a = 0;
  Em34_Me[1].Tate = 0;
  Em34_Me[1].Yoko = 0;
  Em34_Me[1].Tate_d = 0;
  Em34_Me[1].Yoko_d = 0;
  Em34_Me[1].Tate_mv = 0;
  Em34_Me[1].Yoko_mv = 0;
  Em34_Me[1].Tate_a = 0;
  Em34_Me[1].Yoko_a = 0;
  Em34_Me[2].Tate = 0;
  Em34_Me[2].Yoko = 0;
  Em34_Me[2].Tate_d = 0;
  Em34_Me[2].Yoko_d = 0;
  Em34_Me[2].Tate_mv = 0;
  Em34_Me[2].Yoko_mv = 0;
  Em34_Me[2].Tate_a = 0;
  Em34_Me[2].Yoko_a = 0;
  pEm->Eff_at_r = 800;
  pEm->Be_flg |= BE_JTG_MASK;
  SET_MOTION(pEm, 0, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  Kage_work_set9((ulong *)&pEm->pKage_work, 0, 0x70805dc, 0, (VECTOR *)pEm->pSin_parts_ptr->Workm.t);
  G.pPldamage_Em[pEm->Id - 16] = (void *)Pldamege_Em134;
  G.pPldie_Em[pEm->Id - 16] = (void *)Pldie_Em134;
  pEm->Be_flg |= BE_NO_PUSH;
  pEm->Be_flg &= ~BE_SE_ALT;
  G.pFree_work = (uchar *)Em34_Jh_init(pEm, (ulong)G.pFree_work);
  pEm->pTafter_func = Em34_after;
  PL->pEnemy_ptr = pEm;
  PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
  PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
  if (!pEm->Type) {
    pP_ptr = pEm->pSin_parts_ptr;
    i = 27;
    do {
      KUCHI_SA(pP_ptr, 3) = 0x1000;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr++;
    } while (--i != 0);
    pP_ptr = pEm->pSin_parts_ptr;
    Sa_parts_offset_allmv(pEm, pP_ptr);
    pEm->Routine_1 = 1;
    pEm->pSin_parts_ptr[26].Be_flg &= ~PARTS_HIDE;
    Chg_t = 100;
    pEm->Type = 0;
    pP_ptr = &pEm->pSin_parts_ptr[10];
    KUCHI_SA(pP_ptr, 4) = 0;
    KUCHI_SA(pP_ptr, 5) = 0;
    KUCHI_SA(pP_ptr, 6) = 0;
    KUCHI_SA(pP_ptr, 7) = 0;
    Sa_parts_allmv(pEm, pP_ptr);
    pEm->Routine_1 = 13;
    EM34_FP(pEm)->Etc_flg |= EM34_ETC_HOLD_HITBOX;
    if (Us_flg) {
      ((void **)pEnemy_damage_tbl_us)[pEm->Id - 16] = Em34_damage_tbl0;
    } else {
      pEnemy_damage_tbl[pEm->Id - 16] = Em34_damage_tbl0;
    }
    pEm->pKage_work->Use = 0;
    pEm->Type |= TYPE_SCE;
  } else {
    pEm->Type = 3;
    pEm->Life += 100;
    pEm->pSin_parts_ptr[26].Be_flg |= PARTS_HIDE;
    pP_ptr = pEm->pSin_parts_ptr;
    i = 27;
    do {
      KUCHI_SA(pP_ptr, 3) = 0;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr++;
    } while (--i != 0);
    pP_ptr = pEm->pSin_parts_ptr;
    Sa_parts_offset_allmv(pEm, pP_ptr);
    pEm->Life = 700;
    if (G.System_flg & SYS_EASY) {
      pEm->Life = 500;
    }
    pEm->Sce_free0 |= 2;
    pEm->Atd[0].Ofs_y = -1500;
    pEm->Atd[0].At_h = 1500;
    pEm->Atd[1].Ofs_y = -1500;
    pEm->Atd[1].At_h = 1500;
    pKw = pEm->pKage_work;
    pKw->Half_x = 0x8fc;
    pKw->Half_z = 0x514;
    pEm->Be_flg |= BE_SE_ALT;
    if (Us_flg) {
      ((void **)pEnemy_damage_tbl_us)[pEm->Id - 16] = Em34_damage_tbl1;
    } else {
      pEnemy_damage_tbl[pEm->Id - 16] = Em34_damage_tbl1;
    }
    pEm->Be_flg &= ~BE_JTG_HIGH;
    SET_ROUTINE(pEm, 1, 4, 0, 0);
    EM34_FP(pEm)->Kuchi_r0 = 0;
    EM34_FP(pEm)->Kuchi_r1 = 0;
    pEm->Damage_cnt &= ~DAMAGE_LOCK;
    EM34_FP(pEm)->At_timer = 90;
    EM34_FP(pEm)->J_timer0 = 0;
    EM34_FP(pEm)->Atk_wait = 90;
    EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_HOLD_HITBOX;
    pEm->Spd_x = 0;
    pEm->Spd_y = 0;
    pEm->Spd_z = 0;
    pEm->Atd[0].At_w -= 50;
    pEm->Atd[0].At_d -= 50;
    pEm->Atd[0].W -= 50;
    pEm->Atd[0].D -= 50;
  }
}

static void Em34_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em34_Move_type[pEm->Type & 0x3f](pEm, Kan, Seq);
  if (EM34_FP(pEm)->Etc_flg & EM34_ETC_DIE_PENDING && !(EM34_FP(pEm)->Etc_flg & EM34_ETC_AIRBORNE)) {
    SET_ROUTINE(pEm, 3, 0, 0, 0);
  }
}

static void Em34_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em34_mv_br_type00[pEm->Routine_1](pEm);
  Em34_mv_type00[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em34_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em34_mv_br_type00[pEm->Routine_1](pEm);
  Em34_mv_type00[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em34_mv00_br(ENEMY_WORK *pEm) {
  ulong LL;
  short Dir1;
  short Dir2;

  LL = pEm->L_pl;
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  Dir2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 800);
}

static void Em34_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  ulong i;
  short Weight_delta;
  KAGE_WORK *pKw;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 11, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_NO_YAW;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Life = 700;
      if (G.System_flg & SYS_EASY) {
        pEm->Life = 500;
      }
      if (Hard_flg) {
        pEm->Life = 1100;
      }
      pEm->Sce_free0 |= 2;
      break;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      pEm->Timer0 = 150;
      pEm->Routine_2 = 3;
      pEm->Timer1 = 0x1000;
    case 3:
      pP_ptr = &pEm->pSin_parts_ptr[10];
      KUCHI_SA(pP_ptr, 3) = pEm->Timer1 + Em34_iki[EM34_FP(pEm)->Iki] * 3;
      if (pEm->Timer0 < 80) {
        KUCHI_SA(pP_ptr, 3) += (Rnd() & 0x3f) * (1 - (pEm->Timer0 & 1) * 2);
        if (!(pEm->Timer0 & 1)) {
          pP_ptr = &pEm->pSin_parts_ptr[11];
          Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | Rnd() & 1, Rnd() * 4 + 0x830), Rnd() << 4, &pP_ptr->Workm, 0);
          pP_ptr = &pEm->pSin_parts_ptr[15];
          Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | Rnd() & 1, Rnd() * 4 + 0x830), Rnd() << 4, &pP_ptr->Workm, 0);
        }
      }
      if (pEm->Timer0 < 30 && !(pEm->Timer0 & 1)) {
        pP_ptr = &pEm->pSin_parts_ptr[11];
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | Rnd() & 1, Rnd() * 4 + 0x1000), Rnd() << 4, &pP_ptr->Workm, 0);
        pP_ptr = &pEm->pSin_parts_ptr[15];
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | Rnd() & 1, Rnd() * 4 + 0x1000), Rnd() << 4, &pP_ptr->Workm, 0);
      }
      if (pEm->Timer0 < 30) {
        KUCHI_SA(pP_ptr, 3) += (Rnd() & 0x3f) * (1 - (pEm->Timer0 & 1) * 2);
        EM34_FP(pEm)->Iki++;
        EM34_FP(pEm)->Iki &= 0x3f;
        pP_ptr = &pEm->pSin_parts_ptr[26];
        KUCHI_SA(pP_ptr, 3) = pEm->Timer1 + Em34_iki[EM34_FP(pEm)->Iki] * 3;
        Sa_parts_allmv(pEm, pP_ptr);
        pEm->Timer1 -= 0x30;
      }
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 4;
      }
      EM34_FP(pEm)->Iki++;
      EM34_FP(pEm)->Iki &= 0x3f;
      pP_ptr = &pEm->pSin_parts_ptr[10];
      Sa_parts_allmv(pEm, pP_ptr);
      break;
    case 4:
      SET_MOTION(pEm, 12, 0, 15, 0);
      pEm->Routine_2 = 5;
      pEm->Atd[0].Ofs_y = -1500;
      pEm->Atd[0].At_h = 1500;
      pEm->Atd[1].Ofs_y = -1500;
      pEm->Atd[1].At_h = 1500;
      pEm->Timer1 = 0;
    case 5:
      pKw = pEm->pKage_work;
      pKw->Half_x += 100;
      if (pKw->Half_x > 0x8fc) {
        pKw->Half_x = 0x8fc;
      }
      pKw->Half_z -= 10;
      if (pKw->Half_z < 0x514) {
        pKw->Half_z = 0x514;
      }
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pP_ptr = pEm->pSin_parts_ptr;
      i = 0;
      do {
        if (i == 10 || i == 26) {
          pP_ptr++;
          continue;
        }
        KUCHI_SA(pP_ptr, 3) -= 0x40;
        if (KUCHI_SA(pP_ptr, 3) < 0) {
          KUCHI_SA(pP_ptr, 3) = 0;
        }
        Sa_parts_allmv(pEm, pP_ptr);
        pP_ptr++;
      } while (++i < 27);
      if (pEm->Move_cnt && !(pEm->Type & 1)) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        KUCHI_SA(pP_ptr, 3) -= pEm->Timer1;
        KUCHI_SA(pP_ptr, 3) += (Rnd() & 0xff) * (1 - (pEm->Timer0 & 1) * 2);
        if (KUCHI_SA(pP_ptr, 3) < 0) {
          KUCHI_SA(pP_ptr, 3) = 0;
          pEm->Type |= 1;
          pEm->pSin_parts_ptr[26].Be_flg |= PARTS_HIDE;
          EM34_FP(pEm)->Kuchi_r0 = 4;
          EM34_FP(pEm)->Kuchi_r1 = 0;
        }
        pP_ptr = &pEm->pSin_parts_ptr[26];
        KUCHI_SA(pP_ptr, 3) -= pEm->Timer1;
        if (KUCHI_SA(pP_ptr, 3) < 0) {
          KUCHI_SA(pP_ptr, 3) = 0;
        }
        Sa_parts_allmv(pEm, pP_ptr);
      }
      pEm->Timer1 += 2;
      pP_ptr = &pEm->pSin_parts_ptr[10];
      Weight_delta = (Rnd() & 0x3f) * (1 - (pEm->Timer0 & 1) * 2);
      KUCHI_SA(pP_ptr, 3) += Weight_delta;
      Sa_parts_allmv(pEm, pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[26];
      KUCHI_SA(pP_ptr, 3) += Weight_delta;
      Sa_parts_allmv(pEm, pP_ptr);
      pEm->Timer0++;
      if (pEm->Move_cnt == 120) {
        EM34_FP(pEm)->Kuchi_r0 = 3;
        EM34_FP(pEm)->Kuchi_r1 = 0;
      }
      if (pEm->Move_cnt == 140) {
        EM34_FP(pEm)->Kuchi_r0 = 4;
        EM34_FP(pEm)->Kuchi_r1 = 0;
        pEm->Be_flg |= BE_SE_ALT;
      }
      if (pEm->Move_cnt & 1 && pEm->Move_cnt < 45) {
        pP_ptr = &pEm->pSin_parts_ptr[11];
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | Rnd() & 1, Rnd() * 4 + 0x1000), Rnd() << 4, &pP_ptr->Workm, 0);
        pP_ptr = &pEm->pSin_parts_ptr[15];
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | Rnd() & 1, Rnd() * 4 + 0xc18), Rnd() << 4, &pP_ptr->Workm, 0);
        pP_ptr = &pEm->pSin_parts_ptr[16];
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | Rnd() & 1, Rnd() * 4 + 0x1000), Rnd() << 4, &pP_ptr->Workm, 0);
      }
      break;
    case 6:
      SET_MOTION(pEm, 10, 0, 7, 0);
      pEm->Routine_2 = 7;
      pEm->Type = 1;
      if (Us_flg) {
        ((void **)pEnemy_damage_tbl_us)[pEm->Id - 16] = Em34_damage_tbl1;
      } else {
        pEnemy_damage_tbl[pEm->Id - 16] = Em34_damage_tbl1;
      }
      pEm->Be_flg &= ~BE_JTG_HIGH;
      pEm->pSin_parts_ptr[26].Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[26];
      KUCHI_SA(pP_ptr, 3) = 0;
      pP_ptr = &pEm->pSin_parts_ptr[10];
      KUCHI_SA(pP_ptr, 3) = 0;
    case 7:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 8;
        pEm->Sce_free0 |= 8;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 8:
      SET_MOTION(pEm, 5, 0, 15, 0);
      pEm->Routine_2 = 9;
      pEm->Timer0 = 0;
      pEm->Timer2 = (Rnd() & 0xf) + 1;
      Em34_sake_cnt = 0;
      Snd_se_enem(0, pEm);
    case 9:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        Snd_se_enem(11, pEm);
      }
      if (pEm->Sce_free0 & 0x10) {
        SET_ROUTINE(pEm, 1, 3, 0, 0);
        pEm->Neck_flg &= ~NECK_NO_YAW;
        EM34_FP(pEm)->Kuchi_r0 = 5;
        EM34_FP(pEm)->Kuchi_r1 = 0;
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM34_FP(pEm)->At_timer = 90;
        EM34_FP(pEm)->J_timer0 = 0;
        EM34_FP(pEm)->Atk_wait = 90;
        EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_HOLD_HITBOX;
        pEm->Spd_x = 0;
        pEm->Spd_y = 0;
        pEm->Spd_z = 0;
        pEm->Atd[0].At_w -= 50;
        pEm->Atd[0].At_d -= 50;
        pEm->Atd[0].W -= 50;
        pEm->Atd[0].D -= 50;
      }
      Add_speedXZ(pEm, 0);
  }
}

static uchar Em34_mv02_tbl[2][2] = {
  {30, 7},
  {19, 20},
};
static short Em34_mv05_dir[4] = {3072, 0, 1024, 2048};

static void Em34_mv01_br(ENEMY_WORK *pEm) {
  ulong LL;
  short Dir0;
  short Dir1;
  short Dir2;

  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x5f4);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x200);
  Dir2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  if (!Dir1 && LL < 4000 && !EM34_FP(pEm)->At_timer) {
    SET_ROUTINE(pEm, 1, 2, 0, 0);
  }
  if (!Dir2 && LL < 2000) {
    SET_ROUTINE(pEm, 1, 8, 0, 0);
  }
  if (pEm->Life < 700) {
    SET_ROUTINE(pEm, 1, 0, 0, 0);
    pEm->Damage_cnt |= DAMAGE_LOCK;
  }
}

static void Em34_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  VECTOR Tv;
  SCA_DATA *pSca;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 31, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      Em34_sake_cnt = 0;
      Snd_se_enem(0, pEm);
    case 1:
      if (Em34_sake_cnt) {
        Em34_sake_cnt--;
        Goto00(pEm, Em34_back_pos_x, Em34_back_pos_z, -0x10);
      } else {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x10);
        if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 0x338)) {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x20);
        }
      }
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x += 10;
      if (pEm->Sca_info & 1) {
        pEm->Timer0++;
        if (pEm->Timer0 > 90) {
          Tv.vx = pEm->Atd[0].X;
          Tv.vy = pEm->Atd[0].Y;
          Tv.vz = pEm->Atd[0].Z;
          Sca_ck_hit(&Tv, 0x6a4, 1, 0x500);
          if (G.pSca_hit_data[0]) {
            pSca = G.pSca_hit_data[0];
            Em34_back_pos_x = pSca->X + (pSca->W >> 1);
            Em34_back_pos_z = pSca->Z + (pSca->D >> 1);
            Em34_sake_cnt = 8;
          }
        }
      } else {
        pEm->Timer0 = 0;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em34_mv02_br(ENEMY_WORK *pEm) {
}

static void Em34_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv0;
  SVECTOR Sv1;
  PARTS_W *pP_ptr;
  short Ck;
  short Ck2;

  switch (pEm->Routine_2) {
    case 0:
      pEm->Timer2 = Rnd() >> (Rnd() & 7) & 1;
      if (pEm->L_pl < 2500) {
        pEm->Timer2 = 1;
      }
      pEm->Timer3 = 0;
      SET_MOTION(pEm, pEm->Timer2 + 3, 0, 15, 0);
      pEm->Routine_2 = 1;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x20);
      pEm->Timer1 = 0;
      pEm->Timer0 = 0;
      EM34_FP(pEm)->J_timer0 = 0;
      EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_HIT_PL;
      Snd_se_enem(0, pEm);
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        if (EM34_FP(pEm)->Etc_flg & EM34_ETC_HIT_PL) {
          pEm->Routine_2 = 2;
          break;
        }
        if (PL->Life < 0) {
          pEm->Routine_2 = 2;
          break;
        }
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM34_FP(pEm)->At_timer = 10;
      }
      if (!pEm->Timer1 && pEm->L_pl < 4000 && !Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x200) &&
          pEm->Move_cnt == Em34_mv02_tbl[pEm->Timer2][0] && PL->Life >= 0) {
        pEm->Timer1 = 1;
        pEm->Timer2 = ~pEm->Timer2 & 1;
        *(ulong *)&pEm->Move_no = Swap32(pEm->Timer2 + 3 + ((Em34_mv02_tbl[~pEm->Timer2 & 1][1] << 8) + 0xf0000));
        Spd_get(pEm, Kan, Seq, 0);
        Spd_get(pEm, Kan, Seq, 0);
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x20);
        if (PL->Life >= 0) {
          PL->Damage_cnt &= ~DAMAGE_LOCK;
        }
      }
      if (Get_le32(pEm->pNow_seq) & 0x10000) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x80);
        Sv0.vx = 0;
        Sv0.vy = 0;
        Sv0.vz = 0;
        Sv1.vx = 0;
        Sv1.vy = 600;
        Sv1.vz = 0;
        if (!pEm->Timer2) {
          Em34_hand_right(pEm, &M);
        } else {
          Em34_hand_left(pEm, &M);
        }
        if ((L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 0x6a4, &Sv0) || L_pos_ckXZM(&M, (VECTOR *)&PL->Pos_x, 0x5dc, &Sv1)) &&
            !PL->Damage_cnt) {
          Ck = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z) - 0x400;
          Ck2 = 0;
          if (((PL->Cdir_y - Ck + 0x400) & 0xfff) < 0x800) {
            Ck2 = 1;
          }
          if (pEm->Timer2) {
            Ck2 ^= 1;
            Ck -= 0x800;
          }
          if (Hard_flg) {
            if ((ulong)Pl_life_down(25, 0) != 2) {
              SET_ROUTINE(PL, 2, Ck2 + 2, 0, 0);
            } else {
              SET_ROUTINE(PL, 6, pEm->Timer2, 0, 0);
              pEm->Damage_cnt |= DAMAGE_LOCK;
              G.System_flg |= SYS_EM_KILL;
            }
          } else {
            if ((ulong)Pl_life_down(15, 0) != 2) {
              SET_ROUTINE(PL, 2, Ck2 + 2, 0, 0);
            } else {
              SET_ROUTINE(PL, 6, pEm->Timer2, 0, 0);
              pEm->Damage_cnt |= DAMAGE_LOCK;
              G.System_flg |= SYS_EM_KILL;
            }
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          pEm->Timer3 = 6;
          pEm->Timer0 = pEm->Timer2;
          Snd_se_enem(3, pEm);
          Em34_Tume_color(pEm, pEm->Timer2);
          EM34_FP(pEm)->Etc_flg |= EM34_ETC_HIT_PL;
          Rumble_pulse(8, 0);
          Rumble_set(8, 250, 4);
        }
        Sv0.vx = 0;
        Sv0.vy = -500;
        Sv0.vz = 0;
        ApplyMatrixSV(&M, &Sv0, &Sv0);
        M.t[0] += Sv0.vx;
        M.t[1] += Sv0.vy;
        M.t[2] += Sv0.vz;
        Sca_get_ground((VECTOR *)M.t, 600, 0x8000, 1);
        if (Ground_in_flg) {
          pP_ptr = &pEm->pSin_parts_ptr[19 - pEm->Timer2 * 5];
          Sv0.vx = 0;
          Sv0.vy = -500;
          Sv0.vz = 0;
          Esp_call(ESP_BIT(ESP_MUZZLE, 6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vx += 0x40 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vy += 0x80 - (Rnd() & 0xff);
          Esp_call(ESP_BIT(ESP_MUZZLE, 6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          Sv0.vz += 0x40 - (Rnd() & 0x7f);
          Esp_call(ESP_BIT(ESP_MUZZLE, 6, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
          if (!EM34_FP(pEm)->J_timer0) {
            Snd_se_enem(4, pEm);
            EM34_FP(pEm)->J_timer0 = 7;
          }
        }
      }
      if (EM34_FP(pEm)->J_timer0) {
        EM34_FP(pEm)->J_timer0--;
      }
      if (pEm->Timer3) {
        pEm->Timer3--;
        if (!pEm->Timer0) {
          Em34_hand_right(pEm, &M);
        } else {
          Em34_hand_left(pEm, &M);
        }
        Sv0.vx = 0x100 - Rnd() * 2;
        Sv0.vy = 0x4e8 - Rnd() * 2;
        Sv0.vz = 0x100 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[19 - pEm->Timer0 * 5];
        pP_ptr->Workm = M;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        pP_ptr = PL->pSin_parts_ptr;
        Sv0.vx = 0x100 - Rnd() * 2;
        Sv0.vy = -200;
        Sv0.vz = 0x100 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0x1000), 0, &pP_ptr->Workm, &Sv0);
        pP_ptr = &PL->pSin_parts_ptr[8];
        Sv0.vx = 0x100 - Rnd() * 2;
        Sv0.vy = 0;
        Sv0.vz = 0x100 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0x1000), 0, &pP_ptr->Workm, &Sv0);
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      SET_MOTION(pEm, 9, 0, 15, 0);
      pEm->Routine_2 = 3;
    case 3:
      if (pEm->Hokan_flg) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x20);
      }
      if (pEm->Move_cnt > 25 && (Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x338) || pEm->L_pl > 5000)) {
        if (PL->Life < 0) {
          pEm->Routine_2 = 4;
          break;
        }
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM34_FP(pEm)->At_timer = 5;
      }
      Spd_get(pEm, Kan, Seq, 0);
      if ((uchar)Joint_move(pEm, Kan, Seq, 0x100)) {
        if (PL->Life < 0) {
          pEm->Routine_2 = 4;
          break;
        }
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM34_FP(pEm)->At_timer = 10;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      break;
  }
}

static void Em34_mv03_br(ENEMY_WORK *pEm) {
  short Dir0;
  short Dir1;
  short Dir2;
  short Dir3;
  ulong LL;

  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x5f4);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x2c8);
  Dir2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x338);
  Dir3 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x100);
  if (!(EM34_FP(pEm)->Etc_flg & EM34_ETC_ON_UPPER)) {
    if (!PL->Damage_cnt) {
      if (!Dir2 && LL < 3300 && !EM34_FP(pEm)->At_timer) {
        SET_ROUTINE(pEm, 1, 14, 0, 0);
        if (EM34_FP(pEm)->Cu_cnt) {
          EM34_FP(pEm)->Cu_cnt--;
        }
      }
      if (!EM34_FP(pEm)->Atk_wait && !Dir3 && LL < 3800 && (!EM34_FP(pEm)->Cu_cnt || PL->Life < 30)) {
        SET_ROUTINE(pEm, 1, 15, 0, 0);
        EM34_FP(pEm)->Cu_cnt = (Rnd() & 3) + 3;
        if ((pEm->Type & 0xfff) == 3) {
          EM34_FP(pEm)->Cu_cnt = (Rnd() & 1) + 2;
        }
        return;
      }
    }
    if (Dir2) {
      EM34_FP(pEm)->Etc_timer++;
    }
    if ((pEm->Type & 0xfff) != 3 && Em34_uppos > 2 && Dir2 && !EM34_FP(pEm)->J_timer0) {
      SET_ROUTINE(pEm, 1, 16, 0, 0);
      EM34_FP(pEm)->Jump_num = (Rnd() & 1) + 1;
    }
    if ((pEm->Type & 0xfff) != 3 && Em34_uppos && Dir0 && EM34_FP(pEm)->J_timer0 < 45 &&
        EM34_FP(pEm)->Etc_timer > 100) {
      SET_ROUTINE(pEm, 1, 16, 0, 0);
      EM34_FP(pEm)->Jump_num = (Rnd() & 1) + 1;
    }
    if (!Dir1 && LL > 3000 && !EM34_FP(pEm)->J_timer0 && (pEm->Status_flg & ACT_SEE_PL)) {
      SET_ROUTINE(pEm, 1, 5, 0, 0);
      EM34_FP(pEm)->Up_cnt++;
      if (PL->Routine_1 == 5) {
        SET_ROUTINE(pEm, 1, 12, 0, 0);
      }
    }
    if ((pEm->Type & 0xfff) != 3 && EM34_FP(pEm)->Up_cnt > 4 && Em34_uppos) {
      SET_ROUTINE(pEm, 1, 16, 0, 0);
      EM34_FP(pEm)->Jump_num = (Rnd() & 3) + 1;
    }
    if (EM34_FP(pEm)->Etc_timer > 200) {
      if (pEm->Status_flg & ACT_SEE_PL) {
        SET_ROUTINE(pEm, 1, 5, 0, 0);
      } else {
        SET_ROUTINE(pEm, 1, 4, 0, 0);
      }
      if ((pEm->Type & 0xfff) != 3 && Rnd() & 3 && Em34_uppos) {
        SET_ROUTINE(pEm, 1, 16, 0, 0);
        EM34_FP(pEm)->Jump_num = (Rnd() & 1) + 1;
      }
    }
    if (LL > 8000 && !EM34_FP(pEm)->J_timer0 && !(pEm->Status_flg & ACT_SEE_PL)) {
      SET_ROUTINE(pEm, 1, 4, 0, 0);
    }
    if (!Dir2 && LL < 2500 && PL->Life < 0) {
      SET_ROUTINE(pEm, 1, 10, 0, 0);
    }
  } else {
    EM34_FP(pEm)->Etc_timer++;
    if (Em34_uppos > 2) {
      SET_ROUTINE(pEm, 1, 17, 0, 0);
      EM34_FP(pEm)->Etc_timer = 0;
      if (EM34_FP(pEm)->Jump_num) {
        EM34_FP(pEm)->Jump_num--;
      }
    }
    if (!EM34_FP(pEm)->Jump_num && !Dir1) {
      SET_ROUTINE(pEm, 1, 5, 0, 0);
      EM34_FP(pEm)->Etc_timer = 0;
      if (LL > 8000 || !(Rnd() & 3)) {
        SET_ROUTINE(pEm, 1, 11, 0, 0);
        EM34_FP(pEm)->Tj_r = 5;
      }
    }
    if (EM34_FP(pEm)->Etc_timer > 150) {
      SET_ROUTINE(pEm, 1, 5, 0, 0);
      if (LL > 8000) {
        SET_ROUTINE(pEm, 1, 11, 0, 0);
        EM34_FP(pEm)->Tj_r = 5;
      }
      if (Em34_uppos) {
        SET_ROUTINE(pEm, 1, 17, 0, 0);
        EM34_FP(pEm)->Etc_timer = 0;
        if (EM34_FP(pEm)->Jump_num) {
          EM34_FP(pEm)->Jump_num--;
        }
      }
    }
  }
}

static void Em34_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  EM34_FP(pEm)->Etc_flg |= EM34_ETC_WIDE_SCA;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      pEm->Timer2 = (Rnd() & 0xf) + 1;
      Em34_sake_cnt = 0;
      Snd_se_enem(0, pEm);
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (pEm->Spd_x > 20) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 4);
      }
      if (pEm->Spd_x > 30) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
      }
      if (EM34_FP(pEm)->Etc_flg & EM34_ETC_ON_UPPER) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
        if (pEm->Timer2) {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, pEm->Timer2);
        }
      }
      if (pEm->L_pl < 3500 && !(EM34_FP(pEm)->Etc_flg & EM34_ETC_ON_UPPER) &&
          (EM34_FP(pEm)->Kin_cnt++, EM34_FP(pEm)->Kin_cnt > 150) && EM34_FP(pEm)->Cu_cnt > 1) {
        SET_ROUTINE(pEm, 1, 11, 0, 0);
        EM34_FP(pEm)->Tj_r = 4;
        EM34_FP(pEm)->Kin_cnt = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        Snd_se_enem(11, pEm);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em34_mv04_br(ENEMY_WORK *pEm) {
}

static void Em34_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  char Em34_mv04_z[8] = {50, -50, 40, -40, 0, 0, 80, -80};
  short Do_x;
  short Do_z;
  short Ck;
  short Dir;
  PARTS_W *pP_ptr;
  SVECTOR Sv0;
  VECTOR Tv;
  SCA_DATA *pSca;

  EM34_FP(pEm)->Etc_flg |= EM34_ETC_WIDE_SCA;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Timer2 = 0;
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x40);
      pEm->Timer3 = Em34_mv04_z[Rnd() >> (Rnd() & 3) & 7];
      EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_HIT_PL;
      Em34_sake_cnt = 0;
      if (Rnd() & 1) {
        Snd_se_enem(10, pEm);
      }
    case 1:
      if (!(EM34_FP(pEm)->Etc_flg & EM34_ETC_HIT_PL)) {
        if (Em34_sake_cnt) {
          Em34_sake_cnt--;
          Goto00(pEm, Em34_back_pos_x, Em34_back_pos_z, -0x20);
        } else {
          Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x40);
        }
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 0x200) || (pEm->Timer2 & 0x40)) {
        Do_x = (pEm->Spd_x << 4) / 3 >> 4;
        Do_z = (pEm->Spd_z << 4) / 3 >> 4;
        pEm->Spd_x = pEm->Spd_x - Do_x;
        pEm->Spd_z = pEm->Spd_z - Do_z;
      }
      if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 0x400) || (pEm->Timer2 & 0x40)) {
        pEm->Spd_x = pEm->Spd_x - Do_x;
        pEm->Spd_z = pEm->Spd_z - Do_z;
      }
      if (EM34_FP(pEm)->Etc_flg & EM34_ETC_JUST_HIT) {
        pEm->Timer2 = 0xc0;
        Snd_se_enem(11, pEm);
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Timer3 = Em34_mv04_z[Rnd() >> (Rnd() & 3) & 7];
        if (pEm->Timer2 & 0x80) {
          if (!(pEm->Timer2 & 0xf)) {
            SET_ROUTINE(pEm, 1, 3, 0, 0);
            if (Rnd() & 1) {
              SET_ROUTINE(pEm, 1, 11, 0, 0);
              EM34_FP(pEm)->Tj_r = 4;
            }
            EM34_FP(pEm)->J_timer0 = 90;
            if (pEm->Timer2 & 0x40) {
              EM34_FP(pEm)->At_timer = 30;
              if (PL->Life < 30) {
                EM34_FP(pEm)->At_timer = 0;
              }
            }
          }
          pEm->Timer2--;
        }
      }
      pEm->Spd_x += 10;
      if (pEm->Sca_info & 1) {
        if ((pEm->Timer0++, pEm->Timer0 > 90)) {
          Tv.vx = pEm->Atd[0].X;
          Tv.vy = pEm->Atd[0].Y;
          Tv.vz = pEm->Atd[0].Z;
          Sca_ck_hit(&Tv, 0x6a4, 1, 0x500);
          if (G.pSca_hit_data[0]) {
            pSca = G.pSca_hit_data[0];
            Em34_back_pos_x = pSca->X + (pSca->W >> 1);
            Em34_back_pos_z = pSca->Z + (pSca->D >> 1);
            Em34_sake_cnt = 4;
          }
        }
      } else {
        pEm->Timer0 = 0;
      }
      if (pEm->Spd_x > 200 && !(pEm->Timer2 & 0x40)) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Sv0.vx = 1400;
        Sv0.vy = 0;
        Sv0.vz = 0;
        if (L_pos_ckXZM(&pP_ptr->Workm, (VECTOR *)&PL->Pos_x, 1500, &Sv0) && !PL->Damage_cnt) {
          Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z);
          Ck = 0;
          if (((PL->Cdir_y - Dir + 0x400) & 0xfff) < 0x800) {
            Ck = 1;
          }
          if (Hard_flg) {
            Pl_life_down(30, 1);
          } else {
            Pl_life_down(20, 1);
          }
          SET_ROUTINE(PL, 2, Ck + 2, 0, 0);
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          pEm->Timer1 = 6;
          EM34_FP(pEm)->Etc_flg |= EM34_ETC_HIT_PL;
          Goto00(pEm, PL->Pos_x, PL->Pos_z, -0x80);
          Snd_se_enem(7, pEm);
          Rumble_pulse(3, 0);
          Rumble_set(15, 250, 0);
        }
      }
      if (pEm->L_pl < 4500 && !(pEm->Timer2 & 0x80)) {
        pEm->Timer2 = 0x81;
      }
      Add_speedXZ(pEm, 0);
  }
  if (pEm->Timer1) {
    Goto00(pEm, PL->Pos_x, PL->Pos_z, -0x10);
    pEm->Timer1--;
    Sv0.vx = 0x76c;
    Sv0.vy = 0x100 - Rnd() * 2;
    Sv0.vz = 0x100 - Rnd() * 2;
    pP_ptr = &pEm->pSin_parts_ptr[10];
    Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0xc18), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
    Sv0.vx = 2000;
    Esp_call(ESP_BIT(ESP_BLOOD, 0x1, Rnd() * 4 + 0xc18), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
    pP_ptr = PL->pSin_parts_ptr;
    Sv0.vx = 0x100 - Rnd() * 2;
    Sv0.vy = -200;
    Sv0.vz = 0x100 - Rnd() * 2;
    Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0xc18), 0, &pP_ptr->Workm, &Sv0);
  }
}

static void Em34_mv05_br(ENEMY_WORK *pEm) {
}

static void Em34_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Ck;
  short Dir;
  VECTOR Tv;
  SVECTOR Sv;
  SVECTOR Sv0;
  PARTS_W *pP_ptr;
  ulong L;

  pEm->Timer0++;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Jyu = 0;
      pEm->Timer3 = 0;
      pEm->Timer2 = 0;
      EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_HIT_PL;
      EM34_FP(pEm)->Etc_timer = 0;
      if (Rnd() & 1) {
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_NO_DODGE;
      }
      Rumble_set(8, 100, 15);
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x10);
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Move_cnt == 19) {
        pEm->Routine_2 = 2;
        L = Em34_pl_pos(pEm, &Em34_T_PL_POS, 1500, EM34_FP(pEm)->Etc_flg & EM34_ETC_ON_UPPER);
        Sv.vx = L >> 4;
        if (Sv.vx < 400 && (Rnd() & 1)) {
          Sv.vx = 400;
        }
        if (Sv.vx > 600) {
          Sv.vx = 600;
        }
        if ((pEm->Pos_x > -6200 || pEm->Pos_x < -20900 || pEm->Pos_z > -7700 || pEm->Pos_z < -24500) &&
            !(Rnd() & 3)) {
          Sv.vx += 300;
          Goto00(pEm, Em34_T_PL_POS.vx, Em34_T_PL_POS.vz, -0x40);
        }
        if (EM34_FP(pEm)->Etc_flg & EM34_ETC_ON_UPPER) {
          Sv.vx = L / 21;
        }
        Sv.vz = 0;
        Sv.vy = -900;
        Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, Em34_T_PL_POS.vx, Em34_T_PL_POS.vz);
        Em34_dir_spd(pEm, Dir, &Sv);
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_NO_DODGE;
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_AIRBORNE;
        Goto00(pEm, Em34_T_PL_POS.vx, Em34_T_PL_POS.vz, 0x20);
        pEm->Timer0 = 0;
        Snd_se_enem(2, pEm);
      }
      if (pEm->Move_cnt > 15 && pEm->Pos_y > -1500) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Sv0.vx = 1400;
        Sv0.vy = 0;
        Sv0.vz = 0;
        if (L_pos_ckXZM(&pP_ptr->Workm, (VECTOR *)&PL->Pos_x, 1500, &Sv0) && !PL->Damage_cnt) {
          Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z);
          Ck = 0;
          if (((PL->Cdir_y - Dir + 0x400) & 0xfff) < 0x800) {
            Ck = 1;
          }
          if (Hard_flg) {
            Pl_life_down(25, 1);
          } else {
            Pl_life_down(15, 1);
          }
          SET_ROUTINE(PL, 2, Ck, 0, 0);
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          pEm->Timer2 = 6;
          Snd_se_enem(7, pEm);
          Rumble_pulse(10, 0);
          Rumble_set(5, 200, 4);
        }
      }
      break;
    case 2:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 120 - EM34_FP(pEm)->Jyu;
      EM34_FP(pEm)->Jyu += 2;
      break;
    case 3:
      SET_MOTION(pEm, 13, 0, 15, 0);
      pEm->Routine_2 = 4;
    case 4:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x20);
      if (EM34_FP(pEm)->Etc_flg & EM34_ETC_FALLING) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x80);
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 120 - EM34_FP(pEm)->Jyu;
      EM34_FP(pEm)->Jyu += 2;
      if (pEm->Spd_y > 0 && !(EM34_FP(pEm)->Etc_flg & EM34_ETC_FALLING)) {
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_FALLING;
        SET_MOTION(pEm, 14, 0, 15, 0);
      }
      pEm->Pos_x += pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      Sca_ck_em(pEm, 0x400);
      pEm->Pos_x -= pEm->Spd_x;
      pEm->Pos_z -= pEm->Spd_z;
      if (pEm->Pos_y > pEm->Ground) {
        pEm->Pos_y = pEm->Ground;
        pEm->Spd_y = 0;
        SET_ROUTINE(pEm, 1, 6, 0, 0);
      }
      Tv.vx = pEm->Atd[0].X;
      Tv.vy = pEm->Atd[0].Y;
      Tv.vz = pEm->Atd[0].Z;
      Sca_ck_hit(&Tv, 1700, 1 << pEm->nFloor, 0x1100);
      if (G.pSca_hit_data[0] && !(EM34_FP(pEm)->Etc_flg & EM34_ETC_WALL_JUMPED) && pEm->Pos_y < -3200 &&
          Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x40)) {
        SET_ROUTINE(pEm, 1, 7, 0, 0);
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_WALL_JUMPED;
        Ck = Sca_get_dir((VECTOR *)&pEm->Pos_x, G.pSca_hit_data[0]);
        EM34_FP(pEm)->Kabe_no = Ck;
        EM34_FP(pEm)->Kabe_dir = (short)Em34_kabe_dir(pEm, Ck & 1);
      }
      if (EM34_FP(pEm)->Etc_flg & EM34_ETC_FALLING && pEm->Pos_y > -2000) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Sv0.vx = 1000;
        Sv0.vy = 0;
        Sv0.vz = 0;
        if (L_pos_ckXZM(&pP_ptr->Workm, (VECTOR *)&PL->Pos_x, 2000, &Sv0) && !PL->Damage_cnt) {
          Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z);
          Ck = 0;
          if (((PL->Cdir_y - Dir + 0x400) & 0xfff) < 0x800) {
            Ck = 1;
          }
          if (Hard_flg) {
            if ((ulong)Pl_life_down(45, 0) != 2) {
              SET_ROUTINE(PL, 2, Ck + 2, 0, 0);
            } else {
              SET_ROUTINE(PL, 3, 0, 0, 0);
              pEm->Damage_cnt |= DAMAGE_LOCK;
            }
          } else {
            if ((ulong)Pl_life_down(30, 0) != 2) {
              SET_ROUTINE(PL, 2, Ck + 2, 0, 0);
            } else {
              SET_ROUTINE(PL, 3, 0, 0, 0);
              pEm->Damage_cnt |= DAMAGE_LOCK;
            }
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          EM34_FP(pEm)->Etc_flg |= EM34_ETC_HIT_PL;
          pEm->Timer2 = 6;
          Snd_se_enem(7, pEm);
          Rumble_pulse(8, 0);
          Rumble_set(13, 250, 2);
        }
      }
      Ck = Sca_get_ground(&Tv, 0x578, 0x400, 0);
      if (Ground_in_flg) {
        Ck = Ground_in_pos;
      }
      if (!Ck) {
        pEm->nFloor = 0;
      }
      if (pEm->Pos_y > -3600) {
        pEm->nFloor = 0;
      }
      break;
  }
  if (pEm->Timer2) {
    pEm->Timer2--;
    Sv0.vx = 0x76c;
    Sv0.vy = 0x100 - Rnd() * 2;
    Sv0.vz = 0x100 - Rnd() * 2;
    pP_ptr = &pEm->pSin_parts_ptr[10];
    Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
    Sv0.vx = 2000;
    Esp_call(ESP_BIT(ESP_BLOOD, 0x1, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
    pP_ptr = PL->pSin_parts_ptr;
    Sv0.vx = 0x100 - Rnd() * 2;
    Sv0.vy = -200;
    Sv0.vz = 0x100 - Rnd() * 2;
    Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0x1000), 0, &pP_ptr->Workm, &Sv0);
  }
  pEm->Pos_x += pEm->Spd_x;
  pEm->Pos_z += pEm->Spd_z;
}

static void Em34_mv06_br(ENEMY_WORK *pEm) {
}

static void Em34_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 15, 2, 3, 0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Etc_flg &= ~(EM34_ETC_FALLING | EM34_ETC_WALL_JUMPED | EM34_ETC_NO_DODGE);
      EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_AIRBORNE;
      EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_ON_UPPER;
      if (pEm->Ground == -3600) {
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_ON_UPPER;
        pEm->Atd[0].At_w = 500;
        pEm->Atd[0].At_d = 500;
        pEm->Atd[0].W = 500;
        pEm->Atd[0].D = 500;
        Snd_se_enem(4, pEm);
      } else {
        Snd_se_enem(3, pEm);
      }
      Rumble_set(8, 100, 0);
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        pEm->Routine_2 = 2;
      }
      break;
    case 2:
      SET_ROUTINE(pEm, 1, 3, 0, 0);
      EM34_FP(pEm)->J_timer0 = 90;
      if (EM34_FP(pEm)->Etc_flg & EM34_ETC_HIT_PL && !(Rnd() & 3)) {
        SET_ROUTINE(pEm, 1, 10, 0, 0);
      }
      break;
  }
}

static void Em34_mv07_br(ENEMY_WORK *pEm) {
}

static void Em34_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Ck;
  PARTS_W *pP_ptr;
  short Dir;
  SVECTOR Sv0;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 7, 0, 15, 0);
      pEm->Timer3 = 0;
      pEm->Routine_2 = 1;
      if (EM34_FP(pEm)->Kabe_dir == Em34_mv05_dir[EM34_FP(pEm)->Kabe_no]) {
        SET_MOTION(pEm, 16, 0, 15, 0);
        pEm->Timer3 = 1;
      }
      pEm->Spd_x = 400;
      pEm->Spd_z = 0;
      pEm->nFloor = 0;
      pEm->Timer2 = 0;
    case 1:
      if (pEm->Move_cnt < 15) {
        Goto01(pEm, EM34_FP(pEm)->Kabe_dir, 0x80);
        Add_speedXZ(pEm, 0);
        pEm->Spd_x -= 40;
        if (pEm->Spd_x < 0) {
          pEm->Spd_x = 0;
        }
      }
      if (pEm->Move_cnt > 13 && pEm->Move_cnt < 22) {
        pEm->Pos_y += (Rnd() & 0x7f) + 20;
      }
      if (pEm->Move_cnt > 21) {
        Ck = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x80);
        if (pEm->Timer3 && Ck > 0) {
          pEm->Cdir_y += Ck;
        }
        if (!pEm->Timer3 && Ck < 0) {
          pEm->Cdir_y += Ck;
        }
        pEm->Spd_x += 100;
      }
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 2;
        pEm->Spd_y = 100;
        EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_FALLING;
        SET_MOTION(pEm, 14, 0, 3, 0);
      }
      break;
    case 2:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x20);
      (uchar)Joint_move(pEm, Kan, Seq, 0x400);
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 120 - EM34_FP(pEm)->Jyu;
      EM34_FP(pEm)->Jyu += 2;
      pEm->Pos_x += pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      Sca_ck_em(pEm, 0x400);
      pEm->Pos_x -= pEm->Spd_x;
      pEm->Pos_z -= pEm->Spd_z;
      if (pEm->Pos_y > pEm->Ground) {
        pEm->Pos_y = pEm->Ground;
        pEm->Spd_y = 0;
        SET_ROUTINE(pEm, 1, 6, 0, 0);
      }
      if (pEm->Pos_y > -1500) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Sv0.vx = 1000;
        Sv0.vy = 0;
        Sv0.vz = 0;
        if (L_pos_ckXZM(&pP_ptr->Workm, (VECTOR *)&PL->Pos_x, 2000, &Sv0) && !PL->Damage_cnt) {
          Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z);
          Ck = 0;
          if (((PL->Cdir_y - Dir + 0x400) & 0xfff) < 0x800) {
            Ck = 1;
          }
          if (Hard_flg) {
            if ((ulong)Pl_life_down(45, 0) != 2) {
              SET_ROUTINE(PL, 2, Ck + 2, 0, 0);
            } else {
              SET_ROUTINE(PL, 3, 0, 0, 0);
              pEm->Damage_cnt |= DAMAGE_LOCK;
            }
          } else {
            if ((ulong)Pl_life_down(30, 0) != 2) {
              SET_ROUTINE(PL, 2, Ck + 2, 0, 0);
            } else {
              SET_ROUTINE(PL, 3, 0, 0, 0);
              pEm->Damage_cnt |= DAMAGE_LOCK;
            }
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          pEm->Timer2 = 6;
          Snd_se_enem(6, pEm);
          EM34_FP(pEm)->Etc_flg |= EM34_ETC_HIT_PL;
          Rumble_pulse(8, 0);
          Rumble_set(13, 250, 2);
        }
      }
      break;
  }
  if (pEm->Timer2) {
    pEm->Timer2--;
    Sv0.vx = 0x76c;
    Sv0.vy = 0x100 - Rnd() * 2;
    Sv0.vz = 0x100 - Rnd() * 2;
    pP_ptr = &pEm->pSin_parts_ptr[10];
    Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
    Sv0.vx = 2000;
    Esp_call(ESP_BIT(ESP_BLOOD, 0x1, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
    pP_ptr = PL->pSin_parts_ptr;
    Sv0.vx = 0x100 - Rnd() * 2;
    Sv0.vy = -200;
    Sv0.vz = 0x100 - Rnd() * 2;
    Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0x1000), 0, &pP_ptr->Workm, &Sv0);
  }
}

static void Em34_mv08_br(ENEMY_WORK *pEm) {
  ulong LL;
  short Dir0;
  short Dir1;
  short Dir2;

  LL = pEm->L_pl;
  Dir0 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x5f4);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x200);
  Dir2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400);
  if (!Dir1 && LL > 2500 && LL < 4000 && !EM34_FP(pEm)->At_timer) {
    SET_ROUTINE(pEm, 1, 2, 0, 0);
  }
  if (pEm->Life < 700) {
    SET_ROUTINE(pEm, 1, 0, 0, 0);
    pEm->Damage_cnt |= DAMAGE_LOCK;
  }
}

static void Em34_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 31, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 40;
    case 1:
      Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x20);
      if (Goto00_ck(pEm, pEm->Dest_x, pEm->Dest_z, 0x338)) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x20);
      }
      Spd_get(pEm, Kan, Seq, 1);
      if (pEm->Hokan_flg > 20) {
        pEm->Spd_x >>= 1;
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x10080);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      break;
  }
}

static void Em34_mv09_br(ENEMY_WORK *pEm) {
}

static void Em34_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 10, 0, 15, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, 1, 3, 0, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em34_mv0a_br(ENEMY_WORK *pEm) {
}

static void Em34_mv0a(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 18, 0, 15, 0);
      pEm->Routine_2 = 1;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, 1, 3, 0, 0);
        if (PL->Life < 0) {
          SET_ROUTINE(pEm, 1, 10, 0, 0);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em34_mv0b_br(ENEMY_WORK *pEm) {
}

static void Em34_mv0b(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Dir;
  short Ck;
  SVECTOR Sv;
  ulong X;
  ulong Z;
  VECTOR Tv;
  ulong L;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 19, 0, 15, 0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Jyu = 0;
      EM34_FP(pEm)->Etc_flg |= EM34_ETC_NO_DODGE;
      pEm->Timer3 = 0;
      Rumble_set(8, 80, 15);
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Move_cnt == 18) {
        Snd_se_enem(2, pEm);
        pEm->Routine_2 = 2;
        Sv.vx = 0x226;
        Sv.vy = -400;
        Sv.vz = 0;
        Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z);
        switch (EM34_FP(pEm)->Tj_r) {
          case 0:
            break;
          case 1:
            Dir += 0x200 - (Rnd() >> (Rnd() & 3) & 1) * 0x400;
            break;
          case 2:
            Dir += 0x400 - (Rnd() >> (Rnd() & 3) & 1) * 0x800;
            break;
          case 3:
            Dir += 0xa00 - (Rnd() >> (Rnd() & 3) & 1) * 0x400;
            break;
          case 4:
            Dir += 0x800;
            break;
          case 5:
            pEm->Timer3 = (Em34_pl_downpos_no + ((uchar)Rnd() % 3 + 3)) & 7;
            if (Em34_pl_downpos_no > 7) {
              pEm->Timer3 += 8;
            }
            X = pEm->Pos_x - Em34_mv10_downpos[pEm->Timer3][0];
            Z = pEm->Pos_z - Em34_mv10_downpos[pEm->Timer3][1];
            L = SquareRoot0(X * X + Z * Z);
            Sv.vx = L / 5;
            Sv.vy = -600;
            Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, Em34_mv10_downpos[pEm->Timer3][0],
                               Em34_mv10_downpos[pEm->Timer3][1]);
            break;
        }
        Em34_dir_spd(pEm, Dir, &Sv);
        pEm->Timer0 = pEm->Spd_x / 5 * -1;
        pEm->Timer1 = pEm->Spd_z / 5 * -1;
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 0x80);
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_AIRBORNE;
      }
      break;
    case 2:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
    case 3:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x100);
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 140 - EM34_FP(pEm)->Jyu;
      EM34_FP(pEm)->Jyu += 2;
      pEm->Pos_x += pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      Sca_ck_em(pEm, 0x400);
      pEm->Pos_x -= pEm->Spd_x;
      pEm->Pos_z -= pEm->Spd_z;
      if (pEm->Pos_y > pEm->Ground) {
        pEm->Pos_y = pEm->Ground;
        pEm->Spd_y = 0;
        pEm->Routine_2 = 4;
        SET_MOTION(pEm, 20, 6, 8, 0);
        EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_NO_DODGE;
        EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_AIRBORNE;
        if (!pEm->Pos_y) {
          Snd_se_enem(3, pEm);
        } else {
          Snd_se_enem(4, pEm);
        }
        Rumble_set(8, 100, 0);
      }
      Tv.vx = pEm->Atd[0].X;
      Tv.vy = pEm->Atd[0].Y;
      Tv.vz = pEm->Atd[0].Z;
      Ck = Sca_get_ground(&Tv, 0x578, 0x400, 0);
      if (Ground_in_flg) {
        Ck = Ground_in_pos;
      }
      if (!Ck) {
        pEm->nFloor = 0;
        EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_ON_UPPER;
      }
      if (pEm->Pos_y > -3600) {
        pEm->nFloor = 0;
        EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_ON_UPPER;
      }
      pEm->Pos_x += pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      break;
    case 4:
      pEm->Spd_x += pEm->Timer0;
      if ((pEm->Spd_x & 0x8000) == (pEm->Timer0 & 0x8000)) {
        pEm->Spd_x = 0;
      }
      pEm->Spd_z += pEm->Timer1;
      if ((pEm->Spd_z & 0x8000) == (pEm->Timer1 & 0x8000)) {
        pEm->Spd_z = 0;
      }
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, 1, 3, 0, 0);
        EM34_FP(pEm)->J_timer1 = 60;
        EM34_FP(pEm)->At_timer = 0;
        if (EM34_FP(pEm)->Tj_r == 5) {
          SET_ROUTINE(pEm, 1, 4, 0, 0);
        }
      }
      pEm->Pos_x = pEm->Pos_x + pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      break;
  }
}

static void Em34_mv0c_br(ENEMY_WORK *pEm) {
}

static void Em34_mv0c(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 21, 0, 15, 0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_HIT_PL;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 22, 0, 15, 0);
        pEm->Timer0 = 30;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      Add_speedXZ(pEm, 0);
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 3;
        if (Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 0x400)) {
          SET_ROUTINE(pEm, 1, 11, 0, 0);
          EM34_FP(pEm)->Tj_r = 4;
        }
      }
      break;
    case 3:
      SET_MOTION(pEm, 6, 8, 7, 0);
      Spd_get(pEm, Kan, Seq, 0);
      EM34_FP(pEm)->Jyu = 0;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x10);
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      SET_ROUTINE(pEm, 1, 5, 1, 0);
      pEm->Timer2 = 0;
      EM34_FP(pEm)->Etc_flg |= EM34_ETC_AIRBORNE;
      Snd_se_enem(2, pEm);
      Rumble_set(8, 80, 0);
      break;
  }
}

static void Em34_mv0d_br(ENEMY_WORK *pEm) {
}

static void Em34_mv0d(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 23, 0, 0, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      if (pEm->Sce_free0 & 0x1) {
        pEm->Routine_2 = 1;
        pEm->pKage_work->Use = 7;
        pEm->Type &= ~TYPE_SCE;
      }
      pEm->Spd_x = 0;
      pEm->Spd_y = 0;
      pEm->Spd_z = 0;
      pEm->Timer0 = 0;
      pEm->nFloor = 0;
      break;
    case 1:
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x100);
    case 2:
      pEm->Spd_y += 30 - pEm->Timer0;
      pEm->Pos_y += pEm->Spd_y;
      pEm->Timer0--;
      if (pEm->Pos_y > pEm->Ground) {
        pEm->Pos_y = pEm->Ground;
        pEm->Routine_2 = 3;
        SET_MOTION(pEm, 25, 5, 3, 0);
        Spd_get(pEm, Kan, Seq, 0);
      }
      break;
    case 3:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x400);
      Add_speedXZ(pEm, 0);
      break;
    case 4:
      SET_MOTION(pEm, 9, 0, 7, 0);
      pEm->Routine_2 = 5;
    case 5:
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      Add_speedXZ(pEm, 0);
      break;
    case 6:
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      EM34_FP(pEm)->At_timer = 30;
      break;
  }
}

static uchar Em34_Dm_cnt[18] = {1, 3, 3, 3, 10, 15, 5, 8, 10, 8, 8, 3, 2, 20, 2, 2, 20, 4};
static EM34_FUNC Em34_Damage_type[2] = {
  Em34_Damage_33, Em34_Damage_34,
};
static EM34_FUNC Em34_sce[1] = {0};
static EM34_FUNC Pldamage_Em34_tbl[2] = {
  Em34_pldm00, Em34_pldm00,
};

static void Em34_mv0e_br(ENEMY_WORK *pEm) {
}

static void Em34_mv0e(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv0;
  short Dir;
  short Ck;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 26, 0, 15, 0);
      pEm->Routine_2 = 1;
      pEm->Timer3 = 0;
      pEm->Timer0 = pEm->Timer2 = 0;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x100)) {
        SET_ROUTINE(pEm, 1, 3, 0, 0);
        EM34_FP(pEm)->At_timer = 15;
        if (EM34_FP(pEm)->Etc_flg & EM34_ETC_HIT_PL) {
          EM34_FP(pEm)->At_timer = (Rnd() & 0xf) + 15;
          EM34_FP(pEm)->J_timer0 = 90;
          if (Rnd() & 1 && pEm->L_pl < 3600 && EM34_FP(pEm)->Cu_cnt > 1) {
            SET_ROUTINE(pEm, 1, 11, 0, 0);
            EM34_FP(pEm)->Tj_r = (Rnd() & 1) + 3;
          }
        }
      }
      if (Get_le32(pEm->pNow_seq) & 0x10000) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x10);
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Sv0.vx = 1400;
        Sv0.vy = 0;
        Sv0.vz = 0;
        if (L_pos_ckXZM(&pP_ptr->Workm, (VECTOR *)&PL->Pos_x, 1500, &Sv0) && !PL->Damage_cnt) {
          Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z) - 0x400;
          Ck = 0;
          if (((PL->Cdir_y - Dir + 0x400) & 0xfff) < 0x800) {
            Ck = 1;
          }
          if (pEm->Timer2) {
            Ck ^= 1;
            Dir -= 0x800;
          }
          if (Hard_flg) {
            if ((ulong)Pl_life_down(30, 0) != 2) {
              *(ulong *)&PL->Routine_0 = Swap32(((Ck + 2) << 8) + 2);
            } else {
              SET_ROUTINE(PL, 3, 0, 0, 0);
              pEm->Damage_cnt |= DAMAGE_LOCK;
            }
          } else {
            if ((ulong)Pl_life_down(20, 0) != 2) {
              *(ulong *)&PL->Routine_0 = Swap32(((Ck + 2) << 8) + 2);
            } else {
              SET_ROUTINE(PL, 3, 0, 0, 0);
              pEm->Damage_cnt |= DAMAGE_LOCK;
            }
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          pEm->Timer3 = 6;
          pEm->Timer0 = pEm->Timer2;
          Snd_se_enem(6, pEm);
          Rumble_pulse(8, 0);
          Rumble_set(5, 150, 4);
        }
      }
      if (pEm->Timer3) {
        pEm->Timer3--;
        Sv0.vx = 0x76c;
        Sv0.vy = 0x100 - Rnd() * 2;
        Sv0.vz = 0x100 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        Sv0.vx = 2000;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x1, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        pP_ptr = PL->pSin_parts_ptr;
        Sv0.vx = 0x100 - Rnd() * 2;
        Sv0.vy = -200;
        Sv0.vz = 0x100 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 4 + 0x1000), 0, &pP_ptr->Workm, &Sv0);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em34_mv0f_br(ENEMY_WORK *pEm) {
}

static void Em34_mv0f(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP_ptr;
  long Down;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 27, 0, 7, 0);
      pEm->Routine_2 = 1;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x800);
      PL->pEnemy_ptr = pEm;
      Set_base_pos(PL, Kan, Seq, 0);
      SET_ROUTINE(PL, 5, 0, 0, 0);
      pEm->Timer3 = 0;
      Down = 70;
      if (PL->Life > 170) {
        Down = PL->Life - 100;
      }
      if ((ulong)Pl_life_down(Down, 0) == 2) {
        SET_ROUTINE(PL, 6, 2, 0, 0);
        pEm->Damage_cnt |= DAMAGE_LOCK;
        G.System_flg |= SYS_EM_KILL;
        pEm->Timer3 = 1;
      }
      PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
      PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
      PL->Damage_cnt |= DAMAGE_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Be_flg |= BE_GRAB;
      PL->Be_flg |= BE_GRAB;
      PL->Timer1 = pEm->Cdir_y + 0x800;
      Rumble_set(20, 120, 0);
    case 1:
      PL->Base_pos_x = pEm->Base_pos_x;
      PL->Base_pos_z = pEm->Base_pos_z;
      Null_pos_set(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, 1, 3, 0, 0);
        EM34_FP(pEm)->At_timer = 150;
        EM34_FP(pEm)->J_timer0 = 150;
        EM34_FP(pEm)->Atk_wait = 150;
        if (pEm->Timer3 & 1) {
          EM34_FP(pEm)->At_timer = 250;
          EM34_FP(pEm)->J_timer0 = 250;
        }
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Be_flg &= ~BE_GRAB;
      }
      if (pEm->Move_cnt == 8) {
        Sv.vx = 0x76c;
        Sv.vy = 0x100;
        Sv.vz = 0;
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, 0x1bb8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
        Sv.vx = 2000;
        Sv.vy = 0;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x1, 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
        Rumble_pulse(6, 0);
        Rumble_set(8, 250, 3);
        Rumble_pulse(3, 15);
        Rumble_pulse(2, 20);
        Rumble_set(70, 100, 11);
        Rumble_pulse(3, 25);
        Rumble_set(13, 250, 25);
        Rumble_pulse(3, 40);
        Rumble_pulse(3, 45);
        Rumble_pulse(3, 50);
        Rumble_set(13, 250, 50);
        Rumble_pulse(3, 65);
        Rumble_pulse(10, 70);
        Rumble_set(8, 250, 70);
      }
      if ((pEm->Timer3 & 1) && pEm->Move_cnt == 30) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x30;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202020;
        Sv.vx = 0x86c - Rnd() * 2;
        Sv.vy = 0x100 - Rnd() * 2;
        Sv.vz = 0x100 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 2 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
      }
      if (pEm->Move_cnt > 8) {
        Sv.vx = 0x86c - Rnd() * 2;
        Sv.vy = 0x100 - Rnd() * 2;
        Sv.vz = 0x100 - Rnd() * 2;
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Esp_call(ESP_BIT(ESP_BLOOD, 0x0, Rnd() * 2 + 0x830), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
        Sv.vx = 0x8d0 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x1, Rnd() * 2 + 0x830), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
      }
  }
}

static void Em34_mv10_br(ENEMY_WORK *pEm) {
}

static void Em34_mv10(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  ulong X;
  ulong Z;
  short D_x;
  short D_z;
  short Dir;
  ulong L;

  if (!pEm->Routine_2) {
    pEm->Timer2 = Em34_uppos_no[(uchar)Rnd() % Em34_uppos];
  }
  D_x = Em34_mv10_pos[pEm->Timer2][0];
  D_z = Em34_mv10_pos[pEm->Timer2][1];
  pEm->Timer0++;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Jyu = 0;
      pEm->Timer3 = 0;
      EM34_FP(pEm)->Up_cnt = 0;
      EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_HIT_PL;
      EM34_FP(pEm)->Etc_timer = 0;
      Rumble_set(8, 80, 15);
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      Goto00(pEm, D_x, D_z, 0x10);
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Move_cnt == 19) {
        pEm->Routine_2 = 2;
        pEm->Spd_y = -1100;
        pEm->Timer3 = 18;
        if (pEm->Routine_1 == 17) {
          pEm->Spd_y = -800;
          pEm->Timer3 = 16;
        }
        pEm->Spd_z = 0;
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_NO_DODGE;
        pEm->Timer0 = 0;
        Goto00(pEm, D_x, D_z, 0x20);
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_AIRBORNE;
        Snd_se_enem(2, pEm);
      }
      break;
    case 2:
      Goto00(pEm, D_x, D_z, 0x40);
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 120 - EM34_FP(pEm)->Jyu;
      EM34_FP(pEm)->Jyu += 2;
      break;
    case 3:
      SET_MOTION(pEm, 13, 0, 15, 0);
      pEm->Routine_2 = 4;
    case 4:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x20);
      if (EM34_FP(pEm)->Etc_flg & EM34_ETC_FALLING) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 0x20);
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x100);
      pEm->Pos_y += pEm->Spd_y;
      pEm->Spd_y += 120 - EM34_FP(pEm)->Jyu;
      EM34_FP(pEm)->Jyu += 2;
      if (pEm->Spd_y > 0 && !(EM34_FP(pEm)->Etc_flg & EM34_ETC_FALLING)) {
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_FALLING;
        SET_MOTION(pEm, 14, 0, 15, 0);
      }
      pEm->Pos_x += pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      Sca_ck_em(pEm, 0x400);
      pEm->Pos_x -= pEm->Spd_x;
      pEm->Pos_z -= pEm->Spd_z;
      if (pEm->Pos_y > pEm->Ground) {
        pEm->Pos_y = pEm->Ground;
        pEm->Spd_y = 0;
        SET_ROUTINE(pEm, 1, 6, 0, 0);
        if (pEm->Ground == -3600) {
          EM34_FP(pEm)->Etc_flg |= EM34_ETC_ON_UPPER;
        }
        Rumble_set(8, 100, 0);
      }
      if (pEm->Pos_y < -3800) {
        pEm->nFloor = 2;
      }
      if (pEm->Pos_y > -3600) {
        pEm->nFloor = 0;
      }
  }
  if (pEm->Timer3) {
    X = D_x - pEm->Pos_x;
    Z = D_z - pEm->Pos_z;
    L = SquareRoot0(X * X + Z * Z);
    Sv.vx = L / pEm->Timer3;
    Sv.vy = pEm->Spd_y;
    Sv.vz = 0;
    Dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, D_x, D_z);
    Em34_dir_spd(pEm, Dir, &Sv);
    pEm->Pos_x += pEm->Spd_x;
    pEm->Pos_z += pEm->Spd_z;
    pEm->Timer3--;
  }
}

static void Em34_Tume_color(ENEMY_WORK *pEm, ulong Flg) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[19 - Flg * 5];
  pP_ptr->Be_flg |= PARTS_COLOR_CH;
  COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
  COLOR_CH_FP(pP_ptr)->Color2 = 0x30;
}

static void Em34_spdm(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[26];
  Sv.vx = 0x80 - Rnd();
  Sv.vy = 0x80 - Rnd() - 600;
  Sv.vz = 0x80 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[26];
  Sv.vx = 0x80 - Rnd();
  Sv.vy = 0x80 - Rnd();
  Sv.vz = 0x80 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Sv.vx = 0x80 - Rnd();
  Sv.vy = 0x80 - Rnd();
  Sv.vz = 0x80 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 0x1bb8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Sv.vx = 0x80 - Rnd();
  Sv.vy = 0x80 - Rnd();
  Sv.vz = 0x80 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 0x1bb8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[12];
  Sv.vx = 0x80 - Rnd();
  Sv.vy = 0x80 - Rnd();
  Sv.vz = 0x80 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 0x13e8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[13];
  Sv.vx = 0x80 - Rnd();
  Sv.vy = 0x80 - Rnd();
  Sv.vz = 0x80 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 0x13e8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[10];
  Sv.vx = 0x80 - Rnd();
  Sv.vy = 0x80 - Rnd();
  Sv.vz = 0x80 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 0x13e8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Sv.vx = 0x80 - Rnd();
  Sv.vy = 0x80 - Rnd();
  Sv.vz = 0x80 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 0x13e8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[16];
  Sv.vx = 0x80 - Rnd();
  Sv.vy = 0x80 - Rnd();
  Sv.vz = 0x80 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 0x13e8), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[12];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em34_mgdm(ENEMY_WORK *pEm) {
  SVECTOR Sv0;
  SVECTOR Sv1;
  SVECTOR Sv2;
  MATRIX M;
  short Dir;
  PARTS_W *pP_ptr;

  switch (EM34_FP(pEm)->Mg_rout0) {
    case 0:
      break;
    case 1:
      EM34_FP(pEm)->Mg_rout0 = 2;
      EM34_FP(pEm)->Mg_timer0 = 0;
      EM34_FP(pEm)->Mg_dir = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z);
    case 2:
      Sv0.vx = 0;
      Dir = Sv0.vy = EM34_FP(pEm)->Mg_dir;
      Sv0.vz = 0;
      RotMatrix(&Sv0, &M);
      Sv0.vx = EM34_FP(pEm)->Mg_timer0 * -100;
      Sv0.vy = 200;
      ApplyMatrixSV(&M, &Sv0, &Sv1);
      Sv0.vx = -100;
      Sv0.vy = -500;
      Sv0.vz = 0;
      if (pEm->Damage_no % 3 == 0) {
        Sv0.vy = 500;
      }
      ApplyMatrixSV(&M, &Sv0, &Sv2);
      pP_ptr = &pEm->pSin_parts_ptr[9];
      Sv0.vx = pEm->Pos_x + Sv1.vx;
      Sv0.vy = pP_ptr->Workm.t[1] + Sv1.vy;
      Sv0.vz = pEm->Pos_z + Sv1.vz;
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 0x65c - EM34_FP(pEm)->Mg_timer0 * 36 - (uchar)Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM34_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx + 0x80 - (uchar)Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz + 0x80 - (uchar)Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (1 - (Rnd() & 1)), 0x65c - EM34_FP(pEm)->Mg_timer0 * 36 - (uchar)Rnd()),
               (short)Dir,
               &GsIDMATRIX, &Sv0);
      if (EM34_FP(pEm)->Mg_timer0 == 1) {
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 2, 0x17d0), Dir + 0x800, &GsIDMATRIX, &Sv0);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 2, 0xc18), Dir + 0x800, &GsIDMATRIX, &Sv0);
      }
      EM34_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + (Sv2.vx << 1);
      Sv0.vz = pEm->Pos_z + Sv1.vz + (Sv2.vz << 1);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 0x65c - EM34_FP(pEm)->Mg_timer0 * 36 - (uchar)Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM34_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 3 + 0x80 - (uchar)Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 3 + 0x80 - (uchar)Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (1 - (Rnd() & 1)), 0x65c - EM34_FP(pEm)->Mg_timer0 * 36 - (uchar)Rnd()),
               (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM34_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + (Sv2.vx << 2);
      Sv0.vz = pEm->Pos_z + Sv1.vz + (Sv2.vz << 2);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 0x65c - EM34_FP(pEm)->Mg_timer0 * 36 - (uchar)Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM34_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 5 + 0x80 - (uchar)Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 5 + 0x80 - (uchar)Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (1 - (Rnd() & 1)), 0x65c - EM34_FP(pEm)->Mg_timer0 * 36 - (uchar)Rnd()),
               (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM34_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 6;
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 6;
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, 0x65c - EM34_FP(pEm)->Mg_timer0 * 36 - (uchar)Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      EM34_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 7 + 0x80 - (uchar)Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 7 + 0x80 - (uchar)Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (1 - (Rnd() & 1)), 0x65c - EM34_FP(pEm)->Mg_timer0 * 30 - (uchar)Rnd()),
               (short)Dir,
               &GsIDMATRIX, &Sv0);
      if (EM34_FP(pEm)->Mg_timer0++ > 16) {
        EM34_FP(pEm)->Mg_rout0 = 0;
      }
      break;
  }
}

static void Em34_firedm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[12];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em34_ryudm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[26];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[16];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em34_bomdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x17d0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1bb8), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x830), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x448), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x448), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em34_rocketdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x46b0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x3af8), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x2388), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x2770), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x2770), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[11];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x2770), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[26];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x3af8), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[23];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x2770), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[20];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 0x2770), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[15];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[26];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 0x1fa0), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em34_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em34_Damage_type[pEm->Type & 1](pEm, Kan, Seq);
}

static void Em34_Damage_33(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  SVECTOR Sv0;
  short Ck;
  MATRIX M;
  PARTS_W *pP_ptr;

  if (pEm->Routine_2 == 0) {
    pP_ptr = pEm->pSin_parts_ptr + 9;
    Ck = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z);
    Sv.vx = 0;
    Sv.vy = Ck;
    Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv.vx = 200;
    Sv.vy = -200;
    Sv0.vx = pEm->Spd_x * 4 + 300;
    Sv0.vy = 0;
    Sv0.vz = 0;
    if (pEm->Damage_no % 3 == 0) {
      Sv.vx = 150;
      Sv.vy = 800;
      Sv0.vx = pEm->Spd_x * 2 + 150;
      Sv0.vy = 700;
    }
    if (pEm->Damage_no % 3 == 2) {
      Sv.vx = 200;
      Sv.vy = -700;
      Sv0.vx = pEm->Spd_x * 2 + 200;
      Sv0.vy = -700;
    }
    ApplyMatrixSV(&M, &Sv, &Sv);
    Sv.vx += pP_ptr->Workm.t[0];
    Sv.vy += pP_ptr->Workm.t[1];
    Sv.vz += pP_ptr->Workm.t[2];
    ApplyMatrixSV(&M, &Sv0, &Sv0);
    Sv0.vx += pP_ptr->Workm.t[0];
    Sv0.vy += pP_ptr->Workm.t[1];
    Sv0.vz += pP_ptr->Workm.t[2];
    if (pEm->Routine_1 != 16 && pEm->Routine_1 != 12) {
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv);
      Sv.vy += 64 - (Rnd() & 0x3f);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv0);
      Sv.vy += 64 - (Rnd() & 0x3f);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv0);
      if (pEm->Routine_1 != 1) {
        Snd_se_enem(2, pEm);
      }
    }
    if (pEm->Routine_1 == 5 || pEm->Routine_1 == 6) {
      EM34_FP(pEm)->Mg_rout0 = 1;
    }
    if (pEm->Damage_no < 3) {
      if (pEm->Routine_1 == 9) {
        Em34_bomdm(pEm);
      }
      if (pEm->Routine_1 == 17) {
        Em34_rocketdm(pEm);
      }
      if (pEm->Routine_1 == 10) {
        Em34_firedm(pEm);
      }
      if (pEm->Routine_1 == 11) {
        Em34_ryudm(pEm);
      }
    }
    if (pEm->Routine_1 == 14) {
      Em34_spdm(pEm);
    }
    if (EM34_FP(pEm)->Etc_flg & EM34_ETC_FLINCHING) {
      *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
      Em34_dm00(pEm, Kan, Seq);
      return;
    }
    EM34_FP(pEm)->Dm_cnt += Em34_Dm_cnt[pEm->Routine_1 - 1];
    if (!(EM34_FP(pEm)->Etc_flg & EM34_ETC_DM_DECAY)) {
      EM34_FP(pEm)->Etc_flg |= EM34_ETC_DM_DECAY;
      EM34_FP(pEm)->Dm_timer0 = 15;
    }
    if (EM34_FP(pEm)->Dm_cnt < 12) {
      *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
      Em34_Move(pEm, Kan, Seq);
      return;
    }
    EM34_FP(pEm)->Dm_cnt = 0;
    EM34_FP(pEm)->Dm_timer0 = 0;
    EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_DM_DECAY;
  }
  Em34_dm00(pEm, Kan, Seq);
}

static void Em34_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 8, 5, 7, 0);
      pEm->Routine_2 = 1;
      EM34_FP(pEm)->Etc_flg |= EM34_ETC_FLINCHING;
    case 1:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_FLINCHING;
      }
      break;
  }
}

static void Em34_Damage_34(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  SVECTOR Sv0;
  short Ck;
  MATRIX M;
  PARTS_W *pP_ptr;

  if (pEm->Routine_2 == 0) {
    pP_ptr = pEm->pSin_parts_ptr + 10;
    Ck = Direction_ck((short)pEm->Pos_x, (short)pEm->Pos_z, (short)PL->Pos_x, (short)PL->Pos_z);
    Sv.vx = 0;
    Sv.vy = Ck;
    Sv.vz = 0;
    RotMatrix(&Sv, &M);
    Sv.vx = 200;
    Sv.vy = -200;
    Sv0.vx = pEm->Spd_x * 4 + 300;
    Sv0.vy = 0;
    Sv0.vz = 0;
    if (pEm->Damage_no % 3 == 0) {
      Sv.vx = 150;
      Sv.vy = 800;
      Sv0.vx = pEm->Spd_x * 2 + 150;
      Sv0.vy = 700;
    }
    ApplyMatrixSV(&M, &Sv, &Sv);
    Sv.vx += pP_ptr->Workm.t[0];
    Sv.vy += pP_ptr->Workm.t[1];
    Sv.vz += pP_ptr->Workm.t[2];
    ApplyMatrixSV(&M, &Sv0, &Sv0);
    Sv0.vx += pP_ptr->Workm.t[0];
    Sv0.vy += pP_ptr->Workm.t[1];
    Sv0.vz += pP_ptr->Workm.t[2];
    if (pEm->Routine_1 != 16 && pEm->Routine_1 != 12) {
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv);
      Sv.vy += 64 - (Rnd() & 0x3f);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv0);
      Sv.vy += 64 - (Rnd() & 0x3f);
      Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv0);
      if (pEm->Routine_1 != 1) {
        Snd_se_enem(13, pEm);
      }
    }
    if (pEm->Routine_1 == 5 || pEm->Routine_1 == 6) {
      EM34_FP(pEm)->Mg_rout0 = 1;
    }
    if (pEm->Damage_no < 3) {
      if (pEm->Routine_1 == 9) {
        Em34_bomdm(pEm);
      }
      if (pEm->Routine_1 == 17) {
        Em34_rocketdm(pEm);
      }
      if (pEm->Routine_1 == 10) {
        Em34_firedm(pEm);
      }
      if (pEm->Routine_1 == 11) {
        Em34_ryudm(pEm);
      }
    }
    if (pEm->Routine_1 == 14) {
      Em34_spdm(pEm);
    }
    EM34_FP(pEm)->Dm_cnt += Em34_Dm_cnt[pEm->Routine_1 - 1];
    if (!(EM34_FP(pEm)->Etc_flg & EM34_ETC_DM_DECAY)) {
      EM34_FP(pEm)->Etc_flg |= EM34_ETC_DM_DECAY;
      EM34_FP(pEm)->Dm_timer0 = 15;
    }
    EM34_FP(pEm)->Etc_timer += 20;
    *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
    if (!EM34_FP(pEm)->J_timer1 && !pEm->Pos_y && !(Rnd() & 3) && !(EM34_FP(pEm)->Etc_flg & EM34_ETC_NO_DODGE)) {
      SET_ROUTINE(pEm, 1, 11, 0, 0);
      EM34_FP(pEm)->Tj_r = 1;
      if (!(Rnd() & 3)) {
        EM34_FP(pEm)->Tj_r = 4;
      }
      if (!(Rnd() & 3)) {
        SET_ROUTINE(pEm, 1, 5, 0, 0);
      }
    }
    EM34_FP(pEm)->Etc_flg |= EM34_ETC_JUST_HIT;
    Em34_Move(pEm, Kan, Seq);
    EM34_FP(pEm)->Etc_flg &= ~EM34_ETC_JUST_HIT;
    return;
  }
}

static void Em34_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em34_die00(pEm, Kan, Seq);
}

#define EM34_SCALE_SET(pP)  \
  (pP)->Be_flg |= PARTS_SCALE;    \
  (pP)->Size_x = 0x1000;    \
  (pP)->Size_y = 0x1000;    \
  (pP)->Size_z = 0x1000
#define EM34_SCALE_DOWN(pP) \
  (pP)->Size_x -= 8;        \
  (pP)->Size_y -= 8;        \
  (pP)->Size_z -= 8

static void Em34_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  short Tbl[8] = {31, 40, 22, -20, -30, 10, 22, 0};
  SVECTOR Sv;
  SVECTOR Sv0;
  MATRIX M;
  PARTS_W *pP_ptr;
  short Ck;

  EM34_FP(pEm)->Etc_flg |= EM34_ETC_WIDE_SCA;
  switch (pEm->Routine_2) {
    case 0:
      Em_dead_flg_on(pEm);
      pP_ptr = &pEm->pSin_parts_ptr[10];
      Ck = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
      Sv.vx = 0;
      Sv.vy = Ck;
      Sv.vz = 0;
      RotMatrix(&Sv, &M);
      Sv.vx = 200;
      Sv.vy = -200;
      Sv0.vx = pEm->Spd_x * 4 + 300;
      Sv0.vy = 0;
      Sv0.vz = 0;
      if (pEm->Damage_no % 3 == 0) {
        Sv.vx = 150;
        Sv.vy = 800;
        Sv0.vx = pEm->Spd_x * 2 + 150;
        Sv0.vy = 700;
      }
      ApplyMatrixSV(&M, &Sv, &Sv);
      Sv.vx += pP_ptr->Workm.t[0];
      Sv.vy += pP_ptr->Workm.t[1];
      Sv.vz += pP_ptr->Workm.t[2];
      ApplyMatrixSV(&M, &Sv0, &Sv0);
      Sv0.vx += pP_ptr->Workm.t[0];
      Sv0.vy += pP_ptr->Workm.t[1];
      Sv0.vz += pP_ptr->Workm.t[2];
      if (pEm->Routine_1 != 16 && pEm->Routine_1 != 12) {
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | 1, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv);
        Sv.vy += 64 - (Rnd() & 0x3f);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv0);
        Sv.vy += 64 - (Rnd() & 0x3f);
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut, Rnd() * 8 + 0x17d0), (short)Ck, &GsIDMATRIX, &Sv0);
        if (pEm->Routine_1 != 1) {
          Snd_se_enem(13, pEm);
        }
      }
      if (pEm->Routine_1 == 5 || pEm->Routine_1 == 6) {
        EM34_FP(pEm)->Mg_rout0 = 1;
      }
      if (pEm->Damage_no < 3) {
        if (pEm->Routine_1 == 9) {
          Em34_bomdm(pEm);
        }
        if (pEm->Routine_1 == 17) {
          Em34_rocketdm(pEm);
        }
        if (pEm->Routine_1 == 10) {
          Em34_firedm(pEm);
        }
        if (pEm->Routine_1 == 11) {
          Em34_ryudm(pEm);
        }
      }
      if (pEm->Routine_1 == 14) {
        Em34_spdm(pEm);
      }
      if (EM34_FP(pEm)->Etc_flg & EM34_ETC_AIRBORNE) {
        *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
        Em34_Move(pEm, Kan, Seq);
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_DIE_PENDING;
        return;
      }
      pEm->Sce_free0 |= 4;
      SET_MOTION(pEm, 17, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      Em34_kage_rgb = 0x808080;
      pEm->Neck_flg |= NECK_NO_YAW;
      EM34_FP(pEm)->Etc_flg |= EM34_ETC_HOLD_HITBOX;
      pEm->Be_flg |= BE_NO_OBA;
      pP_ptr = pEm->pSin_parts_ptr;
      EM34_SCALE_SET(pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[9];
      EM34_SCALE_SET(pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[5];
      EM34_SCALE_SET(pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[6];
      EM34_SCALE_SET(pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[7];
      EM34_SCALE_SET(pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[1];
      EM34_SCALE_SET(pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[2];
      EM34_SCALE_SET(pP_ptr);
      pP_ptr = &pEm->pSin_parts_ptr[3];
      EM34_SCALE_SET(pP_ptr);
    case 1:
      if (pEm->Move_cnt > 10 && pEm->Move_cnt < 90) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Sv0.vx = 925 - Rnd() * 2;
        Sv0.vy = 125 - Rnd() * 2;
        Sv0.vz = 125 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 4 + 0x13e8), Rnd() << 4, &pP_ptr->Workm, &Sv0);
        if (!G.Ex_level) {
          Sv0.vx = 925 - Rnd() * 2;
          Sv0.vy = 125 - Rnd() * 2;
          Sv0.vz = 125 - Rnd() * 2;
          Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 4 + 0xc18), Rnd() << 4, &pP_ptr->Workm, &Sv0);
        }
      }
      if (pEm->Move_cnt > 90 && !(pEm->Move_cnt & 3)) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Sv0.vx = 925 - Rnd() * 2;
        Sv0.vy = 125 - Rnd() * 2;
        Sv0.vz = 125 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x1000), Rnd() << 4, &pP_ptr->Workm, &Sv0);
        if (!G.Ex_level) {
          Sv0.vx = 925 - Rnd() * 2;
          Sv0.vy = 125 - Rnd() * 2;
          Sv0.vz = 125 - Rnd() * 2;
          Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x830), Rnd() << 4, &pP_ptr->Workm, &Sv0);
        }
      }
      if ((pEm->Move_cnt > 5 && pEm->Move_cnt < 35) || (pEm->Move_cnt > 60 && pEm->Move_cnt < 90)) {
        pP_ptr = &pEm->pSin_parts_ptr[26];
        Sv0.vx = 300;
        Sv0.vy = 414 - Rnd();
        Sv0.vz = 64 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, (Rnd() & 1) + 0x10, Rnd() * 4 + 0x17d0), Rnd() << 4, &pP_ptr->Workm, &Sv0);
      }
      if (pEm->Move_cnt > 5 && !(pEm->Move_cnt & 3) && !G.Ex_level) {
        pP_ptr = &pEm->pSin_parts_ptr[26];
        Sv0.vx = 200;
        Sv0.vy = 414 - Rnd();
        Sv0.vz = 64 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, (Rnd() & 1) + 0x10, Rnd() * 4 + 0x1000), Rnd() << 4, &pP_ptr->Workm, &Sv0);
      }
      if (pEm->Move_cnt == 50) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        EM34_COLOR1(pP_ptr) = 48;
        EM34_COLOR2(pP_ptr) = 0x202020;
      }
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 2;
        pEm->Parts0_pos_y = 0x1000;
        pEm->Timer2 = 0;
        pEm->Timer3 = (Rnd() & 0x1f) + 10;
        SET_MOTION(pEm, 28, 0, 7, 0);
        pEm->Timer1 = 0;
      }
      if (pEm->Move_cnt <= 60) {
        return;
      }
      pP_ptr = &pEm->pSin_parts_ptr[10];
      KUCHI_SA(pP_ptr, 7) += 4;
      pEm->Parts0_pos_y -= 4;
      if (pEm->Parts0_pos_y < 0x800) {
        pEm->Parts0_pos_y = 0x800;
      }
      if (KUCHI_SA(pP_ptr, 7) > 0x800) {
        KUCHI_SA(pP_ptr, 7) = 0x800;
      }
      Sa_parts_allmv(pEm, pP_ptr);
      Sa_parts_offset_allmv(pEm, pP_ptr);
      break;
    case 2:
      Em34_kage_rgb += 0x10100;
      Em34_kage_rgb -= 1;
      if ((Em34_kage_rgb & 0xff00) > 0xbf00) {
        Em34_kage_rgb &= 0xff0000ff;
        Em34_kage_rgb |= 0xbfbf00;
      }
      if ((Em34_kage_rgb & 0xff) < 0x10) {
        Em34_kage_rgb &= 0xffffff00;
        Em34_kage_rgb |= 0x10;
      }
      if (Blood_clut) {
        Kage_work9_color_set(pEm->pKage_work, (Em34_kage_rgb & 0xffffff00) << 8 || (Em34_kage_rgb & 0xffff00ff) >> 8 ||
                                                  (Em34_kage_rgb & 0xffff0000));
      } else {
        Kage_work9_color_set(pEm->pKage_work, Em34_kage_rgb);
      }
      pP_ptr = pEm->pSin_parts_ptr;
      if (pP_ptr->Size_x > 128) {
        EM34_SCALE_DOWN(pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[9];
        EM34_SCALE_DOWN(pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[5];
        EM34_SCALE_DOWN(pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[6];
        EM34_SCALE_DOWN(pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[7];
        EM34_SCALE_DOWN(pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[1];
        EM34_SCALE_DOWN(pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[2];
        EM34_SCALE_DOWN(pP_ptr);
        pP_ptr = &pEm->pSin_parts_ptr[3];
        EM34_SCALE_DOWN(pP_ptr);
      }
      if (!(pEm->Timer1 & 7)) {
        pP_ptr = &pEm->pSin_parts_ptr[10];
        Sv0.vx = 925 - Rnd() * 2;
        Sv0.vy = 125 - Rnd() * 2;
        Sv0.vz = 125 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x1000), Rnd() << 4, &pP_ptr->Workm, &Sv0);
        Sv0.vx = 325 - Rnd() * 2;
        Sv0.vy = 125 - Rnd() * 2;
        Sv0.vz = 125 - Rnd() * 2;
        Esp_call(ESP_BIT(ESP_BLOOD, Blood_clut | (Rnd() & 1), Rnd() * 8 + 0x1000), Rnd() << 4, &pP_ptr->Workm, &Sv0);
      }
      if (pEm->Timer1 < 30 && !(pEm->Timer1 & 3)) {
        pP_ptr = &pEm->pSin_parts_ptr[26];
        Sv0.vx = 200;
        Sv0.vy = 364 - Rnd();
        Sv0.vz = 64 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, (Rnd() & 1) + 0x10, Rnd() * 4 + 0x1000), Rnd() << 4, &pP_ptr->Workm, &Sv0);
      }
      pEm->Timer1++;
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      pP_ptr = &pEm->pSin_parts_ptr[10];
      KUCHI_SA(pP_ptr, 7) += 2;
      if (pEm->Parts0_pos_y < 0x1000) {
        pEm->Parts0_pos_y += 0x10;
      }
      if (pEm->Timer3) {
        pEm->Timer3--;
      } else {
        KUCHI_SA(pP_ptr, 7) += Tbl[pEm->Timer2] * 2;
        pEm->Timer2++;
        if (pEm->Timer2 > 7) {
          pEm->Timer2 = 0;
          pEm->Timer3 = (Rnd() & 0x1f) + 10;
        }
      }
      if (KUCHI_SA(pP_ptr, 7) > 5096) {
        pEm->Routine_2 = 3;
        EM34_FP(pEm)->Etc_flg |= EM34_ETC_EYES_STILL;
        Em34_core_set_dest(0, 5, 0);
        Em34_core_set_dest(1, 0, 5);
        Em34_core_set_dest(2, 7, -8);
      }
      Sa_parts_allmv(pEm, pP_ptr);
      Sa_parts_offset_allmv(pEm, pP_ptr);
      break;
    case 3:
      pEm->Move_cnt = 1;
  }
}

static void Em34_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em34_sce[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em34_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Pldamege_Em134(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldamage_Em34_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em34_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 7, 0);
      pEm->Routine_2 = 1;
      G.Status_flg |= STAT_STATUS_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg = NECK_OFF;
    case 1:
      pEm->Pos_x += (pEm->Base_pos_x - pEm->Pos_x) >> 1;
      pEm->Pos_z += (pEm->Base_pos_z - pEm->Pos_z) >> 1;
      Goto01(pEm, pEm->Timer1, 0x100);
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Move_cnt == 8) {
        pEm->Routine_2 = 2;
        pEm->Cdir_y = pEm->Timer1;
        Snd_se_stad(0x4010001, &pEm->Pos_x);
      }
      break;
    case 2:
      PL->Cdir_y += 0x800;
      Null_pos_set(pEm, Kan, Seq, 0);
      PL->Cdir_y -= 0x800;
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 3;
      }
      break;
    case 3:
      SET_MOTION(pEm, 2, 0, 0, 0);
      pEm->Routine_2 = 4;
      pEm->Cdir_y += 300;
      pEm->Be_flg &= ~BE_NO_SCA;
    case 4:
      if (pEm->Move_cnt < 10) {
        Sv.vx = 0x100 - Rnd() * 2;
        Sv.vy = 0x100 - Rnd() * 2;
        Sv.vz = 0x100 - Rnd() * 2;
        pP_ptr = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(ESP_BLOOD, Rnd() & 1, Rnd() * 2 + 0x830), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
      }
      Spd_get(pEm, Kan, Seq, 0);
      pEm->Spd_x += pEm->Spd_x >> 1;
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x400);
      Add_speedXZ(pEm, 0x800);
      if (pEm->Move_cnt == 3) {
        Snd_se_stad(0x4020001, &pEm->Pos_x);
      }
      if (Get_le32(pEm->pNow_seq) & 0x10000) {
        Snd_se_walk(2, 0, pEm);
        Rumble_pulse(3, 0);
        Rumble_set(6, 250, 0);
      }
      break;
    case 5:
      pEm->Routine_2 = 6;
      SET_MOTION(pEm, 6, 0, 7, 0);
    case 6:
      if (Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x10200)) {
        SET_ROUTINE(pEm, 1, 0, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Neck_flg = 0;
        G.Status_flg &= ~STAT_STATUS_LOCK;
      }
  }
}

static EM34_FUNC Pldie_Em34_tbl[3] = {
  Em34_pldie00, Em34_pldie00, Em34_pldie01,
};

static void Pldie_Em134(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldie_Em34_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em34_pldie00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  PARTS_W *pO;
  SVECTOR Sv0;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, 0, 7, 0);
      pEm->Routine_2 = 1;
      G.Status_flg |= STAT_STATUS_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg = NECK_OFF;
      if (!pEm->Routine_1) {
        pP_ptr = pEm->pSin_parts_ptr + 8;
        Sv0.vx = pP_ptr->Pos_x;
        Sv0.vy = pP_ptr->Pos_y;
        Sv0.vz = pP_ptr->Pos_z;
        pP_ptr = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(ESP_BLOOD, 0, 8000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        Esp_call(ESP_BIT(ESP_BLOOD, 2, 8000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        Esp_call(ESP_BIT(ESP_BLOOD, 2, 8000), pEm->Cdir_y + 0x800, &pP_ptr->Workm, &Sv0);
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x30;
        pO = &G.pEnemy[2]->pSin_parts_ptr[18 - pEm->Routine_1 * 5];
        pP_ptr = pEm->pSin_parts_ptr + 8;
        pP_ptr->Be_flg |= PARTS_HIDE;
        pP_ptr->pSuper = &pO->Workm;
        pP_ptr->pOya_parts = (ulong *)pO;
        pP_ptr->Pos_x = 0;
        pP_ptr->Pos_y = 600;
        pP_ptr->Pos_z = 300 - pEm->Routine_1 * 600;
      } else {
        pP_ptr = pEm->pSin_parts_ptr + 1;
        Sv0.vx = 0;
        Sv0.vy = -300;
        Sv0.vz = 0;
        Esp_call(ESP_BIT(ESP_BLOOD, 0, 8000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        Esp_call(ESP_BIT(ESP_BLOOD, 2, 8000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        Esp_call(ESP_BIT(ESP_BLOOD, 2, 8000), pEm->Cdir_y + 0x800, &pP_ptr->Workm, 0);
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x40;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x30;
        pP_ptr = pEm->pSin_parts_ptr + 8;
        Esp_call(ESP_BIT(ESP_BLOOD, 0, 8000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        pP_ptr = pEm->pSin_parts_ptr + 9;
        Esp_call(ESP_BIT(ESP_BLOOD, 0, 8000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        pP_ptr = pEm->pSin_parts_ptr + 12;
        Esp_call(ESP_BIT(ESP_BLOOD, 0, 8000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      Rumble_pulse(2, 0);
      Rumble_pulse(6, 10);
      Rumble_pulse(10, 23);
      Rumble_pulse(6, 40);
      Rumble_set(30, 250, 0);
      Rumble_ramp(120, 250, 0, 30);
      Rumble_pulse(3, 72);
      Rumble_set(8, 250, 72);
    case 1:
      if (!pEm->Routine_1) {
        if (pEm->Move_cnt < 60 && (pEm->Move_cnt & 1)) {
          pP_ptr = &pEm->pSin_parts_ptr[8];
          Esp_call(ESP_BIT(ESP_BLOOD, Rnd() & 1, Rnd() * 4 + 2000), 0, &pP_ptr->Workm, 0);
          Sv0.vx = 0;
          Sv0.vy = -600;
          Sv0.vz = 0;
          pP_ptr = pEm->pSin_parts_ptr;
          Esp_call(ESP_BIT(ESP_BLOOD, Rnd() & 1, Rnd() * 8 + 2000), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv0);
        }
      } else if (pEm->Move_cnt < 60 && (pEm->Move_cnt & 1)) {
        pP_ptr = &pEm->pSin_parts_ptr[1];
        Esp_call(ESP_BIT(ESP_BLOOD, Rnd() & 1, Rnd() * 8 + 4000), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 2;
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      break;
  }
}

static void Em34_pldie01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 7, 0);
      pEm->Routine_2 = 1;
      G.Status_flg |= STAT_STATUS_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg = NECK_OFF;
      Snd_se_stad(0x4010001, &pEm->Pos_x);
      pEm->Be_flg |= BE_NO_OBA;
      Rumble_set(30, 120, 5);
    case 1:
      pEm->Pos_x += (pEm->Base_pos_x - pEm->Pos_x) >> 1;
      pEm->Pos_z += (pEm->Base_pos_z - pEm->Pos_z) >> 1;
      Goto01(pEm, pEm->Timer1, 0x100);
      (uchar)Joint_move(pEm, Kan, Seq, 0x200);
      if (pEm->Move_cnt == 8) {
        pEm->Routine_2 = 2;
        pEm->Cdir_y = pEm->Timer1;
        Snd_se_stad(0x4010001, &pEm->Pos_x);
      }
      break;
    case 2:
      PL->Cdir_y += 0x800;
      Null_pos_set(pEm, Kan, Seq, 0);
      PL->Cdir_y -= 0x800;
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 3;
      }
      if (pEm->Move_cnt == 30) {
        Snd_se_stad(0x4000001, &pEm->Pos_x);
        pP_ptr = &pEm->pSin_parts_ptr[0];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x30;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202020;
        pP_ptr = &pEm->pSin_parts_ptr[1];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x30;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202020;
        pP_ptr = &pEm->pSin_parts_ptr[2];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x30;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202020;
        pP_ptr = &pEm->pSin_parts_ptr[5];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x30;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202020;
        pP_ptr = &pEm->pSin_parts_ptr[8];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x30;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202020;
        pP_ptr = &pEm->pSin_parts_ptr[9];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x30;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202020;
        pP_ptr = &pEm->pSin_parts_ptr[12];
        pP_ptr->Be_flg |= PARTS_COLOR_CH;
        COLOR_CH_FP(pP_ptr)->Color1 = 0x30;
        COLOR_CH_FP(pP_ptr)->Color2 = 0x202020;
      }
      break;
    case 3:
      SET_MOTION(pEm, 2, 0, 0, 0);
      pEm->Routine_2 = 4;
      pEm->Cdir_y += 100;
      pEm->Be_flg &= ~BE_NO_SCA;
    case 4:
      if (pEm->Move_cnt < 10) {
        Sv.vx = 0x100 - Rnd() * 2;
        Sv.vy = 0x100 - Rnd() * 2;
        Sv.vz = 0x100 - Rnd() * 2;
        pP_ptr = pEm->pSin_parts_ptr;
        Esp_call(ESP_BIT(ESP_BLOOD, Rnd() & 1, Rnd() * 2 + 0x830), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
      }
      if (pEm->Move_cnt == 3) {
        Snd_se_stad(0x4020001, &pEm->Pos_x);
      }
      if (Get_le32(pEm->pNow_seq) & 0x10000) {
        Snd_se_walk(2, 0, pEm);
        Rumble_pulse(3, 0);
        Rumble_set(6, 250, 0);
      }
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x400);
      Add_speedXZ(pEm, 0x800);
      if (pEm->Move_cnt == 35) {
        pEm->Routine_2 = 5;
        SET_MOTION(pEm, 2, 85, 15, 0);
        Rumble_pulse(5, 0);
        Rumble_set(5, 120, 0);
        Rumble_ramp(60, 250, 0, 5);
      }
      break;
    case 5:
      pEm->Routine_2 += (uchar)Joint_move(pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr, 0x100);
    case 6:
      break;
  }
}

static EM34_KUCHI_FUNC Em34_kuchi_move_tbl[7] = {
  Em34_kuchi_mv0, Em34_kuchi_mv1, Em34_kuchi_mv2, Em34_kuchi_mv3, Em34_kuchi_mv4, Em34_kuchi_mv5,
  Em34_kuchi_mv6,
};
static short Em34_kuchi_mv2_tbl[32] = {
  812, 1900, 63, 900, 1500, 963, 100, 697, 1320, 1597, 32, 530, 1435, 349, 130, 59, 456, 1912, 756, 692, 1287, 1592,
  896, 1400, 30, 478, 597, 960, 687, 1364, 974, 43
};
static long Em34_m03_sabun[4] = {-128, -358, -412, -512};
static JH_TBL Em34_jh0_tbl[61] = {
  {55, 0x1000}, {51, 0x1000}, {50, 0x1000}, {41, 0x1000}, {39, 0x1000}, {38, 0x1000},
  {25, 0x1000}, {2, 0x1000}, {1, 0x1000}, {20, 0x1000}, {19, 0x1000}, {34, 0x1000},
  {35, 0x1000}, {54, 0x1000}, {0, 0x60C}, {40, 0x60C}, {49, 0x60C}, {47, 0x60C},
  {57, 0x60C}, {59, 0x60C}, {53, 0x60C}, {36, 0x60C}, {52, 0x60C}, {48, 0x200},
  {60, 0x200}, {56, 0x200}, {30, 0x200}, {31, 0x200}, {14, 0x200}, {15, 0x200},
  {33, 0x200}, {32, 0x200}, {37, 0x200}, {3, 0}, {4, 0}, {5, 0},
  {6, 0}, {7, 0}, {8, 0}, {9, 0}, {10, 0}, {11, 0},
  {12, 0}, {13, 0}, {16, 0}, {17, 0}, {18, 0}, {21, 0},
  {22, 0}, {23, 0}, {24, 0}, {26, 0}, {27, 0}, {28, 0},
  {29, 0}, {42, 0}, {43, 0}, {44, 0}, {45, 0}, {46, 0},
  {58, 0}
};
static JH_HEAD Em34_jh0_head[1] = {
  {10, 26, 61, 0, 0, 0, 0, {1160, 127, 0, 0}, 0, 0, 0, 0, {0, 0, 0, 0}, Em34_jh0_tbl},
};

static ulong Em34_kabe_dir(ENEMY_WORK *pEm, short Ck) {
  ushort Cc;
  ushort Tmp;

  Cc = (~Ck & 1) * 0x400;
  Tmp = (Cc - pEm->Cdir_y + 0x400) & 0xfff;
  if (Tmp < 0x800) {
    return Cc;
  }
  return Cc + 0x800;
}

static void Em34_hand_right(ENEMY_WORK *pEm, MATRIX *pM) {
  PARTS_W *pP_ptr;

  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  pP_ptr = pEm->pSin_parts_ptr;
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr[0].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[9].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[10].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[15].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[16].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[17].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[18].M, pM);
}

static void Em34_hand_left(ENEMY_WORK *pEm, MATRIX *pM) {
  PARTS_W *pP_ptr;

  RotMatrix((SVECTOR *)&pEm->Cdir_x, (MATRIX *)pEm->M);
  pP_ptr = pEm->pSin_parts_ptr;
  CompM((MATRIX *)pEm->M, (MATRIX *)pP_ptr[0].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[9].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[10].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[11].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[12].M, pM);
  CompM(pM, (MATRIX *)pP_ptr[13].M, pM);
}

static void Em34_kuchi_move(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  if (pEm->Type & 1) {
    Em34_kuchi_move_tbl[EM34_FP(pEm)->Kuchi_r0](pEm, pP_ptr);
    Sa_parts_allmv(pEm, pP_ptr);
  }
}

static void Em34_kuchi_mv0(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  switch (EM34_FP(pEm)->Kuchi_r1) {
    case 0:
      EM34_FP(pEm)->Iki = 0;
      EM34_FP(pEm)->Kuchi_r1 = 1;
      EM34_FP(pEm)->Kuchi_t0 = 120;
    case 1:
      if (EM34_FP(pEm)->Iki == 63) {
        EM34_FP(pEm)->Kuchi_r1 = 2;
      }
      KUCHI_SA(pP_ptr, 4) >>= 1;
      KUCHI_SA(pP_ptr, 5) >>= 1;
      KUCHI_SA(pP_ptr, 6) = Em34_iki[EM34_FP(pEm)->Iki] * 16;
      break;
    case 2:
      if (EM34_FP(pEm)->Iki == 63) {
        EM34_FP(pEm)->Kuchi_r1 = 3;
      }
      KUCHI_SA(pP_ptr, 4) = Em34_iki[EM34_FP(pEm)->Iki] * 16;
      break;
    case 3:
      if (EM34_FP(pEm)->Iki == 63) {
        EM34_FP(pEm)->Kuchi_r1 = 1;
      }
      KUCHI_SA(pP_ptr, 5) = Em34_iki[EM34_FP(pEm)->Iki] * 16;
      break;
  }
  EM34_FP(pEm)->Iki++;
  EM34_FP(pEm)->Iki &= 0x3f;
}

static void Em34_kuchi_mv1(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  if (0) {
    pP_ptr++;
    pP_ptr++;
    pP_ptr++;
    pP_ptr++;
    pP_ptr++;
  }
  switch (EM34_FP(pEm)->Kuchi_r1) {
    case 0:
      EM34_FP(pEm)->Kuchi_r1 = 1;
      EM34_FP(pEm)->Kuchi_t0 = 0;
    case 1:
      KUCHI_SA(pP_ptr, 4) += EM34_FP(pEm)->Kuchi_t0;
      KUCHI_SA(pP_ptr, 5) += EM34_FP(pEm)->Kuchi_t0 / 4;
      EM34_FP(pEm)->Kuchi_t0 += 4;
      KUCHI_SA(pP_ptr, 6) >>= 1;
      if (KUCHI_SA(pP_ptr, 5) > 0x400) {
        KUCHI_SA(pP_ptr, 5) = 0x400;
      }
      if (KUCHI_SA(pP_ptr, 4) > 0xc00) {
        KUCHI_SA(pP_ptr, 4) = 0xc00;
        EM34_FP(pEm)->Kuchi_r1 = 2;
      }
      break;
    case 2:
      KUCHI_SA(pP_ptr, 4) -= EM34_FP(pEm)->Kuchi_t0;
      KUCHI_SA(pP_ptr, 5) += EM34_FP(pEm)->Kuchi_t0;
      EM34_FP(pEm)->Kuchi_t0 += 8;
      if (KUCHI_SA(pP_ptr, 5) > 0x1000) {
        KUCHI_SA(pP_ptr, 5) = 0x1000;
        EM34_FP(pEm)->Kuchi_r1 = 3;
        EM34_FP(pEm)->Kuchi_t0 = 0;
        EM34_FP(pEm)->Kuchi_t2 = 10;
        EM34_FP(pEm)->Kuchi_t1 = (Rnd() << 1) + 0x400 + Rnd() + Rnd();
      }
      break;
    case 3:
      KUCHI_SA(pP_ptr, 4) >>= 1;
      KUCHI_SA(pP_ptr, 5) -= EM34_FP(pEm)->Kuchi_t0;
      KUCHI_SA(pP_ptr, 6) += EM34_FP(pEm)->Kuchi_t0;
      EM34_FP(pEm)->Kuchi_t0 += 0x20;
      if (EM34_FP(pEm)->Kuchi_t0 > 0x100) {
        EM34_FP(pEm)->Kuchi_t0 = 0x100;
      }
      if (KUCHI_SA(pP_ptr, 6) > EM34_FP(pEm)->Kuchi_t1) {
        KUCHI_SA(pP_ptr, 6) = EM34_FP(pEm)->Kuchi_t1;
        KUCHI_SA(pP_ptr, 5) = 0x1000 - EM34_FP(pEm)->Kuchi_t1;
        EM34_FP(pEm)->Kuchi_r1 = 4;
        EM34_FP(pEm)->Kuchi_t0 = 0;
        EM34_FP(pEm)->Kuchi_t1 -= Rnd() + 0x264;
        if (!EM34_FP(pEm)->Kuchi_t2--) {
          EM34_FP(pEm)->Kuchi_r1 = 5;
        }
      }
      break;
    case 4:
      KUCHI_SA(pP_ptr, 5) += EM34_FP(pEm)->Kuchi_t0;
      KUCHI_SA(pP_ptr, 6) -= EM34_FP(pEm)->Kuchi_t0;
      EM34_FP(pEm)->Kuchi_t0 += 8;
      if (EM34_FP(pEm)->Kuchi_t0 > 0x40) {
        EM34_FP(pEm)->Kuchi_t0 = 0x40;
      }
      if (KUCHI_SA(pP_ptr, 6) < EM34_FP(pEm)->Kuchi_t1) {
        KUCHI_SA(pP_ptr, 5) = 0x1000 - EM34_FP(pEm)->Kuchi_t1;
        KUCHI_SA(pP_ptr, 6) = EM34_FP(pEm)->Kuchi_t1;
        EM34_FP(pEm)->Kuchi_r1 = 3;
        EM34_FP(pEm)->Kuchi_t0 = 0;
        EM34_FP(pEm)->Kuchi_t1 += Rnd() + 0x2c8;
      }
      break;
    case 5:
      KUCHI_SA(pP_ptr, 5) -= 0x20;
      KUCHI_SA(pP_ptr, 6) -= 0x20;
      if (KUCHI_SA(pP_ptr, 6) < 0) {
        KUCHI_SA(pP_ptr, 6) = 0;
      }
      if (KUCHI_SA(pP_ptr, 5) < 0) {
        KUCHI_SA(pP_ptr, 5) = 0;
      }
      if (!KUCHI_SA(pP_ptr, 5) && !KUCHI_SA(pP_ptr, 6)) {
        EM34_FP(pEm)->Kuchi_r0 = 0;
        EM34_FP(pEm)->Kuchi_r1 = 0;
      }
  }
}

static void Em34_kuchi_mv2(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  switch (EM34_FP(pEm)->Kuchi_r1) {
    case 0:
      EM34_FP(pEm)->Kuchi_r1 = 1;
      EM34_FP(pEm)->Kuchi_t0 = 0;
      EM34_FP(pEm)->Kuchi_no = (Rnd() >> (Rnd() & 3) & 1) + 5;
      EM34_FP(pEm)->Kuchi_no1 = 6 - (EM34_FP(pEm)->Kuchi_no - 5);
      EM34_FP(pEm)->Kuchi_t1 = Em34_kuchi_mv2_tbl[Rnd() & 0x1f] + 0x800;
    case 1:
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) += EM34_FP(pEm)->Kuchi_t0;
      EM34_FP(pEm)->Kuchi_t0++;
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) += EM34_FP(pEm)->Kuchi_t0 / 3;
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) > 0x1000 - EM34_FP(pEm)->Kuchi_t1) {
        KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) = 0x1000 - EM34_FP(pEm)->Kuchi_t1;
      }
      KUCHI_SA(pP_ptr, 4) >>= 1;
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) > EM34_FP(pEm)->Kuchi_t1) {
        KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) = EM34_FP(pEm)->Kuchi_t1;
        EM34_FP(pEm)->Kuchi_r0 = 6;
        EM34_FP(pEm)->Kuchi_r1 = 0;
      }
      break;
  }
}

static void Em34_kuchi_mv3(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  switch (EM34_FP(pEm)->Kuchi_r1) {
    case 0:
      EM34_FP(pEm)->Kuchi_r1 = 1;
      EM34_FP(pEm)->Kuchi_t0 = 8;
    case 1:
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) -= EM34_FP(pEm)->Kuchi_t0;
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) -= EM34_FP(pEm)->Kuchi_t0;
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) < 0) {
        KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) = 0;
      }
      EM34_FP(pEm)->Kuchi_t0 *= 2;
      KUCHI_SA(pP_ptr, 4) >>= 1;
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) < -0x338) {
        KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) = -0x338;
      }
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) == -0x338 && !KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1)) {
        EM34_FP(pEm)->Kuchi_r1 = 2;
        EM34_FP(pEm)->Kuchi_t0 = 0;
      }
      break;
    case 2:
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) += EM34_FP(pEm)->Kuchi_t0;
      EM34_FP(pEm)->Kuchi_t0++;
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) > 0) {
        KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) = 0;
        EM34_FP(pEm)->Kuchi_r1 = 3;
      }
      break;
    case 3:
      EM34_FP(pEm)->Kuchi_r0 = 0;
      EM34_FP(pEm)->Kuchi_r1 = 0;
      break;
  }
}

static void Em34_kuchi_mv4(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  switch (EM34_FP(pEm)->Kuchi_r1) {
    case 0:
      EM34_FP(pEm)->Kuchi_r1 = 1;
      EM34_FP(pEm)->Kuchi_t0 = 0;
      EM34_FP(pEm)->Kuchi_no = (Rnd() >> (Rnd() & 3) & 1) + 5;
      EM34_FP(pEm)->Kuchi_no1 = 6 - (EM34_FP(pEm)->Kuchi_no - 5);
      EM34_FP(pEm)->Kuchi_t1 = Em34_kuchi_mv2_tbl[Rnd() & 0x1f] + 0x800;
    case 1:
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) += EM34_FP(pEm)->Kuchi_t0;
      EM34_FP(pEm)->Kuchi_t0 += 8;
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) += EM34_FP(pEm)->Kuchi_t0 / 3;
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) > 0x1000 - EM34_FP(pEm)->Kuchi_t1) {
        KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) = 0x1000 - EM34_FP(pEm)->Kuchi_t1;
      }
      KUCHI_SA(pP_ptr, 4) >>= 1;
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) > EM34_FP(pEm)->Kuchi_t1) {
        KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) = EM34_FP(pEm)->Kuchi_t1;
        EM34_FP(pEm)->Kuchi_r0 = 6;
        EM34_FP(pEm)->Kuchi_r1 = 0;
      }
      break;
  }
}

static void Em34_kuchi_mv5(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  switch (EM34_FP(pEm)->Kuchi_r1) {
    case 0:
      EM34_FP(pEm)->Kuchi_r1 = 1;
      EM34_FP(pEm)->Kuchi_t0 = 0;
    case 1:
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) -= EM34_FP(pEm)->Kuchi_t0;
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) -= EM34_FP(pEm)->Kuchi_t0;
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) < 0) {
        KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) = 0;
      }
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) < 0) {
        KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) = 0;
      }
      EM34_FP(pEm)->Kuchi_t0 += 2;
      KUCHI_SA(pP_ptr, 4) >>= 1;
      if (!KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) && !KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1)) {
        EM34_FP(pEm)->Kuchi_r0 = 0;
        EM34_FP(pEm)->Kuchi_r1 = 0;
      }
      break;
  }
}

static void Em34_kuchi_mv6(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  switch (EM34_FP(pEm)->Kuchi_r1) {
    case 0:
      EM34_FP(pEm)->Iki = 0;
      EM34_FP(pEm)->Kuchi_r1 = 1;
      EM34_FP(pEm)->Kuchi_t0 = 0;
      EM34_FP(pEm)->Kuchi_t2 = 120;
      EM34_FP(pEm)->Kuchi_t1 = (Rnd() >> 1) + 128;
      EM34_FP(pEm)->Kuchi_t3 = 0;
    case 1:
      KUCHI_SA(pP_ptr, 4) >>= 1;
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) -= EM34_FP(pEm)->Kuchi_t0;
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) += EM34_FP(pEm)->Kuchi_t0;
      if (!EM34_FP(pEm)->Kuchi_t3) {
        EM34_FP(pEm)->Kuchi_t0 += 4;
        if (EM34_FP(pEm)->Kuchi_t0 > 256) {
          EM34_FP(pEm)->Kuchi_t0 = 256;
        }
      } else {
        EM34_FP(pEm)->Kuchi_t0 -= 8;
        if (EM34_FP(pEm)->Kuchi_t0 < 0) {
          EM34_FP(pEm)->Kuchi_r1 = 2;
          EM34_FP(pEm)->Kuchi_t0 = 0;
          EM34_FP(pEm)->Kuchi_t1 = KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) - ((Rnd() >> 1) + 312);
          EM34_FP(pEm)->Kuchi_t3 = 0;
          break;
        }
      }
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) > EM34_FP(pEm)->Kuchi_t1 && !EM34_FP(pEm)->Kuchi_t3) {
        EM34_FP(pEm)->Kuchi_t3 = 1;
      }
      break;
    case 2:
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no) += EM34_FP(pEm)->Kuchi_t0;
      KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) -= EM34_FP(pEm)->Kuchi_t0;
      if (!EM34_FP(pEm)->Kuchi_t3) {
        EM34_FP(pEm)->Kuchi_t0 += 2;
        if (EM34_FP(pEm)->Kuchi_t0 > 256) {
          EM34_FP(pEm)->Kuchi_t0 = 256;
        }
      } else {
        EM34_FP(pEm)->Kuchi_t0 -= 4;
        if (EM34_FP(pEm)->Kuchi_t0 < 0) {
          EM34_FP(pEm)->Kuchi_r1 = 1;
          EM34_FP(pEm)->Kuchi_t0 = 0;
          EM34_FP(pEm)->Kuchi_t1 = KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) + ((Rnd() >> 1) + 376);
          EM34_FP(pEm)->Kuchi_t3 = 0;
          break;
        }
      }
      if (KUCHI_SA(pP_ptr, EM34_FP(pEm)->Kuchi_no1) < EM34_FP(pEm)->Kuchi_t1 && !EM34_FP(pEm)->Kuchi_t3) {
        EM34_FP(pEm)->Kuchi_t3 = 1;
      }
      break;
  }
  EM34_FP(pEm)->Iki++;
  EM34_FP(pEm)->Iki &= 0x3f;
}

static void Em34_kubi(ENEMY_WORK *pEm) {
  SVECTOR Sv;
  short Dir;
  long i;
  long Tmp;
  long Ck;
  PARTS_W *pP_ptr;

  pP_ptr = pP_ptr;
  pEm->pEnemy_ptr = PL;
  Rot_neck_em_n(pEm, pEm->Cdir_y, &Dir);
  Dir &= 0xfff;
  if (Dir > 0x800) {
    Dir -= 0xfff;
  }
  i = 0;
  Tmp = 0;
  if (pEm->Type & 1) {
    pP_ptr = &pEm->pSin_parts_ptr[10];
    do {
      Ck = SA_RATE(pP_ptr, i);
      Tmp += Ck * (Em34_m03_sabun[i] << 4) >> 16;
      i++;
    } while (i < 4);
    if (Tmp < -712) {
      Tmp = -712;
    }
    if (Tmp > 0) {
      Tmp = 0;
    }
  }
  pP_ptr = &pEm->pSin_parts_ptr[26];
  Sv.vx = pP_ptr->Cdir_x;
  Sv.vy = pP_ptr->Cdir_y + Dir;
  Sv.vz = pP_ptr->Cdir_z + Tmp;
  RotMatrix(&Sv, (MATRIX *)pP_ptr->M);
}

static void Em34_dir_spd(ENEMY_WORK *pEm, short Dir, SVECTOR *pSpd) {
  SVECTOR S_dir;
  MATRIX M;

  S_dir.vx = 0;
  S_dir.vy = Dir;
  S_dir.vz = 0;
  RotMatrix(&S_dir, &M);
  ApplyMatrixSV(&M, pSpd, (SVECTOR *)&pEm->Spd_x);
}

static ulong Em34_Jh_init(ENEMY_WORK *pEm, ulong Mem_top) {
  Mem_top = Jh_set(pEm, &pEm->pSin_parts_ptr[26], Em34_jh0_head, Mem_top);
  return Mem_top;
}

static void Em34_Jh_move(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[26];
  MulJh(pEm, pP_ptr, Em34_jh0_head);
  Jh_sort(pEm, pP_ptr);
}

static void Em34_core_set_dest(uchar No, short D_x, short D_y) {
  MEDAMA *pMe;

  pMe = &Em34_Me[No];
  pMe->Tate_d = D_x;
  pMe->Yoko_d = D_y;
}

static void Em34_core_me_mv(ENEMY_WORK *pEm, uchar No) {
  PARTS_W *pP_ptr;
  short Tmp_t;
  short Tmp_y;
  MEDAMA *pMe;

  pMe = &Em34_Me[No];
  pP_ptr = &pEm->pSin_parts_ptr[pMe->Parts_no];
  Tmp_t = pMe->Tate_a;
  Tmp_y = pMe->Yoko_a;
  if (pMe->Tate > pMe->Tate_d) {
    pMe->Tate_a = -1;
  }
  if (pMe->Tate < pMe->Tate_d) {
    pMe->Tate_a = 1;
  }
  if (pMe->Yoko > pMe->Yoko_d) {
    pMe->Yoko_a = -1;
  }
  if (pMe->Yoko < pMe->Yoko_d) {
    pMe->Yoko_a = 1;
  }
  if (Tmp_t == pMe->Tate_a * -1) {
    pMe->Tate_mv = pMe->Tate_mv * 2 / 3;
  }
  if (Tmp_y == pMe->Yoko_a * -1) {
    pMe->Yoko_mv = pMe->Yoko_mv * 2 / 3;
  }
  if (pMe->Tate == pMe->Tate_d && __abs(pMe->Tate_mv) < 3) {
    pMe->Tate = pMe->Tate_d;
    pMe->Tate_a = 0;
    pMe->Tate_mv = 0;
  }
  if (pMe->Yoko == pMe->Yoko_d && __abs(pMe->Yoko_mv) < 3) {
    pMe->Yoko = pMe->Yoko_d;
    pMe->Yoko_a = 0;
    pMe->Yoko_mv = 0;
  }
  pMe->Tate_mv += pMe->Tate_a;
  pMe->Yoko_mv += pMe->Yoko_a;
  Tmp_t = pMe->Tate;
  Tmp_y = pMe->Yoko;
  pMe->Tate += pMe->Tate_mv;
  pMe->Yoko += pMe->Yoko_mv;
  if (pMe->Tate > pMe->T_max) {
    pMe->Tate = pMe->T_max;
  }
  if (pMe->Tate < pMe->T_min) {
    pMe->Tate = pMe->T_min;
  }
  if (pMe->Yoko > pMe->Y_max) {
    pMe->Yoko = pMe->Y_max;
  }
  if (pMe->Yoko < pMe->Y_min) {
    pMe->Yoko = pMe->Y_min;
  }
  Tmp_t = pMe->Tate - Tmp_t;
  Tmp_y = pMe->Yoko - Tmp_y;
  Texture_Move_GT3(&pP_ptr->Attribute, pEm->Tpage + 2, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e2,
                   (long)pMe->pMe3);
  Texture_Move_GT4(&pP_ptr->Attribute, pEm->Tpage + 2, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e2,
                   (long)pMe->pMe4);
}

static ulong Em34_pl_pos(ENEMY_WORK *pEm, SVECTOR *pSv, ulong L, ushort Flg) {
  short i;
  MATRIX M;
  VECTOR Tv;
  SVECTOR Sv0;
  ulong X;
  ulong Z;

  Sv0.vy = Direction_ck((short)PL->Pos_x, (short)PL->Pos_z, (short)pEm->Pos_x, (short)pEm->Pos_z);
  Sv0.vx = 0;
  Sv0.vz = 0;
  RotMatrix(&Sv0, &M);
  Sv0.vx = L;
  Sv0.vy = 0;
  ApplyMatrix(&M, &Sv0, &Tv);
  Tv.vx += PL->Pos_x;
  Tv.vz += PL->Pos_z;
  if (Flg && Sca_ck_hit(&Tv, 0x578, 1, 0x500)) {
    i = 0;
    do {
      Tv.vx = PL->Pos_x + Em34_hosei_pos[i][0];
      Tv.vz = PL->Pos_z + Em34_hosei_pos[i][1];
      if (!Sca_ck_hit(&Tv, 0x578, 1, 0x500)) {
        break;
      }
    } while (++i < 9);
  }
  X = Tv.vx - pEm->Pos_x;
  Z = Tv.vz - pEm->Pos_z;
  pSv->vx = Tv.vx;
  pSv->vz = Tv.vz;
  return SquareRoot0(X * X + Z * Z);
}

static void Em34_pos_set(ENEMY_WORK *pEm) {
  uchar Area_no;
  uchar i;
  uchar j;
  uchar k;
  ulong LL;
  ulong L;
  ulong X;
  ulong Z;

  LL = 0x7fffffff;
  Area_no = Rnd() >> (Rnd() & 3) & 1;
  if (pEm->Pos_x < -15000) {
    Area_no = 0;
  }
  if (pEm->Pos_x > -11800) {
    Area_no = 1;
  }
  i = 0;
  j = Area_no * 4;
  k = 0;
  Em34_uppos = 0;
  if (EM34_FP(pEm)->Etc_flg & EM34_ETC_ON_UPPER) {
    j = (~Area_no & 1) * 4;
  }
  do {
    if (!Goto00_ck(pEm, Em34_mv10_pos[j + i][0], Em34_mv10_pos[j + i][1], 0x270)) {
      Em34_uppos++;
      Em34_uppos_no[k] = j + i;
      k++;
    }
  } while (++i < 4);
  i = 0;
  j = Area_no * 8;
  Em34_pl_downpos_no = 0;
  do {
    X = PL->Pos_x - Em34_mv10_downpos[j + i][0];
    Z = PL->Pos_z - Em34_mv10_downpos[j + i][1];
    L = SquareRoot0(X * X + Z * Z);
    if (L < LL) {
      Em34_pl_downpos_no = j + i;
      LL = L;
    }
  } while (++i < 8);
}
