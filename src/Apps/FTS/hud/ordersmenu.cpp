/* SOCOM 2's ordersmenu.cpp (the file's name: the user's decision): the menu of orders to the team, "TCM" in the game's files. It
 * takes the place of SOCOM 1's (OrdersMenu of game/orders.cpp): a tree of items instead of three columns of tables, whose
 * orders are found by their names. Who drives it: CMission::Init (Init), CHUD::Init (Setup), CHUD::Tick (Tick, HandlePad),
 * CHUD::ReInit_Init and ReInit_Uninit, CHUD's destructor (Clear) */
#include <string.h>

#include "Apps/FTS/game/reco_ver2.h"
#include "Apps/FTS/hud/hud.h"
#include "Apps/FTS/hud/ordersmenu.h"
#include "gamez/zFTS/fts_action.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zNetwork/znet.h"
#include "gamez/zNode/znode.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zUtil/util_stable.h"

/* the names of the words below: guesses */
/* s2_proto 0x558e44: new; the pulse, a second */
static f32 g_fPulseSpeed = 8.0f;
/* s2_proto 0x558e48: new; a column's coming and going */
static f32 g_fColumnSpeed = 5.0f;
/* s2_proto 0x558e4c: new; the help text's */
static f32 g_fHelpFadeSpeed = 2.0f;
/* s2_proto 0x558e50: new; seconds that the menu button is held for the recognition to listen */
static f32 g_fListenHold = 0.20000001f /* 0x3e4ccccd */;
/* s2_proto 0x558e54: new; the first item */
static const u32 g_FirstItem = 0;
/* s2_proto 0x558e58: new; the sign of the recognition and the bar beside it */
static f32 g_fTalkX = 288.0f;
/* s2_proto 0x558e5c: new */
static f32 g_fTalkY = 390.0f;
/* s2_proto 0x558e60: new */
static f32 g_fTalkWidth = 42.0f;
/* s2_proto 0x558e64: new */
static f32 g_fTalkHeight = 42.0f;
/* s2_proto 0x558e68: new; between the two */
static f32 g_fBarGap = 4.0f;
/* s2_proto 0x558e6c: new */
static f32 g_fBarWidth = 4.0f;
/* s2_proto 0x558e70: new */
static f32 g_fBarHeight = 42.0f;

/* s2_proto 0x606c70: new; every unit with the HUD's headers has one */
static CSTable MultiplayerMsgStrings;

/* s2_proto 0x606ca0: new */
OrdersMenu theOrdersMenu;

/* s2_proto 0x608050: new; the orders of a network game */
CommandCache g_mpCache("mpCache");

/* s2_proto 0x6080b0: new; those of a single player game */
CommandCache g_spCache("spCache");

/* s2_proto 0x4f4530: new; the mission's actions with orders of their own (CNodeAction::CollectActions) to the items under NODEACTION
 * ROOT, in their order, with the action's text. Of more than eight actions the rest is left out */
void OrdersMenu::BuildNodeActionItems()
{
	std::vector<CNodeAction*> actions;
	CNodeAction::CollectActions(&actions);
	std::vector<OrdersMenuItem*> roots;
	theOrdersMenu.FindChildren("NODEACTION ROOT", &roots, true);
	u32 count = roots.size();

	if (count != 0 && actions.size() != 0)
	{
		for (u32 i = 0; i < count; i++)
		{
			OrdersMenuItem* root = roots[i];
			u32 num = actions.size();

			if (root != NULL && root->size() != 0)
			{
				u32 children = root->size();

				for (u32 j = 0; j < children && j < num; j++)
				{
					OrdersMenuItem* item = (*root)[j];
					CNodeAction* action = actions[j];

					if (item != NULL && action != NULL)
					{
						item->m_node_action = action;
						item->m_label.SetString(action->m_descriptor, true);
						item->m_description.SetString(action->m_descriptor, true);
					}
				}
			}
		}
	}
}

