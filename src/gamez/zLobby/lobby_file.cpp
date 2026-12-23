/* SOCOM 2's lobby_file.cpp (the file's name: the user's decision): the MUIS server's list of the lobby servers with
 * their patch levels, its news, and the accounts that were used on each lobby server */
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include <medius.h>
#include <string>
#include <vector>

#include "gamez/zAnim/zanim.h"
#include "gamez/zNetwork/znet.h"
#include "gamez/zReader/zrdr.h"
#include "gamez/zReader/zrdr_local.h"
#include "gamez/zSystem/zsys.h"
#include "gamez/zUI/zui.h"
#include "gamez/zUtil/util_statemachine.h"
#include "gamez/zUtil/zutil.h"
#include "gamez/zValve/zvalve.h"

#include "lobby_local.h"
#include "zlobby.h"

/* one server: the answer about it, and the patch it wants, out of its description: "... $~v0001 http://..."
 * (584 bytes (s2)) */
struct CServerInfo : public MediusUniverseStatusListResponse
{
	CServerInfo(const MediusUniverseStatusListResponse* response);

	std::string m_patch_level; /* +0x230 */
	std::string m_patch_url;   /* +0x23c */
};

/* 0x44bb70, 0x44ba70 (s2): library instances of it (tail block); 0x44ba80 (s2) is the response's assignment. In line
 * in cbUniverseStatusList */
inline CServerInfo::CServerInfo(const MediusUniverseStatusListResponse* response)
{
	if (response == NULL)
		return;

	*static_cast<MediusUniverseStatusListResponse*>(this) = *response;
	const char* patch = strstr(UniverseDescription, "$~");

	if (patch != NULL)
	{
		char text[256];
		strncpy(text, patch + 2, sizeof(text));
		char* token = strtok(text, " \t");

		if (token != NULL)
			m_patch_level = token;

		token = strtok(NULL, " \t");

		if (token != NULL)
			m_patch_url = token;
	}
}

/* one piece of news (288 bytes (s2)) */
struct CUniverseInfo : public MediusUniverseNewsResponse
{
};

/* port: no symbol - the static initialiser reserves the places */
template <typename T, int N>
struct LobbyReservedVec : public std::vector<T>
{
	LobbyReservedVec() { this->reserve(N); }
};

/* asks the MUIS server for the list and the news; without it the list is the one server of network.rdr. The next four
 * functions get the servers' object as `this` */
class CSMGetServerList : public CSimpleStateMachine
{
public:
	CSMGetServerList(CValve* valve) : m_valve(valve) {}

	virtual bool Init();

	void StateConnect(STATE_EVENT event);
	void StateGetUniverses(STATE_EVENT event);
	void StateFinish(STATE_EVENT event);

	static void Connect(CZUniversInformationServer* servers, const char* host, int port);
	static void BuildUniverseList(CZUniversInformationServer* servers, const char* host, int port);

	CValve* m_valve; /* +0x38 (s2) the command's: 1 when the list is there */
};

/* s2_proto 0x559d7c: new; the servers' list is complete. guess: the names of the statics of this file */
static bool UniverseStatusDone;

/* s2_proto 0x559d80: new; the news are complete */
static bool UniverseNewsDone;

/* s2_proto 0x559d84: new; the MUIS server could not be reached */
static bool UniverseConnectFailed;

/* s2_proto 0x559d88: new; the running request of UIGetServerList */
static CSMGetServerList* GetServerListMachine;

/* s2_proto 0x5e9300: new; three objects in one row: the accounts (0x5e9300, 40 bytes), the address of the MUIS server (UniverseConnectionInfo, 0x5e9330) and the servers (UniverseServerVec, 0x5e93e0) */
CZUniversInformationServer theUniverse;
static NetConnectionInfo UniverseConnectionInfo;
static LobbyReservedVec<CServerInfo, 16> UniverseServerVec;

/* s2_proto 0x5e9400: new; the news */
static LobbyReservedVec<CUniverseInfo, 16> UniverseNewsVec;

/* s2_proto 0x44be90: new; the connection's answer: its index (LobbyConnect keeps it), or -1 */
static void cbUniverseConnect(int connection)
{
	if (connection < 0)
		UniverseConnectFailed = true;
}

/* s2_proto 0x44bbc0: new; one piece of news */
static void cbUniverseNews(int, int, int, MediusUniverseNewsResponse* response)
{
	if (!CheckMediusCallbackStatus("UniverseNews", response->StatusCode))
	{
		UniverseNewsDone = true;
		return;
	}

	UniverseNewsVec.push_back(*static_cast<CUniverseInfo*>(response));

	if (response->EndOfList)
		UniverseNewsDone = true;
}

