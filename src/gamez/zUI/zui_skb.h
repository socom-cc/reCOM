/* The on-screen keyboard's own header, new in SOCOM 2: the keyboard is four units there (zui_skb.cpp,
 * zui_skb_korean.cpp, zui_skb_srv.cpp, zui_skb_edit.cpp) that share these types and call each other's
 * functions. guess: the file's name (the target names only .cpp files); class and function names are
 * the user's (names sheet), member names and the names of the shared variables are guesses after the
 * reader's keys unless SOCOM 1 had them. */
#ifndef GAMEZ_ZUI_ZUI_SKB_H
#define GAMEZ_ZUI_ZUI_SKB_H

#include "gamez/zInput/zinput.h"
#include "gamez/zNode/znode.h"
#include "gamez/zReader/zrdr.h"
#include "gamez/zTwoD/ztwod.h"
#include "gamez/zUI/zui.h" /* CSaferStr, CButtonSpec, CRenderableString */
#include <map>
#include <string>
#include <vector>

class CSoftKeyboard;

CRdrFile * FetchMissionFontsRdr(); /* zanim_menu.cpp (0x1d5e40) */
zdb::CTexHandle * PrepTexture(const char *, zdb::CTextureRelocMgr *); /* zui.cpp (0x384560) */
zdb::CNode * Add2dNode(C2D *, zdb::CTextureRelocMgr *, zdb::CNode *); /* zui.cpp (0x384e00) */
void SetFaderOpacity(float); /* zui.cpp (0x384550) */
unsigned char UiGetDirStickMoved(); /* zui.cpp (0x384380): 1 left, 2 right, 3 up, 4 down, 5 back to the centre */
u8 GetKeyReadThisFrame(KeyInput *); /* zin_keyboard.cpp (0x21bc20) */

/* CInit<T, V> (0x3a8db0 ctor, 0x3a7140 / 0x3a8e20 / 0x3a8e30 copies, 0x3a8d00 operator=, 0x3a3aa0
 * operator T): a value that starts as V. Template instances only (no fences). */
template <class T, T V>
class CInit
{
public:
	CInit() : m_val(V) {}
	CInit(const CInit &other) : m_val(other.m_val) {}
	CInit &operator=(const CInit &other) { m_val = other.m_val; return *this; }
	CInit &operator=(T value) { m_val = value; return *this; }
	operator T() const { return m_val; }
	T m_val;
};

/* what a key is (CSkbKey::m_kind, one byte) */
enum SKB_KEY_KIND
{
	SKB_KEY_CHAR,    /* a character (UCS-2); 0 is no key */
	SKB_KEY_SPECIAL, /* an SKB_SPECIAL_KEY */
	SKB_KEY_JAMO,    /* a part of a Korean syllable (zui_skb_korean.cpp's numbers) */
	SKB_KEY_SWITCH   /* "Switch<n>": to the n-th of the keyboard's SwitchTargets, from 1 */
};

/* the special keys, in the order of their names (StrToSkbKey's table 0x52f850 (s2)). SOCOM 2: Alt
 * (7) is gone, the five after Legend are new. Apply, Shift, Dakuten, Handakuten and WideNarrow
 * have no function of their own in DoIt */
enum SKB_SPECIAL_KEY
{
	SKB_CAPSLOCK,
	SKB_RECIP,
	SKB_BACKSPACE,
	SKB_CLEAR,
	SKB_ENTER,
	SKB_EXIT,
	SKB_APPLY,
	SKB_SHIFT,
	SKB_LEGEND,
	SKB_DAKUTEN,
	SKB_HANDAKUTEN,
	SKB_WIDENARROW,
	SKB_MSGPLAYER,
	SKB_ACTION2,
	SKB_NUM_SPECIAL_KEYS
};

/* 0x559c34 (s2): 0 still, 1 scaling up (shown), 2 scaling down (closing) */
enum { SKB_SCALE_NONE, SKB_SCALE_UP, SKB_SCALE_DOWN };

/* PlaySkbSound's numbers */
enum
{
	SKB_SOUND_SCALE_UP,
	SKB_SOUND_SCALE_DOWN,
	SKB_SOUND_NAVIGATION,
	SKB_SOUND_KEY_PRESS,
	SKB_SOUND_ENTER,
	SKB_SOUND_NEGATIVE
};

