#ifndef ZUTIL_STATEMACHINE_H
#define ZUTIL_STATEMACHINE_H
/* SOCOM 2: a queue of states, stepped by its owner or by a thread of its own
 * (util_statemachine.cpp). The header's name and the members' are guesses. */
#include <deque>

#include "gamez/zSystem/zsys.h"

/* a name's hash; CSnd finds a sound by it (0x346230 (s2)). guess: the member's name */
class CSMHash
{
public:
	CSMHash(u32 hash = 0) : m_hash(hash) { }

	static u32 CRC32(const char* str);

	bool operator<(const CSMHash& other) const { return m_hash < other.m_hash; }   /* 0x3464d0 (s2) */
	bool operator==(const CSMHash& other) const { return m_hash == other.m_hash; } /* 0x3464e0 (s2) */

	u32 m_hash;
};

class CSimpleStateMachine
{
public:
	/* what a state's function is called for; one byte */
	enum STATE_EVENT
	{
		STATE_ENTER,
		STATE_UPDATE,
		STATE_EXIT
	};

	typedef void (CSimpleStateMachine::*StateFn)(STATE_EVENT event);

	CSimpleStateMachine();
	~CSimpleStateMachine(); /* not virtual: the table holds Init only */

	virtual bool Init();

	bool Start(u32 stack_size, s32 priority);
	void Tick();
	void Step();
	bool IsDone();

	void StateIdle(STATE_EVENT event);
	void StateDone(STATE_EVENT event);

protected:
	static void ThreadProc(void* machine);

	volatile s32 m_thread; /* +0x4: 0 without a thread; the thread clears it when it ends */
	StateFn m_state;       /* +0x8 */
	std::deque<StateFn> m_queue; /* +0x14: the states to come */
	bool m_done;           /* +0x2c */
	void* m_stack;         /* +0x30 */
	s32 m_priority;        /* +0x34 */
};
#endif
