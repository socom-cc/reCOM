/* gamez/zLobby: what its units share and nobody else uses. Part of it still stands in gamez/zNetwork/zNetMedius.cpp,
 * under the fences SOCOM 1 gave it; that file includes this one. guess: the name, after zrdr_local.h */
#ifndef LOBBY_LOCAL_H
#define LOBBY_LOCAL_H

#include <queue>
#include <string.h>
#include <string>
#include <vector>

#include <medius.h>

#include "gamez/zLobby/zlobby.h"
#include "gamez/zNetwork/znet.h"
#include "gamez/zReader/zrdr.h"
#include "gamez/zUI/zui.h"
#include "gamez/zValve/zvalve.h"

/* ---- lobby_status.cpp */
bool CheckMediusCallbackStatus(const char* name, int status);
bool CheckMediusRequestResult(int result);
void LobbyToggleChatFilter(int off); /* 0x443dd0 (s2), lobby_chat.cpp */
void LogMediusResponse(const void* response, int type);
void LogMediusRequest(const void* request, int type);
void LogNetAddressList(const NetConnectionInfo* info);
void LogGameStats(const char* stats);
void LogPlayerStats(const PlayerStats* stats);

/* ---- the lobby's data (zNetMedius.cpp) */

/* the account the lobby logs in with (68 bytes) */
struct LobbyAccountInfo
{
	int m_id;            /* +0x0 -1 */
	char m_name[32];     /* +0x4 */
	char m_password[32]; /* +0x24 */
};

/* ---- lobby_roomlist.cpp */

/* what a game's host tells of its rules: the first 40 of the 256 bytes the server keeps with a game (GameStats of
 * its record). As written by this version; EncodeGameStats makes it, DecodeGameStats also reads the older ones.
 * guess: the names */
struct GameStats
{
	char m_version;            /* +0x0 'D' */
	u8 m_rounds;               /* +0x1 valve mp_max_rounds */
	u8 m_minutes;              /* +0x2 valve mp_max_round_time, there in seconds */
	u8 m_spectators;           /* +0x3 */
	u8 m_max_spectators;       /* +0x4 valve MaxSpectatorsValve */
	u8 m_equipment;            /* +0x5 valve EQlimit: 1 pistols, 2 shotguns, 3 snipers only */
	u8 m_sort_order;           /* +0x6 valve mp_game_sort_order: the place in the list of games */
	u8 m_rank_restrictions;    /* +0x7 valve mp_rank_restrictions: the ranks that may join, a bit each, 0: all */
	u8 m_missions[32];         /* +0x8 the maps' numbers in their order, 0 after the last */
};

/* a game of a room (452 bytes (s2)): the server's record of it and its rules. SOCOM 2: every game is one of the
 * server's, or a LAN game's host tells of it; it is deleted with a plain delete (no virtual destructor) */
class RoomGame
{
public:
	RoomGame(const MediusGameList_ExtraInfoResponse* info); /* 0x431ff0 (s2) */
	void Take(const MediusGameList_ExtraInfoResponse* info); /* port: no symbol - in line everywhere */
	void SetMission(int mission);
	virtual const u8* GetMissionSequence();
	bool IsRespawnAllowed();
	bool IsFriendlyFire();
	bool IsRankAllowed(int rank);

	MediusGameList_ExtraInfoResponse m_info; /* +0x0 (GameName "<game>$~<room>") (vptr +0x190 (s2)) */
	int m_unk_194;                           /* +0x194 0 */
	/* m_stale: set on every game by GetGameList before the server's list is asked for and cleared by
	 * cbGameList for each game the list still has; delstale (0x34a3b0 (release)) deletes a game still
	 * flagged */
	bool m_stale;                            /* +0x198. release: new member; +0x208 (release). name: the user's decision, row M142 */
	bool m_unk_199;                          /* +0x199 false */
	GameStats m_stats;                       /* +0x19a */
};

