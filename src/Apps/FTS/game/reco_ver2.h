/* SOCOM 2's voice recognition (reco_ver2.cpp): the state that SOCOM 1 kept in file-level words (reco.cpp) is one object
 * now, and what is recognised goes word by word to the orders menu. The provider (gsapi) is offline in the port */
#ifndef RECO_VER2_H
#define RECO_VER2_H

#include "gamez/zSystem/zsys.h"

/* (s2: 0x38 bytes, constructor 0x4f8cb0) guess: the members' names, after SOCOM 1's words for the same things (g_hEngine,
 * RecoLngData, RecoCtxData, RecoGcdData, RecoWrdData) */
class CReco
{
public:
	CReco();
	~CReco();

	f32 GetLevel();
	void StartListening();
	void StopListening();

	void* m_hEngine;
	void* m_lngData; /* +0x4 (s2): the language file; without it nothing is set up */
	void* m_ctxData[3]; /* +0x8 (s2) */
	void* m_gcdData[3]; /* +0x14 (s2): nothing fills them */
	void* m_wrdData[3]; /* +0x20 (s2) */
	f32 m_level; /* +0x2c (s2): 0..1, the microphone's (cbrecoNotify), for the orders menu's bar */
	int m_context; /* +0x30 (s2): the context in use; 0xdeadbeef before recoInit2 */
	/* +0x34 (s2) */
	u32 m_inited : 1;
	u32 m_running : 1; /* the engine is started; only by a recoInit2 that finds m_inited set, which it never does */
	/* the next three: guesses. StartListening sets all of them, StopListening only m_ready; OrdersMenu::Tick shows the bar
	 * with m_running or m_listening */
	u32 m_talking : 1;
	u32 m_ready : 1;
	u32 m_listening : 1;
	u32 m_unused : 27; /* cleared by the constructor */
};

extern CReco theReco; /* (s2: 0x6081a0) guess: the name, as theVoice, theMission */

int recoInit2(CReco* reco);
void recoUnInit(CReco* reco);
void recoGrabMemory(CReco* reco);
void recoTick(CReco* reco);

#endif
