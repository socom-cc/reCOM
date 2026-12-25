/* SOCOM 2: a new unit. The names of the file and of the class (which has no RTTI) are the user's decision of
 * 2026-12-19, those of its functions accepted ones; those of members and variables are guesses */

#include "hud.h"
#include "gamez/zAssetLib/zassetlib.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zTwoD/ztwod.h"
#include "gamez/zUtil/util_stable.h"

/* s2_proto 0x558e74: new; the box */
static float AMMO_POSX = -10.0f;
/* s2_proto 0x558e78: new */
static float AMMO_POSY = 364.0f;
/* s2_proto 0x558e7c: new */
static float AMMO_WIDTH = 170.0f;
/* s2_proto 0x558e80: new */
static float AMMO_HEIGHT = 75.0f;
/* s2_proto 0x558e84: new; the rounds, and from here the fire mode's bitmaps */
static float AMMO_TEXT_POSX = 15.0f;
/* s2_proto 0x558e88: new */
static float AMMO_MAGS_POSX = 95.0f;
/* s2_proto 0x558e8c: new */
static float AMMO_ICON_POSX = 20.0f;
/* s2_proto 0x558e90: new */
static char* c_szCornerBoxesTx = "newweapnbkrnd.tif";
/* s2_proto 0x558e94: new */
static char* c_szFiremodeTx = "firemode.tif";
/* s2_proto 0x558e98: new; the mode SetupAmmoCount showed last, -1 none */
static s32 g_iLastFiremode = -1;

/* s2_proto 0x608110: new; the unit's string table, its record 0x608100 */
/* s2_proto 0x608100: new */
static CSTable MultiplayerMsgStrings;

/* s2_proto 0x55a01c: new; filled by the unit's initialiser (0x552be0 (s2)), as the next three */
static float AMMO_TEXT_POSY = 18.0f + AMMO_POSY;
/* s2_proto 0x55a020: new */
static float AMMO_FIREMODE_POSX = AMMO_TEXT_POSX - 5.0f;
/* s2_proto 0x55a024: new */
static float AMMO_FIREMODE_POSY = 58.0f + AMMO_POSY;
/* s2_proto 0x55a028: new */
static float AMMO_ICON_POSY = 25.0f + AMMO_POSY;
/* s2_proto 0x55a02c: new; the launched grenade's icon of then */
static zdb::CTexHandle* g_pLastFiremodeIcon;
/* s2_proto 0x55a030: new; whether the magazines are shown */
static bool g_bShowMags;

/* s2_proto 0x4f61c0: new */
CAmmoDisplay::CAmmoDisplay()
{
	m_firemodetex = NULL;
}

/* s2_proto 0x4f60d0: new */
CAmmoDisplay::~CAmmoDisplay()
{
	g_iLastFiremode = -1;
	g_pLastFiremodeIcon = NULL;
}