/* a game of the server's list of games */
class TransientGame : public RoomGame
{
public:
	TransientGame(const MediusGameList_ExtraInfoResponse* info) : RoomGame(info) {}
};

/* a game on the local network (472 bytes (s2)) */
class LANGame : public TransientGame
{
public:
	LANGame(const char* address, int port); /* 0x431f80 (s2) */

	char m_address[16]; /* +0x1c4 as text */
	int m_port;         /* +0x1d4 */
};

/* the server's rooms (the ELF's vector_pod of pointers) */
class BriefingRoomDB
{
public:
	~BriefingRoomDB();
	void Add(const MediusChannelList_ExtraInfoResponse* info); /* 0x434270 (s2). name: the user's decision, after the other lists' */
	BriefingRoom * FindRoom(const char *);
	BriefingRoom* FindRoom(int world);
	void Clear();
	void Release();
	static BriefingRoom* DeleteRoom(BriefingRoom* room);

	std::vector<BriefingRoom *> m_rooms;
};

extern BriefingRoomDB BriefingRoomVec;            /* 0x5e8df0 (s2) */
extern int GlobalMapFilter;                       /* 0x559cf4 (s2): valve GameTypeFilter: 0 all, a map's number, 101 .. 105 a type of game */
extern int GlobalPlayerFilter;                    /* 0x559cf8 (s2): GamePlayerFilter: at least so many players */
extern int GlobalSpeedFilter;                     /* 0x559cfc (s2): GameSpeedFilter: not slower */
extern int GlobalPasswordFilter;                  /* 0x559d00 (s2). New in the release, 0x48e608 (release): the GamePasswordFilter valve's value (0 open games, 1 passworded, 2 either). guess: the name */
extern int GlobalFireFilter;                      /* 0x559d04 (s2): FF_FILTER: 1 with friendly fire, 0 without, 2 either */
extern int GlobalLockedFilter;                    /* 0x559d08 (s2): LockedFilter: 2 either */

void SortGameList(BriefingRoom* room);
bool _room_ping_sort_aux(BriefingRoom* a, BriefingRoom* b);
void AddRanks(CRdrEditor& editor, unsigned int mask); /* port: no symbol - in line in the two lists */
bool GamePassesFilters(RoomGame* game);
void UpdateGameListDisplay(BriefingRoom* room);
void GetGameList();
void UpdateRoomListDisplay();
void GetRoomList();

/* ---- lobby_game.cpp */
extern BriefingRoom RandomGameVec;   /* 0x5e9160 (s2): the random-game candidates (its games) */
extern int JoinedGamePlayerCount;    /* 0x559cdc (s2): the players of the game to join; read by nothing. guess: the name */

void EncodeGameStats(GameStats* out);
GameStats* DecodeGameStats(GameStats* out, const char* stats);
bool SetSequenceDatabase(); /* port: no symbol - in line in JoinGame and LanJoinGame */
int LobbyGameLevel();       /* port: no symbol - in line: the number of this game's map */
int LobbyGameStatus();      /* port: no symbol - in line: whether this game can be joined */

/* ---- lobby_lan.cpp */
extern BriefingRoom* LanRoom; /* 0x559d94 (s2): the games of the local network, NULL while the LAN menus are closed. guess: the name */

/* ---- lobby_state.cpp */
extern unsigned char AcctLoggedIn;         /* 0x559cd4 (s2) */
extern int UniversalGamePerformanceMetric; /* 0x559cd0 (s2) */
extern int next_report_time;               /* 0x559d44 (s2) */
extern int next_account_stats_time;        /* 0x559d48 (s2) */
extern unsigned char AccountPubKey[64];    /* 0x5e90b0 (s2) */
extern bool PlayerListRequestPending;      /* 0x559d50 (s2) */

int GetGameRulesSet();
void AddOnlineState(CRdrEditor& editor, const MediusPlayerOnlineState& state); /* port: no symbol - in line */
void GetRoomPlayerList();
void cbRoomPlayerList(int, int, int, MediusLobbyWorldPlayerList_ExtraInfoResponse* response); /* zNetMedius.cpp */

