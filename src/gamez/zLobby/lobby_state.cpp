/* SOCOM 2's lobby_state.cpp (the file's name: the user's decision): what the lobby does in each of its states, and
 * what the menus show of a player. The state's handlers stand in gamez/zNetwork/zNetMedius.cpp */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gamez/zReader/zrdr_local.h"
#include "gamez/zVideo/zvid.h"

#include "lobby_local.h"

unsigned char AcctLoggedIn;
int UniversalGamePerformanceMetric;
int next_report_time;

/* s2_proto 0x559d48: new; the local time when LobbyActiveStateHandler sends the player's statistics again. guess: the name, after next_report_time */
int next_account_stats_time;

/* s2_proto 0x5e90b0: new; the server's key for the account; read by nothing */
unsigned char AccountPubKey[64];

/* s2_proto 0x559d54: new; zVid.runTime from which on the room's players may be asked for again. guess: the name */
static f32 next_player_list_time;

bool PlayerListRequestPending;

/* the handlers (zNetMedius.cpp) */
void ConnectSuccessStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void ConnectErrorStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void SessionBeginStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void AccountRegistrationStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void RegistrationFailureStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void AccountLoginStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void LoginFailureStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void LobbyActiveStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void CreateNewGameStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void CreateFailureStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void JoinGameStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void LobbyServerConnectStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void LobbyReadyToConnectStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void EndSessionStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void JoinRoomStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);
void CreateRoomStateHandler(CZOnlineLobby::LOBBY_STATE_FLAG flag);

/* a state's handler registered: the old one is told first, then the new one (port: no symbol - in line sixteen times) */
static void LobbySetStateHandler(CZOnlineLobby* lobby, CZOnlineLobby::LOBBY_STATE state, CZOnlineLobby::StateHandler handler)
{
	lobby->CallStateHandler(state, CZOnlineLobby::UNREGISTER);
	lobby->m_state_handler[state] = handler;
	lobby->CallStateHandler(state, CZOnlineLobby::REGISTER);
}

/* s2_proto 0x43cfa0: new; every state's handler registered; was in line in Open */
void CZOnlineLobby::RegisterStateHandlers()
{
	LobbySetStateHandler(this, CONNECT_SUCCESS, ConnectSuccessStateHandler);
	LobbySetStateHandler(this, CONNECT_ERROR, ConnectErrorStateHandler);
	LobbySetStateHandler(this, SESSION_BEGIN, SessionBeginStateHandler);
	LobbySetStateHandler(this, ACCOUNT_REGISTRATION, AccountRegistrationStateHandler);
	LobbySetStateHandler(this, REGISTRATION_FAILURE, RegistrationFailureStateHandler);
	LobbySetStateHandler(this, ACCOUNT_LOGIN, AccountLoginStateHandler);
	LobbySetStateHandler(this, LOGIN_FAILURE, LoginFailureStateHandler);
	LobbySetStateHandler(this, LOBBY_ACTIVE, LobbyActiveStateHandler);
	LobbySetStateHandler(this, CREATE_NEW_GAME, CreateNewGameStateHandler);
	LobbySetStateHandler(this, CREATE_FAILURE, CreateFailureStateHandler);
	LobbySetStateHandler(this, JOIN_GAME, JoinGameStateHandler);
	LobbySetStateHandler(this, LOBBY_SERVER_CONNECT, LobbyServerConnectStateHandler);
	LobbySetStateHandler(this, READY_TO_CONNECT, LobbyReadyToConnectStateHandler);
	LobbySetStateHandler(this, END_SESSION, EndSessionStateHandler);
	LobbySetStateHandler(this, JOIN_ROOM, JoinRoomStateHandler);
	LobbySetStateHandler(this, CREATE_ROOM, CreateRoomStateHandler);
}

/* s2_proto 0x43f5c0: new; a state for Tick to enter; was in line */
void CZOnlineLobby::PushState(LOBBY_STATE state)
{
	m_state_change_fifo.push(state);
}

