#ifndef ZUTIL_STABLE_H
#define ZUTIL_STABLE_H
#include <string>
#include <vector>

#include "gamez/zSystem/zsys.h"

namespace zar
{
	class CKey;
}

class CSTable : public std::vector<char*>
{
public:
	CSTable();
	CSTable(size_t size, size_t count);
	~CSTable();

	void LoadTable(void* buffer, size_t bytes, bool owner);

	/* the buffer is dropped (freed when owner); inline in SOCOM 2 (Relocate 0x367f50 (s2)) */
	void ReleaseBuffer(bool owner)
	{
		if (owner)
		{
			if (m_buffer != NULL)
				_zfree(m_buffer, "util_stable.cpp", 197);

			m_buffer = NULL;
		}

		m_buffer = NULL;
	}

	char* CreateString(const char* str);

	/* Pack: the binary has only Pack__7CSTableFPFP7CSTablePv_vPv, declared below */

	bool m_owner;
	char* m_buffer;
	u32 m_bytes;
	u32 m_reserve;
	/* @socom-skeleton decl 7CSTable */
public:
	int Relocate(void *buffer, u32 reserve, bool owner);
	unsigned int Pack(void (*)(CSTable *, void *), void *);
	/* SOCOM 2: virtual, in this order (0x5554c0 (s2)) */
	virtual void Clear();
	virtual void Destroy();
	virtual char * FindString(const char *) const;
	virtual void OnStringAdded(const char* str);     /* after a string was put in */
	virtual char* OnOverflow(const char* str);       /* the buffer or the table is full; NULL: the string is refused */
	/* @socom-skeleton end 7CSTable */
};

/* SOCOM 2: texts in UTF-8, one to three bytes a character */
u16 utf8_decode(const char* const& str); /* the character at str */
u32 utf8_len(const char* const& str);    /* its bytes */
void utf8_append(std::string& str, u16 character);
#endif