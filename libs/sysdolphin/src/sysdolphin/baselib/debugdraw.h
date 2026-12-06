#ifndef SYSDOLPHIN_BASELIB_DEBUGDRAW_H
#define SYSDOLPHIN_BASELIB_DEBUGDRAW_H

#include <dolphin/gx/GXStruct.h>

/* One point of a debug bar: the line up to pos (0 to 1) has this color. A negative pos ends the list. */
typedef struct DebugGradient {
  f32 pos;
  GXColor color;
} DebugGradient;

void HSD_DebugDrawRect(f32 x, f32 y, f32 w, f32 h, GXColor color);
f32 HSD_DebugDrawChar(int chr, f32 x, f32 y, GXColor color);
void HSD_DebugDrawSetup(f32 w, f32 h, int width);
int HSD_DebugDrawString(char* str, f32 x, f32 y, GXColor color);
void HSD_DebugDrawGradient(DebugGradient* list, f32 x1, f32 y1, f32 x2, f32 y2);
void HSD_DebugDrawRuler(f32 x1, f32 y1, f32 x2, f32 y2, f32 count, GXColor color);

#endif
