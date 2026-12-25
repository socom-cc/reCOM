/* SOCOM 2's ordersmenu_actions.cpp (the file's name: the user's decision): what the orders of the menu do and
 * when they are shown. An ActExec function answers 0 when the order is given and the menu shuts, 1 to step into
 * the item's children; an ActTest function answers 1 to hide its item, and puts the item's text right */
#include <stdlib.h>
#include <string.h>

#include "Apps/FTS/game/reco_ver2.h"
#include "Apps/FTS/hud/hud.h"
#include "Apps/FTS/hud/ordersmenu.h"
#include "gamez/zAI/zai.h"
#include "gamez/zFTS/fts_action.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zNetwork/znet.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zSound/zsnd.h"
#include "gamez/zUtil/util_stable.h"

enum R_SEND_TO { }; /* as fts_remote.cpp declares it */
void SendMessageMessage(int, R_SEND_TO, int); /* fts_remote.cpp */

/* s2_proto 0x606ac0: new; every unit with the HUD's headers has one */
static CSTable MultiplayerMsgStrings;

/* the five names below: guesses */
/* s2_proto 0x559fd8: new; the item whose order runs or is asked */
static OrdersMenuItem* g_pCurrentItem;

/* s2_proto 0x559fdc: new; the unit the orders go to: of the last item ActTestTeam showed, or the chosen one */
static u8 g_CurrentTeam;

/* s2_proto 0x559fe0: new */
static FT_COMMAND g_CurrentCommand;

/* s2_proto 0x559fe4: new; the teammate chosen under TEAMMATES */
static CZSealBody* g_pCurrentPlayer;

/* s2_proto 0x559fe8: new; what VOTE ALL gave last */
static bool g_bVoteAll;

/* s2_proto 0x4ed770: new */
bool ActExecCueScaryMusic(CZSealBody*, int)
{
	CSnd* sound = CSnd::GetSoundByName("MUS_ALG_MOOD_6");

	if (sound != NULL)
		CSndJukebox::Play(MODE_3, sound);

	return false;
}

/* s2_proto 0x4ed7b0: new */
bool ActExecReportStatus(CZSealBody*, int)
{
	CSealUnit* unit = CSealUnit::GetUnitByTeam((u32)FIRETEAM::FT_FIRETEAM);

	if (unit != NULL)
		unit->PlayHudResponse();

	return false;
}

/* s2_proto 0x4ed7e0: new */
bool ActExecWhassup(CZSealBody*, int)
{
	CSealUnit* unit = CSealUnit::GetUnitByTeam((u32)FIRETEAM::FT_FIRETEAM);

	if (unit != NULL)
		unit->PlayUnitResponse(CHRSND_GREETING, 1.0f, false);

	return false;
}

/* s2_proto 0x4ed820: new; the last line on the headset once more */
bool ActExecSayAgain(CZSealBody*, int)
{
	const HeadsetLastSound* last = Headset::GetLastSound();

	if (last != NULL && last->m_sound != NULL)
		last->m_sound->PlaySound(NULL, last->m_entity);

	return false;
}

/* s2_proto 0x4ed870: new */
bool ActExecNiceOne(CZSealBody*, int)
{
	theMission.m_messenger.Add_Message("COMPLIMENT", 0, false, 0, 0.0f);
	CSealUnit* unit = CSealUnit::GetUnitByTeam((u32)FIRETEAM::FT_FIRETEAM);

	if (unit != NULL)
		unit->PlayUnitResponse(CHRSND_THANKYOU, 1.0f, false);

	return false;
}

/* s2_proto 0x4ed8d0: new; an action of the map (the rdr's word tcm) is shown while the crosshairs are on such an action,
 * this one or another, and the seal may do it */
