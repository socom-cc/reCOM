/* The group of AI seals that a script lets act together (the command ai::GROUP, CTGroup in seal_tasks.cpp): its members walk to their
 * places, then the entries run one after the other, half a second apart; an entry's actions (a camera, a zAnim, an animation, a sound) start
 * at their times. New in SOCOM 2. */
#include <algorithm>
#include <math.h>
#include <string.h>
#include "gamez/zAI/zai.h"
#include "gamez/zAnim/zanim.h"
#include "gamez/zCamera/zcam.h"
#include "gamez/zEntity/zentity.h"
#include "gamez/zMath/zmath.h"
#include "gamez/zNode/znode.h"
#include "gamez/zSound/zsnd.h"
#include "gamez/zUtil/util_stable.h"
#include "zseal.h"

/* s2_proto 0x5c1ee0: new; this unit's copy of the header's static CSTable MultiplayerMsgStrings */
static CSTable MultiplayerMsgStrings(0, 1024);
/* s2_proto 0x5c1f10: new; every group. The list's anchor and its first link: 0x5c1f14, 0x5c1f18 */
std::list<CAiGroup *> CAiGroup::m_groups;
/* 0x558970 (s2): the id of the next one; 0 is none */
u32 CAiGroup::m_next_id = 1;
/* s2_proto 0x559814: new; the group whose Tick runs: a camera's places count from it. guess: the name */
CAiGroup *CAiGroup::m_current;
/* s2_proto 0x559818: new; TickAll's frame time */
f32 CAiGroup::m_dt;

/* s2_proto 0x33dd10: new; ends the action */
void CAiGroup::action::Stop()
{
	m_state = ACT_DONE;
}

/* s2_proto 0x33dd20: new; the first entry's frame; answers its state, 0 without an entry. At its start the other members look at the one who acts, or at the group's place without one */
u8 CAiGroup::TickEntry()
{
	if (m_entries.size() == 0)
		return 0;

	entry &e = m_entries.front();

	switch (e.m_state)
	{
	case ENTRY_START:
	{
		CSealCtrlAi *actor = NULL;
		m_time = 0.0f;

		for (std::list<action *>::iterator it = e.m_actions.begin(); it != e.m_actions.end(); ++it)
		{
			action *act = *it;
			CSealCtrlAi *member = (u32)act->m_member_idx < m_members.size() ? m_members[act->m_member_idx] : NULL;

			if (act->Tick(m_time, member) == ACT_RUN && actor == NULL)
				actor = member;
		}

		for (std::vector<CSealCtrlAi *>::iterator it = m_members.begin(); it != m_members.end(); ++it)
		{
			CSealCtrlAi *member = *it;
			bool ok;

			if (member == actor || actor == NULL)
				ok = member->SetLookPosW(AIL_GROUP, &m_pos);
			else
				ok = member->SetLookTarget(AIL_GROUP, actor->m_entity);

			if (ok)
			{
				member->SetLookTimer(10.0f);
				member->ModifyLookFlags(0, 4);
			}
		}

		e.m_state = ENTRY_RUN;
		break;
	}

	case ENTRY_RUN:
	{
		bool done = true;
		m_time += m_dt;

		for (std::list<action *>::iterator it = e.m_actions.begin(); it != e.m_actions.end(); ++it)
		{
			action *act = *it;
			CSealCtrlAi *member = (u32)act->m_member_idx < m_members.size() ? m_members[act->m_member_idx] : NULL;

			if (act->Tick(m_time, member) != ACT_DONE)
				done = false;
		}

		if (done)
			e.m_state = ENTRY_DONE;

		break;
	}

	default:
		break;
	}

	return e.m_state;
}

/* s2_proto 0x33df90: new; an action that is done at once */
u8 CAiGroup::action::Tick(float, CSealCtrlAi *)
{
	m_state = ACT_DONE;
	return m_state;
}

