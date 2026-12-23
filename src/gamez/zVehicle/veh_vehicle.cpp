/* CVehicle: SOCOM 2's new unit. A vehicle is a node of the level that the animations move (ai_vehicles.rdr); it takes no
 * part in its own motion, but hurts and throws the characters it meets. The functions stand in the order of CTurret's
 * file (falling addresses). */
#include "gamez/zEntity/zentity.h"
#include "gamez/zNode/znode.h"
#include "gamez/zReader/zrdr.h"
#include "zvehicle.h"

#include <math.h>
#include <string.h>

#include "gamez/zAnim/zanim.h"
#include "gamez/zFTS/zfts.h" /* ParseTeamBlock */
#include "gamez/zNode/node_world.h"
#include "gamez/zUtil/util_stable.h"
#include "posix/strcasecmp.h"

/* the unit's copy of the string table (0x5df960 (s2), one per unit) */
static CSTable MultiplayerMsgStrings;

/* s2_proto 0x559b98: new; the static initialiser sets five bits to 1, 1, 1, 0, 0; read by nothing. guess: the name, after turret_debug_mask */
static struct
{
	u32 m_bit0 : 1;
	u32 m_bit1 : 1;
	u32 m_bit2 : 1;
	u32 m_bit3 : 1;
	u32 m_bit4 : 1;
	u32 m_unused : 27;
} vehicle_debug_mask = { 1, 1, 1, 0, 0, 0 };

/* s2_proto 0x5df990: new; the definitions of ai_vehicles.rdr (the vector's allocator, size 0x5df994 and data 0x5df998) */
CVehicleDefVector CVehicle::m_vehicle_def;

/* s2_proto 0x559b94: new; the vehicles made */
int CVehicle::m_num_vehicles;

/* s2_proto 0x558acc: new; -1: no limit on them */
int CVehicle::m_max_vehicles = -1;

/* port: file-local helper for the string copy Parse has in line (see turret_copy in veh_turret.cpp) */
static void vehicle_copy(char *dest, const char *src)
{
	if (src == NULL)
	{
		dest[0] = '\0';
		return;
	}

	strncpy(dest, src, 31);
	dest[31] = '\0';
}

/* s2_proto 0x3e7c80: new; one VEHICLE entry of ai_vehicles.rdr (name, block) */
void CVehicleDef::Parse(const char *name, _zrdr *reader)
{
	vehicle_copy(m_name, name);

	if (_zrdr *activate = zrdr_findtag(reader, "ACTIVATE"))
	{
		_zrdr *item = activate->Get(0);

		if (item != NULL)
			vehicle_copy(m_activate, item->type == ZRDR_STRING ? item->string : NULL);
	}

	if (_zrdr *box = zrdr_findtag(reader, "COLLISION_BBOX"))
	{
		_zrdr *item = box->Get(0);

		if (item != NULL)
			vehicle_copy(m_bbox, item->type == ZRDR_STRING ? item->string : NULL);

		m_recursive = zrdr_findtag(box, "RECURSIVE") != NULL;
	}

	_zrdr *team = zrdr_findtag(reader, "TEAM");

	if (team != NULL && team->IsArray())
		m_team = ParseTeamBlock(team);
}

/* s2_proto 0x3e7ba0: new; the first definition whose (non-empty) name starts the node name */
CVehicleDef * CVehicleDefVector::PrefixMatch(const char *name)
{
	if (name == NULL)
		return NULL;

	u32 count = size();

	if (strlen(name) == 0 || count == 0)
		return NULL;

	for (u32 i = 0; i < count; i++)
	{
		CVehicleDef *def = &data()[i];
		size_t len = strlen(def->m_name);

		if (len != 0 && strncmp(name, def->m_name, len) == 0)
			return def;
	}

	return NULL;
}

