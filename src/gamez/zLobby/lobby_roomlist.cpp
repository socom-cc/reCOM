/* SOCOM 2's lobby_roomlist.cpp (the file's name: its own string): the server's rooms and the games in them, and what
 * the menus show of a game. The functions that SOCOM 1 had stand in gamez/zNetwork/zNetMedius.cpp */
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "gamez/zFTS/zfts.h"
#include "gamez/zReader/zrdr_local.h"

#include "lobby_local.h"

char* GetDatabase(); /* zanim_menu.cpp */

int GlobalMapFilter;
int GlobalPlayerFilter;
int GlobalSpeedFilter;
int GlobalPasswordFilter;
int GlobalLockedFilter;

/* s2_proto 0x431ff0: new; the constructor; as Take, and the members after the record. Was the port's own; the record carries the rules now */
RoomGame::RoomGame(const MediusGameList_ExtraInfoResponse* info)
{
	m_unk_194 = 0;
	memset(&m_info, 0, sizeof(m_info));
	m_info.MediusWorldID = -1;
	m_info.WorldSecurityLevel = 0xffffff; /* not the -1 that UpdateGameListDisplay and GamePassesFilters look for */
	m_stale = false; /* port: the ELF leaves it unset (and m_stats, for a LAN game); who lists a game clears it at once */
	memset(&m_stats, 0, sizeof(m_stats));
	Take(info);
	m_unk_199 = false;
}

/* the server's record and the rules in it; a game of an older version, whose record has no mission, gets the first of
 * its sequence. Without a record the game is none */
void RoomGame::Take(const MediusGameList_ExtraInfoResponse* info)
{
	if (info == NULL)
	{
		m_info.MediusWorldID = -1;
		return;
	}

	m_info = *info;
	DecodeGameStats(&m_stats, info->GameStats);

	if (m_info.GameLevel == 0)
		SetMission(m_stats.m_missions[0]);
}

/* s2_proto 0x434270: new; BriefingRoomDB::Add below, with this constructor in line */
BriefingRoom::BriefingRoom(const MediusChannelListResponse *info) /* the other name of the same record */
{
	/* 0x327190: a room of the server's list, or none */
	memset(&m_channel, 0, sizeof(m_channel)); /* port: the ELF sets the two counts only */
	m_channel.PlayerCount = 0;
	m_channel.MaxPlayers = 256;
	m_password = NULL;
	m_ping = 99999;
	if (info != NULL)
		UpdateInfo(info);
}

/* 0x434270 (s2); its mark is above, at the room's constructor */
void BriefingRoomDB::Add(const MediusChannelList_ExtraInfoResponse *info)
{
	m_rooms.push_back(new BriefingRoom(info));
}

/* s2_proto 0x4320a0: new */
void RoomGame::SetMission(int mission)
{
	m_info.GameLevel = mission;
}

/* s2_proto 0x431f80: new; the address as text and the port come with a LAN game */
LANGame::LANGame(const char* address, int port) : TransientGame(NULL)
{
	memcpy(m_address, address, sizeof(m_address)); /* always 16 bytes: the caller's array has more */
	m_port = port;
}

/* s2_proto 0x432650: new; the only virtual function of the class */
const u8* RoomGame::GetMissionSequence()
{
	return m_stats.m_missions;
}

/* s2_proto 0x4334e0: new */
bool RoomGame::IsRespawnAllowed()
{
	return (m_info.RulesSet & 2) != 0;
}

/* s2_proto 0x433530: new */
bool RoomGame::IsFriendlyFire()
{
	return (m_info.RulesSet & 1) != 0;
}

/* a mask of ranks (bit 0: rank 1) lets a rank in; without a bit it lets in every one */
static bool RankInMask(unsigned int mask, int rank)
{
	return mask == 0 || (mask & 1 << ((rank - 1) & 31)) != 0; /* rank 0, no place on the ladder yet, asks for bit 31 */
}

/* s2_proto 0x4334f0: new; whether players of a rank may join */
bool RoomGame::IsRankAllowed(int rank)
{
	return RankInMask(m_stats.m_rank_restrictions, rank);
}

/* the kind of game as the menus write it */
static const char* GameTypeName(int type)
{
	switch (type)
	{
	case 3: return "ESCORT";
	case 1: return "BREACH";
	case 5: return "SUPPRESSION";
	case 4: return "EXTRACTION";
	case 2: return "DEMOLITION";
	default: return "UNKNOWN";
	}
}

