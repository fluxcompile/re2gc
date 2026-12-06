#include "enemy.h"
#include "byteorder.h"
#include "em_move.h"
#include "em_sub.h"
#include "esp.h"
#include "gx_model.h"
#include "joint.h"
#include "libgte.h"
#include "main.h"
#include "msl_func.h"
#include "oba.h"
#include "pad.h"
#include "sca.h"
#include "sound.h"

/* Em28: the G-embryo adult (the blob with the big arm). */

typedef struct EM28_FREE {
  ushort Ko_timer;         /* 0x00 */
  ushort Re_timer;         /* 0x02 */
  uchar Kudure_t;          /* 0x04 */
  uchar At_timer;          /* 0x05 */
  ushort Etc_flg;          /* 0x06 */
  char Ude_life;           /* 0x08 */
  uchar Iki_timer;         /* 0x09 */
  char Dm_cnt;             /* 0x0A */
  uchar Mg_rout0;          /* 0x0B */
  char Mg_timer0;          /* 0x0C */
  short Mg_dir;            /* 0x0E */
  uchar Fire_c;            /* 0x10 */
} EM28_FREE;

#define EM28_FP(pEm) ((EM28_FREE *)&(pEm)->Free)

/* EM28_FREE.Etc_flg */
#define EM28_ETC_ARM_CUT 0x1
#define EM28_ETC_ARM_LOST 0x2
#define EM28_ETC_CORE_FORMED 0x8
#define EM28_ETC_P16_GROWN_Y 0x10
#define EM28_ETC_P16_GROWN_XZ 0x20
#define EM28_ETC_P18_GROWN_Y 0x40
#define EM28_ETC_P18_GROWN_XZ 0x80
#define EM28_ETC_BREATHE 0x100
#define EM28_ETC_ARM_STAGGER 0x200
#define EM28_ETC_ENEMY3_REMOVED 0x400
#define EM28_ETC_FLINCH 0x1000
#define EM28_ETC_TURNING 0x2000
#define EM28_ETC_DYING 0x4000
#define EM28_R0(pP) (*(uchar *)(pP)->Free)

typedef void (*EM28_FUNC)(ENEMY_WORK *pEm, ulong Kan, ulong Seq);

