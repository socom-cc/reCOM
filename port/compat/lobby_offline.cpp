/* Functional port lane: offline stand-ins for the online functions SOCOM 2's menus call (zanim_menu.cpp) and that
 * gamez/zLobby, gamez/zNetwork and gamez/zFTS do not have yet. Not the game's code; nothing here is evidence for the matching
 * lane. The servers are gone and the port has no network: nothing connects, every list is empty, every question
 * is answered with no. Each goes away when its module gets the real function. */
#include "../../src/gamez/zLobby/zlobby.h"

/* This directory is compiled without src/ in its include path, so the classes of zfts.h and znet.h are declared here
 * with the functions below only. None of these touches a member. */
class CVoiceFont;
class C2DAnimCmdHdr;

class CZOnlineLobby
{
public:
	void RegisterUIVariables();
	bool CanJoinRoom(const char *);
	bool HasSpectatorPassword(const char *);
	bool GameRejectsRank(const char *);
	bool ClanGameClosed(const char *);
	bool IsJoiningAsSpectator();
	void FindClanMember(const char *);
	void GetPlayerInfo(const char *, int);
	void GetLeaderMessages();
	void ModifyClanMessage(int, const char *);
	void DeleteClanMessage(int);
	void GetClanRanking(bool);
	void GetClanLadderLeaders(int);
	void GetClanLadderList(int, int);
	int GetCurrentClanLadderPosition();
	int GetLowestClanLadderPosition();
	void LadderTop10(int);
	void GetBuddyList();
	void AddToBuddyList(int);
	void RemoveFromBuddyList(int);
	void InviteBuddy(const char *);
	void ConfirmBuddy(int);
	void DeclineBuddy(int);
	void SetFriendInfo(int);
	void GetIgnoreList();
	void AddToIgnoreList(const char *);
	void RemoveFromIgnoreList(int);
};

class CZPersonaState
{
public:
	static int SetRadioChannel(int);
	static void SetJoinRound(int);
};

class CZNetwork
{
public:
	struct NetCheckJoinInfo { int m_unk_00[2]; int m_joined; int m_unk_0c; };
	void zNetStartThread();
	bool zNetIsThreadDone();
	void zNetStopThread();
	void zNetCheckJoin(NetCheckJoinInfo *);
	int zNetHost(void (*)(int, int, const char *), void (*)(int, int, const char *));
};

class CZNetVoice
{
public:
	void DisableVoiceFont(bool);
	void SetVoiceFont(const CVoiceFont *);
	void UpdateTalkingValve();
	int ChannelClient();
};

/* gamez/zLobby: lobby_lan.cpp, lobby_medius.cpp, lobby_clan.cpp, lobby_roomlist.cpp */
bool LanOpenGameList() { return false; }
void LanCloseGameList() {}
bool LanRefreshGameList(C2D *) { return false; }
void LanCreateGame() {}
bool LanJoinGame(const char *) { return false; }
bool LanGameHasPassword(const char *) { return false; }
unsigned char LobbyInitialize() { return 0; }
signed char GetTeamGameType() { return 0; }
bool CanInviteMorePlayersToClan() { return false; }
void UpdateGameInfoDetails(CZOnlineLobby *, const char *) {}
void UpdateLocalGameInfoDetails(CZOnlineLobby *) {}

/* gamez/zLobby: lobby_file.cpp */
CZUniversInformationServer theUniverse;

void CZUniversInformationServer::CAcctDB::UpdateAccount(const char *, int, const char *, const char *, const char *, bool) {}
const char *CZUniversInformationServer::CAcctDB::GetName(const char *, int, int) { return 0; }
const char *CZUniversInformationServer::CAcctDB::GetPassword(const char *, int, int) { return 0; }
const char *CZUniversInformationServer::CAcctDB::GetTown(const char *, int, int) { return 0; }
signed char CZUniversInformationServer::CAcctDB::GetGender(const char *, int, int) { return 0; }
void *CZUniversInformationServer::CAcctDB::FindAccount(const char *, int, const char *) { return 0; }
void CZUniversInformationServer::CAcctDB::Remove(const char *, int, int) {}
int CZUniversInformationServer::CAcctDB::GetPersonaIndex(const char *, int, const char *) { return -1; }
int CZUniversInformationServer::CAcctDB::GetPersonaCount(const char *, int) { return 0; }
void CZUniversInformationServer::CAcctDB::SetProfile(const char *, int, const char *, const char *, const CProfile *, int) {}
const CZUniversInformationServer::CProfile *CZUniversInformationServer::CAcctDB::FindProfile(const char *, int, const char *, const char *, int) { return 0; }
bool CZUniversInformationServer::VerifyPatchLevel(const char *) { return true; } /* nothing to download */
const char *CZUniversInformationServer::GetPatchServerURL(const char *) { return ""; }
const char *CZUniversInformationServer::GetServerHost(const char *) { return ""; }
int CZUniversInformationServer::GetServerPort(const char *) { return 0; }
const char *CZUniversInformationServer::GetServerDescription(int) { return ""; }
const char *CZUniversInformationServer::GetServerName(int) { return ""; }
const char *CZUniversInformationServer::GetUniverseNews(int) { return ""; }
int CZUniversInformationServer::GetUniverseNewsCount() { return 0; }

