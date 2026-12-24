/* The mission list of SOCOM 2 (missionlist.rdr): every mission's name, number and, for the multiplayer
 * ones, its type. New in SOCOM 2; written with zAnim's menus, whose commands read it. zFTS's. */
#include "zfts.h"
#include "gamez/zValve/zvalve.h"

/* s2_proto 0x58da70: new; the mission list. name: guess */
CMissionList theMissionList;

/* s2_proto 0x23f210: new; one mission of a side at random. The chosen index changes places with the last one, which the next choice can not take (0.99 of the last index) */
CMissionEntry* CMissionList::RandomMission(bool multiplayer)
{
	/* both sides' indices are made when they do not cover the list yet */
	if (size() != m_multiplayer.size() + m_singleplayer.size())
	{
		m_multiplayer.clear();
		m_singleplayer.clear();

		for (u32 i = 0; i < size(); i++)
		{
			if (at(i)->m_multiplayer)
				m_multiplayer.push_back(i);
			else
				m_singleplayer.push_back(i);
		}
	}

	std::vector<u32>& side = multiplayer ? m_multiplayer : m_singleplayer;
	s32 count = (s32)side.size();
#ifdef SOCOM_PORT
	/* the ELF divides by zero here */
	if (count == 0)
		return NULL;
#endif
	s32 pick = (s32)(0.99000002f /* 0x3f7d70a4 */ * (f32)(count - 1) * ((1.0f / 2147483648.0f) * (f32)rand())) % count;
	u32 index = side[pick];
	side[pick] = side[count - 1];
	side[count - 1] = index;
	return at(index);
}

/* s2_proto 0x23f3b0: new; the type of the multiplayer mission of a database name ("mp12"); 0 for another name */
s8 CMissionList::GetType(const char* database)
{
	if (database == NULL || strlen(database) < 3)
		return 0;

	return GetType(atoi(database + 2));
}

/* s2_proto 0x23f490: new; a mission's name, "unknown" when there is none of that number */
const char* CMissionList::GetName(int number, bool multiplayer)
{
	for (iterator it = begin(); it != end(); ++it)
	{
		if ((*it)->m_number == number && (*it)->m_multiplayer == multiplayer)
			return (*it)->m_name.c_str();
	}

	return "unknown";
}

/* s2_proto 0x23f530: new; a multiplayer mission's type, 0 when there is none of that number */
s8 CMissionList::GetType(int number)
{
	for (iterator it = begin(); it != end(); ++it)
	{
		if ((*it)->m_number == number && (*it)->m_multiplayer)
			return (*it)->m_type;
	}

	return 0;
}

/* s2_proto 0x23f5c0: new; missionlist.rdr: an array of missions */
void CMissionList::Load(_zrdr* reader)
{
	u32 multi = 0;

	if (reader != NULL)
	{
		/* ELF: a file that is no array, or an empty one, is read through NULL */
		_zrdr* list = reader->type == ZRDR_ARRAY && reader->length > 0 ? reader->array : NULL;
#ifdef SOCOM_PORT
		if (list != NULL)
#endif
		{
			u32 count = list->type == ZRDR_ARRAY ? list->length : 0;
			reserve(size() + count);

			for (u32 i = 0; i < count; i++)
			{
				CMissionEntry* entry = new CMissionEntry(&list->array[i]);

				if (entry->m_multiplayer)
					multi++;

				push_back(entry);
			}
		}
	}

	CValve* valve = CValve::Create("NumMultiMissions", VALVE_TYPE::VTYPE_PERM);
	u32 change = 0;

	if (valve->m_value != multi)
		change = multi != 0 ? 1 : 2;

	valve->m_value = multi;

	if (change != 0)
		valve->MakeCallbacks((VALVE_STATE)change);
}

/* s2_proto 0x23f750: new; the next mission of a side after the numbered one, from the start again after the last; the side's first when the number is unknown */
CMissionEntry* CMissionList::NextMission(int number, bool multiplayer)
{
	iterator found = begin();

	while (found != end() && ((*found)->m_number != number || (*found)->m_multiplayer != multiplayer))
		++found;

	if (found != end())
	{
		iterator it = found + 1;

		if (it == end())
			it = begin();

		for (; it != end(); ++it)
		{
			if ((*it)->m_multiplayer == multiplayer)
				return *it;
		}
	}

	/* ELF quirk kept: the only mission of its side is its own next one when it stands last in the list, else it has none */
	for (iterator it = begin(); it != found; ++it)
	{
		if ((*it)->m_multiplayer == multiplayer)
			return *it;
	}

	return NULL;
}

/* s2_proto 0x23f940: new; the entries deleted and the three lists emptied (approved as ~CMissionEntry; it takes the list, so the name here is a guess) */
void CMissionList::DeleteEntries()
{
	for (iterator it = begin(); it != end(); ++it)
	{
		delete *it;
		*it = NULL;
	}

	clear();
	m_multiplayer.clear();
	m_singleplayer.clear();
}

/* s2_proto 0x23fa50: new; one mission from its block of missionlist.rdr */
CMissionEntry::CMissionEntry(_zrdr* reader)
{
	const char* name = zrdr_findstring(reader, "NAME");

	if (name != NULL)
		m_name = name;

	m_number = 0;
	zrdr_findint(reader, "NUMBER", &m_number, 1);
	m_multiplayer = zrdr_findtag(reader, "MULTIPLAYER") != NULL;
	const char* type = zrdr_findstring(reader, "TYPE");
#ifdef SOCOM_PORT
	/* the ELF compares a missing TYPE */
	if (type == NULL)
		type = "";
#endif

	if (strcasecmp(type, "DEMOLITION") == 0)
		m_type = 2;
	else if (strcasecmp(type, "EXTRACTION") == 0)
		m_type = 4;
	else if (strcasecmp(type, "SUPPRESSION") == 0)
		m_type = 5;
	else if (strcasecmp(type, "BREACH") == 0)
		m_type = 1;
	else if (strcasecmp(type, "ESCORT") == 0)
		m_type = 3;
	else
		m_type = 0;
}

/* s2_proto 0x23fc00: new */
CMissionList::~CMissionList()
{
	DeleteEntries();
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x51ca70: new; the string "unknown" */
/* s2_proto 0x51ca80: new; the string "NumMultiMissions" */
/* s2_proto 0x51ca98: new; the string "NAME" */
/* s2_proto 0x51caa0: new; the string "NUMBER" */
/* s2_proto 0x51caa8: new; the string "MULTIPLAYER" */
/* s2_proto 0x51cab8: new; the string "TYPE" */
/* s2_proto 0x51cac0: new; the string "DEMOLITION" */
/* s2_proto 0x51cad0: new; the string "EXTRACTION" */
/* s2_proto 0x51cae0: new; the string "SUPPRESSION" */
/* s2_proto 0x51caf0: new; the string "BREACH" */
/* s2_proto 0x51caf8: new; the string "ESCORT" */
/* s2_proto 0x54b180: new; the start-up code: the list of the missions is empty */
/* s2_proto 0x58da60: new; the record that destroys that list at the program's end */
/* s2_proto 0x58da7c: new; the list's missions for several players (m_multiplayer) */
/* s2_proto 0x58da88: new; the list's missions for one player (m_singleplayer) */
