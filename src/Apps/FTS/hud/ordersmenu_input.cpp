/* SOCOM 2's ordersmenu_input.cpp (the file's name: the user's decision): opening and shutting the orders menu, the pad, the
 * words of the voice recognition and the talk button of a network game */
#include <string.h>
#include <strings.h>

#include "Apps/FTS/game/reco_ver2.h"
#include "Apps/FTS/hud/hud.h"
#include "Apps/FTS/hud/ordersmenu.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zInput/zinput.h"
#include "gamez/zNetwork/znet.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zUtil/util_stable.h"

extern bool bSwapWeapon2Talks; /* seal_control.cpp */

/* s2_proto 0x606c40: new; every unit with the HUD's headers has one */
static CSTable MultiplayerMsgStrings;

/* the names of the words below: guesses; seconds */
/* s2_proto 0x558e30: new; from one chosen item to the next while the button is held */
static f32 g_fScrollDelay = 0.20000001f /* 0x3e4ccccd */;
/* s2_proto 0x558e34: new; the button is held for longer: talking (network game) */
static f32 g_fTalkHold = 0.30000002f /* 0x3e99999a */;
/* s2_proto 0x558e38: new; the longest talk at one go */
static f32 g_fTalkMax = 10.0f;
/* s2_proto 0x558e3c: new; after it */
static f32 g_fTalkDelay = 1.0f;
/* s2_proto 0x558e40: new; after an order by voice */
static f32 g_fVoiceDelay = 0.30000002f /* 0x3e99999a */;

/* s2_proto 0x559ffc: new; the second weapon button talks now */
static bool g_bTalkPushed;
/* s2_proto 0x55a000: new; for how long */
static f32 g_fTalkTime;
/* s2_proto 0x55a004: new; the menu button was up since the menu last shut */
static bool g_bButtonWasUp;
/* s2_proto 0x55a008: new; the talk still owes its delay */
static bool g_bTalkOwesDelay;

/* s2_proto 0x4f3400: new; a recognised word: the item of the open column whose name it is does what the pad's button would do. 1 when
 * there was one. The search goes on behind it, as in the target */
bool OrdersMenu::OnRecoCmd(const char* word)
{
	bool taken = false;

	if (word != NULL && strlen(word) != 0)
	{
		OrdersMenuItem* column = GetItemAtDepth(m_path.size() - 1);

		if (column != NULL && column->size() != 0)
		{
			u32 count = column->size();

			for (u32 i = 0; i < count; i++)
			{
				OrdersMenuItem* item = (*column)[i];

				if (item->m_hidden == true)
					continue;

				const char* name = item != NULL ? item->m_name : NULL;

				if (name == NULL || strlen(name) == 0 || strcasecmp(name, word) != 0)
					continue;

				m_path.pop_back();
				m_path.push_back(i);
				CommandRecord* command = item->m_command;
				bool step = item->size() != 0;

				if (command->m_execute != NULL)
				{
					SetCurrentItem(item);
					step = command->m_execute(ftsGetPlayer(), command->m_execute_arg);
					ClearCurrentItem();
				}

				if (!step)
				{
					m_sounds.Play(OrdersMenuSounds::SOUND_COMPLETE);
					Disable(true);
					AddInputDelay(g_fVoiceDelay);
				}
				else
				{
					StepIn(NULL, item);
				}

				taken = true;
			}
		}
	}

	return taken;
}

/* s2_proto 0x4f3600: new; the option that makes the second weapon button the talk button (bSwapWeapon2Talks), while the menu is
 * shut in a network game */
void OrdersMenu::TickPushToTalk(f32 dT)
{
	if (!bSwapWeapon2Talks || !theNetwork.m_bNetwork || m_state.m_state != OrdersMenuState::STATE_CLOSED)
		return;

	CSealCtrl* ctrl = static_cast<CSealCtrl*>(ftsGetPlayer()->m_control);
	CPad* pad = ctrl->m_padid == 0 ? CInput::m_pads[0] : NULL;

	if (pad == NULL)
		return;

	KEY_STATE state = CCtrlrConfigs::GetButtonState(PadBtnFunc::SwapWeapon2, *pad);

	if (state == KEY_STATE::KEY_DOWN && m_input_delay <= 0.0f && g_fTalkTime < g_fTalkMax)
	{
		g_bTalkPushed = true;
		g_bTalkOwesDelay = true;
		g_fTalkTime += dT;
		theVoice->SetPushed(true);
	}
	else if (state == KEY_STATE::KEY_UP)
	{
		g_fTalkTime = 0.0f;
		g_bTalkPushed = false;

		if (g_bTalkOwesDelay)
		{
			AddInputDelay(g_fTalkDelay);
			g_bTalkOwesDelay = false;
		}

		theVoice->SetPushed(false);
	}
}

