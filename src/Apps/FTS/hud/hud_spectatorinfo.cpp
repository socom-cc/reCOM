/* SOCOM 2: a new unit: the box with the kills, deaths, headshots and the score of the seal a spectator watches.
 * The names of the file, the class and its functions are accepted ones, those of members, constants and colours
 * are guesses */

#include "hud.h"
#include "gamez/zCamera/zcam.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zNetwork/znet.h"
#include "gamez/zNode/node_assetlib.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zTwoD/ztwod.h"
#include "gamez/zUtil/util_stable.h"
#include <stdio.h>
#include <string.h>

/* s2_proto 0x558fb8: new */
static char* c_szCornerBoxesTx = "newweapnbkrnd.tif";
/* s2_proto 0x558fbc: new; the heading's box: its left end, top, width and height */
static f32 g_fSpectatorInfoX = 20.0f;
/* s2_proto 0x558fc0: new */
static f32 g_fSpectatorInfoY = 116.0f;
/* s2_proto 0x558fc4: new */
static f32 g_fSpectatorInfoWidth = 216.0f;
/* s2_proto 0x558fc8: new */
static f32 g_fHeadingHeight = 32.0f;
/* s2_proto 0x558fcc: new */
static f32 g_fHeadingTrans = 72.0f;
/* s2_proto 0x558fd0: new; the name's scale and place */
static f32 g_fHeadingScale = 1.0f;
/* s2_proto 0x558fd4: new */
static f32 g_fHeadingTextX = 30.0f;
/* s2_proto 0x558fd8: new */
static f32 g_fHeadingTextY = 139.0f;
/* s2_proto 0x558fdc: new; the box below, for the four lines */
static f32 g_fBodyHeight = 84.0f;
/* s2_proto 0x558fe0: new */
static f32 g_fBodyTrans = 64.0f;
/* s2_proto 0x558fe4: new; the lines' scale, distance and the places of their two texts */
static f32 g_fLineScale = 0.9f; /* 0x3f666666 */
/* s2_proto 0x558fe8: new */
static f32 g_fLineSpacing = 18.0f;
/* s2_proto 0x558fec: new */
static f32 g_fLabelX = 30.0f;
/* s2_proto 0x558ff0: new */
static f32 g_fValueX = 160.0f;

/* s2_proto 0x55a0ec: new; set by the unit's initialiser (0x553060 (s2)), as the rest */
static f32 g_fBodyX = g_fSpectatorInfoX;
/* s2_proto 0x55a0f0: new */
static f32 g_fBodyY = g_fSpectatorInfoY + g_fHeadingHeight;
/* s2_proto 0x55a0f4: new */
static f32 g_fBodyWidth = g_fSpectatorInfoWidth;
/* s2_proto 0x55a0f8: new */
static f32 g_fLabelY = 20.0f + (g_fSpectatorInfoY + g_fHeadingHeight);
/* s2_proto 0x55a0fc: new */
static f32 g_fValueY = g_fLabelY;

/* s2_proto 0x608380: new; the unit's string table, its record 0x608370 */
/* s2_proto 0x608370: new */
static CSTable MultiplayerMsgStrings;

/* s2_proto 0x6083a0: new */
static const CPnt3D color_heading(0.0f, 0.0f, 0.0f);
/* s2_proto 0x6083b0: new */
static const CPnt3D color_body(128.0f, 128.0f, 128.0f);
/* s2_proto 0x6083c0: new; the heading's box for a SEAL, a terrorist, a spectator (team bit 0x20000), a fixed camera */
static const CPnt3D color_seal(32.0f, 32.0f, 64.0f);
/* s2_proto 0x6083d0: new */
static const CPnt3D color_terrorist(64.0f, 32.0f, 32.0f);
/* s2_proto 0x6083e0: new */
static const CPnt3D color_spectator(128.0f, 128.0f, 64.0f);
/* s2_proto 0x6083f0: new */
static const CPnt3D color_camera(64.0f, 128.0f, 64.0f);

/* s2_proto 0x4fe0b0: new */
void CSpectatorInfo::Init(C2DFont* font)
{
	/* two boxes, one below the other: the name in the first, four lines of a label and a value in the
	 * second; the texts are made with a filler and set by Tick */
	zdb::CTexHandle* box = zdb::CAssetMgr::m_assets.GetTexHandle(c_szCornerBoxesTx);

	m_background.Load(g_fSpectatorInfoX, g_fSpectatorInfoY, g_fSpectatorInfoX + g_fSpectatorInfoWidth, g_fSpectatorInfoY + g_fHeadingHeight, box);
	m_background.SetColor(color_heading);
	m_background.SetTrans(g_fHeadingTrans);
	push_back(&m_background);

	m_heading.Load(g_fHeadingScale, "SPECTATOR INFO", font, 0.0f, 0.0f, false);
	m_heading.SetPos((s32)g_fHeadingTextX, (s32)g_fHeadingTextY);
	m_heading.On();
	m_background.push_back(&m_heading);

	m_body.Load(g_fBodyX, g_fBodyY, g_fBodyX + g_fBodyWidth, g_fBodyY + g_fBodyHeight, box);
	m_body.SetColor(color_body);
	m_body.SetTrans(g_fBodyTrans);
	push_back(&m_body);

	for (u32 i = 0; i < 4; i++)
	{
		m_labels[i].Load(g_fLineScale, "INFO TEXT", font, 0.0f, 0.0f, false);
		m_labels[i].SetPos((s32)g_fLabelX, (s32)(g_fLabelY + (f32)i * g_fLineSpacing));
		m_labels[i].On();
		m_body.push_back(&m_labels[i]);

		m_values[i].Load(g_fLineScale, "000", font, 0.0f, 0.0f, false);
		m_values[i].SetPos((s32)g_fValueX, (s32)(g_fValueY + (f32)i * g_fLineSpacing));
		m_values[i].On();
		m_body.push_back(&m_values[i]);
		m_values[i].m_isCentered = true;
		m_values[i].UpdatePos();
	}

	theHUD->Add2D(this, hud_middle_phase(0), true);
}

