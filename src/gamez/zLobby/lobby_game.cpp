/* SOCOM 2's lobby games. Only what zAnim's menus ask and what needs no server is written; the rest is zLobby's part */
#include "zlobby.h"

/* s2_proto 0x447bd0: new; whether a clan game's sides can change: not in a breach, a demolition or an extraction, which SwapSides turns round */
bool IsSwitchTeamsOK()
{
	return GetTeamGameType() != 1 && GetTeamGameType() != 2 && GetTeamGameType() != 4;
}
