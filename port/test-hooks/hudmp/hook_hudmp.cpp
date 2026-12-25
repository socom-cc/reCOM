/* TEST-ONLY HOOK (functional port lane). Linked with -Wl,--wrap into scratch test builds only
 * (port/test-hooks/<feature>/build.sh -> port/tools/dev/hook.sh); never part of a normal build and
 * never compiled by port/CMakeLists.txt. It may use `#define private public` to reach game internals
 * and rewrites game state for the test: its results are behaviour checks, never matching evidence. */
/* TEST HOOK (test only): socom-port-mod-hud. Shows the network-only HUD elements in single-player
 * m8, linked together with ../state/hook_state.cpp (which drives the menus, skips the intro movie
 * with CROSS and the briefing cameras with X, and traces the heap; build.sh links both):
 *  - CHUD::Init wrap: the weapon exchange (network only) is set up; the floating team-mate names
 *    (CMPTeammateNames) are there in every game since SOCOM 2;
 *  - after the briefing cameras: for SOCOM_HOOK_NAMES_TIME s the test camera stands in front of the
 *    player looking back at him and the team (hook_freecam.h), the names traced every 2 s;
 *  - then the weapon exchange (CWeaponExchange: CHUD::Tick runs it only for a dead network player)
 *    is opened and driven with a test pad (a copy of pad 0 with only the scripted button falling):
 *    DOWN, DOWN, Action (the picker), DOWN, Action (take it), UP, Inventory (close). Its state, its
 *    five lines and the picker are traced.
 *  - -DSOCOM_HOOK_LENSCAM: the test camera also looks at the lens-flare light (when lensflare.rdr
 *    made the effect active) for 8 s after the menu closes. */
#include <map>
#include <string>
#include <vector>
#include <list>
#define protected public
#define private public
#include "gamez/zSeal/zseal.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zGame/zgame.h"
#include "gamez/zInput/zinput.h"
#include "gamez/zWeapon/zweapon.h"
#include "Apps/FTS/state/state.h"
#include "Apps/FTS/hud/hud.h"
#include <string.h>
#include <stdio.h>
#include <math.h>
#define HOOK_FREECAM_WRAP
#include "hook_freecam.h"

#ifndef SOCOM_HOOK_NAMES_TIME
#define SOCOM_HOOK_NAMES_TIME 15.0f
#endif

