#ifndef NODE_ASSETLIB_H
#define NODE_ASSETLIB_H

/* port: forward declarations for names this header uses */
struct _zanim_cmd_hdr;
struct _zrdr;
#include <list>

#include "gamez/zNode/node_model.h"
#include "gamez/zTexture/ztex.h"
#include "gamez/zSystem/zsys.h"
/* @socom-skeleton decl forward */
namespace zdb {
class CTextureAssetCharacters;
}
/* @socom-skeleton end forward */

namespace zdb
{
	class CModel;
	class CTexture;
	class CTexPalette;
	class CLight;
}

namespace zdb
{
	class CAssetLib
	{
		friend class CAssetList;
	public:
		CAssetLib(const char* name);

		CTexHandle* AddTexture(const char* name); /* SOCOM 2: both return the handle, NULL without one (was bool) */
		CTexHandle* AddTexture(CTexture* texture);
		CModel* AddModel(CModel* model);
		CTexPalette* AddPalette(CTexPalette* palette, bool checkDuplicate);

		bool IsNamed(const char* name) const;
		char* RootName() const;

		char* m_name;
		char* m_filename; /* SOCOM 2: new member; +0x4: NULL from the constructor and freed by the destructor, nothing found that
		                     sets it. guess: the name */

		CModelVector m_models;
		CTexList m_textures;
		CTexPalList m_palettes;

		bool m_autoload;
		bool m_locked;
		bool m_gearlib;

		_RenderPhase m_renderphase;

		void* m_texture_buffer;
		void* m_model_buffer;

		s32 m_iRefCount;
		/* @socom-skeleton decl Q23zdb9CAssetLib */
public:
		~CAssetLib();
		char * RootName();
		bool IsNamed(const char *);
		/* SOCOM 2: the static m_conflictresolver is gone */
		CModel* GetModel(const char* name) { return m_models.GetModel(name); } /* 0x25e1a0 (s2) */
		void RemoveModel(CModel* model);                                       /* 0x25e050 (s2) */
		/* @socom-skeleton end Q23zdb9CAssetLib */
	};

	class CAssetList : public std::list<CAssetLib*>
	{
	public:
		CTexHandle* GetTexHandle(const char* name);
		CAssetLib* FindLib(const char* name);
		CModel* GetModel(const char* name);

		/* __dt__Q23zdb10CAssetListFv 0x231b20 (registered by __sinit_node_assetlib.cpp for
		 * g_assetsRecycle and CAssetMgr::m_assets: runs at static destruction only): Clear()
		 * inline - each library deleted, its slot NULLed, the nodes erased, m_cache_model NULL -
		 * then the list's own destructor */
		/* s2_proto 0x266fd0: deviating; compiler only; Clear and the list's destructor, the nodes freed by another library function */
		~CAssetList() { Clear(); }

		CAssetList() { m_cache_model = NULL; } /* 0x2666e0 (s2), new in SOCOM 2 */
		void ClearCacheModel() { m_cache_model = NULL; } /* 0x257180 (s2) */
		static CAssetLib* AddLib(const char* name);        /* 0x2660b0 (s2) */
		CAssetLib* FindLibByTexture(const char* name);     /* 0x2661d0 (s2) */
		CAssetLib* FindLibByModel(const char* name);       /* 0x266260 (s2) */
		CTexHandle* FindTexHandle(_RenderPhase phase, CTexHandle* handle); /* 0x2664a0 (s2) */

		CModel* m_cache_model;
		/* @socom-skeleton decl Q23zdb10CAssetList */
public:
		void Clear();
		zdb::CAssetLib * FindLib(zdb::_RenderPhase);
		/* @socom-skeleton end Q23zdb10CAssetList */
	};

	class CAssetMgr
	{
	public:
		static CAssetLib* GetLoadedLibRef(const char* name);

		static CAssetList& GetAssetList() { return m_assets; } /* 0x257190 (s2) */

		static CAssetList m_assets;
		/* @socom-skeleton decl Q23zdb9CAssetMgr */
public:
		static void ReleaseLibRef(zdb::CAssetLib *);
		/* @socom-skeleton end Q23zdb9CAssetMgr */
	};
}

extern void HookupLib(zdb::CAssetLib* lib);
/* @socom-skeleton decl 5CWind */
class CWind
{
public:
	static void RegisterAnimCommands();
	static _zanim_cmd_hdr * CmdParseWind(_zrdr *);
	static bool CmdTickWind(_zanim_cmd_hdr *, float *);
	void Tick(float);
	void TickGoal(float);
	void Reset();