bool ActTestNodeAction(CZSealBody* seal, int)
{
	bool hide = true;
	CNodeAction* action = g_pCurrentItem->m_node_action;
	CNodeAction* reticule = seal->GetReticuleAction(false);

	if (reticule != NULL && action != NULL && reticule->m_orders_menu && action->m_orders_menu)
	{
		CSealCtrl* ctrl = seal != NULL ? static_cast<CSealCtrl*>(seal->m_control) : NULL;

		if (ctrl != NULL && action != NULL && ctrl->CanPerformAction(action))
		{
			if ((action->m_team_mask & seal->m_team) != 0 && action->IsAvailable())
				hide = false;
		}
	}

	return hide;
}

/* s2_proto 0x4ed9c0: new */
bool ActExecNodeAction(CZSealBody* seal, int)
{
	CNodeAction* action = g_pCurrentItem->m_node_action;
	CSealCtrl* ctrl = seal != NULL ? static_cast<CSealCtrl*>(seal->m_control) : NULL;

	if (ctrl != NULL && action != NULL && ctrl->CanPerformAction(action) && (u8)action->m_type != 4)
	{
		action->ExecuteAction(seal, 0);
		seal->m_action_anim = action->m_handle;
	}

	return false;
}

/* s2_proto 0x4eda50: new; the player's vote on every spectator turns over. The target's fault is kept: the message
 * carries this player's number, and one is sent for each spectator whose vote changes */
bool ActExecVoteAll(CZSealBody*, int)
{
	g_bVoteAll = !g_bVoteAll;

	for (CEntityList::iterator it = CEntity::m_list.begin(); it != CEntity::m_list.end() && g_pCurrentPlayer == NULL; ++it)
	{
		CZSealBody* seal = static_cast<CZSealBody*>(*it);

		if (seal->m_type == CEntity::ENT_TYPE_SEAL && CZPersonaState::IsSpectator(seal))
		{
			int client = seal->m_ClientIndex;

			if (CZPersonaState::GetVote(client) != (u8)g_bVoteAll)
			{
				CZPersonaState::SetVote(client, g_bVoteAll);
				SendSpecVoteMessage(ftsGetPlayer()->m_id, g_bVoteAll);
			}
		}
	}

	return false;
}

/* s2_proto 0x4edb60: new; the text says what the last vote was. Nothing sets the chosen teammate back but the next look at
 * TEAMMATES: with one left standing, the item stays away */
bool ActTestVoteAll(CZSealBody*, int)
{
	bool hide = true;
	int spectators = 0;

	for (CEntityList::iterator it = CEntity::m_list.begin(); it != CEntity::m_list.end() && g_pCurrentPlayer == NULL; ++it)
	{
		CZSealBody* seal = static_cast<CZSealBody*>(*it);

		if (seal->m_type == CEntity::ENT_TYPE_SEAL && CZPersonaState::IsSpectator(seal))
			spectators++;
	}

	if (spectators != 0)
	{
		hide = false;

		if (g_bVoteAll)
			g_pCurrentItem->m_label.SetString("VOTE ALL RETAIN", true);
		else
			g_pCurrentItem->m_label.SetString("VOTE ALL REMOVE", true);
	}

	return hide;
}

/* s2_proto 0x4edc70: new */
bool ActExecVote(CZSealBody*, int)
{
	if (g_pCurrentPlayer != NULL)
	{
		int client = g_pCurrentPlayer->m_ClientIndex;
		bool vote = !CZPersonaState::GetVote(client);
		CZPersonaState::SetVote(client, vote);
		int id = g_pCurrentPlayer->m_id;
		SendVoteMessage(ftsGetPlayer()->m_id, id, vote);
	}

	return false;
}

/* s2_proto 0x4edcf0: new */
bool ActTestVote(CZSealBody*, int)
{
	bool hide = true;

	if (g_pCurrentPlayer != NULL)
	{
		hide = false;

		if (CZPersonaState::GetVote(g_pCurrentPlayer->m_ClientIndex))
			g_pCurrentItem->m_label.SetString("VOTE RETAIN", true);
		else
			g_pCurrentItem->m_label.SetString("VOTE REMOVE", true);
	}

	return hide;
}

