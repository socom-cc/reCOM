/* SOCOM 2's util_statemachine.cpp (its name: the string 0x527820 (s2)) */
#include "util_statemachine.h"
#include <eekernel.h> /* CreateThread, StartThread, RotateThreadReadyQueue, ThreadParam, _gp */

#include "zutil.h"

/* s2_proto 0x50b6d8: new; &StateIdle, the constructor's */
/* s2_proto 0x36ca30: new */
CSimpleStateMachine::CSimpleStateMachine()
{
	m_state = &CSimpleStateMachine::StateIdle;
	m_thread = 0;
	m_stack = NULL;
#ifdef SOCOM_PORT
	m_done = false; /* the ELF leaves it to Init */
#endif
}

/* s2_proto 0x50b6b8: new; &StateDone, the destructor's */
/* s2_proto 0x36c920: new */
CSimpleStateMachine::~CSimpleStateMachine()
{
	/* a running thread is sent to StateDone and waited for */
	if (m_thread != 0)
	{
		if (!IsDone())
			m_queue.push_back(&CSimpleStateMachine::StateDone);

		while (m_thread != 0)
			RotateThreadReadyQueue(m_priority);
	}

	if (m_stack != NULL)
		_zfree(m_stack, "util_statemachine.cpp", 37);

	m_stack = NULL;
}

/* s2_proto 0x36c910: new */
void CSimpleStateMachine::StateIdle(STATE_EVENT)
{
}

/* s2_proto 0x36c8d0: new */
void CSimpleStateMachine::StateDone(STATE_EVENT event)
{
	switch (event)
	{
	case STATE_EXIT:
		break;
	case STATE_UPDATE:
		m_done = true;
		break;
	case STATE_ENTER:
		m_done = true;
		break;
	}
}

/* s2_proto 0x36c890: new */
void CSimpleStateMachine::Tick()
{
	/* the owner's call: a step, or a turn for the thread that makes them */
	if (m_thread != 0)
		RotateThreadReadyQueue(m_priority);
	else
		Step();
}

/* s2_proto 0x36c870: new */
bool CSimpleStateMachine::IsDone()
{
	return m_thread != 0 ? false : m_done;
}

/* s2_proto 0x36c780: new */
void CSimpleStateMachine::Step()
{
	if (!m_queue.empty())
	{
		(this->*m_state)(STATE_EXIT);
		m_state = m_queue.front();
		m_queue.pop_front();
		(this->*m_state)(STATE_ENTER);
	}
	else
	{
		(this->*m_state)(STATE_UPDATE);
	}
}

/* s2_proto 0x50b6c8: new; &StateIdle, Init's */
/* s2_proto 0x36c730: new */
bool CSimpleStateMachine::Init()
{
	m_queue.push_back(&CSimpleStateMachine::StateIdle);
	m_done = false;
	return false;
}

/* s2_proto 0x36c6c0: new */
void CSimpleStateMachine::ThreadProc(void* arg)
{
	CSimpleStateMachine* machine = static_cast<CSimpleStateMachine*>(arg);
	machine->Init();

	while (!machine->m_done)
	{
		machine->Step();
		RotateThreadReadyQueue(machine->m_priority);
	}

	machine->m_thread = 0;
	ExitDeleteThread();
}

/* s2_proto 0x36c610: new */
bool CSimpleStateMachine::Start(u32 stack_size, s32 priority)
{
	m_priority = priority;

	if (m_stack == NULL)
		m_stack = _memalign(16, stack_size, "util_statemachine.cpp", 151);

	ThreadParam param;
	param.entry = (void*)ThreadProc;
	param.stack = m_stack;
	param.stackSize = stack_size;
	param.initPriority = m_priority;
	param.gpReg = &_gp;
	param.option = 0;
	m_thread = CreateThread(&param);

	if (m_thread != 0)
		StartThread(m_thread, this);

	return true;
}

