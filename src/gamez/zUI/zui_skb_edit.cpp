/* zui_skb_edit.cpp - new in SOCOM 2 (the file's name: the user's file list): the text an on-screen keyboard types. It stands in two strings, the second holding
 * what does not fit into the first (UserStringLineHeight; 0: one line only), and the message player's
 * name in a third. SOCOM 1 kept one C2DString and its insertion point in zui_skb.cpp. guess: the
 * variables' names. */
#include "gamez/zGame/zgame.h" /* CGameMenu */
#include "gamez/zUI/zui_skb.h"
#include "gamez/zUtil/util_stable.h" /* utf8_len, utf8_decode, utf8_append */
#include <ctype.h>
#include <string.h>

/* a piece of a text to wrap (12 bytes) */
struct SkbToken
{
	enum { WORD, SPACE, NEW_LINE };
	u8 m_type;           /* +0x0 */
	const char* m_start; /* +0x4 */
	const char* m_end;   /* +0x8; not set for SPACE and NEW_LINE */
};

/* how the capital and the half-wide form of a kana are found (4 bytes); from 0x3041 / 0x30a1 on */
struct SkbKana
{
	u8 m_kind;  /* +0x0: 0 the small form of the next one, 1 a plain one, 2 with dakuten, 3 with handakuten */
	u16 m_half; /* +0x2 the half-wide katakana, 0 without */
};

/* s2_proto 0x559c8c: new; keys go to the message player's name */
static bool g_bSkbMsgPlayerActive;
/* s2_proto 0x559c90: new; nothing sets it: FlushRomaji never does anything */
static s32 g_iSkbRomajiPending;
/* s2_proto 0x559c94: new; only cleared */
static s32 g_iSkbKanaMode;
/* s2_proto 0x559c98: new; 0 or 1 */
static s32 g_iSkbInsertLine;
/* s2_proto 0x559c9c: new; characters of that line before the insertion point */
static s32 g_iSkbInsertPt;
/* s2_proto 0x559ca0: new; zero or empty at the start */
static zdb::CNode* g_pSkbMsgPlayerNode;
/* s2_proto 0x559ca4: new; zero or empty at the start */
static zdb::CNode* g_pSkbUserNode;
/* s2_proto 0x559ca8: new; zero or empty at the start */
static zdb::CNode* g_pSkbUserNode2;
/* s2_proto 0x5e20c0: new; the message player's name */
static CRenderableString g_strSkbMsgPlayer;
/* s2_proto 0x5e2190: new; the text's first line */
static CRenderableString g_strSkbUser;
/* s2_proto 0x5e2260: new; its second line */
static CRenderableString g_strSkbUser2;

static bool BuildLines(std::vector<CSaferStr> &lines, const std::vector<SkbToken> &tokens, C2DFont *font, float scale, float width);
static int CharSizeAt(int offset);
static u16 ConvertChar(u16 character, bool upper, bool wide);
static void Delete(CSoftKeyboard *skb);
static float GetPrefixWidth(C2DString *string, int count);
static bool Insert(u16 character, CSoftKeyboard *skb);
static bool Less(int a, int b);
static bool LessEqual(int a, int b);
static void Replace(u16 character, CSoftKeyboard *skb);
static void SetInsertPt(int point, CSoftKeyboard *skb, bool strict);
static void SetInsertPtToEnd(CSoftKeyboard *skb);
static bool SetText(const char *text, CSoftKeyboard *skb);

/* port: no symbols - in place in the ELF at each use, from here */
static const char* TextOf(const C2DString &string)
{
	return string.m_string + string.m_firstCharPos;
}

static bool HasText(const char *text)
{
	return text != NULL && *text != '\0';
}

static int CountChars(const char *text)
{
	int count = 0;

	for (; HasText(text); text += utf8_len(text))
		count++;

	return count;
}

/* the bytes of the first `count` characters */
static int BytesOfChars(const char *text, int count)
{
	int bytes = 0;

	for (int i = 0; i < count; i++)
	{
#ifdef SOCOM_PORT
		/* s2 quirk: CROSS where the grid has no key "types" the character 0: the insertion point moves on
		 * and the text stays; the next character goes behind the text's end and the ELF ends there with
		 * the string's exception */
		if (text[bytes] == '\0')
			break;
#endif
		bytes += (int)utf8_len(text + bytes);
	}

	return bytes;
}

