/* TEST-ONLY HOOK (functional port lane). Linked with -Wl,--wrap into scratch test builds only
 * (port/test-hooks/<feature>/build.sh -> port/tools/dev/hook.sh); never part of a normal build and
 * never compiled by port/CMakeLists.txt. It may use `#define private public` to reach game internals
 * and rewrites game state for the test: its results are behaviour checks, never matching evidence. */
/* TEST HOOK (test only): how missions end, on SOCOM 2's prototype (mission m51). Every time the mission is
 * played it ends by itself, in the way the next letter of SOCOM_HOOK_PLAN says:
 *   R  "Replay mission" of the pause menu (mission_abort 2)     S  success (mission_complete)
 *   F  failure (mission_failure)                                A  "Abort" of the pause menu (mission_abort 1)
 * and success after the last letter. The pad script leaves the debrief and starts the mission again.
 *  - the help pop-ups are off (they hold the game in its pause state), the player's health stays full;
 *  - MAKE_AT frames after the briefing cameras some animations that copy themselves are played twice at once, so
 *    that copies with an instance node of their own exist at the end (CZAnim::Unload deleted that node twice,
 *    2026-12-25);
 *  - from the first play on every release of memory is looked at, and the whole heap is walked when the mission
 *    ends, before and after the exit state's start and when the mission is unloaded.
 * Traces: "OUTCOME: play <n> ends: <letter>, <k> copies"; "OUTCOME: heap ok <where>"; a fault is
 * "OUTCOME: BAD ..." (port/tools/dev/gate.ps1 -Socom2 fails on it). */
#include <map>
#include <string>
#include <vector>
#include <list>
#define protected public
#define private public
#include "gamez/zSeal/zseal.h"
#include "gamez/zFTS/zfts.h"
#include "gamez/zAnim/zanim.h"
#include "gamez/zValve/zvalve.h"
#include "Apps/FTS/hud/hud.h"
#include "Apps/FTS/state/state.h"
#include <malloc.h>

#ifndef SOCOM_HOOK_PLAN
#define SOCOM_HOOK_PLAN S
#endif
#define PLAN_TEXT2(x) #x
#define PLAN_TEXT(x) PLAN_TEXT2(x)

namespace
{
enum { MAKE_AT = 60, END_AT = 180, MAX_MADE = 10 };

const char s_plan[] = PLAN_TEXT(SOCOM_HOOK_PLAN);
const char *const s_sets[] = {"common", "mission"};
unsigned int s_plays;
int s_frames = -1;
bool s_watch;
bool s_broken;

/* ---- newlib's heap (dlmalloc 2.6): the chunks lie one behind the other: the size of the one before when that is
 * free, the own size with the "one before is in use" bit, then the memory (two links when free) */
struct Chunk
{
    unsigned int prev;
    unsigned int size;
    Chunk *fd;
    Chunk *bk;
};
}

extern "C" char *__malloc_sbrk_base;
extern "C" void *sbrk(int);

