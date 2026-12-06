/* HVQM4 video decoder (main.dol .text 0x800A9B58-0x800AEFB0) */

#include <dolphin/types.h>

typedef struct {
  u32 *ptr;
  u32 size;
  u32 word;
  s32 bit;
} BitBuffer;

typedef struct {
  s32 pos;
  s32 root;
  s32 node[2][0x200];
} HuffTree;

typedef struct {
  BitBuffer buf;
  HuffTree *tree;
} HuffBuffer;

typedef struct {
  u8 dc;
  u8 type;
} BlockInfo;

typedef struct {
  BlockInfo *border;
  BlockInfo *payload;
  u16 h_blocks, v_blocks, h_blocks_safe, v_blocks_safe;
  u16 block_ofs[4];
  u32 pixel_ofs[4];
  u16 width, height;
  u32 size;
  u8 h_shift, v_shift, pb_w, pb_h, pb_num;
} Plane;

typedef struct {
  Plane plane[3];
  HuffTree tree[6];
  HuffBuffer dc[3];
  HuffBuffer dc_run[3];
  HuffBuffer scale[3];
  HuffBuffer type[2];
  HuffBuffer type_run[2];
  BitBuffer fix[3];
  HuffBuffer mv_h, mv_v;
  HuffBuffer mb_proc, mb_type;
  u16 nest_w, nest_h;
  u8 landscape;
  u8 nest[70 * 38];
  s32 dc_max, dc_min;
  u8 unk_shift, dc_shift;
  u8 mv[2][2];
} Work;

typedef struct {
  Work *work;
  u16 width, height;
  u8 h_samp, v_samp;
} SeqObj;

typedef struct {
  u16 width, height;
  u8 h_samp, v_samp;
} VideoInfo;

typedef struct {
  s32 plane;
  BlockInfo *top, *cur, *bottom;
  BlockInfo next, this;
  u8 left;
} IntraRow;

typedef struct {
  s32 run, dc;
  BlockInfo *cur, *row;
  u8 *dst, *cur_dst, *ref, *ref1, *ref2;
  u16 h_step;
  s32 v_step, h_blk, v_blk;
} McPlane;

typedef struct {
  u8 dc_shift, unk_shift, mv[2][2], pad[2];
  u32 ofs[17];
} BFrame;

typedef struct {
  u8 dc_shift, unk_shift;
  u16 pad, nest_x, nest_y;
  u32 ofs[16];
} IFrame;

void init_global_constants(void);
void setHVQPlaneDesc(SeqObj *seq, s32 n, u8 h, u8 v);
s16 _readTree(HuffTree *t, BitBuffer *b);
void Ipic_BasisNumDec(Work *w);
void IpicDcvDec(Work *w);
void MakeNest(Work *w, s32 x, s32 y);
void WeightImBlock(u8 *dst, s32 stride, u8 value, u8 top, u8 bottom, u8 left, u8 right);
void IntraAotBlock(Work *w, u8 *dst, s32 stride, u8 value, u8 type, s32 plane);
s32 GetAotBasis(Work *w, u8 *dst, s32 *sum, u8 *nest, s32 stride, s32 plane);
void IpicBlockDec(Work *w, u8 *dst, s32 stride, IntraRow *a);
void IpicLineDec(Work *w, u8 *dst, s32 stride, IntraRow *a, s32 n);
void IpicPlaneDec(Work *w, s32 c, u8 *dst);
void initMCHandler(Work *w, McPlane *m, u8 *dst, u8 *ref1, u8 *ref2);
void MotionComp(Work *w, McPlane *m, s32 x, s32 y);
void _MotionComp_00(u8 *dst, s32 dstride, u8 *src, s32 stride);
void _MotionComp_10(u8 *dst, s32 dstride, u8 *src, s32 stride);
void _MotionComp_01(u8 *dst, s32 dstride, u8 *src, s32 stride);
void _MotionComp_11(u8 *dst, s32 dstride, u8 *src, s32 stride);
void decode_PB_cc(Work *w, McPlane *m, s32 proc, s32 type);
void PrediAotBlock(Work *w, u8 *dst, u8 *src, s32 stride, u8 type, u8 *nest, s32 nstride, s32 plane, s32 hx, s32 hy);
s32 GetMCAotBasis(Work *w, u8 *dst, s32 *sum, u8 *nest, s32 stride, s32 plane);
void MCBlockDecMCNest(Work *w, McPlane *m, s32 x, s32 y);
void MCBlockDecDCNest(Work *w, McPlane *m);
void spread_PB_descMap(SeqObj *seq, McPlane *m);
void BpicPlaneDec(SeqObj *seq, u8 *dst, u8 *ref1, u8 *ref2);
void HVQM4InitDecoder(void);
void HVQM4InitSeqObj(SeqObj *seq, VideoInfo *info);
u32 HVQM4BuffSize(SeqObj *seq);
void HVQM4SetBuffer(SeqObj *seq, Work *w);
void HVQM4DecodeIpic(SeqObj *seq, IFrame *f, u8 *dst);
void HVQM4DecodePpic(SeqObj *seq, BFrame *f, u8 *dst, u8 *ref1);
void HVQM4DecodeBpic(SeqObj *seq, BFrame *f, u8 *dst, u8 *ref1, u8 *ref2);

static u8 clipTable[0x200]; /* clamps -0x80..0x17F to 0..0xFF */
static s32 divTable[0x10]; /* 0x1000 / (n * 16) * 16 */
static s32 mcdivTable[0x200]; /* 0x1000 / n */
static const s32 mcbtypetrans[2][3] = { { 1, 2, 0 }, { 2, 0, 1 } };
static s32 readTree_signed; /* Huffman leaves are signed */
static s32 readTree_scale; /* left shift of Huffman leaves */

#define CLIP (clipTable + 0x80)

static inline u8 Clamp(int v) {
  if (v < 0) {
    return 0;
  }
  if (v > 0xff) {
    return 0xff;
  }
  return v;
}

/* 0x800A9B58: fill the clamp and division tables */
void init_global_constants(void) {
  int i, v;
  for (i = 0, v = -0x80; i < 0x200; i++, v++) {
    clipTable[i] = Clamp(v);
  }
  divTable[0] = 0;
  for (i = 1; i < 0x10; i++) {
    divTable[i] = 0x1000 / (i * 16) << 4;
  }
  mcdivTable[0] = 0;
  for (i = 1; i < 0x200; i++) {
    mcdivTable[i] = 0x1000 / i;
  }
}

/* 0x800A9EB8: set up plane n for its chroma subsampling */
void setHVQPlaneDesc(SeqObj *seq, s32 n, u8 h, u8 v) {
  Plane *p = &seq->work->plane[n];
  s32 ofs;
  p->h_shift = h == 2 ? 1 : 0;
  p->width = seq->width >> p->h_shift;
  p->v_shift = v == 2 ? 1 : 0;
  p->height = seq->height >> p->v_shift;
  p->size = p->width * p->height;
  p->pb_w = 2 >> p->h_shift;
  p->pb_h = 2 >> p->v_shift;
  p->pb_num = p->pb_w * p->pb_h;
  p->h_blocks = seq->width / (h * 4);
  p->v_blocks = seq->height / (v * 4);
  p->h_blocks_safe = p->h_blocks + 2;
  p->v_blocks_safe = p->v_blocks + 2;
  p->block_ofs[0] = 0;
  p->block_ofs[3] = 1;
  ofs = p->h_blocks_safe;
  p->block_ofs[1] = ofs;
  p->block_ofs[2] = ofs + 1;
  p->pixel_ofs[0] = 0;
  p->pixel_ofs[3] = 4;
  ofs = p->width * 4;
  p->pixel_ofs[1] = ofs;
  p->pixel_ofs[2] = ofs + 4;
}

