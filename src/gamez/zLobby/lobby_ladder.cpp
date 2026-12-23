/* SOCOM 2's lobby_ladder.cpp (the file's name: the user's decision): the ladder of the players and the clans' own. The
 * functions that SOCOM 1 had stand in gamez/zNetwork/zNetMedius.cpp */
#include <algorithm>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "gamez/zReader/zrdr_local.h"

#include "lobby_local.h"

/* 0x559d24 (s2): the ladder's answers set it (cbGetLadderRanking, cbGetLadderPosition), and the clan's roster */
int Ladder_Rank;

/* s2_proto 0x559d28: new; with the rank */
int Ladder_Total;

/* s2_proto 0x559d2c: new; the clan's place and how many clans have one. guess: the names, after the two above */
static int ClanLadder_Rank;

/* s2_proto 0x559d30: new */
static int ClanLadder_Total;

bool g_bExecutingLadderQuery;

/* s2_proto 0x559d38: new; the clans' ladder is asked for. guess: the name, after the one above */
static bool g_bExecutingClanLadderQuery;

/* s2_proto 0x5e9060: new; the best clans */
ClanLadderDB ClanLadderLeadersVec;

/* s2_proto 0x5e9090: new; the clans' ladder as far as it was asked for */
ClanLadderDB ClanLadderVec;

/* a request for the ladder (index 0, best first) from a place on */
static void PrepareLadderRequest(MediusLadderList_ExtraInfoRequest& request, const char* id, int position, int count)
{
	memset(&request, 0, sizeof(request));
	if (id != NULL)
		strncpy(request.MessageID, id, sizeof(request.MessageID));
	request.LadderStatIndex = 0;
	request.SortOrder = 1;
	request.StartPosition = position;
	request.PageSize = count;
}

void LobbyChangeIntVar(const char* name, int value)
{
	CUIVariable* var = theUIVarManager.Add(name, NULL, UIVL_TEMPORARY);

	if (var->type == ZRDR_INTEGER && var->integer == value)
		return;

	var->DeleteChildren();
	var->type = ZRDR_INTEGER;
	var->integer = value;
	var->UpdateDependents();
}

/* the rank for a place among so many: 4 for the best twentieth, 3 for the best three tenths, 2 for the best 85 in a
 * hundred, 1 for the others; 0 while no total is known */
static int RankOfPlace(int position, int total)
{
	if (total <= 0)
		return 0;

	int thousandth = position * 1000 / total;

	if (thousandth < 51)
		return 4;
	if (thousandth < 301)
		return 3;
	if (thousandth < 851)
		return 2;
	return 1;
}

/* s2_proto 0x43a480: new; the clans' ladder from a place on, twice as many rows as named, when it is not asked for already and the place is on it */
void CZOnlineLobby::GetClanLadderList(int position, int count)
{
	if (g_bExecutingClanLadderQuery)
		return;
	if (position >= ClanLadderVec.m_lowestPosition && !ClanLadderVec.m_items.empty())
		return;
	if (position <= 0)
		return;

	/* ELF quirk kept: the flag stays set when the request is refused or fails; only GetClanRanking(true)'s answer
	 * clears it then */
	g_bExecutingClanLadderQuery = true;

	MediusLadderList_ExtraInfoRequest request;
	PrepareLadderRequest(request, "ClanLadderList", position, count * 2);
	ClanLadderVec.Clear();
	ClanLadderVec.m_currentPosition = position;
	LogMediusRequest(&request, 0x7b);
	CheckMediusRequestResult(MediusClanLadderList(&request, cbGetClanLadderList));
}

/* s2_proto 0x43a570: new; the best clans */
void CZOnlineLobby::GetClanLadderLeaders(int count)
{
	MediusLadderList_ExtraInfoRequest request;

	ClanLadderLeadersVec.Clear();
	PrepareLadderRequest(request, "ClanLadderLeaders", 1, count);
	CheckMediusRequestResult(MediusClanLadderList(&request, cbGetClanLadderList));
}

