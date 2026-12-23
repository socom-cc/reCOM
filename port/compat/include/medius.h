/* Port compatibility header: declarations the game source takes from the SCE-RT
 * Medius lobby client library. The original header name is unknown: `medius.h` is a
 * port guess. Shared and append-only: add declarations, never rewrite or reorder
 * others' lines. The online layer is stubbed offline later; these exist so the
 * declarations in src compile. */
#ifndef SOCOM_COMPAT_MEDIUS_H
#define SOCOM_COMPAT_MEDIUS_H

/* By value in the lobby callbacks, e.g. cbGetMyClans__F15MediusErrorCode15MediusErrorCode
 * 15MediusErrorCodeP24MediusGetMyClansResponse and
 * LookupMediusCallbackStatus__F20MediusCallbackStatus. Enumerators unknown:
 * port: unproven. */
enum MediusErrorCode {};
enum MediusCallbackStatus {};

/* ---- socom-port-mod-znet (2026-11-14): the records and calls the lobby core uses (zNetMedius.cpp).
 * No DWARF for any SDK record: layouts from the game's copies of them (BriefingRoom's constructor
 * 0x327190, RoomGame::UpdateInfo 0x326160, MediusGameListResponse's assignment 0x327100), member
 * names after the SDK's (port guesses where noted). The calls are C (unmangled symbols); the port's
 * offline stand-ins are in port/compat/medius_offline.c. */
#include <dme.h> /* NetConnectionInfo */

/* a lobby world (room) of the channel list (cbRoomList 0x433b60 (s2), 112 bytes): the record of the list with extra
 * information, SOCOM 2's; SOCOM 1's list had one of 104 bytes under the first name, which nothing reads any more */
struct MediusChannelListResponse
{
    char MessageID[21];       /* +0x0 */
    int StatusCode;           /* +0x18 */
    int MediusWorldID;        /* +0x1c */
    unsigned short PlayerCount; /* +0x20 */
    unsigned short MaxPlayers; /* +0x22 */
    int WorldSecurityLevel;   /* +0x24 */
    int GenericField1;        /* +0x28 the ranks that may enter, a bit each, 0: all */
    char LobbyName[64];       /* +0x2c */
    char EndOfList;           /* +0x6c */
};
typedef struct MediusChannelListResponse MediusChannelList_ExtraInfoResponse;

/* a game world of the game list (112 bytes) */
struct MediusGameListResponse
{
    char MessageID[21];   /* +0x0 */
    int StatusCode;       /* +0x18 */
    int MediusWorldID;    /* +0x1c (-1: none) */
    char GameName[64];    /* +0x20 */
    /* +0x60..+0x68: socom-port-mod-znet2 corrected the names (part 1 guessed PlayerCount /
     * MaxPlayers / GameLevel): cbGetRandomGameList 0x325de0 filters on +0x68 as the player count,
     * GamePassesFilters 0x32f720 on +0x60 == 3 (locked) */
    int WorldStatus;      /* +0x60 */
    int GameHostType;     /* +0x64 */
    int PlayerCount;      /* +0x68 */
    char EndOfList;       /* +0x6c */
};

/* a player of a room's player list. release (SCUS-971.34): 68 bytes, the answer of
 * MediusGetLobbyPlayerNames (0x3d4ea0 (release); its response handler 0x3d0438 returns 0x44):
 * MessageID, StatusCode, the account id, the 32-byte name and the end-of-list byte (cbRoomPlayerList
 * 0x349320, UpdateRoomPlayerListDisplay 0x349460, _roomplayer_sort_aux 0x3495f0 (release)). The
 * prototype's was 332 bytes (its assignment 0x330810): PlayerStatus +0x1c, AccountID +0x20,
 * AccountName +0x24, Stats[256] +0x44, ConnectionClass +0x144, EndOfList +0x148. port: names guessed */
struct MediusLobbyWorldPlayerListResponse
{
    char MessageID[21];     /* +0x0 */
    int StatusCode;         /* +0x18 */
    int AccountID;          /* +0x1c */
    char AccountName[32];   /* +0x20 */
    char EndOfList;         /* +0x40 */
};

/* a chat line forwarded to the room (128 bytes; the vector copy 0x3315b0). port: names guessed */
struct MediusChatFwdMessage
{
    char MessageID[21];       /* +0x0 */
    int OriginatorAccountID;  /* +0x18 */
    char OriginatorName[32];  /* +0x1c */
    int MessageType;          /* +0x3c */
    char Message[64];         /* +0x40 */
};

/* MediusInitializeBare's parameters (AuxInitNetwork 0x328b90: the three lobby callbacks and a
 * 30000 ms value). port: names guessed */
struct MediusInitializeBareParams
{
    void (*ChatCallback)(int, int, int, struct MediusChatFwdMessage *);                          /* +0x0 */
    void (*BuddyPermissionCallback)(int, int, int, struct MediusAddToBuddyListFwdConfirmationRequest *); /* +0x4 */
    void (*ErrorCallback)(int, int, int, struct MediusErrorMessage *);                          /* +0x8 */
    int Unused;                                                                                 /* +0xc (not set by the game) */
    int TimeoutMs;                                                                              /* +0x10 */
};

/* MediusConnect's request (AuxInitNetwork): the connection, then the result callback */
struct MediusConnectRequest
{
    NetConnectionInfo ConnectInfo;   /* +0x0 */
    unsigned char Unknown_9c[84];    /* SOCOM 2 (CZOnlineLobby::Open 0x430310): not set by the game */
    int Unknown_f0;                  /* +0xf0 0x100 there */
    void (*Callback)(int);           /* +0xf4 (was +0x9c) the lobby connection index, -1 on failure (cbConnect) */
    /* +0xa0 / +0xa4: 0 in AuxInitNetwork; cbClientConnect / cbClientDisconnect in
     * LobbyServerConnectStateHandler 0x32d420 (socom-port-mod-znet2: typed from there). +0xf8 / +0xfc in
     * SOCOM 2, always 0 */
    void (*ClientConnectCallback)(int, int, const char *);
    void (*ClientDisconnectCallback)(int, int, const char *);
};

/* MediusSendEndGameReport's record (CZOnlineLobby::SendEndGameReport 0x322420: a 128-byte stack
 * block; only these members are set). port: names guessed */
struct MediusEndGameReport
{
    char SessionKey[17];       /* +0x0 */
    int MediusWorldID;         /* +0x14 */
    char Unknown_18[64];       /* +0x18 (first byte 0) */
    char Unknown_58[32];       /* +0x58 (first byte 0) */
    int Unknown_78;            /* +0x78 0 */
    int Unknown_7c;
};