/* the lines of the rules that a game need not have (port: no symbol - in line in both functions below) */
static void AddRulesDetails(CRdrEditor& editor, bool friendlyFire, bool respawn, int equipment)
{
	if (friendlyFire)
	{
		editor.addstringnode("FRIENDLY FIRE");
		editor.addstringnode("\n");
	}
	if (respawn)
	{
		editor.addstringnode("RESPAWN");
		editor.addstringnode("\n");
	}
	if (equipment != 0)
	{
		if (equipment == 3)
			editor.addstringnode("SNIPERS ONLY");
		else if (equipment == 2)
			editor.addstringnode("SHOTGUNS ONLY");
		else if (equipment == 1)
			editor.addstringnode("PISTOLS ONLY");
		editor.addstringnode("\n");
	}
}

/* s2_proto 0x4321c0: new; the variable GAME_INFO_DETAILS: what a game of the current room (of the LAN list) is; the ranks it lets in go to a valve */
void UpdateGameInfoDetails(CZOnlineLobby*, const char* name)
{
	CUIVariable* details = theUIVarManager.Add("GAME_INFO_DETAILS", NULL, UIVL_TEMPORARY);
	*details = "";

	BriefingRoom* room = ComeFromLan() ? LanRoom : LobbyRoom();
	if (room == NULL)
		return;

	RoomGame* game = room->FindGame(name);
	if (game == NULL)
		return;

	CRdrEditor editor;
	char number[16];

	editor.push(NULL);
	editor.addstringnode(theMissionList.GetName(game->m_info.GameLevel, true));
	editor.addstringnode("\n");

	/* a sequence with maps of more than one kind */
	bool medley = false;
	int first = theMissionList.GetType(game->GetMissionSequence()[0]);
	for (int i = 1; i < 32 && game->GetMissionSequence()[i] != 0; i++)
	{
		if (first != theMissionList.GetType(game->GetMissionSequence()[i]))
			medley = true;
	}
	editor.addstringnode(medley ? "MEDLEY" : GameTypeName(theMissionList.GetType(game->m_info.GameLevel)));
	editor.addstringnode("\n");

	editor.addstringnode("ROUND COUNT:");
	sprintf(number, "%d", game->m_stats.m_rounds);
	editor.addstringnode(number);
	editor.addstringnode("\n");
	editor.addstringnode("ROUND TIME:");
	sprintf(number, "%d", game->m_stats.m_minutes);
	editor.addstringnode(number);
	editor.addstringnode("\n");

	AddRulesDetails(editor, game->IsFriendlyFire(), game->IsRespawnAllowed(), game->m_stats.m_equipment);
	LobbySetValve(CValve::Create("game_info_rank_restrictions", VALVE_TYPE::VTYPE_TEMP), game->m_stats.m_rank_restrictions);

	editor.pop();
	details->Set(&editor);
}

/* s2_proto 0x432660: new; the same of the game this player makes, from the lobby's sequence and the valves */
void UpdateLocalGameInfoDetails(CZOnlineLobby* lobby)
{
	CUIVariable* details = theUIVarManager.Add("GAME_INFO_DETAILS", NULL, UIVL_TEMPORARY);
	*details = "";

	CRdrEditor editor;
	char number[16];
	unsigned char index;
	unsigned char missions[32];

	editor.push(NULL);

	bool medley = false;
	lobby->GetMissionSequence(&index, missions);
	int first = theMissionList.GetType(missions[0]);
	for (int i = 1; i < 32 && missions[i] != 0; i++)
	{
		if (first != theMissionList.GetType(missions[i]))
			medley = true;
	}
	editor.addstringnode(medley ? "MEDLEY" : GameTypeName(theMissionList.GetType(GetDatabase())));
	editor.addstringnode("\n");

	editor.addstringnode("ROUND COUNT:");
	sprintf(number, "%d", LobbyValve("mp_max_rounds"));
	editor.addstringnode(number);
	editor.addstringnode("\n");
	editor.addstringnode("ROUND TIME:");
	sprintf(number, "%d min.", LobbyValve("mp_max_round_time") / 60);
	editor.addstringnode(number);
	editor.addstringnode("\n");

	AddRulesDetails(editor, LobbyValve("mp_friendly_fire") != 0, LobbyValve("mp_allow_respawn") != 0, LobbyValve("EQlimit"));

	editor.pop();
	details->Set(&editor);
}

/* s2_proto 0x433540: new; whether this player's rank may enter a room; not, when there is no such room */
bool CZOnlineLobby::CanJoinRoom(const char* name)
{
	BriefingRoom* room = BriefingRoomVec.FindRoom(name); /* in line in the ELF */

	return room != NULL && RankInMask(room->m_channel.GenericField1, GetLadderRank(-1));
}

