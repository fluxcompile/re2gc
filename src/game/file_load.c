#include "re2.h"
#include "debug_print.h"
#include "msl_func.h"
#include "os_func.h"
#include "os_types.h"
#include "shi_han.h"
#include "sub.h"

/* DVD file loader: reads a file in 0x8000-byte blocks and unpacks it (Adt_unpack). The format is LZ77 with static
   Huffman codes, three code tables per block (Adt_table_read). */

/* One code of a table, and one node of its decode tree (L/R: next node, or a symbol when below HUFF.n). */
typedef struct HUFF_CODE {
  ulong Code;               /* 0x0 */
  long Len;                 /* 0x4 */
} HUFF_CODE;

typedef struct HUFF_NODE {
  long unk0;                /* 0x0 */
  long unk4;                /* 0x4 */
  long L;                   /* 0x8 */
  long R;                   /* 0xC */
} HUFF_NODE;

typedef struct HUFF {
  long unk0;                /* 0x00 */
  long n;                   /* 0x04 */
  ulong *unk8;              /* 0x08 */
  HUFF_CODE *pCode;         /* 0x0C */
  HUFF_NODE *pNode;         /* 0x10 */
} HUFF;

#pragma cplusplus on
extern "C" {
long D_file_load_28620;
long D_file_load_28624;
ulong Adt_bit_buf;
long D_file_load_2862C;
long Adt_bit_cnt;
long D_file_load_28634;
long Adt_mem_flg;
char *pAdt_src;
long Adt_src_pos;
long Adt_buf_pos;
long Adt_buf_size;
DVDFileInfo Adt_fi;
uchar D_file_load_28688[0x18];
uchar Adt_buf[0x8000];
long Adt_read_size;
long Adt_file_pos;
long Adt_file_size;
uchar Adt_huff_buf[0x8000];
long Adt_huff_buf_pos;
ushort Adt_len_cnt[18];
HUFF Adt_huff_len;
HUFF Adt_huff_sym;
HUFF Adt_huff_dist;
uchar Adt_window[0x4000];
ulong Adt_block_size;
char *pAdt_dst;
long Adt_dst_pos;
uchar D_file_load_3C71C[0x1C];
}
#pragma cplusplus off

/* Builds the decode tree from a code table. */
ulong Adt_tree_make(HUFF *p) {
  ulong node;
  ulong next;
  ulong i;
  ulong j;

  node = p->n;
  next = p->n + 1;
  p->pNode[node].L = -1;
  p->pNode[node].R = -1;
  p->pNode[next].L = -1;
  p->pNode[next].R = -1;
  for (i = 0; i < p->n; i++) {
    node = p->n;
    for (j = 0; j < p->pCode[i].Len; j++) {
      if (p->pCode[i].Code & (1 << (p->pCode[i].Len - j - 1))) {
        if (j + 1 == p->pCode[i].Len) {
          p->pNode[node].R = i;
          break;
        }
        if (p->pNode[node].R != -1) {
          node = p->pNode[node].R;
        } else {
          p->pNode[node].R = next;
          p->pNode[next].L = -1;
          p->pNode[next].R = -1;
          node = next;
          next++;
        }
      } else {
        if (j + 1 == p->pCode[i].Len) {
          p->pNode[node].L = i;
          break;
        }
        if (p->pNode[node].L != -1) {
          node = p->pNode[node].L;
        } else {
          p->pNode[node].L = next;
          p->pNode[next].L = -1;
          p->pNode[next].R = -1;
          node = next;
          next++;
        }
      }
    }
  }
  return p->n;
}

/* Reads one bit, refilling the DVD buffer when it runs out. */
static inline ulong Get_bit(void) {
  if (--Adt_bit_cnt >= 0) {
    return (Adt_bit_buf >> Adt_bit_cnt) & 1;
  }
  Adt_bit_cnt = 7;
  if (Adt_mem_flg) {
    Adt_bit_buf = pAdt_src[Adt_src_pos++];
  } else {
    if (Adt_buf_pos >= Adt_buf_size) {
      if ((Adt_buf_size =
               Dvd_read(&Adt_fi, Adt_buf, Adt_read_size, Adt_file_pos, 0)) < 0) {
        return 0;
      }
      Adt_buf_pos = 0;
      Adt_file_pos += Adt_buf_size;
      if (Adt_file_size < Adt_file_pos + Adt_read_size) {
        Adt_read_size = Adt_file_size - Adt_file_pos;
      }
    }
    Adt_bit_buf = Adt_buf[Adt_buf_pos++];
  }
  return (Adt_bit_buf >> 7) & 1;
}

