/* SOCOM 2: a new unit: the exchange of weapons in a network game, a list of the five weapons of a player's next life at the
 * left and beside it the picker, which leafs through the weapons the game allows. It takes the place of SOCOM 1's
 * CInGameWeaponSel (hud_ingame_weaponsel.cpp). The file's name is the user's decision of 2026-12-19; the names of the classes
 * are the RTTI's (CWeaponPicker and CWeaponExchange the user's), those of the functions accepted ones; those of members and
 * variables are guesses */

#include "hud.h"
#include "gamez/zAssetLib/zassetlib.h"
#include "gamez/zCharacter/zchar.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zInput/zinput.h"
#include "gamez/zNetwork/znet.h"
#include "gamez/zNode/node_world.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zTexture/ztex.h"
#include "gamez/zTwoD/ztwod.h"
#include "gamez/zUtil/util_stable.h"
#include "gamez/zValve/zvalve.h"
#include "gamez/zWeapon/zweapon.h"
#include <string.h>

/* 0x545cd8 (s2): the one of hud_weaponsel.cpp */
static char* const c_szHudScrollArrowTex = "hud_arrow_off2.tif";

/* s2_proto 0x558f48: new; the strips' opacity and, the next three, their colour */
static float SLOT_BKGRD_TRANS = 100.0f;
/* s2_proto 0x558f4c: new */
static float SLOT_BKGRD_R = 11.0f;
/* s2_proto 0x558f50: new */
static float SLOT_BKGRD_G = 21.0f;
/* s2_proto 0x558f54: new */
static float SLOT_BKGRD_B = 24.0f;
/* s2_proto 0x558f58: new; the exchange */
static float EXCHANGE_HEIGHT = 110.0f;
/* s2_proto 0x558f5c: new; of the exchange and of the picker */
static float EXCHANGE_WIDTH = 145.0f;
/* s2_proto 0x558f60: new */
static float EXCHANGE_POSX = 9.0f;
/* s2_proto 0x558f64: new */
static float EXCHANGE_POSY = 130.0f;
/* s2_proto 0x558f68: new; between the exchange and the picker */
static float PICKER_GAP = 10.0f;
/* s2_proto 0x558f6c: new; above the first line or slot */
static float SLOT_MARGIN = 14.0f;
/* s2_proto 0x558f70: new; a slot of the picker */
static float PICKER_SLOT_HEIGHT = 64.0f;
/* s2_proto 0x558f74: new */
static float PICKER_HEIGHT = 225.0f;
/* s2_proto 0x558f78: new */
static float PICKER_TITLE_HEIGHT = 35.0f;
/* s2_proto 0x558f7c: new; the chosen line's strip */
static float EXCHANGE_CURSOR_HEIGHT = 18.0f;
/* s2_proto 0x558f80: new */
static float EXCHANGE_TITLE_HEIGHT = 35.0f;
/* s2_proto 0x558f84: new; from one line to the next */
static float EXCHANGE_LINE_HEIGHT = 20.0f;
/* s2_proto 0x558f88: new; where GetNextWeapon began, -1 when it does not run: it calls itself and ends after one round */
static s32 g_iFirstWeapon = -1;
/* s2_proto 0x558f8c: new; the picture and the name in a slot of the picker */
static float CATEGORY_ICON_POSX = 4.0f;
/* s2_proto 0x558f90: new */
static float CATEGORY_ICON_POSY = 2.0f;
/* s2_proto 0x558f94: new; the name in a line of the exchange */
static float SELECTED_NAME_POSX = 2.0f;
/* s2_proto 0x558f98: new */
static float SELECTED_NAME_POSY = 2.0f;

/* s2_proto 0x6081f0: new; the unit's string table, its record 0x6081d8 */
/* s2_proto 0x6081d8: new */
static CSTable MultiplayerMsgStrings;

/* from here to 0x608228 the unit's initialiser (0x552dd0 (s2)) sets the values */
/* s2_proto 0x608210: new; the colour of the chosen line's strip */
/* s2_proto 0x608214: new; its y */
/* s2_proto 0x608218: new; its z */
static CPnt3D g_cursorColor(11.0f, 45.0f, 64.0f);
/* s2_proto 0x608220: new; the same colour; nothing reads it */
/* s2_proto 0x608224: new; its y */
/* s2_proto 0x608228: new; its z */
static CPnt3D g_cursorColor2(11.0f, 45.0f, 64.0f);

/* s2_proto 0x55a06c: new; the picker, right of the exchange */
static float PICKER_POSX = PICKER_GAP + (EXCHANGE_POSX + EXCHANGE_WIDTH);
/* s2_proto 0x55a070: new */
static float PICKER_POSY = EXCHANGE_POSY;
/* s2_proto 0x55a074: new; its slots */
static float PICKER_SLOT_POSX = PICKER_POSX;
/* s2_proto 0x55a078: new */
static float PICKER_SLOT_POSY = 14.0f + EXCHANGE_POSY + SLOT_MARGIN;
/* s2_proto 0x55a07c: new */
static float PICKER_WIDTH = EXCHANGE_WIDTH;
/* s2_proto 0x55a080: new; its title */
static float PICKER_TITLE_POSX = PICKER_POSX;
/* s2_proto 0x55a084: new */
static float PICKER_TITLE_POSY = EXCHANGE_POSY - 45.0f;
/* s2_proto 0x55a088: new; and the title's text */
static float PICKER_TEXT_POSX = 29.0f + PICKER_POSX;
/* s2_proto 0x55a08c: new */
static float PICKER_TEXT_POSY = 24.0f + (EXCHANGE_POSY - 45.0f);
/* s2_proto 0x55a090: new; the strip behind the chosen slot */
static float PICKER_CURSOR_HEIGHT = PICKER_SLOT_HEIGHT;
/* s2_proto 0x55a094: new */
static float PICKER_CURSOR_WIDTH = EXCHANGE_WIDTH;
/* s2_proto 0x55a098: new */
static float PICKER_CURSOR_POSX = PICKER_POSX;
/* s2_proto 0x55a09c: new */
static float PICKER_CURSOR_POSY = PICKER_SLOT_POSY + PICKER_SLOT_HEIGHT - 6.0f;
/* s2_proto 0x55a0a0: new; the strip behind the chosen line of the exchange */
static float EXCHANGE_CURSOR_WIDTH = EXCHANGE_WIDTH;
/* s2_proto 0x55a0a4: new */
static float EXCHANGE_CURSOR_POSX = EXCHANGE_POSX;
/* s2_proto 0x55a0a8: new */
static float EXCHANGE_CURSOR_POSY = EXCHANGE_POSY;
/* s2_proto 0x55a0ac: new; the exchange's title */
static float EXCHANGE_TITLE_POSX = EXCHANGE_POSX;
/* s2_proto 0x55a0b0: new */
static float EXCHANGE_TITLE_POSY = EXCHANGE_POSY - 45.0f;
/* s2_proto 0x55a0b4: new; and its text */
static float EXCHANGE_TEXT_POSX = 5.0f + EXCHANGE_POSX;
/* s2_proto 0x55a0b8: new */
static float EXCHANGE_TEXT_POSY = 24.0f + (EXCHANGE_POSY - 45.0f);
/* s2_proto 0x55a0bc: new; its lines */
static float EXCHANGE_LINE_POSX = 5.0f + EXCHANGE_POSX;
/* s2_proto 0x55a0c0: new */
static float EXCHANGE_LINE_POSY = 14.0f + EXCHANGE_POSY;
/* s2_proto 0x55a0c4: new; the picker's arrows: left */
static float PICKER_LEFT_POSX = PICKER_POSX - 3.0f;
/* s2_proto 0x55a0c8: new */
static float PICKER_LEFT_POSY = EXCHANGE_POSY - 45.0f;
/* s2_proto 0x55a0cc: new; right */
static float PICKER_RIGHT_POSX = 117.0f + PICKER_POSX;
/* s2_proto 0x55a0d0: new */
static float PICKER_RIGHT_POSY = EXCHANGE_POSY - 45.0f;
/* s2_proto 0x55a0d4: new; down */
static float PICKER_DOWN_POSX = 50.0f + PICKER_POSX;
/* s2_proto 0x55a0d8: new */
static float PICKER_DOWN_POSY = 198.0f + EXCHANGE_POSY;
/* s2_proto 0x55a0dc: new; up */
static float PICKER_UP_POSX = 50.0f + PICKER_POSX;
/* s2_proto 0x55a0e0: new */
static float PICKER_UP_POSY = 2.0f + EXCHANGE_POSY;

