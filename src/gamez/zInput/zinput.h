#ifndef ZINPUT_H
#define ZINPUT_H

/* port: forward declarations for names this header uses */
class CIOPManager;
class CPnt3D;
class CZSealBody;
#include "gamez/zSystem/zsys.h"
#include "gamez/zUtil/zutil.h" /* CIOPManager::RebootPhase/RebootMode */

#include <libpad2.h> /* scePad2ButtonState (Sony EE libpad2; port: compat/include/libpad2.h) */
#include <map>
/* @socom-skeleton decl forward */
/* STUN_TYPE: declared by gamez/zSeal/zseal.h, included below before CRemoteCtrl (its only use here) */
/* @socom-skeleton end forward */

class CInput;
class CPad;
class CKeyboard;
class CValve;
class CMouse;

/* pad_dt is file-local in zin_main.cpp (LOCAL symbol) */

enum KEY_STATE : unsigned char /* DWARF byte_size 1 (CPad::m_state, UpdateButton 0x219850 stores bytes) */
{
	KEY_UP,
	KEY_FALLING,
	KEY_DOWN,
	KEY_RISING
};

enum class PAD_BUTTON : unsigned char /* DWARF byte_size 1 */
{
	PAD_START,
	PAD_SELECT,
	PAD_RIGHT,
	PAD_LEFT,
	PAD_UP,
	PAD_DOWN,
	PAD_TRIANGLE,
	PAD_CIRCLE,
	PAD_SQUARE,
	PAD_CROSS,
	PAD_TRIGGER_R1,
	PAD_TRIGGER_R2,
	PAD_TRIGGER_L1,
	PAD_TRIGGER_L2,
	PAD_RIGHT_STICK,
	PAD_LEFT_STICK,
	PAD_MAX_BUTTONS
};

void InitKeyreadStuff();
void UninitKeyreadStuff();
bool IsKeyboardConnected();

class CStickType
{
	friend class CPad;
private:
	f32 m_minStickVelocity;
	f32 m_absoluteDeadZone;
	f32 m_velocityDeadZone;
	f32 m_valueForConstant;
	f32 m_valueForN;

	bool m_velocitySeparate;
	bool m_deadZoneSeparate;

	f32 m_minZeroVelocityTime;

	bool m_normalize;
	bool m_dilate;

public: /* the new members: zAnim's stick preset reads m_inertia inline (0x1ec of the pad) */
	bool m_doInertia;     /* release: new member; +0x1e (stick 1 only: ReadControlFile 0x21f124 (release)); with m_responseCurve, CPad::Tick's inertia step for the axis; name: the user's decision, row M127 */
	f32 m_inertia;            /* release: new member; +0x20, 1.0 by default (0x21f0bc, 0x21f120 (release)); SetPreset sets it, CStickInertiaTuner writes 1 - value (zUI); the larger, the slower an axis follows the stick (CPad::Tick 0x21e654 (release)); name: the user's decision, row M128 */
	bool m_responseCurve[2];  /* release: new member; +0x24 / +0x25, x and y (stick 1 only, 0x21f128 (release)): the axis takes the response curve and the inertia step (CPad::Tick 0x21e21c, 0x21e63c (release)); name: the user's decision, row M129 */
	/* 40 bytes in the release, was 32 (the CPad array stride, 0x21f620 (release)) */
	/* @socom-skeleton decl 10CStickType */
public:
	void ReadControlFile(int);
	/* @socom-skeleton end 10CStickType */
};

class CInput
{
public:
	// Disallow construction of a purely static class
	CInput() = delete;

	static int Init(); /* 0x24d664 (s2): returns 0; nobody reads it */
	static void Uninit();
	static void Tick(f32 dT);
	static CPad* CreatePad(u32 slot);
	static void DeletePad(u32 slot);
	static void Flush();
	static int OpenPadIO();
	static void ClosePadIO();
	static bool m_init;

	static CPad* m_pads[1]; /* SOCOM 2: one pad (was 2) */
	static CKeyboard* m_keyboard;
	/* @socom-skeleton decl 6CInput */
public:
	static bool IOPRebootHandler(CIOPManager::RebootPhase, CIOPManager::RebootMode, void *);
	/* @socom-skeleton end 6CInput */
};

