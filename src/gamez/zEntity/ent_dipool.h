#ifndef ZENTITY_DIPOOL_H
#define ZENTITY_DIPOOL_H

#include <list>

#include "gamez/zEntity/zentity.h"
#include "gamez/zIntersect/zintersect.h"

/* The pool of the sight lines (0x5c1d50 (s2)), kept by seal_sensors.cpp; here since SOCOM 2, where the turrets ask for
 * lines too (CTurret::UpdateSightChecks). */

/* SOCOM 2: who looks, for a walk over a target list. It stands on the stack of CTurret::UpdateSightChecks and
 * AcquireTarget (0x3e1c40, 0x3e23b0 (s2)). guess: all the names */
struct AI_VIEWER
{
	CEntity* m_ent;
	const AI_PARAMS* m_params;
	CPnt3D m_eye;
	bool m_eye_valid; /* m_eye is taken with the first line that needs it */
};

/* port: CDiPool has no DWARF record. Layout from __sinit_seal_sensors.cpp 0x46d2d0 and the
 * users below; member names invented. The pool owns diPoolSize sight-line DiIntersects (32
 * hits each); a `dir` is one queued request. Requests wait in m_active (state 3), get a
 * DiIntersect for one frame in PrePostTick (state 4, m_index), are read by SensorTick after
 * the world's delayed intersection batch (state 1) and go back to m_free in PostTick. */
class CDiPool
{
public:
	class dir
	{
	public:
		u8 m_state; /* +0x00: 0 free, 1 done, 2 fire slot, 3 queued, 4 in this frame's batch */
		CPnt3D m_tail; /* +0x04 */
		CPnt3D m_tip; /* +0x10 */
		s32 m_index; /* +0x1c: the DiIntersect it uses, -1 none */
		u32 m_special; /* +0x20: counted against diMaxSpecial when set */
		f32 m_time; /* +0x24: time waited (scales the visibility gain) */
		CEntity* m_owner; /* +0x28: its node is ignored by the line */
		zdb::CNode* m_node; /* +0x2c: the target's node */
		CEntity* m_target; /* +0x30 */

		dir() /* 0x2b0d00 */
		{
			m_state = 0;
			m_owner = NULL;
			m_node = NULL;
			m_special = 0;
			m_target = NULL;
		}
	};

	zdb::DiIntersect* m_di; /* +0x00 */
	s32 m_size; /* +0x04 */
	std::list<dir *> m_active; /* +0x08 */
	std::list<dir *> m_free; /* +0x14 */
	u32 m_unk_20; /* +0x20 */
	u8 m_unk_24; /* +0x24 */

	CDiPool(); /* seal_sensors.cpp */
	~CDiPool();

	/* port: helper for the inlined "take a request from m_free or make one" */
	dir* Acquire()
	{
		if (m_free.empty())
			return new dir();

		dir* d = m_free.front();
		m_free.erase(m_free.begin());
		return d;
	}

	/* port: helper for the inlined "DiIntersect of a finished request" */
	zdb::DiIntersect* Take(dir* d)
	{
		if (d == NULL || d->m_state != 4)
			return NULL;

		d->m_state = 1;
		return d->m_index >= 0 ? &m_di[d->m_index] : NULL;
	}
};


extern CDiPool _diPool; /* seal_sensors.cpp */
#endif