/* s2_proto 0x4f8da0: new; the map pairs it with C2DString::SetFadeTimeMaxMin for its equal bytes */
void SelectedSlot::SetColor(float r, float g, float b)
{
	m_name.m_color.x = r;
	m_name.m_color.y = g;
	m_name.m_color.z = b;
}

/* s2_proto 0x4f8db0: new */
void SelectedSlot::SetPos(float x, float y)
{
	m_name.SetPos((s32)(x + SELECTED_NAME_POSX), (s32)(y + SELECTED_NAME_POSY));
}

/* s2_proto 0x4f8de0: new; the weapon's name in capitals, at the place the text has */
void SelectedSlot::SetWeapon(CZWeapon* weapon)
{
	/* s2_proto 0x6082a0: new */
	static char tempstr[80];

	m_weapon = weapon;

	if (weapon == NULL)
	{
		m_name.Off();
		return;
	}

	m_name.On();
	s32 x = (s32)(m_name.m_pos.x + m_name.m_locale_offset.x);
	s32 y = (s32)(m_name.m_pos.y + m_name.m_locale_offset.y);
	const char* name = weapon->GetDisplayName();
	strlen(name); /* the target asks, and does nothing with it */
	strncpy(tempstr, name, 80);
	CHUD::HudText_to_upper(tempstr);
	m_name.Load(1.0f, tempstr, theHUD->m_myfont, (f32)x, (f32)y, true);
}

/* s2_proto 0x4f8ef0: new */
void SelectedSlot::Draw(zdb::CCamera* camera)
{
	if (m_name.IsOn())
		m_name.Draw(camera);
}

/* s2_proto 0x4f8f50: new; the weapon's picture and its name in capitals, at the places they have */
void CategorySlot::SetWeapon(CZWeapon* weapon)
{
	/* s2_proto 0x608250: new */
	static char tempstr[80];

	m_weapon = weapon;

	if (weapon == NULL)
	{
		m_icon.Off();
		m_name.Off();
		return;
	}

	m_name.On();
	m_icon.On();
	m_icon.Load((f32)m_icon.m_x, (f32)m_icon.m_y, weapon->m_icontex);
	s32 x = (s32)(m_name.m_pos.x + m_name.m_locale_offset.x);
	s32 y = (s32)(m_name.m_pos.y + m_name.m_locale_offset.y);
	const char* name = weapon->GetDisplayName();
	strlen(name);
	strncpy(tempstr, name, 80);
	CHUD::HudText_to_upper(tempstr);
	m_name.Load(1.0f, tempstr, theHUD->m_myfont, (f32)x, (f32)y, true);
}

/* s2_proto 0x4f90a0: new */
void CategorySlot::Draw(zdb::CCamera* camera)
{
	if (m_icon.IsOn())
		m_icon.Draw(camera);

	if (m_name.IsOn())
		m_name.Draw(camera);
}

/* s2_proto 0x4f9120: new */
void CategorySlot::SetColor(float r, float g, float b)
{
	m_name.m_color.x = r;
	m_name.m_color.y = g;
	m_name.m_color.z = b;
}

/* s2_proto 0x4f9130: new */
void CategorySlot::SetPos(float x, float y)
{
	m_icon.SetPos((s32)(x + CATEGORY_ICON_POSX), (s32)(y + CATEGORY_ICON_POSY));
	m_name.SetPos((s32)(x + CATEGORY_ICON_POSX), (s32)(y + CATEGORY_ICON_POSY - 4.0f));
}

/* s2_proto 0x4f91d0: new */
void CWeaponSlot::SetPos(float, float)
{
}

/* s2_proto 0x4f91e0: new */
CZWeapon* CWeaponSlot::GetWeapon()
{
	return m_weapon;
}

/* s2_proto 0x4f91f0: new */
void CWeaponSlot::SetWeapon(CZWeapon* weapon)
{
	m_weapon = weapon;
}

/* s2_proto 0x4f9200: new */
void CWeaponSlot::Draw(zdb::CCamera*)
{
}

/* SOCOM 2 (0x4f9210 (s2)): CInGameWeaponSel::CanSelectWeapon (hud_ingame_weaponsel.cpp), the list's now. Whether the game lets the
 * player take the weapon: it must be of the kind asked for (0 primary, 1 secondary, 2 neither, others any) and of the type
 * (EQUIP_NONE any), and its valve must have the bit of his side: 1 for the SEALs, 8 for the terrorists */
