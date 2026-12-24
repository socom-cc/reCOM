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

/* port: CDiPool has no DWARF record. Layout from SOCOM 2's static initialiser 0x54e070 and the
 * users in seal_sensors.cpp; member names invented. The pool owns m_size sight-line DiIntersects (32
 * hits each); a `dir` is one queued request. Requests wait in m_active (state 3), get a
 * DiIntersect for one frame in PrePostTick (state 4, m_index), are read by SensorTick after
 * the world's delayed intersection batch (state 1) and go back to m_free in PostTick. SOCOM 2: the
 * limits and the counters are the pool's own (were file-level statics), 60 bytes (was 40) */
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
		u32 m_special; /* +0x20: counted against m_max_special when set */
		f32 m_time; /* +0x24: time waited (scales the visibility gain) */
		CEntity* m_owner; /* +0x28: its node is ignored by the line */
		zdb::CNode* m_node; /* +0x2c: the target's node */
		CEntity* m_target; /* +0x30 */

		dir() /* in line in Alloc */
		{
			m_state = 0;
			m_owner = NULL;
			m_node = NULL;
			m_special = 0;
			m_target = NULL;
		}

		/* SOCOM 2 (0x302710 (s2)): the constructor with the owner and the node makes a fire slot (state 2) */
		dir(CEntity* owner, zdb::CNode* node)
		{
			m_state = 2;
			m_owner = owner;
			m_node = node;
			m_special = 0;
			m_target = NULL;
		}

		/* SOCOM 2 (0x300750 (s2)), new: in line in SOCOM 1; the line from tail to tip queued. guess: the arguments' names */
		void Set(const CPnt3D* tail, const CPnt3D* tip, CEntity* owner, zdb::CNode* node, CEntity* target)
		{
			m_tail = *tail;
			m_tip = *tip;
			m_state = 3;
			m_index = -1;
			m_time = 0.0f;
			m_owner = owner;
			m_node = node;
			m_special = 0;
			m_target = target;
		}

		/* SOCOM 2 (0x33d4d0 (s2)), new: in line in SOCOM 1; whether it holds one of the pool's DiIntersects */
		bool HasIndex() const { return m_index >= 0; }
	};

	/* SOCOM 2: the free requests, a list of its own */
	class free_list
	{
	public:
		std::list<dir *> m_list; /* +0x00 */
		u32 m_unk_0c; /* +0x0c: cleared by the constructor, no other use seen */

		/* SOCOM 2 (0x33da30 (s2)), new: empty */
		free_list() : m_unk_0c(0) {}

		/* SOCOM 2 (0x302d30 (s2)), new: in line in SOCOM 1; a request comes back: free, without a node */
		void push_back(dir* d)
		{
			d->m_state = 0;
			d->m_node = NULL;
			m_list.push_back(d);
		}

		/* SOCOM 2 (0x302c30 (s2)), new: in line in SOCOM 1; deletes the requests */
		void clear()
		{
			for (std::list<dir *>::iterator it = m_list.begin(); it != m_list.end(); ++it)
				delete *it;

			m_list.clear();
		}
	};

	zdb::DiIntersect* m_di; /* +0x00 */
	s32 m_size; /* +0x04: 6 */
	s32 m_max_fire; /* +0x08: 2, the AIs that may start to fire in one frame */
	s32 m_max_special; /* +0x0c: 1 */
	std::list<dir *> m_active; /* +0x10 */
	free_list m_free; /* +0x1c */
	u8 m_unk_2c; /* +0x2c: cleared by the constructor, no other use seen */
	s32 m_used; /* +0x30: the requests served this frame */
	s32 m_fire_count; /* +0x34 */
	s32 m_special_count; /* +0x38 */

	CDiPool(); /* seal_sensors.cpp */
	~CDiPool();

	/* SOCOM 2 (0x3007b0 (s2)), new: in line in SOCOM 1 (this is the free list in the target): a request from the free ones, else a new one */
	dir* Alloc()
	{
		if (m_free.m_list.empty())
			return new dir();

		dir* d = m_free.m_list.front();
		m_free.m_list.erase(m_free.m_list.begin());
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