static void Em28_after(ENEMY_WORK *pEm);
static void Em28_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv00_br(ENEMY_WORK *pEm);
static void Em28_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv01_br(ENEMY_WORK *pEm);
static void Em28_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv02_br(ENEMY_WORK *pEm);
static void Em28_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv03_br(ENEMY_WORK *pEm);
static void Em28_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv04_br(ENEMY_WORK *pEm);
static void Em28_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv05_br(ENEMY_WORK *pEm);
static void Em28_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv06_br(ENEMY_WORK *pEm);
static void Em28_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv07_br(ENEMY_WORK *pEm);
static void Em28_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv08_br(ENEMY_WORK *pEm);
static void Em28_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_mv09_br(ENEMY_WORK *pEm);
static void Em28_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_spdm(ENEMY_WORK *pEm, uchar Flg);
static void Em28_mgdm(ENEMY_WORK *pEm);
static void Em28_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_ude(ENEMY_WORK *pEm, PARTS_W *pP_ptr);
static void Em28_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_dm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldamege_Em128(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Pldie_Em128(ENEMY_WORK *pEm, ulong Kan, ulong Seq);
static void Em28_core_me_mv(ENEMY_WORK *pEm, PARTS_W *pP_ptr);

static EM28_FUNC Em28_routine_0[8] = {
  Em28_Init, Em28_Move, Em28_Damage, Em28_Die, Em28_Scenario, 0, 0, Em28_Dead,
};
static char Em28_iki[64] = {
  12, 23, 35, 43, 51, 60, 66, 71, 75, 79, 82, 86, 89, 92, 94, 96, 97, 98, 99, 100, 99, 98, 97, 96, 94, 92, 89, 87, 85,
  83, 80, 78, 75, 72, 68, 65, 62, 58, 54, 49, 44, 39, 34, 29, 24, 19, 13, 7, 0, -6, -15, -11, -26, -30, -32, -34, -35,
  -35, -34, -31, -25, -20, -10, 0
};
static char Em28_me_tate = 0;
static char Em28_me_yoko = 0;
static short Em28_me_tate_mv = 0;
static short Em28_me_yoko_mv = 0;
static short Em28_me_tate_a = 0;
static short Em28_me_yoko_a = 0;
static char Em28_me_tate_d = 0;
static char Em28_me_yoko_d = 0;
static EM28_FUNC Em28_Move_type[2] = {
  Em28_Move_type00, Em28_Move_type01,
};
static void (*Em28_mv_br_type00[10])(ENEMY_WORK *pEm) = {
  Em28_mv00_br, Em28_mv01_br, Em28_mv02_br, Em28_mv03_br, Em28_mv04_br, Em28_mv05_br, Em28_mv06_br,
  Em28_mv07_br, Em28_mv08_br, Em28_mv09_br,
};
static EM28_FUNC Em28_mv_type00[10] = {
  Em28_mv00, Em28_mv01, Em28_mv02, Em28_mv03, Em28_mv04, Em28_mv05, Em28_mv06, Em28_mv07,
  Em28_mv08, Em28_mv09,
};
static void (*Em28_mv_br_type01[1])(ENEMY_WORK *pEm) = {0};
static EM28_FUNC Em28_mv_type01[1] = {0};
static EM28_FUNC Em28_dm[18][9] = {
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm02, Em28_dm02, 0, Em28_dm02, Em28_dm02, 0, Em28_dm02, Em28_dm02, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm02, Em28_dm02, 0, Em28_dm02, Em28_dm02, 0, Em28_dm02, Em28_dm02, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
  {Em28_dm02, Em28_dm02, 0, Em28_dm02, Em28_dm02, 0, Em28_dm02, Em28_dm02, 0},
  {Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0, Em28_dm01, Em28_dm01, 0},
};

static uchar Em28_Dm_cnt[18][2] = {
  {2, 3}, {2, 1}, {2, 1}, {2, 1}, {10, 3}, {15, 3}, {4, 2}, {6, 2}, {16, 0},
  {16, 0}, {20, 0}, {6, 0}, {2, 1}, {16, 0}, {1, 0}, {4, 0}, {20, 0}, {2, 0},
};

void Em128(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  ENEMY_WORK **ppEm;
  ENEMY_WORK *pE;
  short Rot;
  short Sa;

  Root_ck(pEm, (VECTOR *)&PL->Pos_x, 0, 0);
  if (G.Stop_flg & STOP_ENEMY) {
    return;
  }
  if (pEm->Damage_cnt & DAMAGE_TIMER_MASK) {
    pEm->Damage_cnt--;
  }
  if (EM28_FP(pEm)->Dm_cnt & 0x7f) {
    EM28_FP(pEm)->Dm_cnt--;
  }
  Em28_routine_0[pEm->Routine_0](pEm, (ulong)pEm->pKan_t_ptr, (ulong)pEm->pSeq_t_ptr);
  if (EM28_FP(pEm)->Ko_timer) {
    EM28_FP(pEm)->Ko_timer--;
  }
  if (EM28_FP(pEm)->At_timer) {
    EM28_FP(pEm)->At_timer--;
  }
  if (EM28_FP(pEm)->Fire_c) {
    EM28_FP(pEm)->Fire_c--;
  }
  if (Get_le32(pEm->pNow_seq) & 0x8000000) {
    Em28_me_tate_d = 3 - Rnd() % 6;
    Em28_me_yoko_d = 15 - Rnd() % 30;
  }
  Em28_core_me_mv(pEm, &pEm->pSin_parts_ptr[1]);
  if (EM28_FP(pEm)->Etc_flg & EM28_ETC_BREATHE) {
    pP_ptr = &pEm->pSin_parts_ptr[1];
    Sa = SA_RATE(pP_ptr, 0);
    SA_RATE(pP_ptr, 0) -= Em28_iki[EM28_FP(pEm)->Iki_timer] * 5;
    EM28_FP(pEm)->Iki_timer++;
    EM28_FP(pEm)->Iki_timer &= 0x3f;
    Sa_parts_allmv(pEm, pP_ptr);
    Sa_parts_offset_allmv(pEm, pP_ptr);
    SA_RATE(pP_ptr, 0) = Sa;
  }
  Em28_mgdm(pEm);
  Em28_ude(pEm, &pEm->pSin_parts_ptr[9]);
  pEm->pEnemy_ptr = PL;
  if (!(EM28_FP(pEm)->Etc_flg & EM28_ETC_DYING)) {
    Rot_neck_em_n(pEm, pEm->Cdir_y, &Rot);
    Rot &= 0xfff;
    if (Rot > 0x800) {
      Rot -= 0xfff;
    }
    Rot /= 3;
    pP_ptr = &pEm->pSin_parts_ptr[2];
    pP_ptr->Cdir_y += Rot;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
    pP_ptr->Cdir_y -= Rot;
    pP_ptr++;
    pP_ptr->Cdir_y += Rot;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
    pP_ptr->Cdir_y -= Rot;
    pP_ptr++;
    pP_ptr->Cdir_y += Rot;
    RotMatrix((SVECTOR *)&pP_ptr->Cdir_x, (MATRIX *)pP_ptr->M);
    pP_ptr->Cdir_y -= Rot;
  }
  Em_seq_sound(pEm);
  Oba_set_ofs(pEm, (VECTOR *)&pEm->Pos_x);
  pP_ptr = &pEm->pSin_parts_ptr[3];
  pEm->Atd[1].X = pP_ptr->Workm.t[0];
  pEm->Atd[1].Z = pP_ptr->Workm.t[2];
  pP_ptr = &pEm->pSin_parts_ptr[18];
  pEm->Atd[2].X = pP_ptr->Workm.t[0];
  pEm->Atd[2].Z = pP_ptr->Workm.t[2];
  pEm->At_em_no = 0xff;
  for (ppEm = G.pEnemy; ppEm != G.ppEnemy_end; ppEm++) {
    pE = *ppEm;
    if (pEm != pE && pE->Be_flg & BE_ACTIVE) {
      Oba_ck_hit(pE, pEm);
    }
  }
  Sca_ck_em(pEm, 0x400);
}

static void Em28_after(ENEMY_WORK *pEm) {
  Kg_Jh_move(pEm);
}

static void Em28_Init(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;

  SET_ROUTINE(pEm, 1, 0, 0, 0);
  pEm->Damage_flg = 0;
  pEm->Sce_flg = 0;
  pEm->Down_cnt = 0;
  pEm->Damage_cnt = 0;
  if (G.System_flg & SYS_US) {
    pEm->Life = 600;
    if (G.System_flg & SYS_EASY) {
      pEm->Life = 450;
    }
  } else {
    pEm->Life = 600;
    if (G.System_flg & SYS_EASY) {
      pEm->Life = 400;
    }
  }
  if (Hard_flg) {
    pEm->Life = 1000;
  }
  pEm->D_life_u = -126;
  pEm->D_life_c = -126;
  pEm->D_life_d = -126;
  pEm->Be_flg |= BE_BLOOD(1);
  pP_ptr = &pEm->pSin_parts_ptr[4];
  pEm->Neck_flg = 0;
  pEm->Neck_no = 4;
  NECK_FP(pP_ptr)->N_rot_y = 0;
  NECK_FP(pP_ptr)->N_rot_z = 0;
  NECK_FP(pP_ptr)->Add_dir_y = 32;
  NECK_FP(pP_ptr)->Add_dir_z = 32;
  NECK_FP(pP_ptr)->L_rot_y = 812;
  NECK_FP(pP_ptr)->L_rot_z = 312;
  EM28_FP(pEm)->Ko_timer = 10;
  EM28_FP(pEm)->Re_timer = 0;
  EM28_FP(pEm)->Kudure_t = (Rnd() >> 1) + 120;
  EM28_FP(pEm)->At_timer = 0;
  EM28_FP(pEm)->Etc_flg = 0;
  EM28_FP(pEm)->Ude_life = 6;
  EM28_FP(pEm)->Iki_timer = 0;
  EM28_FP(pEm)->Dm_cnt = 0;
  EM28_FP(pEm)->Mg_rout0 = 0;
  EM28_FP(pEm)->Fire_c = 0;
  Em28_me_tate = 0;
  Em28_me_yoko = 0;
  Em28_me_tate_mv = 0;
  Em28_me_yoko_mv = 0;
  Em28_me_tate_a = 0;
  Em28_me_yoko_a = 0;
  Em28_me_tate_d = 0;
  Em28_me_yoko_d = 0;
  pEm->nOba = 3;
  pEm->Atd[0].Ofs_x = 0;
  pEm->Atd[0].Ofs_y = -1500;
  pEm->Atd[0].Ofs_z = 0;
  pEm->Atd[0].At_w = 1300;
  pEm->Atd[0].At_h = 1500;
  pEm->Atd[0].At_d = 1300;
  pEm->Atd[0].W = 1300;
  pEm->Atd[0].D = 1300;
  pEm->Atd[1].At_w = 800;
  pEm->Atd[1].At_h = 1500;
  pEm->Atd[1].At_d = 800;
  pEm->Atd[1].W = 800;
  pEm->Atd[1].D = 800;
  pEm->Atd[1].Ofs_x = 0;
  pEm->Atd[1].Ofs_y = -1500;
  pEm->Atd[1].Ofs_z = 0;
  pEm->Atd[2].At_w = 800;
  pEm->Atd[2].At_h = 1500;
  pEm->Atd[2].At_d = 800;
  pEm->Atd[2].W = 800;
  pEm->Atd[2].D = 800;
  pEm->Atd[2].Ofs_x = 0;
  pEm->Atd[2].Ofs_y = -1500;
  pEm->Atd[2].Ofs_z = 0;
  pEm->Eff_at_r = 800;
  pEm->Be_flg |= BE_JTG_MID | BE_JTG_LOW;
  SET_MOTION(pEm, 1, 0, 0, 0);
  (uchar)Joint_move(pEm, Kan, Seq, 0x100);
  Kage_work_set((ulong *)&pEm->pKage_work, 0, 0x5140514, 0, (VECTOR *)&pEm->Pos_x);
  G.pPldamage_Em[pEm->Id - 16] = (void *)Pldamege_Em128;
  G.pPldie_Em[pEm->Id - 16] = (void *)Pldie_Em128;
  pEm->Be_flg |= BE_NO_PUSH;
  pP_ptr = &pEm->pSin_parts_ptr[9];
  pP_ptr->Be_flg &= ~PARTS_DETACH;
  pP_ptr->Be_flg &= ~PARTS_WSCALE;
  pP_ptr->Poly_rgb = 0x808080;
  pP_ptr->Size_x = 0x1000;
  pP_ptr->Size_y = 0x1000;
  pP_ptr->Size_z = 0x1000;
  pP_ptr++;
  pP_ptr->Be_flg &= ~PARTS_NOROT;
  pP_ptr->Be_flg &= ~PARTS_WSCALE;
  pP_ptr->Poly_rgb = 0x808080;
  pP_ptr->Size_x = 0x1000;
  pP_ptr->Size_y = 0x1000;
  pP_ptr->Size_z = 0x1000;
  pP_ptr++;
  pP_ptr->Be_flg &= ~PARTS_NOROT;
  pP_ptr->Be_flg &= ~PARTS_WSCALE;
  pP_ptr->Poly_rgb = 0x808080;
  pP_ptr->Size_x = 0x1000;
  pP_ptr->Size_y = 0x1000;
  pP_ptr->Size_z = 0x1000;
  pP_ptr++;
  pP_ptr->Be_flg &= ~PARTS_NOROT;
  pP_ptr->Be_flg &= ~PARTS_WSCALE;
  pP_ptr->Poly_rgb = 0x808080;
  pP_ptr->Size_x = 0x1000;
  pP_ptr->Size_y = 0x1000;
  pP_ptr->Size_z = 0x1000;
  pEm->pSin_parts_ptr[2].Be_flg |= PARTS_HIDE;
  G.pFree_work = (uchar *)Kg_Jh_init(pEm, (ulong)G.pFree_work);
  pEm->pTafter_func = Em28_after;
  if ((pEm->Type & 0xfff) == 1) {
    pEm->Routine_1 = 1;
    pEm->Type = 0;
    EM28_FP(pEm)->Etc_flg |= EM28_ETC_BREATHE;
  } else {
    pEm->Type |= TYPE_SCE;
    pP_ptr = &pEm->pSin_parts_ptr[1];
    SA_RATE(pP_ptr, 0) = 0x1000;
    SA_RATE(pP_ptr, 1) = 0;
    Sa_parts_allmv(pEm, pP_ptr);
    Sa_parts_offset_allmv(pEm, pP_ptr);
    SET_MOTION(pEm, 12, 0, 0, 0);
    (uchar)Joint_move(pEm, Kan, Seq, 0x10100);
    pEm->Routine_1 = 8;
    pP_ptr = &pEm->pSin_parts_ptr[2];
    pP_ptr->Be_flg |= PARTS_SCALE;
    pP_ptr->Size_x = 0;
    pP_ptr->Size_y = 0x1000;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[3];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0;
    pP_ptr->Size_y = 0x1000;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[4];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0;
    pP_ptr->Size_y = 0x1000;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[9];
    pP_ptr->Be_flg |= PARTS_SCALE;
    pP_ptr->Size_x = 0x1000;
    pP_ptr->Size_y = 0;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[10];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x1000;
    pP_ptr->Size_y = 0;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[11];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x1000;
    pP_ptr->Size_y = 0;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[12];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x1000;
    pP_ptr->Size_y = 0;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[13];
    pP_ptr->Be_flg |= PARTS_SCALE;
    pP_ptr->Size_x = 0x1000;
    pP_ptr->Size_y = 0;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[14];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x1000;
    pP_ptr->Size_y = 0;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[15];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x1000;
    pP_ptr->Size_y = 0;
    pP_ptr->Size_z = 0x1000;
    pP_ptr = &pEm->pSin_parts_ptr[16];
    pP_ptr->Be_flg |= PARTS_SCALE;
    pP_ptr->Size_x = 0x400;
    pP_ptr->Size_y = 0xc00;
    pP_ptr->Size_z = 0x400;
    pP_ptr = &pEm->pSin_parts_ptr[17];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x400;
    pP_ptr->Size_y = 0xc00;
    pP_ptr->Size_z = 0x400;
    pP_ptr = &pEm->pSin_parts_ptr[18];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x800;
    pP_ptr->Size_y = 0xc00;
    pP_ptr->Size_z = 0x800;
    pP_ptr = &pEm->pSin_parts_ptr[19];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x800;
    pP_ptr->Size_y = 0xc00;
    pP_ptr->Size_z = 0x800;
    pP_ptr = &pEm->pSin_parts_ptr[20];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x800;
    pP_ptr->Size_y = 0xc00;
    pP_ptr->Size_z = 0x800;
    pP_ptr = &pEm->pSin_parts_ptr[21];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x800;
    pP_ptr->Size_y = 0xc00;
    pP_ptr->Size_z = 0x800;
    pP_ptr = &pEm->pSin_parts_ptr[22];
    pP_ptr->Be_flg |= PARTS_OYA_SCALE | PARTS_SCALE;
    pP_ptr->Size_x = 0x800;
    pP_ptr->Size_y = 0xc00;
    pP_ptr->Size_z = 0x800;
    pEm->Neck_flg |= NECK_NO_YAW;
  }
}

static void Em28_Move(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em28_Move_type[pEm->Type & 0x3f](pEm, Kan, Seq);
}

static void Em28_Move_type00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em28_mv_br_type00[pEm->Routine_1](pEm);
  Em28_mv_type00[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em28_Move_type01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em28_mv_br_type01[pEm->Routine_1](pEm);
  Em28_mv_type01[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em28_mv00_br(ENEMY_WORK *pEm) {
  short ck;
  short Dir1;
  ulong LL;

  LL = pEm->L_pl;
  ck = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1024);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 800);
  SET_ROUTINE(pEm, 1, 1, 0, 0);
}

static void Em28_mv00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 0, Rnd() & 0x1f, 63, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
    case 1:
      (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      break;
  }
}

static void Em28_mv01_br(ENEMY_WORK *pEm) {
  short Dir1;
  ulong LL;
  SVECTOR Sv;
  VECTOR V;
  MATRIX M;
  short ck;
  short ck2;

  LL = pEm->L_pl;
  ck = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1224);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 824);
  ck2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1024);
  if (ck2) {
    EM28_FP(pEm)->Re_timer++;
  }
  if (EM28_FP(pEm)->Kudure_t) {
    EM28_FP(pEm)->Kudure_t--;
  }
  if (ck && LL < 6000 && EM28_FP(pEm)->Re_timer > 60) {
    SET_ROUTINE(pEm, 1, 2, 0, 0);
  }
  RotMatrix((SVECTOR *)&pEm->Cdir_x, &M);
  Sv.vx = 2000;
  Sv.vy = 0;
  Sv.vz = 0;
  ApplyMatrix(&M, &Sv, &V);
  V.vx += pEm->Pos_x;
  V.vz += pEm->Pos_z;
  if (G.Enemy_num < 5 && !EM28_FP(pEm)->Ko_timer && !Sca_ck_hit(&V, 400, 1 << (pEm->Ground / -1800), 1024)) {
    SET_ROUTINE(pEm, 1, 6, 0, 0);
  }
  if (!Dir1 && LL < 3500 && !PL->Damage_cnt && !EM28_FP(pEm)->At_timer) {
    SET_ROUTINE(pEm, 1, 3, 0, 0);
  }
  if (!Dir1 && LL < 2000) {
    SET_ROUTINE(pEm, 1, 9, 0, 0);
  }
}

