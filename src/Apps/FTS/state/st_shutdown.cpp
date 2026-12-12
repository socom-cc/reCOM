/* CShutdownState: a unit of the release only (0x432760..0x432888 (release), between the Medius
 * key functions and libptt; owner settled as st_shutdown.cpp, stage4-Apps-FTS-state.md). The
 * state hands the console over to NTGUI.ELF (the network configuration program), which is
 * asked to come back to the game with the dialog dlgReturnFromNTGUI2.rdr. theGame holds one
 * (COurGame +548 (release)); its deleting destructor is emitted in main.cpp (0x140980
 * (release)). Its table is 0x48c5d0 (release). The names are the RTTI's (CShutdownState)
 * and CGameState's slots; the method names are guesses of the name sheet (ok cells blank). */

#include "gamez/zFTS/fts_state.h"
#include "gamez/zRender/zrender.h" /* thePipe */
#include "gamez/zSystem/zsys.h" /* zSys, zSysShutdown */
#include <eekernel.h> /* LoadExecPS2 */
#include <libcdvd.h> /* sceCdInit */
#include <libpad.h> /* scePadEnd */
#include <sifcmd.h> /* sceSifExitCmd */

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
bool CShutdownState::Init()
{
	/* 0x432780 (release): the same teardown as Reboot (main.cpp): the IOP side (zSysShutdown),
	 * the renderer, the pads, the CD and the SIF commands; then NTGUI.ELF from the disc, told
	 * to return to SCUS_971.34 with "-m dlgReturnFromNTGUI2.rdr", or from the host
	 * ntguihost.elf with the host build ftsd0.elf (zSys.isCdBoot decides). Returns true when
	 * LoadExecPS2 returns. guess: the arrays as function-local statics (each branch loads its
	 * own; they lie among .data, not .sdata). */
	zSysShutdown();
	thePipe.Uninit();
	scePadEnd();
	sceCdInit(SCECdEXIT);
	sceSifExitCmd();

	if (zSys.isCdBoot)
	{
		static char* cdArgs[3] = { (char*)"cdrom0:\\SCUS_971.34;1", (char*)"-m", (char*)"dlgReturnFromNTGUI2.rdr" };
		LoadExecPS2("cdrom0:\\NTGUI.ELF;1", 3, cdArgs);
	}
	else
	{
		/* release 0x455cd0: new; the host arguments (addiu 0x4327f4 (release)); guess: three entries, the zero word after them padding */
		static char* hostArgs[3] = { (char*)"host0:./ftsd0.elf", (char*)"-m", (char*)"dlgReturnFromNTGUI2.rdr" };
		LoadExecPS2("host0:./ntguihost.elf", 3, hostArgs);
	}

	return true;
}

/* release 0x432810: new; the constructor (the user's decision, new-function-names-2.md row 558); the name "ShutdownState" 0x4801d8 and the inline SetName's tag "zgame.h" 0x480198 (release) */
CShutdownState::CShutdownState()
{
	/* 0x432810 (release, __sinit_main.cpp for theGame's member): CGameState's inline
	 * constructor and SetName ("zgame.h", 84), then the CShutdownState table */
	SetName("ShutdownState");
}
