# Stage 4: gamez/zSoftImage

Files: `src/gamez/zSoftImage/si_object.cpp`, `si_script.cpp`; the module's classes are declared
in `src/gamez/zAnim/zanim.h`. Map rows: 23 exact, 9 deviating, 1 new (`notes/small-3.md`).
Worker `socom-release-stage4-w4`, 2026-11-28.
Second agent: `socom-release-stage4-check-k6`, 2026-11-28: matches the release.

Method: both executables' instructions side by side (the objdump listings of the comparison,
`build/release/check-zArchive`), every callee and data address mapped through `function-map.tsv`
and `data-map.tsv`; the users of the changed members found by scanning the release listing for
accesses at +0x7 and +0xe through a `CZSIScript`'s common pointer (+0x14). Addresses without a
tag are the prototype's.

## Layouts

### CZSIScriptCommon (56 bytes in both)

Proven by the constructor (0x1deeb0 / 0x1e0690 (release)), every reader in the module and
`operator new(56)` (CreateAndReadIt 0x1e0198 (release)). From +0x10 on nothing moved
(`m_distance` .. `m_interrupt_val`, the `m_objects_for_body` vector at +0x2c).

| prototype | release | member | evidence |
|---|---|---|---|
| +0x00 | +0x00 | `m_pName` | constructor |
| +0x0e `s16` | +0x04 `s8` | `m_objects_ready` | constructor `sb zero,4` (last of the small stores); Share 0x1e0454, Read 0x1dff78 (release) `lb 4` where the prototype read `lh 14` |
| +0x04 `s16` | +0x05 `s8` | `m_nFrames` | constructor `sb zero,5`; `lb 5` in SetFrameRate, ReadLIP, GetVelRaw, CZSIObject::Read; Read's 4-byte read goes to +5 |
| +0x06 `s16` | +0x06 `s8` | `m_nObjects` | constructor `sb zero,6`; `lb 6` in GetObject, ReadLIP, Read |
| - | +0x07 `s8` | `m_root_part_id` (new; guess: the name) | constructor stores -1; CBody::BodyAddAnim stores the body part id of the object named "skel_root" (0x1e43bc (release)) and reads it back (0x1e42f4 (release)) |
| +0x08 | +0x08 | `m_pObjects` | unchanged |
| +0x0c | +0x0c | `m_refCount` (`s16`) | unchanged |
| - | +0x0e `s16` | `m_archive_index` (new; guess: the name) | constructor stores -1; CScriptArchive::Fetch stores the index of the archive's script it shared (0x1dec18 (release)); CZSealBody::AnimSetup passes it to BodyAddAnim (0x28a478 (release)) |

The constructor's store order (name, objects, pointer, frames, refs, +7, +0xe, ready) is the
prototype's with the two new members before the ready flag; the source keeps that order.
`CZSIScript` (24 bytes) and `CZSIObject` (16 bytes) did not change (their constructors and
`CZSIObject::Read(unsigned char*, ...)` are exact).

## Deviating

| release | prototype | function | instructions | source |
|---|---|---|---|---|
| 0x1e0690 | 0x1deeb0 | `CZSIScriptCommon::CZSIScriptCommon` | the counts and the flag are byte stores at +6, +5, +4; -1 to +0x7 (byte) and +0xe (halfword) | the two new members set to -1 |
| 0x1e03d0 | 0x1debf0 | `CZSIScript::Share` | `lb 4` (was `lh 14`) for `m_objects_ready` | source unchanged |
| 0x1e0090 | 0x1de920 | `CZSIScript::CreateAndReadIt` | the push onto boneArchive's scripts is `data()` + size*4, `__vector_pod::insert(.., 1, &p)` (was a list insert) | source unchanged (the member's type changed in `zbone.h`) |
| 0x1dfd70 | 0x1de600 | `CZSIScript::Read(CZAR&, int)` | the 4-byte frame read lands at +5 (was +4): it covers `m_nObjects`, `m_root_part_id` and the low byte of `m_pObjects`; the object count is stored with `sb` from the low byte (`lb 88(sp)`); `m_objects_ready` and the loop bound are byte loads | `s8 objects[4]`; the quirk kept with a comment |
| 0x1dfa90 | 0x1de320 | `CZSIScript::GetObject` | `lb 6` (was `lh 6`) | source unchanged |
| 0x1df9f0 | 0x1de280 | `CZSIScript::SetFrameRate` | `lb 5` (was `lh 4`) | source unchanged |
| 0x1df890 | 0x1de120 | `CZSIScript::ReadLIP` | the counts are read from the data as bytes (`lb 8`, `lb 12`, was `lh`), stored with `sb` at +5 / +6 and re-read as bytes | `s8` reads and locals |
| 0x1df590 | 0x1dde20 | `CZSIObject::Read(CZSIScript*, CZAR&)` | `lb 5` (was `lh 4`) twice; the line tags (166, 167, 168, 171) are the same | source unchanged |
| 0x1df3f0 | 0x1ddc80 | `CZSIObject::GetVelRaw` | `lb 5` (was `lh 4`) twice; `CPnt3D::zero` at its release address | source unchanged |

