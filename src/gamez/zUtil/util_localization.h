#ifndef ZUTIL_LOCALIZATION_H
#define ZUTIL_LOCALIZATION_H
/* SOCOM 2: the texts of the menus and missions in the chosen language (util_localization.cpp). The
 * header's name and the members' are guesses. */
#include <vector>

#include "util_language.h"
#include "util_stable.h"

class CRdrFile;

/* one text: 12 bytes, its strings in the list's table */
class CLocaleEntry
{
public:
	CLocaleEntry(u16 id, const char* msg_id, const char* text) : m_id(id), m_msg_id(msg_id), m_text(text) {}
	~CLocaleEntry() { m_id = 0; }

	u16 m_id;
	const char* m_msg_id; /* "_..." */
	const char* m_text;
};

/* one <name>LOC.rdr: 320 bytes */
class CLocaleList
{
public:
	CLocaleList(u32 count) : m_max_id(-1), m_strings(0x12c00, count * 2 + 1), m_last(NULL) { m_entries.reserve(1); }

	void Clear();
	void Parse(const char* name, CRdrFile* rdr);
	CLocaleEntry* FindById(s32 id);
	CLocaleEntry* FindByMsgId(const char* msg_id);

	s32 m_max_id;
	CSTable m_strings;                    /* +0x4 */
	std::vector<CLocaleEntry> m_entries;  /* +0x24: sorted by id */
	char m_name[64];                      /* +0x30 */
	CLocaleEntry* m_last;                 /* +0x70: the last one found */
	std::vector<CLocaleEntry*> m_hash[17]; /* +0x74: by m_msg_id */

private:
	void Add(s32 id, const char* text, const char* msg_id);
	static u32 Hash(const char* msg_id);
};

class CLocale
{
public:
	CLocale() : m_last(NULL) {}

	static LOCALE_LANGUAGE Init();
	static void SetLanguage(LOCALE_LANGUAGE language);
	static LOCALE_LANGUAGE GetLang(const char* name);

	void Load(const char* name, LOCALE_LANGUAGE language);
	void Unload(const char* name);
	void Reload(LOCALE_LANGUAGE language);
	u16 GetId(const char* msg_id, const char* list = NULL);
	const char* GetText(s32 id, const char* list = NULL);
	CLocaleEntry* FindById(s32 id, const char* list = NULL);
	CLocaleEntry* FindByMsgId(const char* msg_id, const char* list = NULL);

private:
	CLocaleList* FindList(const char* name);

	std::vector<CLocaleList*> m_lists;
	CLocaleEntry* m_last; /* +0xc: the last one found */
};
#endif
