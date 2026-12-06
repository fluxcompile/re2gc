#include "re2.h"
#include "debug_print.h"
#include "main.h"
#include "system.h"

/* Cooperative task scheduler. */

#pragma cplusplus on
extern "C" {
#ifndef DOL
long Task_flg;
long Task_no; /* running task */
#endif
TASK_WORK Task[8];
#ifndef DOL
TASK_WORK *pCtcb;
#endif
}
#pragma cplusplus off
#ifndef DOL

static void Task_idle(void) {
  Task_exit();
}

void Init_scheduler(void) {
  long i;

  for (i = 0; i < 8; i++) {
    Task[i].Status = 0;
    Task[i].Sleep_ctr = 1;
    Task[i].pPc = Task_idle;
    Task[i].Routine = 0;
    Task[i].Sub_rtn = 0;
    Task[i].Sub_rtn2 = 0;
    Task[i].unkB = 0;
    Task[i].Load_rtn = 0;
    Task[i].Room_rtn = 0;
    Task[i].Em_rtn = 0;
    Task[i].Bgm_rtn = 0;
    Task[i].unk10 = 0;
    Task[i].unk11 = 0;
    Task[i].Work[0] = 0;
    Task[i].Work[1] = 0;
    Task[i].Work[2] = 0;
    Task[i].Work[3] = 0;
  }
  Task_flg = 1;
}
#endif

#ifndef DOL
void Scheduler(void) {
  if (!(Task_flg = 0)) {
    for (Task_no = 0; Task_no < 8; Task_no++) {
      pCtcb = &Task[Task_no];
      switch (Task[Task_no].Status) {
        case 2:
          Task[Task_no].Sleep_ctr = 1;
          Task[Task_no].Routine = 0;
          Task[Task_no].Sub_rtn = 0;
          Task[Task_no].Sub_rtn2 = 0;
          Task[Task_no].unkB = 0;
          Task[Task_no].Load_rtn = 0;
          Task[Task_no].Room_rtn = 0;
          Task[Task_no].Em_rtn = 0;
          Task[Task_no].Bgm_rtn = 0;
          Task[Task_no].unk10 = 0;
          Task[Task_no].unk11 = 0;
          Task[Task_no].Work[0] = 0;
          Task[Task_no].Work[1] = 0;
          Task[Task_no].Work[2] = 0;
          Task[Task_no].Work[3] = 0;
        case 1:
          Task[Task_no].Sleep_ctr--;
          if (Task[Task_no].Sleep_ctr != 0) {
            break;
          }
        case 4:
          Task[Task_no].Stop = 0;
          Task[Task_no].Status = 0x7F;
          Task[Task_no].pPc();
          if (Task[Task_no].Status == 0x7F) {
            Task[Task_no].Status = 1;
            Task[Task_no].Sleep_ctr = 1;
          }
          break;
        case 3:
          break;
      }
    }
  }
}
#endif

#ifndef DOL
void Task_execute(ulong Level, void (*pFunc)(void)) {
  Task[Level].pPc = pFunc;
  Task[Level].Status = 2;
}

void Task_sleep(ulong Sleep_counter) {
  Task[Task_no].Sleep_ctr = (ushort)Sleep_counter;
  Task[Task_no].Status = 1;
  Task[Task_no].Stop = 1;
}

void Task_exit(void) {
  Task[Task_no].Status = 0;
  Task[Task_no].pPc = Task_idle;
  Task[Task_no].Stop = 1;
}

void Task_chain(void (*pFunc)(void)) {
  Task[Task_no].pPc = pFunc;
  Task[Task_no].Status = 2;
  Task[Task_no].Stop = 1;
}

void Task_suspend(ulong Level) {
  Task[Level].Status |= 0x40;
}

void Task_signal(ulong Level) {
  Task[Level].Status &= ~0x40;
}

ushort Task_status(ulong Level) {
  return Task[Level].Status;
}
#endif

void Load_error(char *pFile, long Line) {
  long i;

  DEBUG_PRINT("load error: %s, line %d\n", pFile, Line);
  for (i = 0; i < 8; i++) {
    Task[i].Status = 0;
    Task[i].Stop = 1;
  }
  if (Load_err == 0) {
    Load_err = 0xC;
  }
}