/* the directions of ReadSkbStick and HandleSkbNav */
enum
{
	SKB_NAV_NONE,
	SKB_NAV_UP,
	SKB_NAV_LEFT,
	SKB_NAV_RIGHT,
	SKB_NAV_DOWN,
	SKB_NAV_PRESS,       /* CROSS */
	SKB_NAV_INSERT_LEFT, /* L2 */
	SKB_NAV_INSERT_RIGHT /* R2 */
};

/* the four backgrounds, CSoftKeyboard's lists of pieces */
enum
{
	SKB_BG_LOWER,
	SKB_BG_UPPER,
	SKB_BG_TWO_EDITS_LOWER,
	SKB_BG_TWO_EDITS_UPPER,
	SKB_NUM_BACKGROUNDS
};

enum { SKB_MAX_BG_PIECES = 10 };

/* CSoftKeyboard's strings (ReadSkbStringProps) and lit rectangles (SetSkbStateRect) */
enum { SKB_STRING_USER, SKB_STRING_PURPOSE, SKB_STRING_MSGPLAYER, SKB_NUM_STRINGS };
enum { SKB_RECT_CAPSLOCK, SKB_RECT_SHIFT, SKB_RECT_LEGEND, SKB_RECT_USBKBD, SKB_RECT_USBKBD_MODE, SKB_NUM_RECTS };

/* a rectangle of the reader's Pos / Size pairs (16 bytes; no symbol, port name) */
struct CSkbRect
{
	CInit<int, 0> m_x;
	CInit<int, 0> m_y;
	CInit<int, 0> m_width;
	CInit<int, 0> m_height;
};

/* port: TwoDAxis::_ from MoveToNextPos__Q221@unnamed@zui_skb_cpp@8CSkbGridCFPiPiQ321@unnamed@zui_skb_cpp@8TwoDAxis1_PFi_i;
 * 0x3a6bb0 takes it as one byte and tests it against zero: 0 moves the column, else the row.
 * Struct-vs-namespace and the enumerator names are unproven. */
struct TwoDAxis
{
	enum _ { HORIZONTAL, VERTICAL };
};

class CIntPair
{
public:
	CIntPair() {}
	CIntPair(const CIntPair &other); /* 0x40db00 (s2) */
	int Get1st() const;
	int Get2nd() const;
	CInit<int, 0> m_first;  /* +0x0 */
	CInit<int, 0> m_second; /* +0x4 */
};

class CBmpWithNode : public CPlainBmp
{
public:
	/* 176 bytes in the ELF: a CPlainBmp and the node it is drawn by (+0xa0), set by PrepForDisplay */
	/* s2_proto 0x410440: new; CBmpWithNode::CBmpWithNode is a function of its own (SOCOM 1 had it inline in CreateSoftKeyboard) */
	CBmpWithNode() : m_node(NULL) {}
	zdb::CNode* m_node;
	zdb::CTexHandle* TexHandle() const { return m_pTexHandle; } /* port: the ELF reads +0x70 directly */
	void SetTexHandle(zdb::CTexHandle* handle) { m_pTexHandle = handle; } /* port: written directly too */
	virtual ~CBmpWithNode();
	/* release 0x3c3390: new; CBmpWithNode::SetNode (name: the user's decision, name sheet row 200; the override of C2D's new virtual +0x20, zTwoD): m_node = the node; PrepForDisplay, InvalidateDisplay and PrepSkbsForDisplay set the node through it (they stored +0xa0 directly) */
	/* SOCOM 2: the same (0x40e050 (s2)), C2D's slot +0x30 now */
	virtual void SetNode(zdb::CNode* node) { m_node = node; }

	/* port: no symbols - the ELF inlines the test and the node's virtual SetActive */
	bool IsShown() const { return m_node != NULL && m_node->m_active; }
	void Show(bool show)
	{
		if (m_node != NULL)
			m_node->SetActive(show);
	}
};

