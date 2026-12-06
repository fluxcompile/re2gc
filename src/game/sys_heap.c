#include "common_inline.h"
#include "debug_print.h"
#include "heap.h"
#include "msl_func.h"

/* Debug heap: block allocator with free/alloc lists. */

char Heap_str_free[] = "free";
char Heap_str_alloc[] = "alloc";
char *Heap_stat_tbl[3] = {(char *)Heap_str_free, (char *)Heap_str_alloc, (char *)0x0};

#ifdef DOL

void Sys_heap_init(Heap *h, HeapBlk *b, ulong size) {
  memset(b, 0, size);
  h->head.used = 1;
  h->head.prev = b;
  h->head.next = b;
  h->head.size = 0;
  b->used = 0;
  b->prev = &h->head;
  b->next = &h->head;
  b->size = size;
  h->head.pad[0] = size;
  h->cur = b;
}
#endif

void Sys_heap_free(Heap *h, void *p) {
  HeapBlk *b;
  HeapBlk *next;
  HeapBlk *prev;
  HeapBlk *nn;

  b = (HeapBlk *)p - 1;
  prev = b->prev;
  next = b->next;
  nn = next->next;
  b->used = 0;
  h->cur = b;
  if (prev->used == 0) {
    h->cur = prev;
    prev->next = b->next;
    prev->size += b->size;
    next->prev = prev;
    b = prev;
  }
  if (next->used == 0) {
    b->next = next->next;
    b->size += next->size;
    nn->prev = b;
  }
}

#ifdef DOL
/* Frees every used block. */
void Sys_heap_free_all(Heap *h) {
  HeapBlk *b;
  HeapBlk *next;
  HeapBlk *prev;
  HeapBlk *nn;
  HeapBlk *p;

  p = &h->head;
  for (;;) {
    p = p->next;
    if (p == &h->head) {
      break;
    }
    if (p->used == 0) {
      continue;
    }
    b = p;
    prev = b->prev;
    next = b->next;
    nn = next->next;
    b->used = 0;
    h->cur = b;
    if (prev->used == 0) {
      h->cur = prev;
      prev->next = b->next;
      prev->size += b->size;
      next->prev = prev;
      b = prev;
    }
    if (next->used == 0) {
      b->next = next->next;
      b->size += next->size;
      nn->prev = b;
    }
    p = &h->head;
  }
}
#endif

void *Sys_heap_alloc(Heap *h, ulong size) {
  HeapBlk *b;
  HeapBlk *nb;
  ulong rem;
  HeapBlk *n2;
  void *ret;
  HeapBlk *start;

  size = (size + 0x1F) & ~0x1F;
  b = h->cur;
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
        h->cur = b->next;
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

void *Sys_heap_alloc_end(Heap *h, ulong size) {
  HeapBlk *b;
  HeapBlk *best;
  ulong max;
  HeapBlk *n2;

  max = 0;
  size = (size + 0x1F) & ~0x1F;
  b = &h->head;
  best = 0;
  do {
    if (b->used == 0 && max < b->size) {
      max = b->size;
      best = b;
    }
    b = b->next;
  } while (b != &h->head);
  if (best == 0 || max < size + 0x40) {
    return 0;
  }
  b = (HeapBlk *)((char *)best + max - size - 0x20);
  b->used = 1;
  b->prev = best;
  b->next = best->next;
  b->size = size + 0x20;
  n2 = best->next;
  n2->prev = b;
  best->size = max - size - 0x20;
  best->next = b;
  return b + 1;
}

void Sys_heap_report(Heap *h) {
  volatile HeapBlk *b;
  HeapBlk *b2;
  HeapBlk *b3;
  ulong max;
  ulong max2;
  long nfree;
  long nalloc;

  nfree = 0;
  nalloc = 0;
  b = &h->head;
  do {
    b->next;
    b->prev;
    b->size;
    Heap_stat_tbl[b->used];
    switch (b->used) {
    case 0:
      nfree++;
      break;
    case 1:
      nalloc++;
      break;
    default:
      DEBUG_MES("bad block\n");
      break;
    }
    if (b == h->cur) {
      (void)0;
    }
    if (b != &h->head && b->next != &h->head && (char *)b + b->size != (char *)b->next) {
      DEBUG_MES("bad size\n");
    }
    if (b->next->prev != b) {
      DEBUG_MES("bad link\n");
    }
    b = b->next;
  } while (b != &h->head);
  max = 0;
  b2 = &h->head;
  do {
    if (b2->used == 0 && max < b2->size - 0x40) {
      max = b2->size - 0x40;
    }
    b2 = b2->next;
  } while (b2 != &h->head);
  max2 = 0;
  b3 = &h->head;
  do {
    if (b3->used == 0 && max2 < b3->size - 0x40) {
      max2 = b3->size - 0x40;
    }
    b3 = b3->next;
  } while (b3 != &h->head);
  DEBUG_PRINT("free %d alloc %d\n", nfree, nalloc);
}

long Sys_heap_free_num(Heap *h) {
  HeapBlk *b;
  long nfree;
  long nalloc;

  nfree = 0;
  nalloc = 0;
  b = &h->head;
  do {
    switch (b->used) {
    case 0:
      nfree++;
      break;
    case 1:
      nalloc++;
      break;
    default:
      *(long *)1 = 0;
      break;
    }
    if (b != &h->head && b->next != &h->head && (char *)b + b->size != (char *)b->next) {
      DEBUG_MES("bad size\n");
    }
    if (b->next->prev != b) {
      DEBUG_MES("bad link\n");
    }
    b = b->next;
  } while (b != &h->head);
  return nfree;
}

long Sys_heap_used_num(Heap *h) {
  HeapBlk *b;
  long nalloc;
  long nfree;

  nfree = 0;
  nalloc = 0;
  b = &h->head;
  do {
    switch (b->used) {
    case 0:
      nfree++;
      break;
    case 1:
      nalloc++;
      break;
    default:
      *(long *)1 = 0;
      break;
    }
    if (b != &h->head && b->next != &h->head && (char *)b + b->size != (char *)b->next) {
      DEBUG_MES("bad size\n");
    }
    if (b->next->prev != b) {
      DEBUG_MES("bad link\n");
    }
    b = b->next;
  } while (b != &h->head);
  return nalloc;
}
