#ifndef ZBONE_H
#define ZBONE_H

/* port: forward declarations for names this header uses */
class CZSIScript;
#include <vector>
#include "gamez/zArchive/zar.h"

bool zBoneInit();
bool zBoneOpen();
bool zBoneLoadAll();
bool zBoneClose();
void zBoneUnloadAll();

/* The release's CScriptArchive is 196 bytes (was 180): the script array at +0x0, the archive
 * at +0xc (180 bytes, was 164: zar.h), the freed word at +0xc0 (was +0xb0); the static's
 * constructor (__sinit_bone_init.cpp 0x481bc0 (release)) builds the vector at +0x0, then the
 * CZAR at +0xc with (NULL, NULL), then zeroes +0xc0.
 * The CZAR is a member, not a base, in both executables (the debug data has no record of the
 * class, only three mangled symbols): the list/vector is built before it (0x46a6a4 / 0x481bd4
 * (release), then CZAR() 0x46a6b8 / 0x481be8 (release)), no vtable of CScriptArchive is stored
 * or restored (none exists: no __vt__14CScriptArchive), and the destructor runs ~CZAR(+0xc)
 * before the list's / vector's destructor (0x1dd48c / 0x1dec98, 0x1decb0 (release)): reverse
 * member order. */
class CScriptArchive
{
public:
	/* the scripts fetched so far */
	std::vector<CZSIScript*> m_scripts; /* release: retyped, was std::list<CZSIScript*>: an MSL __vector_pod<unsigned> (size at +0x4, data at +0x8; still 12 bytes), walked by index in Fetch 0x1dea50 (release) and zBoneUnloadAll 0x1decf0 (release) */

	/* +0xc: motion.zar. name: the user's decision, row M85 */
	zar::CZAR m_archive; /* release: 180 bytes, was 164 (zar.h) */

	/* the word after the archive (+0xb0; release: moved to +0xc0, the CZAR grew): freed by the
	 * destructor at bone_archive.cpp line 73; nothing in either executable stores to it but
	 * the static's constructor (0). name: the user's decision, row M86 */
	void *m_buffer;

	CScriptArchive() : m_buffer(NULL) {}

	/* @socom-skeleton decl 14CScriptArchive */
public:
	~CScriptArchive();
	bool Fetch(const char *, CZSIScript *, bool); /* bool: 0x1dd220 */
	bool LoadAll(); /* bool: 0x1dd1f0 */
	/* @socom-skeleton end 14CScriptArchive */
	bool Fetch(CZSIScript *, int); /* 0x1dea00 (release), new; name: the user's decision, row 38 */
};

/* port: bone_archive_version is file-local (static) data in bone_init.cpp (ELF local symbol) */
extern CScriptArchive boneArchive;
extern size_t Sizeof_MotionRdr;
extern void* pBuffer_MotionRdr;
#endif