/* s2_proto 0x36c600: new */
u32 CSMHash::CRC32(const char* str)
{
	return crc32(str);
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x36cab0: new; library instance; std::deque<CSimpleStateMachine::StateFn>::deque */
/* s2_proto 0x36cb30: new; library instance; std::deque<CSimpleStateMachine::StateFn>::init */
/* s2_proto 0x36cbe0: new; library instance; std::deque<CSimpleStateMachine::StateFn>::end */
/* s2_proto 0x36cc40: new; library instance; std::deque<CSimpleStateMachine::StateFn>::begin */
/* s2_proto 0x36cca0: new; library instance; std::__deque_base<CSimpleStateMachine::StateFn>::__deque_base */
/* s2_proto 0x36cd10: new; library instance; Metrowerks::cdeque<void_const*>::~cdeque */
/* s2_proto 0x36cd80: new; library instance; std::deque<CSimpleStateMachine::StateFn>::copy_blocks */
/* s2_proto 0x36cdc0: new; library instance; Metrowerks::cdeque<void_const*>::cdeque */
/* s2_proto 0x36ce40: new; library instance; Metrowerks::cdeque<void_const*>::init */
/* s2_proto 0x36cf10: new; library instance; Metrowerks::cdeque<void_const*>::end */
/* s2_proto 0x36cfb0: new; library instance; Metrowerks::cdeque<void_const*>::begin */
/* s2_proto 0x36d020: new; library instance; std::deque<CSimpleStateMachine::StateFn>::alloc */
/* s2_proto 0x36d030: new; library instance; Metrowerks::cdeque<void_const*>::cdeque */
/* s2_proto 0x36d050: new; library instance; std::__deque_base<CSimpleStateMachine::StateFn>::alloc */
/* s2_proto 0x36d060: new; library instance; std::allocator<CSimpleStateMachine::StateFn>::allocator */
/* s2_proto 0x36d070: new; library instance; std::deque<CSimpleStateMachine::StateFn>::deque */
/* s2_proto 0x36d0a0: new; library instance; std::__deque_base<CSimpleStateMachine::StateFn>::__deque_base */
/* s2_proto 0x36d0d0: new; library instance; Metrowerks::cdeque<void_const*>::cdeque */
/* s2_proto 0x36d0f0: new; library instance; Metrowerks::cdeque<void_const*>::init */
/* s2_proto 0x36d370: new; library instance; std::deque<CSimpleStateMachine::StateFn>::init */
/* s2_proto 0x36d760: new; library instance; std::deque<CSimpleStateMachine::StateFn>::iterator::iterator */
/* s2_proto 0x36d7a0: new; library instance; std::deque<CSimpleStateMachine::StateFn>::iterator::operator!= */
/* s2_proto 0x36d7c0: new; library instance; std::deque<CSimpleStateMachine::StateFn>::iterator::operator++ */
/* s2_proto 0x36d820: new; library instance; std::deque<CSimpleStateMachine::StateFn>::const_iterator::operator++ */
/* s2_proto 0x36d880: new; library instance; std::deque<CSimpleStateMachine::StateFn>::iterator::operator* */
/* s2_proto 0x36d890: new; library instance; std::deque<CSimpleStateMachine::StateFn>::const_iterator::operator* */
/* s2_proto 0x36d8a0: new; library instance; std::deque<CSimpleStateMachine::StateFn>::pop_front */
/* s2_proto 0x36d950: new; library instance; std::deque<CSimpleStateMachine::StateFn>::get_iterator */
/* s2_proto 0x36dac0: new; library instance; std::deque<CSimpleStateMachine::StateFn>::~deque */
/* s2_proto 0x36dc00: new; library instance; std::deque<CSimpleStateMachine::StateFn>::clear */
/* s2_proto 0x36dc90: new; library instance; std::deque<CSimpleStateMachine::StateFn>::get_iterator */
/* s2_proto 0x527820: new; the string "util_statemachine.cpp" */
/* s2_proto 0x527860: new; the string "cdeque::construction length error" */
/* s2_proto 0x527890: new; the string "deque::construction length error" */
/* s2_proto 0x555528: new; __vt__19CSimpleStateMachine */
