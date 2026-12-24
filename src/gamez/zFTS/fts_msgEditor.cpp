/* CMsgEditor, new in SOCOM 2: the line in which a player types a message to another one ("/w name text"),
 * a dark box with the text over it. The mission has one (CMission::m_msg_editor): ftsTickKeyboard feeds it
 * the keyboard's characters, the HUD shows it. */
#include "zfts.h"
#include "gamez/zNetwork/znet.h" /* theLobby */
#include "gamez/zSeal/zseal.h"

/* 0x557e10 .. 0x557e34 (s2), in order. guess: the names */
static f32 g_fMsgEditBkgTrans = 76.800004f /* 0x4299999a */; /* the box's opacity while there is text */
static f32 g_fMsgEditBkgFade = 200.0f; /* per second */
static f32 g_fMsgEditLeft = 25.0f;
static f32 g_fMsgEditTop = 338.0f;
static f32 g_fMsgEditRight = 615.0f;
static f32 g_fMsgEditBottom = 360.0f;
static f32 g_fMsgEditTextTrans = 100.0f;
static f32 g_fMsgEditTextFade = 200.0f; /* per second */
static f32 g_fMsgEditMarginY = 6.0f;
static f32 g_fMsgEditMarginX = 3.0f;

/* 0x559424, 0x559428 (s2): where the text stands, set by the unit's start-up function */
static f32 g_fMsgEditTextX = g_fMsgEditLeft + g_fMsgEditMarginX;
static f32 g_fMsgEditTextY = g_fMsgEditBottom - g_fMsgEditMarginY;

/* the text as it stands on the screen (inline). guess: the name */
static const char* GetText(const C2DString& string)
{
	return string.m_string + string.m_firstCharPos;
}

/* s2_proto 0x23fcf0: new; a text to the player of that name: the message queue shows it, or says that he is not to be had (himself, another team, only one of the two alive, only one a spectator). A name that nobody here has goes to the lobby like the others */
void CMsgEditor::SendToPlayer(const char* name, const char* text)
{
	if (name == NULL || text == NULL)
		return;

	CEntity* entity = CEntity::m_list.GetEntity(name);
	bool send = true;

	if (entity != NULL)
	{
		CZSealBody* player = ftsGetPlayer();

		if (player == entity || (entity->m_team & player->m_team) == 0 || player->m_isAlive != entity->m_isAlive
			|| CZPersonaState::IsSpectator(player) != CZPersonaState::IsSpectator((CZSealBody*)entity))
		{
			char message[128];

			send = false;
			sprintf(message, ":: Player \"%s\" is unavailable", name);
			theMission.m_messenger.Add_Message(message, 2, false, 0, 0.0f);
		}
	}

	if (send)
	{
		theLobby.SendChat(text, name);
		theMission.m_messenger.Add_Message(text, 0, false, 0, 0.0f);
	}
}

/* s2_proto 0x23fe40: new */
void CMsgEditor::SetMaxLength(int length)
{
	if (length < 5)
		length = 5;

	m_max_length = length;

	if (m_max_length > 100)
		m_max_length = 100;
}