/* s2_proto 0x44b7f0: new; one server; after the last SERVER_LIST: every server's (name, can be used, players, most players) */
static void cbUniverseStatusList(int, int, int, MediusUniverseStatusListResponse* response)
{
	if (!CheckMediusCallbackStatus("UniverseStatusList", response->StatusCode))
	{
		UniverseStatusDone = true;
		return;
	}

	LogMediusResponse(response, 0x7a);
	UniverseServerVec.push_back(CServerInfo(response));

	if (response->EndOfList)
	{
		CRdrEditor rdr;
		rdr.push(NULL);

		for (std::vector<CServerInfo>::iterator it = UniverseServerVec.begin(); it != UniverseServerVec.end(); ++it)
		{
			rdr.push(NULL);
			rdr.addstringnode(it->UniverseName);
			rdr.addintnode(it->Status == 0);
			rdr.addintnode(it->UserCount);
			rdr.addintnode(it->MaxUsers);
			rdr.pop();
		}

		rdr.pop();
		theUIVarManager.Add("SERVER_LIST", &rdr, UIVL_TEMPORARY);
		UniverseStatusDone = true;
	}
}

/* s2_proto 0x50d598: new; &StateConnect, Init's */
/* s2_proto 0x44beb0: new */
bool CSMGetServerList::Init()
{
	m_queue.push_back(&CSimpleStateMachine::StateIdle);
	m_done = false;
	m_queue.push_back(static_cast<StateFn>(&CSMGetServerList::StateConnect));
	return true;
}

/* s2_proto 0x44bc50: new; the connection to the MUIS server asked for */
void CSMGetServerList::Connect(CZUniversInformationServer*, const char* host, int port)
{
	char address[64];

	if (theNetwork.zNetInitEx(host, address, sizeof(address)) != 0)
	{
		UniverseConnectFailed = true;
		return;
	}

	MediusConnectRequest request;
	MediusSetDefaultConnectInfo(&request.ConnectInfo, 0, address, port, 1);
	UniverseConnectionInfo = request.ConnectInfo;
	/* the server's public key when the lobby encrypts, else zeros (as CZOnlineLobby::Open) */
	unsigned char key[64];

	if (theLobby.m_encryption)
		KM_GetServerKey(key);
	else
		memset(key, 0, sizeof(key));

	memcpy(&UniverseConnectionInfo.ServerKey, key, sizeof(key));
	request.ConnectInfo = UniverseConnectionInfo;
	request.Unknown_f0 = 0x100;
	request.Callback = cbUniverseConnect;
	request.ClientConnectCallback = NULL;
	request.ClientDisconnectCallback = NULL;
	UniverseConnectFailed = false;

	if (LobbyConnect(2, &request))
		theNetwork.zNetEnableVoice(true);
	else
		UniverseConnectFailed = true;
}

namespace {
/* port: no symbol - in place in StateConnect, twice: -1 failed, 0 not yet, 1 connected */
int UniverseConnectStatus()
{
	if (UniverseConnectFailed)
		return -1;

	return theLobby.MediusConnectionIndex() != -1;
}
}

/* s2_proto 0x50d578: new; &StateFinish, two words of StateConnect's */
/* s2_proto 0x50d588: new; &StateGetUniverses */
/* s2_proto 0x4497a0: new; waits for the MUIS server */
void CSMGetServerList::StateConnect(STATE_EVENT event)
{
	switch (event)
	{
	case STATE_EXIT:
		break;
	case STATE_UPDATE:
		if (UniverseConnectStatus() > 0)
			m_queue.push_back(static_cast<StateFn>(&CSMGetServerList::StateFinish));
		else if (UniverseConnectStatus() < 0)
			m_queue.push_back(static_cast<StateFn>(&CSMGetServerList::StateGetUniverses));
		break;
	case STATE_ENTER:
		Connect(&theUniverse, (const char*)theNetwork.m_MuisIP, theNetwork.m_MuisPort);
		break;
	}
}

/* s2_proto 0x50d558: new; &StateDone, this function's and the next's */
/* s2_proto 0x4498c0: new; no MUIS server: the list is network.rdr's lobby server */
void CSMGetServerList::StateGetUniverses(STATE_EVENT event)
{
	switch (event)
	{
	case STATE_EXIT:
		break;
	case STATE_UPDATE:
		break;
	case STATE_ENTER:
		BuildUniverseList(&theUniverse, (const char*)theNetwork.m_MediusIP, theNetwork.m_MediusPort);
		m_valve->Set(1);
		m_queue.push_back(&CSimpleStateMachine::StateDone);
		break;
	}
}

