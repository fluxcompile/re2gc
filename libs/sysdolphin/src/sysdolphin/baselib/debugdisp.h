#ifndef SYSDOLPHIN_BASELIB_DEBUGDISP_H
#define SYSDOLPHIN_BASELIB_DEBUGDISP_H

#include "debugdraw.h"

typedef struct DebugBar {
  int count;
  GXColor color;
} DebugBar;

typedef enum DebugItemType {
  DEBUG_ITEM_TEXT,
  DEBUG_ITEM_BARS,
  DEBUG_ITEM_GRADIENT
} DebugItemType;

/* One line of the debug display. */
typedef struct DebugItem {
  struct DebugItem* next;
  int type;
  union {
    char text[0x80];
    DebugBar bars[0x10];
    DebugGradient gradient[0x10];
  } u;
} DebugItem;

typedef DebugItem* (*DebugItemFunc)(void);

void HSD_DebugDispAddFunc(DebugItemFunc func);
void HSD_DebugDispRemoveFunc(DebugItemFunc func);
void HSD_DebugDispDraw(void);

#endif
