/* The small blocks of SOCOM 2: six pools, asked by the copy of a string (_zstrdup) and given back to by _zfree. In
 * SOCOM 1 the pools stood in main.cpp and served operator new and delete, which are the library's now (main.cpp).
 * The class template's name is SOCOM 1's (DWARF _zmalloc<four>); the records' names after its four and twelve. */
#include "gamez/zSystem/zsys.h"
#include <string.h>

struct four
{
	four* next;
};

struct eight
{
	eight* next;
	u32 dummy[1];
};

struct twelve
{
	twelve* next;
	u32 dummy[2];
};

struct sixteen
{
	sixteen* next;
	u32 dummy[3];
};

struct twenty
{
	twenty* next;
	u32 dummy[4];
};

struct twentyfour
{
	twentyfour* next;
	u32 dummy[5];
};

/* Every pool raises this mark past its page (init_page); _zfree looks into the pools only for a block below it */
/* 0x55a100 (s2); from main.cpp */
void* zmalloc_pool_top;

template<typename T>
class _zmalloc
{
public:
	/* s2_proto 0x4ff160: deviating; the two new counts are cleared too; init_page raises zmalloc_pool_top 0x55a100, which was main.cpp's (_zmalloc<sixteen>; the same of twenty 0x4ff260, twelve 0x4ff050, four 0x4fee50) */
	_zmalloc(size_t count)
	{
		m_bytes = sizeof(T);
		m_size = count;
		m_count = 0;
		m_peak = 0;
		m_overflow = 0;
		m_allocs = 0;
		m_frees = 0;
		init_page();
	}

	/* one page of m_size records, chained into the free list. ELF: the page's end is counted in records of
	 * m_size * sizeof(T) (bytes taken as records) and the mark stands four records past it, far above the page */
	/* 0x4ff1b0 (s2), _zmalloc<sixteen> (0x4ff2b0 twenty, 0x4ff0a0 twelve, 0x4feea0 four): _calloc's tag was "main.cpp", 106 */
	void init_page()
	{
		T* p = (T*)_calloc(sizeof(T), m_size, "mem_overload.cpp", 93);
		m_page = p;
		m_head = p;

		T* end = m_page + m_size * sizeof(T);
		if (zmalloc_pool_top < (void*)end)
			zmalloc_pool_top = end + 4;

		for (u32 i = 0; i < m_size - 1; i++)
		{
			p->next = p + 1;
			p++;
		}

		p->next = NULL;
		m_tail = p + 1;
	}

	/* a record; an empty pool counts the overflow and asks the heap. In line in _zalloc: SOCOM 1's function
	 * _zmalloc::acquire is gone as a function of its own */
	void* take(size_t size)
	{
		if (size != m_bytes)
			return NULL;

		if (m_head == NULL)
		{
			m_overflow++;
			return _malloc(sizeof(T), "unknown", 0);
		}

		m_count++;
		m_allocs++;

		if (m_peak < m_count)
			m_peak = m_count;

		T* p = m_head;
		m_head = p->next;
		return p;
	}

	/* whether the block was one of this pool's; it is then on the free list again. In line in _zfree (SOCOM 1: _zmalloc::release) */
	bool give(void* block)
	{
		T* p = (T*)block;

		if (p < m_page || p >= m_tail)
			return false;

		m_count--;
		m_frees++;
		p->next = m_head;
		m_head = p;
		return true;
	}

private:
	T* m_page;
	T* m_head;
	T* m_tail; /* one past the last record */

	u32 m_bytes;
	u32 m_size;
	u32 m_count;
	u32 m_peak;
	u32 m_overflow;
	u32 m_allocs; /* +0x20 (s2), new: only counted. guess: the name */
	u32 m_frees;  /* +0x24 (s2), new: only counted. guess: the name */
};

static void* _zalloc(size_t size);

/* The pools, built in this order by the unit's initialiser (0x553180 (s2)). A state of theGame (main.cpp) is built
 * before them: its name finds an empty pool and comes from the heap, and _zfree gives it back there */
/* s2_proto 0x608400: new */
/* s2_proto 0x4ff370: new; _zmalloc<twentyfour>'s constructor */
/* s2_proto 0x4ff3c0: new; _zmalloc<twentyfour>::init_page */
static _zmalloc<twentyfour> twentyfour_pool(1300);

/* s2_proto 0x608430: new; 4700 records as in the release */
static _zmalloc<twenty> twenty_pool(4700);

/* s2_proto 0x608460: new; 13500 records (were 12500 (release)) */
static _zmalloc<sixteen> sixteen_pool(13500);

/* s2_proto 0x608490: new; 7000 records (were 8000 (release)) */
static _zmalloc<twelve> twelve_pool(7000);

/* s2_proto 0x6084c0: new */
/* s2_proto 0x4fef50: new; _zmalloc<eight>'s constructor */
/* s2_proto 0x4fefa0: new; _zmalloc<eight>::init_page */
static _zmalloc<eight> eight_pool(3000);

/* s2_proto 0x6084f0: new; 11350 records as in the release */
static _zmalloc<four> four_pool(11350);