bool SlotList::CanSelectWeapon(CZWeapon* weapon, EQUIP_ITEM category, u8 kind)
{
	if (weapon == NULL)
		return false;

	switch (kind)
	{
	case 0:
		if (!CZWeapon::IsPrimary(weapon->m_ID))
			return false;
		break;
	case 1:
		if (!CZWeapon::IsSecondary(weapon->m_ID))
			return false;
		break;
	case 2:
		if (CZWeapon::IsPrimary(weapon->m_ID) || CZWeapon::IsSecondary(weapon->m_ID))
			return false;
		break;
	default:
		break;
	}

	EQUIP_ITEM item = weapon->m_ID;
	EQUIP_ITEM type = weapon->GetIDType();

	if (category != EQUIP_ITEM::EQUIP_NONE && type != category)
		return false;

	const char* name;

	switch (item)
	{
	case EQUIP_ITEM::FNP90: name = "Enable_FNP"; break;
	case EQUIP_ITEM::M16A2: name = "Enable_M16"; break;
	case EQUIP_ITEM::M4A1_CARBINE_M203: name = "Enable_m4Acarbine_203"; break;
	case EQUIP_ITEM::M16_M203: name = "Enable_M16203"; break;
	case EQUIP_ITEM::MP5SD: name = "Enable_mp5sd"; break;
	case EQUIP_ITEM::MP5: name = "Enable_mp5"; break;
	case EQUIP_ITEM::AK47: name = "Enable_ak47"; break;
	case EQUIP_ITEM::AKS74: name = "Enable_aks74"; break;
	case EQUIP_ITEM::JACKHAMMER: name = "Enable_jack"; break;
	case EQUIP_ITEM::SPAS121: name = "Enable_spas"; break;
	case EQUIP_ITEM::M14: name = "Enable_m14_gun"; break;
	case EQUIP_ITEM::SIG552_COMMANDO: name = "Enablesig_commando"; break;
	case EQUIP_ITEM::USI: name = "Enable_uzi"; break;
	case EQUIP_ITEM::REMMINGTON700: name = "Enable_remington700"; break;
	case EQUIP_ITEM::M60E: name = "Enable_m60e"; break;
	case EQUIP_ITEM::STONER_M63A: name = "Enable_m63a"; break;
	case EQUIP_ITEM::STONER_SR25: name = "Enable_stoner_sr25"; break;
	case EQUIP_ITEM::BARRETM82A1: name = "Enable_barret_lightm82A1"; break;
	case EQUIP_ITEM::REMINGTON870: name = "Enable_870"; break;
	case EQUIP_ITEM::MCMILLAN: name = "Enable_EquipmcmillanM87"; break;
	case EQUIP_ITEM::M4A1_CARBINE: name = "Enable_m4Acarbine"; break;
	case EQUIP_ITEM::M4A1_CARBINE_SILENCED: name = "Enable_M4A1_SD"; break;
	case EQUIP_ITEM::STONER_SR25_SILENCED: name = "Enable_stoner_sr25_SD"; break;
	case EQUIP_ITEM::STEYR_AUG9: name = "Enable_STEYR"; break;
	case EQUIP_ITEM::MULTI_GRENADE_LAUNCHER: name = "Enable_mglmk1"; break;
	case EQUIP_ITEM::M79: name = "Enable_m79"; break;
	case EQUIP_ITEM::F2000: name = "Enable_F2000"; break;
	case static_cast<EQUIP_ITEM>(67): name = "Enable_552SD"; break;
	case EQUIP_ITEM::DRAGUNOV: name = "Enable_Dragonov"; break;
	case static_cast<EQUIP_ITEM>(64): name = "Enable_SA-80"; break;
	case EQUIP_ITEM::MARK23: name = "Enable_Mark23"; break;
	case EQUIP_ITEM::MARK23SD: name = "Enable_mark23sd"; break;
	case EQUIP_ITEM::P226: name = "Enable_Sig226"; break;
	case EQUIP_ITEM::HKP9S: name = "Enable_HkP9s"; break;
	case EQUIP_ITEM::GLOCK18: name = "Enable_glock18"; break;
	case EQUIP_ITEM::FIVE_SEVEN: name = "Enable_fiveseven"; break;
	case EQUIP_ITEM::BERETTA: name = "Enable_beretta_m9"; break;
	case EQUIP_ITEM::DESERT_EAGLE: name = "Enable_desert_eagle"; break;
	case static_cast<EQUIP_ITEM>(13): name = "Enable_SR1_Gyurza"; break;
	case static_cast<EQUIP_ITEM>(12): name = "Enable_P228"; break;
	case static_cast<EQUIP_ITEM>(38): name = "Enable_MP5K"; break;
	case EQUIP_ITEM::DOUBLE_AMMO_LOAD: name = "Enable_2xammo"; break;
	case EQUIP_ITEM::THERMAL_SCOPE: name = "Enable_ThermScope"; break;
	case EQUIP_ITEM::GRENADE: name = "Enable_frag"; break;
	case EQUIP_ITEM::SMOKE_GRENADE: name = "Enable_smoke"; break;
	case EQUIP_ITEM::FLASHBANG: name = "Enable_flash"; break;
	case EQUIP_ITEM::PHOS_GRENADE: name = "Enable_phos"; break;
	case EQUIP_ITEM::SATCHEL_CHARGE: name = "Enable_satchel"; break;
	case EQUIP_ITEM::CLAYMORE: name = "Enable_claymore"; break;
	case EQUIP_ITEM::PMN_MINE: name = "Enable_pmn"; break;
	case EQUIP_ITEM::C4: name = "Enable_c4"; break;
	case EQUIP_ITEM::M203_HE: name = "Enable_203HE"; break;
	case EQUIP_ITEM::M203_SMOKE: name = "Enable_203SMK"; break;
	case EQUIP_ITEM::M203_FRAG: name = "Enable_203FRAG"; break;
	case EQUIP_ITEM::M203_IL: name = "Enable_203ILL"; break;
	case EQUIP_ITEM::HE_GRENADE: name = "Enable_HEgren"; break;
	case EQUIP_ITEM::GL_FRAG: name = "Enable_GLFRAG"; break;
	case EQUIP_ITEM::GL_SMOKE: name = "Enable_GLSMK"; break;
	case EQUIP_ITEM::GL_HE: name = "Enable_GLHE"; break;
	case EQUIP_ITEM::RPG_LAUNCHER: name = "Enable_RPG"; break;
	case EQUIP_ITEM::RPG: name = "Enable_RPG_Ammo"; break;
	case EQUIP_ITEM::LAW: name = "Enable_LAW"; break;
	case static_cast<EQUIP_ITEM>(183): name = "Enable_F2000FRAG"; break;
	case static_cast<EQUIP_ITEM>(182): name = "Enable_F2000SMK"; break;
	case static_cast<EQUIP_ITEM>(181): name = "Enable_F2000HE"; break;
	default:
		return false;
	}

	CValve* valve = CValve::GetByName(name);
	u32 side = CZNetGame::OnTerrTeam(CHUD::GetHUDOwner()) ? 8 : 1;

	return valve != NULL && (side & valve->m_value) != 0;
}

/* s2_proto 0x4f9bf0: new; from the weapon at index to the next one (or the one before) that can be taken, round the end of the
 * list; back at index when there is no other */
s32 SlotList::GetNextWeapon(bool forward, s32 index, EQUIP_ITEM category, u8 kind)
{
	if (index == g_iFirstWeapon)
		return index;

	if (g_iFirstWeapon == -1)
		g_iFirstWeapon = index;

	if (CHUD::GetHUDOwner() == NULL)
	{
		g_iFirstWeapon = -1;
		return 0;
	}

	if (forward)
	{
		index++;

		if (index >= (s32)CZWeapon::m_listWeapons.size())
			index = 0;
	}
	else
	{
		index--;

		if (index < 0)
			index = (s32)CZWeapon::m_listWeapons.size() - 1;
	}

	if (!CanSelectWeapon(CZWeapon::m_listWeapons.GetWeaponByIndex(index), category, kind))
		index = GetNextWeapon(forward, index, category, kind);

	CZWeapon::m_listWeapons.GetWeaponByIndex(index); /* the target asks, and does nothing with it */
	g_iFirstWeapon = -1;
	return index;
}

/* s2_proto 0x4f9d30: new; the next type of weapon (or the one before) with something that can be taken; EQUIP_NONE, which is all
 * types, stands between the last and the first */
EQUIP_ITEM SlotList::GetNextCategory(bool forward, EQUIP_ITEM category, u8 kind)
{
	EQUIP_ITEM next;

	switch (category)
	{
	case EQUIP_ITEM::EQUIP_NONE:
		if (kind == 0)
			next = forward ? EQUIP_ITEM::EQUIP_SMG : EQUIP_ITEM::EQUIP_HEAVYWEAPON;
		else if (kind == 1)
			next = EQUIP_ITEM::EQUIP_PISTOL;
		else
			next = forward ? EQUIP_ITEM::EQUIP_GRENADE : EQUIP_ITEM::EQUIP_EQUIPMENT;
		break;
	case EQUIP_ITEM::EQUIP_PISTOL: next = EQUIP_ITEM::EQUIP_PISTOL; break;
	case EQUIP_ITEM::EQUIP_SMG: next = forward ? EQUIP_ITEM::EQUIP_ASSAULT_RIFLE : EQUIP_ITEM::EQUIP_NONE; break;
	case EQUIP_ITEM::EQUIP_ASSAULT_RIFLE: next = forward ? EQUIP_ITEM::EQUIP_SHOTGUN : EQUIP_ITEM::EQUIP_SMG; break;
	case EQUIP_ITEM::EQUIP_SHOTGUN: next = forward ? EQUIP_ITEM::EQUIP_MACHINEGUN : EQUIP_ITEM::EQUIP_ASSAULT_RIFLE; break;
	case EQUIP_ITEM::EQUIP_MACHINEGUN: next = forward ? EQUIP_ITEM::EQUIP_SNIPER_RIFLE : EQUIP_ITEM::EQUIP_SHOTGUN; break;
	case EQUIP_ITEM::EQUIP_SNIPER_RIFLE: next = forward ? EQUIP_ITEM::EQUIP_HEAVYWEAPON : EQUIP_ITEM::EQUIP_MACHINEGUN; break;
	case EQUIP_ITEM::EQUIP_HEAVYWEAPON: next = forward ? EQUIP_ITEM::EQUIP_NONE : EQUIP_ITEM::EQUIP_SNIPER_RIFLE; break;
	case EQUIP_ITEM::EQUIP_GRENADE: next = forward ? EQUIP_ITEM::EQUIP_LAUNCHER : EQUIP_ITEM::EQUIP_NONE; break;
	case EQUIP_ITEM::EQUIP_LAUNCHER: next = forward ? EQUIP_ITEM::EQUIP_EXPLOSIVE : EQUIP_ITEM::EQUIP_GRENADE; break;
	case EQUIP_ITEM::EQUIP_EXPLOSIVE: next = forward ? EQUIP_ITEM::EQUIP_LAUNCHED_GRENADE : EQUIP_ITEM::EQUIP_LAUNCHER; break;
	case EQUIP_ITEM::EQUIP_LAUNCHED_GRENADE: next = forward ? EQUIP_ITEM::EQUIP_LAUNCHED_MISSILE : EQUIP_ITEM::EQUIP_EXPLOSIVE; break;
	case EQUIP_ITEM::EQUIP_LAUNCHED_MISSILE: next = forward ? EQUIP_ITEM::EQUIP_EQUIPMENT : EQUIP_ITEM::EQUIP_LAUNCHED_GRENADE; break;
	case EQUIP_ITEM::EQUIP_EQUIPMENT: next = forward ? EQUIP_ITEM::EQUIP_NONE : EQUIP_ITEM::EQUIP_LAUNCHED_MISSILE; break;
	default: /* EQUIP_ARMOR, EQUIP_TURRETED_WEAPON and EQUIP_TURRETED_LAUNCHER too */
		return EQUIP_ITEM::EQUIP_NONE;
	}

	bool found = false;

	if (next == EQUIP_ITEM::EQUIP_NONE)
	{
		found = true;
	}
	else
	{
		s32 end = (s32)StepCategory(true, next);

		for (s32 item = (s32)next; item < end; item++)
		{
			if (CanSelectWeapon(CZWeapon::m_listWeapons.GetWeapon(static_cast<EQUIP_ITEM>(item)), next, 3))
			{
				found = true;
				break;
			}
		}
	}

#ifdef SOCOM_PORT
	/* the pistols are followed by themselves: with none allowed the target never ends */
	if (!found && next == category)
		return EQUIP_ITEM::EQUIP_NONE;
#endif

	if (!found)
		next = GetNextCategory(forward, next, kind);

	return next;
}