/* Reads n bits, most significant first. */
static inline ulong Get_bits(long n) {
  ulong v = 0;

  if (Adt_mem_flg) {
    while (n > Adt_bit_cnt) {
      n -= Adt_bit_cnt;
      v |= (Adt_bit_buf & ((1 << Adt_bit_cnt) - 1)) << n;
      Adt_bit_buf = pAdt_src[Adt_src_pos++];
      Adt_bit_cnt = 8;
    }
    Adt_bit_cnt -= n;
    return v | (((1 << n) - 1) & (Adt_bit_buf >> Adt_bit_cnt));
  }
  while (n > Adt_bit_cnt) {
    n -= Adt_bit_cnt;
    v |= (Adt_bit_buf & ((1 << Adt_bit_cnt) - 1)) << n;
    if (Adt_buf_pos >= Adt_buf_size) {
      if ((Adt_buf_size =
               Dvd_read(&Adt_fi, Adt_buf, Adt_read_size, Adt_file_pos, 0)) < 0) {
        DVDClose(&Adt_fi);
        return 0;
      }
      Adt_buf_pos = 0;
      Adt_file_pos += Adt_buf_size;
      if (Adt_file_size < Adt_file_pos + Adt_read_size) {
        Adt_read_size = Adt_file_size - Adt_file_pos;
      }
    }
    Adt_bit_buf = Adt_buf[Adt_buf_pos++];
    Adt_bit_cnt = 8;
  }
  Adt_bit_cnt -= n;
  return v | (((1 << n) - 1) & (Adt_bit_buf >> Adt_bit_cnt));
}

/* Reads a gamma-coded number: n zero bits, a one, then n bits. */
static inline long Get_gamma(void) {
  long i;
  long n;
  long v;
  long b;

  n = 0;
  v = 1;
  while (!Get_bit()) {
    n++;
  }
  for (i = 0; i < n; i++) {
    b = Get_bit();
    v = (v << 1) + b;
  }
  return v;
}

/* Walks the decode tree down to a symbol. */
static inline long Get_symbol(HUFF *p, long node) {
  do {
    if (Get_bit()) {
      node = p->pNode[node].R;
    } else {
      node = p->pNode[node].L;
    }
  } while (node >= p->n);
  return node;
}

/* Assigns the codes from the code lengths. */
static inline void Make_code(HUFF *p) {
  long Start[18];
  long i;
  long j;

  for (i = 0; i < 18; i++) {
    Start[i] = 0;
  }
  Start[1] = 0;
  for (i = 1; i <= 16; i++) {
    Start[i + 1] = (Start[i] + Adt_len_cnt[i]) << 1;
  }
  for (i = 0; i < 18; i++) {
    for (j = 0; j < p->n; j++) {
      if (i == p->pCode[j].Len) {
        p->pCode[j].Code = Start[i]++;
      }
    }
  }
}