/* s2_proto 0x449990: new; the list and the news asked for and waited for */
void CSMGetServerList::StateFinish(STATE_EVENT event)
{
	switch (event)
	{
	case STATE_EXIT:
		break;
	case STATE_UPDATE:
		if (UniverseStatusDone && UniverseNewsDone)
		{
			m_valve->Set(1);
			m_queue.push_back(&CSimpleStateMachine::StateDone);
		}
		break;
	case STATE_ENTER:
	{
		/* the servers are emptied, the news are not: they grow with every visit (ELF quirk kept) */
		UniverseServerVec.clear();
		UniverseStatusDone = false;
		UniverseNewsDone = false;
		MediusGetUniverseInformationRequest request;
		memset(&request, 0, sizeof(request.MessageID));
		request.InfoType = 3;
		request.CharacterEncoding = 2;
		request.Language = 1;
		/* ELF quirk kept: a refused request is not noticed; the machine then waits for ever */
		CheckMediusRequestResult(MediusGetUniverseInformation(&request, cbUniverseNews, cbUniverseStatusList));
		break;
	}
	}
}

/* s2_proto 0x44a0d0: new; a list of one server and a piece of news, given to the callbacks as if they came from the MUIS server. The servers of an earlier list stay (ELF quirk kept) */
void CSMGetServerList::BuildUniverseList(CZUniversInformationServer*, const char* host, int port)
{
	MediusUniverseStatusListResponse server;
	memset(&server, 0, sizeof(server));
	server.StatusCode = 0;
	strncpy(server.UniverseName, "SOCOM Online", sizeof(server.UniverseName));
	strncpy(server.DNS, host, sizeof(server.DNS));
	server.Port = port;
	strncpy(server.UniverseDescription, "SOCOM Backup Universe", sizeof(server.UniverseDescription));
	server.Status = 1;
	server.UserCount = -1;
	server.MaxUsers = -1;
	server.EndOfList = 1;
	cbUniverseStatusList(-1, 1, 1, &server);

	MediusUniverseNewsResponse news;
	memset(&news, 0, sizeof(news));
	news.StatusCode = 0;
	strncpy(news.News, "Unable to reach the Medius Universe Information Server. Only the backup server is available for gameplay.", sizeof(news.News));
	news.EndOfList = 1;
	cbUniverseNews(-1, 1, 1, &news); /* in line in the ELF */
}

/* s2_proto 0x449680: new; the command "GetServerList": the first call starts the request, the next ones look at it; done when the valve (its argument) says that the list is there */
unsigned char UIGetServerList(C2DAnimCmdHdr* cmd, float*)
{
	CValve* valve = CValve::Create(ZAnim.m_CurAnim->GetName(cmd->m_argument_index), VALVE_TYPE::VTYPE_TEMP);

	if (GetServerListMachine == NULL)
	{
		GetServerListMachine = new CSMGetServerList(valve);
		GetServerListMachine->Start(0x19000, 6);
		return false;
	}

	GetServerListMachine->Tick();

	if (GetServerListMachine->IsDone())
	{
		delete GetServerListMachine;
		GetServerListMachine = NULL;
		return true;
	}

	zSysSleep(zSys.timerTicksPerSecond / 60);
	return false;
}

/* s2_proto 0x44b390: new; where the patch for that server is: NULL without such a server. ELF quirk kept: of servers with the same name the last */
const char* CZUniversInformationServer::GetPatchServerURL(const char* server)
{
	const char* url = NULL;

	for (std::vector<CServerInfo>::iterator it = UniverseServerVec.begin(); it != UniverseServerVec.end(); ++it)
	{
		if (strcmp(it->UniverseName, server) == 0)
			url = it->m_patch_url.c_str();
	}

	return url;
}

/* s2_proto 0x44b480: new; whether this game's patch level is the one that server wants; it may want none */
bool CZUniversInformationServer::VerifyPatchLevel(const char* server)
{
	bool good = true;

	for (std::vector<CServerInfo>::iterator it = UniverseServerVec.begin(); it != UniverseServerVec.end(); ++it)
	{
		if (strcmp(it->UniverseName, server) == 0)
		{
			std::string level("v0001");

			if (!it->m_patch_level.empty())
				good = level == it->m_patch_level;

			break;
		}
	}

	return good;
}

/* s2_proto 0x44b5b0: new; 0 without such a server */
int CZUniversInformationServer::GetServerPort(const char* server)
{
	for (std::vector<CServerInfo>::iterator it = UniverseServerVec.begin(); it != UniverseServerVec.end(); ++it)
	{
		if (strcmp(it->UniverseName, server) == 0)
			return it->Port;
	}

	return 0;
}