Sure: all nine; each diff is complete.

## New

| release | name | what it does | source |
|---|---|---|---|
| 0x1e02f0 | `CZSIScript::Load(int)` (name: the user's decision, row 172) | `m_isLoaded = boneArchive.Fetch(this, index)` (0x1dea00 (release)); returns `m_isLoaded`. Only caller CBody::BodyAddAnim 0x1e414c (release), when its new fifth argument is `>= 0` | written from the release, between Load(const char*, bool) and ReadIt |

Names brought to the user's decisions on 2026-12-04 (row 172).

## Statics and data

None changed: `m_version`, `numSiScript`, `numSiCommon`, `numSiObject`, `siStringTable`,
`CZSIScriptCommon::list`, the vtable `__vt__10CZSIScript`, the string `si_object.cpp` and the two
destructor records (`@666`, `@678`) pair exact.

## Touched outside the module

- `src/gamez/zAnim/zanim.h` (zAnim, not yet worked): `CZSIScriptCommon`'s members in the release's
  layout with `release:` marks at each moved, retyped or new member, and the declaration of
  `CZSIScript::Load(int)` after the class's fenced region. The classes are this module's
  (`si_object.cpp`, `si_script.cpp` define them) but are declared in zAnim's header.
- Users that compile unchanged with the byte members: `src/gamez/zBody/body.cpp`
  (`m_objects_ready`, `m_nObjects`, `m_nFrames`), `src/gamez/zSeal/seal_anim.cpp`,
  `seal_cfg.cpp`. No call site needed a change.

## Other modules must follow

- **gamez/zBody** (`body.cpp`): `CBody::BodyAddAnim` (0x1e40c0 (release)) has a fifth argument
  (t0, an archive index): `< 0` -> `Load(name, false)` as before, else `Load(index)` (0x1e02f0
  (release)); it stores the "skel_root" object's body part id in the common's `m_root_part_id`
  (0x1e43bc (release)) and reads it back when the objects are ready (0x1e42f4 (release)).
  Details for its worker (from the second agent, `socom-release-stage4-check-k6`): for a common
  whose `m_objects_ready` is set there is a new path (0x1e4234..0x1e42fc (release)): no
  `GetObject` calls; it walks the body parts beside the common's `m_objects_for_body` data
  (+0x34) and takes the root id from +0x7 (`lb 7` at 0x1e42f4 (release)). The root id ends in the
  36-byte anim object's +0x1c (`sh` at 0x1e4504 (release), as in the prototype). Knock-on of
  `Read(CZAR&, int)`'s 4-byte read at +0x5: a common loaded through it gets byte 2 of the file's
  frame word at +0x7 (normally 0, not -1), so later adds on that ready common store 0, not -1,
  at +0x1c when no "skel_root" was found.
- **gamez/zSeal** (`seal_cfg.cpp`): the release has exactly two callers of BodyAddAnim, both with
  the new fifth argument: `CZSealBody::AnimSetup` (0x28a330 (release)) passes
  `m_pCommon->m_archive_index` (0x28a478 (release)); `CZSealBody::ReadMotionRdr` (0x28a610
  (release)) passes -1 (`li t0,-1` at 0x28a874 (release); `seal_cfg.cpp` line 345). Done with zSeal (2026-12-10): seal_cfg.cpp:AnimSetup / ReadMotionRdr.

## Corrected on the way, not release changes

None.

## Checks

- `python tools/release/srcmarks.py --check gamez/zSoftImage`: ok; marked 9 deviating (6 source
  unchanged), 1 new.
- Audits `docblocks`, `source-trace`, `guard provider`, `source-baseline --strict`,
  `progress audit --strict`: pass.
- Port compile sweep (pinned toolchain): `units zSoftImage` 2 of 2; `headers zBone` and `headers zAnim` 1 of 1 each; the whole
  `units` sweep 241 of 241 (zanim.h changed).

## Open points

- Frame and object counts are signed bytes in the release: a script of more than 127 frames or
  objects would read negative counts. Kept as the release has it; the release disc's scripts
  should fit (not checked).
- `Read(CZAR&, int)`'s frame read clobbers the low byte of `m_pObjects`: for a fresh common the
  pointer is NULL and the word's top byte 0, so nothing changes; a shared common that already has
  objects would lose that byte. Kept as the release has it.
- Not run in an emulator.
