/* SOCOM 2's lobby_playerlist.cpp (the file's name: the user's decision): the players of the game this player is in. The
 * functions that SOCOM 1 had stand in gamez/zNetwork/zNetMedius.cpp */
#include "gamez/zReader/zrdr_local.h"

#include "lobby_local.h"

/* 0x559d70 (s2), new: who only watches (the ELF's name is lost). guess: the name, after the two others */
CRdrEditor* p_rdr_ed_speclist;

/* s2_proto 0x5593ac: new; joins as a spectator whatever the valve says; set by nothing. guess: the name */
static bool g_bForceSpectator;

/* s2_proto 0x446080: new; whether the player joins only to watch: the valve JoinAsSpectator, looked up until it is there */
bool CZOnlineLobby::IsJoiningAsSpectator()
{
	static CValve* valve; /* 0x559d78 (s2) */
	bool spectator = false;

	if (valve == NULL)
		valve = CValve::GetByName("JoinAsSpectator");
	if (valve != NULL)
		spectator = valve->m_value != 0;

	return spectator || g_bForceSpectator;
}

/* s2_proto 0x446660: new; the lists being made dropped; was in line, for two lists */
void DestroyListEditors()
{
	delete p_rdr_ed_seallist;
	p_rdr_ed_seallist = NULL;
	delete p_rdr_ed_terrlist;
	p_rdr_ed_terrlist = NULL;
	delete p_rdr_ed_speclist;
	p_rdr_ed_speclist = NULL;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x534e90: new; the string "JoinAsSpectator" */
/* s2_proto 0x534eb0: new; the string "MediusGetGamePlayers" */
/* s2_proto 0x534ed8: new; the string "BTERRLISTVAR" */
/* s2_proto 0x534ee8: new; the string "BSPECLISTVAR" */
/* s2_proto 0x559d78: new; CZOnlineLobby::IsJoiningAsSpectator's valve */
