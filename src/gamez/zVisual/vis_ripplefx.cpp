/* SOCOM 2 (no SOCOM 1 counterpart): ripples on surfaces, CRippleFX. In address order from the
 * end of the file, as the other units of this directory. */
#include "vis_ripplefx.h"

#include "gamez/zMath/zmath_vu.h" /* Vu0MatrixInverseWithUniformScale */
#include "gamez/zSystem/zsys.h"   /* _zfree, _zstrdup */
#include "zvis.h"

#include <libvu0.h> /* sceVu0UnitMatrix */
#include <math.h>   /* fabsf, cosf */
#include <string.h> /* strcmp */

/* s2_proto 0x54eee0: new; the unit's static initialiser: the object below */
/* s2_proto 0x5d8bb0: new; the ripples */
/* s2_proto 0x5d8bb4: new; the same object: the end of its list of ripples */
/* s2_proto 0x5d8bc8: new; the same object: m_nodes */
/* s2_proto 0x5d8bcc: new; the same object: m_nodes' count */
/* s2_proto 0x5d8bd0: new; the same object: m_nodes' storage */
zdb::CRippleFXMgr zdb::CRippleFX::m_mgr;

/* port: file-local helpers, inline in the ELF: a vertex record's position, always as with
   decompression scale 1 (x / 16 + offset), and back */
static inline void UnpackPosition(const zdb::CVisData *data, CPnt3D *pos)
{
	pos->x = data->m_decompress[0] + data->m_vertex[0] / 16.0f;
	pos->y = data->m_decompress[1] + data->m_vertex[1] / 16.0f;
	pos->z = data->m_decompress[2] + data->m_vertex[2] / 16.0f;
}

static inline void PackPosition(zdb::CVisData *data, const CPnt3D *pos)
{
	data->m_vertex[0] = (s16)(s32)(16.0f * (pos->x - data->m_decompress[0]));
	data->m_vertex[1] = (s16)(s32)(16.0f * (pos->y - data->m_decompress[1]));
	data->m_vertex[2] = (s16)(s32)(16.0f * (pos->z - data->m_decompress[2]));
}

/* inline in the ELF (GetGroup) */
zdb::CRippleGroup::CRippleGroup(const char *name)
{
	m_name = name != NULL ? _zstrdup(name, "vis_ripplefx.cpp", 483) : NULL;
	m_nodes.clear();
}

/* inline in the ELF (FreeGroups) */
zdb::CRippleGroup::~CRippleGroup()
{
	if (m_name != NULL)
	{
		_zfree(m_name, "vis_ripplefx.cpp", 494);
		m_name = NULL;
	}

	m_nodes.clear();
}

/* s2_proto 0x380bd0: new; the lists and the vector go, not what they point to */
zdb::CRippleFXMgr::~CRippleFXMgr()
{
}

/* s2_proto 0x380b40: new; empty lists */
zdb::CRippleFXMgr::CRippleFXMgr()
{
	m_ripples.clear();
	m_groups.clear();
	m_nodes.clear();
}

/* s2_proto 0x380ab0: new; once a frame: the ripples go on, then the nodes they reach get their vertices */
bool zdb::CRippleFX::Tick(f32 dT)
{
	/* CCoreState::Tick (0x4b16b8 (s2)), when the game is not paused. Returns whether there is no
	   ripple left */
	if (!UpdateRipples(dT))
	{
		u32 i = 0;

		while (CNode *node = m_mgr.m_nodes.GetNode(i))
		{
			ApplyToNodes(node);
			i++;
		}
	}

	m_mgr.m_nodes.clear();
	return m_mgr.m_ripples.size() == 0;
}

/* s2_proto 0x380980: new; every ripple goes on by dT; one that is over is deleted; m_nodes gets the nodes of those in view */
bool zdb::CRippleFX::UpdateRipples(f32 dT)
{
	/* ELF quirk kept: SetName's copy of a deleted ripple's name is not freed */
	m_mgr.m_nodes.clear();

	for (std::list<CRippleFX *>::iterator it = m_mgr.m_ripples.begin(); it != m_mgr.m_ripples.end();)
	{
		CRippleFX *ripple = *it;

		ripple->CollectNodes();

		if (ripple->Update(dT))
		{
			it = m_mgr.m_ripples.erase(it);
			delete ripple;
		}
		else
			++it;
	}

	m_mgr.m_node_ripples.clear();
	return m_mgr.m_ripples.size() == 0;
}