/* s2_proto 0x43f190: new; the rules this player's game has, as the server keeps them: 2 respawn, 1 friendly fire */
int GetGameRulesSet()
{
	int rules = 0;
	CValve* respawn = CValve::GetByName("mp_allow_respawn");
	CValve* friendlyFire = CValve::Create("mp_friendly_fire", VALVE_TYPE::VTYPE_PERM);

#ifdef SOCOM_PORT
	if (respawn == NULL) /* port: not tested in the ELF, which can read address 0 */
		return friendlyFire->m_value != 0 ? 1 : 0;
#endif
	if (respawn->m_value != 0)
		rules = 2;
	if (friendlyFire->m_value != 0)
		rules |= 1;
	return rules;
}

/* one line of a player's page: a name and its value */
static void AddInfoRow(CRdrEditor& editor, const char* name, const char* value)
{
	editor.push(NULL);
	editor.addstringnode(name);
	editor.addstringnode(value);
	editor.pop();
}

static void AddInfoRow(CRdrEditor& editor, const char* name, int value, const char* format = "%d")
{
	char text[128];
	sprintf(text, format, value);
	AddInfoRow(editor, name, text);
}

/* what a player does, as the lists show it; NULL for a state that has no text */
static const char* OnlineStateText(const MediusPlayerOnlineState& state)
{
	switch (state.ConnectStatus)
	{
	case 3: return state.GameName;
	case 2: return "In Lobby";
	case 1: return "Logging In";
	case 0: return "Disconnecting";
	default: return NULL;
	}
}

void AddOnlineState(CRdrEditor& editor, const MediusPlayerOnlineState& state)
{
	const char* text = OnlineStateText(state);
	if (text != NULL)
		editor.addstringnode(text);
}

