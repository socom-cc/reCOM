# Stage 4: gamez/zBone

Files: `src/gamez/zBone/zbone.h`, `bone_archive.cpp`, `bone_init.cpp`. Map rows: 3 exact,
6 deviating, 1 new (`notes/small-3.md`). Worker `socom-release-stage4-w4`, 2026-11-28.
Second agent: `socom-release-stage4-check-k6`, 2026-11-28: matches the release.

Method: both executables' instructions side by side (the objdump listings of the comparison,
`build/release/check-zArchive`; the static initializer's words read from both images), every
callee and data address mapped through `function-map.tsv` and `data-map.tsv`. Addresses without
a tag are the prototype's.

## Layouts

### CScriptArchive (180 -> 196 bytes)

No DWARF record in either executable. Proven by the static's initializer
(`__sinit_bone_init.cpp`, 0x46a690 / 0x481bc0 (release)), the destructor and every access of
`boneArchive` (0x49c080 / 0x4b4320 (release)).

| prototype | release | member | evidence |
|---|---|---|---|
| +0x00 | +0x00 | `m_scripts`: was `std::list<CZSIScript*>`, now an MSL `__vector_pod<Ui>` (12 bytes; size +0x4, data +0x8) | initializer calls the vector ctor 0x172e10 (release) (the list ctor 0x17c810 before); Fetch, zBoneUnloadAll and CreateAndReadIt index +0x8 by +0x4 |
| +0x0c | +0x0c | `m_archive` (guess: name), the `CZAR` member (164 -> 180 bytes, `stage4-zArchive.md`) | initializer `CZAR(+0xc, NULL, NULL)`; `m_pFile` +0x20 and `m_databuffer_size` +0x28 -> +0x2c of the object in zBoneOpen / zBoneLoadAll |
| +0xb0 | +0xc0 | `m_buffer` (guess: name; `void*`), moved because the CZAR grew | initializer `sw zero,0xc0`; destructor frees it at line 73 and zeroes it; no other store in either executable |