/* 0x800AA704: read one bit */
static inline s32 getBit(BitBuffer *b) {
  u32 word;
  s32 bit;
  if ((bit = b->bit) < 0) {
    word = b->word = *b->ptr++;
    bit = 31;
  } else {
    word = b->word;
  }
  word = (word >> bit) & 1;
  b->bit = bit - 1;
  return word;
}

/* 0x800AA744: read a Huffman code */
static inline s32 decodeHuff(HuffBuffer *b) {
  BitBuffer *buf = &b->buf;
  HuffTree *t = b->tree;
  s32 n = t->root;
  while (n >= 0x100) {
    n = t->node[getBit(buf)][n];
  }
  return t->node[0][n];
}

/* 0x800AA2A0: read 8 bits */
static inline s16 getByte(BitBuffer *b) {
  u32 v;
  s32 bit = b->bit;
  if (bit >= 7) {
    v = b->word;
    v >>= bit - 7;
    bit -= 8;
  } else {
    v = b->word;
    v <<= 7 - bit;
    b->word = *b->ptr++;
    v |= b->word >> (bit + 25);
    bit += 24;
  }
  b->bit = bit;
  v &= 0xff;
  return v;
}

/* 0x800A9FD4: read a Huffman tree node; returns its index */
s16 _readTree(HuffTree *t, BitBuffer *b) {
  if (getBit(b) != 0) {
    s32 pos = t->pos++;
    t->node[0][pos] = _readTree(t, b);
    t->node[1][pos] = _readTree(t, b);
    return pos;
  } else {
    s16 v = getByte(b);
    s16 x = v;
    if (readTree_signed && v > 0x7f) {
      x -= 0x100;
    }
    t->node[0][v] = (s16)(x << readTree_scale);
    return v;
  }
}

/* 0x800AA304: read the block types of an intra picture */
void Ipic_BasisNumDec(Work *w) {
  int i;
  int v2;
  BlockInfo *p2;
  s16 t;
  BlockInfo *p;
  BlockInfo *q;
  int n;
  int v;
  HuffBuffer *buf;
  int h;
  HuffBuffer *run;

  p = w->plane[0].payload;
  buf = &w->type[0];
  n = 0;
  h = w->plane[0].h_blocks;
  run = &w->type_run[0];
  v = w->plane[0].v_blocks;
  for (; v > 0; v--) {
    for (i = h; i > 0; i--) {
      if (n == 0) {
        t = decodeHuff(buf);
        if (t == 0) {
          n = decodeHuff(run);
        }
        p++->type = t;
      } else {
        p++->type = 0;
        n--;
      }
    }
    p += 2;
  }
  buf = &w->type[1];
  p2 = w->plane[1].payload;
  run = &w->type_run[1];
  q = w->plane[2].payload;
  h = w->plane[1].h_blocks;
  n = 0;
  v2 = w->plane[1].v_blocks;
  for (; v2 > 0; v2--) {
    for (i = h; i > 0; i--) {
      if (n == 0) {
        t = decodeHuff(buf);
        if (t == 0) {
          n = decodeHuff(run);
        }
        p2++->type = t & 0xf;
        q++->type = (t >> 4) & 0xf;
      } else {
        p2++->type = 0;
        n--;
        q++->type = 0;
      }
    }
    p2 += 2;
    q += 2;
  }
}

static inline int decodeSOvfSym(HuffBuffer *b, int min, int max) {
  int sum = 0;
  int v;
  do {
    v = decodeHuff(b);
    sum += v;
  } while (min >= v || v >= max);
  return sum;
}

static inline int getDeltaDC(Work *w, int plane, int *run) {
  if (*run == 0) {
    int d = decodeSOvfSym(&w->dc[plane], w->dc_min, w->dc_max);
    if (d == 0) {
      *run = decodeHuff(&w->dc_run[plane]);
    }
    return d;
  }
  --*run;
  return 0;
}

/* 0x800AA5C8: read the DC values of an intra picture */
void IpicDcvDec(Work *w) {
  BlockInfo *p;
  BlockInfo *up;
  int c;
  int run;
  int stride;
  u8 dc;
  int pred;
  int h;
  int i;
  int v;

  for (c = 0; c < 3; c++) {
    h = w->plane[c].h_blocks;
    p = w->plane[c].payload;
    stride = w->plane[c].h_blocks_safe;
    run = 0;
    v = w->plane[c].v_blocks;
    for (; v > 0; v--) {
      up = p;
      up -= stride;
      pred = up->dc;
      i = h;
      while (i > 0) {
        dc = getDeltaDC(w, c, &run) + pred;
        up++;
        pred = (up->dc + (p->dc = dc) + 1) >> 1;
        i--;
        p++;
      }
      p += 2;
    }
  }
}

/* 0x800AA7B4: fill the nest from the DC values at (x, y); past the edge it is mirrored, then zero */
void MakeNest(Work *w, s32 x, s32 y) {
  BlockInfo *src;
  int bh;
  int w0;
  int h0;
  int stride;
  int bw;
  int w2;
  int w1;
  int h1;
  int i;
  int h2;
  u8 *dst;
  u8 *m;
  int j;
  u8 *q;
  BlockInfo *p;
  stride = w->plane[0].h_blocks_safe;
  bh = w->plane[0].v_blocks;
  bw = w->plane[0].h_blocks;
  src = &w->plane[0].payload[y * stride + x];
  if (bw < w->nest_w) {
    w0 = bw;
    if ((w1 = w->nest_w - bw) > bw) {
      w1 = bw;
    }
    w2 = w->nest_w - (bw + w1);
  } else {
    w0 = w->nest_w;
    w2 = 0;
    w1 = 0;
  }
  if (bh < w->nest_h) {
    h0 = bh;
    if ((h1 = w->nest_h - bh) > bh) {
      h1 = bh;
    }
    h2 = w->nest_h - (h0 + h1);
  } else {
    h2 = 0;
    h1 = 0;
    h0 = w->nest_h;
  }
  dst = w->nest;
  for (j = h0; j > 0; j--) {
    p = src;
    i = w0;
    while (i > 0) {
      *dst = (p->dc >> 4) & 0xf;
      dst++;
      p++;
      i--;
    }
    i = w1;
    while (i > 0) {
      --p;
      *dst++ = (p->dc >> 4) & 0xf;
      i--;
    }
    i = w2;
    while (i > 0) {
      *dst++ = 0;
      i--;
    }
    src += stride;
  }
  m = dst - w->nest_w;
  for (j = h1; j > 0; j--) {
    q = m;
    i = w->nest_w;
    while (i > 0) {
      *dst++ = *q++;
      i--;
    }
    m -= w->nest_w;
  }
  for (j = h2; j > 0; j--) {
    i = w->nest_w;
    while (i > 0) {
      *dst++ = 0;
      i--;
    }
  }
}