/* s2_proto 0x4f5e10: new; caller CHUD::Init (0x4be244 (s2)) */
void CAmmoDisplay::Init(C2DFont* font)
{
	zdb::CTexHandle* boxes = zdb::CAssetMgr::m_assets.GetTexHandle(c_szCornerBoxesTx);
	f32 left = AMMO_POSX;
	f32 top = AMMO_POSY;
	f32 right = AMMO_POSX + AMMO_WIDTH;
	f32 bottom = AMMO_POSY + AMMO_HEIGHT;
	m_background.Load(left, top, left, bottom, right, bottom, right, top, boxes != NULL ? boxes->m_texture : NULL);
	theHUD->Add2D(&m_background, -1, true);

	/* the target gives the weapon's picture the box's texture first; SetupAmmoCount changes it */
	m_icon.Load(AMMO_ICON_POSX, AMMO_ICON_POSY, boxes);
	m_background.push_back(&m_icon);
#ifdef SOCOM_PORT
	/* port: with SOCOM 1's data at the end, by the library of the mode's picture (hud_middle_phase) */
	if (hud_middle_phase(-1) == 1)
#endif
		theHUD->Add2D(&m_texts, 1, true);

	m_ammocount.m_color.x = 128.0f;
	m_ammocount.m_color.y = 128.0f;
	m_ammocount.m_color.z = 128.0f;
	m_ammocount.m_color.w = 80.0f;
	m_ammocount.Load(0.899999977f /* 0x3f666666 */, "AMMO", font, AMMO_TEXT_POSX, AMMO_TEXT_POSY, true);
	m_texts.push_back(&m_ammocount);

	m_magscount.m_color.x = 128.0f;
	m_magscount.m_color.y = 128.0f;
	m_magscount.m_color.z = 128.0f;
	m_magscount.m_color.w = 80.0f;
	m_magscount.Load(0.899999977f /* 0x3f666666 */, "MAGS", font, AMMO_MAGS_POSX, AMMO_TEXT_POSY, true);
	m_texts.push_back(&m_magscount);

	m_firemodetex = zdb::CAssetMgr::m_assets.GetTexHandle(c_szFiremodeTx);

	for (u32 i = 0; i < 4; i++)
	{
		m_firemode[i].SetUV(0.00999999978f /* 0x3c23d70a */, 0.0f, 1.0f, 1.0f);
		m_firemode[i].SetColor(128.0f, 128.0f, 128.0f);
		m_firemode[i].Load(AMMO_TEXT_POSX + 36.0f * (f32)i, AMMO_FIREMODE_POSY, m_firemodetex);
		m_texts.push_back(&m_firemode[i]);
	}

#ifdef SOCOM_PORT
	if (hud_middle_phase(-1) != 1)
		theHUD->Add2D(&m_texts, -1, true);
#endif
}

/* s2_proto 0x4f5dc0: new; callers CHUD::ReInit_Uninit (0x4be7dc (s2)) and ReInit_Init (0x4be628 (s2)) */
void CAmmoDisplay::ReInit()
{
	m_ammocount.ClearAndWipe();
	m_magscount.ClearAndWipe();
	g_pLastFiremodeIcon = NULL;
	g_iLastFiremode = -1;
}

/* s2_proto 0x4f5d00: new; the texts and the mode only for the player's own seal */
void CAmmoDisplay::On()
{
	m_background.On();
	m_texts.On();
	SetupFiremode((FIREMODE)(u8)g_iLastFiremode, g_pLastFiremodeIcon);

	if (g_bShowMags)
		m_magscount.On();
	else
		m_magscount.Off();

	if (CHUD::GetHUDOwner() != ftsGetPlayer())
		m_texts.Off();
}

/* s2_proto 0x4f5c90: new */
void CAmmoDisplay::Off()
{
	m_background.Off();
	m_texts.Off();

	for (u32 i = 0; i < 4; i++)
		m_firemode[i].Off();
}

/* s2_proto 0x4f5bb0: new; the fade-in (CHUD::Tick) */
void CAmmoDisplay::SetTrans(float opacity)
{
	m_background.SetTrans(76.8000031f /* 0x4299999a */ * opacity);
	m_icon.SetTrans(128.0f * opacity);
	m_ammocount.SetTrans(opacity * CHUD::m_hud_textcolor.w);
	m_magscount.SetTrans(opacity * CHUD::m_hud_textcolor.w);

	for (u32 i = 0; i < 4; i++)
		m_firemode[i].SetTrans(128.0f * opacity);
}

/* s2_proto 0x4f59f0: new; it takes over CHUD::SetupFiremode: one picture of a round for a single shot, three for a
 * burst, four for automatic fire; else none, or a launched grenade's icon. The mode's name is gone */