/* s2_proto 0x44b680: new; NULL without such a server */
const char* CZUniversInformationServer::GetServerHost(const char* server)
{
	for (std::vector<CServerInfo>::iterator it = UniverseServerVec.begin(); it != UniverseServerVec.end(); ++it)
	{
		if (strcmp(it->UniverseName, server) == 0)
			return it->DNS;
	}

	return NULL;
}

/* s2_proto 0x44b750: new */
const char* CZUniversInformationServer::GetServerDescription(int index)
{
	return (unsigned int)index < UniverseServerVec.size() ? UniverseServerVec[index].UniverseDescription : "";
}

/* s2_proto 0x44b7a0: new */
const char* CZUniversInformationServer::GetServerName(int index)
{
	return (unsigned int)index < UniverseServerVec.size() ? UniverseServerVec[index].UniverseName : "";
}

/* s2_proto 0x44bb90: new; the index is not tested */
const char* CZUniversInformationServer::GetUniverseNews(int index)
{
	return UniverseNewsVec[index].News;
}

/* s2_proto 0x44bbb0: new */
int CZUniversInformationServer::GetUniverseNewsCount()
{
	return UniverseNewsVec.size();
}

/* in line in the static initialiser 0x5503f0 (s2): a module of the saved configuration */
CZUniversInformationServer::CAcctDB::CAcctDB() : CSaveModule("CAcctDB", theMemCard.m_config)
{
	reserve(48);
}

/* s2_proto 0x4495f0: new; compiler-made */
/* s2_proto 0x44fce0: new; compiler-made; the same for a pointer to the CSaveModule part (+0xc) */
CZUniversInformationServer::CAcctDB::~CAcctDB()
{
}

/* s2_proto 0x44a420: new; NULL without such an account */
CAcctInfo* CZUniversInformationServer::CAcctDB::FindAccount(const char* host, int port, const char* name)
{
	for (iterator it = begin(); it != end(); ++it)
	{
		if (strcmp(it->m_host, host) == 0 && it->m_port == port && strcmp(it->m_name, name) == 0)
			return &*it;
	}

	return NULL;
}

/* s2_proto 0x449ac0: new; what the account last carried on that map; NULL without it, and for spectators (team 2) */
const CZUniversInformationServer::CProfile* CZUniversInformationServer::CAcctDB::FindProfile(const char* host, int port, const char* name, const char* database, int team)
{
	if (team == 2 || database == NULL || *database == '\0')
		return NULL;

	CAcctInfo* account = FindAccount(host, port, name);

	if (account == NULL)
		return NULL;

	for (std::vector<CAcctProfile>::iterator it = account->m_profiles.begin(); it != account->m_profiles.end(); ++it)
	{
		if (strcasecmp(it->m_database, database) == 0)
		{
			if (team == 0 && it->m_seal.m_valid)
				return &it->m_seal;

			if (team == 1 && it->m_terrorist.m_valid)
				return &it->m_terrorist;

			return NULL;
		}
	}

	return NULL;
}

/* s2_proto 0x449cb0: new; keeps what the account carries on that map */
void CZUniversInformationServer::CAcctDB::SetProfile(const char* host, int port, const char* name, const char* database, const CProfile* profile, int team)
{
	CAcctInfo* account = FindAccount(host, port, name);

	if (account == NULL || database == NULL || *database == '\0' || team == 2)
		return;

	for (std::vector<CAcctProfile>::iterator it = account->m_profiles.begin(); it != account->m_profiles.end(); ++it)
	{
		if (strcasecmp(it->m_database, database) == 0)
		{
			if (team == 0)
			{
				it->m_seal = *profile;
				it->m_seal.m_valid = true;
			}
			else if (team == 1)
			{
				it->m_terrorist = *profile;
				it->m_terrorist.m_valid = true;
			}

			return;
		}
	}

	CAcctProfile added;
	memset(&added, 0, sizeof(added));
	/* ELF quirk kept: eight bytes whatever the name's length; one of eight characters is not terminated */
	memcpy(added.m_database, database, sizeof(added.m_database));

	if (team == 0)
	{
		added.m_seal = *profile;
		added.m_seal.m_valid = true;
	}
	else if (team == 1)
	{
		added.m_terrorist = *profile;
		added.m_terrorist.m_valid = true;
	}

	account->m_profiles.push_back(added);
}