/* SOCOM 2: 4 bytes, {kind, value}; was {special, value}, 2 bytes */
class CSkbKey
{
public:
	CSkbKey() {}
	CSkbKey(u8 kind, u16 value) { m_kind = kind; m_value = value; } /* port: no symbol */
	CInit<u8, 0> m_kind;   /* +0x0 SKB_KEY_KIND */
	CInit<u16, 0> m_value; /* +0x2 */
	bool IsKey() const { return m_kind != 0 || m_value != 0; } /* port: inline tests in the ELF */
	void DoIt(CSoftKeyboard *, const CPad &, CGameMenu *) const;
	/* SOCOM 2: in place at each use */
	bool operator<(const CSkbKey &other) const
	{
		return m_kind == other.m_kind ? m_value < other.m_value : m_kind < other.m_kind;
	}
};

/* the reader's Grid: rows (y) of keys (x) */
class CSkbGrid : public std::vector<std::vector<CSkbKey> >
{
public:
	/* s2_proto 0x410590: new; CSkbGrid::CSkbGrid */
	CSkbGrid() {}

	/* 0x3a3230: the key at column x of row y; no key outside the grid. SOCOM 2: in place at each use */
	const CSkbKey &GetSkbKey(int, int) const;
};

inline const CSkbKey & CSkbGrid::GetSkbKey(int x, int y) const
{
	static const CSkbKey keyDefault;

	if (y >= 0 && (u32)y < size() && x >= 0 && (u32)x < (*this)[y].size())
		return (*this)[y][x];

	return keyDefault;
}

class CSkbKeyProps
{
public:
	/* 28 bytes (new + zeroed in AddKeyProps): KeyProps Pos / Size, its ButtonSpec, and the
	 * button and node PrepForDisplay makes from it */
	CInit<int, 0> m_x;       /* +0x0 Pos */
	CInit<int, 0> m_y;       /* +0x4 */
	CInit<int, 0> m_width;   /* +0x8 Size */
	CInit<int, 0> m_height;  /* +0xc */
	CButtonSpec* m_spec;     /* +0x10 ButtonSpec */
	C2DButton* m_button;     /* +0x14 */
	zdb::CNode* m_node;      /* +0x18 */
	CSkbKeyProps() : m_spec(NULL), m_button(NULL), m_node(NULL) {}
	void SetButtonState(void (C2DButton::*)());
	void ShowNode(bool);                                                      /* zui_skb_srv.cpp, as the next three */
	void SetButtonSpec(_zrdr *);
	void PrepForDisplay(zdb::CTextureRelocMgr *, C2DFont *, zdb::CNode *);
	void InvalidateDisplay();
};

/* SOCOM 2: one piece of a background: the part of a texture and where it is drawn (44 bytes) */
struct SkbBgPiece
{
	CSaferStr m_texture; /* +0x0 Source: Texture */
	CSkbRect m_source;   /* +0xc Source: Pos, Size, in the texture's pixels */
	CSkbRect m_display;  /* +0x1c Display: Pos, Size */
};

/* SOCOM 2: how a string of the keyboard is drawn (36 bytes) */
struct SkbStringProps
{
	/* s2_proto 0x4106b0: new; CSkbStringProps::CSkbStringProps (the struct is SkbStringProps in the later lists) */
	SkbStringProps() : m_scale(0.0f) {}
	CIntPair m_pos;       /* +0x0 POSITION */
	CSaferStr m_font;     /* +0x8 FONT */
	f32 m_scale;          /* +0x14 SCALE */
	CInit<int, 0> m_red;   /* +0x18 COLOR */
	CInit<int, 0> m_green; /* +0x1c */
	CInit<int, 0> m_blue;  /* +0x20 */
};

/* SOCOM 2: 1808 bytes (0x710), the background, the cursor, the highlight, the lights and both texts
 * are the units' variables now (one set for all keyboards). Never deleted: the keyboards live as long as the game */