/* s2_proto 0x434340: new; the server's record of the room */
void BriefingRoom::UpdateInfo(const MediusChannelList_ExtraInfoResponse* info)
{
	m_channel = *info;
}

/* s2_proto 0x434030: new; the same for every room: nothing measures it. The only virtual function of the class */
f32 BriefingRoom::GetPing()
{
	return (f32)m_ping;
}

/* s2_proto 0x433670: new; a player of the room by name, else NULL */
MediusLobbyWorldPlayerList_ExtraInfoResponse* BriefingRoom::FindPlayer(const char* name)
{
	std::vector<MediusLobbyWorldPlayerList_ExtraInfoResponse>::iterator it = m_players.begin();

	while (it != m_players.end() && strcmp(it->AccountName, name) != 0)
		++it;

	return it != m_players.end() ? &*it : NULL;
}

/* s2_proto 0x434810: new; the room's games deleted; was in line in the destructor */
void BriefingRoom::DeleteGames()
{
	LobbyDeleteAll(m_games);
}

/* s2_proto 0x434670: new; the games deleted that the server's last list did not have any more; was in line in GetGameList */
void BriefingRoom::DeleteStaleGames()
{
	m_games.erase(std::remove_if(m_games.begin(), m_games.end(), delstale), m_games.end());
}

/* s2_proto 0x434740: new; the empty games deleted; was in line in GetGameList */
void BriefingRoom::DeleteTransientGames()
{
	m_games.erase(std::remove_if(m_games.begin(), m_games.end(), deltrans), m_games.end());
}

/* s2_proto 0x434450: new; BriefingRoomDB::FindRoom by the world id: beside the one by name, in gamez/zNetwork/zNetMedius.cpp */

/* s2_proto 0x434250: new; a room deleted; NULL, for its place in the list */
BriefingRoom* BriefingRoomDB::DeleteRoom(BriefingRoom* room)
{
	delete room;
	return NULL;
}

/* s2_proto 0x434170: new; every room deleted; was in line in the destructor */
void BriefingRoomDB::Clear()
{
	for (std::vector<BriefingRoom*>::iterator it = m_rooms.begin(); it != m_rooms.end(); ++it)
		*it = DeleteRoom(*it);

	m_rooms.clear();
}

/* s2_proto 0x434040: new; every room deleted and the list's memory given back; was in line in ReleaseUIResources */
void BriefingRoomDB::Release()
{
	Clear();
	std::vector<BriefingRoom*>().swap(m_rooms);
}

/* the order of the list of games: what the host says (a new game 127, so that it stands behind the others), then the name */
struct compare_game
{
	bool operator()(RoomGame* a, RoomGame* b) const
	{
		if (a->m_stats.m_sort_order != b->m_stats.m_sort_order)
			return a->m_stats.m_sort_order < b->m_stats.m_sort_order;
		return strcasecmp(a->m_info.GameName, b->m_info.GameName) < 0;
	}
};

/* s2_proto 0x434570: new */
void SortGameList(BriefingRoom* room)
{
	std::sort(room->m_games.begin(), room->m_games.end(), compare_game());
}

/* s2_proto 0x433fd0: new; the nearest room first */
bool _room_ping_sort_aux(BriefingRoom* a, BriefingRoom* b)
{
	return a->GetPing() < b->GetPing();
}