/* Reads the three code tables. */
void Adt_table_read(void) {
  ushort Len[0x200];
  long Root;
  long Zero;
  long Cnt;
  long i;
  long Prev;
  long j;
  long Flag;

  Prev = 0;
  for (i = 0; i < Adt_huff_len.n; i++) {
    if (Get_bit()) {
      Adt_huff_len.pCode[i].Len = Prev ^ Get_gamma();
    } else {
      Adt_huff_len.pCode[i].Len = Prev;
    }
    Prev = Adt_huff_len.pCode[i].Len;
  }
  for (i = 0; i <= 16; i++) {
    Adt_len_cnt[i] = 0;
  }
  for (i = 0; i < Adt_huff_len.n; i++) {
    if (Adt_huff_len.pCode[i].Len > 16) {
      DEBUG_PRINT("bad table %x\n", Adt_buf + Adt_buf_pos);
    }
    Adt_len_cnt[Adt_huff_len.pCode[i].Len]++;
  }
  Make_code(&Adt_huff_len);
  Root = Adt_tree_make(&Adt_huff_len);
  for (i = 0; i < Adt_huff_sym.n; i++) {
    Len[i] = 0;
  }
  Flag = Get_bit();
  i = 0;
  while (i < Adt_huff_sym.n) {
    if (Flag) {
      Cnt = Get_gamma();
      for (j = 0; j < Cnt; j++) {
        Len[i + j] = (ushort)Get_symbol(&Adt_huff_len, Root);
      }
      i += Cnt;
      Flag = 0;
    } else {
      Zero = Get_gamma();
      for (j = 0; j < Zero; j++) {
        Len[i + j] = 0;
      }
      i += Zero;
      Flag = 1;
    }
  }
  Prev = 0;
  for (i = 0; i < Adt_huff_sym.n; i++) {
    Adt_huff_sym.pCode[i].Len = Prev ^ Len[i];
    Prev = Adt_huff_sym.pCode[i].Len;
  }
  for (i = 0; i <= 16; i++) {
    Adt_len_cnt[i] = 0;
  }
  for (i = 0; i < Adt_huff_sym.n; i++) {
    if (Adt_huff_sym.pCode[i].Len > 16) {
      DEBUG_PRINT("bad table %x\n", Adt_buf + Adt_buf_pos);
    }
    Adt_len_cnt[Adt_huff_sym.pCode[i].Len]++;
  }
  Make_code(&Adt_huff_sym);
  Prev = 0;
  for (i = 0; i < Adt_huff_dist.n; i++) {
    if (Get_bit()) {
      Adt_huff_dist.pCode[i].Len = Prev ^ Get_gamma();
    } else {
      Adt_huff_dist.pCode[i].Len = Prev;
    }
    Prev = Adt_huff_dist.pCode[i].Len;
  }
  for (i = 0; i <= 16; i++) {
    Adt_len_cnt[i] = 0;
  }
  for (i = 0; i < Adt_huff_dist.n; i++) {
    if (Adt_huff_dist.pCode[i].Len > 16) {
      DEBUG_PRINT("bad table %x\n", Adt_buf + Adt_buf_pos);
    }
    Adt_len_cnt[Adt_huff_dist.pCode[i].Len]++;
  }
  Make_code(&Adt_huff_dist);
}

/* Reserves the tree, code and count tables of p in the work buffer. */
static inline void Huff_alloc(HUFF *p) {
  p->pNode = (HUFF_NODE *)&Adt_huff_buf[Adt_huff_buf_pos];
  Adt_huff_buf_pos += p->n * 2 * sizeof(HUFF_NODE);
  p->pCode = (HUFF_CODE *)&Adt_huff_buf[Adt_huff_buf_pos];
  Adt_huff_buf_pos += p->n * sizeof(HUFF_CODE);
  p->unk8 = (ulong *)&Adt_huff_buf[Adt_huff_buf_pos];
  Adt_huff_buf_pos += p->n * 4;
}

/* Clears the tables of p. */
static inline void Huff_init(HUFF *p) {
  ulong i;

  for (i = 0; i < p->n; i++) {
    p->unk8[i] = 0;
    p->pCode[i].Len = 0;
    p->pCode[i].Code = 0;
    p->pNode[i].unk0 = 0;
    p->pNode[i].L = -1;
    p->pNode[i].R = -1;
    p->pNode[i].unk4 = -1;
  }
  for (; i < p->n * 2; i++) {
    p->pNode[i].unk0 = 0;
    p->pNode[i].L = -1;
    p->pNode[i].R = -1;
    p->pNode[i].unk4 = -1;
  }
}

/* The unpack loop. */
void Adt_unpack(void) {
  long Len;
  long d;
  ulong i;
  long Root_c;
  long Root_p;
  long c;
  long r;
  long Pos;

  Adt_huff_len.unk0 = 8;
  Adt_huff_len.n = 0x10;
  Huff_alloc(&Adt_huff_len);
  Adt_huff_sym.unk0 = 8;
  Adt_huff_sym.n = 0x200;
  Huff_alloc(&Adt_huff_sym);
  Adt_huff_dist.unk0 = 8;
  Adt_huff_dist.n = 0x10;
  Huff_alloc(&Adt_huff_dist);
  Huff_init(&Adt_huff_len);
  Huff_init(&Adt_huff_sym);
  Huff_init(&Adt_huff_dist);
  for (Pos = 0; Pos < sizeof(Adt_window); Pos++) {
    Adt_window[Pos] = 0;
  }
  Len = 0;
  r = 0;
  for (;;) {
    Adt_block_size = Get_bits(8);
    Adt_block_size |= Get_bits(8) << 8;
    if (Adt_block_size == 0) {
      break;
    }
    Adt_table_read();
    Root_c = Adt_tree_make(&Adt_huff_sym);
    Root_p = Adt_tree_make(&Adt_huff_dist);
    for (i = 0; i < Adt_block_size; i++) {
      c = Get_symbol(&Adt_huff_sym, Root_c);
      if (c < 0x100) {
        pAdt_dst[Adt_dst_pos++] = (char)c;
        Adt_window[r++] = (uchar)c;
        r &= 0x3fff;
      } else {
        Len = c - 0xfd;
        c = Get_symbol(&Adt_huff_dist, Root_p);
        Pos = c;
        if (Pos != 0) {
          Pos = (1 << (Pos - 1)) + Get_bits(Pos - 1);
        }
        Pos = (r - Pos - 1) & 0x3fff;
        while (--Len >= 0) {
          d = Adt_window[Pos++];
          pAdt_dst[Adt_dst_pos++] = (char)d;
          Adt_window[r++] = (uchar)d;
          r &= 0x3fff;
          Pos &= 0x3fff;
        }
      }
    }
  }
}

