/* SOCOM 2's lobby_lan.cpp (the file's name: the user's decision): games on the local network. A room of the lobby
 * that no server knows holds them; the machines tell each other of their games with the server's record of a game */
#include <stdio.h>
#include <string.h>

#include "gamez/zFTS/zfts.h"

#include "lobby_local.h"

/* s2_proto 0x559d94: new; LanSetGameValves and the menus' six functions below get its address: an object with the one member, whose class has no name */
BriefingRoom* LanRoom;

/* s2_proto 0x5e9470: new; this machine's game (LanCreateGame), or the one it joined. guess: the name */
static LanGameInfo LanGame;

/* the UDP port of a game that this machine makes */
#define LAN_GAME_PORT 10075

/* the server of the game to join: a machine of the local network */
static void SetLanConnection(const char* address, int port)
{
	gGameNetConnectionInfo.WorldID = 1;
	gGameNetConnectionInfo.Type = 2;
	gGameNetConnectionInfo.AddressList.AddressList[0].AddressType = 1;
	memcpy(gGameNetConnectionInfo.AddressList.AddressList[0].Address, address, sizeof(gGameNetConnectionInfo.AddressList.AddressList[0].Address));
	gGameNetConnectionInfo.AddressList.AddressList[0].Port = port;
	LogNetAddressList(&gGameNetConnectionInfo);
}

/* s2_proto 0x451850: new; whether a listed game wants a password of its players */
bool LanGameHasPassword(const char* name)
{
#ifdef SOCOM_PORT
	if (LanRoom == NULL) /* port: not tested in the ELF, which can read address 0 */
		return false;
#endif

	RoomGame* game = LanRoom->FindGame(name);
	return game != NULL && (game->m_info.WorldSecurityLevel & 1) != 0;
}

/* s2_proto 0x4518a0: new; this machine's game for whoever asks: the clients, the map, the status and the rules brought up to date, then all of it copied */
void LanSetGameValves(LanGameInfo* info)
{
	LanGame.PlayerCount = (unsigned short)theNetwork.zNetGetValidGameClientCount();
	LanGame.GameLevel = LobbyGameLevel();
	LanGame.WorldStatus = LobbyGameStatus();
	EncodeGameStats((GameStats*)LanGame.GameStats);
	*info = LanGame;
}

/* s2_proto 0x451ad0: new; a listed game joined: its rules into the valves, its machine as the server; false when it has no maps. ELF quirk kept: true also without such a game */
bool LanJoinGame(const char* name)
{
#ifdef SOCOM_PORT
	if (LanRoom == NULL) /* port: as in LanGameHasPassword */
		return true;
#endif

	LANGame* game = (LANGame*)LanRoom->FindGame(name);
	if (game == NULL)
		return true;

	LobbySetValve(CValve::Create("MaxPlayersValve", VALVE_TYPE::VTYPE_PERM), game->m_info.MaxPlayers);
	LobbySetValve(CValve::Create("MaxSpectatorsValve", VALVE_TYPE::VTYPE_PERM), game->m_stats.m_max_spectators);
	LobbySetValve(CValve::Create("mp_friendly_fire", VALVE_TYPE::VTYPE_PERM), game->IsFriendlyFire());
	LobbySetValve(CValve::Create("mp_allow_respawn", VALVE_TYPE::VTYPE_PERM), game->IsRespawnAllowed());
	LobbySetValve(CValve::Create("EQlimit", VALVE_TYPE::VTYPE_PERM), game->m_stats.m_equipment);
	LobbySetValve(CValve::Create("mp_max_rounds", VALVE_TYPE::VTYPE_PERM), game->m_stats.m_rounds);
	/* ELF quirk kept: the minutes, where CZOnlineLobby::JoinGame and the valve's readers have seconds */
	LobbySetValve(CValve::Create("mp_max_round_time", VALVE_TYPE::VTYPE_PERM), game->m_stats.m_minutes);

	if (theLobby.IsJoiningAsSpectator() && game->m_stats.m_max_spectators == 0)
		return true;

	SetLanConnection(game->m_address, game->m_port);
	LanGame = game->m_info;

	if ((game->m_info.WorldSecurityLevel & 1) == 0)
		*theUIVarManager.Add("PlayerGamePassword", NULL, UIVL_PERMANENT) = "";
	if ((game->m_info.WorldSecurityLevel & 4) == 0)
		*theUIVarManager.Add("SpectatorGamePassword", NULL, UIVL_PERMANENT) = "";
	LogGameStats((const char*)&game->m_stats);

	theLobby.SetMissionSequence(0, (unsigned char*)game->GetMissionSequence());
	theLobby.ResetMissionSequence();
	if (!SetSequenceDatabase())
		return false;

	if (theLobby.m_uiv_GameNameVar != NULL && name != NULL)
		*theLobby.m_uiv_GameNameVar = name;
	return true;
}

