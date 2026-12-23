/* A layer of an AI map's cells: SOCOM 2's new class. The unit's name is that of its string 0x516da0 (s2). */
#include "gamez/zAI/zai.h"

#include <string.h>

/* s2_proto 0x1d7e80: new; no cells yet; 15 characters of the name */
CAiMapLayer::CAiMapLayer(const char *name)
{
	m_cells = NULL;
	memset(m_name, 0, sizeof(m_name));
	m_flags = 0;
	m_unk_14 = 0;
	memset(m_reserved, 0, sizeof(m_reserved));

	if (name != NULL)
	{
		strncpy(m_name, name, 16);
		m_name[15] = '\0';
	}
	else
	{
		m_name[0] = '\0';
	}

	m_flags |= LAYER_VALID;
}

/* s2_proto 0x1d7e10: new; Free in line */
CAiMapLayer::~CAiMapLayer()
{
	Free();
}

/* s2_proto 0x1d7dd0: new */
void CAiMapLayer::Free()
{
	if (m_cells != NULL)
		_zfree(m_cells, "ai_maplayer.cpp", 61);

	m_cells = NULL;
}

/* s2_proto 0x1d7da0: new; cells it had before are not freed */
CAiCell *CAiMapLayer::Alloc(u32 count)
{
	m_cells = CAiMap::AllocCellArray(count);
	return m_cells;
}

/* s2_proto 0x1d7be0: new; every layer but the map's own is deleted; name: the user's (sheet) */
void CAiMap::FreeLayers()
{
	if (m_layers.size() >= 2)
	{
		for (std::vector<CAiMapLayer *>::iterator i = m_layers.begin() + 1; i != m_layers.end(); ++i)
			delete *i;

		m_layers.erase(m_layers.begin() + 1, m_layers.end());
		SetModified(true);
	}
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x1d7d20: new; library instance; std::vector<CAiMapLayer*,std::allocator<CAiMapLayer*>>::~vector */
/* s2_proto 0x516da0: new; the string "ai_maplayer.cpp" */
