/* SOCOM 2's util_localization.cpp (its name: the string 0x527770 (s2)) */
#include "util_localization.h"
#include <algorithm>
#include <libscf.h> /* sceScfGetLanguage */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "gamez/zReader/zrdr.h"
#include "gamez/zSound/zsnd.h"
#include "gamez/zTwoD/ztwod.h"
#include "gamez/zValve/zvalve.h"

/* 0x50b690 (s2; not in the data map): the folders, by LOCALE_LANGUAGE */
static const char* locale_folders[LANGUAGE_COUNT] = {"STATES", "UK", "FRANCE", "GERMANY", "SPAIN", "ITALY", "JAPAN", "KOREA", "TEST"};

/* s2_proto 0x5589f8: new; guess: the name. The texts come from the disc's archives RUN\LOCALE\<folder>\<name>LOC.zar; when false, from the text files under DATA */
static bool locale_from_archive = true;

/* s2_proto 0x5599c4: new; guess: the name */
static u8 locale_language;

/* guess: a function object (std::sort takes one by value, one byte) */
struct compare_locale_id
{
	bool operator()(const CLocaleEntry& a, const CLocaleEntry& b) const { return a.m_id < b.m_id; }
};

/* s2_proto 0x36b110: new */
void CLocale::SetLanguage(LOCALE_LANGUAGE language)
{
	if (language != locale_language)
	{
		locale_language = language;
		C2DString::GetLocale()->Reload(language);
		C2DString::LocaleChanged();
		CSnd::OpenVoiceArchives(language);
	}

	CValve::Create("LanguageChoice", VALVE_TYPE::VTYPE_TEMP)->Set(language);
}

/* s2_proto 0x36b0d0: new */
LOCALE_LANGUAGE CLocale::Init()
{
	/* ELF quirk kept: nothing ever stores LANGUAGE_UNSET, so the console's own language is
	 * not asked for and the language stays STATES until UISelectLocale changes it */
	if (locale_language == LANGUAGE_UNSET)
		SetLanguage(GetLang("SYSTEM"));

	return static_cast<LOCALE_LANGUAGE>(locale_language);
}

/* written out in FindById and FindByMsgId of CLocaleList, and in Reload */
inline void CLocaleList::Clear()
{
	m_entries.clear();
	m_strings.Clear();

	for (s32 i = 0; i < 17; i++)
		m_hash[i].clear();

	m_last = NULL;
}

/* s2_proto 0x36b010: new */
CLocaleEntry* CLocaleList::FindById(s32 id)
{
	/* ELF quirk kept: an id at or below the first entry's gives the first entry (not reached
	 * with a parsed list: its first entry is number 0) */
	if (id <= 0 || m_max_id < id)
		return NULL;

	if (m_last != NULL && id == m_last->m_id)
		return m_last;

	CLocaleEntry* entries = m_entries.data();

	if (id <= entries->m_id)
		return entries;

	for (u32 i = 0; i < m_entries.size(); i++)
	{
		if (id == entries[i].m_id)
		{
			m_last = &entries[i];
			return m_last;
		}
	}

	return NULL;
}

inline u32 CLocaleList::Hash(const char* msg_id)
{
	return abs(msg_id[0] + msg_id[strlen(msg_id) >> 1]) % 17;
}

/* s2_proto 0x36ae60: new */
CLocaleEntry* CLocaleList::FindByMsgId(const char* msg_id)
{
	if (msg_id == NULL || *msg_id == '\0' || *msg_id != '_')
		return NULL;

	if (m_last != NULL && strcmp(msg_id, m_last->m_msg_id) == 0)
		return m_last;

	std::vector<CLocaleEntry*>& bucket = m_hash[Hash(msg_id)];

	for (std::vector<CLocaleEntry*>::iterator it = bucket.begin(); it != bucket.end(); ++it)
	{
		if (strcmp(msg_id, (*it)->m_msg_id) == 0)
		{
			m_last = *it;
			return m_last;
		}
	}

	return NULL;
}