/* the string the keys go to: the message player's name, or the text's first line */
static CRenderableString &ActiveString()
{
	return g_bSkbMsgPlayerActive ? g_strSkbMsgPlayer : g_strSkbUser;
}

/* the string with the insertion point */
static CRenderableString &InsertString()
{
	if (g_bSkbMsgPlayerActive)
		return g_strSkbMsgPlayer;

	return g_iSkbInsertLine != 0 ? g_strSkbUser2 : g_strSkbUser;
}

static bool HasSecondLine()
{
	return !g_bSkbMsgPlayerActive && HasText(TextOf(g_strSkbUser2));
}

/* the whole text that is edited */
static std::string EditedText()
{
	std::string text;
	const char* first = TextOf(ActiveString());
	text = first != NULL ? first : "";

	if (HasSecondLine())
		text += TextOf(g_strSkbUser2);

	return text;
}

/* both lines, whatever is edited */
static std::string UserText()
{
	std::string text;
	const char* first = TextOf(g_strSkbUser);
	text = first != NULL ? first : "";
	const char* second = TextOf(g_strSkbUser2);

	if (second != NULL) /* port: the ELF appends without the test; SetText always leaves a text */
		text += second;

	return text;
}

/* the insertion point counted from the text's start */
static int InsertPtInText()
{
	return g_iSkbInsertPt + (g_iSkbInsertLine != 0 ? CountChars(TextOf(g_strSkbUser)) : 0);
}

static void PlaceCursor(CSoftKeyboard *skb)
{
	float x = GetPrefixWidth(&InsertString(), g_iSkbInsertPt);
	const SkbStringProps &props = skb->m_stringProps[g_bSkbMsgPlayerActive ? SKB_STRING_MSGPLAYER : SKB_STRING_USER];
	int y = g_bSkbMsgPlayerActive ? skb->m_cursorY2nd : skb->m_cursorY;
	MoveSkbCursor(x + (f32)props.m_pos.Get1st(), (f32)y + (f32)g_iSkbInsertLine * skb->m_userStringLineHeight);
}

static void SetTypedString(CRenderableString &string, const char *text)
{
	string.SetString(text, true);
	string.UpdatePos();
}

/* s2_proto 0x41a340: new; ApplyComposition: the syllables of the last letters onto the screen: the one before the insertion point is replaced, or, when there is one more now (`grown`), changes and the new one follows. False: the last did not fit */
static bool ApplyComposition(CSoftKeyboard *skb, const KorPatternStack &composed, bool grown)
{
	if (grown)
	{
		u16 previous = GetPrevComposedChar(composed);

		if (previous != 0)
			Replace(previous, skb);
	}
	else
	{
		Delete(skb);
	}

	return Insert(GetLastComposedChar(composed), skb);
}

/* s2_proto 0x41a3b0: new; HideUserStrings */
void HideUserStrings()
{
	g_pSkbUserNode->SetActive(false);
	g_pSkbUserNode2->SetActive(false);
	g_pSkbMsgPlayerNode->SetActive(false);
}

/* s2_proto 0x41a400: new; ShowUserStrings */
void ShowUserStrings()
{
	g_pSkbUserNode->SetActive(true);
	g_pSkbUserNode2->SetActive(true);
}

/* s2_proto 0x41a440: new; Replace: the character before the insertion point */
static void Replace(u16 character, CSoftKeyboard *skb)
{
	Delete(skb);
	Insert(character, skb);
}

/* s2_proto 0x41a480: new; Delete: the character before the insertion point (the callers see to it that there is one) */
static void Delete(CSoftKeyboard *skb)
{
	std::string text = EditedText();
	int point = InsertPtInText();
	int offset = BytesOfChars(text.c_str(), point - 1);
	text.erase(offset, CharSizeAt(offset));
	SetText(text.c_str(), skb);
	SetInsertPt(point - 1, skb, true);
}