/* s2_proto 0x4fa080: new; the next number (or the one before) that is a type of item, 0 to 254 in a ring */
EQUIP_ITEM SlotList::StepCategory(bool forward, EQUIP_ITEM category)
{
	s32 item = forward ? (s32)category + 1 : (s32)category - 1;

	for (;;)
	{
		switch (item)
		{
		case (s32)EQUIP_ITEM::EQUIP_PISTOL:
		case (s32)EQUIP_ITEM::EQUIP_SMG:
		case (s32)EQUIP_ITEM::EQUIP_ASSAULT_RIFLE:
		case (s32)EQUIP_ITEM::EQUIP_SHOTGUN:
		case (s32)EQUIP_ITEM::EQUIP_MACHINEGUN:
		case (s32)EQUIP_ITEM::EQUIP_SNIPER_RIFLE:
		case (s32)EQUIP_ITEM::EQUIP_GRENADE:
		case (s32)EQUIP_ITEM::EQUIP_HEAVYWEAPON:
		case (s32)EQUIP_ITEM::EQUIP_LAUNCHER:
		case (s32)EQUIP_ITEM::EQUIP_EXPLOSIVE:
		case (s32)EQUIP_ITEM::EQUIP_LAUNCHED_GRENADE:
		case (s32)EQUIP_ITEM::EQUIP_LAUNCHED_MISSILE:
		case (s32)EQUIP_ITEM::EQUIP_EQUIPMENT:
		case (s32)EQUIP_ITEM::EQUIP_ARMOR:
		case (s32)EQUIP_ITEM::EQUIP_TURRETED_WEAPON:
		case (s32)EQUIP_ITEM::EQUIP_TURRETED_LAUNCHER:
			return static_cast<EQUIP_ITEM>(item);
		default:
			break;
		}

		if (forward)
			item++;
		else
			item--;

		if (item >= 255)
			item = 0;

		if (item < 0)
			item = 254;
	}
}

/* s2_proto 0x4fa1a0: new */
void SlotList::Draw(zdb::CCamera* camera)
{
	if (!IsOn())
		return;

	for (s32 i = 0; i < 5; i++)
	{
		if (m_slots[i] != NULL)
			m_slots[i]->Draw(camera);
	}
}

/* s2_proto 0x4fa210: new; caller CWeaponExchange::Init */
void CWeaponPicker::Init()
{
	m_pulse = 0.0f;
	m_increment = true;

	for (s32 i = 0; i < 4; i++)
		m_poly[i].Off();

	m_title.Off();
	m_bitmap[0].Off();
	m_bitmap[1].Off();
	m_list.Off();
	m_cursor.Off();
	theHUD->Add2D(&m_bitmap[0], hud_middle_phase(0), true);
	theHUD->Add2D(&m_bitmap[1], hud_middle_phase(0), true);
	theHUD->Add2D(&m_title, hud_middle_phase(0), true);

	for (s32 i = 0; i < 4; i++)
		theHUD->Add2D(&m_poly[i], hud_middle_phase(0), true);

	theHUD->Add2D(&m_cursor, hud_middle_phase(0), true);
	theHUD->Add2D(&m_list, hud_middle_phase(0), true);
	m_category = EQUIP_ITEM::EQUIP_NONE;
	m_kind = 0;
	m_state = 0;
	m_list.m_slots[0] = &m_slot[0];
	m_list.m_slots[1] = &m_slot[1];
	m_list.m_slots[2] = &m_slot[2];
	m_list.m_slots[3] = &m_slot[3];
	m_index = m_list.GetNextWeapon(true, 0, m_category, m_kind);
}

/* s2_proto 0x4fa3b0: new; up and down for the weapon, left and right for its type */
void CWeaponPicker::HandlePad(const CPad* pad)
{
	if (m_state != 3)
		return;

	if (pad->m_state[(u32)PAD_BUTTON::PAD_UP] == KEY_FALLING)
	{
		m_index = m_list.GetNextWeapon(false, m_index, m_category, m_kind);
		RefreshDisplay();
	}
	else if (pad->m_state[(u32)PAD_BUTTON::PAD_DOWN] == KEY_FALLING)
	{
		m_index = m_list.GetNextWeapon(true, m_index, m_category, m_kind);
		RefreshDisplay();
	}
	else if (pad->m_state[(u32)PAD_BUTTON::PAD_LEFT] == KEY_FALLING)
	{
		EQUIP_ITEM category = m_category;
		m_category = m_list.GetNextCategory(false, m_category, m_kind);

		if (category != m_category)
			m_index = m_list.GetNextWeapon(true, 0, m_category, m_kind);

		RefreshDisplay();
	}
	else if (pad->m_state[(u32)PAD_BUTTON::PAD_RIGHT] == KEY_FALLING)
	{
		EQUIP_ITEM category = m_category;
		m_category = m_list.GetNextCategory(true, m_category, m_kind);

		if (category != m_category)
			m_index = m_list.GetNextWeapon(true, 0, m_category, m_kind);

		RefreshDisplay();
	}
	else if (pad->m_state[(u32)PAD_BUTTON::PAD_TRIANGLE] == KEY_FALLING)
	{
		m_state = 2;
	}
	else if (CCtrlrConfigs::GetButtonState(PadBtnFunc::Action, *pad) == KEY_FALLING)
	{
		m_state = 1;
	}
}

/* s2_proto 0x4fa560: new; the arrows' brightness, up and down once in two seconds */
void CWeaponPicker::TickPulse(float dT)
{
	/* s2_proto 0x608230: new; set at the first call (guard 0x55a0e4) */
	/* s2_proto 0x608234: new; its y */
	/* s2_proto 0x608238: new; its z */
	/* s2_proto 0x55a0e4: new; the guard */
	static CPnt3D dark(100.0f, 100.0f, 100.0f);
	/* s2_proto 0x608240: new; set at the first call (guard 0x55a0e8) */
	/* s2_proto 0x608244: new; its y */
	/* s2_proto 0x608248: new; its z */
	/* s2_proto 0x55a0e8: new; the guard */
	static CPnt3D bright(128.0f, 128.0f, 128.0f);

	if (m_increment)
	{
		m_pulse += dT;

		if (!(m_pulse < 1.0f))
		{
			m_pulse = 1.0f;
			m_increment = false;
		}
	}
	else
	{
		m_pulse -= dT;

		if (m_pulse <= 0.0f)
		{
			m_pulse = 0.0f;
			m_increment = true;
		}
	}

	f32 r = dark.x + m_pulse * (bright.x - dark.x);
	f32 g = dark.y + m_pulse * (bright.y - dark.y);
	f32 b = dark.z + m_pulse * (bright.z - dark.z);

	for (s32 i = 0; i < 4; i++)
		m_poly[i].SetColor(r, g, b);
}

