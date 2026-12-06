/* Byte-order helpers: byte swaps and little-endian loads. */

#include "types.h"
#include "byteorder.h"

#ifndef DOL
ushort Swap16(ushort x) {
  return ((x >> 8) & 0xFF) | ((x << 8) & 0xFF00);
}
#endif

ulong Swap32(ulong x) {
  return (x << 24) | (((x << 8) & 0xFF0000) | ((x >> 24) | ((x >> 8) & 0xFF00)));
}

ulong Swap_half32(ulong x) {
  return (x >> 16) | (x << 16);
}

#ifndef DOL
ushort Get_le16(void *p) {
  register uchar *q = p;

  return (q[1] << 8) | q[0];
}

ulong Get_le32(void *p) {
  register uchar *q = p;

  return q[0] | ((q[1] << 8) | ((q[3] << 24) | (q[2] << 16)));
}
#endif

ushort Load_le16(uchar *p) {
  return (p[1] << 8) | p[0];
}

ulong Load_le32(uchar *p) {
  return p[0] | ((p[1] << 8) | ((p[3] << 24) | (p[2] << 16)));
}
