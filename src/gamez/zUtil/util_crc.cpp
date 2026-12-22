/* SOCOM 2's checksum unit (its place: between util_memcard.cpp and util_options.cpp; guess: the
 * file's name, no string gives it) */
#include "zutil.h"
#include <string.h>

/* s2_proto 0x5599b0: new; the table is filled; guess: the names of both */
static bool crc32_ready;
/* s2_proto 0x5c7990: new; one entry a byte value */
static u32 crc32_table[256];

/* the lowest `bits` bits of value in reverse order (written out twice in crc32_init) */
static inline u32 reflect(u32 value, s32 bits)
{
	u32 result = 0;

	for (s32 i = 1; i < bits + 1; i++)
	{
		if ((value & 1) != 0)
			result |= 1 << (bits - i);

		value >>= 1;
	}

	return result;
}

/* s2_proto 0x368d40: new */
static void crc32_init()
{
	/* the usual CRC-32 table (polynomial 0x4c11db7, reflected), made once */
	if (crc32_ready)
		return;

	for (s32 i = 0; i < 256; i++)
	{
		crc32_table[i] = reflect(i, 8) << 24;

		for (s32 j = 0; j < 8; j++)
			crc32_table[i] = (crc32_table[i] << 1) ^ ((crc32_table[i] & 0x80000000) != 0 ? 0x4c11db7 : 0);

		crc32_table[i] = reflect(crc32_table[i], 32);
	}

	crc32_ready = true;
}

/* s2_proto 0x368ca0: new */
u32 crc32(const char* str)
{
	/* the CRC-32 of a string without its end; 0 for NULL */
	if (str == NULL)
		return 0;

	const u8* at = reinterpret_cast<const u8*>(str);
	s32 length = strlen(str);
	crc32_init();
	u32 crc = 0xffffffff;

	while (length != 0)
	{
		length--;
		crc = (crc >> 8) ^ crc32_table[(crc & 0xff) ^ *at++];
	}

	return ~crc;
}