/* s2_proto 0x4fa6e0: new; begins at a weapon: its type, and what else the line may take. A weapon of the type EQUIP_NONE begins
 * with all equipment, at the hand grenade */
void CWeaponPicker::SetWeapon(CZWeapon* weapon)
{
#ifdef SOCOM_PORT
	if (weapon == NULL) /* the target goes on with what lies near address 0 */
		weapon = CZWeapon::m_listWeapons.GetWeaponByIndex(0);

	if (weapon == NULL)
		return;
#endif
	m_index = CZWeapon::m_listWeapons.GetWeaponIndex(weapon);
	m_category = weapon->GetIDType();

	if (CZWeapon::IsPrimary(weapon->m_ID))
		m_kind = 0;
	else if (CZWeapon::IsSecondary(weapon->m_ID))
		m_kind = 1;
	else
		m_kind = 2;

	if (weapon->m_ID == EQUIP_ITEM::EQUIP_NONE)
	{
		m_category = EQUIP_ITEM::EQUIP_NONE;
		m_index = CZWeapon::m_listWeapons.GetWeaponIndex(CZWeapon::m_listWeapons.GetWeapon(EQUIP_ITEM::GRENADE));
		m_kind = 2;
	}
}

/* s2_proto 0x4fa7b0: new */
void CWeaponPicker::RefreshDisplay()
{
	m_bitmap[0].On();
	m_bitmap[1].On();
	m_title.On();
	m_poly[0].On();
	m_poly[1].On();

	m_bitmap[0].SetHasTexture(false);
	m_bitmap[0].Load(PICKER_TITLE_POSX, PICKER_TITLE_POSY, PICKER_TITLE_POSX + PICKER_WIDTH, PICKER_TITLE_POSY + PICKER_TITLE_HEIGHT, NULL);
	m_bitmap[0].SetColor(SLOT_BKGRD_R, SLOT_BKGRD_G, SLOT_BKGRD_B);
	m_bitmap[0].SetTrans(SLOT_BKGRD_TRANS);
	m_bitmap[0].SetIsTrans(true);
	m_bitmap[1].SetHasTexture(false);
	m_bitmap[1].Load(PICKER_POSX, PICKER_POSY, PICKER_POSX + PICKER_WIDTH, PICKER_POSY + PICKER_HEIGHT, NULL);
	m_bitmap[1].SetColor(SLOT_BKGRD_R, SLOT_BKGRD_G, SLOT_BKGRD_B);
	m_bitmap[1].SetTrans(SLOT_BKGRD_TRANS);
	m_bitmap[1].SetIsTrans(true);

	const char* title;

	if (m_category == EQUIP_ITEM::EQUIP_NONE)
	{
		switch (m_kind)
		{
		case 0: title = "ALL PRIMARY"; break;
		case 1: title = "ALL SECONDARY"; break;
		case 2: title = "ALL EQUIP"; break;
		default: title = "ALL UNKNOWN"; break;
		}
	}
	else
	{
		title = CZWeapon::GetIDTypeName(m_category);
	}

	m_title.Load(1.0f, title, theHUD->m_myfont, 2.0f + PICKER_TEXT_POSX, PICKER_TEXT_POSY, true);

	zdb::CTexture* arrow = GetTextureByName(zdb::CWorld::m_world, c_szHudScrollArrowTex);
#ifdef SOCOM_PORT
	/* interim (SOCOM 2's data): SOCOM 1's data has only the older arrow; the target does not ask for a missing one */
	if (arrow == NULL)
		arrow = GetTextureByName(zdb::CWorld::m_world, "hud_arrow_off.tif");

	if (arrow != NULL)
#endif
	{
		f32 height = (f32)arrow->m_height;
		f32 width = (f32)arrow->m_width;
		m_poly[0].Load(PICKER_LEFT_POSX, PICKER_LEFT_POSY, PICKER_LEFT_POSX, PICKER_LEFT_POSY + height,
			PICKER_LEFT_POSX + width, PICKER_LEFT_POSY + height, PICKER_LEFT_POSX + width, PICKER_LEFT_POSY, arrow);
		m_poly[0].FlipImage_XYaxis();
		m_poly[0].FlipImage_Xaxis();
		m_poly[1].Load(PICKER_RIGHT_POSX, PICKER_RIGHT_POSY, PICKER_RIGHT_POSX, PICKER_RIGHT_POSY + height,
			PICKER_RIGHT_POSX + width, PICKER_RIGHT_POSY + height, PICKER_RIGHT_POSX + width, PICKER_RIGHT_POSY, arrow);
		m_poly[1].FlipImage_XYaxis();
		m_poly[3].Load(PICKER_DOWN_POSX, PICKER_DOWN_POSY, PICKER_DOWN_POSX, PICKER_DOWN_POSY + height,
			PICKER_DOWN_POSX + width, PICKER_DOWN_POSY + height, PICKER_DOWN_POSX + width, PICKER_DOWN_POSY, arrow);
		m_poly[3].FlipImage_Xaxis();
		m_poly[2].Load(PICKER_UP_POSX, PICKER_UP_POSY, PICKER_UP_POSX, PICKER_UP_POSY + height,
			PICKER_UP_POSX + width, PICKER_UP_POSY + height, PICKER_UP_POSX + width, PICKER_UP_POSY, arrow);
	}

	m_poly[2].On();
	m_poly[3].On();
	m_list.On();

	s32 before = m_list.GetNextWeapon(false, m_index, m_category, m_kind);
	s32 after = m_list.GetNextWeapon(true, m_index, m_category, m_kind);
	CZWeapon* previous = CZWeapon::m_listWeapons.GetWeaponByIndex(before);
	CZWeapon* current = CZWeapon::m_listWeapons.GetWeaponByIndex(m_index);
	CZWeapon* next = CZWeapon::m_listWeapons.GetWeaponByIndex(after);

	for (s32 i = 0; i < 3; i++)
		m_slot[i].On();

	/* with one or two weapons to take none stands there twice */
	if (next == current || next == previous)
		next = NULL;

	if (previous == current)
		previous = NULL;

	m_slot[0].SetWeapon(previous);
	m_slot[1].SetWeapon(current);
	m_slot[2].SetWeapon(next);
	m_slot[3].SetWeapon(NULL);

	for (s32 i = 0; i < 3; i++)
	{
		m_slot[i].SetPos(PICKER_SLOT_POSX, SLOT_MARGIN + (PICKER_SLOT_POSY + PICKER_SLOT_HEIGHT * (f32)i));
		CPnt4D color = CHUD::m_hud_textcolor;
		m_slot[i].SetColor(color.y, color.y, color.z); /* ELF: y twice (0x4fad58 to 0x4fad68 (s2)); the colour is a grey */
	}

	m_cursor.SetHasTexture(false);
	m_cursor.SetColor(g_cursorColor.x, g_cursorColor.y, g_cursorColor.z);
	m_cursor.SetTrans(SLOT_BKGRD_TRANS);
	m_cursor.SetIsTrans(true);
	m_cursor.Load(PICKER_CURSOR_POSX, PICKER_CURSOR_POSY, PICKER_CURSOR_POSX + PICKER_CURSOR_WIDTH, PICKER_CURSOR_POSY + PICKER_CURSOR_HEIGHT, NULL);
	m_slot[3].Off();
}

void CWeaponPicker::On()
{
	for (s32 i = 0; i < 4; i++)
		m_poly[i].On();

	m_title.On();
	m_bitmap[0].On();
	m_bitmap[1].On();
	m_list.On();
	RefreshDisplay();
}

