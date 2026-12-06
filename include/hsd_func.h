#ifndef HSD_FUNC_H
#define HSD_FUNC_H

#include "gx_types.h"

struct HSD_COBJ;
struct MEM_INFO;

extern ulong HSD_RandMax;
extern ulong *HSD_RandSeedPtr;

extern VI_DATA HSD_VIData;

void *HSD_AllocateFifo(ulong Size);
void *HSD_AllocateXFB(long a, void *pMode);
struct HSD_COBJ *HSD_CObjAlloc(void);
void HSD_CObjEndCurrent(void);
void *HSD_CObjGetCurrent();
void HSD_CObjGetScissor(struct HSD_COBJ *c, ushort *sc);
void HSD_CObjGetViewingMtx();
void HSD_CObjGetViewportf(struct HSD_COBJ *c, float *vp);
long HSD_CObjSetCurrent(struct HSD_COBJ *c);
void HSD_CObjSetEyePosition(struct HSD_COBJ *c, Vec *v);
void HSD_CObjSetFar(struct HSD_COBJ *c, float f);
void HSD_CObjSetFlags(struct HSD_COBJ *c, ulong f);
void HSD_CObjSetInterest(struct HSD_COBJ *c, Vec *v);
void HSD_CObjSetNear(struct HSD_COBJ *c, float n);
void HSD_CObjSetOrtho(struct HSD_COBJ *c, float t, float b, float l, float r);
void HSD_CObjSetProjectionType(struct HSD_COBJ *c, long t);
void HSD_CObjSetRoll(struct HSD_COBJ *c, float r);
void HSD_CObjSetScissorx4(struct HSD_COBJ *c, long l, long r, long t, long b);
void HSD_CObjSetViewportfx4(struct HSD_COBJ *c, float l, float r, float t, float b);
void HSD_ClearVtxDesc();
void HSD_DebugDispAddFunc(void (*Func)(void));
void HSD_DebugDispDraw(void);
void HSD_DebugDispRemoveFunc(void (*Func)(void));
void HSD_DebugPerfGetItems(void);
void HSD_DebugPerfSetDisp(long a, long b, long c);
void HSD_DebugPerfUpdate(void);
void HSD_GXSetFifoObj(void);
void *HSD_GetHeap(void);
struct MEM_INFO *HSD_GetMemReport(void);
void HSD_InitComponent(void);
void HSD_Init_803755A8(void);
void HSD_LeakCheck(long a);
ulong HSD_ObjAllocGetFreeSize(void);
ulong HSD_ObjAllocGetTotalSize(void);
ulong HSD_ObjAllocGetUsedSize(void);
void HSD_ObjDumpStat(void);
void HSD_ObjGetHeapInfo(ulong *a, ulong *b);
ulong HSD_ObjGetHeapRemain(void);
void HSD_PadFlushQueue(long a);
uchar HSD_PadGetRawQueueCount();
void HSD_PadInit(long n, void *a, long b, void *c);
void HSD_PadRenewCopyStatus(void);
void HSD_PadRenewMasterStatus(void);
void HSD_PadRenewRawStatus(void);
void HSD_PadReset(void);
void HSD_PadRumbleOffN(long n);
void HSD_PadRumbleOn(long n);
void HSD_PadRumbleRemoveAll(void);
void HSD_PadSetQueueType(long a);
void HSD_PerfInitStat(void);
void HSD_PerfSetCPUTime(void);
void HSD_PerfSetDrawTime(void);
void HSD_PerfSetStartTime(void);
void HSD_PerfSetTotalTime(void);
long HSD_Rand(void);
void HSD_Rumble_80378524(long n);
void HSD_SetInitParameter(long Param, ...);
void HSD_SetupRenderMode();
void HSD_StartRender(long a);
void HSD_StateInvalidate(long a);
void HSD_StateSetLineWidth();
void HSD_StateSetPointSize();
void HSD_VICopyXFBAsync(long a);
long HSD_VIGetEFBDrawEnable(void);
void HSD_VISetBlack(long a);
void HSD_VISetConfigure(GXRenderModeObj *rmode);
void HSD_VISetEFBDrawDone(void);
void HSD_VISetUserPostRetraceCallback(void (*Func)(void));
void HSD_VISetUserPreRetraceCallback(long a);
void HSD_VISetXFBDrawDone(void);
void HSD_ZListSetSortMode(long a, long b);
void hsdDumpClassStat(long a, long b, long c);

#endif
