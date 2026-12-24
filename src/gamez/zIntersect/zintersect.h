#ifndef ZINTERSECT_H
#define ZINTERSECT_H

/* port: forward declarations for names this header uses */
class CRdrFile;
class CSnd;
#include <map>
#include <string>
#include <vector>

#include "gamez/zMath/zmath.h"
#include "gamez/zSystem/zsys.h"

class CZSealBody; /* reads CDI::m_pts (StartLadderClimb) */
class Particle; /* reads CDI::m_pts (Create3Sided 0x232a50) */

namespace zdb
{
    class CNode;
    class CSaveLoad;
}

namespace zdb
{
    class CDI;

    struct DI_PARAMS
    {
        /* SOCOM 2: the plane normal m_nrm (a CPnt4D, first) is gone: the VU0 microcode takes it from the corners
           (CDI::LoadPolyVU0). The structure is 12 bytes, was 28; so is the "params" key (CDI::Read) */
        u32 m_region;
        u32 m_refcount;
        u32 m_ditype : 2;
        u32 m_ptcount : 8;
        u32 m_material : 8;
        u32 m_cameratype : 2;
        u32 m_appflags : 3;
        u32 m_inside : 1;
        u32 m_shadow : 2;
        u32 m_setinside : 1; /* release: new member; bit 2 of byte +0x1b (bit 26), was the lowest bit of m_reserved; name: the user's decision, row M132 - a ground DI with it set gives its m_inside to the seal standing on it (0x2ac0f0 (release), seal_env.cpp, called from CZSealBody::PostCheckDIDown); set (1) at 0x220154 (release) */
        /* SOCOM 2: the five bits left are used (were m_reserved); names: guesses, from their readers */
        u32 m_reverbindex : 1; /* bit 27: what IntersectStruct::GetReverbIndex (0x24f760 (s2)) gives the cameras of CAppCamera */
        u32 m_slidetype : 3; /* bits 28-30: CZSealBody::HandleSliding (0x291e90 (s2)): 0 a seal always slides, 1 never, else by the slope; the constructor sets 4 */
        u32 m_projectedmap : 1; /* bit 31: SealProcessAltitude (0x2ee820 (s2)) hands it to the node of the seal standing on it, for CPipe::BuildProjectedMapList (0x27ddc0 (s2)) */
    };

    struct IntersectStruct
    {
        CPnt3D m_pos;
        CDI* m_poly; /* DWARF +0xc */
        CPnt3D m_norm;
        CNode* m_node;
        /* @socom-skeleton decl Q23zdb15IntersectStruct */
public:
        unsigned int GetMaterial();
        unsigned int GetRegion();
        unsigned char IsInside();
        bool GetReverbIndex(); /* SOCOM 2: new, 0x24f760 (s2) */
        bool GetIntersectedEdgePointsY(CPnt3D *); /* 0x21c130 returns 0/1 */
        bool GetIntersectedEdgePoints(CPnt3D *, CPnt3D *); /* 0x21bf20 returns 0/1 */
        /* @socom-skeleton end Q23zdb15IntersectStruct */
    };

    struct DiIntersect
    {
        DiIntersect(s32 count = 8); /* 0x21c750; the default constructor (__defctor 0x258eb0) passes 8. Was an empty DiIntersect() that left m_Intersects unset, so ~DiIntersect freed a stale pointer */
        
        u32 m_Type : 16;
        u32 m_IntersectCharacters : 1;
        u32 m_AltitudeCharacters : 1;
        u32 m_ProximityCharacters : 1;
        u32 m_NodeExOnly : 1; /* release: new member; bit 3 of byte +2, was the lowest bit of m_Unused; name: the user's decision, row M133 - with it set CGrid::NodeGetIntersectBatch keeps a node only when it has a CNodeEx (m_nodeEx, 0x216678 (release)); PlacedExplosive::PreTick and CZProjectile::PreTick set it before RegProximityDelayed (0x32e4b0, 0x3338c0 (release)); cleared by this constructor (0x2202e8 (release)) and by CZProjectileList::GetNextIndirectFireDI and GetNextDirectFireDI on the DI they return (0x334a6c, 0x334b6c (release)) */
        u32 m_Unused : 12; /* release: 12 bits, was 13 (m_NodeExOnly took the lowest) */

        /* The release constructor (0x220210..0x220258 (release)) runs two empty two-element
           constructor loops over +0x04..+0x1c and +0x1c..+0x34, as for arrays CPnt3D[2]; the
           prototype's has none. Kept as four members (offsets unchanged; see the stage 4 note) */
        CPnt3D m_Tail;
        CPnt3D m_Tip;
        CPnt3D m_MTail;
        CPnt3D m_MTip;

