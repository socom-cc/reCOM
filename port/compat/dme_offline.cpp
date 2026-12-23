/* Functional port lane: offline stand-ins for the SCE-RT DME library (the game-session network
 * layer, "dme version: 1.16.S033"; provider code in the ELF). Not SCE-RT code; nothing here is
 * evidence for the matching lane. The port has no network: every call answers the way the game's
 * callers (CZNetwork in src/gamez/zNetwork/zNetDme.cpp, the lobby) take as "not available":
 *   - NetInitialize / NetConnect / NetJoin: error code 1 in the result (or return), never 0: the
 *     DME layer is not initialised (m_network_init stays 0), not connected, not joined;
 *   - the getters (NetGetObject, NetGetClient, the client indices and counts, the times): a
 *     nonzero error, so the CZNetwork wrappers answer NULL / -1 / 0;
 *   - NetTick / NetUpdate / NetClose / NetLeave / NetDisconnect / the registrations: nothing to do (0;
 *     NetTickThreadEntry keeps its 1/20 s sleep);
 *   - NetSetDefault*Params: zeroed parameter blocks.
 * NetGetBandwidthInfo is another worker's (net_bandwidth_offline.c). */
#include <string.h>
#include <dme.h>

extern "C" void socom_port_trace(const char *fmt, ...);

#define NET_OFFLINE_ERROR 1 /* port: any nonzero NetErrorCode; the game only tests for 0 */