/* 0x800AAB58: 4x4 block interpolated from its DC value and those of its neighbors */
void WeightImBlock(u8 *dst, s32 stride, u8 value, u8 top, u8 bottom, u8 left, u8 right) {
  s32 tmb = top - bottom;
  s32 lmr = left - right;
  s32 vph = tmb + lmr;
  s32 vmh = tmb - lmr;
  s32 c2 = value * 2;
  s32 c8 = value * 8 + 4;
  s32 tpl = (top + left) - c2;
  s32 tpr = (top + right) - c2;
  s32 bpr = (bottom + right) - c2;
  s32 bpl = (left + bottom) - c2;
  s32 tml = top - left;
  s32 tmr = top - right;
  s32 bml = bottom - left;
  s32 bmr = bottom - right;
  dst[0] = CLIP[(c8 + vph + tpl) >> 3];
  dst[1] = CLIP[(c8 + vph + tml) >> 3];
  dst[2] = CLIP[(c8 + vmh + tmr) >> 3];
  dst[3] = CLIP[(c8 + vmh + tpr) >> 3];
  dst += stride;
  dst[0] = CLIP[(c8 + vph - tml) >> 3];
  dst[1] = CLIP[(c8 - bpr) >> 3];
  dst[2] = CLIP[(c8 - bpl) >> 3];
  dst[3] = CLIP[(c8 + vmh - tmr) >> 3];
  dst += stride;
  dst[0] = CLIP[(c8 - vmh - bml) >> 3];
  dst[1] = CLIP[(c8 - tpr) >> 3];
  dst[2] = CLIP[(c8 - tpl) >> 3];
  dst[3] = CLIP[(c8 - vph - bmr) >> 3];
  dst += stride;
  dst[0] = CLIP[(c8 - vmh + bpl) >> 3];
  dst[1] = CLIP[(c8 - vmh + bml) >> 3];
  dst[2] = CLIP[(c8 - vph + bmr) >> 3];
  dst[3] = CLIP[(c8 - vph + bpr) >> 3];
}

static inline void RawBlockPlane(Work *w, u8 *dst, s32 stride, s32 plane) {
  BitBuffer *fix = &w->fix[plane];
  u32 *p = fix->ptr;
  u32 a = p[0];
  u32 b = p[1];
  u32 c = p[2];
  u32 d = p[3];
  *(u32 *)dst = a;
  dst += stride;
  *(u32 *)dst = b;
  dst += stride;
  *(u32 *)dst = c;
  dst += stride;
  *(u32 *)dst = d;
  fix->ptr = p + 4;
}

static inline int OneAot(Work *w, int *res, int plane) {
  s32 sum;
  u8 b[16];
  int f;
  int nw = w->nest_w;
  sum = 0;
  f = GetAotBasis(w, b, &sum, w->nest, nw, plane);
  res[0] = f * b[0];
  res[1] = f * b[1];
  res[2] = f * b[2];
  res[3] = f * b[3];
  res[4] = f * b[4];
  res[5] = f * b[5];
  res[6] = f * b[6];
  res[7] = f * b[7];
  res[8] = f * b[8];
  res[9] = f * b[9];
  res[10] = f * b[10];
  res[11] = f * b[11];
  res[12] = f * b[12];
  res[13] = f * b[13];
  res[14] = f * b[14];
  res[15] = f * b[15];
  return (res[0] + res[1] + res[2] + res[3] + res[4] + res[5] + res[6] + res[7] + res[8] + res[9] + res[10] + res[11] + res[12] + res[13] + res[14] + res[15]) >> 4;
}

static inline int GetAotSum(Work *w, int *res, u8 type, int plane) {
  s32 sum;
  int nw = w->nest_w;
  res[0] = res[1] = res[2] = res[3] = res[4] = res[5] = res[6] = res[7] = res[8] = res[9] = res[10] = res[11] = res[12] = res[13] = res[14] = res[15] = sum = 0;
  while (type--) {
    u8 b[16];
    int f = GetAotBasis(w, b, &sum, w->nest, nw, plane);
    res[0] += f * b[0];
    res[1] += f * b[1];
    res[2] += f * b[2];
    res[3] += f * b[3];
    res[4] += f * b[4];
    res[5] += f * b[5];
    res[6] += f * b[6];
    res[7] += f * b[7];
    res[8] += f * b[8];
    res[9] += f * b[9];
    res[10] += f * b[10];
    res[11] += f * b[11];
    res[12] += f * b[12];
    res[13] += f * b[13];
    res[14] += f * b[14];
    res[15] += f * b[15];
  }
  return (res[0] + res[1] + res[2] + res[3] + res[4] + res[5] + res[6] + res[7] + res[8] + res[9] + res[10] + res[11] + res[12] + res[13] + res[14] + res[15]) >> 4;
}

/* 0x800AACF0: decode an intra block from its nest patterns */
void IntraAotBlock(Work *w, u8 *dst, s32 stride, u8 value, u8 type, s32 plane) {
  int mean;
  int res[16];
  int shift;
  if (type == 6) {
    RawBlockPlane(w, dst, stride, plane);
  } else {
    shift = w->unk_shift;
    mean = value << shift;
    if (type == 1) {
      mean -= OneAot(w, res, plane);
    } else {
      mean -= GetAotSum(w, res, type, plane);
    }
    dst[0] = CLIP[(res[0] + mean) >> shift];
    dst[1] = CLIP[(res[1] + mean) >> shift];
    dst[2] = CLIP[(res[2] + mean) >> shift];
    dst[3] = CLIP[(res[3] + mean) >> shift];
    dst += stride;
    dst[0] = CLIP[(res[4] + mean) >> shift];
    dst[1] = CLIP[(res[5] + mean) >> shift];
    dst[2] = CLIP[(res[6] + mean) >> shift];
    dst[3] = CLIP[(res[7] + mean) >> shift];
    dst += stride;
    dst[0] = CLIP[(res[8] + mean) >> shift];
    dst[1] = CLIP[(res[9] + mean) >> shift];
    dst[2] = CLIP[(res[10] + mean) >> shift];
    dst[3] = CLIP[(res[11] + mean) >> shift];
    dst += stride;
    dst[0] = CLIP[(res[12] + mean) >> shift];
    dst[1] = CLIP[(res[13] + mean) >> shift];
    dst[2] = CLIP[(res[14] + mean) >> shift];
    dst[3] = CLIP[(res[15] + mean) >> shift];
  }
}

/* Read the next byte of a plane's fixed-length data. */
#define READ_FIX_BYTE(w, plane) (*((u8 *)(w)->fix[plane].ptr)++)

#define MINMAX(v)   if (v > max) {     max = v;   } else if (v < min) {     min = v;   }

/* 0x800AB228: fetch a 4x4 pattern from the nest; returns its scale */
s32 GetAotBasis(Work *w, u8 *dst, s32 *sum, u8 *nest, s32 stride, s32 plane) {
  u16 bits;
  u8 v;
  u8 *q;
  int xstep;
  int ystep;
  int min;
  int max;

  bits = READ_FIX_BYTE(w, plane) << 8;
  bits |= READ_FIX_BYTE(w, plane);
  if (w->landscape) {
    nest = &nest[(bits & 0x3f) + ((bits >> 6) & 0x1f) * stride];
    xstep = 1 << ((bits >> 11) & 1);
    ystep = stride << ((bits >> 12) & 1);
  } else {
    nest = &nest[((bits >> 6) & 0x1f) + (bits & 0x3f) * stride];
    xstep = 1 << ((bits >> 12) & 1);
    ystep = stride << ((bits >> 11) & 1);
  }
  q = nest;
  dst[0] = v = *q;
  max = v;
  min = v;
  q += xstep;
  dst[1] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[2] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[3] = v = *q;
  MINMAX(v);
  nest += ystep;
  q = nest;
  dst[4] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[5] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[6] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[7] = v = *q;
  MINMAX(v);
  nest += ystep;
  q = nest;
  dst[8] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[9] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[10] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[11] = v = *q;
  MINMAX(v);
  nest += ystep;
  q = nest;
  dst[12] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[13] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[14] = v = *q;
  MINMAX(v);
  q += xstep;
  dst[15] = v = *q;
  MINMAX(v);
  *sum += decodeHuff(&w->scale[plane]);
  if (bits & 0x8000) {
    return (*sum + ((bits >> 13) & 3)) * -divTable[max - min];
  }
  return (*sum + ((bits >> 13) & 3)) * divTable[max - min];
}