/* s2_proto 0x3e79f0: new; VEHICLE (name block name block ...): one definition per pair; returns how many */
int CVehicleDefVector::Load(const char *name, const char *path)
{
	CRdrFile *file = zrdr_read(name, path, 0);

	if (file != NULL)
	{
		_zrdr *list = zrdr_findtag(file, "VEHICLE");
		u32 count = list != NULL ? list->GetArraySize() : 0;
		resize(count / 2);
		u32 i = 0;

		for (iterator def = begin(); def != end(); ++def, i += 2)
		{
			_zrdr *block = list->Get(i + 1);
			_zrdr *item = list->Get(i); /* ELF: not NULL-tested */
			def->Parse(item->type == ZRDR_STRING ? item->string : NULL, block);
		}
	}

	zrdr_free(file);
	return size();
}

/* s2_proto 0x3e79d0: new; the vehicles' definitions into m_vehicle_def */
int CVehicle::Init(const char *name, const char *path)
{
	return m_vehicle_def.Load(name, path);
}

/* s2_proto 0x3e7930: new; every landmark's tree, then the world's, by the definitions' names (a level without a network game) */
void CVehicle::LoadVehicles()
{
	zdb::CWorld *world = zdb::CWorld::m_world;

	for (zdb::CNodeVector::iterator i = world->m_landmarks.begin(); i != world->m_landmarks.end(); ++i)
		ScanForVehicleDefinitionHookups(*i, true);

	ScanForVehicleDefinitionHookups(world, true);

#ifdef SOCOM_PORT
	SOCOM_PORT_TRACE("VEHICLE: %u definitions, %d vehicles after the scan", (u32)m_vehicle_def.size(), m_num_vehicles);
#endif
}

/* s2_proto 0x3e77b0: new; an entry of vehicles.rdr of the type "vehicle": every node of the entry's name becomes a vehicle by the definition the entry names; always NULL */
CVehicle * CVehicle::LoadVehicle(const CVehicleRdrEntry *entry)
{
	const char *name = entry->m_character;
	const CVehicleDef *def = NULL;

	if (name != NULL)
	{
		for (CVehicleDefVector::iterator i = m_vehicle_def.begin(); i != m_vehicle_def.end(); ++i)
		{
			if (strcasecmp(name, i->m_name) == 0)
			{
				def = &*i;
				break;
			}
		}
	}

	if (def != NULL)
	{
		zdb::CWorld *world = zdb::CWorld::m_world;

		for (zdb::CNodeVector::iterator i = world->m_landmarks.begin(); i != world->m_landmarks.end(); ++i)
			ScanForVehicleHookups(entry->m_name, def, *i, true);

		ScanForVehicleHookups(entry->m_name, def, world, true);
	}

	return NULL;
}

/* s2_proto 0x3e76d0: new */
CVehicle::CVehicle(zdb::CNode *node, const CVehicleDef &def)
	: CEntity(ENT_TYPE_VEHICLE, node)
{
	m_def = &def;
	m_active = 0;
	m_enabled = 0;
	m_has_bbox = 0;
	m_unused = 0;
	m_activate = NULL;
	m_node = node;
	m_root = NULL;
	sceVu0UnitMatrix(m_mtw.m_matrix);
	sceVu0UnitMatrix(m_wtm.m_matrix);
	Init(node, def);
	zdb::CNode *root = node;

	for (zdb::CNode *up = node != NULL ? node->m_parent : NULL; up != NULL && up != zdb::CWorld::m_world; up = up->m_parent)
		root = up;

	m_root = root;
	m_active = 1;
	m_enabled = 1;
	/* not set, as in the target: m_dir_dot, m_move (SampleDynamics sets them) and, without a box, m_bbox */
}

