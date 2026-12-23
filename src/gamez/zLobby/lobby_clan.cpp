/* SOCOM 2's lobby_clan.cpp (the file's name: the user's decision): the player's clan. What SOCOM 1 had of it stands in
 * gamez/zNetwork/zNetMedius.cpp; here are the leader's messages, the lists, the clan's rating and the clan games.
 * The leader's functions work with what the menus show: a member is named by his account id, a message by its own */
#include <algorithm>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "gamez/zReader/zrdr_local.h"
#include "gamez/zValve/zvalve.h"

#include "lobby_local.h"

/* s2_proto 0x5e8fe0: new */
ClanMessageDB ClanMessageVec;

/* s2_proto 0x559d0c: new */
int Clan_Rating;

/* 0x559d14 (s2): how the game is for a clan: 0 not, 3 for it alone, 4 for both sides. guess: the name */
static signed char g_cCreateGameClanType;

/* s2_proto 0x436090: new */
bool CanInviteMorePlayersToClan()
{
	return ClanMemberVec.m_items.size() + ClanInvitationVec.m_items.size() < 16;
}

/* s2_proto 0x4360b0: new; its only caller, the menu command, does nothing with the member */
ClanMemberItem* CZOnlineLobby::FindClanMember(const char* name)
{
	return ClanMemberVec.Find(name);
}

/* s2_proto 0x4360c0: new */
void CZOnlineLobby::DeleteClanMessage(int id)
{
	if (id == -1)
		return;

	MediusDeleteClanMessageRequest request;
	LobbyRequest(request);
	request.ClanMessageID = id;
	MediusDeleteClanMessage(&request, cbDeleteClanMessage);
	CheckMediusRequestResult(0); /* ELF quirk kept: not the request's result */
}

/* s2_proto 0x436130: new */
void cbDeleteClanMessage(int, int, int, MediusStatusResponse* response)
{
	if (CheckMediusCallbackStatus("DeleteClanMessage", response->StatusCode))
		theLobby.GetLeaderMessages();
}

/* s2_proto 0x436170: new; the empty message (-1) of the leader's list becomes a new one */
void CZOnlineLobby::ModifyClanMessage(int id, const char* text)
{
	if (text == NULL || text[0] == '\0')
	{
		LobbyEvent("CLAN_MESSAGE_EMPTY");
		return;
	}

	if (id == -1)
	{
		SendClanMessage(text); /* in line in the ELF */
		return;
	}

	MediusGetAllClanMessagesResponse* message = NULL;

	for (std::vector<MediusGetAllClanMessagesResponse*>::iterator it = ClanMessageVec.m_items.begin(); it != ClanMessageVec.m_items.end(); ++it)
	{
		if (id == (*it)->ClanMessageID)
		{
			message = *it;
			break;
		}
	}

	if (message == NULL)
	{
		LobbyEvent("CLAN_MESSAGE_ID_ERR");
		return;
	}

	MediusModifyClanMessageRequest request;
	LobbyRequest(request);
	request.ClanMessageID = id;
	strncpy(request.Message, text, sizeof(request.Message)); /* port: the ELF copies 200 bytes whatever the text's length */
	MediusModifyClanMessage(&request, cbModifyClanMessage);
	CheckMediusRequestResult(0); /* ELF quirk kept: not the request's result */
}

/* s2_proto 0x436380: new */
void cbModifyClanMessage(int, int, int, MediusStatusResponse* response)
{
	if (CheckMediusCallbackStatus("ModifyClanMessage", response->StatusCode))
		theLobby.GetLeaderMessages();
}

/* s2_proto 0x4363c0: new; asked for whatever the lobby's state */
void CZOnlineLobby::GetLeaderMessages()
{
	ClanMessageVec.Clear();

	MediusPageRequest request;
	LobbyRequest(request);
	request.Start = 1;
	request.PageSize = 999;
	CheckMediusRequestResult(MediusGetAllClanMessages(&request, cbGetLeaderMessages));
}

/* s2_proto 0x436440: new; one message per call */
void cbGetLeaderMessages(int, int, int, MediusGetAllClanMessagesResponse* response)
{
	if (!CheckMediusCallbackStatus("GetLeaderMessages", response->StatusCode))
	{
		UpdateClanLeaderMessages();
		return;
	}

	ClanMessageVec.Add(response);

	if (response->EndOfList)
		UpdateClanLeaderMessages();
}

