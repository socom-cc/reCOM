/* Functional port lane: offline stand-ins for the SDK sample ezNetCnf client (EE side of
 * eznetcnf.irx; release SCUS-971.34 0x431a40..0x431ed0, provider code). Not Sony code; nothing here
 * is evidence for the matching lane. The port has no IOP module to bind:
 *   - ezNetCnfInit (0x431a40): binds nothing; 0 (the release answers 1 once bound; CNetCnf::Init
 *     does not read the answer);
 *   - ezNetCnfExit (0x431b08): 0 (not bound), as the release's when the server was never bound;
 *   - ezNetCnfGetCount (0x431b88): 0, no configurations (the release answers -1 unbound; the
 *     NetCnfCount valve then shows none instead of -1);
 *   - ezNetCnfGetCombinationList (0x431c48): an empty list, 0 (the release answers -1 unbound,
 *     which UINetCnfOpen reports as a read error and waits on): UINetCnfOpen takes its "no
 *     configurations" path, NETCNF_DB an empty list, and the commands that walk the list
 *     (UINetSaveCombo, UINetCnfSelectCombo, UINetCnfCurrCombo) find nothing to act on;
 *   - ezNetCnfGetDefault (0x431d88): as the release's (EE only): NULL for an empty list;
 *   - ezNetCnfSetDefault (0x431e08), ezNetCnfGetNetcnfifData (0x431ed0): -1 (not bound), as the
 *     release's; with an empty list no command reaches them. */
#include <eznetcnf.h>

int ezNetCnfInit(void)
{
    return 0;
}

int ezNetCnfExit(void)
{
    return 0;
}

int ezNetCnfGetCount(const char *path, int type)
{
    (void)path;
    (void)type;
    return 0;
}

int ezNetCnfGetCombinationList(const char *path, ezNetCnfCombinationList_t *list)
{
    (void)path;

    if (list != 0)
        list->listLength = 0;

    return 0;
}

ezNetCnfCombination_t *ezNetCnfGetDefault(ezNetCnfCombinationList_t *list)
{
    /* 0x431d88: no list or an empty one, or a default past the end: NULL; else the default's
     * record. port: a default of 0 also gives NULL (the release points before the first record) */
    if (list == 0 || list->listLength == 0)
        return 0;

    if ((unsigned int)list->listLength < (unsigned int)list->defaultNo || list->defaultNo < 1)
        return 0;

    return &list->list[list->defaultNo - 1];
}

int ezNetCnfSetDefault(const char *path, const char *name)
{
    (void)path;
    (void)name;
    return -1;
}

int ezNetCnfGetNetcnfifData(const char *path, const char *name, sceNetcnfifData *data)
{
    (void)path;
    (void)name;
    (void)data;
    return -1;
}
