# Stage 2: placement and naming, decided with the user

The functions without an owner file are taken run by run in address order (the table of runs is in
the coordinator's report of 2026-12-17; `build/apache-proto/cleanup/owners.py` prints it). For each
run the code is shown as typed code, then the user decides the owner and the names. This note
records the decisions; the rows are in `settled-pairs.tsv`.

## Row 1: 0x2031b0-0x203780, `zar_search.cpp` (2026-12-17)

`zar::CKey` gained a recursive release of its children. The destructor now calls it
(`Release(false)`), and `Release(true)` deletes the whole subtree; SOCOM 1 did neither. One level of
the recursion is inlined into the function itself. Eleven out-of-line copies of library inlines
follow it (allocator deallocate, one-word swaps, `for_each`, clear-and-free, `clear`), called by
nothing else.

Owner: in SOCOM 1 `CKey::InsertKey` and the two `CKey` constructors stand one after another in
`zar_search.cpp`, and `~CKey` is among `zar_main.cpp`'s code. In SOCOM 2 the new code and `~CKey`
stand between `InsertKey` (0x203170) and the constructors (0x203810, 0x203830). The user agreed:
all 14 new functions and `~CKey` belong to `zar_search.cpp`.

Names (the coordinator's, accepted by the user; the image has none): `zar::CKey::Release(bool)`
0x2031b0, `DeleteKey(CKey*)` 0x203710, `ReleaseKey(CKey*)` 0x203750. Whether the last two are
functors or static functions is not known.

```tsv
0x2031b0	new	zar::CKey::Release(bool) (name proposed by the coordinator, accepted by the user 2026-12-17): releases a key's children recursively, deleting them when the flag is set; one level of the recursion inlined (920 bytes; iterator helpers 0x1ff7e0..0x1ff880, the per-type vector helpers); callers 0x1fee40, 0x203710, 0x203750, ~CKey 0x203780	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	guess
0x203710	new	DeleteKey(zar::CKey*) (name proposed by the coordinator, accepted by the user 2026-12-17; functor or static function): if the key is not null, Release(true), then delete; caller 0x2031b0; the tool's pair with CKey::CKey() is wrong: the constructor is 0x203810	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	guess
0x203750	new	ReleaseKey(zar::CKey*) (name proposed by the coordinator, accepted by the user 2026-12-17; functor or static function): if the key is not null, Release(false); its address is passed to the for_each 0x203680 inside Release	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	guess
0x2031b0-0x203780	-	the user's decision 2026-12-17: CKey::Release, its out-of-line helpers and CKey::~CKey stand between CKey::InsertKey and the CKey constructors, which are zar_search.cpp's in SOCOM 1 and adjacent there; ~CKey moved here from zar_main.cpp	coordinator	2026-12-17	src/gamez/zArchive/zar_search.cpp	
```

## Row 2: the zBone unit, 0x205410-0x206080 (2026-12-17)

`CScriptArchive` grew from 196 to 252 bytes and there are two of them: `boneArchive` (0x563270,
the prototype's) and a mission archive (0x563380, loaded from `motion_s.zar`), with a pointer to
the current one (gp-0x68e8). The prototype's two globals of `bone_init.cpp` moved into the class:

| Offset | Member | Evidence |
|---|---|---|
| +0xc8 | `pBuffer_MotionRdr` | `zBoneOpen` 0x2059b0 and the mission loader 0x205800 store `m_archive.ReleaseDataBuffer()` there, the prototype's statement; `zBoneUnloadAll` frees it citing `bone_init.cpp` line 135; `CCinematicState` reads it through the getter 0x205780 where SOCOM 1 read the global |
| +0xcc | `Sizeof_MotionRdr` | both loaders store the archive's data-buffer size there, the prototype's statement; getter 0x205770 |

The user decided that the two members keep the prototype's global names. The first sketch shown
to the user had invented names for them; the prototype's source settled it. Rule taken from this:
before a member or function of a SOCOM 2 body is named or described, look for what the same data
was in the prototype (symbols, `src/`).

New members, names the coordinator's and not decided: +0xd0 script count (16 bits), +0xd2 flag
byte (bit 2 = archive open), +0xd4 the motion rdr, +0xd8 and +0xe4 two vectors of the same element
type (the elements of the first are deleted by 0x207080), +0xf0 a vector of blocks freed with
`operator delete`.

Row 2 itself (0x205db0-0x206080) is twelve out-of-line vector helpers (destructor, swap, clear,
constructor for each of three vector types; callers `zBoneUnloadAll` and the static initialiser)
and four functions: 0x206050 returns the mission archive, 0x206060 `boneArchive`, 0x206070 sets
the current archive, 0x206080 returns the current archive or `boneArchive`. 0x206080 stands where
the prototype's `zBoneInit` stood, directly before `si_object.cpp`.

The boundary between the two files (the user's decision, on the coordinator's proposal): no file
name is cited between `~CScriptArchive` 0x2055b0 (`bone_archive.cpp`) and `zBoneOpen` 0x2059b0.
The field initialiser 0x205720 works on `this` and goes with the class's members; from 0x205770
on the functions take no object and hard-wire one of the two globals, as the prototype's
`zBoneClose` and `zBoneLoadAll` did. The string pool follows the code order and draws no line.

```tsv
0x205770	new	returns boneArchive.Sizeof_MotionRdr (+0xcc; the prototype's global of bone_init.cpp, now a member, name kept by the user's decision 2026-12-17); caller CCinematicState::Init, which discards the result	coordinator	2026-12-17	src/gamez/zBone/bone_init.cpp	
0x205780	new	returns boneArchive.pBuffer_MotionRdr (+0xc8; the prototype's global of bone_init.cpp, now a member, name kept by the user's decision 2026-12-17); callers CCinematicState::Init and UnInit at the places where SOCOM 1 read the global for WriteGsMemory and ReadGsMemory	coordinator	2026-12-17	src/gamez/zBone/bone_init.cpp	
0x205410-0x205720	-	the user's decision 2026-12-17: the CScriptArchive members (the script search, the motion-rdr helpers, LoadAll, the destructor that cites bone_archive.cpp, the field initialiser 0x205720, which works on this) are bone_archive.cpp; no file name is cited after 0x2055b0, so the end of the range is by the member / free-function split	coordinator	2026-12-17	src/gamez/zBone/bone_archive.cpp	guess
0x205770-0x206080	-	the user's decision 2026-12-17: the free functions on the two archive globals (getters, mission close and load, zBoneOpen, zBoneUnloadAll, which cites bone_init.cpp), the vector helpers only they and the static initialiser call, and the four archive accessors up to si_object.cpp are bone_init.cpp; the start of the range is by the member / free-function split	coordinator	2026-12-17	src/gamez/zBone/bone_init.cpp	guess
```
