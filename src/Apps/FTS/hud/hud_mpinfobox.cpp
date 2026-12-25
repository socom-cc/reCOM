/* SOCOM 2: a new unit: the box of a network game with the name and the health of the seal the camera shows
 * (CMPInfoBox), and above it the radio's icons with the name of who talks (CWhosTalking). The file's name is the
 * user's decision of 2026-12-19, after the first class; the classes' and most functions' names are accepted ones,
 * those of members and constants are guesses.
 * The functions of CZStaticRadioBitmap and CZDynamicRadioBitmap, which stand in this unit in SOCOM 2, are in
 * hud_actionbitmap.cpp, SOCOM 1's file for them */

#include "hud.h"
#include "gamez/zNetwork/znet.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zNode/node_assetlib.h"
#include "gamez/zSeal/zseal.h"
#include "gamez/zTwoD/ztwod.h"
#include "gamez/zUtil/util_stable.h"
#include <stdio.h>
#include <string.h>

/* the first six are the radio icons' too (hud_actionbitmap.cpp) */
/* s2_proto 0x558e9c: new; the channel's icon: its place */
f32 g_fStaticRadioX = 590.0f;
/* s2_proto 0x558ea0: new */
f32 g_fStaticRadioY = 361.0f;
/* s2_proto 0x558ea4: new; both icons' size */
f32 g_fRadioWidth = 32.0f;
/* s2_proto 0x558ea8: new */
f32 g_fRadioHeight = 32.0f;
/* s2_proto 0x558eac: new; the icon of talking and listening: its place */
f32 g_fDynamicRadioX = 545.0f;
/* s2_proto 0x558eb0: new */
f32 g_fDynamicRadioY = 361.0f;
/* s2_proto 0x558eb4: new; the dark box beside the channel's icon with a number: its top, width and height */
static f32 g_fChannelBoxY = 359.0f;
/* s2_proto 0x558eb8: new */
static f32 g_fChannelBoxWidth = 16.0f;
/* s2_proto 0x558ebc: new */
static f32 g_fChannelBoxHeight = 16.0f;
/* s2_proto 0x558ec0: new; the number's height */
static f32 g_fChannelTextY = 371.0f;
/* s2_proto 0x558ec4: new; the talker's name ends 24 right of here */
static f32 g_fTalkerNameLeft = 598.0f;
/* s2_proto 0x558ec8: new */
static f32 g_fTalkerNameWidth = 24.0f;
/* s2_proto 0x558ecc: new */
static f32 g_fTalkerNameY = 352.0f;
/* s2_proto 0x558ed0: new; the seal's name: its middle, height and scale */
static f32 g_fNameX = 555.0f;
/* s2_proto 0x558ed4: new */
static f32 g_fNameY = 409.0f;
/* s2_proto 0x558ed8: new */
static f32 g_fNameScale = 0.80000002f; /* 0x3f4ccccd */
/* s2_proto 0x558edc: new; the health bar */
static f32 g_fHealthX = 488.0f;
/* s2_proto 0x558ee0: new */
static f32 g_fHealthY = 396.0f;
/* s2_proto 0x558ee4: new */
static f32 g_fHealthWidth = 134.0f;
/* s2_proto 0x558ee8: new */
static f32 g_fHealthHeight = 18.0f;
/* s2_proto 0x558eec: new; a box round everything, used by nothing, as the next three */
static f32 g_fFrameX = 485.0f;
/* s2_proto 0x558ef0: new */
static f32 g_fFrameY = 357.0f;
/* s2_proto 0x558ef4: new */
static f32 g_fFrameWidth = 140.0f;
/* s2_proto 0x558ef8: new */
static f32 g_fFrameHeight = 82.0f;
/* s2_proto 0x558efc: new; the picture below the health bar */
static f32 g_fBoxY = 418.0f;
/* s2_proto 0x558f00: new */
static f32 g_fBoxHeight = 20.0f;

/* 0x55a038 (s2), new, not in the data map: set by the unit's initialiser (0x552c70 (s2)), as the rest */
static f32 g_fChannelBoxX = g_fStaticRadioX - 8.0f;
/* s2_proto 0x55a03c: new */
static f32 g_fChannelBoxRight = g_fChannelBoxX + g_fChannelBoxWidth;
/* s2_proto 0x55a040: new */
static f32 g_fChannelBoxBottom = g_fChannelBoxY + g_fChannelBoxHeight;
/* s2_proto 0x55a044: new */
static f32 g_fChannelTextX = g_fStaticRadioX - 1.0f;
/* s2_proto 0x55a048: new */
static f32 g_fTalkerNameX = g_fTalkerNameLeft + g_fTalkerNameWidth;
/* s2_proto 0x55a04c: new; used by nothing, as the next three */
static f32 g_fHealthRight = g_fHealthX + g_fHealthWidth;
/* s2_proto 0x55a050: new */
static f32 g_fHealthBottom = g_fHealthY + g_fHealthHeight;
/* s2_proto 0x55a054: new */
static f32 g_fFrameRight = g_fFrameX + g_fFrameWidth;
/* s2_proto 0x55a058: new */
static f32 g_fFrameBottom = g_fFrameY + g_fFrameHeight;
/* s2_proto 0x55a05c: new */
static f32 g_fBoxX = g_fHealthX;
/* s2_proto 0x55a060: new; used by nothing */
static f32 g_fBoxWidth = g_fHealthWidth;
/* s2_proto 0x55a064: new */
static f32 g_fBoxRight = g_fHealthX + g_fHealthWidth;
/* s2_proto 0x55a068: new */
static f32 g_fBoxBottom = g_fBoxY + g_fBoxHeight;

