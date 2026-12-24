/* The AI on a mounted gun: CAiSUseTurret, and the aim of the controller, which a mounted gun shares. New in SOCOM 2.
 * The state itself (0x340060 and after (s2)) is part 8's; only what the firing of seal_ai.cpp calls is here yet */
#include "gamez/zMath/zmath.h"
#include "zseal.h"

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

/* s2_proto 0x340c90: new; aim at a point, kept in m_aim; none: no point to aim at */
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
		m_aim = CPnt3D::zero;
	}

	return ok;
}

/* s2_proto 0x340d30: new; the aim only kept, by its kind (1 a point, 2 a direction) */
void CSealCtrlAi::SetAim(u8 type, const CPnt3D *aim)
{
	m_aim_type = type;
	m_aim = *aim;
}