void CAmmoDisplay::SetupFiremode(FIREMODE mode, zdb::CTexHandle* icon)
{
	bool rounds = true;

	switch (mode)
	{
	case FIREMODE::SINGLE:
		m_firemode[0].On();
		m_firemode[1].Off();
		m_firemode[2].Off();
		m_firemode[3].Off();
		break;
	case FIREMODE::BURST:
		m_firemode[0].On();
		m_firemode[1].On();
		m_firemode[2].On();
		m_firemode[3].Off();
		break;
	case FIREMODE::AUTOFIRE:
		m_firemode[0].On();
		m_firemode[1].On();
		m_firemode[2].On();
		m_firemode[3].On();
		break;
	default:
		for (u32 i = 0; i < 4; i++)
			m_firemode[i].Off();

		if (icon != NULL)
		{
			m_firemode[0].On();
			rounds = false;
		}

		break;
	}

	if (rounds)
		icon = m_firemodetex;

	m_firemode[0].Load(AMMO_FIREMODE_POSX, AMMO_FIREMODE_POSY, icon);
}

/* In SOCOM 2 (0x4f5740): was CHUD's; its mark is under the fence of CHUD::SetupAmmoCount, hud_main.cpp. The rounds and the magazines
 * that are left besides the one in use, the mode and the weapon's picture (its name is gone); without a weapon, at a scope or with the
 * night vision only the rounds and the picture */
void CAmmoDisplay::SetupAmmoCount()
{
	/* the camera's seal; CHUD's took it as the parameter */
	CZSealBody* seal = CHUD::GetHUDOwner();
	CZKit* kit = seal != NULL ? &seal->m_kit : NULL;
#ifdef SOCOM_PORT
	/* port: the target asks a missing kit too and reads near address 0 */
	s32 capacity = kit != NULL ? kit->GetCurMaxAmmoCount() : 0;
	s32 rounds = kit != NULL ? kit->GetCurAmmoCount() : 0;
	s32 mags = kit != NULL ? kit->GetCurNumMags() : 0;
#else
	s32 capacity = kit->GetCurMaxAmmoCount();
	s32 rounds = kit->GetCurAmmoCount();
	s32 mags = kit->GetCurNumMags();
#endif
	char text[32];
	memset(text, 0, sizeof(text));
	bool hide = kit == NULL;

	if (theHUD != NULL && !m_background.IsOn())
		hide = true;
	else if (kit != NULL && (kit->IsUsingScope() || kit->NVG_Enabled() || seal->m_kit.GetCurItem() == NULL))
		hide = true;

	sprintf(text, "%d/%d", rounds, capacity);
	m_ammocount.SetString(text, true);
	mags--;

	if (mags <= 0 || hide)
	{
		m_magscount.Off();
		g_bShowMags = false;
	}
	else
	{
		sprintf(text, "%d MAG%c", mags, (s8)(mags == 1 ? ' ' : 'S'));
		m_magscount.SetString(text, true);
		m_magscount.On();
		g_bShowMags = true;
	}

	if (kit != NULL && kit->CurItemShowsAmmo() && !hide)
	{
		FIREMODE mode = kit->GetCurFireMode();
		zdb::CTexHandle* icon = NULL;

		if (mode > FIREMODE::AUTOFIRE) /* the mode is the launched grenade's item number */
			icon = kit->GetFiremodeGraphic(kit->GetItemIndexWithAmmo((EQUIP_ITEM)(u8)mode));

		SetupFiremode(mode, icon);
		g_iLastFiremode = (s32)mode;
		g_pLastFiremodeIcon = icon;
	}
	else
	{
		for (u32 i = 0; i < 4; i++)
			m_firemode[i].Off();

		g_pLastFiremodeIcon = NULL;
		g_iLastFiremode = -1;
	}

	m_icon.Load(AMMO_ICON_POSX, AMMO_ICON_POSY, kit != NULL ? kit->GetCurIcon() : NULL);
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x552be0: new; the unit's initialiser */
/* s2_proto 0x548f28: new; the string "%d/%d" */
/* s2_proto 0x548f30: new; the string "%d MAG%c" */
/* s2_proto 0x548f40: new; the string "AMMO" */
/* s2_proto 0x548f48: new; the string "MAGS" */

/* Data of the release without a fence that is gone */
/* s2_proto: removed; 0x48e900: a guarded static 40 of SetupAmmoCount, the place of the texts */
/* s2_proto: removed; 0x48e904: its guard */