/* s2_proto 0x4fe590: new; a copy of a string: up to 24 characters with the end in a pool's block of the next multiple of four, a longer one through _strdup */
char* _zstrdup(const char* str, const char* file, int line)
{
	int size = strlen(str) + 1;

	if ((u32)size <= 24)
	{
		char* copy = (char*)_zalloc((size + 3) / 4 * 4);

		if (copy != NULL)
			strcpy(copy, str);

		return copy;
	}

	return _strdup(str, file, line);
}

/* s2_proto 0x4fe630: new; a block back to the pool it came from, any other to _free */
void _zfree(void* block, const char* file, int line)
{
	if (block == NULL)
		return;

	if (block < zmalloc_pool_top)
	{
		if (!twelve_pool.give(block)
			&& !sixteen_pool.give(block)
			&& !four_pool.give(block)
			&& !twenty_pool.give(block)
			&& !eight_pool.give(block)
			&& !twentyfour_pool.give(block))
			_free(block, file, line);
	}
	else
	{
		_free(block, file, line);
	}
}

/* s2_proto 0x4fe940: new; a block of the pool of this very size, else of the heap */
static void* _zalloc(size_t size)
{
	void* block = NULL;

	switch (size)
	{
	case 24:
		block = twentyfour_pool.take(size);
		break;
	case 20:
		block = twenty_pool.take(size);
		break;
	case 16:
		block = sixteen_pool.take(size);
		break;
	case 12:
		block = twelve_pool.take(size);
		break;
	case 8:
		block = eight_pool.take(size);
		break;
	case 4:
		block = four_pool.take(size);
		break;
	}

	if (block == NULL)
		block = _malloc(size, "mem_overload.cpp", 285);

	return block;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x553180: new; library instance; the unit's initialiser: the six pools */
/* s2_proto 0x608404: new; twentyfour_pool, its m_head */
/* s2_proto 0x608408: new; m_tail */
/* s2_proto 0x60840c: new; m_bytes */
/* s2_proto 0x608414: new; m_count */
/* s2_proto 0x608418: new; m_peak */
/* s2_proto 0x60841c: new; m_overflow */
/* s2_proto 0x608420: new; m_allocs */
/* s2_proto 0x608424: new; m_frees */
/* s2_proto 0x608434: new; twenty_pool, its m_head */
/* s2_proto 0x608438: new; m_tail */
/* s2_proto 0x60843c: new; m_bytes */
/* s2_proto 0x608444: new; m_count */
/* s2_proto 0x608448: new; m_peak */
/* s2_proto 0x60844c: new; m_overflow */
/* s2_proto 0x608450: new; m_allocs */
/* s2_proto 0x608454: new; m_frees */
/* s2_proto 0x608464: new; sixteen_pool, its m_head */
/* s2_proto 0x608468: new; m_tail */
/* s2_proto 0x60846c: new; m_bytes */
/* s2_proto 0x608474: new; m_count */
/* s2_proto 0x608478: new; m_peak */
/* s2_proto 0x60847c: new; m_overflow */
/* s2_proto 0x608480: new; m_allocs */
/* s2_proto 0x608484: new; m_frees */
/* s2_proto 0x608494: new; twelve_pool, its m_head */
/* s2_proto 0x608498: new; m_tail */
/* s2_proto 0x60849c: new; m_bytes */
/* s2_proto 0x6084a4: new; m_count */
/* s2_proto 0x6084a8: new; m_peak */
/* s2_proto 0x6084ac: new; m_overflow */
/* s2_proto 0x6084b0: new; m_allocs */
/* s2_proto 0x6084b4: new; m_frees */
/* s2_proto 0x6084c4: new; eight_pool, its m_head */
/* s2_proto 0x6084c8: new; m_tail */
/* s2_proto 0x6084cc: new; m_bytes */
/* s2_proto 0x6084d4: new; m_count */
/* s2_proto 0x6084d8: new; m_peak */
/* s2_proto 0x6084dc: new; m_overflow */
/* s2_proto 0x6084e0: new; m_allocs */
/* s2_proto 0x6084e4: new; m_frees */
/* s2_proto 0x6084f4: new; four_pool, its m_head */
/* s2_proto 0x6084f8: new; m_tail */
/* s2_proto 0x6084fc: new; m_bytes */
/* s2_proto 0x608504: new; m_count */
/* s2_proto 0x608508: new; m_peak */
/* s2_proto 0x60850c: new; m_overflow */
/* s2_proto 0x608510: new; m_allocs */
/* s2_proto 0x608514: new; m_frees */
/* s2_proto 0x549b78: new; the string "unknown" (acquire, one for each pool) */
/* s2_proto 0x549b80: new; the string "unknown" (acquire, one for each pool) */
/* s2_proto 0x549b88: new; the string "unknown" (acquire, one for each pool) */
/* s2_proto 0x549b90: new; the string "unknown" (acquire, one for each pool) */
/* s2_proto 0x549b98: new; the string "unknown" (acquire, one for each pool) */
/* s2_proto 0x549ba0: new; the string "unknown" (acquire, one for each pool) */
