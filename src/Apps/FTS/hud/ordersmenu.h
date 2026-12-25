#pragma once

/* SOCOM 2's menu of orders to the team (ordersmenu*.cpp); it stands in for SOCOM 1's OrdersMenu,
 * C2DOrderItem, CSubMenu and CMD_TABLE. No debug data tells a member's name: every member name here
 * is a guess (the classes' and functions' names are the accepted ones). Offsets are the target's */

#include <vector>
#include "gamez/zTwoD/ztwod.h"

class CZSealBody;
class CPad;
class CSnd;
class CNodeAction;
enum FT_COMMAND : unsigned char; /* zai.h */
class OrdersMenuItem;

/* an order: what an item of the menu runs and what decides whether it is shown. The execute
 * callback's answer: false, done, and the menu shuts; true, step into the item's children. The test
 * callback's: true, the item is hidden. A name of the command table finds it (CommandCache::Find) */
typedef bool (*ORDER_CALLBACK)(CZSealBody* seal, int arg);

struct CommandRecord /* 112 bytes (0x70 at 0x4eee8c (s2)) */
{
	CommandRecord();

	char m_name[96];             /* +0x00 (s2) */
	ORDER_CALLBACK m_execute;    /* +0x60 (s2) */
	ORDER_CALLBACK m_test;       /* +0x64 (s2) */
	int m_execute_arg;           /* +0x68 (s2) */
	int m_test_arg;              /* +0x6c (s2) */
};

class CommandCache
{
public:
	CommandCache(const char* name);
	~CommandCache();

	CommandRecord* Find(const char* name);
	CommandRecord* Add(const char* name, ORDER_CALLBACK execute, int execute_arg, ORDER_CALLBACK test, int test_arg);

	const char* GetName() const { return m_name; }

	std::vector<CommandRecord*> m_records; /* +0x00 (s2) */
	char m_name[64];                       /* +0x0c (s2); 64 to 68 bytes: the destructor's record follows at +0x50 */
};

/* the unfolding of one column of the menu: Tick moves m_progress by m_direction, 0 to 1 */
struct ColumnAnim /* 8 bytes */
{
	ColumnAnim();

	f32 m_direction; /* +0x00 (s2); 1 open, -1 shut */
	f32 m_progress;  /* +0x04 (s2) */
};

class OrdersMenuSounds
{
public:
	enum ORDERS_SOUND : u8
	{
		SOUND_SLIDE,    /* .TCM_SLIDE */
		SOUND_SELECT,   /* .TCM_SELECT */
		SOUND_COMPLETE  /* .TCM_SELECT too */
	};

	OrdersMenuSounds();

	void Load();
	void Reset();
	void Play(u8 which);

	bool m_loaded;     /* +0x00 (s2) */
	CSnd* m_complete;  /* +0x04 (s2) */
	CSnd* m_slide;     /* +0x08 (s2) */
	CSnd* m_select;    /* +0x0c (s2) */
};

/* an item of the menu and, by its base, the list of its children; the menu itself is the root */
class OrdersMenuItem : public std::vector<OrdersMenuItem*> /* 1856 bytes (0x740 at 0x4f4db4 (s2)) */
{
public:
	OrdersMenuItem();
	~OrdersMenuItem();

	bool UpdateHidden(bool recurse);
	void HideChildren();
	C2D* Get2D() { return &m_2d; }
	int FindChildren(const char* label, std::vector<OrdersMenuItem*>* found, bool recurse);
	OrdersMenuItem* AddChild(OrdersMenuItem* child);
	void DeleteChildren();
	void RemoveChild(OrdersMenuItem* child);

	void SetDescription(const char* text);
	void SetName(const char* name);
	void SetLabel(const char* text, int maxChars);
	void SetCommand(CommandRecord* command);

	void StartTimer(f32 seconds);
	void TickTimers(f32 dT);
	bool IsTimerRunning() const { return !m_timer_done; }
	/* no symbol: in line everywhere */
	const char* GetLabel() const { return m_label.m_string + m_label.m_firstCharPos; }

	OrdersMenuItem* m_parent;     /* +0x0c (s2) */
	CommandRecord* m_command;     /* +0x10 (s2) */
	C2D m_2d;                     /* +0x14 (s2); holds the five below */
	C2DBitmapPoly m_left;         /* +0x30 (s2) */
	C2DBitmapPoly m_right;        /* +0x220 (s2); fades out to the right */
	C2DBitmapPoly m_arrow;        /* +0x410 (s2); shown when there are children */
	C2DString m_label;            /* +0x600 (s2) */
	char* m_name;                 /* +0x694 (s2); what the player says */
	C2DString m_description;      /* +0x698 (s2); the help text */
	int m_unknown_72c;            /* +0x72c (s2); set to -1 by the constructor and the destructor, read by nothing */
	bool m_hidden;                /* +0x730 (s2) */
	f32 m_timer;                  /* +0x734 (s2) */
	bool m_timer_done;            /* +0x738 (s2) */
	bool m_voice_only;            /* +0x739 (s2); never drawn nor chosen with the buttons */
	CNodeAction* m_node_action;   /* +0x73c (s2) */
};

class OrdersMenuState
{
public:
	enum ORDERS_STATE : u8
	{
		STATE_OPENING,      /* 0 */
		STATE_OPEN,         /* 1 */
		STATE_CLOSING,      /* 2; after an order */
		STATE_CLOSING_FAST, /* 3 */
		STATE_CLOSED,       /* 4 */
		STATE_TALK,         /* 5; network game: the button held, the voice channel open */
		STATE_LISTEN        /* 6; single player: the button held, the word recognizer listens */
	};