/* s2_proto 0x43f7c0: new; a player's page: three variables (his place, clan and whereabouts; his text; his counts). Where he is stands in the list he was chosen from, which the request named */
static void cbGetPlayerInfo(int, int, int, MediusPlayerInfoResponse* response)
{
	CUIVariable* page = theUIVarManager.Add("PLAYER_INFO_VAR1", NULL, UIVL_TEMPORARY);
	CUIVariable* counts = theUIVarManager.Add("PLAYER_INFO_VAR2", NULL, UIVL_TEMPORARY);
	CUIVariable* description = theUIVarManager.Add("PLAYER_INFO_DESCRIPTION", NULL, UIVL_TEMPORARY);

	if (response->StatusCode != 0)
	{
		*page = "Could not retrieve player information.";
		*counts = " ";
		*description = " ";
		return;
	}

	MediusPlayerOnlineState state;
	bool showOffline = true; /* the ladder does not know who is there */
	memset(&state, 0, sizeof(state));
	if (strcmp(response->MessageID, "LADDER") == 0)
	{
		showOffline = false;
	}
	else if (strcmp(response->MessageID, "CLAN") == 0)
	{
		ClanMemberItem* member = ClanMemberVec.Find(response->AccountName);
		if (member != NULL)
			state = member->OnlineState;
	}
	else if (strcmp(response->MessageID, "FRIEND") == 0)
	{
		MediusBuddyListResponse* buddy = BuddyVec.Find(response->AccountName);
		if (buddy != NULL)
			state = buddy->OnlineState;
	}
	else
	{
		BriefingRoom* room = LobbyRoom();
		MediusLobbyWorldPlayerList_ExtraInfoResponse* player = room != NULL ? room->FindPlayer(response->AccountName) : NULL;
		if (player != NULL)
			state = player->OnlineState;
	}

	PlayerStats stats;
	DecodeAccountStats(&stats, response->Stats);
	LogPlayerStats(&stats);
	*theUIVarManager.Add("PLAYER_INFO_NAME_VAR", NULL, UIVL_TEMPORARY) = response->AccountName;

	CRdrEditor pageEditor;
	CRdrEditor countsEditor;
	CRdrEditor descriptionEditor;
	char text[128];

	pageEditor.push(NULL);
	AddInfoRow(pageEditor, " ", " ");
	pageEditor.push(NULL);
	pageEditor.addstringnode(" ");
	pageEditor.addstringnode(" ");
	pageEditor.addintnode(theLobby.GetLadderRank(stats.m_rating)); /* ELF quirk kept: the score, where a place is asked for */
	pageEditor.pop();
	AddInfoRow(pageEditor, " ", " ");
	if (stats.m_clan_description[0] != '\0')
		sprintf(text, "[%s] %s %s", stats.m_clan_description, stats.m_clan_name, stats.m_clan_leader ? "(Leader)" : "");
	else
		sprintf(text, "%s %s", stats.m_clan_name, stats.m_clan_leader ? "(Leader)" : "");
	AddInfoRow(pageEditor, text, " ");
	AddInfoRow(pageEditor, "LADDER POSITION:", stats.m_ladder_rank);
	AddInfoRow(pageEditor, "SCORE:", stats.m_rating);
	AddInfoRow(pageEditor, "TOTAL # OF GAMES:", stats.m_counts[11]);
	AddInfoRow(pageEditor, "ROUNDS WON:", stats.m_rounds_won);
	AddInfoRow(pageEditor, "ROUNDS LOST:", stats.m_rounds_lost);
	AddInfoRow(pageEditor, " ", " ");
	AddInfoRow(pageEditor, " ", " ");
	AddInfoRow(pageEditor, " ", " ");
	AddInfoRow(pageEditor, "HOMETOWN:", stats.m_town);
	if (state.ConnectStatus != 0)
	{
		AddInfoRow(pageEditor, "ONLINE:", stats.m_minutes, "%d min.");
		AddInfoRow(pageEditor, "BRIEFING ROOM:", state.LobbyName);
		AddInfoRow(pageEditor, "GAME:", OnlineStateText(state) != NULL ? OnlineStateText(state) : " ");
	}
	else if (showOffline)
	{
		AddInfoRow(pageEditor, "NOT CURRENTLY LOGGED IN\n", " ");
	}
	pageEditor.pop();
	page->Set(&pageEditor);

	descriptionEditor.push(NULL);
	AddInfoRow(descriptionEditor, "DESCRIPTION:\n", stats.m_description);
	descriptionEditor.pop();
	description->Set(&descriptionEditor);

	int seconds = stats.m_counts[10];
	countsEditor.push(NULL);
	AddInfoRow(countsEditor, "KILLS:", stats.m_counts[0]);
	AddInfoRow(countsEditor, "DEATHS:", stats.m_counts[1]);
	AddInfoRow(countsEditor, "SUICIDES:", stats.m_counts[2]);
	AddInfoRow(countsEditor, "BOMBS PLANTED:", stats.m_counts[3]);
	AddInfoRow(countsEditor, "BOMBS DEFUSED:", stats.m_counts[4]);
	AddInfoRow(countsEditor, "HOSTAGES RESCUED:", stats.m_counts[5]);
	AddInfoRow(countsEditor, "VIPs RESCUED:", stats.m_counts[6]);
	AddInfoRow(countsEditor, "VIPs KILLED:", stats.m_counts[7]);
	AddInfoRow(countsEditor, "BONUS OBJECTIVES:", stats.m_counts[8]);
	AddInfoRow(countsEditor, "HIT PERCENTAGE:", stats.m_counts[9], "%d %%");
	AddInfoRow(countsEditor, "HEAD SHOTS:", stats.m_head_shots);
	AddInfoRow(countsEditor, " ", " ");
	sprintf(text, "%d : %.2d", seconds / 3600, seconds % 3600 / 60);
	AddInfoRow(countsEditor, "TOTAL PLAYING TIME:", text);
	countsEditor.pop();
	counts->Set(&countsEditor);
}

/* s2_proto 0x43f5f0: new; a player's page asked for by his account id (as text); list: whence he was chosen (0 the room, 1 the clan, 2 the friends, 3 the ladder), which the answer brings back */
void CZOnlineLobby::GetPlayerInfo(const char* account, int list)
{
	*theUIVarManager.Add("PLAYER_INFO_VAR1", NULL, UIVL_TEMPORARY) = "Retrieving Player Info";
	*theUIVarManager.Add("PLAYER_INFO_VAR2", NULL, UIVL_TEMPORARY) = " ";
	*theUIVarManager.Add("PLAYER_INFO_DESCRIPTION", NULL, UIVL_TEMPORARY) = " ";

	MediusPlayerInfoRequest request;
	LobbyRequest(request);
	request.AccountID = atoi(account);
	if (list == 3)
		strncpy(request.MessageID, "LADDER", sizeof(request.MessageID));
	else if (list == 2)
		strncpy(request.MessageID, "FRIEND", sizeof(request.MessageID));
	else if (list == 1)
		strncpy(request.MessageID, "CLAN", sizeof(request.MessageID));
	else
		strncpy(request.MessageID, "BRIEFING", sizeof(request.MessageID));
	MediusGetPlayerInfo(&request, cbGetPlayerInfo); /* the result is not looked at: the text above stays then */
}