/* ---- lobby_medius.cpp; the other functions of the connection: znet.h */
int LobbyClose();

/* ---- lobby_playerlist.cpp */
extern CRdrEditor* p_rdr_ed_seallist; /* 0x559d68 (s2) */
extern CRdrEditor* p_rdr_ed_terrlist; /* 0x559d6c (s2) */
extern CRdrEditor* p_rdr_ed_speclist; /* 0x559d70 (s2) */

void DestroyListEditors();

/* ---- what of the lobby's data SOCOM 1 had stands in zNetMedius.cpp */
extern int myConnectionIndex;                     /* 0x558b40 (s2): -1 without a connection */
extern int MediusWorldID;                         /* 0x559cc8 (s2): the game */
extern int LobbyWorldID;                          /* 0x559cbc (s2): the room */
extern bool g_bJoiningRandomGame;
extern int dme_joined_count;
extern int accum_dme_joined_count;
extern NetConnectionInfo gNetConnectionInfo;      /* 0x5e8710 (s2) */
extern NetConnectionInfo gGameNetConnectionInfo;  /* 0x5e8a90 (s2): the game's server, for zNetConnect and zNetHost */

/* a member of the player's clan: the server's record (476 bytes) */
class ClanMemberItem : public MediusClanMemberInfoResponse
{
public:
	ClanMemberItem(const MediusClanMemberInfoResponse& response) : MediusClanMemberInfoResponse(response) {}
};

/* the order of the clan's members: the best first */
struct compare_clan_member
{
	bool operator()(ClanMemberItem* a, ClanMemberItem* b) const { return a->LadderStat > b->LadderStat; }
};

/* an invitation to this player (248 bytes) */
class InvitationItem
{
public:
/* s2_proto 0x439170: deviating; the list's function that adds an invitation it has not got yet, with this in line (InvitationsDB::Add) */
	InvitationItem(MediusCheckMyClanInvitationsResponse *response)
	{
		m_clanInvitationID = response->ClanInvitationID;
		m_clanID = response->ClanID;
		memcpy(m_message, response->Message, sizeof(m_message));
		m_leaderAccountID = response->LeaderAccountID;
		memcpy(m_leaderName, response->LeaderAccountName, sizeof(m_leaderName));
		m_responseStatus = response->ResponseStatus;
	}
	int m_clanInvitationID;  /* +0x0 (shown; Accept / DeclineClanInvitation take it) */
	int m_clanID;            /* +0x4 */
	int m_responseStatus;    /* +0x8 0 undecided, 1 accepted, 2 declined */
	char m_message[200];     /* +0xc */
	int m_leaderAccountID;   /* +0xd4 */
	char m_leaderName[32];   /* +0xd8 */
};

/* an invitation this clan sent (240 bytes) */
class ClanInvitationItem
{
public:
/* s2_proto 0x438f60: deviating; the list's function that adds an invitation it has not got yet, with this in line (ClanInvitationsDB::Add) */
	ClanInvitationItem(MediusGetClanInvitationsSentResponse *response)
	{
		m_accountID = response->AccountID;
		memcpy(m_message, response->InviteMessage, sizeof(m_message));
		memcpy(m_name, response->AccountName, sizeof(m_name));
		m_responseStatus = response->ResponseStatus;
	}
	int m_accountID;         /* +0x0 the invited player */
	char m_name[32];         /* +0x4 */
	int m_responseStatus;    /* +0x24 */
	char m_message[200];     /* +0x28 */
};

class InvitationsDB
{
public:
	~InvitationsDB(); /* 0x332c50 */
	void Add(MediusCheckMyClanInvitationsResponse* response); /* guess: the name, after the other lists' */
	void Clear();

	std::vector<InvitationItem *> m_items;
};