/* s2_proto 0x4364b0: new; "ClanLeaderMessages": (id, text, "Message <number>:") each, and an empty one while there are
 * fewer than five */
void UpdateClanLeaderMessages()
{
	CRdrEditor rdr;
	rdr.push(NULL);
	char text[512];
	int number = 1;

	for (std::vector<MediusGetAllClanMessagesResponse*>::iterator it = ClanMessageVec.m_items.begin(); it != ClanMessageVec.m_items.end(); ++it)
	{
		rdr.push(NULL);
		sprintf(text, "%d", (*it)->ClanMessageID);
		rdr.addstringnode(text);
		rdr.addstringnode((*it)->Message);
		sprintf(text, "Message %d:", number);
		rdr.addstringnode(text);
		rdr.pop();
		number++;
	}

	if (ClanMessageVec.m_items.size() < 5)
	{
		rdr.push(NULL);
		rdr.addstringnode("-1");
		rdr.addstringnode(" ");
		sprintf(text, "Message %d:", number);
		rdr.addstringnode(text);
		rdr.pop();
	}

	rdr.pop();
	theUIVarManager.Add("ClanLeaderMessages", NULL, UIVL_TEMPORARY)->Set(&rdr);
}

/* s2_proto 0x436660: new; a message the list has already is not added again */
void ClanMessageDB::Add(const MediusGetAllClanMessagesResponse* response)
{
	if (response == NULL)
		return;

	for (std::vector<MediusGetAllClanMessagesResponse*>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if ((*it)->ClanMessageID == response->ClanMessageID)
			return;
	}

	m_items.push_back(new MediusGetAllClanMessagesResponse(*response));
}

/* s2_proto 0x4367a0: new */
void ClanMessageDB::Clear()
{
	LobbyDeleteAll(m_items);
}

/* s2_proto 0x437fa0: new; the clan's rating (the eight best members' mean, 0 for fewer than eight) sent to the ladder */
void UpdateClanRanking(CZOnlineLobby*)
{
	Clan_Rating = 0;

	if (ClanMemberVec.m_items.size() > 7)
	{
		std::sort(ClanMemberVec.m_items.begin(), ClanMemberVec.m_items.end(), compare_clan_member());
		int count = 8;

		for (std::vector<ClanMemberItem*>::iterator it = ClanMemberVec.m_items.begin(); it != ClanMemberVec.m_items.end(); ++it)
		{
			if (count-- > 0)
				Clan_Rating += (*it)->LadderStat;
		}

		Clan_Rating /= 8;
	}

	MediusUpdateLadderStatsWideRequest request;
	memset(&request, 0, sizeof(request)); /* no session key */
	request.LadderType = 1;
	request.Stats[0] = Clan_Rating;
	CheckMediusRequestResult(MediusUpdateLadderStatsWide(&request, cbUpdateClanRanking));
}

/* s2_proto 0x4380e0: new */
void cbUpdateClanRanking(int, int, int, MediusStatusResponse* response)
{
	CheckMediusCallbackStatus("MediusUpdateClanRanking", response->StatusCode);
}

/* s2_proto 0x4381c0: new; the answer for the clan forgotten, with the lobby's lists. guess: the name */
void ResetClanCallback()
{
	ClanCallbackExecuted = 0;
}

/* the list half of 0x438f60 (s2) (its mark is the item's constructor's, lobby_local.h) */
void ClanInvitationsDB::Add(MediusGetClanInvitationsSentResponse* response)
{
	for (std::vector<ClanInvitationItem*>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if ((*it)->m_accountID == response->AccountID)
			return;
	}

	m_items.push_back(new ClanInvitationItem(response));
}

/* s2_proto 0x439090: new */
void ClanInvitationsDB::Clear()
{
	LobbyDeleteAll(m_items);
}

/* the list half of 0x439170 (s2) (its mark is the item's constructor's, lobby_local.h) */
void InvitationsDB::Add(MediusCheckMyClanInvitationsResponse* response)
{
	for (std::vector<InvitationItem*>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if ((*it)->m_clanInvitationID == response->ClanInvitationID)
			return;
	}

	m_items.push_back(new InvitationItem(response));
}

/* s2_proto 0x4392b0: new */
void InvitationsDB::Clear()
{
	LobbyDeleteAll(m_items);
}

