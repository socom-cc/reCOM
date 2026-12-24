/* The AI on a mounted gun: CAiSUseVehicle, and the aim of the controller, which a mounted gun shares. New in SOCOM 2 */
#include <stdlib.h>
#include <math.h>
#include "gamez/zMath/zmath.h"
#include "gamez/zVehicle/zvehicle.h"
#include "zseal.h"

bool FindTraversableNeighbor(const CPnt3D *, CAiMapLoc &); /* seal_airesponse.cpp */

/* s2_proto 0x5c1f30: new */
static CSTable MultiplayerMsgStrings(0, 0x400);

/* s2_proto 0x558974: new; no gunner takes a turret farther than this (squared: 500). guess: the name */
static f32 useVehicleRange = 250000.0f;

/* port: in line in the ELF: an entity as a turret, NULL when it is none */
static CTurret *turret_of(CEntity *ent)
{
	return ent != NULL && (u8)ent->m_type == 3 ? static_cast<CTurret *>(ent) : NULL;
}

/* port: in line in the ELF: a target he sees now */
static bool sees_target(const CSealCtrlAi *ctrl)
{
	return ctrl->m_target.IsTargetValid() && ctrl->m_target.m_target.m_visible;
}

/* port: in line in the ELF: the state on top, when it is this one */
static CAiSUseVehicle *use_state(CSealCtrlAi *ctrl)
{
	CAiState *top = ctrl->GetAiState();
	return top != NULL && top->m_state == STATE_USEVEHICLE ? static_cast<CAiSUseVehicle *>(top) : NULL;
}

/* s2_proto 0x340250: new; he plans a way to the turret, mounts it, and then turns it to what he aims at: his target, as long as
 * he saw it in the last three seconds, else a direction ahead of him, another one every three seconds */
int CAiSUseVehicle::Tick(float dT, CSealCtrlAi *ctrl)
{
	u8 next = (u8)m_substate;

	switch (next)
	{
	case USE_GOTO:
	{
		/* the plan sets the phase when it ends: mount, or done when there is no way */
		CEntity *ent = CEntity::m_list.GetEntityById(m_vehicle_id);
		next = USE_DONE;

		if (ent != NULL && FindTraversableNeighbor(&ent->m_posW, m_loc))
			ctrl->PushPlan(&m_loc, 4, USE_MOUNT, USE_DONE);

		break;
	}
	case USE_MOUNT:
		next = Mount(ctrl) ? USE_ACTIVE : USE_DONE;
		break;
	case USE_ACTIVE:
	{
		if (m_use_time.m_timer != CAiTimer::infinite)
		{
			m_use_time.m_timer -= CAiStateStack::m_dT;

			if (m_use_time.m_timer != CAiTimer::infinite && m_use_time.m_timer <= 0.0f)
				next = USE_DONE;
		}

		if (!sees_target(ctrl))
		{
			bool stale = true;

			if (ctrl->m_target.IsTargetValid())
				stale = !(sees_target(ctrl) || ctrl->m_target.GetTimeSinceLastSighting() <= 3.0f);

			if (!stale)
			{
				const CPnt3D *pos = &ctrl->m_target.m_target.m_ent->m_posW;
				ctrl->SetLookPosW(AIL_TARGET, pos);
				ctrl->SetAimPointW(pos);
			}
			else
			{
				ctrl->ClearLook(AIL_TARGET);
				m_time -= CAiStateStack::m_dT;

				if (m_time <= 0.0f)
				{
					CPnt3D dir;
					dir.x = -0.70700002f /* 0xbf34fdf4 */ + 1.41400004f /* 0x3fb4fdf4 */ * (4.65661288E-10f /* 0x30000000 */ * (f32)rand());
					dir.y = 0.0f;
					dir.z = -sqrtf(1.0f - dir.x * dir.x);
					ctrl->SetAimDirR(&dir);
					m_time = 3.0f;
				}
			}
		}

		/* a target he sees is aimed at by CSealCtrlAi's own ticks; the turret follows the aim there is */
		CTurret *turret = turret_of(static_cast<CZSealBody *>(ctrl->m_entity)->m_mounted);

		if (turret != NULL)
		{
			f32 yaw = 0.0f;
			f32 pitch = 0.0f;

			switch (ctrl->m_aim_type)
			{
			case 1:
				turret->AimAt(&ctrl->m_aim, &yaw, &pitch);
				break;
			case 2:
				turret->GetAimRates(&ctrl->m_aim, &yaw, &pitch);
				break;
			}

			ctrl->SetThrottle(2, yaw);
			ctrl->SetThrottle(3, pitch);
		}

		break;
	}
	case USE_DONE:
		m_setup = 0;
		break;
	}

	SetPhase(next);
	return EndTick();
}

/* s2_proto 0x3406e0: new; he takes the turret, looks along it and holds; the time on it starts */
bool CAiSUseVehicle::Mount(CSealCtrlAi *ctrl)
{
	CZSealBody *seal = static_cast<CZSealBody *>(ctrl->m_entity);
	CEntity *ent = CEntity::m_list.GetEntityById(m_vehicle_id);
	bool ok = false;

	if (ent != NULL)
	{
		ok = seal->UseTurret(ent);

		if (ok)
		{
			CTurret *turret = turret_of(ent);
			ctrl->SetLookDirR(AIL_VEHICLE, turret != NULL ? &turret->m_def->m_lookdir : &CPnt3D::unit_nz, false);
			ctrl->m_do_aimap_collide = 0;
			ctrl->SetAiMode(AIM_HOLD);
			ctrl->ClearGoal((GOAL_TYPE)0);
			m_use_time.m_timer = m_use_time.m_period.m_range == 0.0f
				? m_use_time.m_period.m_min
				: m_use_time.m_period.m_min + m_use_time.m_period.m_range * (4.65661288E-10f /* 0x30000000 */ * (f32)rand());
		}
	}

	return ok;
}