The CZAR is a member, not a base, in both executables (the correction is under "Corrected on the
way"); the source now holds it as `m_archive`.

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x1de9d0 | 0x1dd1f0 | `CScriptArchive::LoadAll` | `slt v0,zero,v0` on FetchAll's `s32` count; the prototype masked a bool first (`andi 0xff`) | `return FetchAll(...) > 0` |
| 0x1dea50 | 0x1dd220 | `CScriptArchive::Fetch(const char*, CZSIScript*, bool)` | the name search walks the vector by index (s3 data pointer, s0 index; the list's `tail`/iterator calls are gone); the match also keeps its index (s7, -1 before the search, also when unique or read just now); a new script is appended with `__vector_pod::insert(end, 1, &p)`; after `Share` the index is stored as a halfword at the shared common's +0xe (0x1dec18 (release)) | vector walk with an index; `script->m_pCommon->m_archive_index = index` after Share. On the failure path both executables call `strcmp(name, "null_anim")` and drop the result (0x1dd3b0; 0x1debd8 (release)): the file writes no such dead calls elsewhere, so it is a comment at the place, not a call |
| 0x1dec50 | 0x1dd420 | `CScriptArchive::~CScriptArchive` | free +0xc0 (was +0xb0, line 73 both), zero it twice; the list erase became `sw zero,4(this)` (size 0), placed in the delay slot of `jal zBoneUnloadAll`, so it still runs first; then `~CZAR(+0xc)` and the vector's destructor | frees `m_buffer`, `m_scripts.clear()`, `zBoneUnloadAll()`; the quirk stays (zBoneUnloadAll deletes none of the scripts) |
| 0x1decf0 | 0x1dd520 | `zBoneUnloadAll` | the scripts are walked from data to data + size*4 (re-read every pass), each deleted through vtable +8 with 1; then size = 0. The list walk and erase are gone | `std::vector` iterator |
| 0x1dedf0 | 0x1dd680 | `zBoneOpen` | `CZAR::Open` gets a fifth argument 0 (`move t1,zero`) | `Open(..., 16, false)` |
| 0x481bc0 | 0x46a690 | `__sinit_bone_init.cpp` | the vector ctor instead of the list ctor; `+0xc0 = 0` (was +0xb0); its destructor record 0x4b4308 (release) (was 0x49c070) | compiler-made, no fence: the port's `CScriptArchive()` now zeroes `m_buffer` |

Sure: all six; each diff is complete (the rest is equal modulo addresses and registers).

## New

| release | name | what it does | source |
|---|---|---|---|
| 0x1dea00 | `CScriptArchive::Fetch(CZSIScript*, int)` (name: the user's decision, row 38) | `found = data[index]` (+0x8, no bounds test); if found, `script->Share(found)`; returns `found != NULL`. Only caller `CZSIScript::Load(int)` 0x1e02f0 (release) | written from the release, placed between Fetch and LoadAll (the file runs by falling address) |

Names brought to the user's decisions on 2026-12-04 (row 38).

## Statics and data

| release | prototype | row | where marked |
|---|---|---|---|
| 0x4b4320 | 0x49c080 | deviating: `boneArchive`, 196 bytes (was 180) | its definition in `bone_init.cpp` |
| 0x4b4308 | - | new: boneArchive's destructor-chain record (12 bytes, compiler-made; the initializer passes it to `__register_global_object`) | boneArchive's mark |
| - | 0x49c070 | removed: `@675`, the same record in the prototype | boneArchive's mark |

`pBuffer_MotionRdr`, `Sizeof_MotionRdr`, `bone_archive_version`, `is_init` and the strings
`null_anim`, `bone_archive.cpp`, `bone_init.cpp`, `run/motion.zar` pair exact.

## Touched outside the module

- `src/gamez/zAnim/zanim.h`: only the zSoftImage types (see `stage4-zSoftImage.md`).
- No call site outside the module needed a change: `boneArchive.Fetch(name, this, unique)` and the
  vector's `push_back` in `si_script.cpp` (zSoftImage) compile unchanged.

## Other modules must follow

- **gamez/zSoftImage**: worked at the same time (`stage4-zSoftImage.md`): `CZSIScript::Load(int)`
  calls the new Fetch; the common's new `m_archive_index` is what Fetch stores.
- **gamez/zSeal** (`seal_cfg.cpp`): the release has exactly two callers of `CBody::BodyAddAnim`,
  both with the new fifth argument: `CZSealBody::AnimSetup` 0x28a330 (release) passes the
  common's `m_archive_index` (`lh 14`, 0x28a478 (release)); `CZSealBody::ReadMotionRdr` 0x28a610
  (release) passes -1 (`li t0,-1` at 0x28a874 (release); `seal_cfg.cpp` line 345). Done with zSeal (2026-12-10): seal_cfg.cpp:AnimSetup / ReadMotionRdr.
- **gamez/zBody** (`body.cpp`, `CBody::BodyAddAnim` 0x1e40c0 (release)): the fifth argument (t0):
  `< 0` -> `Load(name, false)`, else `Load(index)`; the rest in `stage4-zSoftImage.md`.

## Corrected on the way, not release changes

- The word after the archive (`m_buffer`, +0xb0 in the prototype) was not modelled; both
  destructors free it at line 73 and both initializers zero it. Now a member, zeroed by the
  constructor and freed by the destructor (always NULL: nothing stores to it).
- `CScriptArchive` holds its `CZAR` as a member (now `m_archive`; guess: the name), not as its
  base: the port's class derived from `zar::CZAR`. Evidence, the same in both executables: the
  static's initializer builds the list / vector at +0x0 (0x46a6a4; 0x481bd4 (release)) before
  `CZAR(+0xc, NULL, NULL)` (0x46a6b8; 0x481be8 (release)), where a base would be built first; `CZAR`
  has a virtual destructor, yet neither initializer stores a `CScriptArchive` vtable, the
  destructor restores none, and the prototype has no `__vt__14CScriptArchive` symbol; the
  destructor runs `~CZAR(+0xc)` (0x1dd48c; 0x1dec98 (release)) and then the list's / vector's
  destructor (0x1decb0 (release)), reverse member order; a non-virtual base would sit at +0. The
  prototype's debug data has no record of the class: its only traces are the three mangled
  function symbols (Fetch, LoadAll, the destructor). Now a member between `m_scripts` and
  `m_buffer`, and a non-virtual destructor: its body frees `m_buffer`, zeroes it, clears the
  vector and calls `zBoneUnloadAll()`; the compiler then destroys `m_archive` and `m_scripts`, the
  release's sequence. The uses moved to the member: `bone_archive.cpp` (`Fetch`'s `CZAR::Fetch`
  with `ReadIt`, `LoadAll`'s `FetchAll` and its context pointer), `bone_init.cpp` (`m_pFile` four
  times, `Open`, `Close`, `m_databuffer_size`, `ReleaseDataBuffer`). No other module reaches the
  CZAR through `boneArchive` (`src/`, `port/`).
- `stage4-zArchive.md` gave the release destructor's order as "zBoneUnloadAll(), clear the
  vector"; the size store sits in the call's delay slot (0x1dec90 (release)), so the vector is
  cleared first, as in the prototype. Corrected there.

## Checks

- `python tools/release/srcmarks.py --check gamez/zBone`: ok; marked 5 deviating, 1 new, 3 data;
  one note (the static initializer is compiler-made, without a fence).
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units zBone` 2 of 2; `headers zBone` and `headers zAnim` 1 of 1 each; the whole
  `units` sweep 241 of 241 (zanim.h changed). After the CZAR-member correction: `units zBone`,
  `units zSoftImage` 2 of 2 each, the whole `units` sweep 241 of 241 again, and the port link
  (`link: exit=0 undefined=0 multiple=0`).

## Open points

- Not run in an emulator. The by-index share (`Load(int)`) is reached only once zBody and zSeal
  pass the index. They do now (`stage4-zBody.md`): BodyAddAnim takes the index as its fifth
  argument, and zSeal's two calls pass the release's values (a compile-only edit there).
