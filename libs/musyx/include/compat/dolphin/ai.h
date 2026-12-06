#ifndef _DOLPHIN_AI_H
#define _DOLPHIN_AI_H
#include <dolphin/types.h>
typedef void (*AIDCallback)(void);
AIDCallback AIRegisterDMACallback(AIDCallback callback);
void AIInitDMA(u32 start_addr, u32 length);
void AIStartDMA(void);
void AIStopDMA(void);
#endif