        s32 m_Cnt;
        s32 m_BufCnt;

        CNode* m_Node;
        CNode* m_TreeDoneNode;
        IntersectStruct* m_Intersects;
        /* @socom-skeleton decl Q23zdb11DiIntersect */
public:
        void SortNearToFar(int *, float *);
        zdb::IntersectStruct * GetNearestIntersect();
        zdb::IntersectStruct * GetHighestAltitude(const CPnt3D *, float);
        void LoadTipAndTail();
        /* SOCOM 2 (0x33d8c0 (s2)), new: in line in SOCOM 1; whether the line takes characters */
        void SetIntersectCharacters(bool characters) { m_IntersectCharacters = characters; }
        ~DiIntersect();
        /* @socom-skeleton end Q23zdb11DiIntersect */
    };

    class CHit : public IntersectStruct
    {
    public:
        CPnt3D m_hit0;
        CPnt3D m_hit1;
    };
    
    class CDI : public DI_PARAMS
    {
    public:
        enum class CDIType
        {
            type_00,
            type_01,
            type_02,
            type_03,
            type_04
        };
        
        CDI();

        static CDI* Create(CSaveLoad& sload);

        void Allocate(size_t size);
        void Free();
        bool Read(CSaveLoad& sload);

        s32 GetEdgeIntersects(CPnt3D* firstPoint, CPnt3D* secondPoint, CPnt3D* edge) const;
        s32 GetEdgeIntersectsY(CPnt3D* firstPoint, CPnt3D* secondPoint) const;

        /* pure in __vt__Q23zdb3CDI (slots +0x14/+0x18 are 0); CDIPoly/CDIBBox/CDIDummy
           define them. Both return whether the DI was hit. */
        virtual bool GetIntersect(DiIntersect* di) = 0;
        virtual bool GetAltitude(DiIntersect* di) = 0;

        void LoadPolyVU0(); /* SOCOM 2: new, 0x2506f0 (s2); a DI without points must not come here (CDIBBox) */

        static u32 m_backface_mask; /* 0x474e68 (.sdata, 32); CGrid::GetAltitude sets 32 */
        friend class ::Particle; /* port: access - Create3Sided 0x232a50 reads the points (MW has no access checks in the ELF) */
        friend class CNode; /* port: access - CNode::UpdateBBoxFromDI 0x229870 reads the points */
        friend class ::CZSealBody; /* port: access - StartLadderClimb 0x2eaa70 (s2) reads the points */
        friend class CDIBBox; /* port: access - CDIBBox::SetCDIBBox 0x21c7f0 fills its polys' points */
    protected: /* CDIPoly::GetAltitude 0x21e23c reads the points */
        CPnt4D* m_pts;
        /* @socom-skeleton decl Q23zdb3CDI */
public:
        virtual ~CDI();
        virtual void Allocate(int);
        int GetEdgeIntersects(CPnt3D *, CPnt3D *, CPnt3D *);
        int GetEdgeIntersectsY(CPnt3D *, CPnt3D *);
        void SetEdgeVecsAndNorm();
        unsigned int Release();
        /* @socom-skeleton end Q23zdb3CDI */
    };

    class CDIVector : public std::vector<CDI*>
    {
    public:
        /* port: Exists(CDI*) is not declared: the ELF has only Exists__Q23zdb9CDIVectorFPCQ23zdb3CDI (the region below) */
        /* inline in CNode's ctor (0x22862c): stop at the first hit, no back faces */
        CDIVector() : m_bStopAtFirstIntersection(1), m_bReturnBackFaceIntersections(0), m_padding(0) {}
        u8 m_bStopAtFirstIntersection : 1; /* DWARF +0xc bit 0: CGrid::NodeGetIntersect(Batch) end a node's DI loop at its first hit */
        u8 m_bReturnBackFaceIntersections : 1; /* DWARF +0xc bit 1: CDI::m_backface_mask 0x30 instead of 0x20 (the seal ctor 0x2584cc sets it on its skeleton) */
        u8 m_padding : 6;
        /* @socom-skeleton decl Q23zdb9CDIVector */
public:
        bool Exists(const zdb::CDI *);
        /* @socom-skeleton end Q23zdb9CDIVector */
    };

    class CDIPoly : public CDI
    {
        
