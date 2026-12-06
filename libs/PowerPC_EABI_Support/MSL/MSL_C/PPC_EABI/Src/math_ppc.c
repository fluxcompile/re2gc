#include "math_ppc.h"
#include "fdlibm.h"

/* The compiler emits these in reverse order; the link order is fabs, floorf, powf, tanf, sinf, cosf. */

__declspec(weak) float acosf(float x) {
    return acos(x);
}

__declspec(weak) float cosf(float x) {
    return cos(x);
}

__declspec(weak) float sinf(float x) {
    return sin(x);
}

__declspec(weak) float tanf(float x) {
    return tan(x);
}

__declspec(weak) float powf(float x, float y) {
    return pow(x, y);
}

__declspec(weak) float floorf(float x) {
    return floor(x);
}

extern double __fabs(double);

__declspec(weak) double fabs(double x) {
    return __fabs(x);
}