/* MediusGetLobbyPlayers' request (CZOnlineLobby::RefreshRoomPlayerList 0x326c40, 44 bytes) */
struct MediusLobbyWorldPlayerListRequest
{
    char MessageID[21];   /* +0x0 MediusCreateMessageID (type 33) */
    char SessionKey[17];  /* +0x15 */
    int MediusWorldID;    /* +0x28 the room's world */
};

#ifdef __cplusplus
extern "C" {
#endif
int MediusGetLobbyPlayers(struct MediusLobbyWorldPlayerListRequest *request, void (*callback)(int, int, int, struct MediusLobbyWorldPlayerListResponse *));
/* release (SCUS-971.34) library calls the lobby newly makes: MediusGetLobbyPlayerNames (0x3d4ea0;
 * the same 44-byte request, the 68-byte answer; guess: the SDK name), KM_GetServerKey (0x432590, new
 * in the KM library before KM_GetSoftwareID: copies a 64-byte constant key, -1 for NULL; name: the
 * user's decision, row 628), KM_GenerateRSAKeyPair (0x40e6e0,
 * the same function the prototype has uncalled: public half, private half, 64 bytes each) */
int MediusGetLobbyPlayerNames(struct MediusLobbyWorldPlayerListRequest *request, void (*callback)(int, int, int, struct MediusLobbyWorldPlayerListResponse *));
int KM_GetServerKey(unsigned char *key);
int KM_GenerateRSAKeyPair(unsigned char *publicKey, unsigned char *privateKey);
int MediusSendEndGameReport(struct MediusEndGameReport *report);
int MediusInitializeBare(struct MediusInitializeBareParams *params, int *result);
int MediusCloseBare(void);
int MediusVersionClient(char *version);
int MediusGetBuildTimeStamp(char *stamp);
int MediusSetDefaultConnectInfo(NetConnectionInfo *info, int type, const char *address, int port, int flag);
int MediusConnect(struct MediusConnectRequest *request, int *result);
int MediusDisconnect(void);
int MediusUpdate(void);
int MediusUpdateBare(void); /* SOCOM 2 (LobbyUpdate 0x44fd40): the library without a server's connection */
int MediusGetLastNetUpdateError(void);
int MediusCreateMessageID(const char *sessionKey, int type, void *request);
#ifdef __cplusplus
}
#endif

/* ---- socom-port-mod-znet2 (2026-11-14): the rest of the lobby (zNetMedius.cpp: the state handlers, clans,
 * ladders, chat, game lists). Same rules: no DWARF, layouts from the game's stack frames (memset sizes,
 * the stores into the request, the loads from the response), member names after the SDK's style and
 * guessed (port) unless the game's strings name them. A request starts with the message id (21 bytes,
 * MediusCreateMessageID) and, for most, the session key (17 bytes at +0x15); a response with the
 * message id and its MediusCallbackStatus at +0x18 (0 = success). */

