/* SOCOM 2's ordersmenu_setup.cpp (the file's name: the user's decision): what stands in the orders menu, for a single player game,
 * a network game and one who only watches it, and the tables that give an order's name its callbacks */
#include <string.h>

#include "Apps/FTS/hud/hud.h"
#include "Apps/FTS/hud/ordersmenu.h"
#include "gamez/zAI/zai.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zNode/znode.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zUtil/util_stable.h"

/* ordersmenu_actions.cpp */
bool ActExecCueScaryMusic(CZSealBody* seal, int arg);
bool ActExecReportStatus(CZSealBody* seal, int arg);
bool ActExecWhassup(CZSealBody* seal, int arg);
bool ActExecSayAgain(CZSealBody* seal, int arg);
bool ActExecNiceOne(CZSealBody* seal, int arg);
bool ActTestNodeAction(CZSealBody* seal, int arg);
bool ActExecNodeAction(CZSealBody* seal, int arg);
bool ActExecVoteAll(CZSealBody* seal, int arg);
bool ActTestVoteAll(CZSealBody* seal, int arg);
bool ActExecVote(CZSealBody* seal, int arg);
bool ActTestVote(CZSealBody* seal, int arg);
bool ActExecMute(CZSealBody* seal, int arg);
bool ActTestMute(CZSealBody* seal, int arg);
bool ActExecSelectPlayer(CZSealBody* seal, int arg);
bool ActTestPlayer(CZSealBody* seal, int arg);
bool ActTestOnline(CZSealBody* seal, int arg);
bool ActExecRadioOnOff(CZSealBody* seal, int arg);
bool ActTestRadioOnOff(CZSealBody* seal, int arg);
bool ActExecSetChannel(CZSealBody* seal, int arg);
bool ActExecCharacterTaunt(CZSealBody* seal, int arg);
bool ActTestMessage(CZSealBody* seal, int arg);
bool ActExecSendMessage(CZSealBody* seal, int arg);
bool ActExecIntimidate(CZSealBody* seal, int arg);
bool ActTestIntimidate(CZSealBody* seal, int arg);
bool ActExecCommandArg(CZSealBody* seal, int arg);
bool ActTestCommandArg(CZSealBody* seal, int arg);
bool ActExecCommand(CZSealBody* seal, int arg);
bool ActTestCommand(CZSealBody* seal, int arg);
bool ActExecSelectTeam(CZSealBody* seal, int arg);
bool ActTestTeam(CZSealBody* seal, int arg);

/* s2_proto 0x606c10: new; every unit with the HUD's headers has one */
static CSTable MultiplayerMsgStrings;

/* s2_proto 0x558e28: new; the units of a single player game, one byte each; guess: the name */
static const s8 g_OrderTeams[6] = {1, 2, 3, 17, 18, 29};

/* no symbol: in line in AddUnitCommands and in Setup; guess: the name. An order under a unit's item */
static inline void AddTeamCommand(FIRETEAM team, FT_COMMAND command)
{
	const char* parent = GetFireteamName(team);
	const char* name = CSealCtrl::GetCommandName(command);
	const char* display = CSealCtrl::GetCommandDisplayName(command);
	const char* menu = CSealCtrl::GetCommandMenuName(command);
	const char* help = CSealCtrl::GetCommandHelp(command);
	OrdersMenu::AddCommandItem(name, parent, display, menu, help, false);
}

/* no symbol: as AddTeamCommand; guess: the name. The places or things of an order, under every item that shows the order's text; an
 * order without any has none */
static inline void AddTargets(FT_COMMAND command)
{
	const char* parent = CSealCtrl::GetCommandDisplayName(command);
	u8 first = GetFirstCommand(command);
	u8 last = GetLastCommand(command);

	for (int i = first; i < last; i++)
	{
		FT_TARGET target = (FT_TARGET)i;
		const char* name = CSealCtrl::GetTargetName(target);
		const char* label = CSealCtrl::GetItemCodeName(target);
		const char* menu = CSealCtrl::GetTargetDisplayName(target);
		const char* help = CSealCtrl::GetItemDisplayName(target);
		OrdersMenu::AddCommandItem(name, parent, label, menu, help, false);
	}
}

/* s2_proto 0x4f0f90: new; the order for the team and its two halves */
void OrdersMenu::AddUnitCommands(FT_COMMAND command)
{
	AddTeamCommand(FIRETEAM::FT_FIRETEAM, command);
	AddTeamCommand(FIRETEAM::FT_ALPHA, command);
	AddTeamCommand(FIRETEAM::FT_BRAVO, command);
	AddTargets(command);
}

