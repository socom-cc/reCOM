/* SOCOM 2's LAN games. Only the question whether the menus are the LAN ones is written (zAnim's menus ask it);
 * the rest is zLobby's part */
#include "zlobby.h"
#include "gamez/zValve/zvalve.h"

/* s2_proto 0x452710: new; whether the player came through the LAN menus: the valve ComeFromLan, looked up until it is there */
bool ComeFromLan()
{
	static CValve* valve; /* 0x559d98 (s2) */

	if (valve == NULL)
		valve = CValve::GetByName("ComeFromLan");

	return valve != NULL && valve->m_value != 0;
}