/* s2_proto 0x380850: new; m_node_ripples gets the ripples that reach the node */
void zdb::CRippleFX::CollectNodeRipples(zdb::CNode *node)
{
	CMatrix toModel;

	m_mgr.m_node_ripples.clear();
	sceVu0UnitMatrix(toModel.m_matrix);
	node->BuildMTW(toModel);
	Vu0MatrixInverseWithUniformScale(&toModel, &toModel);

	for (std::list<CRippleFX *>::iterator it = m_mgr.m_ripples.begin(); it != m_mgr.m_ripples.end(); ++it)
	{
		CRippleFX *ripple = *it;

		if (!ripple->m_timed && !ripple->m_rendered)
			continue;

		if (ripple->AffectsNode(node, &toModel))
			m_mgr.m_node_ripples.push_back(ripple);
	}
}

/* s2_proto 0x380710: new; the sum of the node's ripples at a point: x and z for the normal, y the height; *vertical when one of them moves the vertices */
bool zdb::CRippleFX::GetDisplacement(const CPnt3D *pos, CPnt3D *out, bool *vertical)
{
	bool any = false;
	f32 level = 0.0f;

	*out = CPnt3D::zero;
	*vertical = false;

	for (std::list<CRippleFX *>::iterator it = m_mgr.m_node_ripples.begin(); it != m_mgr.m_node_ripples.end(); ++it)
	{
		CRippleFX *ripple = *it;
		CPnt3D wave;

		if (!ripple->GetWaveHeight(pos, &wave))
			continue;

		out->Add(&wave, out);
		any = true;

		if (ripple->m_vertical)
		{
			*vertical = true;
			level = ripple->m_level;
		}
	}

	if (*vertical)
		out->y += level;

	return any;
}

/* s2_proto 0x3803e0: new; the ripples that reach the node set its vertices' normals and heights */
void zdb::CRippleFX::ApplyToNodes(zdb::CNode *node)
{
	CollectNodeRipples(node);

	if (m_mgr.m_node_ripples.size() == 0)
		return;

	for (CVisualVector::iterator it = node->m_visual.begin(); it != node->m_visual.end(); ++it)
	{
		CVisual *visual = *it;
		CVisData walk;

		walk.Clear();

		for (CVisData *data = walk.SelectPosVertex(visual, 0, 0); data != NULL; data = data->NextPosVertex())
		{
			CPnt3D pos;
			CPnt3D wave;
			bool vertical;

			UnpackPosition(data, &pos);

			if (!GetDisplacement(&pos, &wave, &vertical))
				continue;

			/* the ELF reads the old normal into it first */
			CPnt3D normal;

			normal.x = wave.x;
			normal.y = 1.0f;
			normal.z = wave.z;
			normal.Normalize();
			data->m_vertex[3] = (s16)(s32)(32767.5f * normal.x);
			data->m_vertex[6] = (s16)(s32)(32767.5f * normal.y);
			data->m_vertex[7] = (s16)(s32)(32767.5f * normal.z);

			if (vertical)
			{
				pos.y = wave.y;
				PackPosition(data, &pos);
			}
		}
	}
}

/* s2_proto 0x3803b0: new; every ripple and every group gone */
void zdb::CRippleFX::Uninit()
{
	/* CMission::ReOpen_Unload1 (0x225294 (s2)) and Close (0x2240fc (s2)) */
	Clear();
	FreeGroups();
}

/* s2_proto 0x380250: new; every ripple deleted, its nodes' vertices back at rest */
void zdb::CRippleFX::Clear()
{
	/* ELF quirk kept: the names (SetName) are not freed */
	m_mgr.m_node_ripples.clear();

	{
		CNodeVector empty;

		m_mgr.m_nodes.clear();
		m_mgr.m_nodes.swap(empty);
	}

	for (std::list<CRippleFX *>::iterator it = m_mgr.m_ripples.begin(); it != m_mgr.m_ripples.end();)
	{
		CRippleFX *ripple = *it;
		u32 i = 0;

		while (CNode *node = ripple->GetNode(i))
		{
			ripple->ResetNode(node);
			i++;
		}

		it = m_mgr.m_ripples.erase(it);
		delete ripple;
	}
}

