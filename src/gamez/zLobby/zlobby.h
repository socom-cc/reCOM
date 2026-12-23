/* gamez/zLobby, SOCOM 2's online lobby in a module of its own: what the menus call (CZOnlineLobby itself is in
 * znet.h). guess: this header's name */
#ifndef ZLOBBY_H
#define ZLOBBY_H

#include <vector>

#include "gamez/zSave/zsave.h"

class C2D;
class C2DAnimCmdHdr;
class CZOnlineLobby;

/* lobby_lan.cpp. In SOCOM 2 all seven get the address of the LAN list (0x559d94 (s2), LanRoom) as first argument */
bool ComeFromLan(); /* 0x452710 (s2) */
bool LanOpenGameList(); /* 0x452510 (s2) */
bool LanCloseGameList(); /* 0x4524d0 (s2) */
bool LanRefreshGameList(C2D* list); /* 0x4523b0 (s2) */
bool LanCreateGame(); /* 0x452040 (s2) */
bool LanJoinGame(const char* name); /* 0x451ad0 (s2) */
bool LanGameHasPassword(const char* name); /* 0x451850 (s2) */

/* lobby_medius.cpp, lobby_clan.cpp, lobby_game.cpp, lobby_roomlist.cpp */
unsigned char LobbyInitialize(); /* 0x44fe70 (s2) */
signed char GetTeamGameType(); /* 0x4398d0 (s2): the type of the clan game, as CMissionEntry's m_type */
bool CanInviteMorePlayersToClan(); /* 0x436090 (s2): fewer than 16 members and invited players */
bool IsSwitchTeamsOK(); /* 0x447bd0 (s2). name: guess, from the menu command that asks it */
void UpdateGameInfoDetails(CZOnlineLobby* lobby, const char* name); /* 0x4321c0 (s2) */
void UpdateLocalGameInfoDetails(CZOnlineLobby* lobby); /* 0x432660 (s2) */

/* a player's record: what the server keeps of an account (its 256 bytes of statistics) and gives to every other
 * player. As older games wrote it (208 bytes, version 'B') and with what the last version added */
struct PlayerStatsB
{
	char m_version;           /* +0x0 'C'; 'A' and 'B' are older, 'N' and 'Q' SOCOM 1's text */
	int m_rating;             /* +0x4 */
	char m_description[39];   /* +0x8 */
	int m_ladder_rank;        /* +0x30 */
	int m_counts[12];         /* +0x34 as cbGetPlayerInfo (lobby_state.cpp) shows them: kills, deaths, suicides, bombs planted,
	                           * bombs defused, hostages rescued, VIPs rescued, VIPs killed, bonus objectives, hits in a
	                           * hundred shots, seconds played, games (zFTS's CMPExitState adds them up) */
	int m_minutes;            /* +0x64 since the login */
	bool m_gender;            /* +0x68 valve PLAYERGENDER */
	char m_town[63];          /* +0x69 */
	u32 m_unk_a8 : 4;         /* +0xa8 */
	u32 m_team : 2;           /* 0 the SEALs, 1 the terrorists */
	u32 m_joined : 1;         /* CZNetwork::m_bJoined */
	u32 m_clan_leader : 1;
	u32 m_unk_a9 : 24;
	int m_head_shots;         /* +0xac */
	char m_clan_name[32];     /* +0xb0 */
};

struct PlayerStats : PlayerStatsB
{
	char m_clan_description[16]; /* +0xd0 */
	int m_rounds_won;            /* +0xe0 */
	int m_rounds_lost;           /* +0xe4 */
};

/* lobby_account.cpp: this player's record */
void SetPlayerStats(const PlayerStats* stats, bool send); /* 0x4483f0 (s2) */
void GetPlayerStats(PlayerStats* out); /* 0x4485b0 (s2) */

/* lobby_file.cpp: the command "GetServerList": asks for the list and is done when it came */
unsigned char UIGetServerList(C2DAnimCmdHdr* cmd, float* time); /* 0x449680 (s2) */

/* what an account's player carries on one map on one side (14 bytes (s2)). guess: the name */
struct CAcctSideProfile
{
	u8 m_character_set; /* +0x0 valve MpCharSet */
	u16 m_weapons[5];   /* +0x2 valves primsel, secsel and equip1sel to equip3sel */
	bool m_valid;       /* +0xc chosen once */
};

/* on one map (36 bytes (s2)) */
struct CAcctProfile
{
	CAcctSideProfile m_terrorist; /* +0x0 */
	CAcctSideProfile m_seal;      /* +0xe */
	char m_database[8];           /* +0x1c the map's database, "MP1" ... */
};

/* an account on one lobby server (272 bytes (s2)) */
struct CAcctInfo
{
	CAcctInfo() { m_profiles.reserve(32); }

	std::vector<CAcctProfile> m_profiles; /* +0x0 */
	char m_host[128];     /* +0xc the lobby server */
	int m_port;           /* +0x8c */
	char m_name[32];      /* +0x90 */
	char m_password[32];  /* +0xb0 */
	char m_town[63];      /* +0xd0 */
	signed char m_gender; /* +0x10f valve PLAYERGENDER */
};

/* lobby_file.cpp: what the MUIS server said about the lobby servers, and the accounts used on each of them, which
 * are a module of the saved configuration */
class CZUniversInformationServer
{
public:
	typedef CAcctSideProfile CProfile;

	class CAcctDB : public std::vector<CAcctInfo>, public CSaveModule
	{
	public:
		CAcctDB();
		virtual ~CAcctDB();

		/* the lobby server's host and port, then an account's index or name */
		void UpdateAccount(const char* host, int port, const char* name, const char* password, const char* town, bool gender);
		void SetAccount(const char* host, int port, const char* name, const char* password, const char* town, signed char gender, const _zrdr* profiles);
		const char* GetName(const char* host, int port, int index); /* NULL: no such account; so the next two */
		const char* GetPassword(const char* host, int port, int index);
		const char* GetTown(const char* host, int port, int index);
		signed char GetGender(const char* host, int port, int index);
		CAcctInfo* FindAccount(const char* host, int port, const char* name);
		void Remove(const char* host, int port, int index);
		int GetPersonaIndex(const char* host, int port, const char* name);
		int GetPersonaCount(const char* host, int port);
		void SetProfile(const char* host, int port, const char* name, const char* database, const CProfile* profile, int team);
		const CProfile* FindProfile(const char* host, int port, const char* name, const char* database, int team);

		virtual void Serialize(int version);
		virtual void UnSerialize(const char* name, CRdrFile* reader, int version);

	private:
		CAcctInfo* GetAccount(const char* host, int port, int index); /* port: no symbol - in place in the four Get functions */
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