#define EDGE(b, v) ((b)->type & 0x77 ? (v) : (b)->dc)

static inline void dcBlock(u8 *d, s32 s, u8 v) {
  d[0] = d[1] = d[2] = d[3] = v;
  d += s;
  d[0] = d[1] = d[2] = d[3] = v;
  d += s;
  d[0] = d[1] = d[2] = d[3] = v;
  d += s;
  d[0] = d[1] = d[2] = d[3] = v;
}

/* 0x800AB618: decode one intra block */
void IpicBlockDec(Work *w, u8 *dst, s32 stride, IntraRow *a) {
  if (a->this.type == 0) {
    u8 v = a->this.dc;
    u8 t = EDGE(a->top, v), b = EDGE(a->bottom, v), r = EDGE(&a->next, v);
    WeightImBlock(dst, stride, v, t, b, a->left, r);
    a->left = v;
  } else if (a->this.type == 8) {
    u8 v = a->this.dc;
    dcBlock(dst, stride, v);
    a->left = v;
  } else {
    IntraAotBlock(w, dst, stride, a->this.dc, a->this.type, a->plane);
    a->left = a->next.dc;
  }
  a->top++;
  a->bottom++;
}

/* 0x800AB75C: decode a row of intra blocks */
void IpicLineDec(Work *w, u8 *dst, s32 stride, IntraRow *a, s32 n) {
  a->next = *a->cur;
  a->left = a->cur->dc;
  n--;
  while (n > 0) {
    a->this = a->next;
    a->next = *++a->cur;
    IpicBlockDec(w, dst, stride, a);
    dst += 4;
    n--;
  }
  a->this = a->next;
  a->cur += 3;
  IpicBlockDec(w, dst, stride, a);
  a->top += 2;
  a->bottom += 2;
}

/* 0x800AB830: decode the blocks of plane c of an intra picture */
void IpicPlaneDec(Work *w, s32 c, u8 *dst) {
  s32 stride, down, h, v, line;
  BlockInfo *payload;
  IntraRow a;

  h = w->plane[c].h_blocks;
  stride = w->plane[c].width;
  down = stride * 4;
  v = w->plane[c].v_blocks;
  line = w->plane[c].h_blocks_safe;
  a.plane = c;
  payload = w->plane[c].payload;
  a.top = payload;
  a.cur = payload;
  a.bottom = payload + line;
  if (v > 0) {
    IpicLineDec(w, dst, stride, &a, h);
    dst += down;
    v--;
  }
  a.top = w->plane[c].payload;
  while (v > 1) {
    IpicLineDec(w, dst, stride, &a, h);
    dst += down;
    v--;
  }
  if (v > 0) {
    a.bottom = a.cur;
    IpicLineDec(w, dst, stride, &a, h);
  }
}

/* 0x800AB920: start the motion compensation state at the top of the picture */
void initMCHandler(Work *w, McPlane *m, u8 *dst, u8 *ref1, u8 *ref2) {
  s32 i;
  for (i = 0; i < 3; i++) {
    Plane *p = &w->plane[i];
    m[i].run = 0;
    m[i].dc = 0x7f;
    m[i].dst = dst;
    m[i].ref1 = ref1;
    m[i].ref2 = ref2;
    m[i].row = m[i].cur = p->payload;
    m[i].h_step = 8 >> p->h_shift;
    m[i].v_step = (8 >> p->v_shift) * p->width;
    m[i].h_blk = p->pb_w;
    m[i].v_blk = p->h_blocks_safe * p->pb_h;
    dst += p->size;
    ref1 += p->size;
    ref2 += p->size;
  }
}

/* Copy a 4x4 block; hx and hy select half-pixel interpolation. */
static inline void _MotionComp(u8 *dst, s32 dstride, u8 *src, s32 stride, s32 hx, s32 hy) {
  if (hy) {
    if (hx) {
      _MotionComp_11(dst, dstride, src, stride);
    } else {
      _MotionComp_01(dst, dstride, src, stride);
    }
  } else if (hx) {
    _MotionComp_10(dst, dstride, src, stride);
  } else {
    _MotionComp_00(dst, dstride, src, stride);
  }
}

/* 0x800AB9AC: copy a macroblock from (x, y) in half pixels */
void MotionComp(Work *w, McPlane *m, s32 x, s32 y) {
  McPlane *mc = m;
  Plane *p = w->plane;
  s32 i, j;

  for (i = 0; i < 3; i++, mc++, p++) {
    s32 px = x >> p->h_shift;
    s32 py = y >> p->v_shift;
    s32 hx = px & 1;
    s32 hy = py & 1;
    u32 *pixel_ofs = p->pixel_ofs;
    s32 num = p->pb_num;
    u8 *ref;

    px >>= 1;
    py >>= 1;
    ref = &mc->ref[py * p->width + px];
    for (j = 0; j < num; j++) {
      u32 ofs = *pixel_ofs++;
      u8 *dst = mc->cur_dst + ofs;
      u8 *src = ref + ofs;

      _MotionComp(dst, p->width, src, p->width, hx, hy);
    }
  }
}

/* 0x800ABA98: copy a 4x4 block */
void _MotionComp_00(u8 *dst, s32 dstride, u8 *src, s32 stride) {
  dst[0] = src[0];
  dst[1] = src[1];
  dst[2] = src[2];
  dst[3] = src[3];
  dst += dstride;
  src += stride;
  dst[0] = src[0];
  dst[1] = src[1];
  dst[2] = src[2];
  dst[3] = src[3];
  dst += dstride;
  src += stride;
  dst[0] = src[0];
  dst[1] = src[1];
  dst[2] = src[2];
  dst[3] = src[3];
  dst += dstride;
  src += stride;
  dst[0] = src[0];
  dst[1] = src[1];
  dst[2] = src[2];
  dst[3] = src[3];
}

/* 0x800ABB34: 4x4 block, horizontal half-pel */
void _MotionComp_10(u8 *dst, s32 dstride, u8 *src, s32 stride) {
  dst[0] = (src[0] + src[1] + 1) >> 1;
  dst[1] = (src[1] + src[2] + 1) >> 1;
  dst[2] = (src[2] + src[3] + 1) >> 1;
  dst[3] = (src[3] + src[4] + 1) >> 1;
  dst += dstride;
  src += stride;
  dst[0] = (src[0] + src[1] + 1) >> 1;
  dst[1] = (src[1] + src[2] + 1) >> 1;
  dst[2] = (src[2] + src[3] + 1) >> 1;
  dst[3] = (src[3] + src[4] + 1) >> 1;
  dst += dstride;
  src += stride;
  dst[0] = (src[0] + src[1] + 1) >> 1;
  dst[1] = (src[1] + src[2] + 1) >> 1;
  dst[2] = (src[2] + src[3] + 1) >> 1;
  dst[3] = (src[3] + src[4] + 1) >> 1;
  dst += dstride;
  src += stride;
  dst[0] = (src[0] + src[1] + 1) >> 1;
  dst[1] = (src[1] + src[2] + 1) >> 1;
  dst[2] = (src[2] + src[3] + 1) >> 1;
  dst[3] = (src[3] + src[4] + 1) >> 1;
}

