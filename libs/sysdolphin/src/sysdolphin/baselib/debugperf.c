/* Debug display items for the frame times measured by perf.c. */
#include <stdio.h>

#include "debugdisp.h"
#include "perf.h"

static DebugItem items[6];

static f32 cpu_time = 0.0F;
static f32 draw_time = 0.0F;
static f32 total_time = 0.0F;
static f32 cpu_peak = 0.0F;
static f32 draw_peak = 0.0F;
static f32 total_peak = 0.0F;
static int cpu_peak_timer = 0;
static int draw_peak_timer = 0;
static int total_peak_timer = 0;
static f32 cpu_max = 0.0F;
static f32 draw_max = 0.0F;
static f32 total_max = 0.0F;
static int show_max = 0;

void HSD_DebugPerfUpdate(void) {
  f32 draw;
  f32 total;
  f32 cpu;

  cpu_time = cpu = HSD_PerfLastStat.cpu_time;
  draw_time = draw = HSD_PerfLastStat.draw_time;
  total_time = total = HSD_PerfLastStat.total_time;
  if (cpu_peak < cpu || cpu_peak_timer-- < 0) {
    cpu_peak = cpu;
    cpu_peak_timer = 60;
  }
  if (draw_peak < draw || draw_peak_timer-- < 0) {
    draw_peak = draw;
    draw_peak_timer = 60;
  }
  if (total_peak < total || total_peak_timer-- < 0) {
    total_peak = total;
    total_peak_timer = 60;
  }
  if (cpu_max < cpu) {
    cpu_max = cpu;
  }
  if (draw_max < draw) {
    draw_max = draw;
  }
  if (total_max < total) {
    total_max = total;
  }
}

static int nb_frames = 4;
static int show_text = 1;

void HSD_DebugPerfSetDisp(int frames, int text, int max) {
  nb_frames = frames;
  show_text = text;
  if (show_max == 0 && max != 0) {
    cpu_max = 0.0F;
    draw_max = 0.0F;
    total_max = 0.0F;
  }
  show_max = max;
}

static GXColor draw_color = { 0xFF, 0xFF, 0xFF, 0xFF };
static GXColor over_color = { 0xFF, 0x00, 0x00, 0xFF };
static GXColor cpu_color = { 0x00, 0xFF, 0x00, 0xFF };
static GXColor total_color = { 0x00, 0xFF, 0xFF, 0xFF };
static GXColor wait_color = { 0x00, 0x80, 0x80, 0xFF };
static GXColor frame_color = { 0xC0, 0xC0, 0x00, 0xFF };

DebugItem* HSD_DebugPerfGetItems(void) {
  DebugItem* item;
  int frames;
  int i;
  int n;

  n = 0;
  frames = nb_frames;
  if (frames != 0) {
    i = 0;
    items[0].type = DEBUG_ITEM_BARS;
    items[0].u.bars[i].count = 1;
    items[0].u.bars[i].color = cpu_color;
    i++;
    if (frames > 1) {
      items[0].u.bars[i].count = frames - 1 > 3 ? 3 : frames - 1;
      items[0].u.bars[i].color = frame_color;
      i++;
    }
    if (frames > 4) {
      items[0].u.bars[i].count = frames - 4;
      items[0].u.bars[i].color = over_color;
      i++;
    }
    items[0].u.bars[i].count = -1;
    items[0].next = &items[1];
    items[1].type = DEBUG_ITEM_GRADIENT;
    items[1].u.gradient[0].pos = total_time / frames;
    items[1].u.gradient[0].color = total_color;
    items[1].u.gradient[1].pos = (f32) (int) (0.9999F + total_time) / frames;
    items[1].u.gradient[1].color = wait_color;
    items[1].u.gradient[2].pos = -1.0F;
    items[1].next = &items[2];
    items[2].type = DEBUG_ITEM_GRADIENT;
    items[2].u.gradient[0].pos = draw_time / frames;
    items[2].u.gradient[0].color = draw_color;
    items[2].u.gradient[1].pos = -1.0F;
    items[2].next = &items[3];
    items[3].type = DEBUG_ITEM_GRADIENT;
    items[3].u.gradient[0].pos = cpu_time / frames;
    items[3].u.gradient[0].color = cpu_color;
    items[3].u.gradient[1].pos = -1.0F;
    items[3].next = &items[4];
    n = 4;
  }
  if (show_text != 0) {
    items[n].type = DEBUG_ITEM_TEXT;
    sprintf(items[n].u.text, "\\c00ff00%2.3f \\cffffff%2.3f \\c00ffff%2.3f  \\c00ff00%2.3f \\cffffff%2.3f \\c00ffff%2.3f",
            cpu_time, draw_time, total_time, cpu_peak, draw_peak, total_peak);
    items[n].next = &items[n + 1];
    n++;
    if (show_max != 0) {
      items[n].type = DEBUG_ITEM_TEXT;
      sprintf(items[n].u.text, "\\c00ff00%2.3f \\cffffff%2.3f \\c00ffff%2.3f", cpu_max, draw_max, total_max);
      items[n].next = &items[n + 1];
      n++;
    }
  }
  if (n == 0) {
    return NULL;
  }
  items[n - 1].next = NULL;
  return items;
}
