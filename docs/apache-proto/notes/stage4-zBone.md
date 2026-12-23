# Stage 4: gamez/zBone (SOCOM 2 prototype)

Files: `src/gamez/zBone/` (`bone_archive.cpp`, `bone_init.cpp`, `zbone.h`).
Map rows: 5 deviating, 28 new, 5 removed, 0 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function
in the instructions and found no difference in what they do. It also ran `zBoneOpen` with the game's own MOTION_P.ZAR and motion.rdr
(see Checks). Added after that reading: the body part ids, the mission's animations and whose motion.rdr the mission reads.

Method: as for zSoftImage (`stage4-zSoftImage.md`), worked together with it. Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**Two archives.** `boneArchive` has the game's motions, `boneArchiveMission` (0x563380) the mission's own. `zBoneOpen` tries
`run/motion_p.zar`, then the old `run/motion.zar`; only with the first does `zBoneOpenMission` (0x205800) read
`motion_s.zar` from the mission's directory. `zBoneCloseMission` (0x205790) lets it go. `pBoneArchive` is the archive being read.

**`zBoneOpen` (0x2059b0)** does what `zBoneInit`, `zBoneLoadAll` and `zBoneClose` did; those are gone.

**`CScriptArchive` (252 bytes, was 196)** has the data buffer and its size (were globals), the number of scripts, its id (1 game,
2 mission), `is_init`, motion.rdr while it is read, the commons, the commons by their index in motion.rdr, and the transitions.

**motion.rdr is read here.** `ReadMotionRdr` (0x2044a0) sets up the common of every script once, when the archive is read; until
SOCOM 2 `CZSealBody` did it. New tags: `VerticalMotion`, `Lateral`, `BlendOverlay`, `UseVelY`, `DropWeapon`.
An entry with a transition speed gets an `ANIM_TRANSITION`.

**The anim tables.** `SetAnimTable` marks the table entries whose animation is in the mission's archive, `ClearAnimTable` takes
the marks away.

**`zBoneUnloadAll` (0x205bb0)** takes the archive, deletes the scripts from the last to the first, frees the commons, motion.rdr
and the transitions, and resets the archive. Both `Fetch` are gone.

## Guesses

- Names: `split_archives`, `ANIM_TRANSITION` and its members, and of `CScriptArchive` `m_archive_id`, `m_commons`, `m_anims`,
  `m_transitions`. In zAnim: `CAnimTableEntry`'s members, `ANIM_TABLE_MODE`, `ANIM_TABLE_VARIANT`, `animTable`, `animTableCount`.
- The destructor has a `_zfree` (line 111) and an unreachable `_zstrdup` (line 112): written as an inline setter given NULL,
  `SetBuffer`.
- Shared code: `is_open`, `open_archive`, `load_archive` and `MotionTagValue` are our inline helpers.

## Quirks of the target kept in the source

- `~CScriptArchive` empties the script list before `zBoneUnloadAll`, so the scripts are not deleted (as in SOCOM 1).
- `zBoneOpen` does not look at the result of its second try; `bone_archive_version` is never set.
- `ReadMotionRdr`: a script with two entries has its loop time divided twice; a callback without "time" uses a value that was
  never set; an entry without "anim_name" is not caught; only four bytes of the name are cleared.
- `CAnimTableEntry::SetArchive` returns 1 for every entry without modes.

## Where the source stands apart from the map

- `boneArchive` and `bone_archive_version` are "removed" and "new" rows, but the same objects.

## Touched outside the module

- `zAnim/anim.cpp`, `zanim.h`: the anim table with `SetAnimTable`, `ClearAnimTable` and `CAnimTableEntry`, `new` marks. Nothing fills
  the table before `AnimSet::Load` is worked, so they have no effect yet.
- `zFTS/fts_mission.cpp`: one `zBoneOpen()` for the four calls. No mark.
- `Apps/FTS/state/st_core.cpp`: `zBoneGetpBuffer_MotionRdr()` and `zBoneGetSizeof_MotionRdr()` for the globals. No mark.
- zBody and zSeal: see `stage4-zSoftImage.md`. zMPEG, zTexture, zIntersect, zGrid: not touched.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zBone`: ok.
- An emulated R5900 (untracked), the target's instructions against our compiled source: 300 random runs (seeds 0 to 299) with
  made-up archives and motion.rdr files. Run: `zBoneOpen`, `zBoneOpenMission`, `zBoneCloseMission`, `ReadMotionRdr`, `CreateAndReadIt`,
  `ReadLIP`, `CZSIScript::Read`, every getter of `CZSIObject`, `GetObject`, `SetAnimTable`, `ClearArchive`, the destructors.
  Compared: the archives and all commons, objects, transitions and table entries, the results, and the calls to other
  modules in order with their arguments, allocation tags included. No difference.
- The test finds faults: seven changes made on purpose, one at a time, each gave differences; the unchanged source gave none.
- Replaced by stand-ins on both sides: the library's string functions, the memory functions, `CZAR` and its file, `zrdr_read`,
  `zrdr_free`, `BodyId` and `AddCallback`. Other code outside the units, the reader's tag functions too, is the target's.
  `CQuat::Slerp` is the target's on both sides, because zMath's compiled one differs in the last bit.
- The second agent's run on SOCOM 2's own data (MOTION_P.ZAR, motion.rdr; same stand-ins): 334 commons, 385 entries, 102
  transitions, then 50,550 results of `GetPosRaw`, `GetRotRaw` and `GetVelRaw`. No difference. `zBoneOpenMission` was not run on
  real data.
- Never run, only compiled and read: what zBody keeps of its own for now (`stage4-zSoftImage.md`).
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points

- Not run in PCSX2.
- `zBoneOpenMission` and `zBoneCloseMission` are not called yet. `LoadWorld` calls the first before `FlushCache` (0x4b0060) with the
  motion.rdr that `theMission` keeps (+0xca8, 0x5845d8): the common file, read by `CMission::Init` (0x226434), which ours does not
  do yet. `UnloadTheWorld` the second after `ReleaseLightList` (0x4afcd0); both are in `Apps/FTS/game/database.cpp`.
- zBody and zSeal: `CZBodyAnim::Load` looks in the game's archive only, so the 51 animations that are in a mission's
  MOTION_S.ZAR (guard_*, conv_* of M51) stay NULL even when `zBoneOpenMission` is called. SOCOM 2's `AnimSetup` (0x2c8f10) walks
  both archives and `BodyAddAnim` (0x20aff0) takes the common from the archive it is given.
- zSeal: `BodyId` still numbers names in the order of first use. `ReadMotionRdr` asks for "skel_root" before character.rdr is read,
  so that is 0 now (was 7) and the seven names before it move up by one. No code was found that knows a number. SOCOM 2 sets
  the ids itself (`InitBodyIds`, 0x2c9520; "skel_root" is 0 there too).
- zBody and zSeal: `BodyAnimCallbackList.Clear()` runs after `zBoneOpen` has stored callback indexes in the commons. Nothing
  reads those yet; SOCOM 2 has a `Reset` of its own (0x207f60).
- If `data/common/zrdr/motion.rdr` is not there, the commons stay as `CZBodyAnim::Init` left them.
- zAnim: `AnimSet::Load` fills the anim table; `AddBlendable` takes the transitions (0x318140).
- Settled 2026-12-22 by the user: the approved names of the three groups of vector code (0x205db0 to 0x206030) follow their use now.
  Ghidra has them too (saved the same day).
