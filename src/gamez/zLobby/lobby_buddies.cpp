/* SOCOM 2's lobby_buddies.cpp (the file's name: the user's decision): the player's friends, the players he ignores and
 * those who want to be his friends. The server keeps the lists; the menus show them out of three UI variables */
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "gamez/zReader/zrdr_local.h"

#include "lobby_local.h"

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

/* the ignored players */
class IgnoreDB : public std::vector<MediusIgnoreListResponse*>
{
public:
	~IgnoreDB();

	void Add(const MediusIgnoreListResponse* player);
	void Clear();
	void UpdateUIVar();
};

/* s2_proto 0x5e9420: new; guess: the names of the three lists */
static BuddyDB BuddyVec;

/* s2_proto 0x5e9440: new */
static IgnoreDB IgnoreVec;

/* s2_proto 0x5e9460: new; its UI variable is made with it, empty, before the game runs */
BuddyConfirmationDB BuddyConfirmationVec;

namespace {
/* port: no symbols - in line everywhere */

/* the item with that account id, else NULL */
template <class T> T* LobbyFindAccount(std::vector<T*>& list, int account)
{
	for (typename std::vector<T*>::iterator it = list.begin(); it != list.end(); ++it)
	{
		if ((*it)->AccountID == account)
			return *it;
	}

	return NULL;
}

/* a request about one player made ready */
void LobbyBuddyRequest(MediusBuddyRequest& request, int account)
{
	LobbyRequest(request);
	request.AccountID = account;
}

/* online or not, as the menus' font draws it */
const char* LobbyOnlineSign(int status)
{
	return status == 0 ? "\xaa" : "\xa7";
}
}

/* s2_proto 0x4517d0: new */
BuddyDB::~BuddyDB()
{
	Clear();
}

/* s2_proto 0x451750: new */
IgnoreDB::~IgnoreDB()
{
	Clear();
}

/* s2_proto 0x451730: new; the empty list alone there; the two calls are in line in the static initialiser */
BuddyConfirmationDB::BuddyConfirmationDB()
{
	Clear();
	UpdateUIVar();
}

/* s2_proto 0x4516b0: new */
BuddyConfirmationDB::~BuddyConfirmationDB()
{
	Clear();
}

/* s2_proto 0x4515d0: new */
void BuddyDB::Clear()
{
	LobbyDeleteAll(*this);
}

/* s2_proto 0x4514f0: new */
void IgnoreDB::Clear()
{
	LobbyDeleteAll(*this);
}

/* s2_proto 0x451410: new */
void BuddyConfirmationDB::Clear()
{
	LobbyDeleteAll(*this);
}

/* s2_proto 0x4512a0: new; once per account */
void BuddyDB::Add(const MediusBuddyListResponse* buddy)
{
	if (LobbyFindAccount(*this, buddy->AccountID) == NULL)
		push_back(new MediusBuddyListResponse(*buddy));
}

/* s2_proto 0x451160: new; once per account */
void IgnoreDB::Add(const MediusIgnoreListResponse* player)
{
	if (LobbyFindAccount(*this, player->AccountID) == NULL)
		push_back(new MediusIgnoreListResponse(*player));
}

/* s2_proto 0x451020: new; once per account, and only one with a name */
void BuddyConfirmationDB::Add(const MediusAddToBuddyListFwdConfirmationRequest* request)
{
	if (request == NULL || request->OriginatorAccountName[0] == '\0')
		return;

	for (iterator it = begin(); it != end(); ++it)
	{
		if ((*it)->OriginatorAccountID == request->OriginatorAccountID)
			return;
	}

	push_back(new MediusAddToBuddyListFwdConfirmationRequest(*request));
	UpdateUIVar();
}

/* s2_proto 0x450f40: new */
void BuddyConfirmationDB::Remove(int account)
{
	for (iterator it = begin(); it != end();)
	{
		MediusAddToBuddyListFwdConfirmationRequest* request = *it;

		if (request->OriginatorAccountID == account)
		{
			it = erase(it);
			delete request;
		}
		else
		{
			++it;
		}
	}

	UpdateUIVar();
}

/* s2_proto 0x450e90: new */
MediusBuddyListResponse* BuddyDB::Find(const char* name)
{
	if (name == NULL)
		return NULL;

	for (iterator it = begin(); it != end(); ++it)
	{
		if (strcmp((*it)->AccountName, name) == 0)
			return *it;
	}

	return NULL;
}

