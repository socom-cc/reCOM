/* gamez/zLobby, SOCOM 2's online lobby in a module of its own: only what zAnim's menus call. The LAN games and
 * the servers' information are new in SOCOM 2 and not written yet (zLobby's part); the port has no network and
 * answers for them in port/compat/lobby_offline.cpp. guess: this header's name */
#ifndef ZLOBBY_H
#define ZLOBBY_H

/* no other header of the game here: lobby_offline.cpp is compiled without src/ in its include path */
#include <tamtypes.h> /* port: u8, u16 */

class C2D;
class CZOnlineLobby;

/* lobby_lan.cpp. In SOCOM 2 all seven get the LAN list's object at 0x559d94 (s2) as first argument */
bool ComeFromLan(); /* 0x452710 (s2) */
bool LanOpenGameList(); /* 0x452510 (s2) */
void LanCloseGameList(); /* 0x4524d0 (s2) */
bool LanRefreshGameList(C2D* list); /* 0x4523b0 (s2) */
void LanCreateGame(); /* 0x452040 (s2) */
bool LanJoinGame(const char* name); /* 0x451ad0 (s2) */
bool LanGameHasPassword(const char* name); /* 0x451850 (s2) */

/* lobby_medius.cpp, lobby_clan.cpp, lobby_game.cpp, lobby_roomlist.cpp */
unsigned char LobbyInitialize(); /* 0x44fe70 (s2) */
signed char GetTeamGameType(); /* 0x4398d0 (s2): the type of the clan game, as CMissionEntry's m_type */
bool CanInviteMorePlayersToClan(); /* 0x436090 (s2): fewer than 16 members and invited players */
bool IsSwitchTeamsOK(); /* 0x447bd0 (s2). name: guess, from the menu command that asks it */
void UpdateGameInfoDetails(CZOnlineLobby* lobby, const char* name); /* 0x4321c0 (s2) */
void UpdateLocalGameInfoDetails(CZOnlineLobby* lobby); /* 0x432660 (s2) */

/* lobby_file.cpp: what the MUIS server said about the lobby servers, and the accounts used on each of them, which
 * go into the saved configuration */
class CZUniversInformationServer
{
public:
	/* the weapons of one side on one map */
	struct CProfile
	{
		u8 m_character_set; /* +0x0 valve MpCharSet */
		u16 m_weapons[5];   /* +0x2 valves primsel, secsel and equip1sel to equip3sel */
	};

	class CAcctDB
	{
	public:
		/* the lobby server's host and port, then an account's index or name */
		void UpdateAccount(const char* host, int port, const char* name, const char* password, const char* town, bool gender);
		const char* GetName(const char* host, int port, int index); /* NULL: no such account; so the next two */
		const char* GetPassword(const char* host, int port, int index);
		const char* GetTown(const char* host, int port, int index);
		signed char GetGender(const char* host, int port, int index);
		void* FindAccount(const char* host, int port, const char* name);
		void Remove(const char* host, int port, int index);
		int GetPersonaIndex(const char* host, int port, const char* name);
		int GetPersonaCount(const char* host, int port);
		void SetProfile(const char* host, int port, const char* name, const char* database, const CProfile* profile, int team);
		const CProfile* FindProfile(const char* host, int port, const char* name, const char* database, int team);
	};

	CAcctDB m_acct_db; /* +0x0 (both classes' functions get the object's address) */

	bool VerifyPatchLevel(const char* server);
	const char* GetPatchServerURL(const char* server);
	const char* GetServerHost(const char* server);
	int GetServerPort(const char* server);
	const char* GetServerDescription(int index);
	const char* GetServerName(int index);
	const char* GetUniverseNews(int index);
	int GetUniverseNewsCount();
};

/* 0x5e9300 (s2). name: guess */
extern CZUniversInformationServer theUniverse;

#endif