namespace
{
Chunk *next_of(Chunk *p) { return (Chunk *)((char *)p + (p->size & ~3u)); }

bool size_ok(const Chunk *p, const char *end)
{
    unsigned int size = p->size & ~3u;
    return size >= 16 && (size & 7) == 0 && (const char *)p + size <= end;
}

/* the first chunk: the start from which 200 sizes in a row make sense */
Chunk *first_chunk(const char *end)
{
    static Chunk *first;

    for (int off = 0; first == NULL && off < 32; off += 4)
    {
        Chunk *p = (Chunk *)(__malloc_sbrk_base + off);
        int n = 0;

        while (n < 200 && size_ok(p, end) && next_of(p) < (Chunk *)end)
        {
            p = next_of(p);
            n++;
        }

        if (n == 200)
            first = (Chunk *)(__malloc_sbrk_base + off);
    }

    return first;
}

void heap_check(const char *where)
{
    if (s_broken || !s_watch)
        return;

    const char *end = (const char *)sbrk(0);
    Chunk *p = first_chunk(end);
    const char *bad = p == NULL ? "no first chunk" : NULL;
    int n = 0;

    while (bad == NULL && (const char *)p < end - 16)
    {
        if (!size_ok(p, end))
        {
            bad = "a chunk's size is broken";
            break;
        }

        Chunk *next = next_of(p);

        if ((const char *)next >= end - 16)
            break;

        if ((next->size & 1) == 0) /* p is free */
        {
            const char *fd = (const char *)p->fd;
            const char *bk = (const char *)p->bk;

            if (next->prev != (p->size & ~3u))
                bad = "a free chunk's size is written over";
            else if (fd < (const char *)0x100000 || fd > end || bk < (const char *)0x100000 || bk > end || p->fd->bk != p || p->bk->fd != p)
                bad = "a free chunk was written to";
        }

        if (bad == NULL)
        {
            p = next;
            n++;
        }
    }

    if (bad != NULL)
    {
        s_broken = true;
        SOCOM_PORT_TRACE("OUTCOME: BAD heap %s: %s, chunk %d at %p", where, bad, n, p);
    }
    else
    {
        SOCOM_PORT_TRACE("OUTCOME: heap ok %s: %d chunks", where, n);
    }
}

/* animations that make copies of themselves and an instance node each, played twice at once */
void make_copies()
{
    int made = 0;

    for (int s = 0; s < 2; s++)
    {
        CZAnimSet *set = ZAnim.GetAnimSet(s_sets[s]);

        for (int i = 0; set != NULL && i < set->m_anim_count && made < MAX_MADE; i++)
        {
            CZAnim *anim = &set->m_anim_list[i];

            if (!anim->m_auto_copy_anim || !anim->m_create_instance)
                continue;

            anim->Activate(NULL);
            anim->Activate(NULL);
            made++;
        }
    }
}

/* the copies whose instance node stands in their node list */
int count_copies()
{
    int count = 0;

    for (int s = 0; s < 2; s++)
    {
        CZAnimSet *set = ZAnim.GetAnimSet(s_sets[s]);

        for (int i = 0; set != NULL && i < set->m_anim_count; i++)
            for (CZAnim *copy = set->m_anim_list[i].m_sibling_anim; copy != NULL; copy = copy->m_sibling_anim)
                for (u32 n = 0; copy->m_instance_node != NULL && n < copy->m_node_ref_count; n++)
                    if (copy->m_node_ref_list[n].created_here && copy->m_node_ref_list[n].node_ptr == copy->m_instance_node)
                        count++;
    }

    return count;
}

void end_mission()
{
    char how = s_plays < sizeof(s_plan) - 1 ? s_plan[s_plays] : 'S';
    s_plays++;
    SOCOM_PORT_TRACE("OUTCOME: play %u ends: %c, %d copies", s_plays, how, count_copies());
    heap_check("at the end of play");

    switch (how)
    {
    case 'R':
        theMission.m_valve_abort->Set(2);
        break;
    case 'A':
        theMission.m_valve_abort->Set(1);
        break;
    case 'F':
        theMission.m_valve_nofade->Set(1);
        theMission.m_valve_failure->Set(1);
        break;
    default:
        theMission.m_valve_nofade->Set(1);
        theMission.m_valve_complete->Set(1);
        break;
    }
}
}

extern "C" void __real__ZN8CMission14OnMissionStartEv(CMission *mission);
extern "C" void __wrap__ZN8CMission14OnMissionStartEv(CMission *mission)
{
    __real__ZN8CMission14OnMissionStartEv(mission);
    CValve *help = CValve::GetByName("HelpWindowsEnabled");

    if (help != NULL)
        help->Set(0);

    s_frames = 0;
    s_watch = true;
}

/* called for each seal every frame of the mission */
extern "C" bool __real__ZN10CZSealBody15PostCheckDIDownERfS0_S0_(CZSealBody *body, float &fb, float &strafe, float &lr);
extern "C" bool __wrap__ZN10CZSealBody15PostCheckDIDownERfS0_S0_(CZSealBody *body, float &fb, float &strafe, float &lr)
{
    bool on_ground = __real__ZN10CZSealBody15PostCheckDIDownERfS0_S0_(body, fb, strafe, lr);

    if (body == NULL || body != ftsGetPlayer() || s_frames < 0 || theHUD == NULL || theHUD->m_missioncams.IsPlaying() != 0)
        return on_ground;

    body->m_health = 1.0f;
    s_frames++;

    if (s_frames == MAKE_AT)
    {
        make_copies();
    }
    else if (s_frames == END_AT)
    {
        s_frames = -1;
        end_mission();
    }

    return on_ground;
}

#define CHECKED(sym, cls, what) \
    extern "C" void __real_##sym(cls *self); \
    extern "C" void __wrap_##sym(cls *self) \
    { \
        heap_check("before " what); \
        __real_##sym(self); \
        heap_check("after " what); \
    }
CHECKED(_ZN8CMission14ReOpen_Unload1Ev, CMission, "ReOpen_Unload1")
CHECKED(_ZN8CMission14ReOpen_Unload2Ev, CMission, "ReOpen_Unload2")
CHECKED(_ZN8CMission5CloseEv, CMission, "CMission::Close")

struct _reent;
extern "C" void __real__free_r(struct _reent *reent, void *mem);
extern "C" void __wrap__free_r(struct _reent *reent, void *mem)
{
    static int told;

    if (s_watch && mem != NULL && told < 6)
    {
        Chunk *p = (Chunk *)((char *)mem - 8);
        const char *end = (const char *)sbrk(0);
        const char *bad = NULL;

        if (((unsigned int)mem & 7) != 0 || (char *)mem < __malloc_sbrk_base || (const char *)mem >= end)
            bad = "it is not in the heap";
        else if (!size_ok(p, end))
            bad = "its size is broken";
        else if ((next_of(p)->size & 1) == 0)
            bad = "it is free already";

        if (bad != NULL)
        {
            told++;
            SOCOM_PORT_TRACE("OUTCOME: BAD release of %p: %s (from %p)", mem, bad, __builtin_return_address(0));
        }
    }

    __real__free_r(reent, mem);
}
