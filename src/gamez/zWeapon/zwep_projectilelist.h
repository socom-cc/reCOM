#ifndef ZWEAPON_PROJECTILELIST_H
#define ZWEAPON_PROJECTILELIST_H

/* port: forward declarations for names this header uses */
class CZAmmo;
class CZWeapon;
enum class EQUIP_ITEM : unsigned char;
#include "vector"

#include "gamez/zIntersect/zintersect.h"
#include "gamez/zSystem/zsys_primitive.h"
/* @socom-skeleton decl forward */
class PlacedExplosive;
/* @socom-skeleton end forward */

class CZProjectile;

class CZProjectileList
{
public:
    bool GetNextDirectFireDI(zdb::DiIntersect** di, s32* free_handle);
    bool GetNextIndirectFireDI(zdb::DiIntersect** di, s32* handle);
	
    CZProjectile* m_projectiles;
    std::vector<CZProjectile*> m_explosives;
	
    u8* m_used;

    s32 m_firstfree;
    s32 m_lastused;
    s32 m_size;

    zdb::DiIntersect* m_directFireDI[60];
    u8 m_directFireDIUsed[60];
    s32 m_direct_firstfree;

    zdb::DiIntersect* m_indirectFireDI[30];
    u8 m_indirectFireDIUsed[60];
    s32 m_indirect_firstfree;
    /* @socom-skeleton decl 16CZProjectileList */
public:
    CZProjectileList(int);
    ~CZProjectileList();
    void Init();
    void Clear();
    void Clear(int, EQUIP_ITEM); /* SOCOM 2: with an item only its placed explosives */
    void UnInit();
    CZProjectile * GetNextFreeProjectile();
    void PreTick(float);
    void PostTick(float);
    void NetRemoveProjectile(CZProjectile *);
    void RemoveProjectile(CZProjectile *);
    void RemoveExplosive(PlacedExplosive *);
    int GetNumRemoteExplosives(int);
    void ReleaseDirectFireDI(zdb::DiIntersect **, int *);
    void ReleaseIndirectFireDI(zdb::DiIntersect **, int *);
    CZProjectile * AcquireProjectile(CZWeapon &, CZAmmo &);
    /* @socom-skeleton end 16CZProjectileList */
    int GetNumActiveExplosives(int); /* release: new, 0x334440 (release); name: the user's decision (sheet 2 row 431) */
    void Dump(); /* release: new, 0x334620 (release); name: the user's decision (sheet 2 row 432) */
    void RemoveSatchels(const CPnt3D *, float); /* release: new, 0x334730 (release); name: the user's decision (sheet 2 row 433) */
    /* SOCOM 2 has both inline everywhere */
    void FindLastUsed()
    {
        s32 last = -1;

        for (s32 i = 0; i < m_size; i++)
        {
            if (m_used[i] == 1)
                last = i;
        }

        m_lastused = last;
    }
    void FreeIdx(int index)
    {
        m_used[index] = 0;

        if (index < m_firstfree)
            m_firstfree = index;

        if (index == m_lastused)
            FindLastUsed();
    }
    bool Contains(CZProjectile *); /* 0x389500 (s2), new */
    void FreezeAll(); /* release: new, 0x3354a0 (release); name: the user's decision, row 214 */
};
#endif