/* s2_proto 0x36ad50: new */
LOCALE_LANGUAGE CLocale::GetLang(const char* name)
{
	/* a folder's name; NULL or SYSTEM: the console's language; UK for any other */
	if (name != NULL && strcasecmp(name, "SYSTEM") != 0)
	{
		for (s32 i = 0; i < LANGUAGE_COUNT; i++)
		{
			if (strcasecmp(name, locale_folders[i]) == 0)
				return static_cast<LOCALE_LANGUAGE>(i);
		}

		return LANGUAGE_UK;
	}

	switch (sceScfGetLanguage())
	{
	case SCE_JAPANESE_LANGUAGE:
		return LANGUAGE_UK;
	case SCE_ENGLISH_LANGUAGE:
		return LANGUAGE_UK;
	case SCE_FRENCH_LANGUAGE:
		return LANGUAGE_FRANCE;
	case SCE_SPANISH_LANGUAGE:
		return LANGUAGE_SPAIN;
	case SCE_GERMAN_LANGUAGE:
		return LANGUAGE_GERMANY;
	case SCE_ITALIAN_LANGUAGE:
		return LANGUAGE_ITALY;
	case SCE_DUTCH_LANGUAGE:
		return LANGUAGE_UK;
	case SCE_PORTUGUESE_LANGUAGE:
		return LANGUAGE_UK;
	default:
		return LANGUAGE_UK;
	}
}

/* written out three times in Parse's 0x36a850; the test: never more than was reserved */
inline void CLocaleList::Add(s32 id, const char* text, const char* msg_id)
{
	if (m_entries.size() < m_entries.capacity())
	{
		m_max_id = m_max_id < id ? id : m_max_id;
		const char* text_copy = m_strings.CreateString(text);
		m_entries.push_back(CLocaleEntry(id, m_strings.CreateString(msg_id), text_copy));
	}
}

/* s2_proto 0x36a850: new */
void CLocaleList::Parse(const char* name, CRdrFile* rdr)
{
	/* an empty entry 0, then the file's {ID, MSG_ID, LOCALIZED} records, sorted by id and
	 * hashed by message id. SCALE and OFFSET are read and not used */
	Add(0, "", "");

	if (rdr != NULL)
	{
		const _zrdr* list = rdr->Get(0);
		s32 count = list->GetArraySize();
		m_entries.reserve(count + 1);

		for (s32 i = 0; i < 17; i++)
			m_hash[i].reserve(count + 1);

		m_strings.reserve(count * 2 + 1);

		for (s32 i = 0; i < count; i++)
		{
			const _zrdr* record = list->Get(i);
			s32 id = 0;
			zrdr_findint(record, "ID", &id, 1);
			const char* msg_id = NULL;

			if (zrdr_findstring(record, "MSG_ID") != NULL)
				msg_id = zrdr_findstring(record, "MSG_ID");

			const char* text = zrdr_findstring(record, "LOCALIZED");
			f32 scale = 1.0f;
			zrdr_findreal(record, "SCALE", &scale, 1);
			s32 offset[2] = {0, 0};
			zrdr_findint(record, "OFFSET", offset, 2);
			Add(id, text, msg_id);
		}
	}

	std::sort(m_entries.begin(), m_entries.end(), compare_locale_id());

	for (std::vector<CLocaleEntry>::iterator it = m_entries.begin(); it != m_entries.end(); ++it)
		m_hash[Hash(it->m_msg_id)].push_back(&*it);

	sprintf(m_name, "%s", name);

	/* the strings move from the 0x12c00 bytes they were read into to a block that fits */
	if (m_strings.m_bytes < 0x5c00)
	{
		u32 size = m_strings.m_bytes < 0x800 ? 0x800 : 0x5c00;
		s32 moved = m_strings.Relocate(_malloc(size, "util_localization.cpp", 452), size, true);

		for (std::vector<CLocaleEntry>::iterator it = m_entries.begin(); it != m_entries.end(); ++it)
		{
			it->m_msg_id += moved;
			it->m_text += moved;
		}
	}
}

