/* Port compatibility header: declarations the game source takes from the SCE-RT
 * Medius DME library ("dme version: 1.16.S033", string at 0x43e1f8; C API such as
 * NetCreateObject at 0x41cb18). The original header name is unknown: `dme.h` is a
 * port guess. Shared and append-only: add declarations, never rewrite or reorder
 * others' lines. The online layer is stubbed offline later; these exist so the
 * declarations in src compile. */
#ifndef SOCOM_COMPAT_DME_H
#define SOCOM_COMPAT_DME_H

/* Passed by value in one GPR word (CZNetwork::zNetCreateObject 0x321860 forwards
 * a2/a3 to NetCreateObject; CZBroadcastSchedule::CZBroadcastSchedule 0x322300 stores
 * a2 with sw). Enumerators unknown: port: unproven. */
enum NetOwnershipStatus {};
enum NetObjectLifespan {};
enum NetThresholdMethod {};

/* By value in cbDMENetPingCallback__F12NetErrorCodePcUi (zNetMedius.cpp). Enumerators
 * unknown: port: unproven. */
enum NetErrorCode {};

/* ---- socom-port-mod-znet (2026-11-14): the records and calls of the DME layer (zNetDme.cpp) and
 * the lobby (zNetMedius.cpp). No DWARF for any SDK record: layouts from the game's copies and
 * stack frames (offsets given), member names guessed where noted. The calls are C (unmangled
 * symbols); the port's offline stand-ins are in port/compat/dme_offline.cpp. */

/* a server's address (24 bytes; LogNetAddressList 0x442990, LanJoinGame 0x451ad0 (SOCOM 2's prototype)) */
typedef struct NetAddress
{
    int AddressType;             /* +0x0 0: none, 1: as text */
    char Address[16];            /* +0x4 */
    int Port;                    /* +0x14 */
} NetAddress;
typedef struct NetAddressList
{
    NetAddress AddressList[2];
} NetAddressList;
/* a server connection's address and keys (156 bytes; copied by value: CZOnlineLobby::
 * SetConnectionInfo 0x329f00, AuxInitNetwork 0x328b90) */
typedef struct NetConnectionInfo
{
    int Type;                    /* +0x0 2: straight to a machine of the local network */
    NetAddressList AddressList;  /* +0x4 */
    int WorldID;                 /* +0x34 port: name guessed */
    unsigned char ServerKey[64]; /* +0x38 an RSA public key (AuxInitNetwork clears it) */
    char SessionKey[17];         /* +0x78 */
    char AccessKey[17];          /* +0x89 */
} NetConnectionInfo;

/* The parameter and result blocks below have the layouts of SOCOM 2's library (addresses: its prototype;
 * member names guessed): zNetDme.cpp is the only user. */

/* a piece of a text the server sends (CZNetwork::zNetServerMessageCallback 0x392970) */
typedef struct NetServerMessage
{
    int Unknown_00;
    unsigned char Severity;      /* +0x4 */
    unsigned char Unknown_05[11];
    unsigned char LastPiece;     /* +0x10 the text is complete */
    unsigned char Unknown_11[3];
    char *Text;                  /* +0x14 */
} NetServerMessage;

/* NetInitialize's parameters (CZNetwork::zNetInitialize 0x392870, 32 bytes) */
typedef struct NetInitializeParams
{
    int Unknown_00;
    int ApplicationId;           /* +0x4 10200 */
    unsigned char *KeyPair;      /* +0x8 CZOnlineLobby::GetKeyPair */
    int Unknown_0c;
    int Unknown_10;
    void (*ServerMessageCallback)(NetServerMessage *); /* +0x14 */
    void *ServerMessageUserData; /* +0x18 0 */
    int Unknown_1c;
} NetInitializeParams;

