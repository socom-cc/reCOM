#pragma once
/* TEST-ONLY HELPER (functional port lane), for the hooks under port/test-hooks/ only. The next button for reaching a line of
 * the pause menu and carrying it out: DOWN to the line, CROSS; ABORT and REPLAY ask "Are you sure" first (SOCOM 2), with YES
 * on the left and NO chosen: LEFT, CROSS. Call it when the menu is open and the last press is over; true with the last one. */
#include "Apps/FTS/hud/hud.h"

inline bool hook_pausemenu_next(const CZPauseTest &menu, int line, unsigned short &bits)
{
    enum { DOWN = 0x4000, LEFT = 0x8000, CROSS = 0x0040 };
    bool asks = line == SEL_ABORT || line == SEL_REPLAY;

    if (menu.m_confirm)
    {
        bits = menu.m_confirm_yes ? CROSS : LEFT;
        return menu.m_confirm_yes;
    }

    bits = menu.m_curselection != line ? DOWN : CROSS;
    return bits == CROSS && !asks;
}
