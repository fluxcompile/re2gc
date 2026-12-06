#ifndef HEAP_H
#define HEAP_H

#include "types.h"

struct MEM_BAR;

typedef struct HeapBlk {
  struct HeapBlk *next;
  struct HeapBlk *prev;
  ulong size;
  long used;
  long pad[4];
} HeapBlk;

typedef struct {
  HeapBlk *cur;
  HeapBlk head;
} Heap;

extern Heap Sys_heap;

/* sys_heap.c */
void Sys_heap_init(Heap *h, HeapBlk *b, ulong size);
void *Sys_heap_alloc_end(Heap *h, ulong size);
void Sys_heap_report(Heap *h);
long Sys_heap_free_num(Heap *h);
long Sys_heap_used_num(Heap *h);
void Sys_heap_free(Heap *h, void *p);
void *Sys_heap_alloc(Heap *h, ulong size);

/* sys_mem.c */
void Sys_mem_report(long Lv);
void Sys_reset_code_ck(void);
void Sys_reset_ck(long Mode);
void Sys_soft_reset_ck(void);
void Sys_rand_init();
void F_Init(long Mode);
void F_CacheInit(long Num, long Size);
void *F_SystemAlloc(ulong Size);
void Sys_reset_func_set(void (*Func)(long a));
struct MEM_BAR *Sys_mem_bar_item(void);

#endif