/* s2_proto 0x450d00: new; every friend: account, name, online or not, the lobby and the game he is in */
void BuddyDB::UpdateUIVar()
{
	CRdrEditor rdr;
	rdr.push(NULL);

	for (iterator it = begin(); it != end(); ++it)
	{
		MediusBuddyListResponse* buddy = *it;
		char account[64];
		sprintf(account, "%d", buddy->AccountID);
		rdr.push(NULL);
		rdr.addstringnode(account);
		rdr.addstringnode(buddy->AccountName);
		rdr.addstringnode(LobbyOnlineSign(buddy->OnlineState.ConnectStatus));

		if (buddy->OnlineState.ConnectStatus == 0)
		{
			rdr.addstringnode("");
			rdr.addstringnode("");
		}
		else
		{
			rdr.addstringnode(buddy->OnlineState.LobbyName);
			rdr.addstringnode(buddy->OnlineState.GameName);
		}

		rdr.pop();
	}

	rdr.pop();
	theUIVarManager.Add("FriendListVar", NULL, UIVL_TEMPORARY)->Set(&rdr);
}

/* s2_proto 0x450bb0: new; every ignored player: account, name, online or not */
void IgnoreDB::UpdateUIVar()
{
	CRdrEditor rdr;
	rdr.push(NULL);

	for (iterator it = begin(); it != end(); ++it)
	{
		MediusIgnoreListResponse* player = *it;
		char account[64];
		sprintf(account, "%d", player->AccountID);
		rdr.push(NULL);
		rdr.addstringnode(account);
		rdr.addstringnode(player->AccountName);
		rdr.addstringnode(LobbyOnlineSign(player->PlayerStatus));
		rdr.pop();
	}

	rdr.pop();
	theUIVarManager.Add("IgnoreListVar", NULL, UIVL_TEMPORARY)->Set(&rdr);
}

/* s2_proto 0x450a90: new; every player who asked: account, name */
void BuddyConfirmationDB::UpdateUIVar()
{
	CRdrEditor rdr;
	rdr.push(NULL);

	for (iterator it = begin(); it != end(); ++it)
	{
		MediusAddToBuddyListFwdConfirmationRequest* request = *it;
		char account[64];
		sprintf(account, "%d", request->OriginatorAccountID);
		rdr.push(NULL);
		rdr.addstringnode(account);
		rdr.addstringnode(request->OriginatorAccountName);
		rdr.pop();
	}

	rdr.pop();
	theUIVarManager.Add("FriendConfirmationListVar", NULL, UIVL_PERMANENT)->Set(&rdr);
}

/* s2_proto 0x450a20: new */
static void cbGetBuddyList(int, int, int, MediusBuddyListResponse* response)
{
	if (!CheckMediusCallbackStatus("GetBuddyList", response->StatusCode))
	{
		BuddyVec.UpdateUIVar();
		return;
	}

	BuddyVec.Add(response);

	if (response->EndOfList)
		BuddyVec.UpdateUIVar();
}

/* s2_proto 0x4509d0: new; the friends asked for again */
void CZOnlineLobby::GetBuddyList()
{
	BuddyVec.Clear();
	MediusBuddyListRequest request;
	memset(&request, 0, sizeof(request));
	MediusGetBuddyList_ExtraInfo(&request, cbGetBuddyList);
	CheckMediusRequestResult(0); /* ELF quirk kept: not the request's result; so in two more functions here */
}

/* s2_proto 0x450990: new */
static void cbRemoveFromBuddyList(int, int, int, MediusStatusResponse* response)
{
	if (CheckMediusCallbackStatus("RemoveFromBuddyList", response->StatusCode))
		theLobby.GetBuddyList();
}

/* s2_proto 0x450920: new */
void CZOnlineLobby::RemoveFromBuddyList(int account)
{
	MediusBuddyRequest request;
	LobbyBuddyRequest(request, account);
	MediusRemoveFromBuddyList(&request, cbRemoveFromBuddyList);
	CheckMediusRequestResult(0);
}

/* s2_proto 0x450120: new */
static void cbAddToBuddyList(int, int, int, MediusStatusResponse* response)
{
	if (CheckMediusCallbackStatus("AddToBuddyList", response->StatusCode))
		theLobby.GetBuddyList();
}

