#include "re2.h"
#include "libgte.h"
#include "main.h"

#pragma fp_contract on

#define ATAN_IDX(r) ((2048.0f * (r)) > 0.0f ? (long)(2048.0f * (r) + 0.5f) : (long)(2048.0f * (r) - 0.5f))

static float Atan_scale(float r) {
  return 2048.0f * r;
}

static inline long Atan_tbl(long i) {
  return pAtan_tbl[i];
}

long Atan2_ang(float y, float x) {
  if (y >= 0.0f) {
    if (x >= 0.0f) {
      if (y >= x) {
        if (0.0f == y) {
          return 0;
        }
        return 0x4000 - Atan_tbl(ATAN_IDX(x / y));
      }
      if (0.0f == x) {
        return 0x4000;
      }
      return Atan_tbl(ATAN_IDX(y / x));
    }
    if (y >= -x) {
      if (0.0f == y) {
        return 0;
      }
      return Atan_tbl(ATAN_IDX(-x / y)) + 0x4000;
    }
    return 0x8000 - Atan_tbl(ATAN_IDX(y / -x));
  }
  if (x >= 0.0f) {
    if (0.0f == x) {
      return -0x4000;
    }
    if (-y >= x) {
      return Atan_tbl(ATAN_IDX(x / -y)) - 0x4000;
    }
    return -Atan_tbl(ATAN_IDX(-y / x));
  }
  if (-y >= -x) {
    return -0x4000 - Atan_tbl(ATAN_IDX(-x / -y));
  }
  return Atan_tbl(ATAN_IDX(-y / -x)) - 0x8000;
}
