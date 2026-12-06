#ifndef DEBUG_PRINT_H
#define DEBUG_PRINT_H

/* Compiled-out debug prints. The message texts are placeholders. */
#define DEBUG_PRINT(fmt, ...) (0, __VA_ARGS__)
#define DEBUG_MES(msg) (void)0
#define DEBUG_NOP() (void)0

#endif
