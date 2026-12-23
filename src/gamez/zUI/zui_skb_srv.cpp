/* zui_skb_srv.cpp - new in SOCOM 2 (the file's name: the string 0x52fff0 (s2)): what all on-screen
 * keyboards share. One set of bitmaps, texts and sounds for whichever keyboard is shown, the readers of
 * their properties (UiParams.rdr: SoftKeyboards, CommonSoftKeyboardProps), the pad, and the arguments of
 * the command GetTextInput. Most of it stood in SOCOM 1's zui_skb.cpp. guess: the variables' names,
 * those apart that SOCOM 1 had (g_eSkbRepeatDir, g_fSkbRepeatTime, ..). */
#include "gamez/zUI/zui_skb.h"
#include "gamez/zAnim/zanim.h" /* ZAnim, C2DAnimCmdHdr */
#include "gamez/zSound/zsnd.h" /* CSnd */
#include "gamez/zValve/zvalve.h"
#include "gamez/zVideo/zvid.h" /* zVid.renderWidth */
#include <string.h>
#include <vector>

int GetUICommandType(const char *name); /* zanim_menu.cpp */

/* GetTextInput's record (172 bytes); no type record, from zAnimLoadUIGetTextInput and
 * ParseTextFromUserArgs. guess: the names (after the tags) */
struct _zui_cmd_get_text_input
{
	C2DAnimCmdHdr hdr;   /* +0x0; the argument: UiVar */
	char purpose[64];    /* +0x10 Purpose */
	s32 msgplayer_title; /* +0x50 MsgPlayerTitle: the anim's name index, -1 without */
	s32 action2_title;   /* +0x54 Action2Title: likewise */
	char skb_name[32];   /* +0x58 SkbName */
	char uivar2[32];     /* +0x78 UiVar2 */
	s32 max_bytes;       /* +0x98 MaxBytes; 0: no limit, as the next three */
	s32 max_chars;       /* +0x9c MaxChars */
	s32 max_bytes2;      /* +0xa0 MaxBytes2 */
	s32 max_chars2;      /* +0xa4 MaxChars2 */
	bool no_dquote;      /* +0xa8 NoDQuote */
};

/* g_eSkbMode */
enum { SKB_MODE_NORMAL, SKB_MODE_MSGPLAYER, SKB_MODE_ACTION2 };

/* s2_proto 0x559c24: new; every keyboard's node and the shared bitmaps' hang below it */
zdb::CNode* g_pAllSkbsRoot;
/* s2_proto 0x559c28: new; the command's NoDQuote */
static bool g_bSkbNoDQuote;
/* s2_proto 0x559c2c: new; which text is typed */
static u8 g_eSkbMode;
/* s2_proto 0x559c30: new; the direction held (HandleSkbNav's numbers), 0 none */
static u8 g_eSkbRepeatDir;
/* s2_proto 0x559c34: new; SKB_SCALE_NONE / UP / DOWN */
u8 g_eSkbScalingState;
/* s2_proto 0x559c38: new; Legend's SlideInSec */
static f32 g_fLegendEnterSec;
/* s2_proto 0x559c3c: new; SlideOutSec */
static f32 g_fLegendExitSec;
/* s2_proto 0x559c40: new; zero or empty at the start */
static f32 g_fSkbCursorFlashTime;
/* s2_proto 0x559c44: new; zero or empty at the start */
static f32 g_fSkbRepeatAccelTime;
/* s2_proto 0x559c48: new; zero or empty at the start */
static f32 g_fSkbRepeatDelay;
/* s2_proto 0x559c4c: new; zero or empty at the start */
static f32 g_fSkbRepeatSpeedEnd;
/* s2_proto 0x559c50: new; zero or empty at the start */
static f32 g_fSkbRepeatSpeedStart;
/* s2_proto 0x559c54: new; zero or empty at the start */
static f32 g_fSkbRepeatTime;
/* s2_proto 0x559c58: new; zero or empty at the start */
f32 g_fSkbScalingTime;
/* s2_proto 0x559c5c: new; the command's limits */
static s32 g_iSkbMaxBytes;
/* s2_proto 0x559c60: new; zero or empty at the start */
static s32 g_iSkbMaxChars;
/* s2_proto 0x559c64: new; of the message player's name */
static s32 g_iSkbMaxBytes2;
/* s2_proto 0x559c68: new; zero or empty at the start */
static s32 g_iSkbMaxChars2;
/* s2_proto 0x559c6c: new; zero or empty at the start */
static CSnd* g_pSkbEnterSound;
/* s2_proto 0x559c70: new; zero or empty at the start */
static CSnd* g_pSkbKeyPressSound;
/* s2_proto 0x559c74: new; zero or empty at the start */
static CSnd* g_pSkbNavigationSound;
/* s2_proto 0x559c78: new; zero or empty at the start */
static CSnd* g_pSkbNegativeSound;
/* s2_proto 0x559c7c: new; zero or empty at the start */
static CSnd* g_pSkbScaleDownSound;
/* s2_proto 0x559c80: new; zero or empty at the start */
static CSnd* g_pSkbScaleUpSound;
/* s2_proto 0x559c84: new; g_strSkbPurpose's */
zdb::CNode* g_pSkbPurposeNode;
/* s2_proto 0x559c88: new; the menu's font, for a string without its own */
static C2DFont* g_pSkbDefaultFont;
/* s2_proto 0x558b10: new; nothing changes it */
static bool g_bJapWideDefault = true;
/* s2_proto 0x558b14: new; below 0: the legend stands still */
static f32 g_fLegendSlideCurSec = -1.0f;

/* s2_proto 0x5dfbd0: new; the backgrounds made of pieces */
static CBmpWithNode g_bmpPieces[SKB_NUM_BACKGROUNDS][SKB_MAX_BG_PIECES];
/* s2_proto 0x5e1750: new; the command's Purpose */
static char g_szSkbTitle[64];
/* s2_proto 0x5e1790: new; zero or empty at the start */
static char g_szSkbMsgPlayerTitle[128];
/* s2_proto 0x5e1810: new; zero or empty at the start */
static char g_szSkbAction2Title[128];
/* s2_proto 0x5e1890: new; the variable for the message player's name */
static char g_szSkbUiVar2[32];
/* s2_proto 0x5e18c0: new; the lights: shown is on */
static CBmpWithNode g_bmpSkbCapsLock;
/* s2_proto 0x5e1980: new; zero or empty at the start */
CBmpWithNode g_bmpSkbCursor;
/* s2_proto 0x5e1a40: new; zero or empty at the start */
CBmpWithNode g_bmpSkbHighlight;
/* s2_proto 0x5e1b00: new; the key legend beside the keyboard */
static CBmpWithNode g_bmpLegend;
/* s2_proto 0x5e1bc0: new; zero or empty at the start */
static CBmpWithNode g_bmpSkbLegendOn;
/* s2_proto 0x5e1c80: new; zero or empty at the start */
static CBmpWithNode g_bmpSkbShiftOn;
/* s2_proto 0x5e1d40: new; zero or empty at the start */
static CBmpWithNode g_bmpSkbBackground;
/* s2_proto 0x5e1e00: new; zero or empty at the start */
static CBmpWithNode g_bmpSkbShiftBackground;
/* s2_proto 0x5e1eb0: new; Legend Pos / Size */
static CSkbRect g_rectLegend;
/* s2_proto 0x5e1ed0: new; what the text is for */
static CRenderableString g_strSkbPurpose;
/* s2_proto 0x5e1fa0: new; zero or empty at the start */
static CSaferStr g_strLegendTxtr;
/* s2_proto 0x5e1fc0: new; zero or empty at the start */
static CSaferStr g_strSkbEnterSound;
/* s2_proto 0x5e1fe0: new; zero or empty at the start */
static CSaferStr g_strSkbKeyPressSound;
/* s2_proto 0x5e2000: new; zero or empty at the start */
static CSaferStr g_strSkbNavigationSound;
/* s2_proto 0x5e2020: new; zero or empty at the start */
static CSaferStr g_strSkbNegativeSound;
/* s2_proto 0x5e2040: new; zero or empty at the start */
static CSaferStr g_strSkbScaleDownSound;
/* s2_proto 0x5e2060: new; zero or empty at the start */
static CSaferStr g_strSkbScaleUpSound;
/* s2_proto 0x5e2080: new; the variable the text goes to */
static CSaferStr g_strSkbUiVar;
/* s2_proto 0x5e20a0: new; zero or empty at the start */
static CSaferStr g_strUsbKbdOnIcon;

