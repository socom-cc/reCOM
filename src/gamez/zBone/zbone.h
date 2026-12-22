#ifndef ZBONE_H
#define ZBONE_H

/* port: forward declarations for names this header uses */
class CZSIScript;
class CZSIScriptCommon;
class CScriptArchive;
class CRdrFile;
#include <vector>
#include "gamez/zArchive/zar.h"

/* SOCOM 2 has two archives, the game's motions (zBoneOpen, CMission::Init) and the mission's own (zBoneOpenMission,
 * LoadWorld; zBoneCloseMission, UnloadTheWorld). Each entry of motion.rdr sets up the script's record
 * when its archive is read, once for all bodies. */
void zBoneOpen(); /* SOCOM 2: opens, reads and closes the archive, and applies motion.rdr */
void zBoneOpenMission(const char *path, CRdrFile *rdr); /* path: the mission's directory with the slash; rdr: its motion.rdr */
void zBoneCloseMission();
void zBoneUnloadAll(CScriptArchive *archive);
unsigned int zBoneGetSizeof_MotionRdr();
void *zBoneGetpBuffer_MotionRdr();
CScriptArchive *zBoneGetMissionArchive();
CScriptArchive *zBoneGetArchive();
void zBoneSetArchive(CScriptArchive *archive);
CScriptArchive *zBoneGetCurrentArchive();

/* SOCOM 2: an animation of motion.rdr that has transition speeds; AnimSet::AddBlendable takes them (0x318140 (s2)).
 * guess: the names */
struct ANIM_TRANSITION
{
	s32 m_anim; /* the index in m_anims */
	f32 m_speed_a; /* transition_speed_A */
	f32 m_speed_b;
};

/* The release's CScriptArchive is 196 bytes (was 180): the script array at +0x0, the archive
 * at +0xc (180 bytes, was 164: zar.h), the freed word at +0xc0 (was +0xb0); the static's
 * constructor (__sinit_bone_init.cpp 0x481bc0 (release)) builds the vector at +0x0, then the
 * CZAR at +0xc with (NULL, NULL), then zeroes +0xc0.
 * The CZAR is a member, not a base, in both executables (the debug data has no record of the
 * class, only three mangled symbols): the list/vector is built before it (0x46a6a4 / 0x481bd4
 * (release), then CZAR() 0x46a6b8 / 0x481be8 (release)), no vtable of CScriptArchive is stored
 * or restored (none exists: no __vt__14CScriptArchive), and the destructor runs ~CZAR(+0xc)
 * before the list's / vector's destructor (0x1dd48c / 0x1dec98, 0x1decb0 (release)): reverse
 * member order.
 * SOCOM 2's is 252 bytes: the CZAR is 184, and what follows m_buffer is new. pBuffer_MotionRdr, Sizeof_MotionRdr
 * and is_init were bone_init.cpp's; the names of the other new members are invented. */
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
	char *m_buffer; /* SOCOM 2: +0xc4, a string (the destructor's unreached code would copy one, bone_archive.cpp) */

	void *pBuffer_MotionRdr; /* +0xc8: the archive's data, which the scripts are read in place from */
	size_t Sizeof_MotionRdr; /* +0xcc */
	u16 m_script_count; /* +0xd0: the scripts LoadAll read */
	u8 m_archive_id : 2; /* +0xd2: 1 the game's, 2 the mission's, 0 without scripts; the anim tables know the archive by it */
	u8 is_init : 1;
	CRdrFile *MotionRdr; /* +0xd4: motion.rdr, while it is read */
	std::vector<CZSIScriptCommon*> m_commons; /* +0xd8: the record of every script (was CZSIScriptCommon::list) */
	std::vector<CZSIScriptCommon*> m_anims; /* +0xe4: the same by the index in motion.rdr, NULL without a script */
	std::vector<ANIM_TRANSITION*> m_transitions; /* +0xf0 */

	CScriptArchive() { Init(); }

	/* @socom-skeleton decl 14CScriptArchive */
public:
	~CScriptArchive();
	bool LoadAll(); /* bool: 0x1dd1f0 */
	/* @socom-skeleton end 14CScriptArchive */
	/* SOCOM 2 */
	void Init();
	CZSIScriptCommon *Find(const char *name);
	CRdrFile *GetMotionRdr(const char *file, const char *path);
	CRdrFile *SetMotionRdr(CRdrFile *rdr);
	void FreeMotionRdr(CRdrFile *keep);
	bool ReadMotionRdr();
	void SetAnimTable();
	void ClearAnimTable();
private:
	void SetBuffer(const char *str);
};

/* port: bone_archive_version is file-local (static) data in bone_init.cpp (ELF local symbol) */
extern CScriptArchive boneArchive;
extern CScriptArchive boneArchiveMission;
extern CScriptArchive *pBoneArchive; /* the archive being read; NULL once one was unloaded */
#endif
