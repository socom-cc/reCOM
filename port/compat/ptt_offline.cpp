/* Functional port lane: offline stand-ins for the push-to-talk voice library (libptt; provider code
 * in the ELF). Not provider code; nothing here is evidence for the matching lane. Voice chat needs
 * a network game and a USB headset, neither of which the port has (HEADSETO.IRX and the PTT
 * modules are offline, port/compat/sce_iop.c). Every call answers -1, which CZNetVoice
 * (src/gamez/zNetwork/zNetVoice.cpp) takes as "no voice": PTT_Init's failure turns m_do_voice off,
 * so nothing else is reached; a failed Sync or request is skipped by each caller. The heartbeat
 * answers 0 (no time taken). */
#include <eekernel.h> /* WaitSema (PTT_HeartbeatPrepare) */
#include <ptt.h>

int PTT_Init(const char *server, unsigned int port) { (void)server; (void)port; return -1; }
int PTT_Destroy() { return -1; }
int PTT_DebugForceVolume(int left, int right) { (void)left; (void)right; return -1; }
int PTT_Sync(void *result, int size, int wait) { (void)result; (void)size; (void)wait; return -1; }
int PTT_QueryWANAddress() { return -1; }
int PTT_PermitWANAddress(unsigned int address, unsigned int port) { (void)address; (void)port; return -1; }
int PTT_JoinGame(int worldId, unsigned int *addresses, unsigned int *ports, unsigned short channel) { (void)worldId; (void)addresses; (void)ports; (void)channel; return -1; }
int PTT_LeaveGame() { return -1; }
int PTT_SetChannel(int channel) { (void)channel; return -1; }
int PTT_PushToTalk(int channel) { (void)channel; return -1; }
int PTT_ReleaseTalk() { return -1; }
int PTT_Status() { return -1; }
int PTT_Heartbeat(int microseconds) { (void)microseconds; return 0; }

int PTTServer_Init() { return -1; }
int PTTServer_Start(int worldId, const char *server, unsigned short port) { (void)worldId; (void)server; (void)port; return -1; }
int PTTServer_Sync(void *result, int size, int wait) { (void)result; (void)size; (void)wait; return -1; }
int PTTServer_QueryWANAddress() { return -1; }
int PTTServer_PermitWANAddress(unsigned int address, unsigned int port) { (void)address; (void)port; return -1; }
int PTTServer_Stop() { return -1; }
int PTTServer_Shutdown() { return -1; }

/* socom-port-mod-znet2 (2026-11-14): libptt's heartbeat state (ptt.h). PTT_Init never succeeds
 * offline, so the library stays uninitialised and PTT_HeartbeatPrepare answers -1 before using any
 * of the rest */
bool g_isInitialized = false;
int g_heartbeatSemaphore = -1;
bool g_wasPrepared = false;
unsigned int g_buffer_hb[0x8000 / 4] __attribute__((aligned(64)));
SifRpcClientData_t g_cd_hb;
void _PTT_HeartbeatCallback(void *) {} /* never reached offline (no RPC is sent) */

/* moved from src/gamez/zNetwork/znetwork_holding.cpp (held from src/gamez/zNetwork/zNetVoice.cpp:7) */
int PTT_HeartbeatPrepare()
{
	/* 0x3f02c0 (libptt): once initialised, the heartbeat request (40 in the buffer's second word)
	 * sent to PTTCLNT.IRX without waiting (RPC 8, the 32 KB buffer both ways, _PTT_HeartbeatCallback
	 * at its end, after the semaphore); 1 when sent, -1 else (offline: libptt is never initialised,
	 * port/compat/ptt_offline.cpp). The ELF returns the value in v0; CZNetVoice::PreTick ignores it */
	if (!g_isInitialized)
		return -1;
	WaitSema(g_heartbeatSemaphore);
	g_buffer_hb[1] = 40;
	if (sceSifCallRpc(&g_cd_hb, 8, 1, g_buffer_hb, 0x8000, g_buffer_hb, 0x8000, _PTT_HeartbeatCallback, NULL) < 0)
		return -1;
	g_wasPrepared = true;
	return 1;
}