/* s2_proto 0x4edd60: new */
bool ActExecMute(CZSealBody*, int)
{
	if (g_pCurrentPlayer != NULL)
	{
		int client = g_pCurrentPlayer->m_ClientIndex;
		theVoice->SetMuted(client, !theVoice->IsMuted(client));
	}

	return false;
}

/* s2_proto 0x4eddc0: new */
bool ActTestMute(CZSealBody*, int)
{
	bool hide = true;

	if (g_pCurrentPlayer != NULL)
	{
		hide = false;

		if (theVoice->IsMuted(g_pCurrentPlayer->m_ClientIndex))
			g_pCurrentItem->m_label.SetString("MUTE ON", true);
		else
			g_pCurrentItem->m_label.SetString("MUTE OFF", true);
	}

	return hide;
}

/* s2_proto 0x4ede40: new; the index-th player of the seal's team who does not watch. ActTestPlayer below counts those who
 * watch too, so with a spectator in the list the item may name another man than the one chosen here */
bool ActExecSelectPlayer(CZSealBody* seal, int index)
{
	int num = 0;
	g_pCurrentPlayer = NULL;

	for (CEntityList::iterator it = CEntity::m_list.begin(); it != CEntity::m_list.end() && g_pCurrentPlayer == NULL; ++it)
	{
		CZSealBody* other = static_cast<CZSealBody*>(*it);

		if (other != NULL && other->m_type == CEntity::ENT_TYPE_SEAL && other != seal && (other->m_team & seal->m_team) != 0
			&& (other->m_team & 0x20000) == 0 && !CZPersonaState::IsSpectator(other))
		{
			if (num == index)
				g_pCurrentPlayer = other;
			else
				num++;
		}
	}

	return true;
}

/* s2_proto 0x4edf70: new */
bool ActTestPlayer(CZSealBody* seal, int index)
{
	bool hide = true;
	int num = 0;
	g_pCurrentPlayer = NULL;

	for (CEntityList::iterator it = CEntity::m_list.begin(); it != CEntity::m_list.end() && g_pCurrentPlayer == NULL; ++it)
	{
		CZSealBody* other = static_cast<CZSealBody*>(*it);

		if (other != NULL && other->m_type == CEntity::ENT_TYPE_SEAL && other != seal && (other->m_team & seal->m_team) != 0
			&& (other->m_team & 0x20000) == 0)
		{
			if (num == index)
				g_pCurrentPlayer = other;
			else
				num++;
		}
	}

	if (g_pCurrentPlayer != NULL)
	{
		hide = false;
		g_pCurrentItem->m_label.SetString(g_pCurrentPlayer->m_display_name, true);
	}

	return hide;
}

/* s2_proto 0x4ee0a0: new; for a living player, or one who watches a network game */
bool ActTestOnline(CZSealBody* seal, int)
{
	bool hide = true;

	if (seal != NULL && seal->m_isAlive)
		hide = false;
	else if (theNetwork.m_bNetwork && CZPersonaState::IsSpectator())
		hide = false;

	return hide;
}

/* s2_proto 0x4ee110: new; does nothing in this build */
bool ActExecRadioOnOff(CZSealBody*, int)
{
	return false;
}

/* s2_proto 0x4ee120: new */
bool ActTestRadioOnOff(CZSealBody*, int)
{
	if (theVoice->IsChannelOpen())
		g_pCurrentItem->m_label.SetString("RADIO OFF", true);
	else
		g_pCurrentItem->m_label.SetString("RADIO ON", true);

	return false;
}

/* s2_proto 0x4ee170: new; the team's, the attackers' or the defenders' channel */
bool ActExecSetChannel(CZSealBody*, int channel)
{
	if (theNetwork.m_bNetwork && channel >= 0 && channel < 3)
		CZPersonaState::SetRadioChannel(channel);

	return false;
}