long D_file_load_13768 = 8;
long D_file_load_1376C = 0x4000;

long Adt_load(char *pName, void *pBuf, ulong Mode) {
  DEBUG_PRINT("load mode %d\n", Mode);
  Adt_mem_flg = 0;
  D_file_load_28620 = 0;
  D_file_load_28624 = 0;
  Adt_bit_buf = 0;
  D_file_load_2862C = 0;
  Adt_bit_cnt = 0;
  D_file_load_13768 = 8;
  D_file_load_28634 = 0;
  D_file_load_1376C = 0x4000;
  Adt_dst_pos = 0;
  Adt_buf_pos = 0;
  Adt_huff_buf_pos = 0;
  pAdt_dst = pBuf;
  Adt_file_pos = 0;
  memset(Adt_buf, 0, 0x8000);
  memset(Adt_huff_buf, 0, 0x8000);
  if (!DVDOpen(pName, &Adt_fi)) {
    return 0;
  }
  Adt_file_size = (&Adt_fi)->length;
  if (Adt_file_size > 0x8000) {
    Adt_read_size = 0x8000;
  } else {
    Adt_read_size = Adt_file_size - 4;
  }
  Adt_read_size = (Adt_read_size + 0x1f) & ~0x1f;
  if ((Adt_buf_size = Dvd_read(&Adt_fi, Adt_buf, Adt_read_size, 4, 0)) < 0) {
    DVDClose(&Adt_fi);
  } else {
    Adt_file_pos += Adt_buf_size + 4;
    if (Adt_file_size < Adt_file_pos + Adt_read_size) {
      Adt_read_size = Adt_file_size - Adt_file_pos;
    }
    Adt_unpack();
    DVDClose(&Adt_fi);
    return Adt_dst_pos;
  }
  return 0;
}

#ifndef DOL
long Adt_load_ofs(char *pName, void *pBuf, ulong Ofs, ulong Mode) {
  DEBUG_PRINT("load offset %x mode %d\n", Ofs, Mode);
  Adt_mem_flg = 0;
  D_file_load_28620 = 0;
  D_file_load_28624 = 0;
  Adt_bit_buf = 0;
  D_file_load_2862C = 0;
  Adt_bit_cnt = 0;
  D_file_load_13768 = 8;
  D_file_load_28634 = 0;
  D_file_load_1376C = 0x4000;
  Adt_dst_pos = 0;
  Adt_buf_pos = 0;
  Adt_huff_buf_pos = 0;
  pAdt_dst = pBuf;
  Ofs += 4;
  Adt_read_size = Dvd_part_read(pName, Adt_buf, Ofs, 0x7fff, 0);
  Adt_buf_size = Adt_read_size;
  Adt_unpack();
  return Adt_dst_pos;
}

long Adt_unpack_mem(void *pSrc, void *pDst) {
  Adt_mem_flg = 1;
  Adt_src_pos = 0;
  D_file_load_28620 = 0;
  D_file_load_28624 = 0;
  Adt_bit_buf = 0;
  D_file_load_2862C = 0;
  Adt_bit_cnt = 0;
  D_file_load_13768 = 8;
  D_file_load_28634 = 0;
  D_file_load_1376C = 0x4000;
  Adt_dst_pos = 0;
  Adt_buf_pos = 0;
  Adt_huff_buf_pos = 0;
  pAdt_dst = pDst;
  pAdt_src = pSrc;
  Adt_src_pos += 4;
  Adt_unpack();
  return Adt_dst_pos;
}
#endif
