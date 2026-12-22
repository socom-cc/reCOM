# Stage 4: gamez/zBody (SOCOM 2 prototype)

Files: `src/gamez/zBody/` (`body.cpp`, `zbody_main.cpp`, `zbody.h`), and of its classes in `src/gamez/zAnim/zanim.h`.
Map rows: 76 deviating, 25 new, 15 removed, 4 exact. Written 2026-12-22.

Second agent: 2026-12-22, a reader who had not written the module compared every authored function with the target, also what
the emulator had not reached, and read the edits in zSeal and the other modules. No fault in the module. One in zSeal, corrected:
the running jump's launch stored a playback rate of 0, which counts in SOCOM 2, so the animation stood still.

Method: as for zSystem (`stage4-zSystem.md`): every function read in the instructions, then compared by an emulated R5900
(see Checks). Addresses here are SOCOM 2's unless tagged.

## What SOCOM 2 changed

**The bodies share the animations.** Every body plays the archives' records (`CZSIScriptCommon`) themselves. `CZBodyAnim` is
8 bytes without data of its own; its functions take the record. Gone: `Load`, `CopyValues`, `SetTS`, `SetTimeScale`, `Reset` of
`CZBodyAnim`, and `GetAnimById`, `AddAnim`, `SetBlendPool`, `PopBlendTo`, `FindBodyPart` of `CBody`.

**What differs from body to body is in `ACTIVE_ANIM`** (44 bytes, was 32): the type it plays as, the time scale and two flags.
There are no mirrored animations any more (flag 0x40).

**`BodyAddAnim` (0x20aff0)** takes an archive and an index in motion.rdr. The first body that uses a record finds its objects:
under the body part id for a part, counted down from `bodyPartMax - 4` for the others.

**`CBody` (144 bytes)** holds the two pools, the blend stack and the overlay by value; its constructor makes 24 active anims and
8 blends. `CZBodyAnimBlend` (176 bytes, was 136) holds its anim list and `REFPT_INFO` by value. A pool makes its objects in one array.

**Blends.** `PushBlend` and `PopBlend` set flag 0x8 unless the time is carried over from one cycling blend to another;
`Propagate` skips one step for it. A playback rate counts unless it is 1 (was: when above 0). `IsDone` looks half as far ahead.
`FindAnim` goes by type.

**Body parts** are 80 bytes; `SavePose` and `BlendPose` are given the part (was its id).

**`CZBodyAnimCallbackList::Reset` (0x207f60)** keeps the entries and has each look up its zAnim again, because the records keep
their numbers. `ReOpen_Unload1` and `LoadVehicles` call it in place of `Clear`.

**Arguments gone:** `CBlendOverlay::Trigger` and `CZBodyAnimBlend::Synch` no longer take the body.

## Guesses

- Whose members the record functions are (0x207710 to 0x207b30). Written as static members of `CZBodyAnim`, as their approved names
  say. They lie between `CZSIScript`'s constructor (0x2076e0) and `CZSIScriptCommon`'s (0x207cb0), so they may be members of
  `CZSIScriptCommon` in `si_script.cpp`; the instructions cannot tell.