/* s2_proto 0x608140: new; the unit's string table, its record 0x608130 */
/* s2_proto 0x608130: new */
static CSTable MultiplayerMsgStrings;

/* 0x4f6bf0 (s2): the function the map pairs with CZDynamicRadioBitmap::Init (its mark is there), which stands in line
 * in it. guess: the name */
void CWhosTalking::Init(C2DFont* font)
{
	/* the talker's name, right-aligned at x 622; the two icons; the dark box with the number */
	m_name.SetFont(font);
	m_name.m_scale = 0.9f; /* 0x3f666666 */
	m_name.m_isRightAligned = true;
	m_name.m_color = CHUD::m_hud_textcolor;
	m_name.SetPos((s32)g_fTalkerNameX, (s32)g_fTalkerNameY);
	push_back(&m_name);

	m_static_icon.Init(this);
	m_dynamic_icon.Init(this);

	m_box.SetHasTexture(false);
	m_box.SetColor(0.0f, 0.0f, 0.0f);
	m_box.SetTrans(50.0f);
	m_box.SetPos((s32)g_fChannelBoxX, (s32)g_fChannelBoxY, (s32)g_fChannelBoxRight, (s32)g_fChannelBoxBottom);
	push_back(&m_box);

	m_channel.SetFont(font);
	m_channel.m_scale = 0.80000002f; /* 0x3f4ccccd */
	m_channel.m_color = CHUD::m_hud_textcolor;
	m_channel.SetTrans(128.0f);
	m_channel.SetPos((s32)g_fChannelTextX, (s32)g_fChannelTextY);
	m_channel.m_isCentered = true;
	push_back(&m_channel);
}

/* s2_proto 0x4f69c0: new */
void CWhosTalking::ReInit_Init()
{
	m_name.m_scale = 0.9f; /* 0x3f666666 */
	m_name.m_isRightAligned = true;
	m_name.m_color = CHUD::m_hud_textcolor;
	m_name.SetPos((s32)g_fTalkerNameX, (s32)g_fTalkerNameY);

	m_static_icon.ReInit();
	m_dynamic_icon.ReInit();

	m_box.SetHasTexture(false);
	m_box.SetColor(0.0f, 0.0f, 0.0f);
	m_box.SetTrans(50.0f);
	m_box.SetPos((s32)g_fChannelBoxX, (s32)g_fChannelBoxY, (s32)g_fChannelBoxRight, (s32)g_fChannelBoxBottom);

	m_channel.m_scale = 0.80000002f; /* 0x3f4ccccd */
	m_channel.m_color = CHUD::m_hud_textcolor;
	m_channel.SetTrans(128.0f);
	m_channel.SetPos((s32)g_fChannelTextX, (s32)g_fChannelTextY);
	m_channel.m_isCentered = true;
}

/* s2_proto 0x4f6810: new */
void CWhosTalking::Tick(float dT)
{
	/* who talks on the player's channel, a number beside the channel's icon, then the two icons */
	if (!theNetwork.m_bNetwork || theVoice == NULL) /* port: theVoice may be missing */
		return;

	const char* talker = NULL;

	if (theVoice->IsChannelBusy())
		talker = CZPersonaState::GetPersonaName(theVoice->ChannelClient());

	m_name.SetString(talker != NULL ? talker : " ", true);

	if (talker != NULL)
	{
		m_name.SetPos((s32)g_fTalkerNameX, (s32)g_fTalkerNameY);
		m_name.UpdatePos();
		m_name.On();
	}
	else
	{
		m_name.Off();
	}

	/* always 0: only CZNetVoice::Init writes it (0x394e20 (s2)) */
	if (theVoice->m_unk_5c >= 0 && theVoice->m_unk_5c < 100)
	{
		char text[8];

		sprintf(text, "%d", theVoice->m_unk_5c);
		m_channel.SetString(text, true);
		m_channel.UpdatePos();
	}
	else
	{
		m_channel.SetString("?", true);
		m_channel.UpdatePos();
	}

	m_channel.On();
	m_box.On();
	m_static_icon.Tick(dT);
	m_dynamic_icon.Tick(dT);
}

