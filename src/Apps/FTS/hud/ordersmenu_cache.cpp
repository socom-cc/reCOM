/* SOCOM 2's ordersmenu_cache.cpp (the file's name: the user's decision): the tables that give an order's
 * callbacks for its name */
#include <string.h>
#include <strings.h>

#include "Apps/FTS/hud/ordersmenu.h"
#include "gamez/zUtil/util_stable.h"

/* s2_proto 0x606af0: new; every unit with the HUD's headers has one */
static CSTable MultiplayerMsgStrings;

/* no symbol: in line in Add */
CommandRecord::CommandRecord()
{
	strcpy(m_name, "No Cache Name");
	m_execute = NULL;
	m_execute_arg = 0;
	m_test = NULL;
	m_test_arg = 0;
}

/* no symbol: in line in the initialiser of ordersmenu.cpp */
CommandCache::CommandCache(const char* name)
{
	strcpy(m_name, name);
}

/* s2_proto 0x4eec40: new; the order of that name, small or capital letters, NULL without one */
CommandRecord* CommandCache::Find(const char* name)
{
	CommandRecord* found = NULL;

	if (name != NULL)
	{
		u32 count = m_records.size();

		for (u32 i = 0; i < count && found == NULL; i++)
		{
			/* the name is the record's first member */
			if (m_records[i] != NULL && strcasecmp(m_records[i]->m_name, name) == 0)
				found = m_records[i];
		}
	}

	return found;
}

/* s2_proto 0x4eed00: new */
CommandCache::~CommandCache()
{
	while (m_records.size() != 0)
	{
		CommandRecord* record = m_records.back();
		m_records.pop_back();
		delete record;
	}
}

/* s2_proto 0x4eedc0: new; a name that is there already, or has 96 letters, is not entered: NULL */
CommandRecord* CommandCache::Add(const char* name, ORDER_CALLBACK execute, int execute_arg, ORDER_CALLBACK test, int test_arg)
{
	CommandRecord* record = NULL;

	if (name != NULL && strlen(name) < sizeof(record->m_name) && Find(name) == NULL)
	{
		record = new CommandRecord;
		strcpy(record->m_name, name);
		record->m_execute = execute;
		record->m_execute_arg = execute_arg;
		record->m_test = test;
		record->m_test_arg = test_arg;
		m_records.push_back(record);
	}

	return record;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x552890: new; __sinit_ordersmenu_cache.cpp, compiler-generated: MultiplayerMsgStrings with 0x400 bytes */
/* s2_proto 0x5485e8: new; the string "No Cache Name" */
/* s2_proto 0x606ae0: new; the register record of the destructor of MultiplayerMsgStrings */