/* NetInitialize's result (24 bytes, cleared by the game) */
typedef struct NetInitializeOutParams
{
    int Unknown_00;
    int ErrorCode;               /* +0x4 0 = success */
    int Unknown_08[4];
} NetInitializeOutParams;

/* the result blocks of NetConnect / NetHostPeerToPeer: the error code at +0x4 and the connection
 * index at +0x8 */
typedef struct NetOutParams
{
    int Unknown_00;
    int ErrorCode;               /* +0x4 0 = success */
    int ConnectionIndex;         /* +0x8 */
    int Unknown_0c;
} NetOutParams;

/* a voice frame that came in, given to CZNetVoice::PlaybackCallback 0x394560 */
typedef struct NetVoicePlayback
{
    int Format;                  /* +0x0 1 = compressed */
    int ClientIndex;             /* +0x4 who talks */
    unsigned char *Data;         /* +0x8 */
    int Length;                  /* +0xc bytes */
    int UsedLength;              /* +0x10 out */
} NetVoicePlayback;

/* the frame the library wants to send, asked for with CZNetVoice::RecordCallback 0x3946f0 */
typedef struct NetVoiceRecord
{
    int Format;                  /* +0x0 out */
    unsigned char *Buffer;       /* +0x4 */
    int BufferSize;              /* +0x8 */
    int Length;                  /* +0xc out: the bytes put there */
} NetVoiceRecord;

/* the voice part of the connection's parameters (CZNetVoice::SetupConnection 0x394ff0, 84 bytes) */
typedef struct NetVoiceParams
{
    int Unknown_00;
    int Enabled;                 /* +0x4 1 */
    int ChannelCount;            /* +0x8 12 */
    int Unknown_0c;
    int Unknown_10;              /* 0 */
    int Unknown_14[6];           /* +0x14 */
    void (*RecordCallback)(NetVoiceRecord *);    /* +0x2c */
    int Unknown_30;
    void (*PlaybackCallback)(NetVoicePlayback *); /* +0x34 */
    int Unknown_38[7];
} NetVoiceParams;

/* what the connect and disconnect callbacks are told (zRemoteClientConnectsCallback 0x233f20, 24 bytes) */
typedef struct NetConnectEvent
{
    int ConnectionIndex;         /* +0x0 */
    int ClientIndex;             /* +0x4 */
    int Unknown_08;
    int Unknown_0c;
    unsigned int UserFlags;      /* +0x10 of the client's NetConnectParams or NetHostPeerToPeerParams */
    int Unknown_14;
} NetConnectEvent;

/* NetConnect's parameters (CZNetwork::zNetConnect 0x392070, 296 bytes) */
typedef struct NetConnectParams
{
    int Unknown_00;
    int Unknown_04;
    NetConnectionInfo ConnectInfo;                         /* +0x8 */
    unsigned char Unknown_a4[16];
    void (*ConnectCallback)(NetConnectEvent *);            /* +0xb4 */
    int Unknown_b8;
    void (*DisconnectCallback)(NetConnectEvent *);         /* +0xbc */
    unsigned char Unknown_c0[12];
    NetVoiceParams Voice;                                  /* +0xcc */
    unsigned int UserFlags;                                /* +0x120 what the host's connect callback gets of this client */
    int Unknown_124;
} NetConnectParams;

/* NetHostPeerToPeer's parameters (CZNetwork::zNetHost 0x391eb0, 128 bytes) */
typedef struct NetHostPeerToPeerParams
{
    int Unknown_00;
    int Unknown_04;                                        /* 0 */
    int Unknown_08;
    void (*ConnectCallback)(NetConnectEvent *);            /* +0xc */
    int Unknown_10;
    void (*DisconnectCallback)(NetConnectEvent *);         /* +0x14 */
    int Unknown_18;
    int MaxClients;                                        /* +0x1c */
    NetVoiceParams Voice;                                  /* +0x20 */
    unsigned int UserFlags;                                /* +0x74 */
    int Unknown_78[2];
} NetHostPeerToPeerParams;