/* s2_proto 0x449ff0: new; how many accounts were used on that server */
int CZUniversInformationServer::CAcctDB::GetPersonaCount(const char* host, int port)
{
	int count = 0;

	for (iterator it = begin(); it != end(); ++it)
	{
		if (strcmp(it->m_host, host) == 0 && it->m_port == port)
			count++;
	}

	return count;
}

/* s2_proto 0x44a210: new; the account's number among that server's; their count without it */
int CZUniversInformationServer::CAcctDB::GetPersonaIndex(const char* host, int port, const char* name)
{
	int index = 0;

	for (iterator it = begin(); it != end(); ++it)
	{
		if (strcmp(it->m_host, host) == 0 && it->m_port == port)
		{
			if (strcmp(it->m_name, name) == 0)
				break;

			index++;
		}
	}

	return index;
}

/* s2_proto 0x44a300: new; the index-th account of that server forgotten */
void CZUniversInformationServer::CAcctDB::Remove(const char* host, int port, int index)
{
	int count = 0;

	for (iterator it = begin(); it != end(); ++it)
	{
		if (strcmp(it->m_host, host) == 0 && it->m_port == port)
		{
			if (count == index)
			{
				erase(it);
				return;
			}

			count++;
		}
	}
}

namespace {
/* port: no symbol - in place in SetAccount for either side */
void ReadSideProfile(_zrdr* reader, CAcctSideProfile* profile)
{
	memset(profile, 0, sizeof(*profile));
	profile->m_valid = true;
#ifdef SOCOM_PORT
	/* port: zrdr_findint writes a word. The ELF gives it the members' own addresses, of which every second weapon's is
	 * not a multiple of four: an address error on the console. Nothing loads a saved configuration in SOCOM 2, so the
	 * game never comes here */
	static const char* const keys[6] = { "SKIN", "PRIMARY", "SECONDARY", "EQUIP1", "EQUIP2", "EQUIP3" };

	for (int i = 0; i < 6; i++)
	{
		s32 number;

		if (!zrdr_findint(reader, keys[i], &number, 1))
			continue;

		if (i == 0)
			profile->m_character_set = number;
		else
			profile->m_weapons[i - 1] = number;
	}
#else
	zrdr_findint(reader, "SKIN", (s32*)&profile->m_character_set, 1);
	zrdr_findint(reader, "PRIMARY", (s32*)&profile->m_weapons[0], 1);
	zrdr_findint(reader, "SECONDARY", (s32*)&profile->m_weapons[1], 1);
	zrdr_findint(reader, "EQUIP1", (s32*)&profile->m_weapons[2], 1);
	zrdr_findint(reader, "EQUIP2", (s32*)&profile->m_weapons[3], 1);
	zrdr_findint(reader, "EQUIP3", (s32*)&profile->m_weapons[4], 1);
#endif
}
}

/* s2_proto 0x44a510: new; an account made or written over, with the profiles of a saved configuration */
void CZUniversInformationServer::CAcctDB::SetAccount(const char* host, int port, const char* name, const char* password, const char* town, signed char gender, const _zrdr* profiles)
{
	CAcctInfo empty;
	CAcctInfo* account = FindAccount(host, port, name);

	if (account == NULL)
	{
		push_back(empty);
		account = &back();
	}

	/* ELF quirk kept: the whole record, its vector of profiles too: what the account carried on each map is lost with
	 * every update, and the vector's memory with it. The texts are not terminated when they fill their arrays */
	memset((void*)account, 0, sizeof(*account));
	strncpy(account->m_host, host, sizeof(account->m_host));
	account->m_port = port;
	strncpy(account->m_name, name, sizeof(account->m_name));

	if (password != NULL)
		strncpy(account->m_password, password, sizeof(account->m_password));

	if (town != NULL)
		strncpy(account->m_town, town, sizeof(account->m_town));

	account->m_gender = gender;

	if (profiles == NULL)
		return;

	for (u32 i = 0; i < profiles->GetArraySize(); i++)
	{
		_zrdr* reader = profiles->Get(i);

		if (reader == NULL)
			continue;

		const char* database = zrdr_findstring(reader, "MISSION");
		_zrdr* side = zrdr_findtag(reader, "SEAL");

		if (side != NULL)
		{
			CProfile profile;
			ReadSideProfile(side, &profile);
			SetProfile(host, port, name, database, &profile, 0);
		}

		side = zrdr_findtag(reader, "TERR");

		if (side != NULL)
		{
			CProfile profile;
			ReadSideProfile(side, &profile);
			SetProfile(host, port, name, database, &profile, 1);
		}
	}
}