/* s2_proto 0x440560: new; the players of the current room asked for, at most every two seconds and never while an answer is due; was in line in RefreshRoomPlayerList */
void GetRoomPlayerList()
{
	if (PlayerListRequestPending || next_player_list_time > zVid.runTime)
		return;

	next_player_list_time = zVid.runTime + 2.0f;
	BriefingRoom* room = LobbyRoom();
	if (room == NULL)
		return;

	PlayerListRequestPending = true; /* ELF quirk kept: it stays so when the request is refused */
	room->m_players.clear();

	CUIVariable* list = theLobby.m_uiv_RoomPlayerList;
	if (list->type != ZRDR_ARRAY || list->length == 0)
	{
		CRdrEditor editor;
		editor.push(NULL);
		editor.addstringnode("Retrieving player list from server...");
		editor.pop();
		list->Set(&editor);
	}

	MediusLobbyWorldPlayerList_ExtraInfoRequest request;
	memset(&request, 0, sizeof(request));
	request.MediusWorldID = LobbyWorldID;
	CheckMediusRequestResult(MediusGetLobbyPlayers_ExtraInfo(&request, cbRoomPlayerList));
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x533f40: new; the string "CreateRoom" */
/* s2_proto 0x533fa0: new; the string "FindRoomByName" */
/* s2_proto 0x534000: new; the string "SpectatorGamePassword" */
/* s2_proto 0x534020: new; the string "PlayerGamePassword" */
/* s2_proto 0x534038: new; the string "JoinGame" */
/* s2_proto 0x534050: new; the string "MP_BANNED_FROM_GAME" */
/* s2_proto 0x534070: new; the string "MP_MEDIUS_JOIN_GAME_FAILURE" */
/* s2_proto 0x534090: new; the string "testgame" */
/* s2_proto 0x5340a0: new; the string "" */
/* s2_proto 0x5340a8: new; the string "PasswordValve" */
/* s2_proto 0x5340c0: new; the string "MaxSpectatorsValve" */
/* s2_proto 0x5340e0: new; the string "MaxPlayersValve" */
/* s2_proto 0x5340f0: new; the string "CreateClanAffiliation" */
/* s2_proto 0x534108: new; the string "CreateGame" */
/* s2_proto 0x534130: new; the string "MP_GAME_NAME_EXISTS" */
/* s2_proto 0x534148: new; the string "FindGameByName" */
/* s2_proto 0x534158: new; the string "JoinRoom" */
/* s2_proto 0x5341b0: new; the string "MP_MEDIUS_ERROR" */
/* s2_proto 0x5341c0: new; the string "Unable to connect to server." (0x472090 (release)). "MP_BANNED_FROM_GAME", "MP_INVALID_PASSWORD" and "MP_PLAYER_LOGGED_IN", 0x472040, 0x4720e0 and 0x472100 (release), are elsewhere now */
/* s2_proto 0x5341e0: new; the string "SessionEnd" */
/* s2_proto 0x534200: new; the string "MP_SUCCESS" */
/* s2_proto 0x534210: new; the string "MP_FILTER_FAILURE" */
/* s2_proto 0x534230: new; the string "AccountRegistration" */
/* s2_proto 0x534250: new; the string "AccountLoginAfterRegister" */
/* s2_proto 0x534270: new; the string "AccountLogin" */
/* s2_proto 0x534280: new; the string "MP_INVALID_PASSWORD" */
/* s2_proto 0x5342a0: new; the string "MP_PLAYER_LOGGED_IN" */
/* s2_proto 0x5342f0: new; the string "mp_allow_respawn" */
/* s2_proto 0x534310: new; the string "mp_friendly_fire" */
/* s2_proto 0x534340: new; the string "SetGameListFilter" */
/* s2_proto 0x534360: new; the string "PLAYER_INFO_VAR1" */
/* s2_proto 0x534380: new; the string "Retrieving Player Info" */
/* s2_proto 0x5343a0: new; the string "PLAYER_INFO_VAR2" */
/* s2_proto 0x5343b8: new; the string " " */
/* s2_proto 0x5343c0: new; the string "PLAYER_INFO_DESCRIPTION" */
/* s2_proto 0x5343d8: new; the string "BRIEFING" */
/* s2_proto 0x5343e8: new; the string "CLAN" */
/* s2_proto 0x5343f0: new; the string "FRIEND" */
/* s2_proto 0x5343f8: new; the string "LADDER" */
/* s2_proto 0x534400: new; the string "PLAYER_INFO_NAME_VAR" */
/* s2_proto 0x534418: new; the string "[%s] %s %s" */
/* s2_proto 0x534428: new; the string "(Leader)" */
/* s2_proto 0x534438: new; the string "" */
/* s2_proto 0x534440: new; the string "%s %s" */
/* s2_proto 0x534448: new; the string "%d" */
/* s2_proto 0x534450: new; the string "LADDER POSITION:" */
/* s2_proto 0x534468: new; the string "SCORE:" */
/* s2_proto 0x534470: new; the string "TOTAL # OF GAMES:" */
/* s2_proto 0x534488: new; the string "ROUNDS WON:" */
/* s2_proto 0x534498: new; the string "ROUNDS LOST:" */
/* s2_proto 0x5344a8: new; the string "%s" */
/* s2_proto 0x5344b0: new; the string "HOMETOWN:" */
/* s2_proto 0x5344c0: new; the string "%d min." */
/* s2_proto 0x5344c8: new; the string "ONLINE:" */
/* s2_proto 0x5344d0: new; the string "BRIEFING ROOM:" */
/* s2_proto 0x5344e0: new; the string "GAME:" */
/* s2_proto 0x5344e8: new; the string "Disconnecting" */
/* s2_proto 0x5344f8: new; the string "Logging In" */
/* s2_proto 0x534508: new; the string "In Lobby" */
/* s2_proto 0x534520: new; the string "NOT CURRENTLY LOGGED IN\n" */
/* s2_proto 0x534540: new; the string "DESCRIPTION:\n" */
/* s2_proto 0x534550: new; the string "KILLS:" */
/* s2_proto 0x534558: new; the string "DEATHS:" */
/* s2_proto 0x534560: new; the string "SUICIDES:" */
/* s2_proto 0x534570: new; the string "BOMBS PLANTED:" */
/* s2_proto 0x534580: new; the string "BOMBS DEFUSED:" */
/* s2_proto 0x534590: new; the string "HOSTAGES RESCUED:" */
/* s2_proto 0x5345a8: new; the string "VIPs RESCUED:" */
/* s2_proto 0x5345b8: new; the string "VIPs KILLED:" */
/* s2_proto 0x5345d0: new; the string "BONUS OBJECTIVES:" */
/* s2_proto 0x5345e8: new; the string "%d %%" */
/* s2_proto 0x5345f0: new; the string "HIT PERCENTAGE:" */
/* s2_proto 0x534600: new; the string "HEAD SHOTS:" */
/* s2_proto 0x534610: new; the string "%d : %.2d" */
/* s2_proto 0x534620: new; the string "TOTAL PLAYING TIME:" */
/* s2_proto 0x534640: new; the string "Could not retrieve player information." */
/* s2_proto 0x534670: new; the string "Retrieving player list from server..." */
/* s2_proto 0x5346a0: new; the string "vector::insert length error\n" */
/* s2_proto 0x5346c0: new; the string "Memory allocation failure" */
/* s2_proto 0x558b3c: new; std::sort's running number for its pivot */
/* s2_proto 0x559cd0: new; UniversalGamePerformanceMetric (SOCOM 1: 0x48e5f0, zNetMedius.cpp) */
/* s2_proto 0x559cd4: new; AcctLoggedIn (SOCOM 1: 0x48e5c4, zNetMedius.cpp) */
/* s2_proto 0x559d3c: new; ServerConnectTime (0x48e674 (release)), defined in gamez/zNetwork/zNetMedius.cpp */
/* s2_proto 0x559d4c: new; JoinRoomTime (0x48e68c (release)), defined in gamez/zNetwork/zNetMedius.cpp */
/* s2_proto 0x559d50: new; PlayerListRequestPending (SOCOM 1: zNetMedius.cpp) */
/* s2_proto 0x5e89a8: new; StoredPlayerStats' bits of the team and joined */
/* s2_proto 0x5e8cf8: new; theLobby.m_uiv_RoomPlayerList */
/* s2_proto 0x5e8d00: new; theLobby.m_uiv_LobbyWorldNameVar */
/* s2_proto 0x5e8d04: new; theLobby.m_uiv_GameNameVar */