	OrdersMenuState() { m_state = STATE_CLOSED; }
	void Set(u8 state);

	u8 m_state; /* +0x00 (s2) */
};

class OrdersMenu : public OrdersMenuItem
{
public:
	enum ORDERS_MODE
	{
		MODE_SINGLE,
		MODE_NETWORK,
		MODE_SPECTATOR
	};

	OrdersMenu();
	~OrdersMenu();

	/* ordersmenu.cpp */
	void Init();
	void ReInit_Init();
	void ReInit_Uninit();
	void Clear();
	void Tick(f32 dT);
	void AddInputDelay(f32 seconds);
	OrdersMenuItem* GetItemAtDepth(u32 depth);
	OrdersMenuItem* GetCurrentItem();
	void SetCache(CommandCache* cache);
	static OrdersMenuItem* AddItem(CommandRecord* command, const char* parent, const char* label, const char* name,
		const char* description, bool voice_only);
	static void AddCommandItem(const char* command, const char* parent, const char* label, const char* name,
		const char* description, bool voice_only);
	static void BuildNodeActionItems();

	/* ordersmenu_setup.cpp */
	void Setup(int mode);
	static void AddUnitCommands(FT_COMMAND command);
	static void BuildCommandTables();

	/* ordersmenu_input.cpp */
	void HandlePad(CPad* pad, f32 dT);
	void HandlePadOpen(CPad* pad, f32 dT);
	void HandlePadClosed(CPad* pad, f32 dT);
	void TickPushToTalk(f32 dT);
	bool OnRecoCmd(const char* word);
	void Enable();
	void Disable(bool blink);
	void GoToRoot();
	void HighlightNext();
	u32 NextSelectable(OrdersMenuItem* item);
	u32 PrevSelectable(OrdersMenuItem* item);

	/* ordersmenu_draw.cpp */
	void RefreshDisplay(f32 dT);
	void LayoutColumn(f32 x, f32 spread, f32 blink, OrdersMenuItem* current, u32 depth, bool no_arrows);
	void ResetColumn(OrdersMenuItem* current);
	bool SlideColumn(f32 dT, OrdersMenuItem* current, bool out);
	void LayoutHelpBox(OrdersMenuItem* current);
	bool FadeHelpBox(f32 dT, OrdersMenuItem* current, bool in);

	OrdersMenuState m_state;          /* +0x740 (s2) */
	std::vector<u32> m_path;          /* +0x744 (s2); the chosen child's number, column by column */
	CommandCache* m_cache;            /* +0x750 (s2) */
	char m_cache_name[96];            /* +0x754 (s2); at most 108 bytes */
	C2DBitmapPoly m_help_screen;      /* +0x7c0 (s2); darkens the picture's left side */
	C2DBitmapPoly m_help_left;        /* +0x9b0 (s2) */
	C2DBitmapPoly m_help_right;       /* +0xba0 (s2) */
	f32 m_help_fade;                  /* +0xd90 (s2); the help text's, 0 to 1 */
	f32 m_help_direction;             /* +0xd94 (s2) */
	f32 m_unknown_d98;                /* +0xd98 (s2); set to 0 by the constructor, read by nothing */
	f32 m_pulse;                      /* +0xd9c (s2); the chosen item's colour, 0 to 1 */
	f32 m_pulse_direction;            /* +0xda0 (s2) */
	f32 m_input_delay;                /* +0xda4 (s2) */
	OrdersMenuSounds m_sounds;        /* +0xda8 (s2) */
	f32 m_time;                       /* +0xdb8 (s2); since the menu opened or the button was let go */
	bool m_released;                  /* +0xdbc (s2); the menu button was up since the last push-to-talk */
	bool m_shutdown;                  /* +0xdbd (s2); the next Tick with a dead player shuts the menu (0x4f4744) */
	bool m_blink;                     /* +0xdbe (s2); an order was given: its column blinks before it goes */
	f32 m_blink_time;                 /* +0xdc0 (s2) */
	f32 m_hold_time;                  /* +0xdc4 (s2) */
	f32 m_hold_max;                   /* +0xdc8 (s2) */
	C2DBitmapPoly m_talk;             /* +0xdd0 (s2); action_talk.tif, while the word recognizer listens */
	C2DBitmapPoly m_talk_level;       /* +0xfc0 (s2) */
	C2DBitmapPoly m_talk_bar;         /* +0x11b0 (s2) */
};

/* no symbol: in line everywhere; guess: the name. NULL (the file is missing) draws the shape without a picture */
inline void SetPolyTexture(C2DBitmapPoly& poly, zdb::CTexture* texture)
{
	poly.m_texture = texture;
	poly.m_tris[0].m_texture = texture;
	poly.m_tris[1].m_texture = texture;
	poly.SetHasTexture(texture != NULL);
}

/* ordersmenu_actions.cpp */
void SetCurrentItem(OrdersMenuItem* item);
void ClearCurrentItem();
bool StepIn(CZSealBody* seal, OrdersMenuItem* item);
void StepOut(OrdersMenuItem* item);

enum { ORDERS_COLUMNS = 8 };

extern OrdersMenu theOrdersMenu;                  /* 0x606ca0 (s2) */
extern ColumnAnim g_ColumnAnims[ORDERS_COLUMNS];  /* 0x606b50 (s2) */
extern CommandCache g_mpCache;                    /* 0x608050 (s2) */
extern CommandCache g_spCache;                    /* 0x6080b0 (s2) */