extern "C" {

int NetSetDefaultInitializeParams(NetInitializeParams *params)
{
    memset(params, 0, sizeof(*params));
    return 0;
}

int NetInitialize(NetInitializeParams *params, NetInitializeOutParams *out)
{
    (void)params;
    memset(out, 0, sizeof(*out));
    out->ErrorCode = NET_OFFLINE_ERROR;
    socom_port_trace("NET: NetInitialize: DME offline in the port -> error %d", NET_OFFLINE_ERROR);
    return NET_OFFLINE_ERROR;
}

int NetGetMyIpAddress(char *address)
{
    if (address != NULL)
        address[0] = '\0';
    return NET_OFFLINE_ERROR;
}

int NetClose(void)
{
    return 0;
}

/* release: nothing to size offline; 0 as the library answers */
int NetSetBufferSize(int sendSize, int receiveSize)
{
    (void)sendSize;
    (void)receiveSize;
    return 0;
}

int NetTick(void)
{
    return 0;
}

int NetUpdate(void)
{
    return 0;
}

int NetSetDefaultConnectParams(NetConnectParams *params)
{
    memset(params, 0, sizeof(*params));
    return 0;
}

int NetConnect(NetConnectParams *params, NetOutParams *out)
{
    (void)params;
    memset(out, 0, sizeof(*out));
    out->ErrorCode = NET_OFFLINE_ERROR;
    out->ConnectionIndex = -1;
    socom_port_trace("NET: NetConnect: DME offline in the port -> error %d", NET_OFFLINE_ERROR);
    return NET_OFFLINE_ERROR;
}

int NetDisconnect(int connection)
{
    (void)connection;
    return 0;
}

int NetJoin(NetJoinParams *params, NetJoinOutParams *out)
{
    (void)params;
    memset(out, 0, sizeof(*out));
    return NET_OFFLINE_ERROR;
}

int NetLeave(int connection)
{
    (void)connection;
    return 0;
}

int NetGetValidClientCount(int *count, int connection)
{
    (void)connection;
    if (count != NULL)
        *count = 0;
    return NET_OFFLINE_ERROR;
}

int NetGetSessionMasterClientIndex(int *index, int connection)
{
    (void)index;
    (void)connection;
    return NET_OFFLINE_ERROR;
}

int NetGetMyClientIndex(int *index, int connection)
{
    (void)index;
    (void)connection;
    return NET_OFFLINE_ERROR;
}

int NetGetClient(void **client, int connection, int index)
{
    (void)connection;
    (void)index;
    if (client != NULL)
        *client = NULL;
    return NET_OFFLINE_ERROR;
}

int NetGetObject(void **object, int index)
{
    (void)index;
    if (object != NULL)
        *object = NULL;
    return NET_OFFLINE_ERROR;
}

int NetGetLocalTime(int *time)
{
    (void)time;
    return NET_OFFLINE_ERROR;
}

int NetGetTime(int *time)
{
    (void)time;
    return NET_OFFLINE_ERROR;
}

int NetCreateObject(int *index, enum NetOwnershipStatus ownership, enum NetObjectLifespan lifespan, unsigned int a,
    int b, unsigned int c, int d, void *data, char *name, int e)
{
    (void)ownership; (void)lifespan; (void)a; (void)b; (void)c; (void)d; (void)data; (void)name; (void)e;
    if (index != NULL)
        *index = -1;
    return NET_OFFLINE_ERROR;
}

int NetSendApplicationMessage(int messageClass, int connection, int client, int type, int length, unsigned char *data)
{
    (void)messageClass; (void)connection; (void)client; (void)type; (void)length; (void)data;
    return NET_OFFLINE_ERROR;
}

int NetRegisterRemoteObjectCallback(int type, void (*createCallback)(int, int), void (*updateCallback)(int, int, int),
    void (*destroyCallback)(int, int))
{
    (void)type; (void)createCallback; (void)updateCallback; (void)destroyCallback;
    return 0;
}


/* ---- socom-port-mod-znet2 (2026-11-14): the packet registrations (nothing to register with: 0, as the
 * other registrations), the client's own object and the ping (not available; no callback) */
int NetRegisterMessageStart(void)
{
    return 0;
}

int NetMessageField(void *message, void *field, int size, int count)
{
    (void)message; (void)field; (void)size; (void)count;
    return 0;
}

int NetRegisterApplicationMessage(int *packetType, int (*handler)(int, int, int, void *))
{
    (void)packetType; (void)handler;
    return 0;
}

int NetSetMyClientObject(int object)
{
    (void)object;
    return NET_OFFLINE_ERROR;
}

int NetPing(int connection, int unknown, void (*callback)(enum NetErrorCode, char *, unsigned int))
{
    (void)connection; (void)unknown; (void)callback;
    return NET_OFFLINE_ERROR;
}

/* ---- socom-port-mod-final (2026-11-14): the net object structures (CZ*State::zNetRegister*: a
 * structure started, one field per member - its id word, offset, size, type, count, broadcast schedule
 * - then registered by name and size; nothing to register with: 0, the ids 0), an object freed and an
 * object's full update sent (no objects: not available) */
int NetRegisterObjectStart(void)
{
    return 0;
}

int NetObjectField(int *fieldId, int offset, int size, int type, int count, void *schedule)
{
    (void)offset; (void)size; (void)type; (void)count; (void)schedule;
    if (fieldId != NULL)
        *fieldId = 0;
    return 0;
}

int NetRegisterStructure(int *index, const char *name, int size)
{
    (void)name; (void)size;
    if (index != NULL)
        *index = 0;
    return 0;
}

int NetFreeObject(int index)
{
    (void)index;
    return NET_OFFLINE_ERROR;
}

int NetSendObjectFullUpdate(int client, int index)
{
    (void)client; (void)index;
    return NET_OFFLINE_ERROR;
}

/* ---- SOCOM 2's further calls (dme.h): nothing to host, no address, no voice: not available. The answers
 * of NetGetConnectStatus and NetGetJoinStatus leave their block cleared; NetCanSendVoice says no. The
 * malloc hooks and the default blocks succeed, as the library's do. */
int NetRegisterMallocFreeCallbacks(void *(*allocate)(unsigned int), int (*release)(void *))
{
    (void)allocate; (void)release;
    return 0;
}

int NetSetDefaultJoinParams(NetJoinParams *params)
{
    memset(params, 0, sizeof(*params));
    return 0;
}

int NetSetDefaultHostPeerToPeerParams(NetHostPeerToPeerParams *params)
{
    memset(params, 0, sizeof(*params));
    return 0;
}

int NetHostPeerToPeer(NetHostPeerToPeerParams *params, NetOutParams *out)
{
    (void)params;
    memset(out, 0, sizeof(*out));
    out->ErrorCode = NET_OFFLINE_ERROR;
    out->ConnectionIndex = -1;
    return NET_OFFLINE_ERROR;
}

int NetGetConnectStatus(int *status, int connection)
{
    (void)connection;
    *status = 0;
    return NET_OFFLINE_ERROR;
}

int NetGetJoinStatus(NetJoinStatus *status, int connection)
{
    (void)connection;
    memset(status, 0, sizeof(*status));
    return NET_OFFLINE_ERROR;
}

int NetGetCurrentUDPSourceBinaryIP(unsigned char *address)
{
    (void)address;
    return NET_OFFLINE_ERROR;
}

int NetSendMessageByUDPToIP(int transport, const unsigned char *address, int messageClass, int type, int length, void *data)
{
    (void)transport; (void)address; (void)messageClass; (void)type; (void)length; (void)data;
    return NET_OFFLINE_ERROR;
}

int NetRequestServersOnSubnet(void (*callback)(char *address, int port))
{
    (void)callback;
    return NET_OFFLINE_ERROR;
}

int NetIpStringToBinary(unsigned char *address, const char *text)
{
    (void)address; (void)text;
    return NET_OFFLINE_ERROR;
}

int NetIpBinaryToString(char *text, const unsigned char *address)
{
    (void)address;
    if (text != NULL)
        text[0] = '\0';
    return NET_OFFLINE_ERROR;
}

int NetRequestObjectPrivateOwnership(int object)
{
    (void)object;
    return NET_OFFLINE_ERROR;
}

int NetReleaseObjectPrivateOwnership(int object)
{
    (void)object;
    return NET_OFFLINE_ERROR;
}

int NetJoinVoiceChannel(int connection, int channel)
{
    (void)connection; (void)channel;
    return NET_OFFLINE_ERROR;
}

int NetGetVoiceChannelStatus(int connection, int channel, int *status)
{
    (void)connection; (void)channel; (void)status;
    return NET_OFFLINE_ERROR;
}

int NetGetClientVoiceChannel(int connection, int client, NetClientVoiceChannel *out)
{
    (void)connection; (void)client; (void)out;
    return NET_OFFLINE_ERROR;
}

int NetStopVoice(int connection, int format)
{
    (void)connection; (void)format;
    return NET_OFFLINE_ERROR;
}

int NetCanSendVoice(int connection, int *canSend)
{
    (void)connection;
    *canSend = 0;
    return NET_OFFLINE_ERROR;
}

}