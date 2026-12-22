# Stage 4: gamez/zSoftImage (SOCOM 2 prototype)

Files: `src/gamez/zSoftImage/` (`si_object.cpp`, `si_script.cpp`); the classes are in `src/gamez/zAnim/zanim.h`.
Map rows: 18 deviating, 7 new, 15 removed, 0 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every deviating and new function
in the instructions and found no difference in what they do. More in `stage4-zBone.md`.

Method: every deviating and new function read in the instructions of `s2_proto.elf`, Ghidra read-only; then the
instructions run (see Checks). Addresses here are SOCOM 2's unless tagged. Worked together with zBone
(`stage4-zBone.md`): neither compiles without the other.

## What SOCOM 2 changed

**Packed keys.** A position key is three 16-bit numbers in 1/256 (6 bytes, was 12), a rotation key four in 1/32768
(8 bytes, was 16). Every getter widens a key to words and converts it in VU0. `CZSIObject::GetPos` (0x206750) and
`GetRot` (0x206870) are new: one key. In a script read in place the rotations start at the next multiple of 4.

**One record per script.** `CZSIScript` is 8 bytes: its table and the common. The loop time, the multiplier and the two bits
went to `CZSIScriptCommon` (92 bytes), and so did what `CZBodyAnim` had for each body (looped, the motion.rdr flags, the
callbacks, the reference point). All bodies share it. `SetTimeScale`, `SetLoopTime`, `SetFrameRate`, `Share`,
`Load` and `ReadIt` are gone.

**Who owns it.** The static list of commons and `siStringTable` are gone. The commons are in `CScriptArchive::m_commons`, each
with its own copy of the script's name; an object's name stays in the archive's data. `~CZSIScript` leaves the common alone,
the archive deletes it.

**Reading.** `CreateAndReadIt` and `Read` put the common into `pBoneArchive`, the archive being read. The file's frame and object
counts are read as words. `CZSIObject::Read` from a stream takes the name from `CZAR::ReadString`. `m_version` starts at 5.

**`GetVelRaw`** takes the common and has no time scale any more.

**Compiler only.** `~CZSIObject`. `GetObject`: source unchanged.

## Guesses

- Names of members of `CZSIScriptCommon`: `m_aux_slot`, `m_drop_val`, `m_root_object`, `m_time_given`, `m_lateral`, `m_vertical`,
  `m_blend_overlay`, `m_pitchtwist`, `m_use_vel_y`, `m_headlooks`, `m_override_control`, `m_turn`, `m_has_refpt`, `m_refpt`,
  `m_callback0_index` to `m_callback3_index`. They follow the words of motion.rdr. A member that moved kept its name.
- The file-level `siKeyPos`, `siKeyA`, `siKeyB`.
- Shared code: `si_get_pos`, `si_get_rot` and `FindOrAddCommon` are our inline helpers; the target has their code at every place.

## Quirks of the target kept in the source

- Nothing sets `hackStr` and nothing calls `CZSIScript::Read`; the code is there all the same.
- Nothing frees the names and keys that `CZSIObject::Read` allocates from a stream.
- `ReadLIP` replaces `m_version` by the file's.
- `Read` on a common that has its objects already stores the new count and keeps the old array.
- `m_refCount` is only counted up.

## Where the source stands apart from the map

- `m_version`, `siStringTable` and the list of commons are "removed" rows; `m_version` is the same object at 0x557d30.
- 0x20bcd0 (`erase` of the library's word vector) has no source here: its copy loop is written out in SOCOM 2.
- `Load(int)` (0x1e02f0 (release)) has no row of its own in this lane that could carry a removed mark; a comment says it is gone.

## Touched outside the module

SOCOM 2's `CZBodyAnim` works on the common and has no data of its own. zBody and zSeal are not worked yet, so each body keeps
its own copy for now. No mark unless said.

- `zBody/zbody.h`, `body.cpp`: `CZBodyAnim` keeps the members and functions it had from `CZSIScript` (`Load`, `SetLoopTime`,
  `Share`). `Share` takes the loop time from the script's data, because motion.rdr has already changed the common's.
  `BodyAddAnim` empties the object list, which now has its size from the start, and reads part id 63 as none.
  `GetVelocity` multiplies by the time scale, which `GetVelRaw` did before, and by the common's loop time over the body's.
- `zBody/body.cpp`, what zBone needs in SOCOM 2's form: `Init` (0x207b30) and `SetMultiplier` (0x207710) with `new` marks;
  `Setup` (0x207800), `TrueLoopTime` (0x207a90) and `SetCallbackIndex` (0x207a30) without marks, beside the old ones.
- `zSeal/seal_anim.cpp`: `bodyPartMax` (0x557d34), 32, `new` mark.
- zMPEG, zTexture, zIntersect, zGrid: not touched.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zSoftImage`: ok; the modules worked before still ok;
  the release lane's `--all`: exit 0.
- The sizes and member offsets of the six structures of both modules, by compile-time asserts: as read in the target.
- An emulated R5900 (untracked), the target's instructions against our compiled source, 300 random runs over both modules:
  see `stage4-zBone.md`. No difference. Never run, only compiled and read: zBody's interim code (`Share`, both `Load`,
  `SetLoopTime`, `BodyAddAnim`, the old `Setup`, `GetVelocity`).
- Every unit of `src/gamez` and `src/Apps` compiles (248).

## Open points

- Not run in PCSX2. The keys are SOCOM 2's: a motion archive of SOCOM 1 is read wrongly now.
- The owner of `bodyPartMax`: the map says `seal_anim.cpp`, its place among the data suggests `si_script.cpp` or `body.cpp`.
- That `CZBodyAnim`'s functions are static members that take the common is a guess; zBody's worker settles it.
- zBody and zSeal: drop the copy per body, the loop time from the script's data and both factors in `GetVelocity`.