class ClanInvitationsDB
{
public:
	~ClanInvitationsDB(); /* 0x332b80 */
	void Add(MediusGetClanInvitationsSentResponse* response); /* guess: the name, after the other lists' */
	void Clear();

	std::vector<ClanInvitationItem *> m_items;
};

class ClanMemberDB
{
public:
	~ClanMemberDB(); /* 0x332ab0 */
	ClanMemberItem* Find(const char* name); /* a member by name, else by account id written as a number */
	ClanMemberItem* FindAccount(int account); /* port: no symbol - in line in the ELF */
	void Add(const MediusClanMemberInfoResponse* response);
	void Clear();

	std::vector<ClanMemberItem *> m_items;
};

/* the messages of the clan that its leader writes */
class ClanMessageDB
{
public:
	~ClanMessageDB();
	void Add(const MediusGetAllClanMessagesResponse* response);
	void Clear();

	std::vector<MediusGetAllClanMessagesResponse *> m_items;
};

extern InvitationsDB InvitationVec;               /* 0x5e8f80 (s2) */
extern ClanInvitationsDB ClanInvitationVec;       /* 0x5e8fa0 (s2) */
extern ClanMemberDB ClanMemberVec;                /* 0x5e8fc0 (s2) */
extern int g_iCreateGameClanAffiliation;          /* 0x559d10 (s2): the clan the game is for, 0 for none */
extern signed char SessionKey[17];                /* 0x5e86a0 (s2) */
extern LobbyAccountInfo AccountInfo;              /* 0x5e86c0 (s2) */
extern signed char PlayerInfo[328];               /* 0x5e87b0 (s2): the statistics as last sent at +0x48 */
extern MediusGetMyClansResponse StoredClanInfo;   /* 0x5e8e00 (s2): the player's clan */
extern int ClanCallbackExecuted;                  /* 0x559d18 (s2): 1 the clan is asked for, 2 answered (GetClan) */
extern int PlayerClanID;                          /* 0x558b24 (s2): -1 without one */

/* ---- what every request does (port: no symbols - in line everywhere) */

/* a request of the lobby made ready: cleared, with the session key */
template <class T> inline void LobbyRequest(T& request)
{
	memset(&request, 0, sizeof(request));
	memcpy(request.SessionKey, SessionKey, sizeof(request.SessionKey));
}

/* the menus told */
inline void LobbyEvent(const char* event, const char* text = NULL)
{
	if (theLobby.m_event_handler != NULL)
		theLobby.m_event_handler(event, text);
}

/* a UI variable's string, else NULL. The ELF reads the variable without a test in most places */
inline const char* LobbyVarString(CUIVariable* var)
{
	return var != NULL && var->type == ZRDR_STRING ? var->string : NULL;
}

/* the room the player is in, else NULL (port: no symbol) */
inline BriefingRoom* LobbyRoom()
{
	return BriefingRoomVec.FindRoom(LobbyVarString(theLobby.m_uiv_LobbyWorldNameVar));
}

/* that room's game of that name, else NULL (port: no symbol) */
inline RoomGame* LobbyRoomGame(const char* name)
{
	BriefingRoom* room = LobbyRoom();
	return room != NULL ? room->FindGame(name) : NULL;
}

/* a valve given a value; who watches it is told of a change (CValve::Set, in line, without the test for the valve) */
inline void LobbySetValve(CValve* valve, unsigned int value)
{
	unsigned int change = 0;

	if (valve->m_value != value)
		change = value ? 1 : 2;

	valve->m_value = value;

	if (change)
		valve->MakeCallbacks((VALVE_STATE)change);
}

/* the value of a valve that is made when it is not there */
inline unsigned int LobbyValve(const char* name)
{
	return CValve::Create(name, VALVE_TYPE::VTYPE_PERM)->m_value;
}

/* a list's items deleted and the list emptied */
template <class T> inline void LobbyDeleteAll(std::vector<T*>& list)
{
	for (typename std::vector<T*>::iterator it = list.begin(); it != list.end(); ++it)
	{
		delete *it;
		*it = NULL;
	}

	list.clear();
}

