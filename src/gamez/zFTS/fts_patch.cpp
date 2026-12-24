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

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x54b250: new; the unit's static initialiser: the string table */
/* s2_proto 0x51cb88: new; the string "FTSCORE.ENC" */
/* s2_proto 0x51cb98: new; the string "ZSEALETC.ENC" */
/* s2_proto 0x58dad0: new; the record that ends the unit's string table at the program's end (__register_global_object) */
/* s2_proto 0x58dae0: new; the header's string table, a CSTable for 1024 bytes */