/* 0x800ABCD0: 4x4 block, vertical half-pel */
void _MotionComp_01(u8 *dst, s32 dstride, u8 *src, s32 stride) {
  u8 *s = src;
  u8 *low = src + stride;
  dst[0] = (s[0] + low[0] + 1) >> 1;
  dst[1] = (s[1] + low[1] + 1) >> 1;
  dst[2] = (s[2] + low[2] + 1) >> 1;
  dst[3] = (s[3] + low[3] + 1) >> 1;
  dst += dstride;
  s += stride;
  low += stride;
  dst[0] = (s[0] + low[0] + 1) >> 1;
  dst[1] = (s[1] + low[1] + 1) >> 1;
  dst[2] = (s[2] + low[2] + 1) >> 1;
  dst[3] = (s[3] + low[3] + 1) >> 1;
  dst += dstride;
  s += stride;
  low += stride;
  dst[0] = (s[0] + low[0] + 1) >> 1;
  dst[1] = (s[1] + low[1] + 1) >> 1;
  dst[2] = (s[2] + low[2] + 1) >> 1;
  dst[3] = (s[3] + low[3] + 1) >> 1;
  dst += dstride;
  s += stride;
  low += stride;
  dst[0] = (s[0] + low[0] + 1) >> 1;
  dst[1] = (s[1] + low[1] + 1) >> 1;
  dst[2] = (s[2] + low[2] + 1) >> 1;
  dst[3] = (s[3] + low[3] + 1) >> 1;
}

/* 0x800ABE7C: 4x4 block, half-pel in both directions */
void _MotionComp_11(u8 *dst, s32 dstride, u8 *src, s32 stride) {
  u8 *s = src;
  u8 *low = src + stride;
  dst[0] = (s[0] + s[1] + low[0] + low[1] + 2) >> 2;
  dst[1] = (s[1] + s[2] + low[1] + low[2] + 2) >> 2;
  dst[2] = (s[2] + s[3] + low[2] + low[3] + 2) >> 2;
  dst[3] = (s[3] + s[4] + low[3] + low[4] + 2) >> 2;
  dst += dstride;
  s += stride;
  low += stride;
  dst[0] = (s[0] + s[1] + low[0] + low[1] + 2) >> 2;
  dst[1] = (s[1] + s[2] + low[1] + low[2] + 2) >> 2;
  dst[2] = (s[2] + s[3] + low[2] + low[3] + 2) >> 2;
  dst[3] = (s[3] + s[4] + low[3] + low[4] + 2) >> 2;
  dst += dstride;
  s += stride;
  low += stride;
  dst[0] = (s[0] + s[1] + low[0] + low[1] + 2) >> 2;
  dst[1] = (s[1] + s[2] + low[1] + low[2] + 2) >> 2;
  dst[2] = (s[2] + s[3] + low[2] + low[3] + 2) >> 2;
  dst[3] = (s[3] + s[4] + low[3] + low[4] + 2) >> 2;
  dst += dstride;
  s += stride;
  low += stride;
  dst[0] = (s[0] + s[1] + low[0] + low[1] + 2) >> 2;
  dst[1] = (s[1] + s[2] + low[1] + low[2] + 2) >> 2;
  dst[2] = (s[2] + s[3] + low[2] + low[3] + 2) >> 2;
  dst[3] = (s[3] + s[4] + low[3] + low[4] + 2) >> 2;
}

/* 0x800AC128: read the block types of a macroblock */
void decode_PB_cc(Work *w, McPlane *m, s32 proc, s32 type) {
  BlockInfo *b2;
  BlockInfo *b;
  u8 t;
  s16 v;
  HuffBuffer *buf;
  int o;
  Plane *p3;
  u16 *ofs;
  int i;
  BlockInfo *b3;
  int j;
  HuffBuffer *run;
  int num;
  BlockInfo *c;
  Plane *p;
  t = (type << 5) | (proc << 4);
  if (proc == 1) {
    p = w->plane;
    for (i = 0; i < 3; i++, p++) {
      ofs = p->block_ofs;
      num = p->pb_num;
      b = m->cur;
      for (j = 0; j < num; j++) {
        b[*ofs++].type = t;
      }
      m++;
    }
  } else {
    p = &w->plane[0];
    buf = &w->type[0];
    b2 = m[0].cur;
    run = &w->type_run[0];
    num = p->pb_num;
    ofs = p->block_ofs;
    for (j = 0; j < num; j++) {
      o = *ofs++;
      if (m[0].run == 0) {
        v = decodeHuff(buf);
        if (v == 0) {
          b2[o].type = t;
          m[0].run = decodeHuff(run);
        } else {
          b2[o].type = t | v;
        }
      } else {
        b2[o].type = t;
        m[0].run--;
      }
    }
    p3 = &w->plane[1];
    b3 = m[1].cur;
    c = m[2].cur;
    buf = &w->type[1];
    run = &w->type_run[1];
    ofs = p3->block_ofs;
    num = p3->pb_num;
    for (j = 0; j < num; j++) {
      o = *ofs++;
      if (m[1].run == 0) {
        v = decodeHuff(buf);
        if (v == 0) {
          b3[o].type = t;
          c[o].type = t;
          m[1].run = decodeHuff(run);
        } else {
          b3[o].type = t | (v & 0xf);
          c[o].type = t | ((v >> 4) & 0xf);
        }
      } else {
        b3[o].type = t;
        c[o].type = t;
        m[1].run--;
      }
    }
  }
}

/* Add up n nest patterns of the reference picture; returns their mean */
static inline int GetMCAotSum(Work *w, int *res, u8 n, u8 *nest, int nstride, int plane) {
  s32 sum = 0;
  res[0] = res[1] = res[2] = res[3] = res[4] = res[5] = res[6] = res[7] = res[8] = res[9] = res[10] = res[11] = res[12] = res[13] = res[14] = res[15] = 0;
  while (n-- > 0) {
    u8 b[16];
    int f = GetMCAotBasis(w, b, &sum, nest, nstride, plane);
    res[0] += f * b[0];
    res[1] += f * b[1];
    res[2] += f * b[2];
    res[3] += f * b[3];
    res[4] += f * b[4];
    res[5] += f * b[5];
    res[6] += f * b[6];
    res[7] += f * b[7];
    res[8] += f * b[8];
    res[9] += f * b[9];
    res[10] += f * b[10];
    res[11] += f * b[11];
    res[12] += f * b[12];
    res[13] += f * b[13];
    res[14] += f * b[14];
    res[15] += f * b[15];
  }
  return (res[0] + res[1] + res[2] + res[3] + res[4] + res[5] + res[6] + res[7] + res[8] + res[9] + res[10] + res[11] + res[12] + res[13] + res[14] + res[15]) >> 4;
}

