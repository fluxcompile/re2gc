#ifndef MSL_FUNC_H
#define MSL_FUNC_H

#include "types.h"

struct SHI_CAMERA;

struct SHI_CAMERA *D_put_cam2d_get(long i);
long Mc_unmount(long chan);
int __abs(int);
void __assert(char *pFile, long Line, char *pExpr);
double atan(double x);
long atoi(const char *s);
void *memcpy(void *d, const void *s, ulong n);
void *memset(void *d, int c, ulong n);
double pow(double x, double y);
double sin(double x);
int sprintf(char *s, const char *fmt, ...);
void srand(ulong Seed);
char *strcat(char *dst, const char *src);
char *strchr(const char *s, int c);
int strcmp(const char *a, const char *b);
char *strcpy(char *d, const char *s);
ulong strlen(const char *s);
int strncmp(const char *s1, const char *s2, ulong n);
char *strrchr(char *str, int chr);
char *strstr(const char *s, const char *t);
void vsprintf();

#endif