/* s2_proto 0x41a6d0: new; SetupUserStrings: a keyboard is being shown: its strings, `text` in them, the insertion point at the end. `fonts`: one for each of the keyboard's strings */
void SetupUserStrings(CSoftKeyboard *skb, C2DFont *fonts, const char *text)
{
	g_bSkbMsgPlayerActive = false;
	SetupUserString(0.0f, &g_strSkbUser, g_pSkbUserNode, skb, SKB_STRING_USER, fonts);
	SetupUserString(skb->m_userStringLineHeight, &g_strSkbUser2, g_pSkbUserNode2, skb, SKB_STRING_USER, fonts);
	SetupUserString(0.0f, &g_strSkbMsgPlayer, g_pSkbMsgPlayerNode, skb, SKB_STRING_MSGPLAYER, &fonts[SKB_STRING_MSGPLAYER]);
	SetText(text, skb);
	SetInsertPt((int)strlen(text), skb, false); /* bytes, not characters; the text is always "" */
	ClearPending();
	SetTypedString(g_strSkbMsgPlayer, NULL);
	g_pSkbMsgPlayerNode->SetActive(false);
}

/* s2_proto 0x41a7e0: new; AddUserStringNodes (BuildSkbsDisplay's callback) */
void AddUserStringNodes(zdb::CNode *parent, zdb::CTextureRelocMgr *reloc)
{
	g_pSkbUserNode = Add2dNode(&g_strSkbUser, reloc, parent);
	g_pSkbUserNode2 = Add2dNode(&g_strSkbUser2, reloc, parent);
	g_pSkbMsgPlayerNode = Add2dNode(&g_strSkbMsgPlayer, reloc, parent);
}

/* s2_proto 0x41a850: new; Add: a finished character */
void Add(u16 character, CSoftKeyboard *skb)
{
	Insert(character, skb);
	ClearPending();
}

/* s2_proto 0x41a880: new; AddJamo: a key's Korean letter; Shift (or L1) turns seven of them into another */
/* s2_proto 0x530420: new; the letters and what Shift makes of them; 0x530421: the second of a pair */
void AddJamo(CSoftKeyboard *skb, u8 jamo, const CPad &pad)
{
	static const u8 c_arrShifted[7][2] =
	{
		{ 0x19, 0x17 }, { 0x01, 0x1c }, { 0x04, 0x1d }, { 0x10, 0x15 }, { 0x0b, 0x14 }, { 0x12, 0x16 }, { 0x03, 0x13 }
	};

	if (IsSkbShifted(pad))
	{
		for (u32 i = 0; i < 7; i++)
		{
			if (jamo == c_arrShifted[i][0])
			{
				jamo = c_arrShifted[i][1];
				break;
			}
		}
	}

	AddComposedChar(skb, jamo);
}

/* s2_proto 0x41a910: new; SwitchTargets: SELECT: between the message and the player's name */
void SwitchTargets(CSoftKeyboard *skb)
{
	if (!IsMsgPlayerMode())
		return;

	g_bSkbMsgPlayerActive = !g_bSkbMsgPlayerActive;
	SetInsertPtToEnd(skb);
}

/* s2_proto 0x41a960: new; ToggleMsgPlayer: the key MsgPlayer: to a message for a player, whose name is typed first, and back */
void ToggleMsgPlayer(CSoftKeyboard *skb)
{
	bool was_active = g_bSkbMsgPlayerActive;
	g_bSkbMsgPlayerActive = ToggleMsgPlayerMode(skb);
	g_pSkbMsgPlayerNode->SetActive(g_bSkbMsgPlayerActive);

	if (g_bSkbMsgPlayerActive || was_active)
		SetInsertPtToEnd(skb);

	SetTypedString(g_strSkbMsgPlayer, NULL);
}

/* s2_proto 0x41a9f0: new; AddComposedChar: a Korean letter joins the syllable before the insertion point or begins one; a letter that fits nowhere (or is none) is dropped */
void AddComposedChar(CSoftKeyboard *skb, u8 jamo)
{
	KorPatternStack composed;
	KorComposeResult result = ComposeJamo(composed, jamo);

	if (result.m_ok && !ApplyComposition(skb, composed, result.m_grown))
		ClearPending();
}

/* s2_proto 0x41aa70: new; ToggleAction2: the key Action2 */
void ToggleAction2(CSoftKeyboard *skb)
{
	bool was_active = g_bSkbMsgPlayerActive;
	g_bSkbMsgPlayerActive = false;
	g_pSkbMsgPlayerNode->SetActive(false);
	SetTypedString(g_strSkbMsgPlayer, NULL);

	if (was_active)
		SetInsertPtToEnd(skb);

	ToggleAction2Mode(skb);
}

