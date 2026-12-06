#ifndef TRIG_H
#define TRIG_H

/* Sine and cosine of an angle in degrees, from the 0x4000-entry table. */

extern float *pSin_tbl;

#define Sin_deg(a) (pSin_tbl[((int)(182.04445f * (a)) + 2 >> 2) & 0x3FFF])
#define Cos_deg(a) (pSin_tbl[((int)(182.04445f * (a)) + 2 >> 2) + 0x1000 & 0x3FFF])

#endif
