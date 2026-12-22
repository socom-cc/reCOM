#ifndef ZREADER_LOCAL_H
#define ZREADER_LOCAL_H
#include <stack>
#include <vector>

#include "zrdr.h"

#include <ctype.h>

class CRdrEditor : public CRdrFile
{
public:
	bool push(const char* tag);
	bool pop();

	bool addint(const char* tag, s32 value);
	bool addintnode(s32 value);
	bool addfloatnode(f32 value);
	bool addSTRING(const char* tag, const char* value);
	bool addPNT3D(const char* tag, const PNT3D& value);
	bool addrdrnode(_zrdr* node);
	bool addstringnode(const char* node);

	typedef std::vector<_zrdr*> CRDRNodeVec; /* the name: the symbol of the stack's back() (0x243ff0 (release)) */

	std::stack<CRDRNodeVec*> m_stack; /* the open arrays, each allocated by push and deleted by pop */
	/* @socom-skeleton decl 10CRdrEditor */
public:
	CRdrEditor();
	~CRdrEditor();
	/* @socom-skeleton end 10CRdrEditor */
};
#endif