/* s2_proto 0x33dfa0: new; the group's frame, true when it is done. Without places of their own the members stand in a circle round the group's; everybody's GOTO over, the entries run, 0.5 s apart */
bool CAiGroup::Tick()
{
	u8 state = m_state;
	m_current = this;

	switch (state)
	{
	case GROUP_GATHER:
	{
		f32 step = 6.28318549f /* 0x40c90fdb */ / (f32)(s32)m_members.size();
		f32 angle = 0.0f;
		u32 i = 0;

		for (std::vector<CSealCtrlAi *>::iterator it = m_members.begin(); it != m_members.end(); ++it, i++, angle += step)
		{
			CSealCtrlAi *member = *it;
			CAiMapLoc loc;
			memcpy(&loc, CAiMapLoc::invalid, 4);
			bool ok;

			if (i < m_member_locs.size())
			{
				loc = m_member_locs[i];
				ok = true;
			}
			else
			{
				f32 s = sinf(angle);
				f32 c = cosf(angle);
				CPnt3D pos(s, 0.0f, -c);
				pos.Scale(m_radius, &pos);
				pos.Add(&m_pos, &pos);
				ok = _walk_line(&pos, &m_pos, &loc);
			}

			if (!ok || !member->PushAiState(STATE_GOTO, 0))
				continue;

			CAiState *top = member->GetAiState();
			CAiSGoto *go = top != NULL && top->m_state == STATE_GOTO ? static_cast<CAiSGoto *>(top) : NULL; /* ELF: written through NULL */

			if (m_flags & 4)
				go->m_option_flags |= 0x80000080u;
			else
				go->m_speed = 0.5f;

			go->m_dest = loc;
		}

		state = GROUP_MOVING;
		break;
	}

	case GROUP_MOVING:
	{
		bool there = true;

		for (std::vector<CSealCtrlAi *>::iterator it = m_members.begin(); it != m_members.end(); ++it)
		{
			if ((*it)->AiStateIs(STATE_GOTO))
			{
				there = false;
				break;
			}
		}

		if (there)
			state = GROUP_RUN;

		break;
	}

	case GROUP_RUN:
		switch (TickEntry())
		{
		case ENTRY_DONE:
			m_entries.erase(m_entries.begin());
			m_pause = 0.5f;
			state = GROUP_PAUSE;
			break;
		case 0:
			state = GROUP_DONE;
			break;
		default:
			break;
		}

		break;

	case GROUP_PAUSE:
		m_pause -= m_dt;

		if (m_pause <= 0.0f)
			state = GROUP_RUN;

		break;

	default:
		break;
	}

	m_state = state;
	m_current = NULL;
	return m_state == GROUP_DONE;
}

/* s2_proto 0x33e3d0: new; the members may go; done at once without a place */
void CAiGroup::Start()
{
	if (m_state != GROUP_IDLE)
		return;

	const CAiMapLoc &none = *(const CAiMapLoc *)CAiMapLoc::invalid;
	u8 state = GROUP_DONE;

	if ((m_loc.x != none.x || m_loc.y != none.y) && AiMaps.GetCellCenter(m_loc, &m_pos) != NULL)
		state = GROUP_GATHER;

	m_state = state;
}

/* s2_proto 0x33e480: new; a member's own place */
void CAiGroup::SetMemberLoc(u32 idx, const CAiMapLoc &loc)
{
	if (idx >= m_members.size())
		return;

#ifdef SOCOM_PORT
	/* ELF: room is made only when idx is above the count + 1, so the places of the members 0 and 1 are written through NULL, and
	 * both walk to the cell 0 when a third has one */
	if (m_member_locs.size() <= idx)
#else
	if (m_member_locs.size() + 1 < idx)
#endif
		m_member_locs.resize(m_members.size(), CAiMapLoc(0, 0, 0)); /* ELF: one without a place of his own beside one with goes to the cell 0 */

	m_member_locs[idx] = loc;
}

/* s2_proto 0x33e510: new; the next entry: what the Add functions add goes into it */
void CAiGroup::BeginEntry()
{
	m_entries.push_back(entry());
	m_cur_entry = &m_entries.back();
}

/* s2_proto 0x33e580: new; a member goes his own way again */
void CAiGroup::RemoveMember(CSealCtrlAi *member)
{
	member->PopToAiState(STATE_HOLD, true);
	member->ResetAnimSet();
	member->SetGroup(NULL);
	m_members.erase(std::remove(m_members.begin(), m_members.end(), member), m_members.end());
}