- Names: `RTArray::m_objects`, `ACTIVE_ANIM::m_can_fire` and `m_can_interrupt` (after motion.rdr's `NoFire` and `NoInterrupt`),
  `CNode::GetRotation(CQuat *)`. Nothing found reads `ACTIVE_ANIM::m_unknown_0`, `CZBodyAnimBlend::m_unknown_2e` and
  `CZBodyPart::m_unknown_42`.
- `CZBodyPart::Blend` and `CBlendOverlay::Clear` are our inline helpers. `TestFlag` and `SetFlag` are inline in `zbody.h`.

## Quirks of the target kept in the source

- `BodyAddAnim` returns the address of an object on its own stack; its caller drops it. GCC returns NULL.
- `CZBodyAnimBlend::CallbackTick` never ends when a cycling blend has a second anim with a callback: `IsTriggerTime` takes the
  list back to its first anim. Seen in the target's own instructions too. The game's data does not reach it: only standing,
  crouching, ladder climbing and a guard's smoking are looped with a callback, and none of them is in a mix.
- `Propagate`: each playback rate also counts for the anims after it. `Propagate` and `Normalize` test the list's size, not whether
  it is empty.
- `Destroy` reads the top blend and drops it. `CBody()` leaves `m_state` unset. `GetVelocity` does not catch a record without a root
  object, `AttachAuxPart` not a missing parent.

## Where the source stands apart from the map

- `SetMultiplier(bool)` is "removed" and 0x207710 "new": the same name with another argument, so both marks stand.
- `BodyAnimCallbackList` is a "removed" and a "new" row, but the same object.
- `CQuat`'s empty constructor (0x20b620) is not in the source.
- `sceVu0InterVectorXYZ` is written out per component.

## Touched outside the module

None of this has a mark, except `CNode::GetRotation`. zSeal behaves as before, but for what is listed here.

- `rt/rtarray.h`, `rt/rtstack.h`: the array of a pool, a destructor for the stack. zVisual's decals use the first too.
- `zNode/znode.h`: `GetRotation(CQuat *)` (0x25ad80), marked new.
- `zCamera/camera.cpp`: the blend stack by value.
- `zFTS/fts_mission.cpp`, `fts_player.cpp`: `Reset` for `Clear` at SOCOM 2's two places.
- `zSeal/` (all files that play animations): the record for `CZBodyAnim *`, members by value.
- `zSeal/seal_cfg.cpp`: `ReadMotionRdr` and `AnimSetup` take the records of both archives (as 0x2c8f10) and no longer read
  motion.rdr. So the mission's own animations are found once `zBoneOpenMission` is called.
- `zSeal/zseal.h`, interim until zSeal is worked: `m_body_anims`, `m_anim_types` (the type the bound set gives each record),
  `m_take_snapshot`, and the helpers beside `ReadMotionRdr`. `SetWeaponSlots` puts the objects where our `ConfigureAuxPartAnim`
  looks for them (29 to 31).
- `zSeal/seal_body.cpp`, `PushBlend`: the jump launch stores its playback rate only when it is above 0, as only such a rate counted
  before. SOCOM 2's `PushBlend` (0x2c5860) and `Jump` (0x2bb150) store none.
- zSeal, gone with the flag 0x40: turning the side round for a mirrored animation, `last` being 0x20, and the climb that set it.

## Checks

- `python tools/release/srcmarks.py --lane apache-proto --check gamez/zBody`: ok, and for every other listed module. `--all`: exit 0.
- Compile-time checks of the sizes and offsets of `CBody`, `CZBodyAnimBlend`, `ACTIVE_ANIM`, `CZBodyPart`, `RTArray`, `RTStack`,
  `CHoming`, `CBlendOverlay`: ok.
- An emulated R5900 (untracked), the target's instructions against our compiled source: a body with its parts and nodes, on the
  records `zBoneOpen` makes, driven by random steps through 66 functions of the module. 132 runs of 120 or 150 steps on made-up
  archives, and 13 runs of 100 or 150 steps on SOCOM 2's own MOTION_P.ZAR and motion.rdr (326 records). After every step the whole body
  was compared: pools, blends, anims, parts, overlay, callback list, the result and the calls to other modules. No
  difference. A few float words in a run differ in the last bit (at most 1.2e-7), where the target uses the vector unit.
- The target's own code reached: 4915 of 5516 instructions in 20 of the runs. The rest is mostly library code, copies made for
  arrays and exception tables, and the recycling pools, which no body has.
- It found one fault of ours, now corrected: `Trigger` still took the body as its first argument.
- The test finds faults: 24 changes made on purpose, one at a time, were each seen. Five of them only after steps had been added
  that meet a limit exactly.
- Replaced by stand-ins on both sides: `CNode`'s `SetPosition`, `SetRotation`, `AddChild` and `FindChild`, `BodyId`, `GetAnim`,
  `ActivateArg`, the memory and string functions, `CZAR`. `CQuat::Slerp` and `QFromRot` are the target's.
- `diff4.py` before each "compiler only": 0x20b990 differs in the offset of the rotation, 0x209f20 loads 1.0 twice, 0x209af0 and
  0x208200 not at all.
- Every directory of `src/` that includes a changed header compiled with the port's compiler: no failure. The files with
  `SOCOM_PORT_TRACE` once more with the trace on: no error.
- `audit docblocks`, `audit source-trace`, `guard provider`, `audit docs --strict`: ok.

## Open points

- Not run in PCSX2. What was changed in zSeal is only compiled and read.
- The nine test hooks that read `m_blends` were adapted when the module was merged (`m_blends.`).
- zSeal: `BodyId` numbers names in the order of first use. SOCOM 2 sets the ids in `InitBodyIds` (0x2c9520): "skel_root" 0, the
  weapons from `bodyPartMax - 4`, "rifle_out" `bodyPartMax`; a new name gets the next one below them, else -1.
- `bodyPartMax` (0x557d34) lies between `CZSIScript::m_version` (0x557d30, `si_script.cpp`) and `body.cpp`'s constants (0x557d38):
  it belongs to the end of `si_script.cpp` or the start of `body.cpp`, not to `seal_anim.cpp`, where it is now. Its first reader is
  `CZSIScriptCommon`'s constructor (0x207cb0). The map has the two files' functions interleaved there, so one owner is wrong.
- zSeal: the tick calls `Propagate(m_dT, false)` first, and that call uses up the step that flag 0x8 skips. To be compared with the
  target's order. `m_lateral`, `m_blend_overlay` and `m_use_vel_y` are written into the shared records and stay for the session.
- `zBoneOpenMission` still has no caller (`stage4-zBone.md`).