/* s2_proto 0x44a960: new; approved name: Load; it overrides CSaveModule's UnSerialize: the accounts of a saved configuration */
/* s2_proto 0x44fcc0: new; compiler-made; the same for a pointer to the CSaveModule part (+0xc) */
void CZUniversInformationServer::CAcctDB::UnSerialize(const char*, CRdrFile* file, int)
{
	for (u32 i = 0; i < file->GetArraySize(); i++)
	{
		_zrdr* reader = file->Get(i);

		if (reader == NULL)
			continue;

		s32 port = 0;
		s32 gender = 0;
		const char* host = zrdr_findstring(reader, "HOST");
		const char* name = zrdr_findstring(reader, "NAME");
		const char* town = zrdr_findstring(reader, "TOWN");
		const char* password = zrdr_findstring(reader, "PASSWORD");
		zrdr_findint(reader, "PORT", &port, 1);
		zrdr_findint(reader, "GENDER", &gender, 1);
		SetAccount(host, port, name, password, town, gender, zrdr_findtag(reader, "PROFILES"));
	}
}

namespace {
/* port: no symbol - in place in Serialize for either side */
void WriteSideProfile(CRdrEditor* rdr, const char* side, const CAcctSideProfile* profile)
{
	if (!profile->m_valid)
		return;

	rdr->addstringnode(side);
	rdr->push(NULL);
	rdr->addint("SKIN", profile->m_character_set);
	rdr->addint("PRIMARY", profile->m_weapons[0]);
	rdr->addint("SECONDARY", profile->m_weapons[1]);
	rdr->addint("EQUIP1", profile->m_weapons[2]);
	rdr->addint("EQUIP2", profile->m_weapons[3]);
	rdr->addint("EQUIP3", profile->m_weapons[4]);
	rdr->pop();
}
}

/* s2_proto 0x44aae0: new; approved name: Save; it overrides CSaveModule's Serialize: the accounts into the saved configuration, the password only when it was kept */
/* s2_proto 0x44fcd0: new; compiler-made; the same for a pointer to the CSaveModule part (+0xc) */
void CZUniversInformationServer::CAcctDB::Serialize(int)
{
	CRdrEditor rdr;
	rdr.push(NULL);

	for (iterator it = begin(); it != end(); ++it)
	{
		rdr.push(NULL);
		rdr.addSTRING("HOST", it->m_host);
		rdr.addSTRING("NAME", it->m_name);
		rdr.addSTRING("TOWN", it->m_town);
		rdr.addint("GENDER", it->m_gender);
		rdr.addint("PORT", it->m_port);

		if (it->m_password[0] != '\0')
			rdr.addSTRING("PASSWORD", it->m_password);

		rdr.addstringnode("PROFILES");
		rdr.push(NULL);

		for (std::vector<CAcctProfile>::iterator profile = it->m_profiles.begin(); profile != it->m_profiles.end(); ++profile)
		{
			rdr.push(NULL);
			rdr.addSTRING("MISSION", profile->m_database);
			WriteSideProfile(&rdr, "TERR", &profile->m_terrorist);
			WriteSideProfile(&rdr, "SEAL", &profile->m_seal);
			rdr.pop();
		}

		rdr.pop();
		rdr.pop();
	}

	rdr.pop();
	SaveRdr("AcctInfo", &rdr);
}

/* s2_proto 0x44aea0: new; keeps an account that the menus show; the password only when the player allows it (valve SecurePassword) */
void CZUniversInformationServer::CAcctDB::UpdateAccount(const char* host, int port, const char* name, const char* password, const char* town, bool gender)
{
	if (CValve::Create("SecurePassword", VALVE_TYPE::VTYPE_PERM)->m_value == 0)
		password = NULL;

	SetAccount(host, port, name, password, town, gender, NULL);
}

CAcctInfo* CZUniversInformationServer::CAcctDB::GetAccount(const char* host, int port, int index)
{
	int count = 0;

	for (iterator it = begin(); it != end(); ++it)
	{
		if (strcmp(it->m_host, host) == 0 && it->m_port == port)
		{
			if (count == index)
				return &*it;

			count++;
		}
	}

	return NULL;
}

/* s2_proto 0x44af50: new */
signed char CZUniversInformationServer::CAcctDB::GetGender(const char* host, int port, int index)
{
	CAcctInfo* account = GetAccount(host, port, index);
	return account != NULL ? account->m_gender : 0;
}

/* s2_proto 0x44b060: new */
const char* CZUniversInformationServer::CAcctDB::GetTown(const char* host, int port, int index)
{
	CAcctInfo* account = GetAccount(host, port, index);
	return account != NULL ? account->m_town : NULL;
}