static void Em28_mv01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 63, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
    case 1:
      if (pEm->Spd_x > 15) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
      }
      if (pEm->Spd_x > 10) {
        Goto00(pEm, pEm->Dest_x, pEm->Dest_z, 8);
      }
      Spd_get(pEm, Kan, Seq, 0);
      (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      if (!Hit_ck_point4((VECTOR *)&pEm->Pos_x, G.Cccut)) {
        pEm->Spd_x += 50;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em28_mv02_br(ENEMY_WORK *pEm) {
}

static void Em28_mv02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (EM28_FP(pEm)->Dm_cnt < 3) {
    EM28_FP(pEm)->Dm_cnt |= 0x82;
  }
  if (EM28_FP(pEm)->Ude_life < 2) {
    EM28_FP(pEm)->Ude_life = 1;
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 8, 0, 31, 0);
      pEm->Routine_2 = 1;
      EM28_FP(pEm)->Re_timer = 0;
      pEm->Neck_flg |= NECK_NO_YAW;
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_TURNING;
    case 1:
      Goto00(pEm, PL->Pos_x, PL->Pos_z, -32);
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        pEm->Cdir_y += 2048;
        EM28_FP(pEm)->Kudure_t = (Rnd() >> 1) + 120;
        EM28_FP(pEm)->Dm_cnt &= ~0x80;
        EM28_FP(pEm)->Etc_flg &= ~EM28_ETC_TURNING;
        break;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em28_mv03_br(ENEMY_WORK *pEm) {
}

static void Em28_mv03(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  short Ck;
  PARTS_W *pP2;
  ushort Mc;

  if (EM28_FP(pEm)->Dm_cnt < 3) {
    EM28_FP(pEm)->Dm_cnt |= 0x82;
  }
  if (EM28_FP(pEm)->Ude_life < 2) {
    EM28_FP(pEm)->Ude_life = 1;
  }
  EM28_FP(pEm)->At_timer = 15;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 4, 0, 63, 0);
      pEm->Routine_2 = 1;
      pEm->Timer0 = 0;
      pEm->Timer1 = 0;
      pEm->Neck_flg |= NECK_NO_YAW;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        pEm->Cdir_y += 1024;
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM28_FP(pEm)->Dm_cnt &= ~0x80;
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 16);
        EM28_FP(pEm)->Kudure_t = (Rnd() >> 1) + 120;
      }
      Add_speedXZ(pEm, 0);
      if (pEm->Move_cnt > 5 && pEm->Move_cnt < 30) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 8);
        if (pEm->L_pl > 4500 || Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1224)) {
          SET_ROUTINE(pEm, 1, 1, 0, 0);
          EM28_FP(pEm)->Dm_cnt &= ~0x80;
          EM28_FP(pEm)->At_timer = 15;
        }
      }
      pEm->Cdir_y += 512;
      Goto00(pEm, PL->Pos_x, PL->Pos_z, 4);
      pEm->Cdir_y -= 512;
      Mc = pEm->Move_cnt - 54;
      if (Mc < 22) {
        pEm->Cdir_y += 512;
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 32);
        pEm->Cdir_y -= 512;
      }
      if (Mc < 22 && pEm->Timer0 == 0) {
        pP_ptr = &pEm->pSin_parts_ptr[12];
        pP2 = &pEm->pSin_parts_ptr[10];
        if ((L_pos_ckXZ((VECTOR *)pP_ptr->Workm.t, (VECTOR *)&PL->Pos_x, 800) ||
             L_pos_ckXZ((VECTOR *)pP2->Workm.t, (VECTOR *)&PL->Pos_x, 1000)) &&
            !PL->Damage_cnt) {
          if (Hard_flg) {
            if (Pl_life_down(45, 0) == 2) {
              SET_ROUTINE(PL, 3, 0, 0, 0);
            } else {
              SET_ROUTINE(PL, 5, 0, 0, 0);
              Ck = Direction_ck(PL->Pos_x, PL->Pos_z, pEm->Pos_x, pEm->Pos_z) - 1024;
              if ((Ck - PL->Cdir_y + 1024 & 0xfff) < 2048) {
                PL->Routine_1++;
              }
            }
          } else {
            if (Pl_life_down(30, 0) == 2) {
              SET_ROUTINE(PL, 3, 0, 0, 0);
            } else {
              SET_ROUTINE(PL, 5, 0, 0, 0);
              Ck = Direction_ck(PL->Pos_x, PL->Pos_z, pEm->Pos_x, pEm->Pos_z) - 1024;
              if ((Ck - PL->Cdir_y + 1024 & 0xfff) < 2048) {
                PL->Routine_1++;
              }
            }
          }
          PL->Damage_cnt |= DAMAGE_LOCK;
          PL->pEnemy_ptr = pEm;
          PL->pSub1_kan_t_ptr = pEm->pSub1_kan_t_ptr;
          PL->pSub1_seq_t_ptr = pEm->pSub1_seq_t_ptr;
          pEm->Timer0 = 1;
          pEm->Timer1 = 4;
          Rumble_pulse(3, 0);
          Rumble_set(10, 200, 0);
          Snd_se_enem(6, pEm);
        }
      }
      if (pEm->Timer0 && pEm->Timer1) {
        pEm->Timer1--;
        pP_ptr = &pEm->pSin_parts_ptr[12];
        Esp_call(ESP_BIT(ESP_BLOOD, 0x1, pEm->Timer1 * 200 + 2072), 0, &pP_ptr->Workm, 0);
      }
      break;
    case 2:
      EM28_FP(pEm)->At_timer = 30;
      break;
  }
}

static void Em28_mv04_br(ENEMY_WORK *pEm) {
}

static void Em28_mv04(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 63, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg |= NECK_NO_YAW;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        SET_ROUTINE(pEm, 1, 5, 0, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em28_mv05_br(ENEMY_WORK *pEm) {
}

static void Em28_mv05(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 3, 0, 63, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em28_mv06_br(ENEMY_WORK *pEm) {
}

static void Em28_mv06(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pKo;
  SVECTOR Sv;
  PARTS_W *pP;

  if (EM28_FP(pEm)->Dm_cnt < 3) {
    EM28_FP(pEm)->Dm_cnt |= 0x82;
  }
  if (EM28_FP(pEm)->Ude_life < 2) {
    EM28_FP(pEm)->Ude_life = 1;
  }
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 5, 0, 63, 0);
      pEm->Routine_2 = 1;
      if (!(EM28_FP(pEm)->Etc_flg & EM28_ETC_ENEMY3_REMOVED)) {
        G.pEnemy[3]->Be_flg = 0;
        EM28_FP(pEm)->Etc_flg |= EM28_ETC_ENEMY3_REMOVED;
        G.Enemy_num--;
      }
      pKo = Set_enemy_work(39);
      pP = &pEm->pSin_parts_ptr[4];
      pKo->Pos_x = pP->Workm.t[0];
      pKo->Pos_y = pEm->Pos_y;
      pKo->Pos_z = pP->Workm.t[2];
      pKo->Cdir_y = pEm->Cdir_y + 128 - Rnd();
      pKo->Type = 2;
      pEm->Timer0 = 120;
      pEm->Neck_flg |= NECK_NO_YAW;
    case 1:
      if (pEm->Timer0 == 100 && G.Enemy_num < 5) {
        pKo = Set_enemy_work(39);
        pP = &pEm->pSin_parts_ptr[4];
        pKo->Pos_x = pP->Workm.t[0];
        pKo->Pos_y = pEm->Pos_y;
        pKo->Pos_z = pP->Workm.t[2];
        pKo->Cdir_y = pEm->Cdir_y + 2176 - Rnd();
        pKo->Type = 2;
      }
      if (pEm->Timer0 == 90 && G.Enemy_num < 5 && (Rnd() & 1)) {
        pKo = Set_enemy_work(39);
        pP = &pEm->pSin_parts_ptr[4];
        pKo->Pos_x = pP->Workm.t[0];
        pKo->Pos_y = pEm->Pos_y;
        pKo->Pos_z = pP->Workm.t[2];
        pKo->Cdir_y = pEm->Cdir_y + 1152 - Rnd();
        pKo->Type = 2;
      }
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        pEm->Hokan_flg = 63;
        Em28_me_tate_d = 3 - Rnd() % 6;
        Em28_me_yoko_d = 15 - Rnd() % 30;
      }
      if (pEm->Timer0 < 60 && !(pEm->Timer0 & 0xf)) {
        pP = &pEm->pSin_parts_ptr[4];
        Sv.vx = 128 - Rnd();
        Sv.vy = 0;
        Sv.vz = 128 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, 0x15, 0x1000), (short)pEm->Cdir_y, &pP->Workm, &Sv);
      }
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM28_FP(pEm)->Dm_cnt &= ~0x80;
        EM28_FP(pEm)->Ko_timer = Rnd() + 300;
        if (G.Enemy_num < 4) {
          EM28_FP(pEm)->Ko_timer >>= 1;
        }
        if (pEm->L_pl < 4000 && !PL->Damage_cnt) {
          SET_ROUTINE(pEm, 1, 3, 0, 0);
        }
      }
      break;
    case 2:
      break;
  }
}

static void Em28_mv07_br(ENEMY_WORK *pEm) {
}

static void Em28_mv07(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 10, 0, 63, 0);
      pEm->Routine_2 = 1;
      EM28_FP(pEm)->Kudure_t = (Rnd() >> 1) + 120;
      pEm->Neck_flg &= ~NECK_NO_YAW;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Em28_mv08_br(ENEMY_WORK *pEm) {
}