	/* members: DWARF CWind (global), 104 bytes. SOCOM 2: m_Wind stands first (was after m_Azimuth) */
	CPnt4D m_Wind;
	f32 m_AzimuthGoal;
	f32 m_ZenithGoal;
	f32 m_SpeedGoal;
	f32 m_AzimuthGoalDelta;
	f32 m_ZenithGoalDelta;
	f32 m_SpeedGoalDelta;
	f32 m_Azimuth;
	f32 m_Zenith;
	f32 m_Speed;
	f32 m_AzimuthOffset;
	f32 m_MinAzimuthOffset;
	f32 m_MaxAzimuthOffset;
	f32 m_ZenithOffset;
	f32 m_MinZenithOffset;
	f32 m_MaxZenithOffset;
	f32 m_AzimuthOffsetVelocity;
	f32 m_ZenithOffsetVelocity;
	f32 m_SpeedOffset;
	f32 m_MinSpeedOffset;
	f32 m_MaxSpeedOffset;
	f32 m_SpeedOffsetVelocity;
	bool m_TickAzimuth;
	bool m_TickZenith;
	bool m_TickSpeed;
	bool m_TickGoal;
};
/* @socom-skeleton end 5CWind */
/* port: forward declaration for the region below (zdb::CLightMap is in node_light.h) */
namespace zdb { class CLightMap; }
/* @socom-skeleton decl Q23zdb15CLightMapVector */
namespace zdb {
class CLightMapVector : public std::vector<zdb::CLightMap*> /* DWARF: MSL pointer storage; the elements are the
                                                              CLightMap* CWorld::AddLightMap and CPipe::BuildLightMapList insert */
{
public:
	bool Exists(const zdb::CLightMap *); /* 0x224700 returns the find result (v0) */
};
}
/* @socom-skeleton end Q23zdb15CLightMapVector */

/* SOCOM 2: a texture projected onto the nodes in a box: made of a node by CWorld::AddProjectedMap, collected
   by CPipe::BuildProjectedMapList. 0x70 bytes; guess: the names of the members */
namespace zdb {
class CProjectedMap
{
public:
	CProjectedMap(CNode* node); /* 0x264970 (s2) */
	void BuildMatrix();         /* 0x264760 (s2) */

	CMatrix m_worldToUV;
	CPnt3D m_size;      /* +0x40 */
	CNode* m_node;      /* +0x4c */
	CTexture* m_texture; /* +0x50: the first one of the node's first visual (UpdateProjectedMaps); not set by the constructor */
	CBBox m_bbox;       /* +0x54: in world space */
	u32 m_unk6c;
};

/* the name is the symbol's (__dt__Q23zdb19CProjectedMapVectorFv) */
class CProjectedMapVector : public std::vector<CProjectedMap*>
{
};
}
/* @socom-skeleton decl Q23zdb20CProjectedMap_Object */
/* SOCOM 2 has it no more: the class, its constructor and destructor (node_projectedmap.cpp) and CWorld's member are gone: CProjectedMapVector (above) has their place */
/* @socom-skeleton end Q23zdb20CProjectedMap_Object */
/* @socom-skeleton decl Q23zdb26CTextureAssetCharacterList */
namespace zdb {
class CTextureAssetCharacterList : public std::list<void const*> /* port: element type from MSL pointer storage in DWARF; real element unproven */
{
public:
	iterator TestFOV(zdb::CCamera *, zdb::CTextureAssetCharacters **); /* returns the iterator through the hidden result pointer (0x22daf0) */
};
}
/* @socom-skeleton end Q23zdb26CTextureAssetCharacterList */
/* @socom-skeleton decl Q23zdb23CTextureAssetCharacters */
namespace zdb {
class CTextureAssetCharacters
{
public:
	int TestFOV(zdb::CCamera *); /* 0x22d880 returns the in-view count it leaves at +0x0 */
	CTextureAssetCharacters(zdb::CAssetLib *, zdb::CNode *, zdb::CDynTexList *);
	/* port: unproven names - members from the accesses in the constructor (0x22d6d0), TestFOV
	   (0x22d880) and CPipe::RenderWorld (0x244ce0); no DWARF class body */
	s32 m_numInFOV;          /* +0x00 */
	CAssetLib* m_assetLib;   /* +0x04 */
	CNodeVector m_nodes;     /* +0x08 */
	CGSTexBuffer* m_texBuffer; /* +0x14 */
};
}
/* @socom-skeleton end Q23zdb23CTextureAssetCharacters */
namespace zdb {
/* DWARF zdb::CTickLight: 12 bytes (element of CTickLightList) */
class CTickLight
{
public:
	CLight* m_pLight;
	u8 m_state; /* port: unproven (1-byte state or flag) */
	f32 m_scale;
};
}
/* @socom-skeleton decl Q23zdb14CTickLightList */
namespace zdb {
class CTickLightList : public std::vector<CTickLight>
{
public:
};
}
/* @socom-skeleton end Q23zdb14CTickLightList */
namespace zdb
{
	void EmptyAssetRecycleBin(); /* EmptyAssetRecycleBin__3zdbFv (node_assetlib.cpp) */
}
#endif