class CSoftKeyboard
{
public:
	CSaferStr m_name;             /* +0x0 Name */
	CSaferStr m_background;       /* +0xc Background texture */
	CSaferStr m_shiftBackground;  /* +0x18 ShiftBackground */
	std::vector<SkbBgPiece> m_bgPieces[SKB_NUM_BACKGROUNDS]; /* +0x24 BackgroundPieces, ShiftBgPieces, TwoEditsBgPieces, TwoEditsShiftBgPieces */
	CIntPair m_startGridPos;      /* +0x54 StartGridPos (1-based) */
	CIntPair m_skbPos;            /* +0x5c SkbPos */
	f32 m_twoEditsGrowUp;         /* +0x64 -TwoEditsGrowUp: added to the purpose's y in the message mode */
	CInit<int, 0> m_skbHeight;    /* +0x68 SkbHeight */
	CInit<int, 0> m_skbWidth;     /* +0x6c SkbWidth */
	CSkbRect m_stateRects[SKB_NUM_RECTS]; /* +0x70 CapsLockOn, ShiftOn, LegendOn, UsbKbdOn, UsbKbdMode */
	CInit<int, 0> m_userStringWidth; /* +0xc0 UserStringWidth */
	f32 m_userStringLineHeight;   /* +0xc4 UserStringLineHeight; 0: one line */
	CInit<int, 0> m_cursorY;      /* +0xc8 CursorY */
	CInit<int, 0> m_cursorY2nd;   /* +0xcc CursorY2nd: in the message player's name */
	CIntPair m_cursorSize;        /* +0xd0 CursorSize */
	f32 m_scaleUpSec;             /* +0xd8 ScaleUpSec (0.25) */
	f32 m_scaleDownSec;           /* +0xdc ScaleDownSec (0.25) */
	SkbStringProps m_stringProps[SKB_NUM_STRINGS]; /* +0xe0 UserStringProps, PurposeStringProps, MsgPlayerStringProps */
	std::vector<CSaferStr> m_switchTargets; /* +0x14c SwitchTargets */
	CSkbGrid m_grid;              /* +0x158 Grid */
	std::map<CSkbKey, CSkbKeyProps*> m_keyProps; /* +0x164 KeyProps */
	CInit<bool, false> m_hasJamo; /* +0x174 it has a key of the kind SKB_KEY_JAMO */
	CInit<bool, false> m_ignoreUnchanged; /* +0x175 IgnoreUnchangedString (name: the user's decision, row M237) */
	zdb::CNode* m_root;           /* +0x178 the keyboard's node, named after it */
	zdb::CTexHandle* m_backgroundTex;      /* +0x17c */
	zdb::CTexHandle* m_shiftBackgroundTex; /* +0x180 */
	std::vector<zdb::CTexHandle*> m_pieceTex[SKB_NUM_BACKGROUNDS]; /* +0x184 */
	CBmpWithNode m_bmpRecip0;     /* +0x1c0 SkbRecipState0.tif */
	CBmpWithNode m_bmpRecip1;     /* +0x270 SkbRecipState1.tif */
	CBmpWithNode m_bmpWide;       /* +0x320 JapWideKeyCap.tif */
	CBmpWithNode m_bmpNarrow;     /* +0x3d0 JapNarrowKeyCap.tif */
	CBmpWithNode m_bmpUsbKbdOn;   /* +0x480 UsbKbdOnIcon */
	CBmpWithNode m_bmpUsbKbdMode; /* +0x530 without a texture */
	C2DFont m_fonts[SKB_NUM_STRINGS]; /* +0x5e0 */

	/* s2_proto 0x4105b0: new; CSoftKeyboard::CSoftKeyboard: builds the part before m_grid; the rest of the construction stands in CreateSoftKeyboard */
	CSoftKeyboard()
		: m_twoEditsGrowUp(0.0f), m_userStringLineHeight(0.0f), m_scaleUpSec(0.0f), m_scaleDownSec(0.0f),
		  m_root(NULL), m_backgroundTex(NULL), m_shiftBackgroundTex(NULL)
	{
		InvalidateDisplay();
	}