/* s2_proto 0x4f3730: new; the menu goes: the columns fold up, with `blink` (an order was given) the chosen items blink for a second */
void OrdersMenu::Disable(bool blink)
{
	CZSealBody* seal = ftsGetPlayer();
	static_cast<CSealCtrl*>(seal->m_control)->SetMenuState(MENU_STATE::stateNone);
	seal->CacheReticuleSeal(false);
	m_state.Set(blink ? OrdersMenuState::STATE_CLOSING : OrdersMenuState::STATE_CLOSING_FAST);

	if (blink)
	{
		m_blink = true;
		m_blink_time = 0.0f;
	}

	for (u32 i = 0; i < ORDERS_COLUMNS; i++)
		g_ColumnAnims[i].m_direction = -1.0f;

	AddInputDelay(0.30000002f /* 0x3e99999a */);
	theHUD->m_mapcompass.On();
	m_help_direction = -1.0f;

	if (!theNetwork.m_bNetwork)
		theReco.StopListening();

	CInput::Flush();
}

/* s2_proto 0x4f3840: new; the menu comes: which items may be shown now, the first of them chosen */
void OrdersMenu::Enable()
{
	CZSealBody* seal = ftsGetPlayer();
	CSealCtrl* ctrl = static_cast<CSealCtrl*>(seal->m_control);
	CPad* pad = ctrl->m_padid == 0 ? CInput::m_pads[0] : NULL;
	seal->CacheReticuleSeal(true);
	m_time = 0.0f;
	ctrl->SetMenuState(MENU_STATE::stateOrders);
	ctrl->StopRumbler();

	if (pad != NULL)
		CCtrlrConfigs::SetButtonState(pad, PadBtnFunc::TeamCommand, KEY_STATE::KEY_FALLING);

	UpdateHidden(true);
	GoToRoot();
	m_state.Set(OrdersMenuState::STATE_OPENING);
	theHUD->m_mapcompass.Off();
	m_help_fade = 0.0f;
	m_help_direction = 1.0f;
	g_ColumnAnims[0].m_direction = 1.0f;
	g_ColumnAnims[0].m_progress = 1.0f;
	m_2d.On();
	RefreshDisplay(0.0f);

	if (!theNetwork.m_bNetwork)
		theReco.StartListening();
}

/* s2_proto 0x4f3950: new; the path to the first item that is shown or has no test, the first column on the picture */
void OrdersMenu::GoToRoot()
{
	u32 first = 0xffffffff;

	for (u32 i = 0; i < size() && first == 0xffffffff; i++)
	{
		OrdersMenuItem* item = (*this)[i];

		if (!item->m_hidden)
			first = i;

		if (item->m_command != NULL && item->m_command->m_test == NULL)
			first = i;
	}

	m_path.clear();

	if (size() != 0)
		m_path.push_back(first == 0xffffffff ? 0 : first);

	m_2d.On();
	u32 count = size();

	for (u32 i = 0; i < count; i++)
		(*this)[i]->m_2d.On();

	m_sounds.Play(OrdersMenuSounds::SOUND_SELECT);
	theOrdersMenu.RefreshDisplay(0.0f);
}

/* s2_proto 0x4f3ac0: new; in line in HandlePadOpen as well */
void OrdersMenu::HighlightNext()
{
	OrdersMenuItem* column = GetItemAtDepth(m_path.size() - 1);

	if (column != NULL && column->size() > 1)
	{
		m_path[m_path.size() - 1] = NextSelectable(column);
		m_sounds.Play(OrdersMenuSounds::SOUND_SLIDE);
		AddInputDelay(g_fScrollDelay);
	}
}

/* s2_proto 0x4f3b40: new; the number of the shown child above the chosen one, from the last on when there is none; the chosen one when
 * it is the only one */
u32 OrdersMenu::PrevSelectable(OrdersMenuItem* item)
{
	u32 chosen = theOrdersMenu.m_path[theOrdersMenu.m_path.size() - 1];
	u32 count = item != NULL ? item->size() : 0;
	u32 found = 0xffffffff;

	for (int i = chosen - 1; i >= 0 && found == 0xffffffff; i--)
	{
		OrdersMenuItem* child = (*item)[i];

		if (child != NULL && !child->m_hidden && !child->m_voice_only)
			found = i;
	}

	if (found == 0xffffffff)
	{
		for (u32 i = count - 1; i > chosen && found == 0xffffffff; i--)
		{
			OrdersMenuItem* child = (*item)[i];

			if (child != NULL && !child->m_hidden && !child->m_voice_only)
				found = i;
		}
	}

	return found == 0xffffffff ? chosen : found;
}