/* s2_proto 0x41ab00: new; InsertPtRight: from the end of the first line to the start of the second */
void InsertPtRight(CSoftKeyboard *skb)
{
	if (g_iSkbInsertPt < CountChars(TextOf(InsertString())))
	{
		g_iSkbInsertPt++;
	}
	else if (g_iSkbInsertLine == 0 && HasSecondLine())
	{
		g_iSkbInsertPt = 0;
		g_iSkbInsertLine = 1;
	}

	PlaceCursor(skb);
	ClearPending();
}

/* s2_proto 0x41ace0: new; InsertPtLeft: from the start of the second line to the end of the first */
void InsertPtLeft(CSoftKeyboard *skb)
{
	if (g_iSkbInsertPt > 0)
	{
		g_iSkbInsertPt--;
	}
	else if (g_iSkbInsertLine != 0)
	{
		g_iSkbInsertLine = 0;
		g_iSkbInsertPt = CountChars(TextOf(g_strSkbUser));
	}

	PlaceCursor(skb);
	ClearPending();
}

/* s2_proto 0x41ae40: new; IsValidText: whether anything but spaces was typed */
bool IsValidText()
{
	std::string text = UserText();

	for (const char* p = text.c_str(); *p != '\0'; p += utf8_len(p))
	{
		u16 character = utf8_decode(p);

		/* s2 quirk not kept: the ELF looks up characters above 255 behind the table's end */
		if (character > 0xff || !isspace(character))
			return true;
	}

	return false;
}

/* s2_proto 0x41af80: new; InvalidateUserStrings: the menu's nodes are going */
void InvalidateUserStrings()
{
	g_pSkbUserNode = NULL;
	SetTypedString(g_strSkbUser, NULL);
	g_pSkbUserNode2 = NULL;
	SetTypedString(g_strSkbUser2, NULL);
	g_pSkbMsgPlayerNode = NULL;
	SetTypedString(g_strSkbMsgPlayer, NULL);
}

/* s2_proto 0x41b020: new; IsTextUnchanged: the text is what its UI variable already holds */
bool IsTextUnchanged()
{
	CUIVariable* variable = theUIVarManager.Find(GetTargetVarName(false));
	const char* old_text = variable != NULL && variable->type == ZRDR_STRING ? variable->string : NULL;

	return old_text != NULL && strcmp(old_text, UserText().c_str()) == 0;
}

/* s2_proto 0x41b150: new; FlushRomaji: ENTER first finishes a kana being typed in Latin letters (a last n), true. Never: nothing sets g_iSkbRomajiPending */
bool FlushRomaji(CSoftKeyboard *skb)
{
	if (g_iSkbRomajiPending <= 0)
		return false;

	if (g_iSkbKanaMode == 1)
	{
		const char* text = TextOf(InsertString());
		const char* last = g_iSkbInsertPt - 1 < 0 ? NULL : text + BytesOfChars(text, g_iSkbInsertPt - 1);

		if (last != NULL && utf8_decode(last) == 'n')
			Replace(0x3093, skb);
	}

	ClearPending();
	return true;
}

/* s2_proto 0x41b290: new; Clear: true when there was something to clear */
bool Clear(CSoftKeyboard *skb)
{
	bool had_text = HasText(TextOf(ActiveString()));
	SetText("", skb);
	SetInsertPt(0, skb, false);
	ClearPending();
	PlaySkbSound(SKB_SOUND_KEY_PRESS);
	return had_text;
}

/* s2_proto 0x41b360: new; ResetKanaMode */
void ResetKanaMode()
{
	g_iSkbKanaMode = 0;
}

/* s2_proto 0x41b370: new; ResetComposition */
void ResetComposition(CSoftKeyboard *skb)
{
	ClearPending();
}

/* s2_proto 0x41b380: new; Backspace: first the last letter of the syllable being composed, else the character */
void Backspace(CSoftKeyboard *skb)
{
	u16 rest = RemoveLastJamo();

	if (rest != 0)
		Replace(rest, skb);
	else if (InsertPtInText() < 1)
		ResetCursorFlash();
	else
		Delete(skb);

	PlaySkbSound(SKB_SOUND_KEY_PRESS);
}