/* what NetJoin's callback is told (CZNetwork::zNetJoinCallback 0x391e10) */
typedef struct NetJoinEvent
{
    int Event;                   /* +0x0 0 joined, 1 left, 0xffffff neither */
    int ConnectionIndex;         /* +0x4 */
    int ClientIndex;             /* +0x8 */
    void *UserData;              /* +0xc */
} NetJoinEvent;

/* NetJoin's parameters (CZNetwork::zNetJoin 0x391d60, 56 bytes) */
typedef struct NetJoinParams
{
    int Unknown_00;
    int ConnectionIndex;         /* +0x4 */
    char ClientName[12];         /* +0x8 */
    int ObjectCount;             /* +0x14 */
    int StreamCount;             /* +0x18 */
    int Unknown_1c;              /* +0x1c 2 */
    int Unknown_20;
    int Unknown_24;
    void (*JoinCallback)(NetJoinEvent *); /* +0x28 */
    void *UserData;              /* +0x2c */
    int Unknown_30[2];
} NetJoinParams;

typedef struct NetJoinOutParams
{
    int Unknown_00[2];
} NetJoinOutParams;

/* how the join stands (CZNetwork::zNetCheckJoin 0x391ac0; the library's 0x458a78 fills it) */
typedef struct NetJoinStatus
{
    int Status;                  /* +0x0 */
    int ValidClientCount;        /* +0x4 */
    int ClientCount;             /* +0x8 the valid ones and those still joining */
} NetJoinStatus;

/* a client's voice channel (0x467268, CZNetVoice::PlaybackCallback 0x394560) */
typedef struct NetClientVoiceChannel
{
    int ConnectionIndex;         /* +0x0 */
    int ClientIndex;             /* +0x4 */
    int Joined;                  /* +0x8 */
    int Channel;                 /* +0xc */
} NetClientVoiceChannel;

#ifdef __cplusplus
extern "C" {
#endif
int NetSetDefaultInitializeParams(NetInitializeParams *params);
int NetInitialize(NetInitializeParams *params, NetInitializeOutParams *out);
int NetGetMyIpAddress(char *address);
int NetClose(void);
/* release (SCUS-971.34): zNetInitialize 0x33cc20 calls it (0x4173b8: the message layer's send and
 * receive buffer sizes stored, 0) */
int NetSetBufferSize(int sendSize, int receiveSize);
int NetTick(void);
int NetUpdate(void);
int NetSetDefaultConnectParams(NetConnectParams *params);
int NetConnect(NetConnectParams *params, NetOutParams *out);
int NetDisconnect(int connection);
int NetJoin(NetJoinParams *params, NetJoinOutParams *out);
int NetLeave(int connection);
int NetGetValidClientCount(int *count, int connection);
int NetGetSessionMasterClientIndex(int *index, int connection);
int NetGetMyClientIndex(int *index, int connection);
int NetGetClient(void **client, int connection, int index);
int NetGetObject(void **object, int index);
int NetGetLocalTime(int *time);
int NetGetTime(int *time);
int NetCreateObject(int *index, enum NetOwnershipStatus ownership, enum NetObjectLifespan lifespan, unsigned int a,
    int b, unsigned int c, int d, void *data, char *name, int e);
int NetSendApplicationMessage(int messageClass, int connection, int client, int type, int length, unsigned char *data);
int NetRegisterRemoteObjectCallback(int type, void (*createCallback)(int, int), void (*updateCallback)(int, int, int),
    void (*destroyCallback)(int, int));
#ifdef __cplusplus
}
#endif

/* ---- socom-port-mod-znet2 (2026-11-14): the lobby's ping of its connection
 * (LobbyReadyToConnectStateHandler 0x32ccc0: the lobby connection, 0xffff, cbDMENetPingCallback, which
 * gets the error, a text and the time) */