void CWeaponPicker::Off()
{
	for (s32 i = 0; i < 4; i++)
		m_poly[i].Off();

	m_title.Off();
	m_bitmap[0].Off();
	m_bitmap[1].Off();
	m_list.Off();
	m_cursor.Off();
}

/* s2_proto 0x4fae40: new; whether the game gives the player the weapon and keeps it: only C4 (the bomb), by the bits 16 (SEALs) and
 * 32 (terrorists) of its valve */
bool CWeaponExchange::IsWeaponLocked(CZWeapon* weapon)
{
	if (weapon == NULL)
		return false;

	CValve* valve = NULL;

	switch (weapon->m_ID)
	{
	case EQUIP_ITEM::C4: valve = CValve::GetByName("Enable_c4"); break;
	default: break;
	}

	u32 side = CZNetGame::OnTerrTeam(CHUD::GetHUDOwner()) ? 32 : 16;

	return valve != NULL && (side & valve->m_value) != 0;
}

/* s2_proto 0x4faee0: new; a line that cannot be exchanged is dark */
void CWeaponExchange::RefreshDisplay()
{
	m_bitmap[0].SetHasTexture(false);
	m_bitmap[0].Load(EXCHANGE_TITLE_POSX, EXCHANGE_TITLE_POSY, EXCHANGE_TITLE_POSX + EXCHANGE_WIDTH, EXCHANGE_TITLE_POSY + EXCHANGE_TITLE_HEIGHT, NULL);
	m_bitmap[0].SetColor(SLOT_BKGRD_R, SLOT_BKGRD_G, SLOT_BKGRD_B);
	m_bitmap[0].SetTrans(SLOT_BKGRD_TRANS);
	m_bitmap[0].SetIsTrans(true);
	m_bitmap[1].SetHasTexture(false);
	m_bitmap[1].Load(EXCHANGE_POSX, EXCHANGE_POSY, EXCHANGE_POSX + EXCHANGE_WIDTH, EXCHANGE_POSY + EXCHANGE_HEIGHT, NULL);
	m_bitmap[1].SetColor(SLOT_BKGRD_R, SLOT_BKGRD_G, SLOT_BKGRD_B);
	m_bitmap[1].SetTrans(SLOT_BKGRD_TRANS);
	m_bitmap[1].SetIsTrans(true);
	m_bitmap[2].SetHasTexture(false);
	m_bitmap[2].SetColor(g_cursorColor.x, g_cursorColor.y, g_cursorColor.z);
	m_bitmap[2].SetTrans(SLOT_BKGRD_TRANS);
	m_bitmap[2].SetIsTrans(true);
	f32 top = EXCHANGE_CURSOR_POSY + (f32)m_list.m_current * EXCHANGE_LINE_HEIGHT;
	m_bitmap[2].Load(EXCHANGE_CURSOR_POSX, top, EXCHANGE_CURSOR_POSX + EXCHANGE_CURSOR_WIDTH, top + EXCHANGE_CURSOR_HEIGHT, NULL);

	for (s32 i = 0; i < 5; i++)
	{
		m_selected[i].SetPos(EXCHANGE_LINE_POSX, EXCHANGE_LINE_POSY + EXCHANGE_LINE_HEIGHT * (f32)i);

		if (CanExchange(i))
		{
			CPnt4D color = CHUD::m_hud_textcolor;
			m_selected[i].SetColor(color.x, color.y, color.z);
		}
		else
		{
			m_selected[i].SetColor(40.0f, 40.0f, 40.0f);
		}
	}

	m_title.Load(1.0f, "WEAPON EXCHANGE", theHUD->m_myfont, EXCHANGE_TEXT_POSX, EXCHANGE_TEXT_POSY, true);
}

/* s2_proto 0x4fb260: new; the lines from the weapons of the player's character; caller SetState (2, out of the closed state). ELF
 * quirk: On does nothing before the state is set, so the strips and texts are switched on by CHUD's On */
void CWeaponExchange::Open()
{
	CZSealBody* owner = CHUD::GetHUDOwner();

	if (owner == NULL)
		return;

	m_list.m_current = 0;
	m_replaced = EQUIP_ITEM::EQUIP_NONE;
	m_replaced2 = EQUIP_ITEM::EQUIP_NONE;
	CCharacterType* character = owner->GetCharacter();
	s32 count = (s32)character->m_weapons.size();

	for (s32 i = 0; i < 5; i++)
		m_selected[i].SetWeapon(NULL);

	for (s32 i = 0; i < 5 && i < count; i++)
	{
		EQUIP_ITEM item = character->GetWeaponByIndex(i);

		if (item == static_cast<EQUIP_ITEM>(0)) /* ELF: asked a second time (the same value) */
			item = character->GetWeaponByIndex(i);

		m_selected[i].SetWeapon(CZWeapon::m_listWeapons.GetWeapon(item));
	}

	m_picker.SetWeapon(m_selected[m_list.m_current].m_weapon);
	On();
	RefreshDisplay();
	static_cast<CSealCtrl*>(owner->m_control)->SetMenuState(stateWeaponSel);
	m_picker.m_list.m_exchange = this;
	m_picker.m_exchange = this;
	m_state = 2;
}

/* s2_proto 0x4fb4b0: new; the lines become the weapons of the player's character, which he gets with his next life */
void CWeaponExchange::ApplyWeapons()
{
	CCharacterWeapList& weapons = CHUD::GetHUDOwner()->GetCharacter()->m_weapons;
	s32 i;

	for (i = 0; i < 5; i++)
	{
		if ((u32)i >= weapons.size())
			break;

#ifdef SOCOM_PORT
		if (m_selected[i].m_weapon == NULL) /* an empty line: the target reads its number near address 0; SOCOM 1's weapons have none that stands for "nothing" */
		{
			weapons[i].SetupCharacterWeapon(EQUIP_ITEM::EQUIP_NONE);
			continue;
		}
#endif
		weapons[i].SetupCharacterWeapon(m_selected[i].m_weapon->m_ID);
	}

	for (; i < 5; i++)
	{
		CZWeapon* weapon = m_selected[i].m_weapon;
#ifdef SOCOM_PORT
		if (weapon == NULL)
		{
			weapons.AddWeapon(EQUIP_ITEM::EQUIP_NONE);
			continue;
		}
#endif
		weapons.AddWeapon(weapon->m_ID);

		if (weapon->m_ID != EQUIP_ITEM::EQUIP_NONE)
			weapons[i].SetupCharacterWeapon(weapon->m_ID);
	}
}

/* s2_proto 0x4fb5d0: new */
void CWeaponExchange::Off()
{
	m_list.Off();
	m_picker.Off();
	m_title.Off();
	m_bitmap[0].Off();
	m_bitmap[1].Off();
	m_bitmap[2].Off();
}

/* s2_proto 0x4fb6d0: new */
void CWeaponExchange::On()
{
	if (m_state == 0)
		return;

	m_list.On();
	m_picker.On();
	m_title.On();
	m_bitmap[0].On();
	m_bitmap[1].On();
	m_bitmap[2].On();
	RefreshDisplay();
}

/* s2_proto 0x4fb7d0: new; not the lines of a launcher's ammunition and not a locked weapon */
bool CWeaponExchange::CanExchange(int slot)
{
	CZWeapon* weapon = m_selected[slot].m_weapon;

	if (weapon == NULL)
		return true;

	switch (weapon->m_ID)
	{
	case EQUIP_ITEM::M203:
	case EQUIP_ITEM::LAW_HEAT:
	case EQUIP_ITEM::EQUIP_END:
		return false;
	default:
		break;
	}

	return !IsWeaponLocked(weapon);
}

/* s2_proto 0x4fb8e0: new; to the next line that can be exchanged; the first one, the primary weapon, always can. ELF: each step
 * over a line sets up the picker and the display once more */