/* ---- lobby_chat.cpp */

/* a line on its way (112 bytes) */
typedef MediusChatMessageRequest ChatEntry;

class LobbyChatQueue : public std::queue<ChatEntry>
{
public:
	LobbyChatQueue();
};

extern LobbyChatQueue ChatCensorQueue; /* 0x5e9100 (s2): the lines the text filter has, oldest first */
extern LobbyChatQueue ChatPlayerQueue; /* 0x5e9130 (s2): the lines that wait for their player's account id */

void cbFindChatPlayerID(int, int, int, MediusFindPlayerResponse* response);
void cbFilterChat(const char* text, void* userdata); /* zNetMedius.cpp */
void SendInviteChatMessage(CZOnlineLobby* lobby, int target, int type, const char* text);
void UpdateRoomChatDisplay();

/* ---- lobby_clan.cpp */
extern ClanMessageDB ClanMessageVec; /* 0x5e8fe0 (s2). guess: the name */
extern int Clan_Rating;              /* 0x559d0c (s2): the mean of the eight best members. guess: the name, after Ladder_Rating */

void cbDeleteClanMessage(int, int, int, MediusStatusResponse* response);
void cbModifyClanMessage(int, int, int, MediusStatusResponse* response);
void cbGetLeaderMessages(int, int, int, MediusGetAllClanMessagesResponse* response);
void UpdateClanLeaderMessages();
void UpdateClanRanking(CZOnlineLobby* lobby);
void ResetClanCallback();
void cbUpdateClanRanking(int, int, int, MediusStatusResponse* response);

/* which clan the game is for, and how (the menu's CreateClanAffiliation: 0 .. 4); also IsClanGame and ResetTeamGame
 * (znet.h), GetTeamGameType (zlobby.h) */
void SetClanGame(CValve* affiliation);
bool IsClanGameOpen(u32 code);
u32 EncodeTeamGame();
void DecodeTeamGame(u32 code);

/* zNetMedius.cpp: the clan's functions that SOCOM 1 had */
void cbSendClanMessage(MediusErrorCode, MediusErrorCode, MediusErrorCode, MediusSendClanMessageResponse* response);

/* ---- lobby_ladder.cpp */
extern int Ladder_Rank;   /* 0x559d24 (s2): this player's place. guess: the names */
extern int Ladder_Total;  /* 0x559d28 (s2): how many players have one */
extern bool g_bExecutingLadderQuery; /* 0x559d34 (s2) */
extern bool g_bNeedTop10; /* zNetMedius.cpp */

/* a row of the players' ladder (32 bytes (s2)) */
class LadderItem
{
public:
	LadderItem(const MediusLadderList_ExtraInfoResponse* response); /* port: no symbol - in line in LadderRankingDB::Add */

	std::string m_name;        /* +0x0 port: names guessed */
	std::string m_description; /* +0xc the clan's tag, "[...]" or empty */
	int m_score;               /* +0x18 the rating */
	int m_position;            /* +0x1c from 1 (compare_ladder) */
};

/* the ladder order: ascending position */
struct compare_ladder
{
	bool operator()(LadderItem *a, LadderItem *b) const { return a->m_position < b->m_position; }
};

/* the players' ladder and its best (20 bytes) */
class LadderRankingDB
{
public:
	LadderRankingDB() : m_currentPosition(2), m_lowestPosition(0) {}
	~LadderRankingDB();
	void Add(const MediusLadderList_ExtraInfoResponse* response);
	void Clear();

	std::vector<LadderItem *> m_items; /* +0x0 */
	int m_currentPosition;             /* +0xc GetCurrentLadderPosition */
	int m_lowestPosition;              /* +0x10 GetLowestLadderPosition: the ladder's last place */
};

