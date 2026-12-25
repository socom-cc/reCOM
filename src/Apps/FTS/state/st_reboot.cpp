/* CRebootState: a unit of the release only (0x43d460..0x43d578 (release), after the LPC voice
 * code; owner settled as st_reboot.cpp, stage4-Apps-FTS-state.md). The state reloads the
 * game's own executable into the dialog dlgAfterReboot.rdr. theGame holds one (COurGame +556
 * (release)); its deleting destructor is emitted in main.cpp (0x140760 (release)). Its table
 * is 0x48c600 (release). The names are the RTTI's (CRebootState) and CGameState's slots; the
 * method names are guesses of the name sheet (ok cells blank). */

#include "gamez/zFTS/fts_state.h"
#include "gamez/zSystem/zsys.h" /* zSys, zSysShutdown */
#include <eekernel.h> /* LoadExecPS2 */
#include <libcdvd.h> /* sceCdInit */
#include <sifcmd.h> /* sceSifExitCmd */
#include <string.h>

#ifndef SOCOM_PORT
#define GAME_ELF "cdrom0:\\SCUS_973.68;1"
#define MENU_OPTION "--menu_state"
#define REBOOT_ARGS 3
#else
/* port: the disc is SOCOM 1's until SOCOM 2's data is used: its program's name and option (what the release does) */
#define GAME_ELF "cdrom0:\\SCUS_971.34;1"
#define MENU_OPTION "-m"
/* port: without the third argument, an empty one: COptions::Parse takes it for the name of a file and opens it, the first
 * time before RebootIOP has started the connection to the IOP */
#define REBOOT_ARGS 2
#endif

/* s2_proto 0x559998: new; argv[0], which main keeps: a build started from the host loads itself again by it. guess: the name */
char* gProgramName;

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
/* s2_proto 0x4ed5d0: deviating; no renderer and pad shut-down; three arguments, the menu's option "--menu_state"; the host build is the program's own name */
bool CRebootState::Init()
{
	/* 0x43d480 (release): the same teardown as Reboot, then the game loads itself again, from the
	 * disc or from the host by zSys.isCdBoot, with the dialog dlgAfterReboot.rdr (process_arguments
	 * opens it first). Returns true when LoadExecPS2 returns. */
	/* s2_proto 0x5132e0: new; one table for both branches */
	static char* args[3] = { (char*)MENU_OPTION, (char*)"dlgAfterReboot.rdr", (char*)"" };

	zSysShutdown();
	sceCdInit(SCECdEXIT);
	sceSifExitCmd();

	if (zSys.isCdBoot)
	{
		LoadExecPS2(GAME_ELF, REBOOT_ARGS, args);
	}
	else
	{
		char program[256];
		strcpy(program, "host0:");
		strcat(program, gProgramName);
		LoadExecPS2(program, REBOOT_ARGS, args);
	}

	return true;
}

/* release 0x43d500: new; the constructor (the user's decision, new-function-names-2.md row 597); the name "RebootState" 0x4804b8 and the inline SetName's tag "zgame.h" 0x480478 (release) */
/* s2_proto 0x4ed660: deviating; CGameState's constructor takes the name; _zfree and _zstrdup, line 85 (was 84) */
CRebootState::CRebootState() : CGameState("RebootState")
{
	/* 0x43d500 (release, __sinit_main.cpp for theGame's member): CGameState's inline
	 * constructor and SetName ("zgame.h", 84), then the CRebootState table */
}

/* s2_proto 0x4ed6e0: deviating; from main.cpp; as CRebootState::Init */
void Reboot()
{
	/* 0x1416d0 (release): the IOP side shut down (zSysShutdown), the CD and the SIF commands ended, then the game
	 * loads itself again with the dialog dlgAfterErrorReboot.rdr. Callers: zVid_Assert and CGameMenu::SwitchMenu. */
	/* s2_proto 0x5132d0: new */
	static char* args[3] = { (char*)MENU_OPTION, (char*)"dlgAfterErrorReboot.rdr", (char*)"" };

	zSysShutdown();
	sceCdInit(SCECdEXIT);
	sceSifExitCmd();

	if (zSys.isCdBoot)
	{
		LoadExecPS2(GAME_ELF, REBOOT_ARGS, args);
	}
	else
	{
		char program[256];
		strcpy(program, "host0:");
		strcat(program, gProgramName);
		LoadExecPS2(program, REBOOT_ARGS, args);
	}
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x5527e0: new; library instance; the unit's initialiser: <iostream>'s two objects */
/* s2_proto 0x559fd0: new; <iostream>: std::__nInit */
/* s2_proto 0x559fd4: new; <iostream>: std::__wInit */
/* s2_proto 0x606a90: new; <iostream>: the link of its destructor */
/* s2_proto 0x606aa0: new; <iostream>: the link of its destructor */
/* s2_proto 0x5484e0: new; the string "cdrom0:\\SCUS_973.68;1" */
/* s2_proto 0x5484f8: new; the string "host0:" */
/* s2_proto 0x548500: new; the string "RebootState" */
