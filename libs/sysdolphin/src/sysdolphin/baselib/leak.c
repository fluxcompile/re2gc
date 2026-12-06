#include "leak.h"

#include <dolphin/os.h>

typedef struct HSD_LeakChecker {
  u32* table;   /* 0x00 */
  u32 x04;      /* 0x04 */
  u32 used;     /* 0x08 */
  u32 capacity; /* 0x0C */
  u32 x10;      /* 0x10 */
  u32 x14;      /* 0x14 */
  u32 peak;     /* 0x18 */
  s32 x1C;      /* 0x1C */
} HSD_LeakChecker;

/* Guard words before each registered block; a footer of 8 words follows it. */
typedef struct HSD_LeakHeader {
  u32 magic[4]; /* 0x00 */
  u32 reg_idx;  /* 0x10 */
  u32 nb_reg;   /* 0x14 */
  u32 mark;     /* 0x18 */
  u32 size;     /* 0x1C */
} HSD_LeakHeader;

/* Start of the scanned range: the first object of the DOL's .data. */
extern u8 Heap_str_free[];

static HSD_LeakChecker HSD_Leak_80407B58 = { NULL, 0, 0, 0, 0, 0, 0, -1 };

/* The register/unregister/dump functions of this file are dead-stripped from the DOL, but their strings
 * stay in .data around the leak check's own. These stubs emit them in the original order. */
#ifdef MUST_MATCH
void HSD_LeakOrderData(void) {
  OSReport("now registering suspecting memory ...\n");
  OSReport("WARNING!!\n");
  OSReport("Too many memory blocks are registerd to memory checker.\n");
  OSReport("Please increase a capacity of checker.\n");
  OSReport("Non-registered memory block is specified (%p).\n");
  OSReport("leak unregister range %p %p\n");
}
#endif

u32 HSD_LeakHeadMagic = 'HEAD';
u32 HSD_LeakFootMagic = 'FOOT';

static inline void HSD_LeakReportSpaces(u32 count) {
  u32 i;

  for (i = 0; i < count; i++) {
    OSReport(" ");
  }
}

static inline int HSD_LeakCheckHeader(HSD_LeakHeader* hdr) {
  int i;

  if (hdr->reg_idx == -1 || hdr->reg_idx >= HSD_Leak_80407B58.capacity || hdr != (HSD_LeakHeader*) (HSD_Leak_80407B58.table[hdr->reg_idx] & ~1)) {
    return 0;
  }
  for (i = 0; i < 4; i++) {
    if (HSD_LeakHeadMagic != hdr->magic[i]) {
      return 0;
    }
  }
  return 1;
}

static inline u32* HSD_LeakGetFooter(HSD_LeakHeader* hdr) {
  return (u32*) ((u8*) hdr + hdr->size - 0x20);
}

static inline int HSD_LeakCheckFooter(u32* foot) {
  int i;

  for (i = 0; i < 8; i++) {
    if (HSD_LeakFootMagic != foot[i]) {
      return 0;
    }
  }
  return 1;
}

int HSD_LeakCheck(u32 indent) {
  u32* scan = (u32*) Heap_str_free;
  u32 heap_hi;
  u32 i;
  u32* scan_end;
  u32 heap_lo;
  u32* table;
  u32* table_end;
  int leak_count;

  scan_end = (u32*) (OSGetConsoleSimulatedMemSize() + 0x80000000);
  heap_lo = ((u32) Heap_str_free + 32) & 0x0FFFFFE0;
  heap_hi = OSGetPhysicalMemSize();
  leak_count = 0;

  if (HSD_Leak_80407B58.table == NULL) {
    HSD_LeakReportSpaces(indent);
    OSReport("Leak checker is not initialized.\n");
    return 0;
  }

  HSD_LeakReportSpaces(indent);
  OSReport("Begin memory leak check ...\n");
  HSD_LeakReportSpaces(indent + 2);
  OSReport("number of registered ptr: %d / %d (peak %d)\n", HSD_Leak_80407B58.used, HSD_Leak_80407B58.capacity, HSD_Leak_80407B58.peak);

  for (; scan < scan_end; scan++) {
    u32 word = *scan;
    if ((word & 3) == 0 && ((word >> 28) == 8 || (word >> 28) == 0xC)) {
      word &= 0x0FFFFFFF;
      if (word >= heap_lo && heap_hi > word) {
        HSD_LeakHeader* hdr = (HSD_LeakHeader*) ((word | 0x80000000) - 0x20);
        if (HSD_LeakCheckHeader(hdr)) {
          HSD_Leak_80407B58.table[hdr->reg_idx] |= 1;
        }
      }
    }
  }

  table = HSD_Leak_80407B58.table;
  table_end = table + HSD_Leak_80407B58.capacity;
  for (i = 0; i < HSD_Leak_80407B58.capacity; i++) {
    HSD_LeakHeader* hdr = (HSD_LeakHeader*) HSD_Leak_80407B58.table[i];
    if ((u32) hdr & 1) {
      HSD_Leak_80407B58.table[i] = (u32) hdr & ~1;
      if (!HSD_LeakCheckFooter(HSD_LeakGetFooter((HSD_LeakHeader*) HSD_Leak_80407B58.table[i]))) {
        HSD_LeakReportSpaces(indent + 2);
        OSReport("<destroyed footer> for addr (%p)\n", (u8*) hdr + 0x20);
      }
    } else if ((table > (u32*) hdr || (u32*) hdr >= table_end) && hdr != NULL) {
      if (HSD_LeakCheckHeader(hdr)) {
        leak_count++;
        HSD_LeakReportSpaces(indent + 2);
        OSReport("leak detected (%p) nb_reg (%d) mark (%08x)", (u8*) hdr + 0x20, hdr->nb_reg, hdr->mark);
        if (HSD_LeakCheckFooter(HSD_LeakGetFooter(hdr))) {
          OSReport("\n");
        } else {
          OSReport(" <destroyed footer>\n");
        }
      } else {
        HSD_LeakReportSpaces(indent + 2);
        OSReport("<destroyed header> for addr (%p)\n", (u8*) hdr + 0x20);
      }
    }
  }

  if (leak_count > 0) {
    HSD_LeakReportSpaces(indent + 2);
    OSReport("number of leaked memory: %d.\n", leak_count);
  } else {
    HSD_LeakReportSpaces(indent + 2);
    OSReport("leak is not detected.\n");
  }
  HSD_LeakReportSpaces(indent);
  OSReport("done.\n");
  return leak_count;
}

#ifdef MUST_MATCH
void HSD_LeakOrderData2(void) {
  OSReport("Dump registered pointers ...\n");
  OSReport("addr (%p) nb_reg (%d) mark (%08x) header (%s) footer (%s)\n");
  OSReport("destroyed");
  OSReport("addr (%p) <destroyed header>\n");
}
#endif
