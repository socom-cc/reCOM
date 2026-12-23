/* Functional port lane: offline stand-ins for the online functions SOCOM 2's menus call (zanim_menu.cpp) and that
 * gamez/zLobby and gamez/zFTS do not have yet. Not the game's code; nothing here is evidence for the matching
 * lane. The servers are gone and the port has no network: nothing connects, every list is empty, every question
 * is answered with no. Each goes away when its module gets the real function. */
/* This directory is compiled without src/ in its include path, so the classes of zfts.h and znet.h are declared here
 * with the functions below only. None of these touches a member. */
class C2D;

class CZOnlineLobby
{
public:
	bool CanJoinRoom(const char *);
	bool HasSpectatorPassword(const char *);
	bool GameRejectsRank(const char *);
	bool ClanGameClosed(const char *);
	void GetPlayerInfo(const char *, int);
	void GetClanRanking(bool);
	void GetClanLadderLeaders(int);
	void GetClanLadderList(int, int);
	int GetCurrentClanLadderPosition();
	int GetLowestClanLadderPosition();
	void LadderTop10(int);
};

class CZPersonaState
{
public:
	static int SetRadioChannel(int);
	static void SetJoinRound(int);
};

/* gamez/zLobby: lobby_lan.cpp, lobby_roomlist.cpp */
bool LanOpenGameList() { return false; }
void LanCloseGameList() {}
bool LanRefreshGameList(C2D *) { return false; }
void LanCreateGame() {}
bool LanJoinGame(const char *) { return false; }
bool LanGameHasPassword(const char *) { return false; }
void UpdateGameInfoDetails(CZOnlineLobby *, const char *) {}
void UpdateLocalGameInfoDetails(CZOnlineLobby *) {}

/* gamez/zLobby: CZOnlineLobby */
bool CZOnlineLobby::CanJoinRoom(const char *) { return false; }
bool CZOnlineLobby::HasSpectatorPassword(const char *) { return false; }
bool CZOnlineLobby::GameRejectsRank(const char *) { return false; }
bool CZOnlineLobby::ClanGameClosed(const char *) { return false; }
void CZOnlineLobby::GetPlayerInfo(const char *, int) {}
void CZOnlineLobby::GetClanRanking(bool) {}
void CZOnlineLobby::GetClanLadderLeaders(int) {}
void CZOnlineLobby::GetClanLadderList(int, int) {}
int CZOnlineLobby::GetCurrentClanLadderPosition() { return 0; }
int CZOnlineLobby::GetLowestClanLadderPosition() { return 0; }
void CZOnlineLobby::LadderTop10(int) {}

/* gamez/zFTS: fts_net_persona.cpp, fts_remote.cpp. The voice channel, the round a player joins and the clan game's sides */
int CZPersonaState::SetRadioChannel(int channel) { return channel; }
void CZPersonaState::SetJoinRound(int) {}
void NetSendSwapSides() {}