/* s2_proto 0x450090: new; the player who was asked agreed */
static void cbBuddyListConfirmation(int, int, int, MediusBuddyConfirmationResponse* response)
{
	if (!CheckMediusCallbackStatus("BuddyListConfirmation", response->StatusCode))
		return;

	MediusBuddyRequest request;
	LobbyBuddyRequest(request, response->AccountID);
	CheckMediusRequestResult(MediusAddToBuddyList(&request, cbAddToBuddyList));
}

/* s2_proto 0x450850: new; the player exists: he is asked */
static void cbFindBuddyListPlayerID(int, int, int, MediusFindPlayerResponse* response)
{
	if (!CheckMediusCallbackStatus("FindBuddyListPlayerID", response->StatusCode))
	{
		LobbyEvent("MP_PLAYER_NOT_FOUND");
		return;
	}

	MediusBuddyRequest request;
	LobbyBuddyRequest(request, response->AccountID);
	CheckMediusRequestResult(MediusBuddyGetPermission(&request, cbBuddyListConfirmation));
	LobbyEvent("MP_FRIEND_CONFIRMATION_REQUESTED");
}

/* s2_proto 0x450640: new; asks a player to be a friend; not one who is, who asked himself, or this player */
void CZOnlineLobby::InviteBuddy(const char* name)
{
	bool known = name == NULL || BuddyVec.Find(name) != NULL;

	if (!known)
	{
		for (BuddyConfirmationDB::iterator it = BuddyConfirmationVec.begin(); it != BuddyConfirmationVec.end(); ++it)
		{
			if (strcasecmp((*it)->OriginatorAccountName, name) == 0)
			{
				known = true;
				break;
			}
		}
	}

	if (known || strcasecmp(name, AccountInfo.m_name) == 0)
	{
		LobbyEvent("MP_PLAYER_IS_FRIEND");
		return;
	}

	MediusFindPlayerRequest request;
	LobbyRequest(request);
	strncpy(request.AccountName, name, sizeof(request.AccountName));
	request.SearchType = 1;
	CheckMediusRequestResult(MediusFindPlayer(&request, cbFindBuddyListPlayerID));
}

/* s2_proto 0x4504d0: new; one friend's name, game and lobby for the menus, or nothing */
void CZOnlineLobby::SetFriendInfo(int account)
{
	CUIVariable* name = theUIVarManager.Add("FriendInfoName", NULL, UIVL_TEMPORARY);
	CUIVariable* game = theUIVarManager.Add("FriendInfoGame", NULL, UIVL_TEMPORARY);
	CUIVariable* lobby = theUIVarManager.Add("FriendInfoLobby", NULL, UIVL_TEMPORARY);
	MediusBuddyListResponse* buddy = LobbyFindAccount(BuddyVec, account);

	if (buddy != NULL)
	{
		*name = buddy->AccountName;
		*game = buddy->OnlineState.GameName;
		*lobby = buddy->OnlineState.LobbyName;
	}
	else
	{
		*name = "";
		*game = "";
		*lobby = "";
	}
}

/* s2_proto 0x450490: new */
static void cbRemoveFromIgnoreList(int, int, int, MediusStatusResponse* response)
{
	if (CheckMediusCallbackStatus("RemoveFromIgnoreList", response->StatusCode))
		theLobby.GetIgnoreList();
}

/* s2_proto 0x4503b0: new */
void CZOnlineLobby::RemoveFromIgnoreList(int account)
{
	if (LobbyFindAccount(IgnoreVec, account) == NULL)
		return;

	MediusBuddyRequest request;
	LobbyBuddyRequest(request, account);
	CheckMediusRequestResult(MediusRemoveFromIgnoreList(&request, cbRemoveFromIgnoreList));
}

/* s2_proto 0x450340: new */
static void cbGetIgnoreList(int, int, int, MediusIgnoreListResponse* response)
{
	if (!CheckMediusCallbackStatus("GetIgnoreList", response->StatusCode))
	{
		IgnoreVec.UpdateUIVar();
		return;
	}

	IgnoreVec.Add(response);

	if (response->EndOfList)
		IgnoreVec.UpdateUIVar();
}

/* s2_proto 0x4502d0: new; the ignored players asked for again */
void CZOnlineLobby::GetIgnoreList()
{
	IgnoreVec.Clear();
	MediusIgnoreListRequest request;
	LobbyRequest(request);
	CheckMediusRequestResult(MediusGetIgnoreList(&request, cbGetIgnoreList));
}

/* s2_proto 0x450290: new */
static void cbAddToIgnoreList(int, int, int, MediusStatusResponse* response)
{
	if (CheckMediusCallbackStatus("AddToIgnoreList", response->StatusCode))
		theLobby.GetIgnoreList();
}