/* s2_proto 0x4ee1b0: new; one of the character's seven taunts, to the other side */
bool ActExecCharacterTaunt(CZSealBody* seal, int)
{
	if (!g_pCurrentItem->IsTimerRunning())
	{
		int to = -1;

		if (CZNetGame::OnSealTeam(seal))
			to = -2;
		else if (CZNetGame::OnTerrTeam(seal))
			to = -3;

		int message = CMD_MP_TAUNT1 + rand() % 7;
		SendMessageMessage(seal->m_id, (R_SEND_TO)to, message);
		SendRemoteMsg(seal, message, 0);
		g_pCurrentItem->StartTimer(5.0f);
	}

	return false;
}

/* s2_proto 0x4ee270: new; a message only for some kinds of game, and the player's own texts */
bool ActTestMessage(CZSealBody*, int message)
{
	bool hide = false;
	CZNetGame* game = theMission.m_pNetGame;
	MP_GAME_TYPE type = game != NULL ? game->m_game_type : MP_GAME_TYPE::MP_GAME_UNKNOWN;

	switch (message)
	{
	case CMD_MP_DEFUSE:
		if (type != MP_GAME_TYPE::MP_GAME_DEFUSE && type != MP_GAME_TYPE::MP_GAME_DEMOLITION)
			hide = true;
		break;
	case CMD_MP_PROTECT:
		if (type != MP_GAME_TYPE::MP_GAME_ESCORT && type != MP_GAME_TYPE::MP_GAME_EXTRACT)
			hide = true;
		break;
	case CMD_MP_SOP1:
	case CMD_MP_SOP2:
	case CMD_MP_SOP3:
	case CMD_MP_SOP4:
	case CMD_MP_SOP5:
	{
		const char* text = CZPersonaState::GetSOUPString(ftsGetPlayer(), message - CMD_MP_SOP1);

		if (text != NULL && strlen(text) == 0)
			text = NULL;

		g_pCurrentItem->SetLabel(text != NULL ? text : "<NONE>", 18);
		break;
	}
	case CMD_MP_USERTAUNT1:
	case CMD_MP_USERTAUNT2:
	case CMD_MP_USERTAUNT3:
	case CMD_MP_USERTAUNT4:
	case CMD_MP_USERTAUNT5:
	{
		const char* text = CZPersonaState::GetTauntString(ftsGetPlayer(), message - CMD_MP_USERTAUNT1);

		if (text != NULL && strlen(text) == 0)
			text = NULL;

		g_pCurrentItem->SetLabel(text != NULL ? text : "<NONE>", 18);
		break;
	}
	}

	return hide;
}

/* s2_proto 0x4ee3f0: new; to the own side, the player's taunts to the other */
bool ActExecSendMessage(CZSealBody* seal, int message)
{
	if (!g_pCurrentItem->IsTimerRunning())
	{
		int to = -1;

		if (message >= CMD_MP_USERTAUNT1 && message <= CMD_MP_USERTAUNT5)
		{
			if (CZNetGame::OnSealTeam(seal))
				to = -2;
			else if (CZNetGame::OnTerrTeam(seal))
				to = -3;
		}
		else
		{
			if (CZNetGame::OnSealTeam(seal))
				to = -3;
			else if (CZNetGame::OnTerrTeam(seal))
				to = -2;
		}

		SendMessageMessage(seal->m_id, (R_SEND_TO)to, message & 0xff);
		SendRemoteMsg(seal, message & 0xff, 0);
		g_pCurrentItem->StartTimer(5.0f);
	}

	return false;
}

/* s2_proto 0x4ee4f0: new */
bool ActExecIntimidate(CZSealBody* seal, int)
{
	if (seal != NULL && seal->m_isAlive)
		static_cast<CSealCtrl*>(seal->m_control)->PlayAiSound((CHARACTER_SOUND)5, CAiEvent::AIE_GENERIC, 1.0f);

	return false;
}