/* ---- the state handlers' requests */
struct MediusSessionBeginRequest      /* SessionBeginStateHandler 0x32c2d0 (no session key yet) */
{
    char MessageID[21];       /* +0x0 "SessionBegin" */
    int ConnectionClass;      /* +0x18 1 */
};
struct MediusSessionBeginResponse
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    char SessionKey[17];      /* +0x1c */
};
struct MediusSessionEndRequest        /* EndSessionStateHandler 0x32c190 (38 bytes, type 54) */
{
    char MessageID[21];
    char SessionKey[17];
};
struct MediusSessionEndResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusVersionServerRequest     /* 38 bytes, type 0xffffff */
{
    char MessageID[21];
    char SessionKey[17];
};
struct MediusVersionServerResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusTextFilterRequest        /* AccountRegistrationStateHandler 0x32c480 (108 bytes, type 90) */
{
    char MessageID[21];
    char SessionKey[17];
    int TextFilterType;       /* +0x28 0 */
    char Text[64];            /* +0x2c */
};
struct MediusTextFilterResponse       /* cbFilterAcctName 0x32c540: the result at +0x58 (negative: refused) */
{
    char MessageID[21];
    char Text[64];            /* +0x15 */
    int StatusCode;           /* +0x58 */
};
struct MediusAccountRegistrationRequest /* cbFilterAcctName (108 bytes, type 5) */
{
    char MessageID[21];
    char SessionKey[17];
    int AccountType;          /* +0x28 1 */
    char AccountName[32];     /* +0x2c */
    char Password[32];        /* +0x4c */
};
struct MediusAccountRegistrationResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusAccountLoginRequest      /* AccountLoginStateHandler 0x32c8d0 (102 bytes, type 3) */
{
    char MessageID[21];
    char SessionKey[17];
    char AccountName[32];     /* +0x26 */
    char Password[32];        /* +0x46 */
};
struct MediusAccountLoginResponse     /* cbAccountLogin 0x32c9a0 */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int AccountID;            /* +0x1c */
    int Unknown_20;
    int Unknown_24;
    NetConnectionInfo ConnectInfo; /* +0x28 the lobby server (its ServerKey +0x60 = the account's public key) */
};
struct MediusCreateChannelRequest     /* CreateRoomStateHandler 0x43d280 (s2) (148 bytes, type 18) */
{
    char MessageID[21];
    char SessionKey[17];
    int ApplicationID;        /* +0x28 10200 */
    int MaxPlayers;           /* +0x2c the room's limit */
    char LobbyName[64];       /* +0x30 */
    char LobbyPassword[32];   /* +0x70 */
    int Unknown_90;           /* +0x90 0; SOCOM 2's */
};
struct MediusCreateChannelResponse
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int MediusWorldID;        /* +0x1c */
};
struct MediusFindWorldByNameRequest   /* cbCreateRoom 0x32b4a0, cbCreateGame 0x32be70 (108 bytes, type 21) */
{
    char MessageID[21];
    char SessionKey[17];
    char Name[64];            /* +0x26 */
    int WorldType;            /* +0x68 1 a room, 0 a game */
};
struct MediusFindWorldByNameResponse
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int ApplicationID;        /* +0x1c */
    char ApplicationName[32]; /* +0x20 */
    int ApplicationType;      /* +0x40 */
    int MediusWorldID;        /* +0x44 */
};
struct MediusJoinChannelRequest       /* JoinRoomStateHandler 0x32b6d0 (76 bytes, type 43) */
{
    char MessageID[21];
    char SessionKey[17];
    int MediusWorldID;        /* +0x28 */
    char LobbyPassword[32];   /* +0x2c */
};
struct MediusJoinChannelResponse
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    NetConnectionInfo ConnectInfo; /* +0x1c the room's server */
};
struct MediusJoinGameRequest          /* JoinGameStateHandler 0x43d5a0 (s2) (196 bytes; SOCOM 1's 128) */
{
    char MessageID[21];
    char SessionKey[17];
    int MediusWorldID;        /* +0x28 */
    int JoinType;             /* +0x2c 0 a player, 1 a spectator (SOCOM 1: behind the password) */
    char GamePassword[32];    /* +0x30 PlayerGamePassword or SpectatorGamePassword */
    int Unknown_50;           /* +0x50 0 */
    unsigned char Unknown_54[0x70];
};
struct MediusJoinGameResponse
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int GameHostType;         /* +0x1c */
    NetConnectionInfo ConnectInfo; /* +0x20 the game's server */
};
struct MediusCreateGameRequest        /* CreateNewGameStateHandler 0x43d8b0 (s2) (208 bytes; SOCOM 1's 176 had no
                                       * spectators' password) */
{
    char MessageID[21];
    char SessionKey[17];
    int ApplicationID;        /* +0x28 10200 */
    int MinPlayers;           /* +0x2c 2 */
    int MaxPlayers;           /* +0x30 players and spectators */
    int GameLevel;            /* +0x34 0 */
    char GameName[64];        /* +0x38 */
    char GamePassword[32];    /* +0x78 */
    char SpectatorPassword[32]; /* +0x98 */
    int PlayerSkillLevel;     /* +0xb8 0 */
    int RulesSet;             /* +0xbc 0 */
    int LobbyWorldID;         /* +0xc0 */
    int PerformanceMetric;    /* +0xc4 65000 */
    int ClanAffiliation;      /* +0xc8 EncodeTeamGame */
    int Unknown_cc;           /* +0xcc 0 */
};
struct MediusCreateGameResponse
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int MediusWorldID;        /* +0x1c */
};
struct MediusPlayerInfoRequest        /* LobbyActiveStateHandler 0x32c020 (44 bytes, type 35) */
{
    char MessageID[21];
    char SessionKey[17];
    int AccountID;            /* +0x28 */
};
struct MediusPlayerInfoResponse       /* cbGetPlayerStats 0x32d8b0 */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    char AccountName[32];     /* +0x1c */
    int ApplicationID;        /* +0x3c */
    int PlayerStatus;         /* +0x40 */
    int ConnectionClass;      /* +0x44 */
    char Stats[256];          /* +0x48 "Q<rating:10><team><j|n><description>" */
};
struct MediusGetPolicyRequest         /* 44 bytes, type 36 */
{
    char MessageID[21];
    char SessionKey[17];
    int Policy;               /* +0x28 0 */
};
struct MediusGetPolicyResponse        /* cbGetPolicyRequest 0x32dbb0 */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    char PolicyText[256];     /* +0x1c UsagePolicy */
    char EndOfList;           /* +0x11c the last part (read by the release's cbGetPolicyRequest 0x349224 (release)) */
};
struct MediusChatToggleRequest        /* LobbyReadyToConnectStateHandler 0x32ccc0 (44 bytes, type 89) */
{
    char MessageID[21];
    char SessionKey[17];
    int ChatToggle;           /* +0x28 1 on entry, 0 on exit */
};
struct MediusChatToggleResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusUpdateClientStateRequest /* 0 / 1 / 2 by the ready-to-connect tick, cbLobbyServerConnect, the exit */
{
    char SessionKey[17];      /* +0x0 */
    int UserAction;           /* +0x14 */
};
struct MediusPlayerReport             /* LobbyReadyToConnectStateHandler's report */
{
    char SessionKey[17];      /* +0x0 */
    int MediusWorldID;        /* +0x14 */
    char Stats[256];          /* +0x18 */
};
struct MediusWorldReport              /* the session master's report of its game */
{
    char SessionKey[17];      /* +0x0 */
    int MediusWorldID;        /* +0x14 */
    int Unknown_18;           /* +0x18 0 */
    char GameName[64];        /* +0x1c */
    char GameStats[256];      /* +0x5c EncodeGameStats */
    int MinPlayers;           /* +0x15c 2 */
    int MaxPlayers;           /* +0x160 players and spectators */
    int GameLevel;            /* +0x164 the mission's number (atoi of its database name + 2). SOCOM 1 had friendly
                               * fire here and the mission at +0x16c */
    int PlayerSkillLevel;     /* +0x168 0 */
    int RulesSet;             /* +0x16c GetGameRulesSet: 1 friendly fire, 2 respawn */
    int LobbyWorldID;         /* +0x170 */
    int PerformanceMetric;    /* +0x174 */
    int ClanAffiliation;      /* +0x178 */
    int WorldStatus;          /* +0x17c 3 locked, 1 in the menus, 2 else */
};
struct MediusSetGameListFilterRequest /* cbLobbyServerConnect 0x32d630 (52 bytes, type 55) */
{
    char MessageID[21];
    char SessionKey[17];
    int FilterField;          /* +0x28 7 */
    int ComparisonOperator;   /* +0x2c 2 */
    int BaselineValue;        /* +0x30 LobbyWorldID */
};
struct MediusSetGameListFilterResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusAccountUpdateStatsRequest /* cbGetPlayerStats (294 bytes, type 8) */
{
    char MessageID[21];
    char SessionKey[17];
    char Stats[256];          /* +0x26 */
};
struct MediusStatusResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusGameWorldPlayerListRequest /* RefreshDMEJoinedCount 0x32d2d0 (44 bytes, type 31) */
{
    char MessageID[21];
    char SessionKey[17];
    int MediusWorldID;        /* +0x28 */
};
struct MediusGameWorldPlayerListResponse /* one player of a game (cbRefreshDMEJoinedCount 0x32d390) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int AccountID;            /* +0x1c */
    char AccountName[32];     /* +0x20 */
    char Stats[256];          /* +0x40 (Stats[12] 'j': joined the DME game) */
    int ConnectionClass;      /* +0x140 */
    char EndOfList;           /* +0x144 */
};