void CWeaponExchange::StepSlot(char direction)
{
	if ((s8)direction == 2)
	{
		m_list.m_current++;

		if (m_list.m_current >= 5)
			m_list.m_current = 0;
	}
	else if ((s8)direction == -2)
	{
		m_list.m_current--;

		if (m_list.m_current < 0)
			m_list.m_current = 4;
	}

	if (!CanExchange(m_list.m_current))
		StepSlot(direction);

	m_picker.SetWeapon(m_selected[m_list.m_current].GetWeapon());
	RefreshDisplay();
}

/* s2_proto 0x4fbc80: new */
void CWeaponExchange::HandlePad(float, const CPad* pad)
{
	if (pad->m_state[(u32)PAD_BUTTON::PAD_UP] == KEY_FALLING)
	{
		StepSlot(-2);
	}
	else if (pad->m_state[(u32)PAD_BUTTON::PAD_DOWN] == KEY_FALLING)
	{
		StepSlot(2);
	}
	else if (CCtrlrConfigs::GetButtonState(PadBtnFunc::Action, *pad) == KEY_FALLING)
	{
		SetState(3);
	}
	else if (pad->m_state[(u32)PAD_BUTTON::PAD_TRIANGLE] == KEY_FALLING
		|| CCtrlrConfigs::GetButtonState(PadBtnFunc::Inventory, *pad) == KEY_FALLING)
	{
		Off();
		SetState(0);
	}
}

int CWeaponExchange::FindSlot(EQUIP_ITEM item)
{
	/* the lines of the equipment; -1 for none */
	for (s32 i = 2; i < 5; i++)
	{
		if (m_selected[i].m_weapon != NULL && m_selected[i].m_weapon->m_ID == item)
			return i;
	}

	return -1;
}

/* no symbol: inline in ClearSlot and in SetSlotWeapon (0x4fbe70, 0x4fc5f0 (s2)): what a two-line launcher shoots */
static EQUIP_ITEM GetLauncherAmmo(EQUIP_ITEM launcher)
{
	switch (launcher)
	{
	case EQUIP_ITEM::LAW: return EQUIP_ITEM::LAW_HEAT;
	case EQUIP_ITEM::RPG_LAUNCHER: return EQUIP_ITEM::RPG;
	default: return EQUIP_ITEM::EQUIP_END;
	}
}

/* no symbol: inline in both, six times: sets the valves of a launcher's grenades */
static void SetGrenadeValves(const char* frag, const char* smoke, const char* he, u32 value)
{
	CValve* valve = CValve::GetByName(frag);

	if (valve != NULL)
		valve->Set(value);

	valve = CValve::GetByName(smoke);

	if (valve != NULL)
		valve->Set(value);

	valve = CValve::GetByName(he);

	if (valve != NULL)
		valve->Set(value);
}

/* no symbol: inline in ClearSlot: a grenades' line gets back what stood there */
void CWeaponExchange::RestoreSlot(EQUIP_ITEM ammo, const EQUIP_ITEM& old)
{
	int i = FindSlot(ammo);

	if (i == -1)
		return;

	ClearSlot(i); /* may change old */
	CZWeapon* weapon = CZWeapon::m_listWeapons.GetWeapon(old);

	if (weapon != NULL)
		SetSlotWeapon(i, weapon);
}

/* s2_proto 0x4fbe20: new; empties a line; with a launcher goes its ammunition: that line gets back what it had, and the grenades'
 * valves are shut */
void CWeaponExchange::ClearSlot(int slot)
{
	CZFTSWeapon* weapon = static_cast<CZFTSWeapon*>(m_selected[slot].m_weapon);

	if (weapon != NULL && weapon->GetSlotCost() == 2)
	{
		int i = FindSlot(GetLauncherAmmo(weapon->m_ID));

		if (i != -1)
			ClearSlot(i);

		CZWeapon* old = CZWeapon::m_listWeapons.GetWeapon(m_replaced);

#ifdef SOCOM_PORT
		if (i != -1) /* ELF quirk: not asked; when the player has put something else in the ammunition's line, the target writes in front of the first line */
#endif
		if (old != NULL)
			SetSlotWeapon(i, old);
	}

	if (weapon != NULL && weapon->IsM203Weapon())
	{
		SetGrenadeValves("Enable_203FRAG", "Enable_203SMK", "Enable_203HE", 0);
		RestoreSlot(EQUIP_ITEM::M203, m_replaced);
		RestoreSlot(EQUIP_ITEM::M203_FRAG, m_replaced2);
	}
	else if (weapon != NULL && weapon->m_ID == EQUIP_ITEM::M79)
	{
		SetGrenadeValves("Enable_GLFRAG", "Enable_GLSMK", "Enable_GLHE", 0);
		RestoreSlot(EQUIP_ITEM::GL_FRAG, m_replaced);
	}
	else if (weapon != NULL && weapon->m_ID == EQUIP_ITEM::MULTI_GRENADE_LAUNCHER)
	{
		SetGrenadeValves("Enable_203FRAG", "Enable_203SMK", "Enable_203HE", 0);
		RestoreSlot(EQUIP_ITEM::M203_FRAG, m_replaced);
	}
	else if (weapon != NULL && weapon->m_ID == EQUIP_ITEM::F2000)
	{
		SetGrenadeValves("Enable_F2000FRAG", "Enable_F2000SMK", "Enable_F2000HE", 0);
		RestoreSlot(static_cast<EQUIP_ITEM>(183), m_replaced);
	}

	m_selected[slot].SetWeapon(NULL);
}

/* s2_proto 0x4fc530: new; puts a weapon in a line. A launcher takes a second line for its ammunition, an empty one of the
 * equipment if there is one, else the next; a rifle with a grenade launcher takes the first line of the equipment (with an M203
 * the first two) and opens the valves of its grenades. What stood there is remembered for ClearSlot */
void CWeaponExchange::SetSlotWeapon(int slot, CZWeapon* weapon)
{
	ClearSlot(slot);
	CZFTSWeapon* launcher = static_cast<CZFTSWeapon*>(weapon);
	EQUIP_ITEM item = launcher->m_ID;

	if (launcher->GetSlotCost() == 2)
	{
		int other = slot + 1;

		if (other >= 5)
			other = 2;

		for (s32 i = 2; i < 5; i++)
		{
			CZWeapon* there = m_selected[i].m_weapon;
			EQUIP_ITEM id = there != NULL ? there->m_ID : EQUIP_ITEM::EQUIP_END;

			if (id == EQUIP_ITEM::EQUIP_NONE && i != slot)
				other = i;
		}

		CZWeapon* old = m_selected[other].m_weapon;
		CZWeapon* ammo = CZWeapon::m_listWeapons.GetWeapon(GetLauncherAmmo(item));

		if (ammo != NULL)
			SetSlotWeapon(other, ammo);

		m_replaced = old != NULL ? old->m_ID : EQUIP_ITEM::EQUIP_NONE;
	}

	if (launcher->IsM203Weapon())
	{
		SetGrenadeValves("Enable_203FRAG", "Enable_203SMK", "Enable_203HE", 1 | 8);
		EQUIP_ITEM old = EQUIP_ITEM::EQUIP_NONE;
		EQUIP_ITEM old2 = EQUIP_ITEM::EQUIP_NONE;

		if (m_selected[2].m_weapon != NULL)
			old = m_selected[2].m_weapon->m_ID;

		if (m_selected[2].m_weapon != NULL) /* ELF quirk: the third line again (0x4fc768 (s2)) */
#ifdef SOCOM_PORT
			if (m_selected[3].m_weapon != NULL)
#endif
			old2 = m_selected[3].m_weapon->m_ID;

		CZWeapon* grenade = CZWeapon::m_listWeapons.GetWeapon(EQUIP_ITEM::M203);

		if (grenade != NULL)
			SetSlotWeapon(2, grenade);

		grenade = CZWeapon::m_listWeapons.GetWeapon(EQUIP_ITEM::M203_FRAG);

		if (grenade != NULL)
			SetSlotWeapon(3, grenade);

		m_replaced = old;
		m_replaced2 = old2;
	}
	else if (item == EQUIP_ITEM::M79)
	{
		SetGrenadeValves("Enable_GLFRAG", "Enable_GLSMK", "Enable_GLHE", 1 | 8);
		EQUIP_ITEM old = m_selected[2].m_weapon != NULL ? m_selected[2].m_weapon->m_ID : EQUIP_ITEM::EQUIP_NONE;
		CZWeapon* grenade = CZWeapon::m_listWeapons.GetWeapon(EQUIP_ITEM::GL_FRAG);

		if (grenade != NULL)
			SetSlotWeapon(2, grenade);

		m_replaced = old;
	}
	else if (item == EQUIP_ITEM::MULTI_GRENADE_LAUNCHER)
	{
		SetGrenadeValves("Enable_203FRAG", "Enable_203SMK", "Enable_203HE", 1 | 8);
		EQUIP_ITEM old = m_selected[2].m_weapon != NULL ? m_selected[2].m_weapon->m_ID : EQUIP_ITEM::EQUIP_NONE;
		CZWeapon* grenade = CZWeapon::m_listWeapons.GetWeapon(EQUIP_ITEM::M203_FRAG);

		if (grenade != NULL)
			SetSlotWeapon(2, grenade);

		m_replaced = old;
	}
	else if (item == EQUIP_ITEM::F2000)
	{
		SetGrenadeValves("Enable_F2000FRAG", "Enable_F2000SMK", "Enable_F2000HE", 1 | 8);
		CZWeapon* old = m_selected[2].m_weapon;
		CZWeapon* grenade = CZWeapon::m_listWeapons.GetWeapon(static_cast<EQUIP_ITEM>(183));

		if (grenade != NULL)
			SetSlotWeapon(2, grenade);

#ifdef SOCOM_PORT
		if (old != NULL) /* the target does not ask here */
#endif
		m_replaced = old->m_ID;
	}

	m_selected[slot].SetWeapon(weapon);
}