/* s2_proto 0x3e7390: new; the ACTIVATE node, the collision box's lower corners and half diagonal in the box node's space, the team */
void CVehicle::Init(zdb::CNode *node, const CVehicleDef &def)
{
	if (node == NULL)
		return;

	const char *activate = def.m_activate; /* ELF: the array's address is tested ("healthy" never used) */
	m_activate = node->FindChild(activate != NULL ? activate : "healthy", true);
	m_radius = 0.0f;
	const char *bbox = def.m_bbox; /* ELF: tested the same way */
	zdb::CNode *box = bbox != NULL ? node->FindChild(bbox, true) : NULL;

	if (box != NULL)
	{
		m_has_bbox = 1;
		box->UpdateBBoxFromDI(def.m_recursive);
		CBBox *b = box->GetBBox();

		if (b != NULL)
		{
			CPnt3D size;
			b->m_max.Sub(&b->m_min, &size);
			m_radius = 0.5f * sqrtf(size.x * size.x + size.y * size.y + size.z * size.z);
			/* the target works out all eight corners */
			m_bbox[0] = CPnt3D(b->m_max.x, b->m_min.y, b->m_max.z);
			m_bbox[1] = CPnt3D(b->m_max.x, b->m_min.y, b->m_min.z);
			m_bbox[2] = b->m_min;
			m_bbox[3] = CPnt3D(b->m_min.x, b->m_min.y, b->m_max.z);
		}

		box->UpdateBBoxFromDI(true);
	}

	m_radius_sq = m_radius * m_radius;
	SetTeamMask(def.m_team);
	JoinTeam(26);
}

/* port: file-local helper for what both scans have in line: a vehicle on the node, unless m_max_vehicles are made */
static void vehicle_create(zdb::CNode *node, const CVehicleDef *def)
{
	if (node == NULL || !(CVehicle::m_max_vehicles < 0 || CVehicle::m_num_vehicles < CVehicle::m_max_vehicles))
		return;

	CVehicle::m_num_vehicles++;
	CEntity::CreateEntity(new CVehicle(node, *def), false);
#ifdef SOCOM_PORT
	SOCOM_PORT_TRACE("VEHICLE: %s on node %s", def->m_name, node->m_name);
#endif
}

/* s2_proto 0x3e7200: new; a vehicle on every node whose name starts with a definition's name (not below it); type-10 nodes are skipped. Returns the matches */
int CVehicle::ScanForVehicleDefinitionHookups(zdb::CNode *node, bool recurse)
{
	int count = 0;

	if (node == NULL || m_vehicle_def.size() == 0)
		return 0;

	if ((u16)node->m_type == 10)
		return 0;

	if (node->m_name == NULL)
		return 0;

	CVehicleDef *def = m_vehicle_def.PrefixMatch(node->m_name);

	if (def != NULL)
	{
		vehicle_create(node, def);
		count++;
	}
	else if (recurse)
	{
		for (zdb::CNodeVector::iterator i = node->m_child.begin(); i != node->m_child.end(); ++i)
			count += ScanForVehicleDefinitionHookups(*i, recurse);
	}

	return count;
}

/* s2_proto 0x3e7060: new; the same with one definition, on every node of exactly this name */
int CVehicle::ScanForVehicleHookups(const char *name, const CVehicleDef *def, zdb::CNode *node, bool recurse)
{
	int count = 0;

	if (def == NULL || node == NULL)
		return 0;

	if ((u16)node->m_type == 10)
		return 0;

	if (node->m_name == NULL)
		return 0;

	if (strcmp(node->m_name, name) == 0)
	{
		vehicle_create(node, def);
		count++;
	}
	else if (recurse)
	{
		for (zdb::CNodeVector::iterator i = node->m_child.begin(); i != node->m_child.end(); ++i)
			count += ScanForVehicleHookups(name, def, *i, recurse);
	}

	return count;
}

/* s2_proto 0x3e6fc0: new; active while its root is in the scene */
void CVehicle::PreTick(float dT)
{
	m_active = m_root != NULL && m_root->m_active;

	if (m_active)
		SampleDynamics(dT);
}

/* s2_proto 0x3e6f50: new */
void CVehicle::Tick(float dT)
{
	if (!m_active)
		return;

	ComputeNextPosition(dT);

	if (m_has_bbox)
		CollideCharacters(dT);
}

/* s2_proto 0x3e6f40: new; nothing */
void CVehicle::PostTick(float)
{
}