/* 0x800AC544: copy a block from the reference picture and correct it with nest patterns */
void PrediAotBlock(Work *w, u8 *dst, u8 *src, s32 stride, u8 type, u8 *nest, s32 nstride, s32 plane, s32 hx, s32 hy) {
  int aver;
  int i;
  int res[16];
  int scale;
  u8 b[16];
  int mean;
  int max;
  int min;
  int diff[16];
  int shift;
  type--;
  if (type == 1) {
    u8 b[16];
    s32 sum = 0;
    int f;
    f = GetMCAotBasis(w, b, &sum, nest, nstride, plane);
    res[0] = f * b[0];
    res[1] = f * b[1];
    res[2] = f * b[2];
    res[3] = f * b[3];
    res[4] = f * b[4];
    res[5] = f * b[5];
    res[6] = f * b[6];
    res[7] = f * b[7];
    res[8] = f * b[8];
    res[9] = f * b[9];
    res[10] = f * b[10];
    res[11] = f * b[11];
    res[12] = f * b[12];
    res[13] = f * b[13];
    res[14] = f * b[14];
    res[15] = f * b[15];
    mean = (res[0] + res[1] + res[2] + res[3] + res[4] + res[5] + res[6] + res[7] + res[8] + res[9] + res[10] + res[11] + res[12] + res[13] + res[14] + res[15]) >> 4;
  } else {
    mean = GetMCAotSum(w, res, type, nest, nstride, plane);
  }
  _MotionComp(b, 4, src, stride, hx, hy);
  aver = (b[0] + b[1] + b[2] + b[3] + b[4] + b[5] + b[6] + b[7] + b[8] + b[9] + b[10] + b[11] + b[12] + b[13] + b[14] + b[15] + 8) >> 4;
  diff[0] = min = b[0] - aver;
  max = min;
  {
    int v = diff[1] = b[1] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[2] = b[2] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[3] = b[3] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[4] = b[4] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[5] = b[5] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[6] = b[6] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[7] = b[7] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[8] = b[8] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[9] = b[9] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[10] = b[10] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[11] = b[11] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[12] = b[12] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[13] = b[13] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[14] = b[14] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  {
    int v = diff[15] = b[15] - aver;
    if (v < min) {
      min = v;
    } else if (v > max) {
      max = v;
    }
  }
  shift = w->unk_shift;
  mean = ((decodeSOvfSym(&w->dc[plane], w->dc_min, w->dc_max) >> w->dc_shift) << shift) - mean;
  scale = mcdivTable[max - min] * (decodeSOvfSym(&w->dc[plane], w->dc_min, w->dc_max) >> w->dc_shift);
  for (i = 0; i < 16; i++) {
    res[i] += diff[i] * scale + mean;
  }
  for (i = 0; i < 16; ) {
    dst[0] = CLIP[b[i] + (res[i] >> shift)];
    i++;
    dst[1] = CLIP[b[i] + (res[i] >> shift)];
    i++;
    dst[2] = CLIP[b[i] + (res[i] >> shift)];
    i++;
    dst[3] = CLIP[b[i] + (res[i] >> shift)];
    i++;
    dst += stride;
  }
}

/* 0x800ACF70: the same for the high nibbles of the reference picture */
s32 GetMCAotBasis(Work *w, u8 *dst, s32 *sum, u8 *nest, s32 stride, s32 plane) {
  u16 bits;
  u8 v;
  u8 *q;
  int xstep;
  int ystep;
  int min;
  int max;

  bits = READ_FIX_BYTE(w, plane) << 8;
  bits |= READ_FIX_BYTE(w, plane);
  if (w->landscape) {
    nest = &nest[(bits & 0x3f) + ((bits >> 6) & 0x1f) * stride];
    xstep = 1 << ((bits >> 11) & 1);
    ystep = stride << ((bits >> 12) & 1);
  } else {
    nest = &nest[((bits >> 6) & 0x1f) + (bits & 0x3f) * stride];
    xstep = 1 << ((bits >> 12) & 1);
    ystep = stride << ((bits >> 11) & 1);
  }
  q = nest;
  dst[0] = v = (*q >> 4) & 0xf;
  max = v;
  min = v;
  q += xstep;
  dst[1] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[2] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[3] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  nest += ystep;
  q = nest;
  dst[4] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[5] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[6] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[7] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  nest += ystep;
  q = nest;
  dst[8] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[9] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[10] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[11] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  nest += ystep;
  q = nest;
  dst[12] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[13] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[14] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  q += xstep;
  dst[15] = v = (*q >> 4) & 0xf;
  MINMAX(v);
  *sum += decodeHuff(&w->scale[plane]);
  if (bits & 0x8000) {
    return (*sum + ((bits >> 13) & 3)) * -divTable[max - min];
  }
  return (*sum + ((bits >> 13) & 3)) * divTable[max - min];
}

/* 4x4 block stored uncompressed */
static inline void RawBlock(BitBuffer *fix, u8 *dst, s32 stride) {
  u32 *p = fix->ptr;
  u32 a = p[0];
  u32 b = p[1];
  u32 c = p[2];
  u32 d = p[3];

  *(u32 *)dst = a;
  dst += stride;
  *(u32 *)dst = b;
  dst += stride;
  *(u32 *)dst = c;
  dst += stride;
  *(u32 *)dst = d;
  fix->ptr = p + 4;
}

/* 0x800AD3A0: predicted macroblock; each 4x4 block is copied, raw, or copied and corrected from the nest */
void MCBlockDecMCNest(Work *w, McPlane *m, s32 x, s32 y) {
  BitBuffer *fix;
  McPlane *mc;
  Plane *p;
  s32 i, j;
  u8 *nest;

  if (w->landscape) {
    nest = m->ref + ((x >> 1) - 32) + ((y >> 1) - 16) * w->plane[0].width;
  } else {
    nest = m->ref + ((x >> 1) - 16) + ((y >> 1) - 32) * w->plane[0].width;
  }
  mc = m;
  p = w->plane;
  for (i = 0; i < 3; i++) {
    s32 px = x >> p->h_shift;
    s32 py = y >> p->v_shift;
    s32 hx = px & 1;
    s32 hy = py & 1;
    u8 *ref;
    u16 *block_ofs = p->block_ofs;
    u32 *pixel_ofs = p->pixel_ofs;
    s32 num = p->pb_num;

    px >>= 1;
    py >>= 1;
    ref = &mc->ref[py * p->width + px];
    fix = &w->fix[i];
    for (j = 0; j < num; j++) {
      s32 bofs = *block_ofs++;
      u32 ofs = *pixel_ofs++;
      u32 type = mc->cur[bofs].type & 0xf;
      u8 *dst = mc->cur_dst + ofs;

      if (type == 6) {
        RawBlock(fix, dst, p->width);
      } else {
        u8 *src = ref + ofs;

        if (type == 0) {
          _MotionComp(dst, p->width, src, p->width, hx, hy);
        } else {
          PrediAotBlock(w, dst, src, p->width, type, nest, w->plane[0].width, i, hx, hy);
        }
      }
    }
    mc++;
    p++;
  }
}

/* 0x800AD59C */
void MCBlockDecDCNest(Work *w, McPlane *m) {
  int i;
  BlockInfo *b;
  int stride;
  int line;
  u16 *block_ofs;
  u32 *pixel_ofs;
  int num;
  int j;
  Work *work;
  McPlane *mc;
  Plane *p;
  int unused;

  mc = m;
  p = (work = w)->plane;
  for (i = 0; i < 3; i++) {
    b = mc->cur;
    stride = p->width;
    line = p->h_blocks_safe;
    block_ofs = p->block_ofs;
    pixel_ofs = p->pixel_ofs;
    num = p->pb_num;
    for (j = 0; j < num; j++) {
      int ofs = *block_ofs++;
      u8 *dst = mc->cur_dst + *pixel_ofs++;
      BlockInfo *cur = &b[ofs];
      u8 v = cur->dc;
      u8 type = cur->type & 0xf;
      if (type == 0) {
        u8 top = EDGE(&b[ofs - line], v);
        u8 left = EDGE(cur - 1, v);
        u8 right = EDGE(cur + 1, v);
        u8 bottom = EDGE(&b[ofs + line], v);
        WeightImBlock(dst, stride, v, top, bottom, left, right);
      } else if (type == 8) {
        dcBlock(dst, stride, v);
      } else {
        IntraAotBlock(work, dst, stride, v, type, i);
      }
    }
    mc++;
    p++;
  }
}

/* Read one bit */
static inline s32 ReadBit(BitBuffer *b) {
  u32 word;
  s32 bit;
  if ((bit = b->bit) < 0) {
    word = b->word = *b->ptr++;
    bit = 31;
  } else {
    word = b->word;
  }
  b->bit = bit - 1;
  return (word >> bit) & 1;
}

/* Read a run length: a sum of codes that ends with one below 0xff */
static inline void ReadRun(HuffBuffer *b, int *run) {
  int v;
  int sum;
  *run = 0;
  do {
    v = decodeHuff(b);
    sum = *run + v;
    *run = sum;
  } while (v >= 0xff);
}

/* Read the first macroblock proc flag and its run */
static inline void InitMbProc(Work *w, int *proc, int *run) {
  if (w->mb_proc.buf.ptr) {
    int bit = ReadBit(&w->mb_proc.buf);
    *proc = bit;
    ReadRun(&w->mb_proc, run);
  }
}

/* Read the first macroblock type and its run */
static inline void InitMbType(Work *w, int *type, int *run) {
  if (w->mb_type.buf.ptr) {
    int bit;
    *type = getBit(&w->mb_type.buf) << 1;
    bit = getBit(&w->mb_type.buf);
    *type |= bit;
    ReadRun(&w->mb_type, run);
  }
}

/* Flip the proc flag when its run ends */
static inline void NextMbProc(Work *w, int *proc, int *run) {
  if (*run == 0) {
    *proc ^= 1;
    ReadRun(&w->mb_proc, run);
  }
  --*run;
}

/* Step to another macroblock type when its run ends */
static inline void NextMbType(Work *w, int *type, int *run) {
  if (*run == 0) {
    int bit = getBit(&w->mb_type.buf);
    *type = mcbtypetrans[bit][*type];
    ReadRun(&w->mb_type, run);
  }
  --*run;
}

/* Start a macroblock row */
static inline void setMCTop(McPlane *m) {
  int i;
  for (i = 0; i < 3; i++) {
    McPlane *p = &m[i];
    p->cur_dst = p->dst;
  }
}

/* Step to the next macroblock */
static inline void setMCNextBlk(McPlane *m) {
  int i;
  for (i = 0; i < 3; i++) {
    McPlane *p = &m[i];
    p->cur_dst += p->h_step;
    p->cur += p->h_blk;
  }
}

/* Step to the next macroblock row */
static inline void setMCDownBlk(McPlane *m) {
  int i;
  for (i = 0; i < 3; i++) {
    McPlane *p = &m[i];
    p->dst += p->v_step;
    p->cur = p->row += p->v_blk;
  }
}

/* Read the DC values of an intra macroblock */
static inline void decode_PB_dc(Work *w, McPlane *m) {
  int i;
  int j;
  int num;
  int ofs;
  int dc;
  Plane *p;
  u16 *block_ofs;
  for (i = 0; i < 3; i++) {
    p = &w->plane[i];
    num = p->pb_num;
    block_ofs = p->block_ofs;
    for (j = 0; j < num; j++) {
      ofs = *block_ofs++;
      dc = decodeSOvfSym(&w->dc[i], w->dc_min, w->dc_max);
      m->cur[ofs].dc = m->dc += dc;
    }
    m++;
  }
}

/* Reset the DC predictors */
static inline void reset_PB_dc(McPlane *m) {
  int i;
  for (i = 0; i < 3; i++) {
    m[i].dc = 0x7f;
  }
}

/* 0x800AD74C: read the type, DC values and flags of all macroblocks */
void spread_PB_descMap(SeqObj *seq, McPlane *m) {
  int type;
  Work *w;
  int proc;
  int x;
  int y;
  int nproc;
  int ntype;
  w = seq->work;
  InitMbProc(w, &proc, &nproc);
  InitMbType(w, &type, &ntype);
  for (y = 0; y < seq->height; y += 8) {
    setMCTop(m);
    for (x = 0; x < seq->width; x += 8) {
      NextMbType(w, &type, &ntype);
      if (type == 0) {
        decode_PB_dc(w, m);
        decode_PB_cc(w, m, 0, type);
      } else {
        reset_PB_dc(m);
        NextMbProc(w, &proc, &nproc);
        decode_PB_cc(w, m, proc, type);
      }
      setMCNextBlk(m);
    }
    setMCDownBlk(m);
  }
}

/* Read a motion vector component difference and add it, with wraparound */
static inline void getMVector(int *mv, HuffBuffer *b, int shift) {
  int range = 1 << (shift + 5);
  int v = decodeHuff(b) << shift;
  int i;
  for (i = shift - 1; i >= 0; i--) {
    v += getBit(&b->buf) << i;
  }
  *mv += v;
  if (*mv >= range) {
    *mv -= range << 1;
  } else if (*mv < -range) {
    *mv += range << 1;
  }
}

/* Return the motion compensation state to the top of the picture */
static inline void resetMCHandler(Work *w, McPlane *m, u8 *dst) {
  m[0].dst = dst;
  m[0].row = m[0].cur = w->plane[0].payload;
  dst += w->plane[0].size;
  m[1].dst = dst;
  m[1].row = m[1].cur = w->plane[1].payload;
  dst += w->plane[1].size;
  m[2].dst = dst;
  m[2].row = m[2].cur = w->plane[2].payload;
  dst += w->plane[2].size;
}

/* Select the reference picture */
static inline void setMCTarget(McPlane *m, int n) {
  int i;
  if (n == 0) {
    for (i = 0; i < 3; i++) {
      m[i].ref = m[i].ref1;
    }
  } else {
    for (i = 0; i < 3; i++) {
      m[i].ref = m[i].ref2;
    }
  }
}

/* 0x800ADB7C: decode a predicted picture */
void BpicPlaneDec(SeqObj *seq, u8 *dst, u8 *ref1, u8 *ref2) {
  Work *w;
  int h;
  u32 type;
  int v;
  int ref;
  McPlane m[3];
  int t;
  int x;
  int y;
  w = seq->work;
  initMCHandler(w, m, dst, ref1, ref2);
  spread_PB_descMap(seq, m);
  resetMCHandler(w, m, dst);
  ref = -1;
  for (y = 0; y < seq->height; y += 8) {
    setMCTop(m);
    for (x = 0; x < seq->width; x += 8) {
      type = m[0].cur->type;
      t = (type >> 5) & 3;
      if (t == 0) {
        MCBlockDecDCNest(w, m);
      } else {
        if (--t != ref) {
          ref = t;
          setMCTarget(m, ref);
          v = 0;
          h = 0;
        }
        getMVector(&h, &w->mv_h, w->mv[0][ref]);
        getMVector(&v, &w->mv_v, w->mv[1][ref]);
        if (((type >> 4) & 1) == 0) {
          MCBlockDecMCNest(w, m, (x << 1) + h, (y << 1) + v);
        } else {
          MotionComp(w, m, (x << 1) + h, (y << 1) + v);
        }
      }
      setMCNextBlk(m);
    }
    setMCDownBlk(m);
  }
}

/* 0x800ADFB8: init the decoder tables */
void HVQM4InitDecoder(void) {
  init_global_constants();
}

/* 0x800ADFD8: init a sequence from the video header */
void HVQM4InitSeqObj(SeqObj *seq, VideoInfo *info) {
  seq->width = info->width;
  seq->height = info->height;
  seq->h_samp = info->h_samp;
  seq->v_samp = info->v_samp;
}

/* 0x800ADFFC: size of the work buffer */
u32 HVQM4BuffSize(SeqObj *seq) {
  s32 h = seq->width / 4;
  s32 ch = seq->h_samp == 2 ? h >> 1 : h;
  s32 v = seq->height / 4;
  s32 cv = seq->v_samp == 2 ? v >> 1 : v;
  return ((h + 2) * (v + 2) + (ch + 2) * (cv + 2) * 2) * 2 + sizeof(Work);
}

/* 0x800AE070: set the work buffer and its block borders */
void HVQM4SetBuffer(SeqObj *seq, Work *w) {
  s32 i, j;
  BlockInfo *buf;
  seq->work = w;
  setHVQPlaneDesc(seq, 0, 1, 1);
  setHVQPlaneDesc(seq, 1, seq->h_samp, seq->v_samp);
  setHVQPlaneDesc(seq, 2, seq->h_samp, seq->v_samp);
  if (w->landscape = seq->width >= seq->height) {
    w->nest_w = 70;
    w->nest_h = 38;
  } else {
    w->nest_w = 38;
    w->nest_h = 70;
  }
  w->type[0].tree = w->type[1].tree = &w->tree[3];
  w->type_run[0].tree = w->type_run[1].tree = &w->tree[1];
  w->dc[0].tree = w->dc[1].tree = w->dc[2].tree = &w->tree[0];
  w->dc_run[0].tree = w->dc_run[1].tree = w->dc_run[2].tree = &w->tree[1];
  w->scale[0].tree = w->scale[1].tree = w->scale[2].tree = &w->tree[2];
  w->mv_h.tree = w->mv_v.tree = &w->tree[4];
  w->mb_proc.tree = w->mb_type.tree = &w->tree[5];
  buf = (BlockInfo *)(w + 1);
  for (i = 0; i < 3; i++) {
    Plane *p = &w->plane[i];
    BlockInfo *b;
    p->border = buf;
    p->payload = buf + p->h_blocks_safe + 1;
    buf += p->h_blocks_safe * p->v_blocks_safe;
    b = p->border;
    for (j = p->h_blocks_safe; j > 0; j--) {
      b->dc = 0x7f;
      b->type = 0xff;
      b++;
    }
    b = buf;
    for (j = p->h_blocks_safe; j > 0; j--) {
      b--;
      b->dc = 0x7f;
      b->type = 0xff;
    }
    b = p->border + p->h_blocks_safe;
    for (j = p->v_blocks_safe - 2; j > 0; j--) {
      b->dc = 0x7f;
      b->type = 0xff;
      b += p->h_blocks_safe;
    }
    b = p->border + p->h_blocks_safe * 2 - 1;
    for (j = p->v_blocks_safe - 2; j > 0; j--) {
      b->dc = 0x7f;
      b->type = 0xff;
      b += p->h_blocks_safe;
    }
  }
}

static inline void setCode(BitBuffer *b, u32 *p) {
  if ((b->size = *p) == 0) {
    b->ptr = 0;
  } else {
    b->ptr = p + 1;
  }
  b->bit = -1;
}
static inline void readTree(HuffBuffer *b, s32 sign, s32 shift) {
  BitBuffer *buf = &b->buf;
  HuffTree *t = b->tree;
  readTree_signed = sign;
  readTree_scale = shift;
  t->pos = 0x100;
  if (buf->size != 0) {
    t->root = _readTree(t, buf);
  } else {
    t->root = 0;
  }
}

/* 0x800AE4D4: decode an I picture */
void HVQM4DecodeIpic(SeqObj *seq, IFrame *f, u8 *dst) {
  u8 *data = (u8 *)f + sizeof(*f);
  Work *w = seq->work;
  s32 i;
  w->unk_shift = f->unk_shift;
  setCode(&w->type[0].buf, (u32 *)(data + f->ofs[0]));
  setCode(&w->type_run[0].buf, (u32 *)(data + f->ofs[1]));
  setCode(&w->type[1].buf, (u32 *)(data + f->ofs[2]));
  setCode(&w->type_run[1].buf, (u32 *)(data + f->ofs[3]));
  setCode(&w->dc[0].buf, (u32 *)(data + f->ofs[4]));
  setCode(&w->scale[0].buf, (u32 *)(data + f->ofs[5]));
  setCode(&w->fix[0], (u32 *)(data + f->ofs[6]));
  setCode(&w->dc[1].buf, (u32 *)(data + f->ofs[7]));
  setCode(&w->scale[1].buf, (u32 *)(data + f->ofs[8]));
  setCode(&w->fix[1], (u32 *)(data + f->ofs[9]));
  setCode(&w->dc[2].buf, (u32 *)(data + f->ofs[10]));
  setCode(&w->scale[2].buf, (u32 *)(data + f->ofs[11]));
  setCode(&w->fix[2], (u32 *)(data + f->ofs[12]));
  setCode(&w->dc_run[0].buf, (u32 *)(data + f->ofs[13]));
  setCode(&w->dc_run[1].buf, (u32 *)(data + f->ofs[14]));
  setCode(&w->dc_run[2].buf, (u32 *)(data + f->ofs[15]));
  readTree(&w->type[0], 0, 0);
  readTree(&w->type_run[0], 0, 0);
  readTree(&w->dc[0], 1, f->dc_shift);
  readTree(&w->scale[0], 0, 2);
  w->dc_max = 0x7f << f->dc_shift;
  w->dc_min = -0x80 << f->dc_shift;
  Ipic_BasisNumDec(w);
  IpicDcvDec(w);
  MakeNest(w, f->nest_x, f->nest_y);
  for (i = 0; i < 3; i++) {
    IpicPlaneDec(w, i, dst);
    dst += w->plane[i].size;
  }
}

/* 0x800AE9E4: decode a P picture */
void HVQM4DecodePpic(SeqObj *seq, BFrame *f, u8 *dst, u8 *ref1) {
  HVQM4DecodeBpic(seq, f, dst, ref1, dst);
}

/* 0x800AEA08: decode a B picture */
void HVQM4DecodeBpic(SeqObj *seq, BFrame *f, u8 *dst, u8 *ref1, u8 *ref2) {
  u8 *data = (u8 *)f + sizeof(*f);
  Work *w = seq->work;
  w->unk_shift = f->unk_shift;
  w->dc_shift = f->dc_shift;
  w->mv[0][0] = f->mv[0][0];
  w->mv[1][0] = f->mv[0][1];
  w->mv[0][1] = f->mv[1][0];
  w->mv[1][1] = f->mv[1][1];
  setCode(&w->type[0].buf, (u32 *)(data + f->ofs[0]));
  setCode(&w->type_run[0].buf, (u32 *)(data + f->ofs[1]));
  setCode(&w->type[1].buf, (u32 *)(data + f->ofs[2]));
  setCode(&w->type_run[1].buf, (u32 *)(data + f->ofs[3]));
  setCode(&w->dc[0].buf, (u32 *)(data + f->ofs[4]));
  setCode(&w->scale[0].buf, (u32 *)(data + f->ofs[5]));
  setCode(&w->fix[0], (u32 *)(data + f->ofs[6]));
  setCode(&w->dc[1].buf, (u32 *)(data + f->ofs[7]));
  setCode(&w->scale[1].buf, (u32 *)(data + f->ofs[8]));
  setCode(&w->fix[1], (u32 *)(data + f->ofs[9]));
  setCode(&w->dc[2].buf, (u32 *)(data + f->ofs[10]));
  setCode(&w->scale[2].buf, (u32 *)(data + f->ofs[11]));
  setCode(&w->fix[2], (u32 *)(data + f->ofs[12]));
  setCode(&w->mv_h.buf, (u32 *)(data + f->ofs[13]));
  setCode(&w->mv_v.buf, (u32 *)(data + f->ofs[14]));
  setCode(&w->mb_type.buf, (u32 *)(data + f->ofs[15]));
  setCode(&w->mb_proc.buf, (u32 *)(data + f->ofs[16]));
  readTree(&w->type[0], 0, 0);
  readTree(&w->type_run[0], 0, 0);
  readTree(&w->dc[0], 1, f->dc_shift);
  readTree(&w->scale[0], 0, 2);
  readTree(&w->mv_h, 1, 0);
  readTree(&w->mb_type, 0, 0);
  w->dc_max = 0x7f << f->dc_shift;
  w->dc_min = -0x80 << f->dc_shift;
  BpicPlaneDec(seq, dst, ref1, ref2);
}

/* Stream magic, checked by HVQM4PlayerEx.c. */
char HVQM4Version[] = "HVQM4 1.5";
