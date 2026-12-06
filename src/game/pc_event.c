#include "re2.h"
#include "main.h"
#include "msl_func.h"
#include "pc.h"
#include "sound.h"
#include "status.h"
#include "sub.h"
#include "system.h"

/* The two computer terminals (room 200 door lock, room 613 staff registry), run one step per frame. */

#define COM_WORK_SIZE 0x5320

/* Suspend the terminal for Time frames; it resumes at resume<No>. */
#define SLEEP(No, Time)                   \
    pCtcb->Sub_rtn = No;         \
    Task_sleep(Time);                     \
    return;                               \
    resume##No:

/* Run a step that may suspend itself (Computer_init / Computer_exit) until it is done. */
#define WAIT(No, Call)                    \
    pCtcb->Sub_rtn = No;         \
    resume##No:                           \
    Call;                                 \
    if (pCtcb->Stop) {           \
        return;                           \
    }

long Mess_set(ulong Pos_xy, ushort Attr, ulong Mess_no, ulong Stop_data);
void Computer_init(ulong Cut_no, ulong Open_flg);
void Computer_exit(ulong Close_flg);

uchar Pc200_mes_data[160] = {
  0, 0, 0, 0, 9, 227, 167, 209, 238, 12, 174, 177, 59, 229, 179, 10, 254, 0, 0, 9,
  196, 59, 207, 111, 227, 167, 254, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
  209, 238, 12, 174, 239, 94, 240, 69, 10, 254, 0, 0, 9, 196, 59, 207, 111, 227, 167, 254,
  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 209, 238, 12, 174, 239, 91,
  10, 254, 0, 0, 0, 0, 9, 172, 59, 227, 173, 59, 146, 227, 167, 111, 254, 0, 0, 0,
  0, 0, 209, 238, 12, 174, 131, 239, 94, 240, 69, 146, 93, 117, 99, 10, 254, 0, 0, 0,
  0, 9, 172, 59, 227, 183, 238, 7, 238, 12, 174, 239, 91, 60, 60, 60, 10, 254, 0, 0,
  0, 9, 209, 238, 12, 174, 133, 239, 94, 240, 69, 97, 128, 117, 98, 102, 10, 254, 0, 0,
};
ushort Pc200_mes_ofs[9] = {0, 18, 28, 51, 61, 83, 98, 118, 139};

#pragma cplusplus on
extern "C" {
static ulong Pc200_Kend;
static ulong Pc200_Mend;
static uchar Pc200_Key_type;
static uchar *Pc200_pM1;
static uchar *Pc200_pM2;
static long Pc200_Rtn_bak;
static char Pc200_Id_card_work;
static long Pc200_i;
static long Pc200_Cut_old;
static ulong Pc613_Kend;
static ulong Pc613_Mend;
static uchar Pc613_Key_type;
static uchar Pc613_M1;
static uchar Pc613_M2;
static long Pc613_Rtn_bak;
static ulong Com_i;
}
#pragma cplusplus off

#define Cut_set(Cut)     \
    G.Next_cut_no = (Cut);   \
    Main.Bg_chg_flg = 1

char Pc200_mes_title[] = "DOOR LOCK SERVICE]------------------------------";
char Pc200_mes_released[] = "Hall side doors:      |2RELEASED|0]";
char Pc200_mes_locked[] = "Hall side doors:      |2LOCKED|0]";
char Pc200_mes_card[] = "]The doors can be unlocked]by a |2CARD KEY|0.]";
char Pc200_mes_ret[] = "]";
char Pc200_mes_check[] = "]Checking up ID CARD[025.[025.[025.[025.";
char Pc200_mes_ok[] = "]OK!]Hall side doors lock released.";
char Pc200_mes_key[] = "press any key]>";