	CIntPair &GetStartGridPos();
	CSkbKeyProps * FindKeyProps(const CSkbKey &);
	CSkbKeyProps * GetCurKey() const;
	const CSkbKey & GetKeyAtGridPos() const;
	void AddKeyProps(const CSkbKey &, const CSkbRect &);
	void Cancel(CGameMenu *);
	void CloseAsCancel(CGameMenu *);
	void Enter(CGameMenu *);
	void HandleInput(const CPad &, CGameMenu *);
	void HandleUsbKbd(CGameMenu *, const KeyInput &);
	void InvalidateDisplay();
	void MoveHighlight(TwoDAxis::_, int (*)(int));
	void MoveHighlightByDir(u8);
	void OnAltKey(u32);
	void PrepForDisplay(zdb::CTextureRelocMgr *, C2DFont *);
	void PrepToggleBitmaps(CBmpWithNode &, CBmpWithNode &, u8, const char *, const char *, zdb::CTextureRelocMgr *);
	void ShowNonScalingElements(bool);
	void ShowSkb(const char *);
	void ShutdownBegin(CGameMenu *);
	void StepHighlight(u8, const CPad &);
	void SwitchTo(CSoftKeyboard *);
	void SyncHighlightToGridPos(int, int);
	u8 TickScaling(float);
};

/* zui_skb.cpp */
void SetChatRecipient(bool);

/* zui_skb_srv.cpp: what the keyboards share: bitmaps, sounds, the readers of their properties, the
 * arguments of GetTextInput */
extern zdb::CNode* g_pAllSkbsRoot; /* 0x559c24 (s2) */
extern zdb::CNode* g_pSkbPurposeNode; /* 0x559c84 (s2); this and the next four for CSoftKeyboard::TickScaling */
extern CBmpWithNode g_bmpSkbCursor; /* 0x5e1980 (s2) */
extern CBmpWithNode g_bmpSkbHighlight; /* 0x5e1a40 (s2) */
extern u8 g_eSkbScalingState; /* 0x559c34 (s2) */
extern f32 g_fSkbScalingTime; /* 0x559c58 (s2) */
bool AllowsDQuote();
void BuildSkbsDisplay(zdb::CNode *, zdb::CTextureRelocMgr *, C2DFont *, void (*)(zdb::CNode *, zdb::CTextureRelocMgr *));
zdb::CNode * CreateSkbNode(const CSaferStr &);
_zrdr * FindSkbTag(_zrdr *, const char *);
bool FitsTextLimits(const std::string &, bool);
u8 GetSkbRepeatDir();
const char * GetTargetVarName(bool);
const char * GetUsbKbdOnIcon();
void HideSkbBitmaps();
void InvalidateSkbServer();
bool IsAction2Mode();
bool IsJapWideDefault();
bool IsMsgPlayerMode();
bool IsSkbScaling();
bool IsSkbShifted(const CPad &);
bool IsSkbUpperCase(const CPad &);
void LoadCommonSoftKeyboardProps(_zrdr *);
zdb::CNode * LoadSkbBitmap(C2DBitmap *, zdb::CNode *, int, int, const char *, zdb::CTextureRelocMgr *);
void LoadSkbSounds();
void LoadSoftKeyboardProps(CSoftKeyboard *, _zrdr *);
CSkbRect MakeSkbRect(const CIntPair &, const CIntPair &);
void MoveSkbCursor(float, float);
const char * ParseTextFromUserArgs(C2DAnimCmdHdr *);
void PlaceHighlight(CSkbKeyProps *);
void PlaySkbSound(u8);
CIntPair ReadIntPair(_zrdr *, const char *);
CSkbRect ReadSkbRect(_zrdr *);
u8 ReadSkbStick(const CPad &);
void ReadSkbStringProps(CSoftKeyboard *, u8, _zrdr *, const char *);
void ResetCursorFlash();
void ScaleSkbBitmaps(float, CSoftKeyboard *);
void SetSkbBackgroundTextures(zdb::CTexHandle *, zdb::CTexHandle *, std::vector<zdb::CTexHandle*> *, CSoftKeyboard *);
void SetSkbStateRect(CSoftKeyboard *, u8, const CSkbRect &);
void SetupSkbDisplay(CSoftKeyboard *, C2DFont *);
void SetupUserString(float, CRenderableString *, zdb::CNode *, CSoftKeyboard *, u8, C2DFont *);
int TickSkbDisplay(float, CSoftKeyboard *);
void ToggleAction2Mode(CSoftKeyboard *);
void ToggleCapsLock();
bool ToggleMsgPlayerMode(CSoftKeyboard *);
void ToggleSkbBitmapPair(CBmpWithNode &, CBmpWithNode &, void (*)(bool));
void ToggleSkbLegend();
void UpdateShift(bool);
void UpdateSkbBackground(const CPad &, CSoftKeyboard *, bool);