	/* @socom-skeleton decl Q23zdb7CDIPoly */
public:
	virtual ~CDIPoly();
	virtual bool GetIntersect(zdb::DiIntersect *);
	virtual bool GetAltitude(zdb::DiIntersect *);
	CDIPoly();
	/* @socom-skeleton end Q23zdb7CDIPoly */
    };
}
/* @socom-skeleton decl 11CMaterialEx */
/* A soil/material record from the mission's materials reader (SOILS). No DWARF record:
 * the 60-byte layout is from the constructor 0x21f350, ReadMaterials 0x21e730 and
 * SetDefaultMaterial 0x21e4d0; member names follow the reader tags (port: names guessed). */
class CMaterialEx
{
public:
	CMaterialEx();
	/* SOCOM 2: calls (0x2513e0, 0x2513d0, 0x252070, 0x252000 (s2)), were inline */
	const char* GetName() const;
	const char* GetDecalName() const;
	void SetName(const char* name);
	void SetDecalName(const char* name);

	char* m_name; /* +0x00 NAME (zstrdup) */
	char* m_decal; /* +0x04 DECAL (zstrdup) */
	CSnd* m_step_sound; /* +0x08 STEPSOUND */
	CSnd* m_stealth_step_sound; /* +0x0c STEALTH_STEPSOUND */
	CSnd* m_crawl_sound; /* +0x10 CRAWLSOUND */
	CSnd* m_land_sound; /* +0x14 LANDSOUND */
	int m_weapon_anim; /* +0x18 WEAPONANIM: index of another material */
	float m_opacity; /* +0x1c OPACITY, 1.0 */
	float m_penetration; /* +0x20 PENETRATION */
	float m_ricochet; /* +0x24 RICOCHET */
	float m_elasticity_coeff; /* +0x28 ELASTICITY_COEFF */
	float m_impact_radius_mod; /* +0x2c IMPACT_RADIUS_MOD, 1.0 */
	float m_stealth_factor; /* +0x30 STEALTH_FACTOR, 0.5 */
	float m_foot_step_offset; /* +0x34 FOOT_STEP_OFFSET */
	unsigned int m_volumetric : 1; /* +0x38 bit 0 VOLUMETRIC */
	unsigned int m_liquid : 1; /* bit 1 LIQUID */
	unsigned int m_underwater : 1; /* bit 2 UNDERWATER */
	unsigned int m_particle_system : 1; /* bit 3: set only on the PARTICLE_SYSTEM default */
	unsigned int m_pickup : 1; /* bit 4 PICKUP */
	unsigned int m_reserved : 27; /* bits 5-31: copied by SetDefaultMaterial, never read here */
};
/* @socom-skeleton end 11CMaterialEx */
/* @socom-skeleton decl 16CMaterialExArray */
class CMaterialExArray
{
public:
	static int ResolveMaterialIndex(const char *);
	static int ResolveDecalMaterialIndex(const char *, int);
	static bool UnInit(); /* static bool: 0x21f070 reads no this and returns 0/1 */
	static void CreateDefaultMaterials();
	static CMaterialEx* GetWeaponAnimMaterialEx(unsigned int); /* static: a0 is the index (0x21ed50) */
	static bool ReadMaterials(CRdrFile *); /* bool: 0x21e730 returns 0/1 */
	static void SetDefaultMaterial(int);
	static int m_default_material; /* release: new member; 0x48d818 (release) (.sbss, int_material.cpp by the section order): SetDefaultMaterial's index, IntersectStruct::GetMaterial's result for material 0; name: the user's decision, row M134; guess: a static of this class */
	static std::vector<CMaterialEx*> m_materialex_list; /* vector<P11CMaterialEx> (dtor 0x21f1a0) */
	static std::map<std::string, int> m_materialex_map; /* map<string, i> (find 0x21f720, find_or_insert 0x21f410) */
};
/* @socom-skeleton end 16CMaterialExArray */
/* @socom-skeleton decl Q23zdb7CDIBBox */
namespace zdb {
class CDIBBox : public zdb::CDI
{
public:
	CBBox* m_box; /* +0x24 (CDIBBox is 40 bytes, SetDIBBox 0x22c420); +0x14 of 24 bytes in SOCOM 2: the owner node's bbox (no DWARF record; port: name guessed) */
	virtual ~CDIBBox();
	virtual bool GetIntersect(zdb::DiIntersect *);
	virtual bool GetAltitude(zdb::DiIntersect *);
	CDIBBox();
	static void SetCDIBBox();
};
}
/* @socom-skeleton end Q23zdb7CDIBBox */
#endif