static void Em28_mv08(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;

  short Em28_mv08_hen[32] = {5,  14,  26,  37,  44,  48,  50,  48,  45,  40,  33,  26,  19,  14,  7,   0,
                             -5, -10, -15, -19, -23, -26, -28, -30, -29, -27, -23, -19, -16, -11, -6, -1};

  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 12, 0, 7, 0);
      pEm->Timer0 = 0;
      pEm->Timer1 = 1;
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Size_x = 512;
      pEm->Timer3 = (Rnd() & 7) + 7;
      pEm->Timer2 = 5;
      pP_ptr = &pEm->pSin_parts_ptr[13];
      pP_ptr[0].Be_flg |= PARTS_HIDE;
      pP_ptr[1].Be_flg |= PARTS_HIDE;
      pP_ptr[2].Be_flg |= PARTS_HIDE;
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Be_flg |= PARTS_HIDE;
      if (pEm->Sce_free0 & 1) {
        pEm->Routine_2 = 1;
      }
      pP_ptr = &pEm->pSin_parts_ptr[2];
      pP_ptr->Poly_rgb = 0x608060;
      pP_ptr = &pEm->pSin_parts_ptr[4];
      pP_ptr->Poly_rgb = 0x608060;
      pP_ptr = &pEm->pSin_parts_ptr[9];
      pP_ptr[0].Poly_rgb = 0x608060;
      pP_ptr[1].Poly_rgb = 0x608060;
      pP_ptr[2].Poly_rgb = 0x608060;
      pP_ptr[3].Poly_rgb = 0x608060;
      pP_ptr = &pEm->pSin_parts_ptr[13];
      pP_ptr[0].Poly_rgb = 0x608060;
      pP_ptr[1].Poly_rgb = 0x608060;
      pP_ptr[2].Poly_rgb = 0x608060;
      pP_ptr = &pEm->pSin_parts_ptr[16];
      pP_ptr[0].Poly_rgb = 0x608060;
      pP_ptr[1].Poly_rgb = 0x608060;
      break;
    case 1:
      if (pEm->Timer3-- == 0) {
        pEm->Routine_2 = 2;
        Snd_se_enem(8, pEm);
        Em28_me_tate_d = 3 - Rnd() % 6;
        Em28_me_yoko_d = 15 - Rnd() % 30;
      }
      break;
    case 2:
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        pEm->Routine_2 = 1;
        pEm->Timer3 = (Rnd() & 7) + 7;
        if (pEm->Timer2-- == 0) {
          pEm->Routine_2 = 3;
          pEm->Timer3 = 120;
          pEm->Timer2 = 0;
          Em28_me_tate_d = 0;
          Em28_me_yoko_d = 0;
          Snd_se_enem(9, pEm);
        }
      }
      break;
    case 3:
      pEm->Timer0++;
      pEm->Hokan_flg = 48;
      (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      if (pEm->Timer3-- == 0) {
        pEm->Routine_2 = 4;
        SET_MOTION(pEm, 13, 0, 63, 0);
      }
      break;
    case 4:
      pEm->Timer0++;
      pEm->Routine_2 += (uchar)Joint_move(pEm, Kan, Seq, 0x40);
      if (pEm->Timer0 & 0x10) {
        Em28_me_tate_d = 3 - Rnd() % 6;
        Em28_me_yoko_d = 15 - Rnd() % 30;
      }
      break;
    case 5:
      pP_ptr = &pEm->pSin_parts_ptr[1];
      SA_RATE(pP_ptr, 0) = 0;
      SET_ROUTINE(pEm, 1, 1, 0, 0);
      pEm->Type &= ~TYPE_SCE;
      pP_ptr = &pEm->pSin_parts_ptr[16];
      pP_ptr[0].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[1].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[2].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[3].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[4].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[5].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[6].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      Em28_me_tate_d = 0;
      Em28_me_yoko_d = 0;
  }
  pEm->Timer1 *= -1;
  if (pEm->Timer0 > 1 && pEm->Timer0 < 15) {
    pP_ptr = &pEm->pSin_parts_ptr[1];
    Sv.vx = 1012 - Rnd() * 4;
    Sv.vy = -200;
    Sv.vz = 512 - Rnd() * 4;
    Esp_call(ESP_BIT(ESP_BLOOD, 0x8, Rnd() * 8 + 0x17d0), Rnd() << 4, &pP_ptr->Workm, &Sv);
    Sv.vx = 1012 - Rnd() * 4;
    Sv.vy = -200;
    Sv.vz = 512 - Rnd() * 4;
    Esp_call(ESP_BIT(ESP_BLOOD, 0x10, Rnd() * 8 + 0x17d0), Rnd() << 4, &pP_ptr->Workm, &Sv);
  }
  if (pEm->Timer0 > 1 && !(EM28_FP(pEm)->Etc_flg & EM28_ETC_CORE_FORMED)) {
    pP_ptr = &pEm->pSin_parts_ptr[1];
    SA_RATE(pP_ptr, 0) -= Em28_mv08_hen[pEm->Timer2] * 3;
    pEm->Timer2++;
    pEm->Timer2 &= 0x1f;
    if (SA_RATE(pP_ptr, 0) < 0) {
      SA_RATE(pP_ptr, 0) = 0;
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_BREATHE | EM28_ETC_CORE_FORMED;
    }
    Sa_parts_allmv(pEm, pP_ptr);
    Sa_parts_offset_allmv(pEm, pP_ptr);
    if (!(pEm->Timer2 & 1)) {
      Sv.vx = 1012 - Rnd() * 4;
      Sv.vy = -200;
      Sv.vz = 512 - Rnd() * 4;
      Esp_call(Rnd() * 8 + 0xc18 | (Rnd() & 1) * 8 + 8 << 16, Rnd() << 4, &pP_ptr->Workm, &Sv);
    }
  }
  if (pEm->Timer0 > 230) {
    pP_ptr = &pEm->pSin_parts_ptr[4];
    if (pP_ptr->Size_x < 0x1000) {
      pP_ptr->Size_x += (pEm->Timer0 & 1) * 100 - 10;
      if (pEm->Timer2 < 5) {
        Sv.vx = 64 - (Rnd() & 0x7f);
        Sv.vy = 64 - (Rnd() & 0x7f);
        Sv.vz = 64 - (Rnd() & 0x7f);
      }
      pP_ptr = &pEm->pSin_parts_ptr[2];
      if ((pP_ptr->Poly_rgb & 0xff) != 128) {
        pP_ptr->Poly_rgb += 0x10001;
        pP_ptr = &pEm->pSin_parts_ptr[4];
        pP_ptr->Poly_rgb += 0x10001;
      }
    } else {
      pP_ptr->Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
    }
  }
  if (pEm->Timer0 > 160) {
    pP_ptr = &pEm->pSin_parts_ptr[2];
    pP_ptr[2].Be_flg &= ~PARTS_HIDE;
    if (pP_ptr->Size_x < 0x1000) {
      pP_ptr->Size_x += 10 + (pEm->Timer0 & 1) * 70;
      pP_ptr[1].Size_x += 10 + (pEm->Timer0 & 1) * 70;
      Sv.vx = 64 - (Rnd() & 0x7f);
      Sv.vy = 64;
      Sv.vz = 64 - (Rnd() & 0x7f);
      Esp_call(ESP_BIT(ESP_BLOOD, 0x8, Rnd() * 4 + 0x1000), Rnd() << 4, &pP_ptr->Workm, &Sv);
      Sv.vy = -64;
      Esp_call(Rnd() * 4 + 0xc18 | (Rnd() & 1) * 8 + 8 << 16, Rnd() << 4, &pP_ptr->Workm, &Sv);
    } else {
      pP_ptr->Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[1].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      if (!(pEm->Timer0 & 7)) {
        Sv.vx = 64 - (Rnd() & 0x7f);
        Sv.vy = 64 - (Rnd() & 0x7f);
        Sv.vz = 64 - (Rnd() & 0x7f);
        Esp_call(Rnd() * 4 + 0xc18 | (Rnd() & 1) * 8 + 8 << 16, Rnd() << 4, &pP_ptr->Workm, &Sv);
      }
    }
  }
  if (pEm->Timer0 > 100) {
    pP_ptr = &pEm->pSin_parts_ptr[9];
    if (pP_ptr->Size_y < 0x1000) {
      pP_ptr[0].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[1].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[2].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[3].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
    } else {
      pP_ptr[0].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[1].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[2].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[3].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      if ((pP_ptr->Poly_rgb & 0xff) != 128) {
        pP_ptr[0].Poly_rgb += 0x10001;
        pP_ptr[1].Poly_rgb += 0x10001;
        pP_ptr[2].Poly_rgb += 0x10001;
        pP_ptr[3].Poly_rgb += 0x10001;
      }
    }
    if (pEm->Timer2 < 15 || !(pEm->Timer0 & 7)) {
      Sv.vx = 64 - (Rnd() & 0x7f);
      Sv.vy = 64 - (Rnd() & 0x7f);
      Sv.vz = 64 - (Rnd() & 0x7f);
      Esp_call(ESP_BIT(ESP_BLOOD, 0x8, Rnd() * 8 + 0x830), Rnd() << 4, &pP_ptr->Workm, &Sv);
    }
  }
  if (pEm->Timer0 > 60) {
    pP_ptr = &pEm->pSin_parts_ptr[13];
    pP_ptr->Be_flg &= ~PARTS_HIDE;
    pP_ptr[1].Be_flg &= ~PARTS_HIDE;
    pP_ptr[2].Be_flg &= ~PARTS_HIDE;
    if (pP_ptr->Size_y < 0x1000) {
      pP_ptr->Size_y += 20 + (pEm->Timer0 & 1) * 80;
      pP_ptr[1].Size_y += 20 + (pEm->Timer0 & 1) * 80;
      pP_ptr[2].Size_y += 20 + (pEm->Timer0 & 1) * 80;
      if (pEm->Timer0 & 1) {
        Sv.vx = 64 - (Rnd() & 0x7f);
        Sv.vy = 64 - (Rnd() & 0x7f);
        Sv.vz = 64 - (Rnd() & 0x7f);
      }
    } else {
      pP_ptr->Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[1].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[2].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      if ((pP_ptr->Poly_rgb & 0xff) != 128) {
        pP_ptr->Poly_rgb += 0x10001;
        pP_ptr[1].Poly_rgb += 0x10001;
        pP_ptr[2].Poly_rgb += 0x10001;
      }
    }
    if (pEm->Timer2 < 15) {
      Sv.vx = 64 - (Rnd() & 0x7f);
      Sv.vy = 64 - (Rnd() & 0x7f);
      Sv.vz = 64 - (Rnd() & 0x7f);
    }
  }
  if (pEm->Timer0 > 1) {
    pP_ptr = &pEm->pSin_parts_ptr[16];
    if (pP_ptr->Size_y < 0x1000 && !(EM28_FP(pEm)->Etc_flg & EM28_ETC_P16_GROWN_Y)) {
      pP_ptr[0].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[1].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      Sv.vx = 64 - (Rnd() & 0x7f);
      Sv.vy = 64 - (Rnd() & 0x7f);
      Sv.vz = 64 - (Rnd() & 0x7f);
      Esp_call(Rnd() * 8 + 0xc18 | (Rnd() & 1) * 8 + 8 << 16, Rnd() << 4, &pP_ptr->Workm, &Sv);
    } else {
      pP_ptr[0].Size_y = 0x1000;
      pP_ptr[1].Size_y = 0x1000;
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_P16_GROWN_Y;
      if (pEm->Timer0 > 200 && (pP_ptr->Poly_rgb & 0xff) != 128) {
        pP_ptr[0].Poly_rgb += 0x10001;
        pP_ptr[1].Poly_rgb += 0x10001;
      }
    }
    if (pEm->Timer2 < 15 || !(pEm->Timer0 & 7)) {
      Sv.vx = 64 - (Rnd() & 0x7f);
      Sv.vy = 64 - (Rnd() & 0x7f);
      Sv.vz = 64 - (Rnd() & 0x7f);
    }
    if (pP_ptr->Size_x < 0x1000 && !(EM28_FP(pEm)->Etc_flg & EM28_ETC_P16_GROWN_XZ)) {
      pP_ptr[0].Size_x += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[1].Size_x += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[0].Size_z += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[1].Size_z += Em28_mv08_hen[pEm->Timer2] * 3;
    } else {
      pP_ptr[0].Size_x = 0x1000;
      pP_ptr[1].Size_x = 0x1000;
      pP_ptr[0].Size_z = 0x1000;
      pP_ptr[1].Size_z = 0x1000;
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_P16_GROWN_XZ;
      pP_ptr[0].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[1].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
    }
  }
  if (pEm->Timer0 > 1) {
    pP_ptr = &pEm->pSin_parts_ptr[18];
    if (pP_ptr->Size_y < 0x1000 && !(EM28_FP(pEm)->Etc_flg & EM28_ETC_P18_GROWN_Y)) {
      pP_ptr[0].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[1].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[2].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[3].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      pP_ptr[4].Size_y += Em28_mv08_hen[pEm->Timer2] * 3;
      Sv.vx = 64 - (Rnd() & 0x7f);
      Sv.vy = 64 - (Rnd() & 0x7f);
      Sv.vz = 64 - (Rnd() & 0x7f);
    } else {
      pP_ptr[0].Size_y = 0x1000;
      pP_ptr[1].Size_y = 0x1000;
      pP_ptr[2].Size_y = 0x1000;
      pP_ptr[3].Size_y = 0x1000;
      pP_ptr[4].Size_y = 0x1000;
      pP_ptr[0].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[1].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[2].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[3].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[4].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_P18_GROWN_Y;
    }
    if (pEm->Timer2 < 15 || !(pEm->Timer0 & 7)) {
      Sv.vx = 64 - (Rnd() & 0x7f);
      Sv.vy = 64 - (Rnd() & 0x7f);
      Sv.vz = 64 - (Rnd() & 0x7f);
    }
    if (pP_ptr->Size_x < 0x1000 && !(EM28_FP(pEm)->Etc_flg & EM28_ETC_P18_GROWN_XZ)) {
      pP_ptr[0].Size_x += 10 + (pEm->Timer0 & 1) * 20;
      pP_ptr[1].Size_x += 10 + (pEm->Timer0 & 1) * 10;
      pP_ptr[2].Size_x += 10 + (pEm->Timer0 & 1) * 10;
      pP_ptr[3].Size_x += 10 + (pEm->Timer0 & 1) * 10;
      pP_ptr[4].Size_x += 10 + (pEm->Timer0 & 1) * 10;
      pP_ptr[0].Size_z += 10 + (pEm->Timer0 & 1) * 20;
      pP_ptr[1].Size_z += 10 + (pEm->Timer0 & 1) * 10;
      pP_ptr[2].Size_z += 10 + (pEm->Timer0 & 1) * 10;
      pP_ptr[3].Size_z += 10 + (pEm->Timer0 & 1) * 10;
      pP_ptr[4].Size_z += 10 + (pEm->Timer0 & 1) * 10;
    } else {
      pP_ptr[0].Size_x = 0x1000;
      pP_ptr[1].Size_x = 0x1000;
      pP_ptr[2].Size_x = 0x1000;
      pP_ptr[3].Size_x = 0x1000;
      pP_ptr[4].Size_x = 0x1000;
      pP_ptr[0].Size_z = 0x1000;
      pP_ptr[1].Size_z = 0x1000;
      pP_ptr[2].Size_z = 0x1000;
      pP_ptr[3].Size_z = 0x1000;
      pP_ptr[4].Size_z = 0x1000;
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_P18_GROWN_XZ;
      pP_ptr[0].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[1].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[2].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[3].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
      pP_ptr[4].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
    }
  }
}

