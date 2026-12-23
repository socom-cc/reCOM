/* The members CSealCtrlAi adds to CSealCtrl, a class of their own in SOCOM 2 (zseal.h). New in SOCOM 2 */
#include "gamez/zMath/zmath.h"
#include "zseal.h"

/* s2_proto 0x33da50: new; the members that have a constructor or a first value of their own; CSealCtrlAi's constructor (0x2b1210 (s2)) sets the rest. SOCOM 1's constructor did all of it in one */
SEAL_AI_PARAMS::SEAL_AI_PARAMS()
{
	/* in line in the ELF or called from here: AI_LOOKAROUND, CAiStuck, CAiStateStack, CAiPath, CAiEvent, the queue's list
	 * (0x33dc70) and CAiTarget build themselves */
	m_unk_270 = 0;
	m_peek_timer.m_period.m_min = 0.0f;
	m_peek_timer.m_period.m_range = 0.0f;
	m_peek_timer.m_timer = 0.0f; /* ELF: drawn from the range 0 */
	m_fire_params.reset();
	memset(&m_reaction, 0, sizeof(m_reaction)); /* SOCOM 1: none 1 */
	m_reaction_type = -1;
	m_leash_type = 0;
	m_leash_entity = NULL;
	m_leash_pos = CPnt3D::zero;
	m_leash_radius = 0.0f;
	m_leash_radiusSq = 0.0f;
	m_courage.m_value = 0.0f;
	m_courage.m_goal = 0.0f;
	m_courage.m_type = TYPE::LINEAR;
	m_audiofactor.m_value = 0.0f;
	m_audiofactor.m_goal = 0.0f;
	m_audiofactor.m_type = TYPE::LINEAR;
	m_dicipline.m_value = 0.0f;
	m_dicipline.m_goal = 0.0f;
	m_dicipline.m_type = TYPE::LINEAR;
	m_underfire.m_value = 0.0f;
	m_underfire.m_goal = 0.0f;
	m_underfire.m_type = TYPE::LINEAR;
	/* ELF: both ranges 0 first (0x32afa0 (s2)) */
	m_ai_trigger.Set(Rfloat(0.5f, 1.20000005f /* 0x3f99999a */), Rfloat(0.100000002f /* 0x3dcccccd */, 0.5f));
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x33dc70: new; library instance; std::list<CZSealBody*,std::allocator<CZSealBody*>>::list */
/* s2_proto 0x54e190: new; compiler made: the static initialiser, MultiplayerMsgStrings only */
/* s2_proto 0x5c1ea0: new; the destructor-chain record of MultiplayerMsgStrings (__register_global_object) */
/* s2_proto 0x5c1eb0: new; MultiplayerMsgStrings, the unit's copy of the header's string table */
