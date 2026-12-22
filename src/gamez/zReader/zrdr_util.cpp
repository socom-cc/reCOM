/* SOCOM 2's zrdr_util.cpp (its name: the string 0x51db08 (s2)). zrdr_freearray cites it too, and
 * stays in zrdr_main.cpp here, under its SOCOM 1 fence. */
#include "zrdr.h"

/* s2_proto 0x27a950: new */
_zrdr* zrdr_newarray(ZRDR_TYPE type, s32 count)
{
	/* 0x27a950 (s2): zeroed nodes; only the first one gets the type */
	if (count <= 0)
		return NULL;

	_zrdr* array = (_zrdr*)_calloc(sizeof(_zrdr), count, "zrdr_util.cpp", 74);
	array->type = type;
	return array;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x51db08: new; the string "zrdr_util.cpp" */