/* port: no symbol - the ELF inlines the NULL test and the virtual PlaySound(1, 0, 255) */
static void PlaySkbSnd(CSnd *sound)
{
	if (sound != NULL)
		sound->PlaySound(true, (CSndInstance*)NULL, 255);
}

/* port: no symbol - in place in the ELF: L1, from the frame it goes down until it is let go */
static bool IsSkbL1Down(const CPad &pad)
{
	KEY_STATE state = pad.m_state[(int)PAD_BUTTON::PAD_TRIGGER_L1];
	return state == KEY_FALLING || state == KEY_DOWN;
}

/* port: no symbol - the element-i int read ReadIntPair and ReadSkbStringProps inline */
static int RdrElementInt(_zrdr *array, u32 i)
{
	_zrdr* element = array != NULL ? array->Get(i) : NULL;
	return element != NULL ? element->GetInt() : 0;
}

/* s2_proto 0x415cc0: new; CSkbKeyProps::ShowNode */
void CSkbKeyProps::ShowNode(bool show)
{
	if (m_node != NULL)
		m_node->SetActive(show);
}

/* s2_proto 0x415d00: new; CSkbKeyProps::SetButtonSpec: a later ButtonSpec replaces the first, none removes it */
void CSkbKeyProps::SetButtonSpec(_zrdr *spec)
{
	if (m_spec != NULL)
		delete m_spec;

	m_spec = spec != NULL ? new CButtonSpec(spec) : NULL;
}

/* s2_proto 0x415d80: new; CSkbKeyProps::PrepForDisplay: the key's button below the keyboard's node */
void CSkbKeyProps::PrepForDisplay(zdb::CTextureRelocMgr *reloc, C2DFont *font, zdb::CNode *parent)
{
	if (m_spec == NULL)
		return;

	m_button = static_cast<C2DButton*>(m_spec->CreateDisplayObj(font, reloc));
	m_node = Add2dNode(m_button, reloc, parent);
	m_node->SetPosition((f32)(int)m_x, (f32)(int)m_y, 0.0f);
}

/* s2_proto 0x415e10: new; CSkbKeyProps::InvalidateDisplay */
void CSkbKeyProps::InvalidateDisplay()
{
	m_node = NULL;

	if (m_button != NULL)
		delete m_button;

	m_button = NULL;
}

/* s2_proto 0x415e60: new; HideSkbBitmaps: the keyboard starts to close: only its background stays, which scales down */
void HideSkbBitmaps()
{
	g_fSkbScalingTime = 0.0f;
	g_eSkbScalingState = SKB_SCALE_DOWN;
	g_bmpSkbCapsLock.Show(false);
	g_bmpSkbShiftOn.Show(false);
	g_bmpSkbLegendOn.Show(false);
	g_bmpSkbCursor.Show(false);
	g_bmpSkbHighlight.Show(false);
	g_bmpLegend.Show(false);
	g_pSkbPurposeNode->SetActive(false);
}

/* s2_proto 0x415f50: new; UpdateSkbBackground: the background for what a key types now. A keyboard with jamo does not ask Caps Lock */
void UpdateSkbBackground(const CPad &pad, CSoftKeyboard *skb, bool jamo)
{
	bool upper = jamo ? IsSkbShifted(pad) : IsSkbUpperCase(pad);
	int background = SKB_BG_LOWER;

	if (g_eSkbMode == SKB_MODE_MSGPLAYER && upper && (int)skb->m_bgPieces[SKB_BG_TWO_EDITS_UPPER].size() > 0)
		background = SKB_BG_TWO_EDITS_UPPER;
	else if (g_eSkbMode == SKB_MODE_MSGPLAYER && (int)skb->m_bgPieces[SKB_BG_TWO_EDITS_LOWER].size() > 0)
		background = SKB_BG_TWO_EDITS_LOWER;
	else if (upper && (*skb->m_shiftBackground.c_str() != '\0' || (int)skb->m_bgPieces[SKB_BG_UPPER].size() > 0))
		background = SKB_BG_UPPER;

	g_bmpSkbBackground.Show(background == SKB_BG_LOWER);
	g_bmpSkbShiftBackground.Show(background == SKB_BG_UPPER);
	int count = (int)skb->m_bgPieces[background].size();

	for (int i = 0; i < SKB_NUM_BACKGROUNDS; i++)
	{
		for (int j = 0; j < SKB_MAX_BG_PIECES; j++)
			g_bmpPieces[i][j].Show(i == background && j < count);
	}
}

/* s2_proto 0x416200: new; UpdateShift: after each key: Shift toggles its light, any other key puts it out */
void UpdateShift(bool shift)
{
	if (shift)
		g_bmpSkbShiftOn.m_node->SetActive(!g_bmpSkbShiftOn.m_node->m_active);
	else
		g_bmpSkbShiftOn.Show(false);
}

/* s2_proto 0x416270: new; ToggleMsgPlayerMode: to typing a message for a player (his name first), and back. True: now it is on */
bool ToggleMsgPlayerMode(CSoftKeyboard *skb)
{
	bool on = g_eSkbMode != SKB_MODE_MSGPLAYER;
	f32 up = on ? skb->m_twoEditsGrowUp : 0.0f;
	g_eSkbMode = on ? SKB_MODE_MSGPLAYER : SKB_MODE_NORMAL;
	const SkbStringProps &props = skb->m_stringProps[SKB_STRING_PURPOSE];
	g_pSkbPurposeNode->SetPosition((f32)props.m_pos.Get1st(), up + (f32)props.m_pos.Get2nd(), 0.0f);
	g_strSkbPurpose.SetString(on ? g_szSkbMsgPlayerTitle : g_szSkbTitle, true);
	return on;
}

/* s2_proto 0x416310: new; ToggleCapsLock */
void ToggleCapsLock()
{
	g_bmpSkbCapsLock.m_node->SetActive(!g_bmpSkbCapsLock.m_node->m_active);
}

/* s2_proto 0x416340: new; ToggleAction2Mode: to the text for the second action (StoreText raises ON_SKB_APPLY2), and back */
void ToggleAction2Mode(CSoftKeyboard *skb)
{
	const char* title;

	if (g_eSkbMode == SKB_MODE_ACTION2)
	{
		g_eSkbMode = SKB_MODE_NORMAL;
		title = g_szSkbTitle;
	}
	else
	{
		title = g_szSkbAction2Title;
		g_eSkbMode = SKB_MODE_ACTION2;
	}

	g_strSkbPurpose.SetString(title, true);
	const SkbStringProps &props = skb->m_stringProps[SKB_STRING_PURPOSE];
	g_pSkbPurposeNode->SetPosition((f32)props.m_pos.Get1st(), (f32)props.m_pos.Get2nd(), 0.0f);
}

/* port: no symbol - the repeat count after t seconds, inline twice (as in SOCOM 1's Tick) */
static int SkbRepeats(float t)
{
	float held = t - g_fSkbRepeatDelay;
	bool repeating = !(held <= 0.0f);
	float ramp = repeating ? held : 0.0f;
	bool ramped = !(ramp < g_fSkbRepeatAccelTime);

	if (ramped)
		ramp = g_fSkbRepeatAccelTime;

	float frac = ramp / g_fSkbRepeatAccelTime;

	if (ramped)
		frac = 1.0f;

	float after = held - g_fSkbRepeatAccelTime;

	if (after < 0.0f)
		after = 0.0f;

	float count = ramp * (g_fSkbRepeatSpeedStart + 0.5f * (g_fSkbRepeatSpeedEnd - g_fSkbRepeatSpeedStart) * frac)
		+ g_fSkbRepeatSpeedEnd * after;
	return repeating ? (int)count + 1 : 0;
}