/* s2_proto 0x23fe70: new; what follows "/w": a space, the name (in quotation marks if it has spaces), the text. Whether there was a name and a text */
bool CMsgEditor::SendMessage(const char* text)
{
	bool sent = false;

	if ((text != NULL ? strlen(text) : 0) < 2 || text[0] != ' ')
		return false;

	char* copy = _zstrdup(text + 1, "fts_msgEditor.cpp", 383);
	u32 length = strlen(copy);
	u32 i = 0;
	char* name = NULL;
	char* message = NULL;

	if (copy[0] == '"')
	{
		for (i = 1; i < length && name == NULL;)
		{
			if (copy[i] == '"')
			{
				copy[i++] = '\0';

				if (strlen(copy) != 0)
					name = copy + 1;
			}
			else
				i++;
		}
	}
	else
	{
		while (i < length && name == NULL)
		{
			if (copy[i] == ' ')
			{
				copy[i++] = '\0';

				/* after a second space at the start this stays 0 for good: no name */
				if (strlen(copy) != 0)
					name = copy;
			}
			else
				i++;
		}
	}

	if (name != NULL)
	{
		while (i < length && message == NULL)
		{
			if (copy[i] == ' ')
				i++;
			else
				message = copy + i;
		}
	}

	if (name != NULL && message != NULL)
	{
		char line[256] = "unknown";

		sent = true;
		sprintf(line, "<%s> %s", ftsGetPlayer()->m_display_name, message);
		SendToPlayer(name, line);
	}

	if (copy != NULL)
		_zfree(copy, "fts_msgEditor.cpp", 482);

	return sent;
}

/* s2_proto 0x2400b0: new; the line is done: "/w name text" is sent, anything else is thrown away */
void CMsgEditor::OnEnter()
{
	const char* text = GetText(m_text);
	s32 length = text != NULL ? strlen(text) : 0;

	if (length > 0)
	{
		char word[8] = "xxxx";

		text = GetText(m_text);

		if (text[0] == '/')
		{
			s32 i = 1;
			s32 count = 0;
			bool done = false;
			char* out = word;

			/* a command that ends the line keeps the filling behind it, so "/w" alone is not one */
			while (i < length && !done)
			{
				if (text[i] == ' ' || text[i] == '\0' || count > 6)
				{
					*out = '\0';
					done = true;
				}
				else
				{
					*out++ = text[i++];
					count++;
				}
			}

			if (strlen(word) != 0 && strcasecmp(word, "w") == 0)
				SendMessage(text + i);
		}
	}

	ClearText();
}

/* s2_proto 0x2401f0: new */
void CMsgEditor::ClearText()
{
	m_text.SetString(NULL, true);
	m_text.UpdatePos();
}

/* s2_proto 0x240230: new; the last character */
void CMsgEditor::DeleteCharacter()
{
	const char* text = GetText(m_text);
	s32 length = text != NULL ? strlen(text) : 0;

	if (length > 0)
	{
		char buffer[112];

		strcpy(buffer, text);
		buffer[length - 1] = '\0';
		m_text.SetString(buffer, true);
		m_text.UpdatePos();
	}
}

/* s2_proto 0x2402c0: new; while the text is narrower than the box and shorter than the limit */
void CMsgEditor::AddCharacter(char character)
{
	const char* text = GetText(m_text);
	s32 length = text != NULL ? strlen(text) : 0;

	if (m_text.m_length < g_fMsgEditRight - g_fMsgEditLeft - 4.0f * g_fMsgEditMarginX && length < m_max_length - 2)
	{
		char buffer[112];

		if (length > 0)
			strcpy(buffer, text);

		buffer[length] = character;
		buffer[length + 1] = '\0';
		m_text.SetString(buffer, true);
		m_text.UpdatePos();
	}
}

/* s2_proto 0x2403b0: new; box and text fade in while there is text and out without */
void CMsgEditor::Tick(f32 dT)
{
	const char* text = GetText(m_text);

	if (text != NULL && strlen(text) != 0)
	{
		if (m_background_trans < g_fMsgEditBkgTrans)
		{
			m_background_trans += dT * g_fMsgEditBkgFade;

			if (!(m_background_trans <= g_fMsgEditBkgTrans))
				m_background_trans = g_fMsgEditBkgTrans;

			m_background.SetTrans(m_background_trans);
		}

		if (m_text_trans < g_fMsgEditTextTrans)
		{
			m_text_trans += dT * g_fMsgEditTextFade;

			if (!(m_text_trans <= g_fMsgEditTextTrans))
				m_text_trans = g_fMsgEditTextTrans;

			m_text.SetTrans(m_text_trans);
		}
	}
	else
	{
		if (!(m_background_trans <= 0.0f))
		{
			m_background_trans -= dT * g_fMsgEditBkgFade;

			if (m_background_trans < 0.0f)
				m_background_trans = 0.0f;

			m_background.SetTrans(m_background_trans);
		}

		if (!(m_text_trans <= 0.0f))
		{
			m_text_trans -= dT * g_fMsgEditTextFade;

			if (m_text_trans < 0.0f)
				m_text_trans = 0.0f;

			m_text.SetTrans(m_text_trans);
		}
	}
}