/* a row of the clans' ladder: the server's record (72 bytes) */
class ClanLadderItem : public MediusClanLadderListResponse
{
public:
	ClanLadderItem(const MediusClanLadderListResponse& response) : MediusClanLadderListResponse(response) {}
};

struct compare_clan_ladder
{
	bool operator()(ClanLadderItem* a, ClanLadderItem* b) const { return a->LadderPosition < b->LadderPosition; }
};

/* the clans' ladder and its best (20 bytes). The two numbers stand the other way round than the players' */
class ClanLadderDB
{
public:
	ClanLadderDB() : m_lowestPosition(0), m_currentPosition(2) {}
	~ClanLadderDB();
	void Add(const MediusClanLadderListResponse* response);
	void Clear();

	std::vector<ClanLadderItem *> m_items; /* +0x0 */
	int m_lowestPosition;                  /* +0xc */
	int m_currentPosition;                 /* +0x10 */
};

extern LadderRankingDB LadderRankingVec;      /* 0x5e9000 (s2), zNetMedius.cpp */
extern LadderRankingDB LadderRankingTop10Vec; /* 0x5e9030 (s2), zNetMedius.cpp */
extern ClanLadderDB ClanLadderLeadersVec;     /* 0x5e9060 (s2). guess: the names */
extern ClanLadderDB ClanLadderVec;            /* 0x5e9090 (s2) */

/* an integer UI variable given a value; when it has that already it is left alone and nothing that depends on it is
 * told (port: no symbol - in line in the ladder's answers) */
void LobbyChangeIntVar(const char* name, int value);

/* one text of a ladder's row; in the player's own row (his clan's) with a colour (port: no symbol - in line) */
void AddLadderText(CRdrEditor& editor, const char* text, bool own);

void UpdateClanLadderLeaders();
void UpdateClanLadderList();
void cbGetClanLadderList(int, int, int, MediusClanLadderListResponse* response);
void cbGetClanLadderRanking(int, int, int, MediusClanLadderPositionResponse* response);
void cbGetTotalRankings(int, int, int, MediusGetTotalRankingsResponse* response);
void cbGetLadderTop10(int, int, int, MediusLadderList_ExtraInfoResponse* response); /* zNetMedius.cpp */

/* ---- lobby_account.cpp */
extern PlayerStats StoredPlayerStats; /* 0x5e8900 (s2). guess: the name, after StoredClanInfo */

PlayerStatsB* CopyPlayerStats(PlayerStatsB* to, const PlayerStatsB* from);
PlayerStats* DecodeAccountStats(PlayerStats* out, const char* stats);
void EncodeAccountStats(PlayerStats* out);
void MakeDefaultPlayerStats(char* stats); /* port: no symbol - in line in Login and Register */
void cbUpdateLadderRanking(int, int, int, MediusStatusResponse* response);
void cbGetPlayerStats(int, int, int, MediusPlayerInfoResponse* response);  /* zNetMedius.cpp */
void cbUpdateAccountStats(int, int, int, MediusStatusResponse* response); /* zNetMedius.cpp */

/* ---- lobby_buddies.cpp */

/* the friends */
class BuddyDB : public std::vector<MediusBuddyListResponse*>
{
public:
	~BuddyDB();

	void Add(const MediusBuddyListResponse* buddy);
	void Clear();
	MediusBuddyListResponse* Find(const char* name);
	void UpdateUIVar();
};

extern BuddyDB BuddyVec; /* 0x5e9420 (s2) */

/* the players who want to be this player's friends */
class BuddyConfirmationDB : public std::vector<MediusAddToBuddyListFwdConfirmationRequest*>
{
public:
	BuddyConfirmationDB();
	~BuddyConfirmationDB();

	void Add(const MediusAddToBuddyListFwdConfirmationRequest* request);
	void Remove(int account);
	void Clear();
	void UpdateUIVar();
};

extern BuddyConfirmationDB BuddyConfirmationVec; /* 0x5e9460 (s2): cbBuddyGetPermission adds to it */

#endif