/* s2_proto 0x33e6f0: new; false for one who is in a group or may not hold; he wakes up, holds (HOLD's option 0x100: he may leave the leash), stands, and gets the anim set 6 */
bool CAiGroup::AddMember(CSealCtrlAi *member)
{
	if (member == NULL || member->m_group != 0)
		return false;

	if (member->AiStateIs(STATE_SUSPENDED) && !CSealCtrlAi::aiEnabled)
		member->PopAiState(STATE_SUSPENDED);

	member->SetSleeping(false);
	member->SetSnoozing(false);

	if (!member->PushAiState(STATE_HOLD, 3))
		return false;

	CAiState *top = member->GetAiState();
	top = top != NULL && top->m_state == STATE_HOLD ? top : NULL; /* ELF: written through NULL */
	top->m_option_flags |= 0x80000100u;
	m_members.push_back(member);
	member->m_debug = 0;
	member->SetGroup(this);
	member->UpdateAnimSet(6);
	member->SetStance((SEAL_STANCE)0);
	return true;
}

/* s2_proto 0x33e880: new; what runs stops, the entries go, the last zAnim runs, the members are free */
void CAiGroup::Release()
{
	StopEntries();
	m_entries.clear();

	if (m_release_anim != NULL)
		m_release_anim->Activate(NULL);

	while (m_members.size() != 0)
		RemoveMember(m_members.front());
}

/* s2_proto 0x33e910: new; the places, the entries, the members' list */
CAiGroup::~CAiGroup()
{
}

/* s2_proto 0x33ea00: new; m_loc, m_time and m_pause are left alone */
CAiGroup::CAiGroup()
	: m_flags(0)
{
	m_cur_entry = NULL;
	m_unk_50 = 0;
	m_release_anim = NULL;
	m_unk_58 = 0;
	m_id = m_next_id++;
	m_pos = CPnt3D::zero;
	m_radius = 10.0f;
	m_state = GROUP_IDLE;
}

/* s2_proto 0x33eaa0: new; std::for_each over the entries with entry::Stop */
void CAiGroup::StopEntries()
{
	std::for_each(m_entries.begin(), m_entries.end(), entry::Stop);
}

/* s2_proto 0x33eb80: new; stops its actions */
void CAiGroup::entry::Stop(entry &e)
{
	for (std::list<action *>::iterator it = e.m_actions.begin(); it != e.m_actions.end(); ++it)
		(*it)->Stop();
}

/* s2_proto 0x33ebf0: new; a sound of the group, from no place */
void CAiGroup::AddSound(const char *name, float time)
{
	act_sound *act = new act_sound;
	act->m_member_idx = -1;
	act->m_time = time;
	act->m_state = ACT_WAIT;
	act->m_sound = CSnd::GetSoundByName(name);
	act->m_instance = NULL;
	m_cur_entry->m_actions.push_back(act);
	m_flags |= 2;
}

/* s2_proto 0x33ed30: new; a camera: its place, and what it looks at or its angles */
void CAiGroup::AddCamera(const pos_ref *pos, const pos_ref *look, float time)
{
	act_camera *act = new act_camera;
	act->m_member_idx = -1;
	act->m_time = time;
	act->m_state = ACT_WAIT;
	act->m_pos = *pos;
	act->m_look = *look;
	m_cur_entry->m_actions.push_back(act);
	m_flags |= 1;
}

/* s2_proto 0x33ee30: new; a zAnim, by its name in any set */
void CAiGroup::AddZAnim(int idx, const char *name, float time)
{
	CZAnim *anim = ZAnim.GetAnim(name, NULL);
	act_zanim *act = new act_zanim;
	act->m_member_idx = idx;
	act->m_time = time;
	act->m_state = ACT_WAIT;
	act->m_anim = anim;
	m_cur_entry->m_actions.push_back(act);
}

/* s2_proto 0x33eee0: new; an animation of a member, for a time (0: once) */
void CAiGroup::AddAnim(int idx, s16 type, float duration, float time)
{
	act_anim *act = new act_anim;
	act->m_member_idx = idx;
	act->m_time = time;
	act->m_state = ACT_WAIT;
	act->m_ctrl = NULL;
	act->m_duration = duration;
	act->m_anim = type;
	m_cur_entry->m_actions.push_back(act);
}

/* s2_proto 0x33ef90: new; a sound of a member */
void CAiGroup::AddSound(int idx, const char *name, float time)
{
	act_sound *act = new act_sound;
	act->m_member_idx = idx;
	act->m_time = time;
	act->m_state = ACT_WAIT;
	act->m_sound = CSnd::GetSoundByName(name);
	act->m_instance = NULL;
	m_cur_entry->m_actions.push_back(act);
}

