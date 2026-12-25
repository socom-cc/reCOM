/* CShutdownState: a unit of the release only (0x432760..0x432888 (release), between the Medius
 * key functions and libptt; owner settled as st_shutdown.cpp, stage4-Apps-FTS-state.md). The
 * state hands the console over to NTGUI.ELF (the network configuration program), which is
 * asked to come back to the game with the dialog dlgReturnFromNTGUI2.rdr. theGame holds one
 * (COurGame +548 (release)); its deleting destructor is emitted in main.cpp (0x140980
 * (release)). Its table is 0x48c5d0 (release). The names are the RTTI's (CShutdownState)
 * and CGameState's slots; the method names are guesses of the name sheet (ok cells blank). */

#include "gamez/zFTS/fts_state.h"
#include "gamez/zSystem/zsys.h" /* zSys, zSysShutdown */
#include <eekernel.h> /* LoadExecPS2 */
#include <libcdvd.h> /* sceCdInit */
#include <sifcmd.h> /* sceSifExitCmd */
#include <string.h>

extern char* gProgramName; /* st_reboot.cpp */

#ifndef SOCOM_PORT
#define GAME_ELF "cdrom0:\\SCUS_973.68;1"
#define MENU_OPTION "--menu_state"
#else
/* port: the disc is SOCOM 1's until SOCOM 2's data is used: its program's name and option (what the release does) */
#define GAME_ELF "cdrom0:\\SCUS_971.34;1"
#define MENU_OPTION "-m"
#endif

/* release 0x432760: new; CShutdownState::UnInit (name: the user's decision, new-function-names.md row 235): empty */
void CShutdownState::UnInit()
{
}

/* release 0x432770: new; CShutdownState::Tick (name: the user's decision, row 236): nothing, returns false */
bool CShutdownState::Tick(f32)
{
	return false;
}

/* release 0x432780: new; CShutdownState::Init (name: the user's decision, row 237); the argument array 0x455ce0, the executables 0x4801a0 / 0x4801c0 (release); the host array 0x455cd0 (release) */
/* s2_proto 0x4ed480: deviating; no renderer and pad shut-down; the menu's option "--menu_state"; one table for both branches; the host build is the program's own name, the other program host0:.\NTGUIHOST.ELF (was ./ntguihost.elf) */
bool CShutdownState::Init()
{
	/* 0x432780 (release): the IOP side shut down (zSysShutdown), the CD and the SIF commands ended; then
	 * NTGUI.ELF from the disc, told to return to the game with the dialog dlgReturnFromNTGUI2.rdr, or from the
	 * host NTGUIHOST.ELF (zSys.isCdBoot decides). Returns true when LoadExecPS2 returns. */
	/* release 0x455cd0: new; the host arguments (addiu 0x4327f4 (release)); guess: three entries, the zero word after them padding */
	/* SOCOM 2: one table for both branches, its first entry changed */
	/* s2_proto 0x5132c0: new */
	static char* args[3] = { (char*)GAME_ELF, (char*)MENU_OPTION, (char*)"dlgReturnFromNTGUI2.rdr" };

	zSysShutdown();
	sceCdInit(SCECdEXIT);
	sceSifExitCmd();

	if (zSys.isCdBoot)
	{
		LoadExecPS2("cdrom0:\\NTGUI.ELF;1", 3, args);
	}
	else
	{
		/* s2_proto 0x606990: new */
		static char program[256];
		args[0] = program;
		strcpy(program, "host0:");
		strcat(program, gProgramName);
		LoadExecPS2("host0:.\\NTGUIHOST.ELF", 3, args);
	}

	return true;
}

/* release 0x432810: new; the constructor (the user's decision, new-function-names-2.md row 558); the name "ShutdownState" 0x4801d8 and the inline SetName's tag "zgame.h" 0x480198 (release) */
/* s2_proto 0x4ed530: deviating; CGameState's constructor takes the name; _zfree and _zstrdup, line 85 (was 84) */
CShutdownState::CShutdownState() : CGameState("ShutdownState")
{
	/* 0x432810 (release, __sinit_main.cpp for theGame's member): CGameState's inline
	 * constructor and SetName ("zgame.h", 84), then the CShutdownState table */
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x552780: new; library instance; the unit's initialiser: <iostream>'s two objects */
/* s2_proto 0x559fc8: new; <iostream>: std::__nInit */
/* s2_proto 0x559fcc: new; <iostream>: std::__wInit */
/* s2_proto 0x606968: new; <iostream>: the link of its destructor */
/* s2_proto 0x606978: new; <iostream>: the link of its destructor */
/* s2_proto 0x50d638: deviating; not this unit's: the key of the DNAS / Medius library (KM_GetSoftwareKeyPair 0x4540ac (s2)); the map has it here by its place */
/* s2_proto 0x548420: new; the string "cdrom0:\\NTGUI.ELF;1" */
/* s2_proto 0x548438: new; the string "host0:" */
/* s2_proto 0x548440: new; the string "host0:.\\NTGUIHOST.ELF" */
/* s2_proto 0x548458: new; the string "ShutdownState" */