/* s2_proto 0x4f4700: new; once a frame while there is a seal */
void OrdersMenu::Tick(f32 dT)
{
	RefreshDisplay(dT);
	TickPushToTalk(dT);
	CZSealBody* player = ftsGetPlayer();

	/* set by CHUD::Init and ReInit_Uninit, and by nothing when the player dies: it waits until there is a player who is dead */
	if (m_shutdown && player != NULL && !player->m_isAlive)
	{
		Disable(false);
		m_shutdown = false;
	}

	m_time += dT;
	m_pulse += g_fPulseSpeed * (dT * m_pulse_direction);

	if (m_pulse_direction == 1.0f)
	{
		if (m_pulse > 1.0f)
		{
			m_pulse = 1.0f;
			m_pulse_direction *= -1.0f;
		}
	}
	else if (m_pulse < 0.0f)
	{
		m_pulse = 0.0f;
		m_pulse_direction *= -1.0f;
	}

	for (u32 i = 0; i < ORDERS_COLUMNS; i++)
	{
		f32 progress;

		if (m_state.m_state == OrdersMenuState::STATE_OPENING)
			progress = 0.0f;
		else
			progress = g_ColumnAnims[i].m_progress + g_fColumnSpeed * (dT * g_ColumnAnims[i].m_direction);

		if (progress > 1.0f)
			progress = 1.0f;
		else if (progress < 0.0f)
			progress = 0.0f;

		if (progress != g_ColumnAnims[i].m_progress)
			g_ColumnAnims[i].m_progress = progress;
	}

	m_help_fade += g_fHelpFadeSpeed * (dT * m_help_direction);

	if (m_help_fade > 1.0f)
		m_help_fade = 1.0f;
	else if (m_help_fade < 0.0f)
		m_help_fade = 0.0f;

	TickTimers(dT);

	if (!theNetwork.m_bNetwork && (theReco.m_running || theReco.m_listening))
	{
		/* s2_proto 0x55a00c: new; set at the first pass (the byte 0x55a010) */
		static f32 bar_x = g_fBarGap + (g_fTalkX + g_fTalkWidth);
		/* s2_proto 0x55a014: new; set at the first pass (the byte 0x55a018) */
		static f32 bar_y = g_fTalkY + g_fTalkHeight;

		m_talk.SetPos(g_fTalkX, g_fTalkY, g_fTalkWidth, g_fTalkHeight);
		m_talk_bar.SetPos(bar_x, bar_y, g_fBarWidth, g_fBarHeight * -1.0f);
		m_talk_level.SetPos(bar_x, bar_y, g_fBarWidth, g_fBarHeight * -1.0f * theReco.GetLevel());
		m_talk.On();
	}
	else
	{
		m_talk.Off();
	}
}

/* s2_proto 0x4f4a40: new; nothing or less than nothing ends the delay */
void OrdersMenu::AddInputDelay(f32 seconds)
{
	if (seconds > 0.0f)
	{
		if (m_input_delay > 0.0f)
			m_input_delay += seconds;
		else
			m_input_delay = seconds;
	}
	else
	{
		m_input_delay = 0.0f;
	}
}

/* s2_proto 0x4f4a90: new; the item whose children the column `depth` shows: 0 the menu, 1 the chosen item of the first column; NULL
 * where the path ends */
OrdersMenuItem* OrdersMenu::GetItemAtDepth(u32 depth)
{
	OrdersMenuItem* item = this;
	OrdersMenuItem* found = NULL;

	for (u32 i = 0; i < m_path.size() && i <= depth && found == NULL; i++)
	{
		if (i == depth)
			found = item;
		else
			item = (*item)[m_path[i]];
	}

	return found;
}

/* s2_proto 0x4f4b10: new; the chosen item; an empty path gets the first */
OrdersMenuItem* OrdersMenu::GetCurrentItem()
{
	if (m_path.size() == 0 && size() != 0)
		m_path.push_back(g_FirstItem);

	OrdersMenuItem* item = NULL;

	if (m_path.size() != 0)
	{
		item = this;

		for (u32 i = 0; i < m_path.size(); i++)
			item = (*item)[m_path[i]];
	}

	return item;
}

