#include "re2.h"
#include "debug_print.h"
#include "heap.h"
#include "os_func.h"
#include "sys.h"

void _prolog(void) {
  Rel_main(0, 0);
}

void _epilog(void) {
}

void _unresolved(void) {
  ulong *p;
  ulong i;

  i = 0;
  p = OSGetStackPointer();
  while (p && (ulong)p != 0xffffffff && i++ < 0x10) {
    DEBUG_PRINT("%08x: %08x %08x\n", p, p[0], p[1]);
    p = (ulong *)*p;
  }
}

void Rel_main(long argc, char **argv) {
  Sys_conf_init(&Sys_conf);
  Sys_work.Sys_mode = 2;
  Sys_work.Exit_code = 0;
  while (Sys_work.Sys_mode != 3) {
    switch (Sys_work.Sys_mode) {
    default:
      Sys_work.Sys_mode = 2;
      break;
    case 0:
      Sys_menu_main(0);
      break;
    case 1:
      switch (Sys_work.Sub_mode) {
      case 0:
        Shiba_main(0);
        break;
      case 1:
        Emd_test_main(0);
        break;
      case 2:
        Satoh_main(0);
        break;
      case 3:
        Spr_test_main(0);
        break;
      }
      if (Sys_work.unk50) {
        Sys_work.unk50 = 0;
        Sys_work.Sub_mode = 2;
      }
      switch (Sys_work.Exit_code) {
      case 2:
        Sys_work.Sys_mode = 3;
        break;
      }
      break;
    case 2:
      Bio2_main();
      break;
    }
  }
}

long Sys_menu_main(long a) {
  SYS_MENU Menu;

  DEBUG_PRINT("system menu %d", a);
  Menu.State = 0;
  Sys_mem_report(3);
  Sys_debug_init(0);
  Sys_vi_start();
  Sys_work.Routine = 0;
  Sys_work.unk50 = 0;
  while (Sys_work.Routine >= 0) {
    Sys_work.Frame_rest = Sys_frame_wait(0);
    Dvd_queue_main(0);
    while (Sys_work.Frame_rest != 0) {
      Pad_status_read();
      Sys_menu_move(&Menu, 0);
      Sys_task_run(0, 5);
      Sys_task_run(5, 0x1e);
      Sys_work.Frame_rest--;
    }
    Sys_render(0);
  }
  Sys_vi_stop();
  Sys_debug_exit();
  return Sys_work.Routine;
}

long Sys_menu_move(SYS_MENU *pW, ulong Flg) {
  MENU *pM;

  pM = &pW->Menu;
  if (Flg) {
    return 0;
  }
  switch (pW->State) {
  case 0:
    pW->Exit = 0;
    Menu_init(pM, (long (*)(void *, ushort))Sys_menu_item, 6);
    pW->Sys_mode = Sys_conf.Sys_mode;
    pW->Sub_mode = Sys_conf.Sub_mode;
    pW->Country = Sys_work.Country;
    pW->Language = Sys_work.Language;
    pW->File_mode = F_GetMode();
    pW->Debug = Sys_conf.Debug;
    pM->Cur = 2;
    pW->State++;
    break;
  case 1:
    Menu_move(pM);
    if (Pad_status_all.Down & PAD_BUTTON_START) {
      pW->State = 0xf0;
      pW->Exit = 0;
    }
    break;
  case 0xf0:
    if (pW->Exit == 0) {
      Sys_work.Sys_mode = pW->Sys_mode;
      Sys_work.Sub_mode = pW->Sub_mode;
    }
    Sys_conf.Sys_mode = pW->Sys_mode;
    Sys_conf.Sub_mode = pW->Sub_mode;
    pW->State++;
  case 0xf1:
    pW->State = -1;
    Sys_work.Exit_code = pW->Exit;
    Sys_work.Routine = -1;
    break;
  }
  return 0;
}