static void Em28_mv09_br(ENEMY_WORK *pEm) {
  short ck;
  short Dir1;
  ulong LL;
  short ck2;

  LL = pEm->L_pl;
  ck = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1524);
  Dir1 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 824);
  ck2 = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 1024);
  if (ck2) {
    EM28_FP(pEm)->Re_timer += 2;
  }
  if (ck && LL < 5000 && EM28_FP(pEm)->Re_timer > 90) {
    SET_ROUTINE(pEm, 1, 2, 0, 0);
  }
  if (!Dir1 && LL < 3500 && !PL->Damage_cnt && !EM28_FP(pEm)->At_timer && pEm->Timer0 < 30) {
    SET_ROUTINE(pEm, 1, 3, 0, 0);
  }
  if (LL > 3500) {
    SET_ROUTINE(pEm, 1, 1, 0, 0);
  }
}

static void Em28_mv09(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 1, 0, 63, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      pEm->Timer0 = (Rnd() & 0x1f) + 130;
      pEm->Spd_x = 10;
      pEm->Spd_z = 0;
    case 1:
      if (pEm->Spd_x > 15) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 4);
      }
      if (pEm->Spd_x > 10) {
        Goto00(pEm, PL->Pos_x, PL->Pos_z, 4);
      }
      (uchar)Joint_move(pEm, Kan, Seq, 0x10040);
      Add_speedXZ(pEm, 2048);
      if (pEm->Timer0-- == 0) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
      }
      break;
  }
}

inline static void Em28_firedm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[16];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

inline static void Em28_ryudm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[16];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

inline static void Em28_bomdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[16];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[13];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 3096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