/* s2_proto 0x4163d0: new; TickSkbDisplay: the legend slides, the cursor flashes (half of each second), and how often the held direction repeats in this frame (after RepeatDelay, from RepeatSpeedStart to RepeatSpeedEnd a second over RepeatAccelTime) */
int TickSkbDisplay(float dT, CSoftKeyboard *skb)
{
	if (!(g_fLegendSlideCurSec < 0.0f))
	{
		g_fLegendSlideCurSec += dT;
		bool entering = g_bmpSkbLegendOn.IsShown();
		float frac = g_fLegendSlideCurSec / (entering ? g_fLegendEnterSec : g_fLegendExitSec);

		if (!(frac <= 1.0f))
		{
			frac = 1.0f;
			g_fLegendSlideCurSec = -1.0f;

			if (!entering)
				g_bmpLegend.Show(false);
		}

		if (entering)
			frac = 1.0f - frac;

		g_bmpLegend.m_node->SetPosition((f32)(int)skb->m_skbWidth - frac * (f32)(int)g_rectLegend.m_width, 0.0f, 0.0f);
	}

	if (g_eSkbScalingState != SKB_SCALE_NONE)
		return 0;

	g_fSkbCursorFlashTime += dT;

	if (!(g_fSkbCursorFlashTime <= 1.0f))
		g_fSkbCursorFlashTime -= 1.0f;

	g_bmpSkbCursor.Show(g_fSkbCursorFlashTime < 0.5f);

	if (g_eSkbRepeatDir == SKB_NAV_NONE)
		return 0;

	int before = SkbRepeats(g_fSkbRepeatTime);
	g_fSkbRepeatTime += dT;
	return SkbRepeats(g_fSkbRepeatTime) - before;
}

/* s2_proto 0x416910: new; ReadSkbStick: the pad and the stick: a direction or a button that has just gone down (SKB_NAV_..), 0 none; it is repeated (GetSkbRepeatDir) until something is let go; SOCOM 1 repeated the directions only */
/* s2_proto 0x52ff78: new; the stick's direction (UiGetDirStickMoved), the button, the answer; 0x52ff7a: the first answer */
u8 ReadSkbStick(const CPad &pad)
{
	static const u8 c_arrDirs[4][3] =
	{
		{ 1, (u8)PAD_BUTTON::PAD_LEFT, SKB_NAV_LEFT },
		{ 2, (u8)PAD_BUTTON::PAD_RIGHT, SKB_NAV_RIGHT },
		{ 3, (u8)PAD_BUTTON::PAD_UP, SKB_NAV_UP },
		{ 4, (u8)PAD_BUTTON::PAD_DOWN, SKB_NAV_DOWN }
	};
	const KEY_STATE* state = pad.m_state;
	u8 dir = UiGetDirStickMoved();
	u8 nav = SKB_NAV_NONE;

	for (int i = 0; i < 4; i++)
	{
		if (state[c_arrDirs[i][1]] == KEY_FALLING || dir == c_arrDirs[i][0])
		{
			nav = c_arrDirs[i][2];
			break;
		}
	}

	if (nav == SKB_NAV_NONE)
	{
		if (state[(int)PAD_BUTTON::PAD_CROSS] == KEY_FALLING)
			nav = SKB_NAV_PRESS;
		else if (state[(int)PAD_BUTTON::PAD_TRIGGER_L2] == KEY_FALLING)
			nav = SKB_NAV_INSERT_LEFT;
		else if (state[(int)PAD_BUTTON::PAD_TRIGGER_R2] == KEY_FALLING)
			nav = SKB_NAV_INSERT_RIGHT;
	}

	if (nav != SKB_NAV_NONE)
	{
		g_eSkbRepeatDir = nav;
		g_fSkbRepeatTime = 0.0f;
	}
	else if (dir == 5 || state[(int)PAD_BUTTON::PAD_LEFT] == KEY_RISING || state[(int)PAD_BUTTON::PAD_RIGHT] == KEY_RISING
		|| state[(int)PAD_BUTTON::PAD_UP] == KEY_RISING || state[(int)PAD_BUTTON::PAD_DOWN] == KEY_RISING
		|| state[(int)PAD_BUTTON::PAD_CROSS] == KEY_RISING || state[(int)PAD_BUTTON::PAD_TRIGGER_L2] == KEY_RISING
		|| state[(int)PAD_BUTTON::PAD_TRIGGER_R2] == KEY_RISING)
	{
		g_eSkbRepeatDir = SKB_NAV_NONE;
	}

	return nav;
}

/* s2_proto 0x416ab0: new; MoveSkbCursor */
void MoveSkbCursor(float x, float y)
{
	g_bmpSkbCursor.m_node->SetPosition(x, y, 0.0f);
}

/* s2_proto 0x416ad0: new; SetSkbBackgroundTextures: the shared bitmaps show this keyboard's backgrounds; `pieces`: four lists, one for each of its lists of pieces */
void SetSkbBackgroundTextures(zdb::CTexHandle *background, zdb::CTexHandle *shift_background, std::vector<zdb::CTexHandle*> *pieces, CSoftKeyboard *skb)
{
	g_bmpSkbBackground.SetTexHandle(background);
	g_bmpSkbShiftBackground.SetTexHandle(shift_background);

	for (int i = 0; i < SKB_NUM_BACKGROUNDS; i++)
	{
		for (u32 j = 0; j < SKB_MAX_BG_PIECES; j++)
		{
			zdb::CTexHandle* handle = j < pieces[i].size() ? pieces[i][j] : NULL;
			g_bmpPieces[i][j].SetTexHandle(handle);
			zdb::CTexture* texture = handle != NULL ? handle->m_texture : NULL;

			if (texture == NULL)
				continue;

			const CSkbRect &source = skb->m_bgPieces[i][j].m_source;
			f32 width = (f32)texture->m_width;
			f32 height = (f32)texture->m_height;
			g_bmpPieces[i][j].SetUV((f32)(int)source.m_x / width, (f32)(int)source.m_y / height,
				(f32)(source.m_x + source.m_width) / width, (f32)(source.m_y + source.m_height) / height);
		}
	}
}

/* s2_proto 0x416c80: new; ResetCursorFlash: the cursor shows at once */
void ResetCursorFlash()
{
	g_fSkbCursorFlashTime = 0.0f;
}

/* 0x416c90 (s2), its mark is at the fence in zui_skb.cpp: the first two elements of a tag as ints (0 when absent) */
CIntPair ReadIntPair(_zrdr *rdr, const char *name)
{
	_zrdr* tag = zrdr_findtag(rdr, name);
	CIntPair pair;
	pair.m_first = RdrElementInt(tag, 0);
	pair.m_second = RdrElementInt(tag, 1);
	return pair;
}

/* s2_proto 0x416dd0: new; SetupUserString: a typed text's font (the default one without a FONT), colour, scale and place, `down` below POSITION; hidden */
void SetupUserString(float down, CRenderableString *string, zdb::CNode *node, CSoftKeyboard *skb, u8 which, C2DFont *font)
{
	const SkbStringProps &props = skb->m_stringProps[which];
	string->SetFont(props.m_font.empty() ? g_pSkbDefaultFont : font);
	string->m_color.x = (f32)(int)props.m_red;
	string->m_color.y = (f32)(int)props.m_green;
	string->m_color.z = (f32)(int)props.m_blue;
	string->m_scale = props.m_scale;
	node->SetPosition((f32)props.m_pos.Get1st(), down + (f32)props.m_pos.Get2nd(), 0.0f);
	node->SetActive(false);
}