/* s2_proto 0x340840: new; how long he is to man it (CTState); -1 until the state is popped */
void CAiSUseVehicle::SetUseTime(float time)
{
	m_use_time.m_period.m_min = time;
	m_use_time.m_period.m_range = 0.0f;
}

/* s2_proto 0x340850: new; every state may come over it: he then lets the turret go */
bool CAiSUseVehicle::CanPushAiState(AI_STATE, CSealCtrlAi *)
{
	return true;
}

/* s2_proto 0x340860: new; made: no turret, no end; popped or covered: he lets it go; on top again: from the way there on */
void CAiSUseVehicle::OnSignal(CAiState::SIGNAL signal, CSealCtrlAi *ctrl)
{
	switch ((u8)signal)
	{
	case 1:
	case 2:
	{
		CZSealBody *seal = static_cast<CZSealBody *>(ctrl->m_entity);

		if (seal->m_mounted != NULL)
		{
			seal->DismountTurret(false);
			ctrl->ClearLook(AIL_VEHICLE);
			ctrl->m_do_aimap_collide = 1;
			ctrl->RestoreAiMode();
		}

		break;
	}
	case 3:
		SetPhase(USE_GOTO);
		break;
	case 4:
		m_vehicle_id = CEntity::invalidId;
		m_use_time.m_period.m_min = CAiTimer::infinite;
		m_use_time.m_period.m_range = 0.0f;
		break;
	}
}

/* s2_proto 0x340940: new; he is to man the turret of this id */
bool CSealCtrlAi::UseVehicle(u32 id)
{
	if (CEntity::m_list.GetEntityById(id) == NULL || !PushAiState(STATE_USEVEHICLE, 0))
		return false;

	use_state(this)->m_vehicle_id = id;
	return true;
}

/* s2_proto 0x3409e0: new; a gunner mans the nearest turret near him that nobody has. The targets lie in the order of their distance */
void CSealCtrlAi::CheckUseVehicle()
{
	CZSealBody *seal = static_cast<CZSealBody *>(m_entity);

	if (m_role != 2)
		return;

	if (!m_stateStack.empty() && m_stateStack.Top()->m_state == STATE_USEVEHICLE)
		return;

	CTurret *found = NULL;

	for (CTargetList::iterator i = seal->m_targets.begin(); i != seal->m_targets.end() && i->m_distSq <= useVehicleRange; ++i)
	{
		CTurret *turret = turret_of(i->m_ent);

		if (turret != NULL && !turret->m_flags.m_is_ai && turret->m_control == NULL)
		{
			found = turret;
			break;
		}
	}

	if (found != NULL)
		UseVehicle(found->m_id);
}

/* s2_proto 0x340ba0: new; whether he is on a mounted gun */
bool CSealCtrlAi::IsMounted()
{
	return static_cast<CZSealBody *>(m_entity)->m_mounted != 0;
}

/* s2_proto 0x340bb0: new; how well the gun points where it is to (CZSealBody::GetAimDot); a mounted one always */
float CSealCtrlAi::GetAimDot()
{
	CZSealBody *seal = static_cast<CZSealBody *>(m_entity);

	if (seal->m_mounted != 0)
		return 1.0f;

	return seal->GetAimDot();
}

/* s2_proto 0x340bf0: new; aim along a direction in his own space (none: ahead), kept in m_aim */
bool CSealCtrlAi::SetAimDirR(const CPnt3D *dir)
{
	CZSealBody *seal = static_cast<CZSealBody *>(m_entity);

	if (dir == NULL)
		dir = &CPnt3D::unit_nz;

	bool ok = seal->SetAimDirR(dir, false);
	seal->m_aim_point_valid = 0;
	m_aim_type = 2;
	m_aim = *dir;
	return ok;
}

/* s2_proto 0x340c90: new; aim at a point, kept in m_aim; none: straight ahead */
bool CSealCtrlAi::SetAimPointW(const CPnt3D *pos)
{
	bool ok = static_cast<CZSealBody *>(m_entity)->SetAimPointW(pos, NULL, false);

	if (pos != NULL)
	{
		m_aim_type = 1;
		m_aim = *pos;
	}
	else
	{
		m_aim_type = 2;
		m_aim = CPnt3D::unit_nz;
	}

	return ok;
}

/* s2_proto 0x340d30: new; the aim only kept, by its kind (1 a point, 2 a direction) */
void CSealCtrlAi::SetAim(u8 type, const CPnt3D *aim)
{
	m_aim_type = type;
	m_aim = *aim;
}

/* The rest of this unit in SOCOM 2 */
/* s2_proto 0x3401d0: new; CAiSUseVehicle's destructor, the class's (zai.h): the base with its own stack */
/* s2_proto 0x54e260: new; the static initialiser: MultiplayerMsgStrings */
/* s2_proto 0x5c1f20: new; the record of MultiplayerMsgStrings' end */
