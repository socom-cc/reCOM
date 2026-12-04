/* Port compatibility header: the SDK sample ezNetCnf client (EE side of eznetcnf.irx, "libezcnf.c";
 * provider code at 0x431a40..0x431ed0 in the release SCUS-971.34, which the function map names
 * provider "SCE ezNetCnf"). The release's CNetCnf (src/gamez/zNetwork/zNetCnf.cpp) binds the
 * client with ezNetCnfInit and lets it go with ezNetCnfExit. guess: both names (ezNetCnfExit the
 * name sheet's proposal, row 234; ezNetCnfInit as notes/zNetwork-c.md calls 0x431a40).
 * Offline stand-ins: port/compat/eznetcnf_offline.c. */
#ifndef SOCOM_COMPAT_EZNETCNF_H
#define SOCOM_COMPAT_EZNETCNF_H

#ifdef __cplusplus
extern "C" {
#endif

/* 0x431a40 (release): binds the eznetcnf RPC server (module "eznetcnf", service 0x75499128),
 * sets the bound flag, 1. guess: the name */
int ezNetCnfInit(void);

/* 0x431b08 (release): when bound, eznetcnf.irx stopped and unloaded; the bound flag */
int ezNetCnfExit(void);

#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_EZNETCNF_H */