/* s2_proto 0x416ed0: new; SetupSkbDisplay: the shared bitmaps for a keyboard that is being shown; it starts to scale up. Keys the USB keyboard typed before are dropped (two reads, as in SOCOM 1's release) */
/* s2_proto 0x50cb50: new; the lights: the number of their rectangle and the bitmap */
void SetupSkbDisplay(CSoftKeyboard *skb, C2DFont *font)
{
	g_eSkbMode = SKB_MODE_NORMAL;
	KeyInput in;
	GetKeyReadThisFrame(&in);
	GetKeyReadThisFrame(&in);
	g_pAllSkbsRoot->SetPosition((f32)skb->m_skbPos.Get1st(), (f32)skb->m_skbPos.Get2nd(), 0.0f);
	g_bmpSkbHighlight.Show(false);
	g_bmpLegend.m_node->SetPosition((f32)(int)skb->m_skbWidth - (f32)(int)g_rectLegend.m_width, 0.0f, 0.0f);
	g_bmpSkbBackground.Show(true);
	g_bmpSkbShiftBackground.Show(false);
	int count = (int)skb->m_bgPieces[SKB_BG_LOWER].size();

	for (int i = 0; i < SKB_NUM_BACKGROUNDS; i++)
	{
		for (int j = 0; j < SKB_MAX_BG_PIECES; j++)
			g_bmpPieces[i][j].Show(i == SKB_BG_LOWER && j < count);
	}

	/* SetupUserString in place, for the purpose */
	SetupUserString(0.0f, &g_strSkbPurpose, g_pSkbPurposeNode, skb, SKB_STRING_PURPOSE, font);
	g_bmpSkbCursor.C2DBitmap::Load(0.0f, 0.0f, (f32)skb->m_cursorSize.Get1st(), (f32)skb->m_cursorSize.Get2nd(),
		g_bmpSkbCursor.TexHandle());
	g_bmpSkbCursor.Show(false);
	g_fSkbScalingTime = 0.0f;
	g_eSkbScalingState = SKB_SCALE_UP;

	struct Light
	{
		u8 m_rect;
		CBmpWithNode* m_bmp;
	};
	const Light lights[3] =
	{
		{ SKB_RECT_CAPSLOCK, &g_bmpSkbCapsLock },
		{ SKB_RECT_SHIFT, &g_bmpSkbShiftOn },
		{ SKB_RECT_LEGEND, &g_bmpSkbLegendOn }
	};

	for (u32 i = 0; i < 3; i++)
	{
		const CSkbRect &rect = skb->m_stateRects[lights[i].m_rect];
		CBmpWithNode* bmp = lights[i].m_bmp;
		bmp->C2DBitmap::Load(0.0f, 0.0f, (f32)(int)rect.m_width, (f32)(int)rect.m_height, bmp->TexHandle());
		bmp->m_node->SetPosition((f32)(int)rect.m_x, (f32)(int)rect.m_y, 0.0f);
		bmp->Show(false);
	}
}

/* s2_proto 0x417250: new; BuildSkbsDisplay: a menu is loaded: the shared nodes below its foreplane, hidden, and the sounds. `add_strings` adds the typed texts' nodes between the backgrounds and the purpose */
/* s2_proto 0x50cb40: new; the lights' bitmaps: Caps Lock, Shift, Legend */
void BuildSkbsDisplay(zdb::CNode *parent, zdb::CTextureRelocMgr *reloc, C2DFont *font, void (*add_strings)(zdb::CNode *, zdb::CTextureRelocMgr *))
{
	LoadSkbSounds();
	g_pAllSkbsRoot = zdb::CNode::Create("AllSkbsRoot");
	parent->AddChild(g_pAllSkbsRoot);
	g_pAllSkbsRoot->SetActive(false);

	g_bmpLegend.SetNode(LoadSkbBitmap(&g_bmpLegend, g_pAllSkbsRoot, g_rectLegend.m_width, g_rectLegend.m_height, g_strLegendTxtr.c_str(), reloc));
	g_bmpLegend.Show(false);
	g_bmpSkbHighlight.SetNode(LoadSkbBitmap(&g_bmpSkbHighlight, g_pAllSkbsRoot, 0, 0, "SkbHighlight.tif", reloc));
	g_bmpSkbBackground.SetNode(LoadSkbBitmap(&g_bmpSkbBackground, g_pAllSkbsRoot, 0, 0, NULL, reloc));
	g_bmpSkbShiftBackground.SetNode(LoadSkbBitmap(&g_bmpSkbShiftBackground, g_pAllSkbsRoot, 0, 0, NULL, reloc));

	for (int i = 0; i < SKB_NUM_BACKGROUNDS; i++)
	{
		for (int j = 0; j < SKB_MAX_BG_PIECES; j++)
			g_bmpPieces[i][j].SetNode(LoadSkbBitmap(&g_bmpPieces[i][j], g_pAllSkbsRoot, 0, 0, NULL, reloc));
	}

	g_pSkbDefaultFont = font;
	add_strings(g_pAllSkbsRoot, reloc);
	g_pSkbPurposeNode = Add2dNode(&g_strSkbPurpose, reloc, g_pAllSkbsRoot);

	/* the cursor: an untextured white box */
	g_bmpSkbCursor.SetHasTexture(false);
	g_bmpSkbCursor.SetColor(255.0f, 255.0f, 255.0f);
	g_bmpSkbCursor.m_node = Add2dNode(&g_bmpSkbCursor, reloc, g_pAllSkbsRoot); /* stored directly, not through SetNode */
	g_bmpSkbCursor.Show(false);

	CBmpWithNode* const lights[3] = { &g_bmpSkbCapsLock, &g_bmpSkbShiftOn, &g_bmpSkbLegendOn };

	for (u32 i = 0; i < 3; i++)
		lights[i]->SetNode(LoadSkbBitmap(lights[i], g_pAllSkbsRoot, 0, 0, "SkbHighlight.tif", reloc));
}

/* s2_proto 0x4176a0: new; LoadSkbBitmap: a bitmap with its texture (none: NULL) and its new node */
zdb::CNode * LoadSkbBitmap(C2DBitmap *bitmap, zdb::CNode *parent, int width, int height, const char *texture, zdb::CTextureRelocMgr *reloc)
{
	bitmap->C2DBitmap::Load(0.0f, 0.0f, (f32)width, (f32)height, PrepTexture(texture, reloc));
	return Add2dNode(bitmap, reloc, parent);
}

/* s2_proto 0x417730: new; PlaySkbSound */
/* s2_proto 0x52ffd0: new; its jump table */
void PlaySkbSound(u8 sound)
{
	switch (sound)
	{
	case SKB_SOUND_SCALE_UP:
		PlaySkbSnd(g_pSkbScaleUpSound);
		break;
	case SKB_SOUND_SCALE_DOWN:
		PlaySkbSnd(g_pSkbScaleDownSound);
		break;
	case SKB_SOUND_NAVIGATION:
		PlaySkbSnd(g_pSkbNavigationSound);
		break;
	case SKB_SOUND_KEY_PRESS:
		PlaySkbSnd(g_pSkbKeyPressSound);
		break;
	case SKB_SOUND_ENTER:
		PlaySkbSnd(g_pSkbEnterSound);
		break;
	case SKB_SOUND_NEGATIVE:
		PlaySkbSnd(g_pSkbNegativeSound);
		break;
	}
}

/* port: no symbol - the parser's string into a buffer of the record; one that does not fit counts as none */
static void CopySkbArgument(char *buffer, u32 size, const char *string)
{
	if (string != NULL && strlen(string) < size)
		strcpy(buffer, string);
	else
		buffer[0] = '\0';
}

/* s2_proto 0x417890: new; zAnimLoadUIGetTextInput: GetTextInput's parser (UICommandTable). Nothing calls it, as SendChatText's: the archives hold finished records */
C2DAnimCmdHdr * zAnimLoadUIGetTextInput(const char *type, _zrdr *reader)
{
	_zui_cmd_get_text_input* cmd = static_cast<_zui_cmd_get_text_input*>(_calloc(1, sizeof(_zui_cmd_get_text_input), "zui_skb_srv.cpp", 1096));
	cmd->hdr.header.timeless = 1;
	cmd->hdr.header.data_size = sizeof(_zui_cmd_get_text_input);
	cmd->hdr.node_ref_index = 0;
	cmd->hdr.m_command_type = GetUICommandType(type);
	const char* name = zrdr_findstring(reader, "UiVar");

	if (name != NULL && *name != '\0')
	{
		cmd->hdr.m_argument_index = ZAnim.m_CurAnim->AddName(name);
		cmd->hdr.m_text_number = 0;
	}

	s32 value = 0;
	zrdr_findint(reader, "MaxBytes", &value, 1);
	cmd->max_bytes = value;
	value = 0;
	zrdr_findint(reader, "MaxChars", &value, 1);
	cmd->max_chars = value;
	value = 0;
	zrdr_findint(reader, "MaxBytes2", &value, 1);
	cmd->max_bytes2 = value;
	value = 0;
	zrdr_findint(reader, "MaxChars2", &value, 1);
	cmd->max_chars2 = value;
	CopySkbArgument(cmd->purpose, sizeof(cmd->purpose), zrdr_findstring(reader, "Purpose"));
	name = zrdr_findstring(reader, "MsgPlayerTitle");
	cmd->msgplayer_title = name != NULL ? ZAnim.m_CurAnim->AddName(name) : -1;
	name = zrdr_findstring(reader, "Action2Title");
	cmd->action2_title = name != NULL ? ZAnim.m_CurAnim->AddName(name) : -1;
	CopySkbArgument(cmd->skb_name, sizeof(cmd->skb_name), zrdr_findstring(reader, "SkbName"));
	CopySkbArgument(cmd->uivar2, sizeof(cmd->uivar2), zrdr_findstring(reader, "UiVar2"));
	cmd->no_dquote = zrdr_flat_findtag_startidx(reader, "NoDQuote", 0) != NULL;
	return &cmd->hdr;
}