/* s2_proto 0x36a570: new */
void CLocale::Load(const char* name, LOCALE_LANGUAGE language)
{
	char reader[256];
	char archive[256];
	char path[256];

	if (name == NULL || FindList(name) != NULL)
		return;

	CRdrFile* rdr;

	if (locale_from_archive)
	{
		sprintf(reader, "%sLOC.rdr", name);
		sprintf(archive, "%sLOC.zar", name);
		sprintf(path, "RUN\\LOCALE\\%s", locale_folders[language]);
		CRdrArchive::AddArchive(archive, path)->ReOpen(CRdrArchive::version, 1);
		rdr = zrdr_read(reader, NULL, ZRDR_FLAG_NONALLOC);
	}
	else
	{
		sprintf(reader, "DATA\\COMMON\\ZRDR\\LOCRDR\\%s\\%sLOC.rdr", locale_folders[language], name);
		rdr = zrdr_read(reader, NULL, 0);
	}

	if (rdr != NULL)
	{
		CLocaleList* list = new CLocaleList(rdr->Get(0)->GetArraySize());
		list->Parse(name, rdr);
		m_lists.push_back(list);
	}

	if (locale_from_archive)
	{
		sprintf(archive, "%sLOC.zar", name);
		sprintf(path, "RUN\\LOCALE\\%s", locale_folders[language]);
		CRdrArchive::RemoveArchive(archive, path);
	}

	if (rdr != NULL)
		zrdr_free(rdr);
}

/* s2_proto 0x36a3c0: new */
void CLocale::Unload(const char* name)
{
	for (std::vector<CLocaleList*>::iterator it = m_lists.begin(); it != m_lists.end();)
	{
		if (strcmp((*it)->m_name, name) == 0)
		{
			CLocaleList* list = *it;
			it = m_lists.erase(it);
			delete list;
		}
		else
		{
			++it;
		}
	}

	m_last = NULL;
}

/* s2_proto 0x36a380: new */
u16 CLocale::GetId(const char* msg_id, const char* list)
{
	CLocaleEntry* entry = FindByMsgId(msg_id, list);
	return entry != NULL ? entry->m_id : 0;
}

/* s2_proto 0x36a340: new */
const char* CLocale::GetText(s32 id, const char* list)
{
	CLocaleEntry* entry = FindById(id, list);
	return entry != NULL ? entry->m_text : "(UNLOCALIZED)";
}

/* s2_proto 0x36a110: new */
void CLocale::Reload(LOCALE_LANGUAGE language)
{
	/* every list again in the new language, under its own name */
	char reader[256];
	char archive[256];
	char path[256];

	for (std::vector<CLocaleList*>::iterator it = m_lists.begin(); it != m_lists.end(); ++it)
	{
		(*it)->Clear();
		const char* name = (*it)->m_name;
		CRdrFile* rdr;

		if (locale_from_archive)
		{
			sprintf(reader, "%sLOC.rdr", name);
			sprintf(archive, "%sLOC.zar", name);
			sprintf(path, "RUN\\LOCALE\\%s", locale_folders[language]);
			CRdrArchive::AddArchive(archive, path)->ReOpen(CRdrArchive::version, 1);
			rdr = zrdr_read(reader, NULL, ZRDR_FLAG_NONALLOC);
		}
		else
		{
			sprintf(reader, "DATA\\COMMON\\ZRDR\\LOCRDR\\%s\\%sLOC.rdr", locale_folders[language], name);
			rdr = zrdr_read(reader, NULL, 0);
		}

		if (rdr != NULL)
			(*it)->Parse((*it)->m_name, rdr);

		if (locale_from_archive)
		{
			sprintf(archive, "%sLOC.zar", (*it)->m_name);
			sprintf(path, "RUN\\LOCALE\\%s", locale_folders[language]);
			CRdrArchive::RemoveArchive(archive, path);
		}

		if (rdr != NULL)
			zrdr_free(rdr);
	}

	m_last = NULL;
}

/* written out in Load, FindById and FindByMsgId */
inline CLocaleList* CLocale::FindList(const char* name)
{
	if (name != NULL)
	{
		for (std::vector<CLocaleList*>::iterator it = m_lists.begin(); it != m_lists.end(); ++it)
		{
			if (strcmp(name, (*it)->m_name) == 0)
				return *it;
		}
	}

	return NULL;
}