void Computer200(void) {
  COM_WORK *pCom;

  pCom = pCom_work;
  switch (pCtcb->Sub_rtn) {
    case 1: goto resume1;
    case 2: goto resume2;
    case 3: goto resume3;
    case 4: goto resume4;
    case 5: goto resume5;
    case 6: goto resume6;
    case 7: goto resume7;
    case 8: goto resume8;
  }
      if (!Wframe_in_out()) {
        switch (Pc200_Key_type) {
          case 0:
            if (Pc200_Mend && (G.Key & KEY_CONFIRM)) {
              Pc200_Kend = 1;
            }
            break;
          case 1:
            if (Pc200_Mend && (G.Padd1_trg & 0xf0)) {
              Pc200_Kend = 1;
            }
            if (Pc200_Mend && (G.Padd1_trg & 0xf)) {
              Pc200_Kend = 1;
            }
            break;
        }
        if (Pc200_Kend) {
          Pc200_pM1 = Pc200_pM2 = 0;
        }
        Pc200_Rtn_bak = G.Up_eve_rtn;
        switch (G.Up_eve_rtn) {
          case 0:
            pCom = pCom_work = (COM_WORK *)G.pFree_work;
            G.pFree_work += COM_WORK_SIZE;
            WAIT(7, Computer_init(G.Window_no >> 4, 1));
            Pc200_Id_card_work = Search_item_id(0x35);
            if (Pc200_Id_card_work < 0) {
              Pc200_Id_card_work = Search_item_id(0x35);
            }
            Pc200_Kend = Pc200_Mend = 0;
            G.Up_eve_rtn = 1;
          case 1:
            Pc200_pM2 = Pc200_mes_data + Pc200_mes_ofs[0];
            Cprint(1, (uchar *)Pc200_mes_title, &Pc200_Mend);
            if (Pc200_Mend & Pc200_Kend) {
              G.Up_eve_rtn = 2;
            }
            break;
          case 2:
            if (Flg_ck(G.Common_flg, 0x46)) {
              Pc200_pM1 = Pc200_mes_data + Pc200_mes_ofs[1];
              Pc200_pM2 = Pc200_mes_data + Pc200_mes_ofs[2];
              Cprint(1, (uchar *)Pc200_mes_released, &Pc200_Mend);
              if (Pc200_Mend & Pc200_Kend) {
                G.Up_eve_rtn = 11;
              }
            } else {
              Pc200_pM1 = Pc200_mes_data + Pc200_mes_ofs[3];
              Pc200_pM2 = Pc200_mes_data + Pc200_mes_ofs[4];
              Cprint(1, (uchar *)Pc200_mes_locked, &Pc200_Mend);
              if (Pc200_Mend & Pc200_Kend) {
                G.Up_eve_rtn = 3;
              }
            }
            break;
          case 3:
            Pc200_pM1 = Pc200_mes_data + Pc200_mes_ofs[5];
            Pc200_pM2 = Pc200_mes_data + Pc200_mes_ofs[6];
            Cprint(1, (uchar *)Pc200_mes_card, &Pc200_Mend);
            if (Pc200_Mend & Pc200_Kend) {
              if (Flg_ck(G.Common_flg, 0x46)) {
                G.Up_eve_rtn = 11;
              } else {
                G.Up_eve_rtn = 4;
              }
            }
            break;
          case 4:
            if (Search_item_id(0x35) >= 0) {
              Moji.Mess_item = 0x35;
              Mess_set(0, 0x100, 7, 0xff000000);
            } else {
              G.Up_eve_rtn = 11;
            }
            G.Up_eve_rtn = 5;
            break;
          case 5:
            if (!(Moji.Mess_flg & MESSF_ACTIVE)) {
              if ((Pc200_i = Search_item_id(0x35)) >= 0) {
                if (!(Moji.Mess_flg & MESSF_SEL_NO)) {
                  Flg_on(G.Common_flg, 0x46);
                  Pc200_i = Search_item_id(0x35);
                  G.Item_work[Pc200_i].Id = 0;
                  G.Item_work[Pc200_i].Num = 0;
                  G.Item_work[Pc200_i].Size = 0;
                  Sort_item();
                  G.Up_eve_rtn = 6;
                } else {
                  Cprint(0, (uchar *)Pc200_mes_ret, &Pc200_Mend);
                  Console_clr();
                  G.Up_eve_rtn = 11;
                }
              } else {
                G.Up_eve_rtn = 11;
                Cprint(0, (uchar *)Pc200_mes_ret, &Pc200_Mend);
              }
            }
            break;
          case 6:
            Pc200_pM2 = Pc200_mes_data + Pc200_mes_ofs[7];
            Cprint(1, (uchar *)Pc200_mes_check, &Pc200_Mend);
            if (Pc200_Mend) {
              G.Up_eve_rtn = 7;
            }
            break;
          case 7:
            Pc200_Cut_old = G.Cut_no;
            if (!(G.Status_flg & STAT_SCENARIO_B) || !Flg_ck(G.Key_flg, 0x11)) {
              Cut_set(9);
              SLEEP(1, 60);
              Snd_se_stad(0x2120000, 0);
              SLEEP(2, 60);
            }
            Cut_set(2);
            SLEEP(3, 60);
            Snd_se_stad(0x2120000, 0);
            SLEEP(4, 60);
            if (G.Status_flg & STAT_SCENARIO_B) {
              Cut_set(12);
              SLEEP(5, 60);
              Snd_se_stad(0x2120000, 0);
              SLEEP(6, 60);
            }
            Cut_set(Pc200_Cut_old);
            G.Up_eve_rtn = 8;
            break;
          case 8:
            Pc200_pM2 = Pc200_mes_data + Pc200_mes_ofs[8];
            Cprint(1, (uchar *)Pc200_mes_ok, &Pc200_Mend);
            if (Pc200_Mend & Pc200_Kend) {
              G.Up_eve_rtn = 11;
            }
            break;
          case 9:
            Pc200_pM2 = Pc200_mes_data + Pc200_mes_ofs[9];
            Cprint(1, (uchar *)Pc200_mes_key, &Pc200_Mend);
            Pc200_Key_type = 1;
            if (Pc200_Mend & Pc200_Kend) {
              Console_clr();
              G.Up_eve_rtn = 11;
              Pc200_Key_type = 0;
            }
            break;
          case 10:
            if (Keyboard_Input(0, 2)) {
              Console_clr();
              G.Up_key_rtn = 2;
              G.Up_eve_rtn = 11;
            }
            break;
          case 11:
            WAIT(8, Computer_exit(1));
            return;
        }
        if (pCom->Moji_code == 1) {
          pCom->Moji_code = 0;
          G.Up_eve_rtn = 11;
        }
      }
      if ((Pc200_Kend & Pc200_Mend) || Pc200_Rtn_bak != G.Up_eve_rtn) {
        Pc200_Kend = Pc200_Mend = 0;
        Pc200_pM1 = Pc200_pM2 = 0;
      }
      Console_trans(1);
      Sprite_Trans(364);
      pCtcb->Sub_rtn = 0;
}