/* s2_proto 0x33f040: new; its actions with it. ELF: a copy of an entry with actions would delete them twice; BeginEntry copies an empty one */
CAiGroup::entry::~entry()
{
	for (std::list<action *>::iterator it = m_actions.begin(); it != m_actions.end(); ++it)
		delete *it;

	m_actions.clear();
}

/* s2_proto 0x33f2b0: new; the matrix of a camera at a place that looks at another. The fourth column is left as it is */
static void _look_at(const CPnt3D *from, const CPnt3D *to, CMatrix *mtx)
{
	CPnt3D d;
	to->Sub(from, &d);
	CPnt3D dir = d;
	dir.Normalize();
	CPnt3D flat = dir;
	flat.y = 0.0f;
	flat.Normalize();
	f32 side[4] __attribute__((aligned(16))) = {-flat.z, 0.0f, flat.x, 1.0f};
	f32 ahead[4] __attribute__((aligned(16))) = {dir.x, dir.y, dir.z, 1.0f};
	f32 up[4] __attribute__((aligned(16)));
	sceVu0OuterProduct(up, side, ahead);
	mtx->m_matrix[0][0] = -flat.z;
	mtx->m_matrix[0][1] = 0.0f;
	mtx->m_matrix[0][2] = flat.x;
	mtx->m_matrix[1][0] = up[0];
	mtx->m_matrix[1][1] = up[1];
	mtx->m_matrix[1][2] = up[2];
	mtx->m_matrix[2][0] = -dir.x;
	mtx->m_matrix[2][1] = -dir.y;
	mtx->m_matrix[2][2] = -dir.z;
	mtx->m_matrix[3][0] = from->x;
	mtx->m_matrix[3][1] = from->y;
	mtx->m_matrix[3][2] = from->z;
}

/* s2_proto 0x33f150: new; sets the camera once, at its time */
u8 CAiGroup::act_camera::Tick(float time, CSealCtrlAi *)
{
	switch (m_state)
	{
	case ACT_WAIT:
	{
		if (time < m_time)
			break;

		zdb::CCamera *camera = appCamera->m_camera;
		CPnt3D pos;

		if (m_pos.Resolve(m_current, &pos))
		{
			CMatrix mtx = CMatrix::identity;
			mtx.m_matrix[3][0] = pos.x;
			mtx.m_matrix[3][1] = pos.y;
			mtx.m_matrix[3][2] = pos.z;
			bool ok = false;

			if (m_look.m_flags & 0x200)
			{
				sceVu0RotMatrixY(mtx.m_matrix, mtx.m_matrix, m_look.m_v.y);
				sceVu0RotMatrixX(mtx.m_matrix, mtx.m_matrix, m_look.m_v.x);
				sceVu0RotMatrixZ(mtx.m_matrix, mtx.m_matrix, m_look.m_v.z);
				ok = true;
			}
			else if (m_look.m_flags & 0x100)
			{
				CPnt3D look;

				if (m_look.Resolve(m_current, &look))
				{
					/* ELF: from the matrix's own last row */
					_look_at(&pos, &look, &mtx);
					ok = true;
				}
			}

			if (ok)
				camera->SetMatrix(&mtx);
		}

		m_state = ACT_RUN;
		break;
	}

	case ACT_RUN:
		m_state = ACT_DONE;
		break;

	default:
		break;
	}

	return m_state;
}

/* s2_proto 0x33f3f0: new; the place in the world: a member's own axes (0x400, the index in the low byte), from the group's place (0x800), or as it is; false when it is none, or for a member that is none */
bool CAiGroup::pos_ref::Resolve(const CAiGroup *group, CPnt3D *out)
{
	if (!(m_flags & 0x100))
		return false;

	if (m_flags & 0x400)
	{
		u32 idx = m_flags & 0xff;
		CSealCtrlAi *member = idx < group->m_members.size() ? group->m_members[idx] : NULL;

		if (member == NULL)
			return false;

		member->m_entity->m_node->m_matrix.Transform(&m_v, out, 1);
	}
	else if (m_flags & 0x800)
	{
		CPnt3D pos;
		group->m_pos.Add(&m_v, &pos);
		*out = pos;
	}
	else
	{
		*out = m_v;
	}

	return true;
}