/* s2_proto 0x380150: new; every group deleted */
void zdb::CRippleFX::FreeGroups()
{
	for (std::list<CRippleGroup *>::iterator it = m_mgr.m_groups.begin(); it != m_mgr.m_groups.end();)
	{
		CRippleGroup *group = *it;

		it = m_mgr.m_groups.erase(it);
		delete group;
	}
}

/* s2_proto 0x380090: new; the ripple of a name (SetName), NULL when there is none */
zdb::CRippleFX * zdb::CRippleFX::FindRipple(const char *name)
{
	CRippleFX *found = NULL;

	if (name == NULL)
		return NULL;

	for (std::list<CRippleFX *>::iterator it = m_mgr.m_ripples.begin(); it != m_mgr.m_ripples.end() && found == NULL; ++it)
	{
		CRippleFX *ripple = *it;

		if (ripple->m_name != NULL && strcmp(ripple->m_name, name) == 0)
			found = ripple;
	}

	return found;
}

/* port: file-local helper, inline in the ELF (StartGroup, StartAtNode): the centre is within 1 of
   pos on every axis */
static inline bool IsAt(zdb::CRippleFX *ripple, const CPnt3D *pos)
{
	return fabsf(ripple->GetCenter()->x - pos->x) < 1.0f &&
		fabsf(ripple->GetCenter()->y - pos->y) < 1.0f &&
		fabsf(ripple->GetCenter()->z - pos->z) < 1.0f;
}

/* s2_proto 0x37fe20: new; a new ripple on a node, NULL when it has one there already */
zdb::CRippleFX * zdb::CRippleFX::StartAtNode(zdb::CNode *node, const CPnt3D *pos, f32 speed, f32 amplitude, f32 frequency, const f32 *life)
{
	bool free = true;

	for (std::list<CRippleFX *>::iterator it = m_mgr.m_ripples.begin(); it != m_mgr.m_ripples.end() && free; ++it)
	{
		if ((*it)->GetNode(0) == node && pos != NULL && IsAt(*it, pos))
			free = false;
	}

	if (!free)
		return NULL;

	CRippleFX *ripple = new CRippleFX;

	return ripple != NULL ? ripple->Create(node, pos, speed, amplitude, frequency, life) : NULL;
}

/* s2_proto 0x37fb50: new; a new ripple on the group of a name, NULL without the group or when it has one there already */
zdb::CRippleFX * zdb::CRippleFX::StartGroup(const char *name, const CPnt3D *pos, f32 speed, f32 amplitude, f32 frequency, const f32 *life)
{
	bool free = true;
	CRippleGroup *group = NULL;

	for (std::list<CRippleGroup *>::iterator it = m_mgr.m_groups.begin(); it != m_mgr.m_groups.end() && group == NULL; ++it)
	{
		if (strcmp((*it)->m_name, name) == 0)
			group = *it;
	}

	for (std::list<CRippleFX *>::iterator it = m_mgr.m_ripples.begin(); it != m_mgr.m_ripples.end() && free; ++it)
	{
		if ((*it)->m_group == group && pos != NULL && IsAt(*it, pos))
			free = false;
	}

	if (!free || group == NULL)
		return NULL;

	CRippleFX *ripple = new CRippleFX;

	return ripple != NULL ? ripple->Create(group, pos, speed, amplitude, frequency, life) : NULL;
}

/* s2_proto 0x37f990: new; a new ripple on the group that has the node nearest to pos */
zdb::CRippleFX * zdb::CRippleFX::StartAtNearestGroup(const CPnt3D *pos, f32 speed, f32 amplitude, f32 frequency, const f32 *life)
{
	CRippleGroup *nearest = NULL;
	f32 best = 0.0f; /* port: the ELF sets it with the first node */

	if (pos != NULL)
	{
		for (std::list<CRippleGroup *>::iterator it = m_mgr.m_groups.begin(); it != m_mgr.m_groups.end(); ++it)
		{
			CRippleGroup *group = *it;
			u32 i = 0;

			while (CNode *node = group->m_nodes.GetNode(i))
			{
				CPnt3D world = CPnt3D::zero;
				CPnt3D diff;

				node->TransformToWorld(world);
				world.Sub(pos, &diff);

				f32 distance = diff.Normalize();

				if (nearest == NULL || distance < best)
				{
					best = distance;
					nearest = group;
				}

				i++;
			}
		}
	}

	if (nearest == NULL)
		return NULL;

	CRippleFX *ripple = new CRippleFX;

	return ripple != NULL ? ripple->Create(nearest, pos, speed, amplitude, frequency, life) : NULL;
}