/* s2_proto 0x4ee540: new; hidden unless somebody who is not of the seal's team is near enough to hear it */
bool ActTestIntimidate(CZSealBody* seal, int)
{
	f32 range = CAiEvent::GetEventRadius(CAiEvent::AIE_GENERIC);
	return FindTeammateInRange(seal, &range, 1) == NULL;
}

/* s2_proto 0x4ee5a0: new; the chosen order with this place or thing */
bool ActExecCommandArg(CZSealBody* seal, int target)
{
	bool result = true;
	CSealUnit* unit = CSealUnit::GetUnitByTeam(g_CurrentTeam);

	if (unit != NULL && seal != NULL && seal->m_isAlive)
	{
		unit->ConfirmCommand(seal, g_CurrentCommand, (FT_TARGET)target);
		unit->IssueCommand(seal, g_CurrentCommand, (FT_TARGET)target, false);
		result = false;
	}

	return result;
}

/* s2_proto 0x4ee650: new */
bool ActTestCommandArg(CZSealBody* seal, int target)
{
	bool hide = true;
	CSealUnit* unit = CSealUnit::GetUnitByTeam(g_CurrentTeam);

	if (unit != NULL && seal != NULL && seal->m_isAlive && unit->AllowCommand(seal, g_CurrentCommand, (FT_TARGET)target))
		hide = false;

	return hide;
}

/* s2_proto 0x4ee6f0: new; an order that takes a place or thing is only chosen here */
bool ActExecCommand(CZSealBody* seal, int command)
{
	bool result = true;
	g_CurrentCommand = (FT_COMMAND)command;

	if (!HasCommands(g_CurrentCommand))
	{
		CSealUnit* unit = CSealUnit::GetUnitByTeam(g_CurrentTeam);

		if (unit != NULL && seal != NULL && seal->m_isAlive)
		{
			unit->ConfirmCommand(seal, g_CurrentCommand, TGT_UNKNOWN);
			unit->IssueCommand(seal, g_CurrentCommand, TGT_UNKNOWN, false);
			result = false;
		}
	}

	return result;
}

/* s2_proto 0x4ee7b0: new; an action of the map (CMD_ACTION) shows the action's own text */
bool ActTestCommand(CZSealBody* seal, int arg)
{
	bool hide = true;
	FT_COMMAND command = (FT_COMMAND)arg;
	g_CurrentCommand = command;

	if (HasCommands(command))
	{
		hide = false;
	}
	else
	{
		CSealUnit* unit = CSealUnit::GetUnitByTeam(g_CurrentTeam);

		if (unit != NULL && seal != NULL && seal->m_isAlive && unit->AllowCommand(seal, command, TGT_UNKNOWN))
		{
			hide = false;

			if (command == CMD_ACTION && g_pCurrentItem != NULL)
			{
				const CNodeAction* data = static_cast<const CNodeAction*>(unit->GetCommandData());
				CNodeAction* action = const_cast<CNodeAction*>(data);

				if (action != NULL)
				{
					const char* standard = action->GetUIString();
					const char* text = NULL;

					if (action->m_descriptor != NULL && strlen(action->m_descriptor) != 0)
						text = action->m_descriptor;
					else if (standard != NULL)
						text = standard;

					if (text != NULL)
					{
						g_pCurrentItem->SetLabel(text, 0);
						g_pCurrentItem->SetDescription(text);
					}
					else
					{
						hide = true;
					}
				}
			}
		}
	}

	return hide;
}

/* s2_proto 0x4ee920: new */
bool ActExecSelectTeam(CZSealBody*, int team)
{
	g_CurrentTeam = team;
	return true;
}