#ifdef __cplusplus
extern "C" {
#endif
int MediusSessionBegin(struct MediusSessionBeginRequest *request, void (*callback)(int, int, int, struct MediusSessionBeginResponse *));
int MediusSessionEnd(struct MediusSessionEndRequest *request, void (*callback)(int, int, int, struct MediusSessionEndResponse *));
int MediusVersionServer(struct MediusVersionServerRequest *request, void (*callback)(int, int, int, struct MediusVersionServerResponse *));
int MediusTextFilter(struct MediusTextFilterRequest *request, void (*callback)(int, int, int, struct MediusTextFilterResponse *));
int MediusAccountRegistration(struct MediusAccountRegistrationRequest *request, void (*callback)(int, int, int, struct MediusAccountRegistrationResponse *));
int MediusAccountLogin(struct MediusAccountLoginRequest *request, void (*callback)(int, int, int, struct MediusAccountLoginResponse *));
int MediusCreateChannel(struct MediusCreateChannelRequest *request, void (*callback)(int, int, int, struct MediusCreateChannelResponse *));
int MediusFindWorldByName(struct MediusFindWorldByNameRequest *request, void (*callback)(int, int, int, struct MediusFindWorldByNameResponse *));
int MediusJoinChannel(struct MediusJoinChannelRequest *request, void (*callback)(int, int, int, struct MediusJoinChannelResponse *));
int MediusJoinGame(struct MediusJoinGameRequest *request, void (*callback)(int, int, int, struct MediusJoinGameResponse *));
int MediusCreateGame(struct MediusCreateGameRequest *request, void (*callback)(int, int, int, struct MediusCreateGameResponse *));
int MediusGetPlayerInfo(struct MediusPlayerInfoRequest *request, void (*callback)(int, int, int, struct MediusPlayerInfoResponse *));
int MediusGetPolicy(struct MediusGetPolicyRequest *request, void (*callback)(int, int, int, struct MediusGetPolicyResponse *));
int MediusChatToggleFilter(struct MediusChatToggleRequest *request, void (*callback)(int, int, int, struct MediusChatToggleResponse *));
int MediusUpdateClientState(struct MediusUpdateClientStateRequest *request);
int MediusSendPlayerReport(struct MediusPlayerReport *report);
int MediusSendWorldReport(struct MediusWorldReport *report);
int MediusSetGameListFilter(struct MediusSetGameListFilterRequest *request, void (*callback)(int, int, int, struct MediusSetGameListFilterResponse *));
int MediusAccountUpdateStats(struct MediusAccountUpdateStatsRequest *request, void (*callback)(int, int, int, struct MediusStatusResponse *));
int MediusGetGamePlayers(struct MediusGameWorldPlayerListRequest *request, void (*callback)(int, int, int, struct MediusGameWorldPlayerListResponse *));
#ifdef __cplusplus
}
#endif

/* ---- clans */
struct MediusRemovePlayerFromClanRequest /* QuitClan 0x32db10, RemovePlayerFromClan 0x323d80 (48 bytes, type 67) */
{
    char MessageID[21];
    char SessionKey[17];
    int PlayerAccountID;      /* +0x28 */
    int ClanID;               /* +0x2c */
};
struct MediusRemovePlayerFromClanResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusClanRequest              /* the requests of one clan id: DisbandClan 0x322af0 (type 62),
                                       * GetClanRoster 0x322d80 (type 94); 44 bytes */
{
    char MessageID[21];
    char SessionKey[17];
    int ClanID;               /* +0x28 */
};
struct MediusDisbandClanResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusGetClanMemberListResponse /* one member (cbGetClanMemberList 0x322eb0: the status is at +0x3c) */
{
    char MessageID[21];
    int AccountID;            /* +0x18 */
    char AccountName[32];     /* +0x1c */
    int StatusCode;           /* +0x3c */
    char EndOfList;           /* +0x40 */
};
struct MediusLadderPositionRequest    /* GetClanMemberRanking 0x3230d0, GetLadderRanking (56 bytes, type 87) */
{
    char MessageID[21];
    char SessionKey[17];
    int AccountID;            /* +0x28 */
    int LadderStatIndex;      /* +0x2c 1 */
    int Unknown_30;           /* +0x30 10 */
    int SortOrder;            /* +0x34 1 */
};
struct MediusLadderPositionResponse   /* the status is at +0x1c */
{
    char MessageID[21];
    int LadderPosition;       /* +0x18 */
    int StatusCode;           /* +0x1c */
    int TotalRankings;        /* +0x20 */
};
struct MediusPageRequest              /* the paged clan lists: GetClanInvitationsSent (type 70),
                                       * CheckMyClanInvitations (type 69), GetMyClans (type 84); 48 bytes */
{
    char MessageID[21];
    char SessionKey[17];
    int Start;                /* +0x28 (1 for GetMyClans, else 0) */
    int PageSize;             /* +0x2c 999 */
};
struct MediusGetClanInvitationsSentResponse /* one invitation (cbGetClanInvitationsSent 0x323670) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int AccountID;            /* +0x1c */
    char AccountName[32];     /* +0x20 */
    char InviteMessage[200];  /* +0x40 */
    int ResponseStatus;       /* +0x108 0 undecided, 1 accepted, 2 declined */
    int ResponseTime;         /* +0x10c */
    char EndOfList;           /* +0x110 */
};
struct MediusAddPlayerToClanRequest   /* 244 bytes, type 66 */
{
    char MessageID[21];
    char SessionKey[17];
    int PlayerAccountID;      /* +0x28 */
    char Message[200];        /* +0x2c */
};
struct MediusAddPlayerToClanResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusRevokeClanInvitationRequest /* 44 bytes, type 72 */
{
    char MessageID[21];
    char SessionKey[17];
    int PlayerAccountID;      /* +0x28 */
};
struct MediusRevokeClanInvitationResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusAccountGetIDRequest      /* InvitePlayerToClan 0x3241c0 (70 bytes, type 1) */
{
    char MessageID[21];
    char SessionKey[17];
    char AccountName[32];     /* +0x26 */
};
struct MediusAccountGetIDResponse     /* the status is at +0x1c */
{
    char MessageID[21];
    int AccountID;            /* +0x18 */
    int StatusCode;           /* +0x1c */
};
struct MediusInvitePlayerToClanRequest /* 244 bytes, type 68 */
{
    char MessageID[21];
    char SessionKey[17];
    int PlayerAccountID;      /* +0x28 */
    char InviteMessage[200];  /* +0x2c */
};
struct MediusInvitePlayerToClanResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusCreateClanRequest        /* cbFilterClanName 0x3246a0 (76 bytes, type 61) */
{
    char MessageID[21];
    char SessionKey[17];
    int ApplicationID;        /* +0x28 (not set: 0) */
    char ClanName[32];        /* +0x2c */
};
struct MediusCreateClanResponse
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int ClanID;               /* +0x1c */
};
struct MediusUpdateClanStatsRequest   /* UpdateClanStats 0x324880 (300 bytes, type 85) */
{
    char MessageID[21];
    char SessionKey[17];
    int ClanID;               /* +0x28 */
    char Stats[256];          /* +0x2c "<badge:3><description>" */
};
struct MediusUpdateClanStatsResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusTransferClanLeadershipRequest /* TransferLeadership 0x32a330 (76 bytes, type 65) */
{
    char MessageID[21];
    char SessionKey[17];
    int NewLeaderAccountID;   /* +0x28 */
    char NewLeaderAccountName[32]; /* +0x2c */
};
struct MediusTransferClanLeadershipResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusSendClanMessageRequest   /* cbFilterClanMessage 0x32a640 (238 bytes, type 74) */
{
    char MessageID[21];
    char SessionKey[17];
    char Message[200];        /* +0x26 */
};
struct MediusSendClanMessageResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusGetMyClanMessagesResponse /* one message (cbGetMyClanMessages 0x32a790) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 (1: no messages) */
    int ClanID;               /* +0x1c */
    char Message[200];        /* +0x20 */
    char EndOfList;           /* +0xe8 */
};
struct MediusCheckMyClanInvitationsResponse /* one invitation to this player (InvitationItem's ctor 0x32acb0) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int ClanInvitationID;     /* +0x1c */
    int ClanID;               /* +0x20 */
    int ResponseStatus;       /* +0x24 */
    char Message[200];        /* +0x28 */
    int LeaderAccountID;      /* +0xf0 */
    char LeaderAccountName[32]; /* +0xf4 */
    char EndOfList;           /* +0x114 */
};
struct MediusRespondToClanInvitationRequest /* Accept / DeclineClanInvitation 0x32af30 / 0x32aeb0 (248 bytes, type 71) */
{
    char MessageID[21];
    char SessionKey[17];
    int ClanInvitationID;     /* +0x28 */
    int Response;             /* +0x2c 1 accept, 2 decline */
    char Message[200];        /* +0x30 */
};
struct MediusRespondToClanInvitationResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusGetMyClansResponse       /* the player's clan (cbGetMyClans 0x32b0d0; the lobby keeps a copy:
                                       * StoredClanInfo, 368 bytes) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int ClanID;               /* +0x1c */
    int ApplicationID;        /* +0x20 */
    char ClanName[32];        /* +0x24 */
    int LeaderAccountID;      /* +0x44 */
    char LeaderAccountName[32]; /* +0x48 */
    char ClanStats[256];      /* +0x68 "<badge:3><description>" */
    int ClanStatus;           /* +0x168 */
    char EndOfList;           /* +0x16c */
};