/* s2_proto 0x43a5f0: new; one clan per call, for the list the request named; shown after the last */
void cbGetClanLadderList(int, int, int, MediusClanLadderListResponse* response)
{
	if (!CheckMediusCallbackStatus("GetClanLadderList", response->StatusCode))
		return;

	if (strcasecmp(response->MessageID, "ClanLadderLeaders") == 0)
	{
		ClanLadderLeadersVec.Add(response);
		if (response->EndOfList)
			UpdateClanLadderLeaders();
	}
	else if (strcasecmp(response->MessageID, "ClanLadderList") == 0)
	{
		ClanLadderVec.Add(response);
		if (response->EndOfList)
		{
			UpdateClanLadderList();
			g_bExecutingClanLadderQuery = false;
		}
	}
}

/* s2_proto 0x43a6b0: new; CLAN_LADDER_LEADERS: (place, name) rows */
void UpdateClanLadderLeaders()
{
	CRdrEditor editor;
	char position[32];

	std::sort(ClanLadderLeadersVec.m_items.begin(), ClanLadderLeadersVec.m_items.end(), compare_clan_ladder());
	editor.push(NULL);
	for (std::vector<ClanLadderItem*>::iterator it = ClanLadderLeadersVec.m_items.begin(); it != ClanLadderLeadersVec.m_items.end(); ++it)
	{
		sprintf(position, "%d", (*it)->LadderPosition);
		editor.push(NULL);
		editor.addstringnode(position);
		editor.addstringnode((*it)->ClanName);
		editor.pop();
	}
	editor.pop();
	theLobby.m_uiv_ClanLadderLeaders->Set(&editor);
}

void AddLadderText(CRdrEditor& editor, const char* text, bool own)
{
	if (!own)
	{
		editor.addstringnode(text);
		return;
	}

	PNT3D color;
	color.x = 91.0f;
	color.y = 72.0f;
	color.z = 36.0f;
	editor.push(NULL);
	editor.addSTRING("VALUE", text);
	editor.addPNT3D("COLOR", color);
	editor.pop();
}

/* s2_proto 0x43a7e0: new; CLAN_LADDER_RANKING: (place, name, rank) rows, the player's clan in another colour; the menu is told */
void UpdateClanLadderList()
{
	CRdrEditor editor;
	char position[32];

	std::sort(ClanLadderVec.m_items.begin(), ClanLadderVec.m_items.end(), compare_clan_ladder());
	editor.push(NULL);
	for (std::vector<ClanLadderItem*>::iterator it = ClanLadderVec.m_items.begin(); it != ClanLadderVec.m_items.end(); ++it)
	{
		bool own = StoredClanInfo.ClanID == (*it)->ClanID;

		sprintf(position, "%d", (*it)->LadderPosition);
		int rank = theLobby.GetClanLadderRank((*it)->LadderPosition);
		editor.push(NULL);
		AddLadderText(editor, position, own);
		AddLadderText(editor, (*it)->ClanName, own);
		editor.addintnode(rank);
		editor.pop();
	}
	editor.pop();
	theLobby.m_uiv_ClanLadderRanking->Set(&editor);
	LobbyEvent("ON_LADDER_REFRESH");
}

/* s2_proto 0x43aa30: new; the clan's place and how many clans there are; when wanted, the ladder around the place after it */
void CZOnlineLobby::GetClanRanking(bool surrounding)
{
	MediusLadderPosition_ExtraInfoRequest request;
	memset(&request, 0, sizeof(request));
	if (surrounding)
		strncpy(request.MessageID, "GetSurrounding", sizeof(request.MessageID));
	request.ID = StoredClanInfo.ClanID;
	request.LadderStatIndex = 0;
	request.SortOrder = 1;
	int position = MediusClanLadderPosition(&request, cbGetClanLadderRanking);

	MediusGetTotalRankingsRequest total;
	memset(&total, 0, sizeof(total));
	strncpy(total.MessageID, "ClanTotal", sizeof(total.MessageID));
	total.LadderType = 1;
	CheckMediusRequestResult(MediusGetTotalRankings(&total, cbGetTotalRankings));
	CheckMediusRequestResult(position);
}

