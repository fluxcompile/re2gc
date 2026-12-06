#ifndef _tev_h_
#define _tev_h_

#include <Runtime/platform.h>

#include <sysdolphin/baselib/objalloc.h>
#include <sysdolphin/baselib/state.h>
#include <sysdolphin/baselib/texp.h>

void HSD_RenderInitAllocData(void);
HSD_ObjAllocData* HSD_RenderGetAllocData(void);
HSD_ObjAllocData* HSD_TevRegGetAllocData(void);
HSD_ObjAllocData* HSD_ChanGetAllocData(void);
void HSD_SetupChannel(HSD_Chan*);
void HSD_DisableChannel(GXChannelID chan);
void HSD_StateSetNumChans(int num);
void HSD_StateSetNumTexGens(void);
int HSD_StateGetNumTevStages(void);
int HSD_StateAssignTev(void);
void HSD_StateSetNumTevStages(void);
void HSD_SetupTevStage(HSD_TevDesc*);
int HSD_Index2TevStage(int idx);
void HSD_SetTevRegAll(void);
void _HSD_StateInvalidateColorChannel(void);
void _HSD_StateInvalidateTevStage(void);
void _HSD_StateInvalidateTevRegister(void);
void _HSD_StateInvalidateTexCoordGen(void);

/* Not in this build; still declared for sources whose callers are dead-stripped. */
void HSD_SetupChannelAll(HSD_Chan*);
void HSD_StateRegisterTexGen(int);
void HSD_StateInitTev(void);
void HSD_SetupTevStageAll(HSD_TevDesc*);

#endif
