/* SOCOM 2's lobby_account.cpp (the file's name: the user's decision): this player's record and what the server keeps of
 * it. What SOCOM 1 had of it (Login, Logout, Register, the description, cbGetPlayerStats, PasswordSecurity) stands in
 * gamez/zNetwork/zNetMedius.cpp */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "gamez/zValve/zvalve.h"
#include "gamez/zVideo/zvid.h"

#include "lobby_local.h"

/* s2_proto 0x5e8900: new; this player's record */
PlayerStats StoredPlayerStats;

/* s2_proto 0x5e9200: new; a new player's. guess: the name. Login and Register copy 256 bytes from it: the port gives it them */
static union
{
	PlayerStats m_stats;
	char m_bytes[256];
} DefaultPlayerStats;

/* version 'A' (148 bytes) */
struct PlayerStatsA
{
	char m_version;           /* +0x0 */
	int m_rating;             /* +0x4 */
	char m_description[39];   /* +0x8 */
	int m_ladder_rank;        /* +0x30 */
	int m_counts[12];         /* +0x34 */
	int m_minutes;            /* +0x64 */
	bool m_gender;            /* +0x68 */
	char m_town[39];          /* +0x69 */
	u32 m_unk_90 : 4;         /* +0x90 */
	u32 m_team : 2;
	u32 m_joined : 1;
	u32 m_unk_90_7 : 1;       /* not taken over */
	u32 m_unk_91 : 24;        /* +0x91 */
};

/* s2_proto 0x4483f0: new; the record changed (after a round), and sent when wanted */
void SetPlayerStats(const PlayerStats* stats, bool send)
{
	LogPlayerStats(stats);
	CopyPlayerStats(&StoredPlayerStats, stats);
	memcpy(StoredPlayerStats.m_clan_description, stats->m_clan_description, sizeof(StoredPlayerStats.m_clan_description));
	StoredPlayerStats.m_rounds_won = stats->m_rounds_won;
	StoredPlayerStats.m_rounds_lost = stats->m_rounds_lost;

	if (send)
		theLobby.UpdateAccountStats();
}

/* s2_proto 0x448490: new; what version 'B' has of a record (its assignment, out of line) */
PlayerStatsB* CopyPlayerStats(PlayerStatsB* to, const PlayerStatsB* from)
{
	*to = *from;
	return to;
}

/* s2_proto 0x4485b0: new */
void GetPlayerStats(PlayerStats* out)
{
	CopyPlayerStats(out, &StoredPlayerStats);
	memcpy(out->m_clan_description, StoredPlayerStats.m_clan_description, sizeof(out->m_clan_description));
	out->m_rounds_won = StoredPlayerStats.m_rounds_won;
	out->m_rounds_lost = StoredPlayerStats.m_rounds_lost;
	LogPlayerStats(out);
}

/* a new player's record made (port: no symbol - in line, and each time twice, in the ELF) */
static void InitDefaultPlayerStats()
{
	PlayerStats& stats = DefaultPlayerStats.m_stats;
	stats.m_version = 'C';
	stats.m_rating = 1000;
	stats.m_team = 0;
	stats.m_joined = false;
	strncpy(stats.m_description, "No Description Set", sizeof(stats.m_description));
	strncpy(stats.m_town, "", sizeof(stats.m_town));
	stats.m_gender = CValve::Create("PLAYERGENDER", VALVE_TYPE::VTYPE_PERSIST)->m_value != 0;
}

void MakeDefaultPlayerStats(char* stats)
{
	InitDefaultPlayerStats();
	memcpy(stats, DefaultPlayerStats.m_bytes, sizeof(DefaultPlayerStats.m_bytes));
}

/* s2_proto 0x448630: new; a player's record from the server's 256 bytes: an older version is brought up one by one, SOCOM 1's
 * text ("Q" or "N", ten digits, the team, whether joined, the description) to 'A'; anything else is a new player */
PlayerStats* DecodeAccountStats(PlayerStats* out, const char* stats)
{
	char version = stats[0];

	if (version == 'C')
	{
		if (out != NULL)
			memcpy(out, stats, sizeof(PlayerStats));

		return out;
	}

	if (version == 'B')
	{
		PlayerStats record;
		memset(&record, 0, sizeof(record)); /* port: the ELF leaves 15 bytes of the clan's description unset */
		memcpy(&record, stats, sizeof(PlayerStatsB));
		record.m_version = 'C';
		record.m_clan_description[0] = '\0';
		record.m_rounds_won = 0;
		record.m_rounds_lost = 0;
		return DecodeAccountStats(out, reinterpret_cast<const char*>(&record));
	}

	if (version == 'A')
	{
		PlayerStatsA old;
		memcpy(&old, stats, sizeof(old)); /* port: the ELF reads it in place */

		PlayerStatsB record;
		memset(&record, 0, sizeof(record));
		record.m_version = 'B';
		record.m_rating = old.m_rating;
		memcpy(record.m_description, old.m_description, sizeof(old.m_description));
		record.m_ladder_rank = old.m_ladder_rank;
		memcpy(record.m_counts, old.m_counts, sizeof(old.m_counts));
		record.m_minutes = old.m_minutes;
		record.m_gender = old.m_gender;
		memcpy(record.m_town, old.m_town, sizeof(old.m_town));
		record.m_unk_a8 = old.m_unk_90;
		record.m_team = old.m_team;
		record.m_joined = old.m_joined;
		record.m_unk_a9 = old.m_unk_91;
		record.m_head_shots = 0;
		return DecodeAccountStats(out, reinterpret_cast<const char*>(&record));
	}

	if (version == 'N' || version == 'Q')
	{
		PlayerStatsA record;
		memset(&record, 0, sizeof(record));
		record.m_version = 'A';
		char rating[11];
		memcpy(rating, stats + 1, 10);
		rating[10] = '\0';
		record.m_rating = atoi(rating);
		record.m_team = stats[11] != 'S';
		record.m_joined = stats[12] == 'j';
		strncpy(record.m_description, stats + 13, sizeof(record.m_description));
		return DecodeAccountStats(out, reinterpret_cast<const char*>(&record));
	}

	if (out != NULL)
	{
		InitDefaultPlayerStats();
		memcpy(out, &DefaultPlayerStats.m_stats, sizeof(PlayerStats));
	}

	return out;
}