char Pc613_mes_finger[] = "Register your fingerprint.]";
char Pc613_mes_title[] = "UMBRELLA \"RODEM\" SYSTEM]                      Ver 5.0]";
char Pc613_mes_registry[] = "Culture Experiment Room Staff Registry.]]";
char Pc613_mes_access[] = "Accessing[020.[020.[020.[020.[020.]]";
char Pc613_mes_user[] = "Enter your user name.]>";
char Pc613_guest_name[] = "GUEST";
char Pc613_mes_no_name[] = "|1This name is not in the]researcher data base.|0]";
char Pc613_mes_finger2[] = "Register your fingerprint.";
char Pc613_mes_wait[] = "Please wait[025.[025.[025.[025.[025.]";
char Pc613_mes_done[] = "Registration complete.]]";
char Pc613_mes_valid[] = "Guest registration is valid]for 24 hours.]";

void Computer613(void) {
  COM_WORK *pCom;

  pCom = pCom_work;
  switch (pCtcb->Sub_rtn) {
    case 1: goto resume1;
    case 2: goto resume2;
    case 3: goto resume3;
    case 4: goto resume4;
    case 5: goto resume5;
  }
      if (!Wframe_in_out()) {
        switch (Pc613_Key_type) {
          case 0:
            if (Pc613_Mend && (G.Key & KEY_CONFIRM)) {
              Pc613_Kend = 1;
            }
            break;
          case 1:
            if (Pc613_Mend && (G.Padd1_trg & 0xf0)) {
              Pc613_Kend = 1;
            }
            if (Pc613_Mend && (G.Padd1_trg & 0xf)) {
              Pc613_Kend = 1;
            }
            break;
        }
        if (Pc613_Kend) {
          Pc613_M1 = Pc613_M2 = 0;
        }
        Pc613_Rtn_bak = G.Up_eve_rtn;
        switch (G.Up_eve_rtn) {
          case 0:
            pCom = pCom_work = (COM_WORK *)G.pFree_work;
            G.pFree_work += COM_WORK_SIZE;
            if (G.Status_flg & STAT_PC_FINGERPRINT) {
              WAIT(1, Computer_init(G.Window_no >> 4, 0));
              Cprint(0, (uchar *)Pc613_mes_finger, &Pc613_Mend);
            } else {
              WAIT(2, Computer_init(G.Window_no >> 4, 1));
            }
            Pc613_Kend = Pc613_Mend = 0;
            if (G.Status_flg & STAT_PC_FINGERPRINT) {
              G.Up_eve_rtn = 8;
              break;
            }
            G.Up_eve_rtn = 1;
          case 1:
            Cprint(1, (uchar *)Pc613_mes_title, &Pc613_Mend);
            if (Pc613_Mend) {
              G.Up_eve_rtn = 2;
            }
            break;
          case 2:
            Cprint(1, (uchar *)Pc613_mes_registry, &Pc613_Mend);
            if (Pc613_Mend & Pc613_Kend) {
              G.Up_eve_rtn = 3;
            }
            break;
          case 3:
            Cprint(1, (uchar *)Pc613_mes_access, &Pc613_Mend);
            if (Pc613_Mend) {
              G.Up_eve_rtn = 4;
            }
            break;
          case 4:
            Cprint(1, (uchar *)Pc613_mes_user, &Pc613_Mend);
            if (Pc613_Mend & Pc613_Kend) {
              G.Up_eve_rtn = 5;
              G.Up_key_rtn = 1;
            }
            break;
          case 5:
            if (Keyboard_Input(8, 0)) {
              G.Up_key_rtn = 2;
              if (!strcmp((char *)pCom->In_buf, Pc613_guest_name)) {
                G.Up_eve_rtn = 7;
                Console_clr();
              } else {
                G.Up_eve_rtn = 6;
              }
            }
            break;
          case 6:
            Cprint(1, (uchar *)Pc613_mes_no_name, &Pc613_Mend);
            if (Pc613_Mend & Pc613_Kend) {
              G.Up_eve_rtn = 4;
            }
            break;
          case 7:
            Cprint(1, (uchar *)Pc613_mes_finger2, &Pc613_Mend);
            if (Pc613_Mend & Pc613_Kend) {
              G.Status_flg |= STAT_PC_FINGERPRINT;
              Flg_on(G.Common_flg, 0x5b);
              G.Up_eve_rtn = 12;
            }
            break;
          case 8:
            Cprint(1, (uchar *)Pc613_mes_wait, &Pc613_Mend);
            if (Pc613_Mend) {
              G.Up_eve_rtn = 9;
            }
            break;
          case 9:
            Cprint(1, (uchar *)Pc613_mes_done, &Pc613_Mend);
            if (Pc613_Mend & Pc613_Kend) {
              G.Up_eve_rtn = 10;
            }
            break;
          case 10:
            Cprint(1, (uchar *)Pc613_mes_valid, &Pc613_Mend);
            if (Pc613_Mend & Pc613_Kend) {
              G.Status_flg &= ~STAT_PC_FINGERPRINT;
              WAIT(3, Computer_exit(1));
              return;
            }
            break;
          case 11:
            WAIT(4, Computer_exit(1));
            return;
          case 12:
            WAIT(5, Computer_exit(0));
            return;
        }
        if (pCom->Moji_code == 1) {
          pCom->Moji_code = 0;
          G.Up_eve_rtn = 11;
        }
      }
      if ((Pc613_Kend & Pc613_Mend) || Pc613_Rtn_bak != G.Up_eve_rtn) {
        Pc613_Kend = Pc613_Mend = 0;
        Pc613_M1 = Pc613_M2 = 0;
      }
      Console_trans(1);
      Sprite_Trans(364);
      pCtcb->Sub_rtn = 0;
}