/* s2_proto 0x240560: new */
void CMsgEditor::UnInit()
{
	m_text.ClearAndWipe();
	clear();
}

/* s2_proto 0x2405c0: new */
void CMsgEditor::Clear()
{
	m_text.ClearAndWipe();
	m_background_trans = 0.0f;
	m_text_trans = 0.0f;
}

/* s2_proto 0x240600: new; the box: right and bottom go in where Load takes a width and a height (kept) */
void CMsgEditor::Init(C2DFont* font)
{
	m_background_trans = 0.0f;
	m_text_trans = 0.0f;

	m_text.Load(0.80000002f /* 0x3f4ccccd */, NULL, font, g_fMsgEditTextX, g_fMsgEditTextY, true);
	m_text.SetTrans(m_text_trans);
	m_text.m_color.x = 100.0f;
	m_text.m_color.y = 100.0f;
	m_text.m_color.z = 20.0f;

	m_background.Load(g_fMsgEditLeft, g_fMsgEditTop, g_fMsgEditRight, g_fMsgEditBottom, NULL);
	m_background.SetHasTexture(false);
	m_background.SetTrans(m_background_trans);
	m_background.SetColor(0.0f, 0.0f, 0.0f);

	push_back(&m_background);
	push_back(&m_text);
}

/* s2_proto 0x240720: new */
CMsgEditor::~CMsgEditor()
{
}

/* s2_proto 0x2407b0: new */
CMsgEditor::CMsgEditor()
{
	m_background_trans = 0.0f;
	m_text_trans = 0.0f;
	m_max_length = 5;
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x50aaf0: new; the string "unknown" */
/* s2_proto 0x51cb40: new; the string ":: Player \"%s\" is unavailable" */
/* s2_proto 0x51cb60: new; the string "fts_msgEditor.cpp" */
/* s2_proto 0x51cb78: new; the string "<%s> %s" */
/* s2_proto 0x557e38: new; the string "xxxx" */
/* s2_proto 0x51cb80: new; the string "w": the command "/w" */
/* s2_proto 0x54b1e0: new; the start-up code: the table of the messages' texts (0x400 bytes) and the text's place */
/* s2_proto 0x553d90: new; CMsgEditor's vtable */
/* s2_proto 0x557e10: new; g_fMsgEditBkgTrans, 76.8 */
/* s2_proto 0x557e14: new; g_fMsgEditBkgFade, 200 */
/* s2_proto 0x557e18: new; g_fMsgEditLeft, 25 */
/* s2_proto 0x557e1c: new; g_fMsgEditTop, 338 */
/* s2_proto 0x557e20: new; g_fMsgEditRight, 615 */
/* s2_proto 0x557e24: new; g_fMsgEditBottom, 360 */
/* s2_proto 0x557e28: new; g_fMsgEditTextTrans, 100 */
/* s2_proto 0x557e2c: new; g_fMsgEditTextFade, 200 */
/* s2_proto 0x557e30: new; g_fMsgEditMarginY, 6 */
/* s2_proto 0x557e34: new; g_fMsgEditMarginX, 3 */
/* s2_proto 0x559424: new; g_fMsgEditTextX */
/* s2_proto 0x559428: new; g_fMsgEditTextY */
/* s2_proto 0x58da98: new; the record that destroys the table of the texts at the program's end */
/* s2_proto 0x58dab0: new; the table of the messages' texts */