/* s2_proto 0x3e6f20: new; the node's place as SampleDynamics took it last */
void CVehicle::UpdatePosW()
{
	m_posW.x = m_mtw.m_matrix[3][0];
	m_posW.y = m_mtw.m_matrix[3][1];
	m_posW.z = m_mtw.m_matrix[3][2];
}

/* s2_proto 0x3e6f10: new; nothing: the animations move the node */
void CVehicle::ComputeNextPosition(float)
{
}

/* s2_proto 0x3e6df0: new; how the animations moved and turned the node since m_posW was taken */
void CVehicle::SampleDynamics(float dT)
{
	if (m_node == NULL)
		return;

	CPnt3D old = *(const CPnt3D *)&m_mtw.m_matrix[2][0];
	sceVu0UnitMatrix(m_mtw.m_matrix);
	m_node->BuildMTW(m_mtw);
	m_dir_dot = old.x * m_mtw.m_matrix[2][0] + old.y * m_mtw.m_matrix[2][1] + old.z * m_mtw.m_matrix[2][2];
	CPnt3D delta;
	((const CPnt3D *)&m_mtw.m_matrix[3][0])->Sub(&m_posW, &delta);
	m_move = delta;
	CPnt3D vel;
	m_move.Scale(1.0f / dT, &vel);
	m_velW = vel;
}

/* s2_proto 0x3e6c30: new; does the point lie inside the four corners, seen from above; the nearest point of the four sides goes to nearest (while no side was found to have it outside) */
static bool _point_in_quad(const CPnt3D *quad, const CPnt3D *pnt, CPnt3D *nearest)
{
	bool inside = true;
	f32 best = 0.0f;

	for (s32 i = 0; i < 4 && inside; i++)
	{
		const CPnt3D *from = &quad[i];
		const CPnt3D *to = &quad[(i + 1) % 4];
		CPnt3D edge;
		to->Sub(from, &edge);
		CPnt3D rel;
		pnt->Sub(from, &rel);

		if (edge.z * rel.x - edge.x * rel.z < 0.0f)
			inside = false;

		if (inside && nearest != NULL)
		{
			CPnt3D near_point;
			f32 dist;
			pnt->DistToVector(from, to, &near_point, &dist);

			if (i == 0 || dist < best)
			{
				*nearest = near_point;
				best = dist;
			}
		}
	}

	return inside;
}

