/* Debug heap bar, item pools and the priority task lists. */
#include "debug_print.h"
#include "gx_func.h"
#include "gx_types.h"
#include "heap.h"
#include "hsd_func.h"
#include "sys.h"

extern char Sys_task_list[];

#pragma cplusplus on
extern "C" {
long D_sys_line_10[2];
}
#pragma cplusplus off

static inline void GXPosition2f32(float x, float y) {
  GXWGFifo.f32 = x;
  GXWGFifo.f32 = y;
}

static inline void GXColor4u8(uchar r, uchar g, uchar b, uchar a) {
  GXWGFifo.u8 = r;
  GXWGFifo.u8 = g;
  GXWGFifo.u8 = b;
  GXWGFifo.u8 = a;
}

void Sys_heap_draw(Heap *h, long x, long y) {
  HeapBlk *b;
  ulong size;
  ulong x0;
  HeapBlk *top;
  ulong w;
  float M[3][4];

  size = h->head.pad[0];
  top = h->head.next;
  HSD_ClearVtxDesc();
  GXSetCurrentMtx(0);
  HSD_CObjGetViewingMtx(HSD_CObjGetCurrent(), M);
  GXLoadPosMtxImm(M, 0);
  HSD_SetupRenderMode(0x68000002);
  GXSetVtxAttrFmt(0, 9, 0, 4, 0);
  GXSetVtxAttrFmt(0, 11, 1, 5, 0);
  GXSetVtxDesc(9, 1);
  GXSetVtxDesc(11, 1);
  HSD_StateSetLineWidth(16, 5);
  HSD_StateSetPointSize(32, 5);
  b = &h->head;
  do {
    if (b->used == 0) {
      x0 = ((ulong)b - (ulong)top) / (size / 600);
      w = b->size / (size / 600);
      GXBegin(0xA8, 0, 2);
      GXWGFifo.f32 = x + x0;
      GXWGFifo.f32 = y;
      GXColor4u8(255, 255, 0, 255);
      GXWGFifo.f32 = x + x0 + w;
      GXWGFifo.f32 = y;
      GXColor4u8(255, 255, 0, 255);
    }
    if (b != &h->head && b->next != &h->head && (HeapBlk *)((char *)b + b->size) != b->next) {
      DEBUG_MES("bad size\n");
    }
    if (b->next->prev != b) {
      DEBUG_MES("bad link\n");
    }
    b = b->next;
  } while (b != &h->head);
}

#ifdef DOL
#define HEAP (&Sys_heap)

/* Same as Sys_heap_alloc on the debug heap. */
static inline void *Heap_alloc(ulong size) {
  HeapBlk *b;
  HeapBlk *nb;
  ulong rem;
  HeapBlk *n2;
  void *ret;
  HeapBlk *start;

  size = (size + 0x1F) & ~0x1F;
  b = HEAP->cur;
  start = b;
  do {
    if (b->used == 0) {
      rem = b->size - 0x20;
      if (rem >= size) {
        rem = rem - size;
        if (rem >= 0x60) {
          nb = (HeapBlk *)(size + 0x20);
          nb = (HeapBlk *)((char *)b + (ulong)nb);
          nb->used = 0;
          nb->prev = b;
          nb->next = b->next;
          nb->size = rem;
          n2 = b->next;
          n2->prev = nb;
          b->size = size + 0x20;
          b->next = nb;
        }
        b->used = 1;
        HEAP->cur = b->next;
        ret = b + 1;
        goto end;
      }
    }
    b = b->next;
  } while (b != start);
  ret = 0;
end:
  return ret;
}

/* Fixed-size item pool: a free list of Num items of Size bytes after a 4-byte link. */
typedef struct Pool {
  void **free;
  void **top;
  ulong num;
  ulong size;
} Pool;

void Pool_init(Pool *p, ulong num, ulong size);

Pool *Pool_create(ulong num, ulong size) {
  Pool *p;

  p = Heap_alloc((((size + 0x1F) & ~0x1F) + 4) * num + 0x10);
  Pool_init(p, num, size);
  return p;
}

void Pool_init(Pool *p, ulong num, ulong size) {
  void **e;
  void **n;
  ulong i;

  size = (size + 0x1F) & ~0x1F;
  p->size = size;
  p->num = num;
  e = (void **)(p + 1);
  p->top = e;
  p->free = p->top;
  for (i = 0; i < num - 1; i++) {
    n = (void **)((char *)e + (size + 4));
    *e = n;
    e = n;
  }
  *e = 0;
}
#endif