namespace
{
bool g_mission_on;
bool g_cam_seen;
float g_quiet;          /* seconds since a briefing camera last played */
float g_t = -1.0f;      /* script time, from the end of the cameras */
float g_last_names = -10.0f;
int g_step;
int g_last_state = -1;
int g_last_item = -1;
bool g_menu_opened;
bool g_menu_done;

struct Step
{
    float at;
    int kind; /* 0 pad button, 1 Action, 2 Inventory */
    int button;
    const char *what;
};

const Step g_steps[] = {
    { 3.0f, 0, (int)PAD_BUTTON::PAD_DOWN, "DOWN" },
    { 5.0f, 0, (int)PAD_BUTTON::PAD_DOWN, "DOWN" },
    { 7.0f, 1, 0, "Action (to the picker)" },
    { 9.0f, 0, (int)PAD_BUTTON::PAD_DOWN, "DOWN" },
    { 11.0f, 1, 0, "Action (take it)" },
    { 13.0f, 0, (int)PAD_BUTTON::PAD_UP, "UP" },
    { 20.0f, 2, 0, "Inventory (close)" },
};

/* the button a pad function is mapped to (the first that reads falling) */
int button_for(PadBtnFunc::_ func, const CPad &pad)
{
    for (int b = 0; b < (int)PAD_BUTTON::PAD_MAX_BUTTONS; b++)
    {
        CPad test = pad;

        for (int i = 0; i < (int)PAD_BUTTON::PAD_MAX_BUTTONS; i++)
            test.m_state[i] = KEY_UP;

        test.m_state[b] = KEY_FALLING;

        if (CCtrlrConfigs::GetButtonState(func, test) == KEY_FALLING)
            return b;
    }

    return -1;
}

void trace_names(CHUD *hud)
{
    char line[600];
    int n = 0;
    int on = 0;

    for (int i = 0; i < 8; i++)
    {
        C2DString &s = hud->m_teamMateNames.m_teamMateNames[i];

        if (!s.m_on)
            continue;

        on++;
        n += snprintf(line + n, sizeof(line) - n, " | %s at %d,%d trans %.0f", s.m_string != NULL ? s.m_string : "-",
            (int)s.m_pos.x, (int)s.m_pos.y, s.m_color.w);

        if (n >= (int)sizeof(line) - 1)
            break;
    }

    if (on == 0)
        line[0] = 0;

    SOCOM_PORT_TRACE("HOOK: hudmp t %.1f team-mate names on %d (box on %d)%s", g_t, on, (int)hud->m_teamMateNames.m_on, line);
}

const char *name_of(const CZWeapon *weapon)
{
    return weapon != NULL && weapon->GetName() != NULL ? weapon->GetName() : "-";
}

void trace_menu(CHUD *hud, const char *why)
{
    CWeaponExchange &m = hud->m_weaponexchange;
    SOCOM_PORT_TRACE("HOOK: hudmp t %.1f exchange %s: state %d line %d | %s, %s, %s, %s, %s | picker state %d kind %d category %d "
        "index %d: %s < %s > %s", g_t, why, (int)m.m_state, (int)m.m_list.m_current, name_of(m.m_selected[0].m_weapon),
        name_of(m.m_selected[1].m_weapon), name_of(m.m_selected[2].m_weapon), name_of(m.m_selected[3].m_weapon),
        name_of(m.m_selected[4].m_weapon), (int)m.m_picker.m_state, (int)m.m_picker.m_kind, (int)m.m_picker.m_category,
        (int)m.m_picker.m_index, name_of(m.m_picker.m_slot[0].m_weapon), name_of(m.m_picker.m_slot[1].m_weapon),
        name_of(m.m_picker.m_slot[2].m_weapon));
}

void look_at_team()
{
    CZSealBody *player = ftsGetPlayer();

    if (player == NULL)
        return;

    CPnt3D head;
    CPnt3D dir;
    player->GetHeadParams(&head, &dir);
    dir.y = 0.0f;
    float len = sqrtf(dir.x * dir.x + dir.z * dir.z);

    if (len < 0.001f)
        return;

    dir.x /= len;
    dir.z /= len;
    const CPnt3D *pos = player->GetPosW();
    CPnt3D eye(pos->x + dir.x * 7.0f, pos->y + 2.5f, pos->z + dir.z * 7.0f);
    CPnt3D target(pos->x - dir.x * 3.0f, pos->y + 1.0f, pos->z - dir.z * 3.0f);
    freecam_look(eye, target);
}
}

extern "C" void __real__ZN4CHUD4InitEPN3zdb6CWorldE(CHUD *hud, zdb::CWorld *world);

extern "C" void __wrap__ZN4CHUD4InitEPN3zdb6CWorldE(CHUD *hud, zdb::CWorld *world)
{
    __real__ZN4CHUD4InitEPN3zdb6CWorldE(hud, world);
    hud->m_weaponexchange.Init();
    g_mission_on = true;
    g_cam_seen = false;
    g_quiet = 0.0f;
    g_t = -1.0f;
    g_step = 0;
    g_menu_opened = false;
    g_menu_done = false;
    SOCOM_PORT_TRACE("HOOK: hudmp CHUD::Init: team-mate names (in every game since SOCOM 2) on %d, lens flares active %d, %u lights",
        (int)hud->m_teamMateNames.m_on, (int)hud->m_lensflares.m_active, (unsigned int)hud->m_lensflares.m_entries.size());
}

extern "C" void __real__ZN4CHUD4TickEf(CHUD *hud, float dT);