/* s2_proto 0x37f850: new; the group of a name, made when there is none */
zdb::CRippleGroup * zdb::CRippleFX::GetGroup(const char *name)
{
	/* zAnimRippleNodeGroupTick (0x1e0760 (s2)) */
	CRippleGroup *group = NULL;

	for (std::list<CRippleGroup *>::iterator it = m_mgr.m_groups.begin(); it != m_mgr.m_groups.end() && group == NULL; ++it)
	{
		if (strcmp((*it)->m_name, name) == 0)
			group = *it;
	}

	if (group == NULL)
	{
		group = new CRippleGroup(name);
		m_mgr.m_groups.push_back(group);
	}

	return group;
}

/* s2_proto 0x37f7d0: new; a node joins a group, once */
void zdb::CRippleFX::AddNodeToGroup(zdb::CRippleGroup *group, zdb::CNode *node)
{
	if (node == NULL || group->m_nodes.Exists(node))
		return;

	group->m_nodes.push_back(node); /* the ELF reserves one more first */
}

/* s2_proto 0x37f690: new; a ripple on one node joins the list */
zdb::CRippleFX * zdb::CRippleFX::Create(zdb::CNode *node, const CPnt3D *pos, f32 speed, f32 amplitude, f32 frequency, const f32 *life)
{
	Init();
	m_node = node;

	if (pos != NULL)
		m_center = *pos;

	m_speed = speed;
	m_amplitude = amplitude;
	m_amplitude_max = amplitude;
	m_frequency = frequency;

	if (life != NULL && !(*life <= 0.0f))
	{
		m_timed = 1;
		m_life = *life;
		m_rising = 1;
		m_amplitude_rate = m_amplitude_max / 0.25f; /* there in a quarter second */
		m_amplitude = 0.0f;
	}

	m_mgr.m_ripples.push_back(this);
	return this;
}

/* s2_proto 0x37f550: new; a ripple on a group of nodes joins the list */
zdb::CRippleFX * zdb::CRippleFX::Create(zdb::CRippleGroup *group, const CPnt3D *pos, f32 speed, f32 amplitude, f32 frequency, const f32 *life)
{
	Init();
	m_group = group;

	if (pos != NULL)
		m_center = *pos;

	m_speed = speed;
	m_amplitude = amplitude;
	m_amplitude_max = amplitude;
	m_frequency = frequency;

	if (life != NULL && !(*life <= 0.0f))
	{
		m_timed = 1;
		m_life = *life;
		m_rising = 1;
		m_amplitude_rate = m_amplitude_max / 0.25f; /* there in a quarter second */
		m_amplitude = 0.0f;
	}

	m_mgr.m_ripples.push_back(this);
	return this;
}

/* s2_proto 0x37f3b0: new; everything cleared but the box and m_level */
void zdb::CRippleFX::Init()
{
	m_name = NULL;
	m_group = NULL;
	m_node = NULL;
	m_center_node = NULL;
	m_center = CPnt3D::zero;
	m_model_center = CPnt3D::zero;
	m_limited = 0;
	m_growing = 0;
	m_directional = 0;
	m_timed = 0;
	m_rising = 0;
	m_vertical = 0;
	m_height_rising = 0;
	m_rendered = 0;
	m_direction = CPnt3D::zero;
	m_speed = 0.0f;
	m_phase = 0.0f;
	m_radius = 0.0f;
	m_radius_max = 0.0f;
	m_radius_rate = 0.0f;
	m_amplitude = 0.0f;
	m_amplitude_max = 0.0f;
	m_amplitude_rate = 0.0f;
	m_height = 0.0f;
	m_height_max = 0.0f;
	m_height_rate = 0.0f;
	m_frequency = 0.0f;
	m_life = 0.0f;
}

