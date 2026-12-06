#include "re2.h"
#include "tera.h"

/* Two-level sorted list of effect callbacks. */

TERA_LIST Tera_list;
long Tera_list_next_cnt;
long Tera_list_child_cnt;
long D_tera_list_D6AB8;

void Tera_list_top_set(TERA_NODE *pTop) {
  Tera_list.Flg = 0;
  Tera_list.pTop = pTop;
  Tera_list.Key = 0xff;
}

ulong Tera_list_flg_get(void) {
  return Tera_list.Flg;
}

void Tera_list_free(TERA_NODE *p) {
  if (NULL != p) {
    Tera_list_free(p->pChild);
    Tera_list_free(p->pNext);
    Tera_mem_free(p->pData);
    Tera_mem_free(p);
  }
}

void Tera_list_clr(void) {
  TERA_NODE *p;

  p = Tera_list.pTop;
  Tera_list_free(p);
  Tera_list_top_set(NULL);
}

static inline TERA_NODE *Tera_list_top(void) {
  return Tera_list.pTop;
}

static inline TERA_NODE *Tera_list_search(ushort Key) {
  TERA_NODE *pPrev;
  TERA_NODE *p;

  pPrev = NULL;
  p = NULL;
  p = Tera_list_top();
  if (NULL == p) {
    Tera_list.Flg |= 0x10;
    return p;
  }
  do {
    if (Key < p->Key) {
      break;
    }
    pPrev = p;
    p = p->pNext;
  } while (p != 0);
  return pPrev;
}

static inline TERA_NODE *Tera_list_alloc(void) {
  TERA_NODE *p;

  p = Tera_mem_alloc(sizeof(TERA_NODE));
  if (NULL != p) {
    p->pNext = NULL;
    p->pChild = NULL;
    p->Key = 0;
    p->pData = NULL;
    p->pFunc = NULL;
  } else {
    Tera_list.Flg |= 0x20;
  }
  return p;
}

static inline TERA_NODE *Tera_list_search_child(TERA_NODE *p, ushort Key) {
  TERA_NODE *pPrev;

  pPrev = NULL;
  if (NULL == p) {
    Tera_list.Flg |= 8;
    return p;
  }
  pPrev = p;
  p = p->pChild;
  while (p != 0) {
    if (Key <= p->Key) {
      break;
    }
    pPrev = p;
    p = p->pChild;
  }
  return pPrev;
}

static inline void Tera_list_insert(TERA_NODE *pPos, TERA_NODE *p) {
  TERA_NODE *pTmp;

  pTmp = NULL;
  pTmp = pPos->pNext;
  pPos->pNext = p;
  p->pNext = pTmp;
}

static inline void Tera_list_insert_child(TERA_NODE *pPos, TERA_NODE *p) {
  TERA_NODE *pTmp;

  pTmp = NULL;
  pTmp = pPos->pChild;
  pPos->pChild = p;
  p->pChild = pTmp;
}

TERA_NODE *Tera_list_node_add(ushort Key, ushort Sub) {
  long flg;
  TERA_NODE *pTop;
  TERA_NODE *pFind;
  TERA_NODE *p;
  TERA_NODE *pParent;
  TERA_NODE *pNew;
  TERA_NODE *pSub;

  flg = 0;
  pTop = NULL;
  pFind = NULL;
  p = NULL;
  pParent = NULL;
  pNew = NULL;
  pSub = NULL;
  pTop = Tera_list_top();
  if (NULL == pTop) {
    flg = 1;
  }
  p = pFind = Tera_list_search(Key);
  if (NULL == pFind) {
    flg = 1;
  } else if (Key != pFind->Key) {
    flg = 1;
  }
  if (flg == 1) {
    p = pNew = Tera_list_alloc();
    if (NULL == pNew) {
      Tera_list.Flg |= 2;
      return pNew;
    }
    if (NULL == pTop) {
      pTop = pNew;
      Tera_list_top_set(pTop);
    } else if (NULL == pFind) {
      p->pNext = pTop;
      pTop = p;
      Tera_list_top_set(p);
    } else {
      Tera_list_insert(pFind, p);
    }
    p->Key = Key;
  }
  pParent = Tera_list_search_child(p, Sub);
  pSub = Tera_list_alloc();
  if (NULL == pSub) {
    Tera_list.Flg |= 4;
    return pSub;
  }
  Tera_list_insert_child(pParent, pSub);
  pSub->Key = Sub;
  return pSub;
}

long Tera_list_entry(ushort Key, ushort Sub, void *pData, void *pFunc, ushort Type) {
  long ret;
  TERA_NODE *p;

  ret = 0;
  p = NULL;
  p = Tera_list_node_add(Key, Sub);
  if (NULL == p) {
    Tera_list.Flg |= 1;
    return ret;
  }
  ret = 1;
  p->pData = pData;
  p->pFunc = (void (*)(void *))pFunc;
  p->Type = Type;
  return ret;
}

void Tera_list_call(long Side, TERA_NODE *p) {
  char *pName;

  pName = NULL;
  if (NULL != p) {
    if (p->pNext != 0) {
      Tera_list_next_cnt++;
      Tera_list_call(0, p->pNext);
      Tera_list_child_cnt = 0;
    }
    if (p->pChild != 0) {
      Tera_list_child_cnt++;
      Tera_list_call(1, p->pChild);
    }
    if (NULL != p->pFunc) {
      pName = "func ari ";
    } else {
      pName = "func nasi";
    }
    if (NULL != p->pFunc) {
      Tera_list_child_cnt--;
      p->pFunc(p->pData);
      Tera_list.Type = p->Type;
    } else {
      Tera_list_next_cnt--;
    }
  }
}

static inline TERA_NODE *Tera_list_search_eq(ushort Key) {
  TERA_NODE *pFind;
  TERA_NODE *p;

  pFind = NULL;
  p = NULL;
  p = Tera_list_top();
  if (NULL == p) {
    Tera_list.Flg |= 0x10;
    return p;
  }
  do {
    if (Key <= p->Key) {
      pFind = p;
      break;
    }
    pFind = NULL;
    p = p->pNext;
  } while (p != 0);
  return pFind;
}

void Tera_list_draw_bg(void) {
  TERA_NODE *p;

  Tera_list_next_cnt = 0;
  Tera_list_child_cnt = 0;
  Tera_list.Type = 0xf;
  p = Tera_list_search_eq(Tera_list.Key);
  if (NULL != p) {
    Tera_list_call(0, p);
    Tera_list_free(p->pChild);
    Tera_list_free(p->pNext);
    Tera_mem_free(p->pData);
    p->pChild = NULL;
    p->pNext = NULL;
    p->pData = NULL;
    Tera_list.Type = 0xf;
  }
}

void Tera_list_draw(void) {
  TERA_NODE *p;

  Tera_list_next_cnt = 0;
  Tera_list_child_cnt = 0;
  Tera_list.Type = 0xf;
  p = Tera_list.pTop;
  Tera_list_call(0, p);
  Tera_list_clr();
  D_tera_list_D6AB8 = 0;
  Tera_list.Type = 0xf;
}