/* s2_proto 0x369f70: new */
CLocaleEntry* CLocale::FindById(s32 id, const char* name)
{
	/* the last one found first, whatever list is asked for (ELF) */
	if (m_last != NULL && id == m_last->m_id)
		return m_last;

	if (name == NULL)
	{
		for (std::vector<CLocaleList*>::iterator it = m_lists.begin(); it != m_lists.end(); ++it)
		{
			CLocaleEntry* entry = (*it)->FindById(id);

			if (entry != NULL)
			{
				m_last = entry;
				return entry;
			}
		}

		return NULL;
	}

	CLocaleList* list = FindList(name);

	if (list == NULL)
		return NULL;

	CLocaleEntry* entry = list->FindById(id);

	if (entry != NULL)
		m_last = entry;

	return entry;
}

/* s2_proto 0x369d80: new */
CLocaleEntry* CLocale::FindByMsgId(const char* msg_id, const char* name)
{
	if (msg_id == NULL || *msg_id == '\0' || *msg_id != '_')
		return NULL;

	if (m_last != NULL && strcmp(msg_id, m_last->m_msg_id) == 0)
		return m_last;

	if (name == NULL)
	{
		for (std::vector<CLocaleList*>::iterator it = m_lists.begin(); it != m_lists.end(); ++it)
		{
			CLocaleEntry* entry = (*it)->FindByMsgId(msg_id);

			if (entry != NULL)
			{
				m_last = entry;
				return entry;
			}
		}

		return NULL;
	}

	CLocaleList* list = FindList(name);

	if (list == NULL)
		return NULL;

	CLocaleEntry* entry = list->FindByMsgId(msg_id);

	if (entry != NULL)
		m_last = entry;

	return entry;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x36a500: new; library instance; std::vector<unsigned_int>::~vector */
/* s2_proto 0x36a830: new; library instance; std::vector<unsigned_int>::vector */
/* s2_proto 0x36b1b0: new; library instance; std::sort<CLocaleEntry*,compare_locale_id> */
/* s2_proto 0x36b950: new; library instance; std::__vector_imp<CLocaleEntry,0>::insert */
/* s2_proto 0x36be60: new; library instance; std::__vector_imp<CLocaleEntry,0>::reserve */
/* s2_proto 0x36c040: new; library instance; std::__vector_imp<CLocaleEntry,0>::clear */
/* s2_proto 0x36c090: new; library instance; std::vector<CLocaleEntry>::~vector */
/* s2_proto 0x36c140: new; library instance; std::__sort132<CLocaleEntry*,compare_locale_id> */
/* s2_proto 0x36c420: new; library instance; std::__selection_sort<CLocaleEntry*,compare_locale_id> */
/* s2_proto 0x5276b8: new; the string "%sLOC.rdr" */
/* s2_proto 0x5276c8: new; the string "%sLOC.zar" */
/* s2_proto 0x5276d8: new; the string "RUN\\LOCALE\\%s" */
/* s2_proto 0x5276f0: new; the string "DATA\\COMMON\\ZRDR\\LOCRDR\\%s\\%sLOC.rdr" */
/* s2_proto 0x527718: new; the string "(UNLOCALIZED)" */
/* s2_proto 0x527728: new; the string "" */
/* s2_proto 0x527730: new; the string "ID" */
/* s2_proto 0x527738: new; the string "MSG_ID" */
/* s2_proto 0x527740: new; the string "LOCALIZED" */
/* s2_proto 0x527750: new; the string "SCALE" */
/* s2_proto 0x527758: new; the string "OFFSET" */
/* s2_proto 0x527760: new; the string "%s" */
/* s2_proto 0x527770: new; the string "util_localization.cpp" */
/* s2_proto 0x527788: new; the string "SYSTEM" */
/* s2_proto 0x527790: new; GetLang's jump table, eight cases */
/* s2_proto 0x5277b0: new; the string "LanguageChoice" */
/* s2_proto 0x5277c0: new; the string "vector::insert length error\n" */
/* s2_proto 0x5277e0: new; the string "vector::reserve length error\n" */
/* s2_proto 0x527800: new; the string "Memory allocation failure" */
/* s2_proto 0x5589fc: new; std::sort's own counter (-4 .. 5) */