/* s2_proto 0x4fcb90: new; caller CHUD::Tick, in a network game. The inventory's button opens the exchange */
void CWeaponExchange::Tick(float dT, const CPad* pad)
{
	if (CHUD::GetHUDOwner() == NULL)
		return;

	switch (m_state)
	{
	case 0:
		if (CCtrlrConfigs::GetButtonState(PadBtnFunc::Inventory, *pad) == KEY_FALLING)
			SetState(2);
		break;
	case 2:
		HandlePad(dT, pad);
		break;
	case 3:
		m_picker.HandlePad(pad);

		if (m_picker.m_state != 0)
			m_picker.TickPulse(dT);

		if (m_picker.m_state == 1)
		{
			SetSlotWeapon(m_list.m_current, m_picker.m_slot[1].m_weapon);
			ApplyWeapons();
			RefreshDisplay();
			SetState(2);
		}
		else if (m_picker.m_state == 2)
		{
			RefreshDisplay();
			SetState(2);
		}
		break;
	default:
		break;
	}
}

/* s2_proto 0x4fcd00: new; 0 closes the exchange, 2 opens it or goes back to it, 3 goes to the picker */
void CWeaponExchange::SetState(char state)
{
	switch (state)
	{
	case 0:
		m_picker.m_cursor.Off();

		if (m_state != 0)
		{
			CZSealBody* owner = CHUD::GetHUDOwner();

			if (owner != NULL)
				static_cast<CSealCtrl*>(owner->m_control)->SetMenuState(stateNone);
		}
		break;
	case 2:
		if (m_state == 0)
			Open();

		m_picker.m_cursor.Off();
		break;
	case 3:
		m_picker.On();
		m_picker.m_cursor.On();
		m_picker.RefreshDisplay();
		m_picker.m_state = 3;
		m_picker.SetWeapon(m_selected[m_list.m_current].m_weapon);
		break;
	default:
		return;
	}

	m_state = state;
}

/* s2_proto 0x4fceb0: new; caller CHUD::ReInit_UnInit, in a network game. The name says only what the caller's does */
void CWeaponExchange::ReInit_Uninit()
{
	Off();
	SetState(0);
}

/* s2_proto 0x4fcfc0: new; caller CHUD::Init, in a network game */
void CWeaponExchange::Init()
{
	m_state = 0;
	m_list.m_current = 0;
	m_replaced = EQUIP_ITEM::EQUIP_NONE;
	m_replaced2 = EQUIP_ITEM::EQUIP_NONE;
	m_list.Off();
	m_picker.Init();
	m_picker.m_list.m_exchange = this;
	m_picker.m_exchange = this;

	for (s32 i = 0; i < 5; i++)
		m_list.m_slots[i] = &m_selected[i];

	theHUD->Add2D(&m_bitmap[0], -1, true);
	theHUD->Add2D(&m_bitmap[1], -1, true);
	theHUD->Add2D(&m_bitmap[2], -1, true);
	theHUD->Add2D(&m_title, -1, true);
	theHUD->Add2D(&m_list, -1, true);
}

/* The rest of this unit in SOCOM 2: what the compiler made for it, literals and tables */
/* s2_proto 0x4fd0a0: new; CWeaponExchange::CWeaponExchange, written out by the compiler from the classes in hud.h */
/* s2_proto 0x4fd1e0: new; SelectedSlot::SelectedSlot, as the one before */
/* s2_proto 0x4fd230: new; CWeaponSlot::~CWeaponSlot, as the one before */
/* s2_proto 0x4fd290: new; CategorySlot::CategorySlot, as the one before */
/* s2_proto 0x552dd0: new; the unit's initialiser: the string table, the colours and the places */
/* s2_proto 0x5577c0: new; CWeaponSlot's virtual table */
/* s2_proto 0x5494a0: new; the string "Enable_FNP" */
/* s2_proto 0x5494d8: new; the string "Enable_M16203" */
/* s2_proto 0x549528: new; the string "Enable_jack" */
/* s2_proto 0x549610: new; the string "Enable_870" */
/* s2_proto 0x549688: new; the string "Enable_STEYR" */
/* s2_proto 0x549698: new; the string "Enable_mglmk1" */
/* s2_proto 0x5496a8: new; the string "Enable_m79" */
/* s2_proto 0x5496b8: new; the string "Enable_F2000" */
/* s2_proto 0x5496c8: new; the string "Enable_552SD" */
/* s2_proto 0x5496e0: new; the string "Enable_Dragonov" */
/* s2_proto 0x5496f0: new; the string "Enable_SA-80" */
/* s2_proto 0x5497b0: new; the string "Enable_SR1_Gyurza" */
/* s2_proto 0x5497c8: new; the string "Enable_P228" */
/* s2_proto 0x5497d8: new; the string "Enable_MP5K" */
/* s2_proto 0x549800: new; the string "Enable_ThermScope" */
/* s2_proto 0x5498c0: new; the string "Enable_203FRAG" */
/* s2_proto 0x5498f0: new; the string "Enable_GLFRAG" */
/* s2_proto 0x549900: new; the string "Enable_GLSMK" */
/* s2_proto 0x549910: new; the string "Enable_GLHE" */
/* s2_proto 0x549920: new; the string "Enable_RPG" */
/* s2_proto 0x549930: new; the string "Enable_RPG_Ammo" */
/* s2_proto 0x549940: new; the string "Enable_LAW" */
/* s2_proto 0x549950: new; the string "Enable_F2000FRAG" */
/* s2_proto 0x549970: new; the string "Enable_F2000SMK" */
/* s2_proto 0x549980: new; the string "Enable_F2000HE" */
/* s2_proto 0x549990: new; the string "ALL PRIMARY" */
/* s2_proto 0x5499a0: new; the string "ALL SECONDARY" */
/* s2_proto 0x5499b0: new; the string "ALL EQUIP" */
/* s2_proto 0x5499c0: new; the string "ALL UNKNOWN" */
/* s2_proto 0x5499d0: new; the string "WEAPON EXCHANGE" */

/* Data of the release without a fence that is gone */
/* s2_proto: removed; 0x47dbf8: the string "Enable_FNP"; not paired in the data map, now 0x5494a0 (s2) */