/* s2_proto 0x41b480: new; StoreText: the text into its UI variables, then the menu's event, ON_SKB_APPLY2 in Action2's mode */
void StoreText(CGameMenu *menu)
{
	std::string text = UserText();
	*theUIVarManager.Add(GetTargetVarName(false), NULL, UIVL_TEMPORARY) = text.c_str();
	const char* name = GetTargetVarName(true);
	const char* player = TextOf(g_strSkbMsgPlayer);
	*theUIVarManager.Add(name, NULL, UIVL_TEMPORARY) = player != NULL ? player : "";
	menu->RunEventAnim(IsAction2Mode() ? ActionItem::ON_SKB_APPLY2 : ActionItem::ON_SKB_APPLY, text.c_str());
}

/* s2_proto 0x41b5f0: new; AddConvertedChar */
void AddConvertedChar(u16 character, bool upper, bool wide, CSoftKeyboard *skb)
{
	Insert(ConvertChar(character, upper, wide), skb);
}

/* s2_proto 0x41b620: new; Insert: at the insertion point; false, with the negative sound, when the text would be too long (FitsTextLimits) or too wide (SetText) */
static bool Insert(u16 character, CSoftKeyboard *skb)
{
	if (character == '"' && !AllowsDQuote())
		character = '\'';

	std::string bytes;
	utf8_append(bytes, character);
	std::string text = EditedText();
	int point = InsertPtInText();
	text.insert(BytesOfChars(text.c_str(), point), bytes);

	bool fits = FitsTextLimits(text, g_bSkbMsgPlayerActive) && SetText(text.c_str(), skb);

	if (!fits)
	{
		PlaySkbSound(SKB_SOUND_NEGATIVE);
		ResetCursorFlash();
		return false;
	}

	SetInsertPt(point + 1, skb, false);
	PlaySkbSound(SKB_SOUND_KEY_PRESS);
	return true;
}

/* s2_proto 0x41b920: new; SetInsertPt: `point` characters from the start. Between the two lines: at the end of the first, or with `strict` (after deleting) at the start of the second */
static void SetInsertPt(int point, CSoftKeyboard *skb, bool strict)
{
	int first = g_bSkbMsgPlayerActive ? -1 : CountChars(TextOf(g_strSkbUser));
	bool (*in_first)(int, int) = strict ? Less : LessEqual;
	g_iSkbInsertLine = HasSecondLine() && !in_first(point, first) ? 1 : 0;
	g_iSkbInsertPt = point - (g_iSkbInsertLine != 0 ? first : 0);
	PlaceCursor(skb);
}

/* s2_proto 0x41bb00: new; LessEqual */
static bool LessEqual(int a, int b)
{
	return a <= b;
}

/* s2_proto 0x41bb10: new; Less */
static bool Less(int a, int b)
{
	return a < b;
}

/* s2_proto 0x41bb20: new; SetInsertPtToEnd: of the last line */
static void SetInsertPtToEnd(CSoftKeyboard *skb)
{
	g_iSkbInsertLine = HasSecondLine() ? 1 : 0;
	g_iSkbInsertPt = CountChars(TextOf(InsertString()));
	PlaceCursor(skb);
}

/* s2_proto 0x41bcc0: new; SetText: a text into the edited string(s), broken after a space where it is wider than UserStringWidth; false (nothing changes) when that takes more lines than there are */
static bool SetText(const char *text, CSoftKeyboard *skb)
{
	CRenderableString &string = ActiveString();
	float font_scale = string.m_font != NULL ? string.m_font->m_scale_factor : 1.0f;
	std::vector<CSaferStr> lines;

	if (!WrapText(lines, text, string.m_font, true, string.m_scale * font_scale, (f32)(int)skb->m_userStringWidth))
		return false;

	int count = (int)lines.size();
	int max_lines = !g_bSkbMsgPlayerActive && skb->m_userStringLineHeight != 0.0f ? 2 : 1;

	if (count > max_lines)
		return false;

	SetTypedString(string, count != 0 ? lines[0].c_str() : "");

	if (!g_bSkbMsgPlayerActive)
		SetTypedString(g_strSkbUser2, count >= 2 ? lines[1].c_str() : "");

	return true;
}

/* s2_proto 0x41be90: new; CharSizeAt: the bytes of the edited text's character at a byte offset */
static int CharSizeAt(int offset)
{
	std::string text = EditedText();
	return (int)utf8_len(text.c_str() + offset);
}

