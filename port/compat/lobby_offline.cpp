/* Functional port lane: offline stand-ins for the online functions SOCOM 2's menus call (zanim_menu.cpp) and that
 * gamez/zFTS does not have yet. Not the game's code; nothing here is evidence for the matching
 * lane. The servers are gone and the port has no network. Each goes away when its module gets the real function. */
/* This directory is compiled without src/ in its include path, so the class of zfts.h is declared here
 * with the functions below only. None of these touches a member. */
class CZPersonaState
{
public:
	static int SetRadioChannel(int);
	static char *GetTauntString(class CZSealBody *, int);
	static void SetJoinRound(int);
};

/* gamez/zFTS: fts_net_persona.cpp, fts_remote.cpp. The voice channel, the round a player joins and the clan game's sides */
int CZPersonaState::SetRadioChannel(int channel) { return channel; }
/* a player's own taunts come over the network only: no text, as for a persona without one */
char *CZPersonaState::GetTauntString(CZSealBody *, int) { return 0; }
void CZPersonaState::SetJoinRound(int) {}
void NetSendSwapSides() {}