/* s2_proto 0x4f1160: new; CHUD::Init, with a mode of ORDERS_MODE. An item's parent is found by its text, so that an order's places are
 * put once under every unit's item of that order (AddTargets) */
void OrdersMenu::Setup(int mode)
{
	m_2d.push_back(&m_help_screen);
	m_2d.push_back(&m_help_left);
	m_2d.push_back(&m_help_right);

	switch ((u8)mode)
	{
	case MODE_SPECTATOR:
		SetCache(&g_mpCache);
		AddCommandItem("RADIO", NULL, NULL, NULL, "Use the radio", false);
		AddCommandItem("RADIO ONOFF", "RADIO", NULL, NULL, "Radio (On, Off)", false);
		break;
	case MODE_NETWORK:
		SetCache(&g_mpCache);
		AddCommandItem("NODEACTION ROOT", NULL, NULL, NULL, "mission.rdr, 'tcm::nodeaction_root'", false);
		AddCommandItem("NODEACTION 01", "NODEACTION ROOT", NULL, NULL, "actions.rdr, 'descriptor'", false);
		AddCommandItem("NODEACTION 02", "NODEACTION ROOT", NULL, NULL, "actions.rdr, 'descriptor'", false);
		AddCommandItem("NODEACTION 03", "NODEACTION ROOT", NULL, NULL, "actions.rdr, 'descriptor'", false);
		AddCommandItem("NODEACTION 04", "NODEACTION ROOT", NULL, NULL, "actions.rdr, 'descriptor'", false);
		AddCommandItem("NODEACTION 05", "NODEACTION ROOT", NULL, NULL, "actions.rdr, 'descriptor'", false);
		AddCommandItem("NODEACTION 06", "NODEACTION ROOT", NULL, NULL, "actions.rdr, 'descriptor'", false);
		AddCommandItem("NODEACTION 07", "NODEACTION ROOT", NULL, NULL, "actions.rdr, 'descriptor'", false);
		AddCommandItem("NODEACTION 08", "NODEACTION ROOT", NULL, NULL, "actions.rdr, 'descriptor'", false);
		AddCommandItem("TACTICAL ORDERS", NULL, NULL, NULL, "Issue tactical orders to your allies", false);
		AddCommandItem("MP HOLD FIRE", "TACTICAL ORDERS", "MP HOLD FIRE", "MP HOLD FIRE", "Tactical: hold your fire", false);
		AddCommandItem("MP FIRE AT WILL", "TACTICAL ORDERS", "MP FIRE AT WILL", "MP FIRE AT WILL", "Tactical: fire at will", false);
		AddCommandItem("MP CLEAR AREA", "TACTICAL ORDERS", "MP CLEAR AREA", "MP CLEAR AREA", "Tactical: clear the area of hostiles", false);
		AddCommandItem("MP COVER ME", "TACTICAL ORDERS", "MP COVER ME", "MP COVER ME", "Tactical: cover me", false);
		AddCommandItem("MP DEFUSE BOMB", "TACTICAL ORDERS", "MP DEFUSE BOMB", "MP DEFUSE BOMB", "Tactical: defuse the bomb", false);
		AddCommandItem("MP PROTECT", "TACTICAL ORDERS", "MP PROTECT", "MP PROTECT", "Tactical: protect target", false);
		AddCommandItem("MP POINT", "TACTICAL ORDERS", "MP POINT", "MP POINT", "Tactical: I'll take point", false);
		AddCommandItem("TAUNTS", NULL, NULL, NULL, "Taunt your enemies", false);
		AddCommandItem("CHARACTER TAUNT", "TAUNTS", NULL, NULL, "Your character will taunt the enemies", false);
		AddCommandItem("CUSTOM TAUNT 01", "TAUNTS", NULL, NULL, "Send a custom taunt to your enemies", false);
		AddCommandItem("CUSTOM TAUNT 02", "TAUNTS", NULL, NULL, "Send a custom taunt to your enemies", false);
		AddCommandItem("CUSTOM TAUNT 03", "TAUNTS", NULL, NULL, "Send a custom taunt to your enemies", false);
		AddCommandItem("CUSTOM TAUNT 04", "TAUNTS", NULL, NULL, "Send a custom taunt to your enemies", false);
		AddCommandItem("CUSTOM TAUNT 05", "TAUNTS", NULL, NULL, "Send a custom taunt to your enemies", false);
		AddCommandItem("RADIO", NULL, NULL, NULL, "Use the radio", false);
		AddCommandItem("ACTIVE CHANNEL", "RADIO", NULL, NULL, "Set the active radio channel", false);
		AddCommandItem("RADIO ONOFF", "RADIO", NULL, NULL, "Radio (On, Off)", false);
		AddCommandItem("TEAM", "ACTIVE CHANNEL", "TEAM", "TEAM", "Set radio channel to TEAM", false);
		AddCommandItem("OFFENSE", "ACTIVE CHANNEL", NULL, NULL, "Set radio channel to OFFENSE ", false);
		AddCommandItem("DEFENSE", "ACTIVE CHANNEL", NULL, NULL, "Set radio channel to DEFENSE", false);
		AddCommandItem("TEAMMATES", NULL, NULL, NULL, "Teammate controls", false);
		AddCommandItem("PLAYER 1", "TEAMMATES", NULL, NULL, "Player 1", false);
		AddCommandItem("PLAYER 2", "TEAMMATES", NULL, NULL, "Player 2", false);
		AddCommandItem("PLAYER 3", "TEAMMATES", NULL, NULL, "Player 3", false);
		AddCommandItem("PLAYER 4", "TEAMMATES", NULL, NULL, "Player 4", false);
		AddCommandItem("PLAYER 5", "TEAMMATES", NULL, NULL, "Player 5", false);
		AddCommandItem("PLAYER 6", "TEAMMATES", NULL, NULL, "Player 6", false);
		AddCommandItem("PLAYER 7", "TEAMMATES", NULL, NULL, "Player 7", false);
		AddCommandItem("PLAYER 8", "TEAMMATES", NULL, NULL, "Player 8", false);
		AddCommandItem("VOTE RETAIN:REMOVE", "PLAYER 1", NULL, NULL, "Vote to Retain or Remove the selected player", false);
		AddCommandItem("MUTE ON:OFF", "PLAYER 1", NULL, NULL, "Mute (On, Off)", false);
		AddCommandItem("VOTE RETAIN:REMOVE", "PLAYER 2", NULL, NULL, "Vote to Retain or Remove the selected player", false);
		AddCommandItem("MUTE ON:OFF", "PLAYER 2", NULL, NULL, "Mute (On, Off)", false);
		AddCommandItem("VOTE RETAIN:REMOVE", "PLAYER 3", NULL, NULL, "Vote to Retain or Remove the selected player", false);
		AddCommandItem("MUTE ON:OFF", "PLAYER 3", NULL, NULL, "Mute (On, Off)", false);
		AddCommandItem("VOTE RETAIN:REMOVE", "PLAYER 4", NULL, NULL, "Vote to Retain or Remove the selected player", false);
		AddCommandItem("MUTE ON:OFF", "PLAYER 4", NULL, NULL, "Mute (On, Off)", false);
		AddCommandItem("VOTE RETAIN:REMOVE", "PLAYER 5", NULL, NULL, "Vote to Retain or Remove the selected player", false);
		AddCommandItem("MUTE ON:OFF", "PLAYER 5", NULL, NULL, "Mute (On, Off)", false);
		AddCommandItem("VOTE RETAIN:REMOVE", "PLAYER 6", NULL, NULL, "Vote to Retain or Remove the selected player", false);
		AddCommandItem("MUTE ON:OFF", "PLAYER 6", NULL, NULL, "Mute (On, Off)", false);
		AddCommandItem("VOTE RETAIN:REMOVE", "PLAYER 7", NULL, NULL, "Vote to Retain or Remove the selected player", false);
		AddCommandItem("MUTE ON:OFF", "PLAYER 7", NULL, NULL, "Mute (On, Off)", false);
		AddCommandItem("VOTE RETAIN:REMOVE", "PLAYER 8", NULL, NULL, "Vote to Retain or Remove the selected player", false);
		AddCommandItem("MUTE ON:OFF", "PLAYER 8", NULL, NULL, "Mute (On, Off)", false);
		AddCommandItem("SPECTATORS", NULL, NULL, NULL, "Spectator controls", false);
		AddCommandItem("VOTE ALL ON:OFF", "SPECTATORS", NULL, NULL, "Vote to Retain or Remove all players", false);
		AddCommandItem("MESSAGES", NULL, NULL, NULL, "Send custom text messages", false);
		AddCommandItem("CUSTOM MSG 1", "MESSAGES", NULL, NULL, "Custom Team Message 1", false);
		AddCommandItem("CUSTOM MSG 2", "MESSAGES", NULL, NULL, "Custom Team Message 2", false);
		AddCommandItem("CUSTOM MSG 3", "MESSAGES", NULL, NULL, "Custom Team Message 3", false);
		AddCommandItem("CUSTOM MSG 4", "MESSAGES", NULL, NULL, "Custom Team Message 4", false);
		AddCommandItem("CUSTOM MSG 5", "MESSAGES", NULL, NULL, "Custom Team Message 5", false);
		break;
	case MODE_SINGLE:
		SetCache(&g_spCache);

		for (int i = 0; i < 6; i++)
		{
			FIRETEAM team = (FIRETEAM)g_OrderTeams[i];
			const char* name = GetFireteamName(team);
			AddCommandItem(name, NULL, NULL, NULL, GetFireteamPrompt(team), false);
		}

		AddCommandItem("INTIMIDATE", NULL, NULL, NULL, "Intimidate nearby enemies . . .", false);
		AddUnitCommands(CMD_HOLDFIRE);
		AddUnitCommands(CMD_FIREATWILL);
		AddUnitCommands(CMD_DEPLOY);
		AddUnitCommands(CMD_LASETARGET);
		AddUnitCommands(CMD_ACTION);
		AddUnitCommands(CMD_ESCORT);
		AddUnitCommands(CMD_COVERTARGET);
		AddUnitCommands(CMD_BREACH);
		AddUnitCommands(CMD_CLEARAREA);
		AddUnitCommands(CMD_MOVETO);
		AddUnitCommands(CMD_RUNTO);
		AddUnitCommands(CMD_STEALTHTO);
		AddUnitCommands(CMD_ATTACKTO);
		AddUnitCommands(CMD_LEADTO);
		AddUnitCommands(CMD_REGROUP);
		AddUnitCommands(CMD_FOLLOW);
		AddUnitCommands(CMD_HOLDPOS);
		AddUnitCommands(CMD_GETDOWN);
		AddUnitCommands(CMD_OVERWATCH);

		AddTeamCommand(FIRETEAM::FT_ESCORTEE, CMD_FOLLOW);
		AddTargets(CMD_FOLLOW);
		AddTeamCommand(FIRETEAM::FT_ESCORTEE, CMD_GETDOWN);
		AddTargets(CMD_GETDOWN);
		AddTeamCommand(FIRETEAM::FT_ESCORTEE, CMD_HOLDPOS);
		AddTargets(CMD_HOLDPOS);
		AddTeamCommand(FIRETEAM::FT_FRIENDLY, CMD_FOLLOW);
		AddTargets(CMD_FOLLOW);
		AddTeamCommand(FIRETEAM::FT_FRIENDLY, CMD_GETDOWN);
		AddTargets(CMD_GETDOWN);
		AddTeamCommand(FIRETEAM::FT_FRIENDLY, CMD_HOLDPOS);
		AddTargets(CMD_HOLDPOS);
		AddTeamCommand(FIRETEAM::FT_FRIENDLY, CMD_PULLOUT);
		AddTargets(CMD_PULLOUT);
		AddTeamCommand(FIRETEAM::FT_FRIENDLY, CMD_ACTION);
		AddTargets(CMD_ACTION);
		AddTeamCommand(FIRETEAM::FT_SUPPORT, CMD_SUPPORT);
		AddTargets(CMD_SUPPORT);
		AddTeamCommand(FIRETEAM::FT_SUPPORT, CMD_EXTRACT);
		AddTargets(CMD_EXTRACT);

		/* for the voice only */
		AddCommandItem("NICE ONE", NULL, NULL, NULL, NULL, true);
		AddCommandItem("WHASSUP", NULL, NULL, NULL, NULL, true);
		AddCommandItem("REPORT STATUS", NULL, NULL, NULL, NULL, true);
		AddCommandItem("CUE SCARY MUSIC", NULL, NULL, NULL, NULL, true);
		AddCommandItem("SAY AGAIN", NULL, NULL, NULL, NULL, true);
		break;
	}

	BuildNodeActionItems();

	/* the item of the map's orders shows the mission's word for them */
	const char* root = theMission.m_tcm_rootname[0] != '\0' ? theMission.m_tcm_rootname : NULL;

	if (root != NULL && strlen(root) != 0)
	{
		std::vector<OrdersMenuItem*> found;
		theOrdersMenu.FindChildren("NODEACTION ROOT", &found, true);
		u32 count = found.size();

		for (u32 i = 0; i < count; i++)
		{
			if (found[i] != NULL)
			{
				found[i]->m_label.SetString(root, true);
				found[i]->m_description.SetString(root, true);
			}
		}
	}

	zdb::CTexHandle* handle = zdb::CWorld::GetTexHandle("TCM.tif");
	zdb::CTexture* texture = handle != NULL ? handle->m_texture : NULL;
	SetPolyTexture(m_help_left, texture);
	m_help_left.SetUV(0.7f /* 0x3f333333 */, 0.0f, 0.30000002f /* 0x3e99999a */, 1.0f);
	texture = handle != NULL ? handle->m_texture : NULL;
	SetPolyTexture(m_help_right, texture);
	m_help_right.SetUV(0.7f /* 0x3f333333 */, 0.0f, 0.30000002f /* 0x3e99999a */, 1.0f);

	theHUD->Add2D(&m_2d, -1, true);
	ReInit_Init();

	handle = zdb::CWorld::GetTexHandle("action_talk.tif");
	texture = handle != NULL ? handle->m_texture : NULL;
	SetPolyTexture(m_talk, texture);
	m_talk.SetColor(128.0f, 128.0f, 128.0f);
	m_talk.SetTrans(80.0f);
	m_talk.SetPos(100.0f, 100.0f, 132.0f, 132.0f);
	m_talk.Off();
	theHUD->Add2D(&m_talk, -1, true);
	m_sounds.Load();
}