/* s2_proto 0x37f310: new; a name for FindRipple */
void zdb::CRippleFX::SetName(const char *name)
{
	bool changed = true;

	if (m_name != NULL && name != NULL && strcmp(m_name, name) == 0)
		changed = false;

	if (!changed)
		return;

	if (m_name != NULL)
		_zfree(m_name, "vis_ripplefx.cpp", 636);

#ifdef SOCOM_PORT
	/* ELF quirk: without a new name the freed one stays; its one caller always has one */
	m_name = NULL;
#endif

	if (name != NULL)
		m_name = _zstrdup(name, "vis_ripplefx.cpp", 639);
}

/* s2_proto 0x37f170: new; the vertices move too, by up to height; their level is the first vertex's of the first node */
void zdb::CRippleFX::SetHeight(f32 height)
{
	m_vertical = 1;
	m_height = height;
	m_height_max = height;
	m_level = 0.0f;

	CNode *node = GetNode(0);

	if (node != NULL && node->m_visual.size() != 0)
	{
		CVisData walk;

		walk.Clear();

		CVisData *data = walk.SelectPosVertex(node->m_visual[0], 0, 0);

		if (data != NULL)
		{
			CPnt3D pos;

			UnpackPosition(data, &pos);
			m_level = pos.y;
		}
	}

	if (m_timed)
	{
		m_height_rising = 1;
		m_height_rate = m_height_max / 0.25f;
		m_height = 0.0f;
	}
}

/* s2_proto 0x37f100: new; the wave ends at a radius, which grows to its full length in *time seconds */
void zdb::CRippleFX::SetRadius(f32 radius, const f32 *time)
{
	m_limited = 1;
	m_radius_max = radius;

	if (time != NULL)
	{
		m_growing = 1;
		m_radius = 0.0f;
		m_radius_rate = m_radius_max / *time;
	}
	else
		m_radius = m_radius_max;
}

/* s2_proto 0x37ef50: new; m_rendered: one of the ripple's nodes was drawn; then all of them join m_nodes */
void zdb::CRippleFX::CollectNodes()
{
	u32 i = 0;

	m_rendered = 0;

	while (!m_rendered)
	{
		CNode *node = GetNode(i);

		if (node == NULL)
			break;

		if (node->Rendered())
			m_rendered = 1;

		i++;
	}

	if (!m_rendered)
		return;

	i = 0;

	while (CNode *node = GetNode(i))
	{
		if (!m_mgr.m_nodes.Exists(node))
			m_mgr.m_nodes.push_back(node); /* the ELF reserves one more first */

		i++;
	}
}

/* s2_proto 0x37ed30: new; the ripple goes on by dT; true when its time is over */
bool zdb::CRippleFX::Update(f32 dT)
{
	bool over = false;

	if (m_timed)
	{
		m_life -= dT;

		if (m_life <= 0.0f)
			over = true;

		if (!over)
		{
			if (m_rising)
			{
				m_amplitude += m_amplitude_rate * dT;

				if (!(m_amplitude < m_amplitude_max))
				{
					m_rising = 0;
					m_amplitude = m_amplitude_max;
					m_amplitude_rate = m_amplitude / m_life;
				}
			}
			else
			{
				m_amplitude -= m_amplitude_rate * dT;

				if (m_amplitude < 0.0f)
					m_amplitude = 0.0f;
			}

			if (m_vertical)
			{
				if (m_height_rising)
				{
					m_height += m_height_rate * dT;

					if (!(m_height < m_height_max))
					{
						m_height_rising = 0;
						m_height = m_height_max;
						m_height_rate = m_height / m_life;
					}
				}
				else
				{
					m_height -= m_height_rate * dT;

					if (m_height < 0.0f)
						m_height = 0.0f;
				}
			}
		}
	}

	if (!over)
	{
		if (m_growing && m_radius < m_radius_max)
		{
			m_radius += m_radius_rate * dT;

			if (!(m_radius <= m_radius_max))
				m_radius = m_radius_max;
		}

		if (m_timed || m_rendered)
			m_phase -= m_speed * dT;
	}

	return over;
}