/* s2_proto 0x417b50: new; ToggleSkbBitmapPair: two bitmaps of which one shows change places; `changed` hears whether the second one shows now */
void ToggleSkbBitmapPair(CBmpWithNode &first, CBmpWithNode &second, void (*changed)(bool))
{
	if (first.m_node == NULL || second.m_node == NULL)
		return;

	first.m_node->SetActive(!first.m_node->m_active);
	second.m_node->SetActive(!second.m_node->m_active);
	changed(second.IsShown());
	PlaySkbSnd(g_pSkbKeyPressSound);
}

/* s2_proto 0x417c30: new; ToggleSkbLegend: the legend slides out beside the keyboard, or back */
void ToggleSkbLegend()
{
	g_bmpSkbLegendOn.Show(!g_bmpSkbLegendOn.IsShown());

	if (g_bmpSkbLegendOn.IsShown())
		g_bmpLegend.Show(true);

	g_fLegendSlideCurSec = 0.0f;
	PlaySkbSnd(g_pSkbKeyPressSound);
}

/* s2_proto 0x417d10: new; LoadSoftKeyboardProps: what a SoftKeyboards entry says about the keyboard, but for its keys (CreateSoftKeyboard) */
/* s2_proto 0x50cb30: new; the four lists' tags */
void LoadSoftKeyboardProps(CSoftKeyboard *skb, _zrdr *rdr)
{
	skb->m_name = zrdr_findstring(rdr, "Name");
	skb->m_background = zrdr_findstring(rdr, "Background");
	skb->m_shiftBackground = zrdr_findstring(rdr, "ShiftBackground");

	const char* const lists[SKB_NUM_BACKGROUNDS] = { "BackgroundPieces", "ShiftBgPieces", "TwoEditsBgPieces", "TwoEditsShiftBgPieces" };

	for (u32 i = 0; i < SKB_NUM_BACKGROUNDS; i++)
	{
		_zrdr* list = zrdr_flat_findtag_startidx(rdr, lists[i], 0);

		for (int j = 0; j < zrdrNodeCount(list); j++)
		{
			skb->m_bgPieces[i].resize(skb->m_bgPieces[i].size() + 1);
			SkbBgPiece &piece = skb->m_bgPieces[i].back();
			_zrdr* source = zrdr_flat_findtag_startidx(list->Get((u32)j), "Source", 0);
			piece.m_texture = zrdr_findstring(source, "Texture");
			piece.m_source = MakeSkbRect(ReadIntPair(source, "Pos"), ReadIntPair(source, "Size"));
			_zrdr* display = zrdr_flat_findtag_startidx(list->Get((u32)j), "Display", 0);
			piece.m_display = MakeSkbRect(ReadIntPair(display, "Pos"), ReadIntPair(display, "Size"));
		}
	}

	f32 real = 0.0f;
	zrdr_findreal(rdr, "TwoEditsGrowUp", &real, 1);
	skb->m_twoEditsGrowUp = -real;
	skb->m_startGridPos = ReadIntPair(rdr, "StartGridPos");
	skb->m_skbPos = ReadIntPair(rdr, "SkbPos");

	s32 value = 0;
	zrdr_findint(rdr, "SkbHeight", &value, 1);
	skb->m_skbHeight = value;
	value = zVid.renderWidth; /* 0x5c8104 (s2): was 640 */
	zrdr_findint(rdr, "SkbWidth", &value, 1);
	skb->m_skbWidth = value;
	value = 0;
	zrdr_findint(rdr, "UserStringWidth", &value, 1);
	skb->m_userStringWidth = value;
	ReadSkbStringProps(skb, SKB_STRING_USER, rdr, "UserStringProps");
	real = 0.0f;
	zrdr_findreal(rdr, "UserStringLineHeight", &real, 1);
	skb->m_userStringLineHeight = real;
	value = 0;
	zrdr_findint(rdr, "CursorY", &value, 1);
	skb->m_cursorY = value;
	value = 0;
	zrdr_findint(rdr, "CursorY2nd", &value, 1);
	skb->m_cursorY2nd = value;
	skb->m_cursorSize = ReadIntPair(rdr, "CursorSize");
	ReadSkbStringProps(skb, SKB_STRING_PURPOSE, rdr, "PurposeStringProps");
	ReadSkbStringProps(skb, SKB_STRING_MSGPLAYER, rdr, "MsgPlayerStringProps");

	SetSkbStateRect(skb, SKB_RECT_CAPSLOCK, ReadSkbRect(FindSkbTag(rdr, "CapsLockOn")));
	SetSkbStateRect(skb, SKB_RECT_SHIFT, ReadSkbRect(FindSkbTag(rdr, "ShiftOn")));
	SetSkbStateRect(skb, SKB_RECT_LEGEND, ReadSkbRect(FindSkbTag(rdr, "LegendOn")));
	SetSkbStateRect(skb, SKB_RECT_USBKBD, ReadSkbRect(FindSkbTag(rdr, "UsbKbdOn")));
	SetSkbStateRect(skb, SKB_RECT_USBKBD_MODE, ReadSkbRect(FindSkbTag(rdr, "UsbKbdMode")));

	real = 0.25f;
	zrdr_findreal(rdr, "ScaleUpSec", &real, 1);
	skb->m_scaleUpSec = real;
	real = 0.25f;
	zrdr_findreal(rdr, "ScaleDownSec", &real, 1);
	skb->m_scaleDownSec = real;

	_zrdr* targets = zrdr_flat_findtag_startidx(rdr, "SwitchTargets", 0);

	for (int j = 0; j < zrdrNodeCount(targets); j++)
	{
		_zrdr* target = targets->Get((u32)j);
		CSaferStr name;
		name = target->type == ZRDR_STRING ? target->string : NULL;
		skb->m_switchTargets.push_back(name);
	}
}

/* s2_proto 0x4184f0: new; SetSkbStateRect */
void SetSkbStateRect(CSoftKeyboard *skb, u8 which, const CSkbRect &rect)
{
	skb->m_stateRects[which] = rect;
}

/* s2_proto 0x418520: new; ReadSkbRect */
CSkbRect ReadSkbRect(_zrdr *tag)
{
	CIntPair pos = ReadIntPair(tag, "Pos");
	CIntPair size = ReadIntPair(tag, "Size");
	return MakeSkbRect(pos, size);
}

/* s2_proto 0x418590: new; FindSkbTag: of the entry itself only, no search in its sub-arrays */
_zrdr * FindSkbTag(_zrdr *rdr, const char *tag)
{
	return zrdr_flat_findtag_startidx(rdr, tag, 0);
}

/* s2_proto 0x4185a0: new; MakeSkbRect */
CSkbRect MakeSkbRect(const CIntPair &pos, const CIntPair &size)
{
	CSkbRect rect;
	rect.m_x = pos.m_first;
	rect.m_y = pos.m_second;
	rect.m_width = size.m_first;
	rect.m_height = size.m_second;
	return rect;
}

/* s2_proto 0x4185d0: new; IsSkbUpperCase: an odd number of L1 (held), Shift and Caps Lock */
bool IsSkbUpperCase(const CPad &pad)
{
	return IsSkbShifted(pad) != g_bmpSkbCapsLock.IsShown();
}

/* s2_proto 0x418660: new; FitsTextLimits: a text against the command's limits, `second` the message player's name; bytes, then characters */
bool FitsTextLimits(const std::string &text, bool second)
{
	s32 limit = second ? g_iSkbMaxBytes2 : g_iSkbMaxBytes;

	if (limit > 0 && text.size() > (u32)limit)
		return false;

	limit = second ? g_iSkbMaxChars2 : g_iSkbMaxChars;

	if (limit <= 0)
		return true;

	int count = 0;

	for (const char* p = text.c_str(); *p != '\0'; p += utf8_len(p))
		count++;

	return count <= limit;
}