/* gamez/zLobby: CZOnlineLobby */
void CZOnlineLobby::RegisterUIVariables() {}
bool CZOnlineLobby::CanJoinRoom(const char *) { return false; }
bool CZOnlineLobby::HasSpectatorPassword(const char *) { return false; }
bool CZOnlineLobby::GameRejectsRank(const char *) { return false; }
bool CZOnlineLobby::ClanGameClosed(const char *) { return false; }
bool CZOnlineLobby::IsJoiningAsSpectator() { return false; }
void CZOnlineLobby::FindClanMember(const char *) {}
void CZOnlineLobby::GetPlayerInfo(const char *, int) {}
void CZOnlineLobby::GetLeaderMessages() {}
void CZOnlineLobby::ModifyClanMessage(int, const char *) {}
void CZOnlineLobby::DeleteClanMessage(int) {}
void CZOnlineLobby::GetClanRanking(bool) {}
void CZOnlineLobby::GetClanLadderLeaders(int) {}
void CZOnlineLobby::GetClanLadderList(int, int) {}
int CZOnlineLobby::GetCurrentClanLadderPosition() { return 0; }
int CZOnlineLobby::GetLowestClanLadderPosition() { return 0; }
void CZOnlineLobby::LadderTop10(int) {}
void CZOnlineLobby::GetBuddyList() {}
void CZOnlineLobby::AddToBuddyList(int) {}
void CZOnlineLobby::RemoveFromBuddyList(int) {}
void CZOnlineLobby::InviteBuddy(const char *) {}
void CZOnlineLobby::ConfirmBuddy(int) {}
void CZOnlineLobby::DeclineBuddy(int) {}
void CZOnlineLobby::SetFriendInfo(int) {}
void CZOnlineLobby::GetIgnoreList() {}
void CZOnlineLobby::AddToIgnoreList(const char *) {}
void CZOnlineLobby::RemoveFromIgnoreList(int) {}

/* gamez/zFTS: fts_net_persona.cpp, fts_remote.cpp. The voice channel, the round a player joins and the clan game's sides */
int CZPersonaState::SetRadioChannel(int channel) { return channel; }
void CZPersonaState::SetJoinRound(int) {}
void NetSendSwapSides() {}

/* gamez/zNetwork: zNetDme.cpp. SOCOM 2 starts the network in a thread of its own; here it is done at once */
void CZNetwork::zNetStartThread() {}
bool CZNetwork::zNetIsThreadDone() { return true; }
void CZNetwork::zNetStopThread() {}
int CZNetwork::zNetHost(void (*)(int, int, const char *), void (*)(int, int, const char *)) { return 1; }

void CZNetwork::zNetCheckJoin(NetCheckJoinInfo *info)
{
	info->m_unk_00[0] = 0;
	info->m_unk_00[1] = 0;
	info->m_joined = 0;
}

/* gamez/zNetwork: zNetVoice.cpp. There is no voice chat, so no channel is ever busy */
void CZNetVoice::UpdateTalkingValve() {}
int CZNetVoice::ChannelClient() { return 256; } /* nobody */
void CZNetVoice::DisableVoiceFont(bool) {}
void CZNetVoice::SetVoiceFont(const CVoiceFont *) {}

/* gamez/zLobby: lobby_file.cpp, the command "GetServerList" (0x449680 (s2)): asks for the list and is done when it came; here there is none */
unsigned char UIGetServerList(C2DAnimCmdHdr *, float *) { return true; }