inline static void Em28_rocketdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 13096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 15960), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[16];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 13096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[10];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 10096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[3];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[9];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 10096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Esp_call(ESP_BIT(ESP_FIRE, 0x4, Rnd() * 4 + 10096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[2];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[13];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  pP_ptr = &pEm->pSin_parts_ptr[9];
  Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
}

static void Em28_spdm(ENEMY_WORK *pEm, uchar Flg) {
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  pP_ptr = &pEm->pSin_parts_ptr[0];
  Sv.vx = 128 - Rnd();
  Sv.vy = -872 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[0];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Sv.vx = 128 - Rnd();
  Sv.vy = -872 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 7096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[1];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 7096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[9];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[5];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  pP_ptr = &pEm->pSin_parts_ptr[3];
  Sv.vx = 128 - Rnd();
  Sv.vy = 128 - Rnd();
  Sv.vz = 128 - Rnd();
  Esp_call(ESP_BIT(ESP_SPARK, 0x0, Rnd() * 8 + 5096), (short)pEm->Cdir_y, &pP_ptr->Workm, &Sv);
  if (Flg) {
    pP_ptr = &pEm->pSin_parts_ptr[2];
    Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
    pP_ptr = &pEm->pSin_parts_ptr[0];
    Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
  }
}

static void Em28_mgdm(ENEMY_WORK *pEm) {
  PARTS_W *pP_ptr;
  SVECTOR Sv0;
  SVECTOR Sv1;
  SVECTOR Sv2;
  MATRIX M;
  short Dir;

  switch (EM28_FP(pEm)->Mg_rout0) {
    case 0:
      break;
    case 1:
      EM28_FP(pEm)->Mg_rout0 = 2;
      EM28_FP(pEm)->Mg_timer0 = 0;
      EM28_FP(pEm)->Mg_dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
    case 2:
      Sv0.vx = 0;
      Sv0.vy = Dir = EM28_FP(pEm)->Mg_dir;
      Sv0.vz = 0;
      RotMatrix(&Sv0, &M);
      Sv0.vx = EM28_FP(pEm)->Mg_timer0 * -200 - 200;
      Sv0.vy = 200;
      ApplyMatrixSV(&M, &Sv0, &Sv1);
      Sv0.vx = -200;
      Sv0.vy = 0;
      Sv0.vz = 0;
      ApplyMatrixSV(&M, &Sv0, &Sv2);
      pP_ptr = pEm->pSin_parts_ptr;
      Sv0.vx = pEm->Pos_x + Sv1.vx;
      Sv0.vy = pP_ptr->Workm.t[1];
      Sv0.vz = pEm->Pos_z + Sv1.vz;
      Esp_call(ESP_BIT(ESP_BLOOD, 0x9, 4224 - EM28_FP(pEm)->Mg_timer0 * 160 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM28_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, 9 - (Rnd() & 1), 4224 - EM28_FP(pEm)->Mg_timer0 * 160 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      if (EM28_FP(pEm)->Mg_timer0 == 1) {
        Esp_call(ESP_BIT(ESP_BLOOD, 0xa, 0x1000), Dir + 2048, &GsIDMATRIX, &Sv0);
      }
      EM28_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + (Sv2.vx << 1);
      Sv0.vz = pEm->Pos_z + Sv1.vz + (Sv2.vz << 1);
      Esp_call(ESP_BIT(ESP_BLOOD, 0x9, 4224 - EM28_FP(pEm)->Mg_timer0 * 160 - Rnd()), (short)Dir, &GsIDMATRIX, &Sv0);
      EM28_FP(pEm)->Mg_timer0++;
      Sv0.vx = pEm->Pos_x + Sv1.vx + Sv2.vx * 3 + 128 - Rnd();
      Sv0.vz = pEm->Pos_z + Sv1.vz + Sv2.vz * 3 + 128 - Rnd();
      Esp_call(ESP_BIT(ESP_BLOOD, 9 - (Rnd() & 1), 4224 - EM28_FP(pEm)->Mg_timer0 * 160 - Rnd()), (short)Dir,
               &GsIDMATRIX, &Sv0);
      if (EM28_FP(pEm)->Mg_timer0++ > 12) {
        EM28_FP(pEm)->Mg_rout0 = 0;
      }
      break;
  }
}

static void Em28_Damage(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  MATRIX M;
  PARTS_W *pP_ptr;
  short Dir;

  if (!pEm->Routine_2) {
    Em28_me_tate_d = 3 - Rnd() % 6;
    Em28_me_yoko_d = 15 - Rnd() % 30;
    if (pEm->Routine_1 != 16) {
      pP_ptr = &pEm->pSin_parts_ptr[1];
      Dir = Direction_ck(pEm->Pos_x, pEm->Pos_z, PL->Pos_x, PL->Pos_z);
      Sv.vx = 0;
      Sv.vy = Dir;
      Sv.vz = 128 - Rnd();
      RotMatrix(&Sv, &M);
      Sv.vx = 800;
      Sv.vy = 0;
      if (!pEm->Damage_no) {
        Sv.vx = 500;
        Sv.vy = 200;
      }
      ApplyMatrixSV(&M, &Sv, &Sv);
      Sv.vx += pP_ptr->Workm.t[0];
      Sv.vy += pP_ptr->Workm.t[1];
      Sv.vz += pP_ptr->Workm.t[2];
      Esp_call(ESP_BIT(ESP_BLOOD, 0x9, Rnd() * 8 + 0x1fa0), (short)Dir, &GsIDMATRIX, &Sv);
      if (Em28_Dm_cnt[pEm->Routine_1 - 1][0] > 3) {
        Sv.vy += 64 - (Rnd() & 0x3f);
        Esp_call(ESP_BIT(ESP_BLOOD, 0x8, Rnd() * 8 + 0x1fa0), (short)Dir, &GsIDMATRIX, &Sv);
      }
      if (!(Rnd() & 3)) {
        Esp_call(ESP_BIT(ESP_BLOOD, 0x10, 0x17d0), (short)Dir, &GsIDMATRIX, &Sv);
        Esp_call(ESP_BIT(ESP_G_BLOOD, 0x8, 0x17d0), Dir + 512 - (Rnd() << 2), &GsIDMATRIX, &Sv);
      }
    }
    if (EM28_FP(pEm)->Ude_life) {
      EM28_FP(pEm)->Ude_life -= Em28_Dm_cnt[pEm->Routine_1 - 1][1];
      if (EM28_FP(pEm)->Ude_life < 1) {
        EM28_FP(pEm)->Ude_life = 1;
      }
      pEm->Cdir_y -= 574;
      Dir = Goto00_ck(pEm, PL->Pos_x, PL->Pos_z, 450);
      pEm->Cdir_y += 574;
      if (!Dir && EM28_FP(pEm)->Ude_life == 1) {
        EM28_FP(pEm)->Ude_life = 0;
      }
    }
    if (pEm->Routine_1 == 9) {
      Em28_bomdm(pEm);
    }
    if (pEm->Routine_1 == 17) {
      Em28_rocketdm(pEm);
    }
    if (pEm->Routine_1 == 10) {
      Em28_firedm(pEm);
    }
    if (pEm->Routine_1 == 11) {
      Em28_ryudm(pEm);
    }
    if (pEm->Routine_1 == 14) {
      Em28_spdm(pEm, 1);
    }
    if (pEm->Routine_1 == 16 && !EM28_FP(pEm)->Fire_c) {
      Em28_firedm(pEm);
      EM28_FP(pEm)->Fire_c = 45;
    }
    if ((pEm->Routine_1 == 5 || pEm->Routine_1 == 6) && !EM28_FP(pEm)->Mg_rout0) {
      EM28_FP(pEm)->Mg_rout0 = 1;
    }
    EM28_FP(pEm)->Etc_flg &= ~EM28_ETC_TURNING;
    if (EM28_FP(pEm)->Dm_cnt) {
      *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
      if (pEm->Routine_0 != 2) {
        Em28_Move(pEm, Kan, Seq);
        return;
      }
      if (EM28_FP(pEm)->Etc_flg & EM28_ETC_FLINCH && !EM28_FP(pEm)->Ude_life) {
        EM28_FP(pEm)->Ude_life = 1;
      }
    }
  }
  if (!EM28_FP(pEm)->Ude_life) {
    Em28_dm00(pEm, Kan, Seq);
    return;
  }
  Em28_dm[pEm->Routine_1 - 1][pEm->Damage_no](pEm, Kan, Seq);
}

static void Em28_dm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  SVECTOR Sv;
  PARTS_W *pP_ptr;
  PARTS_W *pP1;

  EM28_FP(pEm)->Dm_cnt |= 0x52;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 2, 0, 31, 0);
      pEm->Routine_2 = 1;
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_ARM_CUT;
      pP_ptr = &pEm->pSin_parts_ptr[9];
      pP_ptr->Be_flg |= PARTS_DETACH;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_ARM_STAGGER;
    case 1:
      if (pEm->Move_cnt == 35) {
        Rumble_set(8, 150, 0);
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Routine_2 = 2;
        pP_ptr = &pEm->pSin_parts_ptr[10];
        pP_ptr->Be_flg |= PARTS_NOROT;
        pP_ptr++;
        pP_ptr->Be_flg |= PARTS_NOROT;
        pP_ptr++;
        pP_ptr->Be_flg |= PARTS_NOROT;
        SET_MOTION(pEm, 9, 0, 31, 0);
        pEm->Timer0 = 180;
        pEm->Timer3 = 0;
      }
      Add_speedXZ(pEm, 0);
      pP1 = &pEm->pSin_parts_ptr[1];
      pP_ptr = &pEm->pSin_parts_ptr[9];
      MulMatrix0(&pP1->Workm, (MATRIX *)pP_ptr->M, &pP_ptr->Workm);
      break;
    case 2:
      if (pEm->Timer3-- == 0) {
        pEm->Timer3 = (Rnd() & 1) + 1;
        pEm->Timer1 = 32 - (Rnd() & 63);
        pEm->Spd_x = 16 - (Rnd() & 31);
        pEm->Spd_z = 16 - (Rnd() & 31);
      }
      pEm->Cdir_y += pEm->Timer1;
      pEm->Pos_x += pEm->Spd_x;
      pEm->Pos_z += pEm->Spd_z;
      (uchar)Joint_move(pEm, Kan, Seq, 0x80);
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 3;
        pEm->pSin_parts_ptr[9].Timer0 = 255;
      }
      if ((pEm->Timer0 & 3) == 0) {
        pP_ptr = &pEm->pSin_parts_ptr[9];
        pP1 = &pEm->pSin_parts_ptr[1];
        Sv.vx = pP_ptr->Pos_x + 64 - (Rnd() & 127);
        Sv.vy = pP_ptr->Pos_y + 64 - (Rnd() & 127);
        Sv.vz = pP_ptr->Pos_z + 64 - (Rnd() & 127);
        Esp_call(ESP_BIT(ESP_BLOOD, 0x9, Rnd() * 8 + 4096U), pEm->Cdir_y - 1024, &pP1->Workm, &Sv);
      }
      break;
    case 3:
      SET_MOTION(pEm, 11, 0, 31, 0);
      pEm->Routine_2 = 4;
    case 4:
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        pEm->Routine_2 = 5;
        SET_MOTION(pEm, 3, 0, 31, 0);
      }
      break;
    case 5:
      if (Joint_move(pEm, Kan, Seq, 0x80)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM28_FP(pEm)->Ude_life = 6;
        EM28_FP(pEm)->Dm_cnt &= ~0x80;
        EM28_FP(pEm)->Etc_flg &= ~EM28_ETC_ARM_STAGGER;
      }
  }
  if ((pEm->Move_cnt & 15) == 0) {
    Em28_me_tate_d = 3 - Rnd() % 6;
    Em28_me_yoko_d = 15 - Rnd() % 30;
  }
}

