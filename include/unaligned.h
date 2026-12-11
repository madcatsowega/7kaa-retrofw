#ifndef UNALIGNED_H
#define UNALIGNED_H

/*
 * MIPS (JZ4760) SIGBUS on unaligned lh/lw/lwc1.
 * Resource bitmaps and #pragma pack(1) objects are often odd-aligned.
 */

#include <stdint.h>

static inline uint16_t load_u16_le(const void *p)
{
	const unsigned char *b = (const unsigned char *)p;
	return (uint16_t)b[0] | ((uint16_t)b[1] << 8);
}

static inline int16_t load_s16_le(const void *p)
{
	return (int16_t)load_u16_le(p);
}

static inline uint32_t load_u32_le(const void *p)
{
	const unsigned char *b = (const unsigned char *)p;
	return (uint32_t)b[0]
	     | ((uint32_t)b[1] << 8)
	     | ((uint32_t)b[2] << 16)
	     | ((uint32_t)b[3] << 24);
}

static inline void store_u16_le(void *p, uint16_t v)
{
	unsigned char *b = (unsigned char *)p;
	b[0] = (unsigned char)v;
	b[1] = (unsigned char)(v >> 8);
}

static inline void store_u32_le(void *p, uint32_t v)
{
	unsigned char *b = (unsigned char *)p;
	b[0] = (unsigned char)v;
	b[1] = (unsigned char)(v >> 8);
	b[2] = (unsigned char)(v >> 16);
	b[3] = (unsigned char)(v >> 24);
}

#define ua_bitmap_width(p)  ((int)load_s16_le(p))
#define ua_bitmap_height(p) ((int)load_s16_le((const char *)(p) + 2))

#endif
