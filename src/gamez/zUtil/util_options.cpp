/* SOCOM 2's program options (guess: the file's name; it stands between util_memcard.cpp and
 * util_localization.cpp) */
#include "util_options.h"
#include <stdlib.h>
#include <string.h>

/* s2_proto 0x5599b4: new */
s32 COptions::m_argc;
/* s2_proto 0x5599b8: new */
char** COptions::m_argv;
/* s2_proto 0x5599bc: new */
const char* COptions::m_file;
/* s2_proto 0x5599c0: new */
COptions* COptions::m_current;

/* s2_proto 0x369630: new */
void COptions::SetArgs(COptions* options, s32 argc, char** argv, const char* file)
{
	m_current = options;
	m_argc = argc;
	m_argv = argv;
	m_file = file;
}

/* s2_proto 0x369540: new */
void COptions::ProcessArgs(u32 flags)
{
	/* RebootIOP calls it with OPTION_PREBOOT, then with OPTION_POSTBOOT; the second call ends
	 * the options: the default file when that call took no argument (what the first one took is
	 * not asked), then nothing is kept. ApplyList applies the file's options of both phases */
	if (m_current == NULL)
		return;

	if ((flags & OPTION_PREBOOT) != 0)
	{
		m_current->Parse(m_argc, m_argv, flags);
		return;
	}

	if (m_current->Parse(m_argc, m_argv, flags) == 0)
	{
		COptions* options = m_current;
		CRdrFile* rdr = zrdr_read(m_file, NULL, ZRDR_FLAG_RAW);

		if (rdr != NULL)
		{
			options->ApplyList(rdr->Get(0));
			options->ApplyList(zrdr_flat_findtag_startidx(rdr, "RELEASE", 1));
			zrdr_free(rdr);
		}
	}

	m_current = NULL;
	m_argc = 0;
	m_argv = NULL;
	m_file = NULL;
}

/* s2_proto 0x3694b0: new */
void COptions::ShowHelp()
{
	/* walks the options and prints nothing */
	for (std::map<std::string, COption>::iterator it = m_options.begin(); it != m_options.end(); ++it)
	{
	}
}

/* s2_proto 0x369430: new */
void COptions::Register(const char* name, OPTION_CALLBACK callback, u32 flags)
{
	if ((flags & OPTION_PREBOOT) == 0)
		flags |= OPTION_POSTBOOT;

	COption& option = m_options[name];
	option.m_callback = callback;
	option.m_flags = flags;
}

/* s2_proto 0x3691f0: new */
s32 COptions::ApplyList(const _zrdr* list)
{
	/* a reader's flat list: an option's name, then its value when it takes one: the first
	 * element of an array of its type, or for ZRDR_ARRAY the node itself. The number of
	 * options taken. Neither OPTION_ flag is looked at here */
	s32 applied = 0;

	if (list == NULL)
		return applied;

	s32 count = list->GetArraySize();

	for (s32 i = 0; i < count; i++)
	{
		const _zrdr* node = list->Get(i);

		if (node->type != ZRDR_STRING)
			continue;

		const char* name = node->GetString();
		std::map<std::string, COption>::iterator it = m_options.find(name);

		if (it == m_options.end())
			continue;

		COption& option = it->second;
		u32 type = option.m_flags & OPTION_TYPE_MASK;

		if (type == ZRDR_NULL)
		{
			option.m_callback(name, NULL);
			applied++;
			continue;
		}

		i++;
		const _zrdr* value = list->Get(i); /* NULL behind the list's end */

		switch (type)
		{
		case ZRDR_ARRAY:
			option.m_callback(it->first, value);
			applied++;
			break;
		case ZRDR_REAL:
		case ZRDR_STRING:
		case ZRDR_INTEGER:
			if (_zrdr::IsType(value, 0, static_cast<ZRDR_TYPE>(type)))
			{
				option.m_callback(it->first, value->Get(0));
				applied++;
			}
			break;
		}
	}

	return applied;
}

/* s2_proto 0x368e40: new */
s32 COptions::Parse(s32 argc, char** argv, u32 flags)
{
	/* each argument, its leading dashes skipped, is an option's name or a reader file of
	 * options (read raw; its first list, then its RELEASE list). An option of the other phase
	 * is passed over, but not its value, which is then taken for a file (ELF). The number of
	 * arguments that had an effect */
	s32 taken = 0;
	_zrdr value;

	for (s32 i = 1; i < argc; i++)
	{
		const char* arg = argv[i];

		while (*arg == '-')
			arg++;

		std::map<std::string, COption>::iterator it = m_options.find(arg);

		if (it == m_options.end())
		{
			if (strcmp(arg, "help") == 0)
			{
				ShowHelp();
				continue;
			}

			CRdrFile* rdr = zrdr_read(arg, NULL, ZRDR_FLAG_RAW);
			s32 applied = 0;

			if (rdr != NULL)
			{
				applied = ApplyList(rdr->Get(0));
				applied += ApplyList(zrdr_flat_findtag_startidx(rdr, "RELEASE", 1));
				zrdr_free(rdr);
			}

			if (applied != 0)
				taken++;

			continue;
		}

		COption& option = it->second;

		if ((option.m_flags & flags) == 0)
			continue;

		u32 type = option.m_flags & OPTION_TYPE_MASK;

		if (type == ZRDR_NULL)
		{
			option.m_callback(it->first, NULL);
			taken++;
			continue;
		}

		i++;
		char* text = argv[i];
		bool valid = false;

		switch (type)
		{
		case ZRDR_ARRAY: /* not from the command line */
			value.type = ZRDR_NULL;
			break;
		case ZRDR_REAL:
			value.real = atof(text);
			value.type = ZRDR_REAL;
			valid = true;
			break;
		case ZRDR_INTEGER:
			value.integer = atol(text);
			value.type = ZRDR_INTEGER;
			valid = true;
			break;
		case ZRDR_STRING:
			value.string = text;
			value.type = ZRDR_STRING;
			valid = true;
			break;
		}

		if (valid)
		{
			option.m_callback(it->first, &value);
			taken++;
		}
	}

	return taken;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x369510: new; library instance; std::map<std::string,COption>::map */
/* s2_proto 0x369650: new; library instance; std::map<std::string,COption>::operator[] */
/* s2_proto 0x369770: new; library instance; std::pair<std::string_const,COption>::~pair */
/* s2_proto 0x3697f0: new; library instance; std::map<std::string,COption>::find */
/* s2_proto 0x3698b0: new; library instance; std::__tree<std::string,COption>::destroy */
/* s2_proto 0x369b40: new; library instance; std::allocator<std::__tree<std::string,COption>::node>::deallocate */
/* s2_proto 0x369b50: new; library instance; std::__tree<std::string,COption>::node_alloc */
/* s2_proto 0x369b60: new; library instance; std::allocator<std::pair<std::string_const,COption>>::destroy */
/* s2_proto 0x369bb0: new; library instance; std::__tree<std::string,COption>::alloc */
/* s2_proto 0x369bc0: new; library instance; std::__tree<std::string,COption>::__tree */
/* s2_proto 0x369be0: new; library instance; std::__tree<std::string,COption>::insert_one */
/* s2_proto 0x527618: new; the string "help" */
/* s2_proto 0x527620: new; the string "RELEASE" */
/* s2_proto 0x527630: new; the string "tree::insert length error\n" */
/* s2_proto 0x527650: new; the string "Memory allocation failure" */