#ifdef __cplusplus
extern "C" {
#endif
int MediusRemovePlayerFromClan(struct MediusRemovePlayerFromClanRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusRemovePlayerFromClanResponse *));
int MediusDisbandClan(struct MediusClanRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusDisbandClanResponse *));
int MediusGetClanMemberList(struct MediusClanRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusGetClanMemberListResponse *));
int MediusLadderPosition(struct MediusLadderPositionRequest *request, void (*callback)(int, int, int, struct MediusLadderPositionResponse *));
int MediusGetClanInvitationsSent(struct MediusPageRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusGetClanInvitationsSentResponse *));
int MediusAddPlayerToClan(struct MediusAddPlayerToClanRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusAddPlayerToClanResponse *));
int MediusRevokeClanInvitation(struct MediusRevokeClanInvitationRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusRevokeClanInvitationResponse *));
int MediusAccountGetID(struct MediusAccountGetIDRequest *request, void (*callback)(int, int, int, struct MediusAccountGetIDResponse *));
int MediusInvitePlayerToClan(struct MediusInvitePlayerToClanRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusInvitePlayerToClanResponse *));
int MediusCreateClan(struct MediusCreateClanRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusCreateClanResponse *));
int MediusUpdateClanStats(struct MediusUpdateClanStatsRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusUpdateClanStatsResponse *));
int MediusTransferClanLeadership(struct MediusTransferClanLeadershipRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusTransferClanLeadershipResponse *));
int MediusSendClanMessage(struct MediusSendClanMessageRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusSendClanMessageResponse *));
int MediusCheckMyClanInvitations(struct MediusPageRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusCheckMyClanInvitationsResponse *));
int MediusRespondToClanInvitation(struct MediusRespondToClanInvitationRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusRespondToClanInvitationResponse *));
int MediusGetMyClans(struct MediusPageRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusGetMyClansResponse *));
#ifdef __cplusplus
}
#endif
/* ---- announcements and chat */
struct MediusGetAnnouncementsRequest  /* GetAnnouncements 0x3249c0 (44 bytes, type 24) */
{
    char MessageID[21];
    char SessionKey[17];
    int ApplicationID;        /* +0x28 (not set: 0) */
};
struct MediusGetAnnouncementsResponse /* one announcement (cbGetAnnouncements 0x324a50) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 (1: none) */
    int AnnouncementID;       /* +0x1c */
    char Announcement[1000];  /* +0x20 */
    char EndOfList;           /* +0x408 */
};
struct MediusGetMyClanMessagesRequest /* cbGetAnnouncements (52 bytes, type 73) */
{
    char MessageID[21];
    char SessionKey[17];
    int ClanID;               /* +0x28 */
    int Start;                /* +0x2c 1 */
    int PageSize;             /* +0x30 999 */
};
struct MediusChatMessageRequest       /* cbFilterChat 0x324de0 (112 bytes, type 49) */
{
    char MessageID[21];
    char SessionKey[17];
    int MessageType;          /* +0x28 0 */
    int TargetID;             /* +0x2c -1 */
    char Message[64];         /* +0x30 */
};