/* port: file-local helper, inline in the ELF three times (AffectsNode): the square of the radius
   around the centre touches the node's box, seen from above */
static inline bool TouchesNode(zdb::CRippleFX *ripple, zdb::CNode *node)
{
	CBBox *box = &ripple->m_box;

	box->m_min.x = ripple->m_model_center.x - ripple->m_radius;
	box->m_min.y = ripple->m_model_center.y;
	box->m_min.z = ripple->m_model_center.z - ripple->m_radius;
	box->m_max.x = ripple->m_model_center.x + ripple->m_radius;
	box->m_max.y = ripple->m_model_center.y;
	box->m_max.z = ripple->m_model_center.z + ripple->m_radius;

	const CBBox *other = node->GetBBox();

	return !(other->m_max.x < box->m_min.x) && other->m_min.x <= box->m_max.x &&
		!(other->m_max.z < box->m_min.z) && other->m_min.z <= box->m_max.z;
}

/* s2_proto 0x37e870: new; the node is one of the ripple's (of all nodes, without a node and a group) and in its radius; m_model_center is set for it */
bool zdb::CRippleFX::AffectsNode(zdb::CNode *node, const CMatrix *toModel)
{
	bool affects = false;
	bool transform = true;

	if (m_limited)
	{
		toModel->Transform(GetCenter(), &m_model_center, 1);
		transform = false;

		if (m_node != NULL)
		{
			if (m_node == node)
				affects = TouchesNode(this, node);
		}
		else if (m_group != NULL)
		{
			u32 i = 0;

			while (!affects)
			{
				CNode *member = m_group->m_nodes.GetNode(i);

				if (member == NULL)
					break;

				i++;

				if (member == node)
					affects = TouchesNode(this, node);
			}
		}
		else
			affects = TouchesNode(this, node);
	}
	else if (m_node != NULL)
	{
		if (m_node == node)
			affects = true;
	}
	else if (m_group != NULL)
	{
		u32 i = 0;

		while (!affects)
		{
			CNode *member = m_group->m_nodes.GetNode(i);

			if (member == NULL)
				break;

			i++;

			if (member == node)
				affects = true;
		}
	}

	if (affects && transform)
		toModel->Transform(GetCenter(), &m_model_center, 1);

	return affects;
}

/* s2_proto 0x37e6a0: new; the wave at a point in model space: x and z along the way from the centre, y the height; false outside the radius */
bool zdb::CRippleFX::GetWaveHeight(const CPnt3D *pos, CPnt3D *out)
{
	CPnt3D way;
	f32 distance;
	f32 fade;
	bool in;

	pos->Sub(&m_model_center, &way);

	if (m_directional)
	{
		distance = fabsf(m_direction.x * way.x + m_direction.z * way.z);
		way.Normalize();
	}
	else
		distance = way.Normalize();

	if (m_limited)
	{
		if (distance < m_radius)
		{
			fade = 1.0f - distance / m_radius;
			in = true;
		}
		else
		{
			fade = 0.0f;
			in = false;
		}
	}
	else
	{
		fade = 1.0f;
		in = true;
	}

	if (!in)
		return false;

	f32 wave = fade * cosf(distance * m_frequency + m_phase);
	f32 tilt = wave * m_amplitude;

	out->x = tilt * way.x;
	out->z = tilt * way.z;
	out->y = m_vertical ? wave * m_height : 0.0f;
	return true;
}

/* s2_proto 0x37e420: new; every vertex of the node with its normal straight up and, when the ripple moves the vertices, at its level */
void zdb::CRippleFX::ResetNode(zdb::CNode *node)
{
	for (CVisualVector::iterator it = node->m_visual.begin(); it != node->m_visual.end(); ++it)
	{
		CVisData walk;

		walk.Clear();

		for (CVisData *data = walk.SelectPosVertex(*it, 0, 0); data != NULL; data = data->NextPosVertex())
		{
			if (m_vertical)
			{
				CPnt3D pos;

				UnpackPosition(data, &pos);
				pos.y = m_level;
				PackPosition(data, &pos);
			}

			data->m_vertex[3] = 0;
			data->m_vertex[6] = 32767; /* 32767.5 cut */
			data->m_vertex[7] = 0;
		}
	}
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x527c90: new; the string "vis_ripplefx.cpp" */