/* s2_proto 0x33f500: new; starts the zAnim at its time. ELF: a name that is none is not tested */
u8 CAiGroup::act_zanim::Tick(float time, CSealCtrlAi *)
{
	switch (m_state)
	{
	case ACT_WAIT:
		if (time < m_time)
			break;

#ifdef SOCOM_PORT
		if (m_anim != NULL)
#endif
			m_anim->Activate(NULL);

		m_state = ACT_RUN;
		break;

	case ACT_RUN:
		m_state = ACT_DONE;
		break;

	default:
		break;
	}

	return m_state;
}

/* s2_proto 0x33f580: new; the animation ends too */
void CAiGroup::act_anim::Stop()
{
	if (m_ctrl != NULL)
		m_ctrl->StopAnim((AnimType)m_anim);

	m_state = ACT_DONE;
}

/* s2_proto 0x33f5c0: new; plays it at its time until it ends or its duration is over; with a duration in the state 7, else 11 */
u8 CAiGroup::act_anim::Tick(float time, CSealCtrlAi *ctrl)
{
	if (ctrl == NULL)
	{
		m_state = ACT_DONE;
		return m_state;
	}

	switch (m_state)
	{
	case ACT_WAIT:
		if (time < m_time)
			break;

		ctrl->PlayAnim((AnimType)m_anim, (SEAL_STATE)(m_duration <= 0.0f ? 11 : 7));
		m_ctrl = ctrl;
		m_state = ACT_RUN;
		break;

	case ACT_RUN:
		if (!ctrl->AnimIsPlaying((AnimType)m_anim))
			m_state = ACT_DONE;
		else if (!(m_duration <= 0.0f) && !(time < m_duration + m_time))
			Stop();

		break;

	default:
		break;
	}

	return m_state;
}

/* s2_proto 0x33f6e0: new; the sound ends too */
void CAiGroup::act_sound::Stop()
{
	if (m_instance != NULL)
	{
		CSndInstance::ReleaseSoundInstance(m_instance);
		m_instance = NULL;
	}

	m_state = ACT_DONE;
}

/* s2_proto 0x33f720: new; plays it at its time, from the member's place or from none, until it ends */
u8 CAiGroup::act_sound::Tick(float time, CSealCtrlAi *ctrl)
{
	switch (m_state)
	{
	case ACT_WAIT:
		if (time < m_time)
			break;

		if (m_sound != NULL)
		{
			if (ctrl != NULL)
				m_instance = m_sound->PlaySound3D(&ctrl->m_entity->m_posW, 1.0f, 0, NULL, ctrl->m_entity->m_id);
			else
				m_instance = m_sound->PlaySound(NULL, 255);
		}

		m_state = ACT_RUN;
		break;

	case ACT_RUN:
		if (m_instance == NULL)
			m_state = ACT_DONE;
		else if (!m_instance->IsPlaying())
			Stop();

		break;

	default:
		break;
	}

	return m_state;
}

/* s2_proto 0x33f830: new; without Release: the members keep its number */
void CAiGroup::Delete(CAiGroup *group)
{
	delete group;
}

/* s2_proto 0x33f840: new; the end of a group */
void CAiGroup::Finish(CAiGroup *group)
{
	group->Release();
	delete group;
}

/* s2_proto 0x33f870: new; a group's frame for TickAll: true when it is gone */
bool CAiGroup::TickGroup(CAiGroup *group)
{
	bool done = group->Tick();

	if (done)
		Finish(group);

	return done;
}

/* s2_proto 0x33f8c0: new; the group of that number, or NULL */
CAiGroup *CAiGroup::Find(u32 id)
{
	for (std::list<CAiGroup *>::iterator it = m_groups.begin(); it != m_groups.end(); ++it)
	{
		if ((*it)->m_id == id)
			return *it;
	}

	return NULL;
}

/* s2_proto 0x33f940: new; the mission's end: every group goes (CSealCtrlAi::ReleaseDatabaseHandles) */
void CAiGroup::DeleteAll()
{
	std::for_each(m_groups.begin(), m_groups.end(), Delete);
	m_groups.clear();
}

/* s2_proto 0x33f9e0: new; the mission's start (CSealCtrlAi::AcquireDatabaseHandles) */
void CAiGroup::ResetIds()
{
	m_next_id = 1;
}

