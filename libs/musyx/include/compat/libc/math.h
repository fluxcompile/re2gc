#ifndef _MATH_H
#define _MATH_H
double sqrt(double x);
double fabs(double x);
double floor(double x);
double pow(double x, double y);
// MSL's inline sqrtf: snd_math and snd3d inline it (frsqrte + three Newton steps).
extern inline float sqrtf(float x) {
  static const double _half = .5;
  static const double _three = 3.0;
  volatile float y;
  if (x > 0.0f) {
    double guess = __frsqrte((double)x);
    guess = _half * guess * (_three - guess * guess * x);
    guess = _half * guess * (_three - guess * guess * x);
    guess = _half * guess * (_three - guess * guess * x);
    y = (float)(x * guess);
    return y;
  }
  return x;
}
float powf(float x, float y);
float floorf(float x);
// MSL's inline fmodf (as in the Dolphin SDK's math.h): seq.c's SetTickDelta inlines it.
extern inline float fmodf(float x, float m) {
  float a = __fabsf(m);
  float b = __fabsf(x);
  if (a > b)
    return x;
  else {
    long long c = (long long)(x / m);
    return x - m * c;
  }
}
float sinf(float x);
float cosf(float x);
#endif