#ifdef __cplusplus
extern "C" {
#endif
int MediusGetAnnouncements(struct MediusGetAnnouncementsRequest *request, void (*callback)(int, int, int, struct MediusGetAnnouncementsResponse *));
int MediusGetMyClanMessages(struct MediusGetMyClanMessagesRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusGetMyClanMessagesResponse *));
int MediusSendChatMessage(struct MediusChatMessageRequest *request);
#ifdef __cplusplus
}
#endif
/* ---- the game and room lists, ladders */
struct MediusBanPlayerRequest         /* BanSelfFromGame 0x32dc10 (56 bytes, type 86) */
{
    char MessageID[21];
    char SessionKey[17];
    int PlayerAccountID;      /* +0x28 */
    int BanSeconds;           /* +0x2c 120 */
    int MediusWorldID;        /* +0x30 */
    int Unknown_34;           /* +0x34 0 */
};
struct MediusBanPlayerResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusClearGameListFilterRequest /* JoinGame 0x3254f0 "RANDOM" (44 bytes, type 12) */
{
    char MessageID[21];
    char SessionKey[17];
    int FilterField;          /* +0x28 7 */
};
struct MediusClearGameListFilterResponse
{
    char MessageID[21];
    int StatusCode;
};
struct MediusGameListRequest          /* GetGameList 0x32ea80, cbClearGameListFilter (48 bytes, type 32) */
{
    char MessageID[21];
    char SessionKey[17];
    int ApplicationID;        /* +0x28 10020 */
    short PageID;             /* +0x2c */
    short PageSize;           /* +0x2e 999 */
};
struct MediusGameInfoRequest          /* 44 bytes, type 28 */
{
    char MessageID[21];
    char SessionKey[17];
    int MediusWorldID;        /* +0x28 */
};
struct MediusGameInfoResponse         /* a game's details (cbGameInfo 0x32f200 copies it whole into the
                                       * game: RoomGame +0x74, 396 bytes). The game's use of the fields:
                                       * GameLevel = friendly fire, RulesSet = the mission number,
                                       * GenericField1..3 = the room's world, the performance metric, the
                                       * clan side (see MediusCreateGameRequest / MediusWorldReport) */
{
    char MessageID[21];       /* +0x0 (first byte 0: no details yet) */
    int StatusCode;           /* +0x18 */
    int ApplicationID;        /* +0x1c */
    int MinPlayers;           /* +0x20 */
    int MaxPlayers;           /* +0x24 */
    int GameLevel;            /* +0x28 */
    int PlayerSkillLevel;     /* +0x2c */
    int PlayerCount;          /* +0x30 */
    char GameStats[256];      /* +0x34 */
    char GameName[64];        /* +0x134 */
    int RulesSet;             /* +0x174 */
    int GenericField1;        /* +0x178 */
    int GenericField2;        /* +0x17c */
    int GenericField3;        /* +0x180 */
    int WorldStatus;          /* +0x184 (3: locked) */
    int GameHostType;         /* +0x188 */
};
struct MediusGetWorldSecurityLevelRequest /* 48 bytes, type 29 */
{
    char MessageID[21];
    char SessionKey[17];
    int MediusWorldID;        /* +0x28 */
    int AppType;              /* +0x2c 0 */
};
struct MediusGetWorldSecurityLevelResponse
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int MediusWorldID;        /* +0x1c */
    int AppType;              /* +0x20 */
    int SecurityLevel;        /* +0x24 1: a password */
};
struct MediusChannelInfoRequest       /* cbRoomList 0x32e050 (44 bytes, type 29; message id "DoUpdate"
                                       * on the list's last room) */
{
    char MessageID[21];
    char SessionKey[17];
    int MediusWorldID;        /* +0x28 */
};
struct MediusChannelInfoResponse      /* cbChannelInfo 0x32e810 */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    char LobbyName[64];       /* +0x1c */
    int ActivePlayerCount;    /* +0x5c */
    int MaxPlayers;           /* +0x60 */
};
struct MediusLadderListRequest        /* GetSurroundingLadderPosition 0x3295e0 (60 bytes, type 88) */
{
    char MessageID[21];
    char SessionKey[17];
    int LadderStatIndex;      /* +0x28 1 */
    int Unknown_2c;           /* +0x2c 10 */
    int SortOrder;            /* +0x30 1 */
    int StartPosition;        /* +0x34 */
    int PageSize;             /* +0x38 */
};
struct MediusLadderListResponse       /* one row (the status is at +0x40) */
{
    char MessageID[21];
    int AccountID;            /* +0x18 */
    char AccountName[32];     /* +0x1c */
    int LadderPosition;       /* +0x3c */
    int StatusCode;           /* +0x40 */
    char EndOfList;           /* +0x44 */
};

#ifdef __cplusplus
extern "C" {
#endif
int MediusBanPlayer(struct MediusBanPlayerRequest *request, void (*callback)(int, int, int, struct MediusBanPlayerResponse *));
int MediusClearGameListFilter(struct MediusClearGameListFilterRequest *request, void (*callback)(int, int, int, struct MediusClearGameListFilterResponse *));
int MediusGetGames(struct MediusGameListRequest *request, void (*callback)(int, int, int, struct MediusGameListResponse *));
int MediusGetGameInfo(struct MediusGameInfoRequest *request, void (*callback)(int, int, int, struct MediusGameInfoResponse *));
int MediusGetWorldSecurityLevel(struct MediusGetWorldSecurityLevelRequest *request, void (*callback)(int, int, int, struct MediusGetWorldSecurityLevelResponse *));
int MediusGetChannelInfo(struct MediusChannelInfoRequest *request, void (*callback)(int, int, int, struct MediusChannelInfoResponse *));
int MediusLadderList(struct MediusLadderListRequest *request, void (*callback)(int, int, int, struct MediusLadderListResponse *));
#ifdef __cplusplus
}
#endif

/* ---- gamez/zLobby (SOCOM 2): the servers' information. Same rules */
struct MediusGetUniverseInformationRequest /* CSMGetServerList::StateFinish 0x449990 (s2) (36 bytes) */
{
    char MessageID[21];       /* the only bytes the game clears */
    unsigned int InfoType;    /* +0x18 3: servers and news */
    int CharacterEncoding;    /* +0x1c 2 */
    int Language;             /* +0x20 1 */
};
struct MediusUniverseStatusListResponse /* one server (cbUniverseStatusList 0x44b7f0 (s2), 560 bytes) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    char UniverseName[128];   /* +0x1c */
    char DNS[128];            /* +0x9c the host */
    int Port;                 /* +0x11c */
    char UniverseDescription[256]; /* +0x120 */
    int Status;               /* +0x220 0: it can be used */
    int UserCount;            /* +0x224 */
    int MaxUsers;             /* +0x228 */
    char EndOfList;           /* +0x22c */
};
struct MediusUniverseNewsResponse     /* one piece of news (cbUniverseNews 0x44bbc0 (s2), 288 bytes) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    char News[256];           /* +0x1c */
    char EndOfList;           /* +0x11c */
};

/* ---- gamez/zLobby (SOCOM 2): players by name, friends, ignored players */
struct MediusPlayerOnlineState        /* in the lists of friends and of a clan's members (140 bytes) */
{
    int ConnectStatus;        /* +0x0 0: not there */
    int MediusLobbyWorldID;   /* +0x4 */
    int MediusGameWorldID;    /* +0x8 */
    char LobbyName[64];       /* +0xc */
    char GameName[64];        /* +0x4c */
};
struct MediusFindPlayerRequest        /* SendChat 0x4432b0, InviteBuddy 0x450640 (s2) (80 bytes) */
{
    char MessageID[21];
    char SessionKey[17];
    int SearchType;           /* +0x28 1: by name */
    int AccountID;            /* +0x2c */
    char AccountName[32];     /* +0x30 */
};
struct MediusFindPlayerResponse       /* cbFindChatPlayerID 0x443460 (s2) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int ApplicationID;        /* +0x1c */
    char ApplicationName[32]; /* +0x20 */
    int ApplicationType;      /* +0x40 */
    int MediusWorldID;        /* +0x44 */
    int AccountID;            /* +0x48 */
    char AccountName[32];     /* +0x4c */
    char EndOfList;           /* +0x6c */
};
struct MediusBuddyRequest             /* one player, for the five below (44 bytes) */
{
    char MessageID[21];
    char SessionKey[17];
    int AccountID;            /* +0x28 */
};
struct MediusBuddyConfirmationResponse /* the asked player agreed (cbBuddyListConfirmation 0x450090 (s2)) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int AccountID;            /* +0x1c */
};
struct MediusAddToBuddyListFwdConfirmationRequest /* another player asks (BuddyConfirmationDB::Add 0x451020 (s2), 60 bytes) */
{
    char MessageID[21];
    int OriginatorAccountID;  /* +0x18 */
    char OriginatorAccountName[32]; /* +0x1c */
};
struct MediusBuddyAddConfirmationRequest /* ConfirmBuddy 0x44ffa0 (s2) (52 bytes) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 0: yes */
    char SessionKey[17];      /* +0x1c */
    int AccountID;            /* +0x30 */
};
struct MediusBuddyListRequest         /* GetBuddyList 0x4509d0 (s2) */
{
    char MessageID[21];
};
struct MediusBuddyListResponse        /* one friend (cbGetBuddyList 0x450a20 (s2), 208 bytes) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int AccountID;            /* +0x1c */
    char AccountName[32];     /* +0x20 */
    struct MediusPlayerOnlineState OnlineState; /* +0x40 */
    char EndOfList;           /* +0xcc */
};
struct MediusIgnoreListRequest        /* GetIgnoreList 0x4502d0 (s2) (38 bytes) */
{
    char MessageID[21];
    char SessionKey[17];
};
struct MediusIgnoreListResponse       /* one ignored player (cbGetIgnoreList 0x450340 (s2), 72 bytes) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int AccountID;            /* +0x1c */
    char AccountName[32];     /* +0x20 */
    int PlayerStatus;         /* +0x40 0: not there */
    char EndOfList;           /* +0x44 */
};

