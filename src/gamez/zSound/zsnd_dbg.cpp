/* SOCOM 2: the sound module's debug lists, all without their output. The file's name is the user's
 * (docs/apache-proto/approved-names.tsv); its place in the module is by address: after the sequences and
 * the headset, before zsnd_ambient.cpp */

#include "zsnd.h"

/* s2_proto 0x34c8a0: new; empty. guess: static, as its caller CSnd::UnloadAllSounds passes nothing */
void CSndAmbient::Unload1()
{
}

/* s2_proto 0x34c8b0: new; empty */
void CSndAmbient::Unload2()
{
}

/* SOCOM 1's fence and the mark are in zsnd_csndinstance.cpp (0x34c8c0 (s2)) */
void CSndInstance::DebugSoundList()
{
	/* 0x2ef100: walks the instance list; the listing itself is compiled out */
#ifdef SOCOM_PORT
	static int reported;

	if (reported < 4)
	{
		reported++;
		SOCOM_PORT_TRACE("SND: %d sounds playing (limit 30): play refused, %d instances listed",
			CSnd::m_num_sounds_playing, (int)m_instancelist.size());
	}
#endif
}