/* s2_proto 0x452040: new; a game made on this machine: the passwords, this machine as the server, the record for whoever asks */
bool LanCreateGame()
{
	const char* playerPassword = "";
	const char* spectatorPassword = "";
	const char* name = "testgame";
	unsigned short players = 8;

	CValve* password = CValve::GetByName("PasswordValve");
	CValve* maxSpectators = CValve::GetByName("MaxSpectatorsValve");
	CValve* maxPlayers = CValve::GetByName("MaxPlayersValve");
	CValve::GetByName("CreateClanAffiliation"); /* ELF: looked up and not used */

	if (LobbyVarString(theLobby.m_uiv_GameNameVar) != NULL)
		name = LobbyVarString(theLobby.m_uiv_GameNameVar);

	CUIVariable* var = theUIVarManager.Add("PlayerGamePassword", NULL, UIVL_PERMANENT);
	if (password == NULL || password->m_value == 0)
		*var = "";
	else if (LobbyVarString(var) != NULL)
		playerPassword = LobbyVarString(var);

	if (maxPlayers != NULL)
		players = maxPlayers->m_value;

	var = theUIVarManager.Add("SpectatorGamePassword", NULL, UIVL_PERMANENT);
	if (maxSpectators == NULL || maxSpectators->m_value == 0)
	{
		*var = "";
	}
	else
	{
		players = players + maxSpectators->m_value;
		if (LobbyVarString(var) != NULL)
			spectatorPassword = LobbyVarString(var);
	}

	char address[16];
	address[0] = '\0'; /* port: unset in the ELF, also when the library does not know it */
	NetGetMyIpAddress(address);
	SetLanConnection(address, LAN_GAME_PORT);

	memset(&LanGame, 0, sizeof(LanGame));
	LanGame.PlayerCount = 1;
	LanGame.MinPlayers = 2;
	LanGame.MaxPlayers = players;
	LanGame.GameLevel = LobbyGameLevel();
	LanGame.RulesSet = GetGameRulesSet();
	LanGame.WorldSecurityLevel = *playerPassword != '\0' ? 1 : 0;
	if (*spectatorPassword != '\0')
		LanGame.WorldSecurityLevel |= 4;
	LanGame.WorldStatus = LobbyGameStatus();
	LanGame.GameHostType = 2;
	memcpy(LanGame.GameName, name, sizeof(LanGame.GameName)); /* 64 bytes whatever the name's length */
	EncodeGameStats((GameStats*)LanGame.GameStats);
	LogGameStats(LanGame.GameStats);
	return true;
}

/* s2_proto 0x452480: new; a machine of the local network is there: asked for its game */
static void LanQueryAddress(char* text, int port)
{
	unsigned char address[4];

	if (NetIpStringToBinary(address, text) == 0)
		theNetwork.zNetSendLanQuery(address, port);
}

/* s2_proto 0x4523b0: new; the games that did not answer the last time dropped, the others shown; then everybody is asked again. All pass the filters */
bool LanRefreshGameList(C2D*)
{
#ifdef SOCOM_PORT
	if (LanRoom == NULL) /* port: as in LanGameHasPassword */
		return true;
#endif

	LanRoom->DeleteTransientGames();
	LanRoom->DeleteStaleGames();
	UpdateGameListDisplay(LanRoom);

	for (std::vector<RoomGame*>::iterator it = LanRoom->m_games.begin(); it != LanRoom->m_games.end(); ++it)
		(*it)->m_stale = true;

	GlobalSpeedFilter = 65000;
	GlobalPasswordFilter = 2;
	GlobalFireFilter = 2;
	GlobalLockedFilter = 2;
	GlobalMapFilter = 0;
	GlobalPlayerFilter = 0;
	NetRequestServersOnSubnet(LanQueryAddress);
	return true;
}