/* s2_proto 0x43aaf0: new; the clan's place: the variable ClanLadderRanking, and the ladder from there on when it was wanted */
void cbGetClanLadderRanking(int, int, int, MediusClanLadderPositionResponse* response)
{
	if (!CheckMediusCallbackStatus("GetClanLadderRanking", response->StatusCode))
		return;

	ClanLadder_Rank = response->LadderPosition;
	LobbyChangeIntVar("ClanLadderRanking", ClanLadder_Rank);
	ClanLadderVec.m_lowestPosition = ClanLadder_Rank;

	if (strcasecmp(response->MessageID, "GetSurrounding") == 0)
	{
		g_bExecutingClanLadderQuery = false;
		/* ELF quirk kept: from the place itself, not from two above it; so it is not below the list's lowest,
		 * and is only asked for when the list is empty */
		theLobby.GetClanLadderList(ClanLadder_Rank - 2 > 0 ? ClanLadder_Rank : 1, 4);
	}
}

/* s2_proto 0x43aec0: new; how many players, or clans, have a place: the rank and the ladder's end follow it */
void cbGetTotalRankings(int, int, int, MediusGetTotalRankingsResponse* response)
{
	if (!CheckMediusCallbackStatus("GetTotalRankings", response->StatusCode))
		return;

	if (strcmp(response->MessageID, "PlayerTotal") == 0)
	{
		Ladder_Total = response->TotalRankings;
		LadderRankingVec.m_lowestPosition = Ladder_Total;
	}
	else if (strcmp(response->MessageID, "ClanTotal") == 0)
	{
		ClanLadder_Total = response->TotalRankings;
		LobbyChangeIntVar("TotalClans", ClanLadder_Total);
		ClanLadderVec.m_lowestPosition = ClanLadder_Total;
	}
}

/* s2_proto 0x43abe0: new; the rank for a clan's place (-1: the player's clan), as GetLadderRank */
int CZOnlineLobby::GetClanLadderRank(int position)
{
	return RankOfPlace(position == -1 ? ClanLadder_Rank : position, ClanLadder_Total);
}

/* s2_proto 0x43ac80: new; the rank for a place in the ladder (-1: this player's) */
int CZOnlineLobby::GetLadderRank(int position)
{
	return RankOfPlace(position == -1 ? Ladder_Rank : position, Ladder_Total);
}

/* s2_proto 0x43b340: new; the best players; was in line in GetSurroundingLadderPosition and cbGetLadderInfo */
void CZOnlineLobby::LadderTop10(int count)
{
	MediusLadderList_ExtraInfoRequest request;

	LadderRankingTop10Vec.Clear();
	PrepareLadderRequest(request, NULL, 1, count);
	LogMediusRequest(&request, 0x83);
	CheckMediusRequestResult(MediusLadderList_ExtraInfo(&request, cbGetLadderTop10));
}

/* s2_proto 0x43b430: new */
int CZOnlineLobby::GetLowestClanLadderPosition()
{
	return ClanLadderVec.m_lowestPosition;
}

/* s2_proto 0x43b450: new */
int CZOnlineLobby::GetCurrentClanLadderPosition()
{
	return ClanLadderVec.m_currentPosition;
}

/* s2_proto 0x43b8f0: new; a clan added, unless its place is listed */
void ClanLadderDB::Add(const MediusClanLadderListResponse* response)
{
	for (std::vector<ClanLadderItem*>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if (response->LadderPosition == (*it)->LadderPosition)
			return;
	}

	ClanLadderItem* item = new ClanLadderItem(*response);
	m_items.push_back(item);
	if (m_lowestPosition < item->LadderPosition)
		m_lowestPosition = item->LadderPosition;
}

/* a row from the server's record: the clan's tag stands in the player's statistics */
LadderItem::LadderItem(const MediusLadderList_ExtraInfoResponse* response)
{
	PlayerStats stats;
	char tag[32];

	DecodeAccountStats(&stats, response->AccountStats);
	m_position = response->LadderPosition;
	m_name = response->AccountName;
	m_score = response->LadderStat;
	memset(tag, 0, sizeof(tag));
	if (stats.m_clan_description[0] != '\0')
		sprintf(tag, "[%s]", stats.m_clan_description);
	m_description = tag;
}

/* s2_proto 0x43ba50: new; a player added, unless his place is listed; the last place follows */
void LadderRankingDB::Add(const MediusLadderList_ExtraInfoResponse* response)
{
	for (std::vector<LadderItem*>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if (response->LadderPosition == (*it)->m_position)
			return;
	}

	LadderItem* item = new LadderItem(response);
	m_items.push_back(item);
	if (m_lowestPosition < item->m_position)
		m_lowestPosition = item->m_position;
}