static void Em28_ude(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  VECTOR *pPos;
  PARTS_W *pO;
  SVECTOR Sv;
  ulong i;

  if (EM28_FP(pEm)->Etc_flg & EM28_ETC_ARM_CUT) {
    pP_ptr->Be_flg |= PARTS_DETACH;
    EM28_FP(pEm)->Etc_flg |= EM28_ETC_ARM_LOST;
    EM28_FP(pEm)->Etc_flg &= ~EM28_ETC_ARM_CUT;
    EM28_R0(pP_ptr) = 0;
  }
  if (!(EM28_FP(pEm)->Etc_flg & EM28_ETC_ARM_LOST)) {
    return;
  }
  pPos = (VECTOR *)pP_ptr->Workm.t;
  pO = &pEm->pSin_parts_ptr[1];
  switch (EM28_R0(pP_ptr)) {
    case 0:
      EM28_R0(pP_ptr) = 1;
      pP_ptr->Timer0 = 100;
      pP_ptr->Timer2 = 4;
      pP_ptr->Timer1 = 0;
      Sv.vx = pP_ptr->Pos_x + 64 - (Rnd() & 0x7f);
      Sv.vy = pP_ptr->Pos_y + 64 - (Rnd() & 0x7f);
      Sv.vz = pP_ptr->Pos_z + 64 - (Rnd() & 0x7f);
      Esp_call(ESP_BIT(ESP_BLOOD, 0x9, 0x1f40), pEm->Cdir_y - 1024, &pO->Workm, &Sv);
    case 1:
      pP_ptr->Timer1++;
      if (pP_ptr->Timer1 < 90 && !(pP_ptr->Timer1 & 3)) {
        Sv.vx = pP_ptr->Pos_x + 64 - (Rnd() & 0x7f);
        Sv.vy = pP_ptr->Pos_y + 64 - (Rnd() & 0x7f);
        Sv.vz = pP_ptr->Pos_z + 64 - (Rnd() & 0x7f);
        Esp_call(ESP_BIT(ESP_BLOOD, 0x8, Rnd() * 8 + 0x1000), pEm->Cdir_y - 1024, &pO->Workm, &Sv);
        Sv.vx = 64 - (Rnd() & 0x7f);
        Sv.vy = 64 - (Rnd() & 0x7f);
        Sv.vz = 64 - (Rnd() & 0x7f);
        Esp_call(ESP_BIT(ESP_BLOOD, 0x8, Rnd() * 8 + 0x1000), 0, &pP_ptr->Workm, &Sv);
      }
      pP_ptr->Timer0 += 30;
      pPos->vy += pP_ptr->Timer0;
      if (pPos->vy > pEm->Ground - 200) {
        pPos->vy = pEm->Ground - 200;
        pP_ptr->Timer2--;
        pP_ptr->Timer0 *= -1;
        pP_ptr->Timer0 >>= 1;
        Sv.vx = 64 - (Rnd() & 0x7f);
        Sv.vy = 64 - (Rnd() & 0x7f);
        Sv.vz = 64 - (Rnd() & 0x7f);
        Esp_call(ESP_BIT(ESP_BLOOD, 0x8, Rnd() * 8 + 0x1000), 0, &pP_ptr->Workm, &Sv);
        if (!pP_ptr->Timer2) {
          EM28_R0(pP_ptr) = 2;
        }
      }
      break;
    case 2:
      EM28_R0(pP_ptr) = 3;
      i = 4;
      do {
        pO = &pP_ptr[i] - 1;
        pO->Be_flg |= PARTS_WSCALE;
        pO->Size_x = 0x1000;
        pO->Size_y = 0x1000;
        pO->Size_z = 0x1000;
      } while (--i != 0);
      pP_ptr->Timer0 = 0;
    case 3:
      pP_ptr->Timer0++;
      pPos->vy += 2;
      i = 4;
      do {
        pO = &pP_ptr[i] - 1;
        pO->Be_flg |= PARTS_WSCALE;
        pO->Size_x += 20;
        pO->Size_y -= 40;
        pO->Size_z += 20;
        pO->Poly_rgb -= 0x10001;
      } while (--i != 0);
      if (!(pP_ptr->Timer0 & 1)) {
        Sv.vx = 128 - Rnd();
        Sv.vy = 128 - Rnd();
        Sv.vz = 128 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, 0x8, Rnd() * 4 + 0x448), 0, &(pP_ptr + 1)[Rnd() & 1].Workm, &Sv);
      }
      if (pP_ptr->Size_y < 40) {
        EM28_R0(pP_ptr) = 4;
      }
      break;
    case 4:
      i = 4;
      do {
        pO = &pP_ptr[i] - 1;
        Late_set(&pO->Attribute, 1);
        pO->Attribute |= 2;
        pO->Poly_rgb -= 0x2000;
      } while (--i != 0);
      EM28_R0(pP_ptr) = 5;
    case 5:
      if ((uchar)pP_ptr->Poly_rgb) {
        i = 4;
        do {
          pO = &pP_ptr[i] - 1;
          pO->Poly_rgb -= 0x10001;
        } while (--i != 0);
      }
      if (pP_ptr->Poly_rgb & 0xff00) {
        i = 4;
        do {
          pO = &pP_ptr[i] - 1;
          pO->Poly_rgb -= 0x100;
        } while (--i != 0);
        break;
      }
      EM28_R0(pP_ptr) = 6;
      break;
    case 6:
      i = 4;
      do {
        pO = &pP_ptr[i] - 1;
        pO->Attribute &= ~2;
        pO->Be_flg &= ~PARTS_WSCALE;
        pO->Be_flg |= PARTS_SCALE;
        pO->Be_flg &= ~PARTS_DETACH;
        pO->Be_flg &= ~PARTS_NOROT;
        if (i != 1) {
          pO->Be_flg |= PARTS_OYA_SCALE;
        }
        pO->Poly_rgb = 0x508050;
        pO->Size_x = 0x1000;
        pO->Size_y = 0;
        pO->Size_z = 0x1000;
      } while (--i != 0);
      EM28_R0(pP_ptr) = 7;
      pP_ptr->Timer0 = 0;
    case 7:
      if (pP_ptr->Timer0 == 255) {
        EM28_R0(pP_ptr) = 8;
        pP_ptr->Timer2 = 4;
        pP_ptr->Timer0 = 0;
        pP_ptr->Timer1 = 1;
        pP_ptr->Timer3 = 0;
      }
      break;
    case 8:
      pP_ptr->Timer0++;
      if (!(pP_ptr->Timer0 & 3)) {
        Sv.vx = 128 - Rnd();
        Sv.vy = 128 - Rnd();
        Sv.vz = 128 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, 0x8, Rnd() * 8 + 0xc18), pEm->Cdir_y - 1024, &pP_ptr->Workm, &Sv);
        Sv.vx = 128 - Rnd();
        Sv.vy = 128 - Rnd();
        Sv.vz = 128 - Rnd();
        Esp_call(ESP_BIT(ESP_BLOOD, 0x11, Rnd() * 8 + 0x830), pEm->Cdir_y - 1024, &pP_ptr->Workm, &Sv);
      }
      if (pP_ptr->Timer0 > 60 && (uchar)pP_ptr->Poly_rgb != 128) {
        pO = pP_ptr;
        i = 4;
        do {
          pO->Poly_rgb += 0x80008;
          pO++;
        } while (--i != 0);
      }
      pO = &pP_ptr[pP_ptr->Timer2] - 1;

      pO->Size_y += 240 + pP_ptr->Timer1 * 120;
      pP_ptr->Timer1 *= -1;
      if (pO->Size_y > 0x1000) {
        pO->Size_y = 0x1000;
        pO->Be_flg &= ~PARTS_SCALE;
        pO[1].Be_flg &= ~PARTS_OYA_SCALE;
        pP_ptr->Timer2--;
        pEm->Timer3 = 0;
        if (!pP_ptr->Timer2) {
          EM28_R0(pP_ptr) = 9;
        }
      }
      break;
    case 9:
      break;
  }
}

static EM28_FUNC Em28_sce[1] = {0};
static EM28_FUNC Pldamage_Em28_tbl[2] = {
  Em28_pldm00, Em28_pldm00,
};
static EM28_FUNC Pldie_Em28_tbl[2] = {0, 0};

static void Em28_dm01(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  MATRIX M;
  SVECTOR Sv;
  PARTS_W *pP_ptr;

  EM28_FP(pEm)->Dm_cnt |= 0x82;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      pEm->Timer0 = 0;
      pP_ptr = pEm->pSin_parts_ptr;
      pEm->Cdir_y = pEm->Cdir_y + pP_ptr->Cdir_y;
      pP_ptr->Cdir_y = 0;
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_FLINCH;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM28_FP(pEm)->Dm_cnt &= ~0x80;
        pP_ptr = &pEm->pSin_parts_ptr[2];
        pP_ptr[0].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
        pP_ptr[1].Be_flg &= ~(PARTS_OYA_SCALE | PARTS_SCALE);
        EM28_FP(pEm)->Etc_flg &= ~EM28_ETC_FLINCH;
      }
      Add_speedXZ(pEm, 0);
  }
  if (!(pEm->Move_cnt & 0xf)) {
    Em28_me_tate_d = 3 - Rnd() % 6;
    Em28_me_yoko_d = 15 - Rnd() % 30;
  }
}

static void Em28_dm02(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  PARTS_W *pP_ptr;
  SVECTOR Sv;

  EM28_FP(pEm)->Dm_cnt |= 0x82;
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, 6, 0, 7, 0);
      pEm->Routine_2 = 1;
      pEm->Neck_flg &= ~NECK_NO_YAW;
      pP_ptr = pEm->pSin_parts_ptr;
      pEm->Cdir_y = pEm->Cdir_y + pP_ptr->Cdir_y;
      pP_ptr->Cdir_y = 0;
      if (pEm->Routine_1 == 17) {
        Em28_ryudm(pEm);
      }
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_FLINCH;
    case 1:
      if (pEm->Routine_1 == 14 && !(pEm->Move_cnt & 3)) {
        Em28_spdm(pEm, 0);
      }
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x200)) {
        SET_MOTION(pEm, 10, 0, 63, 0);
        pEm->Routine_2 = 2;
        pEm->Neck_flg &= ~NECK_NO_YAW;
        pP_ptr = &pEm->pSin_parts_ptr[9];
        Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 6096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        pP_ptr = &pEm->pSin_parts_ptr[13];
        Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 8096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        pP_ptr = &pEm->pSin_parts_ptr[3];
        Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        pP_ptr = &pEm->pSin_parts_ptr[1];
        Esp_call(ESP_BIT(ESP_EXPLOSION, 0xf, Rnd() * 4 + 4096), (short)pEm->Cdir_y, &pP_ptr->Workm, 0);
        if (pEm->Routine_1 == 14) {
          Em28_spdm(pEm, 1);
        }
      }
      Add_speedXZ(pEm, 0);
      break;
    case 2:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x40)) {
        SET_ROUTINE(pEm, 1, 1, 0, 0);
        EM28_FP(pEm)->Dm_cnt &= ~0x80;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
  if (!(pEm->Move_cnt & 3)) {
    Em28_me_tate_d = 3 - Rnd() % 6;
    Em28_me_yoko_d = 15 - Rnd() % 30;
  }
}

static void Em28_Die(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  if (EM28_FP(pEm)->Etc_flg & EM28_ETC_TURNING) {
    pEm->Life = 0;
    *(ulong *)&pEm->Routine_0 = Swap32(pEm->Tmp_routine);
    Em28_Move(pEm, Kan, Seq);
  } else {
    Em28_die00(pEm, Kan, Seq);
  }
}