/* s2_proto 0x4524d0: new; the LAN menus closed */
bool LanCloseGameList()
{
	theLobby.ReleaseUIResources();
	delete LanRoom;
	LanRoom = NULL;
	return true;
}

/* s2_proto 0x4525d0: new; a machine's answer: its game listed, or the listed one brought up to date */
static void cbLanGameList(void* data)
{
	const LanGameInfo* info = (const LanGameInfo*)data;
	BriefingRoom* room = LanRoom;

	if (room == NULL)
		return;

	char address[24];
	address[0] = '\0'; /* port: unset in the ELF */
	NetIpBinaryToString(address, (const unsigned char*)&info->MediusWorldID);
	int port = info->GenericField1;

	LANGame* game = (LANGame*)room->FindGame(info->GameName);
	if (game == NULL)
	{
		game = new LANGame(address, port);
		room->m_games.push_back(game);
	}
	else
	{
		memcpy(game->m_address, address, sizeof(game->m_address));
		game->m_port = port;
	}

	game->m_stale = false;
	LogMediusResponse(info, 0x81);
	game->Take(info); /* in line in the ELF */
	UpdateGameListDisplay(room);
}

/* s2_proto 0x452510: new; the LAN menus opened: the lobby's variables, the two messages and an empty room */
bool LanOpenGameList()
{
	theLobby.RegisterUIVariables();
	theNetwork.zNetRegisterLanMessages(cbLanGameList);
	LanRoom = new BriefingRoom(); /* ELF quirk kept: a room that is still there is lost */
	return true;
}

/* s2_proto 0x452710: new; whether the player came through the LAN menus: the valve ComeFromLan, looked up until it is there */
bool ComeFromLan()
{
	static CValve* valve; /* 0x559d98 (s2) */

	if (valve == NULL)
		valve = CValve::GetByName("ComeFromLan");

	return valve != NULL && valve->m_value != 0;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x5358f0: new; the string "mp_locked_game" */
/* s2_proto 0x535900: new; the string "MaxPlayersValve" */
/* s2_proto 0x535910: new; the string "MaxSpectatorsValve" */
/* s2_proto 0x535930: new; the string "mp_friendly_fire" */
/* s2_proto 0x535950: new; the string "mp_allow_respawn" */
/* s2_proto 0x535968: new; the string "EQlimit" */
/* s2_proto 0x535970: new; the string "mp_max_rounds" */
/* s2_proto 0x535980: new; the string "mp_max_round_time" */
/* s2_proto 0x5359a0: new; the string "PlayerGamePassword" */
/* s2_proto 0x5359b8: new; the string "" */
/* s2_proto 0x5359c0: new; the string "SpectatorGamePassword" */
/* s2_proto 0x5359d8: new; the string "mp%d" */
/* s2_proto 0x5359e0: new; the string "%s%d" */
/* s2_proto 0x5359e8: new; the string "testgame" */
/* s2_proto 0x5359f8: new; the string "PasswordValve" */
/* s2_proto 0x535a10: new; the string "CreateClanAffiliation" */
/* s2_proto 0x535a28: new; the string "ComeFromLan" */
/* s2_proto 0x559d98: new; ComeFromLan's valve */
/* s2_proto 0x5e9488: new; LanGame's StatusCode */
/* s2_proto 0x5e948c: new; LanGame's MediusWorldID */
/* s2_proto 0x5e9490: new; LanGame's PlayerCount */
/* s2_proto 0x5e9492: new; LanGame's MinPlayers */
/* s2_proto 0x5e9494: new; LanGame's MaxPlayers */
/* s2_proto 0x5e9498: new; LanGame's GameLevel */
/* s2_proto 0x5e949c: new; LanGame's PlayerSkillLevel */
/* s2_proto 0x5e94a0: new; LanGame's RulesSet */
/* s2_proto 0x5e94a4: new; LanGame's GenericField1 */
/* s2_proto 0x5e94a8: new; LanGame's GenericField2 */
/* s2_proto 0x5e94ac: new; LanGame's GenericField3 */
/* s2_proto 0x5e94b0: new; LanGame's WorldSecurityLevel */
/* s2_proto 0x5e94b4: new; LanGame's WorldStatus */
/* s2_proto 0x5e94b8: new; LanGame's GameHostType */
/* s2_proto 0x5e94bc: new; LanGame's GameName */
/* s2_proto 0x5e94fc: new; LanGame's GameStats */
/* s2_proto 0x5e95fc: new; LanGame's EndOfList */