class CPad
{
public:
	CPad() { }
	/* constructor: the binary has only __ct__4CPadFii, declared below */

	void SetButtonState(PAD_BUTTON button, KEY_STATE state);

	/* release 0x20de70 (an out-of-line copy emitted in zFTS's fts_controller.cpp, marked there;
	 * name: the user's decision, row 53): the button's state */
	KEY_STATE GetButtonState(PAD_BUTTON button) const { return m_state[(u8)button]; }

	/* SOCOM 2: with `settle` (the constructor's) three more ticks first, a frame apart. guess: the name */
	void Flush(bool settle);
	
	void Tick(f32 delta);

	bool GetTwoButtons(PAD_BUTTON button1, PAD_BUTTON button2);
	/* IsOpen: the binary has only IsOpen__4CPadCFv (const), declared below */

	/* SOCOM 2: 724 bytes (was 500), in this order (offsets: SOCOM 2's). The pad goes through
	 * libpad2 now: the port / slot pair is the socket's parameters, m_open the socket's number, the
	 * read data the library's own record. Gone with libpad: m_port, m_slot, m_DmaBuf, m_InData,
	 * m_Data, m_AnalogLeft, m_AnalogRight, m_Id, m_ExId, m_actuator, m_NumActuators, m_DataIsGood,
	 * m_ActAlign, m_RotationVibration, m_RotationSpeed, m_ControlNum, m_Consuption. */
	bool m_IsAnalog;         /* +0x0 */

	KEY_STATE m_state[16];   /* +0x1 */
	f32 m_pressure[16];      /* release: new member; +0x24, each button's pressure 0..1 (the pad's pressure byte / 255, UpdateButton 0x21d690 (release)), cleared by Flush (0x21f468 (release)); name: the user's decision, row M130. +0x14 (s2) */
	u8 m_singleClick[16];    /* +0x54; not accessed */
	u8 m_doubleClick[16];    /* +0x64; not accessed */
	f32 m_click[16];         /* +0x74 click timers: -1 single, -2 double, -3 consumed */

	u8 m_ActData[2];         /* +0xb4 the small motor (0 / 1), +0xb5 the big one (0..255); was 6 bytes */

	/* guess: the names of the six members that follow (s2) */
	scePad2SocketParam m_SocketParam;  /* +0xb8 */
	s32 m_socket;            /* +0xd8 scePad2CreateSocket's result; -1: closed */
	s32 m_State;             /* +0xdc scePad2GetState */
	s32 m_Phase;             /* +0xe0 0: read the profiles, 1: read the pad */
	scePad2ButtonState m_ButtonState;  /* +0xe4 */
	u8 m_VibProfile[20];     /* +0x1e4 sceVibGetProfile; the first byte is 0 without motors */
	u8 m_ButtonProfile[20];  /* +0x1f8 scePad2GetButtonProfile; not read */

	bool m_swapSticks;       /* +0x20c */

	f32 m_LeftStick[2];      /* +0x210 */
	f32 m_RightStick[2];     /* +0x218 */
	f32 m_LeftStickDilated[2];  /* +0x220 */
	f32 m_RightStickDilated[2]; /* +0x228 */
	f32 m_inertiaStick[4];   /* release: new member; +0x138, each axis's value after the last inertia step (left x, y, right x, y), zeroed by the constructor (0x21f5b8 (release)), kept by Tick (0x21e70c (release)); name: the user's decision, row M131. +0x230 (s2) */

	u8 m_lastStickRaw[4];    /* +0x240 left x, y, right x, y (was right first) */
	f32 m_lastStickVal[4];   /* +0x244 */
	f32 m_maxStick[4];       /* +0x254 */
	f32 m_minStick[4];       /* +0x264 (DWARF m_minStick) */
	f32 m_deadTime[4];       /* +0x274 */