/* s2_proto 0x43bbd0: new; the clans dropped; the two positions stay */
void ClanLadderDB::Clear()
{
	LobbyDeleteAll(m_items);
}

/* s2_proto 0x43bcb0: new; the players dropped; the last place stays */
void LadderRankingDB::Clear()
{
	m_currentPosition = 0;
	LobbyDeleteAll(m_items);
}

/* s2_proto 0x43cea0: new */
ClanLadderDB::~ClanLadderDB()
{
	Clear();
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x43c330: new; library instance; std::sort<ClanLadderItem**,compare_clan_ladder> */
/* s2_proto 0x43ca20: new; library instance; std::__sort132<ClanLadderItem**,compare_clan_ladder> */
/* s2_proto 0x43cba0: new; library instance; std::__selection_sort<ClanLadderItem**,compare_clan_ladder> */
/* s2_proto 0x5500a0: new; the unit's static initialiser: the four ladders */
/* s2_proto 0x533d78: new; the string "ClanLadderList" */
/* s2_proto 0x533d90: new; the string "ClanLadderLeaders" */
/* s2_proto 0x533db0: new; the string "GetClanLadderList" */
/* s2_proto 0x533dc8: new; the string "%d" */
/* s2_proto 0x533dd0: new; the string "VALUE" */
/* s2_proto 0x533dd8: new; the string "COLOR" */
/* s2_proto 0x533de0: new; the string "ON_LADDER_REFRESH" */
/* s2_proto 0x533df8: new; the string "GetSurrounding" */
/* s2_proto 0x533e08: new; the string "ClanTotal" */
/* s2_proto 0x533e20: new; the string "GetClanLadderRanking" */
/* s2_proto 0x533e40: new; the string "ClanLadderRanking" */
/* s2_proto 0x533e60: new; the string "GetLadderRanking" */
/* s2_proto 0x533e90: new; the string "LadderMedalOfMerit" */
/* s2_proto 0x533ea8: new; the string "PlayerTotal" */
/* s2_proto 0x533ec0: new; the string "GetTotalRankings" */
/* s2_proto 0x533ed8: new; the string "TotalClans" */
/* s2_proto 0x533ef0: new; the string "GetLadderPosition" */
/* s2_proto 0x533f08: new; the string "GetLadderInfo" */
/* s2_proto 0x533f20: new; the string "GetLadderLeaders" */
/* s2_proto 0x533f38: new; the string "[%s]" */
/* s2_proto 0x558b34: new; std::sort's running number for its pivot */
/* s2_proto 0x558b38: new; std::sort's running number for its pivot */
/* s2_proto 0x559d34: new; g_bExecutingLadderQuery (SOCOM 1: zNetMedius.cpp) */
/* s2_proto 0x5e8d1c: new; theLobby.m_uiv_MediusLadderTop10 */
/* s2_proto 0x5e8d20: new; theLobby.m_uiv_MediusLadderRanking */
/* s2_proto 0x5e8d24: new; theLobby.m_uiv_ClanLadderLeaders */
/* s2_proto 0x5e8d28: new; theLobby.m_uiv_ClanLadderRanking */
/* s2_proto 0x5e8ff0: new; the register record of the destructor of LadderRankingVec */
/* s2_proto 0x5e9018: new; the register record of the destructor of LadderRankingTop10Vec */
/* s2_proto 0x5e9048: new; the register record of the destructor of ClanLadderLeadersVec */
/* s2_proto 0x5e9064: new; ClanLadderLeadersVec's size */
/* s2_proto 0x5e9068: new; ClanLadderLeadersVec's elements */
/* s2_proto 0x5e906c: new; ClanLadderLeadersVec.m_lowestPosition */
/* s2_proto 0x5e9070: new; ClanLadderLeadersVec.m_currentPosition */
/* s2_proto 0x5e9078: new; the register record of the destructor of ClanLadderVec */
/* s2_proto 0x5e9094: new; ClanLadderVec's size */
/* s2_proto 0x5e9098: new; ClanLadderVec's elements */
/* s2_proto 0x5e909c: new; ClanLadderVec.m_lowestPosition */
/* s2_proto 0x5e90a0: new; ClanLadderVec.m_currentPosition */
