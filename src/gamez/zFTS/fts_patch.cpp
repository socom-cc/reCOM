/* SOCOM 2: the menus' commands for a downloaded patch. The prototype cannot load one; it only deletes the two
 * files from the memory card */
#include "gamez/zUtil/zutil.h"

class C2DAnimCmdHdr;

/* s2_proto 0x240810: new; the command "DeletePatch" */
unsigned char UIDeletePatch(C2DAnimCmdHdr *, float *)
{
	theMemCard.Delete("FTSCORE.ENC");
	theMemCard.Delete("ZSEALETC.ENC");
	return true;
}

/* s2_proto 0x240850: new; the command "DownloadPatch": empty in the prototype */
unsigned char UIDownloadPatch(C2DAnimCmdHdr *, float *)
{
	return true;
}
