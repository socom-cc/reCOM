/* Port compatibility header: the SDK sample ezNetCtl (EE client of eznetctl.irx, which brings an
 * interface up from a network configuration), as CNetCnf::InitFromCombo (0x3feb80) calls it.
 * Prototypes from that call site; the offline stand-ins are in port/compat/libnet_offline.c.
 * The release (SCUS-971.34) also calls ezNetCtlGetStatus (0x4322d8), ezNetCtlDownInterface
 * (0x432468) and exitEzNetCtl (0x432070) from zNetCnf.cpp. */
#ifndef SOCOM_COMPAT_EZNETCTL_H
#define SOCOM_COMPAT_EZNETCTL_H

#include <netcnfif.h>

/* ezNetCtlGetStatus's answer: 272 bytes sent to and received from the RPC server (0x432320
 * (release)). The game reads `state` (+0xc: 3 the interface is up, 5 an error with `message`),
 * stores ezNetCtlSetProperties's result in `id` (+0x4) and gives `message` (+0x10) to the lobby's
 * event handler (CNetCnf::PollStatus 0x403f80 (release)). guess: the member names; `result` (+0x0,
 * printed by ezNetCtlGetStatus when nonzero) is not read by the game; `event` (+0x8) is, by SOCOM 2's (0x4203b0 (s2)) */
typedef struct ezNetCtlStatus
{
    int result;         /* +0x0 */
    int id;             /* +0x4 */
    int event;          /* +0x8 */
    int state;          /* +0xc */
    char message[256];  /* +0x10 */
} ezNetCtlStatus;

#ifdef __cplusplus
extern "C" {
#endif

int initEzNetCtl(void);
int exitEzNetCtl(void);
int ezNetCtlSetProperties(sceNetcnfifData *data);
int ezNetCtlGetStatus(ezNetCtlStatus *status);
int ezNetCtlUpInterface(int id);
int ezNetCtlDownInterface(int id);

#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_EZNETCTL_H */
