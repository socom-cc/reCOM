/* SOCOM 2's lobby_game.cpp (the file's name: the user's decision): a game's rules, and what the menus ask of the
 * games in the current room. The functions that SOCOM 1 had stand in gamez/zNetwork/zNetMedius.cpp */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gamez/zFTS/zfts.h"

#include "lobby_local.h"

char* SetDatabase(const char* db); /* zanim_menu.cpp */

BriefingRoom RandomGameVec;
int JoinedGamePlayerCount;

/* s2_proto 0x446bf0: new; this game's rules from the valves and the lobby's maps, as they go to the server (40 of 256 bytes) */
void EncodeGameStats(GameStats* out)
{
	out->m_version = 'D';
	out->m_rounds = (u8)LobbyValve("mp_max_rounds");
	out->m_minutes = (u8)(LobbyValve("mp_max_round_time") / 60);
	out->m_spectators = 0; /* the ELF has CZPersonaState::m_NumSpec (0x5593e8 (s2)) here: zFTS's, which our source has not got yet */
	out->m_max_spectators = (u8)LobbyValve("MaxSpectatorsValve");
	out->m_equipment = (u8)LobbyValve("EQlimit");
	out->m_sort_order = (u8)LobbyValve("mp_game_sort_order");
	out->m_rank_restrictions = (u8)LobbyValve("mp_rank_restrictions");

	for (int i = 0; i < 32; i++)
		out->m_missions[i] = theLobby.m_MissionSequence[i];
}

/* a step from one version of the rules to the next: a value more behind the first ones, which is 0 */
static void NextGameStats(GameStats* to, const char* from, char version, int values)
{
	char* out = (char*)to;

	out[0] = version;
	memcpy(out + 1, from + 1, values);
	out[values + 1] = 0;
	memcpy(out + values + 2, from + values + 1, 32);
}

/* s2_proto 0x446d30: new; the rules of a game of any version, brought up to this one step by step; out */
GameStats* DecodeGameStats(GameStats* out, const char* stats)
{
	GameStats next;

	switch (stats[0])
	{
	case 'D':
		if (out != NULL)
			*out = *(const GameStats*)stats; /* the ELF also tests stats, after reading it */
		return out;
	case 'A': /* 4 values, 37 bytes: no equipment limit */
		NextGameStats(&next, stats, 'B', 4);
		break;
	case 'B': /* 38 bytes: no place in the list */
		NextGameStats(&next, stats, 'C', 5);
		break;
	case 'C': /* 39 bytes: no ranks */
		NextGameStats(&next, stats, 'D', 6);
		break;
	default: /* the first version, without a letter: the number of rounds stands first; a byte (+0x2) is dropped */
		next.m_version = 'A';
		next.m_rounds = stats[0];
		next.m_minutes = stats[1];
		next.m_spectators = stats[3];
		next.m_max_spectators = stats[4];
		memcpy((char*)&next + 5, stats + 5, 32);
		break;
	}

	return DecodeGameStats(out, (const char*)&next);
}

/* the number in the name of this game's map, 0 without one */
int LobbyGameLevel()
{
	const char* database = theMission.m_database;
	return database != NULL && *database != '\0' ? atoi(database + 2) : 0;
}

/* this game as the lists show it: 3 locked, 1 its players are still in the menus, else 2 */
int LobbyGameStatus()
{
	if (LobbyValve("mp_locked_game") != 0)
		return 3;
#ifdef SOCOM_PORT
	if (theMission.m_pNetGame == NULL) /* port: not tested in the ELF, which can read address 0 */
		return 2;
#endif
	return theMission.m_pNetGame->m_mp_major_game_state == CZNetGame::MP_MAJOR_MENUS ? 1 : 2;
}

/* the lobby's current map made this game's; false when there is none (the ELF writes the 32 numbers into a line then,
 * which goes nowhere: a log that is compiled out) */
bool SetSequenceDatabase()
{
	unsigned char index;
	unsigned char missions[32];
	char database[16];

	theLobby.GetMissionSequence(&index, missions);
	if (missions[index] == 0)
		return false;

	sprintf(database, "mp%d", missions[index]);
	SetDatabase(database);
	return true;
}

/* s2_proto 0x447ab0: new; whether a game of the current room does not let this player's rank in */
bool CZOnlineLobby::GameRejectsRank(const char* name)
{
	RoomGame* game = LobbyRoomGame(name);
	return game != NULL && !game->IsRankAllowed(GetLadderRank(-1));
}

