/* SOCOM 2's ordersmenu_sound.cpp (the file's name: the user's decision): the orders menu's sounds */
#include "Apps/FTS/hud/ordersmenu.h"
#include "gamez/zSound/zsnd.h"
#include "gamez/zUtil/util_stable.h"

/* s2_proto 0x606be0: new; every unit with the HUD's headers has one */
static CSTable MultiplayerMsgStrings;

/* s2_proto 0x4f0e30: new */
void OrdersMenuSounds::Play(u8 which)
{
	if (!m_loaded)
		return;

	switch (which)
	{
	case SOUND_COMPLETE:
		if (m_complete != NULL)
			m_complete->PlaySound(NULL, 255);
		break;
	case SOUND_SELECT:
		if (m_select != NULL)
			m_select->PlaySound(NULL, 255);
		break;
	case SOUND_SLIDE:
		if (m_slide != NULL)
			m_slide->PlaySound(NULL, 255);
		break;
	}
}

/* s2_proto 0x4f0ef0: new */
void OrdersMenuSounds::Reset()
{
	m_loaded = false;
	m_slide = NULL;
	m_select = NULL;
	m_complete = NULL;
}

/* s2_proto 0x4f0f10: new; the two sounds are SOCOM 2's: with SOCOM 1's data the menu is silent */
void OrdersMenuSounds::Load()
{
	m_loaded = true;
	m_slide = CSnd::GetSoundByName(".TCM_SLIDE");
	m_select = CSnd::GetSoundByName(".TCM_SELECT");
	m_complete = CSnd::GetSoundByName(".TCM_SELECT");
}

/* s2_proto 0x4f0f70: new */
OrdersMenuSounds::OrdersMenuSounds()
{
	m_loaded = false;
	m_complete = NULL;
	m_slide = NULL;
	m_select = NULL;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x5529e0: new; __sinit_ordersmenu_sound.cpp, compiler-generated: MultiplayerMsgStrings with 0x400 bytes */
/* s2_proto 0x548638: new; the string ".TCM_SLIDE" */
/* s2_proto 0x548648: new; the string ".TCM_SELECT" */
/* s2_proto 0x606bd0: new; the register record of the destructor of MultiplayerMsgStrings */