/* s2_proto 0x4f6620: new */
void CMPInfoBox::Init(C2DFont* font)
{
	m_bitmap.Off();

	m_box.m_pTexHandle = zdb::CAssetMgr::m_assets.GetTexHandle("newweapnbkrnd.tif");
	m_box.SetUV(1.0f, 1.0f, 0.0f, 0.0f);
	m_box.SetColor(128.0f, 128.0f, 128.0f);
	m_box.SetTrans(68.0f);
	m_box.SetPos((s32)g_fBoxX, (s32)g_fBoxY, (s32)g_fBoxRight, (s32)g_fBoxBottom);
	theHUD->Add2D(&m_box, -1, true);

	m_health.SetSize(g_fHealthWidth, g_fHealthHeight);
	m_health.SetPos(g_fHealthX, g_fHealthY);
	theHUD->Add2D(&m_health, -1, true);

	m_name.SetFont(font);
	m_name.m_scale = g_fNameScale;
	m_name.m_isCentered = true;
	m_name.m_color = CHUD::m_hud_textcolor;
	m_name.SetString("  ", true);
	m_name.SetPos((s32)g_fNameX, (s32)g_fNameY);
	m_name.UpdatePos();
	theHUD->Add2D(&m_name, -1, true);

	m_whostalking.Init(font);
	theHUD->Add2D(&m_whostalking, 2, true);
}

/* s2_proto 0x4f64c0: new */
void CMPInfoBox::ReInit_Init()
{
	m_bitmap.Off();

	m_box.SetUV(1.0f, 1.0f, 0.0f, 0.0f);
	m_box.SetColor(128.0f, 128.0f, 128.0f);
	m_box.SetTrans(68.0f);
	m_box.SetPos((s32)g_fBoxX, (s32)g_fBoxY, (s32)g_fBoxRight, (s32)g_fBoxBottom);

	m_health.SetSize(g_fHealthWidth, g_fHealthHeight);
	m_health.SetPos(g_fHealthX, g_fHealthY);

	m_name.m_scale = g_fNameScale;
	m_name.m_isCentered = true;
	m_name.m_color = CHUD::m_hud_textcolor;
	m_name.SetString("  ", true);
	m_name.SetPos((s32)g_fNameX, (s32)g_fNameY);
	m_name.UpdatePos();

	m_whostalking.ReInit_Init();
}

/* s2_proto 0x4f6410: new */
void CMPInfoBox::ReInit_Uninit()
{
	Off();
	m_name.SetString(NULL, true);

	m_whostalking.m_name.Off();
	m_whostalking.m_name.SetString(NULL, true);
	m_whostalking.m_box.Off();
	m_whostalking.m_channel.Off();
	m_whostalking.m_channel.SetString(NULL, true);
}

/* s2_proto 0x4f6310: new */
void CMPInfoBox::Tick(float dT)
{
	/* the health and the name of the seal the camera shows; a name that does not fit is cut to nine letters
	 * and a dash */
	CZSealBody* seal = CHUD::GetHUDOwner();

	m_health.Update(seal);
	m_health.Tick(dT);
	m_name.SetString(seal != NULL ? seal->m_display_name : " ", true); /* port: the target does not test the seal */
	m_name.UpdatePos();

	if (!(m_name.m_length <= g_fHealthWidth - 4.0f))
	{
		char text[64];

		strcpy(text, m_name.m_string + m_name.m_firstCharPos);
		text[9] = '-';
		text[10] = '\0';
		m_name.SetString(text, true);
		m_name.UpdatePos();
	}

	m_whostalking.Tick(dT);
}

/* s2_proto 0x4f62a0: new */
void CMPInfoBox::On()
{
	C2D::On();
	m_box.On();
	m_health.On();
	m_name.On();
	m_whostalking.On();
}

/* s2_proto 0x4f6230: new */
void CMPInfoBox::Off()
{
	C2D::Off();
	m_box.Off();
	m_health.Off();
	m_name.Off();
	m_whostalking.Off();
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x552c70: new; the unit's initialiser */
/* s2_proto 0x548f88: new; "  " */
/* s2_proto 0x548f90: new; "newweapnbkrnd.tif" */
/* s2_proto 0x548fa8: new; " " */
/* s2_proto 0x548fb0: new; "%d" */
/* s2_proto 0x548fb8: new; "?" */
/* s2_proto 0x548fe0: new; "action_ok_talk2.tif", in hud_actionbitmap.cpp */
/* s2_proto 0x548ff8: new; "none", the first value of the string CZDynamicRadioBitmap::Tick sets and never reads */
/* s2_proto 0x5490c0: new; "action_tune_spectators.tif", in hud_actionbitmap.cpp */