/* s2_proto 0x447b50: new; whether a game of the current room is for clans, and not for this player's */
bool CZOnlineLobby::ClanGameClosed(const char* name)
{
	RoomGame* game = LobbyRoomGame(name);
	return game != NULL && !IsClanGameOpen(game->m_info.GenericField3);
}

/* s2_proto 0x447bd0: new; whether a clan game's sides can change: not in a breach, a demolition or an extraction, which SwapSides turns round */
bool IsSwitchTeamsOK()
{
	return GetTeamGameType() != 1 && GetTeamGameType() != 2 && GetTeamGameType() != 4;
}

/* s2_proto 0x447c40: new; whether a game of the current room wants a password of who only watches */
bool CZOnlineLobby::HasSpectatorPassword(const char* name)
{
	RoomGame* game = LobbyRoomGame(name);
	return game != NULL && (game->m_info.WorldSecurityLevel & 4) != 0;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x550350: new; the unit's static initialiser: RandomGameVec (BriefingRoom's constructor in line) */
/* s2_proto 0x5336a0: new; the string "" */
/* s2_proto 0x534f00: new; the string "Retrieving messages from server..." */
/* s2_proto 0x534f30: new; the string "MediusGetAnnouncements" */
/* s2_proto 0x534f50: new; the string "No server messages." */
/* s2_proto 0x534fb0: new; the string " " */
/* s2_proto 0x534fc0: new; the string "GetPolicyRequest" */
/* s2_proto 0x534fd8: new; the string "mp_max_rounds" */
/* s2_proto 0x534ff0: new; the string "mp_max_round_time" */
/* s2_proto 0x535010: new; the string "MaxSpectatorsValve" */
/* s2_proto 0x535028: new; the string "EQlimit" */
/* s2_proto 0x535030: new; the string "mp_game_sort_order" */
/* s2_proto 0x535050: new; the string "mp_rank_restrictions" */
/* s2_proto 0x535068: new; the string "RANDOM" */
/* s2_proto 0x535070: new; the string "MaxPlayersValve" */
/* s2_proto 0x535080: new; the string "mp_friendly_fire" */
/* s2_proto 0x5350a0: new; the string "mp_allow_respawn" */
/* s2_proto 0x5350d8: new; the string "" */
/* s2_proto 0x5350e0: new; the string "SpectatorGamePassword" */
/* s2_proto 0x5350f8: new; the string "mp%d" */
/* s2_proto 0x535108: new; the string "BSEALLISTVAR" */
/* s2_proto 0x535118: new; the string "BTERRLISTVAR" */
/* s2_proto 0x535128: new; the string "BSPECLISTVAR" */
/* s2_proto 0x535138: new; the string "PasswordValve" */
/* s2_proto 0x535150: new; the string "GetRandomGame::ClearGameListFilter" */
/* s2_proto 0x535178: new; the string "GameTypeFilter" */
/* s2_proto 0x535190: new; the string "GamePlayerFilter" */
/* s2_proto 0x5351b0: new; the string "GameSpeedFilter" */
/* s2_proto 0x5351c0: new; the string "FF_FILTER" */
/* s2_proto 0x5351d0: new; the string "LockedFilter" */
/* s2_proto 0x5351e0: new; the string "GetRandomGame::GetGameList". "GetRandomInfo", 0x471b80 (release), is gone with cbGetRandomInfo */
/* s2_proto 0x535200: new; the string "MP_MEDIUS_JOIN_GAME_FAILURE" */
/* s2_proto 0x535220: new; the string "$~" (0x471bb0 (release)) */
/* s2_proto 0x535248: new; the string "mp_persistent" */
/* s2_proto 0x535260: new; the string "BanSelfFromGame" */
/* s2_proto 0x559cf8: new; GlobalPlayerFilter, defined in lobby_roomlist.cpp (SOCOM 1: zNetMedius.cpp) */
/* s2_proto 0x5e8d08: new; theLobby.m_uiv_MediusMOTD */
/* s2_proto 0x5e9148: new; the register record of the destructor of RandomGameVec */
/* s2_proto 0x5e9160: new; RandomGameVec (SOCOM 1: zNetMedius.cpp) */
/* s2_proto 0x5e9164: new; RandomGameVec's games: their number */
/* s2_proto 0x5e9168: new; RandomGameVec's games: the elements */
/* s2_proto 0x5e91dc: new; RandomGameVec's class table word */
/* s2_proto 0x5e91e0: new; RandomGameVec.m_players */