/* s2_proto 0x4f3c50: new; as PrevSelectable, below and then from the first */
u32 OrdersMenu::NextSelectable(OrdersMenuItem* item)
{
	u32 chosen = theOrdersMenu.m_path[theOrdersMenu.m_path.size() - 1];
	u32 count = item != NULL ? item->size() : 0;
	u32 found = 0xffffffff;

	for (u32 i = chosen + 1; i < count && found == 0xffffffff; i++)
	{
		OrdersMenuItem* child = (*item)[i];

		if (child != NULL && !child->m_hidden && !child->m_voice_only)
			found = i;
	}

	if (found == 0xffffffff)
	{
		for (u32 i = 0; i < chosen && found == 0xffffffff; i++)
		{
			OrdersMenuItem* child = (*item)[i];

			if (child != NULL && !child->m_hidden && !child->m_voice_only)
				found = i;
		}
	}

	return found == 0xffffffff ? chosen : found;
}

/* s2_proto 0x4f3d70: new. An action of the map that has orders of its own opens the menu at once, at those (m_open_orders). The menu
 * button opens it when it is let go; held on, it talks in a network game, and in single player the recognition listens without
 * the menu on the picture */
void OrdersMenu::HandlePadClosed(CPad* pad, f32 dT)
{
	KEY_STATE state = CCtrlrConfigs::GetButtonState(PadBtnFunc::TeamCommand, *pad);

	if (state == KEY_STATE::KEY_UP)
	{
		m_time = 0.0f;
		m_released = true;

		if (m_input_delay <= 0.0f)
			g_bButtonWasUp = true;
	}

	if (state != KEY_STATE::KEY_DOWN)
		m_hold_time = 0.0f;

	if (!(m_input_delay <= 0.0f) || !g_bButtonWasUp)
		return;

	if (theMission.m_open_orders)
	{
		CZSealBody* player = ftsGetPlayer();
		bool open = true;

		if (player == NULL)
			open = false;
		else if (!theNetwork.m_bNetwork && !player->m_isAlive)
			open = false;
		else if (theNetwork.m_bNetwork && player != CHUD::GetHUDOwner())
			open = false;

		if (open)
		{
			Enable();
			u32 count = size();
			u32 index = 0;
			const char* root = theMission.m_tcm_rootname[0] != '\0' ? theMission.m_tcm_rootname : NULL;

			if (root != NULL && strlen(root) != 0)
			{
				for (; index < count; index++)
				{
					OrdersMenuItem* item = (*this)[index];

					if (item != NULL && item->GetLabel() != NULL && strcasecmp(item->GetLabel(), root) == 0)
						break;
				}
			}

			if (index != 0 && index < count)
				m_path[0] = index;

			StepIn(NULL, GetCurrentItem());
		}

		theMission.m_open_orders = false;
	}
	else if (state == KEY_STATE::KEY_DOWN)
	{
		if (theNetwork.m_bNetwork)
		{
			if (m_released && m_time > g_fTalkHold && !g_bTalkPushed)
			{
				m_state.Set(OrdersMenuState::STATE_TALK);
				theVoice->SetPushed(true);
			}
		}
		else
		{
			m_hold_time += dT;

			if (m_hold_time > m_hold_max)
			{
				Enable();
				m_2d.Off();
				m_state.Set(OrdersMenuState::STATE_LISTEN);
				g_bButtonWasUp = false;
			}
		}
	}
	else if (state == KEY_STATE::KEY_RISING && m_released)
	{
		CZSealBody* player = ftsGetPlayer();
		bool open = true;

		if (player == NULL)
			open = false;
		else if (!theNetwork.m_bNetwork && !player->m_isAlive)
			open = false;
		else if (!theNetwork.m_bNetwork && player != CHUD::GetHUDOwner()) /* the target asks for no network here, for one above */
			open = false;

		if (open)
			Enable();
	}
}

/* s2_proto 0x4f4100: new; TRIANGLE goes back a column and shuts the menu in the first, CROSS or the menu button gives the order or steps
 * into the item's children, up and down choose */