/* s2_proto 0x418770: new; IsSkbShifted: L1 (held) or Shift, not both */
bool IsSkbShifted(const CPad &pad)
{
	return IsSkbL1Down(pad) != g_bmpSkbShiftOn.IsShown();
}

/* s2_proto 0x4187d0: new; IsSkbScaling */
bool IsSkbScaling()
{
	return g_eSkbScalingState != SKB_SCALE_NONE;
}

/* s2_proto 0x4187e0: new; AllowsDQuote */
bool AllowsDQuote()
{
	return !g_bSkbNoDQuote;
}

/* s2_proto 0x4187f0: new; IsAction2Mode */
bool IsAction2Mode()
{
	return g_eSkbMode == SKB_MODE_ACTION2;
}

/* s2_proto 0x418800: new; IsMsgPlayerMode */
bool IsMsgPlayerMode()
{
	return g_eSkbMode == SKB_MODE_MSGPLAYER;
}

/* s2_proto 0x418810: new; InvalidateSkbServer: the menu's nodes are going: forget them and the sounds (BuildSkbsDisplay makes them again) */
void InvalidateSkbServer()
{
	g_bmpSkbCursor.m_node = NULL;
	g_bmpSkbHighlight.m_node = NULL;
	g_bmpLegend.m_node = NULL;
	g_bmpSkbBackground.m_node = NULL;
	g_bmpSkbShiftBackground.m_node = NULL;

	for (int i = 0; i < SKB_NUM_BACKGROUNDS; i++)
	{
		for (int j = 0; j < SKB_MAX_BG_PIECES; j++)
			g_bmpPieces[i][j].SetNode(NULL);
	}

	g_bmpSkbCapsLock.m_node = NULL;
	g_bmpSkbShiftOn.m_node = NULL;
	g_bmpSkbLegendOn.m_node = NULL;
	g_pSkbEnterSound = NULL;
	g_pSkbKeyPressSound = NULL;
	g_pSkbNavigationSound = NULL;
	g_pSkbNegativeSound = NULL;
	g_pSkbScaleDownSound = NULL;
	g_pSkbScaleUpSound = NULL;
	g_pAllSkbsRoot = NULL;
	g_pSkbPurposeNode = NULL;
	g_strSkbPurpose.SetString(NULL, true);
}

/* s2_proto 0x418930: new; LoadCommonSoftKeyboardProps: CommonSoftKeyboardProps of UiParams.rdr (it stood in ZuiInit), and the rules for Korean input */
void LoadCommonSoftKeyboardProps(_zrdr *params)
{
	_zrdr* common = zrdr_findtag(params, "CommonSoftKeyboardProps");
	f32 value = 0.0f;
	zrdr_findreal(common, "RepeatDelay", &value, 1);
	g_fSkbRepeatDelay = value;
	value = 0.0f;
	zrdr_findreal(common, "RepeatSpeedStart", &value, 1);
	g_fSkbRepeatSpeedStart = value;
	value = 0.0f;
	zrdr_findreal(common, "RepeatAccelTime", &value, 1);
	g_fSkbRepeatAccelTime = value;
	value = 0.0f;
	zrdr_findreal(common, "RepeatSpeedEnd", &value, 1);
	g_fSkbRepeatSpeedEnd = value;
	g_strSkbScaleUpSound = zrdr_findstring(common, "ScaleUpSound");
	g_strSkbScaleDownSound = zrdr_findstring(common, "ScaleDownSound");
	g_strSkbKeyPressSound = zrdr_findstring(common, "KeyPressSound");
	g_strSkbEnterSound = zrdr_findstring(common, "KeyPressEnterSound");
	g_strSkbNavigationSound = zrdr_findstring(common, "NavigationSound");
	g_strSkbNegativeSound = zrdr_findstring(common, "NegativeSound");

	_zrdr* legend = zrdr_findtag(common, "Legend");
	g_strLegendTxtr = zrdr_findstring(legend, "Texture");
	g_rectLegend = ReadSkbRect(legend);
	value = 0.0f;
	zrdr_findreal(legend, "SlideInSec", &value, 1);
	g_fLegendEnterSec = value;
	value = 0.0f;
	zrdr_findreal(legend, "SlideOutSec", &value, 1);
	g_fLegendExitSec = value;
	g_strUsbKbdOnIcon = zrdr_findstring(common, "UsbKbdOnIcon");
	g_strSkbUiVar.reserve(768);
	LoadKoreanInputRules(params);

	value = 1.0f;
	zrdr_findreal(common, "BackgroundsOpacity", &value, 1);
	g_bmpSkbBackground.SetTrans(value * 128.0f);
	g_bmpSkbShiftBackground.SetTrans(value * 128.0f);

	for (int i = 0; i < SKB_NUM_BACKGROUNDS; i++)
	{
		for (int j = 0; j < SKB_MAX_BG_PIECES; j++)
			g_bmpPieces[i][j].SetTrans(value * 128.0f);
	}
}

/* s2_proto 0x418e40: new; PlaceHighlight: the highlight takes the key's place and size and the key's button lights */
/* s2_proto 0x50cb20: new; C2DButton::SetActive's member pointer constant (compiler-made) */
void PlaceHighlight(CSkbKeyProps *props)
{
	if (props == NULL)
		return;

	g_bmpSkbHighlight.C2DBitmap::Load(0.0f, 0.0f, (f32)(int)props->m_width, (f32)(int)props->m_height, g_bmpSkbHighlight.TexHandle());
	g_bmpSkbHighlight.m_node->SetPosition((f32)(int)props->m_x, (f32)(int)props->m_y, 0.0f);
	props->SetButtonState(&C2DButton::SetActive);
}

/* s2_proto 0x418ef0: new; ParseTextFromUserArgs: GetTextInput's record: the variables, limits and titles for the keyboard that is to show; returns its name ("" none) */
const char * ParseTextFromUserArgs(C2DAnimCmdHdr *cmd_hdr)
{
	const _zui_cmd_get_text_input* cmd = reinterpret_cast<const _zui_cmd_get_text_input*>(cmd_hdr);
#ifdef SOCOM_PORT
	/* a record of SOCOM 1's form is shorter; what follows is the next command. None comes today: the port loads no anims of SOCOM 1 */
	static _zui_cmd_get_text_input bare;

	if (cmd_hdr->header.data_size < sizeof(_zui_cmd_get_text_input))
	{
		bare.hdr.m_argument_index = cmd_hdr->m_argument_index;
		bare.msgplayer_title = -1;
		bare.action2_title = -1;
		cmd = &bare;
	}
#endif
	CZAnim* anim = ZAnim.m_CurAnim;
	const char* name = anim->GetName(cmd->hdr.m_argument_index);

	if (name != NULL && strcasecmp("$1", name) == 0)
		name = anim->m_arg_list->GetCharP(0);

	g_strSkbUiVar = name;
	strcpy(g_szSkbUiVar2, cmd->uivar2);
	g_iSkbMaxBytes = cmd->max_bytes;
	g_iSkbMaxChars = cmd->max_chars;
	g_iSkbMaxBytes2 = cmd->max_bytes2;
	g_iSkbMaxChars2 = cmd->max_chars2;
	strcpy(g_szSkbTitle, cmd->purpose);
	g_strSkbPurpose.SetString(cmd->purpose, true);

	const char* title = cmd->msgplayer_title >= 0 ? anim->GetName(cmd->msgplayer_title) : NULL;

	if (title == NULL)
		title = "";
	else if (strlen(title) >= sizeof(g_szSkbMsgPlayerTitle))
		title = "MsgPlayer title too long!";

	strcpy(g_szSkbMsgPlayerTitle, title);
	title = cmd->action2_title >= 0 ? anim->GetName(cmd->action2_title) : NULL;

	if (title == NULL)
		title = "";
	else if (strlen(title) >= sizeof(g_szSkbAction2Title))
		title = "Action2 title too long!";

	strcpy(g_szSkbAction2Title, title);
	g_bSkbNoDQuote = cmd->no_dquote;
	g_eSkbRepeatDir = SKB_NAV_NONE;
	g_fSkbRepeatTime = 0.0f;
	return cmd->skb_name;
}

/* s2_proto 0x4190d0: new; IsJapWideDefault: whether the wide forms of a Japanese keyboard are on at the start (always) */
bool IsJapWideDefault()
{
	return g_bJapWideDefault;
}

