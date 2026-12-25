#ifndef STATE_H
#define STATE_H

/* port: forward declarations for names this header uses */
class CZSealBody;

#include "gamez/zGame/zgame.h" /* CGameMenu: base of CLoadMenu */
#include "gamez/zUI/zui.h" /* CRenderableString (CLoadMenu) */
#include "gamez/zEntity/zentity.h" /* CEntityList (CEntityItr) */
/* @socom-skeleton decl 17CE3MissionPlayers */
/* SOCOM 2: the class is gone, with mpconfig.rdr (st_load.cpp) */
/* @socom-skeleton end 17CE3MissionPlayers */
/* @socom-skeleton decl 9CE3Config */
/* SOCOM 2: the class is gone, as the one above */
/* @socom-skeleton end 9CE3Config */
/* @socom-skeleton decl 10CEntityItr */
class CEntityItr
{
public:
	/* DWARF CEntityItr (8 bytes, st_exit.cpp): an entity-list position and how many places
	 * it has moved. Built inline by its users (port: this ctor). */
	CEntityList::iterator _it; /* +0x0 */
	s32 _iIdx;                 /* +0x4 */
	CEntityItr(CEntityList::iterator it) : _it(it), _iIdx(0) {}
	void Advance();
	CZSealBody * GetSeal() const;
	bool IsSeal() const;         /* 0x4b5e50 (s2), new in SOCOM 2 (st_exit.cpp) */
	bool IsNotSpectator() const; /* 0x4b5db0 (s2), new in SOCOM 2 (st_exit.cpp) */
};
/* @socom-skeleton end 10CEntityItr */
/* @socom-skeleton decl 9CLoadMenu */
class CLoadMenu : public CGameMenu
{
public:
	/* no DWARF; layout (3520 bytes) from CLoadState::Init (0x37f5a8, which constructs it
	 * inline), PrepControls (0x37fa30) and MyTick (0x37f940). In the release a bare CGameMenu
	 * (2192 bytes, CLoadState::Init 0x39b7ac (release) news that much and stores only the
	 * table at +0x88c): its vtable keeps CGameMenu's MyTick and PrepControls. */
	/* In the release m_bitmaps (5 CPlainBmp, +0x890), m_text (3 CRenderableString, +0xbb0) and
	 * m_pulseTime (+0xdb4) are removed (release: removed members): the loading screen's bitmaps went
	 * with PrepControls, the multiplayer lines with CLoadState::Tick's text, the pulse with MyTick */
	virtual ~CLoadMenu();
	virtual char * GetReaderFileName();
	virtual bool AllowSkbInput(); /* 0x4b9e20 (s2), new in SOCOM 2: no on-screen keyboard here */
};
/* @socom-skeleton end 9CLoadMenu */
/* port: no DWARF type. CExitState::Init (0x3208ec) news 2192 bytes (sizeof CGameMenu, its
 * vptr at +0x884) and sets the CExitMenu vtable (0x472fa0): the dtor 0x320670,
 * CGameMenu's MyTick and PrepControls, its own GetReaderFileName 0x321310. */
class CExitMenu : public CGameMenu
{
public:
	/* release 0x33b2a0: deviating; source unchanged; CGameMenu's table at +0x88c (was +0x884) */
	/* s2_proto 0x4b5a50: deviating; compiler only; CGameMenu's table at +0x8f4 */
	virtual ~CExitMenu() {} /* 0x320670: only ~CGameMenu */
	virtual char * GetReaderFileName();
	virtual bool AllowSkbInput(); /* 0x4b79a0 (s2), new in SOCOM 2: no on-screen keyboard here */
};
/* port: DWARF CMPExitMenu (2208 bytes, st_mpexit.cpp; no skeleton fence): the multiplayer
 * debrief menu (vtable 0x474850: dtor 0x3dcc00, CGameMenu's MyTick and PrepControls, its own
 * GetReaderFileName 0x3de100). CMPExitState::Init news it and sets m_gameover. */
class CMPExitMenu : public CGameMenu
{
public:
	bool m_gameover; /* +0x890 the last round: the final screen; +0x900 (s2) */
	CMPExitMenu() : m_gameover(false) {}
	/* release 0x3fb970: deviating; source unchanged; CGameMenu's table at +0x88c (was +0x884) */
	/* s2_proto 0x4e3750: deviating; compiler only; CGameMenu's table at +0x8f4 */
	virtual ~CMPExitMenu() {} /* 0x3dcc00: only ~CGameMenu */
	virtual char * GetReaderFileName();
	virtual bool AllowSkbInput(); /* 0x4e5f20 (s2), new in SOCOM 2: no on-screen keyboard here */
};
#endif