typedef struct TaskNode {
  struct TaskNode *next;
  struct TaskNode *prev;
  long (*func)(void *, long);
  struct TaskNode *pool;
} TaskNode;

#define TASK_LISTS ((TaskNode *)Sys_task_list)

static inline void *task_data(TaskNode *n) {
  n++;
  return n;
}

void *Sys_task_add_top(long idx, void *func, ulong size) {
  TaskNode *n;
  TaskNode *hn;

  n = Sys_heap_alloc(&Sys_heap, size + 0x10);
  if (n == 0) {
    return 0;
  }
  hn = TASK_LISTS[idx].next;
  n->next = TASK_LISTS[idx].next;
  n->prev = &TASK_LISTS[idx];
  hn->prev = n;
  TASK_LISTS[idx].next = n;
  n->func = func;
  n->pool = 0;
  return task_data(n);
}

void *Sys_task_add(long idx, void *func, ulong size) {
  TaskNode *n;
  TaskNode *h;
  TaskNode *hn;

  n = Sys_heap_alloc(&Sys_heap, size + 0x10);
  if (n == 0) {
    return 0;
  }
  h = TASK_LISTS[(idx + 1) % 35].prev;
  hn = h->next;
  n->next = h->next;
  n->prev = h;
  hn->prev = n;
  h->next = n;
  n->func = func;
  n->pool = 0;
  return task_data(n);
}

#ifdef DOL
static inline void *Task_link(TaskNode *ph, TaskNode *pn) {
  TaskNode *h;
  TaskNode *n;
  TaskNode *hn;

  n = pn;
  h = ph;
  hn = h->next;
  n->next = h->next;
  n->prev = h;
  hn->prev = n;
  h->next = n;
  n->func = 0;
  n->pool = 0;
  return task_data(n);
}

void Sys_task_init(void) {
  long i;
  TaskNode *n;
  TaskNode *h;

  D_sys_line_10[0] = 0;
  TASK_LISTS->next = TASK_LISTS;
  TASK_LISTS->prev = TASK_LISTS;
  TASK_LISTS->func = 0;
  TASK_LISTS->pool = 0;
  for (i = 0; i < 34; i++) {
    h = &TASK_LISTS[i];
    n = &TASK_LISTS[i] + 1;
    Task_link(h, n);
  }
}
#endif

void Sys_task_run_all(void) {
  TaskNode *n;
  TaskNode *next;
  TaskNode *head;

  n = TASK_LISTS;
  head = n;
  for (;;) {
    next = n->next;
    if (n->func != 0) {
      n->func(task_data(n), 0);
    }
    if (next == head) {
      break;
    }
    n = next;
  }
}

static inline TaskNode *task_node(void *p) {
  TaskNode *n = p;
  n--;
  return n;
}

void Sys_task_run(long start, long end) {
  TaskNode *n;
  long i;

  for (i = start; i < end; i++) {
    n = &TASK_LISTS[i];
    for (;;) {
      n = n->next;
      if (n->func == 0) {
        break;
      }
      n->func(task_data(n), 0);
    }
  }
}

void Sys_task_call(void *p) {
  TaskNode *n;

  n = task_node(p);
  if (n->func != 0) {
    n->func(task_data(n), 0);
  }
}

long Sys_task_send(long arg) {
  TaskNode *n;
  long ret;
  TaskNode *next;
  TaskNode *head;

  n = TASK_LISTS;
  ret = -1;
  D_sys_line_10[0] = 0;
  head = n;
  for (;;) {
    next = n->next;
    if (n->func != 0) {
      ret = n->func(task_data(n), arg);
    }
    if (next == head) {
      break;
    }
    n = next;
  }
  return ret;
}

static inline void Pool_free(TaskNode *pool, void *p) {
  TaskNode **q = (TaskNode **)p - 1;

  *q = pool->next;
  pool->next = (TaskNode *)q;
}

static inline void Node_unlink(TaskNode *n) {
  TaskNode *next;
  TaskNode *prev;

  next = n->next;
  prev = n->prev;
  prev->next = next;
  next->prev = prev;
}

void Sys_task_del(void *p) {
  TaskNode *n = task_node(p);

  Node_unlink(n);
  if (n->pool != 0) {
    Pool_free(n->pool, n);
  } else {
    Sys_heap_free(&Sys_heap, n);
  }
}

long Sys_task_num(void) {
  TaskNode *n;
  long cnt;
  TaskNode *head;

  n = TASK_LISTS;
  head = n;
  cnt = 0;
  for (;;) {
    n = n->next;
    if (n == head) {
      break;
    }
    if (n->func != 0) {
      cnt++;
    }
  }
  return cnt;
}