void Computer_init(ulong Cut_no, ulong Open_flg) {
  COM_WORK *pCom;

  pCom = pCom_work;
  switch (pCtcb->Sub_rtn2) {
    default:
      Main.Vloop = 0;
      Console_clr();
      for (Com_i = 0; Com_i < 364; Com_i++) {
        Set_sp_work(&pCom->Sp_work[Com_i], &Init_work_tbl[Com_i]);
      }
      pCom->Kx = pCom->Ky = 0;
      pCom->Cursor_disp = 0;
      pCom->nMoji = 0;
      pCom->Kcursor_disp = 0x40;
      pCom->Kcursor_add = 4;
      pCom->Key_timer = 0;
      pCom->Cut_no_old = G.Next_cut_no;
      Cut_set(Cut_no);
      pCtcb->Sub_rtn2 = 1;
      Task_sleep(1);
      break;
    case 1:
      if (Open_flg) {
        Snd_se_stad(0x2060000, 0);
        G.Up_wnd_rtn = 0;
        pCtcb->Sub_rtn2 = 2;
    case 2:
        if (Wframe_move(12, 10, 252, 139)) {
          Sprite_Trans(364);
          Task_sleep(1);
          break;
        }
      }
      pCtcb->Sub_rtn2 = 0;
      break;
  }
}

void Computer_exit(ulong Close_flg) {
  COM_WORK *pCom;

  pCom = pCom_work;
  if (pCtcb->Sub_rtn2 != 1) {
    if (!Close_flg) {
      goto exit;
    }
    Snd_se_stad(0x2070000, 0);
    G.Up_wnd_rtn = 1;
    pCtcb->Sub_rtn2 = 1;
  }
  if (Wframe_move(12, 10, 252, 139)) {
    Task_sleep(1);
    return;
  }
exit:
  G.Up_event_no = 0;
  G.Up_eve_rtn = 0;
  G.pFree_work -= COM_WORK_SIZE;
  Cut_set(pCom->Cut_no_old);
  Main.Vloop = 2;
  pCtcb->Sub_rtn2 = 0;
  Task_signal(0);
  Task_exit();
}
