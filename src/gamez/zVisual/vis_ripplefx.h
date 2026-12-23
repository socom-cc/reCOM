/* SOCOM 2's ripples of water and other surfaces (vis_ripplefx.cpp; the file name is in the ELF,
 * 0x527c90 (s2)). SOCOM 1's CRipple (zTexture/ztex.h) is another, older effect.
 * Function names: approved-names.tsv; the members' and the group's names are invented. */
#pragma once

#include "gamez/zNode/znode.h"
#include <list>

namespace zdb
{
	/* A named group of nodes (16 bytes) that a ripple can move together (GetGroup) */
	struct CRippleGroup
	{
		CRippleGroup(const char* name);
		~CRippleGroup();

		char* m_name;        /* +0x0 */
		CNodeVector m_nodes; /* +0x4 */
	};

	/* What the static functions of CRippleFX work on (48 bytes; 0x5d8bb0 (s2)). In the ELF
	 * they take it as their first argument. */
	class CRippleFXMgr
	{
	public:
		CRippleFXMgr();
		~CRippleFXMgr();

		std::list<class CRippleFX*> m_ripples;      /* +0x0 */
		std::list<CRippleGroup*> m_groups;          /* +0xc */
		CNodeVector m_nodes;                        /* +0x18: the nodes of the ripples in view (UpdateRipples) */
		std::list<class CRippleFX*> m_node_ripples; /* +0x24: those that reach the node in work (CollectNodeRipples) */
	};

	/* One ripple (136 bytes): a wave cos(distance * m_frequency + m_phase) around a point, on the
	 * vertices of a node or a group of nodes. zAnimRippleTick (0x1e0890 (s2)) starts them. */
	class CRippleFX
	{
	public:
		void ResetNode(CNode* node);                                            /* 0x37e420 (s2) */
		bool GetWaveHeight(const CPnt3D* pos, CPnt3D* out);                     /* 0x37e6a0 (s2) */
		bool AffectsNode(CNode* node, const CMatrix* toModel);                  /* 0x37e870 (s2) */
		bool Update(f32 dT);                                                    /* 0x37ed30 (s2) */
		void CollectNodes();                                                    /* 0x37ef50 (s2) */
		void SetRadius(f32 radius, const f32* time);                            /* 0x37f100 (s2) */
		void SetHeight(f32 height);                                             /* 0x37f170 (s2) */
		void SetName(const char* name);                                         /* 0x37f310 (s2) */
		void Init();                                                            /* 0x37f3b0 (s2) */
		CRippleFX* Create(CRippleGroup* group, const CPnt3D* pos, f32 speed, f32 amplitude, f32 frequency, const f32* life); /* 0x37f550 (s2) */
		CRippleFX* Create(CNode* node, const CPnt3D* pos, f32 speed, f32 amplitude, f32 frequency, const f32* life);         /* 0x37f690 (s2) */

		static void AddNodeToGroup(CRippleGroup* group, CNode* node);           /* 0x37f7d0 (s2) */
		static CRippleGroup* GetGroup(const char* name);                        /* 0x37f850 (s2) */
		static CRippleFX* StartAtNearestGroup(const CPnt3D* pos, f32 speed, f32 amplitude, f32 frequency, const f32* life);        /* 0x37f990 (s2) */
		static CRippleFX* StartGroup(const char* name, const CPnt3D* pos, f32 speed, f32 amplitude, f32 frequency, const f32* life); /* 0x37fb50 (s2) */
		static CRippleFX* StartAtNode(CNode* node, const CPnt3D* pos, f32 speed, f32 amplitude, f32 frequency, const f32* life);     /* 0x37fe20 (s2) */
		static CRippleFX* FindRipple(const char* name);                         /* 0x380090 (s2) */
		static void FreeGroups();                                               /* 0x380150 (s2) */
		static void Clear();                                                    /* 0x380250 (s2) */
		static void Uninit();                                                   /* 0x3803b0 (s2) */
		static void ApplyToNodes(CNode* node);                                  /* 0x3803e0 (s2) */
		static bool GetDisplacement(const CPnt3D* pos, CPnt3D* out, bool* vertical); /* 0x380710 (s2) */
		static void CollectNodeRipples(CNode* node);                            /* 0x380850 (s2) */
		static bool UpdateRipples(f32 dT);                                      /* 0x380980 (s2) */
		static bool Tick(f32 dT);                                               /* 0x380ab0 (s2) */

		static CRippleFXMgr m_mgr;

		/* inline in the ELF: the ripple's node, or the group's node at an index */
		CNode* GetNode(u32 index)
		{
			if (index == 0 && m_node != NULL)
				return m_node;

			return m_group != NULL ? m_group->m_nodes.GetNode(index) : NULL;
		}

		/* inline in the ELF: the centre in world space, that of m_center_node when there is one */
		const CPnt3D* GetCenter()
		{
			if (m_center_node != NULL)
			{
				m_center = CPnt3D::zero;
				m_center_node->TransformToWorld(m_center);
			}

			return &m_center;
		}

		CRippleGroup* m_group;    /* +0x0 */
		CNode* m_node;            /* +0x4: in place of a group */
		CNode* m_center_node;     /* +0x8: the centre goes with it (zAnimRippleTick) */
		CPnt3D m_center;          /* +0xc: world space */
		CPnt3D m_model_center;    /* +0x18: in the space of the node in work (AffectsNode) */
		CBBox m_box;              /* +0x24: the radius around it */
		char* m_name;             /* +0x3c */
		u32 m_limited : 1;        /* +0x40: m_radius counts: the wave is 0 there */
		u32 m_growing : 1;        /* m_radius goes up to m_radius_max */
		u32 m_directional : 1;    /* straight waves along m_direction */
		u32 m_timed : 1;          /* ends after m_life */
		u32 m_rising : 1;         /* m_amplitude goes up to its maximum; then down to 0 at the end */
		u32 m_vertical : 1;       /* the vertices move too, not only their normals */
		u32 m_height_rising : 1;  /* as m_rising, m_height */
		u32 m_rendered : 1;       /* one of its nodes was drawn (CollectNodes) */
		u32 m_unused40 : 24;
		CPnt3D m_direction;       /* +0x44 */
		f32 m_speed;              /* +0x50: of m_phase */
		f32 m_phase;              /* +0x54 */
		f32 m_radius;             /* +0x58 */
		f32 m_radius_max;         /* +0x5c */
		f32 m_radius_rate;        /* +0x60 */
		f32 m_amplitude;          /* +0x64: of the normals */
		f32 m_amplitude_max;      /* +0x68 */
		f32 m_amplitude_rate;     /* +0x6c */
		f32 m_level;              /* +0x70: the surface's own height (SetHeight) */
		f32 m_height;             /* +0x74: of the waves */
		f32 m_height_max;         /* +0x78 */
		f32 m_height_rate;        /* +0x7c */
		f32 m_frequency;          /* +0x80 */
		f32 m_life;               /* +0x84: seconds left */
	};
}