/* ---- gamez/zLobby (SOCOM 2): the clan's leader's messages, its members with their stats, the ladders */
struct MediusModifyClanMessageRequest /* ModifyClanMessage 0x436170 (s2) (244 bytes) */
{
    char MessageID[21];
    char SessionKey[17];
    int ClanMessageID;        /* +0x28 */
    char Message[200];        /* +0x2c */
};
struct MediusDeleteClanMessageRequest /* DeleteClanMessage 0x4360c0 (s2) (44 bytes) */
{
    char MessageID[21];
    char SessionKey[17];
    int ClanMessageID;        /* +0x28 */
};
struct MediusGetAllClanMessagesResponse /* one message (cbGetLeaderMessages 0x436440 (s2), 240 bytes) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int ClanMessageID;        /* +0x1c */
    char Message[200];        /* +0x20 */
    int MessageStatus;        /* +0xe8 */
    char EndOfList;           /* +0xec */
};
struct MediusClanMemberInfoRequest    /* GetClanRoster 0x436ab0 (s2) (36 bytes, no session key) */
{
    char MessageID[21];
    int ClanID;               /* +0x18 */
    int LadderStatIndex;      /* +0x1c 0 */
    int SortOrder;            /* +0x20 1 */
};
struct MediusClanMemberInfoResponse   /* one member (cbGetClanMemberList 0x436b50 (s2), 476 bytes) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int AccountID;            /* +0x1c */
    char AccountName[32];     /* +0x20 */
    char Stats[256];          /* +0x40 */
    struct MediusPlayerOnlineState OnlineState; /* +0x140 */
    int LadderStat;           /* +0x1cc */
    int LadderPosition;       /* +0x1d0 */
    int TotalRankings;        /* +0x1d4 */
    char EndOfList;           /* +0x1d8 */
};
struct MediusUpdateLadderStatsWideRequest /* UpdateAccountStats 0x449220, UpdateClanRanking 0x437fa0 (s2) (88 bytes, no session key) */
{
    char MessageID[21];
    int LadderType;           /* +0x18 0 players, 1 clans */
    int Stats[15];            /* +0x1c the first is the rating */
};

#ifdef __cplusplus
extern "C" {
#endif
int MediusFindPlayer(struct MediusFindPlayerRequest *request, void (*callback)(int, int, int, struct MediusFindPlayerResponse *));
int MediusAddToBuddyList(struct MediusBuddyRequest *request, void (*callback)(int, int, int, struct MediusStatusResponse *));
int MediusRemoveFromBuddyList(struct MediusBuddyRequest *request, void (*callback)(int, int, int, struct MediusStatusResponse *));
int MediusBuddyGetPermission(struct MediusBuddyRequest *request, void (*callback)(int, int, int, struct MediusBuddyConfirmationResponse *));
int MediusBuddyAddConfirmation(struct MediusBuddyAddConfirmationRequest *request);
int MediusGetBuddyList_ExtraInfo(struct MediusBuddyListRequest *request, void (*callback)(int, int, int, struct MediusBuddyListResponse *)); /* 0x49b990 (s2) */
int MediusGetIgnoreList(struct MediusIgnoreListRequest *request, void (*callback)(int, int, int, struct MediusIgnoreListResponse *)); /* 0x499ff8 (s2) */
int MediusAddToIgnoreList(struct MediusBuddyRequest *request, void (*callback)(int, int, int, struct MediusStatusResponse *)); /* 0x49a098 (s2) */
int MediusRemoveFromIgnoreList(struct MediusBuddyRequest *request, void (*callback)(int, int, int, struct MediusStatusResponse *)); /* 0x49a138 (s2) */
int MediusModifyClanMessage(struct MediusModifyClanMessageRequest *request, void (*callback)(int, int, int, struct MediusStatusResponse *));
int MediusDeleteClanMessage(struct MediusDeleteClanMessageRequest *request, void (*callback)(int, int, int, struct MediusStatusResponse *));
int MediusGetAllClanMessages(struct MediusPageRequest *request, void (*callback)(int, int, int, struct MediusGetAllClanMessagesResponse *));
int MediusGetClanMemberList_ExtraInfo(struct MediusClanMemberInfoRequest *request, void (*callback)(enum MediusErrorCode, enum MediusErrorCode, enum MediusErrorCode, struct MediusClanMemberInfoResponse *)); /* 0x497540 (s2) */
int MediusUpdateLadderStatsWide(struct MediusUpdateLadderStatsWideRequest *request, void (*callback)(int, int, int, struct MediusStatusResponse *)); /* 0x49bd80 (s2) */
/* 0x49b8d0 (s2): the news to the first callback, the servers to the second */
int MediusGetUniverseInformation(struct MediusGetUniverseInformationRequest *request, void (*newsCallback)(int, int, int, struct MediusUniverseNewsResponse *), void (*statusCallback)(int, int, int, struct MediusUniverseStatusListResponse *));
#ifdef __cplusplus
}
#endif

/* ---- gamez/zLobby (SOCOM 2), part 2: the lists with every record's details, the ladders. The calls' and the
 * members' names are the library's own as far as they are known (the first two answers' type names stand in the
 * ELF), else guesses after them */