/* the ranks that may enter, as numbers behind a row's other values (port: no symbol - in line in the two lists) */
void AddRanks(CRdrEditor& editor, unsigned int mask)
{
	for (int rank = 1; rank <= 4; rank++)
	{
		if (RankInMask(mask, rank))
			editor.addintnode(rank);
	}
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x434100: new; library instance; std::__vector_imp<BriefingRoom*,std::allocator<BriefingRoom*>,1>::swap */
/* s2_proto 0x434140: new; library instance; std::__vector_imp<BriefingRoom*,std::allocator<BriefingRoom*>,1>::clear */
/* s2_proto 0x434150: new; library instance; std::__vector_imp<BriefingRoom*,std::allocator<BriefingRoom*>,1>::__vector_imp */
/* s2_proto 0x434430: new; library instance; std::__vector_imp<RoomGame*,std::allocator<RoomGame*>,1>::__vector_imp */
/* s2_proto 0x4320b0: new; MediusGameList_ExtraInfoResponse's assignment, made by the compiler: RoomGame::Take copies the record */
/* s2_proto 0x4348f0: new; BriefingRoom::SetPassword, empty in the target, called with each new room and ""; not written. guess: the name */
/* s2_proto 0x434ae0: new; library instance; std::sort<RoomGame**,compare_game>. The list's columns of icons went with GetGameList's own sort: their strings, 0x472228, 0x472238, 0x472240, 0x472248, 0x472250, 0x472258, 0x472260, 0x472268, 0x472270 (release), are gone */
/* s2_proto 0x435190: new; library instance; std::sort<BriefingRoom**,compare_room> */
/* s2_proto 0x435800: new; library instance; std::__sort132<RoomGame**,compare_game> */
/* s2_proto 0x435a20: new; library instance; std::__sort132<BriefingRoom**,compare_room> */
/* s2_proto 0x435c90: new; library instance; std::__selection_sort<BriefingRoom**,compare_room> */
/* s2_proto 0x435e30: new; library instance; std::__selection_sort<RoomGame**,compare_game> */
/* s2_proto 0x54ff70: new; the unit's static initialiser: BriefingRoomVec */
/* s2_proto 0x5332b0: new; the string "GAME_INFO_DETAILS" */
/* s2_proto 0x5332c8: new; the string "" */
/* s2_proto 0x5332d0: new; the string "\\n" */
/* s2_proto 0x5332d8: new; the string "MEDLEY" */
/* s2_proto 0x5332e0: new; the string "DEMOLITION" */
/* s2_proto 0x5332f0: new; the string "EXTRACTION" */
/* s2_proto 0x533300: new; the string "SUPPRESSION" */
/* s2_proto 0x533310: new; the string "BREACH" */
/* s2_proto 0x533318: new; the string "ESCORT" */
/* s2_proto 0x533320: new; the string "UNKNOWN" */
/* s2_proto 0x533328: new; the string "ROUND COUNT:" */
/* s2_proto 0x533338: new; the string "%d" */
/* s2_proto 0x533340: new; the string "ROUND TIME:" */
/* s2_proto 0x533350: new; the string "FRIENDLY FIRE" */
/* s2_proto 0x533360: new; the string "RESPAWN" */
/* s2_proto 0x533368: new; the string "PISTOLS ONLY" */
/* s2_proto 0x533378: new; the string "SHOTGUNS ONLY" */
/* s2_proto 0x533388: new; the string "SNIPERS ONLY" */
/* s2_proto 0x5333a0: new; the string "game_info_rank_restrictions" */
/* s2_proto 0x5333c0: new; the string "mp_max_rounds" */
/* s2_proto 0x5333d0: new; the string "mp_max_round_time" */
/* s2_proto 0x5333e8: new; the string "%d min." */
/* s2_proto 0x5333f0: new; the string "mp_friendly_fire" */
/* s2_proto 0x533410: new; the string "mp_allow_respawn" */
/* s2_proto 0x533428: new; the string "EQlimit" */
/* s2_proto 0x533430: new; the string "GameTypeFilter" */
/* s2_proto 0x533440: new; the string "GamePlayerFilter" */
/* s2_proto 0x533460: new; the string "GameSpeedFilter" */
/* s2_proto 0x533470: new; the string "GamePasswordFilter" (0x472210 (release)) */
/* s2_proto 0x533488: new; the string "FF_FILTER" */
/* s2_proto 0x533498: new; the string "LockedFilter" */
/* s2_proto 0x5334b0: new; the string "GameList Callback" */
/* s2_proto 0x533588: new; the string "RANDOM" */
/* s2_proto 0x533590: new; the string "room_rank_bits" */
/* s2_proto 0x5335a0: new; the string "NONE" */
/* s2_proto 0x5335a8: new; the string "RoomList" */
/* s2_proto 0x5335e0: new; the string "lobby_roomlist.cpp" */
/* s2_proto 0x5568b0: new; the string " 5S" */
/* s2_proto 0x5568c0: new; LANGame's class table */
/* s2_proto 0x5568d0: new; the string "X5S" */
/* s2_proto 0x5568e0: new; BriefingRoom's class table. The class records of C2D and CUIListBox that this unit had, 0x471658 and 0x471730 (release), are gone with the casts to a list box */
/* s2_proto 0x558b1c: new; std::sort's running number for its pivot */
/* s2_proto 0x558b20: new; std::sort's running number for its pivot */
/* s2_proto 0x559cf4: new; GlobalMapFilter (SOCOM 1: zNetMedius.cpp) */
/* s2_proto 0x559cfc: new; GlobalSpeedFilter (SOCOM 1: zNetMedius.cpp) */
/* s2_proto 0x559d00: new; GlobalPasswordFilter (SOCOM 1: zNetMedius.cpp) */
/* s2_proto 0x5e8cf0: new; theLobby.m_uiv_GameList */
/* s2_proto 0x5e8cf4: new; theLobby.m_uiv_RoomList */
