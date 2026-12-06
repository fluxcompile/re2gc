#ifndef _DOLPHIN_PPCARCH_H
#define _DOLPHIN_PPCARCH_H
#include <dolphin/types.h>
void PPCMtmmcr0(u32 val);
void PPCMtmmcr1(u32 val);
u32 PPCMfpmc1(void);
u32 PPCMfpmc2(void);
u32 PPCMfpmc3(void);
u32 PPCMfpmc4(void);
void PPCMtpmc1(u32 val);
void PPCMtpmc2(u32 val);
void PPCMtpmc3(u32 val);
void PPCMtpmc4(u32 val);
void PPCSync(void);
#endif