/* s2_proto 0x439390: new; the menus name a member by his account id. A name no member has is read as a number too */
ClanMemberItem* ClanMemberDB::Find(const char* name)
{
	if (name == NULL || name[0] == '\0')
		return NULL;

	for (std::vector<ClanMemberItem*>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if (strcasecmp((*it)->AccountName, name) == 0)
			return *it;
	}

	return FindAccount(atoi(name)); /* in line in the ELF */
}

ClanMemberItem* ClanMemberDB::FindAccount(int account)
{
	for (std::vector<ClanMemberItem*>::iterator it = m_items.begin(); it != m_items.end(); ++it)
	{
		if (account == (*it)->AccountID)
			return *it;
	}

	return NULL;
}

/* s2_proto 0x4394c0: new; a member the list has already is not added again */
void ClanMemberDB::Add(const MediusClanMemberInfoResponse* response)
{
	if (FindAccount(response->AccountID) == NULL) /* in line in the ELF */
		m_items.push_back(new ClanMemberItem(*response));
}

/* s2_proto 0x439670: new */
void ClanMemberDB::Clear()
{
	LobbyDeleteAll(m_items);
}

/* s2_proto 0x439750: new; whether the game is the own clan's */
bool IsClanGame()
{
	return StoredClanInfo.ClanID == g_iCreateGameClanAffiliation;
}

/* s2_proto 0x439770: new */
void SetClanGame(CValve* affiliation)
{
	int type = affiliation->m_value;

	if (type >= 1 && type <= 4)
	{
		g_cCreateGameClanType = type;
		g_iCreateGameClanAffiliation = StoredClanInfo.ClanID;
	}
	else
	{
		g_iCreateGameClanAffiliation = 0;
		g_cCreateGameClanType = 0;
	}
}

/* s2_proto 0x439820: new */
void ResetTeamGame()
{
	g_iCreateGameClanAffiliation = 0;
	g_cCreateGameClanType = 0;
}

/* the type in a game's clan word: its upper four bits (port: no symbol - in line in the next and in DecodeTeamGame) */
static int TeamGameType(u32 code)
{
	switch (code & 0xf0000000)
	{
	case 0xd0000000: return 4;
	case 0xc0000000: return 3;
	case 0xb0000000: return 2;
	case 0xa0000000: return 1;
	}

	return 0;
}

/* s2_proto 0x439830: new; whether a game with that clan word lets this player in: only the third type is closed to
 * other clans */
bool IsClanGameOpen(u32 code)
{
	return TeamGameType(code) != 3 || (int)(code & 0x0fffffff) == StoredClanInfo.ClanID;
}

/* s2_proto 0x4398d0: new */
signed char GetTeamGameType()
{
	return g_cCreateGameClanType;
}

/* s2_proto 0x4398e0: new; a game's clan word as the server keeps it: the clan's id with the type above it */
u32 EncodeTeamGame()
{
	switch (g_cCreateGameClanType)
	{
	case 4: return g_iCreateGameClanAffiliation | 0xd0000000;
	case 3: return g_iCreateGameClanAffiliation | 0xc0000000;
	case 2: return g_iCreateGameClanAffiliation | 0xb0000000;
	case 1: return g_iCreateGameClanAffiliation | 0xa0000000;
	}

	return 0;
}

/* s2_proto 0x439980: new; the other way, for a game this player joins */
void DecodeTeamGame(u32 code)
{
	g_iCreateGameClanAffiliation = code & 0x0fffffff;
	g_cCreateGameClanType = TeamGameType(code);
}

