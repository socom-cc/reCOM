#ifndef ZUTIL_OPTIONS_H
#define ZUTIL_OPTIONS_H
/* SOCOM 2: the program's options, from the command line or a reader file (util_options.cpp). The
 * header's name and the members' are guesses. */
#include <map>
#include <string>

#include "gamez/zReader/zrdr.h"

/* COption's flags: the low byte is the ZRDR_TYPE of its value (ZRDR_NULL: none), then when
 * Parse takes it: ProcessArgs runs before and after RebootIOP restarts the IOP */
#define OPTION_TYPE_MASK 0xff
#define OPTION_PREBOOT   0x100
#define OPTION_POSTBOOT  0x200 /* Register's default */

typedef void (*OPTION_CALLBACK)(const std::string& name, const _zrdr* value);

class COption
{
public:
	COption() : m_callback(NULL), m_flags(0) {}

	OPTION_CALLBACK m_callback;
	u32 m_flags;
};

class COptions
{
public:
	void Register(const char* name, OPTION_CALLBACK callback, u32 flags);
	s32 Parse(s32 argc, char** argv, u32 flags);
	s32 ApplyList(const _zrdr* list);
	void ShowHelp();

	static void SetArgs(COptions* options, s32 argc, char** argv, const char* file);
	static void ProcessArgs(u32 flags);

private:
	std::map<std::string, COption> m_options;

	static s32 m_argc;
	static char** m_argv;
	static const char* m_file; /* read when the command line gives no option */
	static COptions* m_current;
};
#endif