extern "C" void __wrap__ZN4CHUD4TickEf(CHUD *hud, float dT)
{
    __real__ZN4CHUD4TickEf(hud, dT);

    if (!g_mission_on || hud != theHUD)
        return;

    bool playing = hud->m_missioncams.IsPlaying() != 0;

    if (playing)
    {
        g_cam_seen = true;
        g_quiet = 0.0f;
        return;
    }

    g_quiet += dT;

    if (g_t < 0.0f)
    {
        if (!(g_cam_seen ? g_quiet > 2.0f : g_quiet > 30.0f))
            return;

        g_t = 0.0f;
        SOCOM_PORT_TRACE("HOOK: hudmp script starts (cameras seen %d)", (int)g_cam_seen);
    }

    g_t += dT;

    if (g_t < SOCOM_HOOK_NAMES_TIME)
        look_at_team();
    else if (g_freecam.on && !g_menu_opened)
        freecam_off();

    if (g_t >= g_last_names + 2.0f)
    {
        g_last_names = g_t;
        trace_names(hud);
    }

    CWeaponExchange &menu = hud->m_weaponexchange;
    CZSealBody *player = ftsGetPlayer();
    u32 padid = player != NULL ? static_cast<CSealCtrl*>(player->m_control)->m_padid : 2;
    CPad *pad = padid == 0 ? CInput::m_pads[0] : NULL;

    if (pad == NULL)
        return;

    float menu_t = g_t - SOCOM_HOOK_NAMES_TIME;

    if (!g_menu_opened && menu_t >= 0.0f)
    {
        g_menu_opened = true;
        SOCOM_PORT_TRACE("HOOK: hudmp t %.1f open the loadout menu (Action = button %d, Inventory = button %d, %d weapons listed)",
            g_t, button_for(PadBtnFunc::Action, *pad), button_for(PadBtnFunc::Inventory, *pad), (int)CZWeapon::m_listWeapons.size());
        menu.SetState(2);
        trace_menu(hud, "opened");
    }

    if (!g_menu_opened || g_menu_done)
    {
#ifdef SOCOM_HOOK_LENSCAM
        if (g_menu_done && !hud->m_lensflares.m_entries.empty() && menu_t < 40.0f)
        {
            const CPnt3D &light = hud->m_lensflares.m_entries.front()->m_LightPos;
            const CPnt3D *pos = player->GetPosW();
            CPnt3D eye(pos->x, pos->y + 2.0f, pos->z);
            freecam_look(eye, light);
        }
        else if (g_freecam.on && g_menu_done)
        {
            freecam_off();
        }
#endif
        return;
    }

    CPad test = *pad;

    for (int i = 0; i < (int)PAD_BUTTON::PAD_MAX_BUTTONS; i++)
        test.m_state[i] = KEY_UP;

    if (g_step < (int)(sizeof(g_steps) / sizeof(g_steps[0])) && menu_t >= g_steps[g_step].at)
    {
        const Step &s = g_steps[g_step];
        int b = s.kind == 0 ? s.button : button_for(s.kind == 1 ? PadBtnFunc::Action : PadBtnFunc::Inventory, *pad);

        if (b >= 0)
            test.m_state[b] = KEY_FALLING;

        SOCOM_PORT_TRACE("HOOK: hudmp t %.1f menu press %s (button %d)", g_t, s.what, b);
        g_step++;
    }

    menu.Tick(dT, &test);

    if ((int)menu.m_state != g_last_state || (int)menu.m_picker.m_index != g_last_item)
    {
        trace_menu(hud, "tick");
        g_last_state = (int)menu.m_state;
        g_last_item = (int)menu.m_picker.m_index;
    }

    if ((int)menu.m_state == 0 && g_step > 0)
    {
        g_menu_done = true;
        SOCOM_PORT_TRACE("HOOK: hudmp t %.1f loadout menu closed, character weapons %d", g_t,
            player != NULL && player->GetCharacter() != NULL ? (int)player->GetCharacter()->m_weapons.size() : -1);
    }
}