/* s2_proto 0x530440: new; hiragana from 0x3041, katakana from 0x30a1; 0x530442: the first half-wide form */
static const SkbKana c_arrKana[86] =
{
	{ 0, 0xff67 }, { 1, 0xff71 }, { 0, 0xff68 }, { 1, 0xff72 }, { 0, 0xff69 }, { 1, 0xff73 }, { 0, 0xff6a }, { 1, 0xff74 },
	{ 0, 0xff6b }, { 1, 0xff75 }, { 1, 0xff76 }, { 2, 0 }, { 1, 0xff77 }, { 2, 0 }, { 1, 0xff78 }, { 2, 0 },
	{ 1, 0xff79 }, { 2, 0 }, { 1, 0xff7a }, { 2, 0 }, { 1, 0xff7b }, { 2, 0 }, { 1, 0xff7c }, { 2, 0 },
	{ 1, 0xff7d }, { 2, 0 }, { 1, 0xff7e }, { 2, 0 }, { 1, 0xff7f }, { 2, 0 }, { 1, 0xff80 }, { 2, 0 },
	{ 1, 0xff81 }, { 2, 0 }, { 0, 0xff6f }, { 1, 0xff82 }, { 2, 0 }, { 1, 0xff83 }, { 2, 0 }, { 1, 0xff84 },
	{ 2, 0 }, { 1, 0xff85 }, { 1, 0xff86 }, { 1, 0xff87 }, { 1, 0xff88 }, { 1, 0xff89 }, { 1, 0xff8a }, { 2, 0 },
	{ 3, 0 }, { 1, 0xff8b }, { 2, 0 }, { 3, 0 }, { 1, 0xff8c }, { 2, 0 }, { 3, 0 }, { 1, 0xff8d },
	{ 2, 0 }, { 3, 0 }, { 1, 0xff8e }, { 2, 0 }, { 3, 0 }, { 1, 0xff8f }, { 1, 0xff90 }, { 1, 0xff91 },
	{ 1, 0xff92 }, { 1, 0xff93 }, { 0, 0xff6c }, { 1, 0xff94 }, { 0, 0xff6d }, { 1, 0xff95 }, { 0, 0xff6e }, { 1, 0xff96 },
	{ 1, 0xff97 }, { 1, 0xff98 }, { 1, 0xff99 }, { 1, 0xff9a }, { 1, 0xff9b }, { 0, 0 }, { 1, 0xff9c }, { 1, 0 },
	{ 1, 0 }, { 1, 0xff66 }, { 1, 0xff9d }, { 1, 0 }, { 1, 0 }, { 1, 0 }
};

/* port: no symbol - in place in the ELF: the first character of the kana's alphabet, 0 for any other character */
static u16 KanaBase(u16 character)
{
	if (character >= 0x3041 && character <= 0x3094)
		return 0x3041;

	return character >= 0x30a1 && character <= 0x30f6 ? 0x30a1 : 0;
}

/* s2_proto 0x41bfc0: new; ConvertChar: a small letter (Latin 1 too) or small kana to the capital one, and between the half and the full width */
/* s2_proto 0x5305b0: new; punctuation with a half-wide form of its own; 0x5305b2: the first of those */
static u16 ConvertChar(u16 character, bool upper, bool wide)
{
	static const u16 c_arrHalfWide[8][2] =
	{
		{ 0x3001, 0xff64 }, { 0x3002, 0xff61 }, { 0x300c, 0xff62 }, { 0x300d, 0xff63 },
		{ 0x309b, 0xff9e }, { 0x309c, 0xff9f }, { 0x30fb, 0xff65 }, { 0x30fc, 0xff70 }
	};

	if (upper)
	{
		u16 capital = character - 0x20;

		if ((capital >= 'A' && capital <= 'Z') || (capital >= 0xc0 && capital <= 0xde && capital != 0xd7))
		{
			character = capital;
		}
		else
		{
			/* s2 quirk: a plain kana becomes the character in front of it when that is a small one: with
			 * Shift the big form turns into the small one. The first kana of an alphabet has none in front */
			u16 base = KanaBase(character);

			if (base != 0 && c_arrKana[character - base].m_kind == 1)
			{
				u16 previous = character - 1;

				if (c_arrKana[previous - KanaBase(previous)].m_kind == 0)
					character = previous;
			}
		}
	}

	if (wide)
	{
		if (character >= 0x21 && character <= 0x7e)
			character = character == '\\' ? 0xffe5 : character + 0xfee0; /* the yen sign */

		return character;
	}

	u16 base = KanaBase(character);

	if (base != 0)
	{
		if (base == 0x30a1 && c_arrKana[character - base].m_half != 0)
			character = c_arrKana[character - base].m_half;
	}
	else if (character >= 0x3001 && character <= 0x30fc)
	{
		for (u32 i = 0; i < 8; i++)
		{
			if (character == c_arrHalfWide[i][0])
				return c_arrHalfWide[i][1];
		}
	}
	else if (character >= 0xff01 && character <= 0xff5e)
	{
		character -= 0xfee0;
	}

	return character;
}