	CStickType m_stickType[2]; /* +0x284 */
	/* @socom-skeleton decl 4CPad */
public:
	CPad(int, int);
	bool IsOpen() const;
	~CPad();
	void SetSensitivity(int, float);
	float GetSensitivity(int);
	void SetDeadZone(int, float);
	float GetDeadZone(int);
	void SetPreset(int, int);
	void CheckStickVelocity(float &, float &, int);
	void Dilate(float &, float &, int);
	bool GetDoubleClick(PAD_BUTTON); /* port: bool (0x219a00 returns 0/1) */
	void UpdateButton(PAD_BUTTON, unsigned int, float); /* release: the button's pressure (0..255) as a third argument (f12, Tick 0x21e864 (release)) */
	/* @socom-skeleton end 4CPad */
};
/* @socom-skeleton decl 6CCheat */
/* the cheat system (CCheat, CCheatList) is gone in the release: zin_cheats.cpp */
/* @socom-skeleton end 6CCheat */
/* @socom-skeleton decl 9CKeyboard */
class CKeyboard
{
public:
	CKeyboard();
	~CKeyboard();
	void Tick(float);
	u8 m_unknown0; /* +0x0: cleared by the ctor 0x21bf10, never read */
};
/* GetKeyReadThisFrame's result (zin_keyboard.cpp 0x21bc20; the soft keyboard's). No DWARF;
 * names from the statics it copies. */
struct KeyInput
{
	u8 m_key;           /* +0x0: the key code to type this frame (USB usage id), or 0 */
	int m_shift;        /* +0x4 */
	int m_ctrl;         /* +0x8 */
	int m_alt;          /* +0xc */
	int m_appleOrStart; /* +0x10 */
	int m_capsLock;     /* +0x14 */
	int m_numLock;      /* +0x18 */
	int m_anyDown;      /* +0x1c: any key held */
};
/* @socom-skeleton end 9CKeyboard */

/* CSealCtrl: base of CRemoteCtrl. Included after this header's own declarations because the
   zseal.h chain (zui.h -> ztwod.h) includes this header again. */
#include "gamez/zSeal/zseal.h"
/* @socom-skeleton decl 11CRemoteCtrl */
class CRemoteCtrl : public CSealCtrl
{
public:
	/* no ctor symbol: CreateRemoteSeal 0x289480 inlines it (CSealCtrl's ctor, the vtable, the
	 * fade values) */
	CRemoteCtrl() { m_fade_min = 0.00100000005f /* 0x3a83126f */; m_fade_time = 2.0f; }
	virtual ~CRemoteCtrl(); /* 0x2ce160 (remote_control.cpp) */
	virtual bool PreTick(float);
	virtual bool Tick(float);
	virtual void PostMortemPreTick(float);
	virtual void OnDeath() {} /* ELF 0x2ce1d0: jr ra */
	virtual CRemoteCtrl *GetRemoteControl() { return this; } /* ELF 0x2ce1c0: move v0,a0 */
	virtual bool AllowCommand(CZSealBody *, FT_COMMAND, FT_TARGET); /* port: bool = CSealCtrl::AllowCommand (override) */
	virtual bool IsPlayer() const { return false; } /* ELF 0x2ce1f0: move v0,zero */
	virtual bool IsRemote() const { return true; } /* ELF 0x2ce200: li v0,1 */
	virtual void PostTick(float);
	virtual void OnStunDamage(STUN_TYPE, float, const CPnt3D *) {} /* ELF 0x2ce1e0: jr ra */
	/* release 0x2e01d0: new; OnMissionStart (name: the user's decision, row 66), CSealCtrl's slot +0x5c overridden empty (jr ra), the compiler's copy in remote_control.cpp */
	virtual void OnMissionStart() {}
	/* release 0x2e01e0: new; OnMissionEnd (name: the user's decision, row 67), slot +0x60, empty */
	virtual void OnMissionEnd() {}
	virtual void SetAiNetState(unsigned int);
	virtual void OnCommand(CZSealBody *, FT_COMMAND, FT_TARGET, bool);
	virtual AI_STATE GetRemoteAiState(); /* SOCOM 2: virtual, slot +0xa4 */
	bool IsInVehicle() const;
	/* after CSealCtrl's bytes (PostMortemPreTick 0x2ce220); names invented */
	f32 m_fade_min;  /* +0x240, +0x250 (s2): 0.001 */
	f32 m_fade_time; /* +0x244, +0x254 (s2): 2 s */
};
/* @socom-skeleton end 11CRemoteCtrl */
#endif