/* s2_proto 0x4501e0: new */
static void cbFindIgnoreListPlayerID(int, int, int, MediusAccountGetIDResponse* response)
{
	if (!CheckMediusCallbackStatus("FindIgnoreListPlayerID", response->StatusCode))
	{
		LobbyEvent("MP_PLAYER_NOT_FOUND");
		return;
	}

	MediusBuddyRequest request;
	LobbyBuddyRequest(request, response->AccountID);
	CheckMediusRequestResult(MediusAddToIgnoreList(&request, cbAddToIgnoreList));
}

/* s2_proto 0x450160: new */
void CZOnlineLobby::AddToIgnoreList(const char* name)
{
	if (name == NULL)
		return;

	MediusAccountGetIDRequest request;
	LobbyRequest(request);
	strncpy(request.AccountName, name, sizeof(request.AccountName));
	CheckMediusRequestResult(MediusAccountGetID(&request, cbFindIgnoreListPlayerID));
}

/* s2_proto 0x450020: new */
void CZOnlineLobby::AddToBuddyList(int account)
{
	MediusBuddyRequest request;
	LobbyBuddyRequest(request, account);
	CheckMediusRequestResult(MediusAddToBuddyList(&request, cbAddToBuddyList));
}

/* s2_proto 0x450010: new; the player who asked gets no answer */
void CZOnlineLobby::DeclineBuddy(int account)
{
	BuddyConfirmationVec.Remove(account);
}

/* s2_proto 0x44ffa0: new; yes to the player who asked */
void CZOnlineLobby::ConfirmBuddy(int account)
{
	MediusBuddyAddConfirmationRequest request;
	LobbyRequest(request);
	request.AccountID = account;
	MediusBuddyAddConfirmation(&request);
	BuddyConfirmationVec.Remove(account);
	CheckMediusRequestResult(0);
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x550510: new; the unit's static initialiser: the two lists, and the third with its UI variable */
/* s2_proto 0x535710: new; the string "MP_FRIEND_CONFIRMATION_REQUESTED" */
/* s2_proto 0x535740: new; the string "BuddyListConfirmation" */
/* s2_proto 0x535758: new; the string "AddToBuddyList" */
/* s2_proto 0x535770: new; the string "FindIgnoreListPlayerID" */
/* s2_proto 0x535790: new; the string "MP_PLAYER_NOT_FOUND" */
/* s2_proto 0x5357b0: new; the string "AddToIgnoreList" */
/* s2_proto 0x5357c0: new; the string "GetIgnoreList" */
/* s2_proto 0x5357d0: new; the string "RemoveFromIgnoreList" */
/* s2_proto 0x5357e8: new; the string "FriendInfoName" */
/* s2_proto 0x5357f8: new; the string "FriendInfoGame" */
/* s2_proto 0x535810: new; the string "FriendInfoLobby" */
/* s2_proto 0x535820: new; the string "" */
/* s2_proto 0x535830: new; the string "MP_PLAYER_IS_FRIEND" */
/* s2_proto 0x535850: new; the string "FindBuddyListPlayerID" */
/* s2_proto 0x535870: new; the string "RemoveFromBuddyList" */
/* s2_proto 0x535888: new; the string "GetBuddyList" */
/* s2_proto 0x535898: new; the string "%d" */
/* s2_proto 0x5358a0: new; the string "FriendConfirmationListVar" */
/* s2_proto 0x5358c0: new; the string "\\xaa" */
/* s2_proto 0x5358c8: new; the string "\\xa7" */
/* s2_proto 0x5358d0: new; the string "IgnoreListVar" */
/* s2_proto 0x5358e0: new; the string "FriendListVar" */
/* s2_proto 0x5e9410: new; the register record of the destructor of BuddyVec */
/* s2_proto 0x5e9424: new; BuddyVec's size */
/* s2_proto 0x5e9428: new; BuddyVec's elements */
/* s2_proto 0x5e9430: new; the register record of the destructor of IgnoreVec */
/* s2_proto 0x5e9444: new; IgnoreVec's size */
/* s2_proto 0x5e9448: new; IgnoreVec's elements */
/* s2_proto 0x5e9450: new; the register record of the destructor of BuddyConfirmationVec */
/* s2_proto 0x5e9464: new; BuddyConfirmationVec's size */
/* s2_proto 0x5e9468: new; BuddyConfirmationVec's elements */
