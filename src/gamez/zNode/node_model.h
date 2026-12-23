#ifndef NODE_MODEL_H
#define NODE_MODEL_H
#include <vector>

#include "znode.h"

#include "gamez/zAssetLib/assetlib_vector.h"

namespace zdb
{
	class CModel : public CNode
	{
	public:
		CModel(const char* name);

		static CModel* Create(CSaveLoad& sload, CAssetLib* library);

		bool Read(CSaveLoad& sload);
		void Release(CNode* node);

		void SetAssetLib(CAssetLib* library) { m_AssetLib = library; } /* 0x257170 (s2) */

		/* SOCOM 2: m_bForceExport +0xc0, m_variant +0xc4, m_list +0xc8, m_bbox_valid +0xd4, m_AssetLib
		   +0xd8 (the constructor clears them in SOCOM 1's order of the names, 0x25e1b0 (s2)); 220 bytes as before */
		bool m_bForceExport;
		s32 m_variant;
		CRefList m_list;
		bool m_bbox_valid;
		CAssetLib* m_AssetLib;
		/* @socom-skeleton decl Q23zdb6CModel */
public:
		virtual ~CModel();
		/* @socom-skeleton end Q23zdb6CModel */
	};

	class CModelVector : public std::vector<CModel*>
	{
	public:
		CModelVector() {}

		CModel* GetModel(const char* name);
	};
}
#endif