/* s2_proto 0x33f9f0: new; every group's frame; those that are done go */
void CAiGroup::TickAll(float dT)
{
	m_dt = dT;
	m_groups.erase(std::remove_if(m_groups.begin(), m_groups.end(), TickGroup), m_groups.end());
}

/* s2_proto 0x33fa70: new; a group with room for that many members, in the list */
CAiGroup *CAiGroup::Create(int members)
{
	CAiGroup *group = new CAiGroup;
	m_groups.push_back(group);

	if (members > 0)
		group->m_members.reserve(members);

	return group;
}

/* s2_proto 0x33faf0: new; m_group is the number, 0 for none */
void CSealCtrlAi::SetGroup(CAiGroup *group)
{
	m_group = group != NULL ? group->m_id : 0;
}

/* s2_proto 0x33fb10: new; NULL once the group is gone */
CAiGroup *CSealCtrlAi::GetGroup()
{
	return CAiGroup::Find(m_group);
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x33dc90: new; CAiGroup::act_camera::~act_camera (zseal.h: none of its own): the base's Stop, and its deleting entry */
/* s2_proto 0x33e500: new; CAiGroup::EndEntry (zseal.h) */
/* s2_proto 0x33eb30: new; library instance; std::list<CAiGroup::entry>::iterator::iterator */
/* s2_proto 0x33eb40: new; library instance; std::list<CAiGroup::entry>::iterator::operator!= */
/* s2_proto 0x33eb60: new; library instance; std::list<CAiGroup::entry>::iterator::operator++ */
/* s2_proto 0x33ebe0: new; library instance; std::list<CAiGroup::entry>::iterator::operator* */
/* s2_proto 0x33ecc0: new; CAiGroup::action::~action (zseal.h) */
/* s2_proto 0x33fb20: new; CAiGroup::act_zanim::~act_zanim (zseal.h: none of its own): the base's Stop, and its deleting entry */
/* s2_proto 0x33fba0: new; CAiGroup::act_anim::~act_anim (zseal.h: none of its own): the base's Stop, and its deleting entry */
/* s2_proto 0x33fc20: new; CAiGroup::act_sound::~act_sound (zseal.h: none of its own): the base's Stop, and its deleting entry */
/* s2_proto 0x33fca0: new; library instance; std::remove_copy */
/* s2_proto 0x33fd10: new; library instance; std::remove_if */
/* s2_proto 0x33fe00: new; library instance; std::list<CAiGroup::entry>::erase */
/* s2_proto 0x33fed0: new; library instance; std::list<CAiGroup::entry>::erase */
/* s2_proto 0x33ff60: new; library instance; std::list<CAiGroup::entry>::insert */
/* s2_proto 0x340090: new; library instance; std::list<CAiGroup::entry>::list */
/* s2_proto 0x3400b0: new; library instance; std::remove_copy_if */
/* s2_proto 0x340170: new; library instance; std::list<CAiGroup*>::~list */
/* s2_proto 0x54e1e0: new; the static initialiser of this unit: MultiplayerMsgStrings and m_groups */
/* s2_proto 0x525bd0: new; the string "Memory allocation failure" */
/* s2_proto 0x554eb0: new; the table of CAiGroup::act_camera: destructor, Tick, Stop (+0x8 on); its own are Tick and the destructor */
/* s2_proto 0x554ed0: new; the table of CAiGroup::action: destructor, Tick, Stop (+0x8 on); its own are all three */
/* s2_proto 0x554ef0: new; the table of CAiGroup::act_zanim: destructor, Tick, Stop (+0x8 on); its own are Tick and the destructor */
/* s2_proto 0x554f10: new; the table of CAiGroup::act_anim: destructor, Tick, Stop (+0x8 on); its own are all three */
/* s2_proto 0x554f30: new; the table of CAiGroup::act_sound: destructor, Tick, Stop (+0x8 on); its own are all three */
/* s2_proto 0x5c1ed0: new; the record __register_global_object keeps for MultiplayerMsgStrings */
/* s2_proto 0x5c1f00: new; the record __register_global_object keeps for m_groups */
/* s2_proto 0x5c1f14: new; the anchor of m_groups */
/* s2_proto 0x5c1f18: new; its first link */
