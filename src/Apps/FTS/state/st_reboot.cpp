/* CRebootState: a unit of the release only (0x43d460..0x43d578 (release), after the LPC voice
 * code; owner settled as st_reboot.cpp, stage4-Apps-FTS-state.md). The state reloads the
 * game's own executable into the dialog dlgAfterReboot.rdr. theGame holds one (COurGame +556
 * (release)); its deleting destructor is emitted in main.cpp (0x140760 (release)). Its table
 * is 0x48c600 (release). The names are the RTTI's (CRebootState) and CGameState's slots; the
 * method names are guesses of the name sheet (ok cells blank). */

#include "gamez/zFTS/fts_state.h"
#include "gamez/zRender/zrender.h" /* thePipe */
#include "gamez/zSystem/zsys.h" /* zSys, zSysShutdown */
#include <eekernel.h> /* LoadExecPS2 */
#include <libcdvd.h> /* sceCdInit */
#include <libpad.h> /* scePadEnd */
#include <sifcmd.h> /* sceSifExitCmd */

/* release 0x43d460: new; CRebootState::UnInit (name: the user's decision, new-function-names.md row 238): empty */
void CRebootState::UnInit()
{
}

/* release 0x43d470: new; CRebootState::Tick (name: the user's decision, row 239): nothing, returns false */
bool CRebootState::Tick(f32)
{
	return false;
}

/* release 0x43d480: new; CRebootState::Init (name: the user's decision, row 240); the argument arrays 0x48d1a0 / 0x48d1a8 (.sdata), the executables 0x480480 / 0x4804a0 (release) */
bool CRebootState::Init()
{
	/* 0x43d480 (release): the same teardown as Reboot (main.cpp), then the game loads itself
	 * again, from the disc or from the host by zSys.isCdBoot, with "-m dlgAfterReboot.rdr"
	 * (process_arguments opens that dialog first). Returns true when LoadExecPS2 returns.
	 * guess: the two argument arrays as function-local statics (each branch loads its own). */
	zSysShutdown();
	thePipe.Uninit();
	scePadEnd();
	sceCdInit(SCECdEXIT);
	sceSifExitCmd();

	if (zSys.isCdBoot)
	{
		static char* cdArgs[2] = { (char*)"-m", (char*)"dlgAfterReboot.rdr" };
		LoadExecPS2("cdrom0:\\SCUS_971.34;1", 2, cdArgs);
	}
	else
	{
		static char* hostArgs[2] = { (char*)"-m", (char*)"dlgAfterReboot.rdr" };
		LoadExecPS2("host0:./ftsd0.elf", 2, hostArgs);
	}

	return true;
}

/* release 0x43d500: new; the constructor (the user's decision, new-function-names-2.md row 597); the name "RebootState" 0x4804b8 and the inline SetName's tag "zgame.h" 0x480478 (release) */
CRebootState::CRebootState()
{
	/* 0x43d500 (release, __sinit_main.cpp for theGame's member): CGameState's inline
	 * constructor and SetName ("zgame.h", 84), then the CRebootState table */
	SetName("RebootState");
}