/* s2_proto 0x43a280: new */
ClanMessageDB::~ClanMessageDB()
{
	Clear(); /* in line in the ELF */
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x439a10: new; library instance; std::sort<ClanMemberItem**,compare_clan_member> */
/* s2_proto 0x439f80: new; library instance; std::__sort132<ClanMemberItem**,compare_clan_member> */
/* s2_proto 0x43a100: new; library instance; std::__selection_sort<ClanMemberItem**,compare_clan_member> */
/* s2_proto 0x54ffb0: new; the unit's static initialiser: the four lists */
/* s2_proto 0x5336b0: new; the string "DeleteClanMessage" */
/* s2_proto 0x5336d0: new; the string "CLAN_MESSAGE_EMPTY" */
/* s2_proto 0x5336f0: new; the string "CLAN_MESSAGE_ID_ERR" */
/* s2_proto 0x533710: new; the string "ModifyClanMessage" */
/* s2_proto 0x533730: new; the string "GetLeaderMessages" */
/* s2_proto 0x533748: new; the string "%d" */
/* s2_proto 0x533750: new; the string "Message %d:" */
/* s2_proto 0x533760: new; the string "-1" */
/* s2_proto 0x533768: new; the string " " */
/* s2_proto 0x533770: new; the string "ClanLeaderMessages" */
/* s2_proto 0x533788: new; the string "" */
/* s2_proto 0x533790: new; the string "MediusDisbandClan" */
/* s2_proto 0x533800: new; the string "MP_DISBAND_CLAN_FAILURE" */
/* s2_proto 0x533820: new; the string "MemberListRequest" */
/* s2_proto 0x533838: new; the string "VALUE" */
/* s2_proto 0x533840: new; the string "\\xaa" */
/* s2_proto 0x533848: new; the string "\\xa7" */
/* s2_proto 0x533850: new; the string "(Leader)"; the roster had "DISABLED" (0x471850) for him before */
/* s2_proto 0x533860: new; the string "ClanRating" */
/* s2_proto 0x533870: new; the string "MediusGetClanInvitationsSent" */
/* s2_proto 0x533910: new; the string "ClanInviteRevokeHack" */
/* s2_proto 0x533930: new; the string "MediusAddPlayerToClan" */
/* s2_proto 0x533970: new; the string "MediusRevokePlayerInvitation" */
/* s2_proto 0x533990: new; the string "MP_PLAYER_IS_LEADER" */
/* s2_proto 0x5339b0: new; the string "MediusRemovePlayerFromClan" */
/* s2_proto 0x533a00: new; the string "MP_PLAYER_ALREADY_MEMBER" */
/* s2_proto 0x533a40: new; the string "MediusGetPlayerForInvitation" */
/* s2_proto 0x533a80: new; the string "MediusInvitePlayerToClanInvitation" */
/* s2_proto 0x533ab0: new; the string "MP_FILTER_FAILURE" */
/* s2_proto 0x533ad0: new; the string "MediusCreateClan" */
/* s2_proto 0x533b10: new; the string "Clan_Description" */
/* s2_proto 0x533b48: new; the string "%.3d%.12d%s" */
/* s2_proto 0x533b80: new; the string "MediusUpdateClanStats" */
/* s2_proto 0x533ba0: new; the string "MediusUpdateClanRanking" */
/* s2_proto 0x533bc0: new; the string "TransferClanLeadership" */
/* s2_proto 0x533be0: new; the string "MP_LEADERSHIP_TRANSFER_SUCCESS" */
/* s2_proto 0x533c00: new; the string "SendClanMessage" */
/* s2_proto 0x533c40: new; the string "Retrieving messages from server..." */
/* s2_proto 0x533c70: new; the string "GetMyClanMessages" */
/* s2_proto 0x533c88: new; the string "\\n" */
/* s2_proto 0x533c90: new; the string "No clan messages." */
/* s2_proto 0x533cc0: new; the string "CheckMyClanInvitations" */
/* s2_proto 0x533d00: new; the string "RespondToClanInvitation" */
/* s2_proto 0x533d18: new; the string "GetMyClans" */
/* s2_proto 0x533d30: new; the string "MP_MEDIUS_BECAME_LEADER" */
/* s2_proto 0x533d50: new; the string "MP_CLAN_DISBANDED" */
/* s2_proto 0x533d68: new; the string "QuitClan" */
/* s2_proto 0x558b2c: new; std::sort's running number for its pivot */
/* s2_proto 0x5e8d0c: new; theLobby.m_uiv_ClanMessages */
/* s2_proto 0x5e8d10: new; theLobby.m_uiv_MediusMyInvites */
/* s2_proto 0x5e8d14: new; theLobby.m_uiv_ClanInvitations */
/* s2_proto 0x5e8d18: new; theLobby.m_uiv_ClanRoster */
/* s2_proto 0x5e8d30: new; theLobby.m_uiv_ClanNameVar */
/* s2_proto 0x5e8f90: new; the register record of the destructor of ClanInvitationVec */
/* s2_proto 0x5e8fb0: new; the register record of the destructor of ClanMemberVec */
/* s2_proto 0x5e8fd0: new; the register record of the destructor of ClanMessageVec */
/* s2_proto 0x5e8fe4: new; ClanMessageVec's size */
/* s2_proto 0x5e8fe8: new; ClanMessageVec's elements */