/* s2_proto 0x4f29a0: new; CMission::Init. The menu's words are the orders' names; what an order is given is a FT_COMMAND, a FT_TARGET, a unit
 * or a number. "ACTIVE CHANNEL" of the team is 0, the defenders' 1, the attackers' 2 */
void OrdersMenu::BuildCommandTables()
{
	g_spCache.m_records.reserve(96);
	g_mpCache.m_records.reserve(64);

	for (int i = 0; i < 6; i++)
	{
		u8 team = g_OrderTeams[i];
		g_spCache.Add(GetFireteamName((FIRETEAM)g_OrderTeams[i]), ActExecSelectTeam, team, ActTestTeam, team);
	}

	g_spCache.Add("INTIMIDATE", ActExecIntimidate, 0, ActTestIntimidate, 0);

	for (int i = 0; i <= CMD_CLEARAREA; i++)
		g_spCache.Add(CSealCtrl::GetCommandName((FT_COMMAND)i), ActExecCommand, i, ActTestCommand, i);

	for (int i = 1; i < 45; i++)
		g_spCache.Add(CSealCtrl::GetTargetName((FT_TARGET)i), ActExecCommandArg, i, ActTestCommandArg, i);

	g_spCache.Add("NICE ONE", ActExecNiceOne, 0, NULL, 0);
	g_spCache.Add("WHASSUP", ActExecWhassup, 0, NULL, 0);
	g_spCache.Add("REPORT STATUS", ActExecReportStatus, 0, NULL, 0);
	g_spCache.Add("CUE SCARY MUSIC", ActExecCueScaryMusic, 0, NULL, 0);
	g_spCache.Add("SAY AGAIN", ActExecSayAgain, 0, NULL, 0);

	g_mpCache.Add("NODEACTION ROOT", NULL, 0, ActTestOnline, 0);
	g_mpCache.Add("NODEACTION 01", ActExecNodeAction, 1, ActTestNodeAction, 1);
	g_mpCache.Add("NODEACTION 02", ActExecNodeAction, 2, ActTestNodeAction, 2);
	g_mpCache.Add("NODEACTION 03", ActExecNodeAction, 3, ActTestNodeAction, 3);
	g_mpCache.Add("NODEACTION 04", ActExecNodeAction, 4, ActTestNodeAction, 4);
	g_mpCache.Add("NODEACTION 05", ActExecNodeAction, 5, ActTestNodeAction, 5);
	g_mpCache.Add("NODEACTION 06", ActExecNodeAction, 6, ActTestNodeAction, 6);
	g_mpCache.Add("NODEACTION 07", ActExecNodeAction, 7, ActTestNodeAction, 7);
	g_mpCache.Add("NODEACTION 08", ActExecNodeAction, 8, ActTestNodeAction, 8);
	g_mpCache.Add("TACTICAL ORDERS", ActExecSelectTeam, (int)FIRETEAM::FT_ALLIES, ActTestTeam, (int)FIRETEAM::FT_ALLIES);
	g_mpCache.Add("MP HOLD FIRE", ActExecSendMessage, CMD_HOLDFIRE, ActTestMessage, CMD_HOLDFIRE);
	g_mpCache.Add("MP FIRE AT WILL", ActExecSendMessage, CMD_FIREATWILL, ActTestMessage, CMD_FIREATWILL);
	g_mpCache.Add("MP CLEAR AREA", ActExecSendMessage, CMD_CLEARAREA, ActTestMessage, CMD_CLEARAREA);
	g_mpCache.Add("MP COVER ME", ActExecSendMessage, CMD_MP_COVER_ME, ActTestMessage, CMD_MP_COVER_ME);
	g_mpCache.Add("MP DEFUSE BOMB", ActExecSendMessage, CMD_MP_DEFUSE, ActTestMessage, CMD_MP_DEFUSE);
	g_mpCache.Add("MP PROTECT", ActExecSendMessage, CMD_MP_PROTECT, ActTestMessage, CMD_MP_PROTECT);
	g_mpCache.Add("MP POINT", ActExecSendMessage, CMD_MP_POINT, ActTestMessage, CMD_MP_POINT);
	g_mpCache.Add("TAUNTS", NULL, 0, ActTestOnline, 0);
	g_mpCache.Add("CHARACTER TAUNT", ActExecCharacterTaunt, 0, NULL, 0);
	g_mpCache.Add("CUSTOM TAUNT 01", ActExecSendMessage, CMD_MP_USERTAUNT1, ActTestMessage, CMD_MP_USERTAUNT1);
	g_mpCache.Add("CUSTOM TAUNT 02", ActExecSendMessage, CMD_MP_USERTAUNT2, ActTestMessage, CMD_MP_USERTAUNT2);
	g_mpCache.Add("CUSTOM TAUNT 03", ActExecSendMessage, CMD_MP_USERTAUNT3, ActTestMessage, CMD_MP_USERTAUNT3);
	g_mpCache.Add("CUSTOM TAUNT 04", ActExecSendMessage, CMD_MP_USERTAUNT4, ActTestMessage, CMD_MP_USERTAUNT4);
	g_mpCache.Add("CUSTOM TAUNT 05", ActExecSendMessage, CMD_MP_USERTAUNT5, ActTestMessage, CMD_MP_USERTAUNT5);
	g_mpCache.Add("MESSAGES", ActExecSelectTeam, (int)FIRETEAM::FT_ALLIES, ActTestTeam, (int)FIRETEAM::FT_ALLIES);
	g_mpCache.Add("CUSTOM MSG 1", ActExecSendMessage, CMD_MP_SOP1, ActTestMessage, CMD_MP_SOP1);
	g_mpCache.Add("CUSTOM MSG 2", ActExecSendMessage, CMD_MP_SOP2, ActTestMessage, CMD_MP_SOP2);
	g_mpCache.Add("CUSTOM MSG 3", ActExecSendMessage, CMD_MP_SOP3, ActTestMessage, CMD_MP_SOP3);
	g_mpCache.Add("CUSTOM MSG 4", ActExecSendMessage, CMD_MP_SOP4, ActTestMessage, CMD_MP_SOP4);
	g_mpCache.Add("CUSTOM MSG 5", ActExecSendMessage, CMD_MP_SOP5, ActTestMessage, CMD_MP_SOP5);
	g_mpCache.Add("RADIO", NULL, 0, ActTestOnline, 0);
	g_mpCache.Add("RADIO ONOFF", ActExecRadioOnOff, 0, ActTestRadioOnOff, 0);
	g_mpCache.Add("ACTIVE CHANNEL", NULL, 0, NULL, 0);
	g_mpCache.Add("TEAM", ActExecSetChannel, 0, NULL, 0);
	g_mpCache.Add("OFFENSE", ActExecSetChannel, 2, NULL, 0);
	g_mpCache.Add("DEFENSE", ActExecSetChannel, 1, NULL, 0);
	g_mpCache.Add("TEAMMATES", NULL, 0, NULL, 0);
	g_mpCache.Add("SPECTATORS", NULL, 0, NULL, 0);
	g_mpCache.Add("PLAYER 1", ActExecSelectPlayer, 0, ActTestPlayer, 0);
	g_mpCache.Add("PLAYER 2", ActExecSelectPlayer, 1, ActTestPlayer, 1);
	g_mpCache.Add("PLAYER 3", ActExecSelectPlayer, 2, ActTestPlayer, 2);
	g_mpCache.Add("PLAYER 4", ActExecSelectPlayer, 3, ActTestPlayer, 3);
	g_mpCache.Add("PLAYER 5", ActExecSelectPlayer, 4, ActTestPlayer, 4);
	g_mpCache.Add("PLAYER 6", ActExecSelectPlayer, 5, ActTestPlayer, 5);
	g_mpCache.Add("PLAYER 7", ActExecSelectPlayer, 6, ActTestPlayer, 6);
	g_mpCache.Add("PLAYER 8", ActExecSelectPlayer, 7, ActTestPlayer, 7);
	g_mpCache.Add("VOTE RETAIN:REMOVE", ActExecVote, 0, ActTestVote, 0);
	g_mpCache.Add("MUTE ON:OFF", ActExecMute, 0, ActTestMute, 0);
	g_mpCache.Add("VOTE ALL ON:OFF", ActExecVoteAll, 0, ActTestVoteAll, 0);
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x552a30: new; __sinit_ordersmenu_setup.cpp, compiler-generated: MultiplayerMsgStrings with 0x400 bytes */
/* s2_proto 0x548658: new; the string "RADIO" */
/* s2_proto 0x548660: new; the string "Use the radio" */
/* s2_proto 0x548670: new; the string "RADIO ONOFF" */
/* s2_proto 0x548680: new; the string "Radio (On, Off)" */
/* s2_proto 0x548690: new; the string "NODEACTION ROOT" */
/* s2_proto 0x5486a0: new; the string "mission.rdr, 'tcm::nodeaction_root'" */
/* s2_proto 0x5486c8: new; the string "NODEACTION 01" */
/* s2_proto 0x5486e0: new; the string "actions.rdr, 'descriptor'" */
/* s2_proto 0x548700: new; the string "NODEACTION 02" */
/* s2_proto 0x548710: new; the string "NODEACTION 03" */
/* s2_proto 0x548720: new; the string "NODEACTION 04" */
/* s2_proto 0x548730: new; the string "NODEACTION 05" */
/* s2_proto 0x548740: new; the string "NODEACTION 06" */
/* s2_proto 0x548750: new; the string "NODEACTION 07" */
/* s2_proto 0x548760: new; the string "NODEACTION 08" */
/* s2_proto 0x548770: new; the string "TACTICAL ORDERS" */
/* s2_proto 0x548780: new; the string "Issue tactical orders to your allies" */
/* s2_proto 0x5487a8: new; the string "MP HOLD FIRE" */
/* s2_proto 0x5487c0: new; the string "Tactical: hold your fire" */
/* s2_proto 0x5487e0: new; the string "MP FIRE AT WILL" */
/* s2_proto 0x5487f0: new; the string "Tactical: fire at will" */
/* s2_proto 0x548808: new; the string "MP CLEAR AREA" */
/* s2_proto 0x548820: new; the string "Tactical: clear the area of hostiles" */
/* s2_proto 0x548848: new; the string "MP COVER ME" */
/* s2_proto 0x548860: new; the string "Tactical: cover me" */
/* s2_proto 0x548878: new; the string "MP DEFUSE BOMB" */
/* s2_proto 0x548890: new; the string "Tactical: defuse the bomb" */
/* s2_proto 0x5488b0: new; the string "MP PROTECT" */
/* s2_proto 0x5488c0: new; the string "Tactical: protect target" */
/* s2_proto 0x5488e0: new; the string "MP POINT" */
/* s2_proto 0x5488f0: new; the string "Tactical: I'll take point" */
/* s2_proto 0x548910: new; the string "TAUNTS" */
/* s2_proto 0x548920: new; the string "Taunt your enemies" */
/* s2_proto 0x548940: new; the string "CHARACTER TAUNT" */
/* s2_proto 0x548950: new; the string "Your character will taunt the enemies" */
/* s2_proto 0x548980: new; the string "CUSTOM TAUNT 01" */
/* s2_proto 0x548990: new; the string "Send a custom taunt to your enemies" */
/* s2_proto 0x5489c0: new; the string "CUSTOM TAUNT 02" */
/* s2_proto 0x5489d0: new; the string "CUSTOM TAUNT 03" */
/* s2_proto 0x5489e0: new; the string "CUSTOM TAUNT 04" */
/* s2_proto 0x5489f0: new; the string "CUSTOM TAUNT 05" */
/* s2_proto 0x548a00: new; the string "ACTIVE CHANNEL" */
/* s2_proto 0x548a10: new; the string "Set the active radio channel" */
/* s2_proto 0x548a30: new; the string "TEAM" */
/* s2_proto 0x548a40: new; the string "Set radio channel to TEAM" */
/* s2_proto 0x548a60: new; the string "OFFENSE" */
/* s2_proto 0x548a70: new; the string "Set radio channel to OFFENSE " */
/* s2_proto 0x548a90: new; the string "DEFENSE" */
/* s2_proto 0x548aa0: new; the string "Set radio channel to DEFENSE" */
/* s2_proto 0x548ac0: new; the string "TEAMMATES" */
/* s2_proto 0x548ad0: new; the string "Teammate controls" */
/* s2_proto 0x548ae8: new; the string "PLAYER 1" */
/* s2_proto 0x548af8: new; the string "Player 1" */
/* s2_proto 0x548b08: new; the string "PLAYER 2" */
/* s2_proto 0x548b18: new; the string "Player 2" */
/* s2_proto 0x548b28: new; the string "PLAYER 3" */
/* s2_proto 0x548b38: new; the string "Player 3" */
/* s2_proto 0x548b48: new; the string "PLAYER 4" */
/* s2_proto 0x548b58: new; the string "Player 4" */
/* s2_proto 0x548b68: new; the string "PLAYER 5" */
/* s2_proto 0x548b78: new; the string "Player 5" */
/* s2_proto 0x548b88: new; the string "PLAYER 6" */
/* s2_proto 0x548b98: new; the string "Player 6" */
/* s2_proto 0x548ba8: new; the string "PLAYER 7" */
/* s2_proto 0x548bb8: new; the string "Player 7" */
/* s2_proto 0x548bc8: new; the string "PLAYER 8" */
/* s2_proto 0x548bd8: new; the string "Player 8" */
/* s2_proto 0x548bf0: new; the string "VOTE RETAIN:REMOVE" */
/* s2_proto 0x548c10: new; the string "Vote to Retain or Remove the selected player" */
/* s2_proto 0x548c40: new; the string "MUTE ON:OFF" */
/* s2_proto 0x548c50: new; the string "Mute (On, Off)" */
/* s2_proto 0x548c60: new; the string "SPECTATORS" */
/* s2_proto 0x548c70: new; the string "Spectator controls" */
/* s2_proto 0x548c90: new; the string "VOTE ALL ON:OFF" */
/* s2_proto 0x548ca0: new; the string "Vote to Retain or Remove all players" */
/* s2_proto 0x548cc8: new; the string "MESSAGES" */
/* s2_proto 0x548ce0: new; the string "Send custom text messages" */
/* s2_proto 0x548d00: new; the string "CUSTOM MSG 1" */
/* s2_proto 0x548d10: new; the string "Custom Team Message 1" */
/* s2_proto 0x548d28: new; the string "CUSTOM MSG 2" */
/* s2_proto 0x548d40: new; the string "Custom Team Message 2" */
/* s2_proto 0x548d58: new; the string "CUSTOM MSG 3" */
/* s2_proto 0x548d70: new; the string "Custom Team Message 3" */
/* s2_proto 0x548d88: new; the string "CUSTOM MSG 4" */
/* s2_proto 0x548da0: new; the string "Custom Team Message 4" */
/* s2_proto 0x548db8: new; the string "CUSTOM MSG 5" */
/* s2_proto 0x548dd0: new; the string "Custom Team Message 5" */
/* s2_proto 0x548de8: new; the string "INTIMIDATE" */
/* s2_proto 0x548e00: new; the string "Intimidate nearby enemies . . ." */
/* s2_proto 0x548e20: new; the string "NICE ONE" */
/* s2_proto 0x548e30: new; the string "WHASSUP" */
/* s2_proto 0x548e38: new; the string "REPORT STATUS" */
/* s2_proto 0x548e50: new; the string "CUE SCARY MUSIC" */
/* s2_proto 0x548e60: new; the string "SAY AGAIN" */
/* s2_proto 0x548e70: new; the string "TCM.tif" */
/* s2_proto 0x548e80: new; the string "action_talk.tif" */
/* s2_proto 0x606c00: new; the register record of the destructor of MultiplayerMsgStrings */