/* s2_proto 0x3e6710: new; while it moves or turns: every live character of this console in reach whose place lies in the box, widened by a margin, is stunned and gets a throw that waits for the next hit, toward the box's nearest side and out of it, harder in the way it drives; one inside the box itself is killed */
void CVehicle::CollideCharacters(float)
{
	CPnt3D dir = m_velW;
	f32 speed = dir.Normalize();

	if (speed <= 0.00999999978f /* 0x3c23d70a */ && !(m_dir_dot < 0.99990004f /* 0x3f7ff972 */))
		return;

	/* the target adds m_move to m_posW here and does not use the sum */
	bool have_corners = false;
	CPnt3D wide_w[4];
	CPnt3D bbox_w[4];

	for (CTargetList::iterator t = m_targets.begin(); t != m_targets.end(); ++t)
	{
		if (t->m_ent == NULL || t->m_ent->m_type != ENT_TYPE_SEAL)
			continue;

		CZSealBody *seal = static_cast<CZSealBody *>(t->m_ent);

		if (!seal->m_isAlive || !(t->m_distSq < m_radius_sq))
			continue;

		if (seal->m_control != NULL && static_cast<CSealCtrl *>(seal->m_control)->IsRemote())
			continue;

		if (!have_corners)
		{
			/* ELF quirk kept: the first character's margin serves all of them */
			have_corners = true;
			f32 margin = seal->m_state == 9 && seal->m_carry != NULL ? 12.0f : 8.0f;
			CPnt3D wide[4];
			wide[0] = CPnt3D(m_bbox[0].x + margin, m_bbox[0].y, m_bbox[0].z + margin);
			wide[1] = CPnt3D(m_bbox[1].x + margin, m_bbox[1].y, m_bbox[1].z - margin);
			wide[2] = CPnt3D(m_bbox[2].x - margin, m_bbox[2].y, m_bbox[2].z - margin);
			wide[3] = CPnt3D(m_bbox[3].x - margin, m_bbox[3].y, m_bbox[3].z + margin);
			CMatrix m;
			sceVu0UnitMatrix(m.m_matrix);
			m_root->BuildMTW(m); /* ELF quirk kept: the root's matrix, for corners in the box node's space */
			m.Transform(wide, wide_w, 4);
			m.Transform(m_bbox, bbox_w, 4);
		}

		CPnt3D nearest;

		if (!_point_in_quad(wide_w, &seal->m_posW, &nearest))
			continue;

		if (!seal->m_invincible && _point_in_quad(bbox_w, &seal->m_posW, NULL))
		{
			seal->DamageAllLocations(1.0f);
			seal->UpdateHealth(DAMAGE_LOCATION::BODY, SEAL_DEATH_TYPE::DEATH_FALLING);
		}

		CPnt3D toward = t->m_vec;
		toward.Normalize();
		f32 impact = 2.5f;
		f32 fling = 0.0f;
		f32 ahead = dir.x * toward.x + dir.y * toward.y + dir.z * toward.z;

		if (!(ahead <= 0.0f))
		{
			impact = 2.5f * ahead;
			fling = ahead * (5.0f /* 0x558ad0 (s2) */ * speed);
		}
		else if (m_dir_dot < 0.99990004f /* 0x3f7ff972 */)
		{
			fling = 5.0f;
		}

		if (fling <= 0.0f)
			continue;

		if (!seal->m_am_stunned && !seal->IsFalling() && !seal->IsLandingFromFall())
		{
			/* the blast stands as far behind him as the nearest side lies before him */
			CPnt3D from;
			nearest.Sub(&seal->m_posW, &nearest);
			seal->m_posW.Sub(&nearest, &from);
			nearest = from;
			/* the throw only waits: the next round or blast that hits him carries it out (FlingBody 0x2bb6d0 (s2)),
			 * unless that brings a throw of its own */
			seal->FlingBodyDelayed(&nearest, fling, 100000.0f);
		}

		seal->AddVehicleImpact(impact, STUN_TASER, NULL);
	}
}

/* s2_proto 0x3e66b0: new; nothing of its own */
CVehicle::~CVehicle()
{
}

/* The rest of this unit in SOCOM 2: library code the compiler made for it, literals and tables */
/* s2_proto 0x3e7e70: new; library instance; std::vector<CVehicleDef>::resize */
/* s2_proto 0x3e7f30: new; library instance; std::vector<CVehicleDef>::erase */
/* s2_proto 0x3e85d0: new; library instance; std::vector<CVehicleDef>::insert */
/* s2_proto 0x52d318: new; the string "COLLISION_BBOX" */
/* s2_proto 0x52d338: new; the string "TEAM" */
/* s2_proto 0x52d340: new; the string "vector::insert length error\n" */
/* s2_proto 0x52d360: new; the string "Memory allocation failure" */
/* s2_proto 0x3e8ed0: new; CVehicleDefVector's destructor, which the compiler makes */
/* s2_proto 0x54f2d0: new; the static initialiser */
/* s2_proto 0x555690: new; CVehicle's table, 25 slots */
/* s2_proto 0x558ad0: new; 5.0, how hard a vehicle throws (CollideCharacters) */
/* s2_proto 0x5df950: new; the exit record of MultiplayerMsgStrings (__register_global_object) */
/* s2_proto 0x5df960: new; MultiplayerMsgStrings, the unit's copy of the string table */
/* s2_proto 0x5df980: new; the exit record of m_vehicle_def (__register_global_object) */
/* s2_proto 0x5df994: new; m_vehicle_def's size */
/* s2_proto 0x5df998: new; m_vehicle_def's storage */