void OrdersMenu::HandlePadOpen(CPad* pad, f32 dT)
{
	if (!(m_input_delay <= 0.0f))
		return;

	KEY_STATE menu = CCtrlrConfigs::GetButtonState(PadBtnFunc::TeamCommand, *pad);
	KEY_STATE triangle = pad->GetButtonState(PAD_BUTTON::PAD_TRIANGLE);
	KEY_STATE down = pad->GetButtonState(PAD_BUTTON::PAD_DOWN);
	KEY_STATE up = pad->GetButtonState(PAD_BUTTON::PAD_UP);
	KEY_STATE cross = pad->GetButtonState(PAD_BUTTON::PAD_CROSS);

	if (triangle == KEY_STATE::KEY_RISING)
	{
		if (m_path.size() < 2)
		{
			m_sounds.Play(OrdersMenuSounds::SOUND_SLIDE);
			Disable(false);
			pad->Flush(false);
		}
		else
		{
			m_sounds.Play(OrdersMenuSounds::SOUND_SLIDE);
			StepOut(GetCurrentItem());
		}
	}
	else if (menu == KEY_STATE::KEY_FALLING || cross == KEY_STATE::KEY_FALLING)
	{
		OrdersMenuItem* item = GetCurrentItem();
		CommandRecord* command = item->m_command;
		bool step = item->size() != 0;

		if (command->m_execute != NULL)
		{
			SetCurrentItem(item);
			step = command->m_execute(ftsGetPlayer(), command->m_execute_arg);
			ClearCurrentItem();
		}

		if (!step)
		{
			m_sounds.Play(OrdersMenuSounds::SOUND_COMPLETE);
			Disable(true);
			pad->Flush(false);
		}
		else
		{
			StepIn(NULL, item);
		}

		theOrdersMenu.RefreshDisplay(dT);
	}
	else if (down == KEY_STATE::KEY_DOWN || down == KEY_STATE::KEY_FALLING)
	{
		HighlightNext();
	}
	else if (up == KEY_STATE::KEY_DOWN || up == KEY_STATE::KEY_FALLING)
	{
		OrdersMenuItem* column = GetItemAtDepth(m_path.size() - 1);

		if (column != NULL && column->size() > 1)
		{
			m_path[m_path.size() - 1] = PrevSelectable(column);
			m_sounds.Play(OrdersMenuSounds::SOUND_SLIDE);
			AddInputDelay(g_fScrollDelay);
		}
	}
}

/* s2_proto 0x4f43e0: new; once a frame while the pad is the game's or the menu's (CHUD::Tick). In the states 0 and 3 only the picture
 * moves on (RefreshDisplay) */
void OrdersMenu::HandlePad(CPad* pad, f32 dT)
{
	if (m_input_delay > 0.0f)
		m_input_delay -= dT;

	switch (m_state.m_state)
	{
	case OrdersMenuState::STATE_OPEN:
		HandlePadOpen(pad, dT);
		break;
	case OrdersMenuState::STATE_CLOSING:
		m_state.Set(OrdersMenuState::STATE_CLOSING_FAST);
		break;
	case OrdersMenuState::STATE_CLOSED:
		HandlePadClosed(pad, dT);
		break;
	case OrdersMenuState::STATE_TALK:
	{
		KEY_STATE state = CCtrlrConfigs::GetButtonState(PadBtnFunc::TeamCommand, *pad);
		bool end = false;

		if (m_time > g_fTalkMax)
			end = true;
		else if (state != KEY_STATE::KEY_DOWN)
			end = true;

		if (end)
		{
			theVoice->SetPushed(false);
			Disable(false);
			AddInputDelay(g_fTalkDelay);
			m_time = 0.0f;
			m_released = false;
		}
		break;
	}
	case OrdersMenuState::STATE_LISTEN:
		if (CCtrlrConfigs::GetButtonState(PadBtnFunc::TeamCommand, *pad) != KEY_STATE::KEY_DOWN)
		{
			m_hold_time = 0.0f;
			Disable(false);
			AddInputDelay(g_fVoiceDelay);
		}
		break;
	}
}

/* s2_proto 0x4f4520: new */
void OrdersMenuState::Set(u8 state)
{
	m_state = state;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x552a80: new; __sinit_ordersmenu_input.cpp, compiler-generated: MultiplayerMsgStrings with 0x400 bytes */
/* s2_proto 0x548e90: new; jump table of HandlePad, by the state of the menu */
/* s2_proto 0x606b60: new; inside the columns at 0x606b50: column 2 */
/* s2_proto 0x606b68: new; inside the columns at 0x606b50: column 3 */
/* s2_proto 0x606b70: new; inside the columns at 0x606b50: column 4 */
/* s2_proto 0x606b78: new; inside the columns at 0x606b50: column 5 */
/* s2_proto 0x606b80: new; inside the columns at 0x606b50: column 6 */
/* s2_proto 0x606b88: new; inside the columns at 0x606b50: column 7 */
/* s2_proto 0x606c30: new; the register record of the destructor of MultiplayerMsgStrings */
/* s2_proto 0x6073ec: new; inside theOrdersMenu: m_path, its data */