/* s2_proto 0x4190e0: new; GetTargetVarName: the UI variable the text goes to, `second` the message player's name */
const char * GetTargetVarName(bool second)
{
	return second ? g_szSkbUiVar2 : g_strSkbUiVar.c_str();
}

/* s2_proto 0x419120: new; GetUsbKbdOnIcon */
const char * GetUsbKbdOnIcon()
{
	return g_strUsbKbdOnIcon.c_str();
}

/* s2_proto 0x419150: new; GetSkbRepeatDir */
u8 GetSkbRepeatDir()
{
	return g_eSkbRepeatDir;
}

/* s2_proto 0x419160: new; CreateSkbNode: a keyboard's own node, hidden */
zdb::CNode * CreateSkbNode(const CSaferStr &name)
{
	zdb::CNode* node = zdb::CNode::Create(name.c_str());
	g_pAllSkbsRoot->AddChild(node);
	node->SetActive(false);
	return node;
}

/* s2_proto 0x4191d0: new; ScaleSkbBitmaps: the backgrounds between nothing in the screen's bottom left corner (scale 0) and their full size and place (1). A list with more than ten pieces is left as it is */
void ScaleSkbBitmaps(float scale, CSoftKeyboard *skb)
{
	f32 left = (f32)-skb->m_skbPos.Get1st();
	f32 bottom = 448.0f - (f32)skb->m_skbPos.Get2nd();
	f32 x = left + scale * (0.0f - left);
	f32 y = bottom + scale * (0.0f - bottom);
	g_bmpSkbBackground.m_node->SetPosition(x, y, 0.0f);
	g_bmpSkbShiftBackground.m_node->SetPosition(x, y, 0.0f);

	int width = (int)(scale * (f32)(int)skb->m_skbWidth);
	int height = (int)(scale * (f32)(int)skb->m_skbHeight);
	g_bmpSkbBackground.C2DBitmap::Load(0.0f, 0.0f, (f32)width, (f32)height, g_bmpSkbBackground.TexHandle());
	g_bmpSkbShiftBackground.C2DBitmap::Load(0.0f, 0.0f, (f32)width, (f32)height, g_bmpSkbShiftBackground.TexHandle());

	for (int i = 0; i < SKB_NUM_BACKGROUNDS; i++)
	{
		if ((int)skb->m_bgPieces[i].size() > SKB_MAX_BG_PIECES)
			continue;

		for (int j = 0; j < (int)skb->m_bgPieces[i].size(); j++)
		{
			const CSkbRect &display = skb->m_bgPieces[i][j].m_display;
			CBmpWithNode &bmp = g_bmpPieces[i][j];
			bmp.m_node->SetPosition(left + scale * ((f32)(int)display.m_x - left), bottom + scale * ((f32)(int)display.m_y - bottom), 0.0f);
			bmp.C2DBitmap::Load(0.0f, 0.0f, (f32)(int)(scale * (f32)(int)display.m_width), (f32)(int)(scale * (f32)(int)display.m_height), bmp.TexHandle());
		}
	}
}

/* s2_proto 0x419440: new; LoadSkbSounds */
void LoadSkbSounds()
{
	g_pSkbKeyPressSound = CSnd::GetSoundByName(g_strSkbKeyPressSound.c_str());
	g_pSkbNavigationSound = CSnd::GetSoundByName(g_strSkbNavigationSound.c_str());
	g_pSkbNegativeSound = CSnd::GetSoundByName(g_strSkbNegativeSound.c_str());
	g_pSkbScaleDownSound = CSnd::GetSoundByName(g_strSkbScaleDownSound.c_str());
	g_pSkbScaleUpSound = CSnd::GetSoundByName(g_strSkbScaleUpSound.c_str());
	g_pSkbEnterSound = CSnd::GetSoundByName(g_strSkbEnterSound.c_str());
}

