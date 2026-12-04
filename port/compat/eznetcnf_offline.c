/* Functional port lane: offline stand-ins for the SDK sample ezNetCnf client (EE side of
 * eznetcnf.irx; release SCUS-971.34 0x431a40..0x431ed0, provider code). Not Sony code; nothing here
 * is evidence for the matching lane. The port has no IOP module to bind:
 *   - ezNetCnfInit (0x431a40): binds nothing; 0 (the release answers 1 once bound; CNetCnf::Init
 *     does not read the answer);
 *   - ezNetCnfExit (0x431b08): 0 (not bound), as the release's when the server was never bound. */
#include <eznetcnf.h>

int ezNetCnfInit(void)
{
    return 0;
}

int ezNetCnfExit(void)
{
    return 0;
}