/* s2_proto 0x4f4c90: new */
void OrdersMenu::SetCache(CommandCache* cache)
{
	const char* name = cache != NULL ? cache->GetName() : NULL;

	if (name == NULL)
		strcpy(m_cache_name, "No Cache Available");
	else
		strcpy(m_cache_name, name);

	m_cache = cache;
}

/* s2_proto 0x4f4d10: new; one item under every item that shows the text `parent`, all through the menu; without a parent in the first
 * column. Without an order nothing. The answer is always NULL */
OrdersMenuItem* OrdersMenu::AddItem(CommandRecord* command, const char* parent, const char* label, const char* name,
	const char* description, bool voice_only)
{
	if (command != NULL)
	{
		std::vector<OrdersMenuItem*> parents;

		if (parent == NULL)
			parents.push_back(&theOrdersMenu);
		else
			theOrdersMenu.FindChildren(parent, &parents, true);

		u32 count = parents.size();

		if (count != 0)
		{
			for (u32 i = 0; i < count; i++)
			{
				OrdersMenuItem* owner = parents[i];
				OrdersMenuItem* item = new OrdersMenuItem;
				item->SetLabel(label, 0);
				item->SetName(name);
				item->SetDescription(description);
				item->SetCommand(command);
				item->m_voice_only = voice_only;

				zdb::CTexHandle* handle = zdb::CWorld::GetTexHandle("TCM.tif");
				SetPolyTexture(item->m_left, handle != NULL ? handle->m_texture : NULL);
				item->m_left.SetUV(1.0f, 0.0f, 0.0f, 1.0f);
				SetPolyTexture(item->m_right, handle != NULL ? handle->m_texture : NULL);
				item->m_right.SetUV(0.7f /* 0x3f333333 */, 0.0f, 0.30000002f /* 0x3e99999a */, 1.0f);

				handle = zdb::CWorld::GetTexHandle("TCMarrow.tif");
				SetPolyTexture(item->m_arrow, handle != NULL ? handle->m_texture : NULL);

				owner->AddChild(item);
				theOrdersMenu.m_2d.push_back(&item->m_2d);
			}
		}
	}

	return NULL;
}

/* s2_proto 0x4f4ff0: new; as AddItem, with the order's name; what is missing of the texts is that name */
void OrdersMenu::AddCommandItem(const char* command, const char* parent, const char* label, const char* name,
	const char* description, bool voice_only)
{
	CommandRecord* record = theOrdersMenu.m_cache != NULL ? theOrdersMenu.m_cache->Find(command) : NULL;
	AddItem(record, parent, label != NULL ? label : command, name != NULL ? name : command,
		description != NULL ? description : command, voice_only);
}

/* s2_proto 0x4f50c0: new; with the HUD. The lists that named the items' pictures are emptied after the items are gone, as in the target */
void OrdersMenu::Clear()
{
	DeleteChildren();
	strcpy(m_cache_name, "No Cache Available");
	m_cache = NULL;
	m_label.ClearAndWipe();
	m_description.ClearAndWipe();
	m_2d.clear();
	m_sounds.Reset();
	m_talk.clear();
}

/* s2_proto 0x4f5190: new; the bar of the recognition, hung on its sign */
void OrdersMenu::ReInit_Init()
{
	m_talk_bar.SetHasTexture(false);
	m_talk_bar.SetColor(0.0f, 0.0f, 0.0f);
	m_talk_bar.SetTrans(110.0f);
	m_talk_bar.SetPos(136.0f, 100.0f, 140.0f, 132.0f);
	m_talk_bar.On();
	m_talk.push_back(&m_talk_bar);

	m_talk_level.SetHasTexture(false);
	m_talk_level.SetColor(96.0f, 12.0f, 24.0f);
	m_talk_level.SetTrans(128.0f);
	m_talk_level.SetPos(136.0f, 100.0f, 140.0f, 132.0f);
	m_talk_level.On();
	m_talk.push_back(&m_talk_level);

	m_blink_time = 0.0f;
	m_blink = false;
}