static void Em28_die00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  ENEMY_WORK *pE;
  PARTS_W *pP_ptr;
  ulong i;
  ulong j;
  short n;
  SVECTOR Sv;
  KAGE_WORK *pKage;
  short Em28_die00_hen[8] = {31, 40, 22, -20, -30, 10, 22, 0};

  pKage = pEm->pKage_work;
  switch (pEm->Routine_2) {
    case 0:
      Em_dead_flg_on(pEm);
      SET_MOTION(pEm, 7, 0, 63, 0);
      if (EM28_FP(pEm)->Etc_flg & EM28_ETC_ARM_STAGGER) {
        pEm->Move_cnt = 50;
        Spd_get(pEm, Kan, Seq, 0);
      }
      pEm->Routine_2 = 1;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Timer3 = 0;
      if (EM28_FP(pEm)->Etc_flg & EM28_ETC_ARM_LOST) {
        EM28_FP(pEm)->Etc_flg &= ~EM28_ETC_ARM_LOST;
        pEm->Timer3 = 1;
      }
      if (pEm->Routine_1 == 9) {
        Em28_bomdm(pEm);
      }
      if (pEm->Routine_1 == 17) {
        Em28_rocketdm(pEm);
      }
      if (pEm->Routine_1 == 10) {
        Em28_firedm(pEm);
      }
      if (pEm->Routine_1 == 11) {
        Em28_ryudm(pEm);
      }
      if (pEm->Routine_1 == 14) {
        Em28_spdm(pEm, 1);
      }
      if ((pEm->Routine_1 == 5 || pEm->Routine_1 == 6) && !EM28_FP(pEm)->Mg_rout0) {
        EM28_FP(pEm)->Mg_rout0 = 1;
      }
      if (pEm->Routine_1 == 16) {
        Em28_firedm(pEm);
      }
      EM28_FP(pEm)->Etc_flg |= EM28_ETC_DYING;
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move2(pEm, Kan, Seq, 0x40)) {
        pEm->Routine_2 = 2;
        SET_MOTION(pEm, 14, 0, 63, 0);
        pEm->Timer0 = 0;
        pEm->Timer2 = (Rnd() & 0x1f) + 8;
        pP_ptr = pEm->pSin_parts_ptr;
        i = 23;
        j = 0;
        do {
          if (!pEm->Timer3 || !(j >= 9 && j <= 12)) {
            pP_ptr->Be_flg |= PARTS_WSCALE;
            pP_ptr->Size_x = 0x1000;
            pP_ptr->Size_y = 0x1000;
            pP_ptr->Size_z = 0x1000;
          }
          j++;
          pP_ptr++;
        } while (--i);
        pP_ptr = &pEm->pSin_parts_ptr[1];
        pP_ptr->Be_flg &= ~PARTS_WSCALE;
        pEm->Timer3 = -1;
        Snd_se_enem(12, pEm);
      }
      Add_speedXZ(pEm, 0);
      if (!(pEm->Move_cnt & 15)) {
        Em28_me_tate_d = 3 - Rnd() % 6;
        Em28_me_yoko_d = 15 - Rnd() % 30;
      }
      break;
    case 2:
      Joint_move2(pEm, Kan, Seq, 0x40);
      if (pEm->Atd[0].At_w > 300) {
        pEm->Atd[0].At_w -= 6;
        pEm->Atd[0].At_d -= 6;
        pEm->Atd[0].W -= 6;
        pEm->Atd[0].D -= 6;
        pEm->Atd[1].At_w -= 3;
        pEm->Atd[1].At_d -= 3;
        pEm->Atd[1].W -= 3;
        pEm->Atd[1].D -= 3;
        pEm->Atd[2].At_w -= 3;
        pEm->Atd[2].At_d -= 3;
        pEm->Atd[2].W -= 3;
        pEm->Atd[2].D -= 3;
      }
      if (pEm->Timer0 == 60) {
        SET_MOTION(pEm, 15, 0, 63, 0);
      }
      if (pEm->Timer0 == 120) {
        SET_MOTION(pEm, 16, 0, 63, 0);
      }
      pP_ptr = pEm->pSin_parts_ptr;
      if (pP_ptr->Size_y > 20) {
        i = 23;
        do {
          if (pP_ptr->Size_y > 20) {
            pP_ptr->Size_y -= 7;
            pP_ptr->Size_x -= 4;
            pP_ptr->Size_z -= 4;
          }
          pP_ptr++;
        } while (--i != 0);
      }
      pP_ptr = &pEm->pSin_parts_ptr[1];
      SA_RATE(pP_ptr, 1) += 10;
      if (!pEm->Timer2) {
        pEm->Timer3 = 0;
        pEm->Timer2 = (Rnd() & 0x1f) + 12;
      } else {
        pEm->Timer2--;
      }
      if ((uchar)pEm->Timer3 != 255) {
        SA_RATE(pP_ptr, 1) -= Em28_die00_hen[pEm->Timer3] * 2;
        if (++pEm->Timer3 > 7) {
          pEm->Timer3 = -1;
        }
      }
      if ((Get_le32((ulong *)&pKage->Prim[0].r0) & 0xff00) != 0x1000) {
        *(ulong *)&pKage->Prim[0].r0 -= Swap32(0x100);
        *(ulong *)&pKage->Prim[1].r0 -= Swap32(0x100);
        *(ulong *)&pKage->Prim[0].r0 += Swap32(0x10001);
        *(ulong *)&pKage->Prim[1].r0 += Swap32(0x10001);
        pKage->Half_x += 5;
        pKage->Half_z += 5;
      }
      if (SA_RATE(pP_ptr, 1) > 0x1000) {
        SA_RATE(pP_ptr, 1) = 0x1000;
        pEm->Routine_2 = 3;
      }
      if (!(pEm->Timer0 % 3)) {
        if ((pP_ptr->Poly_rgb & 0xff) != 64) {
          pP_ptr->Poly_rgb -= 0x10001;
        }
        if ((pP_ptr->Poly_rgb & 0xff00) != 0x6000) {
          pP_ptr->Poly_rgb -= 0x100;
        }
        if ((pP_ptr[1].Poly_rgb & 0xff) != 64) {
          pP_ptr[1].Poly_rgb -= 0x10001;
        }
        if ((pP_ptr[1].Poly_rgb & 0xff00) != 0x6000) {
          pP_ptr[1].Poly_rgb -= 0x100;
        }
        if ((pP_ptr[3].Poly_rgb & 0xff) != 64) {
          pP_ptr[3].Poly_rgb -= 0x10001;
        }
        if ((pP_ptr[3].Poly_rgb & 0xff00) != 0x6000) {
          pP_ptr[3].Poly_rgb -= 0x100;
        }
        Sv.vx = 1024 - Rnd() * 8;
        Sv.vy = -200;
        Sv.vz = 1024 - Rnd() * 8;
        Esp_call(ESP_BIT(ESP_BLOOD, 0x9, Rnd() * 8 + 0x830), Rnd() << 4, &pP_ptr->Workm, &Sv);
      }
      pEm->Timer0++;
      if (pEm->Timer0 <= 60) {
        if (!(pEm->Move_cnt & 7)) {
          Em28_me_tate_d = 3 - Rnd() % 6;
          Em28_me_yoko_d = 15 - Rnd() % 30;
        }
      } else {
        if (!(pEm->Move_cnt & 7)) {
          Em28_me_tate_d = 3 - Rnd() % 6;
          Em28_me_yoko_d = 15 - Rnd() % 30;
        }
      }
      break;
    case 3:
      pEm->Be_flg |= BE_NO_OBA;
      pP_ptr = pEm->pSin_parts_ptr;
      i = 23;
      do {
        pP_ptr->Be_flg = 0;
        pP_ptr++;
      } while (--i != 0);
      pP_ptr = &pEm->pSin_parts_ptr[1];
      pP_ptr->Be_flg = PARTS_ON;
      n = 4 - G.Enemy_num;
      if (n < 0) {
        n = 0;
      }
      while (n-- != 0) {
        pE = Set_enemy_work(0x27);
        pE->Pos_x = pEm->Pos_x;
        pE->Pos_y = pEm->Pos_y;
        pE->Pos_z = pEm->Pos_z;
        pE->Cdir_y = Rnd() << 4;
        pE->Type = 3;
      }
      pEm->Routine_2 = 4;
      pEm->Timer0 = 500;
      pP_ptr = &pEm->pSin_parts_ptr[1];
      pEm->Timer1 = SA_RATE(pP_ptr, 1);
      Em28_me_tate_d = 0;
      Em28_me_yoko_d = 10;
    case 4:
      pP_ptr = &pEm->pSin_parts_ptr[1];
      if (!pEm->Timer2) {
        pEm->Timer3 = 0;
        pEm->Timer2 = (Rnd() & 0x3f) + 16;
      } else {
        pEm->Timer2--;
      }
      if ((uchar)pEm->Timer3 != 255) {
        SA_RATE(pP_ptr, 1) = pEm->Timer1 + Em28_die00_hen[pEm->Timer3] * 3;
        if (++pEm->Timer3 > 7) {
          pEm->Timer3 = -1;
        }
      }
      if (pEm->Timer0-- == 0) {
        pEm->Routine_2 = 5;
        EM28_FP(pEm)->Etc_flg &= ~EM28_ETC_BREATHE;
      }
    case 5:
      break;
  }
}

static void Em28_Scenario(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Em28_sce[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em28_Dead(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
}

static void Pldamege_Em128(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldamage_Em28_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em28_pldm00(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  switch (pEm->Routine_2) {
    case 0:
      SET_MOTION(pEm, pEm->Routine_1, 0, 3, 0);
      pEm->Routine_2 = 1;
      G.Status_flg |= STAT_STATUS_LOCK;
      pEm->Damage_cnt |= DAMAGE_LOCK;
      pEm->Neck_flg = NECK_OFF;
      if (pEm->Routine_1 == 0) {
        Snd_se_stad(0x4000001, &pEm->Pos_x);
      } else {
        Snd_se_stad(0x4010001, &pEm->Pos_x);
      }
    case 1:
      Spd_get(pEm, Kan, Seq, 0);
      if (Joint_move(pEm, Kan, Seq, 0x400)) {
        SET_ROUTINE(pEm, 1, 0, 0, 0);
        pEm->Damage_cnt &= ~DAMAGE_LOCK;
        pEm->Neck_flg = 0;
        G.Status_flg &= ~STAT_STATUS_LOCK;
      }
      Add_speedXZ(pEm, 0);
      break;
  }
}

static void Pldie_Em128(ENEMY_WORK *pEm, ulong Kan, ulong Seq) {
  Pldie_Em28_tbl[pEm->Routine_1](pEm, Kan, Seq);
}

static void Em28_core_me_mv(ENEMY_WORK *pEm, PARTS_W *pP_ptr) {
  char Tbl0[17] = {16, 12, 48, 52, 53, 54, 55, 56, 57, 58, 59, 60, 63, -110, -109, -102, -98};
  char Tbl1[13] = {12, 1, 9, 17, 18, 19, 20, 21, 22, 23, 24, 25, 26};
  short Tmp_t;
  short Tmp_y;

  Tmp_t = Em28_me_tate_a;
  Tmp_y = Em28_me_yoko_a;
  if (Em28_me_tate > Em28_me_tate_d) {
    Em28_me_tate_a = -1;
  }
  if (Em28_me_tate < Em28_me_tate_d) {
    Em28_me_tate_a = 1;
  }
  if (Em28_me_yoko > Em28_me_yoko_d) {
    Em28_me_yoko_a = -1;
  }
  if (Em28_me_yoko < Em28_me_yoko_d) {
    Em28_me_yoko_a = 1;
  }
  if (Tmp_t == Em28_me_tate_a * -1) {
    Em28_me_tate_mv = Em28_me_tate_mv * 2 / 3;
  }
  if (Tmp_y == Em28_me_yoko_a * -1) {
    Em28_me_yoko_mv = Em28_me_yoko_mv * 2 / 3;
  }
  if (Em28_me_tate == Em28_me_tate_d && __abs(Em28_me_tate_mv) < 3) {
    Em28_me_tate = Em28_me_tate_d;
    Em28_me_tate_a = 0;
    Em28_me_tate_mv = 0;
  }
  if (Em28_me_yoko == Em28_me_yoko_d && __abs(Em28_me_yoko_mv) < 3) {
    Em28_me_yoko = Em28_me_yoko_d;
    Em28_me_yoko_a = 0;
    Em28_me_yoko_mv = 0;
  }
  Em28_me_tate_mv += Em28_me_tate_a;
  Em28_me_yoko_mv += Em28_me_yoko_a;
  Tmp_t = Em28_me_tate;
  Tmp_y = Em28_me_yoko;
  Em28_me_tate += Em28_me_tate_mv;
  Em28_me_yoko += Em28_me_yoko_mv;
  if (Em28_me_tate > 3) {
    Em28_me_tate = 3;
  }
  if (Em28_me_tate < -3) {
    Em28_me_tate = -3;
  }
  if (Em28_me_yoko > 15) {
    Em28_me_yoko = 15;
  }
  if (Em28_me_yoko < -15) {
    Em28_me_yoko = -15;
  }
  Tmp_t = Em28_me_tate - Tmp_t;
  Tmp_y = Em28_me_yoko - Tmp_y;
  Texture_Move_GT3(&pP_ptr->Attribute, pEm->Tpage + 2, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e2, (long)Tbl0);
  Texture_Move_GT4(&pP_ptr->Attribute, pEm->Tpage + 2, (Tmp_t << 16) | (ushort)Tmp_y, pEm->Clut + 0x1e2, (long)Tbl1);
}