/* s2_proto 0x41c3c0: new; KeySpace: from here to KeyLetter: the USB keyboard's keys */
void KeySpace(CSoftKeyboard *skb)
{
	Add(' ', skb);
}

/* s2_proto 0x41c3d0: new; an empty function, called after InvalidateUserStrings; it has no name in the lists: guess */
void InvalidateUserStrings2()
{
}

/* s2_proto 0x41c3e0: new; KeyDigit: 1..9, 0 of the main block */
/* s2_proto 0x530630: new; plain */
/* s2_proto 0x530660: new; with Shift */
void KeyDigit(const KeyInput &in, CSoftKeyboard *skb)
{
	static const u32 c_arrPlain[10] = { '1', '2', '3', '4', '5', '6', '7', '8', '9', '0' };
	static const u32 c_arrShifted[10] = { '!', '@', '#', '$', '%', '^', '&', '*', '(', ')' };
	Add((u16)(in.m_shift != 0 ? c_arrShifted : c_arrPlain)[in.m_key - 0x1e], skb);
}

/* s2_proto 0x41c410: new; KeyPunct: the keys from backslash to slash */
/* s2_proto 0x530600: new; plain */
/* s2_proto 0x5305d0: new; with Shift */
void KeyPunct(const KeyInput &in, CSoftKeyboard *skb)
{
	static const u32 c_arrPlain[8] = { '\\', ']', ';', '\'', '`', ',', '.', '/' };
	static const u32 c_arrShifted[8] = { '|', '}', ':', '"', '~', '<', '>', '?' };
	Add((u16)(in.m_shift != 0 ? c_arrShifted : c_arrPlain)[in.m_key - 0x31], skb);
}

/* s2_proto 0x41c440: new; KeyDash */
void KeyDash(const KeyInput &in, CSoftKeyboard *skb)
{
	Add(in.m_shift != 0 ? '_' : '-', skb);
}

/* s2_proto 0x41c460: new; KeyLetter: `jamo`: the keyboard has Korean keys, the letters are those of the Korean layout. s2 quirk: they ignore Caps Lock */
void KeyLetter(const KeyInput &in, CSoftKeyboard *skb, bool jamo)
{
	char letter = (char)(in.m_key + 'a' - 4);

	if (jamo)
	{
		if (in.m_shift != 0)
			letter = (char)toupper(letter);

		AddComposedChar(skb, JamoFromLetter(letter));
		return;
	}

	Add(ConvertChar(letter, (in.m_shift != 0) != (in.m_capsLock != 0), false), skb);
}

/* s2_proto 0x41c510: new; WrapText: a text into lines not wider than `width`, broken only between words; false when a word is wider. `keep_spaces`: a word has the spaces after it, and a line break counts as a space; else a line begins with the space that did not end the line before, and \n ends a line. Also hudOpenHelpPopup's (0x4eae40 (s2)) */
bool WrapText(std::vector<CSaferStr> &lines, const char *text, C2DFont *font, bool keep_spaces, float scale, float width)
{
	if (text == NULL || *text == '\0')
		return true;

	/* s2 quirk not kept: the ELF looks up a byte above 127 in front of the isspace table's start, where
	 * strings lie: some bytes of longer UTF-8 characters count as spaces there and a line may break
	 * within a character */
	std::vector<SkbToken> tokens;

	if (keep_spaces)
	{
		SkbToken word = { SkbToken::WORD, text, NULL };
		tokens.push_back(word);

		for (text++; *text != '\0'; text++)
		{
			if (!isspace((u8)text[-1]) || isspace((u8)*text))
				continue;

			tokens.back().m_end = text;
			word.m_start = text;
			tokens.push_back(word);
		}

		tokens.back().m_end = text;
	}
	else
	{
		enum { START, IN_WORD, IN_SPACE };
		u8 state = START;

		for (;; text++)
		{
			char c = *text;
			bool new_line = c == '\n';
			bool space = !new_line && isspace((u8)c);
			bool word = c != '\0' && !new_line && !space;

			if (state == IN_WORD && !word)
				tokens.back().m_end = text;

			if (new_line || (state != IN_SPACE && space) || (state != IN_WORD && word))
			{
				SkbToken token = { (u8)(new_line ? SkbToken::NEW_LINE : space ? SkbToken::SPACE : SkbToken::WORD), text, NULL };
				tokens.push_back(token);
				state = new_line ? START : space ? IN_SPACE : IN_WORD;
			}

			if (c == '\0')
				break;
		}
	}

	return BuildLines(lines, tokens, font, scale, width);
}