/* s2_proto 0x4ee930: new; the team's orders, asked next, ask for this team */
bool ActTestTeam(CZSealBody* seal, int team)
{
	bool hide = true;
	CSealUnit* unit = CSealUnit::GetUnitByTeam(team);

	if (unit != NULL && seal != NULL && seal->m_isAlive)
	{
		g_CurrentTeam = team;
		hide = false;
	}

	return hide;
}

/* s2_proto 0x4ee9b0: new; back one column */
void StepOut(OrdersMenuItem* item)
{
	OrdersMenuItem* parent = item->m_parent;
	parent->HideChildren();
	parent->m_2d.On();
	item->m_left.SetColor(128.0f, 128.0f, 128.0f);
	item->m_right.SetColor(128.0f, 128.0f, 128.0f);

	theOrdersMenu.m_path.pop_back();
	u32 depth = theOrdersMenu.m_path.size() - 1;
	g_ColumnAnims[depth + 1].m_direction = -1.0f;
	g_ColumnAnims[depth].m_direction = 1.0f;

	if (!theNetwork.m_bNetwork)
		theReco.StartListening();
}

/* s2_proto 0x4eeac0: new; the item's children in the next column, the first that can be chosen lit; 1 when it has none. The first
 * argument is not used. The number put on the path is the last child's, and HighlightNext goes on from there */
bool StepIn(CZSealBody*, OrdersMenuItem* item)
{
	bool result = true;

	if (item != NULL && item->size() != 0)
	{
		theOrdersMenu.m_path.push_back(item->size() - 1);
		int depth = theOrdersMenu.m_path.size() - 1;
		g_ColumnAnims[depth].m_progress = 0.0f;
		g_ColumnAnims[depth].m_direction = 1.0f;

		if (depth - 1 >= 0)
			g_ColumnAnims[depth - 1].m_direction = -1.0f;

		theOrdersMenu.HighlightNext();
		item->m_description.Off();
		u32 count = item->size();

		for (u32 i = 0; i < count; i++)
			(*item)[i]->m_2d.On();

		theOrdersMenu.m_sounds.Play(OrdersMenuSounds::SOUND_SELECT);
		result = false;
	}

	if (!theNetwork.m_bNetwork)
		theReco.StartListening();

	return result;
}

/* s2_proto 0x4eec20: new */
void ClearCurrentItem()
{
	g_pCurrentItem = NULL;
}

/* s2_proto 0x4eec30: new */
void SetCurrentItem(OrdersMenuItem* item)
{
	g_pCurrentItem = item;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x552840: new; __sinit_ordersmenu_actions.cpp, compiler-generated: MultiplayerMsgStrings with 0x400 bytes */
/* s2_proto 0x548510: new; the string "MUS_ALG_MOOD_6" */
/* s2_proto 0x548520: new; the string "COMPLIMENT" */
/* s2_proto 0x548530: new; the string "VOTE ALL RETAIN" */
/* s2_proto 0x548540: new; the string "VOTE ALL REMOVE" */
/* s2_proto 0x548550: new; the string "VOTE RETAIN" */
/* s2_proto 0x548560: new; the string "VOTE REMOVE" */
/* s2_proto 0x548570: new; the string "MUTE ON" */
/* s2_proto 0x548578: new; the string "MUTE OFF" */
/* s2_proto 0x548588: new; the string "RADIO OFF" */
/* s2_proto 0x548598: new; the string "RADIO ON" */
/* s2_proto 0x5485a8: new; the string "<NONE>" */
/* s2_proto 0x5485b0: new; jump table of ActTestMessage */
/* s2_proto 0x606ab0: new; the register record of the destructor of MultiplayerMsgStrings */
/* s2_proto 0x606b54: new; inside the columns at 0x606b50: the second word of column 0 */
/* s2_proto 0x606b58: new; inside the columns at 0x606b50: column 1 */
/* s2_proto 0x6073e8: new; inside theOrdersMenu: m_path, its size */
/* s2_proto 0x607a48: new; inside theOrdersMenu: m_sounds */