#ifdef __cplusplus
extern "C" {
#endif
int NetPing(int connection, int unknown, void (*callback)(enum NetErrorCode, char *, unsigned int));
/* the application packets (DMERegister 0x201920, src/gamez/zFTS/fts_network_dme.cpp): a message
 * started, one field per member of a template (the field's address in the template, its size, its
 * count), then registered with its packet-type word and handler; and the client's own net object
 * (ftsNetworkPlayerInit 0x2014d0) */
int NetRegisterMessageStart(void);
int NetMessageField(void *message, void *field, int size, int count);
int NetRegisterApplicationMessage(int *packetType, int (*handler)(int, int, int, void *));
int NetSetMyClientObject(int object);
#ifdef __cplusplus
}
#endif

/* ---- socom-port-mod-final (2026-11-14): the net object structures (CZ*State::zNetRegister*: a structure
 * started, one field per member - its id word, offset, size, type, count, broadcast schedule - registered
 * by name and size), an object freed (NetFreeObject 0x41a370) and its full update sent (0x41d4b0) */
#ifdef __cplusplus
extern "C" {
#endif
int NetRegisterObjectStart(void);
int NetObjectField(int *fieldId, int offset, int size, int type, int count, void *schedule);
int NetRegisterStructure(int *index, const char *name, int size);
int NetFreeObject(int index);
int NetSendObjectFullUpdate(int client, int index);
#ifdef __cplusplus
}
#endif

/* ---- SOCOM 2's further calls (zNetDme.cpp, zNetVoice.cpp; addresses: its prototype, the wrappers that
 * take the library's lock). Names with a (g) are guesses from what the callee does. */
#ifdef __cplusplus
extern "C" {
#endif
int NetRegisterMallocFreeCallbacks(void *(*allocate)(unsigned int), int (*release)(void *)); /* 0x464d80 */
int NetSetDefaultJoinParams(NetJoinParams *params);                                          /* 0x465480 (g) */
int NetSetDefaultHostPeerToPeerParams(NetHostPeerToPeerParams *params);                      /* 0x464f80 */
int NetHostPeerToPeer(NetHostPeerToPeerParams *params, NetOutParams *out);                   /* 0x465018 */
int NetGetConnectStatus(int *status, int connection);                                        /* 0x4666b0: 2 = still connecting */
int NetGetJoinStatus(NetJoinStatus *status, int connection);                                 /* 0x466800 (g) */
int NetGetCurrentUDPSourceBinaryIP(unsigned char *address);                                  /* 0x4662f0 */
int NetSendMessageByUDPToIP(int transport, const unsigned char *address, int messageClass, int type, int length, void *data); /* 0x464840 */
int NetRequestObjectPrivateOwnership(int object);                                            /* 0x466c58 (g) */
int NetRequestServersOnSubnet(void (*callback)(char *address, int port));                     /* 0x4655c0 (g): asks the machines of the LAN; the callback for each that answers */
int NetIpStringToBinary(unsigned char *address, const char *text);                           /* 0x465d90 (g): "1.2.3.4" to 4 bytes; 0 = success */
int NetIpBinaryToString(char *text, const unsigned char *address);                           /* 0x465e38 (g) */
int NetReleaseObjectPrivateOwnership(int object);                                            /* 0x466cf0 (g) */
/* voice (all g): a client's own channel, who holds a channel, a client's channel, the end of a sent
 * frame, whether a frame may be sent */
int NetJoinVoiceChannel(int connection, int channel);                                        /* 0x467060 */
int NetGetVoiceChannelStatus(int connection, int channel, int *status);                      /* 0x4671b0 */
int NetGetClientVoiceChannel(int connection, int client, NetClientVoiceChannel *out);        /* 0x467268 */
int NetStopVoice(int connection, int format);                                                /* 0x467320 */
int NetCanSendVoice(int connection, int *canSend);                                 /* 0x4673c8 */
#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_DME_H */