/* s2_proto 0x41c8a0: new; GetPrefixWidth: the width of a string's first characters; it is set to them for the measuring and back */
static float GetPrefixWidth(C2DString *string, int count)
{
	const char* text = TextOf(*string);
	std::string whole = text != NULL ? text : "";
	std::string prefix = whole.substr(0, BytesOfChars(whole.c_str(), count));
	string->SetString(prefix.c_str(), true);
	string->UpdatePos();
	float width = string->m_length;
	string->SetString(whole.c_str(), true);
	string->UpdatePos();
	return width;
}

/* s2_proto 0x41ca20: new; BuildLines: as many tokens to a line as fit */
static bool BuildLines(std::vector<CSaferStr> &lines, const std::vector<SkbToken> &tokens, C2DFont *font, float scale, float width)
{
	u32 next = 0;

	while (next < tokens.size())
	{
		u32 first = next;
		const char* start = tokens[first].m_start;
		const char* end = start;
		bool more = true;

		while (more && next < tokens.size())
		{
			const SkbToken &token = tokens[next];

			if (token.m_type == SkbToken::NEW_LINE)
			{
				more = false;
				next++;
			}
			else if (token.m_type == SkbToken::SPACE)
			{
				next++;
			}
			else if (token.m_type == SkbToken::WORD)
			{
				std::string line(start, token.m_end - start);
				C2DString string;
				string.Load(scale, line.c_str(), font, 0.0f, 0.0f, false);
				string.UpdatePos();
				more = string.m_length <= width;

				if (more)
				{
					end = token.m_end;
					next++;
				}
				else if (next == first)
				{
					return false;
				}
			}
		}

		lines.resize(lines.size() + 1);
		lines.back().assign(start, end - start);
	}

	return true;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x54fea0: new; the static initialiser: the three strings */
/* s2_proto 0x530430: new; the string "" */
/* s2_proto 0x530421: new; the second letter of the first pair of AddJamo's table 0x530420 */
/* s2_proto 0x530442: new; the first half-wide form of c_arrKana */
/* s2_proto 0x5305b2: new; the first half-wide form of ConvertChar's punctuation 0x5305b0 */
/* s2_proto 0x5e20b0: new; the registration of g_strSkbMsgPlayer's destructor (compiler-made) */
/* s2_proto 0x5e20dc: new; a part of g_strSkbMsgPlayer (+0x1c) */
/* s2_proto 0x5e212c: new; a part of g_strSkbMsgPlayer (+0x6c) */
/* s2_proto 0x5e2180: new; the registration of g_strSkbUser's destructor (compiler-made) */
/* s2_proto 0x5e21ac: new; a part of g_strSkbUser (+0x1c) */
/* s2_proto 0x5e21fc: new; a part of g_strSkbUser (+0x6c) */
/* s2_proto 0x5e2250: new; the registration of g_strSkbUser2's destructor (compiler-made) */
/* s2_proto 0x5e227c: new; a part of g_strSkbUser2 (+0x1c) */
/* s2_proto 0x5e22cc: new; a part of g_strSkbUser2 (+0x6c) */
/* s2_proto 0x41cc80: new; library instance; std::basic_string<char>::basic_string */
/* s2_proto 0x41ccf0: new; library instance; std::basic_string<char>::assign */
/* s2_proto 0x41cd40: new; library instance; std::vector<SkbToken>::insert */
/* s2_proto 0x41d210: new; library instance; std::vector<SkbToken>::~vector */
/* s2_proto 0x41d280: new; library instance; std::vector<SkbToken>::clear */
/* s2_proto 0x530690: new; the string "vector::insert length error\n" */
/* s2_proto 0x5306b0: new; the string "Memory allocation failure" */