/* s2_proto 0x448f80: new; the name the account logs in with */
const char* GetAccountName()
{
	return AccountInfo.m_name;
}

/* s2_proto 0x449010: new; was in line in LobbyActiveStateHandler */
void CZOnlineLobby::RequestPlayerStats()
{
	if (!m_isopen)
		return;

	MediusPlayerInfoRequest request;
	LobbyRequest(request);
	request.AccountID = AccountInfo.m_id;
	CheckMediusRequestResult(MediusGetPlayerInfo(&request, cbGetPlayerStats));
}

/* s2_proto 0x449220: new; the record sent, and the rating to the players' ladder */
void CZOnlineLobby::UpdateAccountStats()
{
	if (!m_isopen)
		return;

	MediusAccountUpdateStatsRequest request;
	LobbyRequest(request);
	char stats[256];
	memset(stats, 0, sizeof(stats)); /* port: the ELF sends 24 bytes of its stack behind the record */
	EncodeAccountStats(reinterpret_cast<PlayerStats*>(stats));
	memcpy(request.Stats, stats, sizeof(request.Stats));
	memcpy(PlayerInfo + 0x48, stats, sizeof(stats));
	CheckMediusRequestResult(MediusAccountUpdateStats(&request, cbUpdateAccountStats));

	MediusUpdateLadderStatsWideRequest ladder;
	memset(&ladder, 0, sizeof(ladder)); /* no session key */
	ladder.LadderType = 0;
	ladder.Stats[0] = StoredPlayerStats.m_rating;
	CheckMediusRequestResult(MediusUpdateLadderStatsWide(&ladder, cbUpdateLadderRanking));
}

/* s2_proto 0x4492f0: new */
void cbUpdateLadderRanking(int, int, int, MediusStatusResponse* response)
{
	CheckMediusCallbackStatus("MediusUpdateLadderRanking", response->StatusCode);
}

/* s2_proto 0x449310: new; the record as it is sent: with the time since the login, the clan, the town and the place in the
 * ladder of now */
void EncodeAccountStats(PlayerStats* out)
{
	CopyPlayerStats(out, &StoredPlayerStats);
	memcpy(out->m_clan_description, StoredPlayerStats.m_clan_description, sizeof(out->m_clan_description));
	out->m_rounds_won = StoredPlayerStats.m_rounds_won;
	out->m_rounds_lost = StoredPlayerStats.m_rounds_lost;

	out->m_joined = theNetwork.m_bJoined;
	out->m_minutes = (int)((zVid.runTime - theLobby.m_login_time) / 60.0f);
	memcpy(out->m_clan_name, StoredClanInfo.ClanName, sizeof(out->m_clan_name));

	CUIVariable* var = theUIVarManager.Add("Clan_Description", NULL, UIVL_TEMPORARY);
	const char* description = var->type == ZRDR_STRING ? var->string : "";

	if (description != NULL)
		strncpy(out->m_clan_description, description, sizeof(out->m_clan_description)); /* port: the ELF copies 16 bytes whatever the text's length */

	out->m_clan_leader = AccountInfo.m_id == StoredClanInfo.LeaderAccountID;

	const char* town = LobbyVarString(theUIVarManager.Add("PLAYERHOMETOWN", NULL, UIVL_TEMPORARY));
	strncpy(out->m_town, town != NULL ? town : "", sizeof(out->m_town));
	out->m_ladder_rank = Ladder_Rank;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x535270: new; the string "No Description Set" */
/* s2_proto 0x535288: new; the string "" */
/* s2_proto 0x535290: new; the string "PLAYERGENDER" */
/* s2_proto 0x5352d0: new; the string "MediusGetPlayerStats" */
/* s2_proto 0x5352e8: new; the string "PLAYERHOMETOWN" */
/* s2_proto 0x535310: new; the string "MediusUpdateLadderRanking" */
/* s2_proto 0x535330: new; the string "MediusUpdateAccountStats" */
/* s2_proto 0x535350: new; the string "Clan_Description" */
/* s2_proto 0x5e8904: new; StoredPlayerStats.m_rating */
/* s2_proto 0x5e89d0: new; StoredPlayerStats.m_clan_description */
/* s2_proto 0x5e89e0: new; StoredPlayerStats.m_rounds_won */
/* s2_proto 0x5e89e4: new; StoredPlayerStats.m_rounds_lost */
/* s2_proto 0x5e8cec: new; theLobby.m_login_time */
/* s2_proto 0x5e9204: new; DefaultPlayerStats' m_rating */
/* s2_proto 0x5e9208: new; DefaultPlayerStats' m_description */
/* s2_proto 0x5e9268: new; DefaultPlayerStats' m_gender */
/* s2_proto 0x5e9269: new; DefaultPlayerStats' m_town */
/* s2_proto 0x5e92a8: new; DefaultPlayerStats' bits of the team and joined */