/* s2_proto 0x4f5300: new */
void OrdersMenu::ReInit_Uninit()
{
	m_talk.clear();
}

/* s2_proto 0x4f5340: new; once, by CMission::Init */
void OrdersMenu::Init()
{
	BuildCommandTables();
	m_path.reserve(5);
	reserve(32);
}

/* s2_proto 0x4f5380: new */
OrdersMenu::OrdersMenu()
{
	m_cache = NULL;
	m_unknown_d98 = 0.0f;
	m_pulse = 0.0f;
	m_pulse_direction = 1.0f;
	m_input_delay = -1.0f;
	strcpy(m_cache_name, "No Cache Available");

	m_help_screen.SetHasTexture(false);
	m_help_screen.SetIsTrans(true);
	m_help_screen.SetTrans(0.0f, 1);
	m_help_screen.SetTrans(0.0f, 2);
	m_help_screen.SetColor(0.0f, 0.0f, 0.0f);

	m_help_left.SetHasTexture(false);
	m_help_left.SetIsTrans(true);
	m_help_left.SetTrans(0.0f, 2);
	m_help_left.SetTrans(0.0f, 3);
	m_help_left.SetColor(0.0f, 0.0f, 0.0f);

	m_help_right.SetHasTexture(false);
	m_help_right.SetIsTrans(true);
	m_help_right.SetTrans(0.0f, 2);
	m_help_right.SetTrans(0.0f, 3);
	m_help_right.SetColor(0.0f, 0.0f, 0.0f);

	m_help_fade = 0.0f;
	m_help_direction = 1.0f;
	m_time = 0.0f;
	m_shutdown = false;
	m_released = false;
	m_hold_time = 0.0f;
	m_hold_max = g_fListenHold;
	m_blink_time = 0.0f;
	m_blink = false;
}

/* s2_proto 0x4f5560: new; the members' own */
OrdersMenu::~OrdersMenu()
{
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x552ad0: new; __sinit_ordersmenu.cpp, compiler-generated: MultiplayerMsgStrings with 0x400 bytes, theOrdersMenu, g_mpCache and g_spCache */
/* s2_proto 0x548eb0: new; the string "NODEACTION ROOT" */
/* s2_proto 0x548ec0: new; the string "No Cache Available" */
/* s2_proto 0x548ed8: new; the string "TCM.tif" */
/* s2_proto 0x548ee0: new; the string "TCMarrow.tif" */
/* s2_proto 0x548ef0: new; the string "mpCache" */
/* s2_proto 0x548ef8: new; the string "spCache" */
/* s2_proto 0x55a010: new; the first-pass byte of 0x55a00c */
/* s2_proto 0x55a018: new; the first-pass byte of 0x55a014 */
/* s2_proto 0x606c60: new; the register record of the destructor of MultiplayerMsgStrings */
/* s2_proto 0x606c90: new; the register record of the destructor of theOrdersMenu */
/* s2_proto 0x606cb4: new; inside theOrdersMenu: its label, OrdersMenuItem +0x14 */
/* s2_proto 0x6073f0: new; inside theOrdersMenu: m_cache */
/* s2_proto 0x608040: new; the register record of the destructor of g_mpCache */
/* s2_proto 0x608054: new; inside g_mpCache: its list, second word */
/* s2_proto 0x608058: new; inside g_mpCache: its list, last word */
/* s2_proto 0x6080a0: new; the register record of the destructor of g_spCache */
/* s2_proto 0x6080b4: new; inside g_spCache: its list, second word */
/* s2_proto 0x6080b8: new; inside g_spCache: its list, last word */