/* zui_skb_edit.cpp: the text being typed */
void Add(u16, CSoftKeyboard *);
void AddComposedChar(CSoftKeyboard *, u8);
void AddConvertedChar(u16, bool, bool, CSoftKeyboard *);
void AddJamo(CSoftKeyboard *, u8, const CPad &);
void AddUserStringNodes(zdb::CNode *, zdb::CTextureRelocMgr *);
void Backspace(CSoftKeyboard *);
bool Clear(CSoftKeyboard *);
bool FlushRomaji(CSoftKeyboard *);
void HideUserStrings();
void InsertPtLeft(CSoftKeyboard *);
void InsertPtRight(CSoftKeyboard *);
void InvalidateUserStrings();
void InvalidateUserStrings2();
bool IsTextUnchanged();
bool IsValidText();
void KeyDash(const KeyInput &, CSoftKeyboard *);
void KeyDigit(const KeyInput &, CSoftKeyboard *);
void KeyLetter(const KeyInput &, CSoftKeyboard *, bool);
void KeyPunct(const KeyInput &, CSoftKeyboard *);
void KeySpace(CSoftKeyboard *);
void ResetComposition(CSoftKeyboard *);
void ResetKanaMode();
void SetupUserStrings(CSoftKeyboard *, C2DFont *, const char *);
void ShowUserStrings();
void StoreText(CGameMenu *);
void SwitchTargets(CSoftKeyboard *);
void ToggleAction2(CSoftKeyboard *);
void ToggleMsgPlayer(CSoftKeyboard *);
bool WrapText(std::vector<CSaferStr> &, const char *, C2DFont *, bool, float, float); /* also hudOpenHelpPopup's (0x4eae40 (s2)) */

/* zui_skb_korean.cpp: jamo (letters) to syllables */
enum { KOR_JAMO_COUNT = 33, KOR_JAMO_NONE = KOR_JAMO_COUNT };

struct KorPattern /* 16 bytes: a composed syllable */
{
	KorPattern() {}
	std::vector<u8> m_jamo;  /* +0x0 the letters it is made of */
	CInit<u16, 0> m_char;    /* +0xc the character: the sum of its parts' values */
};
typedef std::vector<KorPattern> KorPatternStack;

struct KorComposeResult /* 2 bytes */
{
	bool m_ok;    /* +0x0 the letters make one syllable or two */
	bool m_grown; /* +0x1 one syllable more than before */
};

void ClearPending();
KorComposeResult ComposeJamo(KorPatternStack &, u8);
u16 GetLastComposedChar(const KorPatternStack &);
u16 GetPrevComposedChar(const KorPatternStack &);
u8 JamoFromLetter(char);
u8 JamoFromName(const char *);
void LoadKoreanInputRules(_zrdr *);
u16 RemoveLastJamo();
int zrdrNodeCount(_zrdr *);

/* the elements of an array found by its tag, one after the other (8 bytes) */
class CRdrNodeItr
{
public:
	/* s2_proto 0x4124f0: new; CRdrNodeItr::CRdrNodeItr */
	CRdrNodeItr(_zrdr *rdr, const char *tag) : m_node(zrdr_flat_findtag_startidx(rdr, tag, 0)), m_index(0) {}
	/* s2_proto 0x4124c0: new; CRdrNodeItr::IsValid */
	bool IsValid() const { return m_index < zrdrNodeCount(m_node); }
	/* port: no symbols - in place in the ELF */
	_zrdr* Get() const { return m_node->Get((u32)m_index); }
	const char* GetString() const { return Get()->type == ZRDR_STRING ? Get()->string : NULL; }
	void Next() { m_index++; }

	_zrdr* m_node;
	int m_index;
};

#endif /* GAMEZ_ZUI_ZUI_SKB_H */
