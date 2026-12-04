/* Port compatibility header: the SDK sample ezNetCnf client (EE side of eznetcnf.irx, "libezcnf.c";
 * provider code at 0x431a40..0x431ed0 in the release SCUS-971.34, which the function map names
 * provider "SCE ezNetCnf"). The release's CNetCnf (src/gamez/zNetwork/zNetCnf.cpp) binds the
 * client with ezNetCnfInit and lets it go with ezNetCnfExit. guess: both names (ezNetCnfExit the
 * name sheet's proposal, row 234; ezNetCnfInit as notes/zNetwork-c.md calls 0x431a40).
 * Offline stand-ins: port/compat/eznetcnf_offline.c. */
#ifndef SOCOM_COMPAT_EZNETCNF_H
#define SOCOM_COMPAT_EZNETCNF_H

#include <netcnfif.h> /* sceNetcnfifData (ezNetCnfGetNetcnfifData) */

#ifdef __cplusplus
extern "C" {
#endif

/* One configuration combination of the list ezNetCnfGetCombinationList fills (104 bytes: the
 * record stride of the UINet* commands, `addiu t1,t1,104` in UINetSaveCombo 0x1d1988 (release)). guess: every
 * name; +0x4 is read by nothing in the game */
typedef struct ezNetCnfCombination
{
    int status;                /* +0x0: non-zero, the combination is in use (UINetCnfOpen 0x1d2048 (release)) */
    int iftype;                /* +0x4: guess: the interface type; not read */
    char combinationName[32];  /* +0x8: the name ezNetCnfSetDefault / GetNetcnfifData take */
    char ifcDispName[32];      /* +0x28: shown by UINetCnfOpen (0x1d2070 (release)) */
    char devDispName[32];      /* +0x48: shown by UINetCnfOpen (0x1d2074 (release)) */
} ezNetCnfCombination_t;

/* The list (1088 bytes: the game's one at 0x580500 (release) runs to 0x580940): the count, the
 * default's 1-based number (ezNetCnfGetDefault 0x431d9c (release)), then ten combinations from
 * +0x30. guess: the names and the count of ten (the object's size) */
typedef struct ezNetCnfCombinationList
{
    int listLength;            /* +0x0 */
    int defaultNo;             /* +0x4: 1-based */
    char reserved[40];         /* +0x8: guess: not read by the game */
    ezNetCnfCombination_t list[10]; /* +0x30 */
} ezNetCnfCombinationList_t;

/* 0x431a40 (release): binds the eznetcnf RPC server (module "eznetcnf", service 0x75499128),
 * sets the bound flag, 1. guess: the name */
int ezNetCnfInit(void);

/* 0x431b08 (release): when bound, eznetcnf.irx stopped and unloaded; the bound flag */
int ezNetCnfExit(void);

/* 0x431b88 (release): RPC 0 with the device path and a type; the number of configurations, -1
 * when not bound (UINetCnfCount passes type 0) */
int ezNetCnfGetCount(const char *path, int type);

/* 0x431c48 (release): RPC 1, the server fills *list; its answer (> 0 the count, 0 none, < 0 an
 * error: -15 a file of another console) or -1 when not bound */
int ezNetCnfGetCombinationList(const char *path, ezNetCnfCombinationList_t *list);

/* 0x431d88 (release): EE only: the default combination of the list, NULL for an empty list or
 * a default past its end */
ezNetCnfCombination_t *ezNetCnfGetDefault(ezNetCnfCombinationList_t *list);

/* 0x431e08 (release): RPC 3: the named combination becomes the default; -1 when not bound */
int ezNetCnfSetDefault(const char *path, const char *name);

/* 0x431ed0 (release): RPC 2: the named combination's settings into *data; -1 when not bound */
int ezNetCnfGetNetcnfifData(const char *path, const char *name, sceNetcnfifData *data);

#ifdef __cplusplus
}
#endif

#endif /* SOCOM_COMPAT_EZNETCNF_H */
