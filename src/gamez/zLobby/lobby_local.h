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

/* ---- lobby_status.cpp */
bool CheckMediusCallbackStatus(const char* name, int status);
bool CheckMediusRequestResult(int result);
void LobbyToggleChatFilter(int off); /* 0x443dd0 (s2), lobby_chat.cpp */
void LogMediusResponse(const void* response, int type);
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

/* the server's rooms (the ELF's vector_pod of pointers) */
class BriefingRoomDB
{
public:
	~BriefingRoomDB(); /* 0x332df0 */
	BriefingRoom * FindRoom(const char *); /* 0x325070 */

	std::vector<BriefingRoom *> m_rooms;
};

extern BriefingRoomDB BriefingRoomVec;            /* 0x5e8df0 (s2) */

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
