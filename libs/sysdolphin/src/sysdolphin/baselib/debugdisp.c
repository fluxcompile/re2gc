/* Debug display: registered callbacks return lists of items (text, bars, gradients), drawn one below the other. */
#include "debugdisp.h"

#include <string.h>

#include "list.h"
#include "memory.h"

typedef struct DebugFunc {
  DebugItemFunc func;
  int pri;
} DebugFunc;

static HSD_SList* func_list;

void HSD_DebugDispAddFunc(DebugItemFunc func) {
  HSD_SList* prev = NULL;
  HSD_SList* list;
  DebugFunc* data;

  for (list = func_list; list != NULL; list = list->next) {
    data = list->data;
    if (func == data->func) {
      return;
    }
    if (data->pri <= 0x80) {
      prev = list;
    }
  }
  data = HSD_MemAlloc(sizeof(DebugFunc));
  data->func = func;
  data->pri = 0x80;
  if (prev != NULL) {
    HSD_SListAllocAndAppend(prev, data);
  } else {
    func_list = HSD_SListAllocAndPrepend(func_list, data);
  }
}

void HSD_DebugDispRemoveFunc(DebugItemFunc func) {
  HSD_SList* list;
  HSD_SList* prev = NULL;

  for (list = func_list; list != NULL; list = list->next) {
    DebugFunc* data = list->data;

    if (func == data->func) {
      HSD_Free(data);
      if (prev != NULL) {
        prev->next = HSD_SListRemove(list);
      } else {
        func_list = HSD_SListRemove(list);
      }
      return;
    }
    prev = list;
  }
}

static inline int CountBars(DebugItem* item) {
  int total = 0;
  int i;

  for (i = 0; item->u.bars[i].count > 0; i++) {
    total += item->u.bars[i].count;
  }
  return total;
}

static inline int CountChars(char* text) {
  int count;
  int len;
  int i;

  if (text == NULL) {
    return 0;
  }
  count = 0;
  len = strlen(text);
  for (i = 0; i < len; i++) {
    if (text[i] != '\\') {
      count++;
    } else {
      switch (text[++i]) {
      case 'c':
      case 'C':
        i += 6;
        break;
      }
    }
  }
  return count;
}

void HSD_DebugDispDraw(void) {
  static GXColor bg_color = { 0x40, 0x40, 0x40, 0x00 };
  GXColor color = { 0xFF, 0xFF, 0xFF, 0xFF };
  f32 line;
  f32 x;
  f32 prev_x;
  f32 y;
  int count;
  int i;
  int col;
  int first;
  HSD_SList* list;
  DebugItem* item;

  col = 60;
  first = 1;
  line = 1.0F;
  for (list = func_list; list != NULL; list = list->next) {
    for (item = ((DebugFunc*) list->data)->func(); item != NULL; item = item->next) {
      if (first) {
        if (bg_color.a != 0) {
          HSD_DebugDrawSetup(10.0F, 10.0F, 6);
          HSD_DebugDrawRect(-10.0F, 5.0F, 620.0F, 10.0F, bg_color);
        }
        first = 0;
      }
      switch (item->type) {
      case DEBUG_ITEM_TEXT:
        count = CountChars(item->u.text);
        if (col + count > 60) {
          line -= 1.0F;
          col = 0;
          if (bg_color.a != 0) {
            HSD_DebugDrawRect(-10.0F, 10.0F * line - 5.0F, 620.0F, 10.0F, bg_color);
          }
        }
        HSD_DebugDrawSetup(10.0F, 10.0F, 6);
        HSD_DebugDrawString(item->u.text, col * 10, 10.0F * line, color);
        col += count + 2;
        break;
      case DEBUG_ITEM_GRADIENT:
        if (col != 0) {
          line -= 0.5;
          if (bg_color.a != 0) {
            HSD_DebugDrawRect(-10.0F, 10.0F * line - 5.0F, 620.0F, 5.0F, bg_color);
          }
        }
        HSD_DebugDrawSetup(10.0F, 10.0F, 24);
        y = 10.0F * line + 2.0F;
        HSD_DebugDrawGradient(item->u.gradient, 0.0F, y, 600.0F, y);
        col = 60;
        break;
      case DEBUG_ITEM_BARS:
        count = CountBars(item);
        if (count > 0) {
          if (col != 0) {
            line -= 0.5;
            if (bg_color.a != 0) {
              HSD_DebugDrawRect(-10.0F, 10.0F * line - 5.0F, 620.0F, 5.0F, bg_color);
            }
          }
          HSD_DebugDrawSetup(10.0F, 10.0F, 12);
          y = 10.0F * line + 2.0F;
          x = 0.0F;
          for (i = 0; item->u.bars[i].count > 0; i++) {
            prev_x = x;
            x += 600.0F / count * item->u.bars[i].count;
            HSD_DebugDrawRuler(prev_x, y, x, y, item->u.bars[i].count, item->u.bars[i].color);
          }
          col = 60;
        }
        break;
      }
    }
  }
}