struct MediusGameList_ExtraInfoRequest /* GetGameList 0x432ab0 (s2) (26 bytes, no session key) */
{
    char MessageID[21];
    short PageID;             /* +0x16 1 */
    short PageSize;           /* +0x18 256 or 999 */
};
struct MediusGameList_ExtraInfoResponse /* one game (cbGameList 0x432c70 (s2), 400 bytes); a LAN game's host tells of
                                       * it with the same record (CZNetwork::zNetRegisterLanMessages 0x391890 (s2)) */
{
    char MessageID[21];       /* +0x0 */
    int StatusCode;           /* +0x18 */
    int MediusWorldID;        /* +0x1c -1: none. LAN: the host's address */
    unsigned short PlayerCount; /* +0x20 players and spectators */
    unsigned short MinPlayers; /* +0x22 */
    unsigned short MaxPlayers; /* +0x24 */
    int GameLevel;            /* +0x28 the mission's number, 0: see GameStats */
    int PlayerSkillLevel;     /* +0x2c */
    int RulesSet;             /* +0x30 1 friendly fire, 2 respawn */
    int GenericField1;        /* +0x34 the room's world. LAN: the host's port */
    int GenericField2;        /* +0x38 the speed */
    int GenericField3;        /* +0x3c the clans it is for (EncodeTeamGame) */
    int WorldSecurityLevel;   /* +0x40 1 a password for players, 4 one for spectators, -1 unknown */
    int WorldStatus;          /* +0x44 3: locked */
    int GameHostType;         /* +0x48 */
    char GameName[64];        /* +0x4c */
    char GameStats[256];      /* +0x8c EncodeGameStats */
    char EndOfList;           /* +0x18c */
};
struct MediusChannelList_ExtraInfoRequest /* GetRoomList 0x433b00 (s2) (26 bytes, no session key) */
{
    char MessageID[21];
    short PageID;             /* +0x16 1 */
    short PageSize;           /* +0x18 999 */
};
struct MediusLobbyWorldPlayerList_ExtraInfoRequest /* GetRoomPlayerList 0x440560 (s2) (28 bytes, no session key) */
{
    char MessageID[21];
    int MediusWorldID;        /* +0x18 */
};
/* one player of a room (cbRoomPlayerList 0x440680 (s2), 208 bytes): as MediusBuddyListResponse */
struct MediusLobbyWorldPlayerList_ExtraInfoResponse
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int AccountID;            /* +0x1c */
    char AccountName[32];     /* +0x20 */
    struct MediusPlayerOnlineState OnlineState; /* +0x40 */
    char EndOfList;           /* +0xcc */
};
struct MediusLadderList_ExtraInfoRequest /* GetSurroundingLadderPosition 0x43b1a0; the clans' too, GetClanLadderList
                                       * 0x43a480 (s2) (40 bytes, no session key) */
{
    char MessageID[21];
    int LadderStatIndex;      /* +0x18 0 */
    int SortOrder;            /* +0x1c 1 */
    int StartPosition;        /* +0x20 */
    int PageSize;             /* +0x24 */
};
struct MediusLadderList_ExtraInfoResponse /* one player (LadderRankingDB::Add 0x43ba50 (s2)) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int LadderPosition;       /* +0x1c */
    int LadderStat;           /* +0x20 the rating */
    char AccountName[32];     /* +0x24 */
    char AccountStats[256];   /* +0x44 */
    char EndOfList;           /* +0x144 */
};
struct MediusLadderPosition_ExtraInfoRequest /* GetLadderRanking 0x43ad20; the clans' too, GetClanRanking
                                       * 0x43aa30 (s2) (36 bytes, no session key) */
{
    char MessageID[21];
    int ID;                   /* +0x18 the account, the clan */
    int LadderStatIndex;      /* +0x1c 0 */
    int SortOrder;            /* +0x20 1 */
};
struct MediusLadderPosition_ExtraInfoResponse /* cbGetLadderRanking 0x43ad80 (s2) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int LadderPosition;       /* +0x1c */
    int TotalRankings;        /* +0x20 */
};
struct MediusClanLadderListResponse   /* one clan (ClanLadderDB::Add 0x43b8f0 (s2), 72 bytes) */
{
    char MessageID[21];
    int ClanID;               /* +0x18 */
    char ClanName[32];        /* +0x1c */
    int LadderPosition;       /* +0x3c */
    int StatusCode;           /* +0x40 */
    char EndOfList;           /* +0x44 */
};
struct MediusClanLadderPositionResponse /* cbGetClanLadderRanking 0x43aaf0 (s2) */
{
    char MessageID[21];
    int LadderPosition;       /* +0x18 */
    int Unknown_1c;
    int StatusCode;           /* +0x20 */
};
struct MediusGetTotalRankingsRequest  /* GetClanRanking (28 bytes, no session key) */
{
    char MessageID[21];
    int LadderType;           /* +0x18 0 players, 1 clans */
};
struct MediusGetTotalRankingsResponse /* cbGetTotalRankings 0x43aec0 (s2) */
{
    char MessageID[21];
    int StatusCode;           /* +0x18 */
    int TotalRankings;        /* +0x1c */
};
#ifdef __cplusplus
extern "C" {
#endif
int MediusGameList_ExtraInfo(struct MediusGameList_ExtraInfoRequest *request, void (*callback)(int, int, int, struct MediusGameList_ExtraInfoResponse *)); /* 0x49bb40 (s2) */
int MediusChannelList_ExtraInfo(struct MediusChannelList_ExtraInfoRequest *request, void (*callback)(int, int, int, MediusChannelList_ExtraInfoResponse *)); /* 0x49bbd0 (s2) */
int MediusGetLobbyPlayers_ExtraInfo(struct MediusLobbyWorldPlayerList_ExtraInfoRequest *request, void (*callback)(int, int, int, struct MediusLobbyWorldPlayerList_ExtraInfoResponse *)); /* 0x49bab0 (s2) */
int MediusLadderList_ExtraInfo(struct MediusLadderList_ExtraInfoRequest *request, void (*callback)(int, int, int, struct MediusLadderList_ExtraInfoResponse *)); /* 0x49bc60 (s2) */
int MediusLadderPosition_ExtraInfo(struct MediusLadderPosition_ExtraInfoRequest *request, void (*callback)(int, int, int, struct MediusLadderPosition_ExtraInfoResponse *)); /* 0x49bcf0 (s2) */
int MediusClanLadderList(struct MediusLadderList_ExtraInfoRequest *request, void (*callback)(int, int, int, struct MediusClanLadderListResponse *)); /* 0x497420 (s2) */
int MediusClanLadderPosition(struct MediusLadderPosition_ExtraInfoRequest *request, void (*callback)(int, int, int, struct MediusClanLadderPositionResponse *)); /* 0x4974b0 (s2) */
int MediusGetTotalRankings(struct MediusGetTotalRankingsRequest *request, void (*callback)(int, int, int, struct MediusGetTotalRankingsResponse *)); /* 0x49ba20 (s2) */
#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_MEDIUS_H */
