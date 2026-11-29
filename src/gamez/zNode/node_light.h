#ifndef NODE_LIGHT_H
#define NODE_LIGHT_H
#include <list>

#include "znode.h"
/* @socom-skeleton decl forward */
namespace zdb {
class CTickLightList;
}
/* @socom-skeleton end forward */

namespace zdb
{
	/* release 0x489850: deviating; __vt__Q23zdb6CLight (0x471f40): 64 bytes, was 68: the _Write slot CLight added (+0x40) is gone (CLight::_Write removed); the others as before */
	class CLight : public CNode
	{
	public:
		CLight();

		CLight* _Copy(const CNode*);
		/* _Write is removed in the release (it was virtual: __vt__Q23zdb6CLight +0x40, the slot CLight added) */

		bool Read(CSaveLoad&); /* overrides +0x30 */

		bool SetActive(bool); /* overrides +0x34 (CNode::SetActive is virtual) */
		CBBox* UpdateBBox(bool); /* overrides +0x38 */

		f32 m_maxRangeSq;
		f32 m_maxRange;
		f32 m_minRange;
		f32 m_invMaxRange;
		f32 m_invDeltaRange;
		f32 m_opacity;
		CPnt3D m_diffuse;
		u32 m_appliedToNode; /* +0xe4, DWARF uint: BuildNodeLocalLightList's call counter (lw / sw 228 at 0x243fdc / 0x243fe8), so a light listed in several grid cells is added once per node */
		CPnt3D m_WorldPosition;
		/* @socom-skeleton decl Q23zdb6CLight */
public:
		virtual ~CLight();
		virtual zdb::CNode * _Copy(zdb::CNode *) const;
		static zdb::CTickLightList m_tick_list;
		/* @socom-skeleton end Q23zdb6CLight */
	};

	/* release 0x489810: deviating; __vt__Q23zdb9CLightMap (0x471ef0): 64 bytes, was 68: CLight's _Write slot (+0x40) is gone */
	class CLightMap : public CLight
	{
	public:
		CLightMap();

		CLightMap* _Copy(const CNode*);

		void SetTexture(CTexture*);

		CTexture* m_pTex;
		CMatrix m_worldToUV;
		CPnt4D m_dir;
		u32 m_isShadow : 1;
		u32 m_isReflection : 1;
		BLENDMODE m_blendmode;
		f32 m_SpecularFade;
		CNode* m_instance;
		/* @socom-skeleton decl Q23zdb9CLightMap */
public:
		virtual ~CLightMap();
		virtual zdb::CNode * _Copy(zdb::CNode *) const;
		/* @socom-skeleton end Q23zdb9CLightMap */
	};

	class CLightList : public std::list<CLight*>
	{

	};
}

void LightList_Search(zdb::CNode* node, zdb::CLightList& lightList);
#endif