/* s2_proto 0x419590: new; ReadSkbStringProps: SCALE / COLOR / FONT / POSITION of one of the keyboard's strings */
void ReadSkbStringProps(CSoftKeyboard *skb, u8 which, _zrdr *rdr, const char *tag)
{
	SkbStringProps &props = skb->m_stringProps[which];
	_zrdr* node = zrdr_findtag(rdr, tag);
	f32 scale = 1.0f;
	zrdr_findreal(node, "SCALE", &scale, 1);
	props.m_scale = scale;

	_zrdr* color = zrdr_findtag(node, "COLOR");
	props.m_red = RdrElementInt(color, 0);
	/* quirk kept, as in SOCOM 1: element 2 is drawn as green and element 1 as blue */
	props.m_green = RdrElementInt(color, 2);
	props.m_blue = RdrElementInt(color, 1);
	props.m_font = zrdr_findstring(node, "FONT");
	props.m_pos = ReadIntPair(node, "POSITION");
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x54f590: new; the static initialiser: the objects at the top */
/* s2_proto 0x41a170: new; CSkbBgPiece::CSkbBgPiece (SkbBgPiece here), made by the compiler */
/* s2_proto 0x41a240: new; DestroySkbBgPieces: g_bmpPieces' destruction, made by the compiler */
/* s2_proto 0x41a2a0: new; CSkbBgPieceRow::~CSkbBgPieceRow: a row of g_bmpPieces, made by the compiler */
/* s2_proto 0x41a300: new; CSkbBgPieceRow::CSkbBgPieceRow: likewise */
/* s2_proto 0x530390: new; the string "" */
/* s2_proto 0x52ff7a: new; the first answer of ReadSkbStick's table 0x52ff78 */
/* s2_proto 0x5dfbc0: new; the registration of g_bmpPieces's destructor (compiler-made) */
/* s2_proto 0x5e18b0: new; the registration of g_bmpSkbCapsLock's destructor (compiler-made) */
/* s2_proto 0x5e18cc: new; a part of g_bmpSkbCapsLock (+0xc) */
/* s2_proto 0x5e1940: new; a part of g_bmpSkbCapsLock (+0x80) */
/* s2_proto 0x5e1944: new; a part of g_bmpSkbCapsLock (+0x84) */
/* s2_proto 0x5e1960: new; a part of g_bmpSkbCapsLock (+0xa0) */
/* s2_proto 0x5e1970: new; the registration of g_bmpSkbCursor's destructor (compiler-made) */
/* s2_proto 0x5e198c: new; a part of g_bmpSkbCursor (+0xc) */
/* s2_proto 0x5e19f0: new; a part of g_bmpSkbCursor (+0x70) */
/* s2_proto 0x5e1a00: new; a part of g_bmpSkbCursor (+0x80) */
/* s2_proto 0x5e1a04: new; a part of g_bmpSkbCursor (+0x84) */
/* s2_proto 0x5e1a20: new; a part of g_bmpSkbCursor (+0xa0) */
/* s2_proto 0x5e1a30: new; the registration of g_bmpSkbHighlight's destructor (compiler-made) */
/* s2_proto 0x5e1a4c: new; a part of g_bmpSkbHighlight (+0xc) */
/* s2_proto 0x5e1ab0: new; a part of g_bmpSkbHighlight (+0x70) */
/* s2_proto 0x5e1ac0: new; a part of g_bmpSkbHighlight (+0x80) */
/* s2_proto 0x5e1ac4: new; a part of g_bmpSkbHighlight (+0x84) */
/* s2_proto 0x5e1ae0: new; a part of g_bmpSkbHighlight (+0xa0) */
/* s2_proto 0x5e1af0: new; the registration of g_bmpLegend's destructor (compiler-made) */
/* s2_proto 0x5e1b0c: new; a part of g_bmpLegend (+0xc) */
/* s2_proto 0x5e1b80: new; a part of g_bmpLegend (+0x80) */
/* s2_proto 0x5e1b84: new; a part of g_bmpLegend (+0x84) */
/* s2_proto 0x5e1ba0: new; a part of g_bmpLegend (+0xa0) */
/* s2_proto 0x5e1bb0: new; the registration of g_bmpSkbLegendOn's destructor (compiler-made) */
/* s2_proto 0x5e1bcc: new; a part of g_bmpSkbLegendOn (+0xc) */
/* s2_proto 0x5e1c40: new; a part of g_bmpSkbLegendOn (+0x80) */
/* s2_proto 0x5e1c44: new; a part of g_bmpSkbLegendOn (+0x84) */
/* s2_proto 0x5e1c60: new; a part of g_bmpSkbLegendOn (+0xa0) */
/* s2_proto 0x5e1c70: new; the registration of g_bmpSkbShiftOn's destructor (compiler-made) */
/* s2_proto 0x5e1c8c: new; a part of g_bmpSkbShiftOn (+0xc) */
/* s2_proto 0x5e1d00: new; a part of g_bmpSkbShiftOn (+0x80) */
/* s2_proto 0x5e1d04: new; a part of g_bmpSkbShiftOn (+0x84) */
/* s2_proto 0x5e1d20: new; a part of g_bmpSkbShiftOn (+0xa0) */
/* s2_proto 0x5e1d30: new; the registration of g_bmpSkbBackground's destructor (compiler-made) */
/* s2_proto 0x5e1d4c: new; a part of g_bmpSkbBackground (+0xc) */
/* s2_proto 0x5e1db0: new; a part of g_bmpSkbBackground (+0x70) */
/* s2_proto 0x5e1dc0: new; a part of g_bmpSkbBackground (+0x80) */
/* s2_proto 0x5e1dc4: new; a part of g_bmpSkbBackground (+0x84) */
/* s2_proto 0x5e1de0: new; a part of g_bmpSkbBackground (+0xa0) */
/* s2_proto 0x5e1df0: new; the registration of g_bmpSkbShiftBackground's destructor (compiler-made) */
/* s2_proto 0x5e1e0c: new; a part of g_bmpSkbShiftBackground (+0xc) */
/* s2_proto 0x5e1e70: new; a part of g_bmpSkbShiftBackground (+0x70) */
/* s2_proto 0x5e1e80: new; a part of g_bmpSkbShiftBackground (+0x80) */
/* s2_proto 0x5e1e84: new; a part of g_bmpSkbShiftBackground (+0x84) */
/* s2_proto 0x5e1ea0: new; the registration of g_rectLegend's destructor (compiler-made) */
/* s2_proto 0x5e1eb4: new; a part of g_rectLegend (+0x4) */
/* s2_proto 0x5e1eb8: new; a part of g_rectLegend (+0x8) */
/* s2_proto 0x5e1ebc: new; a part of g_rectLegend (+0xc) */
/* s2_proto 0x5e1ec0: new; the registration of g_strSkbPurpose's destructor (compiler-made) */
/* s2_proto 0x5e1f10: new; a part of g_strSkbPurpose (+0x40) */
/* s2_proto 0x5e1f18: new; a part of g_strSkbPurpose (+0x48) */
/* s2_proto 0x5e1f1c: new; a part of g_strSkbPurpose (+0x4c) */
/* s2_proto 0x5e1f20: new; a part of g_strSkbPurpose (+0x50) */
/* s2_proto 0x5e1f90: new; the registration of g_strLegendTxtr's destructor (compiler-made) */
/* s2_proto 0x5e1fa1: new; a part of g_strLegendTxtr (+0x1) */
/* s2_proto 0x5e1fa8: new; a part of g_strLegendTxtr (+0x8) */
/* s2_proto 0x5e1fb0: new; the registration of g_strSkbEnterSound's destructor (compiler-made) */
/* s2_proto 0x5e1fc1: new; a part of g_strSkbEnterSound (+0x1) */
/* s2_proto 0x5e1fc8: new; a part of g_strSkbEnterSound (+0x8) */
/* s2_proto 0x5e1fd0: new; the registration of g_strSkbKeyPressSound's destructor (compiler-made) */
/* s2_proto 0x5e1fe1: new; a part of g_strSkbKeyPressSound (+0x1) */
/* s2_proto 0x5e1fe8: new; a part of g_strSkbKeyPressSound (+0x8) */
/* s2_proto 0x5e1ff0: new; the registration of g_strSkbNavigationSound's destructor (compiler-made) */
/* s2_proto 0x5e2001: new; a part of g_strSkbNavigationSound (+0x1) */
/* s2_proto 0x5e2008: new; a part of g_strSkbNavigationSound (+0x8) */
/* s2_proto 0x5e2010: new; the registration of g_strSkbNegativeSound's destructor (compiler-made) */
/* s2_proto 0x5e2021: new; a part of g_strSkbNegativeSound (+0x1) */
/* s2_proto 0x5e2028: new; a part of g_strSkbNegativeSound (+0x8) */
/* s2_proto 0x5e2030: new; the registration of g_strSkbScaleDownSound's destructor (compiler-made) */
/* s2_proto 0x5e2041: new; a part of g_strSkbScaleDownSound (+0x1) */
/* s2_proto 0x5e2048: new; a part of g_strSkbScaleDownSound (+0x8) */
/* s2_proto 0x5e2050: new; the registration of g_strSkbScaleUpSound's destructor (compiler-made) */
/* s2_proto 0x5e2061: new; a part of g_strSkbScaleUpSound (+0x1) */
/* s2_proto 0x5e2068: new; a part of g_strSkbScaleUpSound (+0x8) */
/* s2_proto 0x5e2070: new; the registration of g_strSkbUiVar's destructor (compiler-made) */
/* s2_proto 0x5e2081: new; a part of g_strSkbUiVar (+0x1) */
/* s2_proto 0x5e2088: new; a part of g_strSkbUiVar (+0x8) */
/* s2_proto 0x5e2090: new; the registration of g_strUsbKbdOnIcon's destructor (compiler-made) */
/* s2_proto 0x5e20a1: new; a part of g_strUsbKbdOnIcon (+0x1) */
/* s2_proto 0x5e20a8: new; a part of g_strUsbKbdOnIcon (+0x8) */
/* s2_proto 0x419840: new; library instance; std::vector<SkbBgPiece>::resize */
/* s2_proto 0x419930: new; library instance; std::vector<SkbBgPiece>::erase */
/* s2_proto 0x419b50: new; library instance; std::vector<SkbBgPiece>::insert */
/* s2_proto 0x52fbe8: new; the string "Pos" */
/* s2_proto 0x52ff98: new; the string "AllSkbsRoot" */
/* s2_proto 0x52fff0: new; the string "zui_skb_srv.cpp" */
/* s2_proto 0x530000: new; the string "UiVar" */
/* s2_proto 0x530008: new; the string "MaxBytes" */
/* s2_proto 0x530018: new; the string "MaxChars" */
/* s2_proto 0x530028: new; the string "MaxBytes2" */
/* s2_proto 0x530038: new; the string "MaxChars2" */
/* s2_proto 0x530048: new; the string "Purpose" */
/* s2_proto 0x530050: new; the string "MsgPlayerTitle" */
/* s2_proto 0x530060: new; the string "Action2Title" */
/* s2_proto 0x530070: new; the string "SkbName" */
/* s2_proto 0x530078: new; the string "UiVar2" */
/* s2_proto 0x530080: new; the string "NoDQuote" */
/* s2_proto 0x530090: new; the string "Name" */
/* s2_proto 0x530098: new; the string "Background" */
/* s2_proto 0x5300b0: new; the string "ShiftBackground" */
/* s2_proto 0x5300c0: new; the string "Source" */
/* s2_proto 0x5300d8: new; the string "TwoEditsGrowUp" */
/* s2_proto 0x5301a0: new; the string "MsgPlayerStringProps" */
/* s2_proto 0x5301e0: new; the string "UsbKbdOn" */
/* s2_proto 0x5301f0: new; the string "UsbKbdMode" */
/* s2_proto 0x530220: new; the string "SwitchTargets" */
/* s2_proto 0x530310: new; the string "Legend" */
/* s2_proto 0x530338: new; the string "UsbKbdOnIcon" */
/* s2_proto 0x530350: new; the string "BackgroundsOpacity" */
/* s2_proto 0x530368: new; the string "$1" */
/* s2_proto 0x530370: new; the string "MsgPlayer title too long!" */
/* s2_proto 0x5303a0: new; the string "Action2 title too long!" */
/* s2_proto 0x5303b8: new; the string "SCALE" */
/* s2_proto 0x5303c0: new; the string "COLOR" */
/* s2_proto 0x5303c8: new; the string "FONT" */
/* s2_proto 0x5303d0: new; the string "POSITION" */
/* s2_proto 0x5303e0: new; the string "vector::insert length error\n" */
/* s2_proto 0x530400: new; the string "Memory allocation failure" */