/* s2_proto 0x4fe020: new */
void CSpectatorInfo::ReInit_Init()
{
	m_heading.SetString(NULL, true);

	for (u32 i = 0; i < 4; i++)
	{
		m_labels[i].SetString(NULL, true);
		m_values[i].SetString(NULL, true);
	}
}

/* s2_proto 0x4fdfb0: new */
void CSpectatorInfo::ReInit_Uninit()
{
	m_heading.ClearAndWipe();

	for (u32 i = 0; i < 4; i++)
	{
		m_labels[i].ClearAndWipe();
		m_values[i].ClearAndWipe();
	}
}

/* s2_proto 0x4fdf50: new; for a spectator alone */
void CSpectatorInfo::On()
{
	if (CZPersonaState::IsSpectator())
	{
		C2D::On();
		m_background.On();
		m_body.On();
	}
}

/* s2_proto 0x4fdf40: new */
void CSpectatorInfo::Off()
{
	C2D::Off();
}

/* s2_proto 0x4fdc70: new */
void CSpectatorInfo::Tick(float)
{
	/* the heading: the name of the seal the camera shows, or of the fixed camera; its box in the
	 * team's colour. The lines are shown and brought up to date for a seal of one of the two teams.
	 * ELF: C2D::Tick is not called for the children */
	CZSealBody* seal = CHUD::GetHUDOwner();
	bool stats = false;

	if (seal != NULL)
	{
		m_heading.SetString(seal->m_display_name, true);

		if (CZNetGame::OnSealTeam(seal))
		{
			m_background.SetColor(color_seal);
			m_body.On();
			stats = true;
		}
		else if (CZNetGame::OnTerrTeam(seal))
		{
			m_background.SetColor(color_terrorist);
			m_body.On();
			stats = true;
		}
		else if (seal->m_team & 0x20000)
		{
			m_background.SetColor(color_spectator);
			m_body.Off();
		}
		else
		{
			m_background.SetColor(color_camera);
			m_body.Off();

			CTetherOrbit* orbit = appCamera != NULL ? &appCamera->m_orbit : NULL;

			if (orbit != NULL && orbit->m_cam_name != NULL && strlen(orbit->m_cam_name) != 0)
				m_heading.SetString(orbit->m_cam_name, true);
		}
	}

	if (stats)
	{
		/* the game's figures and the round's together */
		char text[48];
		CSealStats* game = &seal->m_mp_stats;
		CSealStats* round = &seal->m_stats;

		m_labels[0].SetString("Kill Count :", true);
		sprintf(text, "%d", game->m_kills + round->m_kills);
		m_values[0].SetString(text, true);

		m_labels[1].SetString("Deaths :", true);
		sprintf(text, "%d", game->m_deaths + round->m_deaths);
		m_values[1].SetString(text, true);

		m_labels[2].SetString("Headshots :", true);
		sprintf(text, "%d", game->m_headshots + round->m_headshots);
		m_values[2].SetString(text, true);

		m_labels[3].SetString("Score :", true);
		sprintf(text, "%d", game->m_sMvpScore + round->m_sMvpScore);
		m_values[3].SetString(text, true);
	}
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x4fe420: new; ~CSpectatorInfo, empty */
/* s2_proto 0x4fe500: new; the constructor, implicit: it makes the parts alone */
/* s2_proto 0x553060: new; the unit's initialiser */
/* s2_proto 0x557920: new; CSpectatorInfo's table: C2D's with its own destructor, On, Off and Tick */
/* s2_proto 0x549af8: new; the string "Kill Count :" */
/* s2_proto 0x549b08: new; the string "%d" */
/* s2_proto 0x549b10: new; the string "Deaths :" */
/* s2_proto 0x549b20: new; the string "Headshots :" */
/* s2_proto 0x549b30: new; the string "Score :" */
/* s2_proto 0x549b38: new; the string "SPECTATOR INFO" */
/* s2_proto 0x549b48: new; the string "INFO TEXT" */
/* s2_proto 0x549b58: new; the string "000" */
/* s2_proto 0x6083a4: new; color_heading's y */
/* s2_proto 0x6083a8: new; color_heading's z */
/* s2_proto 0x6083b4: new; color_body's y */
/* s2_proto 0x6083b8: new; color_body's z */
/* s2_proto 0x6083c4: new; color_seal's y */
/* s2_proto 0x6083c8: new; color_seal's z */
/* s2_proto 0x6083d4: new; color_terrorist's y */
/* s2_proto 0x6083d8: new; color_terrorist's z */
/* s2_proto 0x6083e4: new; color_spectator's y */
/* s2_proto 0x6083e8: new; color_spectator's z */
/* s2_proto 0x6083f4: new; color_camera's y */
/* s2_proto 0x6083f8: new; color_camera's z */