/* s2_proto 0x44b170: new */
const char* CZUniversInformationServer::CAcctDB::GetPassword(const char* host, int port, int index)
{
	CAcctInfo* account = GetAccount(host, port, index);
	return account != NULL ? account->m_password : NULL;
}

/* s2_proto 0x44b280: new */
const char* CZUniversInformationServer::CAcctDB::GetName(const char* host, int port, int index)
{
	CAcctInfo* account = GetAccount(host, port, index);
	return account != NULL ? account->m_name : NULL;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x44ae40: new; library instance; std::__vector_imp<CAcctInfo,std::allocator<CAcctInfo>,0>::~__vector_imp */
/* s2_proto 0x44ba70: new; library instance; std::basic_string<char,std::char_traits<char>,std::allocator<char>>::operator= */
/* s2_proto 0x44ba80: new; library-like; MediusUniverseStatusListResponse's copy, made by the compiler */
/* s2_proto 0x44bb70: new; library instance; std::vector<CServerInfo,std::allocator<CServerInfo>>::vector */
/* s2_proto 0x44bf20: new; library instance; std::__vector_imp<CAcctProfile,std::allocator<CAcctProfile>,0>::insert */
/* s2_proto 0x44c800: new; library instance; std::__vector_imp<CAcctProfile,std::allocator<CAcctProfile>,0>::reserve */
/* s2_proto 0x44ca30: new; library instance; std::__vector_imp<CAcctInfo,std::allocator<CAcctInfo>,0>::erase */
/* s2_proto 0x44cc50: new; library instance; std::__vector_imp<CAcctInfo,std::allocator<CAcctInfo>,0>::insert */
/* s2_proto 0x44d860: new; library instance; std::__vector_imp<CAcctInfo,std::allocator<CAcctInfo>,0>::reserve */
/* s2_proto 0x44db00: new; library instance; std::__vector_imp<CServerInfo,std::allocator<CServerInfo>,0>::insert */
/* s2_proto 0x44e2b0: new; library instance; std::__vector_imp<CUniverseInfo,std::allocator<CUniverseInfo>,0>::insert */
/* s2_proto 0x44e870: new; library instance; std::__vector_imp<CAcctProfile,std::allocator<CAcctProfile>,0>::~__vector_imp */
/* s2_proto 0x44e8e0: new; library instance; std::__vector_deleter<CAcctInfo,std::allocator<CAcctInfo>>::~__vector_deleter */
/* s2_proto 0x44e950: new; CSMGetServerList::FreeBuffer: the release of the vector's CServerInfo elements, made by the compiler */
/* s2_proto 0x44ea20: new; library instance; std::__vector_imp<CAcctInfo,std::allocator<CAcctInfo>,0>::clear */
/* s2_proto 0x44ead0: new; library instance; std::__vector_imp<CAcctProfile,std::allocator<CAcctProfile>,0>::init */
/* s2_proto 0x44eca0: new; library instance; std::__vector_imp<CAcctProfile,std::allocator<CAcctProfile>,0>::assign */
/* s2_proto 0x44f4b0: new; library instance; std::__vector_imp<CAcctProfile,std::allocator<CAcctProfile>,0>::clear */
/* s2_proto 0x44f4c0: new; library instance; std::__vector_deleter<CServerInfo,std::allocator<CServerInfo>>::~__vector_deleter */
/* s2_proto 0x44f5d0: new; library instance; std::__vector_deleter<CUniverseInfo,std::allocator<CUniverseInfo>>::~__vector_deleter */
/* s2_proto 0x44f640: new; library instance; std::__vector_imp<CUniverseInfo,std::allocator<CUniverseInfo>,0>::clear */
/* s2_proto 0x44f650: new; library instance; std::__vector_imp<CUniverseInfo,std::allocator<CUniverseInfo>,0>::reserve */
/* s2_proto 0x44f800: new; library instance; std::__vector_imp<CServerInfo,std::allocator<CServerInfo>,0>::reserve */
/* s2_proto 0x44f9b0: new; CServerInfo's copy constructor, made by the compiler */
/* s2_proto 0x44fb00: new; library instance; std::__vector_imp<CServerInfo,std::allocator<CServerInfo>,0>::~__vector_imp */
/* s2_proto 0x44fb60: new; library instance; std::vector<CUniverseInfo,std::allocator<CUniverseInfo>>::~vector */
/* s2_proto 0x44fbe0: new; library instance; std::vector<CServerInfo,std::allocator<CServerInfo>>::~vector */
/* s2_proto 0x44fc40: new; CZUniversInformationServer's destructor, made by the compiler */
/* s2_proto 0x5503f0: new; the unit's static initialiser: theUniverse (the module CAcctDB on theMemCard's m_config), the servers, the news */
/* s2_proto 0x50d568: new; the member pointer to the machine's first state, which CSMGetServerList::Init pushes */
/* s2_proto 0x5353d0: new; the string "SOCOM Online" */
/* s2_proto 0x5353e0: new; the string "SOCOM Backup Universe" */
/* s2_proto 0x535400: new; the string "Unable to reach the Medius Universe Information Server. Only the backup server is available for gameplay." */
/* s2_proto 0x535470: new; the string "UniverseNews" */
/* s2_proto 0x535480: new; the string "MISSION" */
/* s2_proto 0x535488: new; the string "SEAL" */
/* s2_proto 0x535490: new; the string "SKIN" */
/* s2_proto 0x535498: new; the string "PRIMARY" */
/* s2_proto 0x5354a0: new; the string "SECONDARY" */
/* s2_proto 0x5354b0: new; the string "EQUIP1" */
/* s2_proto 0x5354b8: new; the string "EQUIP2" */
/* s2_proto 0x5354c0: new; the string "EQUIP3" */
/* s2_proto 0x5354c8: new; the string "TERR" */
/* s2_proto 0x5354d0: new; the string "HOST" */
/* s2_proto 0x5354d8: new; the string "NAME" */
/* s2_proto 0x5354e0: new; the string "TOWN" */
/* s2_proto 0x5354e8: new; the string "PASSWORD" */
/* s2_proto 0x5354f8: new; the string "PORT" */
/* s2_proto 0x535500: new; the string "GENDER" */
/* s2_proto 0x535508: new; the string "PROFILES" */
/* s2_proto 0x535518: new; the string "AcctInfo" */
/* s2_proto 0x535528: new; the string "CAcctDB" */
/* s2_proto 0x535530: new; the string "SecurePassword" */
/* s2_proto 0x535540: new; the string "v0001" */
/* s2_proto 0x535548: new; the string "" */
/* s2_proto 0x535550: new; the string "UniverseStatusList" */
/* s2_proto 0x535568: new; the string "SERVER_LIST" */
/* s2_proto 0x5355b0: new; the string "vector::insert length error\n" */
/* s2_proto 0x5355d0: new; the string "vector::reserve length error\n" */
/* s2_proto 0x5355f0: new; the string "vector length error\n" */
/* s2_proto 0x535610: new; the string "vector::assign length error\n" */
/* s2_proto 0x535630: new; the string "Memory allocation failure" */
/* s2_proto 0x535650: new; the string "Memory allocation failure" */
/* s2_proto 0x535670: new; the string "Memory allocation failure" */
/* s2_proto 0x535690: new; the string "Memory allocation failure" */
/* s2_proto 0x5356b0: new; the string " 	" */
/* s2_proto 0x5356b8: new; the string " 	" */
/* s2_proto 0x5356c0: new; the string "$~" */
/* s2_proto 0x5568f0: new; CAcctDB's class table */
/* s2_proto 0x5568f8: new; CAcctDB's class table behind its first two words (the saved module) */
/* s2_proto 0x556920: new; CSMGetServerList's class table */
/* s2_proto 0x5e92e8: new; the register record of the destructor of theUniverse */
/* s2_proto 0x5e9304: new; the accounts' number */
/* s2_proto 0x5e9308: new; the accounts */
/* s2_proto 0x5e930c: new; the accounts' save module (CSaveModule) */
/* s2_proto 0x5e9330: new; UniverseConnectionInfo */
/* s2_proto 0x5e9334: new; UniverseConnectionInfo's address */
/* s2_proto 0x5e9364: new; UniverseConnectionInfo: the word before the server's key */
/* s2_proto 0x5e9368: new; UniverseConnectionInfo: the server's key */
/* s2_proto 0x5e93a8: new; UniverseConnectionInfo: the session key */
/* s2_proto 0x5e93b9: new; UniverseConnectionInfo: the access key */
/* s2_proto 0x5e93d0: new; the register record of the destructor of UniverseServerVec */
/* s2_proto 0x5e93e0: new; UniverseServerVec */
/* s2_proto 0x5e93e4: new; UniverseServerVec's size */
/* s2_proto 0x5e93e8: new; UniverseServerVec's elements */
/* s2_proto 0x5e93f0: new; the register record of the destructor of UniverseNewsVec */
/* s2_proto 0x5e9404: new; UniverseNewsVec's size */
/* s2_proto 0x5e9408: new; UniverseNewsVec's elements */