long Sys_menu_item(SYS_MENU *pW, ushort Msg) {
  SYS_MENU *pW2;
  OSCalendarTime Td;
  long i;

  pW2 = pW;
  switch (Msg) {
  case 0x100:
    Dbg_printf("    START MENU\n\n");
    break;
  case 1:
    Menu_val_change(&pW->Sys_mode, 0, 3, 1);
    Sys_work.Sys_mode = pW->Sys_mode;
    break;
  case 0x101:
    Dbg_printf("SYS MODE  ");
    switch (pW->Sys_mode) {
    case 0:
      Dbg_printf("DEBUG\n");
      break;
    case 1:
      Dbg_printf("TEST\n");
      break;
    case 2:
      Dbg_printf("BIO2_MAIN\n");
      break;
    case 3:
      Dbg_printf("EXIT\n");
      break;
    }
    break;
  case 2:
    switch (pW->Sys_mode) {
    case 1:
      Menu_val_change(&pW->Sub_mode, 0, 3, 1);
      break;
    }
    break;
  case 0x102:
    Dbg_printf("SUB MODE  ");
    switch (pW->Sys_mode) {
    case 1:
      switch (pW->Sub_mode) {
      case 0:
        Dbg_printf("SHIBA\n");
        break;
      case 1:
        Dbg_printf("NISHIDA\n");
        break;
      case 2:
        Dbg_printf("SATOH\n");
        break;
      case 3:
        Dbg_printf("TERA\n");
        break;
      }
      break;
    default:
      Dbg_printf("--------\n");
      break;
    }
    Dbg_printf("\n");
    break;
  case 3:
    if (Menu_val_change(&pW->Country, 0, 3, 1)) {
      Sys_work.Country = pW->Country;
    }
    break;
  case 0x103:
    Dbg_printf("COUNTRY   ");
    switch (pW->Country) {
    case 0:
      Dbg_printf("JAPAN\n");
      break;
    case 1:
      Dbg_printf("USA\n");
      break;
    case 2:
      Dbg_printf("EURO\n");
      break;
    case 3:
      Dbg_printf("ASIA\n");
      break;
    }
    break;
  case 4:
    if (Menu_val_change(&pW->Language, 0, 1, 1)) {
      Sys_work.Language = pW->Language;
    }
    break;
  case 0x104:
    Dbg_printf("LANGUAGE  ");
    switch (pW->Language) {
    case 0:
      Dbg_printf("JAPANESE\n");
      break;
    case 1:
      Dbg_printf("ENGLISH\n");
      break;
    }
    break;
  case 5:
    if (Menu_val_change(&pW->File_mode, 0, 2, 1)) {
      F_CacheClear();
      F_SetMode(pW->File_mode);
      switch (pW->File_mode) {
      case 0:
      case 1:
      case 2:
        break;
      }
    }
    break;
  case 0x105:
    Dbg_printf("FILEMODE  ");
    switch (pW->File_mode) {
    case 0:
      Dbg_printf("PC READ\n");
      break;
    case 1:
      Dbg_printf("DVD READ\n");
      break;
    case 2:
      Dbg_printf("ROM READ\n");
      break;
    }
    break;
  case 6:
    Menu_val_change(&pW->Debug, 0, 99, 1);
    Sys_conf.Debug = pW->Debug;
    break;
  case 0x106:
    Dbg_printf("DEBUG     %d\n", pW->Debug);
    break;
  case 0x1ff:
    Dbg_printf("\n");
    Sys_mem_info_print();
    Dbg_printf("MEMORY : %d %d\n", Sys_heap_used_num(&Sys_heap), Sys_heap_free_num(&Sys_heap));
    Dbg_printf("TASK   : %d\n", Sys_task_num());
    Dbg_printf("FCACHE : %d\n", F_CacheGetNum());
    for (i = 0; i < 4; i++) {
      Pad_status_print(&Pad_status[i]);
    }
    OSTicksToCalendarTime(OSGetTime(), &Td);
    Dbg_printf("%4d/%2d/%2d(%d) %2d:%2d:%2d %3d%3d\n", Td.year, Td.mon + 1, Td.mday, Td.wday, Td.hour, Td.min,
              Td.sec, Td.msec, Td.usec);
    break;
  default:
    return 1;
  }
  return 0;
}
