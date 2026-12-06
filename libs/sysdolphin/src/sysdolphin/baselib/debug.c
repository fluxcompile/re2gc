/* debug.h declares __assert and HSD_Panic noreturn for their callers, but the functions themselves have epilogues. */
#include <dolphin/os.h>

typedef void (*PanicCallback)(OSContext*, ...);

void HSD_Panic(const char* file, u32 line, const char* msg);
void OSFillFPUContext(OSContext* context);

static PanicCallback panicCallback;
static OSContext HSD_DebugContext;

/* OSSaveContext into HSD_DebugContext, keeping the caller's registers and LR. */
asm void HSD_DebugSaveContext(void) {
  nofralloc
  mtsprg 0, r3
  lis r3, HSD_DebugContext@ha
  addi r3, r3, HSD_DebugContext@l
  stmw r0, 0x0(r3)
  mfsprg r4, 0
  stw r4, 0xc(r3)
  mfspr r4, GQR0
  stw r4, 0x1a4(r3)
  mfspr r4, GQR1
  stw r4, 0x1a8(r3)
  mfspr r4, GQR2
  stw r4, 0x1ac(r3)
  mfspr r4, GQR3
  stw r4, 0x1b0(r3)
  mfspr r4, GQR4
  stw r4, 0x1b4(r3)
  mfspr r4, GQR5
  stw r4, 0x1b8(r3)
  mfspr r4, GQR6
  stw r4, 0x1bc(r3)
  mfspr r4, GQR7
  stw r4, 0x1c0(r3)
  mfcr r4
  stw r4, 0x80(r3)
  mflr r4
  stw r4, 0x84(r3)
  mfctr r4
  stw r4, 0x88(r3)
  mfxer r4
  stw r4, 0x8c(r3)
  mfsrr0 r4
  stw r4, 0x198(r3)
  mfsrr1 r4
  stw r4, 0x19c(r3)
  lhz r4, 0x1a2(r3)
  ori r4, r4, 0x1
  sth r4, 0x1a2(r3)
  b OSFillFPUContext
}

void __assert(const char* file, u32 line, const char* expr) {
  OSReport("assertion \"%s\" failed", expr);
  HSD_Panic(file, line, "");
}

void HSD_Panic(const char* file, u32 line, const char* msg) {
  if (panicCallback != NULL) {
    HSD_DebugSaveContext();
    OSReport("%s in %s on line %d.\n", msg, file, line);
    panicCallback(&HSD_DebugContext);
  }
  OSPanic(file, line, msg);
}

void HSD_SetPanicCallback(PanicCallback cb) {
  panicCallback = cb;
}
